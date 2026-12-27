#pragma once
// "Shroud Root Progress" on the map (the user, 2026-12-26): the Shroud green where its Shroud Root is destroyed, red where
// the root still stands. Deshrouded tells which Shroud belongs to which root (its area_map.h, RootBlock): shared memory
// Local\GreeneyeDeshroudedRootAreas-<process id>. Rules only, no Windows (tests/test_shroud_cleared.cpp); shroud_progress.inl
// reads the block and draws.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace shroud_progress {
constexpr int kSide = 1280, kMetres = 8, kMaxRoots = 128;
constexpr uint8_t kNoRoot = 255;
constexpr uint32_t kMagic = 0x32525344; // "DSR2"
struct Block {
    uint32_t magic, sequence; // sequence: odd while written, up by two with every change
    uint32_t on;              // Deshrouded's Shroud Root Progress is in effect in this world
    uint32_t roots, side, metres;
    uint64_t down[2];         // a bit per root: destroyed
    uint64_t cleared[2];      // a bit per area: its Shroud is gone
    uint8_t area[kMaxRoots];  // root -> its area: its own number; another root's where several share one (cleared when all of
                              // them are destroyed: the Coldest Elixir Well has three); 255 none
    float place[kMaxRoots][2]; // x, z in metres
    uint8_t owner[kSide * kSide]; // [z * side + x], z from the south: the area, 255 none
};
enum Look : uint8_t { kPlain, kCleared, kStanding }; // no root's Shroud; its root destroyed; its root still there

// The colours of the two, 0..255
constexpr float kClearedRgb[3] = {84, 205, 92}, kStandingRgb[3] = {206, 58, 50};

struct State {
    bool on = false;
    int roots = 0;
    uint64_t down[2]{}, cleared[2]{};
    uint8_t area[kMaxRoots]{};
    float place[kMaxRoots][2]{};
    bool shows[kMaxRoots]{};           // any of the Shroud on the map is this area's
    std::vector<uint8_t> owner, grown; // grown: a little past the edges, as the HD map's Shroud zones are

    bool Gone(int root) const { return root >= 0 && root < roots && down[root >> 6] >> (root & 63) & 1; }
    bool Clear(int a) const { return a >= 0 && a < roots && cleared[a >> 6] >> (a & 63) & 1; }
    Look Of(uint8_t a) const { return a >= roots ? kPlain : Clear(a) ? kCleared : kStanding; }
    int Area(int root) const { return root >= 0 && root < roots && area[root] < roots ? area[root] : -1; }
    bool Shows(int root) const { return Area(root) >= 0 && shows[Area(root)]; }
    // The roots a root's area needs, itself too, and how many of them are destroyed
    int Needs(int root, int& destroyed) const {
        int all = destroyed = 0;
        for (int i = 0; i < roots && Area(root) >= 0; ++i)
            if (area[i] == area[root]) ++all, destroyed += Gone(i);
        return all;
    }
    Look At(int x, int z) const { // metres
        if (grown.empty()) return kPlain;
        return Of(grown[static_cast<size_t>(std::clamp(z / kMetres, 0, kSide - 1)) * kSide + std::clamp(x / kMetres, 0, kSide - 1)]);
    }
    bool Same(const State& o) const {
        return on == o.on && roots == o.roots && down[0] == o.down[0] && down[1] == o.down[1] && cleared[0] == o.cleared[0] &&
               cleared[1] == o.cleared[1] && !std::memcmp(area, o.area, sizeof(area)) && owner == o.owner && !std::memcmp(place, o.place, sizeof(place));
    }
};

// From a copy of the block. false: not (yet) one this build understands
inline bool Read(const Block& b, State& s) {
    if (b.magic != kMagic || b.sequence & 1 || b.side != kSide || b.metres != kMetres || b.roots > kMaxRoots) return false;
    s.on = b.on != 0, s.roots = static_cast<int>(b.roots);
    std::memcpy(s.down, b.down, sizeof(s.down)), std::memcpy(s.cleared, b.cleared, sizeof(s.cleared)), std::memcpy(s.area, b.area, sizeof(s.area));
    std::memcpy(s.place, b.place, sizeof(s.place));
    s.owner.assign(b.owner, b.owner + sizeof(b.owner));
    s.grown = s.owner;
    std::fill(std::begin(s.shows), std::end(s.shows), false);
    for (const uint8_t o : s.owner)
        if (o < s.roots) s.shows[o] = true;
    constexpr int kNear[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    std::vector<uint8_t> was;
    for (int pass = 0; pass < 6; ++pass) {
        was = s.grown;
        for (int z = 1; z < kSide - 1; ++z)
            for (int x = 1; x < kSide - 1; ++x) {
                const size_t at = static_cast<size_t>(z) * kSide + x;
                for (int n = 0; was[at] == kNoRoot && n < 8; ++n)
                    if (const uint8_t v = was[at + kNear[n][1] * kSide + kNear[n][0]]; v != kNoRoot) {
                        s.grown[at] = v;
                        break;
                    }
            }
    }
    return true;
}

// The game's own map (no HD pictures): 5 x 5 pictures of 256 x 256 pixels, a pixel 8 m, to lie over it. R,G,B,A bytes,
// colour already times alpha, rows north to south, ty from the south. false: nothing to see in this one
constexpr int kTilePx = 256, kAcross = kSide / kTilePx;
inline bool PaintTile(const State& s, int tx, int ty, std::vector<uint32_t>& out) {
    out.assign(static_cast<size_t>(kTilePx) * kTilePx, 0);
    if (s.owner.empty()) return false;
    bool any = false;
    for (int v = 0; v < kTilePx; ++v)
        for (int u = 0; u < kTilePx; ++u) {
            const int x = tx * kTilePx + u, z = (ty + 1) * kTilePx - 1 - v;
            int cleared = 0, standing = 0; // of 16: soft edges
            for (int dz = -1; dz <= 1; ++dz)
                for (int dx = -1; dx <= 1; ++dx) {
                    const Look l = s.Of(s.owner[static_cast<size_t>(std::clamp(z + dz, 0, kSide - 1)) * kSide + std::clamp(x + dx, 0, kSide - 1)]);
                    const int w = (dx ? 1 : 2) * (dz ? 1 : 2);
                    cleared += l == kCleared ? w : 0, standing += l == kStanding ? w : 0;
                }
            if (!cleared && !standing) continue;
            any = true;
            const float a = 0.46f * (cleared + standing) / 16.0f, g = static_cast<float>(cleared) / (cleared + standing);
            uint32_t px = static_cast<uint32_t>(a * 255.0f) << 24;
            for (int c = 0; c < 3; ++c) px |= static_cast<uint32_t>((kClearedRgb[c] * g + kStandingRgb[c] * (1 - g)) * a) << (c * 8);
            out[static_cast<size_t>(v) * kTilePx + u] = px;
        }
    return any;
}

// Which root a marker of the game stands for: the nearest one within reach, -1 none
inline int RootNear(const State& s, float x, float z, float reach) {
    int best = -1;
    float bestD = reach * reach;
    for (int i = 0; i < s.roots; ++i) {
        const float dx = s.place[i][0] - x, dz = s.place[i][1] - z, d = dx * dx + dz * dz;
        if (d < bestD) bestD = d, best = i;
    }
    return best;
}

// One area's Shroud as a shape, for the pin under the pointer (its patches lie apart: which root clears what wasn't clear;
// the user, 2026-12-26). In metres, x east, z north.
struct P2 { float x, z; };
struct Shape {
    float x0 = 0, z0 = 0, x1 = 0, z1 = 0;  // a box round all of it; x1 <= x0: this root has no Shroud on the map
    std::vector<P2> outside;                // triangles, three corners each: the box without the Shroud
    std::vector<std::vector<P2>> lines;     // the edges; a closed one has its first point again at the end
    bool Empty() const { return !(x1 > x0); }
};
inline Shape ShapeOf(const State& s, int root) {
    Shape out;
    if (root < 0 || root >= s.roots || s.owner.empty()) return out;
    int ax = kSide, az = kSide, bx = -1, bz = -1;
    for (int z = 0; z < kSide; ++z)
        for (int x = 0; x < kSide; ++x)
            if (s.owner[static_cast<size_t>(z) * kSide + x] == root) ax = std::min(ax, x), bx = std::max(bx, x), az = std::min(az, z), bz = std::max(bz, z);
    if (bx < 0) return out;
    ax -= 2, az -= 2, bx += 2, bz += 2;
    const int w = bx - ax + 1, h = bz - az + 1; // nodes: the middles of the squares
    auto own = [&](int x, int z) { return x >= 0 && z >= 0 && x < kSide && z < kSide && s.owner[static_cast<size_t>(z) * kSide + x] == root; };
    std::vector<float> f(static_cast<size_t>(w) * h); // over 0.5: its Shroud; evened out with the squares around for a smooth edge
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            int sum = 0;
            for (int dz = -1; dz <= 1; ++dz)
                for (int dx = -1; dx <= 1; ++dx) sum += own(ax + i + dx, az + j + dz) ? (dx ? 1 : 2) * (dz ? 1 : 2) : 0;
            f[static_cast<size_t>(j) * w + i] = own(ax + i, az + j) ? std::max(sum / 16.0f, 0.6f) : std::min(sum / 16.0f, 0.4f);
        }
    auto at = [&](int i, int j) { return f[static_cast<size_t>(j) * w + i]; };
    auto px = [&](float i) { return (ax + i + 0.5f) * kMetres; };
    auto pz = [&](float j) { return (az + j + 0.5f) * kMetres; };
    out.x0 = px(0), out.z0 = pz(0), out.x1 = px(static_cast<float>(w - 1)), out.z1 = pz(static_cast<float>(h - 1));
    auto tri = [&](P2 a, P2 b, P2 c) { out.outside.push_back(a), out.outside.push_back(b), out.outside.push_back(c); };
    auto box = [&](int i0, int j0, int i1, int j1) {
        const P2 a{px(float(i0)), pz(float(j0))}, b{px(float(i1)), pz(float(j0))}, c{px(float(i1)), pz(float(j1))}, d{px(float(i0)), pz(float(j1))};
        tri(a, b, c), tri(a, c, d);
    };
    // the edge's pieces: from one side of a square of four nodes to another. A side's number: horizontal ones first
    struct Piece { int from, to; };
    std::vector<Piece> pieces;
    const int across = w * h;
    auto cut = [&](int side) { // where the edge crosses this side
        const bool up = side >= across;
        const int n = up ? side - across : side, i = n % w, j = n / w;
        const float a = at(i, j), b = up ? at(i, j + 1) : at(i + 1, j), t = (0.5f - a) / (b - a);
        return up ? P2{px(float(i)), pz(j + t)} : P2{px(i + t), pz(float(j))};
    };
    struct Run { int from, to, since; };
    std::vector<Run> open, row; // boxes of squares wholly outside, joined over rows
    for (int j = 0; j + 1 < h; ++j) {
        row.clear();
        for (int i = 0; i + 1 < w; ++i) {
            const int k = (at(i, j) > 0.5f) | (at(i + 1, j) > 0.5f) << 1 | (at(i + 1, j + 1) > 0.5f) << 2 | (at(i, j + 1) > 0.5f) << 3;
            if (k == 15) continue;
            if (!k) {
                if (!row.empty() && row.back().to == i) ++row.back().to;
                else row.push_back({i, i + 1, j});
                continue;
            }
            const int n = j * w + i, sides[4] = {n, across + n + 1, n + w, across + n}; // south, east, north, west
            const P2 corner[4] = {{px(float(i)), pz(float(j))}, {px(float(i + 1)), pz(float(j))}, {px(float(i + 1)), pz(float(j + 1))}, {px(float(i)), pz(float(j + 1))}};
            // round the square: its corners outside and the cuts between; two opposite corners inside stay apart
            if (k == 5 || k == 10) {
                const int first = k == 5 ? 1 : 0; // the corners outside: a six-sided middle
                P2 poly[6];
                int m = 0;
                for (int c = 0; c < 4; ++c) {
                    if ((c & 1) == first) poly[m++] = corner[c];
                    poly[m++] = cut(sides[c]);
                }
                for (int c = 1; c + 1 < m; ++c) tri(poly[0], poly[c], poly[c + 1]);
                for (int c = 1 - first; c < 4; c += 2) pieces.push_back({sides[(c + 3) & 3], sides[c]});
                continue;
            }
            P2 poly[5];
            int m = 0, ends[2] = {-1, -1};
            for (int c = 0; c < 4; ++c) {
                const bool in = k >> c & 1, next = k >> ((c + 1) & 3) & 1;
                if (!in) poly[m++] = corner[c];
                if (in != next) poly[m++] = cut(sides[c]), ends[in ? 0 : 1] = sides[c];
            }
            for (int c = 1; c + 1 < m; ++c) tri(poly[0], poly[c], poly[c + 1]);
            pieces.push_back({ends[0], ends[1]});
        }
        for (Run& r : row)
            for (const Run& o : open)
                if (o.from == r.from && o.to == r.to) r.since = o.since;
        for (const Run& o : open)
            if (std::none_of(row.begin(), row.end(), [&](const Run& r) { return r.from == o.from && r.to == o.to; })) box(o.from, o.since, o.to, j);
        open = row;
    }
    for (const Run& o : open) box(o.from, o.since, o.to, h - 1);
    // the pieces put together to lines (each side is in two pieces, one on either side of it)
    std::vector<int> ends(static_cast<size_t>(across) * 2 * 2, -1);
    for (int p = 0; p < static_cast<int>(pieces.size()); ++p)
        for (const int side : {pieces[p].from, pieces[p].to}) ends[side * 2 + (ends[side * 2] >= 0)] = p;
    std::vector<bool> used(pieces.size());
    for (int p = 0; p < static_cast<int>(pieces.size()); ++p) {
        if (used[p]) continue;
        std::vector<P2> line{cut(pieces[p].from)};
        for (int q = p, side = pieces[p].from; q >= 0 && !used[q];) {
            used[q] = true;
            side = pieces[q].from == side ? pieces[q].to : pieces[q].from;
            line.push_back(cut(side));
            q = ends[side * 2] == q ? ends[side * 2 + 1] : ends[side * 2];
        }
        out.lines.push_back(std::move(line));
    }
    return out;
}

// Where each root's pin stands: at the game's marker for it, else at the root itself. A marker found once is kept: with
// its row off the game's list holds it in one look and not in the next, and the pins hopped between the two (the user, 2026-12-26)
struct Spots {
    float at[kMaxRoots][2]{};
    bool marked[kMaxRoots]{};
    float best[kMaxRoots]{};
    float of[kMaxRoots][2]{}; // the roots' places these belong to
    int roots = -1;
    void Begin(const State& s) {
        if (roots == s.roots && !std::memcmp(of, s.place, sizeof(of))) return;
        roots = s.roots;
        std::memcpy(of, s.place, sizeof(of)), std::memcpy(at, s.place, sizeof(at));
        for (int i = 0; i < kMaxRoots; ++i) marked[i] = false, best[i] = 1e9f;
    }
    void Offer(const State& s, float x, float z, float reach) { // a marker the game has now
        const int root = RootNear(s, x, z, reach);
        if (root < 0) return;
        const float d = std::hypot(s.place[root][0] - x, s.place[root][1] - z);
        if (d < best[root]) best[root] = d, at[root][0] = x, at[root][1] = z, marked[root] = true;
    }
};
} // namespace shroud_progress
