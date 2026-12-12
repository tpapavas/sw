/* Stand-in for Linux's <linux/ioctl.h>, for the bare-metal build only. Intentionally empty.
 *
 * What the real header is for
 *   With Linux, the runtime may not touch the NVDLA itself. It asks the kernel driver through the ioctl() system
 *   call, with a request number that says what it wants. <linux/ioctl.h> provides the macros that build those
 *   numbers. kumd's nvdla_ioctl.h includes it to define the NVDLA requests (DRM_IOCTL_NVDLA_...):
 *
 *     request       what the Linux driver does                 what kumd does instead (umd/port/linux/nvdla.c)
 *     GEM_CREATE    allocates a buffer the NVDLA can reach     no call; Runtime.cpp takes it from a fixed memory
 *     GEM_MMAP      maps that buffer into the program          region (staticAlloc, at 0x20000000)
 *     GEM_DESTROY   frees it                                   no call; nothing is freed
 *     SUBMIT        runs a network on the NVDLA                calls the driver function u__nvdla_submit()
 *
 * Why it can be empty
 *   The ioctl() calls are commented out in nvdla.c, so the request numbers are only #defined, never used, and the
 *   compiler never expands the macros. Only the #include is left, and it needs a file to find. This file changes
 *   no behaviour: the system calls were already removed in kumd, before the bare-metal port.
 *   If a request number is ever used, the build will fail on an undefined macro.
 *
 * Not related: interrupts
 *   ioctl() is the program asking for something. An interrupt is the NVDLA reporting that it has finished. kumd
 *   replaced that separately, with a polling loop (u__nvdla_task_submit in port/linux/nvdla_core_callbacks.c).
 */
