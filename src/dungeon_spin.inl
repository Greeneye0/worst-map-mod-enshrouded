// The spin view (the user, 2026-11-25: full detail from above as the default, "but I want to be able to spin the dungeon
// around and look at it from angles"; then "finish this feature for all the dungeons").
//
// Drawn by the graphics card as real triangles (ui_mesh: the game's own UI mesh path, as the map desk's compass),
// textured with the dungeon's picture from above (the flat map's own drawing, DetailPixel). Turning, tilting, moving
// and zooming only move corners, every frame, at the game's own frame rate. (The first build painted a new picture for
// every angle and sent it through the image pool: ~10 pictures a second however quick the painting.)
//
// A dungeon floor is areas of 256 m (DetailSet, halls.inl). The area the view's middle is over is drawn in full: its
// picture at 8 px a metre (64 pool tiles of 32 m, made and sent when it becomes the middle one), its blocks as fine as
// the triangle budget allows. The areas round it (within 1.5 areas) are drawn coarse: a picture of 2 px a metre (4
// tiles) and blocks of 8 m, so the dungeon goes on past the middle area's edge; an area that becomes the middle one
// shows its coarse picture until the fine one is up.
//
// The model: an area in blocks (0.5, 1, 2, 4 or 8 m). A block's top is a quad whose corners take the mean height of
// the blocks round the corner that are one surface with it (side by side within 0.75 m a 0.5 m block, or joined
// through a third), so ground and stairs run on smoothly and a wall or a drop is a clean break. At a break, and at the
// dungeon's edge, the higher block gets a side face down to the lower one or, over empty space, a cliff 10 m down that
// fades out. Side faces take the ground's picture at their foot, darker, and darker by the side they face (the light
// is from the north-west).
//
// The UI has no depth buffer, so everything is sent far to near (a height field seen from above without perspective:
// what is nearer along the ground can only cover what is farther): areas, tiles, then blocks, in the order the view
// direction gives; each block's top, then its faces toward the viewer. Triangles are cut to the view's box by hand.
//
// The game's UI buffers overflow past some triangle count and the game crashes (they don't refuse: memory
// ui-mesh-triangle-limit; 57,000 a frame drew fine, 300,000 crashed): a budget of 60,000 a frame, the block size
// chosen to stay under it and the sending stopped at it whatever happens.
// Included by halls.inl, inside namespace halls.
namespace spin {

struct Camera {
    float yaw = 0.0f;      // 0: north is up; turning right (clockwise seen from above) as it grows
    float pitch = 0.96f;   // from level: 1.5708 straight down
    float scale = 4.0f;    // root units a metre
    float tx = 0.0f, tz = 0.0f, h0 = 0.0f; // the spot (and height) at the middle of the view
    bool operator==(const Camera& o) const {
        return yaw == o.yaw && pitch == o.pitch && scale == o.scale && tx == o.tx && tz == o.tz && h0 == o.h0;
    }
};
bool g_on = false;
bool g_viewKept = false; // the camera holds a turn, tilt and zoom to come back to (Enter)
bool g_ownQuery = false;
Camera g_cam;
std::shared_ptr<const DetailSet> g_set;

constexpr int kTileCells = 64;    // columns (0.5 m) a fine picture tile: 32 m, 256 px at 8 px a metre
constexpr int kCoarseCells = 256; // a coarse picture tile: 128 m, 256 px at 2 px a metre
constexpr int kLods = 5;          // blocks of 1, 2, 4, 8, 16 columns
constexpr int kTriBudget = 60000;
// An area in blocks of one size
struct Lod {
    int n = 1, bw = 0, bh = 0;     // columns a block; blocks across and down (row 0 south)
    std::vector<uint8_t> solid;    // 0 empty space
    std::vector<uint16_t> h;       // a block's height (1/16 m over yBase): its highest column
    std::vector<uint16_t> c;       // its top's corners, 4 a block: (x0,z0) (x1,z0) (x0,z1) (x1,z1)
    std::vector<int> tileSolid;    // solid blocks in each fine picture tile [tz * tilesX + tx]
    int Tol() const { return std::min(48, 12 * n); }
    bool Joined(size_t a, size_t b) const {
        return solid[a] && solid[b] && std::abs(static_cast<int>(h[a]) - static_cast<int>(h[b])) <= Tol();
    }
};
// A corner of a quad in the world (not yet on screen), with its place in its region's picture and its shade
struct WorldVtx {
    float wx, wy, wz, u, v;
    uint32_t colour;
};
struct Model {
    // A region's quads for a view quadrant, four corners each, in the order they are sent: worked out the first frame
    // the region is seen from that side and only put on screen (Project) every frame after. Going through the blocks,
    // their runs and their faces again each frame the view turned or moved was 1.6 of the 2.8 ms a frame the heaviest
    // view took in motion, whatever its triangles (2026-11-26). Only the UI thread reads and writes it.
    mutable std::map<uint64_t, std::vector<WorldVtx>> quads;
    std::shared_ptr<const Detail> det;
    int tilesX = 0, tilesZ = 0;     // fine picture tiles
    int coarseX = 0, coarseZ = 0;   // coarse ones
    std::vector<std::vector<uint32_t>> coarse; // [cz * coarseX + cx], tile row 0 south; a picture's row 0 its north edge
    Lod lod[kLods];
};
// The fine picture of the area the view's middle is over
struct Fine {
    std::shared_ptr<const Model> of;
    std::vector<std::vector<uint32_t>> tiles; // [tz * tilesX + tx]
};
std::mutex g_lock;
std::map<int, std::shared_ptr<const Model>> g_models; // by area
std::shared_ptr<const Fine> g_fine;
std::atomic<bool> g_building{false}; // the middle area's fine pictures are being painted
// The areas whose models are being made (under g_lock), up to four side by side: one at a time, the islands' eight
// areas took 0.6 s to come up (2026-11-26). g_modelEpoch counts the view's changes of floor: a model made for the
// floor before is dropped, not put among the new floor's.
std::map<int, int> g_modelPending;
uint32_t g_modelEpoch = 0;

void BuildLod(const Detail& d, int n, Lod& l) {
    const int mw = d.w, mh = d.h;
    l.n = n, l.bw = (mw + n - 1) / n, l.bh = (mh + n - 1) / n;
    const size_t blocks = static_cast<size_t>(l.bw) * l.bh;
    l.solid.assign(blocks, 0), l.h.assign(blocks, 0), l.c.assign(blocks * 4, 0);
    const int q = n >= 4 ? 8 : n >= 2 ? 4 : 1; // heights to this many 1/16 m
    for (int bz = 0; bz < l.bh; ++bz)
        for (int bx = 0; bx < l.bw; ++bx) {
            int top = -1;
            for (int z = bz * n; z < std::min(mh, (bz + 1) * n); ++z)
                for (int x = bx * n; x < std::min(mw, (bx + 1) * n); ++x) {
                    const size_t at = static_cast<size_t>(z) * mw + x;
                    if (d.mat[at] && d.flags[at] != 2) top = std::max(top, static_cast<int>(d.height[at]));
                }
            const size_t b = static_cast<size_t>(bz) * l.bw + bx;
            // (blocks of 1 m and more: their heights, and their corners' below, to a quarter or half of a metre: a
            // pixel at most at the zooms they are drawn at. Measured: 85% of a view's triangles are tops, and only a
            // third of the blocks stood exactly as high as the next one, the ground being uneven by centimetres.
            // Rounded, ground level to a hand's width is level, and a quarter of the tops go out joined with their
            // neighbours as one quad a run (the top's run in Draw); the corners are shared, so no gap opens)
            if (top > 0 && q > 1) top = (top + q / 2) / q * q;
            l.solid[b] = top >= 0, l.h[b] = static_cast<uint16_t>(std::max(0, top));
        }
    for (int cz = 0; cz <= l.bh; ++cz)
        for (int cx = 0; cx <= l.bw; ++cx) {
            // The (up to four) blocks round this corner, in groups: blocks side by side that are joined are one surface,
            // and so are blocks joined through a third. Every block of a group takes the group's mean height here, so
            // one surface's blocks always agree on a shared corner (each block's own mean differed between neighbours
            // on a slope: the corners pulled apart and the background showed through as black stars, 2026-11-25).
            size_t at[4]{};
            bool has[4]{};
            int group[4] = {0, 1, 2, 3};
            for (int k = 0; k < 4; ++k) {
                const int bx = cx - 1 + (k & 1), bz = cz - 1 + (k >> 1);
                if (bx < 0 || bz < 0 || bx >= l.bw || bz >= l.bh) continue;
                at[k] = static_cast<size_t>(bz) * l.bw + bx;
                has[k] = l.solid[at[k]] != 0;
            }
            for (int pass = 0; pass < 3; ++pass)
                for (int k = 0; k < 4; ++k)
                    for (const int j : {k ^ 1, k ^ 2}) // (the two blocks beside it)
                        if (has[k] && has[j] && l.Joined(at[k], at[j])) group[k] = group[j] = std::min(group[k], group[j]);
            for (int k = 0; k < 4; ++k) {
                if (!has[k]) continue;
                int sum = 0, among = 0;
                for (int j = 0; j < 4; ++j)
                    if (has[j] && group[j] == group[k]) sum += l.h[at[j]], ++among;
                // (the block's corner at this grid corner: (1 - k & 1, 1 - k >> 1) of its own four)
                l.c[at[k] * 4 + (1 - (k & 1)) + 2 * (1 - (k >> 1))] = static_cast<uint16_t>((sum / among + q / 2) / q * q);
            }
        }
}

#ifdef UMM_DEV_BRIDGE
// dev (map op "spinskin <file>" / "spinskin off"): a photo skin for the 3D view. A north-up, straight-down picture of
// some ground (made outside the game from captures of the game itself: evidence\real-look-map-mockup, ortho.py and
// skin_export.py) that the picture tiles take their colours from where it has any, in place of the baked materials'.
// File: "SKN1", i32 w, h, f32 x0 (its west edge, m), zNorth (its north edge), ppm (pixels a metre), then w * h pixels
// 0xAABBGGRR, rows north first, alpha 0 where it has nothing. Never run in the game yet (written 2026-11-26 with the
// game down): untested.
struct Skin {
    int w = 0, h = 0;
    float x0 = 0.0f, zNorth = 0.0f, ppm = 1.0f;
    std::vector<uint32_t> px;
};
std::atomic<const Skin*> g_skin{nullptr}; // (a skin set is never freed: a painter on another thread may hold it)
bool SkinPixel(float wx, float wz, uint32_t& c) {
    const Skin* s = g_skin.load();
    if (!s) return false;
    const int i = static_cast<int>(std::floor((wx - s->x0) * s->ppm)), j = static_cast<int>(std::floor((s->zNorth - wz) * s->ppm));
    if (i < 0 || j < 0 || i >= s->w || j >= s->h) return false;
    const uint32_t v = s->px[static_cast<size_t>(j) * s->w + i];
    if ((v >> 24) == 0) return false;
    c = v | 0xff000000u;
    return true;
}
#endif
// A picture tile of an area: 256 px over `cells` columns from (tx, tz) (tiles counted from the area's south-west), row 0
// its north edge
void PaintTile(const Detail& d, int tx, int tz, int cells, std::vector<uint32_t>& px) {
    const float span = cells * 0.5f, ppm = kTilePx / span;
    px.assign(static_cast<size_t>(kTilePx) * kTilePx, 0u);
    for (int j = 0; j < kTilePx; ++j)
        for (int i = 0; i < kTilePx; ++i) {
            const float wx = d.x0 + tx * span + (i + 0.5f) / ppm, wz = d.z0 + (tz + 1) * span - (j + 0.5f) / ppm;
            uint32_t c = 0;
            DetailPixel(d, wx, wz, ppm, c);
#ifdef UMM_DEV_BRIDGE
            if (c) SkinPixel(wx, wz, c); // (dev: the photo skin's colour where there is ground and the skin has it)
#endif
            px[static_cast<size_t>(j) * kTilePx + i] = c ? c : 0xff3a3634u; // (off the dungeon: a cliff's grey)
        }
}

// Runs job(i) for i in [0, count) on several threads (the pictures' painting: each tile is its own work). The view came
// up sharp only after one thread had painted every tile of the area, empty ones too: 100 tiles of 256 x 256, seconds
// of coarse picture after every move into a new area (2026-11-26).
template <class Job>
void InParallel(size_t count, Job job) {
    const unsigned hw = std::thread::hardware_concurrency();
    const size_t n = std::min<size_t>(count, std::max(1u, std::min(8u, hw > 3 ? hw - 2 : 1u)));
    std::atomic<size_t> next{0};
    const auto work = [&] {
        for (size_t i = next.fetch_add(1); i < count; i = next.fetch_add(1)) job(i);
    };
    std::vector<std::thread> threads;
    for (size_t t = 1; t < n; ++t) threads.emplace_back(work);
    work();
    for (auto& t : threads) t.join();
}

void BuildModel(std::shared_ptr<const DetailSet> set, int area, uint32_t epoch) {
    greeneye::Lease lease;
    std::shared_ptr<const Detail> det = lease ? set->Get(area) : nullptr;
    if (!det) {
        std::lock_guard<std::mutex> lock(g_lock);
        if (epoch == g_modelEpoch) {
            if (lease) g_models[area] = nullptr; // (unreadable: not asked again)
            g_modelPending.erase(area);
        }
        return;
    }
    const Detail& d = *det;
    const uint64_t t0 = GetTickCount64();
    auto m = std::make_shared<Model>();
    m->det = det;
    m->tilesX = (d.w + kTileCells - 1) / kTileCells, m->tilesZ = (d.h + kTileCells - 1) / kTileCells;
    m->coarseX = (d.w + kCoarseCells - 1) / kCoarseCells, m->coarseZ = (d.h + kCoarseCells - 1) / kCoarseCells;
    m->coarse.resize(static_cast<size_t>(m->coarseX) * m->coarseZ);
    InParallel(kLods, [&](size_t li) {
        const int i = static_cast<int>(li);
        Lod& l = m->lod[i];
        BuildLod(d, 1 << i, l);
        const int per = std::max(1, kTileCells / l.n);
        l.tileSolid.assign(static_cast<size_t>(m->tilesX) * m->tilesZ, 0);
        for (int bz = 0; bz < l.bh; ++bz)
            for (int bx = 0; bx < l.bw; ++bx)
                if (l.solid[static_cast<size_t>(bz) * l.bw + bx])
                    ++l.tileSolid[static_cast<size_t>(std::min(m->tilesZ - 1, bz / per)) * m->tilesX + std::min(m->tilesX - 1, bx / per)];
    });
    // (a picture only where there is ground to wear it: a tile without a solid block is never drawn, and stays empty)
    InParallel(m->coarse.size(), [&](size_t i) {
        const int tx = static_cast<int>(i) % m->coarseX, tz = static_cast<int>(i) / m->coarseX;
        const int per = kCoarseCells / kTileCells;
        bool any = false;
        for (int fz = tz * per; fz < std::min(m->tilesZ, (tz + 1) * per) && !any; ++fz)
            for (int fx = tx * per; fx < std::min(m->tilesX, (tx + 1) * per) && !any; ++fx)
                any = m->lod[0].tileSolid[static_cast<size_t>(fz) * m->tilesX + fx] > 0;
        if (any) PaintTile(d, tx, tz, kCoarseCells, m->coarse[i]);
    });
    if (g_log) g_log("Dev: spin view: model of area %d: %d x %d columns in %llu ms", area, d.w, d.h, GetTickCount64() - t0);
    std::lock_guard<std::mutex> lock(g_lock);
    if (epoch == g_modelEpoch) {
        g_models[area] = m;
        g_modelPending.erase(area);
    }
}
void BuildFine(std::shared_ptr<const Model> model, uint32_t epoch) {
    greeneye::Lease lease;
    if (lease) {
        const uint64_t t0 = GetTickCount64();
        auto f = std::make_shared<Fine>();
        f->of = model;
        f->tiles.resize(static_cast<size_t>(model->tilesX) * model->tilesZ);
        InParallel(f->tiles.size(), [&](size_t i) {
            if (model->lod[0].tileSolid[i] > 0) // (as the coarse ones: only where there is ground)
                PaintTile(*model->det, static_cast<int>(i) % model->tilesX, static_cast<int>(i) / model->tilesX, kTileCells, f->tiles[i]);
        });
        if (g_log) g_log("Dev: spin view: fine pictures of an area: %zu tiles in %llu ms", f->tiles.size(), GetTickCount64() - t0);
        std::lock_guard<std::mutex> lock(g_lock);
        if (epoch == g_modelEpoch) g_fine = f;
    }
    g_building = false;
}

// The draw list's sort key for a scope (as MapPinsKey, map_key_panel.cpp; kept apart from it, the two nest): the view
// and its pins draw over the map under them and under the mod's panel and buttons (the overlay's 0x1680)
struct DrawKey {
    void* uiCtx = nullptr;
    void* drawList = nullptr;
    uint16_t saved = 0, savedDl = 0;
    DrawKey(void* widgetRaw, uint16_t key) {
        uiCtx = widgetRaw ? *reinterpret_cast<void**>(widgetRaw) : nullptr;
        if (!uiCtx || !g_getUiDrawList) {
            uiCtx = nullptr;
            return;
        }
        drawList = g_getUiDrawList(uiCtx);
        saved = *reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(uiCtx) + 0x6ce8);
        *reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(uiCtx) + 0x6ce8) = key;
        if (drawList) {
            savedDl = *reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(drawList) + 0x35214);
            *reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(drawList) + 0x35214) = key;
        }
    }
    ~DrawKey() {
        if (!uiCtx) return;
        *reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(uiCtx) + 0x6ce8) = saved;
        if (drawList) *reinterpret_cast<uint16_t*>(static_cast<uint8_t*>(drawList) + 0x35214) = savedDl;
    }
};
constexpr uint16_t kPictureKey = 0x1600, kPinsKey = 0x1640;

// Screen <- world (root units)
struct View {
    float rx, rz, fx, fz, sinP, cosP, s, cx, cy;
    Camera c;
    View(const Camera& cam, float left, float top, float right, float bottom) : c(cam) {
        rx = std::cos(cam.yaw), rz = -std::sin(cam.yaw);
        fx = std::sin(cam.yaw), fz = std::cos(cam.yaw);
        sinP = std::sin(cam.pitch), cosP = std::cos(cam.pitch);
        s = cam.scale, cx = (left + right) * 0.5f, cy = (top + bottom) * 0.5f;
    }
    void Project(float x, float y, float z, float& sx, float& sy) const {
        const float dx = x - c.tx, dz = z - c.tz;
        sx = cx + s * (dx * rx + dz * rz);
        sy = cy - s * ((dx * fx + dz * fz) * sinP + (y - c.h0) * cosP);
    }
};

// A column's drawn surface (false: empty space, or no area there): its height, and whether it is a wall's cut top.
// On the UI thread.
bool Column(float x, float z, float& y, bool* wall = nullptr) {
    static std::shared_ptr<const Detail> last;
    static const DetailSet* lastSet = nullptr;
    if (!g_set) return false;
    if (lastSet != g_set.get()) last.reset(), lastSet = g_set.get();
    if (!last || !last->Holds(x, z)) {
        const int a = g_set->AreaAt(x, z);
        if (a < 0) return false;
        last = g_set->Get(a);
        if (!last) return false;
    }
    const Detail& d = *last;
    const int cx = static_cast<int>((x - d.x0) * 2.0f), cz = static_cast<int>((z - d.z0) * 2.0f);
    if (cx < 0 || cz < 0 || cx >= d.w || cz >= d.h) return false;
    const size_t at = static_cast<size_t>(cz) * d.w + cx;
    if (!d.mat[at] || d.flags[at] == 2) return false;
    y = d.yBase + d.height[at] / 16.0f;
    if (wall) *wall = (d.flags[at] & 1) != 0;
    return true;
}

// A spot is on one of the floor's areas (its pins belong to the view)
bool Covers(float x, float z) { return g_set && g_set->AreaAt(x, z) >= 0; }

void Enter(float px, float py, float pz) {
    g_set = MapDetails();
    if (!g_set || g_set->areas.empty()) {
        g_set.reset();
        g_on = false;
        return;
    }
    // Another level of the same dungeon while the view is up (the floor buttons): the view stays as it is turned, zoomed
    // and placed, over the new level's ground
    static int s_dungeon = -1;
    const bool keep = g_on && s_dungeon == g_mapDungeon;
    // Back from the flat map: the view as it was last turned, tilted and zoomed ("I'd like the 3d view to remember the
    // last zoom and angle, so if I toggle between the two I don't have to keep resetting it", the user, 2026-11-26),
    // and where it was too on the same floor of the same dungeon. ResetView puts it back as it starts.
    static int s_floor = -2, s_level = -1;
    const bool again = !g_on && g_viewKept && s_dungeon == g_mapDungeon && s_floor == g_mapFloor && s_level == g_mapLevel;
    const Camera old = g_cam;
    s_dungeon = g_mapDungeon, s_floor = g_mapFloor, s_level = g_mapLevel;
    g_on = true;
    g_cam = Camera{};
    if (g_viewKept) g_cam.yaw = old.yaw, g_cam.pitch = old.pitch, g_cam.scale = old.scale;
    g_viewKept = true;
    float y = py;
    if (keep || again) {
        g_cam = old;
        g_cam.tx = std::max(g_set->minX, std::min(g_set->maxX, old.tx)), g_cam.tz = std::max(g_set->minZ, std::min(g_set->maxZ, old.tz));
        g_cam.h0 = Column(g_cam.tx, g_cam.tz, y) ? y : g_mapPy;
    } else if (Column(px, pz, y) && std::fabs(y - py) < 12.0f) g_cam.tx = px, g_cam.tz = pz, g_cam.h0 = y;
    else {
        // (not standing on it: the walkable floor nearest the middle of the area nearest the dungeon's own middle)
        const float mx = (g_set->minX + g_set->maxX) * 0.5f, mz = (g_set->minZ + g_set->maxZ) * 0.5f;
        int pick = 0;
        float nearD2 = 1e18f;
        for (size_t i = 0; i < g_set->areas.size(); ++i) {
            const auto& a = *g_set->areas[i];
            const float dx = a.x0 + a.w * 0.25f - mx, dz = a.z0 + a.h * 0.25f - mz;
            if (dx * dx + dz * dz < nearD2) nearD2 = dx * dx + dz * dz, pick = static_cast<int>(i);
        }
        const auto& a = *g_set->areas[pick];
        g_cam.tx = a.x0 + a.w * 0.25f, g_cam.tz = a.z0 + a.h * 0.25f, g_cam.h0 = g_mapPy;
        float best = 1e9f;
        if (const auto d = g_set->Get(pick)) {
            // (the middle of its floor, not of the area: a spire is 70 m in a corner of its 256 m)
            double sumX = 0.0, sumZ = 0.0;
            int count = 0;
            for (int z = 0; z < d->h; z += 4)
                for (int x = 0; x < d->w; x += 4) {
                    const size_t at = static_cast<size_t>(z) * d->w + x;
                    if (d->mat[at] && d->flags[at] == 0) sumX += x, sumZ += z, ++count;
                }
            const float midX = count ? static_cast<float>(sumX / count) : d->w * 0.5f, midZ = count ? static_cast<float>(sumZ / count) : d->h * 0.5f;
            for (int z = 0; z < d->h; z += 4)
                for (int x = 0; x < d->w; x += 4) {
                    const size_t at = static_cast<size_t>(z) * d->w + x;
                    if (!d->mat[at] || d->flags[at] != 0) continue;
                    const float dd = std::fabs(x - midX) + std::fabs(z - midZ);
                    if (dd < best) best = dd, g_cam.tx = d->x0 + x * 0.5f, g_cam.tz = d->z0 + z * 0.5f, g_cam.h0 = d->yBase + d->height[at] / 16.0f;
                }
        }
    }
    std::lock_guard<std::mutex> lock(g_lock);
    g_models.clear();
    g_fine.reset();
    g_modelPending.clear();
    ++g_modelEpoch;
}
void Leave() { g_on = false; }
#ifdef UMM_DEV_BRIDGE
// dev: the photo skin read from a file (or taken off with an empty path), and the view's pictures made again
bool SetSkin(const char* path) {
    const Skin* next = nullptr;
    if (path && *path) {
        FILE* f = nullptr;
        if (fopen_s(&f, path, "rb") != 0 || !f) return false;
        char magic[4]{};
        auto* s = new Skin();
        bool ok = std::fread(magic, 1, 4, f) == 4 && std::memcmp(magic, "SKN1", 4) == 0 && std::fread(&s->w, 4, 1, f) == 1 && std::fread(&s->h, 4, 1, f) == 1 &&
                  std::fread(&s->x0, 4, 1, f) == 1 && std::fread(&s->zNorth, 4, 1, f) == 1 && std::fread(&s->ppm, 4, 1, f) == 1 && s->w > 0 && s->h > 0 &&
                  s->w <= 8192 && s->h <= 8192 && s->ppm > 0.01f;
        if (ok) {
            s->px.resize(static_cast<size_t>(s->w) * s->h);
            ok = std::fread(s->px.data(), 4, s->px.size(), f) == s->px.size();
        }
        std::fclose(f);
        if (!ok) {
            delete s;
            return false;
        }
        next = s;
    }
    g_skin.store(next);
    std::lock_guard<std::mutex> lock(g_lock);
    g_models.clear();
    g_fine.reset();
    g_modelPending.clear();
    ++g_modelEpoch;
    return true;
}
#endif
// The view as it starts: north up, the first tilt and zoom, on you (or the floor's middle)
void ResetView(float px, float py, float pz) {
    g_viewKept = false;
    g_on = false;
    Enter(px, py, pz);
}

// The mouse: left drag moves, right drag turns and tilts, the wheel zooms. dx, dy: the cursor's move since the last
// frame (root units).
void Input(bool lmb, bool rmb, float dx, float dy, long wheel) {
    Camera& c = g_cam;
    if (rmb) {
        c.yaw += dx * 0.0065f;
        // from straight down to nearly level (0.42 felt clamped: the user, 2026-11-25)
        c.pitch = std::max(0.10f, std::min(1.5708f, c.pitch + dy * 0.005f));
    } else if (lmb) {
        const float rx = std::cos(c.yaw), rz = -std::sin(c.yaw), fx = std::sin(c.yaw), fz = std::cos(c.yaw);
        const float along = dy / (c.scale * std::max(0.25f, std::sin(c.pitch)));
        c.tx += -dx / c.scale * rx + along * fx;
        c.tz += -dx / c.scale * rz + along * fz;
    }
    if (wheel) c.scale = std::max(1.5f, std::min(24.0f, c.scale * std::pow(1.15f, wheel / 120.0f)));
    if (g_set) {
        c.tx = std::max(g_set->minX, std::min(g_set->maxX, c.tx));
        c.tz = std::max(g_set->minZ, std::min(g_set->maxZ, c.tz));
    }
}

// ---- the triangles
using Vtx = smooth_highlight::Vertex;
struct Emitter {
    smooth_highlight::Batch batch;
    float left, top, right, bottom;
    void* widget;
    uint32_t image = 0;
    const uint32_t* pixels = nullptr; // the image's own (asked for again each frame it is drawn)
    uint64_t key = 0;
    std::shared_ptr<const void> owner; // what holds the pixels
    int drawn = 0, tris = 0, refused = 0, budget = 0;
    // What was sent, kept: while the view rests the same triangles go out again as they are (nothing is worked out)
    struct Kept {
        const uint32_t* pixels;
        uint64_t key;
        std::shared_ptr<const void> owner;
        smooth_highlight::Batch batch;
    };
    std::vector<Kept> kept;
    std::vector<Kept>* collect = nullptr; // (a worker's: its batches for the UI thread to send, in order)
    bool Inside(const Vtx& v) const { return v.x >= left && v.x <= right && v.y >= top && v.y <= bottom; }
    void Flush() {
        if (collect) {
            if (!batch.indices.empty()) collect->push_back({pixels, key, owner, std::move(batch)});
            batch = {};
            return;
        }
        if (!batch.indices.empty()) {
            if (ui_mesh::Draw(widget, batch, image)) ++drawn, tris += static_cast<int>(batch.indices.size() / 3);
            else ++refused;
            kept.push_back({pixels, key, owner, batch});
        }
        batch.vertices.clear(), batch.indices.clear();
    }
    bool Full() const { return batch.vertices.size() > 58000 || batch.indices.size() > 58000; }
    bool Spent() const { return tris + static_cast<int>(batch.indices.size() / 3) >= budget; }
    // A quad a b c d (round its edge), cut to the view's box
    void Quad(const Vtx& a, const Vtx& b, const Vtx& c, const Vtx& d) {
        if (Inside(a) && Inside(b) && Inside(c) && Inside(d)) {
            const uint16_t i = static_cast<uint16_t>(batch.vertices.size());
            batch.vertices.insert(batch.vertices.end(), {a, b, c, d});
            batch.indices.insert(batch.indices.end(), {i, static_cast<uint16_t>(i + 1), static_cast<uint16_t>(i + 2), i,
                                                       static_cast<uint16_t>(i + 2), static_cast<uint16_t>(i + 3)});
            return;
        }
        // (wholly off one side: nothing)
        if ((a.x < left && b.x < left && c.x < left && d.x < left) || (a.x > right && b.x > right && c.x > right && d.x > right) ||
            (a.y < top && b.y < top && c.y < top && d.y < top) || (a.y > bottom && b.y > bottom && c.y > bottom && d.y > bottom))
            return;
        Vtx poly[12] = {a, b, c, d}, next[12];
        int n = 4;
        // each side of the box: keep what is inside, a new corner where an edge crosses
        for (int side = 0; side < 4 && n >= 3; ++side) {
            const auto dist = [&](const Vtx& v) {
                return side == 0 ? v.x - left : side == 1 ? right - v.x : side == 2 ? v.y - top : bottom - v.y;
            };
            int m = 0;
            for (int i = 0; i < n; ++i) {
                const Vtx& p = poly[i];
                const Vtx& q = poly[(i + 1) % n];
                const float dp = dist(p), dq = dist(q);
                if (dp >= 0.0f) next[m++] = p;
                if ((dp >= 0.0f) != (dq >= 0.0f)) {
                    const float t = dp / (dp - dq);
                    Vtx v = p;
                    v.x = p.x + (q.x - p.x) * t, v.y = p.y + (q.y - p.y) * t, v.u = p.u + (q.u - p.u) * t, v.v = p.v + (q.v - p.v) * t;
                    uint32_t col = 0;
                    for (int ch = 0; ch < 4; ++ch) {
                        const float pc = static_cast<float>((p.colour >> (8 * ch)) & 0xff), qc = static_cast<float>((q.colour >> (8 * ch)) & 0xff);
                        col |= static_cast<uint32_t>(pc + (qc - pc) * t) << (8 * ch);
                    }
                    v.colour = col;
                    next[m++] = v;
                }
            }
            n = std::min(m, 11);
            std::memcpy(poly, next, sizeof(Vtx) * static_cast<size_t>(n));
        }
        if (n < 3) return;
        const uint16_t i = static_cast<uint16_t>(batch.vertices.size());
        batch.vertices.insert(batch.vertices.end(), poly, poly + n);
        for (int k = 1; k + 1 < n; ++k)
            batch.indices.insert(batch.indices.end(), {i, static_cast<uint16_t>(i + k), static_cast<uint16_t>(i + k + 1)});
    }
};

uint64_t PictureKey(const void* owner, int kind, size_t i) {
    return 0x5300000000000000ull | (static_cast<uint64_t>(kind) << 52) | ((reinterpret_cast<uintptr_t>(owner) >> 4 & 0xffffffffull) << 12) | i;
}

// ---- Cinder's Cradle: the world far below ("instead of black background, make it feel like we are above the world",
// the user, 2026-11-25). The islands float 800 to 2,250 m up over the world's northern edge, where the mod's ground
// data holds nothing to show, so what lies below is made up: three flat layers far under the islands, each a picture
// that repeats (hazy land, a cloud deck, thin clouds over it), drawn as ground at their own heights by the view's own
// maths. Moving and turning the view shifts them against each other and the islands as real depth would.
struct Below {
    std::vector<uint32_t> land, deck, wisps; // 256 px, each repeats edge to edge
};
std::shared_ptr<const Below> g_below;
float BelowLattice(int x, int y, int period, uint32_t seed) {
    x = ((x % period) + period) % period, y = ((y % period) + period) % period;
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<float>((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}
// Smooth noise that repeats over the picture: `cells` lattice cells across it, four finer layers over that
float BelowNoise(float u, float v, int cells, uint32_t seed) {
    float sum = 0.0f, amp = 0.5f;
    for (int o = 0; o < 4; ++o, cells *= 2, amp *= 0.5f) {
        const float x = u * cells, y = v * cells;
        const int x0 = static_cast<int>(std::floor(x)), y0 = static_cast<int>(std::floor(y));
        float tx = x - x0, ty = y - y0;
        tx = tx * tx * (3.0f - 2.0f * tx), ty = ty * ty * (3.0f - 2.0f * ty);
        const float a = BelowLattice(x0, y0, cells, seed + o), b = BelowLattice(x0 + 1, y0, cells, seed + o);
        const float c = BelowLattice(x0, y0 + 1, cells, seed + o), d = BelowLattice(x0 + 1, y0 + 1, cells, seed + o);
        sum += amp * ((a * (1 - tx) + b * tx) * (1 - ty) + (c * (1 - tx) + d * tx) * ty);
    }
    return sum / 0.9375f;
}
std::shared_ptr<const Below> MakeBelow() {
    auto b = std::make_shared<Below>();
    const size_t n = static_cast<size_t>(kTilePx) * kTilePx;
    b->land.resize(n), b->deck.resize(n), b->wisps.resize(n);
    const auto step = [](float lo, float hi, float x) {
        const float t = std::max(0.0f, std::min(1.0f, (x - lo) / (hi - lo)));
        return t * t * (3.0f - 2.0f * t);
    };
    const auto pack = [](float r, float g, float bl, float a) {
        // (colour times alpha: the UI blends images that way; left whole, a clear pixel of cloud colour added its
        // full white to what lay under it)
        return (static_cast<uint32_t>(a * 255.0f) << 24) | (static_cast<uint32_t>(bl * a) << 16) | (static_cast<uint32_t>(g * a) << 8) |
               static_cast<uint32_t>(r * a);
    };
    for (int j = 0; j < kTilePx; ++j)
        for (int i = 0; i < kTilePx; ++i) {
            const float u = (i + 0.5f) / kTilePx, v = (j + 0.5f) / kTilePx;
            const size_t at = static_cast<size_t>(j) * kTilePx + i;
            // land through the haze: blue-grey, a little greener and browner in patches, darker in the valleys
            const float l = BelowNoise(u, v, 3, 11), m = BelowNoise(u, v, 5, 23);
            const float green = step(0.42f, 0.62f, l), brown = step(0.55f, 0.75f, m) * 0.6f;
            float r = 30.0f + 14.0f * green + 20.0f * brown, g = 46.0f + 20.0f * green + 8.0f * brown, bl = 60.0f - 6.0f * green - 10.0f * brown;
            const float dark = 0.82f + 0.3f * BelowNoise(u, v, 9, 37);
            b->land[at] = pack(r * dark, g * dark, bl * dark, 1.0f);
            // the cloud deck: banks of it, lit from the north-west (brighter where the bank rises that way)
            const float c0 = BelowNoise(u, v, 4, 51), c1 = BelowNoise(u + 0.012f, v + 0.012f, 4, 51);
            const float lit = std::max(0.0f, std::min(1.0f, 0.78f + (c0 - c1) * 9.0f));
            b->deck[at] = pack(196.0f * lit, 208.0f * lit, 222.0f * lit, step(0.50f, 0.70f, c0) * 0.82f);
            const float w = BelowNoise(u, v, 6, 77);
            b->wisps[at] = pack(226.0f, 232.0f, 240.0f, step(0.56f, 0.80f, w) * 0.42f);
        }
    return b;
}

// The dungeon in the view (left, top, right, bottom: root units). In the UI pass that draws.
#ifdef UMM_DEV_BRIDGE
// dev (map op spinauto "seconds degrees-a-second [metres-a-second]"): the view turns (and moves east) by itself for a
// while, so its cost in motion can be measured without the game's window in front (the log's "spin view" lines)
uint64_t g_devAutoUntil = 0, g_devAutoTick = 0;
float g_devAutoTurn = 0.0f, g_devAutoMove = 0.0f;
int g_devWorkers = 0;
bool g_devNoReserve = false;
#endif
void Draw(void* widgetRaw, float left, float top, float right, float bottom) {
    if (!g_on || !g_set || !hdpool::Available() || !HdTexturesReady()) return;
#ifdef UMM_DEV_BRIDGE
    LARGE_INTEGER q0{}, q1{}, qf{};
    QueryPerformanceCounter(&q0);
    if (const uint64_t now = GetTickCount64(); now < g_devAutoUntil) {
        const float dt = std::min(0.1f, static_cast<float>(now - g_devAutoTick) / 1000.0f);
        g_devAutoTick = now;
        g_cam.yaw += g_devAutoTurn * 0.0174533f * dt;
        g_cam.tx = std::max(g_set->minX, std::min(g_set->maxX, g_cam.tx + g_devAutoMove * dt));
    }
#endif
    const DrawKey key(widgetRaw, kPictureKey);
    const bool sky = IsIslands(g_mapDungeon);
    // (over the map under it: dark, or the haze of the world far below)
    DrawSolidRectAbs(widgetRaw, left, top, right - left, bottom - top, sky ? 0xff3c3422u : 0xff0a0c0bu, 1.0f);
    if (sky && !g_below) g_below = MakeBelow();
    const View v(g_cam, left, top, right, bottom);
    // The areas: the one the view's middle is over (else the nearest), and those within 1.5 areas of the middle
    const int areaCount = static_cast<int>(g_set->areas.size());
    int mid = g_set->AreaAt(g_cam.tx, g_cam.tz);
    struct Seen {
        int area;
        float depth; // along the view's direction over the ground
        std::shared_ptr<const Model> model;
    };
    static std::vector<Seen> seen;
    seen.clear();
    int nearestArea = -1;
    float nearest = 1e18f;
    for (int i = 0; i < areaCount; ++i) {
        const auto& a = *g_set->areas[i];
        const float dx = a.x0 + a.w * 0.25f - g_cam.tx, dz = a.z0 + a.h * 0.25f - g_cam.tz, d2 = dx * dx + dz * dz;
        if (d2 < nearest) nearest = d2, nearestArea = i;
        if (std::fabs(dx) > 400.0f || std::fabs(dz) > 400.0f) continue;
        seen.push_back({i, dx * v.fx + dz * v.fz, nullptr});
    }
    if (mid < 0) mid = nearestArea; // (over a gap between areas)
    if (seen.empty() && nearestArea >= 0) seen.push_back({nearestArea, 0.0f, nullptr});
    std::sort(seen.begin(), seen.end(), [](const Seen& a, const Seen& b) { return a.depth > b.depth; });
    std::shared_ptr<const Fine> fine;
    int toBuild = -1;
    int launch[4]{};
    int launches = 0;
    uint32_t epoch = 0;
    {
        std::lock_guard<std::mutex> lock(g_lock);
        epoch = g_modelEpoch;
        // (the middle area's first, then the rest far to near)
        for (int pass = 0; pass < 2; ++pass)
            for (Seen& sn : seen) {
                if ((sn.area == mid) != (pass == 0)) continue;
                const auto it = g_models.find(sn.area);
                if (it != g_models.end()) {
                    sn.model = it->second;
                    continue;
                }
                toBuild = sn.area;
                if (g_modelPending.size() < 4 && g_modelPending.emplace(sn.area, 1).second) launch[launches++] = sn.area;
            }
        fine = g_fine;
        // (models far from the view dropped: at most 16 kept)
        if (g_models.size() > 16)
            for (auto it = g_models.begin(); it != g_models.end();) {
                bool used = false;
                for (const Seen& sn : seen) used = used || sn.area == it->first;
                it = used ? std::next(it) : g_models.erase(it);
            }
    }
    std::shared_ptr<const Model> midModel;
    for (const Seen& sn : seen)
        if (sn.area == mid && sn.model) midModel = sn.model;
    if (fine && fine->of != midModel) fine.reset();
    for (int i = 0; i < launches; ++i) std::thread(BuildModel, g_set, launch[i], epoch).detach();
    if (midModel && !fine && !g_building.exchange(true)) std::thread(BuildFine, midModel, epoch).detach();
    const bool whole = toBuild < 0 && (fine || !midModel);
#ifdef UMM_DEV_BRIDGE
    {
        // dev: how long the view took to come up whole (every model made, the middle area's fine pictures painted)
        static uint64_t s_since = 0;
        if (!whole && !s_since) s_since = GetTickCount64();
        if (whole && s_since) {
            if (g_log) g_log("Dev: spin view: whole after %llu ms (%zu areas seen)", GetTickCount64() - s_since, seen.size());
            s_since = 0;
        }
    }
#endif
    // far to near: along each axis, from the side the view looks toward
    const bool xDown = v.fx > 0.0f, zDown = v.fz > 0.0f;
    const bool faces = v.cosP > 0.03f;
    // a side's light (the sun from the north-west): west, east, south, north faces
    static const float kSide[4] = {0.74f, 0.52f, 0.46f, 0.82f};
    constexpr float kCliff = 160.0f; // 10 m, in 1/16 m
    static Emitter e;
    static Camera s_cam;
    static float s_rect[4]{};
    static const DetailSet* s_set = nullptr;
    static const LevelGrid* s_fog = nullptr;
    static bool s_whole = false; // every picture was up and every model made when the kept triangles were built
    std::shared_ptr<const LevelGrid> fogGrid = g_liveGrid[0];
    if (fogGrid && fogGrid->fogMode == 2) fogGrid.reset();
    e.widget = widgetRaw;
    e.drawn = e.tris = e.refused = 0;
    if (s_whole && whole && s_set == g_set.get() && s_fog == fogGrid.get() && s_cam == g_cam && s_rect[0] == left && s_rect[1] == top &&
        s_rect[2] == right && s_rect[3] == bottom) {
        for (const auto& k : e.kept) {
            const uint32_t id = hdpool::Request(widgetRaw, k.pixels, k.key, 5);
            if (id && ui_mesh::Draw(widgetRaw, k.batch, id)) ++e.drawn, e.tris += static_cast<int>(k.batch.indices.size() / 3);
        }
#ifdef UMM_DEV_BRIDGE
        {
            // dev: what the view costs a frame at rest (the kept triangles sent again)
            LARGE_INTEGER qr{}, f{};
            QueryPerformanceCounter(&qr);
            QueryPerformanceFrequency(&f);
            static double s_restMs = 0.0;
            static int s_restN = 0;
            static uint64_t s_restLog = 0;
            s_restMs += (qr.QuadPart - q0.QuadPart) * 1000.0 / f.QuadPart, ++s_restN;
            if (GetTickCount64() - s_restLog > 2000) {
                if (g_log) g_log("Dev: spin view at rest: %.3f ms a frame (%d frames), %d batches, %d triangles", s_restMs / s_restN, s_restN, e.drawn, e.tris);
                s_restLog = GetTickCount64(), s_restMs = 0.0, s_restN = 0;
            }
        }
#endif
        return;
    }
    e.kept.clear();
    s_cam = g_cam, s_set = g_set.get(), s_fog = fogGrid.get(), s_whole = whole;
    s_rect[0] = left, s_rect[1] = top, s_rect[2] = right, s_rect[3] = bottom;
    e.left = left, e.top = top, e.right = right, e.bottom = bottom;
    e.budget = kTriBudget;
    // The world far below, lowest first: each layer as tiles of its picture over what the view shows of its height
    if (sky && g_below) {
        struct Layer {
            const std::vector<uint32_t>* px;
            float y, tile; // its height and a picture's span, m
            int kind;
        };
        const Layer layers[3] = {{&g_below->land, 60.0f, 2304.0f, 3}, {&g_below->deck, 420.0f, 1536.0f, 4}, {&g_below->wisps, 660.0f, 1088.0f, 5}};
        const float sinP = std::max(0.08f, v.sinP);
        for (const Layer& ly : layers) {
            const uint64_t pkey = PictureKey(g_below.get(), ly.kind, 0);
            const uint32_t id = hdpool::Request(widgetRaw, ly.px->data(), pkey, 5);
            if (!id) {
                s_whole = false;
                continue;
            }
            e.image = id, e.pixels = ly.px->data(), e.key = pkey, e.owner = std::static_pointer_cast<const void>(g_below);
            // the view's corners on the layer
            float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
            for (int k = 0; k < 4; ++k) {
                const float sx = (k & 1) ? right : left, sy = (k & 2) ? bottom : top;
                const float a = (sx - v.cx) / v.s, along = ((v.cy - sy) / v.s - (ly.y - g_cam.h0) * v.cosP) / sinP;
                const float wx = g_cam.tx + a * v.rx + along * v.fx, wz = g_cam.tz + a * v.rz + along * v.fz;
                x0 = std::min(x0, wx), x1 = std::max(x1, wx), z0 = std::min(z0, wz), z1 = std::max(z1, wz);
            }
            const int ix0 = static_cast<int>(std::floor(x0 / ly.tile)), iz0 = static_cast<int>(std::floor(z0 / ly.tile));
            const int nx = std::min(24, static_cast<int>(std::floor(x1 / ly.tile)) - ix0 + 1), nz = std::min(24, static_cast<int>(std::floor(z1 / ly.tile)) - iz0 + 1);
            constexpr float kIn = 0.5f / kTilePx; // (half a texel in: the pictures repeat, their edges meet)
            for (int jz = 0; jz < nz; ++jz)
                for (int jx = 0; jx < nx; ++jx) {
                    Vtx q[4]{};
                    for (int k = 0; k < 4; ++k) {
                        const int cx = (k == 1 || k == 2) ? 1 : 0, cz = k >= 2 ? 1 : 0;
                        v.Project((ix0 + jx + cx) * ly.tile, ly.y, (iz0 + jz + cz) * ly.tile, q[k].x, q[k].y);
                        q[k].u = cx ? 1.0f - kIn : kIn, q[k].v = cz ? kIn : 1.0f - kIn;
                        q[k].colour = 0xffffffffu, q[k].gain = 1.0f;
                    }
                    if (e.Full()) e.Flush();
                    e.Quad(q[0], q[1], q[2], q[3]);
                }
            e.Flush();
        }
    }

    // A box of ground on screen (its corners at the area's lowest and highest ground): in the view?
    const auto boxSeen = [&](const Detail& d, float x0, float z0, float size) {
        float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
        for (int k = 0; k < 8; ++k) {
            float sx = 0, sy = 0;
            v.Project(x0 + (k & 1) * size, d.yBase + ((k & 4) ? 260.0f : -12.0f), z0 + ((k >> 1) & 1) * size, sx, sy);
            lo[0] = std::min(lo[0], sx), hi[0] = std::max(hi[0], sx), lo[1] = std::min(lo[1], sy), hi[1] = std::max(hi[1], sy);
        }
        return !(hi[0] < left || lo[0] > right || hi[1] < top || lo[1] > bottom);
    };
    // The block sizes: the areas round the middle one at 8 m; the middle one as fine as 4 px a block and the rest of
    // the budget allow (1.9 triangles a solid block counted: 1.6 was measured)
    const auto estimate = [&](const Model& m, int li) {
        int blocks = 0;
        for (int tz = 0; tz < m.tilesZ; ++tz)
            for (int tx = 0; tx < m.tilesX; ++tx)
                if (boxSeen(*m.det, m.det->x0 + tx * 32.0f, m.det->z0 + tz * 32.0f, 32.0f)) blocks += m.lod[li].tileSolid[static_cast<size_t>(tz) * m.tilesX + tx];
        return blocks * 19 / 10;
    };
    // The areas round the middle one: a step coarser than it, 8 m at most. They were always 8 m, and on Cinder's
    // Cradle's islands (areas of 256 m: the next one starts a few steps from you) a stairway and the buildings beside
    // it stood as cliffs of 8 m cubes ("this looks like I am by steep stepping cliffs, when it is not like that at
    // all, just a stair way", the user, 2026-11-26, at 6834 2070 8719). Only what is on screen counts (estimate).
    constexpr int kRoundMax = 4;
    int midLi = 0;
    while (midLi + 1 < kLods && g_cam.scale * 0.5f * (1 << midLi) < 4.0f) ++midLi;
    // The triangles a block of the middle area really took, by block size: the most seen since the view came over
    // this area (1.9 to begin with). A rugged cave has more faces a block than that: the Night Sanctum sent 60,001
    // triangles at 1 m blocks and the ground nearest the viewer, sent last, was left out; another cave ran into the
    // budget only at some turns of the view (2026-11-26). With the measured count the block size is picked right for
    // the zoom, and stays the same as the view turns.
    static const Model* s_ratioOf = nullptr;
    static float s_ratio[kLods]{};
    if (s_ratioOf != midModel.get()) {
        s_ratioOf = midModel.get();
        for (float& r : s_ratio) r = 1.9f;
    }
    int midBlocks = 0, used = 0, roundLi = kRoundMax;
    for (;; ++midLi) {
        roundLi = std::min(kRoundMax, midLi + 1);
        used = 0;
        for (const Seen& sn : seen)
            if (sn.model && sn.area != mid) used += static_cast<int>(estimate(*sn.model, roundLi) * std::max(1.0f, s_ratio[roundLi] / 1.9f));
        midBlocks = midModel ? estimate(*midModel, midLi) * 10 / 19 : 0;
        if (midLi + 1 >= kLods || used + midBlocks * s_ratio[midLi] <= kTriBudget) break;
    }
    const int kRoundLi = roundLi;

    // The regions to draw, far to near: each one's picture asked for here, then its triangles worked out into a batch
    // with room for them all from the start, then the batches sent in this order. Up to 55,000 triangles a frame
    // while the view turns or moves took 2.6 ms, most of what the view cost in motion; nearly all of it was the
    // batches growing as the triangles came (each copied a dozen times). With the room kept ahead: 0.8 ms
    // (2026-11-26, dungeon 23, a cave of 55,000 triangles: 0.06 ms to pick, 0.5 ms to work out, 0.26 ms to send).
    // More threads made it slower, measured: starting them each frame costs more than they save (1 thread 0.5 ms,
    // 2: 0.8 ms, 4: 1.35 ms, 6: 1.8 ms), so one thread does it; the dev op spinthreads tries others.
    struct Job {
        std::shared_ptr<const Model> model;
        bool isMid, useFine;
        int tx, tz;
        uint32_t id;
        const uint32_t* pixels;
        uint64_t pkey;
        std::shared_ptr<const void> owner;
        std::vector<Emitter::Kept> out;
    };
    static std::vector<Job> jobs;
    jobs.clear();
    for (const Seen& sn : seen) {
        if (!sn.model) continue;
        const Model& model = *sn.model;
        const Detail& d = *model.det;
        const bool isMid = sn.area == mid;
        const Lod& l = model.lod[isMid ? midLi : kRoundLi];
        const int n = l.n;
        const float bm = n * 0.5f; // a block's side, m
        // drawn a region of one picture at a time: a fine tile's (32 m) for the middle area once its picture is made,
        // else a coarse tile's (128 m)
        const bool useFine = isMid && fine;
        const int regionCells = useFine ? kTileCells : kCoarseCells;
        const int regionsX = useFine ? model.tilesX : model.coarseX, regionsZ = useFine ? model.tilesZ : model.coarseZ;
        const float regionM = regionCells * 0.5f;
        const int perRegion = std::max(1, regionCells / n);
        for (int a = 0; a < regionsZ; ++a)
            for (int b = 0; b < regionsX; ++b) {
                const int tz = zDown ? regionsZ - 1 - a : a, tx = xDown ? regionsX - 1 - b : b;
                const float regionX = d.x0 + tx * regionM, regionZ0 = d.z0 + tz * regionM, regionZ1 = regionZ0 + regionM;
                if (!boxSeen(d, regionX, regionZ0, regionM)) continue;
                const size_t ti = static_cast<size_t>(tz) * regionsX + tx;
                if ((useFine ? fine->tiles[ti] : model.coarse[ti]).empty()) continue; // (no ground in it: no picture, nothing to draw)
                const uint32_t* pixels = useFine ? fine->tiles[ti].data() : model.coarse[ti].data();
                const uint64_t pkey = PictureKey(useFine ? static_cast<const void*>(fine.get()) : static_cast<const void*>(&model), useFine ? 1 : 2, ti);
                const uint32_t id = hdpool::Request(widgetRaw, pixels, pkey, 5);
                if (!id) {
                    s_whole = false; // (its picture still going up: made again next frame)
                    continue;
                }
                jobs.push_back({sn.model, isMid, useFine, tx, tz, id, pixels, pkey,
                                useFine ? std::static_pointer_cast<const void>(fine) : std::static_pointer_cast<const void>(sn.model), {}});
            }
    }
#ifdef UMM_DEV_BRIDGE
    LARGE_INTEGER qa{}, qb{}, qc{};
    QueryPerformanceCounter(&qa);
#endif
    const auto build = [&](Job& job, Emitter& e) {
        const Model& model = *job.model;
        const Detail& d = *model.det;
        const bool isMid = job.isMid;
        const Lod& l = model.lod[isMid ? midLi : kRoundLi];
        const int n = l.n;
        const float bm = n * 0.5f; // a block's side, m
        const bool useFine = job.useFine;
        const int regionCells = useFine ? kTileCells : kCoarseCells;
        const float regionM = regionCells * 0.5f;
        const int perRegion = std::max(1, regionCells / n);
        const int tx = job.tx, tz = job.tz;
        const float regionX = d.x0 + tx * regionM, regionZ0 = d.z0 + tz * regionM, regionZ1 = regionZ0 + regionM;
        e.collect = &job.out;
        e.image = job.id, e.pixels = job.pixels, e.key = job.pkey, e.owner = job.owner;
        {
            // (room for the region's triangles at once: grown as they came, each batch was copied a dozen times)
            const int perTile = std::max(1, kTileCells / n), tiles = regionCells / kTileCells;
            int blocks = 0;
            for (int fz = tz * tiles; fz < std::min(model.tilesZ, (tz + 1) * tiles); ++fz)
                for (int fx = tx * tiles; fx < std::min(model.tilesX, (tx + 1) * tiles); ++fx) blocks += l.tileSolid[static_cast<size_t>(fz) * model.tilesX + fx];
            (void)perTile;
#ifdef UMM_DEV_BRIDGE
            if (g_devNoReserve) blocks = 0; // (map op spinreserve 0: as before, for comparison)
#endif
            e.batch.vertices.reserve(static_cast<size_t>(std::min(60000, blocks * 9 + 64)));
            e.batch.indices.reserve(static_cast<size_t>(std::min(60000, blocks * 14 + 96)));
        }
        {
            {
                // a corner of the block grid: its place on the ground, and in the region's picture (kept just inside it)
                const auto vert = [&](int gx, int gz, float h16, float shade, float alpha, float du, float dv) {
                    const float wx = d.x0 + gx * bm, wz = d.z0 + gz * bm;
                    WorldVtx o{};
                    o.wx = wx, o.wy = d.yBase + h16 / 16.0f, o.wz = wz;
                    const uint32_t g = static_cast<uint32_t>(std::max(0.0f, std::min(255.0f, shade * 255.0f)));
                    o.colour = (static_cast<uint32_t>(alpha * 255.0f) << 24) | (g << 16) | (g << 8) | g;
                    o.u = std::max(0.004f, std::min(0.996f, (wx - regionX) / regionM + du));
                    o.v = std::max(0.004f, std::min(0.996f, (regionZ1 - wz) / regionM + dv));
                    return o;
                };
                // the region's quads for this side of the view: kept with the model (what a block shows, its runs, its
                // faces and their light depend on the side it is seen from and the fog, not on the turn or the zoom)
                const size_t ti = static_cast<size_t>(tz) * (useFine ? model.tilesX : model.coarseX) + tx;
                const uint64_t ckey = (static_cast<uint64_t>(fogGrid ? fogGrid->gen + 1u : 0u) << 32) | (static_cast<uint64_t>(ti & 0xffffu) << 12) |
                                      (static_cast<uint64_t>(l.n) << 6) | (useFine ? 32u : 0u) | (faces ? 16u : 0u) | (v.fx > 0.0f ? 8u : 0u) |
                                      (v.fx < 0.0f ? 4u : 0u) | (v.fz > 0.0f ? 2u : 0u) | (v.fz < 0.0f ? 1u : 0u);
                if (model.quads.size() > 3000) model.quads.clear();
                const auto found = model.quads.find(ckey);
                std::vector<WorldVtx>& rec = found != model.quads.end() ? found->second : model.quads[ckey];
                const auto quad = [&](const WorldVtx& a, const WorldVtx& b, const WorldVtx& c2, const WorldVtx& d2) {
                    rec.insert(rec.end(), {a, b, c2, d2});
                };
                if (found == model.quads.end()) {
                const int b0x = tx * perRegion, b0z = tz * perRegion;
                const int nbx = std::min(perRegion, l.bw - b0x), nbz = std::min(perRegion, l.bh - b0z);
                // A block's face on a side (0 west, 1 east, 2 south, 3 north): none when the neighbour there is one
                // surface with it or stands as high; its top's two heights, its foot's (the neighbour's own corners
                // there, or the cliff's depth over empty space)
                struct Face {
                    bool ground;
                    float t0, t1, f0, f1;
                };
                const bool floating = IsIslands(g_mapDungeon);
                constexpr float kFloat = 384.0f; // 24 m, in 1/16 m
                const auto faceOf = [&](int bx, int bz, int side, Face& f) {
                    const size_t blk = static_cast<size_t>(bz) * l.bw + bx;
                    const uint16_t* c = &l.c[blk * 4];
                    const int nx = bx + (side == 0 ? -1 : side == 1 ? 1 : 0), nz = bz + (side == 2 ? -1 : side == 3 ? 1 : 0);
                    const bool in = nx >= 0 && nz >= 0 && nx < l.bw && nz < l.bh;
                    const size_t nb = in ? static_cast<size_t>(nz) * l.bw + nx : 0;
                    f.ground = in && l.solid[nb];
                    if (f.ground && l.Joined(blk, nb)) return false;
                    // (the area's own edge with another area past it: a cliff's face all the same. It had none, that
                    // area's ground taken to meet it; drawn in other block sizes it does not, and the gaps showed the
                    // world below through the ground: "better, still some tearing", the user, 2026-11-26. Where the
                    // ground does run on, the nearer area's is drawn after it and covers the face)
                    const int k0 = side == 0 ? 0 : side == 1 ? 1 : side == 2 ? 0 : 2, k1 = side == 0 ? 2 : side == 1 ? 3 : side == 2 ? 1 : 3;
                    f.t0 = c[k0], f.t1 = c[k1];
                    if (f.ground) {
                        const uint16_t* nc = &l.c[nb * 4];
                        const int m0 = side == 0 ? 1 : side == 1 ? 0 : side == 2 ? 2 : 0, m1 = side == 0 ? 3 : side == 1 ? 2 : side == 2 ? 3 : 1;
                        f.f0 = std::min<float>(nc[m0], c[k0]), f.f1 = std::min<float>(nc[m1], c[k1]);
                        // (the neighbour's top is at or over this one's along the whole edge: its face, not ours)
                        if (f.f0 >= c[k0] && f.f1 >= c[k1]) return false;
                        // (Cinder's Cradle: an island's edge over another island or land far below is open air, not
                        // a wall down to it. "Those should appear as floating islands", the user, 2026-11-26, of
                        // black columns hundreds of metres tall under every island)
                        if (floating && c[k0] - f.f0 > kFloat && c[k1] - f.f1 > kFloat) f.ground = false, f.f0 = c[k0] - kCliff, f.f1 = c[k1] - kCliff;
                    } else {
                        f.f0 = c[k0] - kCliff, f.f1 = c[k1] - kCliff;
                    }
                    return true;
                };
                const int step = xDown ? -1 : 1; // the row's blocks are gone through this way
                for (int jj = 0; jj < nbz; ++jj) {
                    int runLeft = 0;            // blocks ahead in this row whose tops the last quad already covers
                    int faceLeft[2] = {0, 0};   // ... and whose south / north faces the last face quad covers
                    for (int ii = 0; ii < nbx; ++ii) {
                        const int bz = b0z + (zDown ? nbz - 1 - jj : jj), bx = b0x + (xDown ? nbx - 1 - ii : ii);
                        const size_t blk = static_cast<size_t>(bz) * l.bw + bx;
                        const bool covered = runLeft > 0;
                        if (covered) --runLeft;
                        if (!l.solid[blk]) {
                            faceLeft[0] = faceLeft[1] = 0;
                            continue;
                        }
                        float fog = 1.0f;
                        if (fogGrid) {
                            fog = fogGrid->FogAt(d.x0 + (bx + 0.5f) * bm, d.z0 + (bz + 0.5f) * bm);
                            if (fog < 0.03f) continue; // (never seen, Fog: Explored)
                        }
                        const uint16_t* c = &l.c[blk * 4];
                        if (!covered) {
                            // its top: (x0,z0) (x1,z0) (x1,z1) (x0,z1). A top that is one plane takes the tops after it
                            // in the row that lie in the same plane (level ground, a ramp of one slope), at the same
                            // light, with it as one quad: the same surface and the same picture on it (its corners lie
                            // where the blocks' did), far fewer triangles. Every frame's cost here goes by its
                            // triangles: sent again each frame at rest, worked out again each frame the view moves.
                            int last = bx;
                            const int slope = static_cast<int>(c[1]) - static_cast<int>(c[0]);
                            if (static_cast<int>(c[3]) - static_cast<int>(c[2]) == slope) {
                                const uint16_t* pc = c;
                                for (int k = ii + 1; k < nbx; ++k) {
                                    const int nx = bx + (k - ii) * step;
                                    const size_t nb = static_cast<size_t>(bz) * l.bw + nx;
                                    const uint16_t* nc = &l.c[nb * 4];
                                    if (!l.solid[nb] || static_cast<int>(nc[1]) - static_cast<int>(nc[0]) != slope || static_cast<int>(nc[3]) - static_cast<int>(nc[2]) != slope) break;
                                    // (the corners the two share are the same heights: one surface)
                                    if (step > 0 ? (pc[1] != nc[0] || pc[3] != nc[2]) : (nc[1] != pc[0] || nc[3] != pc[2])) break;
                                    if (fogGrid && fogGrid->FogAt(d.x0 + (nx + 0.5f) * bm, d.z0 + (bz + 0.5f) * bm) != fog) break;
                                    last = nx, ++runLeft, pc = nc;
                                }
                            }
                            const int xa = std::min(bx, last), xb = std::max(bx, last) + 1;
                            const uint16_t* wc = &l.c[(static_cast<size_t>(bz) * l.bw + xa) * 4];
                            const uint16_t* ec = &l.c[(static_cast<size_t>(bz) * l.bw + xb - 1) * 4];
                            quad(vert(xa, bz, wc[0], fog, 1.0f, 0, 0), vert(xb, bz, ec[1], fog, 1.0f, 0, 0),
                                   vert(xb, bz + 1, ec[3], fog, 1.0f, 0, 0), vert(xa, bz + 1, wc[2], fog, 1.0f, 0, 0));
                        }
                        if (!faces) continue;
                        // its faces toward the viewer: a side whose neighbour is not joined, or empty space
                        for (int side = 0; side < 4; ++side) {
                            // west, east, south, north: seen when the view looks the other way along that axis
                            if (side == 0 ? !(v.fx > 0.0f) : side == 1 ? !(v.fx < 0.0f) : side == 2 ? !(v.fz > 0.0f) : !(v.fz < 0.0f)) continue;
                            if (side >= 2 && faceLeft[side - 2] > 0) { // (in the face quad of a block before it)
                                --faceLeft[side - 2];
                                continue;
                            }
                            Face f{};
                            if (!faceOf(bx, bz, side, f)) continue;
                            // A south or north face runs on along the row over the blocks of this top's run whose
                            // faces there continue it in one line (a wall's side along a level floor): one quad
                            int ex = bx;
                            Face fend = f;
                            if (side >= 2) {
                                Face prev = f;
                                for (int k = 1; k <= runLeft; ++k) {
                                    const int nx = bx + k * step;
                                    Face g{};
                                    if (!faceOf(nx, bz, side, g) || g.ground != f.ground) break;
                                    if (step > 0 ? (g.f0 != prev.f1 || g.f1 - g.f0 != prev.f1 - prev.f0) : (g.f1 != prev.f0 || g.f1 - g.f0 != prev.f1 - prev.f0)) break;
                                    ex = nx, fend = g, prev = g, ++faceLeft[side - 2];
                                }
                            }
                            // the edge's two ends: grid corners (the west / south one first) and the heights there
                            int g0x, g0z, g1x, g1z;
                            float t0 = f.t0, t1 = f.t1, f0 = f.f0, f1 = f.f1;
                            if (side == 0) g0x = bx, g0z = bz, g1x = bx, g1z = bz + 1;
                            else if (side == 1) g0x = bx + 1, g0z = bz, g1x = bx + 1, g1z = bz + 1;
                            else {
                                const Face& w = ex >= bx ? f : fend;
                                const Face& ea = ex >= bx ? fend : f;
                                g0x = std::min(bx, ex), g1x = std::max(bx, ex) + 1, g0z = g1z = side == 2 ? bz : bz + 1;
                                t0 = w.t0, f0 = w.f0, t1 = ea.t1, f1 = ea.f1;
                            }
                            const bool ground = f.ground;
                            // the picture a little out on the foot's side (the ground there), or just inside over a cliff
                            const float out = (ground ? 0.6f : -0.3f) * bm / regionM;
                            const float du = side == 0 ? -out : side == 1 ? out : 0.0f, dv = side == 2 ? out : side == 3 ? -out : 0.0f;
                            const float s0 = kSide[side] * fog, s1 = s0 * (ground ? 0.72f : 0.35f);
                            quad(vert(g0x, g0z, t0, s0, 1.0f, du, dv), vert(g1x, g1z, t1, s0, 1.0f, du, dv),
                                   vert(g1x, g1z, f1, s1, ground ? 1.0f : 0.0f, du, dv), vert(g0x, g0z, f0, s1, ground ? 1.0f : 0.0f, du, dv));
                        }
                    }
                }
                }
                // on screen
                for (size_t i = 0; i + 3 < rec.size(); i += 4) {
                    Vtx q[4]{};
                    for (int k = 0; k < 4; ++k) {
                        const WorldVtx& w = rec[i + k];
                        v.Project(w.wx, w.wy, w.wz, q[k].x, q[k].y);
                        q[k].u = w.u, q[k].v = w.v, q[k].colour = w.colour, q[k].gain = 1.0f;
                    }
                    if (e.Full()) e.Flush();
                    if (e.Inside(q[0]) && e.Inside(q[1]) && e.Inside(q[2]) && e.Inside(q[3])) {
                        // (wholly in view, nearly all of them: straight into the batch)
                        auto& bv = e.batch.vertices;
                        auto& bi = e.batch.indices;
                        const size_t at = bv.size(), ia = bi.size();
                        bv.resize(at + 4), bi.resize(ia + 6);
                        std::memcpy(&bv[at], q, sizeof(q));
                        const uint16_t i0 = static_cast<uint16_t>(at);
                        uint16_t* ip = &bi[ia];
                        ip[0] = i0, ip[1] = static_cast<uint16_t>(i0 + 1), ip[2] = static_cast<uint16_t>(i0 + 2);
                        ip[3] = i0, ip[4] = static_cast<uint16_t>(i0 + 2), ip[5] = static_cast<uint16_t>(i0 + 3);
                    } else {
                        e.Quad(q[0], q[1], q[2], q[3]);
                    }
                }
                e.Flush();
            }
        }
        e.owner.reset();
    };
    {
        const size_t workers = 1; // (more were slower, and the models' kept quads are the UI thread's alone)
        std::atomic<size_t> next{0};
        const auto work = [&] {
            Emitter em;
            em.left = left, em.top = top, em.right = right, em.bottom = bottom;
            em.widget = nullptr, em.budget = INT_MAX;
            for (size_t i = next.fetch_add(1); i < jobs.size(); i = next.fetch_add(1)) build(jobs[i], em);
        };
        std::vector<std::thread> threads;
        for (size_t t = 1; t < workers; ++t) threads.emplace_back(work);
        work();
        for (auto& t : threads) t.join();
    }
#ifdef UMM_DEV_BRIDGE
    QueryPerformanceCounter(&qb);
#endif
    // sent in order; a batch that would pass the budget is left out with all after it (never over it: the game's UI
    // buffers don't refuse, they overflow)
    bool spent = false;
    int midTris = 0;
    for (Job& job : jobs) {
        for (auto& k : job.out) {
            const int tris = static_cast<int>(k.batch.indices.size() / 3);
            if (spent || e.tris + tris > e.budget) {
                spent = true;
                break;
            }
            if (ui_mesh::Draw(widgetRaw, k.batch, job.id)) ++e.drawn, e.tris += tris;
            else ++e.refused;
            if (job.isMid) midTris += tris;
            e.kept.push_back(std::move(k));
        }
        job.out.clear();
    }
    jobs.clear();
#ifdef UMM_DEV_BRIDGE
    QueryPerformanceCounter(&qc);
    static double s_parts[3]{};
    {
        LARGE_INTEGER f{};
        QueryPerformanceFrequency(&f);
        s_parts[0] += (qa.QuadPart - q0.QuadPart) * 1000.0 / f.QuadPart, s_parts[1] += (qb.QuadPart - qa.QuadPart) * 1000.0 / f.QuadPart;
        s_parts[2] += (qc.QuadPart - qb.QuadPart) * 1000.0 / f.QuadPart;
    }
#endif
    e.owner.reset();
    if (midModel && midBlocks > 0) {
        float ratio = static_cast<float>(midTris) / static_cast<float>(midBlocks);
        // (cut short at the budget: more than fits, whatever was sent)
        if (spent) ratio = std::max(ratio, 1.08f * static_cast<float>(kTriBudget - (e.tris - midTris)) / static_cast<float>(midBlocks));
        s_ratio[midLi] = std::max(s_ratio[midLi], std::min(8.0f, ratio));
        if (spent && midLi + 1 < kLods) s_whole = false; // (made again next frame, with coarser blocks)
    }
#ifdef UMM_DEV_BRIDGE
    QueryPerformanceCounter(&q1);
    QueryPerformanceFrequency(&qf);
    static uint64_t s_log = 0;
    static double s_ms = 0.0;
    static int s_n = 0;
    s_ms += (q1.QuadPart - q0.QuadPart) * 1000.0 / qf.QuadPart, ++s_n;
    if (GetTickCount64() - s_log > 2000) {
        if (g_log) g_log("Dev: spin view: %.2f ms a frame to build (%d frames in %llu ms), %zu areas, %d batches, %d triangles, %d refused, middle block %g m%s; dungeon %d floor %d level %d cam %.0f %.0f scale %.1f",
                         s_ms / s_n, s_n, GetTickCount64() - s_log, seen.size(), e.drawn, e.tris, e.refused, (1 << midLi) * 0.5, fine ? "" : ", coarse picture",
                         g_mapDungeon, g_mapFloor, g_mapLevel, g_cam.tx, g_cam.tz, g_cam.scale);
        if (g_log) g_log("Dev: spin view parts: %.2f ms to pick and ask for pictures, %.2f ms to work out the triangles, %.2f ms to send them", s_parts[0] / s_n, s_parts[1] / s_n, s_parts[2] / s_n);
        s_parts[0] = s_parts[1] = s_parts[2] = 0.0;
        s_log = GetTickCount64(), s_ms = 0.0, s_n = 0;
    }
#endif
}

// The drawn surface's height under a spot (false: empty space there). A pin stands on it: the view shows one surface a
// column (roofs and upper storeys are cut away), and a pin left at its own height on a storey that isn't drawn hung in
// the air and slid over the ground as the view turned (the user, 2026-11-25). The highest floor of the columns round
// it, walls' cut tops aside: a chest against a wall stands on the floor.
bool SurfaceY(float x, float z, float& y) {
    float best = -1e9f, own = 0.0f;
    bool wall = false;
    const bool has = Column(x, z, own, &wall);
    for (int dz = -1; dz <= 1; ++dz)
        for (int dx = -1; dx <= 1; ++dx) {
            float h = 0.0f;
            bool w = false;
            if (Column(x + dx * 0.5f, z + dz * 0.5f, h, &w) && !w) best = std::max(best, h);
        }
    if (best > -1e8f) {
        y = best;
        return true;
    }
    if (!has) return false;
    y = own;
    return true;
}

// The surface at a spot is drawn: its area within the view's reach (Draw: 400 m round the middle) and, with Fog on
// Explored, seen. A pin on ground the view leaves out stood alone over empty space ("Pins floating in the air", the
// user, 2026-11-25, on Cinder's Cradle's islands).
bool Shown(float x, float z) {
    if (!g_set) return false;
    const int i = g_set->AreaAt(x, z);
    if (i < 0) return false;
    const auto& a = *g_set->areas[i];
    if (std::fabs(a.x0 + a.w * 0.25f - g_cam.tx) > 400.0f || std::fabs(a.z0 + a.h * 0.25f - g_cam.tz) > 400.0f) return false;
    const std::shared_ptr<const LevelGrid> fog = g_liveGrid[0];
    return !fog || fog->fogMode == 2 || fog->FogAt(x, z) >= 0.03f;
}

// The surface under a spot of the view (root units): what the cursor points at, for the position plate, the ghost pin
// and the turn's pivot. Along that spot's line over the ground, near to far, the first surface that reaches up to it
// (as the far-to-near drawing leaves it on top). False: empty space.
bool Pick(float left, float top, float right, float bottom, float mx, float my, float& x, float& y, float& z) {
    if (!g_on || !g_set) return false;
    const View v(g_cam, left, top, right, bottom);
    const float a = (mx - v.cx) / v.s;
    const float ox = v.c.tx + a * v.rx, oz = v.c.tz + a * v.rz;
    constexpr float kReach = 420.0f, kStep = 0.25f;
    for (float t = -kReach; t <= kReach; t += kStep) {
        const float wx = ox + t * v.fx, wz = oz + t * v.fz;
        float h = 0.0f;
        if (!Column(wx, wz, h)) continue;
        if (v.cy - v.s * (t * v.sinP + (h - v.c.h0) * v.cosP) <= my) {
            x = wx, y = h, z = wz;
            return true;
        }
    }
    return false;
}

// The turn's pivot: the ground at the middle of the view. The view turns round its middle spot at the height h0; left
// at the height the view opened on, a turn over higher or lower ground swung it round a point in the air or under it
// ("the swivel focal point seems strange", the user, 2026-11-25). Taking the surface under the view's middle as the
// spot moves nothing on screen (that surface is at the middle already): called as a turn begins.
void AnchorPivot(float left, float top, float right, float bottom) {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (Pick(left, top, right, bottom, (left + right) * 0.5f, (top + bottom) * 0.5f, x, y, z)) g_cam.tx = x, g_cam.tz = z, g_cam.h0 = y;
}

// The site's traps, doors and switches on the floor shown (the flat dungeon map's own drawing and live state, DrawTraps:
// spike plates, fireball lanes, doors open / shut / locked, switches), each placed where it stands on the drawn
// surface. Their shapes are the flat map's, laid flat to the screen at the view's scale: not yet turned with the
// ground. In the UI pass that draws, under the pins.
void DrawTraps3D(void* widgetRaw, float left, float top, float right, float bottom) {
    if (!g_on || !g_set || !IsVault(g_mapDungeon)) return;
    UpdateTrapLive(g_mapPx, g_mapPy, g_mapPz);
    UpdateFireballs(g_mapPx, g_mapPy, g_mapPz);
    const View v(g_cam, left, top, right, bottom);
    // A spike plate's cells lie on the ground, turned and tilted with it ("fix the spike plates in the 3D dungeon map
    // too", the user, 2026-11-29: they stayed square to the screen as the view turned). All of a plate's corners take
    // the surface's height at the plate's middle, so the plate stays one flat sheet where a wall stands beside it.
    g_trapCellsOnGround = true;
    bool plate = false;
    float plateY = g_cam.h0;
    g_mapTrapKinds = DrawTraps(widgetRaw,
                               [&](float x, float z, float& sx, float& sy) {
                                   float y = g_cam.h0;
                                   if (plate) y = plateY;
                                   else SurfaceY(x, z, y);
                                   v.Project(x, y + 0.2f, z, sx, sy);
                               },
                               g_cam.scale * std::max(0.35f, v.sinP),
                               [&](const Trap& tr) {
                                    if (!TrapShown(tr)) return false;
                                    plate = tr.kind == 1;
                                    if (plate) plateY = g_cam.h0, SurfaceY(tr.x, tr.z, plateY);
                                    return true;
                                },
                               left, top, right, bottom);
    g_trapCellsOnGround = false;
}

// A world spot in the view (root units); false: not in the view
bool ToScreen(float left, float top, float right, float bottom, float x, float y, float z, float& sx, float& sy) {
    if (!g_on) return false;
    const View v(g_cam, left, top, right, bottom);
    v.Project(x, y, z, sx, sy);
    return sx >= left && sx <= right && sy >= top && sy <= bottom;
}

} // namespace spin
