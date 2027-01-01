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
    bool close = false; // the player has been at the stone since tracking began: what appears there now was summoned
    struct Seen { uint64_t id, asset, at; bool summoned; };
    std::vector<Seen> seen;
    // Enemies summoned while the player was there and not seen dying yet. They outlive the player's own death ("After
    // respawning, I went back and killed the boss. However, the fell summoning stone was not marked as completed",
    // IsaacOscar, bug 1206738): back at the stone such an enemy still counts. alone: no other of its kind was around.
    struct Waiting { const Stone* stone; uint64_t id, asset, at; bool alone; };
    std::vector<Waiting> waiting;
    static constexpr uint64_t kWaitMs = 30 * 60 * 1000; // (the game resets the place after that long)
    void leave() { stone=nullptr; seen.clear(); close=false; }
    void reset() { leave(); waiting.clear(); }
    bool awaits(const Stone& s, uint64_t now) const {
        return std::any_of(waiting.begin(),waiting.end(),[&](auto& w){return w.stone==&s && now-w.at<=kWaitMs;});
    }
    // The waiting enemy this live one is: the same entity, or (it may come back as a new one) its kind near the stone
    Waiting* awaited(const Stone& s, const Sample& c, const std::vector<Sample>& samples) {
        const float x=c.x-s.x,y=c.y-s.y,z=c.z-s.z,d=x*x+y*y+z*z;
        for (auto& w:waiting) {
            if (w.stone!=&s || w.asset!=c.asset) continue;
            if (w.id==c.id) return &w;
            if (std::any_of(samples.begin(),samples.end(),[&](auto& o){return o.id==w.id && o.asset==w.asset;})) continue;
            if (d<=(w.alone ? 1600.f : 144.f)) return &w;
        }
        return nullptr;
    }
    // Start with a baseline of local enemies. Only a new matching spawn at the stone
    // can count, now or after the player has been away. Losing sight of it, walking
    // away or seeing a corpse cannot count. here: the player is at the stone.
    bool update(const Stone& s, uint64_t now, const std::vector<Sample>& samples, bool here=true) {
        if (stone!=&s || now-last>2000) {
            leave();
            stone=&s;
            since=now;
        }
        last=now;
        if (!close) { since=now; close=here; }
        std::erase_if(waiting,[&](auto& w){return now-w.at>kWaitMs;});
        for (const auto& c:samples) {
            if (!s.accepts(c.asset)) continue;
            auto it=std::find_if(seen.begin(),seen.end(),[&](auto& a){return a.id==c.id && a.asset==c.asset;});
            Waiting* w=c.dead ? nullptr : awaited(s,c,samples);
            if (it==seen.end()) {
                const float x=c.x-s.x,y=c.y-s.y,z=c.z-s.z;
                const bool spawned=!c.dead && close && now-since>=1500 && x*x+y*y+z*z<=144.f;
                if (spawned && !w) {
                    const bool alone=std::none_of(samples.begin(),samples.end(),[&](auto& o){return o.id!=c.id && o.asset==c.asset && !o.dead;});
                    waiting.push_back({&s,c.id,c.asset,now,alone});
                    w=&waiting.back();
                }
                seen.push_back({c.id,c.asset,now,spawned || w});
            } else {
                if (now-it->at>2000) it->summoned=w!=nullptr;
                it->at=now;
                if (c.dead && it->summoned) {
                    leave();
                    std::erase_if(waiting,[&](auto& a){return a.stone==&s;});
                    return true;
                }
            }
            if (w) w->id=c.id,w->at=now;
        }
        std::erase_if(seen,[&](auto& a){return now-a.at>60000;});
        return false;
    }
};
}
