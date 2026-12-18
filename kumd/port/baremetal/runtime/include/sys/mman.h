/* Stand-in for <sys/mman.h> (memory mapping), for the bare-metal build only.
 *
 * What the real header is for
 *   With Linux, mmap() makes a buffer of the kernel driver visible in the program's memory and munmap() releases
 *   it. Bare-metal there is one address space: the program reaches every buffer directly, so there is nothing to map.
 *
 * What it provides: only what kumd's umd/port/linux/nvdla.c uses
 *   mmap()      in nvdla_mem_map(), whose only caller is commented out: never runs
 *   munmap()    in NvDlaFreeMem(), which runs when the runtime unloads a network
 *   PROT_READ, PROT_WRITE, MAP_SHARED, MAP_FAILED    the values mmap() takes and returns
 *
 * The functions are in runtime/src/mman.c.
 */
#ifndef KUMD_BAREMETAL_SYS_MMAN_H
#define KUMD_BAREMETAL_SYS_MMAN_H

#include <stddef.h>
#include <sys/types.h>

#define PROT_READ  1
#define PROT_WRITE 2
#define MAP_SHARED 1
#define MAP_FAILED ((void *)-1)

#ifdef __cplusplus
extern "C" {
#endif

void *mmap(void *addr, size_t len, int prot, int flags, int fd, off_t offset);
int munmap(void *addr, size_t len);

#ifdef __cplusplus
}
#endif

#endif
