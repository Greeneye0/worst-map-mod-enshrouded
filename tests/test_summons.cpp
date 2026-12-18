#include <cassert>
#include <cstdio>
#include "../src/summon_tracker.h"

int main() {
    using namespace summon_tracker;
    for (const Stone& s:sites) for (auto asset:s.assets) {
        if (!asset) continue;
        Tracker t;
        Sample a{1,asset,float(s.x),float(s.y),float(s.z),false};
        auto corpse=a; corpse.dead=true;
        assert(!t.update(s,0,{a}));
        assert(!t.update(s,1800,{corpse}));
        t.reset();
        assert(!t.update(s,0,{}));
        assert(!t.update(s,1600,{corpse}));
        assert(!t.update(s,1700,{a}));
        assert(!t.update(s,1800,{corpse}));
        t.reset();
        assert(!t.update(s,0,{}));
        assert(!t.update(s,1600,{a}));
        assert(!t.update(s,1850,{}));
        assert(!t.update(s,2000,{a}));
        assert(t.update(s,2200,{corpse}));
        assert(!t.update(s,2300,{corpse}));
        t.reset();
        a.x+=30;
        assert(!t.update(s,0,{}));
        assert(!t.update(s,1600,{a}));
        assert(!t.update(s,1900,{corpse}));
        t.reset();
        a.x-=30;
        assert(!t.update(s,0,{}));
        assert(!t.update(s,1600,{a}));
        assert(!t.update(s,5000,{corpse}));
    }
    puts("PASS: summon deaths, baseline enemies, corpses, distance and lost tracking");
}
