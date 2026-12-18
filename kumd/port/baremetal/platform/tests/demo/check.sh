#!/usr/bin/env bash
# Self-test of the platform: run the demo programs on gem5 (MinorCPU) and check their exit codes.
#
#   tests/demo/check.sh [<results dir>]
#     results dir: default kumd/umd/out-baremetal-tests; each run goes to <results dir>/m5out_minor_<name>/
#   gem5 binary: $GEM5_RISCV_BIN (see sim/run.sh)
#
# Builds the three programs (make, see Makefile), then expects:
#   demo -> 0 (PASS), demo_negative -> 1 (PLIC test FAILs on purpose), timer-interrupt -> 0.
set -uo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
KUMD="$(cd "$HERE/../../../../.." && pwd)"                  # this file: <workspace>/NVDLA/sw/kumd/port/baremetal/platform/tests/demo
OUT="$KUMD/umd/out-baremetal-tests"
RES="${1:-$OUT}"
bad=0 summary=""
for t in demo:0 demo_negative:1 timer-interrupt:0; do
  name=${t%:*} want=${t#*:}
  echo "======== $name (expect exit code $want) ========"
  make -s -C "$HERE" APP="$name" || exit 2
  "$HERE/../../sim/run.sh" "$OUT/release/$name/$name.elf" "$RES/m5out_minor_$name" minor
  got=$?
  if [ "$got" = "$want" ]; then r=ok; else r=WRONG; bad=1; fi
  summary+=$(printf '%-16s expected %s  got %-4s %s' "$name" "$want" "$got" "$r")$'\n'
done
echo "======== summary ========"
printf '%s' "$summary"
[ $bad = 0 ] && echo "baremetal check: OK" || { echo "baremetal check: FAILED"; exit 1; }
