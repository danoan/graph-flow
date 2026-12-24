# graph-flow web

HTTP API and web interface for the shape evolution and segmentation algorithms.

## Build and run

```bash
GRAPH_FLOW_DEPS=$HOME/LocalLibs ./build.sh   # where DGtal, lemon, boost and OpenCV are
.venv/bin/python -m graph_flow_web           # http://127.0.0.1:8000
```

`build.sh` creates `.venv` and compiles the C++ modules of the repository from
source in `native/build`. It does not modify the modules nor use other builds.
Run it again after changing the C++ code.

The API documentation (Swagger) is at <http://127.0.0.1:8000/docs>. There is no
authentication: keep the server on the local machine.

## Organization

- `native/`: Python binding (pybind11). It links only the `core` and `imgproc`
  modules of OpenCV; Python decodes the images.
- `graph_flow_web/jobs.py`: queue of jobs. They run one at a time, each in its own
  process, and the 30 most recent ones are kept in memory.
- `graph_flow_web/parameters.py`: parameters, limits and default values. The
  controls of the interface are generated from them.
- `graph_flow_web/static/`: interface, in plain HTML and JavaScript.

The automatic weights of the segmentation are computed in
`app/gf-segmentation/main.cpp`, not in a module, hence `native/bindings.cpp` has a
copy of that code. Keep them equal.

## Tests

```bash
.venv/bin/python -m pytest tests
```
