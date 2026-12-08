#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Switch on the repository's git hooks (tools/githooks): the post-commit hook refreshes the emulator and the installer.
# Run once per clone.
set -e
cd "$(dirname "$0")/.."
chmod +x tools/githooks/post-commit tools/refresh.sh
git config core.hooksPath tools/githooks
echo "hooks on: every commit now rebuilds and restarts the emulator (:8000) and installer (:8001), build/refresh.log"
