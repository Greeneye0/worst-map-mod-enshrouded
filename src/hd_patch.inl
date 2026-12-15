// Included in hd_world.inl (namespace hdworld), before Worker().
//
// Base patches (prototype, 2026-12-12): the add-on's photos were shot in an empty world, so a player's bases are not
// on them ("dynamically update the HD map to include updated information around the bases", the user). A patch is a
// newer top-down photo of one area, laid over the stock tiles as they are decoded.
//   <save folder>/hdpatches-<world>.bin, one file a world (<world> is the looted-chest record's name, World_...; before
//   2026-12-13 every world shared hdpatches.bin, so a world without those bases took the other world's photos away; that
//   old file's photos now go to the world whose bases they show, see ClaimLegacy):
//                                "HDP2", u32 count; per patch: f32 west x, f32 north z (metres; the first row is the
//                                north edge), f32 px a metre, u32 width, u32 height, f32 the game's hour when it was
//                                taken ("HDP1": without the hour), then width * height pixels
//                                (bytes R, G, B, A; A = how much of the patch shows there, 0..255: its feathered edge)
// Written by evidence/hd-world-map/base_patch.py for now. The file is looked at once a second; when it changes the
// decoded tiles are dropped and painted again.
namespace hdpatch {

struct Patch {
    float west = 0, north = 0, ppm = 2;
    float hour = -1; // the game's hour when it was taken (-1: not known). base_photo.inl replaces a poorly lit one when it can
    uint32_t w = 0, h = 0;
    std::vector<uint32_t> px; // 0xAABBGGRR, as the tiles
};
using Set = std::vector<Patch>;
std::mutex g_setLock;
std::shared_ptr<const Set> g_set;
uint64_t g_stamp = ~0ull; // the file's size and time when it was last read

std::string g_path;  // this world's file ("": no world known yet: no photos shown, none saved); under g_setLock
std::string g_world; // the world it belongs to (the UI thread)

std::shared_ptr<const Set> Current() {
    std::lock_guard<std::mutex> lock(g_setLock);
    return g_set;
}
bool HaveWorld() {
    std::lock_guard<std::mutex> lock(g_setLock);
    return !g_path.empty();
}
std::string WorldPath(const std::string& world) { return world.empty() ? std::string() : greeneye::SavePath(("hdpatches-" + world + ".bin").c_str()); }
std::string LegacyPath() { return greeneye::SavePath("hdpatches.bin"); }

// A patch file's photos (only those taken at noon: the user, 2026-12-12, "we only want good photos taken at noon. If we
// don't have that then it should be unaltered HD map"; any other one is left out, and gone at the next save)
bool ReadSet(const std::string& path, Set& set) {
    std::vector<uint8_t> d;
    if (!ReadAll(WideHDPath(path), d, 256u << 20) || d.size() < 8 || (std::memcmp(d.data(), "HDP1", 4) != 0 && std::memcmp(d.data(), "HDP2", 4) != 0)) return false;
    const bool withHour = d[3] == '2';
    uint32_t count = 0;
    std::memcpy(&count, d.data() + 4, 4);
    size_t at = 8;
    for (uint32_t i = 0; i < count && at + 24 <= d.size(); ++i) {
        Patch p;
        std::memcpy(&p.west, d.data() + at, 4), std::memcpy(&p.north, d.data() + at + 4, 4), std::memcpy(&p.ppm, d.data() + at + 8, 4);
        std::memcpy(&p.w, d.data() + at + 12, 4), std::memcpy(&p.h, d.data() + at + 16, 4);
        at += 20;
        if (withHour) std::memcpy(&p.hour, d.data() + at, 4), at += 4;
        const uint64_t bytes = static_cast<uint64_t>(p.w) * p.h * 4;
        if (!p.w || !p.h || p.w > 8192 || p.h > 8192 || !(p.ppm > 0.01f) || at + bytes > d.size()) break; // (a file half written: next second)
        p.px.resize(static_cast<size_t>(p.w) * p.h);
        std::memcpy(p.px.data(), d.data() + at, static_cast<size_t>(bytes));
        at += static_cast<size_t>(bytes);
        if (p.hour >= 12.0f && p.hour <= 16.0f) set.push_back(std::move(p));
    }
    return true;
}

// True when the patches changed (the caller drops its decoded tiles). The UI thread, once a second: the file of the
// world now played, read again when it or the world changed.
bool Poll() {
    static ULONGLONG s_next = 0;
    const ULONGLONG now = GetTickCount64();
    if (now < s_next) return false;
    s_next = now + 1000;
    if (g_lootSection != g_world) {
        // One record name straight to another (no world left in between: that clears the name first): the world's young
        // record was found to be an older one's (AdoptOlderLootRecord). Its photos go with it.
        const std::string from = WorldPath(g_world), to = WorldPath(g_lootSection);
        if (!g_world.empty() && !g_lootSection.empty() && GetFileAttributesA(from.c_str()) != INVALID_FILE_ATTRIBUTES && GetFileAttributesA(to.c_str()) == INVALID_FILE_ATTRIBUTES &&
            MoveFileExA(from.c_str(), to.c_str(), 0) && g_log)
            g_log("HD world: base photos of %s now %s's", g_world.c_str(), g_lootSection.c_str());
        g_world = g_lootSection;
        std::lock_guard<std::mutex> lock(g_setLock);
        g_path = to;
        g_stamp = ~0ull - 1; // (read again)
    }
    std::string path;
    {
        std::lock_guard<std::mutex> lock(g_setLock);
        path = g_path;
    }
    WIN32_FILE_ATTRIBUTE_DATA info{};
    uint64_t stamp = 0;
    if (!path.empty() && GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &info))
        stamp = (static_cast<uint64_t>(info.ftLastWriteTime.dwHighDateTime) << 32 | info.ftLastWriteTime.dwLowDateTime) ^ (static_cast<uint64_t>(info.nFileSizeLow) << 40) | 1;
    if (stamp == g_stamp) return false;
    const bool first = g_stamp == ~0ull;
    g_stamp = stamp;
    auto set = std::make_shared<Set>();
    if (stamp) ReadSet(path, *set);
    if (g_log && !path.empty()) g_log("HD world: %zu base patch(es) from %s", set->size(), path.c_str());
    std::lock_guard<std::mutex> lock(g_setLock);
    const bool changed = !first || !set->empty() || (g_set && !g_set->empty());
    g_set = std::move(set);
    return changed;
}

// The patches over a decoded tile (rows north to south), before the Shroud is painted. A tile coarser than the patch
// takes the average of the patch pixels under each of its own.
void Paint(std::vector<uint32_t>& rgba, int k, int tx, int ty) {
    const std::shared_ptr<const Set> set = Current();
    if (!set || set->empty()) return;
    const float ppm = static_cast<float>(g_lod[k].n) / kWorld, tileMetres = kTilePx / ppm;
    const float west = tx * tileMetres, north = (ty + 1) * tileMetres;
    for (const Patch& p : *set) {
        const float east = p.west + p.w / p.ppm, south = p.north - p.h / p.ppm;
        if (p.west >= west + tileMetres || east <= west || south >= north || p.north <= north - tileMetres) continue;
        const float step = p.ppm / ppm; // patch pixels under one tile pixel, along a side
        const int u0 = std::max(0, static_cast<int>(std::floor((p.west - west) * ppm))), u1 = std::min(kTilePx, static_cast<int>(std::ceil((east - west) * ppm)));
        const int v0 = std::max(0, static_cast<int>(std::floor((north - p.north) * ppm))), v1 = std::min(kTilePx, static_cast<int>(std::ceil((north - south) * ppm)));
        for (int v = v0; v < v1; ++v) {
            for (int u = u0; u < u1; ++u) {
                // the tile pixel's square on the patch
                const float fx0 = (west + u / ppm - p.west) * p.ppm, fy0 = (p.north - (north - v / ppm)) * p.ppm;
                int ax = static_cast<int>(std::floor(fx0 + 0.001f)), ay = static_cast<int>(std::floor(fy0 + 0.001f));
                int bx = std::max(ax + 1, static_cast<int>(std::ceil(fx0 + step - 0.001f))), by = std::max(ay + 1, static_cast<int>(std::ceil(fy0 + step - 0.001f)));
                const int span = (bx - ax) * (by - ay);
                ax = std::max(ax, 0), ay = std::max(ay, 0), bx = std::min(bx, static_cast<int>(p.w)), by = std::min(by, static_cast<int>(p.h));
                if (ax >= bx || ay >= by) continue;
                uint32_t r = 0, g = 0, b = 0, a = 0; // colour weighted by the patch's own alpha
                for (int y = ay; y < by; ++y) {
                    const uint32_t* row = p.px.data() + static_cast<size_t>(y) * p.w;
                    for (int x = ax; x < bx; ++x) {
                        const uint32_t c = row[x], ca = c >> 24;
                        r += (c & 0xff) * ca, g += ((c >> 8) & 0xff) * ca, b += ((c >> 16) & 0xff) * ca, a += ca;
                    }
                }
                if (!a) continue;
                const uint32_t show = a / static_cast<uint32_t>(span); // 0..255 (pixels off the patch count as clear)
                r /= a, g /= a, b /= a;
                uint32_t& px = rgba[static_cast<size_t>(v) * kTilePx + u];
                const uint32_t keep = 255 - show;
                const uint32_t pr = px & 0xff, pg = (px >> 8) & 0xff, pb = (px >> 16) & 0xff, pa = px >> 24;
                px = (std::max(pa, show) << 24) | (((pb * keep + b * show) / 255) << 16) | (((pg * keep + g * show) / 255) << 8) | ((pr * keep + r * show) / 255);
            }
        }
    }
}

// The add-on's own picture of a square, n px a side at the finest detail (the pack's lod 0: 2 px a metre, 4 since 2026-12-12), rows north to south; false where
// it has none. For the light match of a new patch. Any thread but the UI's (it reads the pack).
bool StockPixels(float west, float north, int n, std::vector<uint32_t>& out) {
    if (!g_ready || g_lods < 1) return false;
    const LodInfo& l = g_lod[0];
    const float ppm = static_cast<float>(l.n) / kWorld;
    const int x0 = static_cast<int>(west * ppm), y0 = static_cast<int>((kWorld - north) * ppm); // px from the world's west / north edge
    out.assign(static_cast<size_t>(n) * n, 0);
    const HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IWICImagingFactory* factory = nullptr;
    HANDLE f = INVALID_HANDLE_VALUE;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
        f = CreateFileW(g_pakPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_RANDOM_ACCESS, nullptr);
    bool any = false;
    std::vector<uint8_t> blob;
    std::vector<uint32_t> tile;
    for (int tyN = y0 / kTilePx; f != INVALID_HANDLE_VALUE && tyN <= (y0 + n - 1) / kTilePx; ++tyN) {
        for (int tx = x0 / kTilePx; tx <= (x0 + n - 1) / kTilePx; ++tx) {
            const int ty = static_cast<int>(l.across) - 1 - tyN; // (ty 0 = south)
            if (tx < 0 || ty < 0 || tx >= static_cast<int>(l.across) || ty >= static_cast<int>(l.across)) continue;
            const uint32_t offset = l.table[(static_cast<size_t>(ty) * l.across + tx) * 2], size = l.table[(static_cast<size_t>(ty) * l.across + tx) * 2 + 1];
            if (!size || size > (8u << 20)) continue;
            blob.resize(size);
            OVERLAPPED at{};
            at.Offset = offset;
            DWORD got = 0;
            if (!ReadFile(f, blob.data(), size, &got, &at) || got != size || !Decode(factory, blob, tile)) continue;
            const int ax = tx * kTilePx - x0, ay = tyN * kTilePx - y0;
            for (int v = std::max(0, -ay); v < std::min(kTilePx, n - ay); ++v)
                for (int u = std::max(0, -ax); u < std::min(kTilePx, n - ax); ++u) out[static_cast<size_t>(ay + v) * n + ax + u] = tile[static_cast<size_t>(v) * kTilePx + u];
            any = true;
        }
    }
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    if (factory) factory->Release();
    if (SUCCEEDED(init)) CoUninitialize();
    return any;
}

bool WriteTo(const std::string& path, const Set& next) {
    if (path.empty()) return false;
    const std::string tmp = path + ".tmp";
    HANDLE f = CreateFileA(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD n = 0;
    const uint32_t count = static_cast<uint32_t>(next.size());
    bool ok = WriteFile(f, "HDP2", 4, &n, nullptr) && WriteFile(f, &count, 4, &n, nullptr);
    for (const Patch& q : next) {
        ok = ok && WriteFile(f, &q.west, 4, &n, nullptr) && WriteFile(f, &q.north, 4, &n, nullptr) && WriteFile(f, &q.ppm, 4, &n, nullptr) && WriteFile(f, &q.w, 4, &n, nullptr) && WriteFile(f, &q.h, 4, &n, nullptr) &&
             WriteFile(f, &q.hour, 4, &n, nullptr) && WriteFile(f, q.px.data(), static_cast<DWORD>(q.px.size() * 4), &n, nullptr);
    }
    CloseHandle(f);
    return ok && MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
}
// This world's file (false with no world known)
bool Write(const Set& next) {
    std::string path;
    {
        std::lock_guard<std::mutex> lock(g_setLock);
        path = g_path;
    }
    return WriteTo(path, next);
}

// A new patch: takes the place of one at the same spot, the file is written again (Poll then sees it and the tiles are
// painted again). Any thread.
bool Add(Patch&& p) {
    Set next;
    if (const auto now = Current()) next = *now;
    bool placed = false;
    for (Patch& q : next) {
        // the same ground square, whatever its px a metre (a 4 px/m photo replaces a 2 px/m one: both stayed, 2026-12-12)
        if (std::fabs(q.west - p.west) < 1.0f && std::fabs(q.north - p.north) < 1.0f && std::fabs(q.w / q.ppm - p.w / p.ppm) < 1.0f &&
            std::fabs(q.h / q.ppm - p.h / p.ppm) < 1.0f) {
            q = std::move(p), placed = true;
            break;
        }
    }
    if (!placed) next.push_back(std::move(p));
    return Write(next);
}

// The patches a test keeps stay, the file is written again; true when any went. Any thread.
template <typename Keep> bool Remove(Keep keep) {
    const auto now = Current();
    if (!now) return false;
    Set next;
    for (const Patch& q : *now)
        if (keep(q)) next.push_back(q);
    return next.size() != now->size() && Write(next);
}

// The shared file of before 2026-12-13: its photos that show one of this world's bases (the test) move to this world's
// file; the rest stay for the world they belong to, and the old file goes once it is empty. The UI thread (Sweep).
template <typename Mine> void ClaimLegacy(Mine mine) {
    if (!HaveWorld()) return;
    const std::string legacy = LegacyPath();
    if (GetFileAttributesA(legacy.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    Set old, take, keep;
    ReadSet(legacy, old);
    for (Patch& q : old) (mine(q) ? take : keep).push_back(std::move(q));
    if (take.empty() && !keep.empty()) return;
    Set next;
    if (const auto now = Current()) next = *now;
    for (Patch& p : take) {
        bool have = false;
        for (const Patch& q : next)
            if (std::fabs(q.west - p.west) < 1.0f && std::fabs(q.north - p.north) < 1.0f) have = true;
        if (!have) next.push_back(std::move(p));
    }
    if (!take.empty() && !Write(next)) return;
    const bool ok = keep.empty() ? DeleteFileA(legacy.c_str()) != 0 : WriteTo(legacy, keep);
    if (g_log) g_log("HD world: %zu base photo(s) from the shared hdpatches.bin are this world's, %zu left there%s", take.size(), keep.size(), ok ? "" : " (it could not be written)");
}

} // namespace hdpatch
