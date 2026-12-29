#include "../src/hd_pool_policy.h"
#include <array>
#include <cassert>
#include <cstdio>
using namespace hd_pool_policy;
int main() {
    std::array<Slot,kSlots> slots{};
    for (int extent=1;extent<2048;extent+=7) {
        int maximum=0;
        for (int x=0;x<256;++x) {
            const int count=int(std::ceil((x+extent)/256.0))-x/256;
            maximum=std::max(maximum,count);
            assert(count<=Coverage(float(extent),256,160));
        }
        assert(Coverage(float(extent),256,160)<=maximum+1);
    }
    assert(Coverage(4000,256,2)==2);
    assert(!Stale({123,987,100,0,true,true},104,2));
    assert(Stale({123,987,100,0,true,true},105,2));
    assert(!Stale({123,987,100,0,true,false},105,2));
    assert(!Stale({123,987,100,0,true,true},99,2));
    Lookup lookup;
    slots[23] = {123, 987, 100, 0, true, true};
    assert(lookup.Locate(slots.data(),123)==23 && lookup.Locate(slots.data(),987)==23);
    slots[23] = {987, 0, 101, 101, true, false};
    assert(lookup.Locate(slots.data(),123)==-1 && lookup.Locate(slots.data(),987)==23);
    slots={};
    assert(lookup.Locate(slots.data(),987)==-1);
    for(size_t i=0;i<kSlots;++i){
        const int v=Victim(slots.data(),100,3);assert(v==int(i));
        slots[v]={0,uint64_t(i),100,0,false,true};
        assert(lookup.Locate(slots.data(),i)==v);
    }
    assert(Victim(slots.data(),100000,3)==-1); // outstanding uploads never overwritten
    for(size_t i=0;i<kSlots;++i)slots[i]={uint64_t(i),0,100,100,true,false};
    assert(Victim(slots.data(),100,3)==-1);
    assert(Victim(slots.data(),105,3)==-1);
    assert(Victim(slots.data(),106,3)==0);
    assert(Victim(slots.data(),99,3)==-1); // counter rollback must fail closed
    slots[0].lastUse=106;assert(Victim(slots.data(),106,3)==1);
    // Many more distinct contents than the old loader's 128-image budget;
    // slots and memory stay bounded, pinned UI contents stay untouched.
    slots={};uint64_t replacements=0;
    for(uint64_t frame=1;frame<10000;++frame){
        for(int j=0;j<4;++j){
            const uint64_t key=frame*4+j;
            int v=Victim(slots.data(),frame,8);assert(v>=0);
            if(slots[v].valid)++replacements;
            slots[v]={key,0,frame,frame,true,false};
            assert(lookup.Locate(slots.data(),key)==v);
            assert(lookup.Locate(slots.data(),key)==v);
            if(key>=kSlots+4)assert(lookup.Locate(slots.data(),key-kSlots)==-1);
        }
        for(const auto& slot:slots)if(slot.valid&&frame-slot.lastUse<=10)assert(!Retired(slot,frame,8));
    }
    assert(replacements>39000);
    static_assert(kBaseSlots*kBytes==96*1024*1024 && kSlots*kBytes==160*1024*1024);
    // the smaller pool: nothing past its count is ever handed out or found
    slots={};
    for(size_t i=0;i<kBaseSlots;++i)slots[i]={uint64_t(i+1),0,100,100,true,false};
    assert(Victim(slots.data(),101,3,kBaseSlots)==-1 && Victim(slots.data(),101,3)==int(kBaseSlots));
    slots[500]={777777,0,100,100,true,false};
    Lookup both;
    assert(both.Locate(slots.data(),777777)==500 && both.Locate(slots.data(),777777,kBaseSlots)==-1 && Find(slots.data(),777777,kBaseSlots)==-1);
    // which pack and screen take the bigger pool: 8 px a metre from about 3,200 pixels wide (UI units 1,920 a width)
    assert(SlotsFor(8,4,3840/1920.f)==kSlots && SlotsFor(8,4,2560/1920.f)==kBaseSlots && SlotsFor(8,4,1)==kBaseSlots);
    assert(SlotsFor(4,2,3840/1920.f)==kBaseSlots && SlotsFor(2,1,2)==kBaseSlots && SlotsFor(8,0,2)==kBaseSlots);
    // a 4K screen: 8 px a metre at the closest zoom and at the furthest one it is chosen for; the smaller pool as before
    for(float zoom : {6.4f,5.34f}) {
        const float tile=32*zoom;
        assert(Fits(Coverage(3840,tile,320),Coverage(2160,tile,320),1+3840/tile,1+2160/tile,kSlots));
        assert(!Fits(Coverage(3840,tile,320),Coverage(2160,tile,320),1+3840/tile,1+2160/tile,kBaseSlots));
    }
    assert(Fits(16,10,16,10,kBaseSlots) && Fits(18,10,17,9.4f,kBaseSlots) && !Fits(18,10,18,10,kBaseSlots) && !Fits(19,10,10,10,kBaseSlots));
    assert(TilesKept(kSlots)>TilesKept(kBaseSlots) && TilesKept(kSlots)>=2*340);
    // uploads a frame: more while the game's own buffer is under half full, the 8 of before when it is not or unknown
    constexpr uint64_t mb=1024*1024;
    assert(UploadsFor(0,88*mb)==24 && UploadsFor(43*mb,88*mb)==24 && UploadsFor(44*mb,88*mb)==8 && UploadsFor(88*mb,88*mb)==8 && UploadsFor(89*mb,88*mb)==8);
    assert(UploadsFor(0,0)==8 && UploadsFor(0,32*mb)==8 && UploadsFor(0,48*mb)==24);
    // the threads that make tiles ready: never all of a small processor
    assert(Workers(1)==2 && Workers(4)==2 && Workers(6)==3 && Workers(8)==4 && Workers(24)==4);
    // base photos: 8 px a metre only on a screen that shows them, 4 otherwise whatever the pack, never less than the pack has
    auto level=[](std::initializer_list<float> ppm,float screen){return PhotoLevel(int(ppm.size()),screen,[&](int k){return ppm.begin()[k];});};
    assert(level({8,4,2,1},3840/1920.f)==0 && level({8,4,2,1},3440/1920.f)==0 && level({8,4,2,1},2560/1920.f)==1 && level({8,4,2,1},1)==1 && level({8,4,2,1},.67f)==1);
    assert(level({4,2,1},3840/1920.f)==0 && level({4,2,1},1)==0 && level({4,2,1},.67f)==0 && level({2,1},1)==0 && level({8},1)==0 && level({},1)==0);
    std::puts("PASS: bounded 96 MiB pool (160 MiB for 8 px/m on a 4K screen), 39,900+ reuses, pending and in-flight guards, rollback, LRU and key zero");
}
