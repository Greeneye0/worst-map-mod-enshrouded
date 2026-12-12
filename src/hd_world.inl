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
constexpr int kTilePx = 256, kMaxLods = 12, kWorld = 10240;
constexpr size_t kMaxTiles = 220; // ~58 MiB of pixels kept
constexpr int kMaxOnScreen = 48;  // tiles of the chosen detail (the GPU pool's 192 images are shared)

struct LodInfo {
    uint32_t n = 0, across = 0;
    std::vector<uint32_t> table; // per tile: offset, size
};
struct Tile {
    uint64_t imageKey = 0;
    uint64_t lastUse = 0;
    std::vector<uint32_t> rgba;
};
int g_lods = 0;
LodInfo g_lod[kMaxLods];
std::string g_pakPath;
// zones
std::vector<uint8_t> g_runs;                // {u16 count, u8 level} runs, no run crosses a row
std::vector<uint32_t> g_rowAt;              // per row (z ascending): its first run's byte offset
std::vector<float> g_cloudRgb, g_cloudLum;  // the cloud texture: colour, and brightness as deviations
uint64_t g_dataKey = 0;
bool g_tried = false, g_ready = false;
std::atomic<int> g_on{0}, g_flameForce{-1}, g_subLayer{0x81};
int g_flameSeen = -1;

std::mutex g_lock;
std::unordered_map<uint64_t, std::shared_ptr<Tile>> g_tiles;
std::vector<uint64_t> g_queue;
std::set<uint64_t> g_queued, g_failed;
bool g_worker = false;

// strength: the Shroud's share in 5% steps, 20 = all of it (Deshrouded's map slider, below)
uint64_t Pack(int k, int tx, int ty, int flame, int strength) {
    return (static_cast<uint64_t>(strength & 0xff) << 56) | (static_cast<uint64_t>(flame & 0xff) << 48) | (static_cast<uint64_t>(k) << 40) | (static_cast<uint64_t>(ty) << 20) | static_cast<uint64_t>(tx);
}

bool ReadAll(const std::string& path, std::vector<uint8_t>& d, size_t most) {
    HANDLE f = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    DWORD got = 0;
    const bool ok = GetFileSizeEx(f, &size) && size.QuadPart > 8 && static_cast<size_t>(size.QuadPart) <= most &&
                    (d.resize(static_cast<size_t>(size.QuadPart)), true) && ReadFile(f, d.data(), static_cast<DWORD>(d.size()), &got, nullptr) &&
                    got == d.size();
    CloseHandle(f);
    return ok;
}

// Where an add-on file is: beside the mod's own data, else in the mod's folder in the game's greeneye\ folder, else in
// <game>\greeneye\unlock-map-markers\ (where the add-on's zip unpacks). Kiln runs the mod from its Library folder, so
// the pictures a player unzipped into the game folder weren't found there: the setting stayed grayed out (SwampyDan,
// Nexus 515, 2026-12-11).
std::string AddonPath(const char* file) {
    const std::string beside = greeneye::DataPath(file);
    if (GetFileAttributesA(beside.c_str()) != INVALID_FILE_ATTRIBUTES) return beside;
    const std::string saved = greeneye::SavePath(file);
    if (GetFileAttributesA(saved.c_str()) != INVALID_FILE_ATTRIBUTES) return saved;
    wchar_t game[MAX_PATH]{};
    greeneye::GameDir(game, MAX_PATH);
    char dir[MAX_PATH * 3] = "";
    WideCharToMultiByte(CP_ACP, 0, game, -1, dir, sizeof(dir), nullptr, nullptr);
    const std::string unpacked = std::string(dir) + "greeneye\\unlock-map-markers\\" + file;
    return GetFileAttributesA(unpacked.c_str()) != INVALID_FILE_ATTRIBUTES ? unpacked : beside;
}

bool Load() {
    if (g_tried) return g_ready;
    g_tried = true;
    g_pakPath = AddonPath("hdworld.pak");
    // the pack's head: the tile tables
    HANDLE f = CreateFileA(g_pakPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) {
        if (g_log) g_log("HD world: %s not found", g_pakPath.c_str());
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
    ok = ok && ReadAll(AddonPath("hdzones.bin"), z, 64u << 20) && z.size() > 16 && std::memcmp(z.data(), "HDZ1", 4) == 0;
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
    g_dataKey = (static_cast<uint64_t>(size.QuadPart) * 0x9e3779b97f4a7c15ull) ^ (tiles << 17) ^ g_runs.size();
    g_ready = true;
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
constexpr int kNoShroud = 0xfe; // the "Flame level" of tiles painted without Shroud (a tile's key holds the level)
constexpr int kFullShroud = 20; // ShroudStrength(): 5% steps
int g_deshroudedMap = 0;        // byte 12 while on
bool DeshroudedOn() {
    static HANDLE s_map = nullptr;
    static const uint8_t* s_view = nullptr;
    static ULONGLONG s_next = 0;
    static bool s_on = false;
    const ULONGLONG now = GetTickCount64();
    if (now < s_next) return s_on;
    s_next = now + 1000;
    if (!s_view) {
        wchar_t name[64];
        swprintf_s(name, L"Local\\GreeneyeDeshrouded-%lu", GetCurrentProcessId());
        s_map = OpenFileMappingW(FILE_MAP_READ, FALSE, name);
        if (s_map) s_view = static_cast<const uint8_t*>(MapViewOfFile(s_map, FILE_MAP_READ, 0, 0, 16));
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
    if (on != s_on && g_log) g_log("HD world: Deshrouded is %s: the HD map draws %s", on ? "on" : "off", on ? "the Shroud at its map share" : "the Shroud");
    return s_on = on;
}
// The Shroud's share on the HD map, 0..kFullShroud: all of it unless Deshrouded is on, then its map slider
int ShroudStrength() {
    if (g_flameForce.load() >= 0 || !DeshroudedOn()) return kFullShroud;
    return std::clamp((g_deshroudedMap + 2) / 5, 0, kFullShroud);
}
int FlameLevel() {
    const int forced = g_flameForce.load();
    if (forced >= 0) return forced;
    if (DeshroudedOn() && ShroudStrength() == 0) return kNoShroud;
    uint8_t* client = GetUiClient();
    uint16_t level = 0;
    const ptrdiff_t d = FlameOffset();
    if (!client || d < 0 || !ReadU16(client + d, &level) || level > 64) return 1;
    return level;
}

// One row of the zone levels, columns [xa, xb), into out[0 ..)
void ZoneRow(int z, int xa, int xb, uint8_t* out) {
    z = std::clamp(z, 0, kWorld - 1);
    const uint8_t* r = g_runs.data() + g_rowAt[z];
    int x = 0;
    while (x < xb) {
        uint16_t c = 0;
        std::memcpy(&c, r, 2);
        const int a = std::max(x, xa), b = std::min(x + c, xb);
        if (b > a) std::memset(out + (a - xa), r[2], static_cast<size_t>(b - a));
        x += c, r += 3;
    }
}

inline void CloudAt(float u, float v, float* rgb) { // the cloud texture, repeating, smoothed
    u -= std::floor(u / 256.0f) * 256.0f, v -= std::floor(v / 256.0f) * 256.0f;
    const int x0 = static_cast<int>(u) & 255, y0 = static_cast<int>(v) & 255, x1 = (x0 + 1) & 255, y1 = (y0 + 1) & 255;
    const float fx = u - std::floor(u), fy = v - std::floor(v);
    const float* t = g_cloudRgb.data();
    for (int c = 0; c < 3; ++c)
        rgb[c] = (t[(y0 * 256 + x0) * 3 + c] * (1 - fx) + t[(y0 * 256 + x1) * 3 + c] * fx) * (1 - fy) +
                 (t[(y1 * 256 + x0) * 3 + c] * (1 - fx) + t[(y1 * 256 + x1) * 3 + c] * fx) * fy;
}
inline float LumAt(float u, float v) {
    u -= std::floor(u / 256.0f) * 256.0f, v -= std::floor(v / 256.0f) * 256.0f;
    const int x0 = static_cast<int>(u) & 255, y0 = static_cast<int>(v) & 255, x1 = (x0 + 1) & 255, y1 = (y0 + 1) & 255;
    const float fx = u - std::floor(u), fy = v - std::floor(v);
    const float* t = g_cloudLum.data();
    return (t[y0 * 256 + x0] * (1 - fx) + t[y0 * 256 + x1] * fx) * (1 - fy) + (t[y1 * 256 + x0] * (1 - fx) + t[y1 * 256 + x1] * fx) * fy;
}

// The Shroud over a decoded tile (rgba: R,G,B,A bytes; rows north to south). The same maths as
// evidence/hd-world-map/shroud_overlay.py overlay_cloud().
void PaintShroud(std::vector<uint32_t>& rgba, int k, int tx, int ty, int flame, int strength) {
    if (flame == kNoShroud || strength <= 0) return; // Deshrouded is on, its map slider at 0
    const float share = std::min(strength, kFullShroud) / static_cast<float>(kFullShroud);
    const float ppm = static_cast<float>(g_lod[k].n) / kWorld, tileMetres = kTilePx / ppm;
    const float west = tx * tileMetres, north = (ty + 1) * tileMetres;
    const int xa = std::clamp(static_cast<int>(west) - 2, 0, kWorld - 1), xb = std::clamp(static_cast<int>(west + tileMetres) + 3, xa + 1, kWorld);
    std::vector<uint8_t> rows[2] = {std::vector<uint8_t>(static_cast<size_t>(xb - xa)), std::vector<uint8_t>(static_cast<size_t>(xb - xa))};
    int have[2] = {INT_MIN, INT_MIN};
    auto row = [&](int z, int keep) -> const uint8_t* { // the row at z, not overwriting the one holding `keep`
        if (have[0] == z) return rows[0].data();
        if (have[1] == z) return rows[1].data();
        const int slot = have[0] == keep ? 1 : 0;
        ZoneRow(z, xa, xb, rows[slot].data());
        have[slot] = z;
        return rows[slot].data();
    };
    for (int v = 0; v < kTilePx; ++v) {
        const float z = north - (v + 0.5f) / ppm, zf = z - 0.5f;
        const int z0 = static_cast<int>(std::floor(zf));
        const float fz = zf - z0;
        const uint8_t* rowA = row(z0, z0 + 1);
        const uint8_t* rowB = row(z0 + 1, z0);
        for (int u = 0; u < kTilePx; ++u) {
            uint32_t& px = rgba[static_cast<size_t>(v) * kTilePx + u];
            const uint32_t alpha = px >> 24;
            if (!alpha) continue;
            const float x = west + (u + 0.5f) / ppm, xf = x - 0.5f;
            const int x0 = std::clamp(static_cast<int>(std::floor(xf)), xa, xb - 1), x1 = std::min(x0 + 1, xb - 1);
            const float fx = std::clamp(xf - std::floor(xf), 0.0f, 1.0f);
            const uint8_t l00 = rowA[x0 - xa], l10 = rowA[x1 - xa], l01 = rowB[x0 - xa], l11 = rowB[x1 - xa];
            if (!(l00 | l10 | l01 | l11)) continue;
            const float w00 = (1 - fx) * (1 - fz), w10 = fx * (1 - fz), w01 = (1 - fx) * fz, w11 = fx * fz;
            const float m = (l00 ? w00 : 0) + (l10 ? w10 : 0) + (l01 ? w01 : 0) + (l11 ? w11 : 0);
            const float dead = (l00 > flame ? w00 : 0) + (l10 > flame ? w10 : 0) + (l01 > flame ? w01 : 0) + (l11 > flame ? w11 : 0);
            float r = static_cast<float>(px & 0xff), g = static_cast<float>((px >> 8) & 0xff), b = static_cast<float>((px >> 16) & 0xff);
            // the ground greyed (cool), so nothing under the Shroud keeps a colour of its own
            const float grey = (r + g + b) / 3.0f, kg = 0.92f * m * share;
            r += (grey * 0.82f - r) * kg, g += (grey * 0.92f - g) * kg, b += (grey - b) * kg;
            // the cloud: the game's texture twice, 10 m a texel, with finer billows from the same texture
            const float cu = x * 0.1f, cv = z * 0.1f;
            float c1[3], c2[3];
            CloudAt(cu, cv, c1), CloudAt(cu + 25.6f, cv + 38.4f, c2);
            const float puff = std::clamp(0.6f * LumAt(cu * 6.0f + 31.0f, cv * 6.0f + 18.6f) + 0.4f * LumAt(cu * 13.0f + 97.0f, cv * 13.0f + 58.2f), -2.0f, 2.0f);
            const float lift = 0.75f * (1.0f + 0.22f * puff);
            const float cr = (c1[0] + c2[0]) * lift, cg = (c1[1] + c2[1]) * lift, cb = (c1[2] + c2[2]) * lift;
            // deadly: the same cloud, its hue turned to a dusky rose
            const float d = m > 0 ? dead / m : 0.0f;
            const float sr = std::min(255.0f, cr + (cb + 10.0f - cr) * d), sg = std::min(255.0f, cg + (cr * 0.85f - cg) * d),
                        sb = std::min(255.0f, cb + ((cg + cr) * 0.42f + 6.0f - cb) * d);
            const float a = std::clamp(0.56f * m * (0.86f + 0.14f * puff), 0.0f, 0.9f) * share;
            r += (sr - r) * a, g += (sg - g) * a, b += (sb - b) * a;
            px = (alpha << 24) | (static_cast<uint32_t>(std::clamp(b, 0.0f, 255.0f)) << 16) | (static_cast<uint32_t>(std::clamp(g, 0.0f, 255.0f)) << 8) |
                 static_cast<uint32_t>(std::clamp(r, 0.0f, 255.0f));
        }
    }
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

void Worker() {
    greeneye::Lease lease; // a hot reload waits for the tile in hand
    const HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IWICImagingFactory* factory = nullptr;
    HANDLE f = INVALID_HANDLE_VALUE;
    if (lease && SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
        f = CreateFileA(g_pakPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_RANDOM_ACCESS, nullptr);
    std::vector<uint8_t> blob;
    for (;;) {
        uint64_t job = 0;
        {
            std::lock_guard<std::mutex> lock(g_lock);
            if (!lease || !factory || f == INVALID_HANDLE_VALUE || g_queue.empty()) {
                if (!factory || f == INVALID_HANDLE_VALUE) g_queue.clear(), g_queued.clear();
                g_worker = false;
                break;
            }
            job = g_queue.back(); // the newest asked first
            g_queue.pop_back();
        }
        const int strength = static_cast<int>((job >> 56) & 0xff), flame = static_cast<int>((job >> 48) & 0xff), k = static_cast<int>((job >> 40) & 0xff), ty = static_cast<int>((job >> 20) & 0xfffff),
                  tx = static_cast<int>(job & 0xfffff);
        const LodInfo& l = g_lod[k];
        const uint32_t offset = l.table[(static_cast<size_t>(ty) * l.across + tx) * 2], size = l.table[(static_cast<size_t>(ty) * l.across + tx) * 2 + 1];
        auto t = std::make_shared<Tile>();
        bool ok = size > 0 && size < (8u << 20);
        if (ok) {
            blob.resize(size);
            OVERLAPPED at{};
            at.Offset = offset;
            DWORD got = 0;
            ok = ReadFile(f, blob.data(), size, &got, &at) && got == size && Decode(factory, blob, t->rgba);
        }
        if (ok) {
            PaintShroud(t->rgba, k, tx, ty, flame, strength);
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
        }
        std::lock_guard<std::mutex> lock(g_lock);
        g_queued.erase(job);
        if (!ok) {
            g_failed.insert(job);
            continue;
        }
        t->lastUse = GetTickCount64();
        if (g_tiles.size() >= kMaxTiles) {
            auto oldest = g_tiles.begin();
            for (auto it = g_tiles.begin(); it != g_tiles.end(); ++it)
                if (it->second->lastUse < oldest->second->lastUse) oldest = it;
            g_tiles.erase(oldest); // (the coarse base tiles are drawn from every frame, so they are never the oldest)
        }
        g_tiles[job] = std::move(t);
    }
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    if (factory) factory->Release();
    if (SUCCEEDED(init)) CoUninitialize();
}

bool Has(int k, int tx, int ty) {
    const LodInfo& l = g_lod[k];
    return tx >= 0 && ty >= 0 && tx < static_cast<int>(l.across) && ty < static_cast<int>(l.across) && l.table[(static_cast<size_t>(ty) * l.across + tx) * 2 + 1] != 0;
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
    if (g_queued.insert(key).second) g_queue.push_back(key);
    if (!g_worker) {
        g_worker = true;
        std::thread(Worker).detach();
    }
    return nullptr;
}

// The photos over a map view: the screen rect to fill, where the world's north-west corner is on screen, px a metre
void DrawView(void* widgetRaw, float left, float top, float right, float bottom, float originX, float originY, float zoom, float mapWorldH) {
    if (!g_on.load() || !widgetRaw || !hdpool::Available() || !g_drawImageSubUv || !(zoom > 0.0f) || !Load()) return;
    // the world's part on screen (z rises north, the screen's y falls)
    const float wx0 = (left - originX) / zoom, wx1 = (right - originX) / zoom;
    const float wz1 = mapWorldH - (top - originY) / zoom, wz0 = mapWorldH - (bottom - originY) / zoom;
    // the coarsest detail that still has about a pixel for a screen pixel, coarser while too many tiles would show
    int k = 0;
    while (k + 1 < g_lods && static_cast<float>(g_lod[k + 1].n) / kWorld >= zoom * 0.75f) ++k;
    auto range = [&](int lod, int& tx0, int& tx1, int& ty0, int& ty1) {
        const float metres = kTilePx * static_cast<float>(kWorld) / g_lod[lod].n;
        const int across = static_cast<int>(g_lod[lod].across);
        tx0 = std::clamp(static_cast<int>(std::floor(wx0 / metres)), 0, across - 1), tx1 = std::clamp(static_cast<int>(std::floor(wx1 / metres)), 0, across - 1);
        ty0 = std::clamp(static_cast<int>(std::floor(wz0 / metres)), 0, across - 1), ty1 = std::clamp(static_cast<int>(std::floor(wz1 / metres)), 0, across - 1);
        return metres;
    };
    int tx0, tx1, ty0, ty1;
    float tm = range(k, tx0, tx1, ty0, ty1);
    while (k + 1 < g_lods && (tx1 - tx0 + 1) * (ty1 - ty0 + 1) > kMaxOnScreen) tm = range(++k, tx0, tx1, ty0, ty1);
    const int flame = FlameLevel(), strength = ShroudStrength();
    if (flame != g_flameSeen && g_log) g_log("HD world: Flame level %d, detail %d, zoom %.3f px/m", flame, k, zoom);
    g_flameSeen = flame;
    const uint64_t colour = MakePackedColor(0xffffffffu, 1.0f, 1.0f);
    // The base: the two coarsest levels (5 pictures of the whole world) are kept decoded and on the GPU all the time, so a
    // tile that is not ready yet (being decoded, or its upload still in flight) always has a picture under it and the
    // game's own map never shows through while zooming or panning.
    for (int base = std::max(k, g_lods - 2); base < g_lods; ++base)
        for (int by = 0; by < static_cast<int>(g_lod[base].across); ++by)
            for (int bx = 0; bx < static_cast<int>(g_lod[base].across); ++bx)
                if (Has(base, bx, by))
                    if (std::shared_ptr<Tile> t = TileFor(base, bx, by, flame, strength, true)) hdpool::Request(widgetRaw, t->rgba.data(), t->imageKey, 9);
    for (int ty = ty0; ty <= ty1; ++ty)
        for (int tx = tx0; tx <= tx1; ++tx) {
            if (!Has(k, tx, ty)) continue;
            const float sx0 = originX + tx * tm * zoom, sx1 = sx0 + tm * zoom;
            const float sy0 = originY + (mapWorldH - (ty + 1) * tm) * zoom, sy1 = sy0 + tm * zoom;
            const float cx0 = std::max(sx0, left), cx1 = std::min(sx1, right), cy0 = std::max(sy0, top), cy1 = std::min(sy1, bottom);
            if (cx1 <= cx0 || cy1 <= cy0) continue;
            // this tile, or until it is ready (decoded and on the GPU) the nearest coarser one that is (its part over this tile)
            uint32_t id = 0;
            float u0 = 0, v0 = 0, u1 = 1, v1 = 1; // this tile's rect in the picture drawn
            for (int up = 0; !id && k + up < g_lods; ++up) {
                const int ax = tx >> up, ay = ty >> up;
                if (!Has(k + up, ax, ay)) break;
                std::shared_ptr<Tile> t = TileFor(k + up, ax, ay, flame, strength, up == 0 || up == 2 || k + up >= g_lods - 2);
                if (!t) continue;
                id = hdpool::Request(widgetRaw, t->rgba.data(), t->imageKey, 9);
                if (!id) continue;
                const float span = static_cast<float>(1 << up);
                u0 = (tx - (ax << up)) / span, u1 = u0 + 1.0f / span;
                // (rows run north to south, tiles count from the south)
                v1 = 1.0f - (ty - (ay << up)) / span, v0 = v1 - 1.0f / span;
            }
            if (!id) continue;
            const float fu0 = u0 + (u1 - u0) * (cx0 - sx0) / (sx1 - sx0), fu1 = u0 + (u1 - u0) * (cx1 - sx0) / (sx1 - sx0);
            const float fv0 = v0 + (v1 - v0) * (cy0 - sy0) / (sy1 - sy0), fv1 = v0 + (v1 - v0) * (cy1 - sy0) / (sy1 - sy0);
            float rect[4] = {cx0, cy0, cx1 - cx0, cy1 - cy0};
            g_drawImageSubUv(widgetRaw, rect, id, PackXY(fu0, fv0), PackXY(fu1, fv1), colour);
        }
}

// On the World Map
void DrawOnMap(void* widgetRaw, const float* rootRect, uint8_t* mapState) {
    if (!g_on.load() || !widgetRaw || !mapState) return;
    uint8_t* mapView = *reinterpret_cast<uint8_t**>(mapState + 8);
    if (!mapView) return;
    const float zoom = *reinterpret_cast<float*>(mapView + 0x10); // screen px a metre
    float mapWorldH = *reinterpret_cast<float*>(mapView + 0x3c);
    if (mapWorldH <= 100.0f) mapWorldH = 10240.0f;
    const float originX = *reinterpret_cast<float*>(mapView + 0x1c8) + *reinterpret_cast<float*>(mapView + 0x188) -
                          *reinterpret_cast<float*>(mapView + 0x1d0);
    const float originY = *reinterpret_cast<float*>(mapView + 0x1cc) + *reinterpret_cast<float*>(mapView + 0x18c) -
                          *reinterpret_cast<float*>(mapView + 0x1d4);
    DrawView(widgetRaw, rootRect[0], rootRect[1], rootRect[0] + (rootRect[2] > 100.0f ? rootRect[2] : 1920.0f),
             rootRect[1] + (rootRect[3] > 100.0f ? rootRect[3] : 1080.0f), originX, originY, zoom, mapWorldH);
}
} // namespace hdworld
