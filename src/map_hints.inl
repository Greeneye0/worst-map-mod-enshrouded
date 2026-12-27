// Uses the game's hint-bar layout so these entries stay grouped with its prompts.
struct MapHintSpan { uint8_t* data; uint64_t count; };
using MapHintsFn = void (*)(MapHintSpan*, void*);
using MapHintFn = uint64_t (*)(uint8_t*, void*);
MapHintsFn g_originalMapHints = nullptr;
MapHintFn g_originalMapHint = nullptr;
uint8_t* g_mapHintEntries = nullptr;
// The game's hint entry: 0x48 bytes up to the 11-04 build, 0x50 since the 2026-12-01 patch (8 bytes inserted at +0x38).
// Read from the bar's loop over its entries (inc rsi; add r14, size; cmp rsi, [r12+8]) in InstallNativeMapHints.
constexpr size_t kMaxMapHintSize = 0x80;
size_t kMapHintSize = 0x50;
constexpr size_t kMapBindingSize = 0xc4;

uint8_t* MapHintRecord(uint8_t action) {
    auto* g = static_cast<uint8_t*>(GetUiG());
    auto* ui = g ? *reinterpret_cast<uint8_t**>(g + 0xd0) : nullptr;
    return ui ? ui + (M.bindings + 0x10) + action * kMapBindingSize : nullptr; // 0xf58c before the 2026-12-01 patch
}

// Embervale Teleport's Travel binding if that mod is installed, read from its own ini as it does (padCount and keyCount 0
// otherwise), so the tip follows a rebind within two seconds.
const inp::Binding& EmbervaleTravelBinding() {
    static inp::Binding travel;
    static inp::FileWatch iniWatch;
    static uint64_t checkedAt = 0;
    static bool installed = false;
    const std::string dir = greeneye::SavePath("..\\map-teleport\\");
    const std::string ini = dir + "map-teleport.ini";
    const uint64_t now = GetTickCount64();
    if (!checkedAt || now - checkedAt >= 2000) {
        checkedAt = now;
        const bool was = installed;
        installed = GetFileAttributesA((dir + "map-teleport.dll").c_str()) != INVALID_FILE_ATTRIBUTES &&
                    GetFileAttributesA((dir + "mod.json").c_str()) != INVALID_FILE_ATTRIBUTES;
        if (!installed) travel = inp::Binding{};
        if (installed && !was) iniWatch = inp::FileWatch{};
    }
    if (installed && iniWatch.Changed(ini.c_str())) {
        // As Embervale: LT+RT unless [Controller] Button picks another (Y was its old default, Off none)
        inp::Binding fallback = inp::MakeBinding("Shift+Mouse1, Pad:LT+RT");
        char button[32]{};
        GetPrivateProfileStringA("Controller", "Button", "Y", button, sizeof(button), ini.c_str());
        if (_stricmp(button, "Y") != 0) {
            inp::Binding picked;
            if (_stricmp(button, "Off") == 0) fallback.padCount = 0;
            else if (inp::ParseBinding(std::string("Pad:") + button, fallback, picked)) fallback = picked;
        }
        char text[128]{};
        GetPrivateProfileStringA("Keys", "Travel", "", text, sizeof(text), ini.c_str());
        if (!inp::ParseBinding(text, fallback, travel)) travel = fallback;
    }
    return travel;
}

// Kinds: 0 mark a chest (click), 1 Find, 2 the panel, 3 copy the position, 4 hide a row (click), 5 undo, 6 redo;
// while the controller steers the Map Key, 7 move, 8 select, 9 back; 10 Embervale Teleport's hold; 11 the dungeon /
// overworld map switch (in a hall, vault or spire).
// What each shows: its current keys, and its controller button if it has one.
inp::Binding MapHintBinding(int kind) {
    inp::Binding b;
    auto withClick = [&](const inp::Binding& modifier) {
        b = inp::MakeBinding("Mouse1");
        if (modifier.keyCount) {
            b.keys[0].ctrl = modifier.keys[0].ctrl;
            b.keys[0].shift = modifier.keys[0].shift;
            b.keys[0].alt = modifier.keys[0].alt;
        }
    };
    switch (kind) {
    case 0:
        withClick(g_keys.chestClick);
        b.pads[0] = g_keys.padMarkChest.pads[0];
        b.padCount = g_keys.padMarkChest.padCount ? 1 : 0;
        break;
    case 4:
        withClick(g_keys.hideRowClick);
        b.pads[0] = g_keys.padHideRow.pads[0];
        b.padCount = g_keys.padHideRow.padCount ? 1 : 0;
        break;
    case 1: b = g_keys.findOpen; break;
    case 2:
        b = g_keys.panelToggle;
        if (!b.padCount) { b.pads[0] = g_keys.padMapKey.pads[0]; b.padCount = g_keys.padMapKey.padCount ? 1 : 0; }
        break;
    case 3: b = g_keys.copyPosition; break;
    case 5: b = g_keys.undo; break;
    case 6: b = g_keys.redo; break;
    case 7: b = g_keys.padDown; break;
    case 8: b = g_keys.padClick; break;
    case 9: b = g_keys.padBack; break;
    case 10: b = EmbervaleTravelBinding(); break;
    case 11: b = g_keys.dungeonToggle; break;
    case 12: b = g_keys.liveFocus; break;
    case 13: b = g_keys.liveInside; break;
    case 14: b = inp::MakeBinding("Mouse1"); break;
    case 15: b = inp::MakeBinding("Mouse2"); break;
    case 16: // (the stand-alone HD Map add-on: its Settings; a controller comes in by MapKeyEnter)
        b = g_keys.openSettings; // (its keys; on the map the controller's way in is MapKeyEnter, whatever OpenSettings' own chord)
        b.pads[0] = g_keys.padMapKey.pads[0];
        b.padCount = g_keys.padMapKey.padCount ? 1 : 0;
        break;
    }
    return b;
}
// The map's hints for the device the game is showing: Find, the panel and the rest with a binding on it.
// Undo and redo while there is a change to take back; the copy with Settings > Advanced > Position on
int MapHintKinds(int out[10]) {
    int n = 0;
    const bool pad = greeneye::hints::PadInUse() || g_padKeyFocus;
    auto add = [&](int kind) {
        if (greeneye::hints::ShowsOn(MapHintBinding(kind), pad)) out[n++] = kind;
    };
    if (g_padKeyFocus) { // the Map Key has the controller: its buttons alone
        add(7);
        add(8);
        add(9);
        return n;
    }
    if (kHdOnly) { // the stand-alone HD Map add-on has the one: its Settings
        add(16);
        return n;
    }
    if (g_liveWorldMap) {
        add(14);
        add(15);
        add(12);
        add(13);
        add(11);
        add(5);
        add(2);
        return n;
    }
    add(0);
    add(4);
    if (!(halls::MapActive() && !halls::g_mapOverworld)) add(1); // Find: not on a dungeon's own map
    if (halls::g_mapDungeon >= 0) add(11); // the Overworld Map / Dungeon Map button's key
    if (!g_filterUndo.empty() || !g_markUndo.empty()) add(5); // a filter change or a Ctrl + click mark
    if (!g_filterRedo.empty() || !g_markRedo.empty()) add(6);
    add(2);
    add(10);
    if (g_minimapShowPosition) add(3);
    return n;
}
int MapHintCount() {
    int kinds[10];
    return MapHintKinds(kinds);
}
int MapHintKind(int i) {
    int kinds[10];
    return i < MapHintKinds(kinds) ? kinds[i] : 3;
}

uint64_t DrawMapHintWithBinding(uint8_t* entry, void* params, int index) {
    uint8_t* binding = MapHintRecord(entry[0]);
    if (!binding) return g_originalMapHint(entry, params);
    uint8_t saved[kMapBindingSize];
    std::memcpy(saved, binding, sizeof(saved));
    greeneye::hints::WriteRecord(binding, MapHintBinding(MapHintKind(index)));
    uint64_t result = 0;
    __try { result = g_originalMapHint(entry, params); }
    __finally { std::memcpy(binding, saved, sizeof(saved)); }
    return result;
}

uint64_t MapHintHook(uint8_t* entry, void* params) {
    UMM_COUNT(HcMapHint);
    greeneye::Lease lease;
    if (lease && g_mapHintEntries) {
        for (int i = 0; i < MapHintCount(); ++i)
            if (entry == g_mapHintEntries + i * kMapHintSize)
                return DrawMapHintWithBinding(entry, params, i);
    }
    return g_originalMapHint(entry, params);
}

// Move, Select, Back: the words of this language's "D-pad: Move   A: Select   B: Back"
const char* MapKeyNavLabel(int i) {
    static std::vector<std::string> nav;
    static int navLanguage = -1;
    if (const int language = static_cast<int>(umm_lang::Current()); language != navLanguage) {
        navLanguage = language;
        nav = PadStripLabels(umm_lang::T(umm_lang::Str::PadKeyNav));
    }
    return nav.size() == 3 ? nav[i].c_str() : "";
}

// "Copy X, Z", with the Y a dungeon's floor map copies too (every language writes "X, Z" as it is)
const char* CopyPositionLabel() {
    const char* label = umm_lang::T(umm_lang::Str::HintCopyPosition);
    const char* xz = halls::MapActive() ? std::strstr(label, "X, Z") : nullptr;
    if (!xz) return label;
    static std::string text;
    text.assign(label, xz + 3).append("Y, ").append(xz + 3);
    return text.c_str();
}

void DrawCombinedMapHints(MapHintSpan* span, void* options) {
    alignas(16) uint8_t entries[24 * kMaxMapHintSize]{}; // the game's (up to 16) and ours (up to 8)
    const uint8_t* model = nullptr;
    for (uint64_t i = 0; i < span->count; ++i) {
        const uint8_t* e = span->data + i * kMapHintSize;
        if ((e[0x1a] & 7) == 7) { model = e; break; }
    }
    if (!model) { g_originalMapHints(span, options); return; }
    const umm_lang::Str labels[] = {umm_lang::Str::HintClearChest, umm_lang::Str::HintFind, umm_lang::Str::HintToggleKey,
                                    umm_lang::Str::HintCopyPosition, umm_lang::Str::HintHideFilter,
                                    umm_lang::Str::HintUndoFilter, umm_lang::Str::HintRedoFilter};
    const int count = MapHintCount();
    for (int i = 0; i < count; ++i) {
        uint8_t* e = entries + i * kMapHintSize;
        std::memcpy(e, model, kMapHintSize);
        const int kind = MapHintKind(i);
        UiText text = MakeUiText(kind == 16 ? umm_lang::T(umm_lang::Str::HintSettings) : kind == 14 ? "Drag to move" : kind == 15 ? "Drag to turn"
                                 : kind == 12 ? umm_lang::T(umm_lang::Str::LiveFocus)
                                 : kind == 13 ? umm_lang::T(umm_lang::Str::LiveSeeInside)
                                 : kind == 11 ? umm_lang::T(halls::g_mapOverworld ? umm_lang::Str::DungeonMap : umm_lang::Str::OverworldMap)
                                 : kind == 10 ? umm_lang::T(umm_lang::Str::HintTeleport)
                                 : kind >= 7 ? MapKeyNavLabel(kind - 7)
                                 : labels[kind] == umm_lang::Str::HintCopyPosition ? CopyPositionLabel() : umm_lang::T(labels[kind]));
        std::memcpy(e + 0x20, &text, sizeof(text));
        e[0x1b] = 1;
    }
    MapHintSpan combined{entries, static_cast<uint64_t>(count)};
    for (uint64_t i=0;i<span->count;++i) {
        const auto* entry=span->data+i*kMapHintSize;
#ifdef UMM_DEV_BRIDGE
        // The flight strip already shows Home. Drop only the native plain-C
        // prompt, leaving controller hints and other key bindings intact.
        if (g_liveWorldMap && live_view::g_flight.active && !greeneye::hints::PadInUse()) {
            const auto* key=MapHintRecord(entry[0]);
            if (key && key[0]==1 && key[2]==greeneye::hints::VkToHid('C') &&
                !key[3] && !key[greeneye::hints::kOpSize]) continue;
        }
#endif
        std::memcpy(entries+combined.count++*kMapHintSize,entry,kMapHintSize);
    }
    uint8_t* previous = g_mapHintEntries;
    g_mapHintEntries = entries;
    __try { g_originalMapHints(&combined, options); }
    __finally { g_mapHintEntries = previous; }
}

// The screen stays 5 on the menu's other tabs (Skills, Backpack...): the map's hints only while the World Map itself
// draws (its filter menu, DrawMapFilterMenuHook, within the last few frames)
// (or the Map Key's panel: a dungeon's own map draws no filter menu, and its bar got none of the mod's hints, 2026-11-14)
bool WorldMapTabShowing() {
    return GetTickCount64() - g_mapMenuDrawnTick < 200 || (halls::MapActive() && GetTickCount64() - g_mapKeyLastFrameTick < 200);
}

void MapHintsHook(MapHintSpan* span, void* options) {
    greeneye::Lease lease;
    auto* client = lease && (g_worldMapModded || kHdOnly) ? GetUiClient() : nullptr;
    // Map Tips off: the World Map's bar with no entries (the desk still gets its draw). Only the hints go: the keys
    // themselves are the game's and the mod's own input, not the bar's.
    if (!g_mapTips && client && MapScreen(client[0x1cd8]) && WorldMapTabShowing() && span) {
        if (g_deskMapState && GetTickCount64() - g_deskMapStateTick < 250) {
            SafeDeskDraw(g_deskMapState);
            g_deskHintsTick = GetTickCount64();
        }
        MapHintSpan none{span->data, 0};
        g_originalMapHints(&none, options);
        return;
    }
    if (client && MapScreen(client[0x1cd8]) && WorldMapTabShowing() && !g_findDialogOpen && span && span->data && span->count &&
        span->count <= 16 && g_originalMapHint) {
        if (g_deskMapState && GetTickCount64() - g_deskMapStateTick < 250) { // the map desk first (desk.inl), so the hints' key caps draw over it
            SafeDeskDraw(g_deskMapState);
            g_deskHintsTick = GetTickCount64();
        }
        DrawCombinedMapHints(span, options);
    }
    else g_originalMapHints(span, options);
}

bool MapHintBarWorks() {
    return g_originalMapHint && g_originalMapHints;
}

void InstallNativeMapHints() {
    // (the bar, doActionHint and the entry size from the bar's loop: layout_table.cpp)
    auto* bar = M.hints ? M.hintBar : nullptr;
    // doActionHint by the code after its prologue, its start from the function table. Since the 2026-12-01 patch:
    // push rbp, rbx, rsi, rdi; lea rbp, [rsp-1F8h] (13 bytes; it was 15 before).
    auto* one = M.hints ? M.hintEntry : nullptr;
    if (!bar || !one) { if (g_log) g_log("Map hints off: native signatures unavailable"); return; }
    const uint64_t size = M.hintEntrySize;
    if (size < 0x40 || size > kMaxMapHintSize || size % 8) { if (g_log) g_log("Map hints off: unexpected entry size 0x%x", unsigned(size)); return; }
    kMapHintSize = size;
    g_originalMapHint = reinterpret_cast<MapHintFn>(InstallHook(one, reinterpret_cast<void*>(&MapHintHook), 13));
    if (g_originalMapHint)
        g_originalMapHints = reinterpret_cast<MapHintsFn>(InstallHook(bar, reinterpret_cast<void*>(&MapHintsHook), 12));
}
