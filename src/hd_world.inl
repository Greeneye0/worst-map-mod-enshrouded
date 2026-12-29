// Included in map_key_panel.cpp's private namespace, after ground_areas.inl (uses halls.inl's Windows image decoder libs).
// DEV PROTOTYPE (2026-12-10): the HD world map. Stitched top-down photos of the world, drawn in the game's World Map
// layer (over its terrain, under its fog of war, markers, roads and key hints) through the GPU pool, with the Shroud
// drawn by the mod at run time for the player's Flame level.
//   <data folder>/hdworld.pak and hdzones.bin: evidence/hd-world-map/make_hdworld_pack.py (formats in its header).
//   - the photos carry no Shroud. hdzones.bin holds, for every metre, the Flame level its Shroud zone needs (the game's
//     own FogZone map data) and the game's Shroud cloud texture.
//   - a tile is decoded and its Shroud painted on a worker thread: the ground under any Shroud is greyed (so lava never
//     reads as deadly Shroud), then the cloud goes over it: blue-grey where passable, the same cloud turned to a dusky
//     rose where the zone's level is above the player's Flame level (the game's map shader rule; look agreed with the
//     user 2026-12-10: soft like vanilla, never a strong red, never a flat tint).
// Off unless the dev op "live hdworld 1" turns it on; no files, no drawing.
namespace hdworld {
#include "shroud_islands.h"
#include "night_levels.h"
#include "hd_extra.h"
constexpr int kTilePx = 256, kMaxLods = 12, kWorld = 10240;
// hd_pool_policy::TilesKept: ~144 MiB of pixels kept: two or three detail levels of a 4K screen (160 tiles each), so zooming back and forth finds them
// ready (220 held barely one level of the 4 px/m pack: the same spot went blurry on every zoom, the user, 2026-12-12)
// (how many tiles a screen may take: hd_pool_policy::Fits; the GPU pool's images are shared)

struct LodInfo {
    uint32_t n = 0, across = 0;
    std::vector<uint32_t> table; // per tile: offset, size
};
struct Tile {
    uint64_t imageKey = 0;
    uint64_t lastUse = 0;
    std::vector<uint32_t> rgba;
    // A tile painted again (a new base photo): the picture it replaces. That one stays on screen until the new one is on
    // the GPU, then the new one fades in over it (the user, 2026-12-12: "the map reload still feels rough": the tile fell
    // back to a blurry coarser one while its new picture was uploaded, then snapped sharp). UI thread only once set.
    std::shared_ptr<Tile> prev;
    uint64_t fadeStart = 0;
    // When it was first drawn at the detail chosen for the view: it fades in over the coarser stand-in it replaces (the
    // user, 2026-12-12, zooming: the whole map snapped sharp at once a moment after the zoom stopped). UI thread only.
    uint64_t firstShown = 0;
};
constexpr uint64_t kFadeMs = 600;
constexpr uint64_t kSharpenMs = 300; // a tile's fade in over the blurrier stand-in it replaces
int g_lods = 0;
LodInfo g_lod[kMaxLods];
std::wstring g_pakPath;
// The 8 px a metre pictures, a download of their own (hd_extra.h): then level 0 is that file's, the map's own levels follow
std::wstring g_pakPathExtra;
bool g_extra = false;
inline const std::wstring& PakOf(int k) { return g_extra && k == 0 ? g_pakPathExtra : g_pakPath; }
// zones
std::vector<uint8_t> g_runs;                // {u16 count, u8 level} runs, no run crosses a row
std::vector<uint32_t> g_rowAt;              // per row (z ascending): its first run's byte offset
std::vector<float> g_cloudRgb, g_cloudLum;  // the cloud texture: colour, and brightness as deviations
float g_cloudMean[3] = {};                  // its average colour (the cloud seen from far, finer than a pixel)
uint64_t g_dataKey = 0;
bool g_tried = false, g_ready = false;
std::atomic<int> g_on{0}, g_flameForce{-1}, g_subLayer{0x81};
int g_flameSeen = -1;
// "Day and Night Map" (the user, 2026-12-18; off by default): a second pack of the same shape, hdworld_night.pak, shot at
// midnight. With the setting on it is drawn from the game's nightfall until dawn (the Daytime resource's own day start
// and end), the day pack otherwise. A night tile is told apart by kNight in its strength byte, so the change of pictures
// goes the way of a new Flame level: the old picture stays until the new one is ready.
constexpr int kNight = 0x40;
std::atomic<int> g_dayNight{0}, g_nightForce{-1}; // (g_nightForce: dev, 0 day / 1 night whatever the clock says)
LodInfo g_lodNight[kMaxLods];
std::wstring g_pakPathNight;
bool g_nightReady = false;
std::atomic<ULONGLONG> g_clockBorrowedUntil{0}; // base_photo.inl: the clock is not the game's own until this tick
// Noon colours to midnight's, as the two packs differ over open ground (evidence/hd-world-map, block 2,1): for what has
// no midnight picture of its own (base photos, a tile the night pack lacks) and for the Shroud's cloud.
constexpr float kNightR = 0.27f, kNightG = 0.26f, kNightB = 0.48f;
inline uint32_t NightPixel(uint32_t px) {
    return (px & 0xff000000u) | (static_cast<uint32_t>(((px >> 16) & 0xff) * kNightB) << 16) | (static_cast<uint32_t>(((px >> 8) & 0xff) * kNightG) << 8) |
           static_cast<uint32_t>((px & 0xff) * kNightR);
}

std::mutex g_lock;
std::unordered_map<uint64_t, std::shared_ptr<Tile>> g_tiles;
std::vector<uint64_t> g_queue;
std::set<uint64_t> g_queued, g_failed;
int g_workers = 0; // running Worker threads (g_lock)
#ifdef UMM_DEV_BRIDGE
// Dev op "hdstat <tag>": what the pictures cost since it was last asked (microseconds; the draw per frame of an open map)
struct Stat {
    std::atomic<uint64_t> tiles{0}, read{0}, decode{0}, patch{0}, shroud{0}, rest{0}, draws{0}, draw{0}, drawMost{0}, views{0}, sharp{0}, sharpMost{0};
};
Stat g_stat;
inline uint64_t StatNow() {
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t), QueryPerformanceFrequency(&f);
    return static_cast<uint64_t>(t.QuadPart) * 1000000ull / static_cast<uint64_t>(f.QuadPart);
}
inline void Most(std::atomic<uint64_t>& most, uint64_t v) {
    if (v > most.load()) most = v;
}
#define HD_LAP(part) (now_ = StatNow(), g_stat.part += now_ - lap_, lap_ = now_)
#else
#define HD_LAP(part) ((void)0)
#endif
std::condition_variable g_jobs;
void Worker();
// Tiles are decoded and painted side by side (one alone took ~2 s to sharpen a screen): on how many threads, by the cores
// this game may use (its affinity: a player's own limit counts)
int WorkersWanted() {
    DWORD_PTR mine = 0, all = 0;
    const int cores = GetProcessAffinityMask(GetCurrentProcess(), &mine, &all) && mine ? std::popcount(static_cast<uint64_t>(mine)) : static_cast<int>(std::thread::hardware_concurrency());
    return hd_pool_policy::Workers(cores);
}
// More workers for a longer queue, up to that many. Under g_lock.
void StartWorkers() {
    if (g_workers && !g_queue.empty()) g_jobs.notify_one();
    static ULONGLONG s_asked = 0;
    static int s_most = 2;
    if (const ULONGLONG now = GetTickCount64(); !s_asked || now - s_asked > 2000) s_asked = now, s_most = WorkersWanted();
    while (g_workers < s_most && g_workers < static_cast<int>(g_queue.size())) {
        ++g_workers;
        std::thread(Worker).detach();
    }
}

// strength: the Shroud's share in 5% steps, 20 = all of it (Deshrouded's map slider, below)
uint64_t Pack(int k, int tx, int ty, int flame, int strength) {
    return (static_cast<uint64_t>(strength & 0xff) << 56) | (static_cast<uint64_t>(flame & 0xff) << 48) | (static_cast<uint64_t>(k) << 40) | (static_cast<uint64_t>(ty) << 20) | static_cast<uint64_t>(tx);
}

bool ReadAll(const std::wstring& path, std::vector<uint8_t>& d, size_t most) {
    HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    DWORD got = 0;
    const bool ok = GetFileSizeEx(f, &size) && size.QuadPart > 8 && static_cast<size_t>(size.QuadPart) <= most &&
                    (d.resize(static_cast<size_t>(size.QuadPart)), true) && ReadFile(f, d.data(), static_cast<DWORD>(d.size()), &got, nullptr) &&
                    got == d.size();
    CloseHandle(f);
    return ok;
}

// Where an add-on file is. The map mod looks in the add-on's own folder first, <game>\greeneye\hd-map\ (its home since 1.3.0):
// versions up to 1.2.0 unpacked into greeneye\unlock-map-markers\, and pictures left there from back then hid the new ones
// after an update (2026-12-29). Then beside the mod's own data, in the mod's folder in the game's greeneye\ folder, and in
// <game>\greeneye\unlock-map-markers\. Kiln can run the mod from its Library folder, so the pictures a player unzipped into
// the game folder weren't found there: the setting stayed grayed out (SwampyDan, Nexus 515, 2026-12-11).
std::string AddonPath(const char* file) {
    const auto there = [](const std::string& path) { return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES; };
    wchar_t game[MAX_PATH]{};
    greeneye::GameDir(game, MAX_PATH);
    char dir[MAX_PATH * 3] = "";
    WideCharToMultiByte(CP_ACP, 0, game, -1, dir, sizeof(dir), nullptr, nullptr);
    const std::string addon = std::string(dir) + "greeneye\\hd-map\\" + file;
    if (!kHdOnly && there(addon)) return addon; // (the add-on itself has its own files beside it, perhaps in Kiln's Library)
    const std::string beside = greeneye::DataPath(file);
    if (there(beside)) return beside;
    const std::string saved = greeneye::SavePath(file);
    if (there(saved)) return saved;
    const std::string unpacked = std::string(dir) + "greeneye\\unlock-map-markers\\" + file;
    if (there(unpacked)) return unpacked;
    return there(addon) ? addon : beside;
}

#include "hd_kiln.inl"

// hdworld_8px.pak, if it is there and whole: a finer level in front of the map's own. Its bytes, 0 for none.
uint64_t LoadExtra(uint64_t& tiles) {
    g_extra = false;
    g_pakPathExtra = PicturePath("hdworld_8px.pak", L"hdworld_8px.pak");
    HANDLE f = CreateFileW(g_pakPathExtra.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return 0;
    uint32_t head[4]{};
    DWORD got = 0;
    LARGE_INTEGER size{};
    LodInfo fine;
    uint64_t pictures = 0;
    hd_extra::Fit fit = hd_extra::Fit::NotOneLevel;
    if (g_lods < kMaxLods && GetFileSizeEx(f, &size) && ReadFile(f, head, 16, &got, nullptr) && got == 16 && std::memcmp(head, "HDW2", 4) == 0)
        fit = hd_extra::Head(g_lod[0].n, g_lod[0].across, head[1], head[2], head[3]);
    if (fit == hd_extra::Fit::Yes) {
        fine.n = head[2], fine.across = head[3];
        fine.table.resize(static_cast<size_t>(fine.across) * fine.across * 2);
        const DWORD bytes = static_cast<DWORD>(fine.table.size() * 4);
        fit = ReadFile(f, fine.table.data(), bytes, &got, nullptr) && got == bytes ? hd_extra::Table(fine.table, static_cast<uint64_t>(size.QuadPart), pictures) : hd_extra::Fit::CutShort;
    }
    CloseHandle(f);
    if (fit != hd_extra::Fit::Yes) {
        if (g_log) g_log("HD world: 8 pixels a meter pictures %ls left out: %s", g_pakPathExtra.c_str(), hd_extra::Why(fit));
        return 0;
    }
    for (int k = g_lods; k > 0; --k) g_lod[k] = std::move(g_lod[k - 1]);
    g_lod[0] = std::move(fine);
    ++g_lods, tiles += pictures, g_extra = true;
    if (g_log) g_log("HD world: 8 pixels a meter pictures %ls, %llu pictures, %.1f MiB", g_pakPathExtra.c_str(), static_cast<unsigned long long>(pictures), size.QuadPart / 1048576.0);
    return static_cast<uint64_t>(size.QuadPart);
}

bool Load() {
    if (g_tried) return g_ready && g_sourceActive;
    g_kilnDir = HDView().Directory();
    g_sourceActive = true;
    g_tried = true;
    g_pakPath = PicturePath("hdworld.pak",L"hdworld.pak");
    // the pack's head: the tile tables
    HANDLE f = CreateFileW(g_pakPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        if (g_log) g_log("HD world: %ls not found", g_pakPath.c_str());
        return false;
    }
    uint32_t head[2]{};
    DWORD got = 0;
    bool ok = ReadFile(f, head, 8, &got, nullptr) && got == 8 && std::memcmp(head, "HDW2", 4) == 0 && head[1] >= 1 && head[1] <= kMaxLods;
    uint64_t tiles = 0;
    if (ok) {
        g_lods = static_cast<int>(head[1]);
        for (int k = 0; k < g_lods && ok; ++k) {
            uint32_t v[2]{};
            ok = ReadFile(f, v, 8, &got, nullptr) && got == 8 && v[0] >= 1 && v[1] >= 1 && v[1] <= 1024;
            g_lod[k].n = v[0], g_lod[k].across = v[1];
        }
        for (int k = 0; k < g_lods && ok; ++k) {
            LodInfo& l = g_lod[k];
            l.table.resize(static_cast<size_t>(l.across) * l.across * 2);
            const DWORD bytes = static_cast<DWORD>(l.table.size() * 4);
            ok = ReadFile(f, l.table.data(), bytes, &got, nullptr) && got == bytes;
            for (size_t i = 1; i < l.table.size(); i += 2) tiles += l.table[i] != 0;
        }
    }
    LARGE_INTEGER size{};
    GetFileSizeEx(f, &size);
    CloseHandle(f);
    // the zones
    std::vector<uint8_t> z;
    ok = ok && ReadAll(PicturePath("hdzones.bin",L"hdzones.bin"), z, 64u << 20) && z.size() > 16 && std::memcmp(z.data(), "HDZ1", 4) == 0;
    if (ok) {
        uint32_t n = 0, runBytes = 0, texN = 0;
        std::memcpy(&n, z.data() + 4, 4), std::memcpy(&runBytes, z.data() + 8, 4);
        ok = n == kWorld && runBytes % 3 == 0 && 12ull + runBytes + 4 <= z.size();
        if (ok) std::memcpy(&texN, z.data() + 12 + runBytes, 4);
        ok = ok && texN == 256 && 12ull + runBytes + 4 + 256 * 256 * 3 <= z.size();
        if (ok) {
            g_runs.assign(z.begin() + 12, z.begin() + 12 + runBytes);
            g_rowAt.assign(kWorld, 0);
            uint32_t at = 0;
            for (int row = 0; row < kWorld && ok; ++row) {
                g_rowAt[row] = at;
                int x = 0;
                while (x < kWorld && at + 3 <= runBytes) {
                    uint16_t c = 0;
                    std::memcpy(&c, g_runs.data() + at, 2);
                    x += c, at += 3;
                }
                ok = x == kWorld;
            }
            const uint8_t* t = z.data() + 12 + runBytes + 4;
            g_cloudRgb.resize(256 * 256 * 3), g_cloudLum.resize(256 * 256);
            double sum = 0, sq = 0;
            for (int i = 0; i < 256 * 256; ++i) {
                const float l = (t[i * 3] + t[i * 3 + 1] + t[i * 3 + 2]) / 3.0f;
                for (int c = 0; c < 3; ++c) g_cloudRgb[i * 3 + c] = t[i * 3 + c];
                g_cloudLum[i] = l, sum += l, sq += static_cast<double>(l) * l;
            }
            for (int c = 0; c < 3; ++c) {
                double s = 0;
                for (int i = 0; i < 256 * 256; ++i) s += g_cloudRgb[i * 3 + c];
                g_cloudMean[c] = static_cast<float>(s / 65536.0);
            }
            const float mean = static_cast<float>(sum / 65536.0);
            const float dev = static_cast<float>(std::sqrt(std::max(1e-6, sq / 65536.0 - (sum / 65536.0) * (sum / 65536.0))));
            for (float& l : g_cloudLum) l = (l - mean) / dev;
        }
    }
    if (!ok) {
        if (g_log) g_log("HD world: hdworld.pak / hdzones.bin unreadable");
        g_lods = 0;
        return false;
    }
    // (the trailing constant: how the Shroud is painted from the data; a new one, new GPU pictures after a hot reload)
    size.QuadPart += LoadExtra(tiles);
    g_dataKey = (static_cast<uint64_t>(size.QuadPart) * 0x9e3779b97f4a7c15ull) ^ (tiles << 17) ^ g_runs.size() ^ 0x5a0e0005ull;
    g_ready = true;
    if (g_log) g_log("HD world: source %ls",g_pakPath.c_str());
    // the night pack, if it is there: the day pack's detail levels, all of them or without its finest ones; any other is left out
    g_nightReady = false;
    g_pakPathNight = PicturePath("hdworld_night.pak",L"hdworld_night.pak");
    if (HANDLE nf = CreateFileW(g_pakPathNight.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); nf != INVALID_HANDLE_VALUE) {
        uint32_t nh[2]{};
        bool nok = ReadFile(nf, nh, 8, &got, nullptr) && got == 8 && std::memcmp(nh, "HDW2", 4) == 0 && nh[1] >= 1 && nh[1] <= static_cast<uint32_t>(g_lods);
        uint64_t nightTiles = 0;
        const int levels = nok ? static_cast<int>(nh[1]) : 0;
        night_levels::Level day[kMaxLods]{}, dark[kMaxLods]{};
        for (int k = 0; k < g_lods; ++k) day[k] = {g_lod[k].n, g_lod[k].across};
        nok = nok && ReadFile(nf, dark, levels * 8, &got, nullptr) && got == static_cast<DWORD>(levels * 8);
        const int skip = nok ? night_levels::First(day, g_lods, dark, levels) : -1;
        nok = nok && skip >= 0;
        for (int k = 0; k < g_lods && nok; ++k) {
            LodInfo& l = g_lodNight[k];
            l.n = g_lod[k].n, l.across = g_lod[k].across;
            l.table.assign(g_lod[k].table.size(), 0);
            if (k < skip) continue; // (finer than any night picture)
            const DWORD bytes = static_cast<DWORD>(l.table.size() * 4);
            nok = ReadFile(nf, l.table.data(), bytes, &got, nullptr) && got == bytes;
            for (size_t i = 1; i < l.table.size(); i += 2) nightTiles += l.table[i] != 0;
        }
        LARGE_INTEGER nsize{};
        GetFileSizeEx(nf, &nsize);
        CloseHandle(nf);
        g_nightReady = nok && nightTiles > 0;
        if (g_nightReady) g_dataKey ^= static_cast<uint64_t>(nsize.QuadPart) * 0xc2b2ae3d27d4eb4full;
        if (g_log) g_log(g_nightReady ? "HD world: night pictures %ls, %llu pictures, %.1f MiB" : "HD world: night pictures %ls unreadable or of another shape (%llu, %.1f MiB); left out",
                         g_pakPathNight.c_str(), static_cast<unsigned long long>(nightTiles), nsize.QuadPart / 1048576.0);
    }
    if (g_log) g_log("HD world: %d detail levels, %llu pictures, %.1f MiB; zones %.1f MiB", g_lods, static_cast<unsigned long long>(tiles),
                     size.QuadPart / 1048576.0, g_runs.size() / 1048576.0);
    return true;
}

bool ReadU16(const uint8_t* at, uint16_t* out) {
    __try {
        *out = *reinterpret_cast<const uint16_t*>(at);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// The Flame level the game's own map shader is given: in the World Map canvas draw, movzx eax, word ptr [r14 + d] then to
// float into the terrain uniform; r14 = the UI client. d moved once (0x10 in build 6aeb144c of 11-04, 0x1c since 12-01),
// so it is read from that instruction: the signature is unique in all four builds kept in tools/patchcheck (checked
// 2026-12-10). Not found: no Flame level, and every Shroud zone above level 1 shows as deadly (FlameLevel returns 1).
ptrdiff_t g_flameOffset = -1; // -1 not looked for, -2 not found
ptrdiff_t FlameOffset() {
    if (g_flameOffset == -1) {
        const uint8_t* at = FindUnique("41 0F B7 46 ?? F3 44 0F 5C F9 44 89 6D ?? F3 0F 59 C0");
        g_flameOffset = at ? static_cast<ptrdiff_t>(static_cast<int8_t>(at[4])) : -2;
        if (g_log) g_log(at ? "HD world: Flame level at client + 0x%x" : "HD world: Flame level not found in this game version", static_cast<int>(g_flameOffset));
    }
    return g_flameOffset;
}
// Deshrouded (a Greeneye mod that clears the Shroud) on in this game: the HD map draws no Shroud at all, "as a perk, if
// using the HD map mod, let's remove the shroud from the mini map and map, if enabled" (the user, 2026-12-11). Its state
// is a 16-byte shared memory block, Local\GreeneyeDeshrouded-<process id> (Deshrouded's shared_state.h): magic "DSH1",
// then a byte that is 1 while it is on. No block, another magic or 0: off. Looked at once a second. Byte 12 (Deshrouded
// 1.0.2+, its "Shroud on the map" slider, 0..100; older ones leave it 0) is how much Shroud the HD map still shows then:
// 0 none, else the Shroud painted at that share (IsaacOscar's Nexus bug report, 2026-12-12).
// The map's own "Shroud on the Map" (Settings, under HD Map; MinimapV2 MapShroud, 0..100, 100 = all of it, the default)
// applies while Deshrouded is off or not installed. While Deshrouded is on, its slider's value applies, and the map's
// row shows and changes that one: the map writes a request into the block (byte 13 = the value, byte 14 = a counter
// that goes up with each request), Deshrouded 1.0.3+ takes it into its settings and its ini and publishes it in byte 12.
// So both menus move the same value (the user, 2026-12-12: "let's do both places").
constexpr int kNoShroud = 0xfe; // the "Flame level" of tiles painted without Shroud (a tile's key holds the level)
constexpr int kFullShroud = 20; // ShroudStrength(): 5% steps
int g_deshroudedMap = 0;        // byte 12 while on
std::atomic<int> g_ownMapShroud{100}; // the map's own value, while Deshrouded is off
uint8_t* g_deshroudedView = nullptr;  // the block, writable (null: none, or Deshrouded made it read-only)
bool DeshroudedOn() {
    static HANDLE s_map = nullptr;
    static uint8_t* s_view = nullptr;
    static ULONGLONG s_next = 0;
    static bool s_on = false;
    const ULONGLONG now = GetTickCount64();
    if (now < s_next) return s_on;
    s_next = now + 1000;
    if (!s_view) {
        wchar_t name[64];
        swprintf_s(name, L"Local\\GreeneyeDeshrouded-%lu", GetCurrentProcessId());
        s_map = OpenFileMappingW(FILE_MAP_READ | FILE_MAP_WRITE, FALSE, name);
        if (s_map) s_view = static_cast<uint8_t*>(MapViewOfFile(s_map, FILE_MAP_READ | FILE_MAP_WRITE, 0, 0, 16));
        if (s_map && !s_view) CloseHandle(s_map), s_map = nullptr;
    }
    bool on = false;
    if (s_view) {
        uint32_t magic = 0;
        std::memcpy(&magic, s_view, 4);
        on = magic == 0x31485344u && s_view[4] != 0;
        const int share = on ? std::min<int>(s_view[12], 100) : 0;
        if (share != g_deshroudedMap && g_log) g_log("HD world: Deshrouded's map Shroud %d%%", share);
        g_deshroudedMap = share;
        if (magic != 0x31485344u) { // zeroed: Deshrouded left (or reloads); its next block is a new one
            UnmapViewOfFile(s_view), CloseHandle(s_map);
            s_view = nullptr, s_map = nullptr;
        }
    }
    g_deshroudedView = s_view;
    if (on != s_on && g_log) g_log("HD world: Deshrouded is %s: the HD map draws %s", on ? "on" : "off", on ? "the Shroud at its map share" : "the Shroud at the map's own share");
    return s_on = on;
}
// Deshrouded's "Shroud Roots clear their whole area": where it cleared the Shroud for good the map paints none either
// (the user, 2026-12-25). From its block Local\GreeneyeDeshroudedAreas-<process id> (its area_map.h), looked at once a
// second; the workers use the copy.
using ClearedMask = std::shared_ptr<const shroud_cleared::Mask>;
std::mutex g_clearedLock;
ClearedMask g_cleared = std::make_shared<shroud_cleared::Mask>();
ClearedMask ClearedNow() {
    std::lock_guard<std::mutex> lock(g_clearedLock);
    return g_cleared;
}
// The areas changed since the last call: the ones before and the ones now (UI thread)
bool PollCleared(ClearedMask& before, ClearedMask& now) {
    static HANDLE s_map = nullptr;
    static const uint8_t* s_view = nullptr;
    static ULONGLONG s_next = 0;
    static uint32_t s_seen = 0;
    if (const ULONGLONG tick = GetTickCount64(); tick < s_next) return false;
    else s_next = tick + 1000;
    if (!s_view) {
        wchar_t name[64];
        swprintf_s(name, L"Local\\GreeneyeDeshroudedAreas-%lu", GetCurrentProcessId());
        s_map = OpenFileMappingW(FILE_MAP_READ, FALSE, name);
        if (s_map) s_view = static_cast<const uint8_t*>(MapViewOfFile(s_map, FILE_MAP_READ, 0, 0, 16 + shroud_cleared::kBytes));
        if (s_map && !s_view) CloseHandle(s_map), s_map = nullptr;
        if (!s_view) return false;
    }
    const auto* sequence = reinterpret_cast<const volatile LONG*>(s_view + 4);
    uint32_t head[4];
    std::memcpy(head, s_view, 16);
    if (head[0] != shroud_cleared::kMagic || head[1] == s_seen || head[1] & 1 || head[2] != shroud_cleared::kSide || head[3] != shroud_cleared::kMetres) return false;
    auto mask = std::make_shared<shroud_cleared::Mask>();
    MemoryBarrier();
    std::memcpy(mask->bits.data(), s_view + 16, shroud_cleared::kBytes);
    MemoryBarrier();
    if (static_cast<uint32_t>(*sequence) != head[1]) return false; // (written meanwhile: the next look)
    s_seen = head[1];
    size_t squares = 0;
    for (const uint8_t b : mask->bits)
        for (int i = b; i; i &= i - 1) ++squares;
    mask->any = squares != 0;
    before = ClearedNow();
    if (before->bits == mask->bits) return false;
    now = mask;
    {
        std::lock_guard<std::mutex> lock(g_clearedLock);
        g_cleared = now;
    }
    if (g_log) g_log("HD world: Deshrouded cleared %.1f km2 of Shroud", squares * 256.0 / 1e6);
    return true;
}
// The "Shroud on the Map" value in effect, 0..100: Deshrouded's while it is on, else the map's own
int MapShroudShown() { return DeshroudedOn() ? g_deshroudedMap : g_ownMapShroud.load(); }
// The Settings row changed it: Deshrouded's value while it is on (a request it takes within a frame), else the map's
// own (the caller saves the ini). Returns true when the map's own value changed.
bool SetMapShroud(int pct) {
    pct = std::clamp(pct, 0, 100);
    if (DeshroudedOn() && g_deshroudedView) {
        g_deshroudedView[13] = static_cast<uint8_t>(pct);
        uint8_t counter = static_cast<uint8_t>(g_deshroudedView[14] + 1);
        if (!counter) counter = 1; // (0: no request yet)
        g_deshroudedView[14] = counter;
        g_deshroudedMap = pct; // shown at once; Deshrouded publishes it in byte 12
        if (g_log) g_log("HD world: asked Deshrouded for map Shroud %d%%", pct);
        return false;
    }
    g_ownMapShroud = pct;
    return true;
}
// The Shroud's share on the HD map, 0..kFullShroud
// "Shroud Island Borders" (Settings > World Map, under HD Map; IsaacOscar's pull request 9, 2026-12-18): the pale rim
// drawn around ground that stands out of the Shroud. Off: the islands stay clear of the Shroud, without the rim.
std::atomic<int> g_islandBorders{1};
constexpr int kProgress = 0x20; // in a tile's strength byte: painted in the colours of Shroud Root Progress (shroud_progress.h)
constexpr int kNoRim = 0x80; // in a tile's strength byte, so tiles of either look are told apart and redrawn at once
int ShroudStrength() {
    if (g_flameForce.load() >= 0 || shroud_progress::Shown()) return kFullShroud; // (the colours of the roots' progress: always in full)
    return std::clamp((MapShroudShown() + 2) / 5, 0, kFullShroud);
}
int FlameLevel() {
    const int forced = g_flameForce.load();
    if (forced >= 0) return forced;
    if (ShroudStrength() == 0) return kNoShroud;
    uint8_t* client = GetUiClient();
    uint16_t level = 0;
    const ptrdiff_t d = FlameOffset();
    if (!client || d < 0 || !ReadU16(client + d, &level) || level > 64) return 1;
    return level;
}
// The night pictures are due: the setting on, the pack there, and the game's clock between nightfall and dawn
bool NightPackReady() { return g_nightReady; }
bool NightNow() {
    if (!g_nightReady) return false;
    const int forced = g_nightForce.load();
    if (forced >= 0) return forced != 0;
    if (!g_dayNight.load()) return false;
    // (a base photo has this client's clock at noon or midnight for a few seconds: the map keeps the pictures it had)
    static std::atomic<int> s_last{0};
    if (GetTickCount64() < g_clockBorrowedUntil.load()) return s_last.load() != 0;
    uint8_t* client = GetUiClient();
    uint8_t* daytime = client && M.time ? *reinterpret_cast<uint8_t**>(client + M.daytime) : nullptr;
    if (!daytime) return false;
    constexpr int64_t kDay = 86400000000000LL;
    int64_t now = *reinterpret_cast<int64_t*>(daytime + 0x48), dawn = *reinterpret_cast<int64_t*>(daytime + 0x28), dusk = *reinterpret_cast<int64_t*>(daytime + 0x30);
    if (now < 0 || now > kDay * 2) return false;
    now %= kDay;
    if (dawn <= 0 || dawn >= kDay) dawn = 6LL * 3600 * 1000000000LL;
    if (dusk <= dawn || dusk >= kDay) dusk = 22LL * 3600 * 1000000000LL;
    s_last = now >= dusk || now < dawn;
    return s_last.load() != 0;
}

// One row of the zone levels, columns [xa, xb), into out[0 ..)
// The zones grown by kGrowMetres (a 2 m grid, kGrid across): the game's Shroud reaches past the edges of its FogZone map
// data, and the data leaves seams and pockets a few dozen metres wide between and inside zones that are Shroud in the
// game (the player's Shroud timer runs there; the user's recording at X 4390 Z 1369, 2026-12-12). Unpainted, the photo's
// lava showed through as red threads inside the grey Shroud. A metre with no zone takes this grid's level: the lowest
// zone level within kGrowMetres (0: none), so a seam between a passable and a deadly zone stays passable.
constexpr int kGridM = 2, kGrid = kWorld / kGridM, kGrowCells = 8; // 16 m
std::vector<uint8_t> g_grown;
void BuildGrown() {
    // each cell: the lowest zone level among its metres (0 = none), then the lowest non-zero level in a square
    // (2 * kGrowCells + 1) cells wide, as two sliding passes (rows, then columns)
    std::vector<uint8_t> cell(static_cast<size_t>(kGrid) * kGrid, 0);
    std::vector<uint8_t> row(kWorld);
    for (int z = 0; z < kWorld; ++z) {
        const uint8_t* r = g_runs.data() + g_rowAt[z];
        for (int x = 0; x < kWorld;) {
            uint16_t c = 0;
            std::memcpy(&c, r, 2);
            std::memset(row.data() + x, r[2], std::min<int>(c, kWorld - x));
            x += c, r += 3;
            if (!c) break;
        }
        uint8_t* out = cell.data() + static_cast<size_t>(z / kGridM) * kGrid;
        for (int x = 0; x < kWorld; ++x) {
            const uint8_t l = row[x];
            uint8_t& o = out[x / kGridM];
            if (l && (!o || l < o)) o = l;
        }
    }
    auto key = [](uint8_t l) { return l ? l : uint8_t(255); }; // (the lowest non-zero: 0 counts as above every level)
    std::vector<uint8_t> pass(cell.size());
    std::vector<uint8_t> line(kGrid);
    for (int pass2 = 0; pass2 < 2; ++pass2) {
        const std::vector<uint8_t>& from = pass2 ? pass : cell;
        std::vector<uint8_t>& to = pass2 ? g_grown : pass;
        to.assign(cell.size(), 0);
        for (int a = 0; a < kGrid; ++a) {
            for (int b = 0; b < kGrid; ++b)
                line[b] = key(pass2 ? from[static_cast<size_t>(b) * kGrid + a] : from[static_cast<size_t>(a) * kGrid + b]);
            // sliding minimum over [b - kGrowCells, b + kGrowCells] (a deque of rising values)
            int dq[kGrid], head = 0, tail = 0;
            for (int b = 0; b < kGrid + kGrowCells; ++b) {
                if (b < kGrid) {
                    while (tail > head && line[dq[tail - 1]] >= line[b]) --tail;
                    dq[tail++] = b;
                }
                const int c = b - kGrowCells;
                if (c < 0) continue;
                while (dq[head] < c - kGrowCells) ++head;
                const uint8_t v = line[dq[head]] == 255 ? 0 : line[dq[head]];
                (pass2 ? to[static_cast<size_t>(c) * kGrid + a] : to[static_cast<size_t>(a) * kGrid + c]) = v;
            }
        }
    }
    if (g_log) g_log("HD world: Shroud zones grown by %d m (seams and pockets filled)", kGrowCells * kGridM);
}

void ZoneRow(int z, int xa, int xb, uint8_t* out, uint8_t* raised, const shroud_cleared::Mask& cleared = {}) {
    static std::once_flag s_grown;
    std::call_once(s_grown, BuildGrown);
    z = std::clamp(z, 0, kWorld - 1);
    const uint8_t* r = g_runs.data() + g_rowAt[z];
    for (int x = 0; x < xb;) {
        uint16_t c = 0;
        std::memcpy(&c, r, 2);
        const int a = std::max(x, xa), b = std::min(x + c, xb);
        if (b > a) std::memset(out + (a - xa), r[2], static_cast<size_t>(b - a));
        x += c, r += 3;
    }
    if (g_grown.empty()) {
        cleared.Apply(z, xa, xb, out);
        return;
    }
    // Islands only undo synthetic fill. Elevated decks can also reveal terrain
    // over normal Shroud. Keep the zone itself intact for the valley below.
    auto reveal = [&](const auto& runs, int maxLevel) {
        auto it = std::lower_bound(std::begin(runs), std::end(runs), z,
                                   [](const IslandRun& run, int row) { return run.z < row; });
        for (; it != std::end(runs) && it->z == z && it->west < xb; ++it)
            for (int x = std::max<int>(it->west, xa); x < std::min<int>(it->east, xb); ++x)
                raised[x-xa] = out[x-xa] <= maxLevel;
    };
    reveal(kIslands, 0);
    reveal(kBridges, 1);
    const uint8_t* g = g_grown.data() + static_cast<size_t>(z / kGridM) * kGrid;
    for (int x = xa; x < xb; ++x)
        if (!out[x - xa]) out[x - xa] = g[x / kGridM];
    cleared.Apply(z, xa, xb, out);
}

// The Shroud over a decoded tile (rgba: R,G,B,A bytes; rows north to south). The same maths as
// evidence/hd-world-map/shroud_overlay.py overlay_cloud().
void PaintShroud(std::vector<uint32_t>& rgba, int k, int tx, int ty, int flame, int strength, const shroud_cleared::Mask& cleared = {},
                 const shroud_progress::State* progress = nullptr) { // (progress: cleared Shroud too, each root's in its colour)
    const bool rimOn = !(strength & kNoRim), night = (strength & kNight) != 0;
    strength &= ~(kNoRim | kNight | 0x20); // (0x20: kProgress)
    // (at night the cloud and the rim are as dark as the ground they lie on)
    const float lr = night ? kNightR * 1.5f : 1.0f, lg = night ? kNightG * 1.5f : 1.0f, lb = night ? kNightB : 1.0f;
    if (flame == kNoShroud || strength <= 0) return; // "Shroud on the Map" at 0
    const float share = std::min(strength, kFullShroud) / static_cast<float>(kFullShroud);
    const float ppm = static_cast<float>(g_lod[k].n) / kWorld, tileMetres = kTilePx / ppm;
    const float west = tx * tileMetres, north = (ty + 1) * tileMetres;
    // The zones fade in and out over the ground around each pixel: a box of +-R metres (at least 8 m, at least a pixel)
    // averaged from a small mask of the tile and its margin, in cells of cs metres (1 m close up, about half a pixel far
    // out). A point sample made a 1 m step at the zone edge, a hard line at 4 px a metre (the user, 2026-12-12); the box
    // also keeps far detail levels from flickering at the edges while zooming (it replaces the sub x sub average).
    const float mpp = 1.0f / ppm; // metres a pixel
    const int cs = std::max(1, static_cast<int>(mpp * 0.5f));
    const float R = std::max(8.0f, mpp);
    const int mx0 = static_cast<int>(std::floor(west - R)) - cs, mz0 = static_cast<int>(std::ceil(north + R)) + cs; // west edge, north edge
    const int W = static_cast<int>(std::ceil((tileMetres + 2 * R) / cs)) + 3, H = W;
    const int xa = std::clamp(mx0, 0, kWorld - 1), xb = std::clamp(mx0 + W * cs, xa + 1, kWorld);
    std::vector<uint8_t> zrow(static_cast<size_t>(xb - xa));
    std::vector<uint8_t> raised(zrow.size());
    std::vector<uint32_t> sumM(static_cast<size_t>(W + 1) * (H + 1), 0), sumD(sumM.size(), 0); // integral images
    std::vector<uint32_t> sumGreen(progress ? sumM.size() : 0, 0); // (progress: green cells, and sumD the red ones)
    std::vector<uint8_t> raisedShare; // the raised cells' shares, kept only if the tile has any
    for (int r = 0; r < H; ++r) {
        std::fill(raised.begin(), raised.end(), uint8_t(0));
        const int zoneZ = std::clamp(mz0 - r * cs - cs / 2 - 1, 0, kWorld - 1);
        ZoneRow(zoneZ, xa, xb, zrow.data(), raised.data(), progress ? shroud_cleared::Mask{} : cleared);
        uint32_t rm = 0, rd = 0, rg = 0;
        for (int c = 0; c < W; ++c) {
            const int ix = std::clamp(mx0 + c * cs + cs / 2, xa, xb - 1) - xa;
            const uint8_t l = zrow[ix];
            if (raised[ix]) {
                if (raisedShare.empty()) raisedShare.assign(static_cast<size_t>(W) * H, 0);
                // 16 = raised. Close up a cell is a metre and several pixels: its corners are rounded off (1 2 1 both ways).
                if (cs > 1) raisedShare[static_cast<size_t>(r) * W + c] = 16;
                else
                    for (int j = std::max(r - 1, 0); j <= std::min(r + 1, H - 1); ++j)
                        for (int i = std::max(c - 1, 0); i <= std::min(c + 1, W - 1); ++i)
                            raisedShare[static_cast<size_t>(j) * W + i] += static_cast<uint8_t>((j == r ? 2 : 1) * (i == c ? 2 : 1));
            }
            const auto look = progress && l ? progress->At(xa + ix, zoneZ) : shroud_progress::kPlain;
            rm += l ? 1u : 0u, rd += progress ? look == shroud_progress::kStanding : l > flame ? 1u : 0u, rg += look == shroud_progress::kCleared;
            const size_t at = static_cast<size_t>(r + 1) * (W + 1) + c + 1, up = static_cast<size_t>(r) * (W + 1) + c + 1;
            sumM[at] = sumM[up] + rm, sumD[at] = sumD[up] + rd;
            if (progress) sumGreen[at] = sumGreen[up] + rg;
        }
    }
    // The integral image covers the entire tile plus the smoothing margin.
    if (!sumM.back()) return;
    std::vector<uint32_t> sumHigh;
    if (!raisedShare.empty()) {
        sumHigh.assign(sumM.size(), 0);
        for (int r = 0; r < H; ++r) {
            uint32_t rh = 0;
            for (int c = 0; c < W; ++c) {
                rh += raisedShare[static_cast<size_t>(r) * W + c];
                sumHigh[static_cast<size_t>(r + 1) * (W + 1) + c + 1] = sumHigh[static_cast<size_t>(r) * (W + 1) + c + 1] + rh;
            }
        }
    }
    // (the colours: shroud_cloud.h)
    const shroud_cloud::Look look{west, north, ppm, share, rimOn, night, {lr, lg, lb}, shroud_progress::kClearedRgb, shroud_progress::kStandingRgb};
    const shroud_cloud::Sums sums{W, H, cs, mx0, mz0, sumM.data(), sumD.data(), progress ? sumGreen.data() : nullptr, sumHigh.empty() ? nullptr : sumHigh.data()};
    shroud_cloud::Paint(rgba.data(), look, sums, {g_cloudRgb.data(), g_cloudLum.data(), g_cloudMean});
}

// A picture from memory (JPEG or PNG) to 256 x 256 R,G,B,A
bool Decode(IWICImagingFactory* factory, const std::vector<uint8_t>& blob, std::vector<uint32_t>& rgba) {
    IWICStream* stream = nullptr;
    IWICBitmapDecoder* decoder = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* conv = nullptr;
    bool ok = false;
    if (SUCCEEDED(factory->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromMemory(const_cast<BYTE*>(blob.data()), static_cast<DWORD>(blob.size()))) &&
        SUCCEEDED(factory->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnDemand, &decoder)) &&
        SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(factory->CreateFormatConverter(&conv)) &&
        SUCCEEDED(conv->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
        UINT w = 0, h = 0;
        conv->GetSize(&w, &h);
        if (w == kTilePx && h == kTilePx) {
            rgba.resize(static_cast<size_t>(kTilePx) * kTilePx);
            ok = SUCCEEDED(conv->CopyPixels(nullptr, kTilePx * 4, kTilePx * kTilePx * 4, reinterpret_cast<BYTE*>(rgba.data())));
        }
    }
    if (conv) conv->Release();
    if (frame) frame->Release();
    if (decoder) decoder->Release();
    if (stream) stream->Release();
    return ok;
}

#include "hd_patch.inl"

// How many levels up the nearest picture for a tile is in a pack (0: its own), or -1.
int NearestAbove(const LodInfo* lods, int k, int tx, int ty) {
    return night_levels::Above(k, tx, ty, g_lods, 3, [lods](int lod, int x, int y) {
        const LodInfo& l = lods[lod];
        const uint32_t bytes = l.table[(static_cast<size_t>(y) * l.across + x) * 2 + 1];
        return bytes < (8u << 20) ? bytes : 0u;
    });
}

void Worker() {
    greeneye::Lease lease; // a hot reload waits for the tile in hand
    const HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IWICImagingFactory* factory = nullptr;
    HANDLE f = INVALID_HANDLE_VALUE;
    if (lease && SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
        f = CreateFileW(g_pakPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_RANDOM_ACCESS, nullptr);
    HANDLE fNight = INVALID_HANDLE_VALUE, fExtra = INVALID_HANDLE_VALUE; // opened with the first night and 8 px a metre tile
    std::vector<uint8_t> blob;
    for (;;) {
        uint64_t job = 0;
        {
            std::unique_lock<std::mutex> lock(g_lock);
            // Reuse the decoder, pack handle and COM apartment across short
            // gaps in a pan. A quiet map releases the lease after one wait.
            if (lease && factory && f != INVALID_HANDLE_VALUE && g_queue.empty())
                g_jobs.wait_for(lock, std::chrono::milliseconds(450), [] { return !g_queue.empty(); });
            if (!lease || !factory || f == INVALID_HANDLE_VALUE || g_queue.empty()) {
                if (!factory || f == INVALID_HANDLE_VALUE) g_queue.clear(), g_queued.clear();
                --g_workers;
                break;
            }
            job = g_queue.back(); // the newest asked first
            g_queue.pop_back();
        }
        const int strength = static_cast<int>((job >> 56) & 0xff), flame = static_cast<int>((job >> 48) & 0xff), k = static_cast<int>((job >> 40) & 0xff), ty = static_cast<int>((job >> 20) & 0xfffff),
                  tx = static_cast<int>(job & 0xfffff);
        const bool night = (strength & kNight) != 0;
        const size_t slot = (static_cast<size_t>(ty) * g_lod[k].across + tx) * 2;
        // A night tile comes from the night pack; where that has none (or cannot be read), the day picture darkened
        bool fromNight = night && g_nightReady && g_lodNight[k].table[slot + 1] != 0;
        if (fromNight && fNight == INVALID_HANDLE_VALUE)
            fNight = CreateFileW(g_pakPathNight.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_RANDOM_ACCESS, nullptr);
        if (fNight == INVALID_HANDLE_VALUE) fromNight = false;
        auto t = std::make_shared<Tile>();
        bool ok = false;
#ifdef UMM_DEV_BRIDGE
        uint64_t lap_ = StatNow(), now_ = 0;
        ++g_stat.tiles;
#endif
        // A tile without a picture of its own is its part of the nearest one above it, enlarged. The night pack has none at the
        // finest level (they would put the download past what Kiln's Add Mod takes, 512 MiB a zip) nor at a day pack's 8 px
        // a metre; the 8 px day pictures have none over the flat sea at the world's rim, where they would only weigh.
        // (lost: its own picture could not be read)
        const auto enlarged = [&](const LodInfo* lods, HANDLE& file, const std::wstring& path, bool lost = false) {
            const int up = lost ? NearestAbove(lods, k + 1, tx >> 1, ty >> 1) + 1 : NearestAbove(lods, k, tx, ty);
            if (up <= 0) return false;
            if (file == INVALID_HANDLE_VALUE) file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_RANDOM_ACCESS, nullptr);
            if (file == INVALID_HANDLE_VALUE) return false;
            const LodInfo& l = lods[k + up];
            const size_t upSlot = (static_cast<size_t>(ty >> up) * l.across + (tx >> up)) * 2;
            const uint32_t size = l.table[upSlot + 1];
            blob.resize(size);
            OVERLAPPED at{};
            at.Offset = l.table[upSlot];
            DWORD got = 0;
            std::vector<uint32_t> big;
            if (!ReadFile(file, blob.data(), size, &got, &at) || got != size || !Decode(factory, blob, big)) return false;
            night_levels::Enlarge(big, kTilePx, tx, ty, up, t->rgba);
            return true;
        };
        if (night && g_nightReady && !fromNight) ok = enlarged(g_lodNight, fNight, g_pakPathNight);
        for (int attempt = fromNight ? 0 : 1; attempt < 2 && !ok; ++attempt) {
            const LodInfo& l = attempt == 0 ? g_lodNight[k] : g_lod[k];
            const uint32_t offset = l.table[slot], size = l.table[slot + 1];
            ok = size > 0 && size < (8u << 20);
            if (ok) {
                blob.resize(size);
                OVERLAPPED at{};
                at.Offset = offset;
                DWORD got = 0;
                const bool extra = attempt == 1 && g_extra && k == 0;
                if (extra && fExtra == INVALID_HANDLE_VALUE)
                    fExtra = CreateFileW(g_pakPathExtra.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_RANDOM_ACCESS, nullptr);
                ok = ReadFile(attempt == 0 ? fNight : extra ? fExtra : f, blob.data(), size, &got, &at) && got == size;
                HD_LAP(read);
                ok = ok && Decode(factory, blob, t->rgba);
                if (!ok && extra) ok = enlarged(g_lod, f, g_pakPath, true); // (that file is gone: the map's own picture)
            }
            else if (attempt == 1) ok = enlarged(g_lod, f, g_pakPath);
            if (ok && night && attempt == 1)
                for (uint32_t& px : t->rgba) px = NightPixel(px);
        }
        HD_LAP(decode);
        const ClearedMask cleared = ClearedNow();
        const std::shared_ptr<const hdpatch::Set> photos = hdpatch::Current();
        const auto progress = strength & kProgress ? shroud_progress::Now() : nullptr;
        if (ok) {
            hdpatch::Paint(t->rgba, photos.get(), k, tx, ty, night); // (newer photos of the player's bases; taken at noon, darkened at night)
            HD_LAP(patch);
            PaintShroud(t->rgba, k, tx, ty, flame, strength, *cleared, progress.get());
            HD_LAP(shroud);
            // (the UI blends images as premultiplied colour: the partly covered tiles at the photos' edge)
            uint64_t h = 0xcbf29ce484222325ull ^ job ^ g_dataKey;
            for (uint32_t& px : t->rgba) {
                const uint32_t a = px >> 24;
                if (a == 0) px = 0;
                else if (a != 255)
                    px = (a << 24) | ((((px >> 16) & 0xff) * a / 255) << 16) | ((((px >> 8) & 0xff) * a / 255) << 8) | ((px & 0xff) * a / 255);
                h = (h ^ px) * 0x100000001b3ull;
            }
            t->imageKey = h | 1;
            HD_LAP(rest);
        }
        std::lock_guard<std::mutex> lock(g_lock);
        if (cleared != ClearedNow() || photos != hdpatch::Current() || (progress && progress != shroud_progress::Now())) { // (other areas are cleared, or a base has a newer photo by now: once more)
            g_queue.push_back(job);
            continue;
        }
        g_queued.erase(job);
        if (!ok) {
            g_failed.insert(job);
            continue;
        }
        t->lastUse = GetTickCount64();
        if (g_tiles.size() >= hd_pool_policy::TilesKept(hdpool::Slots()) && !g_tiles.count(job)) {
            auto oldest = g_tiles.begin();
            for (auto it = g_tiles.begin(); it != g_tiles.end(); ++it)
                if (it->second->lastUse < oldest->second->lastUse) oldest = it;
            g_tiles.erase(oldest); // (the coarse base tiles are drawn from every frame, so they are never the oldest)
        }
        if (auto old = g_tiles.find(job); old != g_tiles.end() && old->second->imageKey != t->imageKey) t->prev = old->second;
        g_tiles[job] = std::move(t);
    }
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    if (fNight != INVALID_HANDLE_VALUE) CloseHandle(fNight);
    if (fExtra != INVALID_HANDLE_VALUE) CloseHandle(fExtra);
    if (factory) factory->Release();
    if (SUCCEEDED(init)) CoUninitialize();
}

bool Has(int k, int tx, int ty) { // (its own picture, or its part of a coarser one)
    const LodInfo& l = g_lod[k];
    return tx >= 0 && ty >= 0 && tx < static_cast<int>(l.across) && ty < static_cast<int>(l.across) && NearestAbove(g_lod, k, tx, ty) >= 0;
}

// The tile when it is ready; else it is asked for (ask = false: only looked up)
std::shared_ptr<Tile> TileFor(int k, int tx, int ty, int flame, int strength, bool ask) {
    const uint64_t key = Pack(k, tx, ty, flame, strength);
    std::lock_guard<std::mutex> lock(g_lock);
    auto it = g_tiles.find(key);
    if (it != g_tiles.end()) {
        it->second->lastUse = GetTickCount64();
        return it->second;
    }
    if (!ask || g_failed.count(key)) return nullptr;
    if (g_queued.insert(key).second) {
        g_queue.push_back(key);
        StartWorkers();
    }
    return nullptr;
}

// The last Flame level and Shroud strength whose pictures were all ready on screen: while the pictures of a new one are
// painted (Shroud on the Map moved, a Flame level reached), a tile not ready yet shows its old picture instead of the
// game's map (IsaacOscar's slider, the user's recording 2026-12-12: the map flashed to parchment at every step).
int g_steadyFlame = -1, g_steadyStrength = -1;

// Screen pixels a UI unit: the game's UI is laid out in units of its own (about 1,080 tall), scaled to the window, so a
// 4K screen shows twice the pixels a zoom level says. The detail is picked for real pixels (IsaacOscar's 4K report,
// 2026-12-12: at every zoom level a 4K screen got half the detail the pictures have, stretched). Read from the game's
// window at most twice a second (a window search at most every 5 s, never per frame: Find's FPS lesson).
std::atomic<float> g_screenPerUi{1.0f}, g_scaleForce{0.0f}; // (g_scaleForce: dev op "hdscale 2", the detail of a 4K screen on a smaller one)
void NoteUiRoot(float rootW) {
    static ULONGLONG s_next = 0;
    const ULONGLONG now = GetTickCount64();
    if (now < s_next || !(rootW > 100.0f)) return;
    s_next = now + 500;
    // the game's window: in front, else the one found before, else (at most every 5 s) this process's largest visible
    // top-level window
    static HWND s_game = nullptr;
    static ULONGLONG s_nextSearch = 0;
    HWND front = GetForegroundWindow();
    DWORD pid = 0;
    if (front && GetWindowThreadProcessId(front, &pid) && pid == GetCurrentProcessId() && !GetWindow(front, GW_OWNER)) s_game = front;
    if ((!s_game || !IsWindow(s_game)) && now >= s_nextSearch) {
        s_nextSearch = now + 5000;
        std::pair<HWND, long> best{nullptr, 10000};
        EnumWindows([](HWND h, LPARAM out) -> BOOL {
            DWORD p = 0;
            RECT r{};
            if (GetWindowThreadProcessId(h, &p) && p == GetCurrentProcessId() && IsWindowVisible(h) && !GetWindow(h, GW_OWNER) && GetClientRect(h, &r)) {
                auto* b = reinterpret_cast<std::pair<HWND, long>*>(out);
                if (r.right * r.bottom > b->second) *b = {h, r.right * r.bottom};
            }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&best));
        s_game = best.first;
    }
    RECT rc{};
    if (!s_game || !GetClientRect(s_game, &rc) || rc.right < 320) return;
    const float forced = g_scaleForce.load(), scale = forced > 0.0f ? forced : std::clamp(static_cast<float>(rc.right) / rootW, 0.5f, 4.0f);
    if (std::fabs(scale - g_screenPerUi.load()) > 0.01f) {
        g_screenPerUi = scale;
        if (g_log) g_log("HD world: %.2f screen pixels a UI unit (window %ld px wide)", scale, rc.right);
    }
    // (known before anything is asked of the GPU pool: how many images it is made with)
    if (g_on.load() && Load() && g_lods > 1)
        hdpool::g_wantSlots = hd_pool_policy::SlotsFor(static_cast<float>(g_lod[0].n) / kWorld, static_cast<float>(g_lod[1].n) / kWorld, scale);
}

// A tile's picture on the GPU, with the one it replaces: the old one alone until the new one is uploaded, then the old
// one underneath (under) and the new one over it at "fade" (0..1)
uint32_t RequestTile(void* widget, const std::shared_ptr<Tile>& tile) {
    if (tile->rgba.size() != size_t(kTilePx)*kTilePx) return 0;
    return hdpool::Request(widget, tile->rgba.data(), tile->imageKey, 9, &tile);
}
uint32_t TileImage(void* widget, const std::shared_ptr<Tile>& tile, uint32_t& under, float& fade) {
    Tile& t = *tile;
    under = 0, fade = 1.0f;
    uint32_t id = RequestTile(widget, tile);
    if (!t.prev) return id;
    const uint32_t old = RequestTile(widget, t.prev);
    if (!id) return old; // (not uploaded yet)
    const uint64_t now = GetTickCount64();
    if (!t.fadeStart) t.fadeStart = now;
    if (!old || now - t.fadeStart >= kFadeMs) {
        t.prev.reset();
        return id;
    }
    const float x = static_cast<float>(now - t.fadeStart) / kFadeMs;
    under = old, fade = x * x * (3.0f - 2.0f * x);
    return id;
}

// The photos over a map view: the screen rect to fill, where the world's north-west corner is on screen, px a metre
void DrawView(void* widgetRaw, float left, float top, float right, float bottom, float originX, float originY, float zoom, float mapWorldH) {
    if (!g_on.load() || !widgetRaw || !hdpool::Available() || !g_drawImageSubUv || !(zoom > 0.0f) || !Load()) return;
    // The base patches changed: the tiles under the old and the new ones are painted again in the background. They stay
    // on screen as they are until their new picture is ready ("like a block of the map was taken out and then a new one
    // loaded in instead of just smoothing loading", the user, 2026-12-12: all tiles used to be dropped here).
    if (const auto before = hdpatch::Current(); hdpatch::Poll()) {
        const auto after = hdpatch::Current();
        std::lock_guard<std::mutex> lock(g_lock);
        g_failed.clear();
        for (const auto& [key, tile] : g_tiles) {
            const int k = static_cast<int>((key >> 40) & 0xff), ty = static_cast<int>((key >> 20) & 0xfffff), tx = static_cast<int>(key & 0xfffff);
            const float metres = kTilePx * static_cast<float>(kWorld) / g_lod[k].n, west = tx * metres, south = ty * metres;
            bool under = false;
            for (const auto& set : {before, after}) {
                if (!set) continue;
                for (const hdpatch::Patch& p : *set)
                    if (p.west < west + metres && p.west + p.w / p.ppm > west && p.north > south && p.north - p.h / p.ppm < south + metres) under = true;
            }
            if (under && g_queued.insert(key).second) g_queue.push_back(key);
        }
        StartWorkers();
    }
    // Deshrouded cleared a Shroud Root's area (or gave one back): the tiles over it are painted again the same way
    if (ClearedMask before, after; PollCleared(before, after)) {
        std::lock_guard<std::mutex> lock(g_lock);
        for (const auto& [key, tile] : g_tiles) {
            const int k = static_cast<int>((key >> 40) & 0xff), ty = static_cast<int>((key >> 20) & 0xfffff), tx = static_cast<int>(key & 0xfffff);
            const float metres = kTilePx * static_cast<float>(kWorld) / g_lod[k].n, west = tx * metres, south = ty * metres;
            // (the Shroud's soft edge reaches 8 m, or a pixel, into the tile next door)
            const float soft = std::max(8.0f, metres / kTilePx) + 16.0f;
            if (shroud_cleared::Differ(*before, *after, west - soft, south - soft, west + metres + soft, south + metres + soft) && g_queued.insert(key).second) g_queue.push_back(key);
        }
        StartWorkers();
    }
    // Another root destroyed (or given back) while the map shows the roots' progress: the same
    static shroud_progress::Shared s_progress;
    if (const auto progress = shroud_progress::Now(); progress != s_progress) {
        s_progress = progress;
        std::lock_guard<std::mutex> lock(g_lock);
        for (const auto& [key, tile] : g_tiles)
            if (key >> 56 & kProgress && g_queued.insert(key).second) g_queue.push_back(key);
        StartWorkers();
    }
    // the world's part on screen (z rises north, the screen's y falls)
    const float wx0 = (left - originX) / zoom, wx1 = (right - originX) / zoom;
    const float wz1 = mapWorldH - (top - originY) / zoom, wz0 = mapWorldH - (bottom - originY) / zoom;
    // the coarsest detail that still has about a pixel for a screen pixel, coarser while too many tiles would show
    int k = 0;
    const float screenZoom = zoom * g_screenPerUi.load(); // screen pixels a metre
    while (k + 1 < g_lods && static_cast<float>(g_lod[k + 1].n) / kWorld >= screenZoom * 0.75f) ++k;
    auto range = [&](int lod, int& tx0, int& tx1, int& ty0, int& ty1) {
        const float metres = kTilePx * static_cast<float>(kWorld) / g_lod[lod].n;
        const int across = static_cast<int>(g_lod[lod].across);
        tx0 = std::clamp(static_cast<int>(std::floor(wx0 / metres)), 0, across - 1), tx1 = std::clamp(static_cast<int>(std::floor(wx1 / metres)), 0, across - 1);
        ty0 = std::clamp(static_cast<int>(std::floor(wz0 / metres)), 0, across - 1), ty1 = std::clamp(static_cast<int>(std::floor(wz1 / metres)), 0, across - 1);
        return metres;
    };
    int tx0, tx1, ty0, ty1;
    float tm = range(k, tx0, tx1, ty0, ty1);
    while (k + 1 < g_lods) {
        const int across = static_cast<int>(g_lod[k].across);
        const int cols = hd_pool_policy::Coverage(right-left, tm*zoom, across);
        const int rows = hd_pool_policy::Coverage(bottom-top, tm*zoom, across);
        if (hd_pool_policy::Fits(cols, rows, 1+(right-left)/(tm*zoom), 1+(bottom-top)/(tm*zoom), hdpool::Slots())) break;
        tm = range(++k, tx0, tx1, ty0, ty1);
    }
    const int flame = FlameLevel(), strength = ShroudStrength() | (g_islandBorders.load() ? 0 : kNoRim) | (NightNow() ? kNight : 0) | (shroud_progress::Shown() ? kProgress : 0);
    if (flame != g_flameSeen && g_log) g_log("HD world: Flame level %d, detail %d, zoom %.3f px/m (%.3f on screen)", flame, k, zoom, screenZoom);
    g_flameSeen = flame;
    const uint64_t colour = MakePackedColor(0xffffffffu, 1.0f, 1.0f);
    const bool haveSteady = g_steadyFlame >= 0 && (g_steadyFlame != flame || g_steadyStrength != strength);
#ifdef UMM_DEV_BRIDGE
    bool sharpAll = true;
    const uint64_t drawFrom = StatNow();
#endif
    bool allNew = true; // every tile on screen drawn from this Flame level and strength
    // The base: the two coarsest levels (5 pictures of the whole world) are kept decoded and on the GPU all the time, so a
    // tile that is not ready yet (being decoded, or its upload still in flight) always has a picture under it and the
    // game's own map never shows through while zooming or panning.
    for (int base = std::max(k, g_lods - 2); base < g_lods; ++base)
        for (int by = 0; by < static_cast<int>(g_lod[base].across); ++by)
            for (int bx = 0; bx < static_cast<int>(g_lod[base].across); ++bx)
                if (Has(base, bx, by))
                    if (std::shared_ptr<Tile> t = TileFor(base, bx, by, flame, strength, true)) {
                        uint32_t under = 0;
                        float fade = 1.0f;
                        TileImage(widgetRaw, t, under, fade);
                    }
    for (int ty = ty0; ty <= ty1; ++ty)
        for (int tx = tx0; tx <= tx1; ++tx) {
            if (!Has(k, tx, ty)) continue;
            const float sx0 = originX + tx * tm * zoom, sx1 = sx0 + tm * zoom;
            const float sy0 = originY + (mapWorldH - (ty + 1) * tm) * zoom, sy1 = sy0 + tm * zoom;
            const float cx0 = std::max(sx0, left), cx1 = std::min(sx1, right), cy0 = std::max(sy0, top), cy1 = std::min(sy1, bottom);
            if (cx1 <= cx0 || cy1 <= cy0) continue;
            // this tile, or until it is ready (decoded and on the GPU) the nearest coarser one that is (its part over this tile)
            uint32_t id = 0, under = 0;
            float fade = 1.0f;
            float u0 = 0, v0 = 0, u1 = 1, v1 = 1; // this tile's rect in the picture drawn
            uint32_t sharp = 0;      // this tile's own picture, new on screen: drawn over the stand-in found below at sharpFade
            float sharpFade = 1.0f;
            for (int up = 0; !id && k + up < g_lods; ++up) {
                const int ax = tx >> up, ay = ty >> up;
                if (!Has(k + up, ax, ay)) break;
                std::shared_ptr<Tile> t = TileFor(k + up, ax, ay, flame, strength, up == 0 || up == 2 || k + up >= g_lods - 2);
                if (t) id = TileImage(widgetRaw, t, under, fade);
#ifdef UMM_DEV_BRIDGE
                if (up == 0 && !id) sharpAll = false;
#endif
                if (up == 0 && id && !under) {
                    const uint64_t now = GetTickCount64();
                    if (!t->firstShown) t->firstShown = now;
                    if (now - t->firstShown < kSharpenMs) { // just arrived: find the stand-in to fade it in over
                        const float x = static_cast<float>(now - t->firstShown) / kSharpenMs;
                        sharp = id, sharpFade = x * x * (3.0f - 2.0f * x), id = 0;
                        continue;
                    }
                }
                if (!id && haveSteady) { // the old picture at this detail, while the new one is painted (looked up only)
                    allNew = false;
                    t = TileFor(k + up, ax, ay, g_steadyFlame, g_steadyStrength, false);
                    if (t) id = RequestTile(widgetRaw, t);
                }
                if (!id) {
                    allNew = false;
                    continue;
                }
                const float span = static_cast<float>(1 << up);
                u0 = (tx - (ax << up)) / span, u1 = u0 + 1.0f / span;
                // (rows run north to south, tiles count from the south)
                v1 = 1.0f - (ty - (ay << up)) / span, v0 = v1 - 1.0f / span;
            }
            float rect[4] = {cx0, cy0, cx1 - cx0, cy1 - cy0};
            if (sharp) {
                const float gu0 = (cx0 - sx0) / (sx1 - sx0), gu1 = (cx1 - sx0) / (sx1 - sx0);
                const float gv0 = (cy0 - sy0) / (sy1 - sy0), gv1 = (cy1 - sy0) / (sy1 - sy0);
                if (id) { // the stand-in, then this tile over it
                    const float fu0 = u0 + (u1 - u0) * gu0, fu1 = u0 + (u1 - u0) * gu1, fv0 = v0 + (v1 - v0) * gv0, fv1 = v0 + (v1 - v0) * gv1;
                    g_drawImageSubUv(widgetRaw, rect, id, PackXY(fu0, fv0), PackXY(fu1, fv1), colour);
                    g_drawImageSubUv(widgetRaw, rect, sharp, PackXY(gu0, gv0), PackXY(gu1, gv1), MakePackedColor(0xffffffffu, sharpFade, 1.0f));
                } else // (no stand-in on the GPU: this tile as it is)
                    g_drawImageSubUv(widgetRaw, rect, sharp, PackXY(gu0, gv0), PackXY(gu1, gv1), colour);
                continue;
            }
            if (!id) continue;
            const float fu0 = u0 + (u1 - u0) * (cx0 - sx0) / (sx1 - sx0), fu1 = u0 + (u1 - u0) * (cx1 - sx0) / (sx1 - sx0);
            const float fv0 = v0 + (v1 - v0) * (cy0 - sy0) / (sy1 - sy0), fv1 = v0 + (v1 - v0) * (cy1 - sy0) / (sy1 - sy0);
            if (under) {
                g_drawImageSubUv(widgetRaw, rect, under, PackXY(fu0, fv0), PackXY(fu1, fv1), colour);
                g_drawImageSubUv(widgetRaw, rect, id, PackXY(fu0, fv0), PackXY(fu1, fv1), MakePackedColor(0xffffffffu, fade, 1.0f));
            } else
                g_drawImageSubUv(widgetRaw, rect, id, PackXY(fu0, fv0), PackXY(fu1, fv1), colour);
        }
    if (allNew) g_steadyFlame = flame, g_steadyStrength = strength;
#ifdef UMM_DEV_BRIDGE
    static uint64_t s_blurry = 0; // since when a picture is missing on screen
    const uint64_t drawn = StatNow();
    ++g_stat.draws, g_stat.draw += drawn - drawFrom, Most(g_stat.drawMost, drawn - drawFrom);
    if (!sharpAll && !s_blurry) s_blurry = drawFrom;
    if (sharpAll && s_blurry) ++g_stat.views, g_stat.sharp += drawn - s_blurry, Most(g_stat.sharpMost, drawn - s_blurry), s_blurry = 0;
#endif
}
#ifdef UMM_DEV_BRIDGE
void LogStat(const char* tag) {
    size_t kept = 0, patches = 0, bytes = 0;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        kept = g_tiles.size();
    }
    if (const auto set = hdpatch::Current())
        for (const auto& p : *set) ++patches, bytes += p.px->size() * 4;
    const double tiles = std::max<double>(1.0, static_cast<double>(g_stat.tiles.load())), draws = std::max<double>(1.0, static_cast<double>(g_stat.draws.load())), views = std::max<double>(1.0, static_cast<double>(g_stat.views.load()));
    if (g_log)
        g_log("Dev: hdstat %s: %.0f tiles, ms each: read %.3f decode %.3f patch %.3f shroud %.3f rest %.3f; %.0f views sharp after %.0f ms, worst %.0f; draw %.3f ms a frame, worst %.2f; %zu tiles kept, pool %zu, %zu photos %.1f MB", tag, tiles, g_stat.read / tiles / 1000,
              g_stat.decode / tiles / 1000, g_stat.patch / tiles / 1000, g_stat.shroud / tiles / 1000, g_stat.rest / tiles / 1000, views, g_stat.sharp / views / 1000, g_stat.sharpMost / 1000.0, g_stat.draw / draws / 1000, g_stat.drawMost / 1000.0, kept, hdpool::Slots(), patches, bytes / 1048576.0);
    const double frames = std::max<double>(1.0, static_cast<double>(hdpool::g_upFrames.load()));
    if (g_log)
        g_log("Dev: hdstat %s: %.1f uploads a frame in %.0f frames, %.2f ms each, worst %.2f; upload buffer up to %.1f of %.1f MB full; %d threads", tag, hdpool::g_upCount / frames, frames,
              hdpool::g_upUs / frames / 1000, hdpool::g_upMost / 1000.0, hdpool::g_upUsed / 1048576.0, hdpool::g_upSize / 1048576.0, WorkersWanted());
    hdpool::g_upUs = hdpool::g_upMost = hdpool::g_upFrames = hdpool::g_upCount = hdpool::g_upUsed = 0;
    for (auto* v : {&g_stat.tiles, &g_stat.read, &g_stat.decode, &g_stat.patch, &g_stat.shroud, &g_stat.rest, &g_stat.draws, &g_stat.draw, &g_stat.drawMost, &g_stat.views, &g_stat.sharp, &g_stat.sharpMost}) *v = 0;
}
#endif

// The map view's zoom and canvas origin, as one set
struct ViewNow {
    float zoom, originX, originY;
};
ViewNow ReadView(uint8_t* mapView) {
    auto f = [&](size_t at) { return *reinterpret_cast<float*>(mapView + at); };
    return {f(0x10), f(0x1c8) + f(0x188) - f(0x1d0), f(0x1cc) + f(0x18c) - f(0x1d4)};
}
// The view as the game's pins were drawn with it this frame (DrawPin runs inside the game's map widget, right after its
// own canvas). Read again later in the frame, at the HD draw, the zoom had moved on while zooming: the pins swam over
// the photo by a few pixels and settled when the zoom stopped (the user, 2026-12-12: "I think it is caused by the pins").
ViewNow g_pinView{};
uint8_t* g_pinViewOf = nullptr;
bool g_pinViewFresh = false;
// Only the pass that draws (mode 4) counts: the snapshot used to be the first pin after the HD draw cleared it, which
// was the next frame's first, early UI pass; while dragging, its pan was a step behind the pins as drawn and the photo
// slid under them (the user, 2026-12-13).
void NotePinView(uint8_t* mapState) {
    if (g_pinViewFresh) return; // the first pin of the drawing pass
    uint8_t* mapView = *reinterpret_cast<uint8_t**>(mapState + 8);
    if (!mapView || !UiDrawPassNow()) return;
    g_pinView = ReadView(mapView), g_pinViewOf = mapView, g_pinViewFresh = true;
}

// On the World Map
// Copies size bytes from p, or false when they can't be read: asked once a frame before the HD draw uses the game's map
// view. A fault there, in ordinary play in one world, switched the map layer off (IsaacOscar, 2026-12-19:
// "exception 0xc0000005 at unlock-map-markers.dll+0xc983b" on 1.4.4, the read of the view's pan); what left the pointer
// bad is not known, so the frame is skipped instead. Never VirtualQuery in a frame: it walks every page of the block the
// address is in, 7 ms for each GB, and 1.3.0 / 1.4.5 asked it twice a frame (aerospace, 2026-12-22: the open map slow).
bool CopyReadable(void* out, const void* p, size_t size) {
    if (!p) return false;
    __try {
        std::memcpy(out, p, size);
        return true;
    } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION || GetExceptionCode() == EXCEPTION_GUARD_PAGE ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        return false;
    }
}
void DrawOnMap(void* widgetRaw, const float* rootRect, uint8_t* mapState) {
    if (!g_on.load() || !widgetRaw || !mapState) return;
    static int skipped = 0;
    uint8_t state[16], view[0x1d8]; // copies: the game's own may go between the check and the read
    if (!CopyReadable(state, mapState, sizeof(state))) {
        if (++skipped <= 3 && g_log) g_log("HD world: the map state at %p can't be read; frame skipped", mapState);
        return;
    }
    uint8_t* mapView = *reinterpret_cast<uint8_t**>(state + 8);
    if (!mapView) return;
    if (!CopyReadable(view, mapView, sizeof(view))) {
        if (++skipped <= 3 && g_log) g_log("HD world: the map view at %p (state %p) can't be read; frame skipped", mapView, mapState);
        return;
    }
    ViewNow v = ReadView(view);
    if (g_pinViewFresh && g_pinViewOf == mapView) {
        static int differed = 0, frames = 0;
        if (v.zoom != g_pinView.zoom || v.originX != g_pinView.originX || v.originY != g_pinView.originY) ++differed;
        if (++frames == 600 && g_log) g_log("HD world: pin view differed from the live view in %d of 600 frames", differed);
        v = g_pinView;
    }
    g_pinViewFresh = false;
    const float zoom = v.zoom, originX = v.originX, originY = v.originY; // zoom: screen px a metre
    float mapWorldH = *reinterpret_cast<float*>(view + 0x3c);
    if (mapWorldH <= 100.0f) mapWorldH = 10240.0f;
    NoteUiRoot(rootRect[2]);
    DrawView(widgetRaw, rootRect[0], rootRect[1], rootRect[0] + (rootRect[2] > 100.0f ? rootRect[2] : 1920.0f),
             rootRect[1] + (rootRect[3] > 100.0f ? rootRect[3] : 1080.0f), originX, originY, zoom, mapWorldH);
}
} // namespace hdworld
