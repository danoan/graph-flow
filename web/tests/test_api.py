import io
import json
import time

import numpy as np
import pytest
from conftest import ROOT
from graph_flow_web import _native
from PIL import Image
from test_native import segment


def png(array):
    buffer = io.BytesIO()
    Image.fromarray(array).save(buffer, "PNG")
    return buffer.getvalue()


def wait(client, job_id, until=lambda j: j["status"] not in ("queued", "running")):
    deadline = time.monotonic() + 60
    while time.monotonic() < deadline:
        job = client.get(f"/jobs/{job_id}").json()
        if until(job):
            return job
        time.sleep(0.05)
    raise TimeoutError(job["status"])


def disk_files(touching_border=False):
    """Red disk over a blue background, with noise."""
    y, x = np.mgrid[:120, :160]
    disk = (x - (0 if touching_border else 80)) ** 2 + (y - 60) ** 2 < 40**2
    image = np.where(disk[..., None], [200, 40, 40], [40, 40, 200])
    image = (image + np.random.default_rng(0).integers(-20, 20, image.shape)).astype(
        np.uint8
    )
    seed = np.zeros((120, 160), np.uint8)
    seed[55:65, slice(0, 15) if touching_border else slice(75, 85)] = 255
    background = np.zeros((120, 160), np.uint8)
    background[:5, 100:] = 255
    return disk, {
        "image": ("i.png", png(image)),
        "foreground": ("f.png", png(seed)),
        "background": ("b.png", png(background)),
    }


def test_shape_evolution(client):
    response = client.post(
        "/jobs/shape-evolution", json={"shape": "flower", "h": 0.5, "iterations": 3}
    )
    assert response.status_code == 202
    job = wait(client, response.json()["id"])
    assert job["status"] == "done"
    assert [i["pixels"] for i in job["iterations"]] == [7481, 8489, 8886, 7957]

    frame = client.get(f"/jobs/{job['id']}/frames/3.png")
    mask = np.asarray(Image.open(io.BytesIO(frame.content)))
    assert np.count_nonzero(mask) == 7957
    assert client.get(f"/jobs/{job['id']}/frames/4.png").status_code == 404

    lines = client.get(f"/jobs/{job['id']}/events").text.split("\n\n")
    events = [e.split("\n") for e in lines if e]
    assert [e[0] for e in events].count("event: iteration") == 4
    assert json.loads(events[-1][1][6:])["status"] == "done"


@pytest.mark.parametrize("touching_border", [False, True])
def test_segmentation(client, touching_border):
    disk, files = disk_files(touching_border)
    response = client.post(
        "/jobs/segmentation", files=files, data={"iterations": 2, "vradius": 5}
    )
    assert response.status_code == 202, response.text
    job = wait(client, response.json()["id"])
    assert job["status"] == "done", job["error"]
    assert job["parameters"]["vradius"] == 5
    assert set(job["result"]) == {"alpha", "data_weight_validation"}
    frame = client.get(f"/jobs/{job['id']}/frames/2.png")
    mask = np.asarray(Image.open(io.BytesIO(frame.content))) > 0
    assert (mask & disk).sum() / (mask | disk).sum() > 0.9


def test_sample_seeds_give_the_result_of_the_grabcut_object(client):
    path = ROOT / "input/pre-processed/cat.xml"
    image = _native.read_grabcut_object(str(path))["image"]
    seeds = client.get("/samples/cat/seeds").json()
    response = client.post(
        "/jobs/segmentation",
        files={
            "image": ("i.png", png(image[:, :, ::-1].copy())),
            "foreground": ("f.png", client.get(seeds["foreground"]).content),
            "background": ("b.png", client.get(seeds["background"]).content),
        },
        data={"iterations": 2, "region": ",".join(map(str, seeds["region"]))},
    )
    job = wait(client, response.json()["id"])
    expected = segment(path, iterations=2)
    assert [i["pixels"] for i in job["iterations"]] == [s[1] for s in expected]
    assert [i["energy"] for i in job["iterations"]] == pytest.approx(
        [s[0] for s in expected]
    )


def test_samples_have_seeds_of_their_size(client):
    names = client.get("/samples").json()
    assert "coala" in names
    for name in names:
        image = Image.open(io.BytesIO(client.get(f"/samples/{name}/image").content))
        seeds = client.get(f"/samples/{name}/seeds").json()
        for url in (seeds["foreground"], seeds["background"]):
            mask = Image.open(io.BytesIO(client.get(url).content))
            assert mask.size == image.size, name
    assert client.get("/samples/..%2F..%2FREADME/image").status_code == 404


def test_cancel_and_queue(client):
    slow = {"shape": "flower", "h": 0.1, "iterations": 1000}
    first = client.post("/jobs/shape-evolution", json=slow).json()["id"]
    second = client.post("/jobs/shape-evolution", json=slow).json()["id"]
    wait(client, first, lambda j: j["iterations"])
    assert client.get(f"/jobs/{second}").json()["status"] == "queued"
    assert client.delete(f"/jobs/{second}").json()["status"] == "cancelled"
    assert client.delete(f"/jobs/{first}").json()["status"] == "cancelled"

    # The queue goes on, and the computed iterations are still available
    quick = {"shape": "ball", "h": 1, "iterations": 1}
    third = client.post("/jobs/shape-evolution", json=quick).json()["id"]
    assert wait(client, third)["status"] == "done"
    assert client.get(f"/jobs/{first}").json()["status"] == "cancelled"
    assert client.get(f"/jobs/{first}/frames/0.png").status_code == 200


def test_crash_is_isolated(client):
    slow = {"shape": "flower", "h": 0.1, "iterations": 1000}
    job_id = client.post("/jobs/shape-evolution", json=slow).json()["id"]
    wait(client, job_id, lambda j: j["iterations"])
    client.app.state.jobs._process.kill()
    job = wait(client, job_id)
    assert job["status"] == "failed"
    assert "crashed" in job["error"]


@pytest.mark.parametrize(
    "parameters", [{"shape": "/etc/passwd"}, {"h": 0}, {"radius": -1}, {"typo": 1}]
)
def test_invalid_parameters(client, parameters):
    response = client.post("/jobs/shape-evolution", json=parameters)
    assert response.status_code == 422


def test_invalid_images(client):
    _, files = disk_files()
    empty = ("f.png", png(np.zeros((120, 160), np.uint8)))
    small = ("f.png", png(np.full((10, 10), 255, np.uint8)))
    for change, data in [
        ({"foreground": empty}, {}),
        ({"foreground": small}, {}),
        ({"image": ("i.png", b"text")}, {}),
        ({}, {"region": "100,100,500,500"}),
        ({}, {"region": "a"}),
        ({}, {"iterations": 5000}),
    ]:
        response = client.post("/jobs/segmentation", files=files | change, data=data)
        assert response.status_code == 422, (change.keys(), data)


def test_documentation_and_interface(client):
    paths = client.get("/openapi.json").json()["paths"]
    assert "/jobs/segmentation" in paths
    assert client.get("/docs").status_code == 200
    assert "graph-flow" in client.get("/").text
