#pragma once
// The HD map's Shroud over one picture: hd_world.inl's PaintShroud says where there is any (sums over a small mask of the
// tile and its margin), this mixes the colours, pixel by pixel. No Windows, tested in tests/test_shroud_cloud.cpp against
// the plain way it was written first. This was three quarters of the work of making a picture ready (measured in the game
// 2026-12-29: 1.1 to 1.5 ms each, 3 to 5 on two processor cores): the cloud texture's rows are now mixed once a pixel row,
// its columns looked up once a picture, and red, green and blue go through the maths side by side.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <emmintrin.h>
#include <vector>

namespace shroud_cloud {
constexpr int kSize = 256; // pixels a side of a picture, and texels a side of the cloud texture

struct Cloud {
    const float* rgb;  // kSize * kSize * 3
    const float* lum;  // kSize * kSize: brightness as deviations
    const float* mean; // 3: the average colour
};
// Sums from the north-west corner over a mask of W x H cells of cs metres, (W + 1) * (H + 1) each; mx0, mz0: its west and
// north edge in metres
struct Sums {
    int W, H, cs, mx0, mz0;
    const uint32_t *shroud, *deadly; // (with the roots' progress: deadly = the Shroud of roots still standing)
    const uint32_t *green, *high;    // cleared roots' Shroud, raised ground (a cell counts 16); null: none
};
struct Look {
    float west, north, ppm; // the picture's north-west corner in metres, pixels a metre
    float share;            // how strong the Shroud is, 0..1
    bool rim;               // the pale border round raised ground
    bool night;
    float light[3];         // the cloud's and the rim's light: 1, less at night
    const float *cleared, *standing; // the two colours of the roots' progress, 0..255
};

namespace detail {
struct Edge { int at; float part; };
inline Edge EdgeAt(float cells, int n) {
    const float c = std::clamp(cells, 0.0f, static_cast<float>(n));
    const int at = std::min(static_cast<int>(c), n - 1);
    return {at, c - at};
}
struct Texel { uint8_t a, b; float part; }; // between which two texels, and how far
inline Texel TexelAt(float u) {
    u -= std::floor(u / 256.0f) * 256.0f;
    const int a = static_cast<int>(u) & 255;
    return {static_cast<uint8_t>(a), static_cast<uint8_t>((a + 1) & 255), u - std::floor(u)};
}
struct Columns { // one look at the texture: the texels of every pixel column, and which texel columns those are in all
    Texel at[kSize];
    uint8_t used[kSize];
    int count = 0;
    template <typename U> void Set(U texel) {
        bool seen[kSize] = {};
        count = 0;
        for (int i = 0; i < kSize; ++i) {
            at[i] = TexelAt(texel(i));
            for (const uint8_t t : {at[i].a, at[i].b})
                if (!seen[t]) seen[t] = true, used[count++] = t;
        }
    }
};
} // namespace detail

// rgba: kSize * kSize pixels, bytes R, G, B, A, rows north to south
inline void Paint(uint32_t* rgba, const Look& look, const Sums& s, const Cloud& cloud) {
    using namespace detail;
    const int W = s.W, H = s.H;
    const size_t cells = static_cast<size_t>(W) * H, last = static_cast<size_t>(W + 1) * (H + 1) - 1;
    if (!s.shroud[last]) return;
    const float ppm = look.ppm, mpp = 1.0f / ppm, R = std::max(8.0f, mpp), cs = static_cast<float>(s.cs);
    const float nearR = std::max(0.5f, mpp * 0.65f); // the islands' own, smaller box (wider, and small islands never came clear)
    const float perBox = (cs / (2 * R)) * (cs / (2 * R)), perNear = (cs / (2 * nearR)) * (cs / (2 * nearR)) / 16.0f;
    // Shroud on every cell, none of it or all of it deadly: nothing to look up a pixel
    const bool full = s.shroud[last] == cells, noDead = !s.deadly[last], allDead = s.deadly[last] == cells;

    // A box's average with its edges anywhere, not only between cells: whole cells made every pixel of a metre alike, 4 x 4
    // blocks around the islands at 4 px a metre (IsaacOscar, Nexus 515 bug 1197134, 2026-12-20). A pixel row's sums between
    // the box's north and south edges first, then each pixel's between its west and east edges.
    auto rowSums = [&](const uint32_t* t, float half, float z, std::vector<float>& out) {
        const Edge n = EdgeAt((s.mz0 - z - half) / cs, H), e = EdgeAt((s.mz0 - z + half) / cs, H);
        const uint32_t *n0 = t + static_cast<size_t>(n.at) * (W + 1), *n1 = n0 + W + 1;
        const uint32_t *s0 = t + static_cast<size_t>(e.at) * (W + 1), *s1 = s0 + W + 1;
        for (int c = 0; c <= W; ++c) // (the differences are far below 2^31: signed, which the processor turns to float at once)
            out[c] = static_cast<float>(static_cast<int>(s0[c] - n0[c])) + static_cast<float>(static_cast<int>(s1[c] - s0[c])) * e.part -
                     static_cast<float>(static_cast<int>(n1[c] - n0[c])) * n.part;
    };
    auto between = [](const std::vector<float>& sums, const Edge& w, const Edge& e) {
        return sums[e.at] + (sums[e.at + 1] - sums[e.at]) * e.part - sums[w.at] - (sums[w.at + 1] - sums[w.at]) * w.part;
    };
    struct Column { Edge west, east, nearWest, nearEast; };
    std::vector<Column> columns(kSize);
    auto xAt = [&](int u) { return look.west + (u + 0.5f) / ppm; };
    for (int u = 0; u < kSize; ++u) {
        const float at = xAt(u) - s.mx0;
        columns[u] = {EdgeAt((at - R) / cs, W), EdgeAt((at + R) / cs, W), EdgeAt((at - nearR) / cs, W), EdgeAt((at + nearR) / cs, W)};
    }
    // The cloud: the game's texture twice, 10 m a texel, with finer billows from the same texture. Detail finer than about
    // two pixels is left out (its average instead): point samples gave each detail level its own billow pattern, which
    // seemed to crawl while zooming (the user, 2026-12-12).
    auto keep = [&](float texelMetres) { return std::clamp(texelMetres / mpp - 1.0f, 0.0f, 1.0f); }; // 1 from 2 px a texel, 0 at 1
    const float wBase = keep(10.0f), wMid = 0.6f * keep(10.0f / 6.0f), wFine = 0.4f * keep(10.0f / 13.0f);
    struct Lookups { Columns one, two, mid, fine; };
    std::vector<Lookups> lookups(1); // (some 9 KB: not on the thread's stack)
    Columns &one = lookups[0].one, &two = lookups[0].two, &mid = lookups[0].mid, &fine = lookups[0].fine;
    one.Set([&](int u) { return xAt(u) * 0.1f; }), two.Set([&](int u) { return xAt(u) * 0.1f + 25.6f; });
    if (wMid > 0) mid.Set([&](int u) { return xAt(u) * 0.1f * 6.0f + 31.0f; });
    if (wFine > 0) fine.Set([&](int u) { return xAt(u) * 0.1f * 13.0f + 97.0f; });

    struct Rows { alignas(16) float one[kSize][4], two[kSize][4]; float mid[kSize], fine[kSize]; };
    std::vector<Rows> rows(1);
    Rows& row = rows[0];
    auto mixRgb = [&](const Columns& c, float v, float (*out)[4]) { // the texture's two rows round this pixel row, mixed
        const Texel t = TexelAt(v);
        const float *a = cloud.rgb + static_cast<size_t>(t.a) * kSize * 3, *b = cloud.rgb + static_cast<size_t>(t.b) * kSize * 3;
        for (int i = 0; i < c.count; ++i) {
            const int x = c.used[i];
            for (int k = 0; k < 3; ++k) out[x][k] = a[x * 3 + k] * (1 - t.part) + b[x * 3 + k] * t.part;
            out[x][3] = 0.0f;
        }
    };
    auto mixLum = [&](const Columns& c, float v, float* out) {
        const Texel t = TexelAt(v);
        const float *a = cloud.lum + static_cast<size_t>(t.a) * kSize, *b = cloud.lum + static_cast<size_t>(t.b) * kSize;
        for (int i = 0; i < c.count; ++i) out[c.used[i]] = a[c.used[i]] * (1 - t.part) + b[c.used[i]] * t.part;
    };
    auto lerp = [](__m128 a, __m128 b, float part) { return _mm_add_ps(a, _mm_mul_ps(_mm_sub_ps(b, a), _mm_set1_ps(part))); };

    const __m128 mean2 = _mm_setr_ps(cloud.mean[0] * 2, cloud.mean[1] * 2, cloud.mean[2] * 2, 0), keepBase = _mm_set1_ps(wBase);
    const __m128 light = _mm_setr_ps(look.light[0], look.light[1], look.light[2], 0), most = _mm_set1_ps(255.0f), none = _mm_setzero_ps();
    const __m128 cool = _mm_setr_ps(0.82f, 0.92f, 1.0f, 0), rimColor = _mm_mul_ps(_mm_setr_ps(255.0f, 225.0f, 157.0f, 0), light);
    std::vector<float> lineM(W + 1), lineD(W + 1), lineHigh(W + 1), lineGreen(W + 1);
    for (int v = 0; v < kSize; ++v) {
        const float z = look.north - (v + 0.5f) / ppm, cv = z * 0.1f;
        if (!full) {
            rowSums(s.shroud, R, z, lineM);
            if (lineM[W] <= 0) continue;
        }
        if (!noDead && !(full && allDead)) rowSums(s.deadly, R, z, lineD);
        if (s.green) rowSums(s.green, R, z, lineGreen);
        if (s.high) rowSums(s.high, nearR, z, lineHigh);
        bool mixed = false; // (the cloud's row: with the first pixel that has any)
        for (int u = 0; u < kSize; ++u) {
            uint32_t& px = rgba[static_cast<size_t>(v) * kSize + u];
            const uint32_t alpha = px >> 24;
            if (!alpha) continue;
            const Column& col = columns[u];
            float m = full ? 1.0f : std::min(between(lineM, col.west, col.east) * perBox, 1.0f);
            if (m <= 1e-4f) continue;
            float dead = noDead ? 0.0f : full && allDead ? m : std::clamp(between(lineD, col.west, col.east) * perBox, 0.0f, m);
            const float ms = m * m * (3 - 2 * m); // (smoothstep: soft at both ends of the fade; deadly keeps its share)
            float d = dead / m; // of the Shroud here, the deadly share
            const float green = s.green ? std::clamp(between(lineGreen, col.west, col.east) * perBox, 0.0f, m) / m : 0.0f, red = s.green ? d : 0.0f;
            m = ms;
            // Keep the broad outer cloud fade, but resolve islands with a much smaller footprint. Sample in world space
            // across tile boundaries.
            float rim = 0.0f;
            if (s.high) {
                const float high = std::clamp(between(lineHigh, col.nearWest, col.nearEast) * perNear, 0.0f, 1.0f);
                if (look.rim) rim = 4.0f * high * (1.0f - high) * m * look.share;
                m *= 1.0f - high * high * (3.0f - 2.0f * high);
                if (!(m > 0)) d = 0.0f;
            }
            if (!mixed) {
                mixed = true;
                mixRgb(one, cv, row.one), mixRgb(two, cv + 38.4f, row.two);
                if (wMid > 0) mixLum(mid, cv * 6.0f + 18.6f, row.mid);
                if (wFine > 0) mixLum(fine, cv * 13.0f + 58.2f, row.fine);
            }
            const __m128i bytes = _mm_unpacklo_epi8(_mm_cvtsi32_si128(static_cast<int>(px & 0xffffffu)), _mm_setzero_si128());
            __m128 c = _mm_cvtepi32_ps(_mm_unpacklo_epi16(bytes, _mm_setzero_si128()));
            // the ground greyed (cool), so nothing under the Shroud keeps a colour of its own
            const float grey = static_cast<float>((px & 0xff) + ((px >> 8) & 0xff) + ((px >> 16) & 0xff)) / 3.0f;
            c = _mm_add_ps(c, _mm_mul_ps(_mm_sub_ps(_mm_mul_ps(_mm_set1_ps(grey), cool), c), _mm_set1_ps(0.92f * m * look.share)));
            const Texel &t1 = one.at[u], &t2 = two.at[u];
            const __m128 both = _mm_add_ps(lerp(_mm_load_ps(row.one[t1.a]), _mm_load_ps(row.one[t1.b]), t1.part),
                                           lerp(_mm_load_ps(row.two[t2.a]), _mm_load_ps(row.two[t2.b]), t2.part));
            float puff = 0.0f;
            if (wMid > 0) puff += wMid * (row.mid[mid.at[u].a] * (1 - mid.at[u].part) + row.mid[mid.at[u].b] * mid.at[u].part);
            if (wFine > 0) puff += wFine * (row.fine[fine.at[u].a] * (1 - fine.at[u].part) + row.fine[fine.at[u].b] * fine.at[u].part);
            puff = std::clamp(puff, -2.0f, 2.0f);
            const __m128 fog = _mm_mul_ps(_mm_add_ps(mean2, _mm_mul_ps(_mm_sub_ps(both, mean2), keepBase)), _mm_set1_ps(0.75f * (1.0f + 0.22f * puff)));
            float a = std::clamp(0.56f * m * (0.86f + 0.14f * puff), 0.0f, 0.9f) * look.share;
            __m128 over;
            if (!s.green) {
                over = fog;
                if (d > 0) { // deadly: the same cloud, its hue turned to a dusky rose (blue + 10, red * 0.85, (green + red) * 0.42 + 6)
                    const __m128 rose = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(fog, fog, _MM_SHUFFLE(3, 0, 0, 2)), _mm_setr_ps(1.0f, 0.85f, 0.42f, 0)),
                                                              _mm_mul_ps(_mm_shuffle_ps(fog, fog, _MM_SHUFFLE(3, 1, 1, 1)), _mm_setr_ps(0, 0, 0.42f, 0))),
                                                   _mm_setr_ps(10.0f, 0, 6.0f, 0));
                    over = lerp(fog, rose, d);
                }
                over = _mm_mul_ps(_mm_min_ps(over, most), light);
            } else { // the cloud's light in the two colours; Shroud that is no root's stays grey
                alignas(16) float f[4], g[4], o[4] = {};
                _mm_store_ps(f, fog), _mm_store_ps(g, c);
                const float bright = (f[0] + f[1] + f[2]) / 3.0f, plain = std::max(0.0f, 1.0f - green - red), glow = (0.55f + bright / 220.0f) * (look.night ? 0.75f : 1.0f);
                for (int k = 0; k < 3; ++k) o[k] = std::min(255.0f, f[k] * look.light[k] * plain + (look.cleared[k] * green + look.standing[k] * red) * glow);
                // the ground under it takes the same tint first: the red ground some Shroud glows on turned green to grey
                if (const float tinted = green + red; tinted > 0.0f) {
                    const float gray = 0.3f * g[0] + 0.59f * g[1] + 0.11f * g[2], strip = 0.8f * std::min(1.0f, m) * look.share;
                    for (int k = 0; k < 3; ++k) g[k] += (gray * (look.cleared[k] * green + look.standing[k] * red) / 170.0f - g[k] * tinted) * strip;
                }
                a = a * (1.0f - 0.2f * (green + red)); // (a strong colour: the ground stays readable)
                over = _mm_load_ps(o), c = _mm_load_ps(g);
            }
            c = lerp(c, over, a);
            if (rim > 0) c = lerp(c, rimColor, 0.48f * rim);
            const __m128i out = _mm_cvttps_epi32(_mm_min_ps(_mm_max_ps(c, none), most));
            const __m128i words = _mm_packs_epi32(out, out);
            px = (alpha << 24) | (static_cast<uint32_t>(_mm_cvtsi128_si32(_mm_packus_epi16(words, words))) & 0xffffffu);
        }
    }
}
} // namespace shroud_cloud
