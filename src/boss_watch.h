// Was a boss killed, or is it only out of sight? A boss that leaves the client's range looks the same as one whose body
// is gone: a Fell Monstrosity under the ground was checked off while the player fought on the surface above it
// (IsaacOscar, bug 1206738). So its own record has to read dead (health 0) before it goes. Only where the record does
// not tell does a boss that is gone count as before, and then only with the player right beside it, height counted.
// Tested in tests/test_bosses.cpp.
#pragma once
#include <cstdint>

namespace boss_watch {

constexpr float kFarthest = 90.0f; // a death farther from the player than this is someone else's
constexpr float kBeside = 40.0f;   // this close nothing leaves the client's range on its own
constexpr uint8_t kLooks = 2;      // looks in a row without a living one (a second form takes a moment to appear)

struct Look {
    bool alive = false;  // a living boss of this spot is here
    bool tells = false;  // and its record has a health value
    float metres = 0.0f; // from the player to where the boss was last seen alive, height counted
};

enum class Result { Nothing, Alive, Killed };

struct Watch {
    bool seen = false, tells = false, died = false;
    uint8_t gone = 0;

    // Between two looks too: the record of a boss seen alive reads dead
    void dead() { died = seen; }

    // Once a second
    Result look(const Look& l) {
        if (l.alive) {
            const bool first = !seen;
            seen = true;
            tells = tells || l.tells;
            died = false; // (one of two bosses still stands)
            gone = 0;
            return first ? Result::Alive : Result::Nothing;
        }
        if (!seen) return Result::Nothing;
        if (!(died ? l.metres <= kFarthest : !tells && l.metres <= kBeside)) {
            gone = 0;
            return Result::Nothing;
        }
        if (++gone < kLooks) return Result::Nothing;
        *this = {};
        return Result::Killed;
    }
};

} // namespace boss_watch
