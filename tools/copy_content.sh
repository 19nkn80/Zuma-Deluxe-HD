#!/bin/bash
set -euo pipefail
# Copies regular files from source content dir into destination, preserving paths.
SRC_DIR="$1"
DST_DIR="$2"
mkdir -p "$DST_DIR"
cd "$SRC_DIR"
find . -type f -print0 | rsync -0 --files-from=- --relative ./ "$DST_DIR"
