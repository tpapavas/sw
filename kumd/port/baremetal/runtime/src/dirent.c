/* The code behind runtime/include/dirent.h, and mkdir (declared by newlib, defined nowhere): there are no folders
 * bare-metal, so all of them fail.
 *
 * Each one says when it is called, so that we notice if kumd ever needs more than a failure.
 */
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>

DIR *opendir(const char *path)
{
    printf("[kumd stub] opendir(\"%s\"): no folders bare-metal\n", path);
    errno = ENOSYS;
    return NULL;
}

struct dirent *readdir(DIR *dir)
{
    (void)dir;
    printf("[kumd stub] readdir(): no folders bare-metal\n");
    errno = ENOSYS;
    return NULL;
}

int closedir(DIR *dir)
{
    (void)dir;
    printf("[kumd stub] closedir(): no folders bare-metal\n");
    errno = ENOSYS;
    return -1;
}

/* Used by NvDlaMkdir, which only the compiler (not built here) calls. */
// newlib provides a declaration but no definition
int mkdir(const char *path, mode_t mode)
{
    (void)mode;
    printf("[kumd stub] mkdir(\"%s\"): no folders bare-metal\n", path);
    errno = ENOSYS;
    return -1;
}
