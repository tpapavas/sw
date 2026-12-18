/* Command-line arguments for main(). In bare-metal there is no shell: Metal's start-up code calls main with just
 * argv[0]. sim/baremetal.py links a file "args.txt" into the program (include/memfs.h) when options of the runtime are
 * given (RUNTIME_ARGS there), and this puts its lines behind argv[0]. Without that file, main gets what Metal passes.
 *
 * -Wl,--wrap=main (baremetal.mk) makes the start-up code call __wrap_main; __real_main is the program's own main.
 * One argument per line, so an argument may contain spaces. */
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define ARGS_MAX_CHARS 1024
#define ARGS_MAX 64

int __real_main(int argc, char **argv);

int __wrap_main(int argc, char **argv)
{
    static char text[ARGS_MAX_CHARS + 1];
    static char *args[ARGS_MAX + 1];

    int saved_errno = errno;
    int fd = open("args.txt", O_RDONLY);
    if (fd < 0) {
        errno = saved_errno;
        return __real_main(argc, argv);
    }
    ssize_t len = read(fd, text, ARGS_MAX_CHARS);
    close(fd);
    text[len > 0 ? len : 0] = '\0';

    int n = 0;
    args[n++] = argc > 0 ? argv[0] : "program";
    for (char *word = strtok(text, "\n"); word && n < ARGS_MAX; word = strtok(NULL, "\n"))
        args[n++] = word;
    args[n] = NULL;
    return __real_main(n, args);
}
