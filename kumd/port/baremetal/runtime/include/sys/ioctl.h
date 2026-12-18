/* Stand-in for <sys/ioctl.h>, for the bare-metal build only. Intentionally empty.
 *
 * The real header declares ioctl(), the system call a program uses to send a request to a driver. kumd's
 * umd/port/linux/nvdla.c includes it, but all its ioctl() calls are commented out: the runtime calls the driver
 * function u__nvdla_submit() directly. If an ioctl() call is ever used, the build fails on the missing declaration.
 */
