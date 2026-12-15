#pragma once
struct QuestTarget {
    uint32_t marker, title, step, objective, item;
    float x,y,z;
    const char* source;
    uint32_t knowledge;
    const char* tip="";
    bool lore=false;
    int mode=0; // Explicit scene interaction, otherwise infer from the loot source.
};
static constexpr QuestTarget kQuestTargets[] = {
#include "quest_targets.inc"
};


static constexpr QuestTarget kQuestParts[] = {
#include "quest_parts.inc"
};

// A single marker can require several pickups or notes at different sites.
// Never advance to another journal step just because its marker is shared.
template<class Known>
inline const QuestTarget* NextQuestPart(const QuestTarget* step, Known known) {
    if(!step || step->lore || !step->knowledge || !known(step->knowledge)) return step;
    for(const auto& part:kQuestParts)
        if(part.marker==step->marker && part.title==step->title && part.step==step->step &&
           !known(part.knowledge)) return &part;
    return step;
}

struct QuestDestination {
    double x=0,y=0,z=0;
    int mode=0;
    bool done=false;
};

inline QuestDestination LootDestination(const QuestTarget& t) {
    if (!(t.y>0)) return {};
    if(t.mode) return {t.x,t.y,t.z,t.mode};
    const bool chest=std::strstr(t.source,"Chest") || std::strstr(t.source,"Sarcophagus");
    const bool enemy=std::strstr(t.source,"Enemy") || std::strstr(t.source,"Skeleton");
    return {t.x,t.y,t.z,chest?4:enemy?2:1};
}

// Shared pins use journal order, preferring the first remaining item.
template<class Lookup>
QuestDestination PickDestination(const QuestTarget* first,const QuestTarget* end,
                                 const QuestTarget* step,Lookup lookup) {
    if(step) return lookup(*step);
    QuestDestination fallback;
    for(auto t=first;t!=end;++t) {
        if(t->title) continue;
        auto dest=lookup(*t);
        if(!dest.mode) continue;
        if(!dest.done) return dest;
        if(!fallback.mode) fallback=dest;
    }
    return fallback;
}
