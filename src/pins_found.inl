// Pins: FOUND (Settings > World Map; TouToTheHouYo, Nexus 2026-12-24): only what the character has found. A chest, clam,
// note, boss, unique item, stone or soul once it was opened, read, beaten or picked up (the marks the mod keeps anyway);
// a place once the game has it discovered; a resource where the map is explored and the character has picked it up before
// (the game keeps every item ever picked up as knowledge under its id: row_items.h); a creature where the map is explored
// and the character has been near one (the game keeps nothing of that: remembered here, MetCreatures in
// defeated_bosses.ini). Everything else (beacons, wells, capsules) where the map is explored, like EXPLORED.
// One rule for every pin of both maps, the dungeon maps and Find.
#include "row_items.h"

bool LocalPlayerXZ(uint8_t* client, float& x, float& z); // map_key_panel.cpp
bool LocalPlayerY(uint8_t* client, float& y);

namespace pins_found {

constexpr float kMetMeters = 25.0f;
std::bitset<kOreCount> g_met;   // creature rows met by the character
std::bitset<kOreCount> g_have;  // resource rows gathered at least once
std::bitset<kOreCount> g_needs; // rows with an item to gather

void Refresh() { // the known items changed (UpdateKnowledge)
    g_have.reset();
    for (const RowItem& r : kRowItems) {
        g_needs.set(r.row);
        if (g_knownKnowledge.count(r.item)) g_have.set(r.row);
    }
}

bool CreatureRow(size_t row) { return row >= kCreaturesFirst && row < kCreaturesFirst + kCreaturesCount; }

// The kind is one the character knows. Without the game's knowledge at hand (not readable) resources go by exploring alone.
bool RowFound(size_t row) {
    if (row >= kOreCount) return true;
    if (CreatureRow(row)) return g_met.test(row);
    return !g_knowledgeValid || !g_needs.test(row) || g_have.test(row);
}

// Rows are saved by their English name: a row's number changes when rows are added
void Load(const char* section, const char* path) {
    g_met.reset();
    std::vector<char> text(32768);
    GetPrivateProfileStringA(section, "MetCreatures", "", text.data(), static_cast<DWORD>(text.size()), path);
    for (const char* t = text.data(); *t;) {
        const char* end = std::strchr(t, ';');
        const size_t n = end ? static_cast<size_t>(end - t) : std::strlen(t);
        for (size_t r = kCreaturesFirst; r < kCreaturesFirst + kCreaturesCount; ++r)
            if (std::strlen(kOreLabels[r]) == n && std::memcmp(kOreLabels[r], t, n) == 0) g_met.set(r);
        t += n + (end ? 1 : 0);
    }
    Refresh();
}
void Save(const char* section, const char* path) {
    std::string text;
    for (size_t r = kCreaturesFirst; r < kCreaturesFirst + kCreaturesCount; ++r)
        if (g_met.test(r)) text += (text.empty() ? "" : ";") + std::string(kOreLabels[r]);
    async_io::IniWrite(section, "MetCreatures", text.c_str(), path);
}

// Every few seconds while playing: the creatures close by are met (one lying dead too: you may have been the one)
void NoteMet(uint8_t* client) {
    static uint64_t last = 0;
    const uint64_t now = GetTickCount64();
    if (now - last < 4000ULL || !client || client[0x1cd8] != 1 || g_bossCharacter.empty()) return;
    last = now;
    float x = 0, y = 0, z = 0;
    if (!LocalPlayerXZ(client, x, z) || !LocalPlayerY(client, y)) return;
    static std::vector<creature_live::LiveCreature> live;
    live.clear();
#ifdef UMM_DEV_BRIDGE
    const int64_t t0 = DevQpc();
#endif
    if (!creature_live::Scan(live, x, z, kMetMeters)) return;
#ifdef UMM_DEV_BRIDGE
    static int64_t worst = 0;
    if (const int64_t t = DevQpc() - t0; t > worst) {
        worst = t;
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        if (g_log) g_log("Creatures met: longest look %.3f ms (%zu near)", t * 1000.0 / f.QuadPart, live.size());
    }
#endif
    const auto before = g_met;
    for (const auto& c : live)
        if (std::fabs(c.y - y) < 15.0f) creature_live::ForEachRow(c.model, [&](uint16_t r) { g_met.set(r); });
    if (g_met == before) return;
    if (g_log)
        for (size_t r = 0; r < kOreCount; ++r)
            if (g_met.test(r) && !before.test(r)) g_log("Creatures met: %s", kOreLabels[r]);
    const std::string section = "Character_" + g_bossCharacter, path = greeneye::SavePath("defeated_bosses.ini");
    Save(section.c_str(), path.c_str());
}

} // namespace pins_found

int LootedChestsMode() {
    // FOUND shows the opened chests, which Looted Chests: Hide would take away again
    return g_pinRevealMode == PinRevealMode::FoundOnly && g_lootedChestMode == tracking::Hide ? tracking::Show : g_lootedChestMode;
}

bool AreaPinHidden(uint8_t* client, int32_t x, int32_t z) {
    return (g_pinRevealMode == PinRevealMode::ExploredOnly || g_pinRevealMode == PinRevealMode::FoundOnly) &&
           !IsPositionExploredByCharacter(client, x, z);
}

bool PinFaded(uint8_t* client, int32_t x, int32_t z) {
    return g_pinRevealMode == PinRevealMode::Hybrid && !IsPositionExploredByCharacter(client, x, z);
}

bool ChestPinHidden(uint8_t* client, size_t c) {
    if (g_pinRevealMode == PinRevealMode::FoundOnly) return !g_chestLootStates[c].everLooted && !g_chestLootStates[c].looted;
    return AreaPinHidden(client, kChestSpawns[c].px1, kChestSpawns[c].pz1);
}

bool DepositPinHidden(uint8_t* client, size_t d) {
    const OreDeposit& dep = kOreDeposits[d];
    if (g_pinRevealMode == PinRevealMode::FoundOnly && d != g_revealedQuestSpot) {
        if (IsKnowledgeDeposit(d) || dep.ore == kSummonsFirst || dep.ore == kLateMaterialsFirst) return !KnowledgeDone(d);
        if (!pins_found::RowFound(dep.ore)) return true;
    }
    return AreaPinHidden(client, dep.x, dep.z);
}
