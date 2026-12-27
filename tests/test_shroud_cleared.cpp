// The squares Deshrouded cleared, applied to rows of the HD map's Shroud levels
#include "../src/shroud_cleared.h"
#include "../src/shroud_progress.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do { if (!(c)) { std::printf("FAILED line %d: %s\n", __LINE__, #c); return 1; } } while (0)
using namespace shroud_cleared;
int Progress() { // each root's Shroud in its colour (shroud_progress.h)
    using namespace shroud_progress;
    auto b = std::make_unique<Block>();
    State s;
    CHECK(!Read(*b, s));
    b->magic = shroud_progress::kMagic, b->on = 1, b->roots = 79, b->side = shroud_progress::kSide, b->metres = shroud_progress::kMetres;
    std::memset(b->owner, kNoRoot, sizeof(b->owner));
    auto fill = [&](int x0, int z0, int x1, int z1, uint8_t root) {
        for (int z = z0; z < z1; ++z) for (int x = x0; x < x1; ++x) b->owner[z * shroud_progress::kSide + x] = root;
    };
    fill(10, 10, 20, 20, 3), fill(300, 300, 320, 320, 70); // 80..160 m, 2400..2560 m
    b->down[1] = b->cleared[1] = uint64_t(1) << (70 - 64);
    std::memset(b->area, 255, sizeof(b->area)), b->area[3] = 3, b->area[70] = 70;
    b->area[4] = b->area[6] = 3, b->down[0] = 1 << 4; // three roots of one area, one of them destroyed
    b->place[3][0] = b->place[3][1] = 120, b->place[70][0] = b->place[70][1] = 2480;
    b->sequence = 1;
    CHECK(!Read(*b, s)); // (being written)
    b->sequence = 2;
    CHECK(Read(*b, s) && s.on && s.Gone(70) && !s.Gone(3) && !s.Gone(-1) && !s.Gone(200));
    CHECK(s.At(120, 120) == kStanding && s.At(2480, 2480) == kCleared && s.At(1000, 1000) == kPlain);
    CHECK(s.At(195, 120) == kStanding && s.At(220, 120) == kPlain); // (48 m past the edge)
    CHECK(s.At(-5, 20000) == kPlain);
    CHECK(s.shows[3] && s.shows[70] && !s.shows[5]);
    int destroyed = 0;
    CHECK(s.Gone(4) && !s.Gone(6) && s.Area(4) == 3 && s.Area(5) == -1 && s.Shows(6) && !s.Shows(5) && !s.Clear(3) && s.Clear(70));
    CHECK(s.Needs(4, destroyed) == 3 && destroyed == 1 && s.Needs(70, destroyed) == 1 && destroyed == 1 && s.Needs(5, destroyed) == 0);
    CHECK(RootNear(s, 130, 130, 100) == 3 && RootNear(s, 2400, 2480, 100) == 70 && RootNear(s, 1000, 1000, 100) == -1);
    { // one root's Shroud as a shape: the box without it and the edge, with a patch of its own apart, a hole and a corner touching
        fill(24, 12, 27, 15, 3), fill(13, 13, 16, 16, kNoRoot), fill(20, 20, 22, 22, 3), fill(40, 10, 41, 11, 3);
        State t;
        CHECK(Read(*b, t));
        const Shape shape = ShapeOf(t, 3);
        CHECK(!shape.Empty() && ShapeOf(t, 5).Empty() && ShapeOf(t, -1).Empty() && ShapeOf(t, 200).Empty());
        auto in = [&](float x, float z) { // in the veil?
            for (size_t i = 0; i < shape.outside.size(); i += 3) {
                const P2 *p = &shape.outside[i];
                auto side = [&](P2 a, P2 c) { return (c.x - a.x) * (z - a.z) - (c.z - a.z) * (x - a.x); };
                const float u = side(p[0], p[1]), v = side(p[1], p[2]), w = side(p[2], p[0]);
                constexpr float e = 0.01f; // (on the seam of two is in both)
                if ((u > -e && v > -e && w > -e) || (u < e && v < e && w < e)) return true;
            }
            return false;
        };
        for (int z = 8; z < 23; ++z) // every square's middle (a little off, so as not to lie on a triangle's side)
            for (int x = 8; x < 42; ++x) CHECK(in(x * 8 + 4.13f, z * 8 + 4.07f) == (t.owner[z * shroud_progress::kSide + x] != 3));
        CHECK(shape.lines.size() == 4 || shape.lines.size() == 5); // (the edge, the hole, the two patches; the touching one may be apart)
        for (const auto& line : shape.lines) CHECK(line.size() > 4 && line.front().x == line.back().x && line.front().z == line.back().z);
    }
    Spots pins; // a root's pin: at the game's marker once one was seen, also when the next look finds none
    pins.Begin(s);
    CHECK(!pins.marked[3] && pins.at[3][0] == 120);
    pins.Offer(s, 200, 120, 300), pins.Offer(s, 160, 120, 300), pins.Offer(s, 250, 120, 300), pins.Offer(s, 1000, 1000, 300);
    CHECK(pins.marked[3] && pins.at[3][0] == 160 && !pins.marked[70]); // (the nearest one)
    pins.Begin(s);
    CHECK(pins.marked[3] && pins.at[3][0] == 160 && pins.at[70][0] == 2480);
    State elsewhere = s;
    elsewhere.place[3][0] = 500;
    pins.Begin(elsewhere);
    CHECK(!pins.marked[3] && pins.at[3][0] == 500);
    std::vector<uint32_t> px;
    CHECK(PaintTile(s, 0, 0, px) && PaintTile(s, 1, 1, px) && !PaintTile(s, 4, 4, px));
    CHECK(PaintTile(s, 0, 0, px));
    const uint32_t red = px[(255 - 15) * 256 + 15]; // rows from the north
    CHECK((red >> 24) > 90 && (red & 255) > 2 * (red >> 8 & 255) && px[(255 - 100) * 256 + 100] == 0);
    CHECK((px[(255 - 15) * 256 + 9] >> 24) > 0 && (px[(255 - 15) * 256 + 9] >> 24) < (red >> 24)); // (a soft edge)
    CHECK(PaintTile(s, 1, 1, px));
    const uint32_t green = px[(255 - (310 - 256)) * 256 + 310 - 256];
    CHECK((green >> 8 & 255) > 2 * (green & 255));
    for (const uint32_t p : px) CHECK((p & 255) <= (p >> 24) && (p >> 8 & 255) <= (p >> 24) && (p >> 16 & 255) <= (p >> 24)); // (times alpha)
    State other = s;
    CHECK(s.Same(other));
    other.down[0] = 8;
    CHECK(!s.Same(other));
    return 0;
}
int main() {
    Mask none, m;
    auto set = [](Mask& to, int x, int z) { const int i = z * kSide + x; to.bits[i >> 3] |= uint8_t(1 << (i & 7)), to.any = true; };
    for (int z = 10; z < 20; ++z) for (int x = 10; x < 20; ++x) set(m, x, z); // 160 .. 320 m
    static uint8_t row[10240];
    auto level = [&](const Mask& mask, int x, int z, int from) { std::memset(row, 3, sizeof(row)); mask.Apply(z, from, 10240, row); return row[x - from]; };
    CHECK(level(none, 240, 240, 0) == 3);
    CHECK(level(m, 240, 240, 0) == 0 && level(m, 165, 240, 0) == 0 && level(m, 314, 240, 0) == 0);
    CHECK(level(m, 150, 240, 0) == 3 && level(m, 330, 240, 0) == 3 && level(m, 240, 150, 0) == 3 && level(m, 240, 330, 0) == 3);
    CHECK(level(m, 161, 161, 0) == 3 && level(m, 172, 172, 0) == 0); // (corners are cut)
    CHECK(level(m, 9000, 9000, 0) == 3 && level(m, 0, 0, 0) == 3 && level(m, 10239, 10239, 0) == 3);
    for (int from : {0, 1, 100, 163, 171, 200}) // the same metre, wherever the row starts
        for (int z : {158, 163, 170, 200, 317, 322})
            for (int x = 200; x < 340; ++x) {
                const uint8_t whole = level(m, x, z, 0);
                CHECK(level(m, x, z, from) == whole);
            }
    Mask all;
    for (uint8_t& b : all.bits) b = 255;
    all.any = true;
    CHECK(level(all, 0, 0, 0) == 0 && level(all, 10239, 10239, 0) == 0 && level(all, 5000, 0, 0) == 0);
    CHECK(Differ(none, m, 200, 200, 260, 260) && Differ(none, m, 325, 200, 400, 260) && !Differ(none, m, 400, 200, 500, 260) && !Differ(m, m, 0, 0, 10240, 10240));
    if (Progress()) return 1;
    std::puts("shroud_cleared: ok");
}
