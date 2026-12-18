/* Linux names that bare-metal does not have, mapped to the ordinary ones. For the bare-metal build only; the
 * Makefile puts it in front of every source file (gcc -include).
 *
 * The "64" names are Linux's large file support: on 32-bit Linux a file position was 32 bits (2 GB limit), and
 * these versions use 64. Our target is 64-bit, where off_t and st_size already are 64 bits, so the ordinary
 * functions do the same job, and newlib only has those. The calls end up in the port's file support (memfs.c).
 * kumd's umd/port/linux/nvdla_os.c uses them.
 *
 * Pulled in with -include for kumd's compile only (not the port's own code), like everything in this folder; see
 * runtime/README.md.
 *
 * Only #defines here, no #include: this text comes before each source's own first lines, and nvdla_os.c must set
 * _GNU_SOURCE before any system header is read.
 */
#ifndef KUMD_BAREMETAL_COMPAT_H
#define KUMD_BAREMETAL_COMPAT_H

#define lseek64     lseek
#define fstat64     fstat
#define stat64      stat         /* the struct */
#define loff_t      off_t
#define O_LARGEFILE 0            /* open flag: nothing to switch on */

/* Not a "64" name: the largest size one read or write can report (ssize_t is a long). */
#define SSIZE_MAX   __LONG_MAX__

#endif
