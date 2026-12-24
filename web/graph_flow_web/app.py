"""HTTP API. Its documentation is available at /docs."""

import asyncio
import json
from contextlib import asynccontextmanager
from datetime import datetime
from pathlib import Path as FilePath
from typing import Annotated, Any

from fastapi import FastAPI, Form, HTTPException, Request, Response, UploadFile
from fastapi.responses import FileResponse, StreamingResponse
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel, Field

from . import images
from .jobs import Job, JobQueue, JobStatus
from .parameters import SegmentationParameters, ShapeEvolutionParameters

STATIC = FilePath(__file__).parent / "static"
SAMPLES = FilePath(__file__).parents[2] / "input"


class Iteration(BaseModel):
    iteration: int
    energy: float
    pixels: int = Field(description="Number of pixels of the shape.")


class JobState(BaseModel):
    id: str
    kind: str
    status: JobStatus
    created: datetime
    error: str | None
    result: dict[str, float] | None = Field(
        description="Segmentation only: weights in use at validation."
    )
    parameters: dict[str, Any]
    iterations: list[Iteration]


class SegmentationForm(SegmentationParameters):
    image: UploadFile = Field(description="Image to segment.")
    foreground: UploadFile = Field(
        description="Mask of the size of the image. White: pixels of the object."
    )
    background: UploadFile | None = Field(
        None,
        description="Mask of the size of the image. White: pixels out of the object.",
    )
    region: str | None = Field(
        None,
        pattern=r"^\d{1,6},\d{1,6},\d{1,6},\d{1,6}$",
        description="Rectangle that contains the object: x,y,width,height. "
        "Default: the whole image.",
    )


class SampleSeeds(BaseModel):
    foreground: str = Field(description="URL of the mask.")
    background: str = Field(description="URL of the mask.")
    region: tuple[int, int, int, int] = Field(description="x, y, width, height")


@asynccontextmanager
async def lifespan(app: FastAPI):
    app.state.jobs = JobQueue()
    yield
    app.state.jobs.close()


app = FastAPI(
    title="graph-flow",
    description="Shape evolution and image segmentation by elastica "
    "regularization and graph cuts.",
    lifespan=lifespan,
)


def _iteration(frame) -> Iteration:
    return Iteration(
        iteration=frame.iteration, energy=frame.energy, pixels=frame.pixels
    )


def _state(job: Job) -> JobState:
    status = job.status  # read first: no frame is added after a job finishes
    return JobState(
        id=job.id,
        kind=job.kind,
        status=status,
        created=job.created,
        error=job.error,
        result=job.result,
        parameters=job.parameters,
        iterations=[_iteration(f) for f in list(job.frames)],
    )


def _submit(request: Request, job: Job) -> JobState:
    if not request.app.state.jobs.submit(job):
        raise HTTPException(429, "Too many jobs are waiting.")
    return _state(job)


def _find(request: Request, job_id: str) -> Job:
    job = request.app.state.jobs.get(job_id)
    if job is None:
        raise HTTPException(404, "Job not found.")
    return job


@app.post("/jobs/shape-evolution", status_code=202, tags=["jobs"])
def create_shape_evolution(
    parameters: ShapeEvolutionParameters, request: Request
) -> JobState:
    """Evolves a digital shape towards the shape of minimum elastica energy."""
    arguments = parameters.model_dump()
    return _submit(request, Job("shape_evolution", arguments, arguments))


@app.post("/jobs/segmentation", status_code=202, tags=["jobs"])
async def create_segmentation(
    form: Annotated[SegmentationForm, Form(media_type="multipart/form-data")],
    request: Request,
) -> JobState:
    """Segments an image from seeds with GrabCut, and regularizes the result.

    Iteration 0 is the segmentation given by GrabCut.
    """

    async def read(file: UploadFile, name: str) -> bytes:
        data = await file.read(images.MAX_BYTES + 1)
        if len(data) > images.MAX_BYTES:
            raise images.InvalidImage(f"{name}: file too large.")
        return data

    try:
        image = images.read_image(await read(form.image, "image"))
        size = image.shape[:2]
        foreground = images.read_mask(
            await read(form.foreground, "foreground"), "foreground", size
        )
        background = foreground & False
        if form.background is not None:
            background = images.read_mask(
                await read(form.background, "background"), "background", size
            )
        region = tuple(map(int, form.region.split(","))) if form.region else None
        seeds = images.make_seeds(foreground, background, region)
    except images.InvalidImage as e:
        raise HTTPException(422, str(e)) from e

    parameters = form.model_dump(include=set(SegmentationParameters.model_fields))
    arguments = {"image": image, "seeds": seeds, **parameters}
    return _submit(request, Job("segmentation", arguments, parameters))


@app.get("/jobs", tags=["jobs"])
def list_jobs(request: Request) -> list[JobState]:
    """Most recent jobs first. Old jobs are discarded."""
    return [_state(job) for job in request.app.state.jobs.list()]


@app.get("/jobs/{job_id}", tags=["jobs"])
def get_job(job_id: str, request: Request) -> JobState:
    return _state(_find(request, job_id))


@app.delete("/jobs/{job_id}", tags=["jobs"])
def cancel_job(job_id: str, request: Request) -> JobState:
    """Interrupts a job. The iterations already computed remain available."""
    job = _find(request, job_id)
    request.app.state.jobs.cancel(job)
    return _state(job)


@app.get(
    "/jobs/{job_id}/frames/{index}.png",
    tags=["jobs"],
    response_class=Response,
    responses={200: {"content": {"image/png": {}}}},
)
def get_frame(job_id: str, index: int, request: Request) -> Response:
    """Mask of the shape at an iteration."""
    frames = _find(request, job_id).frames
    if not 0 <= index < len(frames):
        raise HTTPException(404, "Iteration not found.")
    return Response(
        frames[index].png,
        media_type="image/png",
        headers={"Cache-Control": "private, max-age=3600, immutable"},
    )


@app.get(
    "/jobs/{job_id}/events",
    tags=["jobs"],
    response_class=StreamingResponse,
    responses={200: {"content": {"text/event-stream": {}}}},
)
async def stream_events(job_id: str, request: Request) -> StreamingResponse:
    """Server-sent events: `status` at each change of status, and `iteration` at
    each iteration. The stream ends with the job."""
    job = _find(request, job_id)

    def event(name: str, data: dict[str, Any]) -> str:
        return f"event: {name}\ndata: {json.dumps(data)}\n\n"

    async def events():
        sent, last_status = 0, None
        while True:
            status = job.status  # before the frames, not to miss the last ones
            for frame in job.frames[sent:]:
                yield event("iteration", _iteration(frame).model_dump())
                sent += 1
            if status != last_status:
                last_status = status
                data = {"status": status, "error": job.error, "result": job.result}
                yield event("status", data)
            if status.finished:
                return
            await asyncio.sleep(0.05)

    return StreamingResponse(
        events(), media_type="text/event-stream", headers={"Cache-Control": "no-cache"}
    )


def _samples() -> dict[str, FilePath]:
    return {
        path.stem: path
        for path in sorted((SAMPLES / "images").glob("*.jpg"))
        if (SAMPLES / "pre-processed" / f"{path.stem}.xml").is_file()
    }


def _sample(name: str) -> FilePath:
    path = _samples().get(name)
    if path is None:
        raise HTTPException(404, "Sample not found.")
    return path


def _sample_seeds(name: str):
    path = _sample(name)
    return images.read_sample_seeds(SAMPLES / "pre-processed" / f"{path.stem}.xml")


@app.get("/samples", tags=["samples"])
def list_samples() -> list[str]:
    """Images of the repository that come with seeds."""
    return list(_samples())


@app.get("/samples/{name}/image", tags=["samples"], response_class=FileResponse)
def get_sample_image(name: str) -> FileResponse:
    return FileResponse(_sample(name))


@app.get("/samples/{name}/seeds", tags=["samples"])
def get_sample_seeds(name: str) -> SampleSeeds:
    _, _, region = _sample_seeds(name)
    return SampleSeeds(
        foreground=f"/samples/{name}/foreground.png",
        background=f"/samples/{name}/background.png",
        region=region,
    )


@app.get("/samples/{name}/foreground.png", tags=["samples"], response_class=Response)
def get_sample_foreground(name: str) -> Response:
    return Response(_sample_seeds(name)[0], media_type="image/png")


@app.get("/samples/{name}/background.png", tags=["samples"], response_class=Response)
def get_sample_background(name: str) -> Response:
    return Response(_sample_seeds(name)[1], media_type="image/png")


app.mount("/", StaticFiles(directory=STATIC, html=True), name="static")
