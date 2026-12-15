#include <initializer_list>
#include <cassert>
#include <cstdint>
#include "../src/altar_menu.h"
using namespace altar_menu;
int main() {
    constexpr int64_t ns=1000000000LL;
    assert(SecondsLeft(61*ns,ns)==60);
    assert(SecondsLeft(61*ns,ns+1)==60);
    assert(SecondsLeft(61*ns,2*ns)==59);
    assert(SecondsLeft(61*ns,61*ns-1)==1);
    assert(SecondsLeft(61*ns,62*ns)==0);
    assert(SecondsLeft(61*ns,0)==-1);
    assert(SecondsLeft(INT64_MAX,ns)==-1);
    for(int mask=0;mask<256;++mask) assert(Allowed(mask)==bool(mask&16));
    Target a{1,{1,2}}, b{1,{1,3}}, c{2,{1,2}}, inactive{1,{1,2},true};
    for(auto stale:{Target{},b,c,inactive}){
        Confirmation check;
        assert(!check.Pick(a,a,false,100));
        assert(check.Show(a,460));
        assert(!check.Pick(a,stale,true,470));
        assert(!check.Show(a,490));
    }
    Confirmation check;
    assert(!check.Pick(a,a,false,100));
    assert(!check.Pick(a,a,true,200));
    assert(check.Pick(a,a,true,470));
    assert(!check.Pick(inactive,inactive,false,500));
    assert(check.Pick(inactive,inactive,false,2500));
    assert(!check.Pick(a,a,false,5000));
    assert(!check.Show(a,5500));
    assert(!check.Pick(a,a,false,6000));
    for(int i=6100;i<=10000;i+=100)assert(check.Show(a,i));
    assert(!check.Show(a,10001));
    assert(StorageChest(0xf7d5170c) && StorageChest(0x0cc076a8));
    assert(!StorageChest(0xdda3aef7) && !StorageChest(0xa9b54dc5));
    for(unsigned level:{1u,2u,4u})for(int count:{0,3,4,12}) {
        Confirmation flow;
        Target base=a;
        base.level=level;
        const bool warning=level>1 || count>3;
        assert(!flow.Pick(base,base,false,100,count));
        assert(flow.Show(base,500) && flow.warning==warning);
        assert(flow.Pick(base,base,true,500,count)==!warning);
        if(warning) {
            assert(flow.acknowledged && !flow.Pick(base,base,true,550,count));
            assert(flow.Pick(base,base,true,900,count));
            assert(!flow.warning);
        }
    }
    Confirmation missing;
    assert(!missing.Pick(a,a,false,100,-1) && missing.warning && missing.unknown);
    Confirmation stale;
    assert(!stale.Pick(a,a,false,100,3));
    assert(!stale.Pick(a,a,true,500,4) && stale.warning);
    assert(!stale.Pick(a,a,true,900,4) && stale.acknowledged);
    assert(!stale.Pick(a,b,true,1300,4) && !stale.warning);
    assert(stale.Pick(inactive,inactive,false,1700,4));
}
