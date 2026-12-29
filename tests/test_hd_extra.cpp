#include "../src/hd_extra.h"
#include <cstdio>
using namespace hd_extra;
static int g_bad = 0;
static void Check(bool ok, const char* what) {
    if (!ok) ++g_bad;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}
int main() {
    Check(Head(40960, 160, 1, 81920, 320) == Fit::Yes, "one level, twice as fine as the 4 px a metre map");
    Check(Head(40960, 160, 10, 81920, 320) == Fit::NotOneLevel, "a whole 8 px a metre map is no extra file");
    Check(Head(20480, 80, 1, 81920, 320) == Fit::OtherDetail, "an old 2 px a metre map is left as it is");
    Check(Head(81920, 320, 1, 81920, 320) == Fit::OtherDetail, "a map that has 8 px a metre itself needs none");
    Check(Head(0, 0, 1, 0, 0) == Fit::OtherDetail, "nothing without a map");
    uint64_t n = 0;
    const std::vector<uint32_t> table{100, 50, 0, 0, 150, 50, 200, 100};
    Check(Table(table, 300, n) == Fit::Yes && n == 3, "every picture inside the file");
    Check(Table(table, 299, n) == Fit::CutShort, "a file cut short by one byte");
    Check(Table({0, 0, 0, 0}, 300, n) == Fit::CutShort, "no pictures at all");
    Check(Table({0xfffffff0u, 0x100, 0, 0}, 0xffffffffull, n) == Fit::CutShort, "an offset past 4 GiB does not wrap");
    return g_bad;
}
