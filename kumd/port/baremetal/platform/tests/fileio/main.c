/* fileio: self-test of memfs (include/memfs.h) with real input files.
 *
 * Run through check.sh, which passes the files with
 *   sim/run.sh fileio.elf <out> minor -- --loadable <x.nvdla> --image <image.pgm> --file expected.txt
 * expected.txt (written by check.sh on the host) has one line per file:
 *   <name> <size in bytes> <FNV-1a 64-bit hash, hex>
 *
 * For every file listed in expected.txt:
 *   - fopen by name, and by a made-up host path ending in the name (as kumd's
 *     --loadable /host/dir/x.nvdla will do)
 *   - fstat size, read everything, size + hash must match
 *   - .nvdla: magic "NVDA" at offset 4 (flatbuffers file identifier)
 *   - fseek/ftell: SEEK_END, a 16-byte read from the middle
 *   - POSIX open/read/lseek/close (kumd's NvDlaFopen path)
 *   - write a copy, "copy_<name>", in 1000-byte fwrite pieces; check.sh compares
 *     it with the original on the host (m5_write_file -> m5out/copy_<name>)
 *   - .pgm: the C++ test in main_cxx.cpp (std::ifstream / std::ofstream)
 * Plus: opening a missing file must fail with ENOENT.
 * Prints PASS/FAIL per check; exit code 0 if all pass, 1 otherwise.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int cxx_test_pgm(const char *name);   /* main_cxx.cpp */

static int failures;

static void check(int ok, const char *what, const char *name)
{
    printf("%s  %-28s %s\n", ok ? "PASS" : "FAIL", what, name);
    if (!ok)
        failures++;
}

static uint64_t fnv1a(const unsigned char *p, size_t n)
{
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

static int ends_with(const char *s, const char *suffix)
{
    size_t a = strlen(s), b = strlen(suffix);
    return a >= b && strcmp(s + a - b, suffix) == 0;
}

static void test_file(const char *name, size_t want_size, uint64_t want_hash)
{
    printf("---- %s\n", name);

    /* open by name, fstat, read all */
    FILE *f = fopen(name, "rb");
    check(f != NULL, "fopen", name);
    if (!f)
        return;
    struct stat st;
    check(fstat(fileno(f), &st) == 0 && (size_t)st.st_size == want_size, "fstat size", name);

    unsigned char *buf = malloc(want_size + 1);
    size_t got = fread(buf, 1, want_size + 1, f);   /* one more than the size: must stop at EOF */
    check(got == want_size && feof(f), "fread whole file + EOF", name);
    uint64_t h = fnv1a(buf, got);
    check(h == want_hash, "content hash", name);
    printf("      size %zu, hash %016llx\n", got, (unsigned long long)h);

    if (ends_with(name, ".nvdla"))
        check(got >= 8 && memcmp(buf + 4, "NVDA", 4) == 0, "loadable magic NVDA @4", name);

    /* seeking */
    check(fseek(f, 0, SEEK_END) == 0 && ftell(f) == (long)want_size, "fseek END / ftell", name);
    if (want_size >= 32) {
        unsigned char mid[16];
        size_t at = want_size / 2;
        int ok = fseek(f, (long)at, SEEK_SET) == 0 && fread(mid, 1, 16, f) == 16 &&
                 memcmp(mid, buf + at, 16) == 0 && ftell(f) == (long)(at + 16);
        check(ok, "fseek SET + 16-byte read", name);
    }
    fclose(f);

    /* a host-style path: only the last component is looked up */
    char path[256];
    snprintf(path, sizeof path, "/some/host/dir/%s", name);
    f = fopen(path, "rb");
    check(f != NULL, "fopen /some/host/dir/<name>", name);
    if (f)
        fclose(f);

    /* POSIX calls, as kumd's port layer uses them */
    int fd = open(name, O_RDONLY);
    unsigned char head[8];
    int ok = fd >= 3 && lseek(fd, 0, SEEK_END) == (off_t)want_size &&
             lseek(fd, 0, SEEK_SET) == 0 && read(fd, head, 8) == (want_size < 8 ? (ssize_t)want_size : 8) &&
             memcmp(head, buf, want_size < 8 ? want_size : 8) == 0 && close(fd) == 0;
    check(ok, "open/lseek/read/close", name);

    /* write a copy, in pieces, back to the host */
    char out[200];
    snprintf(out, sizeof out, "copy_%s", name);
    f = fopen(out, "wb");
    check(f != NULL, "fopen for writing", out);
    if (f) {
        size_t done = 0;
        while (done < got) {
            size_t n = got - done < 1000 ? got - done : 1000;
            if (fwrite(buf + done, 1, n, f) != n)
                break;
            done += n;
        }
        check(done == got && fclose(f) == 0, "fwrite + fclose (to host)", out);
    }
    free(buf);

    if (ends_with(name, ".pgm"))
        check(cxx_test_pgm(name) == 0, "C++ ifstream/ofstream", name);
}

int main(void)
{
    printf("fileio: memfs test\n");

    FILE *f = fopen("missing_file.bin", "rb");
    check(f == NULL && errno == ENOENT, "missing file -> ENOENT", "missing_file.bin");

    FILE *e = fopen("expected.txt", "r");
    check(e != NULL, "fopen", "expected.txt");
    if (!e)
        return 1;
    char name[160];
    size_t size;
    unsigned long long hash;
    int n = 0;
    while (fscanf(e, "%159s %zu %llx", name, &size, &hash) == 3) {
        test_file(name, size, hash);
        n++;
    }
    fclose(e);
    check(n > 0, "expected.txt lists files", "expected.txt");

    printf("fileio: %d file(s), %d failure(s) -> %s\n", n, failures, failures ? "FAIL" : "PASS");
    return failures ? 1 : 0;
}
