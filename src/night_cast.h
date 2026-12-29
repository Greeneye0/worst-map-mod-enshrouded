// The midnight base photo's color balance (2026-12-29). Its brightness is matched to the night map over the whole square;
// the tint of the game's night light still differs with the hour in the world (a photo asked for in the afternoon was a
// blue square on the map). So each color is matched too, by the strip along the square's edge alone, where the photo and
// the map show the same ground: over the whole square a base would take the color of the grass under it (FWSWBN,
// 2026-12-24). A small factor, and the rest as a shift: a large factor made lamps and lit edges glow red.
// Tested in tests/test_night_cast.cpp.
#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>
namespace night_cast {

constexpr int kFirst = 1, kLast = 8; // the strip, in 2 m blocks from the edge (the outermost one is mostly faded out)
constexpr size_t kLeast = 16;        // blocks it takes to tell

// Is block bx, by of "across" a side in the strip?
inline bool Edge(int bx, int by, int across) {
    const int e = std::min(std::min(bx, across - 1 - bx), std::min(by, across - 1 - by));
    return e >= kFirst && e < kLast;
}

struct Fit {
    float gain = 1, offset = 0;
};
// One color's blocks of the strip, 0 to 255: the photo's (its brightness matched) and the map's
inline Fit Balance(std::vector<float> photo, std::vector<float> map) {
    if (photo.size() < kLeast || map.size() != photo.size()) return {};
    auto middle = [](std::vector<float>& v) {
        std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
        return v[v.size() / 2];
    };
    const float a = middle(photo), b = middle(map);
    Fit f;
    f.gain = std::clamp(b / std::max(a, 1.0f), 0.8f, 1.35f);
    f.offset = std::clamp(b - a * f.gain, -14.0f, 14.0f);
    return f;
}

} // namespace night_cast
