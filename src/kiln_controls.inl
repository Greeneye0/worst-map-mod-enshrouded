// Optional companion. No imports from Kiln, no callbacks into unloadable code.
// The UI thread consumes bounded integer values, never addresses or input events.
namespace kiln_controls {
constexpr inp::Binding MapKeys::* actions[] = {
    &MapKeys::modOff, &MapKeys::openSettings, &MapKeys::panelToggle, &MapKeys::glow,
    &MapKeys::findOpen, &MapKeys::toggleMinimap, &MapKeys::miniZoomIn, &MapKeys::miniZoomOut,
    &MapKeys::mapZoomIn, &MapKeys::mapZoomOut, &MapKeys::undo, &MapKeys::redo,
    &MapKeys::floorUp, &MapKeys::floorDown, &MapKeys::dungeonToggle, &MapKeys::hallRecenter,
    &MapKeys::preset1, &MapKeys::preset2, &MapKeys::preset3, &MapKeys::preset4, &MapKeys::preset5,
    &MapKeys::savePreset1, &MapKeys::savePreset2, &MapKeys::savePreset3, &MapKeys::savePreset4, &MapKeys::savePreset5,
    &MapKeys::findFilters, &MapKeys::findExact, &MapKeys::findNext, &MapKeys::findPrevious,
    &MapKeys::findClose, &MapKeys::findConfirm, &MapKeys::findUp, &MapKeys::findDown,
    &MapKeys::findPageUp, &MapKeys::findPageDown, &MapKeys::minimapMouse, &MapKeys::chestClick,
    &MapKeys::hideRowClick, &MapKeys::regionClick, &MapKeys::copyPosition, &MapKeys::savePresetClick, &MapKeys::aimPing
};
constexpr size_t N = std::size(actions);
// Reserve the last default-key word for the active area. Zero means legacy.
static_assert(N < 64);
enum Area : LONG { NoneActive=1, Play, Map, Find, Filters, Presets };
Area ActiveArea(bool map, bool play, bool editing, bool find, bool panel, bool preset) {
    if (g_modOff) return NoneActive;
    if (map && find) return Find;
    if (editing) return NoneActive;
    if (!map) return play ? Play : NoneActive;
    return !panel ? Map : preset ? Presets : Filters;
}
// Extended bridge follows the legacy text snapshot. Each slot uses zero
// for inheritance and value+1 for an override (including explicit None).
constexpr size_t words = 256 + N*32;
constexpr size_t slots = 6;
static_assert(inp::Binding::kMaxKeys==4 && inp::Binding::kMaxPads==2 && N<60);
// Settings added later sit past the key slots: signature, 32 values, 32
// requests (value+1, zero when idle). Older companions map less than this.
constexpr size_t extraStart = words + 2*N*slots;
constexpr size_t extraWords = 65;
struct Changes { int values[slots]{}; };
Changes changes[N]{};

int Encode(const inp::Binding& b, int i=0) {
    if (i>=4) {
        if (i-4>=b.padCount) return 0;
        auto p=b.pads[i-4];
        return p.buttons | (p.lt ? 65536 : 0) | (p.rt ? 131072 : 0);
    }
    if (i>=b.keyCount) return 0;
    auto k=b.keys[i];
    return k.vk | (k.ctrl ? 256 : 0) | (k.shift ? 512 : 0) | (k.alt ? 1024 : 0);
}
void Bind(inp::Binding& b, const Changes& edits) {
    inp::Binding result{};
    for (int i=0; i<int(slots); ++i) {
        int v=edits.values[i];
        int k=v>0 && v<=(i<4 ? 2048 : 262144) ? v-1 : Encode(b,i);
        if (!k) continue;
        if (i<4) result.keys[result.keyCount++]={uint8_t(k),bool(k&512),bool(k&256),bool(k&1024)};
        else result.pads[result.padCount++]={uint16_t(k),bool(k&65536),bool(k&131072)};
    }
    b=result;
}

void Settings(LONG* data) {
    bool* flags[] = {&g_minimapVisible, &g_minimapInfoBar, &g_minimapShowTerrain, &g_minimapThinBorder,
        &g_minimapShowPosition, &g_minimapArrowCamera, &g_minimapClockWeatherMode, &g_levelAreas,
        &g_dottedBorders, &g_levelNumbers, &g_regionNames, &g_hoverPanels, &g_spreadPins,
        &g_chestsOffWorldMap, &g_chestsOffDungeonMap};
    // Slot 0 is reserved for absence of a request. Acknowledge after writing the result.
    auto sync = [&](int i, int current, int max, auto apply) {
        const LONG request = InterlockedCompareExchange(data+32+i,0,0);
        if (request > 0 && request <= max+1 && request-1 != current) current = apply(request-1);
        InterlockedExchange(data+i, current);
        if (request) InterlockedCompareExchange(data+32+i,0,request);
    };
    sync(1,!g_modOff,1,[](int v){ SetModOff(!v); return !g_modOff; });
    bool save = false;
    for (int i=0; i<int(std::size(flags)); ++i) {
        sync(i+2,*flags[i],1,[&](int v){
            if (!i && g_vanillaWorldMap && !v) return true;
            save = true;
            return *flags[i] = v != 0;
        });
    }
    sync(17,g_dungeonMaps,1,[](int v){ SetDungeonMaps(v!=0); return g_dungeonMaps; });
    sync(18,g_levelTintPct/10,8,[&](int v){ save=true; g_levelTintPct=v*10; return v; });
    sync(19,g_minimapOpacityPct/10,10,[&](int v){ save=true; g_minimapOpacityPct=std::max(2,v)*10; return g_minimapOpacityPct/10; });
    // Spare request slots 60 and 62. Status is one-based so zero
    // identifies older native builds with no colour control.
    const LONG colorRequest=InterlockedCompareExchange(data+62,0,0);
    if (colorRequest>=1 && colorRequest<=17 && minimap_players::playerColor!=colorRequest-1) {
        minimap_players::playerColor=colorRequest-1;
        save=true;
    }
    InterlockedExchange(data+60,minimap_players::playerColor+1);
    if (colorRequest) InterlockedCompareExchange(data+62,0,colorRequest);
    sync(29,g_worldScaleBar,1,[&](int v){ save=true; return g_worldScaleBar=v!=0; });
    sync(31,g_miniScaleBar,1,[&](int v){ save=true; return g_miniScaleBar=v!=0; });
    InterlockedExchange(data+32,1); // Scale bars supported
    sync(24,g_minimapDistances,1,[&](int v){ save=true; return g_minimapDistances=v!=0; });
    sync(25,g_distanceSizePct/10,15,[&](int v){ save=true; g_distanceSizePct=std::max(5,v)*10; return g_distanceSizePct/10; });
    sync(26,g_distanceTextPct/10,10,[&](int v){ save=true; g_distanceTextPct=v*10; return v; });
    sync(27,g_distanceBackgroundPct/10,10,[&](int v){ save=true; g_distanceBackgroundPct=v*10; return v; });
    InterlockedExchange(data+28,1); // Distance controls supported
    sync(20,g_minimapRotMode,2,[&](int v){ save=true; g_minimapHeadingUp=v!=0; return g_minimapRotMode=v; });
    // Slot 21: 0 older bridge, 1 missing, 2 standalone, 3 Kiln, 4 pack unavailable.
    const bool hd = hdworld::Load();
    const int source = hdworld::g_hasKilnHD ? (hd ? 3 : 4) : (hd ? 2 : 1);
    if (hd) {
        sync(22,hdworld::g_on.load() != 0,1,[&](int v){
            hdworld::g_on = v;
            save = true;
            return v;
        });
        sync(23,hdworld::MapShroudShown()/5,20,[&](int v){
            if (hdworld::SetMapShroud(v*5)) save = true;
            return hdworld::MapShroudShown()/5;
        });
    } else {
        InterlockedExchange(data+54,0);
        InterlockedExchange(data+55,0);
    }
    InterlockedExchange(data+21,source);
    // Bindings use words 128..170 and 192..234. Reserve their tails for tracking.
    static_assert(N<=43 && tracking::Count<=20);
    for (int i=0;i<tracking::Count;++i) {
        const LONG request=InterlockedCompareExchange(data+236+i,0,0);
        if (request>0 && tracking::Bound(i,request-1)==request-1 && tracking::value[i]!=request-1) {
            tracking::value[i]=request-1;
            g_chestLootDirty=save=true;
        }
        InterlockedExchange(data+172+i,tracking::value[i]);
        if (request) InterlockedCompareExchange(data+236+i,0,request);
    }
    InterlockedExchange(data+171,140);
    if (save) SaveMinimapConfig();
}

// Same setters as the map's own Settings menu. Append only: the order is the
// companion's Fields order from ExtraField on.
void ExtraSettings(LONG* data) {
    bool save = false;
    int slot = 0;
    auto sync = [&](int current, int high, auto apply) {
        ++slot;
        const LONG request = InterlockedCompareExchange(data+32+slot,0,0);
        if (request > 0 && request <= high+1 && request-1 != current) current = apply(request-1);
        InterlockedExchange(data+slot,current);
        if (request) InterlockedCompareExchange(data+32+slot,0,request);
    };
    auto flag = [&](bool& value) {
        sync(value,1,[&](int v){ save = true; return int(value = v != 0); });
    };
    sync(int(g_fogRevealMode),2,[&](int v){ ApplyFogRevealMode(FogRevealMode(v)); save = true; return v; });
    sync(g_fogRevealPct/50,10,[&](int v){ save = true; g_fogRevealPct = std::max(1,v)*50; return g_fogRevealPct/50; });
    sync(int(g_pinRevealMode),kPinRevealModes-1,[&](int v){ g_pinRevealMode = PinRevealMode(v); g_chestLootDirty = save = true; return v; });
    sync(g_customMarkerScaleIdx,kMarkerScaleCount-1,[&](int v){ g_customMarkerScaleIdx = v; ApplyCustomMarkerScale(); save = true; return v; });
    sync(g_clockFormat+1,2,[&](int v){ g_clockFormat = v-1; umm_lang::SetClockFormat(g_clockFormat); save = true; return v; });
    flag(shared_pins::g_enabled);
    flag(g_mapDesk);
    // Saves by itself, and can refuse while the game's marker code is busy.
    sync(g_vanillaWorldMap,1,[](int v){ SetVanillaWorldMap(v != 0); return int(g_vanillaWorldMap); });
    flag(g_vanillaMinimap);
    flag(g_nearCreatures);
    flag(g_nearCreaturesHideMap);
    flag(g_regionFilterEnabled);
    flag(g_findExactMatch);
    // Settings from here on are newer than signature 141: word 32 says how many this build publishes, so a companion
    // does not read a missing one as "off".
    sync(hdworld::g_islandBorders.load() != 0,1,[&](int v){ hdworld::g_islandBorders = v; save = true; return v; });
    sync(hdworld::g_dayNight.load() != 0,1,[&](int v){ hdworld::g_dayNight = v; save = true; return v; });
    sync(g_playerNamePct/10,15,[&](int v){ save = true; g_playerNamePct = v*10; return v; });
    flag(g_mapTips);
    flag(g_glowSwitches);
    flag(shroud_progress::g_show);
    sync(g_hoverNamePct/10,15,[&](int v){ save = true; g_hoverNamePct = std::max(5,v)*10; return g_hoverNamePct/10; });
    InterlockedExchange(data+32,slot);
    static_assert(extraWords==65);
    InterlockedExchange(data,141);
    if (save) SaveMinimapConfig();
}

void Poll(LONG area = NoneActive) {
    static ULONGLONG next = 0;
    static bool connected = false;
    const auto now = GetTickCount64();
    if (now < next || !g_minimapConfigLoaded) return;
    next = now + (connected ? 150 : 1000);
    if (!connected && !GetModuleHandleW(L"kiln-core.dll")) return;
    wchar_t name[80];
    swprintf_s(name,L"Local\\WorstMap.Controls.1.%lu",GetCurrentProcessId());
    HANDLE file = OpenFileMappingW(FILE_MAP_WRITE,FALSE,name);
    // Optional text snapshot for shortcuts outside Kiln's single default slot.
    constexpr size_t stride = 128;
    auto data = file ? static_cast<LONG*>(MapViewOfFile(file,FILE_MAP_WRITE,0,0,(extraStart+extraWords)*4)) : nullptr;
    const bool extras = data != nullptr;
    if (!data && file) data = static_cast<LONG*>(MapViewOfFile(file,FILE_MAP_WRITE,0,0,extraStart*4));
    const bool extended = data && InterlockedCompareExchange(data+126,0,0)==1;
    if (extended && !data[125]) {
        for (size_t i=0;i<N;++i)
            for (int j=0;j<int(slots);++j)
                data[words+i*slots+j]=Encode(g_fileKeys.*actions[i],j);
        InterlockedExchange(data+125,1);
    }
    if (!data && file) data=static_cast<LONG*>(MapViewOfFile(file,FILE_MAP_WRITE,0,0,1024+N*stride));
    if (data && !InterlockedCompareExchange(data+30,0,0)) {
        for (size_t i=0; i<N; ++i) {
            auto text = inp::BindingToText(g_fileKeys.*actions[i]);
            strncpy_s(reinterpret_cast<char*>(data)+1024+i*stride,stride,text.c_str(),_TRUNCATE);
        }
        InterlockedExchange(data+30,1);
    }
    if (!data && file) data = static_cast<LONG*>(MapViewOfFile(file,FILE_MAP_WRITE,0,0,1024));
    bool changed = false;
    if (data) {
        Changes pending[N]{};
        LONG seq=InterlockedCompareExchange(data+124,0,0);
        for (size_t i=0; i<N; ++i) {
            InterlockedExchange(data+64+i,Encode(g_fileKeys.*actions[i]));
            auto& row=pending[i].values;
            if (extended && seq) {
                for (size_t j=0;j<slots;++j)
                    row[j]=InterlockedCompareExchange(data+words+(N+i)*slots+j,0,0);
            } else {
                row[0]=InterlockedCompareExchange(data+128+i,0,0);
                int p=InterlockedCompareExchange(data+192+i,0,0);
                row[4]=p>0 && p<262144 ? p+1 : p==-1 ? 1 : 0;
            }
        }
        if (!(seq&1) && seq==InterlockedCompareExchange(data+124,0,0)) {
            changed=memcmp(changes,pending,sizeof changes)!=0;
            if (changed) memcpy(changes,pending,sizeof changes);
        }
        Settings(data);
        if (extras) ExtraSettings(data+extraStart);
        InterlockedExchange(data+127,area);
        InterlockedExchange(data,LONG(N));
        UnmapViewOfFile(data);
    } else if (connected) {
        std::fill_n(changes,N,Changes{});
        changed = true;
    }
    if (file) CloseHandle(file);
    if (connected != (data!=nullptr) && g_log) g_log("Kiln controls %s",data ? "connected" : "disconnected");
    connected = data!=nullptr;
    if (changed) {
        auto keys = g_fileKeys;
        ApplyKilnBindings(keys);
        ApplyMapKeys(keys);
    }
}
}

void ApplyKilnBindings(MapKeys& keys) {
    using namespace kiln_controls;
    for (size_t i=0; i<N; ++i) Bind(keys.*actions[i], changes[i]);
}
