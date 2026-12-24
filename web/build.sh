#!/bin/bash
# Creates the virtual environment and compiles the Python binding.
#
# GRAPH_FLOW_DEPS: folder where DGtal, lemon, boost and OpenCV are installed
# (default: /usr/local).
set -e
WEB="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEPS="${GRAPH_FLOW_DEPS:-/usr/local}"

[ -d "$WEB/.venv" ] || python3 -m venv "$WEB/.venv"
"$WEB/.venv/bin/pip" install -q -r "$WEB/requirements-dev.txt"

OPTIONS=()
[ -d "$DEPS/share/OpenCV" ] && OPTIONS+=("-DOpenCV_DIR=$DEPS/share/OpenCV")
[ -d "$DEPS/lib/DGtal" ] && OPTIONS+=("-DDGtal_DIR=$DEPS/lib/DGtal")

cmake -S "$WEB/native" -B "$WEB/native/build" \
    -DCMAKE_PREFIX_PATH="$DEPS" \
    -DLEMON_INCLUDE_DIRS="$DEPS/include" -DLEMON_LIBS_DIR="$DEPS/lib" \
    -DBOOST_INCLUDE_DIRS="$DEPS/include" -DBOOST_LIBS_DIR="$DEPS/lib" \
    -Dpybind11_DIR="$("$WEB/.venv/bin/python" -m pybind11 --cmakedir)" \
    -DPython_EXECUTABLE="$WEB/.venv/bin/python" \
    -DPYTHON_EXECUTABLE="$WEB/.venv/bin/python" \
    "${OPTIONS[@]}"
cmake --build "$WEB/native/build" --target _native -j "${JOBS:-4}"
