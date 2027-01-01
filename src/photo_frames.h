// A base photo in more than one shot (the user, 2026-12-28: "It would also need to apply to base images as well", of the
// 8 px a metre pictures). The frame the photo is made from has the player's own render resolution (before the upscaler):
// 660 lines at 2560 x 1600 with DLSS Balanced, 3.7 px a metre over a 160 m base. Where that is less than the pictures
// round the base have, the camera stays where the first shot was taken from and turns to one part of the base after the
// other with a narrower view. From the same spot nothing shifts between the shots, however tall the buildings, so they
// join without seams. Pure arithmetic, tested in tests/test_photo_frames.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
namespace photo_frames {

constexpr int kMostCells = 3;    // a side
constexpr float kMargin = 3.0f;  // metres past a part's edge

// The square of a base's photo: its build zone (the longer side, at most 200 m) and kFade metres of the ground round it,
// where the photo fades into the map. Up to 1.5.6 it faded inside the zone, so of a wall along the border only the inner
// edge showed ("the mod only shows the very inside border of the walkway on it", spyke1021, bug 1206912).
constexpr float kFade = 8.0f, kMostHalf = 100.0f;
struct Square {
    float x = 0, z = 0, half = 0, zone = 0; // the middle, half the photo's side, half the zone's
    float West() const { return x - half; }
    float North() const { return z + half; }
};
inline Square SquareOf(float minX, float minZ, float maxX, float maxZ) {
    Square s;
    s.x = (minX + maxX) * 0.5f, s.z = (minZ + maxZ) * 0.5f;
    s.zone = std::min(kMostHalf, std::max(maxX - minX, maxZ - minZ) * 0.5f);
    s.half = s.zone + kFade;
    return s;
}
// Is a photo (its north-west corner and side) this base's? Before: of the square up to 1.5.6, without the ground round it
enum class Fit { No, Before, Now };
inline Fit FitOf(const Square& s, float west, float north, float side) {
    auto is = [&](float half) { return std::fabs(west - (s.x - half)) < 1.0f && std::fabs(north - (s.z + half)) < 1.0f && std::fabs(side - 2.0f * half) < 2.0f; };
    return is(s.half) ? Fit::Now : is(s.zone) ? Fit::Before : Fit::No;
}
// Two photos of the same base, whatever their size (its altar upgraded, or one of them of before)
inline bool SameMiddle(float westA, float northA, float sideA, float westB, float northB, float sideB) {
    return std::fabs(westA + sideA * 0.5f - westB - sideB * 0.5f) < 1.0f && std::fabs(northA - sideA * 0.5f - northB + sideB * 0.5f) < 1.0f;
}
// How much of the photo shows, by the metres from its edge: all of it in the whole zone
inline float ShownAt(float metres) {
    const float e = std::clamp(metres / kFade, 0.0f, 1.0f);
    return e * e * (3.0f - 2.0f * e);
}

// A camera over the ground plane y = 0. The axes are the ones live_view::PoseOutput gives the game: north up, turned by
// yaw, looking down by tilt; then the picture is turned by roll round its middle, so a part that lies to the north-east
// still has north up and its square fills the frame.
struct View {
    double x = 0, y = 0, z = 0;
    double r[3]{}, u[3]{}, f[3]{};
};
// The live view's settings: it looks at a spot of the ground (atX, atZ) from dist metres away
struct Aim {
    float yaw = 0, tilt = 0, dist = 0, atX = 0, atZ = 0, roll = 0;
};
inline View From(const Aim& a) {
    const double cy = std::cos(static_cast<double>(a.yaw)), sy = std::sin(static_cast<double>(a.yaw)), ct = std::cos(static_cast<double>(a.tilt)), st = std::sin(static_cast<double>(a.tilt));
    View v;
    v.r[0] = cy, v.r[1] = 0, v.r[2] = sy;
    v.f[0] = -sy * ct, v.f[1] = -st, v.f[2] = cy * ct;
    v.u[0] = v.f[1] * v.r[2] - v.f[2] * v.r[1], v.u[1] = v.f[2] * v.r[0] - v.f[0] * v.r[2], v.u[2] = v.f[0] * v.r[1] - v.f[1] * v.r[0];
    const double cr = std::cos(static_cast<double>(a.roll)), sr = std::sin(static_cast<double>(a.roll));
    for (int i = 0; i < 3; ++i) {
        const double r = v.r[i], u = v.u[i];
        v.r[i] = r * cr + u * sr, v.u[i] = u * cr - r * sr;
    }
    v.x = a.atX - v.f[0] * a.dist, v.y = -v.f[1] * a.dist, v.z = a.atZ - v.f[2] * a.dist;
    return v;
}
// The settings that look at another spot of the ground from where v stands
inline Aim Turn(const View& v, float atX, float atZ) {
    const double dx = atX - v.x, dz = atZ - v.z, flat = std::sqrt(dx * dx + dz * dz);
    Aim a;
    a.atX = atX, a.atZ = atZ;
    a.dist = static_cast<float>(std::sqrt(flat * flat + v.y * v.y));
    a.tilt = static_cast<float>(std::atan2(v.y, flat));
    a.yaw = flat > 1e-6 ? static_cast<float>(std::atan2(-dx, dz)) : 0.0f;
    a.roll = -a.yaw;
    return a;
}
// Where a spot of the ground is on a frame of w x h pixels whose height spans the view angle fov (radians)
struct Lens {
    View view;
    double focal = 1, cx = 0, cy = 0;
    Lens(const View& v, float fov, unsigned w, unsigned h) : view(v), focal(h * 0.5 / std::tan(fov * 0.5)), cx(w * 0.5), cy(h * 0.5) {}
    bool At(double x, double z, float& px, float& py) const {
        const double d[3] = {x - view.x, -view.y, z - view.z};
        const double deep = d[0] * view.f[0] + d[1] * view.f[1] + d[2] * view.f[2];
        if (deep < 1.0) return false;
        px = static_cast<float>(cx + focal * (d[0] * view.r[0] + d[1] * view.r[1] + d[2] * view.r[2]) / deep);
        py = static_cast<float>(cy - focal * (d[0] * view.u[0] + d[1] * view.u[1] + d[2] * view.u[2]) / deep);
        return true;
    }
    double Scale() const { return focal / view.y; } // frame pixels a metre straight below
};

// Parts a side: 1 where the one shot has 85% of the pictures' detail or more
inline int CellsPerSide(unsigned frameHeight, float shotScale, float ppm, float side) {
    if (!frameHeight || !(shotScale > 0) || !(ppm > 0) || shotScale >= ppm * 0.85f) return 1;
    for (int n = 2; n < kMostCells; ++n)
        if (frameHeight / (side / n + 2 * kMargin) >= ppm * 0.85f) return n;
    return kMostCells;
}
// Part i (0 .. n*n - 1, west to east, then north to south): its middle and the view angle that holds it
struct Cell {
    float x, z, half;
};
inline Cell Part(int i, int n, float middleX, float middleZ, float side) {
    const float s = side / n;
    return {middleX - side * 0.5f + s * (i % n + 0.5f), middleZ + side * 0.5f - s * (i / n + 0.5f), s * 0.5f};
}
inline float FovFor(const Cell& c, float height) { return 2.0f * std::atan((c.half + kMargin) / height); }
inline int PartAt(float x, float z, int n, float middleX, float middleZ, float side) {
    const int i = std::clamp(static_cast<int>((x - (middleX - side * 0.5f)) / side * n), 0, n - 1), j = std::clamp(static_cast<int>(((middleZ + side * 0.5f) - z) / side * n), 0, n - 1);
    return j * n + i;
}

// The average of a square of the frame, box pixels a side (at least 1: that is the plain blend of the four pixels
// round the spot), with the pixels at its edge counted by their share. rgb: w * h * 3. False off the frame.
inline bool Sample(const float* rgb, unsigned w, unsigned h, float px, float py, float box, float out[3]) {
    box = std::max(box, 1.0f);
    const float ax = px - box * 0.5f, bx = px + box * 0.5f, ay = py - box * 0.5f, by = py + box * 0.5f;
    if (!(ax >= 0) || !(ay >= 0) || !(bx <= static_cast<float>(w)) || !(by <= static_cast<float>(h))) return false;
    const int x0 = static_cast<int>(ax), y0 = static_cast<int>(ay), x1 = std::min(static_cast<int>(std::ceil(bx)), static_cast<int>(w)), y1 = std::min(static_cast<int>(std::ceil(by)), static_cast<int>(h));
    float sum[3] = {0, 0, 0}, all = 0;
    for (int y = y0; y < y1; ++y) {
        const float hy = std::min(by, y + 1.0f) - std::max(ay, static_cast<float>(y));
        if (hy <= 0) continue;
        const float* row = rgb + (static_cast<size_t>(y) * w + x0) * 3;
        for (int x = x0; x < x1; ++x, row += 3) {
            const float s = (std::min(bx, x + 1.0f) - std::max(ax, static_cast<float>(x))) * hy;
            if (s <= 0) continue;
            sum[0] += row[0] * s, sum[1] += row[1] * s, sum[2] += row[2] * s, all += s;
        }
    }
    if (!(all > 0)) return false;
    for (int c = 0; c < 3; ++c) out[c] = sum[c] / all;
    return true;
}

} // namespace photo_frames
