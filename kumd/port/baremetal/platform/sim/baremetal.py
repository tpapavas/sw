# gem5 config: builds a bare-metal program, then runs it on the team's bare-metal RISC-V machine.
# Normally started through sim/run.sh, which adds the board-match options.
#
#   gem5.opt baremetal.py --app <program folder> [--debug] [--loadable X.nvdla] [--image IMG] [--file P[:NAME]]
#   gem5.opt baremetal.py --binary demo.elf
#   plus: [--max-ticks N] [options of the machine, e.g. --l2-size 4MB, --cpu minor|timing]
#         [--wait-gdb]     (with gem5 --listener-mode=on: wait for gdb on port 7000)
#
# The machine (CPU, caches, memory map, devices) is in the gem5 repository, next to the team's SE configs:
# configs/example/riscv/baremetal_RTL.py. Its header says how it compares with SE. It is taken from the gem5 that runs
# this file. No semihosting: the program talks to the simulator only through the UART and m5 ops.
#
# --app: a folder with a program's Makefile (baremetal.mk). Before the simulation starts, embed_files.py builds
# it into <outdir>/app.elf, which then runs. --debug builds it without optimization.
# --loadable, --image, --file: give the program host files (needs --app). --loadable and --image have the same
# names as in the SE configs (configs/example/*/se_RTL.py); --file is for any other file. They are linked into
# app.elf; the program opens them by NAME (default: the file's basename; a full host path also works, only its
# last part is compared). See include/memfs.h.
# Options for the program itself (the NVDLA runtime): they are options of this config, with the names of the runtime's
# own, listed in RUNTIME_ARGS below. Those that are given become the arguments of main() (src/args.c), as in SE.
# --binary: run a ready-made ELF as it is.
import argparse
import os
import sys

import m5
from m5.objects import *

# <gem5>/build/RISCV/gem5.opt -> <gem5>/configs/example/riscv
GEM5_ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.realpath("/proc/self/exe"))))
MACHINE_DIR = os.path.join(GEM5_ROOT, "configs", "example", "riscv")
if not os.path.isfile(os.path.join(MACHINE_DIR, "baremetal_RTL.py")):
    sys.exit(f"baremetal.py: no baremetal_RTL.py in {MACHINE_DIR}: this gem5 does not have the bare-metal machine")
sys.path.insert(1, MACHINE_DIR)
import baremetal_RTL

parser = argparse.ArgumentParser()
baremetal_RTL.addOptions(parser)
program = parser.add_mutually_exclusive_group(required=True)
program.add_argument("--app", help="program folder to build and run (see baremetal.mk)")
program.add_argument("--binary", help="ready-made bare-metal ELF to run")
parser.add_argument("--debug", action="store_true", help="with --app: build with -O0")
parser.add_argument("--max-ticks", type=int, default=10**12,
                    help="safety limit (default 1 s simulated)")
parser.add_argument("--loadable", default=None, metavar="HOST_PATH[:NAME]",
                    help="NVDLA loadable to link into the program")
parser.add_argument("--image", default=None, metavar="HOST_PATH[:NAME]",
                    help="input image to link into the program")
parser.add_argument("--file", action="append", default=[],
                    metavar="HOST_PATH[:NAME]",
                    help="link this host file into the program (repeatable)")
# The runtime's options (NVDLA/sw/kumd/umd/apps/runtime/main.cpp). Only the ones in RUNTIME_ARGS reach the program.
# --dlas is one of them too; it comes from baremetal_RTL.addOptions, as the machine needs the number as well.
parser.add_argument("--normalize", default=None, help="runtime: normalize value for the input image")
parser.add_argument("--mean", default=None, help="runtime: comma separated mean values for the input image")
parser.add_argument("--rawdump", action="store_true", help="runtime: dump raw dimg data")
parser.add_argument("--batches", type=int, default=None, help="runtime: number of model batches (inputs)")
parser.add_argument("--sched", default=None, help="runtime: multi-dla scheduler (naive/batch/stage)")
parser.add_argument("--arch", default=None, help="runtime: dla architecture (nv_full/nv_small)")
parser.add_argument("--wait-gdb", action="store_true",
                    help="don't start the program until a debugger attaches "
                         "to gem5's GDB port (7000; needs --listener-mode=on)")
args = parser.parse_args()

# The options that become arguments of the program's main(), in this order. --loadable and --image are given to the
# program by the name it opens the file by (the embedded file's name); the others as they are, if given.
RUNTIME_ARGS = ["loadable", "image", "normalize", "mean", "rawdump", "dlas", "batches", "sched", "arch"]


def runtime_args(embed_files):
    """The words for main() from RUNTIME_ARGS: ["--loadable", "x.nvdla", "--normalize", "255.0", ...]."""
    words = []
    for name in RUNTIME_ARGS:
        value = getattr(args, name)
        if value is None or value is False:
            continue
        words.append("--" + name)
        if name in ("loadable", "image"):
            value = embed_files.parse_file_specs([value])[0][1]
        if value is not True:               # a flag such as --rawdump has no value
            words.append(str(value))
    return words

# ---- the program: build it before anything is simulated ----
binary = args.binary
files = [f for f in (args.loadable, args.image) if f] + args.file
if args.app:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import embed_files

    # main()'s arguments, one per line in the file args.txt (src/args.c reads it)
    words = runtime_args(embed_files)
    if words:
        args_txt = os.path.join(m5.options.outdir, "args.txt")
        with open(args_txt, "w") as f:
            f.write("\n".join(words) + "\n")
        files.append(args_txt)
    binary = embed_files.build(args.app, files, m5.options.outdir, args.debug)
elif files or args.debug or any(getattr(args, n) not in (None, False) for n in RUNTIME_ARGS):
    parser.error("--loadable, --image, --file, the runtime options and --debug need --app, not --binary")

system = baremetal_RTL.build_system(args)

# ---- the program ----
system.workload = RiscvBareMetal(bootloader=binary)
system.workload.wait_for_remote_gdb = args.wait_gdb

root = Root(full_system=True, system=system)
m5.instantiate()
ev = m5.simulate(args.max_ticks)
print(f"Exiting @ tick {m5.curTick()} because {ev.getCause()} "
      f"(code {ev.getCode()})")
