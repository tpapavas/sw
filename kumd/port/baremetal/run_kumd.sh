#!/usr/bin/env bash
# Run the release build of bare-metal kumd on gem5 with a chosen model and image. It does not build: run `make` first.
#
#   ./run_kumd.sh                    pick a model, then an image, from numbered lists
#   ./run_kumd.sh <model> [<image>]  name them: any part of the file name; a list is shown if several match
#
# Every run keeps its own folder, <workspace>/kumd_runs/baremetal/<model>__<image>/<date>_<time>/, outside this repository:
# output.dimg, gem5.log (the simulator's messages), and what the program printed: simout (stdout) and simerr (stderr), as
# in SE
# Environment: MODELS_DIR (folder with nn_suite/ and test_suite/), GEM5_RISCV_BIN (see platform/sim/run.sh),
# RUNS_DIR (where the results go), MAX_TICKS (gem5 stops a program that has not ended by then; 10^12 = 1 simulated
# second, about 3 minutes of real time), GEM5_FLAGS (extra options for gem5 itself, before the script: e.g.
# GEM5_FLAGS=--debug-flags=NvDlaDeviceSE, which makes the NVDLA print every register access it gets from the CPU)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
WORKSPACE=$(cd "$HERE/../../../../.." && pwd)
MODELS_DIR=${MODELS_DIR:-$WORKSPACE/nvdla_resources/models/nvdla}
OUT=$HERE/../../umd/out-baremetal
RUNS_DIR=${RUNS_DIR:-$WORKSPACE/kumd_runs/baremetal}

die() { echo "run_kumd.sh: $*" >&2; exit 2; }
[ -f "$OUT/port/nvdla_runtime/nvdla_runtime.elf" ] || die "no release build yet: run make (task 'Build kumd bare-metal (release)')"

# what to know before choosing a model: why it cannot finish bare-metal today, or that it is slow (empty: neither)
limits() {
  case ${1##*/} in
    *_CPU.nvdla) ;;
    *_nv_small_*) echo "  [needs a gem5 with the nv_small NVDLA]" ;;      # ours is built with nv_full
    nonet_*) ;;
    lenet*) echo "  [NVDLA: slow, about an hour or more]" ;;
    *) echo "  [needs JPEG]" ;;      # the other networks take .jpg images
  esac
}

# choose <what> <filter> <file>...: the one file whose name contains <filter>, or ask. Sets CHOICE.
choose() {
  local what=$1 filter=$2 f i n
  shift 2
  local match=()
  for f in "$@"; do
    n=$(basename "$f")
    if [[ ${n,,} == *"${filter,,}"* ]]; then match+=("$f"); fi
  done
  [ ${#match[@]} -gt 0 ] || die "no $what matches '$filter'"
  if [ ${#match[@]} -gt 1 ]; then
    echo
    for i in "${!match[@]}"; do
      printf '%3d) %s%s\n' $((i + 1)) "$(basename "${match[$i]}")" "$([ "$what" = model ] && limits "${match[$i]}")"
    done
    read -rp "$what number: " i || die "nothing chosen"
    [[ $i =~ ^[0-9]+$ ]] && ((i >= 1 && i <= ${#match[@]})) || die "no $what number '$i'"
    CHOICE=${match[$((i - 1))]}
  else
    CHOICE=${match[0]}
  fi
}

# models: the quick ones (*_CPU, no NVDLA) first
mapfile -t models < <(find "$MODELS_DIR" -name '*_CPU.nvdla' | sort; find "$MODELS_DIR" -name '*.nvdla' ! -name '*_CPU.nvdla' | sort)
[ ${#models[@]} -gt 0 ] || die "no *.nvdla under $MODELS_DIR (set MODELS_DIR)"
choose model "${1:-}" "${models[@]}"
model=$CHOICE
name=$(basename "$model" .nvdla)

batches=1
[[ $name =~ _batch_([0-9]+)$ ]] && batches=${BASH_REMATCH[1]}

# only the images that fit the model
case $name in
  nonet_*) size=$(basename "$(dirname "$model")")
           images=("$MODELS_DIR/test_suite/NoNet/input_images/$size"/*) ;;
  lenet*)  images=("$MODELS_DIR"/nn_suite/input_images/grayscale/*) ;;
  *)       images=("$MODELS_DIR"/nn_suite/input_images/rgb/*) ;;
esac
if [[ $name == lenet* ]]; then
  # eight_invert.pgm holds one picture, eight_invert_batch_2.pgm two
  fit=()
  for f in "${images[@]}"; do
    case $f in *_batch_"$batches".*) fit+=("$f") ;; *_batch_*) ;; *) [ "$batches" = 1 ] && fit+=("$f") ;; esac
  done
  images=("${fit[@]}")
fi
choose image "${2:-}" "${images[@]}"
image=$CHOICE

run=$RUNS_DIR/${name}__$(basename "${image%.*}")/$(date +%Y-%m-%d_%H-%M-%S)
extra=()
[ "$batches" = 1 ] || extra=(--batches "$batches")
echo "model: $model"
echo "image: $image"
rc=0
# GEM5_FLAGS is split into words on purpose (several options)
# shellcheck disable=SC2086
"$HERE/platform/sim/run.sh" "$HERE" "$run" minor ${GEM5_FLAGS:-} -- --loadable "$model" --image "$image" \
  --l2-size 4MB --embed-spm-size 4MiB --embed-spm-lat 2 --normalize 255.0 --max-ticks "${MAX_TICKS:-10000000000000}" "${extra[@]}" || rc=$?

# Only if kumd printed over the UART (make HOST_PRINT=0): that is one output, in which the port starts every stderr line
# with "[stderr] " (platform/src/gem5_port.c). Split it.
if [ -s "$run/system.platform.terminal" ]; then
  sed '/^\[stderr\] /d' "$run/system.platform.terminal" > "$run/simout"
  sed -n 's/^\[stderr\] //p' "$run/system.platform.terminal" > "$run/simerr"
fi

echo
echo "exit code: $rc"
if [ -f "$run/output.dimg" ]; then echo "output:    $(realpath "$run/output.dimg")"; else echo "output:    none written"; fi
echo "printout:  $(realpath "$run")/{simout,simerr}"
exit $rc
