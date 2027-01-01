std::string StoneTimerText() {
    std::string out;
    for (const auto& s:summon_tracker::sites) {
        auto it=g_stoneTimers.find(PlaceKey(s.x,s.z));
        if (it!=g_stoneTimers.end())
            out+=std::to_string(s.x)+","+std::to_string(s.z)+":"+std::to_string(int(it->second))+";";
    }
    return out;
}
void MergeStoneTimers(const char* text) {
    int x,z,seconds,used;
    while (sscanf_s(text,"%d,%d:%d%n",&x,&z,&seconds,&used)==3) {
        for (const auto& s:summon_tracker::sites) if (s.x==x && s.z==z) {
            double elapsed=std::max(0,seconds);
            auto [it,added]=g_stoneTimers.emplace(PlaceKey(x,z),elapsed);
            if (!added) it->second=std::min(it->second,elapsed);
            break;
        }
        text+=used;
        if (*text==';') ++text;
    }
}

void ResetSummons() { g_summonTracker.reset(); }

bool ToggleSummon(float wx,float wz,float radius) {
    if (g_bossCharacter.empty() || !g_oreEnabled[kSummonsFirst]) return false;
    const summon_tracker::Stone* closest=nullptr;
    float best=radius*radius;
    for (const auto& s : summon_tracker::sites) {
        float d=(wx-s.x)*(wx-s.x)+(wz-s.z)*(wz-s.z);
        const auto key=PlaceKey(s.x,s.z);
        if (tracking::value[tracking::Stones]==tracking::Hide &&
            tracking::Active(g_summonsDone.count(key)!=0,g_stoneTimers.count(key)!=0,tracking::value[tracking::StoneMinutes])) continue;
        if (d>=best || MarkClickSkipsSpot(s.x,s.y,s.z)) continue;
        best=d;
        closest=&s;
    }
    if (!closest) return false;
    const auto key=PlaceKey(closest->x,closest->z);
    NoteMarkStep(7,key,g_summonsDone.count(key)!=0,false,g_stoneTimers.count(key)?g_stoneTimers.at(key):-1);
    const bool done=g_summonsDone.insert(key).second;
    if (!done) {
        g_summonsDone.erase(key);
        g_stoneTimers.erase(key);
    } else g_stoneTimers[key]=0;
    g_lootSaveDirty=true;
    ResetSummons();
    SaveManualBosses();
    AnnounceMarkDone(OreName(kSummonsFirst),done);
    return true;
}

void UpdateSummons(uint8_t* client) {
    static uint64_t last=0;
    const auto now=GetTickCount64();
    if (now-last<250) return;
    last=now;
    float x=0,z=0;
    // (Away from the stone, dead or respawning: only the tracking ends. What was summoned is still waited for.)
    if (g_bossCharacter.empty() || !GetHudPlayerWorldPos(client,x,z)) return g_summonTracker.leave();
    for (const auto& s:summon_tracker::sites) {
        const float distance=(s.x-x)*(s.x-x)+(s.z-z)*(s.z-z);
        const float range=g_summonTracker.stone==&s || g_summonTracker.awaits(s,now) ? 90.f : 35.f;
        if (distance>range*range) continue;
        std::vector<creature_live::LiveCreature> live;
        if (!creature_live::Scan(live,x,z,110.f)) return;
        std::vector<summon_tracker::Sample> nearby;
        for (const auto& c:live) {
            if (c.model<0) continue;
            nearby.push_back({creature_live::Key(c.registry,c.entity),kCreatureModels[c.model].asset,c.x,c.y,c.z,c.dead});
        }
        const size_t waited=g_summonTracker.waiting.size();
        const bool completed=g_summonTracker.update(s,now,nearby,distance<=35.f*35.f);
        if (g_log && g_summonTracker.waiting.size()>waited) g_log("Summoning stone at %d,%d: its enemy is here",s.x,s.z);
        if (completed) {
            g_summonsDone.insert(PlaceKey(s.x,s.z));
            g_stoneTimers[PlaceKey(s.x,s.z)]=0;
            g_lootSaveDirty=true;
            SaveManualBosses();
            if (g_log) g_log("Summoning stone at %d,%d completed",s.x,s.z);
        }
        return;
    }
    g_summonTracker.leave();
}
