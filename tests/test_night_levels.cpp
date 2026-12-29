#include "../src/night_levels.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace night_levels;
int main() {
    const Level day8[] = {{81920, 320}, {40960, 160}, {20480, 80}, {10240, 40}}, day4[] = {{40960, 160}, {20480, 80}, {10240, 40}}, other[] = {{40960, 160}, {20480, 80}, {10240, 41}};
    assert(First(day8, 4, day4, 3) == 1 && First(day4, 3, day4, 3) == 0);
    assert(First(day4, 3, day8, 4) == -1 && First(day8, 4, other, 3) == -1 && First(day8, 4, day8, 3) == -1 && First(day8, 4, day4, 0) == -1);
    // pictures from level 2 on (the night pack's own finest level is empty)
    auto size = [](int k, int, int) { return k >= 2 ? 9u : 0u; };
    assert(Above(0, 5, 7, 4, 3, size) == 2 && Above(1, 5, 7, 4, 3, size) == 1 && Above(2, 5, 7, 4, 3, size) == 0 && Above(0, 5, 7, 4, 1, size) == -1 && Above(3, 0, 0, 4, 3, [](int, int, int) { return 0u; }) == -1);
    // one level up is what the map did before, pixel for pixel; two levels up a sixteenth of the picture
    const int side = 64;
    std::vector<uint32_t> big(side * side), out;
    for (int i = 0; i < side * side; ++i) big[i] = 0xff000000u | static_cast<uint32_t>(std::rand() & 0x7fff) * 511u % 0xffffffu;
    for (int tx = 4; tx < 6; ++tx)
        for (int ty = 6; ty < 8; ++ty) {
            Enlarge(big, side, tx, ty, 1, out);
            const int half = side / 2, c0 = (tx & 1) * half, r0 = (1 - (ty & 1)) * half;
            for (int y = 0; y < side; ++y)
                for (int x = 0; x < side; ++x) {
                    const float fy = std::clamp((y + 0.5f) * 0.5f - 0.5f, 0.0f, half - 1.0f), fx = std::clamp((x + 0.5f) * 0.5f - 0.5f, 0.0f, half - 1.0f);
                    const int y0 = static_cast<int>(fy), y1 = std::min(y0 + 1, half - 1), wy = static_cast<int>((fy - y0) * 256.0f), x0 = static_cast<int>(fx), x1 = std::min(x0 + 1, half - 1), wx = static_cast<int>((fx - x0) * 256.0f);
                    const uint32_t a = big[(r0 + y0) * side + c0 + x0] & 0xff, b = big[(r0 + y0) * side + c0 + x1] & 0xff, c = big[(r0 + y1) * side + c0 + x0] & 0xff, d = big[(r0 + y1) * side + c0 + x1] & 0xff;
                    assert((out[y * side + x] & 0xff) == ((a * (256 - wx) + b * wx) * (256 - wy) + (c * (256 - wx) + d * wx) * wy) >> 16);
                }
        }
    for (int y = 0; y < side; ++y)
        for (int x = 0; x < side; ++x) big[y * side + x] = 0xff000000u | static_cast<uint32_t>(y / 16 * 4 + x / 16);
    for (int tx = 0; tx < 4; ++tx)
        for (int ty = 0; ty < 4; ++ty) {
            Enlarge(big, side, tx + 8, ty + 4, 2, out);
            for (const uint32_t px : out) assert(px == (0xff000000u | static_cast<uint32_t>((3 - ty) * 4 + tx))); // (row 0 is the north, tile 0 the south)
        }
    std::puts("PASS: night pictures under a finer day pack: levels lined up, nearest picture, enlarged part");
}
