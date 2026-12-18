/* ========================================================================
 * Our file (no Metal equivalent).
 *
 * memfs: a tiny read-only "file system" for bare-metal programs. The files
 * are linked INTO the ELF: when gem5 starts, sim/baremetal.py --loadable/--image/--file
 * writes a C file (<outdir>/files.c) that #embeds each host file and defines
 * the table below, and runs the program's make with it (sim/embed_files.py).
 *
 * src/memfs.c implements newlib's _open/_read/_lseek/_fstat/_close on top of
 * this table, so fopen, fread, std::ifstream, libjpeg and kumd's NvDlaFopen
 * work unchanged. A file opened for writing is kept in RAM and sent to the
 * host (<gem5 outdir>/<name>) with the m5_write_file op when it is closed.
 *
 * Without files, baremetal.mk links the empty table no_files.c instead: every open
 * of a file then fails.
 * ======================================================================== */
#ifndef MEMFS_H
#define MEMFS_H

#ifdef __cplusplus
extern "C" {
#endif

struct memfs_file {
    const char *name;            /* guest name: the host file's basename, or NAME from PATH:NAME */
    const unsigned char *data;   /* the file's bytes, in the ELF's read-only data */
    unsigned long size;          /* in bytes */
};

extern const struct memfs_file memfs_files[];
extern const unsigned long memfs_count;

/* Port-internal: _write (src/gem5_port.c) hands writes to fds >= 3 to this. */
long memfs_write(int fd, const void *ptr, unsigned long len);

#ifdef __cplusplus
}
#endif

#endif
