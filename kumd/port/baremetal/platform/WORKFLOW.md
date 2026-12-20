# Bare-metal workflow: SDK to simulation with input files

A C/C++ program runs on gem5 RISC-V with no operating system, so there is no file system. Input files are therefore
linked into the program when gem5 starts. Details: [README.md](README.md).

```mermaid
flowchart TD
    A["program folder<br/>Makefile includes baremetal.mk"] --> D["gem5 starts: baremetal.py --app<br/>--loadable --image --file"]
    D -->|embed_files.py writes| E["outdir/files.c"]
    E -->|make| F["outdir/app.elf<br/>SDK + our overrides + program + files"]
    F --> G["gem5 runs it"]
```

1. **Tools (once):** `make tools` (in the nvdla_quantization repo) fetches the RISC-V compiler and SiFive's SDK (library "Metal" + board description).
2. **Program:** its folder has a small Makefile with `APP`, `SRCS` and `include ../../baremetal.mk`. `make` there builds
   it, without files; [baremetal.mk](baremetal.mk) holds all paths and flags.
3. **Overrides:** every file in `src/` is linked into every program. The linker takes our objects whole and takes
   from Metal's libraries only what is still missing, so our versions replace Metal's. No SDK edits.
4. **Run:**
   ```bash
   platform/sim/run.sh <program folder> out/run minor -- --loadable model.nvdla --image input.pgm
   ```
   Before simulating, [sim/embed_files.py](sim/embed_files.py) writes `out/run/files.c`:
   ```c
   static const unsigned char file0[] = {
   #embed "/abs/path/model.nvdla"      /* C23: the compiler pastes the file's bytes here */
   };
   const struct memfs_file memfs_files[] = { { "model.nvdla", file0, sizeof file0 } };
   ```
   and runs `make` with it into `out/run/app.elf`, which gem5 runs on the machine described in the gem5 repo
   (`configs/example/riscv/baremetal_RTL.py`). A new model needs only a new run.
5. **In the program:** `fopen("model.nvdla")` works unchanged. A file you write reaches `out/run/<name>` when you
   close it. `printf` goes to `out/run/system.platform.terminal`
   (kumd: `simout` and `simerr`, see `HOST_PRINT` in README.md).

**Debug:** add `--debug` after `--` for a `-O0` build; step with gdb on `out/run/app.elf`.

**Test it:** `tests/fileio/check.sh` (needs `GEM5_RISCV_BIN`). Expect `fileio check: OK`.
`files.c` and `build.log` are in `kumd/umd/out-baremetal-tests/m5out_minor_fileio/`.

**Still needed for kumd:** its program folder, a bare-metal `nvdla_os.c` (newlib has no `lseek64`) and a way to pass
`main` its arguments.
