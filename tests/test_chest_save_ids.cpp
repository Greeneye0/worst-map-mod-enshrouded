#include <cassert>
#include <cstdio>
#include "../src/chest_save_ids.h"
#include "../src/chest_halls.h"
#include "../src/chest_loot_ids.h"
using namespace unlock_map_markers;
int main() {
    static_assert(std::size(kChestHall)==kTotalChestCount);
    for (size_t i=0;i<kTotalChestCount;++i) {
        assert(ChestFromSaveId(kChestSaveIds[i])==i);
        assert((i>=kClamFirst)==(kChestLootNodeIds[i]==0));
    }
    assert(ChestFromSaveId(820)==kTotalChestCount);
    assert(ChestFromSaveId(size_t(-1))==kTotalChestCount);
    // Marks saved under a shifted chest's old number stay with it: same tier, never a live number
    for (const auto& m:kChestMoves) {
        const size_t c=ChestFromSaveId(m[0]);
        assert(c<kTotalChestCount && c==ChestFromSaveId(m[1]));
        for (auto id:kChestSaveIds) assert(id!=m[0]);
    }
    assert(ChestFromSaveId(185)==kTotalChestCount); // a new chest (a new loot ID) near an old one: not the same
    size_t added=0, retired=0;
    for (size_t n=0;n<3207;++n) retired+=ChestFromSaveId(n)==kTotalChestCount;
    for (auto id:kChestSaveIds) added+=id>=3207;
    assert(added==47 && retired==47-std::size(kChestMoves));
    assert(ChestFromSaveId(3042)==kEndChestFirst && ChestFromSaveId(3108)==kClamFirst);
    // The starting mine's wooden chest (LootChest_player_start), left out until 1.4.5
    const size_t start=ChestFromSaveId(3253);
    assert(start<kTotalChestCount && kChestLootNodeIds[start]==0x494965ecu && kChestSpawns[start].subtype==6);
    assert(kChestSpawns[start].px1==3627 && kChestSpawns[start].pz1==1296);
    bool found=false;
    for (size_t i=0;i<kTotalChestCount;++i) {
        assert(kChestLootNodeIds[i]!=0x6b764d8au);
        if (kChestLootNodeIds[i]!=0xd79fa8ffu) continue;
        const auto& p=kChestSpawns[i];
        assert(p.px1==4678 && p.py1==791 && p.pz1==3433 && p.subtype==3);
        assert(kChestSaveIds[i]>=3207);
        found=true;
    }
    assert(found);
    puts("PASS: chest save IDs, retired marks, special rows and Fawnsong replacement");
}
