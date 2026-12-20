#!/usr/bin/env bash
# Run a bare-metal program (built with platform/baremetal.mk) on gem5 RISC-V full system.
#
#   platform/sim/run.sh <program folder | elf> <outdir> [minor|timing] [extra gem5 options, e.g. --debug-flags=Plic]
#                             [-- options for sim/baremetal.py, e.g. --loadable x.nvdla --image img.jpg --debug]
#
#   A program folder is built first, into <outdir>/app.elf (and files.c is linked in, if files are given).
#
#   gem5 binary: $GEM5_RISCV_BIN, default <workspace>/gem5-riscv/build/RISCV/gem5.opt
#   CPU: minor (default) is the CPU model our gem5 fork attaches NVDLA to. timing is only for cross-checks.
#
# Output, in <outdir>:
#   system.platform.terminal   everything the program printed (the 8250 UART)
#   simout, simerr             the same, as two files, if the program is built with HOST_PRINT=1 (kumd is)
#   gem5.log                   gem5's own messages; last line "Exiting @ tick ... (code N)"
# They are printed at the end. Exit status = the program's exit code (what main returned / m5_fail
# code), or 125 if the program did not end through an m5 op (gem5 crashed, or --max-ticks reached).
#
# --rtc-freq 10MHz --plic-sources 54 make gem5 match the SDK board description the port is built for
# (qemu-sifive-u54: timer 10 MHz, 54 PLIC sources); see platform/README.md.
set -uo pipefail
SIM="$(cd "$(dirname "$0")" && pwd)"
WORKSPACE="$(cd "$SIM/../../../../../../.." && pwd)"     # this file: <workspace>/NVDLA/sw/kumd/port/baremetal/platform/sim
[ $# -ge 2 ] || { sed -n '2,17p' "$0"; exit 2; }
ELF=$1 OUT=$2 CPU=${3:-minor}
shift $(( $# >= 3 ? 3 : 2 ))
GEM5_OPTS=() CONFIG_OPTS=()
while [ $# -gt 0 ]; do
  if [ "$1" = "--" ]; then shift; CONFIG_OPTS=("$@"); break; fi
  GEM5_OPTS+=("$1"); shift
done
GEM5="${GEM5_RISCV_BIN:-$WORKSPACE/gem5-riscv/build/RISCV/gem5.opt}"
[ -x "$GEM5" ] || { echo "run.sh: no gem5 binary $GEM5 (set GEM5_RISCV_BIN)"; exit 2; }
if [ -d "$ELF" ]; then PROGRAM=(--app "$ELF")
elif [ -f "$ELF" ]; then PROGRAM=(--binary "$ELF")
else echo "run.sh: no program folder or ELF $ELF"; exit 2; fi

mkdir -p "$OUT"
rm -f "$OUT/simout" "$OUT/simerr"      # of an earlier run
"$GEM5" -d "$OUT" "${GEM5_OPTS[@]}" "$SIM/baremetal.py" "${PROGRAM[@]}" --cpu "$CPU" \
    --rtc-freq 10MHz --plic-sources 54 "${CONFIG_OPTS[@]}" > "$OUT/gem5.log" 2>&1
rc=$?

for f in system.platform.terminal simout simerr; do
  [ -s "$OUT/$f" ] || continue
  echo "---- program output ($OUT/$f) ----"
  cat "$OUT/$f"
done
echo "---- gem5 ($OUT/gem5.log) ----"
grep -P "Exiting @|fatal|panic|embed_files|warn: (?!.*(badaddr|DRAM device capacity|legacy stat|Sockets disabled|empty loadable))" \
    "$OUT/gem5.log" | head -20
last=$(grep -E '^Exiting @ .* because m5_(exit|fail) instruction encountered \(code -?[0-9]+\)$' "$OUT/gem5.log" | tail -1)
if [ -z "$last" ]; then
  echo "run.sh: program did not end through an m5 op (gem5 exit status $rc)"; exit 125
fi
code=$(sed -E 's/.*\(code (-?[0-9]+)\)$/\1/' <<<"$last")
exit "$code"
