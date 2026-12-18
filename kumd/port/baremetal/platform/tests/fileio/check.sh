#!/usr/bin/env bash
# Self-test of memfs: run fileio on gem5 (MinorCPU) with real files and check the results.
#
#   tests/fileio/check.sh [<loadable>] [<image.pgm>]
#     defaults: LeNet5 fp16 nv_full loadable + eight_invert.pgm from <workspace>/nvdla_resources
#               (the files of the task-13 SE run)
#   gem5 binary: $GEM5_RISCV_BIN (see sim/run.sh). The program is built when gem5 starts (see Makefile).
#
# Runs:
#   1. fileio with --loadable <loadable> --image <pgm> --file expected.txt -> exit code 0, and every file the program
#      wrote (copy_*, cxx_copy_*) equal to the original (cmp).
#   2. negative: the pgm listed in expected.txt but not passed with --image -> program must FAIL (exit code 1).
#   3. no files at all -> must FAIL (it cannot open expected.txt), exit code 1.
set -uo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
KUMD="$(cd "$HERE/../../../../.." && pwd)"                  # this file: <workspace>/NVDLA/sw/kumd/port/baremetal/platform/tests/fileio
mkdir -p "$KUMD/umd/out-baremetal-tests"
RES="$(cd "$KUMD/umd/out-baremetal-tests" && pwd)"
NN="$KUMD/../../../nvdla_resources/models/nvdla/nn_suite"
LOADABLE="${1:-$NN/batch_1/LeNet5/lenet5_nv_full_fp16_dla_only_batch_1.nvdla}"
PGM="${2:-$NN/input_images/grayscale/eight_invert.pgm}"
RUN="$HERE/../../sim/run.sh"
for f in "$LOADABLE" "$PGM"; do [ -f "$f" ] || { echo "check.sh: missing $f"; exit 2; }; done

# expected.txt: <name> <size> <FNV-1a 64 hex>, computed on the host
mkdir -p "$RES/fileio-check"
EXP="$RES/fileio-check/expected.txt"
"$HERE/make_expected.sh" "$EXP" "$LOADABLE" "$PGM"
echo "expected.txt:"; cat "$EXP"

bad=0 summary=""
result() {   # $1 name, $2 expected code, $3 got code, [$4 extra failure text]
  local r=ok; { [ "$2" = "$3" ] && [ -z "${4:-}" ]; } || { r="WRONG ${4:-}"; bad=1; }
  summary+=$(printf '%-18s expected %s  got %-4s %s' "$1" "$2" "$3" "$r")$'\n'
}

echo "======== fileio (expect exit code 0) ========"
OUT1="$RES/m5out_minor_fileio"
"$RUN" "$HERE" "$OUT1" minor -- --loadable "$LOADABLE" --image "$PGM" --file "$EXP"
got=$?
miss=""
for orig in "$LOADABLE" "$PGM"; do
  b=$(basename "$orig")
  cmp "$orig" "$OUT1/copy_$b" && echo "cmp ok: copy_$b" || miss+=" copy_$b"
done
b=$(basename "$PGM")
cmp "$PGM" "$OUT1/cxx_copy_$b" && echo "cmp ok: cxx_copy_$b" || miss+=" cxx_copy_$b"
result fileio 0 "$got" "${miss:+(cmp failed:$miss)}"

echo "======== fileio_no_pgm (expect exit code 1) ========"
"$RUN" "$HERE" "$RES/m5out_minor_fileio_no_pgm" minor -- --loadable "$LOADABLE" --file "$EXP"
result fileio_no_pgm 1 $?

echo "======== fileio_no_files (expect exit code 1) ========"
"$RUN" "$HERE" "$RES/m5out_minor_fileio_no_files" minor
result fileio_no_files 1 $?

echo "======== summary ========"
printf '%s' "$summary"
[ $bad = 0 ] && echo "fileio check: OK" || { echo "fileio check: FAILED"; exit 1; }
