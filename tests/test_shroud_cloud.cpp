// The Shroud's colours over an HD map picture (src/shroud_cloud.h): the fast way against the plain one it replaced
// (2026-12-29), which is kept here word for word. No colour of any pixel may differ by more than one step of 255.
#include "../src/shroud_cloud.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <random>
using namespace shroud_cloud;
namespace before {
inline void CloudAt(const Cloud& cloud, float u, float v, float* rgb) { // the cloud texture, repeating, smoothed
    u -= std::floor(u / 256.0f) * 256.0f, v -= std::floor(v / 256.0f) * 256.0f;
    const int x0 = static_cast<int>(u) & 255, y0 = static_cast<int>(v) & 255, x1 = (x0 + 1) & 255, y1 = (y0 + 1) & 255;
    const float fx = u - std::floor(u), fy = v - std::floor(v);
    const float* t = cloud.rgb;
    for (int c = 0; c < 3; ++c)
        rgb[c] = (t[(y0 * 256 + x0) * 3 + c] * (1 - fx) + t[(y0 * 256 + x1) * 3 + c] * fx) * (1 - fy) +
                 (t[(y1 * 256 + x0) * 3 + c] * (1 - fx) + t[(y1 * 256 + x1) * 3 + c] * fx) * fy;
}
inline float LumAt(const Cloud& cloud, float u, float v) {
    u -= std::floor(u / 256.0f) * 256.0f, v -= std::floor(v / 256.0f) * 256.0f;
    const int x0 = static_cast<int>(u) & 255, y0 = static_cast<int>(v) & 255, x1 = (x0 + 1) & 255, y1 = (y0 + 1) & 255;
    const float fx = u - std::floor(u), fy = v - std::floor(v);
    const float* t = cloud.lum;
    return (t[y0 * 256 + x0] * (1 - fx) + t[y0 * 256 + x1] * fx) * (1 - fy) + (t[y1 * 256 + x0] * (1 - fx) + t[y1 * 256 + x1] * fx) * fy;
}

void Paint(std::vector<uint32_t>& rgba, const Look& look, const Sums& sums, const Cloud& cloud) {
    const int W = sums.W, H = sums.H, cs = sums.cs, mx0 = sums.mx0, mz0 = sums.mz0;
    const uint32_t *sumM = sums.shroud, *sumD = sums.deadly, *sumGreen = sums.green, *sumHigh = sums.high;
    const bool progress = sumGreen != nullptr, rimOn = look.rim, night = look.night;
    const float west = look.west, north = look.north, ppm = look.ppm, share = look.share, lr = look.light[0], lg = look.light[1], lb = look.light[2];
    const float mpp = 1.0f / ppm, R = std::max(8.0f, mpp);
    struct Edge { int at; float part; };
    auto edgeAt = [](float cells, int n) {
        const float c = std::clamp(cells, 0.0f, static_cast<float>(n));
        const int at = std::min(static_cast<int>(c), n - 1);
        return Edge{at, c - at};
    };
    auto rowSums = [&](const uint32_t* t, float half, float z, std::vector<float>& out) {
        const Edge n = edgeAt((mz0 - z - half) / cs, H), s = edgeAt((mz0 - z + half) / cs, H);
        const uint32_t *n0 = t + static_cast<size_t>(n.at) * (W + 1), *n1 = n0 + W + 1;
        const uint32_t *s0 = t + static_cast<size_t>(s.at) * (W + 1), *s1 = s0 + W + 1;
        for (int c = 0; c <= W; ++c)
            out[c] = static_cast<float>(s0[c] - n0[c]) + static_cast<float>(s1[c] - s0[c]) * s.part - static_cast<float>(n1[c] - n0[c]) * n.part;
    };
    auto between = [](const std::vector<float>& sums, const Edge& w, const Edge& e) {
        return sums[e.at] + (sums[e.at + 1] - sums[e.at]) * e.part - sums[w.at] - (sums[w.at + 1] - sums[w.at]) * w.part;
    };
    const float nearR = std::max(0.5f, mpp * 0.65f); // the islands' own, smaller box (wider, and small islands never came clear)
    const float perBox = (cs / (2 * R)) * (cs / (2 * R)), perNear = (cs / (2 * nearR)) * (cs / (2 * nearR)) / 16.0f;
    struct Column { float x; Edge west, east, nearWest, nearEast; };
    Column columns[kSize];
    for (int u = 0; u < kSize; ++u) {
        const float x = west + (u + 0.5f) / ppm, at = x - mx0;
        columns[u] = {x, edgeAt((at - R) / cs, W), edgeAt((at + R) / cs, W), edgeAt((at - nearR) / cs, W), edgeAt((at + nearR) / cs, W)};
    }
    std::vector<float> lineM(W + 1), lineD(W + 1), lineHigh(W + 1), lineGreen(W + 1);
    // The cloud's detail finer than about two pixels is left out (its average instead): point samples gave each detail
    // level its own billow pattern, which seemed to crawl while zooming (the user, 2026-12-12).
    auto keep = [&](float texelMetres) { return std::clamp(texelMetres / mpp - 1.0f, 0.0f, 1.0f); }; // 1 from 2 px a texel, 0 at 1
    const float wBase = keep(10.0f), wMid = keep(10.0f / 6.0f), wFine = keep(10.0f / 13.0f);
    for (int v = 0; v < kSize; ++v) {
        const float z = north - (v + 0.5f) / ppm;
        rowSums(sumM, R, z, lineM);
        if (lineM[W] <= 0) continue;
        rowSums(sumD, R, z, lineD);
        if (progress) rowSums(sumGreen, R, z, lineGreen);
        if (sumHigh) rowSums(sumHigh, nearR, z, lineHigh);
        for (int u = 0; u < kSize; ++u) {
            uint32_t& px = rgba[static_cast<size_t>(v) * kSize + u];
            const uint32_t alpha = px >> 24;
            if (!alpha) continue;
            const Column& col = columns[u];
            const float x = col.x;
            float m = std::min(between(lineM, col.west, col.east) * perBox, 1.0f);
            if (m <= 1e-4f) continue;
            float dead = std::clamp(between(lineD, col.west, col.east) * perBox, 0.0f, m);
            const float ms = m * m * (3 - 2 * m); // (smoothstep: soft at both ends of the fade; deadly keeps its share)
            float green = progress ? std::clamp(between(lineGreen, col.west, col.east) * perBox, 0.0f, m) / m : 0.0f, red = progress ? dead / m : 0.0f; // of the Shroud here
            dead *= ms / m, m = ms;
            // Keep the broad outer cloud fade, but resolve islands with a much
            // smaller footprint. Sample in world space across tile boundaries.
            float rim = 0.f;
            if (sumHigh) {
                const float high = std::clamp(between(lineHigh, col.nearWest, col.nearEast) * perNear, 0.0f, 1.0f);
                if (rimOn) rim = 4.f * high * (1.f-high) * m * share;
                const float cover = 1.f - high*high*(3.f-2.f*high);
                dead *= cover;
                m *= cover;
            }
            float r = static_cast<float>(px & 0xff), g = static_cast<float>((px >> 8) & 0xff), b = static_cast<float>((px >> 16) & 0xff);
            // the ground greyed (cool), so nothing under the Shroud keeps a colour of its own
            const float grey = (r + g + b) / 3.0f, kg = 0.92f * m * share;
            r += (grey * 0.82f - r) * kg, g += (grey * 0.92f - g) * kg, b += (grey - b) * kg;
            // the cloud: the game's texture twice, 10 m a texel, with finer billows from the same texture
            const float cu = x * 0.1f, cv = z * 0.1f;
            float c1[3], c2[3];
            CloudAt(cloud, cu, cv, c1), CloudAt(cloud, cu + 25.6f, cv + 38.4f, c2);
            for (int c = 0; c < 3; ++c) c1[c] = cloud.mean[c] + (c1[c] - cloud.mean[c]) * wBase, c2[c] = cloud.mean[c] + (c2[c] - cloud.mean[c]) * wBase;
            const float puff = std::clamp((wMid > 0 ? 0.6f * wMid * LumAt(cloud, cu * 6.0f + 31.0f, cv * 6.0f + 18.6f) : 0.0f) +
                                              (wFine > 0 ? 0.4f * wFine * LumAt(cloud, cu * 13.0f + 97.0f, cv * 13.0f + 58.2f) : 0.0f),
                                          -2.0f, 2.0f);
            const float lift = 0.75f * (1.0f + 0.22f * puff);
            const float cr = (c1[0] + c2[0]) * lift, cg = (c1[1] + c2[1]) * lift, cb = (c1[2] + c2[2]) * lift;
            // deadly: the same cloud, its hue turned to a dusky rose
            const float d = m > 0 ? dead / m : 0.0f;
            float sr = std::min(255.0f, cr + (cb + 10.0f - cr) * d) * lr, sg = std::min(255.0f, cg + (cr * 0.85f - cg) * d) * lg,
                  sb = std::min(255.0f, cb + ((cg + cr) * 0.42f + 6.0f - cb) * d) * lb;
            float a = std::clamp(0.56f * m * (0.86f + 0.14f * puff), 0.0f, 0.9f) * share;
            if (progress) { // the cloud's light in the two colours; Shroud that is no root's stays grey
                const float light = (cr + cg + cb) / 3.0f, plain = std::max(0.0f, 1.0f - green - red), glow = (0.55f + light / 220.0f) * (night ? 0.75f : 1.0f);
                float s[3] = {cr * lr, cg * lg, cb * lb};
                for (int c = 0; c < 3; ++c)
                    s[c] = std::min(255.0f, s[c] * plain + (look.cleared[c] * green + look.standing[c] * red) * glow);
                sr = s[0], sg = s[1], sb = s[2];
                // the ground under it takes the same tint first: the red ground some Shroud glows on turned green to grey
                if (const float tinted = green + red; tinted > 0.0f) {
                    const float gray = 0.3f * r + 0.59f * g + 0.11f * b, strip = 0.8f * std::min(1.0f, m) * share;
                    auto tint = [&](int c) { return gray * (look.cleared[c] * green + look.standing[c] * red) / 170.0f; };
                    r += (tint(0) - r * tinted) * strip, g += (tint(1) - g * tinted) * strip, b += (tint(2) - b * tinted) * strip;
                }
                a = a * (1.0f - 0.2f * (green + red)); // (a strong colour: the ground stays readable)
            }
            r += (sr - r) * a, g += (sg - g) * a, b += (sb - b) * a;
            const float edge = 0.48f * rim;
            r += (255.f*lr-r)*edge, g += (225.f*lg-g)*edge, b += (157.f*lb-b)*edge;
            px = (alpha << 24) | (static_cast<uint32_t>(std::clamp(b, 0.0f, 255.0f)) << 16) | (static_cast<uint32_t>(std::clamp(g, 0.0f, 255.0f)) << 8) |
                 static_cast<uint32_t>(std::clamp(r, 0.0f, 255.0f));
        }
    }
}
} // namespace before

int main() {
    std::mt19937 rng(7);
    std::vector<float> rgb(kSize * kSize * 3), lum(kSize * kSize);
    for (int i = 0; i < kSize * kSize; ++i) {
        const float l = 60.0f + rng() % 90;
        rgb[i * 3] = l * 0.8f, rgb[i * 3 + 1] = l * 0.95f, rgb[i * 3 + 2] = l * 1.1f, lum[i] = (l - 104.5f) / 26.0f;
    }
    const float mean[3] = {83.6f, 99.3f, 115.0f}, cleared[3] = {84, 205, 92}, standing[3] = {206, 58, 50};
    const Cloud cloud{rgb.data(), lum.data(), mean};
    int cases = 0;
    double slow = 0, fast = 0;
    size_t off = 0, all = 0;
    // every detail level; Shroud nowhere at the edges / everywhere, some / all / none of it deadly, raised ground, the roots' progress, night
    for (const float ppm : {8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.125f})
        for (int kind = 0; kind < 16; ++kind) {
            const bool everywhere = kind % 4 == 1 || kind % 4 == 2, allDeadly = kind % 4 == 2, noDeadly = kind % 4 == 3, high = kind & 4, progress = kind & 8;
            const float metres = kSize / ppm, west = std::floor(9000.0f / metres / 2) * metres, north = std::floor(7000.0f / metres / 2) * metres + metres;
            const float mpp = 1.0f / ppm, R = std::max(8.0f, mpp);
            const int cs = std::max(1, static_cast<int>(mpp * 0.5f)), mx0 = static_cast<int>(std::floor(west - R)) - cs, mz0 = static_cast<int>(std::ceil(north + R)) + cs;
            const int W = static_cast<int>(std::ceil((metres + 2 * R) / cs)) + 3, H = W;
            std::vector<uint32_t> m((W + 1) * (H + 1)), d(m.size()), g(m.size()), h(m.size());
            const float cx = W * 0.4f, cy = H * 0.55f, r = W * 0.33f;
            for (int y = 0; y < H; ++y) {
                uint32_t a = 0, b = 0, c = 0, e = 0;
                for (int x = 0; x < W; ++x) {
                    const float away = std::hypot(x - cx, y - cy);
                    const bool in = everywhere || away < r, dead = in && !noDeadly && (allDeadly || x > y);
                    a += in, b += dead, c += in && !dead && x % 7, e += high && std::hypot(x - cx - 4, y - cy + 3) < W * 0.12f ? 16u : 0u;
                    const size_t at = static_cast<size_t>(y + 1) * (W + 1) + x + 1, up = at - (W + 1);
                    m[at] = m[up] + a, d[at] = d[up] + b, g[at] = g[up] + c, h[at] = h[up] + e;
                }
            }
            const bool night = kind == 6 || kind == 9 || kind == 13;
            const Look look{west, north, ppm, kind == 5 ? 0.4f : 1.0f, kind != 7, night, {night ? 0.4f : 1.0f, night ? 0.39f : 1.0f, night ? 0.48f : 1.0f}, cleared, standing};
            const Sums sums{W, H, cs, mx0, mz0, m.data(), d.data(), progress ? g.data() : nullptr, high ? h.data() : nullptr};
            std::vector<uint32_t> ground(kSize * kSize);
            for (uint32_t& p : ground) p = (rng() & 0xffffffu) | (rng() % 50 ? 255u : rng() % 256) << 24;
            std::vector<uint32_t> x = ground, y = ground;
            const auto t0 = std::chrono::steady_clock::now();
            before::Paint(x, look, sums, cloud);
            const auto t1 = std::chrono::steady_clock::now();
            Paint(y.data(), look, sums, cloud);
            const auto t2 = std::chrono::steady_clock::now();
            slow += std::chrono::duration<double, std::milli>(t1 - t0).count(), fast += std::chrono::duration<double, std::milli>(t2 - t1).count(), ++cases;
            assert(x != ground); // (there was something to paint)
            for (size_t i = 0; i < x.size(); ++i) {
                assert((x[i] >> 24) == (y[i] >> 24));
                for (int c = 0; c < 24; c += 8) {
                    const int by = std::abs(static_cast<int>((x[i] >> c) & 0xff) - static_cast<int>((y[i] >> c) & 0xff));
                    if (by > 1) std::printf("%.3f px/m kind %d pixel %zu colour %d: %08x, was %08x\n", ppm, kind, i, c / 8, y[i], x[i]);
                    assert(by <= 1);
                    off += by, ++all;
                }
            }
            // no Shroud anywhere: nothing touched
            std::vector<uint32_t> none(m.size(), 0), z = ground;
            Paint(z.data(), look, {W, H, cs, mx0, mz0, none.data(), none.data(), nullptr, nullptr}, cloud);
            assert(z == ground);
        }
    assert(off * 50 < all); // (a step of 255 off in fewer than one in fifty)
    std::printf("PASS: the Shroud over a picture as before (%d kinds, %.3f%% of the colours one step off), %.2f ms each, was %.2f\n", cases, 100.0 * off / all, fast / cases, slow / cases);
}
