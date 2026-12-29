# kumd bare-metal (gem5 RISC-V)

kumd, the NVDLA runtime, running with no operating system.

| folder | what it is | about NVDLA's runtime? |
|---|---|---|
| `platform/` | what any bare-metal program needs on gem5: start-up, UART, files, link rules (`baremetal.mk`), gem5 config and run scripts (`sim/`), self-tests (`tests/`) | no: see `platform/README.md` |
| `runtime/` | what kumd needs and bare-metal lacks: stand-in headers for Linux (`include/`) and stub functions (`src/`) | yes: see `runtime/README.md` |

`Makefile` joins them: it builds kumd with kumd's own Makefiles plus `runtime/`, then links with `platform/`.

```bash
make            # -> ../../umd/out-baremetal/port/nvdla_runtime/nvdla_runtime.elf   (also DEBUG=1, DUMP=1)
make check      # platform self-tests on gem5 (GEM5_RISCV_BIN=<a RISC-V gem5.opt>)
```

kumd's own `../linux/` is part of the build too. Despite its name it is not Linux code any more: it connects the firmware
(`../../firmware/`) to the system it runs on. The few places where bare-metal differs are `#ifdef`s there, e.g. the NVDLA
register access in `nvdla_core_callbacks.c` (`NVDLA_MMIO`: loads and stores instead of m5 ops; `make MMIO=0` for m5 ops).

A missing function or header goes in `runtime/` if only kumd needs it, and in `platform/` if any program would.

To run the release build with a chosen model and image: `make`, then `./run_kumd.sh`. Each run keeps its results in
`<workspace>/kumd_runs/baremetal/<model>__<image>/<date>_<time>/`.
