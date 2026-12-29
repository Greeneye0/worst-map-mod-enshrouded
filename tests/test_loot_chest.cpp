// Pins of loot in a chest give that chest's own spot (Embervale Teleport lands beside it).
#include <cassert>
#include <cstdio>
#include <cmath>
#include "../src/loot_chest.h"
using namespace unlock_map_markers;
int main() {
    int in = 0, other = 0;
    double off = 0;
    for (size_t i = 0; i < kKnowledgeSpotCount; ++i) {
        const size_t d = kKnowledgeFirstDeposit + i, c = LootChest(d);
        if (c == kTotalChestCount) { other += kKnowledgeChest[i] < kTotalChestCount; continue; }
        const auto p = ChestAt(c);
        off = std::fmax(off, std::fabs(p.x - kOreDeposits[d].x)); ++in;
    }
    printf("%d pins in a chest, %d with a chest nearby only, up to %.2f m rounded\n", in, other, off);
    assert(in == 134 && other == 5 && off <= 0.51);
    // Exclusive Hollow Pants: pin 2926, 1013, 618; the chest stands on planks, 31 m over the ground
    int pants = 0;
    for (size_t i = 0; i < kKnowledgeSpotCount; ++i) {
        const auto& d = kOreDeposits[kKnowledgeFirstDeposit + i];
        if (d.x != 2926 || d.z != 618) continue;
        const auto p = ChestAt(LootChest(kKnowledgeFirstDeposit + i));
        assert(std::fabs(p.x - 2926.16357) < 1e-4 && std::fabs(p.y - 1013.37793) < 1e-4 && std::fabs(p.z - 617.87286) < 1e-4);
        ++pants;
    }
    assert(pants == 1);
    assert(LootChest(0) == kTotalChestCount && LootChest(kOreDepositCount) == kTotalChestCount);
}
