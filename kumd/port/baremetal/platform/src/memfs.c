/* memfs.c -- file access for bare-metal programs on gem5 (see include/memfs.h).
 *
 * newlib turns fopen/fread/fseek/fclose (and so std::ifstream, libjpeg, open,
 * read...) into calls of _open, _read, _lseek, _fstat, _close and _write. In
 * the SDK these are Metal's stubs (freedom-metal/gloss/sys_open.c etc.) that
 * always fail. This file defines them. Our objects are linked directly into
 * every program (baremetal.mk), so Metal's stubs are never taken from its library
 * (the same way as gem5_port.c, whose _write calls memfs_write below for fds >= 3).
 *
 * Reading: files come from the table memfs_files[] (linked into the ELF by
 * sim/baremetal.py --loadable/--image/--file). A name matches if it equals the table name, or if
 * its last path component does, so "--loadable /some/host/dir/x.nvdla" finds
 * the table entry "x.nvdla". The data is not copied: _read copies straight
 * from the table.
 *
 * Writing (O_WRONLY): data is collected in a RAM buffer (malloc) and sent to
 * the host by _close with the m5_write_file op -> <gem5 outdir>/<basename>.
 * Only the basename is used, so a program can never write outside gem5's
 * output folder. If the program ends without closing the file (or fclose /
 * the ofstream destructor), nothing reaches the host.
 *
 * Not supported (fail with an errno): O_RDWR, O_APPEND, reading a file that
 * is open for writing, more than MEMFS_MAX_OPEN files open at once.
 * fds 0-2 (stdin/stdout/stderr) are not handled here: stdout and stderr go to the UART
 * (gem5_port.c), stdin does not work.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "m5ops.h"
#include "memfs.h"

#define MEMFS_FD_BASE 3
#define MEMFS_MAX_OPEN 16
#define MEMFS_NAME_MAX 128

struct open_file {
    int used;
    int writing;
    const struct memfs_file *file;   /* reading: the table entry */
    unsigned char *wbuf;             /* writing: collected data */
    size_t wlen, wcap;
    char wname[MEMFS_NAME_MAX];      /* writing: host file name (basename) */
    off_t pos;
};

static struct open_file open_files[MEMFS_MAX_OPEN];



static const char *base_name(const char *path)
{
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

static const struct memfs_file *find_file(const char *path)
{
    const char *base = base_name(path);
    for (unsigned long i = 0; i < memfs_count; ++i)
        if (strcmp(memfs_files[i].name, path) == 0)
            return &memfs_files[i];
    for (unsigned long i = 0; i < memfs_count; ++i)
        if (strcmp(memfs_files[i].name, base) == 0)
            return &memfs_files[i];
    return NULL;
}

static struct open_file *get(int fd)
{
    if (fd < MEMFS_FD_BASE || fd >= MEMFS_FD_BASE + MEMFS_MAX_OPEN)
        return NULL;
    struct open_file *of = &open_files[fd - MEMFS_FD_BASE];
    return of->used ? of : NULL;
}

static size_t file_size(const struct open_file *of)
{
    return of->writing ? of->wlen : of->file->size;
}

int _open(const char *name, int flags, int mode)
{
    (void)mode;
    int acc = flags & O_ACCMODE;
    if (!name) {
        errno = EFAULT;
        return -1;
    }
    if (acc == O_RDWR || (flags & O_APPEND)) {
        errno = EINVAL;
        return -1;
    }

    const struct memfs_file *file = NULL;
    if (acc == O_RDONLY) {
        file = find_file(name);
        if (!file) {
            errno = ENOENT;
            return -1;
        }
    } else if (strlen(base_name(name)) == 0 ||
               strlen(base_name(name)) >= MEMFS_NAME_MAX) {
        errno = ENAMETOOLONG;
        return -1;
    }

    for (int i = 0; i < MEMFS_MAX_OPEN; ++i) {
        struct open_file *of = &open_files[i];
        if (of->used)
            continue;
        memset(of, 0, sizeof *of);
        of->used = 1;
        if (acc == O_RDONLY) {
            of->file = file;
        } else {
            of->writing = 1;
            strcpy(of->wname, base_name(name));
        }
        return MEMFS_FD_BASE + i;
    }
    errno = EMFILE;
    return -1;
}

ssize_t _read(int fd, void *ptr, size_t len)
{
    struct open_file *of = get(fd);
    if (!of || of->writing) {
        errno = EBADF;
        return -1;
    }
    size_t size = of->file->size;
    if ((size_t)of->pos >= size)
        return 0;                       /* end of file */
    if (len > size - of->pos)
        len = size - of->pos;
    memcpy(ptr, of->file->data + of->pos, len);
    of->pos += len;
    return len;
}

/* Called by _write (gem5_port.c) for fds >= 3. */
long memfs_write(int fd, const void *ptr, unsigned long len)
{
    struct open_file *of = get(fd);
    if (!of || !of->writing) {
        errno = EBADF;
        return -1;
    }
    size_t end = of->pos + len;
    if (end > of->wcap) {
        size_t cap = of->wcap ? of->wcap : 4096;
        while (cap < end)
            cap *= 2;
        unsigned char *b = realloc(of->wbuf, cap);
        if (!b) {
            errno = ENOSPC;
            return -1;
        }
        of->wbuf = b;
        of->wcap = cap;
    }
    if ((size_t)of->pos > of->wlen)     /* seeked past the end: fill the gap with zeros */
        memset(of->wbuf + of->wlen, 0, of->pos - of->wlen);
    memcpy(of->wbuf + of->pos, ptr, len);
    of->pos = end;
    if (end > of->wlen)
        of->wlen = end;
    return len;
}

off_t _lseek(int fd, off_t offset, int whence)
{
    struct open_file *of = get(fd);
    if (!of) {
        errno = (fd >= 0 && fd < MEMFS_FD_BASE) ? ESPIPE : EBADF;
        return -1;
    }
    off_t base;
    switch (whence) {
    case SEEK_SET: base = 0; break;
    case SEEK_CUR: base = of->pos; break;
    case SEEK_END: base = file_size(of); break;
    default: errno = EINVAL; return -1;
    }
    if (base + offset < 0) {
        errno = EINVAL;
        return -1;
    }
    of->pos = base + offset;
    return of->pos;
}

int _fstat(int fd, struct stat *st)
{
    struct open_file *of = get(fd);
    if (!of) {
        /* fds 0-2: same answer as Metal's sys_fstat.c, so stdout behaves as before. */
        errno = (fd >= 0 && fd < MEMFS_FD_BASE) ? ENOSYS : EBADF;
        return -1;
    }
    memset(st, 0, sizeof *st);
    st->st_mode = S_IFREG | (of->writing ? 0200 : 0444);
    st->st_size = file_size(of);
    st->st_blksize = 4096;
    return 0;
}

int _close(int fd)
{
    struct open_file *of = get(fd);
    if (!of) {
        errno = EBADF;
        return -1;
    }
    int ret = 0;
    if (of->writing) {
        uint64_t n = m5_write_file(of->wbuf, of->wlen, 0, of->wname);
        if (n != of->wlen) {
            errno = EIO;
            ret = -1;
        }
        free(of->wbuf);
    }
    memset(of, 0, sizeof *of);
    return ret;
}
