/* Stand-in for Linux's <linux/types.h>, for the bare-metal build only.
 *
 * The real one is part of the Linux headers and pulls in more of them. kumd only needs the fixed-width type names.
 * They are the <stdint.h> types, as in kumd's own umd/port/linux/include/drm.h when not on Linux, so that the two
 * definitions agree.
 */
#ifndef KUMD_BAREMETAL_LINUX_TYPES_H
#define KUMD_BAREMETAL_LINUX_TYPES_H

#include <stdint.h>

typedef int8_t   __s8;
typedef uint8_t  __u8;
typedef int16_t  __s16;
typedef uint16_t __u16;
typedef int32_t  __s32;
typedef uint32_t __u32;
typedef int64_t  __s64;
typedef uint64_t __u64;

#endif
