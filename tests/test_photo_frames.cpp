#include "../src/photo_frames.h"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace photo_frames;
namespace {
// the ground's colour at a spot, smooth enough to be compared after two samplings, and a tower's roof 25 m up
float Ground(double x, double z) { return static_cast<float>(100 + 50 * std::sin(x * 0.35) + 40 * std::cos(z * 0.27) + 20 * std::sin((x + z) * 0.11)); }
// what the camera at v sees along one frame pixel
float Seen(const Lens& l, unsigned px, unsigned py) {
    const double a = (px + 0.5 - l.cx) / l.focal, b = -(py + 0.5 - l.cy) / l.focal;
    double d[3];
    for (int i = 0; i < 3; ++i) d[i] = l.view.f[i] + l.view.r[i] * a + l.view.u[i] * b;
    const double roof = (25.0 - l.view.y) / d[1], rx = l.view.x + d[0] * roof, rz = l.view.z + d[2] * roof;
    if (rx > 1030 && rx < 1050 && rz > 2020 && rz < 2035) return 250.0f;
    const double t = -l.view.y / d[1];
    return Ground(l.view.x + d[0] * t, l.view.z + d[2] * t);
}
} // namespace
int main() {
    // straight down: north is up, east is right
    const Aim first{0.0f, 1.5699f, 1500.0f, 1000.0f, 2000.0f};
    const View wide = From(first);
    assert(std::fabs(wide.x - 1000) < 0.01 && std::fabs(wide.y - 1500) < 0.01 && wide.z < 2000 && wide.z > 1998);
    float px, py;
    const Lens lens(wide, 0.117f, 660, 660);
    assert(lens.At(1000, 2000, px, py) && std::fabs(px - 330) < 0.01f && std::fabs(py - 330) < 0.01f);
    assert(lens.At(1040, 2000, px, py) && px > 460 && std::fabs(py - 330) < 0.1f);
    assert(lens.At(1000, 2040, px, py) && py < 200 && std::fabs(px - 330) < 0.1f);
    // turned to any other part: the camera stays where it is and that part is in the middle
    for (float dx = -80; dx <= 80; dx += 40)
        for (float dz = -80; dz <= 80; dz += 40) {
            const Aim a = Turn(wide, 1000 + dx, 2000 + dz);
            const View v = From(a);
            assert(v.r[0] > 0.998 && v.u[2] > 0.998); // (north up, whichever way it turned)
            assert(std::fabs(v.x - wide.x) < 0.01 && std::fabs(v.y - wide.y) < 0.01 && std::fabs(v.z - wide.z) < 0.01);
            assert(a.tilt <= 1.5708f && a.tilt > 1.45f);
            assert(Lens(v, 0.06f, 660, 660).At(1000 + dx, 2000 + dz, px, py) && std::fabs(px - 330) < 0.05f && std::fabs(py - 330) < 0.05f);
        }
    // the photo's square: the whole build zone shows in full, the fade lies round it
    for (float zone : {20.0f, 40.0f, 60.0f, 80.0f, 100.0f}) {
        const Square s = SquareOf(1000 - zone, 2000 - zone, 1000 + zone, 2000 + zone);
        assert(s.x == 1000 && s.z == 2000 && s.zone == zone && s.half == zone + 8);
        for (float in = 0; in < zone; in += 0.25f) assert(ShownAt(s.half - zone + in) == 1.0f); // (metres inside the border)
        assert(ShownAt(0) == 0.0f && std::fabs(ShownAt(4) - 0.5f) < 1e-5f && ShownAt(7.9f) > 0.99f);
        assert(FitOf(s, s.West(), s.North(), s.half * 2) == Fit::Now && FitOf(s, s.West() + 0.4f, s.North() - 0.4f, s.half * 2 + 1) == Fit::Now);
        // a photo of before 1.5.7 is still the base's; one of a smaller or larger zone round the same altar, or next door, isn't
        assert(FitOf(s, 1000 - zone, 2000 + zone, zone * 2) == Fit::Before);
        for (float other : {20.0f, 40.0f, 60.0f, 80.0f, 100.0f})
            if (other != zone) assert(FitOf(s, 1000 - other, 2000 + other, other * 2) == Fit::No && FitOf(s, 992 - other, 2008 + other, other * 2 + 16) == Fit::No);
        assert(FitOf(s, s.West() + 2 * zone, s.North(), s.half * 2) == Fit::No);
        // but all round the same altar are one base's: a new one takes their place
        assert(SameMiddle(s.West(), s.North(), s.half * 2, 1000 - zone, 2000 + zone, zone * 2) && SameMiddle(s.West(), s.North(), s.half * 2, 980, 2020, 40));
        assert(!SameMiddle(s.West(), s.North(), s.half * 2, s.West() + 2 * zone, s.North(), s.half * 2));
    }
    assert(SquareOf(0, 0, 160, 80).half == 88 && SquareOf(0, 0, 400, 400).half == 108);
    // the first shot holds the whole square with its margin; a wall on the border and the ground past it are in the parts too
    {
        const Square s = SquareOf(920, 1920, 1080, 2080);
        const Lens whole(wide, 2.0f * std::atan((s.half + kMargin) / 1500), 660, 660);
        for (float x : {s.West(), 920.0f, 1080.0f, s.x + s.half})
            for (float z : {s.North(), 2080.0f, 1920.0f, s.z - s.half}) {
                assert(whole.At(x, z, px, py) && px > 8 && px < 652 && py > 8 && py < 652);
                for (int n = 2; n <= kMostCells; ++n) {
                    const Cell c = Part(PartAt(x, z, n, s.x, s.z, s.half * 2), n, s.x, s.z, s.half * 2);
                    assert(Lens(From(Turn(wide, c.x, c.z)), FovFor(c, 1500), 660, 660).At(x, z, px, py) && px > 8 && px < 652 && py > 8 && py < 652);
                }
            }
    }
    assert(CellsPerSide(660, 660 / 182.0f, 4, 176) == 1 && CellsPerSide(660, 660 / 182.0f, 8, 176) == 2);
    // how many parts: none more at the old packs' detail, four at 8 px a metre with a small frame, one with a big one
    assert(CellsPerSide(660, 660 / 176.0f, 4, 160) == 1);
    assert(CellsPerSide(660, 660 / 176.0f, 8, 160) == 2);
    assert(CellsPerSide(1440, 1440 / 176.0f, 8, 160) == 1);
    assert(CellsPerSide(400, 400 / 176.0f, 8, 160) == 3 && CellsPerSide(0, 1, 8, 160) == 1);
    // every spot belongs to the part whose square it is in, and that part's frame holds it with room to spare
    for (int n = 1; n <= kMostCells; ++n)
        for (float x = 920.5f; x < 1080; x += 7)
            for (float z = 1920.5f; z < 2080; z += 7) {
                const int i = PartAt(x, z, n, 1000, 2000, 160);
                const Cell c = Part(i, n, 1000, 2000, 160);
                assert(std::fabs(x - c.x) <= c.half + 0.01f && std::fabs(z - c.z) <= c.half + 0.01f);
                const Lens l(From(Turn(wide, c.x, c.z)), FovFor(c, 1500), 660, 660);
                assert(l.At(x, z, px, py) && px > 8 && px < 652 && py > 8 && py < 652);
            }
    // four shots of a made-up base with a tower on it, put together, against the one the first camera would see with four
    // times the pixels: the same picture, the tower's roof at the same place in all of them
    const float side = 160, ppm = 8;
    const int n = 2, out = static_cast<int>(side * ppm);
    std::vector<std::vector<float>> frames(n * n);
    std::vector<Lens> lenses;
    const unsigned size = 660;
    for (int i = 0; i < n * n; ++i) {
        const Cell c = Part(i, n, 1000, 2000, side);
        lenses.emplace_back(From(Turn(wide, c.x, c.z)), FovFor(c, 1500), size, size);
        frames[i].resize(static_cast<size_t>(size) * size * 3);
        for (unsigned y = 0; y < size; ++y)
            for (unsigned x = 0; x < size; ++x)
                for (int k = 0; k < 3; ++k) frames[i][(static_cast<size_t>(y) * size + x) * 3 + k] = Seen(lenses[i], x, y);
    }
    const unsigned big = 2816;
    const Lens whole(wide, 2.0f * std::atan(88.0f / 1500), big, big);
    double worst = 0, sum = 0;
    size_t many = 0, off = 0;
    for (int v = 0; v < out; v += 3)
        for (int u = 0; u < out; u += 3) {
            const float x = 1000 - side / 2 + (u + 0.5f) / ppm, z = 2000 + side / 2 - (v + 0.5f) / ppm;
            const int i = PartAt(x, z, n, 1000, 2000, side);
            float got[3];
            assert(lenses[i].At(x, z, px, py));
            assert(Sample(frames[i].data(), size, size, px, py, static_cast<float>(lenses[i].Scale()) / ppm, got));
            assert(whole.At(x, z, px, py));
            const double want = Seen(whole, static_cast<unsigned>(px), static_cast<unsigned>(py)), d = std::fabs(got[0] - want);
            sum += d, ++many;
            if (d > 15) ++off; // (the roof's edge, a pixel wide)
            else worst = std::max(worst, d);
        }
    std::printf("mean difference %.2f, worst off the roof's edge %.2f, edge pixels %.2f%%\n", sum / many, worst, 100.0 * off / many);
    assert(sum / many < 1.0 && off < many / 100);
    // the sampler: whole pixels, halves between two, a box of 2.5, off the frame
    const float row[12] = {0, 0, 0, 10, 10, 10, 20, 20, 20, 30, 30, 30};
    float s[3];
    assert(Sample(row, 4, 1, 1.5f, 0.5f, 1, s) && s[0] == 10);
    assert(Sample(row, 4, 1, 2.0f, 0.5f, 0.3f, s) && s[0] == 15);
    assert(!Sample(row, 4, 1, 0.2f, 0.5f, 1, s) && !Sample(row, 4, 1, 3.9f, 0.5f, 1, s));
    std::puts("PASS: base photos: the whole zone in full, old squares, parts: one camera spot, every part held, no seam at a tower, sampler");
}
