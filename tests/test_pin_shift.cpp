// pin_shift.h: a place's icon moved aside from a quest's pin (World Map)
#include "../src/pin_shift.h"
#include <cstdio>
using namespace pin_shift;
static int failed = 0;
#define CHECK(x) do { if (!(x)) std::printf("FAIL line %d: %s\n", __LINE__, #x), ++failed; } while (0)
static bool Near(float a, float b, float e = 0.01f) { return std::fabs(a - b) < e; }

int main() {
    // the game's zoom steps on the World Map (16, 8, 4, 2 and the mod's 1, at 0.2)
    const float steps[5] = {16, 8, 4, 2, 1};
    CHECK(Near(IconSize(50, 1, steps, 5, 0.2f, 3.2f), 50));   // closer than its step: full size
    CHECK(Near(IconSize(50, 1, steps, 5, 0.2f, 1.6f), 50));
    CHECK(Near(IconSize(50, 1, steps, 5, 0.2f, 1.2f), 34));   // half way to the next: half way to 18
    CHECK(Near(IconSize(50, 1, steps, 5, 0.2f, 0.8f), 18));
    CHECK(Near(IconSize(50, 1, steps, 5, 0.2f, 0.2f), 18));
    CHECK(Near(IconSize(50, 9, steps, 5, 0.2f, 0.2f), 50));   // no such step: never shrunk
    CHECK(Near(IconSize(50, 4, steps, 5, 0.2f, 0.2f), 50));   // (the last step has no next one)
    CHECK(Near(IconSize(0, 9, steps, 5, 0.2f, 0.2f), 40));    // a type without a size
    CHECK(Near(IconSize(50, 1, nullptr, 0, 0.2f, 0.2f), 50));

    const Spot pins[2] = {{1000, 1000, 25}, {1300, 1000, 25}};
    // it covers what it overlaps, the nearest first, and nothing it only touches or is clear of
    CHECK(Covering({1030, 1000, 15}, pins, 2, 1.0f) == 0);
    CHECK(Covering({1040, 1000, 15}, pins, 2, 1.0f) == 2);
    CHECK(Covering({1200, 1000, 15}, pins, 2, 0.1f) == 1);
    CHECK(Covering({1200, 1000, 15}, pins, 0, 0.1f) == 0);

    // at every zoom the shifted icon ends up just touching the pin, on the side it was on
    for (float zoom : {3.2f, 1.6f, 0.8f, 0.4f, 0.2f, 0.084f}) {
        for (float off : {0.0f, 1.0f, 8.0f, 25.0f}) {
            const Spot place{1000 + off * 0.6f, 1000 - off * 0.8f, 15};
            if (Covering(place, pins, 1, zoom) != 0) continue;
            int stacked = 0;
            float mx = 0, mz = 0;
            Shift(place, pins[0], zoom, stacked, mx, mz);
            const Spot moved{place.x + mx, place.z + mz, 15};
            const float reach = Reach(place, pins[0], zoom), d = Distance(place, pins[0]);
            // (one on the pin's own spot keeps its few metres off it)
            CHECK(Near(Distance(moved, pins[0]), reach, d < reach * 0.05f ? reach * 0.11f : reach * 0.001f));
            CHECK(stacked == (d < reach * 0.05f ? 1 : 0));
            if (d >= reach * 0.05f) CHECK(moved.x > 1000 && moved.z < 1000);
        }
    }
    // several on the very same spot go round it, none on another
    int stacked = 0;
    float at[6][2];
    for (auto& a : at) Shift({1000, 1000, 15}, pins[0], 0.4f, stacked, a[0], a[1]);
    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < i; ++j) CHECK(std::hypot(at[i][0] - at[j][0], at[i][1] - at[j][1]) > 90);

    std::printf(failed ? "pin shift: %d FAILED\n" : "pin shift: ok\n", failed);
    return failed != 0;
}
