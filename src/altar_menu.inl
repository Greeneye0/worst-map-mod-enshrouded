#include "altar_menu.h"
namespace altar_menu {
Confirmation confirm;
void ResetConfirmation() {confirm.Reset();}
Target shown;
uint8_t *button=nullptr,*list=nullptr;
const uint8_t* selected=nullptr;
bool confirming=false, closeMenu=false;
const char* label=nullptr;

// Rename Altar (IsaacOscar, Nexus 2026-12-25): the game's own rename window, the one an altar opens when you stand at
// it (bb4be0 in the 12-15 build: (unused, entity, current name), true while open; it sends the new name itself). It runs
// where the map runs the name editor of a custom pin: map state +0xf8 = 4, whose one call is redirected here.
using RenameDialogFn=bool (*)(void*,uint32_t,const UiText*);
using PinEditorFn=bool (*)(void*,uint8_t*);
RenameDialogFn renameDialog=nullptr;
PinEditorFn pinEditor=nullptr;
uint8_t* renameButton=nullptr;
const char* renameLabel=nullptr;
uint32_t renameId=0;                        // the altar being renamed
enum {RenameIdle,RenameAsked,RenameOpen} renameStep=RenameIdle;
char renameFrom[256]{};                     // its name when asked, empty when it has none
bool AltarMarker(const uint8_t* m) {
    const auto type=GetMarkerOrigTypeHash(m);
    return type==0xa447cba3u || type==0x6a56c5b3u;
}
void AskRename(const uint8_t* m) {
    renameFrom[0]=0;
    const auto& name=*reinterpret_cast<const UiText*>(m+0x50); // the name players gave it
    if(name.utf8 && name.len && name.len<sizeof(renameFrom)) {
        std::memcpy(renameFrom,name.utf8,name.len);
        renameFrom[name.len]=0;
    }
    renameId=shown.id;
    renameStep=RenameAsked;
    if(g_log)g_log("Map: renaming altar %x",renameId);
}
// Before the game's map input: the menu is still up from the last frame, its place goes to the rename window
void StepRename(uint8_t* mapState) {
    if(renameStep==RenameIdle)return;
    __try {
        const auto m=*reinterpret_cast<uint8_t**>(mapState+0x542e8);
        if(renameStep==RenameAsked && mapState[0xf8]==3 && m && *reinterpret_cast<uint32_t*>(m+4)==renameId) {
            mapState[0xf8]=4;
            renameStep=RenameOpen;
        } else if(renameStep==RenameAsked || mapState[0xf8]!=4) renameStep=RenameIdle;
    } __except(EXCEPTION_EXECUTE_HANDLER) {renameStep=RenameIdle;}
}
bool RunRename() {
    const auto client=GetUiClient();
    if(!client)return false;
    const auto name=MakeUiText(renameFrom);
    // The window takes the length limit of whatever was last used (a sign allows more): the usual 64 for an altar
    auto& hasLimit=client[M.altarNameLimit];
    const auto had=hasLimit;
    hasLimit=0;
    __try {return renameDialog(nullptr,renameId,&name);}
    __finally {hasLimit=had;}
}
bool SafeRunRename() {
    __try {return RunRename();}
    __except(EXCEPTION_EXECUTE_HANDLER) {
        if(g_log)g_log("Map: the rename window faulted; Rename Altar is off");
        renameDialog=nullptr;
        return false;
    }
}
bool PinEditorHook(void* anchor,uint8_t* pin) {
    {
        greeneye::Lease lease;
        if(lease && !g_modOff && renameStep==RenameOpen) return renameDialog && SafeRunRename();
        // An altar is no custom pin: never into that editor (the mod switched off or reloaded with the window open)
        if(pin && AltarMarker(pin)) return false;
    }
    return pinEditor(anchor,pin);
}
void InstallRename() {
    const auto host=greeneye::Host();
    if(!M.altarRename || !M.pinEditorCall || !M.altarNameLimit || !host || !host->redirectCall) {
        if(g_log)g_log("Map: Rename Altar is off: %s",M.altarRename && M.pinEditorCall && M.altarNameLimit ? "no loader" : "game code not found");
        return;
    }
    pinEditor=reinterpret_cast<PinEditorFn>(host->redirectCall(M.pinEditorCall,reinterpret_cast<void*>(&PinEditorHook)));
    if(pinEditor)renameDialog=reinterpret_cast<RenameDialogFn>(M.altarRename);
}

// Group headers can lag behind a compacted altar list. Learn the base
// component type from the replicated GUIDs, then read the selected entity.
bool ReadState(uint8_t* reg,Target& t,const uint8_t* altar,const uint8_t* groups,size_t n) {
    if(!reg) return false;
    auto map=reg+0x148;
    auto cap=*reinterpret_cast<uint64_t*>(map+0x10);
    auto used=*reinterpret_cast<uint64_t**>(map+8);
    auto ids=*reinterpret_cast<uint32_t**>(map+0x28);
    auto records=*reinterpret_cast<uint8_t***>(reg+0x188);
    if(!ids || !records || !used || cap>(1u<<22))return false;
    auto record=[&](uint32_t id)->uint8_t* {
        for(size_t i=0;i<cap;++i)
            if((used[i>>6]>>(i&63)&1) && ids[i]==id)return records[i];
        return nullptr;
    };
    auto rec=record(t.id);
    if(!rec)return false;
    auto baseType=[&](uint8_t* entity)->int {
        if(!entity)return -1;
        for(uint16_t k=0;k<kEcsTypeBits;++k) {
            uint16_t size=0;
            auto p=EcsComponent(entity,k,&size);
            if(!p || size!=56 || p[24]>1 || p[25]>1)continue;
            for(size_t j=0;j<n;++j)
                if(!std::memcmp(p+8,groups+j*0xbc8,16))return k;
        }
        return -1;
    };
    int type=baseType(rec);
    for(size_t j=0;type<0 && j<n;++j) {
        auto group=groups+j*0xbc8;
        auto first=*reinterpret_cast<uint8_t* const*>(group+0x28);
        if(first && *reinterpret_cast<const uint64_t*>(group+0x30))
            type=baseType(record(*reinterpret_cast<uint32_t*>(first)));
    }
    if(type<0)return false;
    uint16_t size=0;
    auto p=EcsComponent(rec,static_cast<uint16_t>(type),&size);
    if(!p || size!=56 || p[24]>1 || p[25]>1)return false;
    if(std::memcmp(p+8,t.base,16)) {
        // Require independent transform agreement before accepting a
        // reordered group. Never infer an action from proximity alone.
        if(!DetectWaterTypesInner(reg))return false;
        float pos[3]{};
        if(!EcsPosition(rec,g_waterTypes.position,pos))return false;
        for(int axis=0;axis<3;++axis) {
            const double delta=pos[axis]-*reinterpret_cast<const int64_t*>(altar+40+axis*8)/4294967296.;
            if(!std::isfinite(delta) || std::fabs(delta)>2.)return false;
        }
    }
    std::memcpy(t.base,p+8,16);
    if(!(t.base[0]|t.base[1]))return false;
    t.abandoned=p[24]!=0;
    if(t.abandoned) {
        t.deadline=*reinterpret_cast<const int64_t*>(p);
        for(int slot=0;slot<kMaxWaterRegistries;++slot)
            if(g_waterRegistries[slot].load()==reg) t.registry=slot;
    }
    return true;
}

Target Resolve(uint8_t* client,const uint8_t* m) {
    if(!client || !m || !M.altarPermissions || !M.altarGroups || !M.cmdAbandon || !M.cmdReclaim ||
       !g_sendCommand || !Allowed(client[M.altarPermissions]))return {};
    const auto type=GetMarkerOrigTypeHash(m);
    if(type!=0xa447cba3u && type!=0x6a56c5b3u)return {};
    Target t;
    t.id=*reinterpret_cast<const uint32_t*>(m+4);
    if(!t.id)return {};
    auto groups=*reinterpret_cast<uint8_t**>(client+M.altarGroups);
    auto n=*reinterpret_cast<uint64_t*>(client+M.altarGroups+8);
    if(!groups || n>64)return {};
    for(size_t i=0;i<n;++i) {
        auto group=groups+i*0xbc8;
        auto entries=*reinterpret_cast<uint8_t**>(group+0x28);
        auto count=*reinterpret_cast<uint64_t*>(group+0x30);
        if(!entries || count>32)continue;
        for(size_t j=0;j<count;++j) {
            auto a=entries+j*0x48;
            if(*reinterpret_cast<uint32_t*>(a)!=t.id)continue;
            for(int axis=0;axis<3;++axis) {
                double delta=double(*reinterpret_cast<const int64_t*>(m+16+axis*8))-
                             double(*reinterpret_cast<int64_t*>(a+40+axis*8));
                if(std::fabs(delta)>2.*4294967296.)return {};
            }
            t.level=*reinterpret_cast<const uint32_t*>(a+0x20);
            std::memcpy(t.base,group,16);
            if(!(t.base[0]|t.base[1]))return {};
            if(ReadState(static_cast<uint8_t*>(g_waterRegistry.load()),t,a,groups,n))return t;
            for(auto& slot:g_waterRegistries)
                if(ReadState(static_cast<uint8_t*>(slot.load()),t,a,groups,n))return t;
            return {};
        }
    }
    return {};
}
Target SafeResolve(uint8_t* client,const uint8_t* m) {
    __try {return Resolve(client,m);}
    __except(EXCEPTION_EXECUTE_HANDLER) {return {};}
}
// Scan only on an abandonment click. Stop at the threshold, counting
// each placed entity once regardless of how many components name its item.
int ChestCount(uint8_t* client,const uint8_t* m) {
    BuildZoneBox zones[64];
    const auto n=CollectActiveBuildZones(client,zones,64);
    auto inside=[](const BuildZoneBox& b,const float* p) {
        return p[0]>=b.minX && p[0]<b.maxX && p[1]>=b.minY && p[1]<b.maxY &&
               p[2]>=b.minZ && p[2]<b.maxZ;
    };
    float altar[3];
    for(int i=0;i<3;++i)altar[i]=float(*reinterpret_cast<const int64_t*>(m+16+i*8)/4294967296.);
    const BuildZoneBox* zone=nullptr;
    float best=1e30f;
    for(size_t i=0;i<n;++i) {
        const auto& b=zones[i];
        if(!inside(b,altar))continue;
        const float dist=std::hypot(b.minX+b.maxX-2*altar[0],b.minY+b.maxY-2*altar[1],b.minZ+b.maxZ-2*altar[2]);
        if(dist<best){zone=&b;best=dist;}
    }
    auto reg=static_cast<uint8_t*>(g_waterRegistry.load());
    if(!reg)reg=static_cast<uint8_t*>(g_waterTypes.registry);
    if(!zone || !reg || g_waterTypes.registry!=reg || !g_waterTypes.position)return -1;
    int count=0;
    ForEachEcsEntity(reg,[&](uint8_t* rec) {
        float pos[3];
        if(count>=4 || !EcsPosition(rec,g_waterTypes.position,pos) || !inside(*zone,pos))return;
        for(uint16_t k=0;k<kEcsTypeBits;++k) {
            uint16_t size=0;
            const auto p=EcsComponent(rec,k,&size);
            if(p && size>=4 && StorageChest(*reinterpret_cast<const uint32_t*>(p))) {
                ++count;
                break;
            }
        }
    });
    return count;
}
int SafeChestCount(uint8_t* client,const uint8_t* m) {
    __try {return ChestCount(client,m);}
    __except(EXCEPTION_EXECUTE_HANDLER) {return -1;}
}

void DrawWarning(void* widget,const float* root,const uint8_t* marker) {
    if(!confirm.warning || !selected || marker!=selected || !g_drawExclusion.active ||
       !confirm.Show(shown,GetTickCount64()))return;
    const float left=g_drawExclusion.x0-root[0],right=root[0]+root[2]-g_drawExclusion.x1;
    const float width=std::min(540.f,std::max(left,right)-28.f);
    if(width<200.f)return;
    const float x=left>=right ? g_drawExclusion.x0-width-12 : g_drawExclusion.x1+12;
    const float y=root[1]+root[3]*.5f-102;
    DrawFramedBoxAbs(widget,x,y,width,204,0xff15191au,1.f,0xff5da9edu,1.f,6.f);
    auto line=[&](const char* text,float top,float scale,uint32_t colour) {
        const float fit=(width-38)/std::max(1.f,umm_lang::TextWidth(text)*1.45f);
        DrawLabelAbs(x+18,y+top,width-36,32,text,colour,1.f,TextAlignH::Left,TextAlignV::Center,nullptr,std::min(scale,fit));
    };
    line("This altar may be significant",12,1.35f,0xff83c7ffu);
    line(shown.level>1 ? "This altar has been upgraded." :
         confirm.unknown?"Storage chest count unavailable.":"This base has at least four storage chests.",50,1.05f,0xffedf3f6u);
    line("You can reactivate it during the countdown.",88,1.05f,0xffedf3f6u);
    line("After that, the only way to protect your items",120,1.05f,0xffedf3f6u);
    line("is to place another altar before they decay.",152,1.05f,0xffedf3f6u);
}

char timedLabel[48]{};
const char* ReactivateLabel() {
    if(shown.registry<0)return "Reactivate Altar";
    const int seconds=SecondsLeft(shown.deadline,g_registryTimeNs[shown.registry].load());
    if(seconds<0)return "Reactivate Altar";
    std::snprintf(timedLabel,sizeof(timedLabel),"Reactivate Altar (%d:%02d)",seconds/60,seconds%60);
    return timedLabel;
}
void UpdateTimer(uint8_t* entry) {
    if(!button || entry!=button || !shown.abandoned || *reinterpret_cast<const char**>(entry+0x20)!=label)return;
    label=ReactivateLabel();
    *reinterpret_cast<UiText*>(entry+0x20)=MakeUiText(label);
}
// One entry of ours at the end of the menu (null: no room)
uint8_t* AddEntry(uint8_t* entries,const char* text) {
    const auto n=entries[g_menuEntryCount];
    if(n>=16)return nullptr;
    alignas(16) uint8_t item[0x80]{};
    g_menuMakeEntry(item,g_menuNoAction,1);
    *reinterpret_cast<UiText*>(item+0x20)=MakeUiText(text);
    item[M.menuLabelSet]=1;
    g_menuAddEntry(entries,item);
    return entries[g_menuEntryCount]==n+1 ? entries+n*g_menuEntrySize : nullptr;
}
void Add(uint8_t* entries,const uint8_t* m) {
    button=list=renameButton=nullptr;
    selected=nullptr;
    closeMenu=false;
    if(!g_menuMakeEntry || !g_menuAddEntry || !entries || entries[g_menuEntryCount]>=16)return;
    shown=SafeResolve(GetUiClient(),m);
    const auto now=GetTickCount64();
    confirming=confirm.Show(shown,now);
    if(!shown.id || now<confirm.busyUntil)return;
    selected=m;
    list=entries;
    if(renameDialog && !shown.abandoned) {
        renameLabel=umm_lang::T(umm_lang::Str::RenameAltar);
        renameButton=AddEntry(entries,renameLabel);
    }
    label=shown.abandoned?ReactivateLabel():!confirming?"Abandon Altar":
        confirm.warning && !confirm.acknowledged?"I Understand":"Confirm Abandon";
    button=AddEntry(entries,label);
}
bool Pick(uint8_t* entry) {
    if(renameButton && entry==renameButton && *reinterpret_cast<const char**>(entry+0x20)==renameLabel) {
        if(g_worldMapModded && !g_modOff && selected)AskRename(selected);
        return true;
    }
    if(!button || entry!=button || *reinterpret_cast<const char**>(entry+0x20)!=label)return false;
    auto client=GetUiClient();
    auto current=SafeResolve(client,selected);
    if(!g_worldMapModded || g_modOff)return true;
    int chests=0;
    if(current.id && current==shown && !current.abandoned && current.level<=1) {
        chests=SafeChestCount(client,selected);

    }
    if(!confirm.Pick(shown,current,confirming,GetTickCount64(),chests))return true;
    auto game=GameClientOf(client);
    if(!game)return true;
    alignas(8) uint8_t request[0x410]{};
    request[0]=current.abandoned?M.cmdReclaim:M.cmdAbandon;
    std::memcpy(request+4,&current.id,sizeof(current.id));
    g_sendCommand(game,request);
    closeMenu=true;
    if(g_log)g_log("Map: requested altar %s for %x",current.abandoned?"reactivation":"abandonment",current.id);
    return true;
}
}
