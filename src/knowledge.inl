// Read lore notes and defeated bosses: the local player's knowledge (the ids the game sets when a note is read or a
// boss is killed, ore_deposits.h kKnowledgeSpots) from the save system's player slot.
//
// Save2 (FUN_140dc4a30 builds it) keeps a knowledge container per player slot at Save2 + 0xbcd28 + slot * 0x5620
// (FUN_140dd1780): +0 u8 1, +8 keys {u32* ptr, u64 count, u64 capacity 11000, fn, allocator}, +0x30 states {u32* ptr,
// u64 count, ...}; a key is known when its state is not 0. The local host player is slot 0. Save2 + 0x1136d8 is a
// container of the same layout with this character's own knowledge, filled on a client too (from the server's save,
// so a note read there shows once the server saves); a client's player slots stay empty. Known = both together.
// Locating Save2: a static initializer (0x140837e7b, "xchg [rip+x], eax; lea rax, ...; movdqa [rip+x], xmm0; ...;
// mov byte [rip+x], cl") fills a block of globals; its last store is to block + 0x10, the allocator is at block + 8
// and the Save2 pointer at block + 0x20. The pointer is used only while it validates: Save2 + 0x119aa0 holds that
// allocator, Save2 + 0x50 is set, the container byte is 1 and its capacity 11000. Otherwise notes and bosses show
// untracked.

uint8_t* g_save2Block = nullptr; // the static block: +8 allocator, +0x20 Save2
std::unordered_set<uint32_t> g_knownKnowledge;
bool g_knowledgeValid = false;
// Whether this game hosts the world: 1 hosting (or single player), 0 a player on someone else's server, -1 not known
// yet. A host's slot 0 has the player's keys. A client gets its knowledge replicated from the server into
// R = *(Save2 + 0x6fc90; 0x1192a0 up to 11-04), a hash set at R + 0x40058 (+0x54 count), and its slot 0 stays empty; R keeps the last
// server's data after leaving it, so a client is only taken for one after 60 s of R filled and slot 0 empty.
int g_worldHostState = -1;
uint32_t g_knowledgeReplicated = 0;
uint64_t g_knowledgeSlotKeys = 0;
bool g_worldHostRecheck = false; // set when another world starts: decide again from scratch

void FindSave2Block() {
    uint8_t* p = M.knowledge ? M.save2Store : nullptr; // (layout_table.cpp)
    if (!p) {
        if (g_log) g_log("Lore notes / bosses: the save system was not found; read notes and defeated bosses are not tracked");
        return;
    }
    int32_t disp = 0;
    ReadCode(p + 0x44, &disp, 4);
    g_save2Block = p + 0x48 + disp - 0x10; // the byte store's target is block + 0x10
}

uint32_t g_knowledgeAhead = 0; // ids the server sent that the character's save doesn't have yet

// The server's replicated set R + 0x40058: +0x08 u32* slot-used bits, +0x10 u64 slots, +0x28 u32* keys, +0x40 u32*
// states, +0x54 u32 count. Adds its keys to out when it is this character's: it holds nearly all of the save's (own)
// keys, so the set left behind by another server or character is not used. A note read on a server is in it before
// the server saves.
void MergeReplicatedKnowledge(const uint8_t* replica, const std::unordered_set<uint32_t>& own,
                              std::unordered_set<uint32_t>& out) {
    g_knowledgeAhead = 0;
    if (!replica || own.empty()) return;
    const uint8_t* h = replica + 0x40058;
    const auto* bits = *reinterpret_cast<const uint32_t* const*>(h + 0x08);
    const uint64_t slots = *reinterpret_cast<const uint64_t*>(h + 0x10);
    const auto* keys = *reinterpret_cast<const uint32_t* const*>(h + 0x28);
    const uint32_t count = *reinterpret_cast<const uint32_t*>(h + 0x54);
    if (!bits || !keys || slots == 0 || slots > 0x100000 || count > slots) return;
    std::vector<uint32_t> ids;
    ids.reserve(count);
    size_t shared = 0;
    for (uint64_t i = 0; i < slots; ++i) {
        if (!(bits[i >> 5] >> (i & 31) & 1)) continue;
        ids.push_back(keys[i]);
        if (own.count(keys[i])) ++shared;
    }
    if (shared * 10 < own.size() * 9) return;
    for (uint32_t id : ids) {
        if (out.insert(id).second) ++g_knowledgeAhead;
    }
}

// Adds a knowledge container's known ids to out; false if it does not validate.
bool ReadKnowledgeContainer(const uint8_t* c, std::unordered_set<uint32_t>& out) {
    if (c[0] != 1) return false;
    const auto* keys = *reinterpret_cast<const uint32_t* const*>(c + 0x08);
    const uint64_t count = *reinterpret_cast<const uint64_t*>(c + 0x10);
    const uint64_t capacity = *reinterpret_cast<const uint64_t*>(c + 0x18);
    const auto* states = *reinterpret_cast<const uint32_t* const*>(c + 0x30);
    const uint64_t stateCount = *reinterpret_cast<const uint64_t*>(c + 0x38);
    if (capacity != 11000 || count > capacity || stateCount != count || (count && (!keys || !states))) return false;
    for (uint64_t i = 0; i < count; ++i) {
        if (states[i] != 0) out.insert(keys[i]);
    }
    return true;
}

bool ReadKnowledgeInner(std::unordered_set<uint32_t>& out) {
    uint8_t* save2 = *reinterpret_cast<uint8_t**>(g_save2Block + 0x20);
    void* allocator = *reinterpret_cast<void**>(g_save2Block + 0x08);
    if (!save2 || !allocator) return false;
    if (*reinterpret_cast<void**>(save2 + M.save2Allocator) != allocator || *reinterpret_cast<uint64_t*>(save2 + 0x50) == 0) return false;
    out.clear();
    const bool own = ReadKnowledgeContainer(save2 + M.save2Own, out);  // this character's knowledge (host or client)
    const bool slot = ReadKnowledgeContainer(save2 + M.save2Slot, out);  // slot 0, the local host player (live)
    const uint8_t* replica = *reinterpret_cast<uint8_t**>(save2 + M.save2Replica);
    const uint32_t replicated = replica ? *reinterpret_cast<const uint32_t*>(replica + 0x40058 + 0x54) : 0;
    const uint64_t slotKeys = *reinterpret_cast<const uint64_t*>(save2 + M.save2Slot + 0x10);
    g_knowledgeReplicated = replicated <= 11000 ? replicated : 0;
    if (own && (!slot || slotKeys == 0) && g_worldHostState == 0) {
        const std::unordered_set<uint32_t> saved = out;
        MergeReplicatedKnowledge(replica, saved, out);
    } else {
        g_knowledgeAhead = 0;
    }
    g_knowledgeSlotKeys = slot ? slotKeys : 0;
    return own || slot;
}

namespace pins_found { // pins_found.inl
void Refresh();
void Load(const char* section, const char* path);
}

// Once a second: the known set, or untracked if the save system is not there or does not validate.
void UpdateKnowledge() {
    static uint64_t lastTick = 0;
    const uint64_t now = GetTickCount64();
    if (now - lastTick < 1000ULL) return;
    lastTick = now;
    bool ok = false;
    if (g_save2Block) {
        __try {
            ok = ReadKnowledgeInner(g_knownKnowledge);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            ok = false;
        }
    }
    static size_t loggedCount = SIZE_MAX;
    if (ok && g_knownKnowledge.size() != loggedCount && g_log) {
        // also when a note is read or a boss beaten
        g_log("Lore notes / bosses: %zu known (%u of them from the server, not in the save yet)", g_knownKnowledge.size(),
              g_knowledgeAhead);
        loggedCount = g_knownKnowledge.size();
        pins_found::Refresh();
    } else if (!ok && g_knowledgeValid && g_log) {
        g_log("Lore notes / bosses: knowledge not readable (untracked)");
        loggedCount = SIZE_MAX;
    }
    g_knowledgeValid = ok;
    static uint64_t clientSince = 0;
    static int loggedHost = -2;
    if (g_worldHostRecheck) {
        g_worldHostRecheck = false;
        g_worldHostState = -1;
        clientSince = 0;
        loggedHost = -2; // each world logs its answer
    }
    if (!ok) {
        g_worldHostState = -1;
        clientSince = 0;
    } else if (g_knowledgeSlotKeys > 0) {
        g_worldHostState = 1;
        clientSince = 0;
    } else if (g_knowledgeReplicated > 0) {
        if (!clientSince) clientSince = now;
        if (now - clientSince >= 60000ULL) g_worldHostState = 0;
    } else {
        clientSince = 0;
    }
    if (g_worldHostState != loggedHost && g_worldHostState != -1 && g_log) {
        g_log("%s (player slot %llu keys, replicated %u)",
              g_worldHostState ? "World: hosted by this game" : "World: on a server (not hosted by this game)",
              static_cast<unsigned long long>(g_knowledgeSlotKeys), g_knowledgeReplicated);
        loggedHost = g_worldHostState;
    }
    if (!ok) g_knownKnowledge.clear();
}

// Sanctums the game has as visited, marked not done by hand (Ctrl + click: their check mark off; NotDoneAt = x,z;...
// the marker's position). Defined with the other marks below.
bool PlaceNotDoneNear(float x, float z);
// A Flame or Night Sanctum marker near (x, z) that this character has visited (sanctum_spots.h; false while untracked).
// As the game has it (raw), or with the marks by hand (not done by hand: not visited).
bool SanctumVisitedRaw(float x, float z) {
    if (!g_knowledgeValid) return false;
    for (const SanctumSpot& sp : kSanctumSpots) {
        if (std::fabs(sp.x - x) > 6.0f || std::fabs(sp.z - z) > 6.0f) continue;
        for (uint32_t id : sp.id) {
            if (id != 0 && g_knownKnowledge.count(id) != 0) return true;
        }
    }
    return false;
}
bool SanctumVisitedNear(float x, float z) { return SanctumVisitedRaw(x, z) && !PlaceNotDoneNear(x, z); }

bool IsKnowledgeDeposit(size_t d) {
    return d >= kKnowledgeFirstDeposit && d < kKnowledgeFirstDeposit + kKnowledgeSpotCount;
}

// Bosses the game keeps no knowledge for (the Dire Wolf, the Critter Queens, ...: 14 of 25 spawn places have no
// SceneKnowledgeTrigger) are marked defeated by hand with Ctrl + left click; one the game has as beaten can be marked
// not beaten the same way. Like the game's knowledge they belong to the character: saved in defeated_bosses.ini under
// the character's name (BossesAt = beaten by hand, NotBeatenAt = not beaten by hand), by the spot's position: a spot
// index changes whenever spots are added. 1.3.14 - 1.3.19 saved Bosses / NotBeaten / UniqueFound by index; those are
// read through their spot table (knowledge_legacy.h) and replaced on the next save.
std::unordered_set<uint16_t> g_manualBosses;
std::unordered_set<uint16_t> g_notBeatenBosses;
// Unique items not in a chest the mod tracks (barrels, crates, lying in the world): marked found by hand (UniqueFoundAt)
std::unordered_set<uint16_t> g_uniqueFound;
// ... or marked not found where the game has it picked up (UniqueNotFoundAt): without it a Ctrl + click on a found item
// changed nothing, its check mark stayed (Elevated Sea Urchin, 2026-11-16)
std::unordered_set<uint16_t> g_uniqueNotFound;
// Lore notes marked read by hand (LoreReadAt), or not read where the game has them read (LoreUnreadAt): Ctrl + left
// click clears a note off the map once you're done with it (requested by reminder86)
std::unordered_set<uint16_t> g_loreRead;
std::unordered_set<uint16_t> g_loreUnread;
std::unordered_set<uint64_t> g_summonsDone;
summon_tracker::Tracker g_summonTracker;
std::string g_bossCharacter; // empty: not known yet (marks not loaded)
// Places the character has been at (within 50 m of the pin) that the game still has as undiscovered: some camps never
// turn discovered (a Scavenger Camp west of Pikemead, reported by GARONNN), so they stayed grayed. Saved with the marks
// (VisitedAt = x,z;...); a pin at one of them is not grayed as undiscovered.
std::unordered_set<uint64_t> g_visitedPlaces;
uint64_t PlaceKey(int32_t x, int32_t z) {
    return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(z);
}
bool PlaceVisited(int32_t x, int32_t z) {
    return !g_visitedPlaces.empty() && g_visitedPlaces.count(PlaceKey(x, z)) != 0;
}
// Places marked done by hand (Ctrl + click a town, camp, sanctum...: the game checks off only the ones a quest
// finishes): shown with a check mark like the game's completed places, and hidden with Completed Places: Hide.
// Saved with the marks (DoneAt = x,z;... the marker's position).
std::unordered_set<uint64_t> g_donePlaces;
bool PlaceMarkedDone(int32_t x, int32_t z) {
    return !g_donePlaces.empty() && g_donePlaces.count(PlaceKey(x, z)) != 0;
}
std::unordered_set<uint64_t> g_notDonePlaces;
bool PlaceUnmarked(int32_t x, int32_t z) {
    return !g_notDonePlaces.empty() && g_notDonePlaces.count(PlaceKey(x, z)) != 0;
}
bool PlaceNotDoneNear(float x, float z) {
    for (uint64_t k : g_notDonePlaces) {
        const float kx = static_cast<float>(static_cast<int32_t>(k >> 32)), kz = static_cast<float>(static_cast<int32_t>(k & 0xffffffffu));
        if (std::fabs(kx - x) <= 6.0f && std::fabs(kz - z) <= 6.0f) return true;
    }
    return false;
}

bool IsBossSpot(size_t d) {
    return IsKnowledgeDeposit(d) && kOreDeposits[d].ore == kBossesFirst;
}

bool IsLoreSpot(size_t d) {
    return IsKnowledgeDeposit(d) && kOreDeposits[d].ore == kLoreFirst;
}

bool IsUniqueSpot(size_t d) {
    const size_t ore = kOreDeposits[d].ore;
    // The unique weapons, equipment and collectibles, and the cosmetic pieces (a row of their own, added last)
    return IsKnowledgeDeposit(d) && ((ore >= kUniqueFirst && ore < kUniqueFirst + kUniqueCount) || ore == kCosmeticFirst);
}

const void* DepositIcon(size_t d) {
    if (IsUniqueSpot(d) || (IsKnowledgeDeposit(d) && kOreDeposits[d].ore==kSoulsFirst)) {
        const uint8_t* icon = kKnowledgeIcon[d - kKnowledgeFirstDeposit];
        for (size_t i = 0; i < 16; ++i) {
            if (icon[i]) return icon;
        }
    }
    return kOreIcons[kOreDeposits[d].ore];
}

void SaveManualBosses() {
    if (g_bossCharacter.empty()) return;
    const std::string path = greeneye::SavePath("defeated_bosses.ini");
    const std::string section = "Character_" + g_bossCharacter;
    auto save = [&](const char* key, const char* legacyKey, const std::unordered_set<uint16_t>& set) {
        std::vector<uint16_t> spots(set.begin(), set.end());
        std::sort(spots.begin(), spots.end());
        std::string text;
        for (uint16_t s : spots) {
            const OreDeposit& d = kOreDeposits[kKnowledgeFirstDeposit + s];
            text += (text.empty() ? "" : ";") + std::to_string(d.x) + "," + std::to_string(d.z) + "," + std::to_string(d.topY);
        }
        async_io::IniWrite(section.c_str(), key, text.c_str(), path.c_str());
        async_io::IniWrite(section.c_str(), legacyKey, nullptr, path.c_str());
    };
    save("BossesAt", "Bosses", g_manualBosses);
    save("NotBeatenAt", "NotBeaten", g_notBeatenBosses);
    save("UniqueFoundAt", "UniqueFound", g_uniqueFound);
    save("UniqueNotFoundAt", "UniqueNotFound", g_uniqueNotFound);
    save("LoreReadAt", "LoreRead", g_loreRead);
    save("LoreUnreadAt", "LoreUnread", g_loreUnread);
    std::vector<uint64_t> places(g_visitedPlaces.begin(), g_visitedPlaces.end());
    std::sort(places.begin(), places.end());
    std::string text;
    for (uint64_t k : places) {
        text += (text.empty() ? "" : ";") + std::to_string(static_cast<int32_t>(k >> 32)) + "," +
                std::to_string(static_cast<int32_t>(k & 0xffffffffu));
    }
    async_io::IniWrite(section.c_str(), "VisitedAt", text.c_str(), path.c_str());
    std::string summons;
    for (const auto& s : summon_tracker::sites)
        if (g_summonsDone.count(PlaceKey(s.x,s.z)))
            summons += (summons.empty() ? "" : ";") + std::to_string(s.x) + "," + std::to_string(s.z);
    async_io::IniWrite(section.c_str(), "SummonsAt", summons.c_str(), path.c_str());
    std::vector<uint64_t> done(g_donePlaces.begin(), g_donePlaces.end());
    std::sort(done.begin(), done.end());
    text.clear();
    for (uint64_t k : done) {
        text += (text.empty() ? "" : ";") + std::to_string(static_cast<int32_t>(k >> 32)) + "," +
                std::to_string(static_cast<int32_t>(k & 0xffffffffu));
    }
    async_io::IniWrite(section.c_str(), "DoneAt", text.c_str(), path.c_str());
    std::vector<uint64_t> notDone(g_notDonePlaces.begin(), g_notDonePlaces.end());
    std::sort(notDone.begin(), notDone.end());
    text.clear();
    for (uint64_t k : notDone) {
        text += (text.empty() ? "" : ";") + std::to_string(static_cast<int32_t>(k >> 32)) + "," +
                std::to_string(static_cast<int32_t>(k & 0xffffffffu));
    }
    async_io::IniWrite(section.c_str(), "NotDoneAt", text.c_str(), path.c_str());
}

// Marks the place at (x, z) done by hand, or clears the mark; false while the character isn't known yet
bool TogglePlaceDone(int32_t x, int32_t z, bool nativeDone, bool& nowDone) {
    if (g_bossCharacter.empty()) return false;
    const uint64_t k = PlaceKey(x, z);
    NoteMarkStep(5, k, g_donePlaces.count(k)!=0, g_notDonePlaces.count(k)!=0);
    const bool automatic = nativeDone || SanctumVisitedRaw(static_cast<float>(x), static_cast<float>(z));
    nowDone = tracking::TogglePlace(g_donePlaces, g_notDonePlaces, k, automatic);
    SaveManualBosses();
    return true;
}

// The spot of a kind (boss, unique item, lore note) at (x, z, top y), or -1. A boss can share its place with the item
// it drops.
int KnowledgeSpotAt(bool (*isKind)(size_t), int x, int z, int y) {
    for (size_t s = 0; s < kKnowledgeSpotCount; ++s) {
        const size_t i = kKnowledgeFirstDeposit + s;
        const OreDeposit& d = kOreDeposits[i];
        if (d.x == x && d.z == z && d.topY == y && isKind(i)) return static_cast<int>(s);
    }
    return -1;
}

// Once a second: loads the marks when the local character's name is first known (or changes).
void UpdateManualBosses(uint8_t* client) {
    if (!client) return;
    uint8_t* players = (M.players ? *reinterpret_cast<uint8_t**>(client + M.playerList) : nullptr);
    const uint64_t count = (M.players ? *reinterpret_cast<uint64_t*>(client + M.playerCount) : 0);
    const uint32_t localId = *reinterpret_cast<uint32_t*>(client + M.uiPlayerId);
    if (!players || count == 0 || count > 64 || localId == 0) return;
    std::string name;
    for (uint64_t i = 0; i < count && name.empty(); ++i) {
        const uint8_t* p = players + i * 0x240;
        if (*reinterpret_cast<const uint32_t*>(p) != localId) continue;
        const char* ptr = *reinterpret_cast<const char* const*>(p + 0xc0);
        const size_t len = *reinterpret_cast<const size_t*>(p + 0xc8);
        if (ptr && len > 0 && len <= 48) name.assign(ptr, len);
    }
    // Section names can't hold ] or line breaks
    for (char& c : name) {
        if (c == '[' || c == ']' || c == '\r' || c == '\n' || c == '=') c = '_';
    }
    if (name.empty() || name == g_bossCharacter) return;
    g_bossCharacter = name;
    g_markUndo.clear();
    g_markRedo.clear();
    async_io::Flush(); // the writer's queue on disk before reading
    const std::string path = greeneye::SavePath("defeated_bosses.ini");
    const std::string section = "Character_" + name;
    g_equipmentMarks.overrides.clear();
    const auto loadEquipment = [&](const EquipmentItem& gear) {
        const auto key = "Equipment_" + std::to_string(gear.item);
        const auto value = GetPrivateProfileIntA(section.c_str(), key.c_str(), 2, path.c_str());
        if (value <= 1) g_equipmentMarks.overrides[gear.item] = static_cast<int>(value);
    };
    for (const auto& gear : kEquipmentItems) loadEquipment(gear);
    for (const auto& gear : kBuildingBlocks) loadEquipment(gear);
    bool legacy = false;
    auto load = [&](const char* key, const char* legacyKey, bool (*isKind)(size_t), std::unordered_set<uint16_t>& set) {
        set.clear();
        std::vector<char> text(32768);
        GetPrivateProfileStringA(section.c_str(), key, "\x01", text.data(), static_cast<DWORD>(text.size()), path.c_str());
        const bool old = text[0] == '\x01';
        if (old) {
            GetPrivateProfileStringA(section.c_str(), legacyKey, "", text.data(), static_cast<DWORD>(text.size()), path.c_str());
            legacy = legacy || text[0] != 0;
        }
        for (const char* t = text.data(); *t;) {
            int s = -1;
            if (old) {
                const int i = std::atoi(t);
                if (i >= 0 && static_cast<size_t>(i) < kLegacyKnowledgeSpotCount) {
                    const int16_t* p = kLegacyKnowledgeSpots[i];
                    s = KnowledgeSpotAt(isKind, p[0], p[1], p[2]);
                }
            } else {
                int x = 0, z = 0, y = 0;
                if (sscanf_s(t, "%d,%d,%d", &x, &z, &y) == 3) s = KnowledgeSpotAt(isKind, x, z, y);
            }
            if (s >= 0) set.insert(static_cast<uint16_t>(s));
            while (*t && *t != ';') ++t;
            if (*t == ';') ++t;
        }
    };
    load("BossesAt", "Bosses", IsBossSpot, g_manualBosses);
    load("NotBeatenAt", "NotBeaten", IsBossSpot, g_notBeatenBosses);
    load("UniqueFoundAt", "UniqueFound", IsUniqueSpot, g_uniqueFound);
    load("UniqueNotFoundAt", "UniqueNotFound", IsUniqueSpot, g_uniqueNotFound);
    load("LoreReadAt", "LoreRead", IsLoreSpot, g_loreRead);
    load("LoreUnreadAt", "LoreUnread", IsLoreSpot, g_loreUnread);
    auto loadPlaces = [&](const char* key, std::unordered_set<uint64_t>& set) {
        set.clear();
        std::vector<char> text(32768);
        GetPrivateProfileStringA(section.c_str(), key, "", text.data(), static_cast<DWORD>(text.size()), path.c_str());
        for (const char* t = text.data(); *t;) {
            int x = 0, z = 0;
            if (sscanf_s(t, "%d,%d", &x, &z) == 2) set.insert(PlaceKey(x, z));
            while (*t && *t != ';') ++t;
            if (*t == ';') ++t;
        }
    };
    loadPlaces("VisitedAt", g_visitedPlaces);
    loadPlaces("DoneAt", g_donePlaces);
    loadPlaces("SummonsAt", g_summonsDone);
    g_summonTracker.reset();
    loadPlaces("NotDoneAt", g_notDonePlaces);
    pins_found::Load(section.c_str(), path.c_str());
    if (legacy) SaveManualBosses();
    if (g_log)
        g_log("Bosses: character %s, %zu marked defeated by hand, %zu not beaten by hand, %zu unique items found by hand, "
              "%zu lore notes read and %zu unread by hand",
              name.c_str(), g_manualBosses.size(), g_notBeatenBosses.size(), g_uniqueFound.size(), g_loreRead.size(),
              g_loreUnread.size());
}

// What the game's own knowledge says: a lore note read / a boss defeated (false while untracked).
bool KnowledgeDoneInGame(size_t d) {
    if (!IsKnowledgeDeposit(d) || !g_knowledgeValid) return false;
    const uint32_t id = kKnowledgeSpots[d - kKnowledgeFirstDeposit].knowledge;
    return id != 0 && g_knownKnowledge.count(id) != 0;
}

// The game's answer, or for a boss the character's mark by hand when there is one. A unique item is found once the
// character has picked it up (the game keeps every item ever picked up as knowledge under the item's id: one an enemy
// dropped, or a loot mod took, too; reported by FWSWBN), once its chest is looted, or once marked found by hand.
// A Pearl spot's clam (kClamFirst on; make_clam_chests.py writes the clams in the Pearl spots' order), or
// kTotalChestCount for any other spot
size_t ClamOfDeposit(size_t d) {
    static size_t first = kOreDepositCount;
    if (first == kOreDepositCount) {
        for (size_t i = 0; i < kOreDepositCount; ++i)
            if (kOreDeposits[i].ore == kLateMaterialsFirst) {
                first = i;
                break;
            }
    }
    if (d < first || d >= first + kClamCount || kOreDeposits[d].ore != kLateMaterialsFirst) return kTotalChestCount;
    return kClamFirst + (d - first);
}

bool KnowledgeDone(size_t d) {
    if (d < kOreDepositCount && kOreDeposits[d].ore == kSummonsFirst)
        return g_summonsDone.count(PlaceKey(kOreDeposits[d].x,kOreDeposits[d].z)) != 0;
    // A Pearl spot: its clam, like a chest: the check mark once it has been looted
    if (const size_t clam = ClamOfDeposit(d); clam < kTotalChestCount)
        return g_chestLootStates[clam].everLooted || g_chestLootStates[clam].looted;
    if (IsUniqueSpot(d)) {
        const size_t i = d - kKnowledgeFirstDeposit;
        const int manual = g_equipmentMarks.resolve(kKnowledgeSpots[i].knowledge, -1);
        if (manual >= 0) return manual == 1;
        if (g_uniqueNotFound.count(static_cast<uint16_t>(i))) return false;
        if (KnowledgeDoneInGame(d)) return true;
        const uint16_t chest = kKnowledgeChest[i];
        if (chest < kTotalChestCount) return g_chestLootStates[chest].everLooted;
        return g_uniqueFound.count(static_cast<uint16_t>(i)) != 0;
    }
    if (IsBossSpot(d)) {
        const auto s = static_cast<uint16_t>(d - kKnowledgeFirstDeposit);
        if (g_manualBosses.count(s)) return true;
        if (g_notBeatenBosses.count(s)) return false;
    }
    if (IsLoreSpot(d)) {
        const auto s = static_cast<uint16_t>(d - kKnowledgeFirstDeposit);
        if (g_loreRead.count(s)) return true;
        if (g_loreUnread.count(s)) return false;
    }
    return KnowledgeDoneInGame(d);
}

// A beaten boss keeps its check mark, but is grayed (or hidden) only while it is dead: from a kill the mod sees (the
// game's knowledge turning beaten, or Ctrl + left click) until its scene chunk resets and the boss is back, the same
// rule as a looted chest's (UpdateSceneChunks). Bosses are the world's, so the timers are saved per world in
// looted_chests.ini: Bosses = spot:seconds the timer has run.
std::unordered_map<uint16_t, double> g_bossDead;

bool BossDeadNow(size_t d) {
    return IsBossSpot(d) && g_bossDead.count(static_cast<uint16_t>(d - kKnowledgeFirstDeposit)) != 0;
}

tracking::Field CompletionGroup(size_t ore) {
    using namespace tracking;
    if (ore==kSummonsFirst) return Stones;
    if (ore==kBossesFirst) return Bosses;
    if (ore==kLoreFirst) return Lore;
    if (ore==kSoulsFirst) return Souls;
    if (ore==kCosmeticFirst) return Cosmetics;
    if (ore==kUniqueFirst+2) return Collectibles;
    if (ore==kLateMaterialsFirst) return Chests;
    return Equipment;
}
int CompletionMode(size_t d) { // (Pins: FOUND shows what is done: Hide would take it away again)
    const int mode = tracking::value[CompletionGroup(kOreDeposits[d].ore)];
    return g_pinRevealMode == PinRevealMode::FoundOnly && mode == tracking::Hide ? tracking::Show : mode;
}

// Completion history survives a reset. Only an active mark affects Hide/Gray and Glow.
bool KnowledgeGrayed(size_t d) {
    if (d>=kOreDepositCount) return false;
    const auto& dep=kOreDeposits[d];
    if (dep.ore==kSummonsFirst)
        return tracking::Active(KnowledgeDone(d),g_stoneTimers.count(PlaceKey(dep.x,dep.z))!=0,tracking::value[tracking::StoneMinutes]);
    if (const size_t clam=ClamOfDeposit(d); clam<kTotalChestCount) return IsChestCurrentlyCleared(clam);
    if (IsBossSpot(d)) return tracking::Active(KnowledgeDone(d),BossDeadNow(d),tracking::value[tracking::BossMinutes]);
    return KnowledgeDone(d);
}
bool HiddenSpot(size_t d) { return d<kOreDepositCount && CompletionMode(d)==tracking::Hide && KnowledgeGrayed(d); }
bool SpotCheck(size_t d,bool active) {
    if (!KnowledgeDone(d)) return false;
    const auto group=CompletionGroup(kOreDeposits[d].ore);
    if (group>tracking::Stones) return true;
    return tracking::Checked(true,active,tracking::value[tracking::KeepChest+group]);
}

std::string BossTimersText() {
    std::string text;
    char buf[32];
    for (const auto& [s, secs] : g_bossDead) {
        std::snprintf(buf, sizeof(buf), "%s%u:%d", text.empty() ? "" : ";", s, static_cast<int>(secs));
        text += buf;
    }
    return text;
}

void LoadBossTimers(const char* text) {
    g_bossDead.clear();
    unsigned s = 0;
    int secs = 0, used = 0;
    while (*text && sscanf_s(text, "%u:%d%n", &s, &secs, &used) == 2) {
        if (s < kKnowledgeSpotCount && IsBossSpot(kKnowledgeFirstDeposit + s))
            g_bossDead[static_cast<uint16_t>(s)] = std::max(0, secs);
        text += used;
        if (*text == ';') ++text;
    }
}

// Once a second: a boss the game's knowledge now has as beaten, that it didn't a second ago, was just killed, if the
// player is at it. Knowledge that swaps wholesale (another character or world loaded: the character's name follows a
// moment later) only starts the comparison over.
void NoteBossKills(uint8_t* client) {
    static std::vector<uint8_t> was;
    static std::string wasCharacter, wasWorld;
    static size_t wasKnown = 0;
    if (!g_knowledgeValid || g_bossCharacter.empty() || g_lootSection.empty()) {
        was.clear();
        return;
    }
    const size_t known = g_knownKnowledge.size();
    const bool fresh = was.size() != kKnowledgeSpotCount || wasCharacter != g_bossCharacter || wasWorld != g_lootSection ||
                       known > wasKnown + 5 || known + 5 < wasKnown;
    wasKnown = known;
    if (fresh) {
        was.assign(kKnowledgeSpotCount, 0);
        wasCharacter = g_bossCharacter;
        wasWorld = g_lootSection;
    }
    float px = 0.0f, pz = 0.0f;
    const bool havePos = GetHudPlayerWorldPos(client, px, pz);
    for (size_t i = 0; i < kKnowledgeSpotCount; ++i) {
        const size_t d = kKnowledgeFirstDeposit + i;
        if (!IsBossSpot(d)) continue;
        const bool beaten = KnowledgeDoneInGame(d);
        const float dx = kOreDeposits[d].x - px, dz = kOreDeposits[d].z - pz;
        const bool atBoss = havePos && dx * dx + dz * dz <= 200.0f * 200.0f; // an arena's size, with room
        if (beaten && !was[i] && !fresh && atBoss) {
            g_bossDead[static_cast<uint16_t>(i)] = 0.0;
            g_lootSaveDirty = true;
            if (g_log) g_log("Bosses: boss spot %zu beaten; grayed until it comes back", i);
        }
        was[i] = beaten;
    }
}

// Bosses as they live (reported by GARONNN): the game records only a boss's first kill, and none for 13 of the 25, so a
// boss beaten again after it came back stayed bright until marked by hand. The client holds the entities near the
// player (built_water.inl). Its health bar stays on the server, but a boss entity carries its music (BossMusicTag: one of
// the bosses' sound GUIDs, kBossMusic in ore_deposits.h); the one within 100 m of a boss spot is that spot's boss. A
// boss seen alive at its spot that is gone while the player is still there was killed: grayed, checked and timed like
// a kill the game reports. One seen alive while its timer runs came back. The Fell Critter Queens and the Fog Predator
// have no music: not seen.
bool LocalPlayerY(uint8_t* client, float& y);
namespace creature_live { // creature_live.inl, below
bool RecordDead(int ri, uint8_t* rec);
bool RecordHealth(int ri, uint8_t* rec, uint32_t& health, uint32_t& most);
} // namespace creature_live

namespace boss_live {

struct RegistryTypes {
    void* registry = nullptr;
    uint16_t position = 0, music = 0;
};
RegistryTypes g_types[kMaxWaterRegistries];

bool IsBossMusic(const uint8_t* c, uint16_t size) {
    if (!c || size != 16) return false;
    for (size_t i = 0; i < kBossMusicCount; ++i) {
        if (std::memcmp(c, kBossMusic[i], 16) == 0) return true;
    }
    return false;
}

// The position type (most common plausible one) and the music type (a boss's music GUID) of a registry. The search
// for the music reads every component of the entities within 150 m of (px, pz): at most every 5 s while it finds
// none (a full pass over a busy registry took up to 12 ms).
bool DetectTypes(uint8_t* reg, RegistryTypes& t, float px, float pz) {
    if (t.registry != reg) t = RegistryTypes{reg, 0, 0};
    if (!t.position) {
        int counts[kEcsTypeBits]{};
        int sampled = 0;
        ForEachEcsEntity(reg, [&](uint8_t* rec) {
            if (sampled >= 3000) return;
            ++sampled;
            const auto* bits = *reinterpret_cast<const uint64_t**>(rec + 0x18);
            for (int ty = 0; ty < kEcsTypeBits; ++ty) {
                if (!(bits[ty >> 6] >> (ty & 63) & 1)) continue;
                float p[3];
                if (EcsPosition(rec, static_cast<uint16_t>(ty), p) && PlausibleWorldPos(p)) ++counts[ty];
            }
        });
        int best = 0;
        for (int ty = 1; ty < kEcsTypeBits; ++ty) {
            if (counts[ty] > counts[best]) best = ty;
        }
        if (counts[best] < 100) return false;
        t.position = static_cast<uint16_t>(best);
    }
    if (!t.music) {
        static uint64_t nextTry = 0;
        const uint64_t now = GetTickCount64();
        if (now < nextTry) return false;
        nextTry = now + 5000ULL;
        ForEachEcsEntity(reg, [&](uint8_t* rec) {
            if (t.music) return;
            float p[3];
            if (!EcsPosition(rec, t.position, p) || (p[0] - px) * (p[0] - px) + (p[2] - pz) * (p[2] - pz) > 150.0f * 150.0f)
                return;
            const auto* bits = *reinterpret_cast<const uint64_t**>(rec + 0x18);
            for (int ty = 0; ty < kEcsTypeBits; ++ty) {
                if (!(bits[ty >> 6] >> (ty & 63) & 1) || ty == t.position) continue;
                uint16_t size = 0;
                const uint8_t* c = EcsComponent(rec, static_cast<uint16_t>(ty), &size);
                if (IsBossMusic(c, size)) {
                    t.music = static_cast<uint16_t>(ty);
                    return;
                }
            }
        });
        if (!t.music) return false; // no boss loaded yet
        if (g_log) g_log("Bosses: registry %p, boss music type %u, position type %u", reg, t.music, t.position);
    }
    return true;
}

struct LiveBoss {
    float x, y, z;
    int registry;
    uint32_t entity, slot; // (slot: its place in the registry's entity map, to read it again)
    bool dead = false, tells = false; // its record reads dead; it has a health value
    uint32_t health = 0, most = 0;
};

void ReadState(LiveBoss& b, uint8_t* rec) {
    b.tells = creature_live::RecordHealth(b.registry, rec, b.health, b.most);
    b.dead = creature_live::RecordDead(b.registry, rec);
}

bool ScanInner(std::vector<LiveBoss>& out, float px, float pz) {
    bool any = false;
    for (int i = 0; i < kMaxWaterRegistries; ++i) {
        auto* reg = static_cast<uint8_t*>(g_waterRegistries[i].load(std::memory_order_relaxed));
        if (!reg) continue;
        RegistryTypes& t = g_types[i];
        if (!DetectTypes(reg, t, px, pz)) continue;
        any = true;
        ForEachEcsEntity(reg, [&](uint8_t* rec, uint32_t id, uint32_t slot) {
            uint16_t size = 0;
            const uint8_t* c = EcsComponent(rec, t.music, &size);
            float p[3];
            if (!IsBossMusic(c, size) || !EcsPosition(rec, t.position, p) || !PlausibleWorldPos(p) || out.size() >= 64) return;
            LiveBoss b{p[0], p[1], p[2], i, id, slot};
            ReadState(b, rec);
            out.push_back(b);
        });
    }
    return any;
}

// Does the record of a boss seen alive read dead by now? (Its music may be gone from it then: read by its entity.)
bool DeadNow(const LiveBoss& b) {
    __try {
        auto* reg = static_cast<uint8_t*>(g_waterRegistries[b.registry].load(std::memory_order_relaxed));
        if (!reg) return false;
        const uint8_t* map = reg + 0x148;
        auto* used = *reinterpret_cast<uint64_t* const*>(map + 0x08);
        auto* ids = *reinterpret_cast<uint32_t* const*>(map + 0x28);
        auto* records = *reinterpret_cast<uint8_t***>(reg + 0x188);
        if (!used || !ids || !records || b.slot >= *reinterpret_cast<const uint64_t*>(map + 0x10)) return false;
        if (!(used[b.slot >> 6] >> (b.slot & 63) & 1) || ids[b.slot] != b.entity || !records[b.slot]) return false;
        return creature_live::RecordDead(b.registry, records[b.slot]);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool Scan(std::vector<LiveBoss>& out, float px, float pz) {
    __try {
        return ScanInner(out, px, pz);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        out.clear();
        return false;
    }
}

// The bosses of a spot seen alive near the player (boss_watch.h decides what has become of them)
struct Watched {
    boss_watch::Watch watch;
    std::vector<LiveBoss> bosses; // as last seen alive
    bool away = false;            // out of sight since (for the log)
};

// Once a second in a world; the records of the bosses seen alive ten times a second.
void Update(uint8_t* client) {
    static uint64_t last = 0, lastPeek = 0;
    static std::unordered_map<uint16_t, Watched> watched;
    const uint64_t now = GetTickCount64();
    if (g_bossCharacter.empty() || g_lootSection.empty()) return watched.clear();
    if (!watched.empty() && now - lastPeek >= 100ULL) {
        lastPeek = now;
        for (auto& [spot, w] : watched)
            for (const LiveBoss& b : w.bosses)
                if (DeadNow(b)) w.watch.dead();
    }
    if (now - last < 1000ULL) return;
    last = now;
    float px = 0.0f, pz = 0.0f;
    if (!GetHudPlayerWorldPos(client, px, pz)) return;
    // Only with a boss spot within reach: the scan reads every entity
    bool nearBoss = false;
    for (size_t s = 0; s < kKnowledgeSpotCount && !nearBoss; ++s) {
        const OreDeposit& dep = kOreDeposits[kKnowledgeFirstDeposit + s];
        nearBoss = IsBossSpot(kKnowledgeFirstDeposit + s) &&
               (dep.x - px) * (dep.x - px) + (dep.z - pz) * (dep.z - pz) <= 150.0f * 150.0f;
    }
    if (!nearBoss) return watched.clear();
    std::vector<LiveBoss> live;
    if (!Scan(live, px, pz)) {
        // Near a boss spot without the health bar type: what the registries hold (once a minute)
        static uint64_t lastWhy = 0;
        if (g_log && now - lastWhy >= 60000ULL) {
            lastWhy = now;
            for (int i = 0; i < kMaxWaterRegistries; ++i) {
                if (void* reg = g_waterRegistries[i].load(std::memory_order_relaxed))
                    g_log("Bosses: near a boss spot, no boss music found yet in registry %p (position type %u)", reg,
                          g_types[i].position);
            }
        }
        return;
    }
    // Each live boss is one spot's: of the spots within 100 m of it on the map (a boss roams its arena; a flying one may be
    // far over it), the nearest counting height. Two spots close together on the map, such as Engine Chambers' Ancient
    // S.P.D.R. Construct at 1116 m and the BigFoot camp under it at 923 m, would otherwise each count the other's boss as
    // theirs and never see their own killed.
    float py = 0.0f;
    const bool haveY = LocalPlayerY(client, py);
    std::vector<int> owner(live.size(), -1);
    for (size_t b = 0; b < live.size(); ++b) {
        float best = 1e30f;
        for (size_t s = 0; s < kKnowledgeSpotCount; ++s) {
            const size_t d = kKnowledgeFirstDeposit + s;
            if (!IsBossSpot(d)) continue;
            const OreDeposit& dep = kOreDeposits[d];
            const float bx = live[b].x - dep.x, by = live[b].y - dep.topY, bz = live[b].z - dep.z;
            if (bx * bx + bz * bz > 100.0f * 100.0f) continue;
            const float d2 = bx * bx + by * by + bz * bz;
            if (d2 < best) {
                best = d2;
                owner[b] = static_cast<int>(s);
            }
        }
    }
    for (size_t s = 0; s < kKnowledgeSpotCount; ++s) {
        const size_t d = kKnowledgeFirstDeposit + s;
        if (!IsBossSpot(d)) continue;
        const OreDeposit& dep = kOreDeposits[d];
        const float dist2 = (dep.x - px) * (dep.x - px) + (dep.z - pz) * (dep.z - pz);
        const auto spot = static_cast<uint16_t>(s);
        if (dist2 > 150.0f * 150.0f) {
            watched.erase(spot);
            continue;
        }
        const auto known = watched.find(spot);
        boss_watch::Look look;
        std::vector<LiveBoss> alive;
        for (size_t b = 0; b < live.size(); ++b)
            if (owner[b] == static_cast<int>(s) && !live[b].dead) alive.push_back(live[b]);
        if (alive.empty() && known == watched.end()) continue;
        Watched& w = known != watched.end() ? known->second : watched[spot];
        if (!alive.empty()) w.bosses = std::move(alive), look.alive = true;
        look.metres = 1e9f;
        for (const LiveBoss& b : w.bosses) {
            look.tells = look.tells || b.tells;
            look.metres = std::min(look.metres, std::hypot(b.x - px, haveY ? b.y - py : 0.0f, b.z - pz));
        }
        const auto result = w.watch.look(look);
        if (result == boss_watch::Result::Alive) {
            const LiveBoss& b = w.bosses.front();
            if (g_log) g_log("Bosses: boss spot %zu is here alive, %.0f m away (health %u of %u%s)", s, look.metres, b.health, b.most, look.tells ? "" : ": not known");
            if (BossDeadNow(d)) {
                g_bossDead.erase(spot);
                g_lootSaveDirty = true;
                if (g_log) g_log("Bosses: boss spot %zu is alive again", s);
            }
        }
        const bool away = !look.alive && !w.watch.died && !w.watch.gone && result == boss_watch::Result::Nothing;
        if (away && !w.away && g_log) g_log("Bosses: boss spot %zu is out of sight, last seen %.0f m away; not killed", s, look.metres);
        w.away = away;
        if (result != boss_watch::Result::Killed) continue;
        watched.erase(spot);
        g_bossDead[spot] = 0.0;
        g_lootSaveDirty = true;
        if (!KnowledgeDone(d)) {
            g_notBeatenBosses.erase(spot);
            if (!KnowledgeDoneInGame(d)) g_manualBosses.insert(spot);
            SaveManualBosses();
        }
        if (g_log) g_log("Bosses: boss spot %zu killed (seen alive, then dead); grayed until it comes back", s);
    }
}

} // namespace boss_live

// Once a second: the places the game still has as undiscovered (Hidden or only a Hint) within 50 m of the player become
// visited places. Only places: the game has no such rule (a place is discovered by its own knowledge queries), so
// rumors, quests, Ancient Spires and Fast Travel points are left out (reported by GARONNN).
void NoteVisitedPlaces(uint8_t* client) {
    static uint64_t last = 0;
    const uint64_t now = GetTickCount64();
    if (now - last < 1000ULL || g_bossCharacter.empty()) return;
    last = now;
    float px = 0.0f, pz = 0.0f;
    if (!client || !GetHudPlayerWorldPos(client, px, pz)) return;
    bool added = false;
    __try {
        const size_t kArrays[4] = {M.markerArrays[0], M.markerArrays[1], M.markerArrays[2], M.markerArrays[3]};
        for (size_t at : kArrays) {
            uint8_t* base = *reinterpret_cast<uint8_t**>(client + at);
            const uint64_t count = *reinterpret_cast<uint64_t*>(client + at + 8);
            if (!base || count > 10000) continue;
            for (uint64_t i = 0; i < count; ++i) {
                const uint8_t* m = base + i * 0xA0;
                if (!MarkerNotDiscovered(m[0x35]) || (*reinterpret_cast<const uint32_t*>(m) & 0xFFFF0000u) == kChestMarkerUidPrefix) continue;
                const uint32_t orig = GetMarkerOrigTypeHash(m);
                if (orig == 0u || orig == 0xafce0c5fu || orig == 0x454e24f2u || orig == 0x8ba7c122u || orig == 0xa17072beu ||
                    orig == 0x98b2d65du || orig == 0x1095684eu || orig == kLockedFastTravelTypeHash || orig == 0x813080bcu)
                    continue;
                const int32_t x = *reinterpret_cast<const int32_t*>(m + 0x14), z = *reinterpret_cast<const int32_t*>(m + 0x24);
                const float dx = static_cast<float>(x) - px, dz = static_cast<float>(z) - pz;
                if (dx * dx + dz * dz > 50.0f * 50.0f) continue;
                added = g_visitedPlaces.insert(PlaceKey(x, z)).second || added;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    if (added) {
        SaveManualBosses();
        if (g_log) g_log("Places: %zu visited that the game has as undiscovered", g_visitedPlaces.size());
    }
}

// The dead bosses' timers: like a looted chest's, they run while the boss's scene chunk is unloaded and it is outside
// every build zone. allAway: time while everyone was away (the chunks were all unloaded).
void AdvanceBossTimers(double dtSec, const BuildZoneBox* zones, size_t numZones, bool allAway) {
    for (const auto& site:summon_tracker::sites) {
        auto it=g_stoneTimers.find(PlaceKey(site.x,site.z));
        if (it==g_stoneTimers.end()) continue;
        bool blocked=!allAway && SceneChunkLoadedAt(float(site.x),float(site.z));
        for (size_t z=0;z<numZones && !blocked;++z)
            blocked=site.x>=zones[z].minX && site.x<=zones[z].maxX && site.z>=zones[z].minZ && site.z<=zones[z].maxZ;
        if (tracking::Expired(it->second,dtSec,blocked,tracking::value[tracking::StoneMinutes])) {
            g_stoneTimers.erase(it);
            g_lootSaveDirty=true;
        }
    }
    for (auto it = g_bossDead.begin(); it != g_bossDead.end();) {
        const OreDeposit& dep = kOreDeposits[kKnowledgeFirstDeposit + it->first];
        bool inZone = false;
        for (size_t z = 0; z < numZones && !inZone; ++z)
            inZone = dep.x >= zones[z].minX && dep.x <= zones[z].maxX && dep.z >= zones[z].minZ && dep.z <= zones[z].maxZ;
        const bool blocked=inZone || (!allAway && SceneChunkLoadedAt(dep.x,dep.z));
        if (!tracking::Expired(it->second,dtSec,blocked,tracking::value[tracking::BossMinutes])) {
            ++it;
            continue;
        }
        if (g_log) g_log("Bosses: boss spot %u came back", it->first);
        it = g_bossDead.erase(it);
        g_lootSaveDirty = true;
    }
}

// A unique item stands on its chest's spot, and one in a boss's chest on the boss's spot. While the other icon shows
// too they are drawn apart so either can be hovered and clicked: the item half an icon to the right (+1), a boss half
// an icon to the left (-1); a chest marker stays put. 0: drawn where it is.
int StackSide(size_t d) {
    static int16_t bossPartner[kKnowledgeSpotCount];
    static bool built = false;
    if (!built) {
        for (auto& p : bossPartner) p = -1;
        for (size_t b = 0; b < kKnowledgeSpotCount; ++b) {
            if (!IsBossSpot(kKnowledgeFirstDeposit + b)) continue;
            const OreDeposit& boss = kOreDeposits[kKnowledgeFirstDeposit + b];
            for (size_t u = 0; u < kKnowledgeSpotCount; ++u) {
                const OreDeposit& item = kOreDeposits[kKnowledgeFirstDeposit + u];
                if (!IsUniqueSpot(kKnowledgeFirstDeposit + u) || std::abs(item.x - boss.x) > 10 ||
                    std::abs(item.z - boss.z) > 10)
                    continue;
                bossPartner[b] = static_cast<int16_t>(u);
                bossPartner[u] = static_cast<int16_t>(b);
            }
        }
        built = true;
    }
    if (!IsKnowledgeDeposit(d)) return 0;
    const size_t i = d - kKnowledgeFirstDeposit;
    bool partnerShown = false;
    if (bossPartner[i] >= 0) {
        const size_t other = kKnowledgeFirstDeposit + static_cast<size_t>(bossPartner[i]);
        partnerShown = g_oreEnabled[kOreDeposits[other].ore] && !(HiddenSpot(other));
    }
    if (IsUniqueSpot(d) && kKnowledgeChest[i] < kTotalChestCount)
        partnerShown = partnerShown || ChestRowEnabled(kKnowledgeChest[i]);
    // The game's lore "?" within 8 m: the icon steps aside so the "?" stays readable (reported by GARONNN)
    if (!partnerShown) {
        const OreDeposit& dep = kOreDeposits[d];
        for (const auto& r : g_rumorSpots)
            if (std::abs(r.first - dep.x) <= 8 && std::abs(r.second - dep.z) <= 8) {
                partnerShown = true;
                break;
            }
    }
    if (!partnerShown) return 0;
    return IsBossSpot(d) ? -1 : 1;
}

// A shown unique item as close to (wx, wz) as distSq or closer: the Ctrl + click is for it, not for a boss next to it.
bool UniqueSpotCloser(float wx, float wz, float distSq, float shiftMeters) {
    for (size_t i = 0; i < kKnowledgeSpotCount; ++i) {
        const size_t d = kKnowledgeFirstDeposit + i;
        if (!IsUniqueSpot(d) || !g_oreEnabled[kOreDeposits[d].ore]) continue;
        if (HiddenSpot(d)) continue; // hidden
        if (MarkClickSkipsSpot(kOreDeposits[d].x, kOreDeposits[d].topY, kOreDeposits[d].z)) continue;
        const float dx = kOreDeposits[d].x + StackSide(d) * shiftMeters - wx, dz = kOreDeposits[d].z - wz;
        if (dx * dx + dz * dz <= distSq) return true;
    }
    return false;
}

// Ctrl + left click near (wx, wz): flips the nearest shown boss between beaten and not beaten. A mark by hand is kept
// only where it differs from the game's own record. shiftMeters: how far a stacked icon is drawn aside (StackSide).
bool ToggleManualBossNear(float wx, float wz, float maxRadiusMeters, float shiftMeters) {
    if (g_bossCharacter.empty() || !g_oreEnabled[kBossesFirst]) return false;
    float best = maxRadiusMeters * maxRadiusMeters;
    size_t bestSpot = kKnowledgeSpotCount;
    for (size_t i = 0; i < kKnowledgeSpotCount; ++i) {
        const size_t d = kKnowledgeFirstDeposit + i;
        if (!IsBossSpot(d)) continue;
        if (HiddenSpot(d)) continue; // hidden
        if (MarkClickSkipsSpot(kOreDeposits[d].x, kOreDeposits[d].topY, kOreDeposits[d].z)) continue;
        const float dx = kOreDeposits[d].x + StackSide(d) * shiftMeters - wx, dz = kOreDeposits[d].z - wz;
        if (dx * dx + dz * dz < best) {
            best = dx * dx + dz * dz;
            bestSpot = i;
        }
    }
    if (bestSpot == kKnowledgeSpotCount || UniqueSpotCloser(wx, wz, best, shiftMeters)) return false;
    const auto s = static_cast<uint16_t>(bestSpot);
    const size_t d = kKnowledgeFirstDeposit + bestSpot;
    NoteMarkStep(1, s, g_manualBosses.count(s)!=0, g_notBeatenBosses.count(s)!=0,
                 g_bossDead.count(s) ? g_bossDead.at(s) : -1);
    // Steps: beaten (grayed, dead) -> came back (its check mark stays) -> never beaten -> beaten
    if (BossDeadNow(d) && tracking::value[tracking::BossMinutes]) {
        g_bossDead.erase(s);
        g_lootSaveDirty = true;
        AnnounceMarkState(KnowledgeSpotName(d), umm_lang::Str::MarkRespawned);
        if (g_log) g_log("Bosses: boss spot %u marked back by hand", s);
        return true;
    }
    const bool beaten = !KnowledgeDone(d);
    if (!beaten && g_bossDead.erase(s)) g_lootSaveDirty=true;
    g_manualBosses.erase(s);
    g_notBeatenBosses.erase(s);
    if (beaten != KnowledgeDoneInGame(d)) (beaten ? g_manualBosses : g_notBeatenBosses).insert(s);
    SaveManualBosses();
    if (beaten && !g_lootSection.empty()) {
        g_bossDead[s] = 0.0;
        g_lootSaveDirty = true;
    }
    AnnounceMark(KnowledgeSpotName(d), 2, beaten);
    if (g_log) g_log("Bosses: boss spot %u marked %s by hand", s, beaten ? "beaten" : "not beaten");
    return true;
}

// The journal owns the badge. A manual mark affects only the map, never the
// journal, chest respawn timer or another player's loot.
int EquipmentJournal(uint8_t* client, const EquipmentItem& gear) {
    // Multiple rumors can lead to one item. Check them before filtering so a
    // second rumor cannot bring a collected item back in Hide mode.
    int found = LoreRumorFound(client, gear.marker);
    const auto checkAliases = [&](const auto& entries) {
        for (const auto& other : entries)
            if (other.item == gear.item && other.marker != gear.marker)
                found = std::max(found, LoreRumorFound(client, other.marker));
    };
    if (found != 1) {
        if (gear.blockSource) checkAliases(kBuildingBlocks);
        else checkAliases(kEquipmentItems);
    }
    return found;
}

int EquipmentFound(uint8_t* client, const EquipmentItem& gear) {
    return g_equipmentMarks.resolve(gear.item, EquipmentJournal(client, gear));
}

bool ToggleEquipment(uint32_t marker) {
    const auto* gear = EquipmentFor(marker);
    auto* client = GetUiClient();
    if (!gear || !client || g_bossCharacter.empty()) return false;
    const int old=g_equipmentMarks.resolve(gear->item,-1);
    NoteMarkStep(6, gear->item, old==1, old==0);
    const int found = g_equipmentMarks.toggle(gear->item, EquipmentJournal(client, *gear));
    const auto section = "Character_" + g_bossCharacter;
    const auto key = "Equipment_" + std::to_string(gear->item);
    async_io::IniWrite(section.c_str(), key.c_str(),
                       g_equipmentMarks.overrides.count(gear->item) ? (found ? "1" : "0") : nullptr,
                       greeneye::SavePath("defeated_bosses.ini"));
    AnnounceMark(gear->name, 0, found != 0);
    g_chestLootDirty = true;
    return true;
}

bool MarkEquipment(uint32_t marker) {
    if (!ToggleEquipment(marker)) return false;
    return true;
}

// Ctrl + left click near (wx, wz): marks the nearest shown unique item found, or clears the mark. One in a tracked chest
// can be overridden independently of that chest's loot state.
bool ToggleUniqueFoundNear(float wx, float wz, float maxRadiusMeters, float shiftMeters) {
    if (g_bossCharacter.empty()) return false;
    float best = maxRadiusMeters * maxRadiusMeters;
    size_t bestSpot = kKnowledgeSpotCount;
    for (size_t i = 0; i < kKnowledgeSpotCount; ++i) {
        const size_t d = kKnowledgeFirstDeposit + i;
        if (!IsUniqueSpot(d) || !g_oreEnabled[kOreDeposits[d].ore]) continue;
        if (HiddenSpot(d)) continue; // hidden
        if (MarkClickSkipsSpot(kOreDeposits[d].x, kOreDeposits[d].topY, kOreDeposits[d].z)) continue;
        const float dx = kOreDeposits[d].x + StackSide(d) * shiftMeters - wx, dz = kOreDeposits[d].z - wz;
        if (dx * dx + dz * dz < best) {
            best = dx * dx + dz * dz;
            bestSpot = i;
        }
    }
    if (bestSpot == kKnowledgeSpotCount) return false;
    // The same item may also have a regular Unique Weapons / Equipment pin.
    const auto item = kKnowledgeSpots[bestSpot].knowledge;
    if (g_equipmentMarks.overrides.count(item)) {
        for (const auto& gear : kEquipmentItems)
            if (gear.item == item) return ToggleEquipment(gear.marker);
    }
    const auto s = static_cast<uint16_t>(bestSpot);
    NoteMarkStep(2, s, g_uniqueFound.count(s)!=0, g_uniqueNotFound.count(s)!=0);
    const auto d = kKnowledgeFirstDeposit + bestSpot;
    const bool found = !KnowledgeDone(d);
    g_uniqueFound.erase(s);
    g_uniqueNotFound.erase(s);
    // Compare with all automatic sources, including chest history. Changing a
    // collectible must never change or broadcast the linked chest's loot state.
    if (found != KnowledgeDone(d)) (found ? g_uniqueFound : g_uniqueNotFound).insert(s);
    SaveManualBosses();
    AnnounceMark(KnowledgeSpotName(kKnowledgeFirstDeposit + bestSpot), 0, found);
    if (g_log) g_log("Unique items: spot %u marked %s by hand", s, found ? "found" : "not found");
    return true;
}

// Ctrl + left click near (wx, wz): flips the nearest shown lore note between read and not read, unless a shown chest is
// closer (notes often lie by one: the click is then the chest's). A mark by hand is kept only where it differs from the
// game's own record, so a note read in game later needs none.
bool ToggleLoreReadNear(float wx, float wz, float maxRadiusMeters, float shiftMeters, float chestRadiusMeters) {
    if (g_bossCharacter.empty() || !g_oreEnabled[kLoreFirst]) return false;
    float best = maxRadiusMeters * maxRadiusMeters;
    size_t bestSpot = kKnowledgeSpotCount;
    for (size_t i = 0; i < kKnowledgeSpotCount; ++i) {
        const size_t d = kKnowledgeFirstDeposit + i;
        if (!IsLoreSpot(d)) continue;
        if (HiddenSpot(d)) continue; // hidden
        if (MarkClickSkipsSpot(kOreDeposits[d].x, kOreDeposits[d].topY, kOreDeposits[d].z)) continue;
        const float dx = kOreDeposits[d].x + StackSide(d) * shiftMeters - wx, dz = kOreDeposits[d].z - wz;
        if (dx * dx + dz * dz < best) {
            best = dx * dx + dz * dz;
            bestSpot = i;
        }
    }
    if (bestSpot == kKnowledgeSpotCount) return false;
    const float chestReach = std::min(best, chestRadiusMeters * chestRadiusMeters);
    for (size_t c = 0; c < kTotalChestCount; ++c) {
        if (!ChestRowEnabled(c) || (IsChestCurrentlyCleared(c) && LootedChestsMode() == 0) || MarkClickSkipsChest(c)) continue;
        const ChestSpawn& sp = kChestSpawns[c];
        const float dx = static_cast<float>(sp.px1) + static_cast<float>(sp.px0) / 65536.0f - wx;
        const float dz = static_cast<float>(sp.pz1) + static_cast<float>(sp.pz0) / 65536.0f - wz;
        if (dx * dx + dz * dz < chestReach) return false;
    }
    const auto s = static_cast<uint16_t>(bestSpot);
    const size_t d = kKnowledgeFirstDeposit + bestSpot;
    NoteMarkStep(3, s, g_loreRead.count(s)!=0, g_loreUnread.count(s)!=0);
    const bool read = !KnowledgeDone(d);
    g_loreRead.erase(s);
    g_loreUnread.erase(s);
    if (read != KnowledgeDoneInGame(d)) (read ? g_loreRead : g_loreUnread).insert(s);
    SaveManualBosses();
    AnnounceMark(KnowledgeSpotName(d), 1, read);
    if (g_log) g_log("Lore notes: spot %u marked %s by hand", s, read ? "read" : "not read");
    return true;
}

// A row whose markers Ctrl + click marks: chests, bosses, unique items, lore notes. Any other marker's click hides its row.
bool RowCanBeMarked(uint32_t rowHash) {
    if (rowHash == OreHash(kSummonsFirst)) return true;
    if (rowHash == kGoldChestTypeHash || rowHash == kSilverChestTypeHash || rowHash == kWoodChestTypeHash ||
        rowHash == kSpoilsTypeHash) return true;
    if (rowHash == OreHash(kLateMaterialsFirst)) return true; // Pearl: the clams are chests
    if (!IsOreHash(rowHash)) return false;
    for (size_t i = 0; i < kKnowledgeSpotCount; ++i) {
        const size_t d = kKnowledgeFirstDeposit + i;
        if (OreHash(kOreDeposits[d].ore) == rowHash && (IsBossSpot(d) || IsUniqueSpot(d) || IsLoreSpot(d))) return true;
    }
    return false;
}

// The note's or boss's own name (journal entry / health bar) in the game's language, else the row's name.
const char* KnowledgeSpotName(size_t d) {
    static char names[kKnowledgeSpotCount][96]{};
    static uint8_t state[kKnowledgeSpotCount]{}; // 0 not tried, 1 have it, 2 none
    static int builtFor = -1;
    const int lang = static_cast<int>(umm_lang::Current());
    if (builtFor != lang) {
        std::memset(state, 0, sizeof(state));
        builtFor = lang;
    }
    if (!IsKnowledgeDeposit(d)) return "";
    const size_t i = d - kKnowledgeFirstDeposit;
    if (state[i] == 0 && kKnowledgeSpots[i].nameLoca != 0u && GetUiClient()) {
        state[i] = ReadLocaText(kKnowledgeSpots[i].nameLoca, names[i], sizeof(names[i])) ? 1 : 2;
        // Item names can carry markup ("<lorename>Jezmina</lorename>'s Apotheosis"): drop the tags
        char* out = names[i];
        for (const char* in = names[i]; *in; ++in) {
            if (*in == '<') {
                const char* close = std::strchr(in, '>');
                if (close) {
                    in = close;
                    continue;
                }
            }
            *out++ = *in;
        }
        *out = 0;
    }
    return state[i] == 1 ? names[i] : OreName(kOreDeposits[d].ore);
}

// A row's count: for Lore Notes and Bosses the ones not read / defeated yet.
int KnowledgeRemaining(size_t ore) {
    int n = 0;
    for (size_t i = 0; i < kKnowledgeSpotCount; ++i) {
        const size_t d = kKnowledgeFirstDeposit + i;
        if (kOreDeposits[d].ore == ore && !KnowledgeDone(d) && !MissedSoul(d)) ++n;
    }
    return n;
}
