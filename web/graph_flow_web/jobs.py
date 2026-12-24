"""Queue of algorithm executions.

Each job runs in its own process: a crash in native code does not affect the
server, and a job can be interrupted at any moment.
"""

import io
import multiprocessing
import threading
import uuid
from collections import OrderedDict
from dataclasses import dataclass, field
from datetime import datetime, timezone
from enum import Enum
from typing import Any

import numpy as np
from PIL import Image

_context = multiprocessing.get_context("spawn")


class JobStatus(str, Enum):
    queued = "queued"
    running = "running"
    done = "done"
    failed = "failed"
    cancelled = "cancelled"

    @property
    def finished(self) -> bool:
        return self in (JobStatus.done, JobStatus.failed, JobStatus.cancelled)


@dataclass
class Frame:
    iteration: int
    energy: float
    pixels: int
    png: bytes


@dataclass
class Job:
    kind: str
    arguments: dict[str, Any]
    parameters: dict[str, Any]
    id: str = field(default_factory=lambda: uuid.uuid4().hex)
    created: datetime = field(default_factory=lambda: datetime.now(timezone.utc))
    status: JobStatus = JobStatus.queued
    error: str | None = None
    result: dict[str, float] | None = None
    frames: list[Frame] = field(default_factory=list)


def _execute(connection, kind: str, arguments: dict[str, Any]) -> None:
    """Body of the process of a job."""
    from . import _native

    def on_iteration(iteration: int, energy: float, mask: np.ndarray) -> None:
        png = io.BytesIO()
        Image.fromarray(mask).save(png, "PNG", compress_level=1)
        pixels = int(np.count_nonzero(mask))
        connection.send(("frame", Frame(iteration, energy, pixels, png.getvalue())))

    try:
        result = getattr(_native, kind)(on_iteration=on_iteration, **arguments)
        connection.send(("done", result))
    except Exception as e:  # reported to the client
        connection.send(("error", str(e)))
    finally:
        connection.close()


class JobQueue:
    """Runs jobs one at a time, and keeps the most recent ones in memory."""

    def __init__(self, max_jobs: int = 30, max_queued: int = 10):
        self._max_jobs = max_jobs
        self._max_queued = max_queued
        self._jobs: OrderedDict[str, Job] = OrderedDict()
        self._changed = threading.Condition()
        self._process: Any = None
        self._running: Job | None = None
        self._closed = False
        self._thread = threading.Thread(target=self._loop, daemon=True)
        self._thread.start()

    def submit(self, job: Job) -> bool:
        """False if there are too many jobs waiting."""
        with self._changed:
            waiting = sum(j.status == JobStatus.queued for j in self._jobs.values())
            if waiting >= self._max_queued:
                return False
            self._jobs[job.id] = job
            finished = [j.id for j in self._jobs.values() if j.status.finished]
            for old in finished[: max(0, len(self._jobs) - self._max_jobs)]:
                del self._jobs[old]
            self._changed.notify_all()
            return True

    def get(self, job_id: str) -> Job | None:
        with self._changed:
            return self._jobs.get(job_id)

    def list(self) -> list[Job]:
        with self._changed:
            return list(reversed(self._jobs.values()))

    def cancel(self, job: Job) -> None:
        with self._changed:
            if job.status.finished:
                return
            job.status = JobStatus.cancelled
            if self._running is job and self._process is not None:
                self._process.kill()

    def close(self) -> None:
        with self._changed:
            self._closed = True
            jobs = list(self._jobs.values())
            self._changed.notify_all()
        for job in jobs:
            self.cancel(job)
        self._thread.join(timeout=5)

    def _next(self) -> Job | None:
        return next(
            (j for j in self._jobs.values() if j.status == JobStatus.queued), None
        )

    def _loop(self) -> None:
        while True:
            with self._changed:
                self._changed.wait_for(lambda: self._closed or self._next())
                if self._closed:
                    return
                job = self._next()
                job.status = JobStatus.running
                self._running = job
            try:
                self._run(job)
            except Exception as e:
                self._finish(job, JobStatus.failed, error=str(e))
            finally:
                with self._changed:
                    self._running = self._process = None
                job.arguments = {}  # releases the images

    def _run(self, job: Job) -> None:
        receiver, sender = _context.Pipe(duplex=False)
        process = _context.Process(
            target=_execute, args=(sender, job.kind, job.arguments), daemon=True
        )
        process.start()
        sender.close()
        with self._changed:
            self._process = process
            if job.status == JobStatus.cancelled:
                process.kill()

        outcome: tuple[str, Any] | None = None
        with receiver:
            while outcome is None:
                try:
                    message, content = receiver.recv()
                except (EOFError, OSError):
                    break
                if message == "frame":
                    job.frames.append(content)
                else:
                    outcome = (message, content)
        process.join()

        if outcome is None:
            self._finish(
                job,
                JobStatus.failed,
                error=f"The algorithm crashed (exit code {process.exitcode}).",
            )
        elif outcome[0] == "error":
            self._finish(job, JobStatus.failed, error=outcome[1])
        else:
            self._finish(job, JobStatus.done, result=outcome[1])

    def _finish(self, job: Job, status: JobStatus, error=None, result=None) -> None:
        with self._changed:
            if job.status == JobStatus.cancelled:
                return
            job.error = error
            job.result = result
            job.status = status
