/* Stand-in for <sys/ioccom.h>, for the bare-metal build only. Intentionally empty.
 *
 * This is the BSD header with the macros that build ioctl request numbers. kumd's umd/port/linux/include/drm.h
 * includes it when not compiling for Linux. The request numbers are only #defined and never used, so nothing
 * expands the macros (same reason as ../linux/ioctl.h).
 */
