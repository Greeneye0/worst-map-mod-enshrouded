// The beacon dungeons' Main Quest pins, against what the game held on 2026-12-28 with 5 of 6 done.
#include <cassert>
#include <cstdio>
#include <cstring>
#include "../src/beacon_quest.h"
using namespace beacon_quest;

struct FakeQuest {
    uint8_t objectives[4 * 0x50]{};
    uint8_t record[0x310]{};
    explicit FakeQuest(int world, int mine) {
        const uint32_t ids[4] = {0x5443745cu, 0x983784edu, kStep, 0xe585445du};
        const int states[4][2] = {{2, 1}, {2, 1}, {world, mine}, {0, 0}};
        for (int i = 0; i < 4; ++i) {
            std::memcpy(objectives + i * 0x50, &ids[i], 4);
            std::memcpy(objectives + i * 0x50 + 0x18, states[i], 8);
        }
        const uint8_t* list = objectives;
        const uint64_t count = 4;
        std::memcpy(record, &kQuest, 4);
        std::memcpy(record + 0x28, &list, 8);
        std::memcpy(record + 0x30, &count, 8);
    }
};
struct Vault { uint32_t id; int x, z; int state; };
constexpr Vault kLive[] = {
    {0xc9590115u, 5874, 8450, 3}, {0x37ac0a1fu, 7445, 8943, 2}, {0x9116d8d0u, 6439, 7721, 3}, {0xf58ed1ceu, 7554, 8141, 3},
    {0xdff0dfacu, 6488, 8748, 3}, {0x7ed3f5afu, 4159, 4412, 2}, {0x29f08638u, 4219, 4520, 3}, {0xae66ce99u, 5398, 2373, 3},
    {0x623925d2u, 2378, 2138, 3}, {0x045aa608u, 4699, 4520, 3}, {0x6176e158u, 3156, 7598, 3}, {0x2a372ce6u, 8871, 6985, 3},
    {0x4df46de4u, 7983, 3995, 2}, {0x00557718u, 7742, 4515, 2}, {0x6b18aeddu, 2645, 2107, 3},
};
Scan Read(uint32_t without = 0, uint32_t undone = 0) {
    Scan s;
    for (const Vault& v : kLive)
        if (v.id != without) s.Vault(v.x, v.z, v.id, v.state == 3 && v.id != undone);
    return s;
}
int Left(const Scan& s) {
    int n = 0;
    for (size_t i = 0; i < kCount; ++i) n += s.Left(i);
    return n;
}

int main() {
    assert(StepOpen(FakeQuest(1, 1).record) && StepOpen(FakeQuest(1, 0).record));
    assert(!StepOpen(FakeQuest(0, 0).record)); // not reached yet
    assert(!StepOpen(FakeQuest(2, 1).record)); // the world has done it
    assert(!StepOpen(FakeQuest(1, 2).record)); // you have
    assert(!StepOpen(nullptr));
    FakeQuest other(1, 1);
    other.record[0] ^= 1;
    assert(!StepOpen(other.record));

    const Scan live = Read();
    assert(Left(live) == 1 && live.Left(3) && live.spots[3].id == 0x37ac0a1fu); // 5 / 6: only 7445, 8943
    assert(live.spots[2].id == 0 && !live.Left(2));                            // no marker: its vault is done
    assert(Left(Read(0, 0xae66ce99u)) == 2 && Read(0, 0xae66ce99u).Left(2));   // ... and here it isn't
    assert(Left(Read(0, 0x9116d8d0u)) == 2);
    assert(Left(Read(0x9116d8d0u)) == 1);  // an entrance without a marker, its vault done
    Scan unnamed;
    unnamed.Vault(7445, 8943, 0, true);    // a marker the game hasn't filled in yet says nothing
    assert(unnamed.Left(3) && Left(unnamed) == 6);
    std::puts("beacon quest pins: ok");
}
