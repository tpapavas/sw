/* Stand-in for <error.h>, for the bare-metal build only. Intentionally empty.
 *
 * What the real header is for
 *   It is a GNU C library header (not standard C, and not in newlib). It provides error() and error_at_line(),
 *   helpers that print a message and can end the program, plus a few variables that change how they print.
 *
 * Why it can be empty
 *   kumd includes it in port/linux/nvdla_gem.c and nvdla_core_callbacks.c, but neither uses anything from it. The
 *   error codes those files do use (EINVAL, ENOMEM, EFAULT) come from <errno.h>, which they include separately and
 *   newlib has. Only the #include is left, and it needs a file to find.
 *   If error() is ever used, the build fails on the missing declaration.
 */
