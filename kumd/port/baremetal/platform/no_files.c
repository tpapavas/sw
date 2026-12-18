/* The empty file table of memfs (include/memfs.h): what a program is linked with when no files are given.
 * sim/baremetal.py --loadable/--image/--file links a generated files.c instead (baremetal.mk: FILE_TABLE).
 * Outside src/ on purpose: everything in src/ is always linked. */
#include "memfs.h"

const struct memfs_file memfs_files[1] = { { 0, 0, 0 } };
const unsigned long memfs_count = 0;
