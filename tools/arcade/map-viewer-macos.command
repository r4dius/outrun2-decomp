#!/bin/bash
# macOS launcher: every dependency is installed in this folder.
set -e
app_dir="$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd -P)"
if ! command -v python3 >/dev/null 2>&1; then
    echo "Python 3.10 or later is required. Install it from python.org, then start again."
    read -r -p "Press Return to close."
    exit 1
fi
if ! python3 -c 'import sys; sys.exit(sys.version_info < (3, 10))'; then
    echo "Python 3.10 or later is required."
    read -r -p "Press Return to close."
    exit 1
fi
if [ ! -x "$app_dir/.venv/bin/python" ]; then
    echo "Preparing the viewer's environment..."
    python3 -m venv "$app_dir/.venv"
fi
python="$app_dir/.venv/bin/python"
if ! "$python" -c 'import numpy, PIL, OpenGL, PyQt6.QtOpenGLWidgets' >/dev/null 2>&1; then
    echo "Installing the dependencies in this folder (Internet connection needed the first time)..."
    if ! "$python" -m pip install -r "$app_dir/requirements.txt"; then
        echo "Installation failed. Check the connection and the Python version."
        read -r -p "Press Return to close."
        exit 1
    fi
fi
exec "$python" "$app_dir/map_viewer.py" "$@"
