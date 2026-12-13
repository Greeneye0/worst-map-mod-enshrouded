#include "../src/map_qol.h"
#include <cassert>
using namespace map_qol;

int main() {
    for (int bits = 0; bits < 16; ++bits) {
        const bool locked = bits & 1, selected = bits & 2, restore = bits & 4, original = bits & 8;
        const bool result = SoloState(locked, selected, restore, original);
        if (restore) assert(result == original);
        else if (selected) assert(result);
        else if (locked) assert(result == original);
        else assert(!result);
    }
    // Locked Mining with Copper off and Iron on, plus an unlocked marker.
    auto solo = [](bool copper, bool iron, bool restore = false) {
        return std::vector<bool>{SoloState(true, copper, restore, false),
                                 SoloState(true, iron, restore, true),
                                 SoloState(false, false, restore, true)};
    };
    assert((solo(true, false) == std::vector<bool>{true, true, false}));
    assert((solo(false, true) == std::vector<bool>{false, true, false}));
    assert((solo(true, true) == std::vector<bool>{true, true, false}));
    assert((solo(true, false, true) == std::vector<bool>{false, true, true}));
    std::vector<std::string> history;
    for (auto q : {"a","b","c","d","e","f","d",""}) Remember(history, q);
    assert((history == std::vector<std::string>{"d","f","e","c","b"}));
    assert(Next(true, 4, 0) == 0 && Next(false, 3, 5) == 0);
    assert(Next(true, 0, 5) == 1 && Next(true, 4, 5) == 0 && Next(true, 0, 1) == 0);
    assert(Distance(238.1f) == "238 m" && Distance(999.8f) == "1.0 km");
    assert(Distance(1400) == "1.4 km" && Distance(0) == "0 m");
    assert(Countdown(-2) == "0:00" && Countdown(0.15) == "0:01");
    assert(Countdown(1800) == "30:00" && Countdown(754) == "12:34");
    for (float scale : {0.82f, 1.0f, 1.5f}) {
        for (int a = -100; a <= 100; ++a) {
            for (int side = 0; side < 4; ++side) {
                const float edge = side < 2 ? -100.f : 100.f;
                const float wp[2] = {side % 2 ? edge : float(a), side % 2 ? float(a) : edge};
                float quest[2] = {wp[0],wp[1]};
                Separate(wp, quest, 0, 0, 200, 200, scale);
                assert(std::hypot(wp[0]-quest[0], wp[1]-quest[1]) >= 24*scale);
                assert(std::abs(quest[0]) <= 100 && std::abs(quest[1]) <= 100);
            }
        }
    }
    std::puts("PASS: isolation, history, cycling, distances, countdown and 2412 minimap positions");
}
