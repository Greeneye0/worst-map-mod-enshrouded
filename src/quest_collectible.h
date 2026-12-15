#pragma once
// Included inside unlock_map_markers after the deposit and quest tables.
// Ambiguous knowledge IDs cannot identify a single reveal or landing point.
inline size_t QuestSpot(const QuestTarget& target) {
    // A story can share a progress flag with a different note. Prefer the
    // exact localized title ID, and never guess between repeated titles.
    size_t byName=kOreDepositCount, byFlag=kOreDepositCount;
    size_t names=0, flags=0;
    for(size_t i=0;i<kKnowledgeSpotCount;++i) {
        const auto& spot=kKnowledgeSpots[i];
        const size_t d=kKnowledgeFirstDeposit+i;
        if(target.lore && kOreDeposits[d].ore!=kLoreFirst) continue;
        if(target.lore && target.objective && target.objective==spot.nameLoca) {
            byName=d;
            ++names;
        }
        if(target.knowledge && spot.knowledge==target.knowledge) {
            byFlag=d;
            ++flags;
        }
    }
    if(names) return names==1 ? byName : kOreDepositCount;
    return flags==1 ? byFlag : kOreDepositCount;

}

inline const char* QuestRevealLabel(size_t d) {
    if(d>=kOreDepositCount) return nullptr;
    const auto row=kOreDeposits[d].ore;
    if(row==kSoulsFirst) return "Show Survivor Soul";
    if(row==kLoreFirst) return "Show Lore Note";
    if(row==kBossesFirst) return "Show Boss";
    if(row==static_cast<size_t>(Ore::Collectible)) return "Show Collectible";
    return "Show Item";
}

inline size_t CollectibleSpot(const QuestTarget& t) {
    if (!t.knowledge) return kOreDepositCount;
    size_t result=kOreDepositCount;
    for (size_t i=0;i<kKnowledgeSpotCount;++i) {
        if (kKnowledgeSpots[i].knowledge!=t.knowledge) continue;
        const size_t d=kKnowledgeFirstDeposit+i;
        if (kOreDeposits[d].ore!=static_cast<size_t>(Ore::Collectible)) continue;
        if (result!=kOreDepositCount) return kOreDepositCount;
        result=d;
    }
    return result;
}

template<class Done>
size_t CollectibleForPin(const QuestTarget* first,const QuestTarget* end,const QuestTarget* step,Done done) {
    if (step) return CollectibleSpot(*step);
    size_t fallback=kOreDepositCount;
    for (auto t=first;t!=end;++t) {
        if (t->title) continue;
        const auto d=CollectibleSpot(*t);
        if (d==kOreDepositCount) continue;
        if (!done(d)) return d;
        if (fallback==kOreDepositCount) fallback=d;
    }
    return fallback;
}

inline bool OfferCollectible(size_t spot,size_t revealed,bool rowOn) {
    return !rowOn && spot<kOreDepositCount && spot!=revealed;
}

inline bool DismissCollectible(size_t hovered,size_t& revealed) {
    if (revealed>=kOreDepositCount || hovered!=revealed) return false;
    revealed=kOreDepositCount;
    return true;
}

// Rumor-only collections use the journal objective as the collection title.
inline uint32_t CollectibleQuestLabelId(size_t d) {
    if (d<kKnowledgeFirstDeposit || d>=kKnowledgeFirstDeposit+kKnowledgeSpotCount ||
        kOreDeposits[d].ore!=static_cast<size_t>(Ore::Collectible)) return 0;
    const auto key=kKnowledgeSpots[d-kKnowledgeFirstDeposit].knowledge;
    if (!key) return 0;
    uint32_t label=0;
    for (const auto& t:kQuestTargets) {
        if (t.knowledge!=key) continue;
        const auto id=t.title?t.title:t.objective;
        if (!id) continue;
        if (label && label!=id) return 0;
        label=id;
    }
    return label;
}
