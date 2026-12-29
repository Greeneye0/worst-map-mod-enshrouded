// The night pictures beside a day pack of another finest detail (2026-12-28: a day pack of 8 px a metre next to the
// midnight pictures of 4 and 2 px a metre). Both packs are halved from level to level, so the night pack's levels are the
// day pack's from some level on; the finer ones have no night pictures. Tested in tests/test_night_levels.cpp.
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>
namespace night_levels {

// The day level the night pack's first level is, or -1 where the packs don't fit together. n and across: a level's
// picture size and tiles a side.
struct Level {
    uint32_t n, across;
};
inline int First(const Level* day, int dayLevels, const Level* night, int nightLevels) {
    if (nightLevels < 1 || nightLevels > dayLevels) return -1;
    const int skip = dayLevels - nightLevels;
    for (int k = 0; k < nightLevels; ++k)
        if (day[skip + k].n != night[k].n || day[skip + k].across != night[k].across) return -1;
    return skip;
}

// How many levels up the nearest picture over a tile is (0: the tile has its own), or -1. size(k, tx, ty): the picture's
// bytes, 0 for none.
template <class Size> int Above(int k, int tx, int ty, int levels, int most, Size size) {
    for (int up = 0; up <= most && k + up < levels; ++up)
        if (size(k + up, tx >> up, ty >> up)) return up;
    return -1;
}

// A tile out of the picture "up" levels above it, enlarged. Pictures are side x side pixels, rows north to south; tiles
// count from the south.
inline void Enlarge(const std::vector<uint32_t>& big, int side, int tx, int ty, int up, std::vector<uint32_t>& out) {
    const int parts = 1 << up, part = side >> up, c0 = (tx & (parts - 1)) * part, r0 = (parts - 1 - (ty & (parts - 1))) * part;
    const float step = 1.0f / parts;
    out.resize(static_cast<size_t>(side) * side);
    for (int y = 0; y < side; ++y) {
        const float fy = std::clamp((y + 0.5f) * step - 0.5f, 0.0f, part - 1.0f);
        const int y0 = static_cast<int>(fy), y1 = std::min(y0 + 1, part - 1), wy = static_cast<int>((fy - y0) * 256.0f);
        for (int x = 0; x < side; ++x) {
            const float fx = std::clamp((x + 0.5f) * step - 0.5f, 0.0f, part - 1.0f);
            const int x0 = static_cast<int>(fx), x1 = std::min(x0 + 1, part - 1), wx = static_cast<int>((fx - x0) * 256.0f);
            const uint32_t p00 = big[static_cast<size_t>(r0 + y0) * side + c0 + x0], p01 = big[static_cast<size_t>(r0 + y0) * side + c0 + x1], p10 = big[static_cast<size_t>(r0 + y1) * side + c0 + x0],
                           p11 = big[static_cast<size_t>(r0 + y1) * side + c0 + x1];
            uint32_t px = 0;
            for (int sh = 0; sh < 32; sh += 8) {
                const int top = static_cast<int>((p00 >> sh) & 0xff) * (256 - wx) + static_cast<int>((p01 >> sh) & 0xff) * wx, bottom = static_cast<int>((p10 >> sh) & 0xff) * (256 - wx) + static_cast<int>((p11 >> sh) & 0xff) * wx;
                px |= static_cast<uint32_t>((top * (256 - wy) + bottom * wy) >> 16) << sh;
            }
            out[static_cast<size_t>(y) * side + x] = px;
        }
    }
}

} // namespace night_levels
