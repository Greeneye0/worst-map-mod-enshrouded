#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <set>
#include "../src/ore_deposits.h"
#include "../src/quest_destination.h"
namespace unlock_map_markers {
#include "../src/quest_collectible.h"
}
using namespace unlock_map_markers;
int main() {
    std::set<uint32_t> pins, souls;
    int mapped=0, quests=0, lore=0, notes=0, rescues=0;
    for(size_t i=0;i<kKnowledgeSpotCount;++i) {
        if(kOreDeposits[kKnowledgeFirstDeposit+i].ore!=kSoulsFirst) continue;
        assert(kKnowledgeSpots[i].nameLoca && kKnowledgeSpots[i].knowledge);
        assert(souls.insert(kKnowledgeSpots[i].knowledge).second);
    }
    for(const auto& t:kQuestTargets) {
        const auto d=QuestSpot(t);
        if(t.title==0x00eedacf && !t.lore) {
            if(t.step<2) {
                assert(d<kOreDepositCount && kOreDeposits[d].ore==kLoreFirst);
                assert(int(kOreDeposits[d].x)==(t.step==0?8320:8735) || (t.step==1 && int(kOreDeposits[d].x)==8736));
                assert(!t.y);
            } else assert(LootDestination(t).mode==4);
        }
        if(t.lore) {
            ++lore;
            if(d!=kOreDepositCount) {
                assert(kOreDeposits[d].ore==kLoreFirst);
                ++notes;
            }
        } else if(t.title) {
            assert(t.tip && *t.tip);
            ++quests;
            if(d<kOreDepositCount || t.y>0) ++mapped;
            if(t.knowledge && !t.y) assert(d<kOreDepositCount);
            if(t.marker==0xe8d0be90u) assert(d<kOreDepositCount && kOreDeposits[d].ore==kSoulsFirst);
            if(t.marker==0x0d8261fbu) {
                assert(t.step==1 || t.step==2);
                assert(LootDestination(t).mode==(t.step==1?1:4));
                assert(t.step==1?t.y>1979:t.y<1976);
            }

        }
        if(d<kOreDepositCount && kOreDeposits[d].ore==kSoulsFirst) ++rescues;
        if(t.marker==0x14c0a67fu) {
            assert(d<kOreDepositCount && kOreDeposits[d].ore==kSoulsFirst);
            assert(kKnowledgeSpots[d-kKnowledgeFirstDeposit].nameLoca==0x71310596u);
            assert(kOreDeposits[d].topY==828 || kOreDeposits[d].topY==827);
            assert(!strcmp(QuestRevealLabel(d),"Show Survivor Soul"));
            assert(strstr(t.tip,"watchtower"));
        }
        if(t.marker==0x086b852eu && t.step==2) assert(d==kOreDepositCount);
    }
    printf("%d quest hints, %d lore steps (%d exact), %d rescue steps, %zu souls\n",quests,lore,notes,rescues,souls.size());
    assert(quests==240 && lore==96 && notes==95 && souls.size()==28 && rescues==32 && mapped==207);
    for(const auto& t:kQuestTargets) {
        if(!t.title) assert(t.item && (t.y>0 || *t.tip));
        if(t.lore && t.marker==0xcc8b739bu) {
            const auto d=QuestSpot(t);
            assert(d<kOreDepositCount && kKnowledgeSpots[d-kKnowledgeFirstDeposit].nameLoca==t.objective);
        }
    }
    int multi=0;
    for(const auto& t:kQuestTargets) if(t.title && !t.lore) {
        std::set<uint32_t> known;
        auto next=[&](){return NextQuestPart(&t,[&](uint32_t id){return known.count(id);});};
        assert(next()==&t);
        known.insert(t.knowledge);
        if(next()==&t) continue;
        ++multi;
        for(int n=1;n<3;++n) {
            auto p=next();
            assert(p->title==t.title && p->marker==t.marker && p->step==t.step);
            assert(p->y>0 || QuestSpot(*p)<kOreDepositCount);
            assert(known.insert(p->knowledge).second);
        }
        assert(known.count(next()->knowledge));
    }
    assert(multi==2);
    printf("Mapped %d of %d\n",mapped,quests);
    assert(!QuestRevealLabel(kOreDepositCount));
    auto none=[](size_t){return false;};
    for(auto p=kQuestTargets;p!=kQuestTargets+sizeof(kQuestTargets)/sizeof(*kQuestTargets);++p) {
        const auto d=CollectibleSpot(*p);
        if(d==kOreDepositCount)continue;
        assert(kOreDeposits[d].ore==94);
        pins.insert(p->marker);
        if(p->marker==0x393a15a4u) {
            assert(kOreDeposits[d].x==4373 && kOreDeposits[d].z==2756 && kOreDeposits[d].topY==788);
            assert(CollectibleQuestLabelId(d)==0x6b6a4171u); // Fleeting Memory
            assert(!CollectibleQuestLabelId(kOreDepositCount));
            assert(!CollectibleQuestLabelId(0));
            size_t revealed=kOreDepositCount;
            assert(!DismissCollectible(kOreDepositCount,revealed));
            assert(!OfferCollectible(kOreDepositCount,revealed,false));
            assert(!OfferCollectible(d,revealed,true));
            assert(OfferCollectible(d,revealed,false));
            revealed=d;
            assert(!OfferCollectible(d,revealed,false));
            assert(!DismissCollectible(d+1,revealed) && revealed==d);
            assert(DismissCollectible(d,revealed) && revealed==kOreDepositCount);
            assert(OfferCollectible(d,revealed,false));
            assert(!DismissCollectible(d,revealed));
            assert(CollectibleForPin(p,p+1,nullptr,none)==d);
            assert(CollectibleForPin(p,p+1,p,none)==d);
        }
    }
    assert(pins.count(0x393a15a4u));
    QuestTarget pair[2]{};
    size_t a=kOreDepositCount,b=kOreDepositCount;
    for(auto& t:kQuestTargets) {
        if(t.title || CollectibleSpot(t)==kOreDepositCount)continue;
        if(a==kOreDepositCount){a=CollectibleSpot(t);pair[0]=t;}
        else if(a!=CollectibleSpot(t)){b=CollectibleSpot(t);pair[1]=t;break;}
    }
    assert(b!=kOreDepositCount);
    assert(CollectibleForPin(pair,pair+2,nullptr,none)==a);
    assert(CollectibleForPin(pair,pair+2,nullptr,[&](size_t d){return d==a;})==b);
    assert(CollectibleForPin(pair,pair+2,pair+1,none)==b);
    assert(CollectibleSpot({})==kOreDepositCount);
    printf("PASS %zu collectible markers, single and shared targets\n",pins.size());
}
