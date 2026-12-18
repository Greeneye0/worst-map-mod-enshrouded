#pragma once
#include <cstdint>
#include <vector>
#include <algorithm>

namespace summon_tracker {
struct Stone {
    int x,y,z;
    uint64_t assets[5];
    bool accepts(uint64_t asset) const {
        for (auto a: assets) if (asset && a==asset) return true;
        return false;
    }
};
#include "summon_sites.inl"

struct Sample {
    uint64_t id, asset;
    float x,y,z;
    bool dead;
};
struct Tracker {
    const Stone* stone = nullptr;
    uint64_t since = 0, last = 0;
    struct Seen { uint64_t id, asset, at; bool summoned; };
    std::vector<Seen> seen;
    void reset() { stone=nullptr; seen.clear(); }
    // Start with a baseline of local enemies. Only a new matching spawn at the stone
    // can count. Losing sight of it, walking away or seeing a corpse cannot count.
    bool update(const Stone& s, uint64_t now, const std::vector<Sample>& samples) {
        if (stone!=&s || now-last>2000) {
            reset();
            stone=&s;
            since=now;
        }
        last=now;
        for (const auto& c:samples) {
            if (!s.accepts(c.asset)) continue;
            auto it=std::find_if(seen.begin(),seen.end(),[&](auto& a){return a.id==c.id && a.asset==c.asset;});
            if (it==seen.end()) {
                const float x=c.x-s.x,y=c.y-s.y,z=c.z-s.z;
                seen.push_back({c.id,c.asset,now,!c.dead && now-since>=1500 && x*x+y*y+z*z<=144.f});
            } else {
                if (now-it->at>2000) it->summoned=false;
                it->at=now;
                if (c.dead && it->summoned) { reset(); return true; }
            }
        }
        std::erase_if(seen,[&](auto& a){return now-a.at>60000;});
        return false;
    }
};
}
