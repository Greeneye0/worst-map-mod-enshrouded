// Your tombstones with G G (included in chest_glow.inl, after the creature copies; IsaacOscar, Nexus 2026-12-28).
//
// A tombstone has no render model for the outline highlight to go on: its effect draws the stone (glow_state.h), and the
// effect system makes no render instance. So the stone's model is made as an instance of its own, where the tombstone
// stands and the way it is turned, lit in the chests' color and moved toward the eye like the creatures' copies: it
// covers the real stone and shows through walls. It goes with the glow, when the tombstone is emptied, and before a hot
// reload.
constexpr unsigned kMaxGraves = 8;
struct GraveCopy {
    size_t group = 0;     // its marker (g_markers)
    uint64_t until = 0;
    Spatial source{};     // the tombstone's own transform
    void* renderer = nullptr;
    uint32_t handle = 0;  // the copy (0: none now)
    uint8_t* instance = nullptr;
    bool loaded = false;  // its model has been loaded: seen from then on
    glow_state::RendererWatch watch;
};
GraveCopy g_graves[kMaxGraves]; // (g_lock)
unsigned g_graveCount = 0;
volatile LONG g_graveCopies = 0; // counted in g_proxyCount too

void ForgetGraveCopy(GraveCopy& g) {
    if (!g.handle) return;
    g.handle = 0, g.instance = nullptr;
    InterlockedDecrement(&g_graveCopies);
    InterlockedDecrement(&g_proxyCount);
}

void RemoveGraveCopy(GraveCopy& g) {
    if (g.handle && g_instance(g.renderer, g.handle, true) == g.instance) {
        Span handles{&g.handle, 1};
        g_delete(g.renderer, &handles);
    }
    ForgetGraveCopy(g);
}

// The renderer whose camera is the player's (not a preview's).
bool PlayersRenderer(void* renderer, double eye[3], double forward[3]) {
    double camera[3], ahead[3];
    float view[16];
    uint8_t* client = g_proxyClient.load(std::memory_order_relaxed);
    auto* cam = Read<uint8_t*>(renderer, 0x40);
    if (!client || !cam || !EyeFromCamera(Read<Spatial>(cam, 0x8d0), camera, ahead)) return false;
    std::memcpy(view, client + 0x1d20, sizeof(view));
    if (!EyeFromView(view, eye, forward)) return false;
    double d2 = 0;
    for (int j = 0; j < 3; ++j) d2 += (camera[j] - eye[j]) * (camera[j] - eye[j]);
    return d2 < 25.0; // (a frame apart)
}

// At the end of a render system's iteration (g_lock held by the caller).
void UpdateGraves(void* renderer, uint64_t now) {
    double eye[3], forward[3];
    const bool players = g_graveCount && ProxiesReady() && PlayersRenderer(renderer, eye, forward);
    for (unsigned i = 0; i < g_graveCount;) {
        GraveCopy& g = g_graves[i];
        if (g.handle && g.renderer == renderer && g_instance(renderer, g.handle, true) != g.instance) ForgetGraveCopy(g);
        if (!g.handle) g.watch = {};
        else if (g.watch.Gone(g.renderer == renderer, now)) ForgetGraveCopy(g), g.loaded = false; // went with its world
        if (g.until <= now || g_dropProxies) {
            if (g.handle && g.renderer == renderer) RemoveGraveCopy(g);
            if (!g.handle) g = g_graves[--g_graveCount];
            else ++i;
            continue;
        }
        ++i;
        if (!players) continue;
        Spatial transform = g.source;
        if (!PerspectiveProxy(eye, forward, transform, glow_state::kTombstoneRadius)) { // behind the camera, or at arm's length
            if (g.renderer == renderer) RemoveGraveCopy(g);
            continue;
        }
        const bool created = !g.handle;
        if (created) {
            g.handle = g_create(renderer, glow_state::kTombstoneModel, &transform);
            if (!g.handle) continue;
            g.renderer = renderer, g.instance = g_instance(renderer, g.handle, true);
            InterlockedIncrement(&g_graveCopies);
            InterlockedIncrement(&g_proxyCount);
        }
        if (g.renderer != renderer) continue;
        Span handles{&g.handle, 1}, transforms{&transform, 1};
        if (created || !g_proxyFinal) g_transform(renderer, &handles, &transforms, created);
        Set(renderer, g.handle, kGroup);
        if (!g.loaded) {
            auto* resource = g.instance ? Read<uint8_t*>(g.instance, 0x108) : nullptr;
            g.loaded = resource && Read<uint8_t*>(resource, 0x38);
            if (g.loaded && g_log) g_log("Chest glow: tombstone copy %08x shown", g.handle);
        }
    }
}

// Right before the frame is staged, with this frame's camera (g_lock held by the caller).
void PlaceGraves(void* renderer, const double eye[3], const double forward[3]) {
    for (unsigned i = 0; i < g_graveCount; ++i) {
        GraveCopy& g = g_graves[i];
        if (!g.handle || g.renderer != renderer || g_instance(renderer, g.handle, true) != g.instance) continue;
        Spatial transform = g.source;
        if (!PerspectiveProxy(eye, forward, transform, glow_state::kTombstoneRadius)) continue;
        Span handles{&g.handle, 1}, transforms{&transform, 1};
        g_transform(renderer, &handles, &transforms, false);
    }
}

// Whether that marker's stone is lit itself, so it needs no ring with an icon (UI thread).
bool GraveShown(size_t group) {
    bool shown = false;
    AcquireSRWLockShared(&g_lock);
    for (unsigned i = 0; i < g_graveCount; ++i) shown |= g_graves[i].group == group && g_graves[i].until && g_graves[i].loaded;
    ReleaseSRWLockShared(&g_lock);
    return shown;
}

// The tombstone at a map marker: its entity's transform (position, rotation, scale), from the client registry.
bool FindTombstone(uint8_t* reg, const float marker[3], Spatial& out) {
    __try {
        float best = -1.0f;
        ForEachEcsEntity(reg, [&](uint8_t* rec) {
            float p[3];
            if (!EcsPosition(rec, g_waterTypes.position, p)) return;
            const float off = glow_state::FromMarker(marker, p);
            if (off < 0.0f || (best >= 0.0f && off >= best)) return;
            if (!glow_state::IsTombstone(*reinterpret_cast<const uint8_t* const*>(rec + 0x28))) return;
            std::memcpy(&out, EcsComponent(rec, g_waterTypes.position), sizeof(out)); // (0x38 bytes: EcsPosition checked)
            best = off;
        });
        return best >= 0.0f;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

void SetGrave(size_t group, const Spatial& source, uint64_t until) {
    AcquireSRWLockExclusive(&g_lock);
    unsigned i = 0;
    while (i < g_graveCount && std::memcmp(g_graves[i].source.position, source.position, sizeof(source.position)) != 0) ++i;
    if (i == g_graveCount && g_graveCount < kMaxGraves) g_graves[g_graveCount++] = GraveCopy{};
    if (i < g_graveCount) g_graves[i].source = source, g_graves[i].group = group, g_graves[i].until = until;
    ReleaseSRWLockExclusive(&g_lock);
}

// One marker's stone, or every one: no longer lit (its copy is deleted in the next render pass).
void EndGraves(size_t group, bool all = false) {
    AcquireSRWLockExclusive(&g_lock);
    for (unsigned i = 0; i < g_graveCount; ++i)
        if (all || g_graves[i].group == group) g_graves[i].until = 0;
    ReleaseSRWLockExclusive(&g_lock);
}
