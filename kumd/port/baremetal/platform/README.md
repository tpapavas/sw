# Bare-metal platform for gem5 RISC-V (`kumd/port/baremetal/platform`)

What any bare-metal program needs to run on gem5's RISC-V full-system HiFive board with no operating system:
start-up, UART, files, build and gem5 scripts, and its own self-tests (`tests/`). It knows nothing about NVDLA's
runtime; what kumd needs on top is in `../runtime/` (see `../README.md`).

The port is SiFive's **freedom-e-sdk** (its Freedom Metal library plus a board description), **unchanged**, with our
additions kept in this folder. It is "bare-metal": the program is the only software on the simulated machine.

## Quick start

```bash
# once, in the nvdla_quantization repo: pinned RISC-V GCC + SiFive SDK -> <workspace>/tools (not in git)
make tools
# in NVDLA/sw/kumd/port/baremetal:
make                                                         # kumd, optimised; DEBUG=1 for -O0
make check GEM5_RISCV_BIN=<path to a RISC-V gem5.opt>        # self-tests of this folder
```

`check` does three things:
1. builds the demo programs;
2. runs each one on gem5 (MinorCPU) and checks its exit code;
3. runs the file test (`tests/fileio`), whose program gem5 builds when it starts.

Each run's output goes to `kumd/umd/out-baremetal-tests/m5out_minor_<name>/`:
- `system.platform.terminal`: everything the program printed over the UART (with `HOST_PRINT=1`: `simout` and `simerr`);
- `gem5.log`: gem5's own messages. Its last line says how the program ended, e.g.
  `Exiting @ tick … because m5_exit instruction encountered (code 0)`.

## What is SiFive's, what is ours

| part | from | role |
|---|---|---|
| `freedom-metal` (`libmetal.a`, `libmetal-gloss.a`) | SDK, unchanged | start-up code (stack, `.bss`, C library init), interrupt handling (CPU, CLINT timer, PLIC), the system calls newlib's `printf`/`malloc`/`exit` need |
| `bsp/qemu-sifive-u54` | SDK, unchanged | board description: addresses, interrupt numbers, linker script. It is the SDK board closest to gem5's HiFive (below). |
| `src/gem5_port.c` | ours | overrides where gem5's board or Metal differs (table below) |
| `src/uart8250.c`, `include/uart8250.h` | ours | gem5's 8250 UART at `0x10000000` (PLIC source 10) |
| `include/m5ops.h` | ours | m5 ops: special instructions that stop gem5 (`m5_exit`, `m5_fail`), dump stats, or write a host file (`m5_write_file`) |
| `src/memfs.c`, `include/memfs.h`, `no_files.c` | ours | files: `fopen`/`open`/`ifstream` of files linked into the program, writes sent to the host (section "Files" below) |
| `baremetal.mk` | ours | how a program is built: the one place with paths and compiler flags |
| `sim/baremetal.py`, `sim/run.sh` | ours | the gem5 side: builds the program and runs it. The machine itself (CPU, caches, memory map) is `configs/example/riscv/baremetal_RTL.py` in the gem5 repo; its header compares it with the SE setup |
| `sim/embed_files.py` | ours | before the simulation starts: writes `files.c` for `--loadable`, `--image`, `--file` and runs `make` |
| `tests/demo/` | ours | demo and self-test: printf, malloc, time, a timer interrupt, 3 PLIC interrupts |
| `tests/fileio/` | ours | self-test of the files support with the LeNet5 loadable and a PGM image |

Overrides in `src/gem5_port.c`. Each replaces one Metal function; no SDK file is edited:

| function | Metal does | we do, because |
|---|---|---|
| `metal_tty_putc` | SiFive UART at `0x10013000` | 8250 UART at `0x10000000`: gem5 has that one |
| `metal_shutdown` | SiFive test device at `0x100000` | `m5_exit` / `m5_fail(code)`: stops gem5 with the exit code |
| `_gettimeofday` | divides the CPU cycle counter by the timer rate, so `time()` runs 100× too fast | timer (`mtime`) ÷ timer rate |
| `_write` | returns 0 instead of the length, so newlib drops output (bug in the Metal version the SDK pins, fixed upstream in PR #432) | the upstream fix; `stderr` goes to the UART too, and fds ≥ 3 go to memfs |

`src/memfs.c` also replaces Metal's `_open`, `_read`, `_lseek`, `_fstat`, `_close` (which always fail) the same way.

Metal's `clock_gettime` needs no override, only the board's timer rate: `baremetal.mk` builds Metal with
`-DMTIME_RATE_HZ_DEF=10000000` (its default, 32768 Hz, makes times about 300× too large).

**How the overrides win.** `baremetal.mk` puts our object files directly on the link line, and the linker always takes
object files whole. From the SDK libraries it then takes only what is still missing, so Metal's `tty.c`,
`shutdown.c`, `sys_gettimeofday.c`, `sys_write.c` and the file stubs are never linked. Every `src/*.c` is linked into
every program. The link map (`<elf>.map`) shows this.

## The gem5 machine

It is described in the gem5 repo, `configs/example/riscv/baremetal_RTL.py`, next to the team's SE configs, and follows
them: CPU, L1/L2 caches, DRAM type, the NVDLA and the memory shared with it. The header of that file lists what is the
same as in SE and what is not. Its options (`--l2-size`, `--ddr-type`, `--embed-spm-size`, ...) are given after `--` in
`run.sh`. The NVDLA is always there; it is simulated only from a program's first register read on.

## gem5 vs the board description

`qemu-sifive-u54` has the same layout as gem5's HiFive:
- 1 hart;
- RAM at `0x80000000`;
- CLINT at `0x2000000`;
- PLIC at `0xC000000`, context 0 = hart 0 machine mode.

Two values differ. `sim/run.sh` sets **gem5** to match the board description, rather than changing the SDK:

| | board description | gem5 default | `sim/run.sh` passes |
|---|---|---|---|
| timer rate (`mtime`) | 10 MHz | 1 MHz (`RiscvRTC`); the HiFive device tree says 10 MHz | `--rtc-freq 10MHz` |
| PLIC sources | 54 | 21 (`attachPlic`: highest id in use + 1) | `--plic-sources 54` |

## Building a program

Each program has a folder with a small Makefile. This is all of `tests/fileio/Makefile`:

```make
APP  := fileio
SRCS := main.c main_cxx.cpp
include ../../baremetal.mk
```

| command | result |
|---|---|
| `make` | `kumd/umd/out-baremetal-tests/release/<APP>/<APP>.elf` (`-O2`) |
| `make DEBUG=1` | `kumd/umd/out-baremetal-tests/debug/<APP>/<APP>.elf` (`-O0`) |
| `make HOST_PRINT=1` | prints with one m5 op per call straight into the host files `simout` and `simerr`, in a `-hostprint` build folder. The UART costs about 600 cycles per character, which is very slow once the NVDLA is simulated. kumd uses this by default; the self-tests use the UART |
| `make V=1` | also prints the full commands |
| `make clean` | removes the build folder; needed after changing the compiler or the SDK |

One `make` compiles Metal, our files and the program. Changed sources and headers are rebuilt, and a change in
`baremetal.mk` rebuilds everything. `SRCS` may point anywhere (for kumd: at its sources, unedited), and `APP_CPPFLAGS`
adds include paths and defines for the program only. kumd itself is built by `Makefile`: it compiles kumd with kumd's own
Makefiles and hands the objects to `baremetal.mk` as `APP_LIBS` (with `SRCS` empty).

Interrupts use Metal's API, as in `tests/demo/main.c` and the SDK's own examples:
1. get the PLIC controller;
2. `metal_interrupt_register_handler(plic, <source id>, isr, data)`;
3. set the priority;
4. enable the source.

## Files (loadable, images, output)

There is no file system on bare metal, so input files are **linked into the program** when gem5 starts:

```bash
platform/sim/run.sh <program folder> out/run minor -- --loadable /path/to/model.nvdla --image /path/to/image.jpg
```

1. `run.sh` passes the folder to `sim/baremetal.py` as `--app`. `--loadable` and `--image` (the same names as in the
   SE configs `configs/example/*/se_RTL.py`) and `--file HOST_PATH[:NAME]` (any number) name the input files.
   The runtime's other options (`--normalize`, `--mean`, `--rawdump`, `--dlas`, `--batches`, `--sched`, `--arch`) are
   options of `baremetal.py` too. The ones listed in `RUNTIME_ARGS` there become the arguments of `main`
   (`--loadable NAME --image NAME --normalize 255.0 ...`, as in SE; `src/args.c`). A program that ignores its
   arguments does not notice.
2. Before simulating, `sim/embed_files.py`:
   - writes `<outdir>/files.c`: one array per file filled with C23 `#embed "<host path>"`, plus the table
     `memfs_files[]`;
   - runs `make -C <folder> ELF=<outdir>/app.elf FILE_TABLE=<outdir>/files.c` (log: `<outdir>/build.log`);
3. gem5 runs `<outdir>/app.elf`. The program is compiled only if its sources changed; the link is always redone.
4. In the program, `fopen("NAME")` (default NAME = the file's basename) works, and so do `open`, `std::ifstream`,
   and libjpeg. A path is matched on its last part too, so `fopen("/any/dir/model.nvdla")` finds `model.nvdla`.
   The data is read straight from the ELF image; nothing is copied at start-up.
5. A file opened for **writing** is kept in RAM and, on `fclose`/`close`, sent to the host as
   `<outdir>/<basename>` with the `m5_write_file` op. That is a gem5 pseudo-instruction like `m5_exit`, not
   semihosting. If the program never closes the file, nothing is written.

Without files, `no_files.c` (an empty table) is linked instead, and every file open fails with `ENOENT`.
`--binary <elf>` (`run.sh` with an ELF instead of a folder) runs a ready-made ELF as it is.

Not supported: `O_RDWR`, `O_APPEND`, more than 16 files open at once, directories. stdout and stderr both go to
the UART; stdin does not work.

## Debugging the guest program

Add `--debug` next to `--app` (with `run.sh`: after `--`), or `make DEBUG=1` by hand: Metal, our files and the
program are compiled with `-O0` instead of `-O2`. With `-O2`, lines jump around, small functions are merged into
their callers and variables are often `<optimized out>`. Don't use the debug build for timing. newlib is prebuilt and
stays optimized.

`sim/baremetal.py --wait-gdb` (with gem5's `--listener-mode=on`) holds the program at `0x80000000` until a gdb
attaches to port 7000. Use the toolchain's `riscv-none-elf-gdb` (16.3). Our older gdb-multiarch (14.2) fails with
"PC not saved" on a stack walk through newlib's `printf` code, and VS Code ends the session on that. Load symbols from the ELF
that gem5 runs: with `--app`, that is `<outdir>/app.elf`. Limit gdb to DRAM
(`mem 0x80000000 0x90000000 rw`, `set mem inaccessible-by-default on`): gem5's GDB stub stops gem5 when gdb reads an
unmapped address.

## CPU model

`sim/run.sh` uses **MinorCPU** by default. Our gem5 fork attaches NVDLA to MinorCPU (`src/cpu/minor/cpu.hh`:
`startAccel`, `NvDlaReadReg`, …), so kumd will run on it. `timing` (TimingSimpleCPU) is accepted as a third argument,
only to cross-check that a result doesn't depend on the CPU model.

## Versions tested

| | version |
|---|---|
| RISC-V GCC | xPack riscv-none-elf-gcc 15.2.0-1 |
| freedom-e-sdk | 4518a22 (2024-07-01), with its pinned freedom-metal 1cec4a2 (2021-08) |
| gem5 | tpapavas/gem5 branch `nvdla-dev-uci-riscv` at ec1136b, plus our `configs/example/riscv/baremetal_RTL.py` (the machine) |

Pins are in `scripts/setup/fetch_baremetal_tools.sh` in the nvdla_quantization repo.

Result of `make check` (2026-12-20, on the machine with caches; fileio uses the LeNet5 fp16 nv_full loadable and `eight_invert.pgm`):

| run | expected | result | ended at tick |
|---|---|---|---|
| demo | exit code 0 (PASS) | ✓ | 7,236,665,000 |
| demo_negative | exit code 1 (PLIC test FAILs on purpose) | ✓ | 8,266,285,000 |
| timer-interrupt | exit code 0 | ✓ | 25,761,000 |
| fileio (all files) | exit code 0, copies equal (`cmp`) | ✓ | 31,724,834,000 |
| fileio_no_pgm | exit code 1 (pgm not passed) | ✓ | 31,033,755,000 |
| fileio_no_files | exit code 1 | ✓ | 151,140,000 |

End ticks change with the machine's options and with where code lands in memory; the exit codes are what counts.
