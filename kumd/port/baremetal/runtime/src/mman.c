/* The code behind runtime/include/sys/mman.h. Bare-metal nothing is ever mapped. */
#include <sys/mman.h>
#include <errno.h>
#include <stdio.h>

/* Not expected to be called (see the header). It says so and fails if it is. */
void *mmap(void *addr, size_t len, int prot, int flags, int fd, off_t offset)
{
    (void)addr;
    (void)prot;
    (void)flags;
    (void)fd;
    (void)offset;
    printf("[kumd stub] mmap(%lu bytes): nothing to map bare-metal\n", (unsigned long)len);
    errno = ENOSYS;
    return MAP_FAILED;
}

/* Returns success: it runs when the runtime frees its buffers, and NvDlaFreeMem reports an error otherwise. There is
 * nothing to release, the buffers come from a fixed memory region (staticAlloc in Runtime.cpp). */
int munmap(void *addr, size_t len)
{
    (void)addr;
    (void)len;
    return 0;
}
