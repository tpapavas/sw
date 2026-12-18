// fileio, C++ part: kumd reads PGM and DIMG images with std::ifstream and
// writes output.dimg with std::ofstream (apps/runtime/DlaImageUtils.cpp), so
// test those through memfs too.
//
// cxx_test_pgm(name): parse the PGM header with >> (like parsePGMInfo), read
// the whole file through istreambuf_iterator (like DIMGFile2DIMG), write it to
// "cxx_copy_<name>" with ofstream (like DIMG2DIMGFile). check.sh compares that
// copy with the original on the host. Returns 0 if everything worked.
#include <cstdio>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>

extern "C" int cxx_test_pgm(const char *name)
{
    std::ifstream in(name, std::ifstream::binary);
    if (in.fail()) {
        std::printf("      C++: ifstream open failed\n");
        return 1;
    }
    std::string magic;
    int w = 0, h = 0, maxval = 0;
    in >> magic >> w >> h >> maxval;
    std::printf("      C++: PGM %s %dx%d max %d\n", magic.c_str(), w, h, maxval);
    if (magic != "P5" || w <= 0 || h <= 0 || maxval <= 0)
        return 1;

    in.seekg(0);
    std::stringstream all;
    std::copy(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>(),
              std::ostreambuf_iterator<char>(all));
    const std::string data = all.str();

    std::ofstream out(std::string("cxx_copy_") + name, std::ofstream::binary);
    out.write(data.c_str(), data.size());
    out.close();   // memfs sends the file to the host here
    return out.fail() ? 1 : 0;
}
