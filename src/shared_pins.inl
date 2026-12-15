// Shared custom pins (the user, 2026-11-25: "add markers that are shared between all users. Sync the adding and removing
// of them. They should also work on the dungeon maps"). The game's Custom Pins are the player's alone: placing or
// removing one is a local call on the client's MapMarkerRegistry (UI command 0x43, re/atlas/custom-pins.md), saved in
// the player's own save, never sent to the server. With Shared Pins on, a pin the player places on the World Map is
// told to the other players with the mod over the hidden chat channel (chat entry type 255, as the looted chests), and
// each of their mods places the same pin (icon, colour, name, spot) as a real custom pin of their own; removing it, by
// anyone, removes it everywhere. Pins placed before, or with Shared Pins off, stay private.
//
// Lines (at most hiddenchat's 160 bytes; the name is cut to fit), each with the sender's player id (UI client +0x20) so
// a player's own line relayed back is known as theirs:
//   "/ummp1 <from> A <time> <x> <y> <z> <type> <colour> <name>"  placed (time: Unix seconds, x y z in m, type hex)
//   "/ummp1 <from> R <time> <x> <y> <z> <type>"                   removed
//   "/ummp1 <from> H <digest>"   a player came in: those whose pins differ (digest: of every pin's key and last change)
//                                answer with what they know
// Players without the mod see each of these lines as an empty chat message (Radiance's lesson, Neocybermario
// 2026-11-22), so the mod stays quiet until it knows another player has it: one hello per world, sent only while
// another player is in it; pins (and looted chests) told only once another map mod has been heard in this world;
// a hello answered only when the asker's pins differ.
// A pin is known by its icon and spot (1.5 m round, 4 m up or down): the registry's ids differ per player. Each pin
// keeps the time of its last change and the newer change wins, so a removal is remembered (a pin removed while a player
// was away isn't brought back by them), and an older line answered with the newer state. Kept per world, by the
// looted chests' world name, in shared_pins.ini.
//
// On a dungeon map a new pin takes the map's level as its height (the game gives every pin y = 0, so in a vault the map
// hid it under its floors); placed on the overworld it keeps the game's 0.
// Included by map_key_panel.cpp, after the looted chests' chat code.
namespace shared_pins {

constexpr const char* kPrefix = "/ummp1 ";
constexpr size_t kPrefixLen = 7, kMaxLine = 160, kMaxPins = 400;

using AddFn = uint8_t* (*)(uint8_t* out, uint8_t* reg, const int64_t* pos, uint32_t type, uint8_t colour, const uint64_t* name);
using RemoveFn = void (*)(uint8_t* reg, uint32_t id);
AddFn g_origAdd = nullptr;
RemoveFn g_origRemove = nullptr;
int32_t g_chatAllowed = 0; // the game client's "text chat allowed" byte (common/hidden_chat.h): 0 unknown
bool g_enabled = true;     // Settings: Shared Pins ([MinimapV2] SharedPins)

struct Pin {
    float x = 0, y = 0, z = 0;
    uint32_t type = 0;
    uint8_t colour = 0;
    bool alive = true;
    int64_t time = 0;
    std::string name;
    uint64_t answeredTick = 0; // the last time an older line about it was answered
};
std::vector<Pin> g_pins;
std::string g_world;      // the world they belong to ("" none yet)
bool g_dirty = false, g_helloSent = false;
std::atomic<bool> g_peerHeard{false}; // another player with the map mod is in this world (heard from)
uint64_t g_worldSinceTick = 0;
uint32_t g_localId = 0;              // this player's id (UI client +0x20)
uint64_t g_lastSendTick = 0;
std::deque<std::string> g_outbox;

// What the hooks saw (game thread) and the chat lines received (network thread), handled on the UI thread
struct LocalEvent {
    bool added;
    Pin pin;
};
std::mutex g_lock;
std::vector<LocalEvent> g_localEvents;
std::vector<std::string> g_inbox;
std::atomic<int> g_applying{0};               // our own adds / removes running (not the player's)
std::atomic<uint64_t> g_mapFrameTick{0};       // the World Map's last frame: a pin placed then is the player's
std::atomic<bool> g_dungeonMapUp{false};
std::atomic<uint32_t> g_placedType{0};         // the type of a pin the player has just placed (the map shows its row)
std::atomic<float> g_dungeonMapY{0.0f};
float (*g_liftAt)(float x, float z, float y) = nullptr; // the dungeon map's floor height at a spot (else y)

int64_t Now() { return static_cast<int64_t>(std::time(nullptr)); }
float FromFixed(int64_t v) { return static_cast<float>(static_cast<double>(v) / 4294967296.0); }
int64_t ToFixed(float v) { return static_cast<int64_t>(static_cast<double>(v) * 4294967296.0); }
bool Same(const Pin& p, float x, float y, float z, uint32_t type) {
    return p.type == type && std::fabs(p.x - x) <= 1.5f && std::fabs(p.z - z) <= 1.5f && std::fabs(p.y - y) <= 4.0f;
}

std::string Path() { return greeneye::SavePath("shared_pins.ini"); }

// ---- the registry (reg = *(ecs + 0x3ed0), ecs = *(gameClient + 0x480af0))
uint8_t* Registry(uint8_t* gameClient) {
    if (!gameClient) return nullptr;
    __try {
        uint8_t* ecs = *reinterpret_cast<uint8_t**>(gameClient + (M.clientWorld + 0x1f0));
        return ecs ? *reinterpret_cast<uint8_t**>(ecs + 0x3ed0) : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}
// A record's pin; false when unreadable
bool ReadRecord(const uint8_t* rec, Pin& out) {
    __try {
        out.x = FromFixed(*reinterpret_cast<const int64_t*>(rec));
        out.y = FromFixed(*reinterpret_cast<const int64_t*>(rec + 8));
        out.z = FromFixed(*reinterpret_cast<const int64_t*>(rec + 0x10));
        out.colour = rec[0x18];
        out.type = *reinterpret_cast<const uint32_t*>(rec + 0x1c);
        const size_t len = std::min<size_t>(rec[0xa0], 0x80);
        char name[0x81]{};
        std::memcpy(name, rec + 0x20, len);
        out.name.assign(name, len);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// The record (list +0x80, next +0xb8) matching a pin; its id at +0xa8. Null: none.
const uint8_t* FindRecord(uint8_t* reg, float x, float y, float z, uint32_t type, uint32_t* id = nullptr) {
    if (!reg) return nullptr;
    __try {
        const uint8_t* rec = *reinterpret_cast<uint8_t**>(reg + 0x80);
        for (int guard = 0; rec && guard < 4096; ++guard, rec = *reinterpret_cast<uint8_t* const*>(rec + 0xb8)) {
            const float rx = FromFixed(*reinterpret_cast<const int64_t*>(rec));
            const float ry = FromFixed(*reinterpret_cast<const int64_t*>(rec + 8));
            const float rz = FromFixed(*reinterpret_cast<const int64_t*>(rec + 0x10));
            const uint32_t rt = *reinterpret_cast<const uint32_t*>(rec + 0x1c);
            if (rt == type && std::fabs(rx - x) <= 1.5f && std::fabs(rz - z) <= 1.5f && std::fabs(ry - y) <= 4.0f) {
                if (id) *id = *reinterpret_cast<const uint32_t*>(rec + 0xa8);
                return rec;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return nullptr;
}
const uint8_t* FindRecordById(uint8_t* reg, uint32_t id) {
    if (!reg) return nullptr;
    __try {
        const uint8_t* rec = *reinterpret_cast<uint8_t**>(reg + 0x80);
        for (int guard = 0; rec && guard < 4096; ++guard, rec = *reinterpret_cast<uint8_t* const*>(rec + 0xb8))
            if (*reinterpret_cast<const uint32_t*>(rec + 0xa8) == id) return rec;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return nullptr;
}

// Places or removes a real custom pin through the game's own command (kCmdCustomPin), as its pin editor does
bool Dispatch(uint8_t* gameClient, uint8_t* command) {
    __try {
        g_sendCommand(gameClient, command);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
void PlaceInGame(uint8_t* gameClient, const Pin& p) {
    if (!g_sendCommand || !gameClient) return;
    alignas(8) uint8_t command[0x430]{};
    command[0] = kCmdCustomPin;
    *reinterpret_cast<int64_t*>(command + 0x08) = ToFixed(p.x);
    *reinterpret_cast<int64_t*>(command + 0x10) = ToFixed(p.y);
    *reinterpret_cast<int64_t*>(command + 0x18) = ToFixed(p.z);
    *reinterpret_cast<uint32_t*>(command + 0x24) = p.type;
    command[0x28] = 1;
    command[0x29] = p.colour;
    const size_t len = std::min<size_t>(p.name.size(), 0x80);
    std::memcpy(command + 0x2a, p.name.data(), len);
    *reinterpret_cast<uint16_t*>(command + 0x42a) = static_cast<uint16_t>(len);
    ++g_applying;
    Dispatch(gameClient, command);
    --g_applying;
}
void RemoveInGame(uint8_t* gameClient, uint32_t id) {
    if (!g_sendCommand || !gameClient) return;
    alignas(8) uint8_t command[0x430]{};
    command[0] = kCmdCustomPin;
    *reinterpret_cast<uint32_t*>(command + 0x20) = id;
    command[0x28] = 0;
    ++g_applying;
    Dispatch(gameClient, command);
    --g_applying;
}

// ---- the hooks: the player's own adds and removes
// pos moved to the dungeon map's level (into moved) when the game gave it none; false when unreadable
bool LiftToMapLevel(const int64_t* pos, int64_t* moved) {
    __try {
        moved[0] = pos[0], moved[1] = pos[1], moved[2] = pos[2];
        if (moved[1] != 0) return false;
        // (the height of the level's own floor there, where the map knows it: a level is a place, and its pins are
        // found by where they stand: halls::LevelAt)
        float y = g_dungeonMapY.load();
        if (g_liftAt) y = g_liftAt(FromFixed(pos[0]), FromFixed(pos[2]), y);
        moved[1] = ToFixed(y);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
bool ReadAddArgs(const int64_t* pos, const uint64_t* name, float* xyz, char* nameOut, size_t* nameLen) {
    __try {
        xyz[0] = FromFixed(pos[0]), xyz[1] = FromFixed(pos[1]), xyz[2] = FromFixed(pos[2]);
        *nameLen = 0;
        if (name && name[0] && name[1] > 0 && name[1] <= 0x80) {
            std::memcpy(nameOut, reinterpret_cast<const char*>(name[0]), static_cast<size_t>(name[1]));
            *nameLen = static_cast<size_t>(name[1]);
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
void NoteAdd(const int64_t* pos, uint32_t type, uint8_t colour, const uint64_t* name) {
    float xyz[3]{};
    char text[0x81]{};
    size_t len = 0;
    if (!ReadAddArgs(pos, name, xyz, text, &len)) return;
    LocalEvent e{true, {}};
    e.pin.x = xyz[0], e.pin.y = xyz[1], e.pin.z = xyz[2];
    e.pin.type = type, e.pin.colour = colour;
    e.pin.name.assign(text, len);
    e.pin.time = Now();
    std::lock_guard<std::mutex> guard(g_lock);
    if (g_localEvents.size() < 64) g_localEvents.push_back(std::move(e));
}
uint8_t* AddHook(uint8_t* out, uint8_t* reg, const int64_t* pos, uint32_t type, uint8_t colour, const uint64_t* name) {
    greeneye::Lease lease;
    int64_t moved[3]{};
    bool player = false;
    if (lease && !g_modOff && pos && g_applying.load() == 0) {
        // the player's: placed from the World Map (a save loading adds its pins with the map shut)
        player = GetTickCount64() - g_mapFrameTick.load() < 1500;
        if (player && g_dungeonMapUp.load() && LiftToMapLevel(pos, moved)) pos = moved;
    }
    uint8_t* result = g_origAdd(out, reg, pos, type, colour, name);
    if (player && out && out[0] == 0) g_placedType.store(type);
    if (player && g_enabled && out && out[0] == 0) NoteAdd(pos, type, colour, name);
    return result;
}

void RemoveHook(uint8_t* reg, uint32_t id) {
    {
        greeneye::Lease lease;
        if (lease && !g_modOff && g_applying.load() == 0) {
            LocalEvent e{false, {}};
            if (const uint8_t* rec = FindRecordById(reg, id); rec && ReadRecord(rec, e.pin)) {
                e.pin.time = Now();
                std::lock_guard<std::mutex> guard(g_lock);
                if (g_localEvents.size() < 64) g_localEvents.push_back(e);
            }
        }
    }
    g_origRemove(reg, id);
}

// ---- chat
bool SendLine(uint8_t* gameClient, const std::string& line) {
    if (!g_sendCommand || !gameClient || line.empty() || line.size() > kMaxLine) return false;
    alignas(8) uint8_t command[0x410]{};
    command[0] = kCmdChat;
    command[1] = kChestChatType;
    std::memcpy(command + 2, line.data(), line.size());
    *reinterpret_cast<uint16_t*>(command + 0x402) = static_cast<uint16_t>(line.size());
    __try {
        // (the server may have text chat off: the game then drops every chat line it sends, these too)
        uint8_t* allowed = g_chatAllowed ? gameClient + g_chatAllowed : nullptr;
        const uint8_t saved = allowed ? *allowed : 0;
        if (allowed) *allowed = 1;
        g_sendCommand(gameClient, command);
        if (allowed) *allowed = saved;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// A pin as a line's body ("A ..." / "R ..."; the saved form too), its name cut to fit within room bytes
std::string Body(const Pin& p, size_t room = kMaxLine) {
    char head[96];
    if (!p.alive) {
        std::snprintf(head, sizeof(head), "R %lld %.1f %.1f %.1f %08x", static_cast<long long>(p.time), p.x, p.y, p.z, p.type);
        return head;
    }
    std::snprintf(head, sizeof(head), "A %lld %.1f %.1f %.1f %08x %u ", static_cast<long long>(p.time), p.x, p.y, p.z, p.type,
                  static_cast<unsigned>(p.colour));
    std::string line = head;
    size_t n = std::min(room > line.size() ? room - line.size() : 0, p.name.size());
    while (n > 0 && n < p.name.size() && (static_cast<uint8_t>(p.name[n]) & 0xc0) == 0x80) --n; // whole UTF-8 characters
    return line + p.name.substr(0, n);
}
std::string Head() {
    char head[24];
    std::snprintf(head, sizeof(head), "%s%u ", kPrefix, g_localId);
    return head;
}
void Queue(const Pin& p) {
    if (g_outbox.size() >= 2 * kMaxPins) return;
    const std::string head = Head();
    g_outbox.push_back(head + Body(p, kMaxLine - head.size()));
}
// Every pin's key and last change, in any order: two players with the same pins have the same digest
uint64_t Digest() {
    uint64_t d = 0;
    for (const Pin& p : g_pins) {
        char key[80];
        const int n = std::snprintf(key, sizeof(key), "%08x %ld %ld %lld %d", p.type, std::lround(p.x), std::lround(p.z),
                                    static_cast<long long>(p.time), p.alive ? 1 : 0);
        uint64_t h = 0xcbf29ce484222325ull;
        for (int i = 0; i < n; ++i) h = (h ^ static_cast<uint8_t>(key[i])) * 0x100000001b3ull;
        d ^= h;
    }
    return d;
}
// Another player is in this world (the game's player list, UI client +0x467890: 0x240 a player, id first)
bool UpdateColors(uint8_t* client) {
    __try {
        const uint8_t* players = (M.players ? *reinterpret_cast<uint8_t**>(client + M.playerList) : nullptr);
        const uint64_t count = (M.players ? *reinterpret_cast<uint64_t*>(client + M.playerCount) : 0);
        const uint32_t self = *reinterpret_cast<uint32_t*>(client + M.uiPlayerId);
        if (!players || count > 64) return false;
        uint64_t present = 0;
        bool others = false;
        for (uint64_t i = 0; i < count; ++i) {
            const uint32_t id = *reinterpret_cast<const uint32_t*>(players + i * 0x240);
            if (id && id <= 64) present |= 1ull << (id-1);
            if (id && id != self) others = true;
        }
        minimap_players::ResolveColors(present);
        return others;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return false;
}
uint32_t LocalId(uint8_t* client) {
    __try {
        return *reinterpret_cast<uint32_t*>(client + M.uiPlayerId);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

// Called from the chat append (ReadChestChatLine): 1 a pin line (consumed)
int ReadLine(const char* line, size_t len) {
    if (len < kPrefixLen + 1 || len > kMaxLine || std::strncmp(line, kPrefix, kPrefixLen) != 0) return 0;
    std::lock_guard<std::mutex> guard(g_lock);
    if (g_inbox.size() < 2 * kMaxPins) g_inbox.emplace_back(line, len);
    return 1;
}

// ---- this world's pins on disk
void Save() {
    if (g_world.empty() || !g_dirty) return;
    g_dirty = false;
    std::string section;
    char key[32];
    int n = 0;
    for (const Pin& p : g_pins) {
        std::snprintf(key, sizeof(key), "p%d=", n++);
        std::string v = Body(p);
        for (char& c : v)
            if (c == '\r' || c == '\n') c = ' ';
        section += key + v;
        section.push_back('\0');
    }
    section.push_back('\0');
    WritePrivateProfileSectionA(g_world.c_str(), section.c_str(), Path().c_str());
}
// A line's pin (without the prefix): 'A', 'R' or 0 when it doesn't read
char Parse(const char* s, Pin& p) {
    char kind = 0;
    long long t = 0;
    unsigned type = 0, colour = 0;
    int used = 0;
    if (s[0] == 'A') {
        if (sscanf_s(s, "A %lld %f %f %f %x %u %n", &t, &p.x, &p.y, &p.z, &type, &colour, &used) < 6) return 0;
        kind = 'A';
        p.name = used > 0 ? std::string(s + used) : std::string();
        while (!p.name.empty() && (p.name.back() == '\r' || p.name.back() == '\n')) p.name.pop_back();
        p.alive = true;
    } else if (s[0] == 'R') {
        if (sscanf_s(s, "R %lld %f %f %f %x", &t, &p.x, &p.y, &p.z, &type) != 5) return 0;
        kind = 'R';
        p.alive = false;
    } else {
        return 0;
    }
    if (!(std::fabs(p.x) < 20000.0f && std::fabs(p.y) < 5000.0f && std::fabs(p.z) < 20000.0f) || colour > 15 || t == LLONG_MAX) return 0;
    p.time = t, p.type = type, p.colour = static_cast<uint8_t>(colour);
    return kind;
}
void Load(const std::string& world) {
    std::vector<char> buf(256 * 1024);
    const DWORD len = GetPrivateProfileSectionA(world.c_str(), buf.data(), static_cast<DWORD>(buf.size()), Path().c_str());
    for (const char* e = buf.data(); len && *e; e += std::strlen(e) + 1) {
        const char* eq = std::strchr(e, '=');
        Pin p;
        if (eq && Parse(eq + 1, p) && g_pins.size() < kMaxPins) g_pins.push_back(p);
    }
}

// The pin an event or line is about, or null
Pin* Known(const Pin& p) {
    for (Pin& k : g_pins)
        if (Same(k, p.x, p.y, p.z, p.type)) return &k;
    return nullptr;
}

// Brings the game's pins in line with what's known: a live pin placed, a removed one taken off
void Enforce(uint8_t* gameClient, const Pin& p) {
    uint8_t* reg = Registry(gameClient);
    if (!reg) return;
    uint32_t id = 0;
    const uint8_t* rec = FindRecord(reg, p.x, p.y, p.z, p.type, &id);
    if (p.alive && !rec) PlaceInGame(gameClient, p);
    else if (!p.alive && rec) RemoveInGame(gameClient, id);
}

// A change, from this player or a line: true when it was newer than what's known (and taken)
bool Take(uint8_t* gameClient, const Pin& p, bool fromLine) {
    Pin* k = Known(p);
    if (k && k->time >= p.time) {
        // an older or the same line: answer an older one with what's known (once in 10 s), so its sender catches up
        if (fromLine && k->time > p.time && GetTickCount64() - k->answeredTick > 10000) {
            k->answeredTick = GetTickCount64();
            Queue(*k);
        }
        return false;
    }
    if (!k) {
        if (!p.alive && !fromLine) return false; // (a private pin removed)
        if (g_pins.size() >= kMaxPins) {
            // the oldest removal makes room
            auto old = std::min_element(g_pins.begin(), g_pins.end(), [](const Pin& a, const Pin& b) {
                return a.alive != b.alive ? !a.alive : a.time < b.time;
            });
            if (old == g_pins.end() || old->alive) return false;
            g_pins.erase(old);
        }
        g_pins.push_back(p);
        k = &g_pins.back();
    } else {
        const uint64_t answered = k->answeredTick;
        *k = p;
        k->answeredTick = answered;
    }
    g_dirty = true;
    if (fromLine) Enforce(gameClient, *k);
    return true;
}

void ResetWorld() {
    Save();
    g_pins.clear();
    g_world.clear();
    g_helloSent = false;
    g_peerHeard = false;
    g_outbox.clear();
}

// Once a frame (the UI pass that draws), in a world: what the hooks saw, the lines received, a few lines out
void Update(uint8_t* client, const std::string& world) {
    uint8_t* gameClient = GameClientOf(client);
    if (world != g_world) {
        minimap_players::localId=0;
        minimap_players::ResolveColors(0);
        if (world.empty()) {
            ResetWorld();
        } else {
            // a world named (or renamed: the looted chests' record adopted an older one; its pins come along)
            std::vector<Pin> carried;
            if (!g_world.empty()) {
                carried.swap(g_pins);
                WritePrivateProfileStringA(g_world.c_str(), nullptr, nullptr, Path().c_str());
            }
            g_pins.clear();
            g_world = world;
            Load(world);
            for (const Pin& p : carried) Take(gameClient, p, false);
            // pins told while the game's own save didn't keep them (left before it saved): placed again
            for (const Pin& p : g_pins)
                if (p.alive) Enforce(gameClient, p);
            g_dirty = true;
            g_helloSent = false;
            g_peerHeard = false;
            g_worldSinceTick = GetTickCount64();
            if (g_log) g_log("Shared pins: world %s, %zu known", world.c_str(), g_pins.size());
        }
    }
    std::vector<LocalEvent> events;
    std::vector<std::string> lines;
    {
        std::lock_guard<std::mutex> guard(g_lock);
        events.swap(g_localEvents);
        lines.swap(g_inbox);
    }
    if (g_world.empty()) return; // (the hooks' events of the main menu and loading: dropped)
    minimap_players::localId = g_localId = LocalId(client);
    for (LocalEvent& e : events) {
        e.pin.alive = e.added;
        // the player's own change is newer than any known one, whatever the clocks say (another player's running
        // ahead would otherwise win over it)
        if (const Pin* k = Known(e.pin); k && k->time >= e.pin.time) e.pin.time = k->time < LLONG_MAX ? k->time + 1 : LLONG_MAX;
        // a removal of a pin nobody shared stays private (Take refuses it)
        if (Take(gameClient, e.pin, false)) {
            if (g_peerHeard.load()) Queue(e.pin); // (else told when a player with the mod asks)
            if (g_log) g_log("Shared pins: %s a pin at %.0f,%.0f,%.0f (%08x)", e.added ? "placed" : "removed", e.pin.x, e.pin.y,
                             e.pin.z, e.pin.type);
        }
    }
    static int lastColor = -1;
    bool sendColor = g_helloSent && lastColor != minimap_players::playerColor;
    const auto hello = [&] {
        lastColor = minimap_players::playerColor;
        g_helloSent = true;
        char line[48];
        std::snprintf(line, sizeof(line), "%sH %016llx %d", Head().c_str(),
                      static_cast<unsigned long long>(g_enabled ? Digest() : 0), lastColor);
        g_outbox.push_front(line);
    };
    for (const std::string& l : lines) {
        const char* s = l.c_str() + kPrefixLen;
        unsigned from = 0;
        int used = 0;
        if (sscanf_s(s, "%u %n", &from, &used) != 1 || used <= 0) continue;
        if (from == g_localId) continue; // our own, relayed back
        s += used;
        g_peerHeard = true;
        if (s[0] == 'C') {
            unsigned slot=0;
            if (from && from<=64 && sscanf_s(s+1,"%u",&slot)==1 && slot<=16)
                minimap_players::preferred[from]=static_cast<uint8_t>(slot);
            continue;
        }
        if (s[0] == 'H') {
            // a player with the mod came in: what this player knows (the removals too) when theirs differs, and this
            // player's own hello if it said none yet (so theirs comes back the same way)
            unsigned long long theirs = 0;
            unsigned slot=0;
            if (sscanf_s(s+1,"%llx %u",&theirs,&slot)==2 && from && from<=64 && slot<=16) {
                minimap_players::preferred[from]=static_cast<uint8_t>(slot);
                if (g_helloSent) sendColor=true;
            }
            const bool differ = g_enabled && !g_pins.empty() && theirs != Digest();
            if (differ)
                for (const Pin& p : g_pins) Queue(p);
            if (!g_helloSent && g_sendCommand) hello();
            if (g_log) g_log("Shared pins: player %u has the map mod; %s", from, differ ? "told them this world's pins" : "pins the same");
            continue;
        }
        Pin p;
        if (!g_enabled || !Parse(s, p)) continue;
        if (Take(gameClient, p, true) && g_log)
            g_log("Shared pins: player %u %s a pin at %.0f,%.0f,%.0f", from, p.alive ? "placed" : "removed", p.x, p.y, p.z);
    }
    // one hello a world, once another player is in it (3 s after the world is known: alone, nobody to tell)
    const uint64_t now = GetTickCount64();
    const bool others = UpdateColors(client);
    if (!g_helloSent && g_sendCommand && now - g_worldSinceTick > 3000 && others) hello();
    if (sendColor && g_sendCommand && others && g_peerHeard && g_localId) {
        lastColor = minimap_players::playerColor;
        g_outbox.push_front(Head()+"C "+std::to_string(lastColor));
    }
    // one line every 120 ms (a burst of chat could be cut by the server)
    if (!g_outbox.empty() && now - g_lastSendTick >= 120) {
        g_lastSendTick = now;
        SendLine(gameClient, g_outbox.front());
        g_outbox.pop_front();
    }
    static uint64_t s_saveTick = 0;
    if (g_dirty && now - s_saveTick > 3000) {
        s_saveTick = now;
        Save();
    }
}

void Install() {
    // (layout_table.cpp)
    if (uint8_t* add = M.sharedPins ? M.pinAdd : nullptr)
        g_origAdd = reinterpret_cast<AddFn>(InstallHook(add, reinterpret_cast<void*>(&AddHook), 15));
    if (uint8_t* remove = M.sharedPins ? M.pinRemove : nullptr)
        g_origRemove = reinterpret_cast<RemoveFn>(InstallHook(remove, reinterpret_cast<void*>(&RemoveHook), 15));
    if (M.chatAllowed) g_chatAllowed = static_cast<int32_t>(M.chatAllowed);
    if (g_log)
        g_log("Shared pins: %s (add %s, remove %s, chat flag %s)", g_origAdd && g_origRemove && g_sendCommand ? "ready" : "unavailable",
              g_origAdd ? "hooked" : "not found", g_origRemove ? "hooked" : "not found", g_chatAllowed ? "found" : "not found");
}

} // namespace shared_pins
