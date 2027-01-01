#include "../src/boss_watch.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace boss_watch;
int main() {
    const Look here{true, true, 20}, hereSilent{true, false, 20}, gone{false, false, 20};
    const auto N = Result::Nothing, A = Result::Alive, K = Result::Killed;
    // killed in front of the player: its record reads dead, its body may lie there or go at once
    {
        Watch w;
        assert(w.look(here) == A && w.look(here) == N);
        w.dead();
        assert(w.look(gone) == N && w.look(gone) == K && w.look(gone) == N && !w.seen);
        // and again once it is back
        assert(w.look(here) == A);
        w.dead();
        assert(w.look(gone) == N && w.look(gone) == K);
    }
    // the report: it leaves the client's range while the player fights above it, or right beside it
    for (float metres : {120.0f, 70.0f, 20.0f, 1.0f}) {
        Watch w;
        assert(w.look({true, true, metres}) == A);
        for (int i = 0; i < 100; ++i) assert(w.look({false, false, metres}) == N);
        // back in sight, then killed
        assert(w.look(here) == N);
        w.dead();
        assert(w.look(gone) == N && w.look(gone) == K);
    }
    // a body found on arrival, and nothing at all
    {
        Watch w;
        w.dead();
        for (int i = 0; i < 10; ++i) assert(w.look(gone) == N);
    }
    // someone else's kill, far below
    {
        Watch w;
        assert(w.look({true, true, 95}) == A);
        w.dead();
        for (int i = 0; i < 10; ++i) assert(w.look({false, false, 95}) == N);
    }
    // two bosses, or a second form: not before the last one is dead
    {
        Watch w;
        assert(w.look(here) == A);
        w.dead();
        assert(w.look(here) == N);
        for (int i = 0; i < 10; ++i) assert(w.look(gone) == N); // (the other one is only out of sight)
        assert(w.look(here) == N);
        w.dead();
        assert(w.look(gone) == N && w.look(here) == N);
        w.dead();
        assert(w.look(gone) == N && w.look(gone) == K);
    }
    // a record without a health value: gone counts beside the player alone
    {
        Watch w;
        assert(w.look(hereSilent) == A && w.look(gone) == N && w.look(gone) == K);
        assert(w.look(hereSilent) == A);
        for (int i = 0; i < 10; ++i) assert(w.look({false, false, 60}) == N);
    }
    std::puts("PASS: boss kills, out of sight, bodies, far kills, two bosses, records that don't tell");
}
