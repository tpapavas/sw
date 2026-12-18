# gem5 config: RISC-V full-system bare-metal on the HiFive platform.
# Normally started through sim/run.sh, which adds the board-match options.
#
#   gem5.opt baremetal.py --app <program folder> [--debug] [--loadable X.nvdla] [--image IMG] [--file P[:NAME]]
#   gem5.opt baremetal.py --binary demo.elf
#   plus: [--cpu minor|timing] [--max-ticks N]
#         [--wait-gdb]     (with gem5 --listener-mode=on: wait for gdb on port 7000)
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
#
# What is in the system (addresses match the SDK's qemu-sifive-u54 board
# description and include/uart8250.h):
#   CPU: Minor by default (the CPU model our gem5 fork attaches NVDLA to;
#        timing = TimingSimpleCPU, only for cross-checks), no caches
#   DRAM 256 MiB at 0x80000000           <- program loaded here
#   HiFive platform (gem5 src/dev/riscv/HiFive.py):
#     CLINT 0x02000000  timer; mtime ticked by RiscvRTC (--rtc-freq)
#     PLIC  0x0C000000  interrupt controller; UART = source 10
#     UART  0x10000000  8250; output -> m5out/system.platform.terminal
#   No semihosting: the program talks to the simulator only through the UART
#   and m5 ops.
# Wiring follows configs/example/riscv/fs_linux.py:195-233 (without disk).
import argparse
import os
import sys

import m5
from m5.objects import *

parser = argparse.ArgumentParser()
program = parser.add_mutually_exclusive_group(required=True)
program.add_argument("--app", help="program folder to build and run (see baremetal.mk)")
program.add_argument("--binary", help="ready-made bare-metal ELF to run")
parser.add_argument("--debug", action="store_true", help="with --app: build with -O0")
parser.add_argument("--cpu", choices=["minor", "timing"], default="minor")
parser.add_argument("--max-ticks", type=int, default=10**12,
                    help="safety limit (default 1 s simulated)")
# The SDK build uses SiFive's qemu-sifive-u54 board description unchanged.
# It says the timer counts at 10 MHz and the PLIC has 54 sources, so for SDK
# programs run.sh passes --rtc-freq 10MHz --plic-sources 54 and gem5 matches
# the board description (instead of editing the description).
parser.add_argument("--rtc-freq", default="100MHz",
                    help="CLINT mtime rate (RiscvRTC frequency)")
parser.add_argument("--plic-sources", type=int, default=0,
                    help="PLIC n_src; 0 = what HiFive.attachPlic() computes")
parser.add_argument("--loadable", default=None, metavar="HOST_PATH[:NAME]",
                    help="NVDLA loadable to link into the program")
parser.add_argument("--image", default=None, metavar="HOST_PATH[:NAME]",
                    help="input image to link into the program")
parser.add_argument("--file", action="append", default=[],
                    metavar="HOST_PATH[:NAME]",
                    help="link this host file into the program (repeatable)")
parser.add_argument("--dram", action="append", default=[],
                    metavar="BASE:SIZE",
                    help="more memory besides the 256 MiB at 0x80000000 "
                         "(repeatable), e.g. 0x20000000:240MiB")
# The runtime's options (NVDLA/sw/kumd/umd/apps/runtime/main.cpp). Only the ones in RUNTIME_ARGS reach the program.
parser.add_argument("--normalize", default=None, help="runtime: normalize value for the input image")
parser.add_argument("--mean", default=None, help="runtime: comma separated mean values for the input image")
parser.add_argument("--rawdump", action="store_true", help="runtime: dump raw dimg data")
parser.add_argument("--dlas", type=int, default=None, help="runtime: number of DLA devices")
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

system = System()
system.voltage_domain = VoltageDomain(voltage="1.0V")
system.clk_domain = SrcClockDomain(clock="1GHz",
                                   voltage_domain=system.voltage_domain)
system.mem_mode = "timing"
system.mem_ranges = [AddrRange(0x80000000, size="256MiB")]
for spec in args.dram:
    base, size = spec.split(":")
    system.mem_ranges.append(AddrRange(int(base, 0), size=size))

# ---- CPU ----
system.cpu = RiscvMinorCPU() if args.cpu == "minor" else RiscvTimingSimpleCPU()
system.cpu.createInterruptController()
system.cpu.createThreads()

# ---- buses: membus (CPU, DRAM, CLINT, PLIC) and iobus (UART) via a bridge ----
system.membus = SystemXBar()
# MinorCPU issues wrong-path loads (e.g. through a NULL pointer behind a
# not-yet-resolved branch). Without a default responder the bus stops gem5
# with a fatal error on the unmapped address; with it, the access gets an
# error reply and the wrong-path instruction is squashed.
system.membus.badaddr_responder = BadAddr(warn_access="warn")
system.membus.default = system.membus.badaddr_responder.pio
system.system_port = system.membus.cpu_side_ports
system.cpu.icache_port = system.membus.cpu_side_ports
system.cpu.dcache_port = system.membus.cpu_side_ports
system.cpu.mmu.itb.walker.port = system.membus.cpu_side_ports
system.cpu.mmu.dtb.walker.port = system.membus.cpu_side_ports

system.iobus = IOXBar()

system.mem_ctrls = [MemCtrl(dram=DDR4_2400_8x8(range=r))
                    for r in system.mem_ranges]
for ctrl in system.mem_ctrls:
    ctrl.port = system.membus.mem_side_ports

# ---- HiFive platform ----
system.platform = HiFive()
system.platform.rtc = RiscvRTC(frequency=Frequency(args.rtc_freq))  # mtime rate
system.platform.clint.int_pin = system.platform.rtc.int_pin
system.platform.pci_host.pio = system.iobus.mem_side_ports

system.bridge = Bridge(delay="50ns")
system.bridge.mem_side_port = system.iobus.cpu_side_ports
system.bridge.cpu_side_port = system.membus.mem_side_ports
system.bridge.ranges = system.platform._off_chip_ranges()

system.platform.attachOnChipIO(system.membus)   # CLINT, PLIC
system.platform.attachOffChipIO(system.iobus)   # UART
system.platform.attachPlic()                    # PLIC n_src from used ids
if args.plic_sources:
    system.platform.plic.n_src = args.plic_sources
system.platform.setNumCores(1)                  # 2 PLIC contexts: M and S

# ---- the program ----
system.workload = RiscvBareMetal(bootloader=binary)
system.workload.wait_for_remote_gdb = args.wait_gdb

root = Root(full_system=True, system=system)
m5.instantiate()
ev = m5.simulate(args.max_ticks)
print(f"Exiting @ tick {m5.curTick()} because {ev.getCause()} "
      f"(code {ev.getCode()})")
