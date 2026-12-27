#pragma once
// Where Deshrouded cleared the Shroud of destroyed Shroud Roots: a bit per 16 m square. Rules only, no Windows
// (tests/test_shroud_cleared.cpp); hd_world.inl reads the bits from Deshrouded and paints no Shroud there.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace shroud_cleared {
constexpr int kSide = 640, kMetres = 16;
constexpr size_t kBytes = size_t(kSide) * kSide / 8;
constexpr uint32_t kMagic = 0x31415344; // "DSA1": u32 magic, sequence (odd while written), squares a side, metres a square; then the bits

struct Mask {
    std::vector<uint8_t> bits = std::vector<uint8_t>(kBytes, uint8_t(0));
    bool any = false;
    bool At(int x, int z) const { // (past the edge: the edge's own square)
        const int i = std::clamp(z, 0, kSide - 1) * kSide + std::clamp(x, 0, kSide - 1);
        return bits[static_cast<size_t>(i) >> 3] >> (i & 7) & 1;
    }
    // A metre is cleared where the squares around it are, by their distance: the edge runs slantwise instead of in steps.
    // out[0 .. xb-xa): levels of a row of metres, set to 0 there.
    void Apply(int z, int xa, int xb, uint8_t* out) const {
        if (!any) return;
        const int hz = z - kMetres / 2, r = hz >= 0 ? hz / kMetres : -1, wz = hz - r * kMetres;
        for (int x = xa; x < xb;) {
            const int hx = x - kMetres / 2, c = hx >= 0 ? hx / kMetres : -1;
            const int end = std::min(xb, (c + 1) * kMetres + kMetres / 2);
            const int a = At(c, r), b = At(c + 1, r), d = At(c, r + 1), e = At(c + 1, r + 1);
            if (const int n = a + b + d + e; n == 4) {
                std::memset(out + (x - xa), 0, static_cast<size_t>(end - x));
            } else if (n) {
                for (int i = x; i < end; ++i) {
                    const int wx = i - kMetres / 2 - c * kMetres;
                    const int share = (a * (kMetres - wx) + b * wx) * (kMetres - wz) + (d * (kMetres - wx) + e * wx) * wz;
                    if (share * 2 >= kMetres * kMetres) out[i - xa] = 0;
                }
            }
            x = end;
        }
    }
};

// Whether the two differ within these metres
inline bool Differ(const Mask& a, const Mask& b, float west, float south, float east, float north) {
    const auto square = [](float m) { return std::clamp(static_cast<int>(m) / kMetres, 0, kSide - 1); };
    const int x0 = square(west - kMetres), x1 = square(east + kMetres), z0 = square(south - kMetres), z1 = square(north + kMetres);
    for (int z = z0; z <= z1; ++z)
        for (int x = x0; x <= x1; ++x)
            if (a.At(x, z) != b.At(x, z)) return true;
    return false;
}
} // namespace shroud_cleared
