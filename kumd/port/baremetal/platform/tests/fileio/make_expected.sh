#!/usr/bin/env bash
# Write the expected.txt that fileio reads: one line "<name> <size> <FNV-1a 64-bit hex>" per file.
# Used by check.sh and by the VS Code "Build bare-metal fileio" task.
#
#   tests/fileio/make_expected.sh <expected.txt> <file>...
set -euo pipefail
[ $# -ge 2 ] || { sed -n '2,5p' "$0"; exit 2; }
OUT=$1; shift
python3 - "$@" > "$OUT" <<'PY'
import os, sys
for p in sys.argv[1:]:
    h = 0xcbf29ce484222325
    for b in open(p, "rb").read():
        h = ((h ^ b) * 0x100000001b3) & 0xFFFFFFFFFFFFFFFF
    print(os.path.basename(p), os.path.getsize(p), format(h, "016x"))
PY
