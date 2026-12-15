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
namespace base_photo {

std::atomic<int> g_auto{1};    // on its own whenever the conditions hold (dev op "basephoto auto 0|1")
std::atomic<int> g_testClose{0}; // dev op "basephoto testclose 1": the frame in which the closed map is noticed is copied to hdgrab.bin (is the overhead view in it?)
std::atomic<int> g_force{0};   // dev op "basephoto now": once, whatever the hour and the last photo's age
constexpr float kHeight = 1500.0f, kFeather = 8.0f, kMaxHalf = 100.0f;
// A patch's px a metre: the add-on's finest detail (2 up to 2026-12-12, 4 since), so a base is as sharp as the ground round
// it and StockPixels' picture of the place (at that detail) lines up with the patch for the light match
float PatchPpm() { return hdworld::g_lods > 0 ? static_cast<float>(hdworld::g_lod[0].n) / hdworld::kWorld : 2.0f; }
constexpr ULONGLONG kSettleMs = 6000, kGrabWaitMs = 4000, kAgainMs = 10 * 60 * 1000, kMapOpenMs = 700;

enum class Step { Idle, Settling, Waiting };
Step g_step = Step::Idle;
ULONGLONG g_stepTick = 0, g_mapOpenTick = 0;
int g_seqWas = 0, g_failWas = 0;
float g_cx = 0, g_cz = 0, g_half = 0, g_camX = 0, g_camZ = 0, g_fov = 0, g_hour = -1;
int LightOf(float hour) { return hour >= 12.0f && hour < 16.0f ? 2 : hour >= 9.0f && hour < 17.0f ? 1 : 0; }
std::map<std::pair<int, int>, ULONGLONG> g_lastShot; // by zone middle (metres)
std::atomic<bool> g_working{false};
bool g_noCamera = false; // the camera hook could not go in: no photos this run

// the live view's settings while the photo is taken, and what they were
struct Kept {
    bool clean, lights, shroudOff, cutAuto, northUp, distChosen, glide, on;
    int cutMode;
    float cut, distMax, tilt, yaw, fovWant, dist, distGoal, panX, panZ;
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

// The build zone the player stands in, from the game's base registry (one 0x130 byte entry a Flame Altar, its box at
// +0xf0 / +0x100: a 160 m base came out as 80 m from CollectActiveBuildZones, whose fixed registry offset is stale on
// this build, so it fell back to 40 m round the altar's marker). The registry's place in the client world is looked for
// once: the pointer whose entries are sane boxes, one of them round the player.
template <class T>
bool Peek(const void* p, T& out) {
    SIZE_T n = 0;
    return p && ReadProcessMemory(GetCurrentProcess(), p, &out, sizeof(out), &n) && n == sizeof(out);
}
// One registry entry's box, and whether it looks like a base: 20..400 m across, inside the world. The height is not
// looked at (aerospace's base, 2026-12-13, was never found while 9 bases here all passed; one odd entry, the height being
// the likeliest, made the whole registry count as "not the registry").
bool EntryBox(const uint8_t* reg, uint32_t i, float (&lo)[3], float (&hi)[3]) {
    return Peek(reg + 0x30 + static_cast<size_t>(i) * 0x130 + 0xf0, lo) && Peek(reg + 0x30 + static_cast<size_t>(i) * 0x130 + 0x100, hi);
}
bool SaneBox(const float (&lo)[3], const float (&hi)[3]) {
    const float sx = hi[0] - lo[0], sz = hi[2] - lo[2];
    return std::isfinite(sx) && std::isfinite(sz) && sx >= 20.0f && sx <= 400.0f && sz >= 20.0f && sz <= 400.0f &&
           lo[0] > -100.0f && hi[0] < 20000.0f && lo[2] > -100.0f && hi[2] < 20000.0f;
}
// The player's zone in this registry. An odd entry is passed over rather than failing the lot, as long as most entries
// are sane (a stray pointer met while looking for the registry is not).
bool ZoneIn(const uint8_t* reg, float px, float pz, BuildZoneBox& out) {
    uint32_t count = 0;
    if (!Peek(reg + 0x24, count) || count == 0 || count > 64) return false;
    bool found = false;
    uint32_t sane = 0;
    for (uint32_t i = 0; i < count; ++i) {
        float lo[3], hi[3];
        if (!EntryBox(reg, i, lo, hi)) return false;
        if (!SaneBox(lo, hi)) continue;
        ++sane;
        if (!found && px >= lo[0] && px < hi[0] && pz >= lo[2] && pz < hi[2]) out = BuildZoneBox{lo[0], lo[1], lo[2], hi[0], hi[1], hi[2]}, found = true;
    }
    return found && sane * 2 >= count;
}
uint8_t* s_world = nullptr; // the client world the registry was found in, and where
int s_offset = 0;
bool PlayerZone(uint8_t* client, float px, float pz, BuildZoneBox& out) {
    uint8_t* world = GetClientWorld(client);
    if (!world) return false;
    uint8_t* reg = nullptr;
    if (s_world == world && s_offset && Peek(world + s_offset, reg) && ZoneIn(reg, px, pz, out)) return true;
    for (int offset = 0x3000; offset < 0x5000; offset += 8) {
        if (!Peek(world + offset, reg) || reinterpret_cast<uintptr_t>(reg) < 0x10000 || (reinterpret_cast<uintptr_t>(reg) & 7)) continue;
        if (!ZoneIn(reg, px, pz, out)) continue;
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
    uint32_t count = 0;
    if (!Peek(reg + 0x24, count) || count > 64) return false;
    for (uint32_t i = 0; i < count; ++i) {
        float lo[3], hi[3];
        if (!EntryBox(reg, i, lo, hi)) return false;
        if (!SaneBox(lo, hi)) continue; // (an odd entry: never photographed, so it has no photo to keep)
        out.push_back(BuildZoneBox{lo[0], lo[1], lo[2], hi[0], hi[1], hi[2]});
    }
    return true;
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
    const bool ok = hdworld::hdpatch::Remove([&](const hdworld::hdpatch::Patch& q) {
        return std::find(gone.begin(), gone.end(), std::pair<int, int>{static_cast<int>(q.west), static_cast<int>(q.north)}) == gone.end();
    });
    if (g_log) g_log("Base photo: %zu photo(s) of bases that are gone or changed taken off the map%s", gone.size(), ok ? "" : " (the file could not be written)");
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
void NoonTick(uint8_t* client) {
    uint8_t* d = Daytime(client);
    if (!d) return;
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
            const int64_t target = static_cast<int64_t>(g_noon.load() % 24) * kHour; // (12; a dev test may ask for another hour)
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

// The screens that cover the world completely: the World Map and the Skills page (H)
bool Covered(uint8_t* client) { return client && ((client[0x1cd8] == 5 && !halls::MapActive()) || client[0x1cd8] == 10); }

void Restore() {
    using namespace live_view;
    NoonEnd(GetUiClient());
    g_on = false, g_photo = false;
    g_clean = g_kept.clean, g_lights = g_kept.lights, g_shroudOff = g_kept.shroudOff, g_cutAuto = g_kept.cutAuto, g_northUp = g_kept.northUp, g_distChosen = g_kept.distChosen, g_glide = g_kept.glide;
    g_cutMode = g_kept.cutMode, g_cut = g_kept.cut, g_distMax = g_kept.distMax, g_tilt = g_kept.tilt, g_yaw = g_kept.yaw, g_fovWant = g_kept.fovWant, g_dist = g_kept.dist, g_distGoal = g_kept.distGoal;
    g_panX = g_kept.panX, g_panZ = g_kept.panZ;
    g_step = Step::Idle;
}

bool Begin(float playerX, float playerZ, const BuildZoneBox& zone) {
    using namespace live_view;
    g_cx = (zone.minX + zone.maxX) * 0.5f, g_cz = (zone.minZ + zone.maxZ) * 0.5f;
    g_half = std::min(kMaxHalf, std::max(zone.maxX - zone.minX, zone.maxZ - zone.minZ) * 0.5f);
    g_kept = Kept{g_clean, g_lights, g_shroudOff, g_cutAuto, g_northUp, g_distChosen, g_glide, g_on, g_cutMode, g_cut, g_distMax, g_tilt, g_yaw, g_fovWant, g_dist, g_distGoal, g_panX, g_panZ};
    g_liveInputActive = false;
    g_photo = true, g_clean = true, g_lights = false, g_distMax = 2000.0f, g_shroudOff = true;
    g_cutAuto = false, g_cutMode = 0, g_cut = 0.0f, g_northUp = true, g_yaw = 0.0f, g_tilt = 1.5699f;
    g_fov = std::max(2.0f * 0.0174533f, 2.0f * std::atan((g_half + kFeather) / kHeight)); // the zone and a margin fill the picture's height
    g_fovWant = g_fov;
    g_dist = g_distGoal = kHeight, g_distChosen = true;
    g_glide = false, g_floorAnchorOn = false, g_floorFollow = true;
    g_panX = std::max(-kPanMax, std::min(kPanMax, g_cx - playerX)), g_panZ = std::max(-kPanMax, std::min(kPanMax, g_cz - playerZ));
    g_camX = playerX + g_panX, g_camZ = playerZ + g_panZ;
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

// The frame to a patch. Worker thread.
void Build(std::vector<uint16_t> frame, uint32_t w, uint32_t h, float cx, float cz, float half, float camX, float camZ, float fov, float hour) {
    greeneye::Lease lease;
    struct Done {
        ~Done() { g_working = false; }
    } done;
    if (!lease || !w || !h) return;
    // half floats to linear light
    auto unhalf = [](uint16_t v) {
        const uint32_t e = (v >> 10) & 0x1f, m = v & 0x3ff;
        float f = e == 0 ? std::ldexp(static_cast<float>(m), -24) : e == 31 ? 65504.0f : std::ldexp(static_cast<float>(m | 0x400), static_cast<int>(e) - 25);
        return (v & 0x8000) ? 0.0f : f; // (light is never negative)
    };
    std::vector<float> lin(static_cast<size_t>(w) * h * 3);
    std::vector<float> lum(static_cast<size_t>(w) * h);
    for (size_t i = 0; i < static_cast<size_t>(w) * h; ++i) {
        const float r = unhalf(frame[i * 4]), g = unhalf(frame[i * 4 + 1]), b = unhalf(frame[i * 4 + 2]);
        lin[i * 3] = r, lin[i * 3 + 1] = g, lin[i * 3 + 2] = b;
        lum[i] = (r + g + b) / 3.0f;
    }
    // exposure from the frame's middle brightness, then a plain shoulder and the display curve: 0..255
    std::vector<float> sorted = lum;
    std::nth_element(sorted.begin(), sorted.begin() + sorted.size() / 2, sorted.end());
    const float exposure = 0.18f / std::max(sorted[sorted.size() / 2], 1e-6f);
    for (float& v : lin) {
        const float x = v * exposure;
        v = std::pow(x / (1.0f + x), 1.0f / 2.2f) * 255.0f;
    }
    // the zone out of the frame: camera straight down over (camX, camZ), north up, kHeight over the ground
    const float scale = (h * 0.5f) / std::tan(fov * 0.5f) / kHeight; // frame px a metre
    const float kPpm = PatchPpm();
    const int n = static_cast<int>(std::lround(half * 2.0f * kPpm));
    std::vector<float> cut(static_cast<size_t>(n) * n * 3, 0.0f);
    std::vector<uint8_t> have(static_cast<size_t>(n) * n, 0);
    const float box = std::max(1.0f, scale / kPpm); // frame px under one patch px
    for (int v = 0; v < n; ++v) {
        for (int u = 0; u < n; ++u) {
            const float wx = cx - half + (u + 0.5f) / kPpm, wz = cz + half - (v + 0.5f) / kPpm;
            const float fx = w * 0.5f + (wx - camX) * scale, fy = h * 0.5f - (wz - camZ) * scale;
            const int x0 = static_cast<int>(std::floor(fx - box * 0.5f)), x1 = static_cast<int>(std::ceil(fx + box * 0.5f)), y0 = static_cast<int>(std::floor(fy - box * 0.5f)), y1 = static_cast<int>(std::ceil(fy + box * 0.5f));
            if (x0 < 0 || y0 < 0 || x1 > static_cast<int>(w) || y1 > static_cast<int>(h)) continue; // (off the frame: left clear)
            float sum[3] = {0, 0, 0};
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x)
                    for (int c = 0; c < 3; ++c) sum[c] += lin[(static_cast<size_t>(y) * w + x) * 3 + c];
            const float count = static_cast<float>((x1 - x0) * (y1 - y0));
            for (int c = 0; c < 3; ++c) cut[(static_cast<size_t>(v) * n + u) * 3 + c] = sum[c] / count;
            have[static_cast<size_t>(v) * n + u] = 1;
        }
    }
    // its light to the add-on's own picture of the place: per colour, the spread and the middle of 8 px block averages
    std::vector<uint32_t> stock;
    float gain[3] = {1, 1, 1}, offset[3] = {0, 0, 0};
    // Rain or fog between the camera and the ground washes the photo out (the user's map, 2026-12-12: a flat green square,
    // "yikes, what happened?"): every colour then has far less contrast than the stock map. Such a photo is thrown away.
    int hazy = 0;
    if (hdworld::hdpatch::StockPixels(cx - half, cz + half, n, stock)) {
        constexpr int kBlock = 8;
        for (int c = 0; c < 3; ++c) {
            double sa = 0, sa2 = 0, sb = 0, sb2 = 0;
            int blocks = 0;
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
                            a += cut[i * 3 + c], b += (stock[i] >> (8 * c)) & 0xff;
                        }
                    }
                    if (!whole) continue;
                    a /= kBlock * kBlock, b /= kBlock * kBlock;
                    sa += a, sa2 += a * a, sb += b, sb2 += b * b, ++blocks;
                }
            }
            if (blocks < 16) continue;
            const double ma = sa / blocks, mb = sb / blocks, da = std::sqrt(std::max(0.0, sa2 / blocks - ma * ma)), db = std::sqrt(std::max(0.0, sb2 / blocks - mb * mb));
            if (db / std::max(da, 1e-3) > 1.6) ++hazy;
            gain[c] = static_cast<float>(std::clamp(db / std::max(da, 1e-3), 0.6, 1.6));
            offset[c] = static_cast<float>(mb - ma * gain[c]);
        }
    }
    hdworld::hdpatch::Patch p;
    p.west = cx - half, p.north = cz + half, p.ppm = kPpm, p.w = p.h = static_cast<uint32_t>(n), p.hour = hour;
    p.px.resize(static_cast<size_t>(n) * n);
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
            p.px[i] = (alpha << 24) | (c[2] << 16) | (c[1] << 8) | c[0];
        }
    }
    // Noon light or nothing: every noon frame so far needed an exposure of 1.69; one taken 6 s after a world load, with the
    // clock moved from 5:00 to noon before the lighting followed, needed 40.8 and came out as a night shot brightened up
    // (teal and orange glow; the user, 2026-12-12: "did not capture at the right time of day"). Retried later as usual.
    const bool noonLight = exposure > 0.6f && exposure < 5.0f;
    const bool saved = noonLight && hazy < 3 && covered > p.px.size() / 2 && hdworld::hdpatch::Add(std::move(p));
    if (g_log)
        g_log("Base photo: %ux%u frame, exposure %.2f, %.2f frame px a metre, patch %d px, %.0f%% covered, light gain %.2f %.2f %.2f offset %.0f %.0f %.0f: %s", w, h, exposure, scale, n,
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
void Tick(uint8_t* client) {
    if (!client || !UiDrawPassNow()) return;
    Sweep(client);
    const ULONGLONG now = GetTickCount64();
    const bool mapOpen = Covered(client);
    if (!mapOpen) g_mapOpenTick = 0;
    else if (!g_mapOpenTick) g_mapOpenTick = now;
    if (g_step != Step::Idle) {
        if (!mapOpen || !live_view::g_on) { // the map was closed: the game's own camera back at once, no photo
            Restore();
            if (g_log) g_log("Base photo: the map was closed first; nothing taken");
            if (g_testClose.load()) vein_surface::grab::g_askW = 100000, vein_surface::grab::g_askH = 100000, vein_surface::grab::g_ask = 2; // dev: this very frame to hdgrab.bin
            return;
        }
        if (g_noon.load()) NoonTick(client);
        if (g_step == Step::Settling) {
            const float fraction = vein_surface::grab::g_photoFraction.load();
            // Build uses the cropped image height and its original vertical
            // angle. Widen only the game camera to keep metres per pixel.
            if (fraction > 0.f && fraction < 1.f && live_view::g_fovWant == g_fov) {
                live_view::g_fovWant = 2.f * std::atan(std::tan(g_fov*0.5f)/fraction);
                g_stepTick = now;
                if (g_log) g_log("Base photo: fitting full zone into %.1f%% of frame height",fraction*100.f);
            }
        }
        if (g_step == Step::Settling && now - g_stepTick >= kSettleMs) {
            g_seqWas = vein_surface::grab::g_resultSeq.load(), g_failWas = vein_surface::grab::g_failSeq.load();
            vein_surface::grab::g_ask = 3;
            g_step = Step::Waiting, g_stepTick = now;
        } else if (g_step == Step::Waiting) {
            if (vein_surface::grab::g_resultSeq.load() != g_seqWas) {
                std::vector<uint16_t> frame;
                uint32_t w = 0, h = 0;
                {
                    std::lock_guard<std::mutex> lock(vein_surface::grab::g_resultLock);
                    frame.swap(vein_surface::grab::g_result);
                    w = vein_surface::grab::g_resultW, h = vein_surface::grab::g_resultH;
                }
                Restore();
                g_lastShot[{static_cast<int>(g_cx), static_cast<int>(g_cz)}] = now;
                g_working = true;
                std::thread(Build, std::move(frame), w, h, g_cx, g_cz, g_half, g_camX, g_camZ, g_fov, g_hour).detach();
            } else if (vein_surface::grab::g_failSeq.load() != g_failWas || now - g_stepTick >= kGrabWaitMs) {
                Restore();
                g_lastShot[{static_cast<int>(g_cx), static_cast<int>(g_cz)}] = now;
                if (g_log) g_log("Base photo: the frame did not come back; nothing taken");
            }
        }
        return;
    }
    const bool force = g_force.load() != 0;
    if ((!g_auto.load() && !force) || !mapOpen || now - g_mapOpenTick < kMapOpenMs || g_working.load() || live_view::g_on || g_noCamera) return;
    if (!hdworld::g_on.load() || !hdworld::Load() || !hdworld::hdpatch::HaveWorld()) return; // (a photo is kept with its world)
    const float hour = g_noon.load() ? 12.0f : GameHour(client); // (noon is made for the shot)
    float px = 0, pz = 0;
    if (!GetHudPlayerWorldPos(client, px, pz)) return;
    BuildZoneBox z{};
    if (PlayerZone(client, px, pz, z)) {
        if (!force) {
            const float cx = (z.minX + z.maxX) * 0.5f, cz = (z.minZ + z.maxZ) * 0.5f, half = std::min(kMaxHalf, std::max(z.maxX - z.minX, z.maxZ - z.minZ) * 0.5f);
            const int light = LightOf(hour);
            int had = -1; // the light of the photo this zone has (-1: none)
            if (const auto set = hdworld::hdpatch::Current())
                for (const auto& q : *set)
                    if (std::fabs(q.west - (cx - half)) < 1.0f && std::fabs(q.north - (cz + half)) < 1.0f) had = std::max(had, LightOf(q.hour));
            const auto last = g_lastShot.find({static_cast<int>(cx), static_cast<int>(cz)});
            const bool recent = last != g_lastShot.end() && now - last->second < kAgainMs;
            if (light < 2) return; // only at noon (made on this client for the shot, or real with that off): never a dim photo
            if (light < had || (light == had && (light == 0 || recent))) return;
            if (recent && last != g_lastShot.end() && now - last->second < 30000) return; // (never two within half a minute)
        }
        g_force = 0, g_hour = hour;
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
