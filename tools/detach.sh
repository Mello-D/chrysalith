#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# tools/detach.sh CMD [ARGS..]: run CMD (from the repository root) in a session that outlives this one. Under WSL a distro's
# background processes are ended when its last wsl.exe session closes (a commit made from a short session lost its rebuild and
# its servers); a wsl.exe started by Windows' own 'start' is a session of its own, so the distro, and CMD, stay up.
# Elsewhere: plain nohup.
root="$(cd "$(dirname "$0")/.." && pwd)"
if command -v cmd.exe > /dev/null 2>&1 && [ -n "$WSL_DISTRO_NAME" ]; then
    cd /mnt/c 2> /dev/null || true
    # (cmd.exe waits for the session it starts, so it goes to the background: this returns at once, the commit does not wait)
    setsid cmd.exe /c start "" /b wsl.exe -d "$WSL_DISTRO_NAME" --cd "$root" -e "$@" > /dev/null 2>&1 < /dev/null &
else
    cd "$root" && nohup "$@" > /dev/null 2>&1 &
fi
