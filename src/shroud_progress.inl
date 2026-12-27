// The map's "Shroud Root Progress" (rules and the shared block: shroud_progress.h). Included by map_key_panel.cpp before
// hd_world.inl, which paints the HD map's Shroud from Now(); here are the block's reader, the colours over the game's own
// map (no HD pictures) and the roots' pins. The setting is there only while Deshrouded's own is on.
namespace shroud_progress {
using namespace ::shroud_progress; // (the rules)
bool g_show = false; // Settings > World Map; [MinimapV2] ShroudRootProgress
using Shared = std::shared_ptr<const State>;
std::mutex g_lock;
Shared g_state;
Shared Now() { // (any thread)
    std::lock_guard<std::mutex> lock(g_lock);
    return g_state;
}
// Looked at once a second (UI thread)
void Poll() {
    static HANDLE s_map = nullptr;
    static const Block* s_view = nullptr;
    static ULONGLONG s_next = 0;
    static uint32_t s_seen = 0;
    if (const ULONGLONG tick = GetTickCount64(); tick < s_next) return;
    else s_next = tick + 1000;
    if (!s_view) {
        wchar_t name[64];
        swprintf_s(name, L"Local\\GreeneyeDeshroudedRootAreas-%lu", GetCurrentProcessId());
        s_map = OpenFileMappingW(FILE_MAP_READ, FALSE, name);
        if (s_map) s_view = static_cast<const Block*>(MapViewOfFile(s_map, FILE_MAP_READ, 0, 0, sizeof(Block)));
        if (s_map && !s_view) CloseHandle(s_map), s_map = nullptr;
        if (!s_view) return;
    }
    const auto* sequence = reinterpret_cast<const volatile LONG*>(&s_view->sequence);
    const uint32_t before = static_cast<uint32_t>(*sequence);
    if (before == s_seen || before & 1) return;
    auto copy = std::make_unique<Block>();
    MemoryBarrier();
    std::memcpy(copy.get(), s_view, sizeof(Block));
    MemoryBarrier();
    if (static_cast<uint32_t>(*sequence) != before) return; // (written meanwhile: the next look)
    s_seen = before;
    auto state = std::make_shared<State>();
    if (!Read(*copy, *state)) return;
    const Shared was = Now();
    if (was && was->Same(*state)) return;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        g_state = state;
    }
    int gone = 0;
    for (int i = 0; i < state->roots; ++i) gone += state->Gone(i);
    if (g_log) g_log("Shroud Root Progress: Deshrouded has it %s, %d of %d roots destroyed", state->on ? "on" : "off", gone, state->roots);
}
bool Available() { // (UI thread)
    Poll();
    const Shared s = Now();
    return s && s->on;
}
bool Shown() { return g_show && !kHdOnly && !g_vanillaWorldMap && Available(); }

// ---- over the game's own map ----
struct Picture {
    std::vector<uint32_t> rgba;
    uint64_t key = 0; // 0: nothing in it
};
struct Slot {
    Shared of;                          // the state it was painted from
    std::shared_ptr<Picture> now, before; // (before: shown until the new one is on the GPU)
} g_pictures[kAcross * kAcross];
void DrawPlain(void* widget, float left, float top, float right, float bottom, float originX, float originY, float zoom, float mapWorldH) {
    if (!widget || !(zoom > 0.0f) || !hdpool::Available() || !g_drawImageSubUv || !Shown()) return;
    const Shared state = Now();
    const float metres = static_cast<float>(kTilePx * kMetres), side = metres * zoom;
    bool painted = false; // one a frame: about 2 ms
    for (int ty = 0; ty < kAcross; ++ty)
        for (int tx = 0; tx < kAcross; ++tx) {
            const float x0 = originX + tx * side, y0 = originY + (mapWorldH - (ty + 1) * metres) * zoom;
            const float cx0 = std::max(x0, left), cx1 = std::min(x0 + side, right), cy0 = std::max(y0, top), cy1 = std::min(y0 + side, bottom);
            if (cx1 <= cx0 || cy1 <= cy0) continue;
            Slot& s = g_pictures[ty * kAcross + tx];
            if (s.of != state && !painted) {
                painted = true;
                auto p = std::make_shared<Picture>();
                if (PaintTile(*state, tx, ty, p->rgba)) {
                    p->key = 0x6b1f5d9c0a7e3d11ull ^ (static_cast<uint64_t>(ty * kAcross + tx) << 56);
                    for (const uint32_t px : p->rgba) p->key = (p->key ^ px) * 0x100000001b3ull;
                    p->key |= 1;
                }
                if (s.now && s.now->key && s.now->key != p->key) s.before = s.now;
                s.now = p, s.of = state;
            }
            auto image = [&](const std::shared_ptr<Picture>& p) { return p && p->key ? hdpool::Request(widget, p->rgba.data(), p->key, 9, &p) : 0u; };
            uint32_t id = image(s.now);
            if (id || (s.now && !s.now->key)) s.before.reset();
            else id = image(s.before);
            if (!id) continue;
            const float rect[4] = {cx0, cy0, cx1 - cx0, cy1 - cy0};
            g_drawImageSubUv(widget, rect, id, PackXY((cx0 - x0) / side, (cy0 - y0) / side), PackXY((cx1 - x0) / side, (cy1 - y0) / side),
                             MakePackedColor(0xffffffffu, 1.0f, 1.0f));
        }
}

// ---- the roots' pins ----
// The game marks most roots (and the Elixir Wells some are at the bottom of) itself. Each root's pin stands where its
// marker does, and takes its place: green with a check mark when the root is destroyed, red while it stands.
constexpr float kReach = 300.0f; // from a root to its marker (a well's is at its top: up to 282 m; all 76 markers have a
                                 // root of their own as the nearest, 2026-12-26; three more roots have none)
struct Pins : Spots {
    Shared from; // the state they were last looked up for
} g_pins;
void FindMarkers(uint8_t* client, const Shared& state) {
    static ULONGLONG s_next = 0;
    if (const ULONGLONG tick = GetTickCount64(); g_pins.from == state && tick < s_next) return;
    else s_next = tick + 1000;
    g_pins.from = state;
    g_pins.Begin(*state);
    for (const size_t arrayAt : {M.markerArrays[0], M.markerArrays[1], M.markerArrays[2], M.markerArrays[3]}) {
        const uint8_t* base = *reinterpret_cast<uint8_t**>(client + arrayAt);
        const uint64_t count = *reinterpret_cast<uint64_t*>(client + arrayAt + 8);
        if (!base || count == 0 || count > 10000) continue;
        for (uint64_t k = 0; k < count; ++k) {
            const uint8_t* m = base + k * 0xA0; // (its row off: +0x30 is 0, its own type is still known)
            if (NormalizeFilterTypeHash(GetMarkerOrigTypeHash(m)) != kElixirWellRowHash) continue;
            g_pins.Offer(*state, static_cast<float>(*reinterpret_cast<const int32_t*>(m + 0x14)), static_cast<float>(*reinterpret_cast<const int32_t*>(m + 0x24)), kReach);
        }
    }
#ifdef UMM_DEV_BRIDGE
    static float s_at[kMaxRoots][2];
    static int s_looks = 0;
    int moved = 0, marked = 0;
    for (int i = 0; i < state->roots; ++i) moved += s_at[i][0] != g_pins.at[i][0] || s_at[i][1] != g_pins.at[i][1], marked += g_pins.marked[i];
    std::memcpy(s_at, g_pins.at, sizeof(s_at));
    ++s_looks;
    if (g_log && (moved || s_looks % 10 == 0)) g_log("Shroud Root Progress: look %d: %d of %d roots at their marker, %d pins moved", s_looks, marked, state->roots, moved);
#endif
}
// The game's marker m is one of these: the map draws its pin instead
bool Covers(const uint8_t* m) {
    if (!m || !g_pins.from || NormalizeFilterTypeHash(GetMarkerOrigTypeHash(m)) != kElixirWellRowHash) return false;
    const float x = static_cast<float>(*reinterpret_cast<const int32_t*>(m + 0x14)), z = static_cast<float>(*reinterpret_cast<const int32_t*>(m + 0x24));
    for (int i = 0; i < g_pins.from->roots; ++i)
        if (g_pins.marked[i] && g_pins.at[i][0] == x && g_pins.at[i][1] == z) return true;
    return false;
}
// ---- the Shroud of the root under the pointer ----
int g_hover = -1;              // the root whose pin the pointer is on (DrawPinsOnMap)
ULONGLONG g_hoverTick = 0;     // when the map last said so
constexpr float kFadeMs = 140.0f, kVeil = 0.62f;
float g_lit = 0.0f;            // 0..1: how far it is lit
// All of the map but that root's Shroud goes darker, and its edge gets a bright line: under the pins, over the terrain
// and the roads (DrawUnderRing, the map layer)
void DrawLit(void* widget, float left, float top, float right, float bottom, float originX, float originY, float zoom, float mapWorldH) {
    static ULONGLONG s_last = 0;
    static int s_root = -1;
    static Shared s_of;
    static Shape s_shape;
    static smooth_highlight::Batch s_batch;
    const ULONGLONG tick = GetTickCount64();
    const float step = std::min(100.0f, static_cast<float>(tick - s_last)) / kFadeMs;
    s_last = tick;
    const Shared state = Now();
    const int want = state && Shown() && tick - g_hoverTick < 200 ? g_hover : -1;
    if (want >= 0 && (want != s_root || s_of != state)) {
        s_shape = ShapeOf(*state, state->Area(want));
        s_root = want, s_of = state;
    }
    g_lit = std::clamp(g_lit + (want >= 0 ? step : -step), 0.0f, 1.0f);
    if (!widget || !state || !Shown() || !(zoom > 0.0f) || g_lit <= 0.0f || s_root < 0 || s_shape.Empty() || !ui_mesh::Ready()) return;
    const float ease = g_lit * g_lit * (3.0f - 2.0f * g_lit);
    auto& b = s_batch;
    b.vertices.clear(), b.indices.clear();
    auto X = [&](float x) { return originX + x * zoom; };
    auto Y = [&](float z) { return originY + (mapWorldH - z) * zoom; };
    auto room = [&](size_t v, size_t i) { return b.vertices.size() + v <= 60000 && b.indices.size() + i <= 60000; };
    // the veil: round the shape's box, and in the box what isn't its Shroud
    const uint32_t veil = smooth_highlight::Alpha(0x00080604u, kVeil * ease);
    auto rect = [&](float x0, float y0, float x1, float y1) {
        x0 = std::max(x0, left), y0 = std::max(y0, top), x1 = std::min(x1, right), y1 = std::min(y1, bottom);
        if (x1 <= x0 || y1 <= y0 || !room(4, 6)) return;
        const auto at = static_cast<uint16_t>(b.vertices.size());
        b.vertices.push_back({x0, y0, veil}), b.vertices.push_back({x1, y0, veil}), b.vertices.push_back({x1, y1, veil}), b.vertices.push_back({x0, y1, veil});
        for (int i : {0, 1, 2, 0, 2, 3}) b.indices.push_back(static_cast<uint16_t>(at + i));
    };
    const float bx0 = X(s_shape.x0), bx1 = X(s_shape.x1), by0 = Y(s_shape.z1), by1 = Y(s_shape.z0);
    rect(left, top, right, by0), rect(left, by1, right, bottom);
    rect(left, std::max(by0, top), bx0, std::min(by1, bottom)), rect(bx1, std::max(by0, top), right, std::min(by1, bottom));
    for (size_t i = 0; i + 2 < s_shape.outside.size(); i += 3) {
        const P2* p = &s_shape.outside[i];
        const float x[3] = {X(p[0].x), X(p[1].x), X(p[2].x)}, y[3] = {Y(p[0].z), Y(p[1].z), Y(p[2].z)};
        if (std::max({x[0], x[1], x[2]}) < left || std::min({x[0], x[1], x[2]}) > right || std::max({y[0], y[1], y[2]}) < top || std::min({y[0], y[1], y[2]}) > bottom || !room(3, 3)) continue;
        for (int c = 0; c < 3; ++c) b.indices.push_back(static_cast<uint16_t>(b.vertices.size())), b.vertices.push_back({x[c], y[c], veil});
    }
    ui_mesh::Draw(widget, b);
    // the edge: a bright line in the root's colour, soft on both sides
    b.vertices.clear(), b.indices.clear();
    const uint32_t ink = state->Clear(state->Area(s_root)) ? 0x00b8ffb4u : 0x00b4c0ffu; // BBGGRR
    constexpr float kCore = 1.2f, kSoft = 2.2f;
    for (const auto& line : s_shape.lines)
        for (size_t i = 0, j = 1; j < line.size(); i = j, ++j) {
            const float ax = X(line[i].x), ay = Y(line[i].z);
            while (j + 1 < line.size() && std::hypot(X(line[j].x) - ax, Y(line[j].z) - ay) < 4.0f) ++j;
            const float bx = X(line[j].x), by = Y(line[j].z), dx = bx - ax, dy = by - ay, len = std::hypot(dx, dy);
            if (len < 0.01f || std::max(ax, bx) < left - 4.0f || std::min(ax, bx) > right + 4.0f || std::max(ay, by) < top - 4.0f || std::min(ay, by) > bottom + 4.0f || !room(8, 18)) continue;
            const float ux = dx / len, uy = dy / len, ex = ux * kCore * 0.5f, ey = uy * kCore * 0.5f;
            const auto at = static_cast<uint16_t>(b.vertices.size());
            for (const float off : {-kCore - kSoft, -kCore, kCore, kCore + kSoft}) {
                const uint32_t c = smooth_highlight::Alpha(ink, std::fabs(off) > kCore ? 0.0f : 0.95f * ease);
                b.vertices.push_back({ax - ex - uy * off, ay - ey + ux * off, c}), b.vertices.push_back({bx + ex - uy * off, by + ey + ux * off, c});
            }
            for (int q = 0; q < 3; ++q)
                for (int k : {0, 1, 2, 1, 3, 2}) b.indices.push_back(static_cast<uint16_t>(at + q * 2 + k));
        }
    ui_mesh::Draw(widget, b);
}
void DrawPin(void* widget, const void* icon, float cx, float cy, float size, bool cleared, float alpha) {
    auto disc = [&](float d, uint32_t rgba, float a) { DrawAssetRectAbs(widget, kCirclePrimitive, cx - d * 0.5f, cy - d * 0.5f, d, d, rgba, a * alpha); };
    disc(size * 1.5f, 0xff0a0e10u, 0.85f);
    disc(size * 1.36f, 0xffeef4f2u, 0.95f); // (a light ring: the Shroud under it has the same colour)
    disc(size * 1.2f, cleared ? 0xff2c8a24u : 0xff221ec0u, 1.0f); // AABBGGRR
    if (icon) DrawIconRectAbs(widget, icon, cx - size * 0.5f, cy - size * 0.5f, size, size, 0xffffffffu, alpha);
    if (!cleared) return;
    const float check = size * 0.6f, x = cx + size * 0.63f - check * 0.72f, y = cy + size * 0.63f - check * 0.72f;
    DrawAssetRectAbs(widget, kCirclePrimitive, x - 1.0f, y - 1.0f, check + 2.0f, check + 2.0f, 0xff0a0e10u, 0.9f * alpha);
    DrawAssetRectAbs(widget, kCheckmarkPrimitive, x, y, check, check, 0xffffffffu, alpha, 1.12f);
}
void DrawPinsOnMap(void* widget, const float* rootRect, uint8_t* client, uint8_t* mapState, bool haveCursor, float mx, float my) {
    if (!widget || !client || !mapState || halls::MapActive() || !Shown()) return;
    const Shared state = Now();
    FindMarkers(client, state);
    float zoom = 0.0f, originX = 0.0f, originY = 0.0f, mapWorldH = 0.0f;
    if (!LevelMapView(mapState, zoom, originX, originY, mapWorldH)) return;
    const float left = rootRect[0], top = rootRect[1] + 114.0f;
    const float right = left + (rootRect[2] > 100.0f ? rootRect[2] : 1920.0f), bottom = rootRect[1] + (rootRect[3] > 100.0f ? rootRect[3] : 1080.0f);
    const float size = std::clamp(18.0f + zoom * 4.0f, 18.0f, 27.0f);
    const void* icon = GetIconRefForType(client, kElixirWellRowHash);
    int hovered = -1;
    float hoverD = size * size * 0.6f, hx = 0.0f, hy = 0.0f;
    const bool lit = g_hover >= 0 && state->Shows(g_hover) && GetTickCount64() - g_hoverTick < 200;
    for (int i = 0; i < state->roots; ++i) {
        const float x = g_pins.at[i][0], z = g_pins.at[i][1];
        if (RegionHidesAt(x, z)) continue;
        float nudgeX = 0.0f, nudgeZ = 0.0f;
        MarkerNudgeAt(x, z, nudgeX, nudgeZ);
        const float sx = originX + (x + nudgeX) * zoom, sy = originY + (mapWorldH - (z + nudgeZ)) * zoom;
        if (sx < left - size || sx > right + size || sy < top || sy > bottom + size) continue;
        DrawPin(widget, icon, sx, sy, size, state->Gone(i), OutsideFocusedRegion(x, z) ? 0.3f : lit && state->Area(i) != state->Area(g_hover) ? 0.45f : 1.0f);
        const float dx = mx - sx, dy = my - sy, d = dx * dx + dy * dy;
        if (haveCursor && d < hoverD) hoverD = d, hovered = i, hx = sx, hy = sy;
    }
    if (hovered >= 0 && hovered != g_hover) {
        int destroyed = 0;
        const int needs = state->Needs(hovered, destroyed);
        char text[200];
        std::snprintf(text, sizeof(text), umm_lang::T(umm_lang::Str::RootsSharedFmt), destroyed, needs);
        if (!state->Shows(hovered)) ShowMapNotice(umm_lang::T(umm_lang::Str::RootNoShroud));
        else if (destroyed < needs && needs > 1) ShowMapNotice(text);
    }
    g_hover = hovered, g_hoverTick = GetTickCount64();
    if (hovered >= 0 && !g_pins.marked[hovered]) DrawMapHoverTitle(hx, hy, umm_lang::T(umm_lang::Str::ElixirWell)); // (a marked one: the game names it)
}
void DrawPinsOnMinimap(void* widget, uint8_t* client, float vcx, float vcy, float playerX, float playerZ, float radiusMeters, float pxPerMeterX,
                       float pxPerMeterY, float scale) {
    if (!widget || !client || !Shown()) return;
    const Shared state = Now();
    FindMarkers(client, state);
    const void* icon = GetIconRefForType(client, kElixirWellRowHash);
    for (int i = 0; i < state->roots; ++i) {
        float dx = g_pins.at[i][0] - playerX, dz = g_pins.at[i][1] - playerZ;
        MmRotate(dx, dz);
        if (std::max(std::abs(dx), std::abs(dz)) > radiusMeters * 0.95f) continue;
        DrawPin(widget, icon, vcx + dx * pxPerMeterX, vcy - dz * pxPerMeterY, 16.0f * scale, state->Gone(i), 1.0f);
    }
}
} // namespace shroud_progress
