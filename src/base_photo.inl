// Included in map_key_panel.cpp after namespace live_view, dev build only (the live view's camera is dev only so far).
//
// Base photos for the HD map (prototype, 2026-12-12). The add-on's pictures were shot in an empty world; this takes a new
// top-down photo of the player's own base and lays it over them (hd_patch.inl).
//   When: the World Map is open (the game keeps drawing the world behind it, so the camera's move is never on screen: "if
//         we can affect the player view as little as possible that would be best", the user), the player stands inside one
//         of their build zones, and the light is worth it. The clock is never touched ("we can't change the time of day
//         for the player camera"), so a photo has the light of its hour: 2 = midday (12:00..16:00, the sun is highest at
//         14:00), 1 = daylight (9:00..17:00), 0 = any other hour. A zone with no photo gets one at any hour ("we can use
//         that temporarily until we can get solid noon day shot", the user, 2026-12-12); a better lit one replaces it as
//         soon as the map is open in better light; one as well lit (1 or 2) is taken again after 10 minutes, for what
//         was built since. A worse lit one never replaces a better.
//   How:  the live view's camera straight down from 1,500 m over the zone's middle, view angle just wide enough for the
//         zone; a few seconds for the far-away detail to settle; one frame's scene colour copied back (hd_grab.inl); the
//         camera back. A worker gives the frame a tone curve, cuts it to the zone at 2 px a metre, matches its light to the
//         add-on's own picture of the place, feathers the edge and saves it with the other patches.
//   In parts (2026-12-28): the frame has the player's own render resolution. Where that is well under the pictures' px a
//         metre (8 px a metre, or a small render resolution), the camera then turns, from the same spot, to one part of
//         the zone after the other with a narrower view (photo_frames.h), about a second each. The first shot of the
//         whole zone gives the exposure and the light, and stands in wherever a part is missing.
#include "photo_frames.h"
#include "night_cast.h"
namespace base_photo {

std::atomic<int> g_auto{1};    // on its own whenever the conditions hold (dev op "basephoto auto 0|1")
std::atomic<int> g_testClose{0}; // dev op "basephoto testclose 1": the frame in which the closed map is noticed is copied to hdgrab.bin (is the overhead view in it?)
std::atomic<int> g_testX{0}, g_testZ{0}; // dev op "basephoto at <x>,<z>": the base looked for there, not where the player is
std::atomic<int> g_testOutside{0}; // dev op "basephoto outside 1": the Update button as if the player stood in no base
std::atomic<int> g_force{0};   // the Update button (and dev op "basephoto now"): once, whatever the hour and the last photo's age
bool g_asked = false;          // the photo being taken is such a one
std::string g_askWorld;        // the world the button was pressed in: the wish waits there only
constexpr float kHeight = 1500.0f, kFeather = 8.0f, kMaxHalf = 100.0f;
// A patch's px a metre: the add-on's finest detail this screen is ever drawn with (4; 8 with an 8 px a metre pack on a
// screen from about 3,200 pixels wide), so a base is as sharp as the ground round it and StockPixels' picture of the place
// (at that detail) lines up with the patch for the light match. Moved to such a screen, a base is taken again (coarser).
float LevelPpm(int k) { return static_cast<float>(hdworld::g_lod[k].n) / hdworld::kWorld; }
int PatchLevel() { return hd_pool_policy::PhotoLevel(hdworld::g_lods, hdworld::g_screenPerUi.load(), LevelPpm); }
float PatchPpm() { return hdworld::g_lods > 0 ? LevelPpm(PatchLevel()) : 2.0f; }
constexpr ULONGLONG kPartSettleMs = 900; // (nothing new to load: the same ground from the same spot)
// After the clock's jump to midnight the bounced light of noon takes about 12 s to fade: at 6 s the photo had a blotchy,
// too green ground, and its parts did not match (seen in the game 2026-12-29; from 14 s on it hardly changes)
constexpr ULONGLONG kNightSettleMs = 14000;
constexpr ULONGLONG kSettleMs = 6000, kGrabWaitMs = 4000, kAgainMs = 10 * 60 * 1000, kMapOpenMs = 700;

enum class Step { Idle, Settling, Waiting };
// The midnight photo, right after the noon one while the camera is still up there ("Unless you can take both shots at
// once?", the user, 2026-12-19): only with Day and Night Map on and the night pictures there. g_nightShot: the second
// half is on. The noon frame's exposure is the night frame's too, so the night stays as dark as it is.
std::atomic<int> g_night{1}; // dev op "basephoto night 0|1"
bool g_nightShot = false;
std::atomic<float> g_dayExposure{0.0f};
std::atomic<int> g_dayKept{0};
std::map<std::pair<int, int>, int> g_nightTried; // how often a zone's night photo was started this run
constexpr int kNightTries = 3; // (it needs the World Map open for about 25 s: closed before, it is tried again at a later opening)
// One frame of a photo and what it was taken with
struct Shot {
    std::vector<uint16_t> px; // half floats, R G B A
    uint32_t w = 0, h = 0;
    photo_frames::View view;
    float fov = 0; // over the frame's height
};
std::vector<Shot> g_shots;     // this photo's so far: the whole zone, then its parts
int g_cells = 0, g_part = -1;  // parts a side (0: not known yet), the one the camera is on (-1: the whole zone)
photo_frames::Aim g_first;     // the whole zone's camera
photo_frames::View g_eye;      // where it stands, all through the photo
float g_shotFov = 0;           // the view angle of the shot being taken
std::atomic<int> g_partsOn{1}; // dev op "basephoto parts 0|1"
std::atomic<int> g_nightSettle{0}, g_noonSettle{0}; // dev ops "basephoto settle|noonsettle <ms>": the wait before the midnight or noon photo (0: as shipped)
// How long the camera has to stand before the next frame is taken
ULONGLONG SettleMs() {
    if (g_part >= 0) return kPartSettleMs;
    const int asked = g_nightShot ? g_nightSettle.load() : g_noonSettle.load();
    return asked > 0 ? static_cast<ULONGLONG>(asked) : g_nightShot ? kNightSettleMs : kSettleMs;
}
Step g_step = Step::Idle;
ULONGLONG g_stepTick = 0, g_mapOpenTick = 0;
int g_seqWas = 0, g_failWas = 0;
float g_cx = 0, g_cz = 0, g_half = 0, g_camX = 0, g_camZ = 0, g_fov = 0, g_hour = -1, g_playerX = 0, g_playerZ = 0;
int LightOf(float hour) { return hour >= 12.0f && hour < 16.0f ? 2 : hour >= 9.0f && hour < 17.0f ? 1 : 0; }
std::map<std::pair<int, int>, ULONGLONG> g_lastShot; // by zone middle (metres)
std::atomic<bool> g_working{false};
bool g_noCamera = false; // the camera hook could not go in: no photos this run

// the live view's settings while the photo is taken, and what they were
struct Kept {
    bool clean, lights, shroudOff, cutAuto, northUp, distChosen, glide, on;
    int cutMode;
    float cut, distMax, tilt, yaw, fovWant, dist, distGoal, panX, panZ, roll;
};
Kept g_kept{};

float GameHour(uint8_t* client) {
    uint8_t* daytime = M.time ? *reinterpret_cast<uint8_t**>(client + M.daytime) : nullptr;
    if (!daytime) return -1.0f;
    constexpr int64_t kDay = 86400000000000LL;
    int64_t ns = *reinterpret_cast<int64_t*>(daytime + 0x48);
    if (ns < 0 || ns > kDay * 2) return -1.0f;
    return static_cast<float>(static_cast<double>(ns % kDay) / 3.6e12);
}

// The build zone the player stands in, from the game's base registry (0x130 bytes per zone, possibly merged, box at
// +0xf0 / +0x100: a 160 m base came out as 80 m from CollectActiveBuildZones, whose fixed registry offset is stale on
// this build, so it fell back to 40 m round the altar's marker). The registry's place in the client world is looked for
// once: the pointer whose entries are sane boxes, one of them round the player.
template <class T>
bool Peek(const void* p, T& out) {
    SIZE_T n = 0;
    return p && ReadProcessMemory(GetCurrentProcess(), p, &out, sizeof(out), &n) && n == sizeof(out);
}
const std::vector<std::pair<int32_t,int32_t>>& PhotoAltars(uint8_t* client) {
    static std::vector<std::pair<int32_t,int32_t>> markers;
    static uint8_t* lastWorld = nullptr;
    static ULONGLONG next = 0;
    const auto now = GetTickCount64();
    auto* world = GetClientWorld(client);
    if (world != lastWorld || now >= next) {
        CollectAltarPositions(client, markers);
        lastWorld = world;
        next = now + 1000;
    }
    return markers;
}
#include "base_photo_zones.inl"
uint8_t* s_world = nullptr; // the client world the registry was found in, and where
int s_offset = 0;
bool PlayerZone(uint8_t* client, float px, float pz, BuildZoneBox& out) {
    uint8_t* world = GetClientWorld(client);
    if (!world) return false;
    uint8_t* reg = nullptr;
    if (s_world == world && s_offset && Peek(world + s_offset, reg) && ZoneIn(client, reg, true, px, pz, out)) return true;
    const int shift = ClientWorldShift(client, world);
    for (int offset = 0x3000; offset < 0x5000; offset += 8) {
        if (!Peek(world + offset, reg) || reinterpret_cast<uintptr_t>(reg) < 0x10000 || (reinterpret_cast<uintptr_t>(reg) & 7)) continue;
        const bool known = offset == 0x3f18 || (shift != kNoShift && offset == 0x3f18 + shift);
        if (!ZoneIn(client, reg, known, px, pz, out)) continue;
        if (g_log && (s_world != world || s_offset != offset)) g_log("Base photo: the base registry is at client world +0x%x; the zone here is %.0f x %.0f m", offset, out.maxX - out.minX, out.maxZ - out.minZ);
        s_world = world, s_offset = offset;
        return true;
    }
    return false;
}

// Every base of the world (false: not known right now)
bool AllZones(uint8_t* client, std::vector<BuildZoneBox>& out) {
    uint8_t* world = GetClientWorld(client), *reg = nullptr;
    if (!world || world != s_world || !s_offset || !Peek(world + s_offset, reg) || reinterpret_cast<uintptr_t>(reg) < 0x10000) return false;
    return VisitZones(client, reg, true, [&](const BuildZoneBox& z) { out.push_back(z); });
}

// A base that is gone (its Flame Altar removed), or whose area changed (the altar upgraded): its photo goes, and the map
// shows the stock picture there again (the user, 2026-12-12: "checks for altars that have been removed as well, to
// restore them to the unmodify HD version of the map"). Looked at every 5 s; a photo goes when its base was missing
// three times in a row.
std::atomic<int> g_sweep{1}; // dev op "basephoto sweep 0|1"
void Sweep(uint8_t* client) {
    static ULONGLONG s_next = 0;
    static std::map<std::pair<int, int>, int> s_missing;
    static int s_logged = -1;
    const ULONGLONG now = GetTickCount64();
    if (now < s_next || !g_sweep.load()) return;
    s_next = now + 5000;
    std::vector<BuildZoneBox> zones;
    if (!hdworld::hdpatch::HaveWorld() || !AllZones(client, zones)) return;
    auto has = [&](const hdworld::hdpatch::Patch& q) {
        for (const BuildZoneBox& z : zones) {
            const float cx = (z.minX + z.maxX) * 0.5f, cz = (z.minZ + z.maxZ) * 0.5f, half = std::min(kMaxHalf, std::max(z.maxX - z.minX, z.maxZ - z.minZ) * 0.5f);
            if (std::fabs(q.west - (cx - half)) < 1.0f && std::fabs(q.north - (cz + half)) < 1.0f && std::fabs(q.w / q.ppm - 2.0f * half) < 2.0f) return true;
        }
        return false;
    };
    static std::string s_claimed; // the world and base count the shared file was last looked at for
    const std::string claimKey = hdworld::hdpatch::g_world + "/" + std::to_string(zones.size());
    if (!zones.empty() && claimKey != s_claimed) s_claimed = claimKey, hdworld::hdpatch::ClaimLegacy(has); // (the photos of the shared file of before, that are this world's)
    const auto set = hdworld::hdpatch::Current();
    if (!set || set->empty()) return;
    if (static_cast<int>(zones.size()) != s_logged && g_log) g_log("Base photo: %zu base(s) in this world, %zu photo(s)", zones.size(), set->size());
    s_logged = static_cast<int>(zones.size());
    std::vector<std::pair<int, int>> gone;
    std::map<std::pair<int, int>, int> missing;
    for (const auto& q : *set) {
        if (has(q)) continue;
        const std::pair<int, int> key{static_cast<int>(q.west), static_cast<int>(q.north)};
        if ((missing[key] = s_missing[key] + 1) >= 3) gone.push_back(key);
    }
    s_missing = std::move(missing);
    if (gone.empty()) return;
    s_missing.clear(); // (should it fail, the next try is three looks away)
    std::thread([gone = std::move(gone)] { // (the whole file is written again)
        greeneye::Lease lease;
        if (!lease) return;
        const bool ok = hdworld::hdpatch::Remove([&](const hdworld::hdpatch::Patch& q) {
            return std::find(gone.begin(), gone.end(), std::pair<int, int>{static_cast<int>(q.west), static_cast<int>(q.north)}) == gone.end();
        });
        if (g_log) g_log("Base photo: %zu photo(s) of bases that are gone or changed taken off the map%s", gone.size(), ok ? "" : " (the file could not be written)");
    }).detach();
}

// Noon for the photo, on this client only (the user, 2026-12-12: "can we set the time to noon on the client without
// affecting or using the server?"). The client's own copy of the Daytime resource: +0x10 the time of its last sync,
// +0x18 the place in the day and night cycle then (real ns; the clock at +0x48 is worked out from it every frame, so
// only a shift of +0x18 holds), +0x38 / +0x40 the real length of the day (6:00..22:00) and the night. The server's copy
// and what it sends are never touched; when it syncs again its values simply come back, and the shift is put on again
// while the photo lasts. Afterwards the value from the last sync goes back as it was.
std::atomic<int> g_noon{12}; // the hour made for the shot on this client; 0: the clock left alone (dev op "basephoto noon <hour>", 24 = midnight)
struct NoonState {
    bool on = false;
    uint8_t* daytime = nullptr;
    int64_t syncSeen = 0, innerTrue = 0, shift = 0;
    int hold = 0, writes = 0, syncs = 0;
};
NoonState g_noonState;
uint8_t* Daytime(uint8_t* client) { return client && M.time ? *reinterpret_cast<uint8_t**>(client + M.daytime) : nullptr; }
void NoonTick(uint8_t* client, int hour) {
    uint8_t* d = Daytime(client);
    if (!d) return;
    hdworld::g_clockBorrowedUntil = GetTickCount64() + 500;
    NoonState& s = g_noonState;
    const int64_t sync = *reinterpret_cast<int64_t*>(d + 0x10);
    if (!s.on || s.daytime != d || sync != s.syncSeen) { // the first frame, or the server's values just came in
        if (!s.on && g_log) g_log("Base photo: client clock %.2f h (copy %p, server flag %u), moving it to noon here only", static_cast<double>(*reinterpret_cast<int64_t*>(d + 0x48)) / 3.6e12, static_cast<void*>(d), d[0x59]);
        // (a sync during the photo keeps the shift: the clock at +0x48 is still last frame's, so a fresh one could only be
        // worked out a frame late, and the light would blink to the real hour about every 1.5 s)
        const bool again = s.on && s.daytime == d;
        s.on = true, s.daytime = d, s.syncSeen = sync, s.innerTrue = *reinterpret_cast<int64_t*>(d + 0x18), s.hold = again ? 3 : 0;
        if (!again) s.shift = 0;
        else ++s.syncs;
    }
    if (s.hold > 0) {
        --s.hold;
    } else {
        constexpr int64_t kHour = 3600000000000LL;
        const int64_t clock = *reinterpret_cast<int64_t*>(d + 0x48) % (24 * kHour), dayLen = *reinterpret_cast<int64_t*>(d + 0x38), nightLen = *reinterpret_cast<int64_t*>(d + 0x40);
        if (dayLen > 0 && nightLen > 0 && dayLen < 24 * kHour && nightLen < 24 * kHour) {
            // where a clock time sits in the cycle (real ns from 6:00): the day first, then the night
            auto place = [&](int64_t c) {
                return c >= 6 * kHour && c < 22 * kHour ? static_cast<double>(c - 6 * kHour) / (16.0 * kHour) * dayLen
                                                        : dayLen + static_cast<double>(c >= 22 * kHour ? c - 22 * kHour : c + 2 * kHour) / (8.0 * kHour) * nightLen;
            };
            const int64_t target = static_cast<int64_t>(hour % 24) * kHour; // (12, then 0 for the midnight photo; a dev test may ask for another hour)
            const double extra = place(target) - place(clock); // real ns to move on (or back)
            if (std::fabs(extra) > static_cast<double>(dayLen) / 960.0) s.shift += static_cast<int64_t>(extra), s.hold = 3, ++s.writes; // (more than a game minute off)
        }
    }
    *reinterpret_cast<int64_t*>(d + 0x18) = s.innerTrue + s.shift;
}
void NoonEnd(uint8_t* client) {
    NoonState& s = g_noonState;
    if (!s.on) return;
    uint8_t* d = Daytime(client);
    if (d && d == s.daytime && *reinterpret_cast<int64_t*>(d + 0x10) == s.syncSeen) *reinterpret_cast<int64_t*>(d + 0x18) = s.innerTrue;
    if (g_log) g_log("Base photo: client clock given back (%d shifts, %d syncs from the server meanwhile)", s.writes, s.syncs);
    s = NoonState{};
}

void TestSpot(float& x, float& z) {
#ifdef UMM_DEV_BRIDGE
    if (g_testX.load() || g_testZ.load()) x = static_cast<float>(g_testX.load()), z = static_cast<float>(g_testZ.load());
#else
    (void)x, (void)z;
#endif
}

// The screens that cover the world completely: the World Map and the Skills page (H)
bool Covered(uint8_t* client) { return client && map_screen::CoversWorld(client[0x1cd8], g_mapMenuFrames, halls::MapActive()); }

void Restore() {
    using namespace live_view;
    NoonEnd(GetUiClient());
    g_on = false, g_photo = false;
    g_clean = g_kept.clean, g_lights = g_kept.lights, g_shroudOff = g_kept.shroudOff, g_cutAuto = g_kept.cutAuto, g_northUp = g_kept.northUp, g_distChosen = g_kept.distChosen, g_glide = g_kept.glide;
    g_cutMode = g_kept.cutMode, g_cut = g_kept.cut, g_distMax = g_kept.distMax, g_tilt = g_kept.tilt, g_yaw = g_kept.yaw, g_fovWant = g_kept.fovWant, g_dist = g_kept.dist, g_distGoal = g_kept.distGoal;
    g_panX = g_kept.panX, g_panZ = g_kept.panZ, g_roll = g_kept.roll;
    g_step = Step::Idle, g_nightShot = false;
    g_shots.clear(), g_part = -1;
}

bool Begin(float playerX, float playerZ, const BuildZoneBox& zone) {
    using namespace live_view;
    g_cx = (zone.minX + zone.maxX) * 0.5f, g_cz = (zone.minZ + zone.maxZ) * 0.5f;
    g_half = std::min(kMaxHalf, std::max(zone.maxX - zone.minX, zone.maxZ - zone.minZ) * 0.5f);
    g_kept = Kept{g_clean, g_lights, g_shroudOff, g_cutAuto, g_northUp, g_distChosen, g_glide, g_on, g_cutMode, g_cut, g_distMax, g_tilt, g_yaw, g_fovWant, g_dist, g_distGoal, g_panX, g_panZ, g_roll};
    g_liveInputActive = false;
    g_photo = true, g_clean = true, g_lights = false, g_distMax = 2000.0f, g_shroudOff = true;
    g_cutAuto = false, g_cutMode = 0, g_cut = 0.0f, g_northUp = true, g_yaw = 0.0f, g_tilt = 1.5699f, g_roll = 0.0f;
    g_fov = std::max(2.0f * 0.0174533f, 2.0f * std::atan((g_half + kFeather) / kHeight)); // the zone and a margin fill the picture's height
    g_fovWant = g_fov;
    g_dist = g_distGoal = kHeight, g_distChosen = true;
    g_glide = false, g_floorAnchorOn = false, g_floorFollow = true;
    g_panX = std::max(-kPanMax, std::min(kPanMax, g_cx - playerX)), g_panZ = std::max(-kPanMax, std::min(kPanMax, g_cz - playerZ));
    g_camX = playerX + g_panX, g_camZ = playerZ + g_panZ;
    g_playerX = playerX, g_playerZ = playerZ;
    g_first = photo_frames::Aim{0.0f, g_tilt, kHeight, g_camX, g_camZ, 0.0f};
    g_eye = photo_frames::From(g_first);
    g_shots.clear(), g_cells = 0, g_part = -1, g_shotFov = g_fov;
    ResetMouse();
    g_on = HookCamera();
    if (!g_on) {
        Restore();
        g_noCamera = true; // (never again this run: the hook goes in only at start, so asking again each frame only fills the log)
        if (g_log) g_log("Base photo: the camera hook is not there (game build changed?); no base photos this run");
        return false;
    }
    // Measure on the render thread before settling the camera.
    vein_surface::grab::g_photoFraction = 0.f;
    vein_surface::grab::g_ask = 4;
    g_step = Step::Settling, g_stepTick = GetTickCount64();
    if (g_log) g_log("Base photo: started over %.0f, %.0f (%.0f m square), view angle %.2f deg, game hour %.2f (light %d)", g_cx, g_cz, g_half * 2.0f, g_fov * 57.2958f, g_hour, LightOf(g_hour));
    return true;
}

// The camera to part i of the zone (-1: back to the whole zone), from the same spot
void LookAt(int i) {
    using namespace live_view;
    photo_frames::Aim a = g_first;
    g_shotFov = g_fov;
    if (i >= 0) {
        const photo_frames::Cell c = photo_frames::Part(i, g_cells, g_cx, g_cz, g_half * 2.0f);
        a = photo_frames::Turn(g_eye, c.x, c.z);
        g_shotFov = photo_frames::FovFor(c, kHeight);
    }
    const float fraction = vein_surface::grab::g_photoFraction.load();
    g_part = i;
    g_yaw = a.yaw, g_tilt = a.tilt, g_roll = a.roll, g_dist = g_distGoal = a.dist;
    g_panX = a.atX - g_playerX, g_panZ = a.atZ - g_playerZ;
    g_fovWant = fraction > 0.f && fraction < 1.f ? 2.f * std::atan(std::tan(g_shotFov * 0.5f) / fraction) : g_shotFov;
}
// After a frame came back: the camera to the next part. False when that was the last one.
bool NextPart(uint32_t frameHeight) {
    if (!g_cells) {
        const float scale = frameHeight * 0.5f / std::tan(g_fov * 0.5f) / kHeight;
        g_cells = g_partsOn.load() ? photo_frames::CellsPerSide(frameHeight, scale, PatchPpm(), g_half * 2.0f) : 1;
        if (g_cells > 1 && g_log) g_log("Base photo: %u lines a frame are %.1f px a metre over the whole zone, the pictures have %.0f: %d parts more", frameHeight, scale, PatchPpm(), g_cells * g_cells);
    }
    if (g_cells < 2 || g_part + 1 >= g_cells * g_cells) return false;
    LookAt(g_part + 1);
    return true;
}

// The frames to a patch: shots[0] the whole zone, then its parts (cells a side) as far as they were taken. Worker thread.
void Build(std::vector<Shot> shots, int cells, float cx, float cz, float half, float hour, bool night = false) {
    greeneye::Lease lease;
    struct Done {
        ~Done() { g_working = false; }
    } done;
    if (!lease || shots.empty() || !shots[0].w || !shots[0].h) return;
    const uint32_t w = shots[0].w, h = shots[0].h;
    // half floats to linear light
    auto unhalf = [](uint16_t v) {
        const uint32_t e = (v >> 10) & 0x1f, m = v & 0x3ff;
        float f = e == 0 ? std::ldexp(static_cast<float>(m), -24) : e == 31 ? 65504.0f : std::ldexp(static_cast<float>(m | 0x400), static_cast<int>(e) - 25);
        return (v & 0x8000) ? 0.0f : f; // (light is never negative)
    };
    std::vector<float> lin, lum;
    auto develop = [&](const Shot& shot) {
        const size_t many = static_cast<size_t>(shot.w) * shot.h;
        lin.resize(many * 3), lum.resize(many);
        for (size_t i = 0; i < many; ++i) {
            const float r = unhalf(shot.px[i * 4]), g = unhalf(shot.px[i * 4 + 1]), b = unhalf(shot.px[i * 4 + 2]);
            lin[i * 3] = r, lin[i * 3 + 1] = g, lin[i * 3 + 2] = b;
            lum[i] = (r + g + b) / 3.0f;
        }
    };
    develop(shots[0]);
    // exposure from the frame's middle brightness, then a plain shoulder and the display curve: 0..255
    std::vector<float> sorted = lum;
    std::nth_element(sorted.begin(), sorted.begin() + sorted.size() / 2, sorted.end());
    const float ownExposure = 0.18f / std::max(sorted[sorted.size() / 2], 1e-6f);
    const float exposure = night ? g_dayExposure.load() : ownExposure; // (the midnight frame as the noon one was exposed)
    auto tone = [&](float light) {
        for (float& v : lin) {
            const float x = v * light;
            v = std::pow(x / (1.0f + x), 1.0f / 2.2f) * 255.0f;
        }
    };
    tone(exposure);
    // the zone out of the frame: camera over its middle, north up, kHeight over the ground
    const float scale = static_cast<float>(photo_frames::Lens(shots[0].view, shots[0].fov, w, h).Scale()); // frame px a metre
    const int level = PatchLevel();
    const float kPpm = hdworld::g_lods > 0 ? LevelPpm(level) : 2.0f;
    const int n = static_cast<int>(std::lround(half * 2.0f * kPpm));
    std::vector<float> cut(static_cast<size_t>(n) * n * 3, 0.0f);
    std::vector<uint8_t> have(static_cast<size_t>(n) * n, 0);
    // a shot into the zone's pixels: the whole zone, or one part's (part >= 0)
    auto lay = [&](const Shot& shot, int part) {
        const photo_frames::Lens lens(shot.view, shot.fov, shot.w, shot.h);
        const float box = static_cast<float>(lens.Scale()) / kPpm; // frame px under one patch px
        int u0 = 0, u1 = n, v0 = 0, v1 = n;
        if (part >= 0) u0 = part % cells * n / cells, u1 = (part % cells + 1) * n / cells, v0 = part / cells * n / cells, v1 = (part / cells + 1) * n / cells;
        for (int v = v0; v < v1; ++v) {
            for (int u = u0; u < u1; ++u) {
                const float wx = cx - half + (u + 0.5f) / kPpm, wz = cz + half - (v + 0.5f) / kPpm;
                const size_t i = static_cast<size_t>(v) * n + u;
                float fx = 0, fy = 0;
                if (lens.At(wx, wz, fx, fy) && photo_frames::Sample(lin.data(), shot.w, shot.h, fx, fy, box, &cut[i * 3])) have[i] = 1; // (off the frame: left as it is)
            }
        }
    };
    lay(shots[0], -1);
    int partsLaid = 0;
    if (cells > 1) {
        // Each part at the brightness the first shot has there: light is light, but a cloud's shadow may have moved on
        std::vector<float> partLum(shots.size(), 0.0f);
        const photo_frames::Lens first(shots[0].view, shots[0].fov, w, h);
        for (size_t s = 1; s < shots.size(); ++s) {
            const photo_frames::Cell c = photo_frames::Part(static_cast<int>(s) - 1, cells, cx, cz, half * 2.0f);
            float ax = 0, ay = 0, bx = 0, by = 0;
            if (!first.At(c.x - c.half, c.z + c.half, ax, ay) || !first.At(c.x + c.half, c.z - c.half, bx, by)) continue;
            double sum = 0;
            size_t many = 0;
            for (int y = std::max(0, static_cast<int>(ay)); y < std::min(static_cast<int>(h), static_cast<int>(by)); ++y)
                for (int x = std::max(0, static_cast<int>(ax)); x < std::min(static_cast<int>(w), static_cast<int>(bx)); ++x) sum += std::min(lum[static_cast<size_t>(y) * w + x], 65504.0f), ++many;
            if (many) partLum[s] = static_cast<float>(sum / many);
        }
        for (size_t s = 1; s < shots.size(); ++s) {
            if (!shots[s].w || !(partLum[s] > 0)) continue;
            develop(shots[s]);
            const photo_frames::Cell c = photo_frames::Part(static_cast<int>(s) - 1, cells, cx, cz, half * 2.0f);
            const photo_frames::Lens lens(shots[s].view, shots[s].fov, shots[s].w, shots[s].h);
            float ax = 0, ay = 0, bx = 0, by = 0;
            if (!lens.At(c.x - c.half, c.z + c.half, ax, ay) || !lens.At(c.x + c.half, c.z - c.half, bx, by)) continue;
            double sum = 0;
            size_t many = 0;
            for (int y = std::max(0, static_cast<int>(ay)); y < std::min(static_cast<int>(shots[s].h), static_cast<int>(by)); ++y)
                for (int x = std::max(0, static_cast<int>(ax)); x < std::min(static_cast<int>(shots[s].w), static_cast<int>(bx)); ++x) sum += lum[static_cast<size_t>(y) * shots[s].w + x], ++many;
            const float ratio = many && sum > 0 ? partLum[s] / static_cast<float>(sum / many) : 0.0f;
            if (!(ratio > 0.5f && ratio < 2.0f)) { // (not the same light: that part stays the first shot's)
                if (g_log) g_log("Base photo: part %zu is %.2f times as bright as the whole; left out", s, ratio > 0 ? 1.0f / ratio : 0.0f);
                continue;
            }
            tone(exposure * ratio);
            lay(shots[s], static_cast<int>(s) - 1);
            ++partsLaid;
        }
    }
    // its light to the add-on's own picture of the place: the spread and the middle of 8 px block averages, of the
    // brightness alone, one gain and offset for all three colours. Per colour (up to 1.4.6) a base that fills its square
    // took the colour of the grass in the stock picture under it: a flint floor and a tarred roof came out green
    // (FWSWBN, 2026-12-24). The colours are still looked at one by one, for the haze test only.
    std::vector<uint32_t> stock;
    float gain[3] = {1, 1, 1}, offset[3] = {0, 0, 0};
    // Rain or fog between the camera and the ground washes the photo out (the user's map, 2026-12-12: a flat green square,
    // "yikes, what happened?"): every colour then has far less contrast than the stock map. Such a photo is thrown away.
    int hazy = 0;
    bool haveStock = false;
    if (!night) haveStock = hdworld::hdpatch::StockPixels(cx - half, cz + half, n, stock, false, level);
    else {
        // the night pack starts one level up or two (half or a quarter of the detail): each of its pixels for two or four
        // of the patch's
        for (int up = 1; up < 4 && level + up < hdworld::g_lods && !haveStock; ++up) {
            std::vector<uint32_t> coarse;
            const int many = 1 << up, m = (n + many - 1) / many;
            if (std::fabs(static_cast<float>(hdworld::g_lod[level + up].n) * many - hdworld::g_lod[level].n) >= 1.0f || !hdworld::hdpatch::StockPixels(cx - half, cz + half, m, coarse, true, level + up)) continue;
            stock.resize(static_cast<size_t>(n) * n);
            for (int y = 0; y < n; ++y)
                for (int x = 0; x < n; ++x) stock[static_cast<size_t>(y) * n + x] = coarse[static_cast<size_t>(y / many) * m + x / many];
            haveStock = true;
        }
    }
    bool matched = false;
    std::vector<float> edgePhoto[3], edgeMap[3]; // (night: the blocks along the edge, for the tint)
    if (haveStock) {
        const int kBlock = std::max(4, static_cast<int>(std::lround(kPpm * 2.0f))); // (2 m: 8 px at 4 px a metre)
        for (int c = 0; c < 4; ++c) { // red, green, blue, then the brightness (3)
            double sa = 0, sa2 = 0, sb = 0, sb2 = 0;
            int blocks = 0;
            std::vector<float> as, bs; // (night: every block, for the quartiles)
            for (int by = 0; by + kBlock <= n; by += kBlock) {
                for (int bx = 0; bx + kBlock <= n; bx += kBlock) {
                    double a = 0, b = 0;
                    bool whole = true;
                    for (int y = by; y < by + kBlock && whole; ++y) {
                        for (int x = bx; x < bx + kBlock; ++x) {
                            const size_t i = static_cast<size_t>(y) * n + x;
                            if (!have[i] || (stock[i] >> 24) != 255) {
                                whole = false;
                                break;
                            }
                            if (c < 3) a += cut[i * 3 + c], b += (stock[i] >> (8 * c)) & 0xff;
                            else {
                                a += 0.299 * cut[i * 3] + 0.587 * cut[i * 3 + 1] + 0.114 * cut[i * 3 + 2];
                                b += 0.299 * (stock[i] & 0xff) + 0.587 * ((stock[i] >> 8) & 0xff) + 0.114 * ((stock[i] >> 16) & 0xff);
                            }
                        }
                    }
                    if (!whole) continue;
                    a /= kBlock * kBlock, b /= kBlock * kBlock;
                    sa += a, sa2 += a * a, sb += b, sb2 += b * b, ++blocks;
                    if (night && c == 3) as.push_back(static_cast<float>(a)), bs.push_back(static_cast<float>(b));
                    if (night && c < 3 && night_cast::Edge(bx / kBlock, by / kBlock, n / kBlock)) edgePhoto[c].push_back(static_cast<float>(a)), edgeMap[c].push_back(static_cast<float>(b));
                }
            }
            if (blocks < 16) continue;
            if (night) {
                if (c < 3) continue;
                // By the quartiles, not the spread: a base's own lights are far brighter than anything in the empty
                // world's picture, and would otherwise flatten the ground round them.
                auto at = [](std::vector<float>& v, double q) {
                    const size_t i = static_cast<size_t>(q * (v.size() - 1));
                    std::nth_element(v.begin(), v.begin() + i, v.end());
                    return static_cast<double>(v[i]);
                };
                const double a25 = at(as, 0.25), a50 = at(as, 0.5), a75 = at(as, 0.75), b25 = at(bs, 0.25), b50 = at(bs, 0.5), b75 = at(bs, 0.75);
                gain[0] = gain[1] = gain[2] = static_cast<float>(std::clamp((b75 - b25) / std::max(a75 - a25, 0.5), 0.3, 3.0));
                offset[0] = offset[1] = offset[2] = static_cast<float>(b50 - a50 * gain[0]);
                matched = true;
                // then the tint, which differs with the hour in the world (see night_cast.h)
                for (int k = 0; k < 3; ++k) {
                    for (float& v : edgePhoto[k]) v = std::clamp(v * gain[k] + offset[k], 0.0f, 255.0f);
                    const night_cast::Fit f = night_cast::Balance(std::move(edgePhoto[k]), std::move(edgeMap[k]));
                    gain[k] *= f.gain, offset[k] = offset[k] * f.gain + f.offset;
                }
                continue;
            }
            const double ma = sa / blocks, mb = sb / blocks, da = std::sqrt(std::max(0.0, sa2 / blocks - ma * ma)), db = std::sqrt(std::max(0.0, sb2 / blocks - mb * mb));
            if (c < 3) {
                if (db / std::max(da, 1e-3) > 1.6) ++hazy;
                continue;
            }
            gain[0] = gain[1] = gain[2] = static_cast<float>(std::clamp(db / std::max(da, 1e-3), 0.6, 1.6));
            offset[0] = offset[1] = offset[2] = static_cast<float>(mb - ma * gain[0]);
        }
    }
    hdworld::hdpatch::Patch p;
    p.west = cx - half, p.north = cz + half, p.ppm = kPpm, p.w = p.h = static_cast<uint32_t>(n), p.hour = night ? 0.0f : hour;
    p.taken = static_cast<uint64_t>(std::time(nullptr));
    auto pixels = std::make_shared<std::vector<uint32_t>>(static_cast<size_t>(n) * n);
    const float feather = kFeather * kPpm;
    size_t covered = 0;
    for (int v = 0; v < n; ++v) {
        for (int u = 0; u < n; ++u) {
            const size_t i = static_cast<size_t>(v) * n + u;
            if (!have[i]) continue;
            ++covered;
            const float edge = std::clamp((std::min(std::min(u, n - 1 - u), std::min(v, n - 1 - v)) + 0.5f) / feather, 0.0f, 1.0f);
            const uint32_t alpha = static_cast<uint32_t>(edge * edge * (3.0f - 2.0f * edge) * 255.0f);
            uint32_t c[3];
            for (int k = 0; k < 3; ++k) c[k] = static_cast<uint32_t>(std::clamp(cut[i * 3 + k] * gain[k] + offset[k], 0.0f, 255.0f));
            (*pixels)[i] = (alpha << 24) | (c[2] << 16) | (c[1] << 8) | c[0];
        }
    }
    const bool mostly = covered > pixels->size() / 2;
    p.px = std::move(pixels);
    // Noon light or nothing: every noon frame so far needed an exposure of 1.69; one taken 6 s after a world load, with the
    // clock moved from 5:00 to noon before the lighting followed, needed 40.8 and came out as a night shot brightened up
    // (teal and orange glow; the user, 2026-12-12: "did not capture at the right time of day"). Retried later as usual.
    if (night) {
        // Midnight light or nothing: the frame must be far darker than the noon one was (the lighting has followed the
        // clock), and its light matched to the night pack's picture of the place.
        const bool nightLight = ownExposure > exposure * 2.5f; // (4.45 times in the first test: moonlit grass)
        const bool kept = nightLight && matched && g_dayKept.load() && mostly && hdworld::hdpatch::Add(std::move(p));
        if (g_log)
            g_log("Base photo (midnight): %ux%u frame, own exposure %.2f against noon's %.2f, %d parts, patch %d px, light gain %.2f %.2f %.2f offset %.0f %.0f %.0f: %s", w, h, ownExposure, exposure, partsLaid, n, gain[0], gain[1],
                  gain[2], offset[0], offset[1], offset[2], kept ? "saved" : !nightLight ? "not midnight light (the lighting had not followed the clock), NOT saved" : !matched ? "no night picture of the place to match, NOT saved" : "NOT saved");
        return;
    }
    const bool noonLight = exposure > 0.6f && exposure < 5.0f;
    const bool saved = noonLight && hazy < 3 && mostly && hdworld::hdpatch::Add(std::move(p));
    g_dayExposure = exposure, g_dayKept = saved ? 1 : 0;
    if (g_log)
        g_log("Base photo: %ux%u frame, exposure %.2f, %.2f frame px a metre, %d parts, patch %d px, %.0f%% covered, light gain %.2f %.2f %.2f offset %.0f %.0f %.0f: %s", w, h, exposure, scale, partsLaid, n,
              100.0 * covered / (static_cast<double>(n) * n), gain[0], gain[1], gain[2], offset[0], offset[1], offset[2], saved ? "saved" : !noonLight ? "not noon light (the lighting had not followed the clock), NOT saved" : hazy >= 3 ? "washed out (rain or fog), NOT saved" : "NOT saved");
}

// Why no base was found here, once a map opening (at most once a minute): the registry's entries and where the player is.
// For players whose base is never photographed (aerospace, 2026-12-13: no "Base photo" line in the whole log).
void LogNoZone(uint8_t* client, float px, float pz) {
    static ULONGLONG s_last = 0, s_opening = 0;
    const ULONGLONG now = GetTickCount64();
    if (!g_log || s_opening == g_mapOpenTick || (s_last && now - s_last < 60000)) return;
    s_last = now, s_opening = g_mapOpenTick;
    uint8_t* world = GetClientWorld(client), *reg = nullptr;
    const int offset = s_offset ? s_offset : 0x3f18;
    uint32_t count = 0;
    if (!world || !Peek(world + offset, reg) || reinterpret_cast<uintptr_t>(reg) < 0x10000 || !Peek(reg + 0x24, count)) {
        g_log("Base photo: no build zone found at %.0f, %.0f (no base registry at client world +0x%x)", px, pz, offset);
        return;
    }
    g_log("Base photo: no build zone found at %.0f, %.0f; client world +0x%x holds %u entr%s", px, pz, offset, count, count == 1 ? "y" : "ies");
    for (uint32_t i = 0; i < count && i < 64; ++i) {
        float lo[3], hi[3];
        if (!EntryBox(reg, i, lo, hi)) break;
        const float dx = px < lo[0] ? lo[0] - px : px > hi[0] ? px - hi[0] : 0.0f, dz = pz < lo[2] ? lo[2] - pz : pz > hi[2] ? pz - hi[2] : 0.0f;
        if (dx + dz < 500.0f || !SaneBox(lo, hi)) // (the bases near, and any odd one)
            g_log("Base photo:   %u: %.0f..%.0f, %.0f..%.0f, %.0f..%.0f (%.0f x %.0f x %.0f m)%s, %.0f m away", i, lo[0], hi[0], lo[1], hi[1], lo[2], hi[2],
                  hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2], SaneBox(lo, hi) ? "" : " odd", std::sqrt(dx * dx + dz * dz));
    }
}

// Every UI frame (the pass that draws), right after the live view's own turn
// The bases here are the ones of the world the photos' file belongs to. The world's name comes from the looted-chest
// record, which was checked against the altars only every 5 s and only on the play screen: with the map opened right
// after a change of worlds, the new world's bases were still under the old world's name for 20 s. Its photos were then
// "of bases that are gone" and taken off, and the new world's photo went into its file (the user's worlds, 2026-12-19
// 11:42: "like it isn't cashed between worlds"). So: nothing is taken, kept or taken off unless an altar of the record
// stands here right now (asked every second). A world left with no altar at all keeps its photos until it has one.
bool WorldSure(uint8_t* client) {
    static ULONGLONG s_next = 0;
    static bool s_sure = false;
    const ULONGLONG now = GetTickCount64();
    if (now >= s_next) {
        s_next = now + 1000;
        std::vector<std::pair<int32_t, int32_t>> altars;
        if (!g_lootSection.empty()) CollectAltarPositions(client, altars);
        const bool sure = !altars.empty() && AltarsShared(altars, g_lootAltars);
        if (sure != s_sure && g_log) g_log("Base photo: %s", sure ? "this world's altars are its record's; photos on" : "the altars here are not the record's (another world, or none loaded yet); photos wait");
        s_sure = sure;
    }
    return s_sure;
}
// A noon photo that ends early with the whole zone shot and some parts missing: made of what there is
bool UseShots() {
    if (g_nightShot || g_shots.empty() || g_working.load()) return false;
    g_working = true, g_dayKept = 0;
    std::thread(Build, std::move(g_shots), g_cells, g_cx, g_cz, g_half, g_hour, false).detach();
    g_shots.clear();
    return true;
}
void Tick(uint8_t* client) {
    if (!client || !UiDrawPassNow()) return;
    const bool worldSure = WorldSure(client);
    if (worldSure) Sweep(client);
    const ULONGLONG now = GetTickCount64();
    const bool mapOpen = Covered(client);
    if (!mapOpen) g_mapOpenTick = 0;
    else if (!g_mapOpenTick) g_mapOpenTick = now;
    // Settings > World Map > Base Photo [Update]: what the button can do here, and its press (once, whatever the last
    // photo's age; the light is made noon as ever, and a washed-out shot is still not kept). Settings opened while
    // playing counts too: its press waits for the World Map (base_photo_button.h)
    {
        namespace button = base_photo_button;
        button::Now n;
        n.taking = g_step != Step::Idle || g_working.load();
        n.mapCard = g_settingsOpen && mapOpen && MapScreen(client[0x1cd8]);
        n.playCard = g_minimapSettingsOpen && client[0x1cd8] == 1;
        n.hdMap = hdworld::g_on.load() && hdworld::Load();
        n.camera = !g_noCamera && !live_view::g_on;
        n.world = worldSure && hdworld::hdpatch::HaveWorld();
        if (g_force.load() && worldSure && !g_askWorld.empty() && g_askWorld != g_lootSection) {
            g_force = 0; // (another world was entered since)
            if (g_log) g_log("Base photo: no longer asked for; that was in another world");
        }
        n.asked = g_force.load() != 0;
        if (n.mapCard || n.playCard) {
            // (four times a second: outside a base the registry is looked for again at every ask)
            static ULONGLONG s_next = 0;
            static bool s_inBase = false, s_knew = false;
            if (const bool know = n.hdMap && n.world; now >= s_next || know != s_knew) {
                s_next = now + 250, s_knew = know;
                float sx = 0, sz = 0;
                BuildZoneBox box{};
                s_inBase = know && !g_testOutside.load() && GetHudPlayerWorldPos(client, sx, sz) && (TestSpot(sx, sz), PlayerZone(client, sx, sz, box));
            }
            n.inBase = s_inBase;
        }
        const button::State state = button::Show(n);
        const button::Why why = state == button::kOff ? button::Missing(n) : button::kNothing;
        static button::Why s_logged = button::kNothing;
        if (why != s_logged && why != button::kCardClosed) {
            s_logged = why;
            if (g_log && why != button::kNothing) g_log("Base photo: Update can't be used now: %s", button::WhyText(why));
        }
        g_basePhotoWhy = why;
        g_basePhotoState = state;
        if (g_basePhotoAsk.exchange(0)) {
            const bool asked = button::AskedAfterPress(state, n.asked);
            if (asked != n.asked || state == button::kReady) {
                g_force = asked ? 1 : 0, g_askWorld = g_lootSection;
                if (g_log) g_log("Base photo: %s", !asked ? "no longer asked for" : n.mapCard ? "asked for from Settings" : "asked for while playing; taken when the World Map is opened here");
            }
        }
    }
    if (g_step != Step::Idle) {
        if (!mapOpen || !live_view::g_on) { // the map was closed: the game's own camera back at once, no photo
            // (before the shot of the whole zone nothing is kept, and a photo asked for is taken when the map is next open here)
            const bool some = UseShots();
            const bool again = g_asked && !g_nightShot && !some;
            Restore();
            if (again) g_force = 1;
            if (g_log) g_log("Base photo: the map was closed first; %s%s", some ? "the shots so far are used" : "nothing taken", again ? " (still asked for)" : "");
            if (g_testClose.load()) vein_surface::grab::g_askW = 100000, vein_surface::grab::g_askH = 100000, vein_surface::grab::g_ask = 2; // dev: this very frame to hdgrab.bin
            return;
        }
        if (g_nightShot) NoonTick(client, 24);
        else if (g_noon.load()) NoonTick(client, g_noon.load());
        if (g_step == Step::Settling) {
            const float fraction = vein_surface::grab::g_photoFraction.load();
            // Build uses the cropped image height and its original vertical
            // angle. Widen only the game camera to keep metres per pixel.
            if (g_part < 0 && fraction > 0.f && fraction < 1.f && live_view::g_fovWant == g_fov) {
                live_view::g_fovWant = 2.f * std::atan(std::tan(g_fov*0.5f)/fraction);
                g_stepTick = now;
                if (g_log) g_log("Base photo: fitting full zone into %.1f%% of frame height",fraction*100.f);
            }
        }
        if (g_step == Step::Settling && now - g_stepTick >= (SettleMs())) {
            g_seqWas = vein_surface::grab::g_resultSeq.load(), g_failWas = vein_surface::grab::g_failSeq.load();
            vein_surface::grab::g_ask = 3;
            g_step = Step::Waiting, g_stepTick = now;
        } else if (g_step == Step::Waiting) {
            if (vein_surface::grab::g_resultSeq.load() != g_seqWas) {
                Shot shot;
                {
                    std::lock_guard<std::mutex> lock(vein_surface::grab::g_resultLock);
                    shot.px.swap(vein_surface::grab::g_result);
                    shot.w = vein_surface::grab::g_resultW, shot.h = vein_surface::grab::g_resultH;
                }
                shot.view = g_part < 0 ? g_eye : photo_frames::From(photo_frames::Aim{live_view::g_yaw, live_view::g_tilt, live_view::g_dist, g_playerX + live_view::g_panX, g_playerZ + live_view::g_panZ, live_view::g_roll});
                shot.fov = g_shotFov;
                const uint32_t lines = shot.h;
                g_shots.push_back(std::move(shot));
                if (NextPart(lines)) {
                    g_step = Step::Settling, g_stepTick = now;
                    return;
                }
                std::vector<Shot> shots = std::move(g_shots);
                g_shots.clear();
                if (g_nightShot) {
                    g_nightTried[{static_cast<int>(g_cx), static_cast<int>(g_cz)}] = kNightTries; // (taken: not again before its worker has saved it)
                    Restore();
                    // after the noon photo's worker (its exposure and whether it was kept decide this one)
                    std::thread([shots = std::move(shots), cells = g_cells, cx = g_cx, cz = g_cz, half = g_half]() mutable {
                        greeneye::Lease lease;
                        if (!lease) return;
                        for (int i = 0; i < 1200 && g_working.exchange(true); ++i) Sleep(50);
                        Build(std::move(shots), cells, cx, cz, half, 0.0f, true);
                    }).detach();
                    return;
                }
                g_lastShot[{static_cast<int>(g_cx), static_cast<int>(g_cz)}] = now;
                g_working = true;
                g_dayKept = 0;
                std::thread(Build, std::move(shots), g_cells, g_cx, g_cz, g_half, g_hour, false).detach();
                if (g_night.load() && g_noon.load() && hdworld::g_dayNight.load() && hdworld::NightPackReady()) {
                    LookAt(-1);
                    g_nightShot = true, g_step = Step::Settling, g_stepTick = now;
                    ++g_nightTried[{static_cast<int>(g_cx), static_cast<int>(g_cz)}];
                    if (g_log) g_log("Base photo: noon frame taken; the clock to midnight here for the night photo");
                } else {
                    Restore();
                }
            } else if (vein_surface::grab::g_failSeq.load() != g_failWas || now - g_stepTick >= kGrabWaitMs) {
                const bool some = UseShots();
                Restore();
                g_lastShot[{static_cast<int>(g_cx), static_cast<int>(g_cz)}] = now;
                if (g_log) g_log("Base photo: the frame did not come back; %s", some ? "the shots so far are used" : "nothing taken");
            }
        }
        return;
    }
    const bool force = g_force.load() != 0;
    if ((!g_auto.load() && !force) || !mapOpen || now - g_mapOpenTick < kMapOpenMs || g_working.load() || live_view::g_on || g_noCamera || !worldSure) return;
    if (!hdworld::g_on.load() || !hdworld::Load() || !hdworld::hdpatch::HaveWorld()) return; // (a photo is kept with its world)
    const float hour = g_noon.load() ? 12.0f : GameHour(client); // (noon is made for the shot)
    float px = 0, pz = 0;
    if (!GetHudPlayerWorldPos(client, px, pz)) return;
    BuildZoneBox z{};
    float ax = px, az = pz;
    TestSpot(ax, az);
    if (PlayerZone(client, ax, az, z)) {
        if (!force) {
            const float cx = (z.minX + z.maxX) * 0.5f, cz = (z.minZ + z.maxZ) * 0.5f, half = std::min(kMaxHalf, std::max(z.maxX - z.minX, z.maxZ - z.minZ) * 0.5f);
            const int light = LightOf(hour);
            int had = -1; // the light of the photo this zone has (-1: none)
            bool coarser = false; // it was taken for pictures of less detail than the ones here now
            if (const auto set = hdworld::hdpatch::Current())
                for (const auto& q : *set)
                    if (std::fabs(q.west - (cx - half)) < 1.0f && std::fabs(q.north - (cz + half)) < 1.0f) {
                        had = std::max(had, LightOf(q.hour));
                        if (!hdworld::hdpatch::IsNight(q) && q.ppm < PatchPpm() * 0.7f) coarser = true;
                    }
            const auto last = g_lastShot.find({static_cast<int>(cx), static_cast<int>(cz)});
            bool recent = last != g_lastShot.end() && now - last->second < kAgainMs;
            // Ten minutes from when the photo it has was taken, in an earlier run too: every start of the game and every
            // hot reload used to take the base again at once ("I feel like my base gets loaded in a lot, like it isn't
            // cashed between worlds or runs", the user, 2026-12-19)
            if (!recent)
                if (const auto set = hdworld::hdpatch::Current())
                    for (const auto& q : *set)
                        if (!hdworld::hdpatch::IsNight(q) && std::fabs(q.west - (cx - half)) < 1.0f && std::fabs(q.north - (cz + half)) < 1.0f &&
                            static_cast<uint64_t>(std::time(nullptr)) < q.taken + kAgainMs / 1000)
                            recent = !coarser;
            // Day and Night Map on and this base has no midnight photo yet: a few times a run at most, without waiting the ten minutes
            if (recent && had == 2 && g_night.load() && hdworld::g_dayNight.load() && hdworld::NightPackReady() && g_nightTried[{static_cast<int>(cx), static_cast<int>(cz)}] < kNightTries) {
                bool dark = false;
                if (const auto set = hdworld::hdpatch::Current())
                    for (const auto& q : *set)
                        if (hdworld::hdpatch::IsNight(q) && std::fabs(q.west - (cx - half)) < 1.0f && std::fabs(q.north - (cz + half)) < 1.0f) dark = true;
                if (!dark) recent = false;
            }
            if (light < 2) return; // only at noon (made on this client for the shot, or real with that off): never a dim photo
            if (light < had || (light == had && (light == 0 || recent))) return;
            if (recent && last != g_lastShot.end() && now - last->second < 30000) return; // (never two within half a minute)
        }
        g_force = 0, g_hour = hour, g_asked = force;
        Begin(px, pz, z);
        return;
    }
    LogNoZone(client, px, pz);
    if (force) {
        g_force = 0;
        if (g_log) g_log("Base photo: asked, but the player is in no build zone");
    }
}

} // namespace base_photo
