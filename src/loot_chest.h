#pragma once
#include <cstddef>
#include "chest_spawns.h"
#include "ore_deposits.h"

namespace unlock_map_markers {
struct ChestPosition { double x, y, z; };
inline ChestPosition ChestAt(size_t c) {
    const ChestSpawn& s = kChestSpawns[c];
    return {s.px1 + s.px0 / 65536.0, s.py1 + s.py0 / 65536.0, s.pz1 + s.pz0 / 65536.0};
}
// The chest the item of a unique weapon, equipment, cosmetic or collectible pin lies in; kTotalChestCount when it lies
// in the world or in another container. The pin itself has whole metres only, so a teleport needs the chest's own spot.
// kKnowledgeChest also links the nearest chest up to 8 m off (for its found mark): 134 of its 139 links are within
// 0.9 m, the other five 2.5 m or more, and those items are not in that chest.
inline size_t LootChest(size_t deposit) {
    if (deposit < kKnowledgeFirstDeposit || deposit >= kKnowledgeFirstDeposit + kKnowledgeSpotCount) return kTotalChestCount;
    const size_t c = kKnowledgeChest[deposit - kKnowledgeFirstDeposit];
    if (c >= kTotalChestCount) return kTotalChestCount;
    const ChestPosition p = ChestAt(c);
    const OreDeposit& d = kOreDeposits[deposit];
    const double x = p.x - d.x, y = p.y - d.topY, z = p.z - d.z;
    return x * x + y * y + z * z <= 1.5 * 1.5 ? c : kTotalChestCount;
}
}
