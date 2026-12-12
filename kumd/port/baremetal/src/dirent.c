/* The code behind include/dirent.h: there are no folders bare-metal, so all three functions fail.
 *
 * Each one says when it is called, so that we notice if kumd ever needs more than a failure.
 */
#include <dirent.h>
#include <errno.h>
#include <stdio.h>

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
