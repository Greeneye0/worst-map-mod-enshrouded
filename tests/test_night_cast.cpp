#include "../src/night_cast.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace night_cast;
int main() {
    // the strip: 2 to 16 m from the edge of a 160 m square (80 blocks), nothing of the base inside
    int many = 0;
    for (int y = 0; y < 80; ++y)
        for (int x = 0; x < 80; ++x) many += Edge(x, y, 80);
    assert(many == 78 * 78 - 64 * 64 && !Edge(0, 40, 80) && Edge(1, 40, 80) && Edge(7, 40, 80) && !Edge(8, 40, 80) && Edge(40, 78, 80) && !Edge(40, 79, 80) && !Edge(40, 40, 80));
    auto near = [](float a, float b) { return std::fabs(a - b) < 0.01f; };
    auto strip = [](float v) { return std::vector<float>(100, v); };
    // the afternoon's photo of 2026-12-29: blue 57.3, green 29.7, red 9.2 against the map's 37.8, 23.0, 30.1
    const Fit blue = Balance(strip(57.3f), strip(37.8f)), green = Balance(strip(29.7f), strip(23.0f)), red = Balance(strip(9.2f), strip(30.1f));
    assert(near(blue.gain, 0.8f) && near(57.3f * blue.gain + blue.offset, 37.8f));
    assert(near(green.gain, 0.8f) && near(29.7f * green.gain + green.offset, 23.0f));
    assert(near(red.gain, 1.35f) && near(red.offset, 14.0f)); // (a lamp of 100 becomes 149, not 327)
    // the right tint already: nothing changes; too few blocks: nothing either
    const Fit same = Balance(strip(30.0f), strip(30.0f)), few = Balance(std::vector<float>(15, 50.0f), std::vector<float>(15, 20.0f));
    assert(near(same.gain, 1) && near(same.offset, 0) && few.gain == 1 && few.offset == 0);
    // lamps in the strip don't move it
    std::vector<float> lamps = strip(30.0f);
    for (int i = 0; i < 30; ++i) lamps[i * 3] = 250.0f;
    const Fit lit = Balance(lamps, strip(33.0f));
    assert(near(lit.gain, 1.1f) && near(lit.offset, 0));
    std::puts("PASS: the midnight base photo's colors are balanced by its edge");
}
