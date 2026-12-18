#include "../src/tracking.h"
#include "../src/map_qol.h"
#include <cassert>
#include <unordered_set>
#include <cstdio>
int main() {
    using namespace tracking;
    std::unordered_set<int> marked, cleared;
    assert(!TogglePlace(marked, cleared, 1, true) && cleared.count(1));
    assert(TogglePlace(marked, cleared, 2, false) && marked.count(2));
    assert(TogglePlace(marked, cleared, 1, true) && cleared.empty());
    assert(!TogglePlace(marked, cleared, 2, true) && marked.empty() && cleared.count(2));
    assert(TogglePlace(marked, cleared, 2, false) && cleared.empty());
    assert(!TogglePlace(marked, cleared, 2, false) && marked.empty());
    static_assert(Count==19 && KeepBoss-KeepChest==Bosses && KeepStone-KeepChest==Stones);
    for (int i=0;i<Count;++i) {
        assert(Legacy(i,Hide,false,30)==Defaults()[i]);
        assert(Bound(i,-1)==options[i].low && Bound(i,99999)==options[i].high);
    }
    for(int i=0;i<WorldPlaces;i++) assert(Legacy(i,Gray,true,0)==Gray);
    for(int i=WorldPlaces;i<=MiniPlaces;i++) assert(Legacy(i,Gray,true,0)==Hide);
    for(int i=ChestMinutes;i<=StoneMinutes;i++) assert(Legacy(i,Gray,true,0)==0);
    for (int minutes : {0,1,30,1440}) {
        assert(!Active(false,true,minutes));
        assert(Active(true,true,minutes));
        assert(Active(true,false,minutes)==(minutes==0));
        double elapsed=45;
        assert(!Expired(elapsed,4000,true,minutes) && elapsed==0);
        if (!minutes) assert(!Expired(elapsed,1e8,false,minutes));
        else {
            assert(!Expired(elapsed,minutes*60.-1,false,minutes));
            assert(Expired(elapsed,1,false,minutes));
        }
    }
    assert(Checked(true,true,0) && Checked(true,false,1) && !Checked(true,false,0));
    assert(!Checked(false,false,1));
    assert(map_qol::EquipmentMarks::visible(1,Show));
    assert(map_qol::EquipmentMarks::visible(1,Gray));
    assert(!map_qol::EquipmentMarks::visible(1,Hide));
    puts("PASS tracking migration, permanent marks, protected timers, resets, gear and retained checks");
}
