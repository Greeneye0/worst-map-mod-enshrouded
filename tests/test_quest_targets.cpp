#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <cstring>
#include "../src/quest_destination.h"

int main() {
    const auto& targets=kQuestTargets;
    QuestTarget shared[]={ {1,0,0,0,1,1,2,3,"Gold Chest",1},
                           {1,0,0,0,2,3,4,5,"Pickup",2},
                           {1,5,1,0,0,6,7,8,"Gold Sarcophagus",3} };
    auto lookup=[](const QuestTarget& t){auto d=LootDestination(t); d.done=t.item==1; return d;};
    assert(PickDestination(shared,shared+3,nullptr,lookup).y==4);
    assert(PickDestination(shared,shared+3,shared+2,lookup).mode==4);
    assert(PickDestination(shared,shared+1,nullptr,lookup).mode==4);
    assert(!PickDestination(shared+2,shared+3,nullptr,lookup).mode);
    assert(!LootDestination({}).mode);
    std::set<uint32_t> pins, exact;
    int drum=0, mosaic=0, steps=0;
    uint32_t last=0;
    for(const auto& t:targets) {
        assert(t.marker && t.marker>=last);
        last=t.marker;
        pins.insert(t.marker);
        if(t.y) {
            assert((t.item || *t.source) && t.x>0 && t.z>0);
            assert(!t.mode || t.mode==2 || t.mode==4);
            exact.insert(t.marker);
        }
        if(t.marker==0x772dd2c3) {
            assert(t.objective==0x783db3e5 && std::string(t.source)=="Elite Skeleton");
            auto d=LootDestination(t);
            assert(d.mode==2 && d.x==5634.5 && d.y==838 && d.z==4072.5);
            ++drum;
        }
        if(t.marker==0xfca814f3 && t.y) ++mosaic;
        if(t.marker==0xc63fa8ee && t.title==0x5f3c630a && t.step) ++steps;
    }
    unsigned millSteps=0;
    for(const auto& t:targets) if(t.title==0x187731f8) {
        assert(t.step<4 && !t.knowledge);
        millSteps|=1u<<t.step;
        auto d=LootDestination(t);
        assert(d.mode==1);
        if(t.step==2) {
            assert(t.item==0x345d47ea && std::abs(d.x-6012)<1 && std::abs(d.z-4831)<1);
        } else {
            assert(t.item==(t.step==3?0x3ab8d728u:0x6f10de0cu));
            assert(std::abs(d.x-6071)<1 && d.y==867 && std::abs(d.z-4798)<1);
        }
    }
    assert(millSteps==15);
    auto harvest=std::find_if(std::begin(targets),std::end(targets),[](const QuestTarget& t){return t.marker==0x40232295;});
    assert(harvest!=std::end(targets) && harvest->knowledge==0x2b332a07);
    auto chest=LootDestination(*harvest);
    assert(chest.mode==4 && int(chest.x)==3483 && int(chest.y)==951 && int(chest.z)==4395);
    assert(drum==1 && mosaic>=8 && steps>=2);
    std::printf("PASS %zu markers, %zu with loot locations, shared objectives and teleport destinations\n",pins.size(),exact.size());
}
