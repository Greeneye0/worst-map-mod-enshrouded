// The Hollow Halls on the minimap. The six dungeons are carved in the rock of the world's north-west corner, off the
// island, where the minimap's terrain is meaningless: inside one it shows the dungeon's floor plan instead (halls.bin,
// next to the DLL: tools/resources/scan_halls.py + make_halls.py, every 1 m floor cell with rock overhead (within 96 m:
// the tallest halls are over 50 m), as runs of
// one floor height along x), and the player's footprints.
// Floors stack (halls above halls), so in each column the plan shows the floor you'd walk to from where you stand
// (see Flood). What you stand on tells the way: the dungeon's built paths (its blocks, materials 128 and up) bright,
// natural ground (stone, dirt) dimmer, Toxic Slime, Tar and Shroud Slime in a green warning tint.
// Included by map_key_panel.cpp.

bool LocalPlayerY(uint8_t* client, float& y); // map_key_panel.cpp, below
void DrawMapHoverTitle(float x, float y, const char* name, bool gameTitle = false);

namespace halls {

struct Run {
    uint16_t x0, length;
    uint16_t yKind; // the height you stand at (m) | kind << 12
    int Y() const { return yKind & 0x0fff; }
    int Kind() const { return yKind >> 12; } // 1 natural, 2 built path, 3 hazard
};
static_assert(sizeof(Run) == 6, "halls.bin runs are 6 bytes");

// Each dungeon: its floors' bounds, the overworld entrance that leads into it (the Fallen Crypt teleport platform,
// 0 0 if none is known) and its Return Beacons, in the order you come to them walking in from the arrival point
struct Dungeon {
    float minX, minZ, maxX, maxZ;
    float entX, entZ;
    // beacons | paired teleport pads << 8 | exit pads << 16: a vault's pads follow its beacons, the pairs side by side
    // (pad 2k takes you to 2k + 1 and back), then the pads that take you out to its Ancient Lands entrance; halls have
    // none. The links are the server's own (tools/resources/vault_pads_server.py).
    uint32_t firstBeacon, beaconCount;
    uint32_t Beacons() const { return beaconCount & 0xffu; }
    uint32_t Pads() const { return beaconCount >> 8 & 0xffu; }
    uint32_t Exits() const { return beaconCount >> 16 & 0xffu; }
    // Its floors, broken up by its teleporters (tools/resources/floors.py), after the exits: {lowest m, highest m, 0}
    uint32_t Floors() const { return beaconCount >> 24 & 0xffu; }
};
struct Beacon {
    float x, y, z;
};
static_assert(sizeof(Dungeon) == 32 && sizeof(Beacon) == 12, "halls.bin layout");

std::vector<uint8_t> g_data;
uint32_t g_z0 = 0, g_rows = 0, g_dungeonCount = 0;
const uint32_t* g_rowStart = nullptr;
const Run* g_runs = nullptr;
const uint8_t* g_runDungeon = nullptr; // per run: its dungeon (255 none)
const uint8_t* g_runMaterial = nullptr; // per run: the voxel material you stand on
const uint32_t* g_materialColour = nullptr; // [256] what each material looks like from above (0xAABBGGRR)
const Dungeon* g_dungeons = nullptr;
const Beacon* g_beacons = nullptr;
bool g_tried = false;

// The dungeons' corner of the world (the island stays east and south of it)
constexpr float kCornerMaxX = 2700.0f, kCornerMinZ = 7900.0f;
// Which dungeons have floors in each 16 m cell of the corner (a bit each): the World Map shows one dungeon's markers
constexpr int kOwnCell = 16, kOwnW = 2816 / kOwnCell, kOwnZ0 = 7808, kOwnH = (10240 - kOwnZ0) / kOwnCell;
uint16_t g_own[kOwnH][kOwnW]{};
// Dungeons 0-5 are the Hollow Halls, in the corner; from 6 the Ancient Vaults (ancientLands_beacon_dungeon_01-06: Engine
// Chambers and the others), out over the island, above or under its ground: one is told by its box and its floors'
// heights, not by a corner (make_halls.py, from scan_vault.py + trim_vault.py)
constexpr uint32_t kHallCount = 6, kMaxDungeons = 255; // (a u8 per run: 255 none)
float g_minY[kMaxDungeons]{}, g_maxY[kMaxDungeons]{}; // each dungeon's floor heights
bool IsVault(int d) { return d >= static_cast<int>(kHallCount) && d < static_cast<int>(g_dungeonCount); }
int FloorCount(int d);
int FloorAt(int d, float y); // a vault's or spire's floors (below)
constexpr uint32_t kVaultCount = 6; // dungeons 6-11 the Ancient Vaults, 12-18 the Ancient Spires (make_halls.py)
constexpr uint32_t kSpireCount = 7;
// From 19 other underground sites, drawn like a vault: the catacombs under Fort Kelvin (requested by HadToRegister)
constexpr uint32_t kOtherFirst = kHallCount + kVaultCount + kSpireCount;
int VaultAt(float x, float y, float z);
// In an Ancient Spire: the minimap zooms on its own, closer scale (a spire is some 70 m across)
bool InSpire(float x, float y, float z) {
    const int d = VaultAt(x, y, z); // none while halls.bin isn't loaded
    return d >= static_cast<int>(kHallCount + kVaultCount) && d < static_cast<int>(kOtherFirst);
}
// From 20 the caves and interiors by respawn beacons and Cinder's Cradle's islands (tools/resources/make_caves.py,
// 2026-11-25): out in the open world beside its ground, so you're in one only standing on one of its own floors
constexpr uint32_t kCaveFirst = kOtherFirst + 1;
bool OnDungeonFloor(float x, float y, float z, int d, int reach = 4, float up = 6.0f); // below
// The archipelago is an open-air, multi-floor site. More interiors can follow it.
int g_islandDungeon = -1;
bool IsIslands(int d) { return d >= 0 && d == g_islandDungeon; }
#include "interior_lifts.inl"
#include "interior_passages.inl"
// A moving platform has no static floor at its current height. Limit this
// exception to the shaft and require a mapped landing in the same dungeon.
bool InDungeonLift(float x, float y, float z, int d) {
    for (const auto& lift : kLiftShafts) {
        if (std::fabs(x-lift.x) > 4.0f || std::fabs(z-lift.z) > 4.0f ||
            y < lift.bottom-1.0f || y > lift.top+2.0f) continue;
        if (OnDungeonFloor(lift.x, lift.bottom, lift.z, d, 3, 4.0f)) return true;
    }
    return false;
}
// The vault whose box holds this spot: 12 m round its floors, 20 m under the lowest and 25 m over the highest; -1 none
int VaultAt(float x, float y, float z) {
    for (uint32_t d = kHallCount; d < g_dungeonCount; ++d) {
        if (d >= kCaveFirst) {
            const Dungeon& v = g_dungeons[d];
            if (x >= v.minX - 3.0f && x <= v.maxX + 3.0f && z >= v.minZ - 3.0f && z <= v.maxZ + 3.0f &&
                ((y >= g_minY[d] - 4.0f && y <= g_maxY[d] + 4.0f && OnDungeonFloor(x, y, z, static_cast<int>(d), 2, 3.0f)) ||
                 InDungeonLift(x, y, z, static_cast<int>(d))))
                return static_cast<int>(d);
            continue;
        }
        const Dungeon& v = g_dungeons[d];
        // (a site from kOtherFirst lies just under the ground with buildings over it, the Fort Kelvin catacombs under
        // the fort's rooms at 778 m: inside only from 3 m under its lowest floor to under 1 m over its highest; the fort
        // above showed the catacombs' plan, 2026-11-16)
        const bool other = d >= kOtherFirst;
        const float below = other ? 3.0f : 20.0f, above = other ? 0.9f : 25.0f;
        if (x >= v.minX - 12.0f && x <= v.maxX + 12.0f && z >= v.minZ - 12.0f && z <= v.maxZ + 12.0f &&
            y >= g_minY[d] - below && y <= g_maxY[d] + above)
            return static_cast<int>(d);
    }
    return -1;
}

bool Load() {
    if (g_tried) return g_runs != nullptr;
    g_tried = true;
    const std::string path = greeneye::DataPath("halls.bin");
    HANDLE f = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        if (g_log) g_log("Hollow Halls: %s not found; the minimap shows no floor plan", path.c_str());
        return false;
    }
    LARGE_INTEGER size{};
    DWORD got = 0;
    const bool read = GetFileSizeEx(f, &size) && size.QuadPart > 24 && size.QuadPart < (16ll << 20) &&
                      (g_data.resize(static_cast<size_t>(size.QuadPart)), true) &&
                      ReadFile(f, g_data.data(), static_cast<DWORD>(g_data.size()), &got, nullptr) && got == g_data.size();
    CloseHandle(f);
    // "HAL4", z0, rows, runs, dungeons, beacons; colour[256], the dungeons, the beacons, rowStart[rows + 1], the runs,
    // their dungeons, their materials
    uint32_t head[5]{};
    if (read && std::memcmp(g_data.data(), "HAL4", 4) == 0) std::memcpy(head, g_data.data() + 4, sizeof(head));
    g_z0 = head[0];
    g_rows = head[1];
    const uint32_t runs = head[2];
    g_dungeonCount = head[3];
    const size_t coloursAt = 24, dungeonsAt = coloursAt + 256 * 4, beaconsAt = dungeonsAt + static_cast<size_t>(g_dungeonCount) * sizeof(Dungeon);
    const size_t rowsAt = beaconsAt + static_cast<size_t>(head[4]) * sizeof(Beacon);
    const size_t runsAt = rowsAt + (static_cast<size_t>(g_rows) + 1) * 4;
    const size_t need = runsAt + static_cast<size_t>(runs) * (sizeof(Run) + 2);
    if (!read || g_rows == 0 || g_rows > 12288 || g_dungeonCount > kMaxDungeons || need != g_data.size()) {
        g_data.clear();
        if (g_log) g_log("Hollow Halls: halls.bin unreadable (reinstall the mod)");
        return false;
    }
    g_dungeons = reinterpret_cast<const Dungeon*>(g_data.data() + dungeonsAt);
    for (uint32_t d = kCaveFirst; d < g_dungeonCount; ++d) {
        const Dungeon& site = g_dungeons[d];
        if (site.Floors() == 4 && site.maxX - site.minX > 1000.0f) g_islandDungeon = static_cast<int>(d);
    }
    g_beacons = reinterpret_cast<const Beacon*>(g_data.data() + beaconsAt);
    g_rowStart = reinterpret_cast<const uint32_t*>(g_data.data() + rowsAt);
    g_runs = reinterpret_cast<const Run*>(g_data.data() + runsAt);
    g_runDungeon = g_data.data() + runsAt + static_cast<size_t>(runs) * sizeof(Run);
    g_runMaterial = g_runDungeon + runs;
    g_materialColour = reinterpret_cast<const uint32_t*>(g_data.data() + coloursAt);
    for (uint32_t d = 0; d < kMaxDungeons; ++d) g_minY[d] = 1e9f, g_maxY[d] = -1e9f;
    for (uint32_t r = 0; r < g_rows; ++r) {
        const int oz = (static_cast<int>(g_z0 + r) - kOwnZ0) / kOwnCell;
        for (uint32_t i = g_rowStart[r]; i < g_rowStart[r + 1]; ++i) {
            const uint8_t d = g_runDungeon[i];
            if (d >= g_dungeonCount) continue;
            g_minY[d] = std::min(g_minY[d], static_cast<float>(g_runs[i].Y()));
            g_maxY[d] = std::max(g_maxY[d], static_cast<float>(g_runs[i].Y()));
            if (oz < 0 || oz >= kOwnH || d >= kHallCount) continue;
            for (int ox = g_runs[i].x0 / kOwnCell; ox <= (g_runs[i].x0 + g_runs[i].length - 1) / kOwnCell && ox < kOwnW; ++ox)
                g_own[oz][ox] |= static_cast<uint16_t>(1u << d);
        }
    }
    if (g_log) g_log("Hollow Halls: %u floor runs, %u dungeons, %u beacons loaded", runs, g_dungeonCount, head[4]);
    return true;
}

// The floor run nearest your feet: within 8 m around and 30 m up or down (some stairs and walkways are placed pieces,
// not carved rock, and stand well over the floor the scan found under them); -1 outside the dungeons
// dungeonOnly: only a dungeon's own floors, not the unwalkable rock make_halls.py set apart (wall tops, ledges: you
// can still stand on one, in the hall), and further up or down
int NearestRun(float px, float py, float pz, bool dungeonOnly = false, int reachColumns = 8) {
    if (!Load() || (!(px < kCornerMaxX && pz > kCornerMinZ) && VaultAt(px, py, pz) < 0)) return -1;
    const int zc = static_cast<int>(std::floor(pz)), xc = static_cast<int>(std::floor(px));
    int best = -1;
    // A dungeon's own floor up to 80 m off: high on rock over it (a wall top, a ledge, 40 m up in Veilwater) you're
    // still in that hall; the halls stacked over each other are hundreds of metres apart
    float bestD = dungeonOnly ? 80.0f : 30.0f;
    for (int z = zc - reachColumns; z <= zc + reachColumns; ++z) {
        if (z < static_cast<int>(g_z0) || z >= static_cast<int>(g_z0 + g_rows)) continue;
        const uint32_t r = static_cast<uint32_t>(z) - g_z0;
        for (uint32_t i = g_rowStart[r]; i < g_rowStart[r + 1]; ++i) {
            const Run& run = g_runs[i];
            if (xc + reachColumns < run.x0 || xc - reachColumns >= run.x0 + run.length) continue;
            if (dungeonOnly && g_runDungeon[i] >= g_dungeonCount) continue;
            const float d = std::fabs(run.Y() - py);
            if (d <= bestD) {
                bestD = d;
                best = static_cast<int>(i);
            }
        }
    }
    return best;
}

// Inside a dungeon: in its corner (no island there), with one of its floors nearby
bool InHall(float px, float py, float pz) { return NearestRun(px, py, pz) >= 0; }
// The dungeon someone at a spot is in, Hollow Halls too: the vault, spire or cave whose box holds it (VaultAt), else
// the dungeon of the floor nearest it (as the map opens on); -1 none. VaultAt alone does not know the Hollow Halls:
// the live view showed no floor row in one ("we added a way to change floors on the prototype, why are there none
// showing up?", the user, 2026-11-29, on floor 3 of 12 of a hall). Asked several times a frame: the last answer is
// kept for a moment.
int DungeonAt(float x, float y, float z) {
    static float s_at[3] = {};
    static int s_d = -1;
    static uint64_t s_tick = 0;
    const uint64_t now = GetTickCount64();
    if (now - s_tick < 150 && std::fabs(x - s_at[0]) + std::fabs(y - s_at[1]) + std::fabs(z - s_at[2]) < 0.5f) return s_d;
    int d = g_dungeonCount ? VaultAt(x, y, z) : -1;
    if (d < 0)
        if (const int run = NearestRun(x, y, z, true); run >= 0 && g_runDungeon[run] < g_dungeonCount) d = g_runDungeon[run];
    s_at[0] = x, s_at[1] = y, s_at[2] = z, s_d = d, s_tick = now;
    return d;
}

// ---- footprints: a step every 1.6 m, left and right in turn; each shows while it's under 10 minutes old or within the
// last 100 m walked, fading out toward the later of the two; kept per world
struct Step {
    float x, y, z;
    int64_t time; // seconds since 1970
    uint8_t side; // 0 left, 1 right
};
std::vector<Step> g_steps;
void DrawFootprint(void* w, float sx, float sy, float fx, float fy, float size, uint8_t side, uint32_t colour, float alpha); // below
std::string g_stepsWorld;
bool g_stepsDirty = false;
uint64_t g_stepsSavedTick = 0;
constexpr size_t kMaxSteps = 4000;
constexpr float kStepMeters = 1.6f;
constexpr double kFadeSeconds = 10.0 * 60.0;
constexpr float kTrailMeters = 100.0f;

// How strongly each step shows (0: gone), newest last as in g_steps
const std::vector<float>& StepAlphas() {
    static std::vector<float> alphas;
    alphas.assign(g_steps.size(), 0.0f);
    const int64_t now = static_cast<int64_t>(std::time(nullptr));
    float trail = 0.0f;
    for (size_t i = g_steps.size(); i-- > 0;) {
        const Step& s = g_steps[i];
        if (i + 1 < g_steps.size() && g_steps[i + 1].side <= 1) { // walked from here to the next (not a teleport)
            const Step& n = g_steps[i + 1];
            trail += std::sqrt((n.x - s.x) * (n.x - s.x) + (n.z - s.z) * (n.z - s.z));
        }
        const double byAge = 1.0 - static_cast<double>(now - s.time) / kFadeSeconds;
        const float f = std::max(static_cast<float>(byAge), 1.0f - trail / kTrailMeters);
        if (f <= 0.0f && trail > kTrailMeters) break; // older ones are older and further still
        if (f > 0.0f) alphas[i] = (0.25f + 0.7f * std::min(1.0f, f));
    }
    return alphas;
}

std::string StepsPath(const std::string& world) { return greeneye::SavePath(("hall_steps_" + world + ".bin").c_str()); }

void SaveSteps() {
    g_stepsDirty = false;
    g_stepsSavedTick = GetTickCount64();
    if (g_stepsWorld.empty()) return;
    FILE* f = nullptr;
    if (fopen_s(&f, StepsPath(g_stepsWorld).c_str(), "wb") != 0 || !f) return;
    const uint32_t n = static_cast<uint32_t>(g_steps.size());
    std::fwrite("STP1", 1, 4, f);
    std::fwrite(&n, 4, 1, f);
    if (n) std::fwrite(g_steps.data(), sizeof(Step), n, f);
    std::fclose(f);
}

void LoadSteps(const std::string& world) {
    if (world == g_stepsWorld) return;
    if (g_stepsDirty) SaveSteps();
    g_steps.clear();
    g_stepsWorld = world;
    if (world.empty()) return;
    FILE* f = nullptr;
    if (fopen_s(&f, StepsPath(world).c_str(), "rb") != 0 || !f) return;
    char magic[4]{};
    uint32_t n = 0;
    if (std::fread(magic, 1, 4, f) == 4 && std::memcmp(magic, "STP1", 4) == 0 && std::fread(&n, 4, 1, f) == 1 &&
        n <= kMaxSteps) {
        g_steps.resize(n);
        if (std::fread(g_steps.data(), sizeof(Step), n, f) != n) g_steps.clear();
    }
    std::fclose(f);
}

void NoteStep(float px, float py, float pz) {
    const int64_t now = static_cast<int64_t>(std::time(nullptr));
    uint8_t side = 0;
    if (!g_steps.empty()) {
        const Step& last = g_steps.back();
        const float dx = px - last.x, dy = py - last.y, dz = pz - last.z;
        const float d2 = dx * dx + dy * dy + dz * dz;
        if (d2 < kStepMeters * kStepMeters) return;
        side = last.side == 0 ? 1 : 0;
        if (d2 > 40.0f * 40.0f) g_steps.push_back({px, py, pz, now, 2}); // a teleport or a respawn: a break, no trail
    }
    g_steps.push_back({px, py, pz, now, side});
    if (g_steps.size() > kMaxSteps) g_steps.erase(g_steps.begin(), g_steps.begin() + (g_steps.size() - kMaxSteps));
    g_stepsDirty = true;
}

// ---- levels by walking: from the floor you stand on, flood out over floor cells you can step between (up to 2 m
// up or down; a ledge you could only drop off doesn't connect). In each 1 m column the floor reached first, the one
// you'd walk to, is the one drawn: stairs and ramps stay one path, and a hall stacked over or under it shows only where
// it's the nearer way. Nothing here follows your height from step to step, so the plan holds still as you move;
// floors you can't walk to from here (a pit's floor, a hall reached another way) are drawn dimmer.
constexpr int kLayers = 6; // floors kept per column
constexpr int kStepUp = 2; // m between neighbouring cells that still connect
struct Cell {
    uint32_t run[kLayers];
    uint8_t n, reached; // reached: a bit per layer
    int8_t first;       // the layer reached first (-1: none)
};
std::vector<Cell> g_grid;
uint32_t g_floodCount = 0; // grids flooded so far (the HD minimap renders anew after each)
int g_gx0 = 0, g_gz0 = 0, g_gSize = 0;           // the grid's corner (world m) and side
float g_gox = 1e9f, g_goy = 1e9f, g_goz = 1e9f; // where it was last flooded from

Cell* GridCell(int x, int z) {
    const int gx = x - g_gx0, gz = z - g_gz0;
    if (gx < 0 || gz < 0 || gx >= g_gSize || gz >= g_gSize) return nullptr;
    return &g_grid[static_cast<size_t>(gz) * g_gSize + gx];
}

// The layer of a cell nearest height y, at most `within` m off (-1: none)
int LayerAt(const Cell& c, float y, float within) {
    int best = -1;
    float bestD = within;
    for (int l = 0; l < c.n; ++l) {
        const float d = std::fabs(g_runs[c.run[l]].Y() - y);
        if (d <= bestD) {
            bestD = d;
            best = l;
        }
    }
    return best;
}

// Re-flood once you've moved 3 m or the view outgrew the grid; nothing underfoot (mid-jump) keeps the last flood
// The hall you're in (-1 not known yet): the minimap shows its floors only, not another hall's beside or under it
int g_curDungeon = -1;

// A spot within 16 m of one of dungeon d's floors (the ownership cells)
bool NearDungeon(float x, float z, int d) {
    if (IsVault(d)) {
        const Dungeon& v = g_dungeons[d];
        return x >= v.minX - 16.0f && x <= v.maxX + 16.0f && z >= v.minZ - 16.0f && z <= v.maxZ + 16.0f;
    }
    const int ox = static_cast<int>(x) / kOwnCell, oz = (static_cast<int>(z) - kOwnZ0) / kOwnCell;
    for (int dz = -1; dz <= 1; ++dz)
        for (int dx = -1; dx <= 1; ++dx) {
            const int cx = ox + dx, cz = oz + dz;
            if (cx >= 0 && cz >= 0 && cx < kOwnW && cz < kOwnH && (g_own[cz][cx] & (1u << d))) return true;
        }
    return false;
}

// Pins: Explored inside a Hollow Hall: the game's fog of war never clears in the halls' corner, so a spot there counts
// as explored when it belongs to the hall you're in (or were last in: the World Map shows a hall only from inside it)
bool ExploredInHall(float x, float z, bool& inCorner) {
    inCorner = x < kCornerMaxX && z > kCornerMinZ && Load();
    return inCorner && g_curDungeon >= 0 && g_curDungeon < static_cast<int>(kHallCount) && NearDungeon(x, z, g_curDungeon);
}

void Flood(float px, float py, float pz, int half) {
    const float dx = px - g_gox, dy = py - g_goy, dz = pz - g_goz;
    if (dx * dx + dy * dy + dz * dz < 9.0f && half * 2 + 1 <= g_gSize) return;
    const int xc = static_cast<int>(std::floor(px)), zc = static_cast<int>(std::floor(pz));
    // Is there a floor at your feet (or within 2 m, on a cell's edge), or under them (on placed stairs, up to 12 m)?
    auto floorAt = [&](int x, int z) {
        if (z < static_cast<int>(g_z0) || z >= static_cast<int>(g_z0 + g_rows)) return false;
        const uint32_t r = static_cast<uint32_t>(z) - g_z0;
        for (uint32_t i = g_rowStart[r]; i < g_rowStart[r + 1]; ++i) {
            const Run& run = g_runs[i];
            if (x >= run.x0 && x < run.x0 + run.length && run.Y() - py <= 3.0f && py - run.Y() <= 12.0f) return true;
        }
        return false;
    };
    bool underfoot = false;
    for (int z = zc - 2; z <= zc + 2 && !underfoot; ++z)
        for (int x = xc - 2; x <= xc + 2 && !underfoot; ++x) underfoot = floorAt(x, z);
    if (!underfoot && half * 2 + 1 <= g_gSize) return;
    // Flooded into a new grid, kept only if it reaches a real stretch of floor: standing on a lone ledge (a block's
    // top, a stair's edge) keeps the last plan rather than dimming everything
    const int size = half * 2 + 1, gx0 = xc - half, gz0 = zc - half;
    static std::vector<Cell> grid;
    grid.assign(static_cast<size_t>(size) * size, Cell{{}, 0, 0, -1});
    for (int z = gz0; z < gz0 + size; ++z) {
        if (z < static_cast<int>(g_z0) || z >= static_cast<int>(g_z0 + g_rows)) continue;
        const uint32_t r = static_cast<uint32_t>(z) - g_z0;
        for (uint32_t i = g_rowStart[r]; i < g_rowStart[r + 1]; ++i) {
            // Another hall's floors are left out; the rock set apart from the floors (wall tops, ledges) stays, as
            // you can climb up on it (the plan shows it only where the flood reaches it)
            if (g_curDungeon >= 0 && g_runDungeon[i] != g_curDungeon && g_runDungeon[i] < g_dungeonCount) continue;
            const Run& run = g_runs[i];
            const int x0 = std::max(static_cast<int>(run.x0), gx0);
            const int x1 = std::min(static_cast<int>(run.x0) + run.length, gx0 + size);
            for (int x = x0; x < x1; ++x) {
                Cell& c = grid[static_cast<size_t>(z - gz0) * size + (x - gx0)];
                if (c.n < kLayers) {
                    c.run[c.n++] = i;
                    continue;
                }
                // Full (a spire's columns hold up to 12 floors): the ones nearest your height stay, not the row's
                // first few, which left your own floor out at a spire's pillar rows (2026-11-09)
                int worst = 0;
                for (int k = 1; k < kLayers; ++k)
                    if (std::fabs(g_runs[c.run[k]].Y() - py) > std::fabs(g_runs[c.run[worst]].Y() - py)) worst = k;
                if (std::fabs(run.Y() - py) < std::fabs(g_runs[c.run[worst]].Y() - py)) c.run[worst] = i;
            }
        }
    }
    // Start from every floor within 3 m of your feet's height, 2 m around; none (on placed stairs): the highest floor
    // under you, up to 12 m down
    static std::vector<uint32_t> queue;
    queue.clear();
    for (int pass = 0; pass < 2 && queue.empty(); ++pass)
        for (int z = zc - 2; z <= zc + 2; ++z)
            for (int x = xc - 2; x <= xc + 2; ++x) {
                const uint32_t idx = static_cast<uint32_t>(z - gz0) * size + (x - gx0);
                Cell& c = grid[idx];
                int under = -1;
                for (int l = 0; l < c.n; ++l) {
                    const float dy = g_runs[c.run[l]].Y() - py;
                    if (pass == 1) {
                        if (dy < 0.0f && dy >= -12.0f && (under < 0 || g_runs[c.run[l]].Y() > g_runs[c.run[under]].Y()))
                            under = l;
                        continue;
                    }
                    if (std::fabs(dy) > 3.0f) continue;
                    c.reached |= static_cast<uint8_t>(1u << l);
                    if (c.first < 0) c.first = static_cast<int8_t>(l);
                    queue.push_back(idx * 8 + l);
                }
                if (under >= 0) {
                    c.reached |= static_cast<uint8_t>(1u << under);
                    if (c.first < 0) c.first = static_cast<int8_t>(under);
                    queue.push_back(idx * 8 + under);
                }
            }
    static const int kDir[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (size_t q = 0; q < queue.size(); ++q) {
        const uint32_t idx = queue[q] / 8, layer = queue[q] % 8;
        const int gx = static_cast<int>(idx % size), gz = static_cast<int>(idx / size);
        const int y = g_runs[grid[idx].run[layer]].Y();
        for (const auto& d : kDir) {
            const int nx = gx + d[0], nz = gz + d[1];
            if (nx < 0 || nz < 0 || nx >= size || nz >= size) continue;
            const uint32_t nIdx = static_cast<uint32_t>(nz) * size + nx;
            Cell& n = grid[nIdx];
            for (int l = 0; l < n.n; ++l) {
                if ((n.reached & (1u << l)) || std::abs(g_runs[n.run[l]].Y() - y) > kStepUp) continue;
                n.reached |= static_cast<uint8_t>(1u << l);
                if (n.first < 0) n.first = static_cast<int8_t>(l);
                queue.push_back(nIdx * 8 + l);
            }
        }
    }
    constexpr size_t kMinReach = 400; // cells
    g_gox = px; // tried from here either way: the next try is 3 m on
    g_goy = py;
    g_goz = pz;
    if (queue.size() < kMinReach && half * 2 + 1 <= g_gSize) return;
    g_grid.swap(grid);
    ++g_floodCount;
    g_gSize = size;
    g_gx0 = gx0;
    g_gz0 = gz0;
}

// ---- traps in the vaults and spires (data/traps.bin, tools/resources/make_traps.py): spike plates (4 x 4 m), fireball
// launchers with the lane their balls roll down, electric and beam traps across a corridor, and trap rails
struct Trap {
    // Rail pad[1] and pad[2] hold a horizontal roller's half-length along X and Z in metres.
    uint8_t kind, pad[3]; // 1 spikes, 2 fireballs, 3 electric, 4 rail; pad[0] bit 0: a door a switch opens
    float x, y, z, ex, ez; // ex, ez: a lane's / beam's far end
};
static_assert(sizeof(Trap) == 24, "traps.bin records");
std::vector<Trap> g_traps;
bool g_trapsTried = false;
unsigned g_mapTrapKinds = 0; // the kinds the dungeon map drew this frame (its legend)
// Per spike plate: which of its 4 x 4 one-metre cells have floor at its height (bit row * 4 + column, row 0 north):
// a plate against a wall drew over the wall (2026-11-09)
std::vector<uint16_t> g_trapMask;
// A switch with no floor round it at its own height (a target high on a wall over a room: 2026-11-09, a shootable 13.5 m
// over a spire's floor 2, nothing of floor 3 near it) also belongs to the floor it hangs over: that floor's height (NAN:
// none, it's on its own level)
std::vector<float> g_trapAltY;
// The switches that turn spike plates off (traps.bin "SRC1", from the scene's signal wiring) and each trap's (up to 2)
struct SwitchPos { float x, y, z; };
std::vector<SwitchPos> g_switchPos;
std::vector<std::array<uint16_t, 2>> g_trapSrc;
// The 1 m cells the barred windows (kind 7) stand in, and the floor height they stand on: no floor is drawn there (on
// that level), so a window reads as the wall it is, the same as the stone round it
// One entry per window: a spire's floors stack windows in the same cell, and with one height a cell the last floor's
// took the others' place, so those drew as open floor (2026-11-09: 501 of them)
std::unordered_multimap<int64_t, int16_t> g_windowCells;
// Per door: the doorway it stands in, wall to wall (a .. b m along x, axis 1, or along z, axis 2; 0: none found), from
// the floor plan: a shut door is drawn as a bar across it. The walls came out so clean that a door's icon alone in a
// gap read as a way through (2026-11-09).
struct DoorSpan {
    float a, b;
    uint8_t axis;
};
std::vector<DoorSpan> g_doorSpan;
int64_t WindowKey(int x, int z) { return static_cast<int64_t>(x) << 32 ^ static_cast<uint32_t>(z); }
bool WindowAt(int x, int z, int y) {
    const auto range = g_windowCells.equal_range(WindowKey(x, z));
    for (auto it = range.first; it != range.second; ++it)
        if (std::abs(it->second - y) <= 2) return true;
    return false;
}
bool FloorRunAt(int x, int z, float y, float tol) {
    if (z < static_cast<int>(g_z0) || z >= static_cast<int>(g_z0 + g_rows)) return false;
    const uint32_t r = static_cast<uint32_t>(z) - g_z0;
    for (uint32_t i = g_rowStart[r]; i < g_rowStart[r + 1]; ++i) {
        const Run& run = g_runs[i];
        if (x >= run.x0 && x < run.x0 + run.length && std::fabs(run.Y() - y) <= tol) return true;
    }
    return false;
}

void LoadTraps() {
    if (g_trapsTried) return;
    g_trapsTried = true;
    std::vector<uint8_t> b;
    const std::string trapsPath = greeneye::DataPath("traps.bin");
    HANDLE f = CreateFileA(trapsPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    LARGE_INTEGER size{};
    DWORD got = 0;
    if (GetFileSizeEx(f, &size) && size.QuadPart >= 8 && size.QuadPart < (4 << 20)) {
        b.resize(static_cast<size_t>(size.QuadPart));
        if (!ReadFile(f, b.data(), static_cast<DWORD>(b.size()), &got, nullptr) || got != b.size()) b.clear();
    }
    CloseHandle(f);
    uint32_t n = 0;
    if (b.size() >= 8 && std::memcmp(b.data(), "TRP1", 4) == 0) std::memcpy(&n, b.data() + 4, 4);
    const size_t recEnd = 8 + static_cast<size_t>(n) * sizeof(Trap);
    if (!n || b.size() < recEnd) return;
    g_traps.resize(n);
    std::memcpy(g_traps.data(), b.data() + 8, recEnd - 8);
    // "SRC1": the switches that turn spike plates off, then per trap two switch indices (make_traps.py)
    g_trapSrc.assign(n, {0xffffu, 0xffffu});
    g_switchPos.clear();
    uint32_t ns = 0;
    if (b.size() >= recEnd + 8 && std::memcmp(b.data() + recEnd, "SRC1", 4) == 0) std::memcpy(&ns, b.data() + recEnd + 4, 4);
    if (ns && ns < 65535 && b.size() == recEnd + 8 + ns * 12ull + n * 4ull) {
        g_switchPos.resize(ns);
        std::memcpy(g_switchPos.data(), b.data() + recEnd + 8, ns * 12ull);
        std::memcpy(g_trapSrc.data(), b.data() + recEnd + 8 + ns * 12ull, n * 4ull);
    }
    g_trapMask.assign(n, 0xffffu);
    g_windowCells.clear();
    for (uint32_t i = 0; i < n; ++i) {
        Trap& t = g_traps[i];
        // A lift's guide rails use the same placements as spike tracks.
        if (t.kind == 4) {
            for (const auto& lift : kLiftShafts) {
                const float dx = std::fabs(t.x - lift.x), dz = std::fabs(t.z - lift.z);
                if (t.y >= lift.bottom - 0.1f && t.y <= lift.top + 0.1f &&
                    std::fabs(std::max(dx, dz) - 4.0f) < 0.1f && std::fabs(std::min(dx, dz) - 1.5f) < 0.1f) {
                    t.kind = 0;
                    break;
                }
            }
        }
        if (t.kind != 7) continue;
        const float hx = t.ex - t.x, hz = t.ez - t.z; // half its length along its way
        const int16_t wy = static_cast<int16_t>(std::lround(t.y));
        for (float s = -1.0f; s <= 1.0f; s += 0.1f) {
            const int64_t key = WindowKey(static_cast<int>(std::floor(t.x + hx * s * 0.95f)), static_cast<int>(std::floor(t.z + hz * s * 0.95f)));
            bool have = false;
            const auto range = g_windowCells.equal_range(key);
            for (auto it = range.first; it != range.second; ++it) have |= it->second == wy;
            if (!have) g_windowCells.emplace(key, wy);
        }
    }
    if (Load()) {
        for (uint32_t i = 0; i < n; ++i) {
            const Trap& t = g_traps[i];
            if (t.kind != 1) continue;
            uint16_t m = 0;
            for (int r = 0; r < 4; ++r)
                for (int c = 0; c < 4; ++c)
                    if (FloorRunAt(static_cast<int>(std::floor(t.x - 2.0f + c + 0.5f)), static_cast<int>(std::floor(t.z + 2.0f - r - 0.5f)), t.y, 2.5f))
                        m |= static_cast<uint16_t>(1u << (r * 4 + c));
            g_trapMask[i] = m;
        }
        g_doorSpan.assign(n, DoorSpan{0.0f, 0.0f, 0});
        for (uint32_t i = 0; i < n; ++i) {
            const Trap& t = g_traps[i];
            if (t.kind != 5) continue;
            // From the door's cell out both ways to the first cell without floor at its height, up to 6 m: the
            // narrower way that ends in wall on both sides is across the doorway
            const int cx = static_cast<int>(std::floor(t.x)), cz = static_cast<int>(std::floor(t.z));
            int best = 99;
            for (int axis = 1; axis <= 2; ++axis) {
                int end[2] = {-1, -1};
                for (int side = 0; side < 2; ++side)
                    for (int k = 0; k <= 6 && end[side] < 0; ++k) {
                        const int o = side ? k : -k;
                        if (!FloorRunAt(axis == 1 ? cx + o : cx, axis == 1 ? cz : cz + o, t.y, 2.0f)) end[side] = k;
                    }
                const int width = end[0] + end[1] - 1;
                if (end[0] < 0 || end[1] < 0 || width < 1 || width >= best) continue;
                best = width;
                const int c0 = axis == 1 ? cx : cz;
                g_doorSpan[i] = {static_cast<float>(c0 - end[0] + 1), static_cast<float>(c0 + end[1]), static_cast<uint8_t>(axis)};
            }
        }
        g_trapAltY.assign(n, NAN);
        for (uint32_t i = 0; i < n; ++i) {
            const Trap& t = g_traps[i];
            if (t.kind < 10) continue;
            bool own = false;
            float under = -1e9f;
            for (int z = static_cast<int>(std::floor(t.z)) - 3; z <= static_cast<int>(std::floor(t.z)) + 3; ++z) {
                if (z < static_cast<int>(g_z0) || z >= static_cast<int>(g_z0 + g_rows)) continue;
                const uint32_t r = static_cast<uint32_t>(z) - g_z0;
                for (uint32_t k = g_rowStart[r]; k < g_rowStart[r + 1]; ++k) {
                    const Run& run = g_runs[k];
                    if (g_runDungeon[k] >= g_dungeonCount) continue; // bare rock, wall tops
                    if (t.x + 3.0f < run.x0 || t.x - 3.0f >= run.x0 + run.length) continue;
                    const float y = static_cast<float>(run.Y());
                    if (y >= t.y - 3.5f && y <= t.y + 1.0f) own = true;
                    else if (y < t.y - 3.5f && y > t.y - 40.0f) under = std::max(under, y);
                }
            }
            if (!own && under > -1e9f) g_trapAltY[i] = under;
        }
    }
    if (g_log) g_log("Traps: %u in the vaults and spires, %zu switches that turn spikes off", n, g_switchPos.size());
}

// ---- live state (2026-11-09, seen by pressing a switch in Nomad Highlands' spire): a door, a switch or a spike plate's
// entity on the client carries LogicGraphNodeComponentClient (1 byte: 1 its circuit is on), ClientInteractionOffer
// (12 bytes: a verb; 0x4e82e309 on a door that waits for its switch: locked) and, on a button, ClientToggleState (16
// bytes: first u32 1 once pressed). Spikes: from the switches they're wired to (below). A door: that verb = locked, else unlocked (its logic flag is
// only whether it stands open now: it opens as you come near). Component type numbers change per session: looked up by name in the registry's type table (*(*reg + 8): a
// record per type 0x100 apart, {name, length} first).
std::vector<uint8_t> g_trapLive; // per trap: 0 unknown; spikes 1 armed 2 disabled; doors 1 locked 2 closed 3 open;
                                 // switches 1 ready 2 used
constexpr uint32_t kLockedDoorVerb = 0x4e82e309u;
struct TrapDbg { // (dev: what the entity matched to a trap last carried: its offer's verb, its logic byte, which of the three it has)
    uint32_t verb = 0;
    uint8_t logic = 0xff, has = 0;
};
std::vector<TrapDbg> g_trapDbg;
int EcsTypeByName(uint8_t* reg, const char* name) {
    __try {
        const uint8_t* p0 = *reinterpret_cast<uint8_t**>(reg);
        const uint8_t* tbl = p0 ? *reinterpret_cast<uint8_t* const*>(p0 + 8) : nullptr;
        if (!tbl) return -1;
        const size_t want = std::strlen(name);
        for (int i = 0; i < kEcsTypeBits; ++i) {
            const char* s = *reinterpret_cast<const char* const*>(tbl + static_cast<size_t>(i) * 0x100);
            const size_t n = *reinterpret_cast<const size_t*>(tbl + static_cast<size_t>(i) * 0x100 + 8);
            if (!s || n == 0 || n > 96) return -1;
            if (n == want && std::memcmp(s, name, n) == 0) return i;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return -1;
}
struct LiveTypes {
    void* reg = nullptr;
    int pos = -1, logic = -1, offer = -1, toggle = -1;
};
LiveTypes g_liveTypes;

void UpdateTrapLiveInner(uint8_t* reg, int site) {
    if (g_liveTypes.reg != reg) {
        g_liveTypes = LiveTypes{reg, EcsTypeByName(reg, "CurrentTransform"), EcsTypeByName(reg, "LogicGraphNodeComponentClient"),
                                EcsTypeByName(reg, "ClientInteractionOffer"), EcsTypeByName(reg, "ClientToggleState")};
        if (g_log) g_log("Traps: live state types position %d logic %d offer %d toggle %d", g_liveTypes.pos, g_liveTypes.logic,
                         g_liveTypes.offer, g_liveTypes.toggle);
    }
    const LiveTypes& t = g_liveTypes;
    if (t.pos < 0 || t.logic < 0) return;
    // this site's doors, switches and spike plates by 2 m cell
    std::unordered_map<int64_t, std::vector<uint32_t>> cells;
    auto key = [](int cx, int cz) { return static_cast<int64_t>(cx) << 32 ^ static_cast<uint32_t>(cz); };
    for (uint32_t i = 0; i < g_traps.size(); ++i) {
        const Trap& tr = g_traps[i];
        if (!(tr.kind == 1 || tr.kind == 5 || tr.kind >= 10) || !NearDungeon(tr.x, tr.z, site)) continue;
        cells[key(static_cast<int>(std::floor(tr.x / 2.0f)), static_cast<int>(std::floor(tr.z / 2.0f)))].push_back(i);
    }
    if (cells.empty()) return;
    // this site's switches that drive spike plates: pressed (ClientToggleState first u32 1) or not, as read below
    std::vector<int> swNear;
    std::vector<uint8_t> swPressed(g_switchPos.size(), 0);
    for (uint32_t i = 0; i < g_switchPos.size(); ++i)
        if (NearDungeon(g_switchPos[i].x, g_switchPos[i].z, site)) swNear.push_back(static_cast<int>(i));
    ForEachEcsEntity(reg, [&](uint8_t* rec) {
        uint16_t sz = 0;
        const uint8_t* logic = EcsComponent(rec, static_cast<uint16_t>(t.logic), &sz);
        if (logic && sz != 1) logic = nullptr;
        const uint8_t* offer = t.offer >= 0 ? EcsComponent(rec, static_cast<uint16_t>(t.offer), &sz) : nullptr;
        if (offer && sz != 12) offer = nullptr;
        const uint8_t* toggle = t.toggle >= 0 ? EcsComponent(rec, static_cast<uint16_t>(t.toggle), &sz) : nullptr;
        if (toggle && sz != 16) toggle = nullptr;
        if (!logic && !offer && !toggle) return;
        float p[3];
        if (!EcsPosition(rec, static_cast<uint16_t>(t.pos), p)) return;
        if (toggle && *reinterpret_cast<const uint32_t*>(toggle) == 1)
            for (int i : swNear) {
                const SwitchPos& s = g_switchPos[i];
                const float dx = s.x - p[0], dy = s.y - p[1], dz = s.z - p[2];
                if (dx * dx + dz * dz < 1.6f * 1.6f && std::fabs(dy) < 2.5f) swPressed[i] = 1;
            }
        const int cx = static_cast<int>(std::floor(p[0] / 2.0f)), cz = static_cast<int>(std::floor(p[2] / 2.0f));
        int best = -1;
        float bestD = 1.6f * 1.6f;
        for (int dz = -1; dz <= 1; ++dz)
            for (int dx = -1; dx <= 1; ++dx) {
                auto it = cells.find(key(cx + dx, cz + dz));
                if (it == cells.end()) continue;
                for (uint32_t i : it->second) {
                    const Trap& tr = g_traps[i];
                    const float ex = tr.x - p[0], ez = tr.z - p[2];
                    if (std::fabs(tr.y - p[1]) > 2.5f || ex * ex + ez * ez >= bestD) continue;
                    bestD = ex * ex + ez * ez;
                    best = static_cast<int>(i);
                }
            }
        if (best < 0) return;
        const Trap& tr = g_traps[best];
        if (g_trapDbg.size() != g_traps.size()) g_trapDbg.assign(g_traps.size(), TrapDbg{});
        g_trapDbg[best] = TrapDbg{offer ? *reinterpret_cast<const uint32_t*>(offer) : 0u, static_cast<uint8_t>(logic ? *logic : 0xff), static_cast<uint8_t>((offer ? 1 : 0) | (logic ? 2 : 0) | (toggle ? 4 : 0))};
        const bool toggled = toggle && *reinterpret_cast<const uint32_t*>(toggle) == 1;
        uint8_t s = 0;
        // Spikes: set below from their switches (the plate's own logic flag is only "a player is within ~14 m":
        // 2026-11-09, the 1s moved with the player, switched-off and armed plates alike)
        if (tr.kind == 1) s = 0;
        // A door: locked while it carries the locked verb; else unlocked (an Ancient door slides open as you come near:
        // its logic flag is only that, it went green and amber as you walked about)
        // That verb is the door's own "Open" offer (every closed door has it, 2026-11-09): a door a switch opens is
        // locked while it has it; a plain one is closed (opens by hand)
        else if (tr.kind == 5 && site < static_cast<int>(kHallCount)) {
            // A Hollow Hall's door (2026-11-29): the fence door the user stood at, shut and not to be opened from
            // there ("isn't represented as a locked door"), carried an offer with no verb at all and its logic flag 0;
            // by the Ancient rule above that read "open". Here: open when its logic flag is on, to be opened by hand
            // when it offers the Open verb, locked when it stands shut and offers nothing. (The flag meaning "open"
            // is taken from that one door: not yet seen on a hall door that was opened.)
            const uint32_t verb = offer ? *reinterpret_cast<const uint32_t*>(offer) : 0u;
            s = logic && *logic == 1 ? 3 : verb == kLockedDoorVerb ? (tr.pad[0] & 1 ? 1 : 2) : 1;
        } else if (tr.kind == 5)
            s = offer && *reinterpret_cast<const uint32_t*>(offer) == kLockedDoorVerb ? (tr.pad[0] & 1 ? 1 : 2) : 3;
        else s = toggled ? 2 : 1;
        if (s) g_trapLive[best] = s;
    });
    // A spike plate is off once a switch it's wired to is pressed (the server's ServerToggleState goes 0 then: it never
    // reaches the client, the switch's state does); armed otherwise, and always when it's wired to none
    if (g_trapSrc.size() != g_traps.size()) return;
    for (const auto& cell : cells)
        for (uint32_t i : cell.second) {
            if (g_traps[i].kind != 1) continue;
            bool off = false;
            for (uint16_t k : g_trapSrc[i])
                if (k < swPressed.size() && swPressed[k]) off = true;
            g_trapLive[i] = off ? 2 : 1;
        }
}

// Once a second in a vault or spire: its doors', switches' and spike plates' state as the client has it
void UpdateTrapLive(float px, float py, float pz) {
    static uint64_t last = 0;
    const uint64_t now = GetTickCount64();
    if (now - last < 1000ULL) return;
    last = now;
    LoadTraps();
    const int site = DungeonAt(px, py, pz); // (a Hollow Hall too, since traps.bin holds theirs: 2026-11-29)
    if (site < 0 || g_traps.empty()) return;
    if (g_trapLive.size() != g_traps.size()) g_trapLive.assign(g_traps.size(), 0);
    auto* reg = static_cast<uint8_t*>(g_waterRegistry.load(std::memory_order_relaxed));
    for (int r = 0; !reg && r < kMaxWaterRegistries; ++r) reg = static_cast<uint8_t*>(g_waterRegistries[r].load(std::memory_order_relaxed));
    if (!reg) return;
    __try {
        UpdateTrapLiveInner(reg, site);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static bool logged = false;
        if (!logged && g_log) g_log("Traps: reading the doors' and switches' state failed");
        logged = true;
    }
}

// ---- the fireballs themselves (2026-11-09, Nomad Highlands spire): each rolling magma ball is a client entity with a
// position, UsedItem (0x75f12caa), a VFX and a collider; ~5.5 m/s down its launcher's lane, gone at the lane's end.
// Read ~15 times a second; drawn each frame where it is now (its last position plus its speed since), so the map's
// balls roll with the real ones.
struct Ball {
    float x, y, z, vx, vz;
    uint8_t kind; // 2 a fireball, 3 a spark (an electric trap's; 2026-11-09: projectiles like the fireballs, ~6 m across)
};
std::vector<Ball> g_balls;
uint64_t g_ballsTick = 0; // GetTickCount64() of the last read
int g_ballsUsedItem = -1, g_ballsPos = -1, g_ballsNet = -1, g_ballsLogic = -1;
// Each spike plate's firing: NetworkActor +8 (u64) is the game time it last fired, in ns (2026-11-09, Nomad Highlands
// spire floor 2: steps of exactly 3.0 s, the plates in groups 1 s apart, a wave). When it changes the plate just fired:
// the tick we saw it, and its period from the step.
struct SpikeTime {
    uint64_t fired = 0;   // the game's firing time last read
    uint64_t tick = 0;    // GetTickCount64() when it was seen to change (0: not yet)
    uint32_t periodMs = 0;
};
std::vector<SpikeTime> g_spikeTime;
// The moving collider is an attachment. Its animation parent stays at the rail end.
int g_rodRender = -1, g_rodSlot = -1, g_rodCollider = -1, g_rodLink = -1;
std::vector<Trap> g_liveRods;
struct RodPose { Trap rail; float height; };
std::vector<RodPose> g_liveRodPoses; // also keep raised rollers for Live View only
void* g_ballsReg = nullptr;
void UpdateFireballsInner(uint8_t* reg, int site) {
    if (g_ballsReg != reg) {
        g_ballsReg = reg;
        g_rodRender = EcsTypeByName(reg, "RenderTransform");
        g_rodSlot = EcsTypeByName(reg, "SlotAttachment");
        g_rodCollider = EcsTypeByName(reg, "ClientCollider");
        g_rodLink = EcsTypeByName(reg, "LinkClientToggleStateToParentToggleState");
        g_ballsUsedItem = EcsTypeByName(reg, "UsedItem");
        g_ballsPos = EcsTypeByName(reg, "CurrentTransform");
        g_ballsNet = EcsTypeByName(reg, "NetworkActor");
        g_ballsLogic = EcsTypeByName(reg, "LogicGraphNodeComponentClient");
        if (g_log) g_log("Traps: fireball types position %d used item %d", g_ballsPos, g_ballsUsedItem);
    }
    const int posType = g_ballsPos;
    if (posType < 0 || g_ballsUsedItem < 0) return;
    // this site's fire lanes
    struct Lane { float x, y, z, dx, dz, len; uint8_t kind; };
    std::vector<Lane> lanes;
    std::vector<const Trap*> rails;
    const bool canTrack = g_rodRender >= 0 && g_rodSlot >= 0 && g_rodCollider >= 0 && g_rodLink >= 0;
    for (const Trap& tr : g_traps) {
        if (tr.kind == 4 && canTrack && NearDungeon(tr.x, tr.z, site)) rails.push_back(&tr);
        // fire lanes and the spark-shooting electric traps (not the steady beams: pad[0] bit 1)
        if (!(tr.kind == 2 || (tr.kind == 3 && !(tr.pad[0] & 2))) || !NearDungeon(tr.x, tr.z, site)) continue;
        const float dx = tr.ex - tr.x, dz = tr.ez - tr.z, len = std::hypot(dx, dz);
        if (len > 0.5f) lanes.push_back({tr.x, tr.y, tr.z, dx / len, dz / len, len, tr.kind});
    }
    // this site's armed spike plates by 2 m cell, for their firing times
    std::unordered_map<int64_t, std::vector<uint32_t>> plateCells;
    auto pkey = [](int cx, int cz) { return static_cast<int64_t>(cx) << 32 ^ static_cast<uint32_t>(cz); };
    if (g_spikeTime.size() != g_traps.size()) g_spikeTime.assign(g_traps.size(), SpikeTime{});
    if (g_ballsNet >= 0 && g_ballsLogic >= 0)
        for (uint32_t i = 0; i < g_traps.size(); ++i) {
            const Trap& tr = g_traps[i];
            if (tr.kind == 1 && NearDungeon(tr.x, tr.z, site))
                plateCells[pkey(static_cast<int>(std::floor(tr.x / 2.0f)), static_cast<int>(std::floor(tr.z / 2.0f)))].push_back(i);
        }
    if (lanes.empty() && plateCells.empty() && rails.empty()) { g_balls.clear(); g_ballsTick = GetTickCount64(); return; }
    const uint64_t now = GetTickCount64();
    const float dt = g_ballsTick ? std::min(0.5f, (now - g_ballsTick) / 1000.0f) : 0.0f;
    std::vector<Ball> prev;
    prev.swap(g_balls);
    ForEachEcsEntity(reg, [&](uint8_t* rec) {
        uint16_t sz = 0;
        if (!rails.empty() && EcsComponent(rec, static_cast<uint16_t>(g_rodSlot), &sz) &&
            EcsComponent(rec, static_cast<uint16_t>(g_rodCollider), &sz) &&
            EcsComponent(rec, static_cast<uint16_t>(g_rodLink), &sz)) {
            // Animated attachments can retain an old CurrentTransform for seconds.
            // RenderTransform starts with the visible pose, followed by the stale pose.
            const auto* render = EcsComponent(rec, static_cast<uint16_t>(g_rodRender), &sz);
            if (render && sz == 0xb0) {
                int64_t fixed[3];
                std::memcpy(fixed, render, sizeof(fixed));
                float q[3];
                for (int axis = 0; axis < 3; ++axis)
                    q[axis] = static_cast<float>(static_cast<double>(fixed[axis]) / 4294967296.0);
                for (const Trap* rail : rails) {
                    const float rise = q[1] - rail->y;
                    const bool horizontal = rail->pad[1] || rail->pad[2];
                    if (!std::isfinite(q[0]+q[1]+q[2]) || rise < -0.5f || rise > (horizontal ? 6.0f : 0.5f) ||
                        std::fabs(q[0] - rail->x) > std::fabs(rail->ex - rail->x) + 0.65f ||
                        std::fabs(q[2] - rail->z) > std::fabs(rail->ez - rail->z) + 0.65f) continue;
                    Trap rod = *rail;
                    rod.x = rod.ex = q[0];
                    rod.z = rod.ez = q[2];
                    g_liveRodPoses.push_back({rod, q[1]});
                    if (rise > 0.5f) continue;
                    g_liveRods.push_back(rod);
                    break;
                }
            }
        }
        // a spike plate (it has the logic flag and a network actor): its firing time
        if (!plateCells.empty() && EcsComponent(rec, static_cast<uint16_t>(g_ballsLogic), &sz) && sz == 1) {
            const uint8_t* na = EcsComponent(rec, static_cast<uint16_t>(g_ballsNet), &sz);
            float q[3];
            if (na && sz >= 16 && EcsPosition(rec, static_cast<uint16_t>(posType), q)) {
                auto it = plateCells.find(pkey(static_cast<int>(std::floor(q[0] / 2.0f)), static_cast<int>(std::floor(q[2] / 2.0f))));
                if (it != plateCells.end())
                    for (uint32_t i : it->second) {
                        const Trap& tr = g_traps[i];
                        if (std::fabs(tr.x - q[0]) > 0.6f || std::fabs(tr.z - q[2]) > 0.6f || std::fabs(tr.y - q[1]) > 1.5f) continue;
                        SpikeTime& st = g_spikeTime[i];
                        const uint64_t fired = *reinterpret_cast<const uint64_t*>(na + 8) & 0xffffffffffull;
                        if (st.fired && fired != st.fired) {
                            const uint64_t step = fired > st.fired ? (fired - st.fired) / 1000000ull : 0;
                            if (step >= 500 && step <= 20000) {
                                // a step of several periods (missed reads): the period is the smallest seen
                                st.periodMs = st.periodMs ? static_cast<uint32_t>(std::min<uint64_t>(st.periodMs, step)) : static_cast<uint32_t>(step);
                                st.tick = now;
                            }
                        }
                        st.fired = fired;
                        break;
                    }
            }
            return;
        }
        if (lanes.empty() || g_balls.size() >= 64) return;
        if (!EcsComponent(rec, static_cast<uint16_t>(g_ballsUsedItem), &sz) || sz != 4) return;
        float p[3];
        if (!EcsPosition(rec, static_cast<uint16_t>(posType), p)) return;
        uint8_t laneKind = 0;
        for (const Lane& l : lanes) {
            const float rx = p[0] - l.x, rz = p[2] - l.z, along = rx * l.dx + rz * l.dz;
            if (along < -1.0f || along > l.len + 2.0f || std::fabs(p[1] - l.y) > 4.0f) continue;
            if (std::fabs(rx * l.dz - rz * l.dx) < 1.5f) { laneKind = l.kind; break; }
        }
        if (!laneKind) return;
        // its speed: from the same ball last time (the nearest after moving that one on by its speed)
        Ball b{p[0], p[1], p[2], 0.0f, 0.0f, laneKind};
        float best = 2.5f * 2.5f; // (a spark goes ~1.5 m between reads)
        for (const Ball& o : prev) {
            const float ex = o.x + o.vx * dt - p[0], ez = o.z + o.vz * dt - p[2];
            if (ex * ex + ez * ez >= best || std::fabs(o.y - p[1]) > 2.0f) continue;
            best = ex * ex + ez * ez;
            if (dt > 0.01f) {
                b.vx = (p[0] - o.x) / dt;
                b.vz = (p[2] - o.z) / dt;
                if (std::hypot(b.vx, b.vz) > 40.0f) b.vx = b.vz = 0.0f;
            }
        }
        g_balls.push_back(b);
    });
    g_ballsTick = now;
}
void UpdateFireballs(float px, float py, float pz) {
    const uint64_t now = GetTickCount64();
    if (now - g_ballsTick < 66ULL) return;
    g_liveRods.clear();
    g_liveRodPoses.clear();
    LoadTraps();
    const int site = DungeonAt(px, py, pz); // (a Hollow Hall too, since traps.bin holds theirs: 2026-11-29)
    if (site < 0 || g_traps.empty()) {
        g_balls.clear();
        g_ballsTick = now;
        return;
    }
    auto* reg = static_cast<uint8_t*>(g_waterRegistry.load(std::memory_order_relaxed));
    for (int r = 0; !reg && r < kMaxWaterRegistries; ++r) reg = static_cast<uint8_t*>(g_waterRegistries[r].load(std::memory_order_relaxed));
    if (!reg) return;
    __try {
        UpdateFireballsInner(reg, site);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_liveRods.clear();
        g_liveRodPoses.clear();
        g_balls.clear();
        g_ballsTick = now;
    }
}

// Whether a trap is on a level the band in() takes: its own height, or (a switch hanging over a floor) that floor's
bool TrapShown(const Trap& tr); // below: on the level the map shows
template <class InBand>
bool TrapOnLevel(const Trap& tr, InBand inBand) {
    if (inBand(tr.y)) return true;
    if (tr.kind < 10) return false; // live rods and balls have no alternate switch height
    const size_t i = static_cast<size_t>(&tr - g_traps.data());
    return &tr >= g_traps.data() && i < g_traps.size() && g_trapAltY.size() == g_traps.size() && !std::isnan(g_trapAltY[i]) &&
           inBand(g_trapAltY[i]);
}

// A spike plate's cells each laid on the ground where they stand (the live view sets it round its call). Without it a
// plate is a block of screen-square cells round its middle, sized by ppm: right on a flat north-up map, but in a view
// that is turned or tilted the block kept square to the screen and to one size ("the red activity indicators rotate
// incorrectly and even shrink when moving down to another angle", the user's recording, 2026-11-29).
bool g_trapCellsOnGround = false;
// The traps visible(trap) picks, toScreen(x, z, sx, sy) placing them, ppm screen px a metre, inside the clip box.
// Which kinds were drawn: a bit each (1 << kind), for the legend
template <class ToScreen, class Visible>
unsigned DrawTraps(void* w, ToScreen toScreen, float ppm, Visible visible, float l, float t, float r, float bt) {
    LoadTraps();
    unsigned kinds = 0;
    // An icon m px across is drawn only when it fits inside the clip box (it spilled over the minimap's edge,
    // 2026-11-09); squares (spike plates, rails) are cut at the box's edge instead
    auto in = [&](float sx, float sy, float m) {
        return sx - m * 0.5f >= l && sx + m * 0.5f <= r && sy - m * 0.5f >= t && sy + m * 0.5f <= bt;
    };
    auto overlaps = [&](float sx, float sy, float half) { return sx + half > l && sx - half < r && sy + half > t && sy - half < bt; };
    auto rect = [&](float x, float y, float rw, float rh, uint32_t c, float al) {
        const float x0 = std::max(x, l), y0 = std::max(y, t), x1 = std::min(x + rw, r), y1 = std::min(y + rh, bt);
        if (x1 > x0 && y1 > y0) DrawSolidRectAbs(w, x0, y0, x1 - x0, y1 - y0, c, al);
    };
    for (const Trap& tr : g_traps) {
        if (!tr.kind || !visible(tr)) continue;
        float sx, sy;
        toScreen(tr.x, tr.z, sx, sy);
        const uint8_t live = g_trapLive.size() == g_traps.size() ? g_trapLive[&tr - g_traps.data()] : 0;
        if (tr.kind == 5) { // a door, by its live state: locked red, closed amber, open green (not known: grey)
            const float s = std::max(10.0f, std::min(22.0f, 2.4f * ppm));
            if (!in(sx, sy, s)) continue;
            const uint32_t c = live == 1 ? 0xff3a3ae0u : live == 2 ? 0xff20b0f0u : live == 3 ? 0xff50c860u : 0xff909090u;
            // Shut (or not known): a bar across its doorway, wall to wall, the wall's colour with the door's own down
            // its middle; open: the gap stays clear
            const size_t di = static_cast<size_t>(&tr - g_traps.data());
            if (live != 3 && di < g_doorSpan.size() && g_doorSpan[di].axis) {
                const DoorSpan& d = g_doorSpan[di];
                float ax, ay, bx, by;
                toScreen(d.axis == 1 ? d.a : tr.x, d.axis == 1 ? tr.z : d.a, ax, ay);
                toScreen(d.axis == 1 ? d.b : tr.x, d.axis == 1 ? tr.z : d.b, bx, by);
                const float th = std::max(5.0f, 1.0f * ppm), in2 = th * 0.5f;
                // The bar runs through the door's own mark: its two ends are taken along the doorway's line on screen
                // from that mark. (In the 3D view the ends, placed each on its own bit of ground, stood off the mark,
                // and the bar was drawn as an upright box between them however the view was turned: "as I turn, the
                // red line for the red door doesn't stay where it should be", the user, 2026-11-27.)
                const float at = d.axis == 1 ? tr.x : tr.z, span = d.b - d.a;
                if (std::fabs(span) > 0.01f) {
                    const float ux = (bx - ax) / span, uy = (by - ay) / span; // (the screen's step for a metre along the doorway)
                    ax = sx + ux * (d.a - at), ay = sy + uy * (d.a - at);
                    bx = sx + ux * (d.b - at), by = sy + uy * (d.b - at);
                }
                const float x0 = std::min(ax, bx), x1 = std::max(ax, bx), y0 = std::min(ay, by), y1 = std::max(ay, by);
                if (y1 - y0 < 0.75f) { // level on screen (the flat maps, east-west doorways)
                    rect(x0, y0 - th * 0.5f, x1 - x0, th, 0xff100f0du, 1.0f);
                    rect(x0, y0 - in2 * 0.5f, x1 - x0, in2, c, 0.95f);
                } else if (x1 - x0 < 0.75f) { // upright on screen
                    rect(x0 - th * 0.5f, y0, th, y1 - y0, 0xff100f0du, 1.0f);
                    rect(x0 - in2 * 0.5f, y0, in2, y1 - y0, c, 0.95f);
                } else {
                    // slanted (the 3D view turned): squares laid along it, close enough to read as one bar
                    const float len = std::sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
                    const int n = std::max(2, std::min(160, static_cast<int>(len / (in2 * 0.5f)) + 1));
                    for (int pass = 0; pass < 2; ++pass) {
                        const float w2 = pass == 0 ? th : in2;
                        for (int i = 0; i <= n; ++i) {
                            const float f = static_cast<float>(i) / static_cast<float>(n);
                            rect(ax + (bx - ax) * f - w2 * 0.5f, ay + (by - ay) * f - w2 * 0.5f, w2, w2, pass == 0 ? 0xff100f0du : c, pass == 0 ? 1.0f : 0.95f);
                        }
                    }
                }
            }
            DrawSolidRectAbs(w, sx - s * 0.5f, sy - s * 0.5f, s, s, 0xff0a0e10u, 0.85f);
            DrawSolidRectAbs(w, sx - s * 0.4f, sy - s * 0.4f, s * 0.8f, s * 0.8f, c, 0.95f);
            DrawSolidRectAbs(w, sx - s * 0.15f, sy - s * 0.3f, s * 0.3f, s * 0.6f, 0xff0a0e10u, live == 3 ? 0.2f : 0.75f);
            kinds |= 1u << (20 + live);
            continue;
        }
        if (tr.kind == 8) continue; // a one-way pad's destination: only data (DrawMapBeacons)
        if (tr.kind == 7) continue; // a barred window: cut out of the floor plan (WindowAt), a wall like the others
        if (tr.kind == 6) { // a magical barrier: purple
            const float s = std::max(8.0f, std::min(18.0f, 2.0f * ppm));
            if (in(sx, sy, s)) DrawSolidRectAbs(w, sx - s * 0.5f, sy - s * 0.5f, s, s, 0xffd060b0u, 0.7f);
            kinds |= 1u << 6;
            continue;
        }
        if (tr.kind >= 10) { // a switch: a plate's outline, a button's dot, a target's ring; faint once used
            const float s = std::max(10.0f, std::min(20.0f, 1.8f * ppm));
            if (!in(sx, sy, s)) continue;
            const uint32_t c = 0xff40e0f0u;
            const float a = live == 2 ? 0.4f : 0.95f;
            DrawAssetRectAbs(w, kCirclePrimitive, sx - s * 0.6f, sy - s * 0.6f, s * 1.2f, s * 1.2f, 0xff0a0e10u, 0.7f);
            if (tr.kind == 10) {
                const float b = std::max(1.5f, s * 0.12f);
                DrawSolidRectAbs(w, sx - s * 0.4f, sy - s * 0.4f, s * 0.8f, b, c, a);
                DrawSolidRectAbs(w, sx - s * 0.4f, sy + s * 0.4f - b, s * 0.8f, b, c, a);
                DrawSolidRectAbs(w, sx - s * 0.4f, sy - s * 0.4f, b, s * 0.8f, c, a);
                DrawSolidRectAbs(w, sx + s * 0.4f - b, sy - s * 0.4f, b, s * 0.8f, c, a);
            } else if (tr.kind == 11) {
                DrawAssetRectAbs(w, kCirclePrimitive, sx - s * 0.35f, sy - s * 0.35f, s * 0.7f, s * 0.7f, c, a);
            } else {
                DrawAssetRectAbs(w, kCircleOutlinePrimitive, sx - s * 0.45f, sy - s * 0.45f, s * 0.9f, s * 0.9f, c, a);
                DrawAssetRectAbs(w, kCirclePrimitive, sx - s * 0.12f, sy - s * 0.12f, s * 0.24f, s * 0.24f, c, a);
            }
            kinds |= 1u << tr.kind;
            continue;
        }
        if (tr.kind == 1) { // a spike plate: its 4 m square in red, only over its floor (not the wall it's against)
            const float h = 2.0f * ppm;
            if (!g_trapCellsOnGround && !overlaps(sx, sy, h)) continue;
            const uint16_t m = g_trapMask.size() == g_traps.size() ? g_trapMask[&tr - g_traps.data()] : 0xffffu;
            if (!m) continue;
            const float fade = live == 2 ? 0.3f : 1.0f; // switched off: faint
            // An armed plate through its cycle, as the trap's own script runs it from the firing time (behaviour
            // resource Trap_GroundSpikes_Dungeon, 2026-11-09: each step's time in ns at its +0): 0 s the warning
            // pose, 1.0 s spikes out (0.1 s snap), 1.067 s the damage (SpawnImpact), 1.267 s back down (0.9 s
            // retract). The map: the warning brightening toward 1.0 s, full red with raised spikes while out,
            // fading as they retract, dim while down (no firing seen yet: steady)
            float pulse = 1.0f, spikeGrow = 1.0f;
            if (live != 2 && g_spikeTime.size() == g_traps.size()) {
                const SpikeTime& st = g_spikeTime[&tr - g_traps.data()];
                if (st.tick && st.periodMs) {
                    constexpr float kOutMs = 1000.0f, kDownMs = 1267.0f, kRetractMs = 900.0f;
                    const float since = static_cast<float>((GetTickCount64() - st.tick) % st.periodMs);
                    if (since < kOutMs) { // the warning
                        pulse = 0.7f + 0.5f * (since / kOutMs);
                    } else if (since < kDownMs) { // out: the damage
                        pulse = 1.8f;
                        spikeGrow = 1.9f;
                    } else if (since < kDownMs + kRetractMs) { // going back down
                        const float f = (since - kDownMs) / kRetractMs;
                        pulse = 1.8f - 1.1f * f;
                        spikeGrow = 1.9f - 0.9f * f;
                    } else {
                        pulse = 0.7f;
                    }
                }
            }
            if (g_trapCellsOnGround) {
                // each row's strip of floor cells as the four-cornered shape its corners make on screen (filled by
                // level slices), each spike dot at its cell's own middle, sized by a metre there
                auto quad = [&](const float q[4][2], uint32_t col, float al) {
                    float y0 = 1e9f, y1 = -1e9f;
                    for (int i = 0; i < 4; ++i) {
                        if (q[i][0] < -1e5f || q[i][1] < -1e5f) return; // (a corner off the view)
                        y0 = std::min(y0, q[i][1]), y1 = std::max(y1, q[i][1]);
                    }
                    if (y1 - y0 < 0.5f || y1 - y0 > 600.0f) return;
                    const float step = std::max(1.5f, (y1 - y0) / 20.0f);
                    for (float y = y0; y < y1; y += step) {
                        const float ym = std::min(y1, y + step * 0.5f);
                        float xa = 1e9f, xb = -1e9f;
                        for (int i = 0; i < 4; ++i) {
                            const float* a = q[i];
                            const float* b = q[(i + 1) & 3];
                            if ((a[1] <= ym) == (b[1] <= ym)) continue;
                            const float x = a[0] + (b[0] - a[0]) * (ym - a[1]) / (b[1] - a[1]);
                            xa = std::min(xa, x), xb = std::max(xb, x);
                        }
                        if (xb > xa) rect(xa, y, xb - xa, std::min(step, y1 - y), col, al);
                    }
                };
                for (int r = 0; r < 4; ++r) {
                    const float zt = tr.z + 2.0f - r, zb = zt - 1.0f; // (row 0 the north one, as on the flat map)
                    for (int c = 0; c < 4;) {
                        if (!(m >> (r * 4 + c) & 1)) { ++c; continue; }
                        int e = c;
                        while (e < 4 && (m >> (r * 4 + e) & 1)) ++e;
                        const float x0 = tr.x - 2.0f + c, x1 = tr.x - 2.0f + e;
                        float q[4][2];
                        toScreen(x0, zt, q[0][0], q[0][1]), toScreen(x1, zt, q[1][0], q[1][1]);
                        toScreen(x1, zb, q[2][0], q[2][1]), toScreen(x0, zb, q[3][0], q[3][1]);
                        quad(q, 0xff3a3ad8u, std::min(0.85f, 0.34f * fade * pulse));
                        c = e;
                    }
                    for (int c = 0; c < 4; ++c) {
                        if (!(m >> (r * 4 + c) & 1)) continue;
                        float cx, cy, ex, ey;
                        toScreen(tr.x - 2.0f + c + 0.5f, zt - 0.5f, cx, cy);
                        toScreen(tr.x - 2.0f + c + 1.0f, zt - 0.5f, ex, ey);
                        if (cx < -1e5f || ex < -1e5f) continue;
                        const float metre = 2.0f * std::sqrt((ex - cx) * (ex - cx) + (ey - cy) * (ey - cy));
                        const float dd = std::max(1.5f, std::min(40.0f, 0.3f * metre * spikeGrow));
                        rect(cx - dd * 0.5f, cy - dd * 0.5f, dd, dd, spikeGrow > 1.05f ? 0xff6060ffu : 0xff2020b0u, std::min(1.0f, 0.8f * fade * pulse));
                    }
                }
                kinds |= 1u << tr.kind;
                continue;
            }
            const float d = std::max(1.5f, 0.35f * ppm * spikeGrow);
            for (int r = 0; r < 4; ++r) {
                for (int c = 0; c < 4;) { // a row's floor cells merged into strips
                    if (!(m >> (r * 4 + c) & 1)) { ++c; continue; }
                    int e = c;
                    while (e < 4 && (m >> (r * 4 + e) & 1)) ++e;
                    rect(sx - h + c * ppm, sy - h + r * ppm, (e - c) * ppm, ppm, 0xff3a3ad8u,
                                     std::min(0.85f, 0.34f * fade * pulse));
                    c = e;
                }
                for (int c = 0; c < 4; ++c) // a spike dot in each floor cell
                    if (m >> (r * 4 + c) & 1)
                        rect(sx - h + (c + 0.5f) * ppm - d * 0.5f, sy - h + (r + 0.5f) * ppm - d * 0.5f, d, d,
                                         spikeGrow > 1.05f ? 0xff6060ffu : 0xff2020b0u, std::min(1.0f, 0.8f * fade * pulse));
            }
        } else if (tr.kind == 4) {
            // A long rail stores one end in ex/ez. Old point records have zero span.
            const float dx = tr.ex - tr.x, dz = tr.ez - tr.z;
            const float width = std::max(2.0f, ppm);
            const float half = width * 0.5f;
            if (g_trapCellsOnGround && (dx != 0.0f || dz != 0.0f)) {
                // Project along the track when the map is tilted or rotated.
                for (int j = -3; j <= 3; ++j) {
                    float x, y;
                    toScreen(tr.x + dx * (j * 0.25f), tr.z + dz * (j * 0.25f), x, y);
                    rect(x - half, y - half, width, width, 0xff2020b8u, 0.85f);
                }
            } else {
                // The flat map and minimap rotate the entire canvas together.
                const float w = dx != 0.0f ? 4.0f * ppm : width, h = dz != 0.0f ? 4.0f * ppm : width;
                if (!overlaps(sx, sy, std::max(w, h) * 0.5f)) continue;
                rect(sx - w * 0.5f, sy - h * 0.5f, w, h, 0xff2020b8u, 0.85f);
            }
        } else { // a fireball or spark launcher (its live balls show its lane), or a steady electric beam (a line)
            const uint32_t c = tr.kind == 2 ? 0xff1a8cffu : 0xffffe08cu;
            const float len = std::hypot(tr.ex - tr.x, tr.ez - tr.z);
            const float dot = std::max(2.0f, std::min(6.0f, 0.6f * ppm));
            // a fire lane's dots looked like footprints: its live balls show the lane now (2026-11-09)
            // a spark-shooting electric trap too (its sparks show); a steady beam: a solid line (dots every metre)
            const bool steady = tr.kind == 3 && (tr.pad[0] & 2);
            for (float m = 0.0f; steady && m <= len; m += std::max(0.5f, 1.5f / std::max(0.1f, ppm))) {
                float px, py;
                toScreen(tr.x + (tr.ex - tr.x) * m / std::max(0.01f, len), tr.z + (tr.ez - tr.z) * m / std::max(0.01f, len), px, py);
                if (in(px, py, dot)) DrawSolidRectAbs(w, px - dot * 0.5f, py - dot * 0.5f, dot, dot, c, 0.75f);
            }
            const float rr = std::max(8.0f, std::min(16.0f, 1.6f * ppm));
            if (in(sx, sy, rr)) DrawAssetRectAbs(w, kCirclePrimitive, sx - rr * 0.5f, sy - rr * 0.5f, rr, rr, c, 0.95f);
        }
        kinds |= 1u << tr.kind;
    }
    // White centres and a dark rim distinguish rods from tracks and fireballs.
    const float size = std::max(6.0f, std::min(21.0f, 1.5f * ppm));
    for (const Trap& rod : g_liveRods) {
        if (!visible(rod)) continue;
        float sx, sy;
        toScreen(rod.x, rod.z, sx, sy);
        if (rod.pad[1] || rod.pad[2]) {
            // The rod rises across the passage. Highlight its entire footprint
            // while it is low, retaining the darker rail colour when raised.
            const float dx = rod.pad[1], dz = rod.pad[2];
            auto stripe = [&](float width, uint32_t colour) {
                const float half = width * 0.5f;
                if (!g_trapCellsOnGround) {
                    const float hx = dx > 0 ? dx * ppm : half, hz = dz > 0 ? dz * ppm : half;
                    rect(sx - hx, sy - hz, hx * 2, hz * 2, colour, 1.0f);
                } else {
                    // Follow the projected rail in tilted views.
                    const int steps = std::min(64, std::max(1, static_cast<int>(std::ceil((dx + dz) * 3.0f * ppm / width))));
                    for (int j = 0; j <= steps; ++j) {
                        float x, y;
                        const float f = 2.0f * j / steps - 1.0f;
                        toScreen(rod.x + dx * f, rod.z + dz * f, x, y);
                        rect(x - half, y - half, width, width, colour, 1.0f);
                    }
                }
            };
            const float width = std::max(4.0f, ppm);
            stripe(width + 2.0f, 0xff130914u);
            stripe(width, 0xff3939ffu);
            stripe(std::max(1.0f, width * 0.32f), 0xffffffffu);
            continue;
        }
        if (!in(sx, sy, size + 2.0f)) continue;
        auto disc = [&](float d, uint32_t colour) {
            DrawAssetRectAbs(w, kCirclePrimitive, sx - d * 0.5f, sy - d * 0.5f, d, d, colour, 1.0f);
        };
        disc(size + 2.0f, 0xff130914u);
        disc(size, 0xff3939ffu);
        disc(size * 0.54f, 0xffffffffu);
    }
    // The fireballs rolling now: a glowing orange ball where each is this frame (moved on by its speed since it was read)
    const float since = std::min(0.25f, (GetTickCount64() - g_ballsTick) / 1000.0f);
    const float br = std::max(8.0f, std::min(30.0f, 2.8f * ppm));
    for (const Ball& b : g_balls) {
        Trap at{};
        at.kind = 2;
        at.x = b.x + b.vx * since;
        at.y = b.y;
        at.z = b.z + b.vz * since;
        if (!visible(at)) continue;
        float sx, sy;
        toScreen(at.x, at.z, sx, sy);
        if (!in(sx, sy, br)) continue;
        if (b.kind == 3) { // a spark: smaller, electric blue with a white core
            const float r = br * 0.7f;
            DrawAssetRectAbs(w, kCirclePrimitive, sx - r * 0.85f, sy - r * 0.85f, r * 1.7f, r * 1.7f, 0xffff9a3cu, 0.3f);
            DrawAssetRectAbs(w, kCirclePrimitive, sx - r * 0.5f, sy - r * 0.5f, r, r, 0xffffc070u, 0.95f);
            DrawAssetRectAbs(w, kCirclePrimitive, sx - r * 0.25f, sy - r * 0.25f, r * 0.5f, r * 0.5f, 0xfffff8f0u, 0.95f);
            kinds |= 1u << 3;
            continue;
        }
        DrawAssetRectAbs(w, kCirclePrimitive, sx - br * 0.75f, sy - br * 0.75f, br * 1.5f, br * 1.5f, 0xff0a60ffu, 0.3f); // glow
        DrawAssetRectAbs(w, kCirclePrimitive, sx - br * 0.5f, sy - br * 0.5f, br, br, 0xff1a8cffu, 0.95f);
        DrawAssetRectAbs(w, kCirclePrimitive, sx - br * 0.28f, sy - br * 0.34f, br * 0.5f, br * 0.5f, 0xff60e0ffu, 0.9f); // hot core
        kinds |= 1u << 2;
    }
    return kinds;
}

// ---- drawing
// What you stand on: {colour, alpha}
void KindLook(int kind, uint32_t& colour, float& alpha) {
    if (kind == 2) {
        colour = 0xffc4d0d2u; // built path: bright stone
        alpha = 0.92f;
    } else if (kind == 3) {
        colour = 0xff3cb45au; // Toxic Slime, Tar, Shroud Slime: green warning
        alpha = 0.6f;
    } else {
        colour = 0xff707a7cu; // natural ground: dim
        alpha = 0.55f;
    }
}

// The floor plan and the footprints inside the minimap's viewport (vx, vy, vw, vh) centred on the player.
bool DrawHdMinimap(void* widgetRaw, float vx, float vy, float vw, float vh, float vcx, float vcy, float px, float pz,
                   float pxPerMeterX, float pxPerMeterY, float py); // below

void Draw(void* widgetRaw, float vx, float vy, float vw, float vh, float vcx, float vcy, float px, float py, float pz,
          float pxPerMeterX, float pxPerMeterY) {
    if (!g_runs) return;
    // Cells sampled every `step` m so a drawn one is at least 1.5 px (far out, the plan is coarser)
    const int step = std::max(1, static_cast<int>(std::ceil(1.5f / std::max(0.01f, pxPerMeterY))));
    const float halfW = vw * 0.5f / pxPerMeterX, halfH = vh * 0.5f / pxPerMeterY;
    Flood(px, py, pz, std::max(96, std::min(320, static_cast<int>(std::ceil(std::max(halfW, halfH))) + 8)));
    if (g_gSize == 0) return;
    // The HD view (the game's textures, halls.inl's renderer), else the plain plan below
    const bool hd = DrawHdMinimap(widgetRaw, vx, vy, vw, vh, vcx, vcy, px, pz, pxPerMeterX, pxPerMeterY, py);
    const int zTop = static_cast<int>(std::ceil(pz + halfH)), zBottom = static_cast<int>(std::floor(pz - halfH));
    const float xLeft = px - halfW, xRight = px + halfW;
    const int cx0 = static_cast<int>(std::floor(xLeft)), cx1 = static_cast<int>(std::ceil(xRight));
    for (int z = zBottom - (zBottom % step + step) % step; !hd && z <= zTop; z += step) {
        float top = vcy - (z + step - pz) * pxPerMeterY, height = step * pxPerMeterY;
        if (top < vy) {
            height -= vy - top;
            top = vy;
        }
        if (top + height > vy + vh) height = vy + vh - top;
        if (height <= 0.0f) continue;
        // Along the row, cells of one look merged into a strip
        uint32_t stripColour = 0;
        float stripAlpha = 0.0f, stripX0 = 0.0f;
        auto flush = [&](float x1) {
            const float wx0 = std::max(xLeft, stripX0), wx1 = std::min(xRight, x1);
            if (stripAlpha > 0.0f && wx1 > wx0)
                DrawSolidRectAbs(widgetRaw, vcx + (wx0 - px) * pxPerMeterX, top, (wx1 - wx0) * pxPerMeterX, height,
                                 stripColour, stripAlpha);
        };
        for (int x = cx0 - (cx0 % step + step) % step; x <= cx1 + step; x += step) {
            uint32_t colour = 0;
            float alpha = 0.0f;
            const Cell* c = x <= cx1 ? GridCell(x, z) : nullptr;
            if (c && c->n) {
                // The floor you'd walk to; one you can't reach from here: the one nearest your height, dimmer
                const bool reached = c->first >= 0;
                KindLook(g_runs[c->run[reached ? c->first : LayerAt(*c, py, 1e9f)]].Kind(), colour, alpha);
                if (!reached) alpha *= 0.45f;
            }
            if (colour != stripColour || alpha != stripAlpha) {
                flush(static_cast<float>(x));
                stripColour = colour;
                stripAlpha = alpha;
                stripX0 = static_cast<float>(x);
            }
        }
    }
    // In a vault or spire: its traps round your own level (your floor, 4 m under you to 5 m over)
    {
        const int site = VaultAt(px, py, pz);
        if (site >= 0) {
            const int myF = FloorCount(site) > 1 ? FloorAt(site, py) : -1;
            DrawTraps(widgetRaw,
                      [&](float x, float z, float& sx, float& sy) { sx = vcx + (x - px) * pxPerMeterX; sy = vcy - (z - pz) * pxPerMeterY; },
                      pxPerMeterY,
                      [&](const Trap& tr) {
                          return NearDungeon(tr.x, tr.z, site) && TrapOnLevel(tr, [&](float y) {
                                     // 6 m under you (not 4): a spire's spark traps 4 m under its floor's walkway
                                     // flickered as your height crossed the edge (2026-11-09); still your floor only
                                     return y >= py - 6.0f && y <= py + 5.0f && (myF < 0 || FloorAt(site, y) == myF);
                                 });
                      },
                      vx, vy, vx + vw, vy + vh);
            // Its teleport pads on your floor, as on the dungeon map (a teal ring with the pair's letter; a one-way pad
            // an amber double ring), smaller; only where the whole ring fits in the minimap
            const Dungeon& dg = g_dungeons[site];
            const float ring = 20.0f;
            // your floor and your level (6 m under you to 5 m over, as the traps)
            auto onMine = [&](float y) { return (myF < 0 || FloorAt(site, y) == myF) && y >= py - 6.0f && y <= py + 5.0f; };
            auto place = [&](const Beacon& b, float& sx, float& sy) {
                sx = vcx + (b.x - px) * pxPerMeterX;
                sy = vcy - (b.z - pz) * pxPerMeterY;
                return sx - ring * 0.5f >= vx && sx + ring * 0.5f <= vx + vw && sy - ring * 0.5f >= vy && sy + ring * 0.5f <= vy + vh;
            };
            for (uint32_t i = 0; i < dg.Pads(); ++i) {
                const Beacon& b = g_beacons[dg.firstBeacon + dg.Beacons() + i];
                float sx, sy;
                if (!onMine(b.y) || !place(b, sx, sy)) continue;
                DrawAssetRectAbs(widgetRaw, kCirclePrimitive, sx - ring * 0.5f, sy - ring * 0.5f, ring, ring, 0xff0a0e10u, 0.85f);
                DrawAssetRectAbs(widgetRaw, kCircleOutlinePrimitive, sx - ring * 0.5f, sy - ring * 0.5f, ring, ring, 0xffd8c85au, 0.95f);
                const char letter[2] = {static_cast<char>('A' + (i / 2) % 26), 0};
                DrawLabelAbs(sx - ring * 0.5f, sy - ring * 0.5f + 1.0f, ring, ring, letter, 0xffd8c85au, 0.95f, TextAlignH::Center,
                             TextAlignV::Center, nullptr, 0.6f);
            }
            for (uint32_t i = 0; i < dg.Exits(); ++i) {
                const Beacon& b = g_beacons[dg.firstBeacon + dg.Beacons() + dg.Pads() + i];
                float sx, sy;
                if (!onMine(b.y) || !place(b, sx, sy)) continue;
                DrawAssetRectAbs(widgetRaw, kCirclePrimitive, sx - ring * 0.5f, sy - ring * 0.5f, ring, ring, 0xff0a0e10u, 0.85f);
                DrawAssetRectAbs(widgetRaw, kCircleOutlinePrimitive, sx - ring * 0.5f, sy - ring * 0.5f, ring, ring, 0xff3cc8f8u, 0.95f);
                DrawAssetRectAbs(widgetRaw, kCircleOutlinePrimitive, sx - ring * 0.27f, sy - ring * 0.27f, ring * 0.54f, ring * 0.54f,
                                 0xff3cc8f8u, 0.95f);
            }
        }
    }
    // Footprints: a foot each, a little left or right of the path, pointing the way walked; brighter the newer, faint
    // where they're on a floor stacked under or over the one drawn there
    const std::vector<float>& stepAlpha = StepAlphas();
    const float foot = std::max(4.5f, std::min(8.0f, 0.7f * pxPerMeterX));
    // In a vault or spire: only the steps on the floor you're on
    int myFloor = -1, floorCount = 0;
    const int vaultHere = VaultAt(px, py, pz);
    if (FloorCount(vaultHere) > 1) {
        myFloor = FloorAt(vaultHere, py);
        floorCount = FloorCount(vaultHere);
    }
    // At most the newest kMaxDrawnSteps in view (the bright end of the trail): a long run left thousands of 6-dot
    // footprints to draw, and with Facing Up to turn, every frame; frames dropped by 10 and more in a hall (Ykses,
    // 1.3.51). Found newest first, drawn oldest first as before.
    constexpr size_t kMaxDrawnSteps = 400;
    static std::vector<uint32_t> shown;
    shown.clear();
    for (size_t i = g_steps.size(); i-- > 0 && shown.size() < kMaxDrawnSteps;) {
        const Step& s = g_steps[i];
        if (s.side > 1 || stepAlpha[i] <= 0.0f || (g_curDungeon >= 0 && !NearDungeon(s.x, s.z, g_curDungeon))) continue;
        if (floorCount && FloorAt(vaultHere, s.y) != myFloor) continue;
        const float qx = vcx + (s.x - px) * pxPerMeterX, qy = vcy - (s.z - pz) * pxPerMeterY;
        if (qx < vx || qx > vx + vw || qy < vy || qy > vy + vh) continue;
        shown.push_back(static_cast<uint32_t>(i));
    }
    for (size_t k = shown.size(); k-- > 0;) {
        const size_t i = shown[k];
        const Step& s = g_steps[i];
        // Across the path: perpendicular to the way to the next step (or from the last one)
        const Step& a = i > 0 && g_steps[i - 1].side <= 1 ? g_steps[i - 1] : s;
        const Step& b = i + 1 < g_steps.size() && g_steps[i + 1].side <= 1 ? g_steps[i + 1] : s;
        float dx = b.x - a.x, dz = b.z - a.z;
        const float len = std::sqrt(dx * dx + dz * dz);
        if (len > 0.01f) {
            dx /= len;
            dz /= len;
        }
        const float off = (s.side ? 0.3f : -0.3f);
        const float wx = s.x - dz * off, wz = s.z + dx * off;
        const float sx = vcx + (wx - px) * pxPerMeterX, sy = vcy - (wz - pz) * pxPerMeterY;
        if (sx < vx + 2.0f || sx > vx + vw - 2.0f || sy < vy + 2.0f || sy > vy + vh - 2.0f) continue;
        float alpha = stepAlpha[i];
        if (const Cell* c = GridCell(static_cast<int>(std::floor(s.x)), static_cast<int>(std::floor(s.z)))) {
            const int l = LayerAt(*c, s.y, 3.0f);
            if (l >= 0 && c->first >= 0 && l != c->first) alpha *= 0.25f;
        }
        // deep amber: stands out on pale stone, goo and rock; screen y runs south
        DrawFootprint(widgetRaw, sx, sy, len > 0.01f ? dx : 0.0f, len > 0.01f ? -dz : -1.0f, foot, s.side, 0xff1a6cf0u, alpha);
    }
}

// A footprint at (sx, sy) on screen, pointing (fx, fy) (a unit screen direction: the way walked), size px wide: a heel
// and the ball of the foot along it, toes in front, the big toe on the inner side (side 0 a right foot, 1 a left);
// small, just the heel and the ball ("more like foot steps that also show the direction traveled", 2026-11-09)
void DrawFootprint(void* w, float sx, float sy, float fx, float fy, float size, uint8_t side, uint32_t colour, float alpha) {
    const float qx = -fy, qy = fx;               // across the foot, to its right
    // the big toe's side, toward the path: side 0 is drawn right of the path (a right foot, big toe on its left),
    // side 1 left of it (seen mirrored the first time, 2026-11-09)
    const float inner = side ? 1.0f : -1.0f;
    const float len = size * 1.7f;               // heel to toe
    auto dot = [&](float along, float across, float d) {
        const float x = sx + fx * along * len + qx * across * size, y = sy + fy * along * len + qy * across * size;
        DrawAssetRectAbs(w, kCirclePrimitive, x - d * 0.5f, y - d * 0.5f, d, d, colour, alpha);
    };
    dot(-0.32f, 0.0f, size * 0.62f);             // heel
    dot(0.12f, -0.05f * inner, size * 0.78f);    // ball of the foot
    if (size < 5.0f) return;
    dot(-0.1f, -0.12f * inner, size * 0.5f);     // the arch's outer edge (the foot's waist)
    dot(0.42f, 0.22f * inner, size * 0.3f);      // big toe
    dot(0.40f, -0.02f * inner, size * 0.22f);
    dot(0.33f, -0.24f * inner, size * 0.2f);     // little toes
}

// Once a frame, while the minimap draws: in a hall? (steps noted there; saved every 30 s)
bool Update(uint8_t* client, float px, float pz, const std::string& world, float& py) {
    const int run = LocalPlayerY(client, py) ? NearestRun(px, py, pz) : -1;
    const int own = run >= 0 ? NearestRun(px, py, pz, true) : -1; // the dungeon's own floor, for which hall it is
    if (run < 0) {
        if (g_stepsDirty && GetTickCount64() - g_stepsSavedTick > 30000ULL) SaveSteps();
        return false;
    }
    // Into another hall: the plan is flooded again with its floors
    if (own >= 0 && g_runDungeon[own] != g_curDungeon) {
        g_curDungeon = g_runDungeon[own];
        g_gSize = 0;
    }
    LoadSteps(world);
    NoteStep(px, py, pz);
    UpdateTrapLive(px, py, pz); // doors, switches, spikes (once a second)
    UpdateFireballs(px, py, pz); // the rolling fireballs (~15 times a second)
    if (g_stepsDirty && GetTickCount64() - g_stepsSavedTick > 30000ULL) SaveSteps();
    return true;
}

// ---- the World Map inside a hall: this dungeon's whole floor plan on a dark ground (the corner of the world it is
// carved in shows nothing useful), its Return Beacons numbered in the order you reach them, the other dungeons'
// markers hidden; a button switches to the overworld, centred on the hall's entrance, and back
int g_mapDungeon = -1; // the dungeon the open map is about (-1: not in one)
bool g_mapOverworld = false;
float g_mapPx = 0.0f, g_mapPy = 0.0f, g_mapPz = 0.0f; // where you stood when the map opened
// The floor the map shows (a vault's or spire's; -1: none, a Hollow Hall) and how far up or down from g_mapPy is still
// on it: the floor's own span, or 8 m
int g_mapFloor = -1;
float g_mapBand = 8.0f;
// The heights on the map's level: g_mapPy +- 8 m, or a floor's own span (4 m under its lowest pad, 5 m over its
// highest; never into the floors round it). A level under it showing through a gap in it (a
// spire's 956 m room under its 965 m floor) is then dimmed, not drawn as part of it.
float g_mapLo = 0.0f, g_mapHi = 0.0f;
uint64_t g_mapFrameTick = 0; // the World Map's last frame with this copy running (MapDungeonBand: old hot reload copies stay loaded)
bool g_mapPlayerInside = false; // you are in the dungeon the map shows (MapDungeonName: no name then)
std::string g_dungeonNames[256]; // a dungeon's name, from its pin's title when its map was opened from the pin
void NoteDungeonName(int d, const char* name) {
    if (d >= 0 && d < 256 && name && *name) g_dungeonNames[d] = name;
}
// Where the height asked about lies (LevelPos, below): a level is a place, and two levels can share heights
thread_local bool t_levelPos = false;
thread_local float t_levelX = 0.0f, t_levelZ = 0.0f;
struct LevelPos {
    bool was;
    float x, z;
    LevelPos(float px, float pz) : was(t_levelPos), x(t_levelX), z(t_levelZ) { t_levelPos = true, t_levelX = px, t_levelZ = pz; }
    ~LevelPos() { t_levelPos = was, t_levelX = x, t_levelZ = z; }
    LevelPos(const LevelPos&) = delete;
    LevelPos& operator=(const LevelPos&) = delete;
};
bool OnMapLevel(float y); // below: the level shown holds it
int FloorCount(int d);
int FloorAt(int d, float y);
float FloorTop(int d, int i);
void SelectFloor(int i); // below
const Beacon& FloorRec(int d, int i);

// Your level: the highest scanned surface under your feet, up to 16 m down (on a placed wall or staircase you
// stand over it: they aren't in the scan), else your height
float GroundUnder(float x, float y, float z) {
    const int zc = static_cast<int>(std::floor(z)), xc = static_cast<int>(std::floor(x));
    int best = -100000;
    for (int zz = zc - 1; zz <= zc + 1; ++zz) {
        if (zz < static_cast<int>(g_z0) || zz >= static_cast<int>(g_z0 + g_rows)) continue;
        const uint32_t r = static_cast<uint32_t>(zz) - g_z0;
        for (uint32_t i = g_rowStart[r]; i < g_rowStart[r + 1]; ++i) {
            const Run& run = g_runs[i];
            if (xc + 1 < run.x0 || xc - 1 >= run.x0 + run.length) continue;
            if (run.Y() <= y + 2.0f && run.Y() >= y - 16.0f) best = std::max(best, run.Y());
        }
    }
    return best > -100000 ? static_cast<float>(best) : y;
}

// ---- levels (the full-detail areas': detail\levels.txt, tools\resources\levels.py). A floor (the heights between
// its teleporter pads and the next floor's; a Hollow Hall or a cave whole) often holds storeys one over another: rooms
// 8 m apart, a hall under a gallery, a Hollow Hall's 140 m. The detail holds one surface a column, so each floor is cut
// into levels: bands of height in which (nearly) no column holds two storeys ("finish this feature for all the
// dungeons", the user, 2026-11-25: a vault's floor baked whole showed its top storey, walls 30 m high round the rooms
// under it). The map shows one level: yours when it opens, the others by the floor buttons.
// Since 2026-11-26 a level is a place, not a band of height (tools\resources\floors.py: the plan's rooms, each cut
// where its own storeys lie over each other, rooms that don't overlap joined again). Cut by height alone a Hollow Hall
// came out as 30 slices, one room on two of them and slices made of far-apart fragments ("the floors don't make
// sense", the user). So two levels can share heights, and what level a point is on is asked with its place: LevelPos
// (x, z) round the question, then LevelAt / OnMapLevel / OffMapLevel as before. detail\floors.bin holds each level's own
// cells as a grid of 2 m: the lowest and highest of them a cell.
struct DetailLevel {
    float lo, hi; // its own cells' heights: lo <= y < hi
    int x0 = 0, z0 = 0, w = 0, h = 0; // its cells' box (m; w, h in cells of 2 m); w 0: no grid
    std::vector<uint16_t> span; // [w * h * 2]: lowest, highest own cell (m); 0xffff none
    live_floor::Rows rows;
    int fileLevel = 0; // original route index of the detail tiles
};
// How far a point is from a level's own cells: 0 on them (1 m under to 2.5 m over a cell within 2 m), more with every
// metre off; 1e9 with none within 6 m in plan
float LevelScore(const DetailLevel& lv, float x, float y, float z) {
    if (lv.w <= 0) return 1e9f;
    const int cx = static_cast<int>(std::floor((x - static_cast<float>(lv.x0)) * 0.5f)), cz = static_cast<int>(std::floor((z - static_cast<float>(lv.z0)) * 0.5f));
    if (cx < -3 || cz < -3 || cx >= lv.w + 3 || cz >= lv.h + 3) return 1e9f; // (off its box: asked for every cell of a map)
    float best = 1e9f;
    for (int dz = -3; dz <= 3; ++dz) {
        for (int dx = -3; dx <= 3; ++dx) {
            const int ix = cx + dx, iz = cz + dz;
            if (ix < 0 || iz < 0 || ix >= lv.w || iz >= lv.h) continue;
            const size_t at = (static_cast<size_t>(iz) * lv.w + ix) * 2;
            if (lv.span[at] == 0xffffu) continue;
            const float lo = static_cast<float>(lv.span[at]) - 1.0f, hi = static_cast<float>(lv.span[at + 1]) + 2.5f;
            const float off = y < lo ? lo - y : y > hi ? y - hi : 0.0f;
            const float away = static_cast<float>(std::max(std::abs(dx), std::abs(dz))) * 1.5f;
            best = std::min(best, off + away);
        }
    }
    return best;
}
std::map<int, std::vector<DetailLevel>> g_detailLevels; // [dungeon * 256 + floor]
bool g_detailLevelsRead = false;
int g_mapLevel = 0; // the level the map shows (of g_mapFloor's)
const std::vector<DetailLevel>* DetailLevels(int d, int floor) {
    if (!g_detailLevelsRead) {
        g_detailLevelsRead = true;
        FILE* f = nullptr;
        if (fopen_s(&f, greeneye::DataPath("detail\\levels.txt"), "r") == 0 && f) {
            int dd = 0, ff = 0, ll = 0;
            float lo = 0.0f, hi = 0.0f;
            while (fscanf_s(f, "%d %d %d %f %f", &dd, &ff, &ll, &lo, &hi) == 5) {
                if (dd < 0 || dd >= static_cast<int>(kMaxDungeons) || ff < 0 || ff > 255 || ll < 0 || ll > 255) continue;
                auto& v = g_detailLevels[dd * 256 + ff];
                if (static_cast<int>(v.size()) <= ll) v.resize(static_cast<size_t>(ll) + 1, DetailLevel{0.0f, 0.0f});
                v[static_cast<size_t>(ll)] = {lo, hi};
            }
            std::fclose(f);
        }
        // (each level's own cells: 'FLR1', count, then {dungeon, floor, level, x0, z0, w, h} and w * h * 2 u16)
        std::vector<uint8_t> bin;
        FILE* fb = nullptr;
        if (fopen_s(&fb, greeneye::DataPath("detail\\floors.bin"), "rb") == 0 && fb) {
            std::fseek(fb, 0, SEEK_END);
            const long size = std::ftell(fb);
            std::fseek(fb, 0, SEEK_SET);
            if (size > 8 && size < (64l << 20)) {
                bin.resize(static_cast<size_t>(size));
                if (std::fread(bin.data(), 1, bin.size(), fb) != bin.size()) bin.clear();
            }
            std::fclose(fb);
        }
        if (bin.size() >= 8 && std::memcmp(bin.data(), "FLR1", 4) == 0) {
            uint32_t count = 0;
            std::memcpy(&count, bin.data() + 4, 4);
            size_t at = 8;
            for (uint32_t i = 0; i < count && at + 28 <= bin.size(); ++i) {
                int32_t rec[7];
                std::memcpy(rec, bin.data() + at, 28);
                at += 28;
                if (rec[5] < 0 || rec[6] < 0 || rec[5] > 4096 || rec[6] > 4096) break;
                const size_t n = static_cast<size_t>(rec[5]) * rec[6] * 2;
                if (at + n * 2 > bin.size()) break;
                const auto it = g_detailLevels.find(rec[0] * 256 + rec[1]);
                if (it != g_detailLevels.end() && rec[2] >= 0 && rec[2] < static_cast<int>(it->second.size())) {
                    DetailLevel& lv = it->second[static_cast<size_t>(rec[2])];
                    lv.x0 = rec[3], lv.z0 = rec[4], lv.w = rec[5], lv.h = rec[6];
                    lv.span.resize(n);
                    std::memcpy(lv.span.data(), bin.data() + at, n * 2);
                    lv.rows.Build(lv);
                }
                at += n * 2;
            }
        }
        // The generator follows the route from the entrance, which can be
        // halfway up a dungeon. Reorder once after attaching the original
        // grids so every view uses the same bottom-to-top numbering.
        for (auto& entry : g_detailLevels) {
            auto& levels = entry.second;
            for (size_t i = 0; i < levels.size(); ++i) levels[i].fileLevel = static_cast<int>(i);
            if (levels.size() < 2 || std::any_of(levels.begin(), levels.end(),
                [](const DetailLevel& lv) { return !(lv.lo < lv.hi); })) continue;
            // Compact the shared list only after binding the original
            // tile IDs. Floor buttons, minimap and live view all count it.
            const int site=entry.first/256, part=entry.first%256;
            levels.erase(std::remove_if(levels.begin(),levels.end(),[=](const DetailLevel& lv) {
                return live_floor::StructuralLayer(site,part,lv.fileLevel,lv.lo,lv.hi);
            }),levels.end());
            // Take the earliest route stop with no remaining storey wholly
            // below it. Overlapping ranges are not a sortable comparator.
            for (auto first = levels.begin(); first != levels.end(); ++first) {
                float lowestCeiling = first->hi;
                for (auto it = first + 1; it != levels.end(); ++it)
                    lowestCeiling = std::min(lowestCeiling, it->hi);
                auto next = std::find_if(first, levels.end(),
                    [lowestCeiling](const DetailLevel& lv) { return lv.lo < lowestCeiling; });
                if (next != first) std::rotate(first, next, next + 1);
            }
            live_floor::OrderSpringlandsHall(site,part,levels);
        }
    }
    if (d < 0) return nullptr;
    const auto it = g_detailLevels.find(d * 256 + std::max(0, floor));
    return it != g_detailLevels.end() && !it->second.empty() ? &it->second : nullptr;
}
int LevelCount(int d, int floor) {
    const auto* v = DetailLevels(d, floor);
    return v ? static_cast<int>(v->size()) : 0;
}
// The level a height is on: with its place given (LevelPos), the level whose own cells it stands on or nearest;
// by height alone (no place, or none of the levels' cells near it) the level whose heights hold it, the one with the
// least height of them, else the nearest
int LevelAt(int d, int floor, float y) {
    const auto* v = DetailLevels(d, floor);
    if (!v || v->size() < 2) return 0;
    int best = -1;
    float bestScore = 1e9f;
    if (t_levelPos) {
        for (size_t i = 0; i < v->size(); ++i) {
            const float s = LevelScore((*v)[i], t_levelX, y, t_levelZ);
            if (s < bestScore) bestScore = s, best = static_cast<int>(i);
        }
        if (best >= 0 && bestScore < 8.0f) return best;
    }
    best = 0, bestScore = 1e9f;
    for (size_t i = 0; i < v->size(); ++i) {
        const float lo = (*v)[i].lo - 0.75f, hi = (*v)[i].hi + 1.5f;
        const float off = y < lo ? lo - y : y > hi ? y - hi : 0.0f;
        float s = off * 1000.0f + (hi - lo);
        // (with a place: a level whose own box the spot lies in first. A trap 40 m outside a vault's first floor, at
        // that floor's heights, showed on it in the 3D view as dots in empty space, 2026-11-26)
        if (t_levelPos && (*v)[i].w > 0) {
            const DetailLevel& lv = (*v)[i];
            const float x0 = static_cast<float>(lv.x0) - 12.0f, z0 = static_cast<float>(lv.z0) - 12.0f;
            const float x1 = static_cast<float>(lv.x0 + lv.w * 2) + 12.0f, z1 = static_cast<float>(lv.z0 + lv.h * 2) + 12.0f;
            const float out = std::max(std::max(x0 - t_levelX, t_levelX - x1), std::max(z0 - t_levelZ, t_levelZ - z1));
            if (out > 0.0f) s += out * 100000.0f;
        }
        if (s < bestScore) bestScore = s, best = static_cast<int>(i);
    }
    return best;
}
// The teleporter floor and the level someone standing at a spot is on. The one answer for the map as it opens, the
// minimap's picture and floor number, and the mark for a player on another floor: asked in-game at 2,040 spots on
// every floor, the map (by the ground under the spot: the highest surface within a metre, up to 2 m over it) and the
// minimap (by the height itself) named different floors at one spot in twenty, at steps and seams (2026-11-26).
// By their own height where a level's cells are (within 8 m); else by the ground under them: on a placed wall or
// staircase over the floor, which isn't in the scan.
void PlaceLevel(int d, float x, float y, float z, int& floor, int& level) {
    LevelPos at(x, z);
    float use = y;
    floor = FloorCount(d) > 1 ? FloorAt(d, use) : -1;
    bool byCells = false;
    if (const auto* v = DetailLevels(d, floor))
        for (const DetailLevel& lv : *v) byCells = byCells || LevelScore(lv, x, use, z) < 8.0f;
    if (!byCells) {
        use = GroundUnder(x, y, z);
        floor = FloorCount(d) > 1 ? FloorAt(d, use) : -1;
    }
    level = LevelAt(d, floor, use);
}
// A spot has ground of the dungeon near it (a cell of one of its levels within some 6 m, LevelScore): false for what
// only lies in the dungeon's box on the map. A trap of another place under a vault's entrance, at its first floor's
// heights, showed on that floor as dots in empty space (2026-11-26). True where the dungeon has no level grids.
bool NearAFloor(int d, float x, float y, float z) {
    const auto* v = DetailLevels(d, FloorCount(d) > 1 ? FloorAt(d, y) : -1);
    if (!v) return true;
    bool grids = false;
    for (const DetailLevel& lv : *v) {
        grids = grids || lv.w > 0;
        if (LevelScore(lv, x, y, z) < 8.0f) return true;
    }
    return !grids;
}
// A level's own cells' box (false without one)
bool LevelBox(int d, int floor, int level, float& x0, float& z0, float& x1, float& z1, bool& compact) {
    const auto* v = DetailLevels(d, floor);
    if (!v || level < 0 || level >= static_cast<int>(v->size()) || (*v)[static_cast<size_t>(level)].w <= 0) return false;
    const DetailLevel& lv = (*v)[static_cast<size_t>(level)];
    compact=live_floor::gallery_plan::Applies(d,floor,lv.fileLevel);
    if (compact) {
        x0=z0=1e9f; x1=z1=-1e9f;
        for (int z=lv.z0;z<lv.z0+2*lv.h;++z) for (int x=lv.x0;x<lv.x0+2*lv.w;++x) {
            if (!live_floor::gallery_plan::Floor(x,z)) continue;
            x0=std::min(x0,float(x)); x1=std::max(x1,float(x+1));
            z0=std::min(z0,float(z)); z1=std::max(z1,float(z+1));
        }
        return x0<x1;
    }
    x0 = static_cast<float>(lv.x0), z0 = static_cast<float>(lv.z0);
    x1 = x0 + static_cast<float>(lv.w) * 2.0f, z1 = z0 + static_cast<float>(lv.h) * 2.0f;
    return true;
}
// The height of a level's own floor at a spot (its highest cell there or within 4 m); false with none
bool LevelFloorY(int d, int floor, int level, float x, float z, float& y) {
    const auto* v = DetailLevels(d, floor);
    if (!v || level < 0 || level >= static_cast<int>(v->size()) || (*v)[static_cast<size_t>(level)].w <= 0) return false;
    const DetailLevel& lv = (*v)[static_cast<size_t>(level)];
    if (live_floor::gallery_plan::Applies(d,floor,lv.fileLevel)) {
        const int ground=live_floor::gallery_plan::Floor(int(std::floor(x)),int(std::floor(z)));
        if (!ground) return false;
        y=float(ground);
        return true;
    }
    const int cx = static_cast<int>(std::floor((x - static_cast<float>(lv.x0)) * 0.5f)), cz = static_cast<int>(std::floor((z - static_cast<float>(lv.z0)) * 0.5f));
    for (int r = 0; r <= 2; ++r) {
        for (int dz = -r; dz <= r; ++dz) {
            for (int dx = -r; dx <= r; ++dx) {
                const int ix = cx + dx, iz = cz + dz;
                if (std::max(std::abs(dx), std::abs(dz)) != r || ix < 0 || iz < 0 || ix >= lv.w || iz >= lv.h) continue;
                const size_t at = (static_cast<size_t>(iz) * lv.w + ix) * 2;
                if (lv.span[at] == 0xffffu) continue;
                y = static_cast<float>(lv.span[at + 1]);
                return true;
            }
        }
    }
    return false;
}
// One number for where you are in a dungeon: its levels counted from the bottom over all its floors ("Floor 17 / 22").
// The floor and the level within it shown side by side, "Floor 3 / 4 (5 / 6)", read as a puzzle ("this is so
// confusing", the user, 2026-11-25). The map's label, the minimap's, the 3D view's chips all use this one.
// The six Ancient Vaults are shown as several dungeons each: their parts lie far over each other and join only by
// teleporter pairs, and the entrance tower on Cinder's Cradle lands you in one of them. In the Conservatory (under
// Veilwater Basin) that part read as another dungeon than the one above ("I think the conservatory and this dungeon are
// two different dungeons", "Split in two", then, for the other five towers' vaults, "Yes, all five", the user,
// 2026-11-25). Each part (a teleporter floor of halls.bin) counts its own floors from 1; the map's title names the part
// (map_key_panel.cpp: the tower's pin name for the part it lands in, the vault's for the rest). The floor buttons still
// step from one part into the next.
bool SplitParts(int d) { return d >= static_cast<int>(kHallCount) && d < static_cast<int>(kHallCount + kVaultCount) && FloorCount(d) > 1; }
const char* PartNumeral(int floor) {
    static const char* const kNumerals[] = {"I", "II", "III", "IV", "V", "VI"};
    return floor >= 0 && floor < 6 ? kNumerals[floor] : "";
}
int LevelsBelow(int d, int floor) {
    if (SplitParts(d)) return 0;
    int sum = 0;
    for (int f = 0; f < std::max(0, floor); ++f) sum += std::max(1, LevelCount(d, f));
    return sum;
}
// (floor: the one shown or stood on, for a dungeon in parts)
int LevelTotal(int d, int floor) {
    if (d < 0) return 0;
    if (SplitParts(d)) return std::max(1, LevelCount(d, std::max(0, floor)));
    return LevelsBelow(d, std::max(1, FloorCount(d)));
}
int LevelNumberAt(int d, float y) { // (from 0; its place by LevelPos)
    const int floor = FloorCount(d) > 1 ? FloorAt(d, y) : -1;
    return LevelsBelow(d, floor) + LevelAt(d, floor, y);
}
bool g_mapRefit = false; // the level shown changed by the floor buttons: the map centres and fits on it (map_key_panel.cpp)
float FloorTop(int d, int i);
// Shows a level of the map's floor: its heights as the map's band (within the floor's own and the dungeon's).
// centre: the map's height goes to the level's middle (picked by the buttons), else it stays yours.
void ApplyLevel(int level, bool centre) {
    g_mapLevel = 0;
    const auto* v = DetailLevels(g_mapDungeon, g_mapFloor);
    if (!v) return;
    level = std::max(0, std::min(static_cast<int>(v->size()) - 1, level));
    g_mapLevel = level;
    float lo = (*v)[static_cast<size_t>(level)].lo - 0.75f, hi = (*v)[static_cast<size_t>(level)].hi - 0.75f;
    const int n = FloorCount(g_mapDungeon), i = g_mapFloor;
    if (n > 1 && i >= 0) {
        if (i > 0) lo = std::max(lo, FloorTop(g_mapDungeon, i - 1));
        if (i + 1 < n) hi = std::min(hi, FloorTop(g_mapDungeon, i));
    }
    lo = std::max(lo, g_minY[g_mapDungeon] - 4.0f), hi = std::min(hi, g_maxY[g_mapDungeon] + 5.0f);
    if (!(hi > lo)) return;
    g_mapLo = lo, g_mapHi = hi;
    if (centre || g_mapPy < lo || g_mapPy > hi) g_mapPy = (lo + hi) * 0.5f;
    g_mapBand = 5000.0f + static_cast<float>(std::max(0, g_mapFloor) * 256 + level); // the grid's cache key
}

// The level shown holds a height: with its place given (LevelPos) on a floor of several levels, the level it stands
// on is the one shown; else by the level's heights
bool OnMapLevel(float y) {
    // (in a dungeon of several teleporter floors: on the one shown first. By heights alone the level's band did that;
    // by place, a spire's traps showed on every teleporter floor's levels nearest them: 2,516 traps and doors on
    // several floors in the vaults and spires, found by the dev census, 2026-11-26)
    if (t_levelPos && g_mapDungeon >= 0 && g_mapFloor >= 0 && FloorCount(g_mapDungeon) > 1 && FloorAt(g_mapDungeon, y) != g_mapFloor) return false;
    if (t_levelPos && g_mapDungeon >= 0 && LevelCount(g_mapDungeon, g_mapFloor) > 1) return LevelAt(g_mapDungeon, g_mapFloor, y) == g_mapLevel;
    return y >= g_mapLo && y <= g_mapHi;
}
// A height is off the level the map shows (a floor of several levels: its pins and beacons show on their own level)
bool OffMapLevel(float y) { return LevelCount(g_mapDungeon, g_mapFloor) > 1 && !OnMapLevel(y); }

void SetMapLevel(float ground);
void OpenDungeonMap(int d);
// The Hollow Hall a place is the way into (-1: none): a Fallen Crypt (a cave with a map of its own since 2026-11-25)
// whose box holds a hall's overworld entrance. Five of the six halls have one (dungeons 22, 32, 41, 100, 120).
int HallOfEntrance(int d) {
    if (d < static_cast<int>(kOtherFirst) || d >= static_cast<int>(g_dungeonCount)) return -1;
    const Dungeon& g = g_dungeons[d];
    for (int h = 0; h < static_cast<int>(kHallCount); ++h) {
        const Dungeon& hall = g_dungeons[h];
        if (hall.entX == 0.0f && hall.entZ == 0.0f) continue;
        if (hall.entX >= g.minX - 5.0f && hall.entX <= g.maxX + 5.0f && hall.entZ >= g.minZ - 5.0f && hall.entZ <= g.maxZ + 5.0f) return h;
    }
    return -1;
}
uint32_t g_mapOpenSerial = 0; // counts the map's openings (the dungeon map's fog is read again each time)
// When the World Map opens
void OnMapOpen(uint8_t* client) {
    ++g_mapOpenSerial;
    g_mapDungeon = -1;
    g_mapOverworld = false;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!client || !GetHudPlayerWorldPos(client, x, z) || !LocalPlayerY(client, y)) return;
    // The dungeon's floor nearest you; on a wall top or a ledge with none in reach, the hall you were last seen in
    const int run = NearestRun(x, y, z, true);
    if (run >= 0) g_mapDungeon = g_runDungeon[run];
    else if (InHall(x, y, z) && g_curDungeon >= 0) g_mapDungeon = g_curDungeon;
    else return;
    // Standing in the Fallen Crypt that leads into a Hollow Hall, the map is the hall's: its floors and its Return
    // Beacons, as the hall's pin opens it. The crypt's own map opened there instead, titled "Hollow Halls" after the
    // pin, with one floor and no beacons ("Hollow halls is still missing all the floors and beacons it used to have
    // like in the shipping version of the mod", the user, 2026-11-29, standing in the Springlands crypt). The
    // minimap still shows the crypt round you.
    if (const int hall = HallOfEntrance(g_mapDungeon); hall >= 0) {
        OpenDungeonMap(hall);
        return;
    }
    g_mapPx = x;
    g_mapPz = z;
    SetMapLevel(GroundUnder(x, y, z));
    // (the floor and level you stand on: PlaceLevel, as the minimap)
    int floor = -1, level = 0;
    PlaceLevel(g_mapDungeon, x, y, z, floor, level);
    if (FloorCount(g_mapDungeon) > 1 && floor != g_mapFloor) SelectFloor(floor);
    if (DetailLevels(g_mapDungeon, g_mapFloor)) ApplyLevel(level, false);
}

// The map's level round a height: a vault or spire on the floor holding it, else that height and 8 m up or down
void SetMapLevel(float ground) {
    g_mapPy = ground;
    // A vault or spire opens on the floor you're on
    g_mapFloor = -1;
    g_mapBand = 8.0f;
    g_mapLo = g_mapPy - 8.0f;
    g_mapHi = g_mapPy + 8.0f;
    if (FloorCount(g_mapDungeon) > 1) {
        // Your own floor round where you stand, not its pads: a floor holds levels a wall's height apart (a spire's
        // 973 m hallway over its 965 m floor, no teleporter between): from below the hallway is a wall, from on it the
        // floor below is
        SelectFloor(FloorAt(g_mapDungeon, ground));
        const int i = g_mapFloor, n = FloorCount(g_mapDungeon);
        const float floorLo = i > 0 ? FloorTop(g_mapDungeon, i - 1) : -1e9f;
        const float floorHi = i + 1 < n ? FloorTop(g_mapDungeon, i) : 1e9f;
        g_mapPy = ground;
        g_mapLo = std::max(floorLo, ground - 4.0f);
        g_mapHi = std::min(floorHi, ground + 5.0f);
        g_mapBand = (g_mapHi - g_mapLo) * 0.5f + 1000.0f; // the grid's cache key (apart from a pick by the buttons)
    }
    // (with full-detail levels: the level holding it, where the map was opened)
    if (DetailLevels(g_mapDungeon, g_mapFloor)) {
        LevelPos at(g_mapPx, g_mapPz);
        ApplyLevel(LevelAt(g_mapDungeon, g_mapFloor, ground), false);
    }
}

// dev (map op floorat): the dungeon and floor the map would open on for someone standing at a spot (as OnMapOpen and
// SetMapLevel work it out, without touching the map), for testing floors where the character is not
bool MapFloorAtForDev(float x, float y, float z, int& d, int& number, int& total) {
    d = -1, number = -1, total = 0;
    if (!Load()) return false;
    const int run = NearestRun(x, y, z, true);
    if (run < 0) return false;
    d = g_runDungeon[run];
    int floor = -1, level = 0;
    PlaceLevel(d, x, y, z, floor, level);
    number = LevelsBelow(d, floor) + level;
    total = LevelTotal(d, floor);
    return true;
}

// A trap (or door, switch, barrier) shows on the level the map shows: in the dungeon's box, with ground of the
// dungeon near it, on the level shown
bool TrapShown(const Trap& tr) {
    if (!NearDungeon(tr.x, tr.z, g_mapDungeon)) return false;
    const size_t i = tr.kind >= 10 ? static_cast<size_t>(&tr - g_traps.data()) : g_traps.size();
    const bool alt = i < g_traps.size() && g_trapAltY.size() == g_traps.size() && !std::isnan(g_trapAltY[i]);
    if (!NearAFloor(g_mapDungeon, tr.x, tr.y, tr.z) && !(alt && NearAFloor(g_mapDungeon, tr.x, g_trapAltY[i], tr.z))) return false;
    LevelPos at(tr.x, tr.z);
    return TrapOnLevel(tr, OnMapLevel);
}
bool MapHidesChest(size_t chest);
// dev (map op census): for a dungeon, on how many of its floors each chest, beacon, teleporter pad and trap (doors
// and switches among them) shows, by the map's own tests: each should show on exactly one. The map's state is put back.
void FloorCensusForDev(int d) {
    if (!Load() || d < 0 || d >= static_cast<int>(g_dungeonCount)) return;
    const int sD = g_mapDungeon, sF = g_mapFloor, sL = g_mapLevel;
    const float sLo = g_mapLo, sHi = g_mapHi, sPy = g_mapPy, sBand = g_mapBand, sPx = g_mapPx, sPz = g_mapPz;
    const bool sOver = g_mapOverworld, sRefit = g_mapRefit;
    g_mapDungeon = d, g_mapOverworld = false;
    std::vector<std::pair<int, int>> floors;
    const int nF = FloorCount(d);
    if (nF > 1) {
        for (int f = 0; f < nF; ++f)
            for (int l = 0; l < std::max(1, LevelCount(d, f)); ++l) floors.push_back({f, l});
    } else {
        for (int l = 0; l < std::max(1, LevelCount(d, -1)); ++l) floors.push_back({-1, l});
    }
    const Dungeon& g = g_dungeons[d];
    const size_t nb = g.Beacons(), np = g.Pads() + g.Exits();
    std::vector<int> chest(kTotalChestCount, 0), beacon(nb, 0), pad(np, 0), trap(g_traps.size(), 0);
    for (const auto& [f, l] : floors) {
        if (nF > 1) SelectFloor(f);
        else g_mapFloor = -1, g_mapPy = (g_minY[d] + g_maxY[d]) * 0.5f, g_mapLo = g_minY[d] - 4.0f, g_mapHi = g_maxY[d] + 5.0f;
        if (DetailLevels(d, g_mapFloor)) ApplyLevel(l, true);
        for (size_t c = 0; c < kTotalChestCount; ++c)
            if (!MapHidesChest(c)) ++chest[c];
        for (size_t i = 0; i < nb + np; ++i) {
            const Beacon& b = g_beacons[g.firstBeacon + i];
            LevelPos at(b.x, b.z);
            const bool hidden = (g_mapFloor >= 0 && FloorAt(d, b.y) != g_mapFloor) || OffMapLevel(b.y);
            if (!hidden) ++(i < nb ? beacon[i] : pad[i - nb]);
        }
        for (size_t i = 0; i < g_traps.size(); ++i)
            if (TrapShown(g_traps[i])) ++trap[i];
    }
    // (a chest of the dungeon: one a hall owns, or one standing on a vault's own floor)
    int tally[4][3]{}; // chests, beacons, pads, traps: on one floor, on several, on none
    for (size_t c = 0; c < kTotalChestCount; ++c) {
        const ChestSpawn& sp = kChestSpawns[c];
        const float x = static_cast<float>(sp.px1) + static_cast<float>(sp.px0) / 65536.0f, y = static_cast<float>(sp.py1) + static_cast<float>(sp.py0) / 65536.0f;
        const float z = static_cast<float>(sp.pz1) + static_cast<float>(sp.pz0) / 65536.0f;
        const bool own = IsVault(d) ? kChestHall[c] == kChestNotInHalls && OnDungeonFloor(x, y, z, d) : kChestHall[c] == d;
        if (chest[c] == 1) ++tally[0][0];
        else if (chest[c] > 1) ++tally[0][1];
        else if (own) ++tally[0][2];
    }
    for (int n : beacon) ++tally[1][n == 1 ? 0 : n > 1 ? 1 : 2];
    for (int n : pad) ++tally[2][n == 1 ? 0 : n > 1 ? 1 : 2];
    for (size_t i = 0; i < g_traps.size(); ++i) {
        if (trap[i] == 1) ++tally[3][0];
        else if (trap[i] > 1) ++tally[3][1];
        else if (NearDungeon(g_traps[i].x, g_traps[i].z, d) && NearAFloor(d, g_traps[i].x, g_traps[i].y, g_traps[i].z)) ++tally[3][2];
    }
    if (g_log)
        g_log("Dev: census dungeon %d: %zu floors; chests on one floor %d, on several %d, on none %d; beacons %d / %d / %d; teleporter pads %d / %d / %d; traps, doors and switches %d / %d / %d",
              d, floors.size(), tally[0][0], tally[0][1], tally[0][2], tally[1][0], tally[1][1], tally[1][2], tally[2][0], tally[2][1], tally[2][2], tally[3][0],
              tally[3][1], tally[3][2]);
    g_mapDungeon = sD, g_mapFloor = sF, g_mapLevel = sL, g_mapLo = sLo, g_mapHi = sHi, g_mapPy = sPy, g_mapBand = sBand, g_mapPx = sPx, g_mapPz = sPz;
    g_mapOverworld = sOver, g_mapRefit = sRefit;
}

// Opened from the overworld on a dungeon's own pin (the user, 2026-11-25: "open the dungeon map by clicking the
// respective dungeon / temple icon"): its map at its way in, the level of its first beacon or reference point (a Hollow
// Hall's arrival), else its lowest floor
void OpenDungeonMap(int d) {
    if (!Load() || d < 0 || d >= static_cast<int>(g_dungeonCount)) return;
    const Dungeon& g = g_dungeons[d];
    g_mapDungeon = d;
    g_mapOverworld = false;
    g_mapPx = (g.minX + g.maxX) * 0.5f;
    g_mapPz = (g.minZ + g.maxZ) * 0.5f;
    float y = g_minY[d] + 1.0f;
    if (g.Beacons() + g.Pads() + g.Exits() > 0) {
        // (and its place: levels share heights, and the level is found by where the way in stands)
        y = g_beacons[g.firstBeacon].y;
        g_mapPx = g_beacons[g.firstBeacon].x, g_mapPz = g_beacons[g.firstBeacon].z;
    }
    SetMapLevel(y);
}

// Where the map centres when it opens or switches: the dungeon's middle, or its entrance in the overworld
bool MapFocus(float& x, float& z) {
    if (g_mapDungeon < 0) return false;
    const Dungeon& d = g_dungeons[g_mapDungeon];
    if (g_mapOverworld) {
        if (d.entX == 0.0f && d.entZ == 0.0f) return false;
        x = d.entX;
        z = d.entZ;
    } else {
        x = (d.minX + d.maxX) * 0.5f;
        z = (d.minZ + d.maxZ) * 0.5f;
    }
    return true;
}

bool MapActive() { return g_mapDungeon >= 0 && !g_mapOverworld; }
// The dungeon map's Return Beacon or teleport pad under the cursor and its spot, noted each frame it is hovered
// (DrawMapBeacons), so Embervale Teleport aims at it (MapHoveredIcon). A pad (a pair's or a one-way one) is marked
// keepOff: landing on it could set it off, so the teleport lands beside it.
struct HoverSpot {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    uint64_t tick = 0;
    char name[96]{}; // its title ("Return Beacon 2", "Teleporter A"): MapHoveredIconName
    bool keepOff = false; // a teleport pad: land beside it, not on it
} g_hoverSpot;
void NoteHoverSpot(float x, float y, float z, const char* name, bool keepOff) {
    g_hoverSpot.x = x, g_hoverSpot.y = y, g_hoverSpot.z = z, g_hoverSpot.tick = GetTickCount64(), g_hoverSpot.keepOff = keepOff;
    std::snprintf(g_hoverSpot.name, sizeof(g_hoverSpot.name), "%s", name ? name : "");
}
bool HoveredSpotKeepOff() { return g_hoverSpot.keepOff; }
bool HoveredBeacon(double* xyz) {
    if (!MapActive() || !g_hoverSpot.tick || GetTickCount64() - g_hoverSpot.tick > 150ULL || !(g_hoverSpot.y > 0.0f)) return false;
    xyz[0] = g_hoverSpot.x, xyz[1] = g_hoverSpot.y, xyz[2] = g_hoverSpot.z;
    return true;
}
const char* HoveredBeaconName() {
    double xyz[3];
    return HoveredBeacon(xyz) && g_hoverSpot.name[0] ? g_hoverSpot.name : nullptr;
}

// ---- floors (a vault's or spire's): floor i is {lowest, highest} m; it reaches halfway to the floors round it
int FloorCount(int d) { return d >= 0 && d < static_cast<int>(g_dungeonCount) ? static_cast<int>(g_dungeons[d].Floors()) : 0; }
const Beacon& FloorRec(int d, int i) {
    const Dungeon& g = g_dungeons[d];
    return g_beacons[g.firstBeacon + g.Beacons() + g.Pads() + g.Exits() + static_cast<uint32_t>(i)];
}
// The floor a height is on (0 the bottom); -1 without floors
// Where floor i ends and floor i + 1 begins: just under the next floor's lowest pad (1.5 m: the pad stands on its
// floor). A floor's pads are its bottom and its levels rise from them (the user, 2026-11-09: a spire's floor 4 has
// pads at 834 and its third level at 850, under floor 5's pad at 862; halfway between the pads called it floor 5).
// Walking links can't settle it: placed stairs aren't in the scan.
float FloorTop(int d, int i) {
    return std::max(FloorRec(d, i).y + 1.0f, FloorRec(d, i + 1).x - 1.5f);
}
int FloorAt(int d, float y) {
    const int n = FloorCount(d);
    for (int i = 0; i < n - 1; ++i) {
        if (y < FloorTop(d, i)) return i;
    }
    return n - 1;
}
// Shows floor i on the map: its middle as your level, its span (and 6 m) as the band still on it
void SelectFloor(int i) {
    const int n = FloorCount(g_mapDungeon);
    if (n <= 0) return;
    i = std::max(0, std::min(n - 1, i));
    const Beacon& f = FloorRec(g_mapDungeon, i);
    g_mapFloor = i;
    g_mapPy = (f.x + f.y) * 0.5f;
    g_mapLo = f.x - 4.0f;
    g_mapHi = f.y + 5.0f; // not 10: a 2 m thick wall's top 9 m up (a spire's) read as floor
    if (i > 0) g_mapLo = std::max(g_mapLo, FloorTop(g_mapDungeon, i - 1));
    if (i + 1 < n) g_mapHi = std::min(g_mapHi, FloorTop(g_mapDungeon, i));
    g_mapBand = (g_mapHi - g_mapLo) * 0.5f; // the grid's cache key
    // (with full-detail levels: the level its pads are on)
    if (DetailLevels(g_mapDungeon, i)) ApplyLevel(LevelAt(g_mapDungeon, i, g_mapPy), true);
}
// The map's floor one up (+1) or down (-1); true when it changed. With full-detail levels: the next level of the floor,
// past its last one the next floor's nearest.
bool StepFloor(int dir) {
    if (!MapActive()) return false;
    if (const auto* v = DetailLevels(g_mapDungeon, g_mapFloor)) {
        const int level = g_mapLevel + dir;
        if (level >= 0 && level < static_cast<int>(v->size())) {
            ApplyLevel(level, true);
            g_mapRefit = true;
            return true;
        }
        const int f = g_mapFloor + dir;
        if (g_mapFloor < 0 || f < 0 || f >= FloorCount(g_mapDungeon)) return false;
        SelectFloor(f);
        if (const auto* w = DetailLevels(g_mapDungeon, f)) ApplyLevel(dir > 0 ? 0 : static_cast<int>(w->size()) - 1, true);
        g_mapRefit = true;
        return true;
    }
    if (g_mapFloor < 0) return false;
    const int before = g_mapFloor;
    SelectFloor(g_mapFloor + dir);
    return g_mapFloor != before;
}
// The minimap's: your floor and the count in a vault or spire (false elsewhere or with one floor)
bool MinimapFloor(float px, float py, float pz, int& floor, int& count) {
    const int d = g_dungeonCount ? VaultAt(px, py, pz) : -1;
    if (d < 0) return false;
    int part = -1, level = 0;
    PlaceLevel(d, px, py, pz, part, level);
    count = LevelTotal(d, part);
    if (count < 2) return false;
    floor = LevelsBelow(d, part) + level;
    return true;
}
int g_mapFitStep = -1; // the zoom step (kMapZoomSteps index) that shows the whole dungeon: the map zooms out no further

// The dungeon map's box (world m) while it shows: the dungeon's floors and a margin round them, framed like the
// overworld map's edge
bool MapBounds(float& minX, float& minZ, float& maxX, float& maxZ) {
    if (!MapActive()) return false;
    const Dungeon& d = g_dungeons[g_mapDungeon];
    const float pad = std::max(24.0f, 0.06f * std::max(d.maxX - d.minX, d.maxZ - d.minZ));
    minX = d.minX - pad, minZ = d.minZ - pad, maxX = d.maxX + pad, maxZ = d.maxZ + pad;
    return true;
}

// The dungeon's size (m) while its map shows
bool MapExtent(float& w, float& h) {
    if (!MapActive()) return false;
    const Dungeon& d = g_dungeons[g_mapDungeon];
    w = d.maxX - d.minX;
    h = d.maxZ - d.minZ;
    return true;
}
// The level shown: its own cells' middle and size (a dungeon of several levels: the map centres and fits on the one
// shown, when it opens and when the floor buttons change it: "When stepping floors, center and fit the map on the new
// floor", the user, 2026-11-26. A Hollow Hall is 1.6 km long: fitted whole, the floor stepped to was a speck at the
// screen's edge). false: the dungeon whole (MapFocus, MapExtent)
bool MapLevelView(float& x, float& z, float& w, float& h) {
    if (!MapActive() || LevelTotal(g_mapDungeon, g_mapFloor) < 2) return false;
    float x0 = 0.0f, z0 = 0.0f, x1 = 0.0f, z1 = 0.0f;
    bool compact=false;
    if (!LevelBox(g_mapDungeon, g_mapFloor, g_mapLevel, x0, z0, x1, z1, compact)) return false;
    x = (x0 + x1) * 0.5f, z = (z0 + z1) * 0.5f;
    if (compact) {
        // One metre for the scanned walls and one for padding per side.
        w=x1-x0+4;
        h=z1-z0+4;
        return true;
    }
    w = std::max(48.0f, x1 - x0 + 16.0f), h = std::max(48.0f, z1 - z0 + 16.0f);
    // A floor can be most of a Hollow Hall since floors that do not lie over each other share one (floors.py _sheets,
    // 2026-11-29: 12 floors became 3, the first a kilometre long). Fitted whole it is a thread: at most 320 m of it,
    // round where you stood when the map opened (held inside the floor's box).
    constexpr float kMost = 320.0f;
    if (w > kMost) x = std::max(x0 + kMost * 0.5f, std::min(x1 - kMost * 0.5f, g_mapPx)), w = kMost;
    if (h > kMost) z = std::max(z0 + kMost * 0.5f, std::min(z1 - kMost * 0.5f, g_mapPz)), h = kMost;
    return true;
}

// While the dungeon map shows it is that dungeon's own map: anything elsewhere (another dungeon, the corner's empty
// rock, the overworld) is hidden
// On the overworld map (and its view from inside a hall) the world's north-west corner shows nothing: the Hollow
// Halls are carved in its rock and there is no island there (no level area), so all it holds is the halls' places
// and the rock around them; the dungeon map shows them
namespace spin {
bool ToScreen(float left, float top, float right, float bottom, float x, float y, float z, float& sx, float& sy);
extern bool g_on;       // dungeon_spin.inl
extern bool g_ownQuery; // its own pins asking (below): the map's rules, not "everything hidden"
}
bool InCorner(float x, float z) { return x < kCornerMaxX && z > kCornerMinZ; }
bool MapHides(float x, float z) {
    // The spin view draws its own pins where they stand in 3D: everything placed on the flat map (the game's markers,
    // the mod's chests in the game's arrays, its own flat icons) drifted across it (2026-11-25)
    if (spin::g_on && !spin::g_ownQuery) return true;
    const bool corner = InCorner(x, z);
    if (!MapActive()) return corner;
    if (IsVault(g_mapDungeon)) return !NearDungeon(x, z, g_mapDungeon); // a vault's map: only its own box
    return !corner || !NearDungeon(x, z, g_mapDungeon);
}
// A vault's map: what lies far above or below its floors (the island's ground under it, a Night Sanctum beneath) is
// not in it
bool VaultMapHidesHeight(float y) {
    return MapActive() && IsVault(g_mapDungeon) && (y < g_minY[g_mapDungeon] - 20.0f || y > g_maxY[g_mapDungeon] + 25.0f);
}

// On one of dungeon d's own floors: one within 4 m around and 6 m up or down (a chest stands on its floor)
bool OnDungeonFloor(float x, float y, float z, int d, int reach, float up) {
    if (!g_runs) return false;
    const int xc = static_cast<int>(std::floor(x)), zc = static_cast<int>(std::floor(z));
    for (int zz = zc - reach; zz <= zc + reach; ++zz) {
        if (zz < static_cast<int>(g_z0) || zz >= static_cast<int>(g_z0 + g_rows)) continue;
        const uint32_t r = static_cast<uint32_t>(zz) - g_z0;
        for (uint32_t i = g_rowStart[r]; i < g_rowStart[r + 1]; ++i) {
            const Run& run = g_runs[i];
            if (g_runDungeon[i] != d || xc + reach < run.x0 || xc - reach >= run.x0 + run.length) continue;
            if (std::fabs(run.Y() - y) <= up) return true;
        }
    }
    return false;
}

// A chest by its hall (chest_halls.h), not by where it is on the map: the halls are stacked over each other
constexpr float kNoHallChestHeight = 30.0f; // a chest of no hall (1, far from them all) shows only this near your height

bool MapHidesChest(size_t chest) {
    if (spin::g_on && !spin::g_ownQuery) return true; // (as MapHides)
    const ChestSpawn& sp = kChestSpawns[chest];
    const float x = static_cast<float>(sp.px1) + static_cast<float>(sp.px0) / 65536.0f;
    const float z = static_cast<float>(sp.pz1) + static_cast<float>(sp.pz0) / 65536.0f;
    LevelPos at(x, z);
    if (!MapActive()) return InCorner(x, z);
    const uint8_t hall = kChestHall[chest];
    if (IsVault(g_mapDungeon)) { // a vault's or spire's: the island's chests standing on its own floors (no hall's)
        const float y = static_cast<float>(sp.py1) + static_cast<float>(sp.py0) / 65536.0f;
        return hall != kChestNotInHalls || !OnDungeonFloor(x, y, z, g_mapDungeon) ||
               (g_mapFloor >= 0 && FloorAt(g_mapDungeon, y) != g_mapFloor) || OffMapLevel(y); // only the floor and level shown's
    }
    if (hall == kChestNotInHalls) return true;
    const float y = static_cast<float>(sp.py1) + static_cast<float>(sp.py0) / 65536.0f;
    if (hall != kChestNoHall) return hall != g_mapDungeon || OffMapLevel(y);
    return !NearDungeon(x, z, g_mapDungeon) || std::fabs(y - g_mapPy) > kNoHallChestHeight;
}

// On the minimap: only the hall you're in has its chests there (py: your height)
bool MinimapHidesChest(size_t chest, float px, float py, float pz) {
    const uint8_t hall = kChestHall[chest];
    // In a vault or spire (its plan on the minimap): only the chests on its own floors, not the ground's round it
    const int vault = Load() ? VaultAt(px, py, pz) : -1;
    if (vault >= 0 && hall == kChestNotInHalls) {
        const ChestSpawn& sp = kChestSpawns[chest];
        const float cy = static_cast<float>(sp.py1) + static_cast<float>(sp.py0) / 65536.0f;
        if (FloorCount(vault) > 1 && FloorAt(vault, cy) != FloorAt(vault, py)) return true; // your floor's only
        return !OnDungeonFloor(static_cast<float>(sp.px1) + static_cast<float>(sp.px0) / 65536.0f, cy,
                               static_cast<float>(sp.pz1) + static_cast<float>(sp.pz0) / 65536.0f, vault);
    }
    if (hall == kChestNotInHalls) return false;
    if (!InCorner(px, pz)) return true;
    if (hall == kChestNoHall) {
        const ChestSpawn& sp = kChestSpawns[chest];
        const float y = static_cast<float>(sp.py1) + static_cast<float>(sp.py0) / 65536.0f;
        return std::fabs(y - py) > kNoHallChestHeight;
    }
    return g_curDungeon >= 0 && hall != g_curDungeon;
}
// The minimap in a vault or spire with floors: a marker at height y on another floor than yours (lore notes,
// bosses, deposits: as the chests and pads)
bool MinimapOtherFloor(float x, float y, float z, float px, float py, float pz) {
    const int site = Load() ? VaultAt(px, py, pz) : -1;
    if (site < 0 || FloorCount(site) <= 1 || !NearDungeon(x, z, site)) return false;
    return FloorAt(site, y) != FloorAt(site, py);
}
// wide: a lore note, boss or unique item, which can lie a room's width from any floor (Tome of Agony, 11 m from the
// Kindle Waste hall's floor, over another hall's): the floor nearest it is looked for further out. Only these few: it
// is too slow for every ore in the rock.
bool MapHidesAt(float x, float y, float z, bool wide = false) {
    if (MapHides(x, z)) return true;
    if (!MapActive()) return false;
    LevelPos at(x, z);
    // a vault's or spire's: only what's on the floor shown (a lore note on floor 1 showed on all five, 2026-11-09)
    if (IsVault(g_mapDungeon))
        return VaultMapHidesHeight(y) || (g_mapFloor >= 0 && FloorAt(g_mapDungeon, y) != g_mapFloor) || OffMapLevel(y);
    int run = NearestRun(x, y, z, true);
    if (run < 0 && wide) run = NearestRun(x, y, z, true, 48);
    return (run >= 0 && g_runDungeon[run] != g_mapDungeon) || OffMapLevel(y);
}

// A grave (a game pin with its own height) lies on the floor the dungeon map shows
bool GraveOnShownFloor(float x, float y, float z) {
    if (!MapActive()) return true;
    int floor = -1, level = 0;
    PlaceLevel(g_mapDungeon, x, y, z, floor, level);
    if (g_mapFloor >= 0 && floor != g_mapFloor) return false;
    return LevelCount(g_mapDungeon, g_mapFloor) < 2 || level == g_mapLevel;
}
// A custom pin made on a dungeon's map: the game gives every pin the height 0, and one made on a dungeon map takes that
// map's level as its height (shared_pins.inl LiftToMapLevel), so a pin with a height is a dungeon's. It shows on its
// dungeon's map, on its own level, and not on the overworld map ("it's getting created on the over world map, not the
// dungeon map. I don't want it on the overworld map", the user, 2026-11-25). Cinder's Cradle's islands are part of
// the overworld: a pin made on their map shows on both.
bool DungeonPinHidden(float x, float y, float z) {
    if (y <= 1.0f || !Load()) return false;
    if (!MapActive()) {
        if (g_islandDungeon >= 0) {
            const Dungeon& v = g_dungeons[g_islandDungeon];
            if (x >= v.minX - 16.0f && x <= v.maxX + 16.0f && z >= v.minZ - 16.0f && z <= v.maxZ + 16.0f) return false;
        }
        return true;
    }
    if (FloorCount(g_mapDungeon) > 1 && g_mapFloor >= 0 && FloorAt(g_mapDungeon, y) != g_mapFloor) return true;
    LevelPos at(x, z);
    return OffMapLevel(y);
}

// HD images use hdpool: fixed native allocations, updated in place before BeginFrame.
// No calls to the screenshot loader, no refunds, and no per-content native allocation.

// ---- HD maps, rendered by the mod: each dungeon seen from above with the game's own textures, at whatever detail the
// zoom needs. The textures ship as hd/mat_<id>.png with hd/materials.txt (tools/resources/make_halls_hd.py textures:
// "<material> <repeats a metre> <png>"; decoded with Windows' image decoder). When the map opens, every 1 m column of
// the dungeon gets the floor nearest the height you stand at (as the plan) and a light from the north-west by those
// heights; tiles of 256 px are rendered from that on a thread of their own, only the ones on screen, at 1 to 16 px a
// metre (the zoom's power of two at or below it), floors not on your level dimmed. Coarser tiles stand in while finer
// ones render. Native GPU slots are reused as tile contents change.
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

bool DecodePng(const std::wstring& path, std::vector<uint32_t>& rgba, int& w, int& h) {
    const HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    bool ok = false;
    IWICImagingFactory* factory = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* conv = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
        SUCCEEDED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                     &decoder)) &&
        SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateFormatConverter(&conv)) &&
        SUCCEEDED(conv->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0,
                                   WICBitmapPaletteTypeCustom))) {
        UINT uw = 0, uh = 0;
        conv->GetSize(&uw, &uh);
        if (uw && uh && uw <= 8192 && uh <= 8192) {
            w = static_cast<int>(uw);
            h = static_cast<int>(uh);
            rgba.resize(static_cast<size_t>(w) * h);
            ok = SUCCEEDED(conv->CopyPixels(nullptr, uw * 4, uw * uh * 4, reinterpret_cast<BYTE*>(rgba.data())));
        }
    }
    if (conv) conv->Release();
    if (frame) frame->Release();
    if (decoder) decoder->Release();
    if (factory) factory->Release();
    if (SUCCEEDED(init)) CoUninitialize();
    return ok;
}

// The materials' textures
struct MatTex {
    int w = 0, h = 0;
    float tiling = 0.0f; // repeats a metre
    std::vector<uint32_t> rgba;
    // For the full-detail maps (Detail, below): smaller copies (each half the last, down to 8 px) so a texture drawn
    // small isn't noise, and how much to lift it (the game's blocks are near black)
    std::vector<std::vector<uint32_t>> mips;
    float gain = 1.0f;
};
void BuildMips(MatTex& t) {
    if (!t.w || t.w != t.h) return;
    double lum = 0.0;
    for (const uint32_t px : t.rgba) lum += (px & 0xff) + ((px >> 8) & 0xff) + ((px >> 16) & 0xff);
    lum /= 3.0 * 255.0 * static_cast<double>(t.rgba.size());
    t.gain = static_cast<float>(std::pow(0.42 / std::max(lum, 0.02), 0.75));
    const std::vector<uint32_t>* src = &t.rgba;
    for (int size = t.w / 2; size >= 8; size /= 2) {
        std::vector<uint32_t> m(static_cast<size_t>(size) * size);
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                uint32_t c[3]{};
                for (int k = 0; k < 4; ++k) {
                    const uint32_t px = (*src)[static_cast<size_t>(y * 2 + (k >> 1)) * (size * 2) + x * 2 + (k & 1)];
                    c[0] += px & 0xff, c[1] += (px >> 8) & 0xff, c[2] += (px >> 16) & 0xff;
                }
                m[static_cast<size_t>(y) * size + x] = 0xff000000u | ((c[2] / 4) << 16) | ((c[1] / 4) << 8) | (c[0] / 4);
            }
        t.mips.push_back(std::move(m));
        src = &t.mips.back();
    }
}
MatTex g_matTex[256];
std::atomic<int> g_texState{0}; // 0 not asked, 1 loading, 2 ready, 3 failed

void LoadTextures() {
    FILE* f = nullptr;
    int loaded = 0;
    if (fopen_s(&f, greeneye::DataPath("hd\\materials.txt"), "r") == 0 && f) {
        int mat = 0;
        float tiling = 0.0f;
        char file[64]{};
        while (std::fscanf(f, "%d %f %63s", &mat, &tiling, file) == 3) {
            if (mat < 0 || mat > 255 || !(tiling > 0.0f)) continue;
            char rel[96];
            std::snprintf(rel, sizeof(rel), "hd\\%s", file);
            const std::string path = greeneye::DataPath(rel);
            MatTex& t = g_matTex[mat];
            if (DecodePng(std::wstring(path.begin(), path.end()), t.rgba, t.w, t.h)) {
                t.tiling = tiling;
                // The Hollow Halls' dark red marble (179): under the map's even light it is a saturated red field,
                // "these red floors show up too bright on 2d maps and old 3d map. It looks like lava" (the user,
                // 2026-11-29; 183 52 28 on the minimap). Half its colour and three quarters its brightness.
                if (mat == 179)
                    for (uint32_t& px : t.rgba) {
                        const float c0 = static_cast<float>(px & 0xffu), c1 = static_cast<float>((px >> 8) & 0xffu), c2 = static_cast<float>((px >> 16) & 0xffu);
                        const float grey = (c0 + c1 + c2) / 3.0f;
                        const auto tone = [&](float c) { return static_cast<uint32_t>(std::max(0.0f, std::min(255.0f, (grey + (c - grey) * 0.5f) * 0.75f))); };
                        px = (px & 0xff000000u) | tone(c0) | (tone(c1) << 8) | (tone(c2) << 16);
                    }
                BuildMips(t);
                ++loaded;
            }
        }
        std::fclose(f);
    }
    if (g_log) g_log("Hollow Halls: %d floor textures loaded for the HD maps", loaded);
    g_texState = loaded ? 2 : 3;
}

// The columns a map shows: per 1 m, the floor drawn (its height and material), its light and whether it's dimmed.
// The dungeon map's: the floor nearest the height you stood at when it opened, dimmed off your level; the minimap's:
// the floor you'd walk to (Flood), dimmed where you can't walk to it from here.
// ---- full-detail maps (the user, 2026-11-25: "I still want an HD view ... I don't feel it is detailed enough", then
// "finish this feature for all the dungeons"). Baked from the game's own 0.5 m voxels (tools/resources bake_all.py:
// mock_volume.py + mock_render.py): each dungeon floor in areas of 256 m, data/detail/d<dungeon>_f<floor>_a<n>.bin
// (floor 0 for a dungeon without floors). An area: one 0.5 m cell a column, rows south first: the sun on it (smooth
// surfaces, cast shadows), what darkens it (corners, drops, steps; 200 = 1), flags (1 a wall or rock cut 3 m over the
// floor you walk on, 2 empty space, 3 a wall's rim), its material (blended where materials meet) and its height (u16,
// 1/16 m over yBase; a wall's: where it is cut). File: "DET3", i32 x0, z0 (m), w, h (cells), f32 yBase, u32 raw size,
// then the five arrays packed with Windows' Compression API (XPRESS with Huffman; unpacked by xpress_huff.h).
// (xpress_huff.h, included at the top of map_key_panel.cpp; not cabinet.dll: Wine has no CreateDecompressor)
struct Detail {
    int x0 = 0, z0 = 0, w = 0, h = 0;
    float yBase = 0.0f;
    std::vector<uint8_t> sun, mul, flags, mat;
    std::vector<uint16_t> height;
    bool Holds(float x, float z) const { return x >= x0 && z >= z0 && x < x0 + w * 0.5f && z < z0 + h * 0.5f; }
};
struct DetailHead {
    char magic[4];
    int32_t x0, z0, w, h;
    float yBase;
    uint32_t raw;
};
static_assert(sizeof(DetailHead) == 28, "detail file header");
std::shared_ptr<const Detail> LoadDetail(const std::string& path,bool gallery) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f) return nullptr;
    DetailHead head{};
    std::vector<uint8_t> packed, raw;
    bool ok = std::fread(&head, sizeof(head), 1, f) == 1 && std::memcmp(head.magic, "DET3", 4) == 0 && head.w > 0 && head.h > 0 &&
              head.w <= 2048 && head.h <= 2048 && head.raw == static_cast<uint32_t>(head.w) * head.h * 6u;
    if (ok) {
        std::fseek(f, 0, SEEK_END);
        const long size = std::ftell(f);
        std::fseek(f, sizeof(head), SEEK_SET);
        ok = size > static_cast<long>(sizeof(head)) && size < (64 << 20);
        if (ok) {
            packed.resize(static_cast<size_t>(size) - sizeof(head));
            ok = std::fread(packed.data(), 1, packed.size(), f) == packed.size();
        }
    }
    std::fclose(f);
    if (ok) {
        raw.resize(head.raw);
        ok = xpress::UnpackCompressApi(packed.data(), packed.size(), raw.data(), raw.size());
    }
    if (!ok) return nullptr;
    auto d = std::make_shared<Detail>();
    d->x0 = head.x0, d->z0 = head.z0, d->w = head.w, d->h = head.h, d->yBase = head.yBase;
    const size_t n = static_cast<size_t>(head.w) * head.h;
    d->sun.assign(raw.begin(), raw.begin() + n);
    d->mul.assign(raw.begin() + n, raw.begin() + 2 * n);
    d->flags.assign(raw.begin() + 2 * n, raw.begin() + 3 * n);
    d->mat.assign(raw.begin() + 3 * n, raw.begin() + 4 * n);
    d->height.resize(n);
    std::memcpy(d->height.data(), raw.data() + 4 * n, n * 2);
    if (gallery) live_floor::gallery_plan::Filter(*d);
    return d;
}

// A dungeon floor's areas: their boxes from the files' headers when the floor is first asked for, each area's data
// read the first time something of it is drawn (on the tile thread or the UI's), kept after
struct DetailSet {
    struct Area {
        int x0 = 0, z0 = 0, w = 0, h = 0;
        std::string path;
        std::mutex lock;
        std::shared_ptr<const Detail> data;
        bool tried = false;
        bool Holds(float x, float z) const { return x >= x0 && z >= z0 && x < x0 + w * 0.5f && z < z0 + h * 0.5f; }
    };
    bool gallery=false;
    std::vector<std::unique_ptr<Area>> areas;
    float minX = 1e9f, minZ = 1e9f, maxX = -1e9f, maxZ = -1e9f;
    int AreaAt(float x, float z) const {
        for (size_t i = 0; i < areas.size(); ++i)
            if (areas[i]->Holds(x, z)) return static_cast<int>(i);
        return -1;
    }
    std::shared_ptr<const Detail> Get(int i) const {
        if (i < 0 || i >= static_cast<int>(areas.size())) return nullptr;
        Area& a = *areas[i];
        std::lock_guard<std::mutex> guard(a.lock);
        if (!a.tried) {
            a.tried = true;
            a.data = LoadDetail(a.path,gallery);
            if (!a.data && g_log) g_log("Hollow Halls: full-detail area %s unreadable", a.path.c_str());
        }
        return a.data;
    }
    std::shared_ptr<const Detail> At(float x, float z) const { return Get(AreaAt(x, z)); }
};
std::map<int, std::shared_ptr<const DetailSet>> g_detailSets;
// A level's areas (of a floor; 0 without floors); null when it has none
std::shared_ptr<const DetailSet> DetailsFor(int dungeon, int floor, int level) {
    if (dungeon < 0) return nullptr;
    floor = std::max(0, floor), level = std::max(0, level);
    const int key = (dungeon * 256 + floor) * 256 + level;
    if (const auto it = g_detailSets.find(key); it != g_detailSets.end()) return it->second;
    auto& slot = g_detailSets[key];
    auto set = std::make_shared<DetailSet>();
    const auto* levels = DetailLevels(dungeon, floor);
    const int fileLevel = levels && level < static_cast<int>(levels->size()) ? (*levels)[level].fileLevel : level;
    set->gallery=live_floor::gallery_plan::Applies(dungeon,floor,fileLevel);
    for (int a = 0; a < 256; ++a) {
        char rel[64];
        std::snprintf(rel, sizeof(rel), "detail\\d%d_f%d_l%d_a%d.bin", dungeon, floor, fileLevel, a);
        const std::string path = greeneye::DataPath(rel);
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "rb") != 0 || !f) break;
        DetailHead head{};
        const bool ok = std::fread(&head, sizeof(head), 1, f) == 1 && std::memcmp(head.magic, "DET3", 4) == 0 && head.w > 0 && head.h > 0;
        std::fclose(f);
        if (!ok) continue;
        auto area = std::make_unique<DetailSet::Area>();
        area->x0 = head.x0, area->z0 = head.z0, area->w = head.w, area->h = head.h, area->path = path;
        set->minX = std::min(set->minX, static_cast<float>(head.x0)), set->minZ = std::min(set->minZ, static_cast<float>(head.z0));
        set->maxX = std::max(set->maxX, head.x0 + head.w * 0.5f), set->maxZ = std::max(set->maxZ, head.z0 + head.h * 0.5f);
        set->areas.push_back(std::move(area));
        // An upgrade can leave obsolete numbered tiles beside a newly compact plan.
        if (a == 0 && dungeon >= static_cast<int>(kCaveFirst) && !IsIslands(dungeon)) {
            const auto* levels = DetailLevels(dungeon, floor);
            if (levels && level >= 0 && level < static_cast<int>(levels->size())) {
                const auto& grid = (*levels)[level];
                if (grid.w && grid.h && head.x0 <= grid.x0 && head.z0 <= grid.z0 &&
                    set->maxX >= grid.x0 + grid.w * 2 && set->maxZ >= grid.z0 + grid.h * 2) break;
            }
        }
    }
    if (!set->areas.empty()) slot = set;
    if (g_log && slot) g_log("Hollow Halls: dungeon %d floor %d level %d has %zu full-detail areas", dungeon, floor, level, set->areas.size());
    return slot;
}
// The areas of the level the map shows
std::shared_ptr<const DetailSet> MapDetails() { return DetailsFor(g_mapDungeon, g_mapFloor, g_mapLevel); }

struct LevelGrid {
    std::shared_ptr<const DetailSet> details; // the floor's full-detail areas (drawn in the plan's place)
    // Fog of war on the dungeon map, as the overworld's (the user, 2026-11-25: "let's also support fog of war, same as
    // the overworld map"): the game's own explored state per 4 m cell of the dungeon's box when the map opened (0 / 255),
    // and the Fog setting then (0 Explored: what you haven't seen is not drawn; 1 Hybrid: dimmed; 2 Reveal All). Not in
    // the Hollow Halls: the game's fog never clears in their corner of the world.
    std::vector<uint8_t> fog;
    int fogMode = 2, fogW = 0, fogH = 0;
    // How much of a spot shows: 1 seen ... 0 unseen and hidden (Hybrid: 0.3), soft across a cell
    float FogAt(float wx, float wz) const {
        if (fogMode == 2 || fog.empty()) return 1.0f;
        const float fx = (wx - x0) / 4.0f - 0.5f, fz = (wz - (z1 - h)) / 4.0f - 0.5f;
        const int ix = std::max(0, std::min(fogW - 2, static_cast<int>(std::floor(fx))));
        const int iz = std::max(0, std::min(fogH - 2, static_cast<int>(std::floor(fz))));
        const float ax = std::max(0.0f, std::min(1.0f, fx - ix)), az = std::max(0.0f, std::min(1.0f, fz - iz));
        const uint8_t* p = fog.data() + static_cast<size_t>(iz) * fogW + ix;
        const float seen = ((p[0] * (1 - ax) + p[1] * ax) * (1 - az) + (p[fogW] * (1 - ax) + p[fogW + 1] * ax) * az) / 255.0f;
        return fogMode == 0 ? seen : 0.3f + 0.7f * seen;
    }
    uint32_t gen = 0;
    int kind = 0;                      // 0 the dungeon map's, 1 the minimap's
    int x0 = 0, z1 = 0, w = 0, h = 0;  // world: x0 west edge, z1 north edge (exclusive); row 0 north
    std::vector<int16_t> y;            // -1: no floor
    std::vector<uint8_t> mat;
    std::vector<uint8_t> shade;        // light x 128
    std::vector<uint8_t> dim;          // 1: another level; 2: far below (a drop: an open balcony over a spire's base)
    int At(int x, int z) const {
        const int c = x - x0, r = z1 - 1 - z;
        return c < 0 || r < 0 || c >= w || r >= h ? -1 : r * w + c;
    }
};
std::atomic<uint32_t> g_levelGen{0};
constexpr float kLevelBandM = 8.0f; // up or down: still your level
constexpr float kRockReachM = 20.0f; // bare rock on the dungeon map: this near where you stand
// A floor this far under your level is a drop, not a room beside you: drawn far darker (dim 2). Off a spire's open
// balcony the next floor down is its base plaza, 100 m below; at the ordinary dim it read as a hall.
constexpr float kDropM = 30.0f;

std::shared_ptr<LevelGrid> NewLevelGrid(int kind, int x0, int z1, int w, int h) {
    auto g = std::make_shared<LevelGrid>();
    g->gen = ++g_levelGen;
    g->kind = kind;
    g->x0 = x0;
    g->z1 = z1;
    g->w = w;
    g->h = h;
    const size_t n = static_cast<size_t>(w) * h;
    g->y.assign(n, -1);
    g->mat.assign(n, 0);
    g->shade.assign(n, 128);
    g->dim.assign(n, 0);
    return g;
}

// Light from the north-west by the heights: a rise toward it darkens, a fall brightens (missing neighbours: level)
void ShadeLevelGrid(LevelGrid& g) {
    for (int r = 0; r < g.h; ++r)
        for (int c = 0; c < g.w; ++c) {
            const size_t i = static_cast<size_t>(r) * g.w + c;
            if (g.y[i] < 0) continue;
            // Only slopes on this cell's own level (steps, ramps): a neighbour on another level or more than 3 m up or
            // down (a wall's column holds some other floor) counts as level ground. It shaded both sides of every wall
            // and pillar row hard dark / bright, soft bars that read as walls across open floor (2026-11-09).
            auto hAt = [&](int rr, int cc) {
                if (rr < 0 || cc < 0 || rr >= g.h || cc >= g.w) return static_cast<int>(g.y[i]);
                const size_t n = static_cast<size_t>(rr) * g.w + cc;
                const int v = g.y[n];
                return v < 0 || g.dim[n] != g.dim[i] || std::abs(v - g.y[i]) > 3 ? static_cast<int>(g.y[i]) : v;
            };
            const float gx = (hAt(r, c + 1) - hAt(r, c - 1)) * 0.5f, gz = (hAt(r + 1, c) - hAt(r - 1, c)) * 0.5f;
            const float light = std::max(0.55f, std::min(1.3f, 1.0f + 0.12f * (-gx - gz)));
            g.shade[i] = static_cast<uint8_t>(std::min(255L, std::lround(light * 128.0f)));
        }
}

// Per 1 m column: the floor nearest your level. Off your level (dimmed), a roof gives way to the floor under it: built
// blocks with a floor 4 m or more below and none over them (the walking test climbs a building's walls, so its roof
// counts as a floor; from far above it would hide the room under it)
// Per 1 m column of the box (x0 .. x0 + w, z1 - h .. z1) of dungeon d: its floor in the band lo .. hi nearest py, else
// the nearest other one, dimmed; bare rock only within kRockReachM of (rx, rz) and in the band. The dungeon map and,
// in a vault or spire, the minimap (2026-11-09: built from the walk's few layers per column it was coarser) share it.
std::shared_ptr<LevelGrid> BuildBandGrid(int kind, int x0, int z1, int w, int h, int d, float py, float lo, float hi,
                                         float rx, float rz) {
    LoadTraps();
    auto g = NewLevelGrid(kind, x0, z1, w, h);
    auto onLevel = [&](float y) { return y >= lo && y <= hi; };
    struct Cand {
        int16_t y;
        uint8_t mat;
        bool rock;
    };
    // Every floor of a column, however many: the first 8 of a row's runs were kept, and a spire's columns hold up to
    // 12 (its floors, their vaults' tops, the roofs). Where a row's runs break at pillars your own floor's came 9th or
    // later and was dropped, so the column fell back to another level's floor, dimmed: dark bars across an open
    // corridor at every pillar row (2026-11-09). Per row: counted, then filled (start[cx] .. start[cx + 1]).
    std::vector<Cand> cand;
    std::vector<uint32_t> start(static_cast<size_t>(g->w) + 1), fillAt(g->w);
    for (int z = z1 - h; z < z1; ++z) {
        if (z < static_cast<int>(g_z0) || z >= static_cast<int>(g_z0 + g_rows)) continue;
        const uint32_t r = static_cast<uint32_t>(z) - g_z0;
        auto eachFloor = [&](auto&& fn) {
            for (uint32_t i = g_rowStart[r]; i < g_rowStart[r + 1]; ++i) {
                const Run& run = g_runs[i];
                if (run.x0 >= x0 + w || run.x0 + run.length <= x0) continue;
                // The dungeon's floors, and the rock set apart from them (wall tops, ledges) only right around you at
                // your level: you're up on it (elsewhere it's slivers of wall)
                const bool rock = g_runDungeon[i] >= g_dungeonCount;
                if (g_runDungeon[i] != d && !(rock && onLevel(static_cast<float>(run.Y())))) continue;
                for (int x = std::max(static_cast<int>(run.x0), x0); x < std::min(run.x0 + run.length, x0 + w); ++x) {
                    if (rock && (x - rx) * (x - rx) + (z - rz) * (z - rz) > kRockReachM * kRockReachM) continue;
                    fn(x - x0, Cand{static_cast<int16_t>(run.Y()), g_runMaterial[i], rock});
                }
            }
        };
        std::fill(start.begin(), start.end(), 0u);
        eachFloor([&](int cx, const Cand&) { ++start[static_cast<size_t>(cx) + 1]; });
        for (int cx = 0; cx < g->w; ++cx) start[static_cast<size_t>(cx) + 1] += start[cx];
        cand.resize(start[g->w]);
        std::copy(start.begin(), start.end() - 1, fillAt.begin());
        eachFloor([&](int cx, const Cand& c) { cand[fillAt[cx]++] = c; });
        for (int cx = 0; cx < g->w; ++cx) {
            const Cand* cs = cand.data() + start[cx];
            const int n = static_cast<int>(start[static_cast<size_t>(cx) + 1] - start[cx]);
            int best = -1;
            float bestD = 1e9f;
            for (int k = 0; k < n; ++k) {
                const float dist = std::fabs(cs[k].y - py);
                if (!onLevel(cs[k].y) && cs[k].mat >= 128 && !cs[k].rock) {
                    bool below = false, over = false;
                    for (int m = 0; m < n; ++m) {
                        below |= !cs[m].rock && cs[m].y <= cs[k].y - 4;
                        over |= !cs[m].rock && cs[m].y >= cs[k].y + 4 && cs[m].y <= cs[k].y + 30;
                    }
                    if (below && !over) continue; // a roof
                }
                const float rank = dist + (onLevel(cs[k].y) ? 0.0f : 1000.0f); // the level's own first
                if (rank < bestD) {
                    bestD = rank;
                    best = k;
                }
            }
            if (best < 0) continue;
            if (onLevel(cs[best].y) && WindowAt(x0 + cx, z, cs[best].y)) continue; // a barred window: wall
            const int c = g->At(x0 + cx, z);
            if (c < 0) continue;
            g->y[c] = cs[best].y;
            g->mat[c] = cs[best].mat;
            g->dim[c] = onLevel(cs[best].y) ? 0 : cs[best].y < lo - kDropM ? 2 : 1;
        }
    }
    // A 1 m bit of "wall" with floor of this level on three or four sides is a pillar's base or a post poking into a
    // hall, not a wall: floor (a spire's corridor read as a maze of stubs, 2026-11-09). One pass, so a long wall only
    // loses its last metre at a doorway; a barred window stays.
    {
        auto on = [&](int x, int z) {
            const int c = g->At(x, z);
            return c >= 0 && g->y[c] >= 0 && g->dim[c] == 0 ? c : -1;
        };
        std::vector<std::pair<int, int>> fill; // cell, the neighbour it takes its floor from
        for (int z = z1 - h; z < z1; ++z)
            for (int x = x0; x < x0 + w; ++x) {
                const int c = g->At(x, z);
                if (c < 0 || (g->y[c] >= 0 && g->dim[c] == 0)) continue;
                const int n[4] = {on(x - 1, z), on(x + 1, z), on(x, z - 1), on(x, z + 1)};
                int count = 0, from = -1;
                for (int k = 0; k < 4; ++k)
                    if (n[k] >= 0) ++count, from = n[k];
                if (count >= 3 && !WindowAt(x, z, g->y[from])) fill.push_back({c, from});
            }
        for (auto [c, from] : fill) {
            g->y[c] = g->y[from];
            g->mat[c] = g->mat[from];
            g->dim[c] = 0;
        }
    }
    ShadeLevelGrid(*g);
    return g;
}
// The plan under the full-detail picture (a grid of halls.bin's floors, drawn where the picture has nothing), by the
// levels' places: a cell on the level shown is drawn plain; one on another level, or on no level at all, is not drawn. halls.bin holds every surface of the scan; the levels leave out what no player reaches (a Hollow Hall's
// roof slabs, tools\resources\floors.py prune), and by height alone a slab 59,000 m2 wide beside the Springlands
// hall's last room was drawn as that room's floor (2026-11-26). Only where a floor has several levels or in a hall.
void ApplyLevelPlaces(LevelGrid& g, int d, int floor, int level) {
    const auto* v = DetailLevels(d, floor);
    if (!v || v->empty() || (*v)[0].w <= 0 || (v->size() < 2 && d >= static_cast<int>(kHallCount))) return;
    bool changed = false;
    for (int z = g.z1 - g.h; z < g.z1; ++z)
        for (int x = g.x0; x < g.x0 + g.w; ++x) {
            const int c = g.At(x, z);
            if (c < 0 || g.y[c] < 0) continue;
            int best = -1;
            float bestScore = 1e9f;
            for (size_t i = 0; i < v->size() && bestScore > 0.0f; ++i) {
                const float sc = LevelScore((*v)[i], x + 0.5f, static_cast<float>(g.y[c]), z + 0.5f);
                if (sc < bestScore) bestScore = sc, best = static_cast<int>(i);
            }
            // (another level's ground is not drawn either: shown dimmed beside the level in view, a cave's ends lay
            // round a temple's top floor like islands with nothing on them: "see the islands on the left", the user,
            // 2026-11-26. What runs on from the level, stairs and the next room's edge, is in its own picture)
            if (bestScore >= 8.0f || best != level) g.y[c] = -1, changed = true;
            else if (g.dim[c]) g.dim[c] = 0, changed = true;
        }
    if (changed) ShadeLevelGrid(g);
}
std::shared_ptr<const LevelGrid> BuildMapGrid(int d, float py) {
    const Dungeon& dg = g_dungeons[d];
    auto grid = BuildBandGrid(0, static_cast<int>(dg.minX), static_cast<int>(dg.maxZ), static_cast<int>(dg.maxX - dg.minX),
                              static_cast<int>(dg.maxZ - dg.minZ), d, py, g_mapLo, g_mapHi, g_mapPx, g_mapPz);
    // (the test area: Cinder's Cradle's top level, the Citadel)
    if (grid) grid->details = DetailsFor(d, g_mapFloor, g_mapLevel);
    if (grid) ApplyLevelPlaces(*grid, d, g_mapFloor, g_mapLevel);
    if (grid && d >= static_cast<int>(kHallCount) && g_fogRevealMode != FogRevealMode::RevealAll) {
        if (uint8_t* client = GetUiClient()) {
            grid->fogMode = static_cast<int>(g_fogRevealMode);
            grid->fogW = grid->w / 4 + 1, grid->fogH = grid->h / 4 + 1;
            grid->fog.assign(static_cast<size_t>(grid->fogW) * grid->fogH, 0);
            const int zSouth = grid->z1 - grid->h;
            for (int j = 0; j < grid->fogH; ++j)
                for (int i = 0; i < grid->fogW; ++i)
                    if (IsPositionExploredByCharacter(client, grid->x0 + i * 4 + 2, zSouth + j * 4 + 2))
                        grid->fog[static_cast<size_t>(j) * grid->fogW + i] = 255;
        }
    }
    return grid;
}

// The minimap's, from the walking flood (g_grid): the floor reached first, else (not reachable) the nearest, dimmed.
// In a vault or spire with floors: as the dungeon map (BuildMapGrid), so the two agree (2026-11-09: the minimap went by
// what the walk reached and drew a hall behind barred windows a level apart, and wall tops as floor): per column the
// dungeon's floor in the band round your feet nearest your height (4 m under, 5 m over, never past halfway to the floors
// round it), else the nearest other one dimmed (a roof giving way to the floor under it); bare rock only near you.
std::shared_ptr<const LevelGrid> BuildMiniGrid(float py) {
    LoadTraps();
    auto g = NewLevelGrid(1, g_gx0, g_gz0 + g_gSize, g_gSize, g_gSize);
    const float cxw = static_cast<float>(g_gx0 + g_gSize / 2), czw = static_cast<float>(g_gz0 + g_gSize / 2);
    const int site = VaultAt(cxw, py, czw);
    // Swimming over a flooded room's floor (the Conservatory's, 5-10 m under you, 2026-11-24) or in the air: no floor
    // within 4 m under your feet, so the band round you held none and the minimap went blank; it goes by the highest
    // floor up to 12 m under you then (as Flood does), as if you stood on it
    {
        const int xc = static_cast<int>(std::floor(cxw)), zc = static_cast<int>(std::floor(czw));
        float nearUnder = -1e9f;
        bool onFloor = false;
        for (int z = zc - 2; z <= zc + 2 && !onFloor; ++z) {
            if (z < static_cast<int>(g_z0) || z >= static_cast<int>(g_z0 + g_rows)) continue;
            const uint32_t r = static_cast<uint32_t>(z) - g_z0;
            for (uint32_t i = g_rowStart[r]; i < g_rowStart[r + 1] && !onFloor; ++i) {
                const Run& run = g_runs[i];
                if (xc + 2 < run.x0 || xc - 2 >= run.x0 + run.length) continue;
                const float dy = static_cast<float>(run.Y()) - py;
                if (dy >= -4.0f && dy <= 5.0f) onFloor = true;
                else if (dy < -4.0f && dy >= -12.0f) nearUnder = std::max(nearUnder, static_cast<float>(run.Y()));
            }
        }
        if (!onFloor && nearUnder > -1e8f) py = nearUnder + 2.0f;
    }
    const int myFloor = FloorCount(site) > 1 ? FloorAt(site, py) : -1;
    float lo = -1e9f, hi = 1e9f;
    if (myFloor >= 0) {
        const int n = FloorCount(site);
        const Beacon& f = FloorRec(site, myFloor);
        lo = py - 4.0f;
        hi = py + 5.0f;
        if (myFloor > 0) lo = std::max(lo, FloorTop(site, myFloor - 1));
        if (myFloor + 1 < n) hi = std::min(hi, FloorTop(site, myFloor));
    }
    auto inBand = [&](int y) { return y >= lo && y <= hi; };
    if (myFloor >= 0) return BuildBandGrid(1, g_gx0, g_gz0 + g_gSize, g_gSize, g_gSize, site, py, lo, hi, cxw, czw);
    for (int gz = 0; gz < g_gSize; ++gz)
        for (int gx = 0; gx < g_gSize; ++gx) {
            const Cell& cell = g_grid[static_cast<size_t>(gz) * g_gSize + gx];
            if (!cell.n) continue;
            const int wx = g_gx0 + gx, wz = g_gz0 + gz;
            int l = -1;
            bool dimmed = true;
            if (myFloor >= 0) {
                const bool nearYou = (wx - cxw) * (wx - cxw) + (wz - czw) * (wz - czw) <= kRockReachM * kRockReachM;
                float bestD = 1e9f;
                for (int k = 0; k < cell.n; ++k) {
                    const uint32_t ri = cell.run[k];
                    const int y = g_runs[ri].Y();
                    const bool rock = g_runDungeon[ri] >= g_dungeonCount;
                    if (rock && !(nearYou && inBand(y))) continue;
                    if (!inBand(y) && g_runMaterial[ri] >= 128 && !rock) { // a roof off your level: the floor under it
                        bool below = false, over = false;
                        for (int m = 0; m < cell.n; ++m) {
                            const uint32_t rm = cell.run[m];
                            if (g_runDungeon[rm] >= g_dungeonCount) continue;
                            below |= g_runs[rm].Y() <= y - 4;
                            over |= g_runs[rm].Y() >= y + 4 && g_runs[rm].Y() <= y + 30;
                        }
                        if (below && !over) continue;
                    }
                    const float rank = std::fabs(y - py) + (inBand(y) ? 0.0f : 1000.0f);
                    if (rank < bestD) {
                        bestD = rank;
                        l = k;
                    }
                }
                dimmed = bestD >= 1000.0f;
            } else {
                const bool reached = cell.first >= 0;
                l = cell.first;
                if (!reached) { // not reachable: the dungeon's own floor nearest your height (no bare rock), dimmed
                    float bestD = 1e9f;
                    for (int k = 0; k < cell.n; ++k) {
                        const float dd = std::fabs(g_runs[cell.run[k]].Y() - py);
                        if (g_runDungeon[cell.run[k]] < g_dungeonCount && dd < bestD) {
                            bestD = dd;
                            l = k;
                        }
                    }
                }
                dimmed = !reached;
            }
            if (l < 0) continue;
            const int y = g_runs[cell.run[l]].Y();
            if (!dimmed && WindowAt(wx, wz, y)) continue; // a barred window: wall
            const int c = g->At(wx, wz);
            if (c < 0) continue;
            g->y[c] = static_cast<int16_t>(y);
            g->mat[c] = g_runMaterial[cell.run[l]];
            g->dim[c] = !dimmed ? 0 : g->y[c] < py - kDropM ? 2 : 1;
        }
    ShadeLevelGrid(*g);
    return g;
}

// ---- tiles: 256 px, on the world's grid (tile tx covers x tx*span .. (tx+1)*span, tz covers z tz*span ..), so a
// tile of the next grid (the minimap's after a few steps) lies where the last one's did and stands in until it's ready
constexpr int kTilePx = 256, kMaxTileLevel = 4; // 2^level px a metre
struct TileKey {
    uint32_t gen;
    int kind, level, tx, tz;
    uint64_t Pack() const {
        return (static_cast<uint64_t>(gen) << 40) | (static_cast<uint64_t>(level) << 36) |
               (static_cast<uint64_t>(tx & 0x3ffff) << 18) | static_cast<uint64_t>(tz & 0x3ffff);
    }
    uint64_t Spot() const { // the same tile in any grid of this kind
        return (static_cast<uint64_t>(kind) << 40) | (static_cast<uint64_t>(level) << 36) |
               (static_cast<uint64_t>(tx & 0x3ffff) << 18) | static_cast<uint64_t>(tz & 0x3ffff);
    }
};
struct Tile {
    std::vector<uint32_t> rgba; // empty: no floor at all in it
    uint64_t imageKey = 0;      // the game's image for it: its spot and pixels (a new grid that draws it the same keeps it)
    uint64_t lastUse = 0;
    TileKey key{};
};
struct TileJob {
    uint64_t packed;
    TileKey key;
    std::shared_ptr<const LevelGrid> grid;
};
std::mutex g_tileLock;
std::unordered_map<uint64_t, std::shared_ptr<Tile>> g_tiles;
std::unordered_map<uint64_t, uint64_t> g_latestAtSpot; // Spot() -> the newest ready tile there
std::shared_ptr<const LevelGrid> g_liveGrid[2];        // the grids drawn now: [0] the dungeon map's, [1] the minimap's
std::vector<TileJob> g_tileQueue;                       // newest last
std::unordered_set<uint64_t> g_tileQueued;
bool g_tileWorker = false;
constexpr size_t kMaxTiles = 200; // ~50 MiB CPU cache; GPU residency is bounded separately by hdpool

// x ^ e for x in 0..1, from a table (two powers a pixel on the tile thread: std::pow was most of a tile's time)
struct PowTable {
    float v[1025];
    explicit PowTable(float e) {
        for (int i = 0; i <= 1024; ++i) v[i] = std::pow(i / 1024.0f, e);
    }
    float operator()(float x) const { return v[static_cast<int>(std::max(0.0f, std::min(1.0f, x)) * 1024.0f)]; }
};
// A material's texture at a spot, at the size it is drawn (ppm px a metre), lifted: r, g, b 0..1
void DetailTexel(uint8_t m, float wx, float wz, float ppm, float* rgb) {
    static const uint8_t kStandIn[][2] = {{101, 100}, {102, 44}, {103, 100}, {108, 100}, {109, 100}, {112, 157}, {212, 157}};
    const MatTex* t = &g_matTex[m];
    if (!t->w)
        for (const auto& s : kStandIn)
            if (s[0] == m) t = &g_matTex[s[1]];
    uint32_t px;
    float gain = 1.0f;
    if (t->w) {
        int size = t->w;
        const std::vector<uint32_t>* img = &t->rgba;
        float texels = static_cast<float>(t->w) * t->tiling / ppm; // texels a pixel
        for (size_t l = 0; l < t->mips.size() && texels >= 1.5f; ++l, texels *= 0.5f) img = &t->mips[l], size /= 2;
        const float u = wx * t->tiling, v = -wz * t->tiling;
        const int tu = static_cast<int>((u - std::floor(u)) * size) % size;
        const int tv = static_cast<int>((v - std::floor(v)) * size) % size;
        px = (*img)[static_cast<size_t>(tv) * size + tu];
        gain = t->gain;
    } else {
        px = g_materialColour ? g_materialColour[m] : 0xff707070u;
    }
    static const PowTable lift(0.9f);
    for (int c = 0; c < 3; ++c) rgb[c] = lift(static_cast<float>((px >> (8 * c)) & 0xff) / 255.0f * gain);
}

// A full-detail area's pixel (false: outside it)
bool DetailPixel(const Detail& d, float wx, float wz, float ppm, uint32_t& out) {
    const float lx = (wx - d.x0) * 2.0f, lz = (wz - d.z0) * 2.0f;
    if (lx < 0.0f || lz < 0.0f || lx >= d.w || lz >= d.h) return false;
    const int cx = static_cast<int>(lx), cz = static_cast<int>(lz);
    const uint8_t flag = d.flags[static_cast<size_t>(cz) * d.w + cx];
    if (flag == 2) { // empty space
        out = 0;
        return true;
    }
    if (flag == 4) {
        // Water (the bake's: the game's starting water, tools/resources/watersurf.py): blue, darker the deeper it is
        // (mul), with faint ripples; a pale line along its shore. A vault's flooded shaft was empty space on the map
        // ("infront of me is water but it doesn't look like that on the map", the user, 2026-11-25).
        const float depth = d.mul[static_cast<size_t>(cz) * d.w + cx] / 200.0f; // 1 shallow ... 0.4 deep
        const float ripple = 0.5f + 0.5f * std::sin(wx * 2.3f + 1.9f * std::sin(wz * 1.1f)) * std::sin(wz * 2.9f + 1.3f * std::sin(wx * 0.7f));
        const float ex = lx - cx, ez = lz - cz;
        auto dry = [&](int x, int z) {
            return x >= 0 && z >= 0 && x < d.w && z < d.h && d.flags[static_cast<size_t>(z) * d.w + x] != 4;
        };
        constexpr float kShore = 0.35f;
        const bool shore = (ex < kShore && dry(cx - 1, cz)) || (ex > 1.0f - kShore && dry(cx + 1, cz)) || (ez < kShore && dry(cx, cz - 1)) ||
                           (ez > 1.0f - kShore && dry(cx, cz + 1));
        const float k = (0.55f + 0.45f * depth) * (0.94f + 0.12f * ripple) * (shore ? 1.45f : 1.0f);
        const float r = std::min(255.0f, (26.0f + 34.0f * depth) * k), g = std::min(255.0f, (84.0f + 62.0f * depth) * k);
        const float b = std::min(255.0f, (128.0f + 56.0f * depth) * k);
        out = 0xff000000u | (static_cast<uint32_t>(b) << 16) | (static_cast<uint32_t>(g) << 8) | static_cast<uint32_t>(r);
        return true;
    }
    if (flag == 1 || flag == 3) { // a wall or rock cut 3 m over the floor: dark, hatched; lighter along its edge (its rim)
        const float ex = lx - cx, ez = lz - cz;
        auto open = [&](int x, int z) {
            return x >= 0 && z >= 0 && x < d.w && z < d.h && !(d.flags[static_cast<size_t>(z) * d.w + x] & 1);
        };
        constexpr float kRim = 0.4f; // (0.2 m)
        if (flag == 3 && ((ex < kRim && open(cx - 1, cz)) || (ex > 1.0f - kRim && open(cx + 1, cz)) || (ez < kRim && open(cx, cz - 1)) ||
                          (ez > 1.0f - kRim && open(cx, cz + 1)))) {
            out = 0xff7a706bu; // (0xAABBGGRR)
            return true;
        }
        const bool hatch = ((static_cast<int>(std::floor(wx * 8.0f)) + static_cast<int>(std::floor(wz * 8.0f))) / 3) % 4 == 0;
        out = hatch ? 0xff29241fu : 0xff211c1bu;
        return true;
    }
    // light and materials: between the cells' middles
    const float gx = std::max(0.0f, lx - 0.5f), gz = std::max(0.0f, lz - 0.5f);
    const int ix = d.w >= 2 ? std::min(static_cast<int>(gx), d.w - 2) : 0;
    const int iz = d.h >= 2 ? std::min(static_cast<int>(gz), d.h - 2) : 0;
    const int ix1 = std::min(ix + 1, d.w - 1), iz1 = std::min(iz + 1, d.h - 1);
    const float ax = d.w >= 2 ? std::min(1.0f, gx - ix) : 0.0f;
    const float az = d.h >= 2 ? std::min(1.0f, gz - iz) : 0.0f;
    const float wts[4] = {(1 - ax) * (1 - az), ax * (1 - az), (1 - ax) * az, ax * az};
    const size_t idx[4] = {static_cast<size_t>(iz) * d.w + ix, static_cast<size_t>(iz) * d.w + ix1,
                           static_cast<size_t>(iz1) * d.w + ix, static_cast<size_t>(iz1) * d.w + ix1};
    // (a wall's or empty cell's light isn't the floor's: the floor's own, of the cells that are floor)
    float sun = 0.0f, mul = 0.0f, lit = 0.0f;
    for (int a = 0; a < 4; ++a)
        if (d.flags[idx[a]] == 0) sun += d.sun[idx[a]] * wts[a], mul += d.mul[idx[a]] * wts[a], lit += wts[a];
    if (lit > 0.0f) sun /= lit * 255.0f, mul /= lit * 200.0f;
    else sun = d.sun[static_cast<size_t>(cz) * d.w + cx] / 255.0f, mul = d.mul[static_cast<size_t>(cz) * d.w + cx] / 200.0f;
    const uint8_t mats[4] = {d.mat[idx[0]], d.mat[idx[1]], d.mat[idx[2]], d.mat[idx[3]]};
    float rgb[3]{}, total = 0.0f;
    for (int a = 0; a < 4; ++a) {
        if (!mats[a] || d.flags[idx[a]] != 0) continue;
        float w = wts[a];
        bool counted = false;
        for (int b = 0; b < a; ++b)
            if (mats[b] == mats[a] && d.flags[idx[b]] == 0) counted = true; // (with its first)
        if (counted) continue;
        for (int b = a + 1; b < 4; ++b)
            if (mats[b] == mats[a] && d.flags[idx[b]] == 0) w += wts[b];
        w *= w; // (a firmer edge than a plain blend)
        if (w <= 0.0f) continue;
        float c[3];
        DetailTexel(mats[a], wx, wz, ppm, c);
        rgb[0] += c[0] * w, rgb[1] += c[1] * w, rgb[2] += c[2] * w, total += w;
    }
    if (total <= 0.0f) {
        float c[3];
        DetailTexel(d.mat[static_cast<size_t>(cz) * d.w + cx], wx, wz, ppm, c);
        rgb[0] = c[0], rgb[1] = c[1], rgb[2] = c[2], total = 1.0f;
    }
    // a cool sky and a warm sun; a little more colour
    static const float kAmb[3] = {0.36f, 0.40f, 0.48f}, kSun[3] = {1.0f, 0.94f, 0.82f};
    float c[3], grey = 0.0f;
    for (int a = 0; a < 3; ++a) c[a] = rgb[a] / total * (kAmb[a] + 0.95f * sun * kSun[a]) * mul, grey += c[a] / 3.0f;
    uint32_t px = 0xff000000u;
    for (int a = 0; a < 3; ++a) {
        static const PowTable tone(0.92f);
        const float v = tone(grey + (c[a] - grey) * 1.35f);
        px |= static_cast<uint32_t>(v * 255.0f) << (8 * a);
    }
    out = px;
    return true;
}

void RenderTile(const LevelGrid& g, const TileKey& k, std::vector<uint32_t>& out) {
    const float ppm = static_cast<float>(1 << k.level), span = kTilePx / ppm;
    const float wx0 = k.tx * span, wzTop = (k.tz + 1) * span;
    out.assign(static_cast<size_t>(kTilePx) * kTilePx, 0u);
    bool any = false;
    std::shared_ptr<const Detail> area;
    for (int j = 0; j < kTilePx; ++j) {
        const float wz = wzTop - (j + 0.5f) / ppm;
        const int cz = static_cast<int>(std::floor(wz));
        for (int i = 0; i < kTilePx; ++i) {
            const float wx = wx0 + (i + 0.5f) / ppm;
            const int cx = static_cast<int>(std::floor(wx));
            if (g.details) {
                // (the area this spot is in: the last one's first; its data read here the first time, on this thread)
                if (!area || !area->Holds(wx, wz)) area = g.details->At(wx, wz);
                uint32_t dpx = 0;
                if (area && DetailPixel(*area, wx, wz, ppm, dpx)) {
                    if (dpx && g.fogMode != 2) {
                        const float f = g.FogAt(wx, wz);
                        if (f < 0.03f) dpx = 0;
                        else if (f < 0.99f)
                            dpx = 0xff000000u | (static_cast<uint32_t>(((dpx >> 16) & 0xff) * f) << 16) |
                                  (static_cast<uint32_t>(((dpx >> 8) & 0xff) * f) << 8) | static_cast<uint32_t>((dpx & 0xff) * f);
                    }
                    out[static_cast<size_t>(j) * kTilePx + i] = dpx;
                    any = any || dpx != 0;
                    continue;
                }
            }
            const int c = g.At(cx, cz);
            auto floorAt = [&](int x, int z) {
                const int cc = g.At(x, z);
                return cc >= 0 && g.y[cc] >= 0;
            };
            if (c < 0 || g.y[c] < 0) {
                // A wall cell beside floor: solid wall colour, not left clear (a 1 m wall's clear pixels blurred into
                // the floor round it when the image was scaled: thin walls read as faint lines, 2026-11-09)
                if (floorAt(cx - 1, cz) || floorAt(cx + 1, cz) || floorAt(cx, cz - 1) || floorAt(cx, cz + 1)) {
                    out[static_cast<size_t>(j) * kTilePx + i] = 0xff0d0f10u;
                    any = true;
                }
                continue;
            }
            const uint8_t m = g.mat[c];
            uint32_t px;
            const MatTex& t = g_matTex[m];
            if (t.w) {
                const float u = wx * t.tiling, v = -wz * t.tiling;
                const int tu = static_cast<int>((u - std::floor(u)) * t.w) % t.w;
                const int tv = static_cast<int>((v - std::floor(v)) * t.h) % t.h;
                px = t.rgba[static_cast<size_t>(tv) * t.w + tu];
            } else {
                px = g_materialColour ? g_materialColour[m] : 0xff707070u; // 0xAABBGGRR, as RGBA bytes
            }
            // Light (bilinear between the columns' centres) and another level, dimmed
            const float fx = wx - 0.5f, fz = wz - 0.5f;
            const int ix = static_cast<int>(std::floor(fx)), iz = static_cast<int>(std::floor(fz));
            const float ax = fx - ix, az = fz - iz;
            auto sh = [&](int x, int z) {
                const int cc = g.At(x, z);
                return cc < 0 || g.y[cc] < 0 ? g.shade[c] / 128.0f : g.shade[cc] / 128.0f;
            };
            float light = (sh(ix, iz) * (1 - ax) + sh(ix + 1, iz) * ax) * (1 - az) +
                          (sh(ix, iz + 1) * (1 - ax) + sh(ix + 1, iz + 1) * ax) * az;
            if (g.dim[c]) light *= g.dim[c] == 2 ? 0.22f : 0.6f;
            // A sharp edge where the floor meets a wall: its outer 0.15 m (at least a pixel) darker
            {
                const float edge = std::max(1.0f / ppm, 0.15f);
                const float fxIn = wx - cx, fzIn = wz - cz;
                if ((fxIn < edge && !floorAt(cx - 1, cz)) || (fxIn > 1.0f - edge && !floorAt(cx + 1, cz)) ||
                    (fzIn < edge && !floorAt(cx, cz - 1)) || (fzIn > 1.0f - edge && !floorAt(cx, cz + 1)))
                    light *= 0.55f;
            }
            if (g.fogMode != 2) {
                light *= g.FogAt(wx, wz);
                if (light < 0.02f) continue; // (never seen, Fog: Explored: not drawn)
            }
            const int r = std::min(255, static_cast<int>((px & 0xff) * light));
            const int gg = std::min(255, static_cast<int>(((px >> 8) & 0xff) * light));
            const int b = std::min(255, static_cast<int>(((px >> 16) & 0xff) * light));
            out[static_cast<size_t>(j) * kTilePx + i] = 0xff000000u | (b << 16) | (gg << 8) | r;
            any = true;
        }
    }
    if (!any) out.clear();
}

bool GridLive(uint32_t gen) {
    return (g_liveGrid[0] && g_liveGrid[0]->gen == gen) || (g_liveGrid[1] && g_liveGrid[1]->gen == gen);
}

void TileWorker() {
    greeneye::Lease lease; // a hot reload waits for the tile in hand
    for (;;) {
        TileJob job;
        {
            std::lock_guard<std::mutex> lock(g_tileLock);
            // Only the live grids' tiles; the newest asked first
            while (!g_tileQueue.empty() && !GridLive(g_tileQueue.back().key.gen)) {
                g_tileQueued.erase(g_tileQueue.back().packed);
                g_tileQueue.pop_back();
            }
            if (!lease || g_tileQueue.empty()) {
                g_tileWorker = false;
                return;
            }
            job = std::move(g_tileQueue.back());
            g_tileQueue.pop_back();
        }
        Tile t;
        t.key = job.key;
#ifdef UMM_DEV_BRIDGE
        LARGE_INTEGER q0{}, q1{}, qf{};
        QueryPerformanceCounter(&q0);
#endif
        RenderTile(*job.grid, job.key, t.rgba);
#ifdef UMM_DEV_BRIDGE
        QueryPerformanceCounter(&q1);
        QueryPerformanceFrequency(&qf);
        static std::atomic<int> s_n{0};
        static std::atomic<long long> s_us{0};
        s_us += (q1.QuadPart - q0.QuadPart) * 1000000 / qf.QuadPart;
        if (++s_n % 20 == 0 && g_log) g_log("Dev: 20 map tiles rendered, %.1f ms each (level %d, detail %d)", s_us.exchange(0) / 20000.0,
                                            job.key.level, job.grid->details ? 1 : 0);
#endif
        uint64_t h = 0xcbf29ce484222325ull ^ job.key.Spot();
        for (const uint32_t px : t.rgba) h = (h ^ px) * 0x100000001b3ull;
        t.imageKey = h;
        std::lock_guard<std::mutex> lock(g_tileLock);
        g_tileQueued.erase(job.packed);
        t.lastUse = GetTickCount64();
        if (g_tiles.size() >= kMaxTiles) {
            auto oldest = g_tiles.begin();
            for (auto it = g_tiles.begin(); it != g_tiles.end(); ++it)
                if (it->second->lastUse < oldest->second->lastUse) oldest = it;
            if (g_latestAtSpot[oldest->second->key.Spot()] == oldest->first) g_latestAtSpot.erase(oldest->second->key.Spot());
            g_tiles.erase(oldest);
        }
        g_latestAtSpot[job.key.Spot()] = job.packed;
        g_tiles[job.packed] = std::make_shared<Tile>(std::move(t));
    }
}

// The tile to draw for a spot: this grid's when ready (else asked for), or the newest one of an earlier grid there
std::shared_ptr<const Tile> TileFor(const TileKey& k, const std::shared_ptr<const LevelGrid>& grid) {
    const uint64_t key = k.Pack();
    std::lock_guard<std::mutex> lock(g_tileLock);
    auto it = g_tiles.find(key);
    if (it != g_tiles.end()) {
        it->second->lastUse = GetTickCount64();
        return it->second;
    }
    if (g_tileQueued.insert(key).second) g_tileQueue.push_back({key, k, grid});
    if (!g_tileWorker) {
        g_tileWorker = true;
        std::thread(TileWorker).detach();
    }
    auto latest = g_latestAtSpot.find(k.Spot());
    if (latest != g_latestAtSpot.end()) {
        auto old = g_tiles.find(latest->second);
        if (old != g_tiles.end()) return old->second;
    }
    return nullptr;
}

// The floor textures (loaded once, on a thread of their own): ready?
bool HdTexturesReady() {
    int expected = 0;
    if (g_texState.compare_exchange_strong(expected, 1)) {
        std::thread([] {
            greeneye::Lease lease;
            if (lease) LoadTextures();
            else g_texState = 0;
        }).detach();
    }
    return g_texState == 2;
}

// Draws a grid's HD tiles: screen x = ax + world x * kx, screen y = ay - world z * kz, cut to (left, top, right,
// bottom). Tiles at 2^level px a metre, the power of two at or below the screen's (minus `coarser` levels).
void DrawHdTiles(void* widgetRaw, const std::shared_ptr<const LevelGrid>& grid, float ax, float kx, float ay, float kz,
                 float left, float top, float right, float bottom, int coarser = 0) {
    const LevelGrid& g = *grid;
    int level = 0;
    while (level < kMaxTileLevel && (1 << (level + 1)) <= kx) ++level;
    // (with a full-detail area: the next finer tiles, drawn smaller, so its detail isn't a coarser tile stretched)
    if (g.details && level < kMaxTileLevel && level < 3 && (1 << level) < kx) ++level;
    level = std::max(0, level - coarser);
    const float span = kTilePx / static_cast<float>(1 << level);
    const float wxL = std::max(static_cast<float>(g.x0), (left - ax) / kx);
    const float wxR = std::min(static_cast<float>(g.x0 + g.w), (right - ax) / kx);
    const float wzT = std::min(static_cast<float>(g.z1), (ay - top) / kz);
    const float wzB = std::max(static_cast<float>(g.z1 - g.h), (ay - bottom) / kz);
    if (wxR <= wxL || wzT <= wzB) return;
    const uint64_t colour = MakePackedColor(0xffffffffu, 1.0f, 1.0f);
    // The pool uploads a few tiles a frame: until a spot's new image is up, the one it showed last stays (it would
    // flash to the plain plan otherwise). Per spot, the image last drawn there.
    static std::unordered_map<uint64_t, uint64_t> s_shown;
    if (s_shown.size() > 4096) s_shown.clear();
    // False: nothing drawn (the image not up yet, and none before it)
    auto drawTile = [&](const Tile& t, uint64_t spot, float u0, float v0, float u1, float v1, float sx0, float sy0,
                        float sx1, float sy1) {
        if (t.rgba.empty()) return false;
        const float cx0 = std::max(sx0, left), cx1 = std::min(sx1, right), cy0 = std::max(sy0, top), cy1 = std::min(sy1, bottom);
        if (cx1 <= cx0 || cy1 <= cy0) return true;
        uint32_t id = hdpool::Request(widgetRaw, t.rgba.data(), t.imageKey, 5);
        auto& shown = s_shown[spot];
        if (id) shown = t.imageKey;
        else if (shown && shown != t.imageKey) id = hdpool::Request(widgetRaw, nullptr, shown, 5);
        if (!id) return false;
        float fu0 = u0 + (u1 - u0) * (cx0 - sx0) / (sx1 - sx0), fu1 = u0 + (u1 - u0) * (cx1 - sx0) / (sx1 - sx0);
        float fv0 = v0 + (v1 - v0) * (cy0 - sy0) / (sy1 - sy0), fv1 = v0 + (v1 - v0) * (cy1 - sy0) / (sy1 - sy0);
        // No seams between tiles: sampled half a texel inside the image's edge (filtering blended the edge pixels
        // with what's past it) and drawn half a pixel over its neighbours where it isn't cut by the view (thin dark
        // lines in a grid across the floor looked like walls, 2026-11-09)
        constexpr float kHalfTexel = 0.5f / kTilePx;
        fu0 = std::max(fu0, kHalfTexel);
        fv0 = std::max(fv0, kHalfTexel);
        fu1 = std::min(fu1, 1.0f - kHalfTexel);
        fv1 = std::min(fv1, 1.0f - kHalfTexel);
        const float ex0 = cx0 > left ? cx0 - 0.5f : cx0, ex1 = cx1 < right ? cx1 + 0.5f : cx1;
        const float ey0 = cy0 > top ? cy0 - 0.5f : cy0, ey1 = cy1 < bottom ? cy1 + 0.5f : cy1;
        float rect[4] = {ex0, ey0, ex1 - ex0, ey1 - ey0};
        if (g_drawImageSubUv) g_drawImageSubUv(widgetRaw, rect, id, PackXY(fu0, fv0), PackXY(fu1, fv1), colour);
        else g_drawImage(widgetRaw, rect, &id, &colour);
        return true;
    };
    for (int tz = static_cast<int>(std::floor(wzT / span)); tz >= static_cast<int>(std::floor(wzB / span)); --tz)
        for (int tx = static_cast<int>(std::floor(wxL / span)); tx <= static_cast<int>(std::floor(wxR / span)); ++tx) {
            const TileKey k{g.gen, g.kind, level, tx, tz};
            const float sx0 = ax + tx * span * kx, sx1 = sx0 + span * kx;
            const float sy0 = ay - (tz + 1) * span * kz, sy1 = sy0 + span * kz;
            if (auto t = TileFor(k, grid))
                if (drawTile(*t, k.Spot(), 0.0f, 0.0f, 1.0f, 1.0f, sx0, sy0, sx1, sy1)) continue;
            // Nothing yet (or its image not up yet): the part of a coarser tile over it, if there is one
            for (int up = 1; up <= level; ++up) {
                const TileKey ck{g.gen, g.kind, level - up, tx >> up, tz >> up};
                std::lock_guard<std::mutex> lock(g_tileLock);
                auto at = g_latestAtSpot.find(ck.Spot());
                if (at == g_latestAtSpot.end()) continue;
                auto it = g_tiles.find(at->second);
                if (it == g_tiles.end()) continue;
                const int mask = (1 << up) - 1;
                const float part = 1.0f / (1 << up);
                const float u0 = (tx & mask) * part, v0 = (mask - (tz & mask)) * part;
                if (drawTile(*it->second, ck.Spot(), u0, v0, u0 + part, v0 + part, sx0, sy0, sx1, sy1)) break;
            }
        }
}

// The dungeon map's HD view. False: no textures (the plan's plain look instead).
bool DrawHdMap(void* widgetRaw, int d, float zoom, float originX, float originY, float mapWorldH, float left, float top,
               float right, float bottom) {
    if (!hdpool::Available()) return false;
    if (!HdTexturesReady() || d < 0) return g_texState == 1; // loading: the dark ground only
    static int s_d = -1;
    static float s_py = 0.0f, s_px = 0.0f, s_pz = 0.0f, s_band = 0.0f;
    static int s_fog = -1;
    static uint32_t s_open = 0;
    if (!g_liveGrid[0] || s_d != d || s_py != g_mapPy || s_px != g_mapPx || s_pz != g_mapPz || s_band != g_mapBand ||
        s_fog != static_cast<int>(g_fogRevealMode) || (s_open != g_mapOpenSerial && g_fogRevealMode != FogRevealMode::RevealAll)) {
        auto grid = BuildMapGrid(d, g_mapPy);
        s_fog = static_cast<int>(g_fogRevealMode);
        s_open = g_mapOpenSerial;
        s_d = d;
        s_py = g_mapPy;
        s_band = g_mapBand;
        s_px = g_mapPx;
        s_pz = g_mapPz;
        std::lock_guard<std::mutex> lock(g_tileLock);
        g_liveGrid[0] = grid;
    }
    DrawHdTiles(widgetRaw, g_liveGrid[0], originX, zoom, originY + mapWorldH * zoom, zoom, left, top, right, bottom);
    return true;
}

// The minimap's HD view, from the walking flood (a new grid each time it floods again). False: not available.
uint32_t g_miniFloodSeen = 0;
bool DrawHdMinimap(void* widgetRaw, float vx, float vy, float vw, float vh, float vcx, float vcy, float px, float pz,
                   float pxPerMeterX, float pxPerMeterY, float py) {
    if (!hdpool::Available() || !HdTexturesReady() || g_gSize == 0) return false;
    // (again when you go 1.5 m up or down: its band follows your feet)
    static float s_miniPy = -1e9f;
    if (!g_liveGrid[1] || g_miniFloodSeen != g_floodCount || std::fabs(py - s_miniPy) > 1.5f) {
        auto grid = std::const_pointer_cast<LevelGrid>(BuildMiniGrid(py));
        // The dungeon map's full-detail picture of your level, where the dungeon has one: the same rooms, walls and
        // water as the map shows ("fix the minimap to show the water too", the user, 2026-11-25: a flooded room was a
        // dark red block here). Outside its areas the plan stays.
        if (grid) {
            int site = VaultAt(px, py, pz);
            if (site < 0 && InCorner(px, pz)) site = g_curDungeon;
            if (site >= 0 && site < static_cast<int>(g_dungeonCount)) {
                int floor = -1, level = 0;
                PlaceLevel(site, px, py, pz, floor, level);
                LevelPos at(px, pz);
                grid->details = DetailsFor(site, floor, level);
                ApplyLevelPlaces(*grid, site, floor, level);
            }
        }
        g_miniFloodSeen = g_floodCount;
        s_miniPy = py;
        std::lock_guard<std::mutex> lock(g_tileLock);
        g_liveGrid[1] = grid;
    }
    DrawHdTiles(widgetRaw, g_liveGrid[1], vcx - px * pxPerMeterX, pxPerMeterX, vcy + pz * pxPerMeterY, pxPerMeterY, vx, vy,
                vx + vw, vy + vh);
    return true;
}

// Under the markers: the dark ground, the dungeon seen from above and the footprints
namespace spin {
extern bool g_on;
void Draw(void* widgetRaw, float left, float top, float right, float bottom); // dungeon_spin.inl
void Leave();
}
void DrawMapPlan(void* widgetRaw, const float* rootRect, uint8_t* mapState) {
    if (!MapActive() || !widgetRaw) {
        if (spin::g_on) spin::Leave();
        return;
    }
    float zoom = 0.0f, originX = 0.0f, originY = 0.0f, mapWorldH = 0.0f;
    if (!LevelMapView(mapState, zoom, originX, originY, mapWorldH)) return;
    const float left = rootRect[0], top = rootRect[1] + 114.0f; // below the menu banner
    const float right = rootRect[0] + (rootRect[2] > 100.0f ? rootRect[2] : 1920.0f);
    // above the key hints: both rows (64 up covered the upper one, the mod's hints, and the whole bar once they took
    // one row, 2026-11-14)
    const float bottom = rootRect[1] + (rootRect[3] > 100.0f ? rootRect[3] : 1080.0f) - 150.0f; // (120 still cut the upper row on 16:10)
    // Like the overworld map: the screen around it in the menu's grey (from the banner's gold line, 88 down, to the key
    // hints), the hall's box dark, framed in the world map's edge line (126, 117, 101) with its soft shadow outside
    const float areaTop = rootRect[1] + 88.0f;
    DrawSolidRectAbs(widgetRaw, left, areaTop, right - left, bottom - areaTop, 0xff2b2b2bu, 1.0f);
    // (and the bottom-left corner on down, left of the key hints: the game's stats peeked out there, 2026-11-14)
    DrawSolidRectAbs(widgetRaw, left, bottom, 440.0f, 86.0f, 0xff2b2b2bu, 1.0f);
    if (spin::g_on) { // the spin view: its own picture of the dungeon, in the map's place
        DrawSolidRectAbs(widgetRaw, left, top, right - left, bottom - top, 0xff0a0c0bu, 1.0f);
        if (UiDrawPassNow()) spin::Draw(widgetRaw, left, top, right, bottom);
        return;
    }
    float bx0, bz0, bx1, bz1;
    if (MapBounds(bx0, bz0, bx1, bz1)) {
        const float sx0 = originX + bx0 * zoom, sx1 = originX + bx1 * zoom;
        const float sy0 = originY + (mapWorldH - bz1) * zoom, sy1 = originY + (mapWorldH - bz0) * zoom;
        auto box = [&](float x0, float y0, float x1, float y1, uint32_t colour, float alpha) {
            x0 = std::max(x0, left), x1 = std::min(x1, right), y0 = std::max(y0, areaTop), y1 = std::min(y1, bottom);
            if (x1 > x0 && y1 > y0) DrawSolidRectAbs(widgetRaw, x0, y0, x1 - x0, y1 - y0, colour, alpha);
        };
        for (int i = 3; i >= 1; --i) box(sx0 - i, sy0 - i, sx1 + i, sy1 + i, 0xff393c3fu, 0.25f); // shadow
        box(sx0 - 1.0f, sy0 - 1.0f, sx1 + 1.0f, sy1 + 1.0f, 0xff65757eu, 1.0f);                // the frame line
        box(sx0, sy0, sx1, sy1, 0xff0a0c0bu, 1.0f);                                              // the map
    }
    // The HD map (each column's top floor, the game's textures); over it only what differs: a floor under it you're on,
    // drawn plain, and the top floors not on your level, dimmed
    const bool hd = DrawHdMap(widgetRaw, g_mapDungeon, zoom, originX, originY, mapWorldH, left, top, right, bottom);
    // A top-down view: in each column the floor nearest the height you stood at, lit from the north-west (higher ground
    // lighter, the low side of a drop in its shadow, so walls, steps and pits show), and dimmed when it is not on your
    // level. Sampled on screen cells (the UI renderer drops draws past a few thousand a frame), cells of one look merged
    // into strips per row.
    // Cells of whole metres on the world's grid (not the screen's): panning moves them with the map, it doesn't change
    // what they show
    const int cellM = std::max(1, static_cast<int>(std::ceil(5.0f / zoom)));
    const float cell = cellM * zoom;
    const int gx0 = static_cast<int>(std::floor((left - originX) / zoom / cellM)) * cellM;            // west edge of cell 0
    const int gzTop = static_cast<int>(std::ceil((mapWorldH - (top - originY) / zoom) / cellM)) * cellM; // north edge of row 0
    const int cells = static_cast<int>((right - left) / cell) + 3;
    static std::vector<float> bestD;
    static std::vector<int> bestY, aboveY, topY; // aboveY: the row before (north), -1 none; topY: the column's top floor
    static std::vector<uint8_t> bestKind, bestMat;
    aboveY.assign(static_cast<size_t>(cells), -1);
    // on your level: OnMapLevel (the floor shown)
    constexpr int kHdVeil = 0x1000;    // a look: the HD map's floor, dimmed
    for (int row = 0; !hd; ++row) { // the HD map shows your level itself; plain cells without it
        const int zNorth = gzTop - row * cellM, z = zNorth - cellM; // the row's southmost metre is sampled
        const float rowTop = originY + (mapWorldH - zNorth) * zoom;
        if (rowTop >= bottom) break;
        const float y = std::max(top, rowTop), rowH = std::min(bottom, rowTop + cell) - y;
        if (rowH <= 0.0f) {
            aboveY.assign(static_cast<size_t>(cells), -1);
            continue;
        }
        bestD.assign(static_cast<size_t>(cells), 1e9f);
        bestY.assign(static_cast<size_t>(cells), -1);
        topY.assign(static_cast<size_t>(cells), -1);
        bestKind.assign(static_cast<size_t>(cells), 0);
        bestMat.assign(static_cast<size_t>(cells), 0);
        if (z >= static_cast<int>(g_z0) && z < static_cast<int>(g_z0 + g_rows)) {
            const uint32_t r = static_cast<uint32_t>(z) - g_z0;
            for (uint32_t i = g_rowStart[r]; i < g_rowStart[r + 1]; ++i) {
                if (g_runDungeon[i] != g_mapDungeon) continue;
                const Run& run = g_runs[i];
                int c0 = static_cast<int>(std::floor(static_cast<float>(run.x0 - gx0) / cellM));
                int c1 = static_cast<int>(std::floor(static_cast<float>(run.x0 + run.length - 1 - gx0) / cellM));
                if (c1 < 0 || c0 >= cells) continue;
                c0 = std::max(0, c0);
                c1 = std::min(cells - 1, c1);
                const float d = std::fabs(run.Y() - g_mapPy);
                for (int c = c0; c <= c1; ++c) {
                    topY[c] = std::max(topY[c], run.Y());
                    if (d < bestD[c]) {
                        bestD[c] = d;
                        bestY[c] = run.Y();
                        bestKind[c] = static_cast<uint8_t>(run.Kind());
                        bestMat[c] = g_runMaterial[i];
                    }
                }
            }
        }
        // Each cell's look: kind, light (quantized to tenths) and whether it is on your level
        // look: the material + 1 (0 no floor)
        auto look = [&](int c, int& kind, int& light, bool& onLevel) {
            kind = c < cells && bestKind[c] ? bestMat[c] + 1 : 0;
            if (hd && kind && bestY[c] == topY[c]) {
                // The HD map shows this floor: nothing over it on your level, a dark veil on another
                kind = OnMapLevel(static_cast<float>(bestY[c])) ? 0 : kHdVeil;
                light = 10;
                onLevel = true;
                return;
            }
            light = 10;
            onLevel = true;
            if (!kind) return;
            const int h = bestY[c];
            float f = 1.0f + std::max(-0.3f, std::min(0.2f, (h - g_mapPy) / 60.0f)); // higher lighter, lower darker
            const int north = aboveY[c], west = c > 0 ? bestY[c - 1] : -1;
            if ((north >= 0 && north - h >= 2) || (west >= 0 && west - h >= 2)) f *= 0.62f;      // under a drop: shadow
            else if ((north >= 0 && h - north >= 2) || (west >= 0 && h - west >= 2)) f *= 1.12f; // a rise's lit edge
            light = static_cast<int>(std::lround(f * 10.0f));
            onLevel = OnMapLevel(h);
        };
        int stripKind = 0, stripLight = 10, stripC = 0;
        bool stripOnLevel = true;
        for (int c = 0; c <= cells; ++c) {
            int k = 0, light = 10;
            bool onLevel = true;
            look(c, k, light, onLevel);
            if (k == stripKind && (!k || (light == stripLight && onLevel == stripOnLevel))) continue;
            const float x0 = std::max(left, originX + (gx0 + stripC * cellM) * zoom);
            const float x1 = std::min(right, originX + (gx0 + c * cellM) * zoom);
            if (stripKind == kHdVeil && x1 > x0) {
                DrawSolidRectAbs(widgetRaw, x0, y, x1 - x0, rowH, 0xff0a0c0bu, 0.6f);
            } else if (stripKind && x1 > x0) {
                // What the floor is made of, as the game colours it; another level shows through faintly
                const uint32_t colour = g_materialColour[stripKind - 1];
                const float alpha = stripOnLevel ? 1.0f : 0.4f;
                DrawSolidRectAbs(widgetRaw, x0, y, x1 - x0, rowH, colour, alpha, stripLight / 10.0f);
            }
            stripKind = k;
            stripLight = light;
            stripOnLevel = onLevel;
            stripC = c;
        }
        aboveY.swap(bestY);
    }
    // A vault's or spire's traps on the level shown
    if (IsVault(g_mapDungeon)) {
        UpdateTrapLive(g_mapPx, g_mapPy, g_mapPz);
        UpdateFireballs(g_mapPx, g_mapPy, g_mapPz);
        g_mapTrapKinds = DrawTraps(widgetRaw,
                  [&](float x, float z, float& sx, float& sy) { sx = originX + x * zoom; sy = originY + (mapWorldH - z) * zoom; },
                  zoom, [&](const Trap& tr) {
                      return TrapShown(tr);
                  },
                  left, top, right, bottom);
    }
    // Footprints in this dungeon: at most 600 (the draw budget), the newest
    const std::vector<float>& stepAlpha = StepAlphas();
    const float foot = std::max(3.0f, std::min(7.0f, 0.7f * zoom));
    size_t shown = 0;
    // (each foot up to 6 dots: 400 of them stay within the draw budget the 600 single dots had)
    for (size_t i = g_steps.size(); i-- > 0 && shown < 400;) {
        const Step& s = g_steps[i];
        if (s.side > 1 || stepAlpha[i] <= 0.0f || (!(s.x < kCornerMaxX && s.z > kCornerMinZ) && VaultAt(s.x, s.y, s.z) < 0) ||
            MapHides(s.x, s.z) || VaultMapHidesHeight(s.y))
            continue;
        // A vault's or spire's: only the steps on the floor shown
        LevelPos at(s.x, s.z);
        if ((g_mapFloor >= 0 && FloorAt(g_mapDungeon, s.y) != g_mapFloor) || OffMapLevel(s.y)) continue;
        // the way walked: from the step before to the one after (not across a teleport)
        const Step& a = i > 0 && g_steps[i - 1].side <= 1 ? g_steps[i - 1] : s;
        const Step& b = i + 1 < g_steps.size() && g_steps[i + 1].side <= 1 ? g_steps[i + 1] : s;
        float dx = b.x - a.x, dz = b.z - a.z;
        const float len = std::sqrt(dx * dx + dz * dz);
        if (len > 0.01f) {
            dx /= len;
            dz /= len;
        } else {
            dx = 0.0f;
            dz = 1.0f;
        }
        const float off = s.side ? 0.3f : -0.3f; // a little left or right of the path
        const float wx = s.x - dz * off, wz = s.z + dx * off;
        const float sx = originX + wx * zoom, sy = originY + (mapWorldH - wz) * zoom;
        if (sx < left || sx > right || sy < top || sy > bottom) continue;
        DrawFootprint(widgetRaw, sx, sy, dx, -dz, foot, s.side, 0xff1a6cf0u, stepAlpha[i]);
        ++shown;
    }
}

#ifdef UMM_DEV_BRIDGE
// Real dungeon data, worker and draw path, without moving the player. The probe
// cycles beacon floors and zoom levels and is bounded by hdpool's 60-second timer.
void DrawPoolTest(void* widget,const float* rect) {
    if(!hdpool::g_testHalls || GetTickCount64()>=hdpool::g_testUntil || !Load() || !HdTexturesReady() || !g_dungeonCount)return;
    static uint64_t phaseSeen=UINT64_MAX;
    static Beacon centre{};
    const uint64_t phase=GetTickCount64()/5000;
    if(phaseSeen!=phase){
        phaseSeen=phase;
        const unsigned d=unsigned(phase%g_dungeonCount);const auto& dungeon=g_dungeons[d];
        if(!dungeon.Beacons())return;
        centre=g_beacons[dungeon.firstBeacon+(phase/g_dungeonCount)%dungeon.Beacons()];
        const float oldX=g_mapPx,oldZ=g_mapPz;g_mapPx=centre.x;g_mapPz=centre.z;
        auto grid=BuildMapGrid(d,centre.y);g_mapPx=oldX;g_mapPz=oldZ;
        std::lock_guard lock(g_tileLock);g_liveGrid[0]=grid;
    }
    if(!g_liveGrid[0])return;
    const float left=rect[0]+180,top=rect[1]+180,w=900,h=600,zoom=(phase%2)?4.0f:8.0f;
    DrawSolidRectAbs(widget,left,top,w,h,0xff0a0c0bu,1.0f);
    DrawHdTiles(widget,g_liveGrid[0],left+w/2-centre.x*zoom,zoom,top+h/2+centre.z*zoom,zoom,left,top,left+w,top+h);
}
#endif

// Hollow Halls Progression (another mod in the same game process, optional): it publishes the beacons its host has on
// record for you in a small shared block, Local\\HollowHallsProgression.<pid>, and takes a journey request there. Its
// halls and beacon numbers are the ones in halls.bin.
struct HhpLink {          // 20 bytes, as Hollow Halls Progression lays it out
    uint32_t magic;       // 'HHL1'
    volatile LONG known;  // 1 while masks hold the host's record
    uint8_t masks[8];     // per hall: bit n = beacon n + 1 reached
    volatile LONG request; // 0 none, else 0x80000000 | hall << 8 | beacon (from 0)
};
static_assert(sizeof(HhpLink) == 20, "Hollow Halls Progression link layout");

HhpLink* g_hhpBlock = nullptr;
uint64_t g_hhpNextTry = 0;
HhpLink* HhpBlock() {
    if (g_hhpBlock) return g_hhpBlock;
    const uint64_t now = GetTickCount64();
    if (now < g_hhpNextTry) return nullptr;
    g_hhpNextTry = now + 2000;
    wchar_t name[64];
    swprintf_s(name, L"Local\\HollowHallsProgression.%lu", static_cast<unsigned long>(GetCurrentProcessId()));
    HANDLE mapping = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, name);
    if (!mapping) return nullptr;
    auto* view = static_cast<HhpLink*>(MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(HhpLink)));
    CloseHandle(mapping); // the view keeps it
    if (view && view->magic != 0x314C4848u) {
        UnmapViewOfFile(view);
        view = nullptr;
    }
    g_hhpBlock = view;
    return g_hhpBlock;
}
void ReleaseHhpBlock() {
    if (g_hhpBlock) {
        UnmapViewOfFile(g_hhpBlock);
        g_hhpBlock = nullptr;
    }
    g_hhpNextTry = 0;
}

// The number a Hollow Halls beacon is shown with: halls.bin keeps Hollow Halls Progression's stored order (its saved
// progress, chat lines and the link above use it), and where that differs from the order you reach them on foot the
// number shown differs too. A copy of its halls.h kShownNumber: Albaneve Summits (dungeon 4) shows its stored beacons
// 1, 2, 3 as 3, 1, 2 (2026-11-12).
uint32_t ShownBeaconNumber(int dungeon, uint32_t i) {
    static constexpr uint32_t kAlbaneve[] = {3, 1, 2};
    if (dungeon == 4 && i < 3) return kAlbaneve[i];
    return i + 1;
}

// Over the markers: each Return Beacon's number on a badge beside it (in Hollow Halls Progression's order), and you.
// With Hollow Halls Progression a beacon you've reached is bright and a click travels there; one you haven't is grey.
// Returns true while a badge is under the mouse.
// The way your character faces, from its own entity's CurrentTransform (a player entity, id under 0x400, standing where
// you are): forward = +z turned by its rotation quaternion {x, y, z, w} at +0x18. The entity's slot is remembered;
// looked for again at most twice a second.
// The character's own transform: the entity nearest your spot, by height too when it is known (in a vault, first match by
// x and z was a statue a floor below, facing north: Facing Up stopped turning there, 2026-11-14)
bool PlayerFacingInner(uint8_t* reg, int posType, float px, float py, float pz, bool haveY, float& fx, float& fz) {
    static uint64_t s_slot = ~0ull, s_lastSearch = 0;
    static void* s_reg = nullptr;
    uint8_t* map = reg + 0x148;
    const uint64_t capacity = *reinterpret_cast<uint64_t*>(map + 0x10);
    auto* used = *reinterpret_cast<uint64_t**>(map + 0x08);
    auto* ids = *reinterpret_cast<uint32_t**>(map + 0x28);
    auto* records = *reinterpret_cast<uint8_t***>(reg + 0x188);
    if (!used || !ids || !records || capacity > (1u << 22)) return false;
    // distance squared from your spot (-1: not a candidate), and its facing
    auto read = [&](uint64_t i, float& ox, float& oz) -> double {
        if (i >= capacity || !(used[i >> 6] >> (i & 63) & 1) || ids[i] == 0 || ids[i] >= 0x400 || !records[i]) return -1.0;
        uint16_t sz = 0;
        const uint8_t* ct = EcsComponent(records[i], static_cast<uint16_t>(posType), &sz);
        if (!ct || sz != 0x38) return -1.0;
        const double ex = reinterpret_cast<const int64_t*>(ct)[0] / 4294967296.0 - px;
        const double ey = haveY ? reinterpret_cast<const int64_t*>(ct)[1] / 4294967296.0 - py : 0.0;
        const double ez = reinterpret_cast<const int64_t*>(ct)[2] / 4294967296.0 - pz;
        if (ex * ex + ez * ez > 1.5 * 1.5 || ey * ey > 2.0 * 2.0) return -1.0;
        const float* q = reinterpret_cast<const float*>(ct + 0x18);
        const float x = 2.0f * (q[0] * q[2] + q[3] * q[1]), z = 1.0f - 2.0f * (q[0] * q[0] + q[1] * q[1]);
        const float len = std::sqrt(x * x + z * z);
        if (!std::isfinite(len) || len < 0.2f) return -1.0;
        ox = x / len;
        oz = z / len;
        return ex * ex + ey * ey + ez * ez;
    };
    float ox = 0.0f, oz = 0.0f;
    // the one found before, while it stays on your spot (you are the entity at it; something else only passes by)
    if (s_reg == reg) {
        const double d = read(s_slot, ox, oz);
        if (d >= 0.0 && d < 0.3 * 0.3) {
            fx = ox, fz = oz;
            return true;
        }
    }
    const uint64_t now = GetTickCount64();
    if (now - s_lastSearch < 500ULL) {
        const double d = s_reg == reg ? read(s_slot, ox, oz) : -1.0;
        if (d < 0.0) return false;
        fx = ox, fz = oz;
        return true;
    }
    s_lastSearch = now;
    s_reg = reg;
    double best = -1.0;
    for (uint64_t i = 0; i < capacity; ++i) {
        if (!(used[i >> 6] >> (i & 63) & 1) || ids[i] >= 0x400) continue;
        const double d = read(i, ox, oz);
        if (d >= 0.0 && (best < 0.0 || d < best)) best = d, s_slot = i, fx = ox, fz = oz;
    }
    return best >= 0.0;
}
bool PlayerFacing(float px, float py, float pz, bool haveY, float& fx, float& fz) {
    auto* reg = static_cast<uint8_t*>(g_waterRegistry.load(std::memory_order_relaxed));
    for (int r = 0; !reg && r < kMaxWaterRegistries; ++r) reg = static_cast<uint8_t*>(g_waterRegistries[r].load(std::memory_order_relaxed));
    if (!reg) return false;
    static void* s_typesReg = nullptr;
    static int s_pos = -1;
    __try {
        if (s_typesReg != reg) {
            s_typesReg = reg;
            s_pos = EcsTypeByName(reg, "CurrentTransform");
        }
        return s_pos >= 0 && PlayerFacingInner(reg, s_pos, px, py, pz, haveY, fx, fz);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Whether you stand on the floor the dungeon map shows (true when it shows no single floor or your height isn't known):
// off it, your arrow is a dotted outline
bool PlayerOnShownFloor(uint8_t* client) {
    float y = 0.0f, x = 0.0f, z = 0.0f;
    if (g_mapDungeon < 0 || !client || !LocalPlayerY(client, y) || !GetHudPlayerWorldPos(client, x, z)) return true;
    int floor = -1, level = 0;
    PlaceLevel(g_mapDungeon, x, y, z, floor, level);
    if (g_mapFloor >= 0 && floor != g_mapFloor) return false;
    // (a floor of several levels: the level shown)
    return LevelCount(g_mapDungeon, g_mapFloor) < 2 || level == g_mapLevel;
}

// A spot is one of the shown dungeon's own respawn beacons (within 3 m): the 3D view draws those as numbered badges
// alone ("return beacons already show on the dungeon map, no need to list them twice, let's just use the numbered
// ones", the user, 2026-11-26, of the game's own beacon pin beside each badge)
// A vault's or spire's legend: the symbols drawn, each as the map draws it, in a box whose lower left corner is at
// boxX, bottomY. The dungeon map's (lower left of the map) and the live view's.
void DrawVaultLegend(void* widgetRaw, float boxX, float bottomY, unsigned trapKinds, bool beacons, bool pads, bool exits) {
    struct Row { int kind; const char* text; };
    Row rows[16];
    int n = 0;
    // only what the floor shown has (a beacon two floors up listed here confused, 2026-11-09)
    if (beacons) rows[n++] = {0, OreName(kBeaconsFirst)};
    if (pads) rows[n++] = {1, umm_lang::T(umm_lang::Str::TeleportPair)};
    if (exits) rows[n++] = {2, umm_lang::T(umm_lang::Str::OneWayTeleport)};
    // the traps on the floor shown (DrawMapPlan: trapKinds)
    if (trapKinds & (1u << 1)) rows[n++] = {3, umm_lang::T(umm_lang::Str::SpikeTrap)};
    if (trapKinds & (1u << 2)) rows[n++] = {4, umm_lang::T(umm_lang::Str::FireTrap)};
    if (trapKinds & (1u << 3)) rows[n++] = {5, umm_lang::T(umm_lang::Str::ElectricTrap)};
    if (trapKinds & (1u << 4)) rows[n++] = {6, umm_lang::T(umm_lang::Str::TrapRail)};
    if (trapKinds & (1u << 21)) rows[n++] = {7, umm_lang::T(umm_lang::Str::LockedDoor)};
    if (trapKinds & (1u << 22)) rows[n++] = {8, umm_lang::T(umm_lang::Str::ClosedDoor)}; // a plain door, shut (opens by hand)
    if (trapKinds & (1u << 23)) rows[n++] = {9, umm_lang::T(umm_lang::Str::OpenDoor)};
    if (trapKinds & (1u << 6)) rows[n++] = {13, umm_lang::T(umm_lang::Str::MagicBarrier)};
    if (trapKinds & (1u << 10)) rows[n++] = {10, umm_lang::T(umm_lang::Str::PressurePlate)};
    if (trapKinds & (1u << 11)) rows[n++] = {11, umm_lang::T(umm_lang::Str::ButtonLever)};
    if (trapKinds & (1u << 12)) rows[n++] = {12, umm_lang::T(umm_lang::Str::ShootSwitch)};
    float textW = 0.0f;
    for (int i = 0; i < n; ++i) textW = std::max(textW, umm_lang::TextWidth(rows[i].text) * 1.5f + 6.0f);
    const float rowH = 30.0f, pad = 10.0f, iconW = 30.0f;
    const float boxW = pad + iconW + 8.0f + textW + pad, boxH = pad * 2.0f + rowH * n;
    const float boxY = bottomY - boxH;
    if (n) DrawSolidRectAbs(widgetRaw, boxX, boxY, boxW, boxH, 0xff0a0e10u, 0.75f);
    for (int i = 0; i < n; ++i) {
        const float cx = boxX + pad + iconW * 0.5f, cy = boxY + pad + rowH * (i + 0.5f);
        if (rows[i].kind == 0) {
            DrawAssetRectAbs(widgetRaw, kCirclePrimitive, cx - 11.0f, cy - 11.0f, 22.0f, 22.0f, 0xff3cc8f8u, 0.95f);
            DrawAssetRectAbs(widgetRaw, kCirclePrimitive, cx - 9.0f, cy - 9.0f, 18.0f, 18.0f, 0xff0a0e10u, 0.92f);
            DrawLabelAbs(cx - 11.0f, cy - 11.0f, 22.0f, 22.0f, "1", 0xffffffffu, 1.0f, TextAlignH::Center, TextAlignV::Center);
        } else if (rows[i].kind == 1) {
            DrawAssetRectAbs(widgetRaw, kCirclePrimitive, cx - 11.0f, cy - 11.0f, 22.0f, 22.0f, 0xff0a0e10u, 0.85f);
            DrawAssetRectAbs(widgetRaw, kCircleOutlinePrimitive, cx - 11.0f, cy - 11.0f, 22.0f, 22.0f, 0xffd8c85au, 0.95f);
            DrawLabelAbs(cx - 11.0f, cy - 11.0f, 22.0f, 22.0f, "A", 0xffd8c85au, 0.95f, TextAlignH::Center, TextAlignV::Center);
        } else if (rows[i].kind == 2) {
            DrawAssetRectAbs(widgetRaw, kCirclePrimitive, cx - 11.0f, cy - 11.0f, 22.0f, 22.0f, 0xff0a0e10u, 0.85f);
            DrawAssetRectAbs(widgetRaw, kCircleOutlinePrimitive, cx - 11.0f, cy - 11.0f, 22.0f, 22.0f, 0xff3cc8f8u, 0.95f);
            DrawAssetRectAbs(widgetRaw, kCircleOutlinePrimitive, cx - 6.0f, cy - 6.0f, 12.0f, 12.0f, 0xff3cc8f8u, 0.95f);
        } else if (rows[i].kind == 3) { // a spike plate
            DrawSolidRectAbs(widgetRaw, cx - 10.0f, cy - 10.0f, 20.0f, 20.0f, 0xff3a3ad8u, 0.5f);
            for (int a = -1; a <= 1; a += 2)
                for (int c2 = -1; c2 <= 1; c2 += 2)
                    DrawSolidRectAbs(widgetRaw, cx + a * 5.0f - 2.0f, cy + c2 * 5.0f - 2.0f, 4.0f, 4.0f, 0xff2020b0u, 0.9f);
        } else if (rows[i].kind >= 7 && rows[i].kind <= 9) { // a door: locked, closed, open
            const uint32_t c = rows[i].kind == 7 ? 0xff3a3ae0u : rows[i].kind == 8 ? 0xff20b0f0u : 0xff50c860u;
            DrawSolidRectAbs(widgetRaw, cx - 9.0f, cy - 9.0f, 18.0f, 18.0f, c, 0.95f);
            DrawSolidRectAbs(widgetRaw, cx - 3.0f, cy - 6.0f, 6.0f, 12.0f, 0xff0a0e10u, rows[i].kind == 9 ? 0.2f : 0.75f);
        } else if (rows[i].kind == 13) { // a barrier
            DrawSolidRectAbs(widgetRaw, cx - 8.0f, cy - 8.0f, 16.0f, 16.0f, 0xffd060b0u, 0.75f);
        } else if (rows[i].kind >= 10 && rows[i].kind <= 12) { // a switch
            const uint32_t c = 0xff40e0f0u;
            if (rows[i].kind == 10) {
                DrawSolidRectAbs(widgetRaw, cx - 8.0f, cy - 8.0f, 16.0f, 2.0f, c, 0.95f);
                DrawSolidRectAbs(widgetRaw, cx - 8.0f, cy + 6.0f, 16.0f, 2.0f, c, 0.95f);
                DrawSolidRectAbs(widgetRaw, cx - 8.0f, cy - 8.0f, 2.0f, 16.0f, c, 0.95f);
                DrawSolidRectAbs(widgetRaw, cx + 6.0f, cy - 8.0f, 2.0f, 16.0f, c, 0.95f);
            } else if (rows[i].kind == 11) {
                DrawAssetRectAbs(widgetRaw, kCirclePrimitive, cx - 7.0f, cy - 7.0f, 14.0f, 14.0f, c, 0.95f);
            } else {
                DrawAssetRectAbs(widgetRaw, kCircleOutlinePrimitive, cx - 9.0f, cy - 9.0f, 18.0f, 18.0f, c, 0.95f);
                DrawAssetRectAbs(widgetRaw, kCirclePrimitive, cx - 2.5f, cy - 2.5f, 5.0f, 5.0f, c, 0.95f);
            }
        } else if (rows[i].kind == 6) { // a rail
            for (int a = -1; a <= 1; ++a) DrawSolidRectAbs(widgetRaw, cx + a * 7.0f - 3.0f, cy - 3.0f, 6.0f, 6.0f, 0xff1c1c90u, 0.85f);
        } else { // a fireball lane or an electric beam: its launcher and dots
            const uint32_t c = rows[i].kind == 4 ? 0xff1a8cffu : 0xffffe08cu;
            DrawAssetRectAbs(widgetRaw, kCirclePrimitive, cx - 11.0f, cy - 6.0f, 12.0f, 12.0f, c, 0.95f);
            for (int a = 0; a < 3; ++a) DrawSolidRectAbs(widgetRaw, cx + 3.0f + a * 4.5f, cy - 1.5f, 3.0f, 3.0f, c, 0.85f);
        }
        DrawLabelAbs(boxX + pad + iconW + 8.0f, cy - rowH * 0.5f, textW, rowH, rows[i].text, 0xffe8e4dcu, 0.95f,
                     TextAlignH::Left, TextAlignV::Center);
    }
}
bool MapBeaconAt(float x, float z) {
    if (!MapActive()) return false;
    const Dungeon& d = g_dungeons[g_mapDungeon];
    for (uint32_t i = 0; i < d.Beacons(); ++i) {
        const Beacon& b = g_beacons[d.firstBeacon + i];
        if (std::fabs(b.x - x) < 3.0f && std::fabs(b.z - z) < 3.0f) return true;
    }
    return false;
}

char PadLetter(uint32_t i) { return static_cast<char>('A' + (i/2)%26); }

bool PadLink(const Dungeon& d, uint32_t i, PadExit& link) {
    if (i >= d.Pads()+d.Exits()) return false;
    const auto first = d.firstBeacon+d.Beacons();
    const Beacon& p = g_beacons[first+i];
    if (i < d.Pads()) {
        if ((i^1u) >= d.Pads()) return false;
        link = {p,g_beacons[first+(i^1u)],false};
        return true;
    }
    for (const auto& exit : kPadExits) {
        const auto& a = exit.source;
        if (std::fabs(p.x-a.x)<0.1f && std::fabs(p.y-a.y)<0.1f && std::fabs(p.z-a.z)<0.1f) {
            link = exit;
            return true;
        }
    }
    return false;
}

void DrawPadBadge(void* widget, uint32_t i, bool paired, float x, float y) {
    const float r = paired ? 15.0f : 11.0f;
    const uint32_t ink = paired ? 0xffd8c85au : 0xff3cc8f8u;
    DrawAssetRectAbs(widget,kCirclePrimitive,x-r,y-r,2*r,2*r,0xff0a0e10u,0.85f);
    DrawAssetRectAbs(widget,kCircleOutlinePrimitive,x-r,y-r,2*r,2*r,ink,0.95f);
    if (paired) {
        const char letter[] = {PadLetter(i),0};
        DrawLabelAbs(x-r,y-r+1,2*r,2*r,letter,ink,0.95f,TextAlignH::Center,TextAlignV::Center,nullptr,0.75f);
    } else DrawAssetRectAbs(widget,kCircleOutlinePrimitive,x-6,y-6,12,12,ink,0.95f);
}

void DrawPadDestination(void* widgetRaw,int site,const PadExit& link,float px,float py,float right) {
    if (link.outside) {
        const char* label=umm_lang::T(umm_lang::Str::OverworldMap);
        const float w=umm_lang::TextWidth(label)*1.4f+20;
        const float x=px+18+w<right ? px+18 : px-18-w;
        DrawSolidRectAbs(widgetRaw,x,py-14,w,28,0xff15191au,0.94f);
        DrawLabelAbs(x,py-14,w,28,label,0xff3cc8f8u,1,TextAlignH::Center,TextAlignV::Center);
        return;
    }
    const auto number = [&](const Beacon& b) {
        int part, level;
        PlaceLevel(site,b.x,b.y,b.z,part,level);
        return SplitParts(site) ? part : LevelsBelow(site,part)+level;
    };
    const int fp=number(link.source), fq=number(link.target);
    const float y=link.source.y, ty=link.target.y;
    constexpr float level=1.0f;
    if (!(fp >= 0 && fq >= 0 ? fp != fq : std::fabs(ty - y) > 6.0f)) return;
    const bool up = ty > y;
    const uint32_t ink = 0xffd8c85au;
    const float h = 22.0f, w = fq >= 0 ? 40.0f : 24.0f, x0 = px + 19 + w < right ? px + 18 : px - 18 - w, y0 = py - h * 0.5f;
    // the chip: a dark pill with a thin teal edge
    DrawAssetRectAbs(widgetRaw, kCirclePrimitive, x0 - 1.0f, y0 - 1.0f, h + 2.0f, h + 2.0f, ink, 0.55f * level);
    DrawAssetRectAbs(widgetRaw, kCirclePrimitive, x0 + w - h - 1.0f, y0 - 1.0f, h + 2.0f, h + 2.0f, ink, 0.55f * level);
    DrawSolidRectAbs(widgetRaw, x0 + h * 0.5f, y0 - 1.0f, w - h, h + 2.0f, ink, 0.55f * level);
    DrawAssetRectAbs(widgetRaw, kCirclePrimitive, x0, y0, h, h, 0xff0a0e10u, 0.92f * level);
    DrawAssetRectAbs(widgetRaw, kCirclePrimitive, x0 + w - h, y0, h, h, 0xff0a0e10u, 0.92f * level);
    DrawSolidRectAbs(widgetRaw, x0 + h * 0.5f, y0, w - h, h, 0xff0a0e10u, 0.92f * level);
    // the arrow: a filled triangle (1 px rows) over a stem, 12 px tall
    const float cx = x0 + 12.0f, top = y0 + 4.0f, triH = 7.0f, stemH = 5.0f;
    for (int k = 0; k < static_cast<int>(triH); ++k) {
        const float f = (k + 0.5f) / triH, half = 0.5f + 5.0f * f; // narrow at the tip
        const float ry = up ? top + k : top + stemH + triH - 1.0f - k;
        DrawSolidRectAbs(widgetRaw, cx - half, ry, half * 2.0f, 1.0f, ink, 0.95f * level);
    }
    DrawSolidRectAbs(widgetRaw, cx - 1.5f, up ? top + triH : top, 3.0f, stemH, ink, 0.95f * level);
    if (fq >= 0) {
        char num[8];
        std::snprintf(num, sizeof(num), "%d", fq + 1);
        DrawLabelAbs(x0 + 20.0f, y0, w - 22.0f, h, num, 0xfff0ecdcu, 0.95f * level, TextAlignH::Center, TextAlignV::Center,
                     nullptr, 0.85f);
    }
}

int g_clickedPad = -1;

bool DrawMapBeacons(void* widgetRaw, const float* rootRect, uint8_t* mapState, bool haveCursor, float mx, float my,
                    bool clicked, bool padClickAllowed) {
    if (!MapActive() || !widgetRaw) return false;
    float zoom = 0.0f, originX = 0.0f, originY = 0.0f, mapWorldH = 0.0f;
    // In the 3D view too (from DrawSpinPins, no map state): each thing where it stands in the view ("3d view is not
    // including these details for markers", the user, 2026-11-26, of the legend, the teleporters and the numbered beacons)
    const bool in3d = spin::g_on;
    if (!in3d && !LevelMapView(mapState, zoom, originX, originY, mapWorldH)) return false;
    const float top = rootRect[1] + 114.0f;
    const float viewRight = rootRect[0] + (rootRect[2] > 100.0f ? rootRect[2] : 1920.0f);
    const float viewBottom = rootRect[1] + (rootRect[3] > 100.0f ? rootRect[3] : 1080.0f) - 150.0f;
    const auto place = [&](float x, float y, float z, float& sx, float& sy) {
        if (in3d) return spin::ToScreen(rootRect[0], top, viewRight, viewBottom, x, y + 0.6f, z, sx, sy);
        sx = originX + x * zoom, sy = originY + (mapWorldH - z) * zoom;
        return true;
    };
    const Dungeon& d = g_dungeons[g_mapDungeon];
    HhpLink* hhp = HhpBlock();
    const bool travel = hhp && hhp->known == 1 && !IsVault(g_mapDungeon); // Hollow Halls Progression knows the halls only
    constexpr float kBadge = 26.0f;
    bool anyHovered = false;
    int shownPads = 0, shownExits = 0, shownBeacons = 0; // on the floor shown, for the legend
    int padClick = -1;
    // The door, switch, barrier or trap under the cursor (as DrawMapPlan draws them: a vault's, on the level shown), for
    // Embervale Teleport: it lands beside it (keepOff), never on a plate or in a doorway. No title (the map shows none).
    if (haveCursor && IsVault(g_mapDungeon) && !in3d) {
        LoadTraps();
        const Trap* best = nullptr;
        float bestD = 14.0f;
        for (const Trap& tr : g_traps) {
            if (tr.kind == 7 || tr.kind == 8 || tr.kind == 0) continue;
            if (!TrapShown(tr)) continue;
            const float tx = originX + tr.x * zoom, ty = originY + (mapWorldH - tr.z) * zoom;
            if (ty < top) continue;
            const float reach = tr.kind == 1 ? std::max(14.0f, 2.0f * zoom) : 14.0f; // a spike plate: its 4 m square
            const float dd = std::hypot(mx - tx, my - ty);
            if (dd <= reach && (!best || dd < bestD)) best = &tr, bestD = dd;
        }
        if (best) {
            const uint8_t live = g_trapLive.size() == g_traps.size() ? g_trapLive[best - g_traps.data()] : 0;
            using umm_lang::Str;
            const Str s = best->kind == 5 ? (live == 1 ? Str::LockedDoor : live == 3 ? Str::OpenDoor : Str::ClosedDoor)
                        : best->kind == 6 ? Str::MagicBarrier : best->kind == 1 ? Str::SpikeTrap : best->kind == 2 ? Str::FireTrap
                        : best->kind == 3 ? Str::ElectricTrap : best->kind == 4 ? Str::TrapRail : best->kind == 10 ? Str::PressurePlate
                        : best->kind == 11 ? Str::ButtonLever : Str::ShootSwitch;
            NoteHoverSpot(best->x, best->y, best->z, umm_lang::T(s), true);
        }
    }
    for (uint32_t i = 0; i < d.Pads() + d.Exits(); ++i) {
        const Beacon& p = g_beacons[d.firstBeacon + d.Beacons() + i];
        float px = 0, py = 0;
        const bool paired = i < d.Pads();
        if (!place(p.x,p.y,p.z,px,py) || py - (paired ? 15 : 11) < top) continue;
        LevelPos at(p.x,p.z);
        if ((g_mapFloor >= 0 && FloorAt(g_mapDungeon,p.y) != g_mapFloor) || OffMapLevel(p.y) || !OnMapLevel(p.y)) continue;
        if (paired) ++shownPads;
        else ++shownExits;
        DrawPadBadge(widgetRaw, i, paired, px, py);
        if (!haveCursor || std::hypot(mx-px,my-py) > (paired ? 17 : 13)) continue;
        anyHovered = true;
        char name[96];
        if (paired) std::snprintf(name,sizeof(name),"%s %c",umm_lang::T(umm_lang::Str::Teleporter),PadLetter(i));
        NoteHoverSpot(p.x,p.y,p.z,paired ? name : umm_lang::T(umm_lang::Str::OneWayTeleport),true);
        PadExit link{};
        if (PadLink(d,i,link)) {
            DrawPadDestination(widgetRaw,g_mapDungeon,link,px,py,viewRight);
            if (clicked && padClickAllowed) padClick = int(i);
        }
    }
    for (uint32_t i = 0; i < d.Beacons(); ++i) {
        const Beacon& b = g_beacons[d.firstBeacon + i];
        float sx = 0.0f, sy = 0.0f;
        const bool seen = place(b.x, b.y, b.z, sx, sy);
        if (!in3d) sx += 12.0f, sy -= 14.0f; // (beside the game's own pin; in the 3D view the badge stands for it)
        LevelPos at(b.x, b.z);
        if ((g_mapFloor >= 0 && FloorAt(g_mapDungeon, b.y) != g_mapFloor) || OffMapLevel(b.y)) continue; // only the floor shown's beacons
        ++shownBeacons;
        if (!seen || sy - kBadge * 0.5f < top) continue; // (on the floor, out of the view: in the legend all the same)
        const bool reached = travel && i < 8 && (hhp->masks[g_mapDungeon] >> i & 1);
        // A beacon on another floor than yours (more than kLevelBandM up or down, as the floors the map dims) is dimmed:
        // in a vault the levels lie over each other
        const float level = !OnMapLevel(b.y) ? 0.4f : 1.0f;
        // The badge or the beacon's icon under it (one title for both)
        const float ix = sx - 12.0f, iy = sy + 14.0f;
        const bool hovered = haveCursor && ((std::fabs(mx - sx) <= kBadge * 0.5f + 2.0f && std::fabs(my - sy) <= kBadge * 0.5f + 2.0f) ||
                                            (std::fabs(mx - ix) <= 12.0f && std::fabs(my - iy) <= 12.0f));
        const float ring = hovered ? kBadge + 10.0f : kBadge + 4.0f;
        DrawAssetRectAbs(widgetRaw, kCirclePrimitive, sx - ring * 0.5f, sy - ring * 0.5f, ring, ring,
                         travel && !reached ? 0xff8c9296u : hovered && reached ? 0xff7ae6ffu : 0xff3cc8f8u,
                         hovered ? 0.95f : 0.95f * level); // amber, grey
        DrawAssetRectAbs(widgetRaw, kCirclePrimitive, sx - kBadge * 0.5f, sy - kBadge * 0.5f, kBadge, kBadge, 0xff0a0e10u,
                         hovered ? 0.92f : 0.92f * level);
        char num[8];
        std::snprintf(num, sizeof(num), "%u", ShownBeaconNumber(g_mapDungeon, i));
        DrawLabelAbs(sx - kBadge * 0.5f, sy - kBadge * 0.5f, kBadge, kBadge, num, travel && !reached ? 0xffb4b4b4u : 0xffffffffu,
                     (travel && !reached ? 0.7f : 1.0f) * (hovered ? 1.0f : level), TextAlignH::Center, TextAlignV::Center);
        if (hovered) {
            anyHovered = true;
            char title[128];
            std::snprintf(title, sizeof(title), "%s %u", OreName(kBeaconsFirst), ShownBeaconNumber(g_mapDungeon, i));
            NoteHoverSpot(b.x, b.y, b.z, title, true); // beside it: on its spot the character stood inside the beacon (2026-12-02)
            DrawMapHoverTitle(sx + kBadge * 0.5f + 10.0f, sy, title);
            if (clicked && reached) InterlockedExchange(&hhp->request, static_cast<LONG>(0x80000000u | g_mapDungeon << 8 | i));
        }
    }
    // A vault's or spire's legend, lower left: the symbols it uses, each as the map draws it
    if (IsVault(g_mapDungeon))
        DrawVaultLegend(widgetRaw, rootRect[0] + 24.0f, rootRect[1] + (rootRect[3] > 100.0f ? rootRect[3] : 1080.0f) - 64.0f - 16.0f, g_mapTrapKinds, shownBeacons,
                        shownPads, shownExits);
    if (padClick >= 0) g_clickedPad = padClick;
    return anyHovered; // you and the other players: DrawDungeonMapPlayers (map_key_panel.cpp)
}

#include "dungeon_spin.inl"

} // namespace halls

// Embervale Teleport: on a dungeon map, the height band of the level it shows (low, high in metres: halls::SelectFloor
// / SetMapLevel), so a map teleport there lands on that level instead of on the ground above the dungeon. 0 when no
// dungeon map is up. Game thread only (the map's frame).
// (only the running copy: a copy left loaded by a hot reload keeps the band of the last map it drew, and answered a
// Hydrodame teleport with a Hollow Hall's band 1 km up, 2026-11-25; Embervale Teleport asks this name only)
// Embervale Teleport: the shown dungeon's name, while you are outside it ("... to Wooden Chest in Hydrodame"); 0 when
// you are in it, its name isn't known (its map wasn't opened from its pin this session) or no dungeon map is up
extern "C" __declspec(dllexport) int MapDungeonName(char* out, int capacity) {
    if (!out || capacity < 2 || !halls::MapActive() || GetTickCount64() - halls::g_mapFrameTick > 300ULL || halls::g_mapPlayerInside)
        return 0;
    const int d = halls::g_mapDungeon;
    if (d < 0 || d >= 256 || halls::g_dungeonNames[d].empty()) return 0;
    std::snprintf(out, static_cast<size_t>(capacity), "%s", halls::g_dungeonNames[d].c_str());
    return 1;
}
// Embervale Teleport: the shown dungeon's highest scanned floor at a spot (xyz[0], xyz[2] in; xyz[1] out, m) within 1 m
// and inside the band the map shows, so a spot teleport lands on that floor, never on the roof over it (the whole
// dungeon's band is too tall to search: a teleport landed on a dungeon's roof, 2026-11-26). 0: no floor there.
extern "C" __declspec(dllexport) int MapDungeonFloor(double* xyz) {
    using namespace halls;
    if (!xyz || !MapActive() || GetTickCount64() - g_mapFrameTick > 300ULL || !g_rowStart || !g_runs || !g_runDungeon) return 0;
    const float x = static_cast<float>(xyz[0]), z = static_cast<float>(xyz[2]);
    // the shown level's own floor there (a level is a place: levels share heights, so a band alone could pick another
    // level's ground or a roof)
    if (float ly = 0.0f; LevelFloorY(g_mapDungeon, g_mapFloor, g_mapLevel, x, z, ly)) {
        xyz[1] = ly;
        return 1;
    }
    const LevelPos at(x, z); // (OnMapLevel below asks about this spot)
    const int zc = static_cast<int>(std::floor(z)), xc = static_cast<int>(std::floor(x));
    int best = -100000;
    for (int zz = zc - 1; zz <= zc + 1; ++zz) {
        if (zz < static_cast<int>(g_z0) || zz >= static_cast<int>(g_z0 + g_rows)) continue;
        const uint32_t r = static_cast<uint32_t>(zz) - g_z0;
        for (uint32_t i = g_rowStart[r]; i < g_rowStart[r + 1]; ++i) {
            const Run& run = g_runs[i];
            if (g_runDungeon[i] != g_mapDungeon || run.Kind() == 3) continue; // its own floors, not a hazard
            if (xc + 1 < run.x0 || xc - 1 >= run.x0 + run.length) continue;
            if (run.Y() < g_mapLo || run.Y() > g_mapHi) continue;
            // only a run on a kept floor (not a pruned roof or slab) of the level shown
            if (!NearAFloor(g_mapDungeon, x, static_cast<float>(run.Y()), z) || !OnMapLevel(static_cast<float>(run.Y()))) continue;
            best = std::max(best, run.Y());
        }
    }
    if (best <= -100000) return 0;
    xyz[1] = best;
    return 1;
}
extern "C" __declspec(dllexport) int MapDungeonBand(double* lowHigh) {
    if (!lowHigh || !halls::MapActive() || GetTickCount64() - halls::g_mapFrameTick > 300ULL || !(halls::g_mapHi > halls::g_mapLo) ||
        halls::g_mapLo <= 0.0f)
        return 0;
    lowHigh[0] = halls::g_mapLo, lowHigh[1] = halls::g_mapHi;
    return 1;
}
