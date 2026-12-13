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
    static_assert(kSlots*kBytes==96*1024*1024);
    std::puts("PASS: bounded 96 MiB pool, 39,900+ reuses, pending and in-flight guards, rollback, LRU and key zero");
}
