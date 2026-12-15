#include <cassert>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>

struct BuildZoneBox { float minX,minY,minZ,maxX,maxY,maxZ; };
static std::vector<std::pair<int32_t,int32_t>> markers;
const auto& PhotoAltars(uint8_t*) { return markers; }
template<class T> bool Peek(const void* p,T& value) {
    std::memcpy(&value,p,sizeof value);
    return true;
}
#include "../src/base_photo_zones.inl"

int main() {
    uint8_t registry[0x30+2*0x130]{};
    auto entry = [&](uint32_t index, BuildZoneBox b) {
        auto* e = registry + 0x30 + 0x130*index;
        std::memcpy(e+0xf0,&b.minX,12);
        std::memcpy(e+0x100,&b.maxX,12);
        if (registry[0x24] <= index) registry[0x24] = static_cast<uint8_t>(index+1);
    };
    BuildZoneBox shot{};
    auto at = [&](float x,float z,bool trusted=true) {
        return ZoneIn(nullptr,registry,trusted,x,z,shot);
    };
    // Reported registry and player, simulated markers (ten adjoining, twelve elsewhere).
    entry(0,{2568,805,654,4008,1102,1690});
    assert(!at(3746,1424));
    for (int x=0;x<5;++x) for(int z=0;z<2;++z)
        markers.emplace_back(3350+x*100,1320+z*100);
    for (int i=0;i<12;++i) markers.emplace_back(6000+100*i,3000);
    assert(!at(3746,1424,false));
    assert(at(3746,1424));
    assert(shot.minX==3670 && shot.maxX==3830 && shot.minZ==1340 && shot.maxZ==1500);
    assert(at(3710,1415) && shot.minX==3670);
    assert(at(3700,1415) && shot.minX==3570);
    assert(!at(2800,900) && !at(6000,3000));
    auto sweep = [&](){
        int total=0,kept=0;
        bool valid=VisitZones(nullptr,registry,true,[&](const BuildZoneBox& z){
            ++total;
            if(z.minX==3670 && z.maxZ==1500) ++kept;
        });
        assert(valid);
        return std::make_pair(total,kept);
    };
    assert(sweep()==std::make_pair(10,1));
    markers.erase(markers.begin()+9);
    assert(sweep()==std::make_pair(9,0));
    assert(!at(3746,1424));
    entry(1,{5960,0,2960,6040,80,3040});
    assert(at(6000,3000) && shot.minX==5960 && shot.maxX==6040);
    entry(0,{NAN,0,654,4008,1102,1690});
    assert(!at(3650,1420));
    assert(at(6000,3000));
    registry[0x24]=65;
    assert(!at(6000,3000));
    puts("PASS: oversized registry, 22 altars, nearest shot, cleanup, normal zones and invalid entries");
}
