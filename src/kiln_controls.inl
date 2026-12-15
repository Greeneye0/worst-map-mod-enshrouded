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
static_assert(N <= 64);
int overrides[N]{}, pads[N]{};

int Encode(const inp::Binding& b) {
    if (!b.keyCount) return 0;
    const auto& k = b.keys[0];
    return k.vk | (k.ctrl ? 256 : 0) | (k.shift ? 512 : 0) | (k.alt ? 1024 : 0);
}
void Bind(inp::Binding& b, int key, int pad) {
    if (key > 0 && key <= 2048 && key-1 != Encode(b)) {
        const int k = key-1;
        b.keyCount = k ? 1 : 0;
        b.keys[0] = {uint8_t(k), bool(k&512), bool(k&256), bool(k&1024)};
    }
    if (pad > 0 && pad < (1<<18)) {
        b.padCount = 1;
        b.pads[0] = {uint16_t(pad), bool(pad&65536), bool(pad&131072)};
    }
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
    if (save) SaveMinimapConfig();
}

void Poll() {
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
    auto data = file ? static_cast<LONG*>(MapViewOfFile(file,FILE_MAP_WRITE,0,0,1024+N*stride)) : nullptr;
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
        for (size_t i=0; i<N; ++i) {
            InterlockedExchange(data+64+i,Encode(g_fileKeys.*actions[i]));
            const int k = InterlockedCompareExchange(data+128+i,0,0);
            const int p = InterlockedCompareExchange(data+192+i,0,0);
            changed |= overrides[i]!=k || pads[i]!=p;
            overrides[i]=k;
            pads[i]=p;
        }
        Settings(data);
        InterlockedExchange(data,LONG(N));
        UnmapViewOfFile(data);
    } else if (connected) {
        std::fill_n(overrides,N,0);
        std::fill_n(pads,N,0);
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
    for (size_t i=0; i<N; ++i) Bind(keys.*actions[i], overrides[i], pads[i]);
}
