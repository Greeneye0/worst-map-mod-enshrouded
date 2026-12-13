#include "../src/map_qol.h"
#include <cassert>
using namespace map_qol;

int main() {
    MapPress press;
    assert(press.Update(true, false));
    assert(press.Update(true, true));   // crossed Settings
    assert(press.Update(true, true));   // crossed Map Key
    assert(press.Update(true, false));
    assert(!press.Update(false, true));
    assert(!press.Update(true, true));  // panel press stays on the panel
    assert(!press.Update(true, false));
    assert(!press.Update(false, false));
    for (bool shape : {false, true}) {
        assert(ForestOpacity(0, shape, true) == 0);
        assert(ForestOpacity(1, shape, false) == (shape ? 0.34f : 0.32f));
        float previous = 0;
        for (int i = 1; i <= 100; ++i) {
            float w = i / 100.0f, a = ForestOpacity(w, shape, true);
            assert(a >= previous && a <= 0.8f);
            if (w > 0.02f) assert(a > ForestOpacity(w, shape, false));
            previous = a;
        }
    }
    // Albaneve, Juniper, chest, quest. Locked rows participate just like all others.
    using Rows = std::vector<std::pair<int, bool>>;
    const Rows original{{1, false}, {2, true}, {3, true}, {4, true}};
    auto target = original;
    assert(SelectOnly(target, [](size_t, int hash) { return hash == 1; }));
    assert((target == Rows{{1, true}, {2, false}, {3, false}, {4, false}}));
    assert(SelectOnly(target, [](size_t i, int) { return i < 2; }));
    assert((target == Rows{{1, true}, {2, true}, {3, false}, {4, false}}));
    assert(SelectOnly(target, [](size_t, int hash) { return hash == 3; }));
    assert((target == Rows{{1, false}, {2, false}, {3, true}, {4, false}}));
    assert(!SelectOnly(target, [](size_t, int) { return false; }));
    assert((original == Rows{{1, false}, {2, true}, {3, true}, {4, true}}));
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
