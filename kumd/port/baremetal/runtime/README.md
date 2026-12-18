# runtime/: what kumd needs and bare-metal lacks

kumd was written for Linux. Its sources `#include` headers and call functions that the bare-metal toolchain (newlib)
does not have. This folder fills those gaps so kumd compiles and links unchanged:

- `include/`: stand-in headers, used for **kumd's compile only**;
- `src/`: stub functions behind them (and for pthread and libjpeg). Threads do not work, so kumd is built without its
  emulator thread (`NO_THREADS=1` in `../Makefile`).

## The headers

| file | situation |
|---|---|
| `dirent.h` | newlib has a `<dirent.h>`, but on bare-metal it ends in `#error "<dirent.h> not supported"`. **Same name as the toolchain's: this one hides it.** |
| `error.h`, `sys/mman.h`, `sys/ioctl.h`, `sys/ioccom.h`, `linux/ioctl.h`, `linux/types.h` | newlib has no such header. kumd includes it, so a file must exist. |
| `compat.h` | not a header kumd includes: Linux's `lseek64`, `fstat64`, ... mapped to the ordinary names. Pulled in with `-include`. |

Each file starts with a comment saying what the real header is for, what we provide (only what kumd uses) and why that
is enough. The code behind the declarations is in `src/`.

## Why this is a separate folder (and not part of `platform/`)

The compiler looks in the `-I` folders **before** its own headers. A header here with the name of a toolchain header
therefore hides the real one for every source compiled with that `-I`.

There are two compiles, with different needs:

| compile | what it builds | flag | sees these stand-ins? |
|---|---|---|---|
| kumd's Makefile (`../Makefile`) | kumd's own sources, and `src/*.c` here | `-I runtime/include` | **yes**, it needs them |
| `platform/baremetal.mk` | the SDK (Freedom Metal), `platform/src/*.c`, the tests | `-I platform/include` | **no**, it needs newlib's real headers |

If `dirent.h` lay in `platform/include/`, the SDK and `platform/src` would get our reduced `<dirent.h>` instead of
newlib's. The sources are split for the same reason: `baremetal.mk` compiles every `platform/src/*.c` with the SDK's
flags, while `src/*.c` here is compiled with kumd's flags and handed over as ready-made objects.

## Rules for new files

- Add a stand-in only when the build fails on a missing header or name, and only what kumd uses (so the next missing
  piece shows up as a build error, not as silent behaviour).
- Say in the comment what the real thing is for and why the reduced one is enough.
- If it has the same name as a toolchain header, say so (as `dirent.h` does).
- Never put one in `platform/include/`: that is for the platform's own headers.
