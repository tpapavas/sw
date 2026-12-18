/* For C++ programs with global objects that have a destructor (including the C++ library's own, such as std::cout).
 * The compiler registers each destructor together with the address of __dso_handle, which tells shared libraries
 * apart. It normally comes from GCC's start-up files (crtbegin.o), which we do not link: Metal has its own start-up
 * code (-nostartfiles in baremetal.mk). There is only one program here, so any value will do. */
void *__dso_handle = 0;
