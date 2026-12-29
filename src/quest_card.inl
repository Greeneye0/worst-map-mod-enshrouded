// Included by map_key_panel.cpp. One record per journal step or collectible hint.
// A marker can belong to multiple quests and to several items in a set.
#include "quest_destination.h"
#include "quest_collectible.h"

std::string QuestLabel(uint32_t id) {
    char text[512]{};
    if (!id || !ReadLocaText(id,text,sizeof(text))) return {};
    std::string out;
    bool tag=false;
    for(const char* p=text;*p;++p) {
        if (*p=='<') tag=true;
        else if (*p=='>') tag=false;
        else if (!tag) out+=(*p=='\n'||*p=='\r')?' ':*p;
    }
    for(size_t at=0;(at=out.find("\xe2\x80\x94",at))!=std::string::npos;)out.replace(at,3,"-");
    while(!out.empty() && out.back()==' ') out.pop_back();
    return out;
}



std::string CollectibleQuestSubtitle(size_t spot) {
    if(spot>=kKnowledgeFirstDeposit && spot<kKnowledgeFirstDeposit+kKnowledgeSpotCount) {
        const auto row=kOreDeposits[spot].ore;
        if(row==kSoulsFirst || row==kLoreFirst) {
            const auto key=kKnowledgeSpots[spot-kKnowledgeFirstDeposit].knowledge;
            if(key) for(const auto& t:kQuestTargets)
                if(t.title && t.knowledge==key && (row==kSoulsFirst || t.lore)) {
                    auto title=QuestLabel(t.title);
                    if(!title.empty()) return title;
                }
            if(umm_lang::Current()==umm_lang::Lang::English)
                return row==kSoulsFirst ? "Survivor Soul" : "Read this lore note";
        }
    }
    return QuestLabel(CollectibleQuestLabelId(spot));
}

struct ObjectiveCard {
    std::string heading;
    std::vector<std::string> lines;
    void add(std::string s) {
        if (!s.empty() && s!=heading && std::find(lines.begin(),lines.end(),s)==lines.end()) lines.push_back(s);
    }
};

int JournalStepState(const uint8_t* quest, uint32_t step) {
    if (!quest) return false;
    __try {
        auto* entries=*reinterpret_cast<const uint8_t* const*>(quest+0x28);
        const auto count=*reinterpret_cast<const uint64_t*>(quest+0x30);
        if (!entries || count>256 || step>=count) return false;
        auto* state=reinterpret_cast<const int32_t*>(entries+step*0x50+0x18);
        return state[1]?state[1]:state[0];
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}

struct JournalMatch {
    const QuestTarget *first,*end,*step,*hint;
    uint32_t title;
    bool hasQuest,finished;
};

JournalMatch MatchObjective(uint32_t id) {
    const auto* active=g_getActiveQuestForMarkerId?static_cast<const uint8_t*>(g_getActiveQuestForMarkerId(id)):nullptr;
    const auto* quest=active?active:g_getQuestByMarkerId?static_cast<const uint8_t*>(g_getQuestByMarkerId(id)):nullptr;
    const uint32_t title=quest?*reinterpret_cast<const uint32_t*>(quest+4):0;
    const auto* first=std::lower_bound(std::begin(kQuestTargets),std::end(kQuestTargets),id,
        [](const QuestTarget& t,uint32_t key){return t.marker<key;});
    const auto* end=first;
    while(end!=std::end(kQuestTargets) && end->marker==id) ++end;
    const QuestTarget *step=nullptr,*hint=nullptr;
    for(auto* t=first;t!=end;++t) {
        if (!t->title) {if(!hint) hint=t;continue;}
        if (title && title!=t->title) continue;
        // A quest and its lore collection can share the title, marker and
        // step index. Keep the actionable objective while the quest is live.
        if(active && step && !step->lore && t->lore && step->step==t->step) continue;
        if (!step || JournalStepState(quest,t->step)==1) step=t;
    }
    if(hint && !active) step=nullptr;
    if(g_knowledgeValid) step=NextQuestPart(step,[](uint32_t id){return g_knownKnowledge.count(id)!=0;});

    // An inactive marker can still resolve to the last journal entry.
    // The container's knowledge flag can lag behind that entry indefinitely.
    const bool finished=(!step && hint) ? LoreRumorFound(GetUiClient(),id)==1 :
        quest && (QuestFinished(quest) || QuestMissed(quest) ||
                  (step && JournalStepState(quest,step->step)==2));
    return {first,end,step,hint,title,quest!=nullptr,finished};
}

uint32_t ObjectiveId(const uint8_t* m) {
    auto id=IsSlotSaved(m)?*reinterpret_cast<const uint32_t*>(m+0x4c):0u;
    if(!id) id=m==g_blankedPin?g_blankedId:*reinterpret_cast<const uint32_t*>(m+8);
    return id;
}

// A soul is a one-time world unlock. A missing personal rescue flag alone
// cannot tell us that it is still there. Keep repeatable loot independent.
bool MissedSoul(size_t d) {
    if(!IsKnowledgeDeposit(d) || kOreDeposits[d].ore!=kSoulsFirst) return false;
    const auto key=kKnowledgeSpots[d-kKnowledgeFirstDeposit].knowledge;
    if(!key) return false;
    static const auto owners=[] {
        std::unordered_multimap<uint32_t,uint32_t> ids;
        for(const auto& t:kQuestTargets)
            if(t.title && !t.lore && t.knowledge) ids.emplace(t.knowledge,t.marker);
        return ids;
    }();
    const auto range=owners.equal_range(key);
    for(auto it=range.first;it!=range.second;++it)
        if(GetQuestFilterHashForMarkerId(it->second,false)==kMissedQuestTypeHash) return true;
    return false;
}

QuestDestination TargetSource(const QuestTarget& t) {
    auto dest=LootDestination(t);
    dest.done=t.knowledge && g_knowledgeValid && g_knownKnowledge.count(t.knowledge);
    const auto d=QuestSpot(t);
    if(d==kOreDepositCount) return dest;
    if(MissedSoul(d)) return {};
    const auto& p=kOreDeposits[d];
    if(!dest.mode && p.topY>0) {
        dest.x=p.x; dest.y=p.topY; dest.z=p.z;
        dest.mode=IsBossSpot(d)?2:1;
        if(const auto c=LootChest(d);c<kTotalChestCount) {
            const auto at=ChestAt(c);
            dest={at.x,at.y,at.z,4};
        }
    }
    dest.done=KnowledgeDone(d);
    return dest;
}

// Static journal rows identify individual steps, including shared markers.
struct HintTarget {
    const QuestTarget* key=nullptr;
    QuestDestination dest{};
    size_t spot=kOreDepositCount;
};
std::unordered_set<const QuestTarget*> g_readHints;
HintTarget g_exactHint;
uint64_t g_hintRevision=0;
bool g_exactHovered=false;
HintTarget g_menuHint;
bool g_menuMore=false;

void RevealHint(const HintTarget& h,bool more) {
    g_readHints.insert(h.key);
    ++g_hintRevision;
    if(more && h.dest.mode && !h.dest.done) {
        g_exactHint=h;
        g_revealedQuestSpot=h.spot;
    }
}

void ClearExactHint() {
    g_exactHint={};
    g_revealedQuestSpot=kOreDepositCount;
    g_exactHovered=false;
}
void CheckHintSession() {
    static std::string world,character;
    if(world!=g_lootSection || character!=g_bossCharacter) {
        world=g_lootSection;
        character=g_bossCharacter;
        g_readHints.clear();
        ClearExactHint();
        ++g_hintRevision;
    }
}

HintTarget HintFor(const JournalMatch& m) {
    HintTarget h;
    if(m.finished) return h;
    h.key=m.step ? m.step : m.hint;
    if(!h.key) return h;
    if(m.step) h.dest=TargetSource(*m.step);
    else {
        for(auto t=m.first;t!=m.end;++t) {
            if(t->title) continue;
            auto dest=TargetSource(*t);
            if(!dest.mode || dest.done) continue;
            h.key=t;
            h.dest=dest;
            break;
        }
        if(!h.dest.mode) if(auto* gear=EquipmentFor(h.key->marker))
            h.dest={gear->x,gear->y,gear->z,4};
    }
    if(h.dest.mode && !h.dest.done) h.spot=QuestSpot(*h.key);
    return h;
}

bool CurrentHint(const HintTarget& h) {
    return h.key && h.dest.mode && !h.dest.done && g_exactHint.key==h.key &&
        (h.spot==kOreDepositCount || h.spot==g_revealedQuestSpot);
}

// Run before drawing the map and while playing with it closed.
void RefreshHints() {
    CheckHintSession();
    if(g_readHints.empty() && !g_exactHint.key) return;
    static uint64_t next=0;
    const auto now=GetTickCount64();
    if(now<next)return;
    next=now+200;
    const QuestTarget* nextPart=nullptr;
    for(auto it=g_readHints.begin();it!=g_readHints.end();) {
        const auto* key=*it;
        const auto match=MatchObjective(key->marker);
        if(match.finished || (match.step && match.step!=key)) {
            // Keep an opted-in reveal on the next outstanding piece, never
            // on another objective that happens to reuse the same marker.
            if(!match.finished && match.step && !key->lore && !match.step->lore &&
               key==g_exactHint.key && key->title==match.step->title && key->step==match.step->step)
                nextPart=match.step;
            it=g_readHints.erase(it);
            ++g_hintRevision;
        } else ++it;
    }
    if(g_exactHint.key && !CurrentHint(HintFor(MatchObjective(g_exactHint.key->marker)))) {
        chest_glow::EndHintPulse(g_exactHint.spot);
        ClearExactHint();
        ++g_hintRevision;
        if(nextPart) RevealHint(HintFor(MatchObjective(nextPart->marker)),true);
    }
}

bool chest_glow::ResolveGlowPin(const uint8_t* m,FilterEntry* filters,size_t count,QuestPin& pin) {
    const auto id=ObjectiveId(m);
    if(!g_exactHint.key || id!=g_exactHint.key->marker) return false;
    const auto active=GetQuestFilterHashForMarkerId(id,true);
    const auto row=active ? active : ClassifyQuestOrRumorMarker(id,m[0x35]);
    if(row==kMissedQuestTypeHash || !IsFilterEnabled(filters,count,row)) return false;
    const auto h=HintFor(MatchObjective(id));
    if(!CurrentHint(h)) return false;
    pin={float(h.dest.x),float(h.dest.y),float(h.dest.z),h.spot<kOreDepositCount ? 0u : row,h.spot};
    return true;
}

// Objects outside the deposit registry (including buried chests) get
// their own marker without enabling every container of that type.
void DrawExactHint(void* widget,uint8_t* client,uint8_t* state,const float* rect,bool cursor,float mx,float my) {
    g_exactHovered=false;
    if(!g_exactHint.key || g_exactHint.spot!=kOreDepositCount || halls::MapActive()) return;
    float zoom,ox,oy,wh;
    if(!LevelMapView(state,zoom,ox,oy,wh)) return;
    const auto& d=g_exactHint.dest;
    const float x=ox+float(d.x)*zoom,y=oy+(wh-float(d.z))*zoom;
    if(x<rect[0] || y<rect[1]+114 || x>rect[0]+rect[2] || y>rect[1]+rect[3]) return;
    const auto* icon=d.mode==4 ? GetIconRefForType(client,kGoldChestTypeHash) : kOreIcons[static_cast<size_t>(Ore::Collectible)];
    DrawAssetRectAbs(widget,kCirclePrimitive,x-18,y-18,36,36,0xff3cc8ffu,1.f);
    DrawAssetRectAbs(widget,kCirclePrimitive,x-16,y-16,32,32,0xff0a0e10u,1.f);
    if(icon) DrawIconRectAbs(widget,icon,x-11,y-11,22,22,0xff3cc8ffu,1.f);
    if(!cursor || SpreadBlocksMapInput() || std::fabs(mx-x)>18 || std::fabs(my-y)>18) return;
    g_exactHovered=true;
    NoteModHoverIcon(x,y);
    NoteModHoverPosition(d.x,d.y,d.z);
    g_modHoverIcon.keepOff=d.mode==4;
    auto title=QuestLabel(g_exactHint.key->item);
    if(title.empty() && umm_lang::Current()==umm_lang::Lang::English) title=g_exactHint.key->source;
    if(title.empty()) title=QuestLabel(g_exactHint.key->title);
    if(title.empty()) title=QuestLabel(g_exactHint.key->objective);
    DrawMapHoverTitle(x+24,y,title.c_str(),false);
}

int ObjectiveTeleport(const uint8_t* m,double* xyz) {
    if(g_modOff || !(g_gameQuestHover || (m==g_questPinNamed && GetTickCount64()-g_questPinNamedTick<150)
                     || QuestPinHovered())) return 0;
    const auto id=ObjectiveId(m);
    if(!id || GetQuestFilterHashForMarkerId(id,false)==kMissedQuestTypeHash) return 0;
    const auto match=MatchObjective(id);
    if(match.finished) return 0;
    const auto dest=PickDestination(match.first,match.end,match.step,TargetSource);
    if(dest.mode) {
        xyz[0]=dest.x; xyz[1]=dest.y; xyz[2]=dest.z;
        return dest.mode;
    }
    if(!match.step) if(const auto* gear=EquipmentFor(id)) {
        xyz[0]=gear->x; xyz[1]=gear->y; xyz[2]=gear->z;
        return 4;
    }
    return 0;
}

ObjectiveCard ResolveObjective(uint8_t* client,uint32_t id,bool preview=false) {
    ObjectiveCard card;
    const auto match=MatchObjective(id);
    const auto [first,end,step,hint,title,hasQuest,finished]=match;
    if(finished) return {};
    // A hint belongs to the matching collectible entry, not always the first
    // one in its category. Use its own localized objective before the group.
    uint8_t *item=nullptr,*entry=nullptr;
    if(!step && FindLoreRumorEntry(client,id,&item,&entry) && entry>=item+0x58)
        card.heading=QuestLabel(*reinterpret_cast<uint32_t*>(entry-8));
    if(!step && !hint && !hasQuest && !entry) return card;
    if(card.heading.empty() && (step||hint)) card.heading=QuestLabel((step?step:hint)->objective);
    // The title stays the same when a shared pin advances to the next step.
    if(step) {
        auto name=QuestLabel(step->title);
        if(!name.empty()) {
            auto objective=std::move(card.heading);
            card.heading=std::move(name);
            card.add(objective);
        }
    }
    const std::string place=QuestLabel(id);
    if(card.heading.empty()) card.heading=QuestLabel(title);
    if(card.heading.empty()) card.heading=place;
    if(card.heading.empty()) return card;
    const bool english=umm_lang::Current()==umm_lang::Lang::English;
    if(hasQuest && !hint && GetQuestFilterHashForMarkerId(id,false)==kMissedQuestTypeHash) return {};
    if(!preview && !g_readHints.count(HintFor(match).key)) {
        if(step) card.add(place);
        return card;
    }
    bool exact=false;
    const auto next=CollectibleForPin(first,end,step,KnowledgeDone);
    if(!step) {
        for(auto* t=first;t!=end;++t) {
            const bool collectible=CollectibleSpot(*t)!=kOreDepositCount;
            if(t->title) continue;
            if(!t->y && !collectible) {
                const auto reward=QuestLabel(t->item);
                if(!reward.empty()) card.add(english ? "Unlocks "+reward : reward);
                continue;
            }
            auto name=QuestLabel(t->item);
            auto line=name;
            if(collectible && english) line+=(line.empty()?"":"  -  ")+std::string("Collectible");
            if(*t->source && english && !(collectible && !std::strcmp(t->source,"Pickup")))
                line+=(line.empty()?"":"  -  ")+std::string(t->source);
            if(english && collectible && end-first>1 && CollectibleSpot(*t)==next)
                line+=" (target)";
            card.add(line);
            exact=true;
        }
    }
    if(!step && hint && english) card.add(hint->tip);
    if(step) {
        const auto d=QuestSpot(*step);
        if(d<kOreDepositCount) {
            const auto row=kOreDeposits[d].ore;
            const auto name=QuestLabel(kKnowledgeSpots[d-kKnowledgeFirstDeposit].nameLoca);
            if(row==kSoulsFirst) {
                if(english && !name.empty()) card.add((KnowledgeDone(d) ? "Soul of " : "Collect the soul of ")+name);
                else card.add(name);
                exact=!name.empty();
            } else if(row==kLoreFirst) {
                if(english && step->lore) card.add(KnowledgeDone(d) ? "Lore note already read" : "Find and read the marked note.");
                else card.add(english && !name.empty() ? "Read "+name : name);
            } else if(row==kBossesFirst) {
                card.add(english && !name.empty() ? "Defeat "+name : name);
            } else {
                card.add(name);
                if(english && row==static_cast<size_t>(Ore::Collectible)) card.add("Collectible");
            }
        } else if(step->lore && english) card.add("Look for the note in the marked area.");
        if(step->item) {
            card.add(QuestLabel(step->item));
            if(english && *step->source) card.add(step->source);
        }
        if(english && step->tip) card.add(step->tip);
    }
    if(!exact) {
        auto* gear=EquipmentFor(id);
        if(gear && !step) {
            card.add(QuestLabel(gear->loca));
            if(english && gear->blockSource)card.add(gear->blockSource);
        } else {
            card.add(place);
            if(card.lines.empty() && english) card.add("Search the marked area");
        }
    }
    return card;
}

// Only the crosshair hover call. Menu headers also use the same builder.
using PinTextFn=void(*)(const uint8_t*,UiText*,UiText*,void*);
PinTextFn g_pinText=nullptr;
const uint8_t* g_cardReturn=nullptr;
const uint8_t* g_nativeQuest=nullptr;
uint64_t g_nativeQuestTick=0;
// Display only. The native hover can continue while a recorder owns
// the pointer. Never use this snapshot for clicks or teleport targeting.
struct NativeQuestAnchor {
    uint32_t id;
    int32_t x,z;
    float radius;
};
NativeQuestAnchor g_nativeAnchor{};
void PinTextHook(const uint8_t* m,UiText* title,UiText* sub,void* color) {
    g_pinText(m,title,sub,color);
    greeneye::Lease lease;
    if(!lease || _ReturnAddress()!=g_cardReturn || !g_worldMapModded || g_modOff || g_mapSubMenu ||
       !m || g_liveWorldMap || (!g_mapCursorIn && OtherPanelOverMap()) || !title || !sub) return;
    const auto id=ObjectiveId(m);
    const auto* it=std::lower_bound(std::begin(kQuestTargets),std::end(kQuestTargets),id,
        [](const QuestTarget& t,uint32_t key){return t.marker<key;});
    if(it==std::end(kQuestTargets) || it->marker!=id) return;
    if(*reinterpret_cast<const uint32_t*>(m+0x30)!=0xafce0c5fu && !m[0x34] && !sub->len) return;
    g_nativeAnchor={id,*reinterpret_cast<const int32_t*>(m+0x14),*reinterpret_cast<const int32_t*>(m+0x24),
                    std::max(*reinterpret_cast<const float*>(m+0x28),*reinterpret_cast<const float*>(m+0x2c))};
    g_nativeQuest=m;
    g_nativeQuestTick=GetTickCount64();
    *title=*sub=MakeUiText("");
}

bool DrawObjectiveCard(uint8_t* client,void* widget,const float* root,uint8_t* mapState) {
    const auto* m=g_hoveredGameMarker;
    const auto now=GetTickCount64();
    const bool menu=g_mapSubMenu==3 && g_drawExclusion.active && g_menuHint.key &&
                    g_readHints.count(g_menuHint.key);
    if(g_modOff || g_liveWorldMap || (g_mapSubMenu && !menu) || g_equipmentHovered ||
       SpreadBlocksMapInput() || StackListShowing()) return false;
    const bool nativeOnly=!g_mapCursorIn;
    if(menu) {
        m=*reinterpret_cast<const uint8_t**>(mapState+0x542e8);
        if(!m || ObjectiveId(m)!=g_menuHint.key->marker) return false;
    } else if(nativeOnly) {
        if(!g_nativeAnchor.id || now-g_nativeQuestTick>=80 || OtherPanelOverMap()) return false;
        m=nullptr;
    } else if(!m || now-g_hoveredGameMarkerTick>=150 ||
              (!g_gameQuestHover && !(m==g_questPinNamed && now-g_questPinNamedTick<150) &&
               !(m==g_questTitleFor && now-g_questTitleTick<150 && g_questTitle[0]))) return false;
    const auto id=!menu && nativeOnly ? g_nativeAnchor.id : ObjectiveId(m);
    if(!id) return false;
    static const uint8_t* lastMarker=nullptr;
    static uint32_t lastId=0;
    static int lastLang=-1;
    static uint64_t refreshed=0;
    static ObjectiveCard card;
    int lang=static_cast<int>(umm_lang::Current());
    static uint64_t revision=0;
    if(revision!=g_hintRevision || m!=lastMarker || id!=lastId || lang!=lastLang || now-refreshed>500) {
        card=ResolveObjective(client,id);
        revision=g_hintRevision;
        lastMarker=m;refreshed=now;lastId=id;lastLang=lang;
    }
    if(card.heading.empty()) return false;
    float zoom=0,ox,oy,wh;
    if(!LevelMapView(mapState,zoom,ox,oy,wh))return false;
    const float anchorX=nativeOnly ? ox+g_nativeAnchor.x*zoom : g_hoveredIcon[0];
    const float anchorY=nativeOnly ? oy+(wh-g_nativeAnchor.z)*zoom : g_hoveredIcon[1];
    const float r=nativeOnly ? g_nativeAnchor.radius : std::max(*reinterpret_cast<const float*>(m+0x28),*reinterpret_cast<const float*>(m+0x2c));
    const float circle=r>0.5f && r<5000.f && (nativeOnly || g_gameQuestHover)?r*zoom:0.f;
    float width=std::max(440.f,umm_lang::TextWidth(card.heading.c_str())*2.1f+42);
    for(const auto& line:card.lines)width=std::max(width,umm_lang::TextWidth(line.c_str())*1.6f+44);
    if(!(root[2]>100 && root[3]>100))return false;
    width=std::min({width,620.f,root[2]-40});
    std::vector<std::string> lines;
    for(auto line:card.lines) {
        while(umm_lang::TextWidth(line.c_str())*1.55f>width-40) {
            auto split=line.rfind(' ');
            while(split!=std::string::npos && split && umm_lang::TextWidth(line.substr(0,split).c_str())*1.55f>width-40)
                split=line.rfind(' ',split-1);
            if(!split || split==std::string::npos) break;
            lines.push_back(line.substr(0,split));
            line.erase(0,split+1);
        }
        lines.push_back(line);
    }
    float height=std::max(112.f,66.f+32.f*lines.size());
    float x=std::clamp(anchorX+std::max(24.f,circle)-4.f,root[0]+10.f,root[0]+root[2]-width-10.f);
    float y=std::clamp(anchorY-height*.5f,root[1]+4.f,std::max(root[1]+4.f,root[1]+root[3]-height-4.f));
    if(menu) {
        const float left=g_drawExclusion.x0-root[0],right=root[0]+root[2]-g_drawExclusion.x1;
        if(std::max(left,right)<width+20) return false;
        x=left>=right ? g_drawExclusion.x0-width-10 : g_drawExclusion.x1+10;
        y=root[1]+std::max(120.f,(root[3]-height)*.5f);
    }
    DrawFramedBoxAbs(widget,x,y,width,height,0xff15191au,1.f,0xff6c8c96u,0.85f,6.f);
    const auto draw=[&](const std::string& text,float top,float scale,uint32_t color) {
        const float fit=(width-40)/std::max(1.f,umm_lang::TextWidth(text.c_str())*1.4f);
        DrawLabelAbs(x+16,y+top,width-32,34,text.c_str(),color,1.f,TextAlignH::Left,TextAlignV::Center,nullptr,std::min(scale,fit));
    };
    draw(card.heading,lines.size()==1 ? 16.f : 10.f,1.5f,0xffa3deffu);
    float top=lines.size()==1 ? 58.f : 50.f;
    for(const auto& line:lines) {
        draw(line,top,1.12f,0xffedf3f6u);
        top+=32;
    }
    return true;
}

#ifdef UMM_DEV_BRIDGE
std::atomic<uint32_t> objectiveCheck{0};
void LogObjective(uint8_t* client,uint32_t id) {
    auto card=ResolveObjective(client,id);
    auto match=MatchObjective(id);
    auto d=match.step ? QuestSpot(*match.step) : CollectibleForPin(match.first,match.end,nullptr,KnowledgeDone);
    if(d<kOreDepositCount) g_log("Quest target %zu, done %d, row %d, selected %d",d,int(KnowledgeDone(d)),int(g_oreEnabled[kOreDeposits[d].ore]),int(d==g_revealedQuestSpot));
    g_log("Quest visibility %08x: missed=%d hiddenSoul=%d card=%d",id,
          int(GetQuestFilterHashForMarkerId(id,false)==kMissedQuestTypeHash),int(MissedSoul(d)),int(!card.heading.empty()));
    chest_glow::QuestPin pins[16];
    float px=0,pz=0;
    if(GetHudPlayerWorldPos(client,px,pz)) {
        const auto n=chest_glow::CollectQuestPins(client,px,pz,pins,16);
        g_log("Quest GG scan: %zu targets",n);
        for(size_t i=0;i<n;++i) if(d<kOreDepositCount && pins[i].deposit==d)
            g_log("Quest GG check: matching deposit %zu within range",d);
    }
    for(size_t a=0;a<4;++a) {
        auto arr=*reinterpret_cast<uint8_t**>(client+M.markerArrays[a]);
        auto n=*reinterpret_cast<uint64_t*>(client+M.markerArrays[a]+8);
        if(!arr || n>10000) continue;
        for(size_t i=0;i<n;++i) {
            auto m=arr+i*0xa0;
            if(ObjectiveId(m)!=id) continue;
            g_log("Quest menu check %08x orig %08x shown %08x map row %08x",id,GetMarkerOrigTypeHash(m),*reinterpret_cast<uint32_t*>(m+0x30),ClassifyQuestOrRumorMarker(id,m[0x35]));
        }
    }
    const auto h=HintFor(match);
    g_log("Quest hint check %08x finished=%d offered=%d exact=%d",id,int(match.finished),int(h.key!=nullptr),int(g_exactHint.key && g_exactHint.key->marker==id));
    if(h.key && !card.heading.empty() && h.dest.mode && !h.dest.done) {
        const auto old=g_exactHint;
        const auto spot=g_revealedQuestSpot;
        const bool read=g_readHints.count(h.key)!=0;
        RevealHint(h,false);
        const auto clue=ResolveObjective(client,id);
        const bool first=CurrentHint(h);
        RevealHint(h,true);
        const auto count=chest_glow::CollectQuestPins(client,float(h.dest.x),float(h.dest.z),pins,16);
        bool glow=false;
        for(size_t i=0;i<count;++i)
            if(pins[i].x==float(h.dest.x) && pins[i].y==float(h.dest.y) && pins[i].z==float(h.dest.z)) glow=true;
        g_log("Hint stages: lines %zu -> %zu, exact %d -> %d, GG %d",card.lines.size(),clue.lines.size(),int(first),int(CurrentHint(h)),int(glow));
        g_exactHint=old;
        g_revealedQuestSpot=spot;
        if(!read) g_readHints.erase(h.key);
        ++g_hintRevision;
    }
    g_log("Quest check: %s",card.heading.c_str());
    for(auto& line:card.lines) g_log("Quest check: %s",line.c_str());
}
void CheckObjectiveOnUiThread(uint8_t* client) {
    if(!client || !objectiveCheck.load()) return;
    __try {LogObjective(client,objectiveCheck.exchange(0));}
    __except(EXCEPTION_EXECUTE_HANDLER) {g_log("Quest check unavailable");}
}
#endif
