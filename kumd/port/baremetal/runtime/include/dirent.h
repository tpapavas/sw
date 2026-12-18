/* Stand-in for <dirent.h> (reading folders), for the bare-metal build only. Declarations, no code.
 *
 * Why it is needed
 *   The RISC-V toolchain has a <dirent.h>, but on a bare-metal target it includes a <sys/dirent.h> whose only content is
 *   #error "<dirent.h> not supported".
 *   kumd includes it from nvdla_os_inf.h, which almost every runtime file
 *   includes (NvDlaDirType holds a DIR pointer), so none of them would compile.
 *
 * Why this is a copy of a name the toolchain already has, and why it sits in its own folder
 *   This is the one stand-in with the same name as a header newlib ships. It only works because the compiler looks in
 *   the -I folders before its own: kumd's compile has -I runtime/include, so it finds this file first.
 *   The platform's code (platform/src, the SDK) is compiled without that -I and must keep newlib's real <dirent.h>,
 *   so this file cannot sit in platform/include, which that compile does see. See runtime/README.md.
 *
 * What it provides: only what kumd's runtime uses
 *   DIR              an opaque type; kumd only keeps a pointer to it
 *   struct dirent    with d_name only, the one member NvDlaReaddir reads
 *   opendir()        used by NvDlaOpendir  (umd/port/linux/nvdla_os.c)
 *   readdir()        used by NvDlaReaddir
 *   closedir()       used by NvDlaClosedir
 *   Nothing else from the standard header (rewinddir, seekdir, telldir, d_ino, d_type, ...). If kumd starts using
 *   one, the build fails here and it can be added.
 *
 * What it does not provide: the functions themselves
 *   No library in the toolchain or the SDK defines these three, so we do, in runtime/src/dirent.c. Bare-metal there are
 *   no folders, only the files linked into the program (memfs), so they print their name and fail.
 *
 * Effect of failing stubs (read from the code, not yet run)
 *   opendir     the runtime reaches it only through NvDlaStat, which main.cpp uses to check that the input paths
 *               exist. NvDlaStat tries the path as a file first and only then as a folder. A failed opendir does
 *               not make it return an error.
 *   readdir     nothing in the runtime calls NvDlaReaddir (the compiler does, and it is not built here).
 *   closedir    only called for a folder that was opened, so never.
 */
#ifndef KUMD_BAREMETAL_DIRENT_H
#define KUMD_BAREMETAL_DIRENT_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct kumd_dir DIR; /* never defined: only pointers to it are used */

struct dirent {
    char d_name[256]; /* the only member kumd reads */
};

DIR *opendir(const char *path);
struct dirent *readdir(DIR *dir);
int closedir(DIR *dir);

#ifdef __cplusplus
}
#endif

#endif
