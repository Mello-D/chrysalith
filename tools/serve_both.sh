#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# The emulator (:8000) and the installer site (:8001), until stopped (tools/refresh.sh starts it through tools/detach.sh;
# its pkill of tools/serve.py ends the two, and this with them).
cd "$(dirname "$0")/.." || exit 1
python3 tools/serve.py app/build/emu 8000 > build/serve-emu.log 2>&1 &
python3 tools/serve.py build/site 8001 install/ > build/serve-site.log 2>&1 &
wait
