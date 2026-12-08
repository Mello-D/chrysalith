#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Copy the files listed in tools/yh_files.txt from a Yehnah checkout into app/yh/.
#   tools/sync_yh.sh YEHNAH_DIR            refuses unless the checkout is at the pinned commit
#   tools/sync_yh.sh YEHNAH_DIR --any      takes it as it is (to move the pin: then update yh_files.txt and UPSTREAM.md)
# Changes made to copied files are listed in app/yh/UPSTREAM.md: after a sync, apply them again (git diff shows them).
# WARNING: this OVERWRITES the copied engines' edits (eng_wheel, eng_lofi, eng_kalimba, eng_modal,
# drum_smpl_data.h's SM_CRASH / SM_RIDE: tools/cymbal_data.py): commit first, then read the git diff.
set -e
cd "$(dirname "$0")/.."
SRC="$1"
[ -n "$SRC" ] && [ -d "$SRC/firmware/src" ] || { echo "usage: tools/sync_yh.sh YEHNAH_DIR [--any]"; exit 2; }
PIN=$(grep -v '^[[:space:]]*#' tools/yh_files.txt | awk 'NF { print $1; exit }')
HEAD=$(git -C "$SRC" rev-parse --short=7 HEAD)   # (~/JIANT: its uncommitted changes come too: yh/UPSTREAM.md)
if [ "$2" != "--any" ] && [ "$HEAD" != "$PIN" ]; then
    echo "sync_yh: $SRC is at $HEAD, the pin is $PIN (git -C $SRC checkout $PIN, or --any)"; exit 1
fi
n=0
grep -v '^[[:space:]]*#' tools/yh_files.txt | awk 'NF' | tail -n +2 | while read -r from to; do
    dir="$SRC"
    case "$from" in jiant:*) from=${from#jiant:}; dir="${JIANT_DIR:-$HOME/JIANT}";; esac
    [ -n "$to" ] || to=$(basename "$from")
    [ -f "$dir/$from" ] || { echo "sync_yh: $from is not in $dir"; exit 1; }
    mkdir -p "app/yh/$(dirname "$to")"
    cp "$dir/$from" "app/yh/$to"
    echo "  $from -> app/yh/$to"
done
# the generated tables, from Yehnah's own generators (Python with Pillow and numpy: base/.venv or the active one)
PY="${PYTHON:-}"
[ -n "$PY" ] || { [ -x base/.venv/bin/python ] && PY=base/.venv/bin/python || PY=python3; }
mkdir -p app/yh/tables
"$PY" "$SRC/tools/gen_tables.py" app/yh/tables/yehnah_tables.h
"$PY" "$SRC/tools/gen_fm6_patches.py" app/yh/tables/yehnah_fm6.h
echo "sync_yh: done (Yehnah $HEAD)"
