#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# TEST: build the browser emulator (screen, panel, sound) and serve it.   ./test.sh [PORT]   (default 8000)
# Open http://localhost:PORT/ in Chrome or Edge and click once for sound. Needs Emscripten: ~/emsdk, or EMSDK=DIR
# (README.md, "Test, then install").
set -e
cd "$(dirname "$0")"
. tools/emsdk_env.sh
./build.sh --web
exec python3 tools/serve.py app/build/emu "${1:-8000}"
