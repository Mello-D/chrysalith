# SPDX-License-Identifier: GPL-3.0-only
# Sourced by test.sh and install.sh: puts Emscripten's emcc on PATH (from $EMSDK, default ~/emsdk) unless it is there.
if ! command -v emcc >/dev/null 2>&1; then
    EMSDK="${EMSDK:-$HOME/emsdk}"
    if [ -f "$EMSDK/emsdk_env.sh" ]; then
        . "$EMSDK/emsdk_env.sh" >/dev/null 2>&1
    else
        echo "no emcc, and no $EMSDK/emsdk_env.sh: install Emscripten (README.md, \"Test, then install\")" >&2
        exit 1
    fi
fi
