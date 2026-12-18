/* Stubs for the libjpeg functions kumd calls (JPEG2DIMG in umd/apps/runtime/DlaImageUtils.cpp): no JPEG input yet,
 * use a .pgm image.
 *
 * kumd's umd/external/libjpeg_riscv.a cannot be linked: it was compiled for addresses near 0 (the default code
 * model), and bare-metal programs are at 0x80000000 (-mcmodel=medany). JPEG input needs libjpeg rebuilt with our
 * compiler; then this file goes away.
 *
 * kumd calls jpeg_std_error first, so that is where it stops. The others only have to exist.
 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <jpeglib.h>

static void no_jpeg(const char *name)
{
    printf("[kumd stub] %s(): JPEG images are not supported bare-metal yet, use a .pgm\n", name);
    exit(EXIT_FAILURE);
}

struct jpeg_error_mgr *jpeg_std_error(struct jpeg_error_mgr *err) { no_jpeg("jpeg_std_error"); return err; }

void jpeg_CreateDecompress(j_decompress_ptr d, int version, size_t size)
{
    (void)d;
    (void)version;
    (void)size;
    no_jpeg("jpeg_CreateDecompress");
}

void jpeg_stdio_src(j_decompress_ptr d, FILE *in) { (void)d; (void)in; no_jpeg("jpeg_stdio_src"); }
int jpeg_read_header(j_decompress_ptr d, boolean b) { (void)d; (void)b; no_jpeg("jpeg_read_header"); return 0; }
boolean jpeg_start_decompress(j_decompress_ptr d) { (void)d; no_jpeg("jpeg_start_decompress"); return 0; }
boolean jpeg_finish_decompress(j_decompress_ptr d) { (void)d; no_jpeg("jpeg_finish_decompress"); return 0; }

JDIMENSION jpeg_read_scanlines(j_decompress_ptr d, JSAMPARRAY lines, JDIMENSION max)
{
    (void)d;
    (void)lines;
    (void)max;
    no_jpeg("jpeg_read_scanlines");
    return 0;
}
