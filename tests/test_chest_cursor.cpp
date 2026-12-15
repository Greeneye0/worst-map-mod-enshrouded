#include "../src/chest_cursor.h"
#include <cassert>
#include <cstdio>
using namespace unlock_map_markers;
int main() {
    auto all = [](size_t){return true;};
    const auto c = ChestNearCursor(5653.54,4072.00,8,all);
    assert(c < kTotalChestCount);
    const auto& sp = kChestSpawns[c];
    assert(sp.px1==5652 && sp.py1==888 && sp.pz1==4070 && sp.subtype==3);
    assert(ChestNearCursor(5656.20,4070.49,8,all)==c);
    assert(ChestNearCursor(5653.54,4072.00,8,[=](size_t i){return i!=c;})==kTotalChestCount);
    assert(ChestNearCursor(5656.20,4070.49,16,all)==kTotalChestCount);
    assert(ChestNearCursor(5657.00,4070.49,1,all)==kTotalChestCount);
    printf("Both clicks resolve to chest %zu at %.2f %.2f %.2f\n",c,
           sp.px1+sp.px0/65536., sp.py1+sp.py0/65536., sp.pz1+sp.pz0/65536.);
}
