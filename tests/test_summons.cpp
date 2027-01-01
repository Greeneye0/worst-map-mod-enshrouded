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

        // Killed by it, back from the altar a minute later: it stands there already, perhaps as another entity
        auto back=a; back.id=7; back.x+=20;
        auto fallen=back; fallen.dead=true;
        auto summon=[&] {
            t.reset();
            assert(!t.update(s,0,{}) && !t.update(s,1600,{a}));
            assert(t.awaits(s,1600));
            t.leave(); // dead, and far away
        };
        summon();
        assert(!t.update(s,60000,{back}) && !t.update(s,60250,{back}));
        assert(t.update(s,60500,{fallen}));
        assert(!t.awaits(s,60500) && !t.update(s,60750,{fallen}));
        // met and killed on the way, before the player is at the stone; and the very same entity
        summon();
        assert(!t.update(s,60000,{back},false) && t.update(s,60250,{fallen},false));
        summon();
        assert(!t.update(s,60000,{a}) && t.update(s,60250,{corpse}));
        // died twice
        summon();
        assert(!t.update(s,60000,{back}));
        t.leave();
        assert(!t.update(s,120000,{back}) && t.update(s,120250,{fallen}));
        // only its corpse is there (someone else killed it), too far from the stone, or half an hour later: not counted
        summon();
        assert(!t.update(s,60000,{fallen}) && !t.update(s,60250,{fallen}));
        summon();
        back.x+=30; fallen.x+=30;
        assert(!t.update(s,60000,{back}) && !t.update(s,60250,{fallen}));
        back.x-=30; fallen.x-=30;
        summon();
        assert(!t.awaits(s,1600+t.kWaitMs+1));
        assert(!t.update(s,1600+t.kWaitMs+1,{back}) && !t.update(s,1600+t.kWaitMs+250,{fallen}));
        // another of its kind was there all along: that one's death doesn't count, the summoned one's at the stone does
        auto other=back; other.id=9;
        auto otherFallen=other; otherFallen.dead=true;
        t.reset();
        assert(!t.update(s,0,{other}) && !t.update(s,1600,{other,a}));
        t.leave();
        assert(!t.update(s,60000,{other,a}) && !t.update(s,60250,{otherFallen,a}));
        assert(t.update(s,60500,{otherFallen,corpse}));
        // coming from afar, what loads late at the stone was not summoned
        t.reset();
        assert(!t.update(s,0,{},false) && !t.update(s,1600,{a},false) && !t.awaits(s,1600));
        assert(!t.update(s,1850,{a}) && !t.update(s,2100,{corpse}));
    }
    puts("PASS: summon deaths, baseline enemies, corpses, distance, lost tracking and coming back after dying");
}
