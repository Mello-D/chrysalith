#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# INSTALL: build a release package, the local site with the installer (and the emulator), and serve it.
#   ./install.sh [VERSION] [PORT]      (defaults 0.1 and 8001)
# Open http://localhost:PORT/install/ in Chrome or Edge (Web MIDI), connect the FM-1 and install. Needs Emscripten
# (the site holds the emulator too): see test.sh.
set -e
cd "$(dirname "$0")"
. tools/emsdk_env.sh
VER="${1:-0.1}"
PORT="${2:-8001}"
PY=base/.venv/bin/python
[ -x "$PY" ] || PY=python3
./build.sh --release "$VER"
./build.sh --web
rm -rf build/site
"$PY" base/tools/make_site.py app "app/build/chrysalith-$VER.fwsc" "$VER" build/site
"$PY" tools/site_extras.py build/site   # the test builds in build/devbench-fw (tools/bench/devbench_pkgs.sh)
exec python3 tools/serve.py build/site "$PORT" install/
