#!/usr/bin/env bash
# Run the release build of bare-metal kumd on gem5 with a chosen model and image. It does not build: run `make` first.
#
#   ./run_kumd.sh                    pick a model, then an image, from numbered lists
#   ./run_kumd.sh <model> [<image>]  name them: any part of the file name; a list is shown if several match
#
# Every run keeps its own folder, <workspace>/kumd_runs/<model>__<image>/<date>_<time>/, outside this repository:
# output.dimg, system.platform.terminal, gem5.log
# Environment: MODELS_DIR (folder with nn_suite/ and test_suite/), GEM5_RISCV_BIN (a RISC-V gem5.opt),
# RUNS_DIR (where the results go)
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
WORKSPACE=$(cd "$HERE/../../../../.." && pwd)
MODELS_DIR=${MODELS_DIR:-$WORKSPACE/nvdla_resources/models/nvdla}
export GEM5_RISCV_BIN=${GEM5_RISCV_BIN:-$WORKSPACE/tasks/13_riscv_gem5_build/gem5-riscv/build/RISCV/gem5.opt}
OUT=$HERE/../../umd/out-baremetal
RUNS_DIR=${RUNS_DIR:-$WORKSPACE/kumd_runs}

die() { echo "run_kumd.sh: $*" >&2; exit 2; }
[ -f "$OUT/port/nvdla_runtime/nvdla_runtime.elf" ] || die "no release build yet: run make (task 'Build kumd bare-metal (release)')"

# why a model cannot finish bare-metal today (empty: it can)
limits() {
  case $1 in
    *_CPU.nvdla) ;;
    *nonet* | *lenet*) echo "  [needs NVDLA]" ;;
    *) echo "  [needs NVDLA and JPEG]" ;;      # the other networks take .jpg images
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

# models: the ones that run today (*_CPU) first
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
"$HERE/platform/sim/run.sh" "$HERE" "$run" minor -- --loadable "$model" --image "$image" \
  --dram 0x20000000:240MiB --normalize 255.0 "${extra[@]}" || rc=$?

echo
echo "exit code: $rc"
if [ -f "$run/output.dimg" ]; then echo "output:    $(realpath "$run/output.dimg")"; else echo "output:    none written"; fi
echo "printout:  $(realpath "$run")/system.platform.terminal"
exit $rc
