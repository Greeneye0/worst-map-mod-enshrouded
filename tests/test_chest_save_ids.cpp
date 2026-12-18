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
    size_t added=0, retired=0;
    for (size_t n=0;n<3207;++n) retired+=ChestFromSaveId(n)==kTotalChestCount;
    for (auto id:kChestSaveIds) added+=id>=3207;
    assert(added==46 && retired==47);
    assert(ChestFromSaveId(3042)==kEndChestFirst && ChestFromSaveId(3108)==kClamFirst);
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
