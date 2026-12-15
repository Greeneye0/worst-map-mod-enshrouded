// Included in vein_surface.inl (namespace vein_surface), dev build only, before UpscaleHook.
//
// Copy-back experiment for the HD map's base patches (2026-12-12): a region of the frame's scene colour image copied
// to CPU memory through the engine's own download buffer. Spec, addresses and risks:
// EnshroudedMods\evidence\hd-world-map\readback-spec.md. The engine's image variant (dlRecordImage) has no caller in
// the game, so this is its first use. Two steps, both from the dev op `live grab ...`:
//   "grab probe"        reads and logs what the copy depends on. Touches nothing.
//   "grab <w> <h>"      one copy of the middle w x h pixels; the pixels go to <save folder>\hdgrab.bin
//                       ("HDG1", u32 w, u32 h, u32 format, u32 bytes a pixel, then the rows).
// Everything runs on the render recording thread, inside UpscaleHook, like the game's own download users.
namespace grab {

std::atomic<int> g_ask{0}; // 1: probe; 2: grab to the file; 3: base photo; 4: measure the safe photo area
// the last frame asked with 3: half floats R, G, B, A, linear light. g_resultSeq goes up when one arrives, g_failSeq when not.
std::mutex g_resultLock;
std::vector<uint16_t> g_result;
uint32_t g_resultW = 0, g_resultH = 0;
std::atomic<int> g_resultSeq{0}, g_failSeq{0};
bool g_toMemory = false;
std::atomic<int> g_askW{256}, g_askH{256};

struct Fns {
    uint8_t *create = nullptr, *record = nullptr, *pop = nullptr, *destroy = nullptr;
    uint32_t completedOff = 0; // graphics: completed frame id; current frame id 0x10 before it, staging heap 0x10 after
    bool ok = false, tried = false;
};
Fns g_fn;

bool Find() {
    if (g_fn.tried) return g_fn.ok;
    g_fn.tried = true;
    {
        // (a twin with the same first 92 bytes makes a 0x180 byte object: the download buffer is the 0x288 one)
        std::string sig = "48 89 6C 24 18 56 41 56 41 57 48 81 EC 80 00 00 00 48 8B F2 48 C7 44 24 20 10 00 00 00 48 8B 52 08 4C 8B F1";
        for (int i = 36; i < 92; ++i) sig += " ??";
        sig += " BA 88 02 00 00";
        g_fn.create = FindUnique(sig.c_str());
    }
    g_fn.record = FindUnique("48 89 5C 24 08 48 89 6C 24 10 56 48 81 EC D0 00 00 00 48 8B 84 24 08 01");
    g_fn.pop = FindUnique("48 89 6C 24 18 48 89 74 24 20 57 41 56 41 57 48 81 EC 80 00 00 00 48 83");
    g_fn.destroy = FindUnique("4C 8B DC 49 89 5B 18 57 48 81 EC 90 00 00 00 48 8B 19 48 8B F9 48 85 DB");
    if (const uint8_t* update = FindUnique("48 8B 41 08 45 33 DB 41 8B D3 4C 8B 90 ?? ?? 00 00 48 39 51 28 76 46 45")) ReadCode(update + 13, &g_fn.completedOff, 4);
    g_fn.ok = g_fn.create && g_fn.record && g_fn.pop && g_fn.destroy && g_fn.completedOff >= 0x400 && g_fn.completedOff < 0x1000;
    if (g_log)
        g_log("HD grab: create %p record %p pop %p destroy %p, completed frame at graphics+0x%x: %s", g_fn.create, g_fn.record, g_fn.pop, g_fn.destroy, g_fn.completedOff,
              g_fn.ok ? "found" : "NOT all found, off");
    return g_fn.ok;
}

// The engine's allocator shape: vtable slot 1 allocates, slot 2 frees (the only two the download buffer uses)
struct Alloc {
    void** vtable;
};
void AllocDtor(Alloc*) {}
void* AllocGet(Alloc*, uint64_t size, uint64_t align, uint64_t, uint8_t) { return _aligned_malloc(static_cast<size_t>(size), static_cast<size_t>(std::max<uint64_t>(align, 16))); }
void AllocFree(Alloc*, void* p, uint64_t) { _aligned_free(p); }
void* g_allocVtable[3] = {reinterpret_cast<void*>(&AllocDtor), reinterpret_cast<void*>(&AllocGet), reinterpret_cast<void*>(&AllocFree)};
Alloc g_alloc{g_allocVtable};

struct What {
    Image image{};
    uint8_t* graphics = nullptr;
    uint8_t* heap = nullptr;
    uint32_t width = 0, height = 0, frames = 0, chunk = 0;
    uint8_t format = 0, usage = 0, passOpen = 0, growth = 0;
    uint64_t handlesUsed = 0, handlesMax = 0, current = 0, completed = 0;
    bool upscaled = false;
};

What Look(void* scope, uint8_t* state) {
    What w;
    w.upscaled = GameFn<bool (*)(void*)>(kRvaUpscaled)(state + 0xf38);
    w.image = Read<Image>(state + 0x140); // the scene colour: the one of the frame's images made with TransferSource
    if (!w.image.context || !w.image.id) return w;
    auto* desc = Read<uint8_t*>(reinterpret_cast<void*>(w.image.context + 0x190));
    if (desc) {
        desc += (w.image.id & 0xffff) * 0x30;
        w.width = Read<uint32_t>(desc + 4), w.height = Read<uint32_t>(desc + 8), w.format = Read<uint8_t>(desc + 0x15), w.usage = Read<uint8_t>(desc + 0x16);
    }
    w.graphics = Read<uint8_t*>(reinterpret_cast<void*>(w.image.context + 8));
    if (w.graphics) {
        w.frames = Read<uint32_t>(w.graphics + 0x440);
        w.completed = Read<uint64_t>(w.graphics + g_fn.completedOff), w.current = Read<uint64_t>(w.graphics + g_fn.completedOff - 0x10);
        w.heap = Read<uint8_t*>(w.graphics + g_fn.completedOff + 0x10);
        if (w.heap) w.chunk = Read<uint32_t>(w.heap + 0x14), w.growth = Read<uint8_t>(w.heap + 0x79);
    }
    w.passOpen = Read<uint8_t>(static_cast<uint8_t*>(scope) + 0x20);
    w.handlesUsed = Read<uint64_t>(reinterpret_cast<void*>(w.image.context + 0x2e0)), w.handlesMax = Read<uint64_t>(reinterpret_cast<void*>(w.image.context + 0x2e8));
    return w;
}

void Log(const What& w) {
    if (!g_log) return;
    g_log("HD grab: scene colour %ux%u format 0x%x usage 0x%x (bit 0 = can be copied from), id 0x%llx, upscaler %d; pass open %u; frames in flight %u; frame %llu, completed %llu; staging heap %p chunk %u bytes growth %u; "
          "buffer handles %llu of %llu",
          w.width, w.height, w.format, w.usage, static_cast<unsigned long long>(w.image.id), w.upscaled ? 1 : 0, w.passOpen, w.frames, static_cast<unsigned long long>(w.current), static_cast<unsigned long long>(w.completed),
          static_cast<void*>(w.heap), w.chunk, w.growth, static_cast<unsigned long long>(w.handlesUsed), static_cast<unsigned long long>(w.handlesMax));
}

// one grab at a time
void* g_dl = nullptr;
uint64_t g_recordedFrame = 0;
uint32_t g_w = 0, g_h = 0;
int g_waited = 0;
bool g_popped = false;
struct Region {
    uint8_t aspect;
    uint8_t pad[3];
    uint32_t mip, layer, layers;
    int32_t x, y, z;
    uint32_t w, h, d;
};
static_assert(sizeof(Region) == 0x28, "the engine's region");
struct PopOut {
    void* data;
    uint64_t size, frame, tagA, tagB;
};

void Save(const void* data, uint32_t w, uint32_t h) {
    const std::string path = greeneye::SavePath("hdgrab.bin");
    HANDLE f = CreateFileA(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    const uint32_t head[5] = {0x31474448, w, h, 0x61, 8}; // "HDG1"
    DWORD n = 0;
    WriteFile(f, head, sizeof(head), &n, nullptr);
    WriteFile(f, data, w * h * 8, &n, nullptr);
    CloseHandle(f);
    if (g_log) g_log("HD grab: %ux%u pixels saved to %s", w, h, path.c_str());
}

// A base is square. Keep the original frame when it fits, otherwise
// budget an aligned central square for all download slots together.
struct PhotoArea { uint32_t width, height; };
constexpr PhotoArea PhotoSize(uint32_t width, uint32_t height, uint32_t frames, uint32_t chunk) {
    if (!width || !height || !frames || frames > 8) return {};
    const uint64_t pixels = chunk / 4 / frames / 8;
    if (uint64_t(width)*height <= pixels && width >= height) return {width,height};
    uint32_t lo = 0, hi = std::min(width,height)/16;
    while (lo < hi) {
        const uint32_t mid = lo + (hi-lo+1)/2;
        if (uint64_t(mid)*mid*256 <= pixels) lo = mid;
        else hi = mid-1;
    }
    return {lo*16,lo*16};
}
static_assert(PhotoSize(2560,1440,3,268435456).width == 1440);
static_assert(PhotoSize(3840,2160,3,268435456).height == 1664);
static_assert(PhotoSize(1920,1080,3,268435456).width == 1920);
static_assert(PhotoSize(3840,2160,3,0).height == 0);
std::atomic<float> g_photoFraction{0.f};

// Each frame from UpscaleHook, after the game's own upscale and before the mod's pass
void Tick(void* scope, uint8_t* state) {
    const int ask = g_ask.exchange(0);
    if (!ask && !g_dl) return;
    if (!Find()) return;
    const What w = Look(scope, state);
    if (ask == 4) {
        const auto area = PhotoSize(w.width,w.height,w.frames,w.chunk);
        if (area.height) g_photoFraction = float(area.height)/w.height;
        return;
    }
    if (ask) Log(w);
    if (!w.graphics) return;
    if (g_dl) { // a grab is under way: one pop a frame, then the buffer goes once its frame is through
        if (!g_popped) {
            PopOut out{};
            if (reinterpret_cast<bool (*)(PopOut*, void*)>(g_fn.pop)(&out, g_dl) && out.data) {
                g_popped = true;
                if (g_log) g_log("HD grab: popped after %d frames: %p, slot %llu bytes, frame %llu", g_waited, out.data, static_cast<unsigned long long>(out.size), static_cast<unsigned long long>(out.frame));
                if (g_toMemory) {
                    std::lock_guard<std::mutex> lock(g_resultLock);
                    g_result.resize(static_cast<size_t>(g_w) * g_h * 4);
                    std::memcpy(g_result.data(), out.data, g_result.size() * 2);
                    g_resultW = g_w, g_resultH = g_h;
                    ++g_resultSeq;
                } else Save(out.data, g_w, g_h);
            } else if (++g_waited > 120) {
                g_popped = true;
                if (g_log) g_log("HD grab: nothing came back in 120 frames; given up");
                if (g_toMemory) ++g_failSeq;
            }
            return;
        }
        if (w.completed >= g_recordedFrame + w.frames) {
            At<uint64_t>(g_dl, 0x278) = 0; // (no active entries: the destroy warning reads a name that was never set)
            reinterpret_cast<void (*)(void**)>(g_fn.destroy)(&g_dl);
            g_dl = nullptr;
            if (g_log) g_log("HD grab: download buffer released");
        }
        return;
    }
    if (ask != 2 && ask != 3) return;
    // every condition the engine does not check itself
    const auto area = PhotoSize(w.width,w.height,w.frames,w.chunk);
    const uint32_t gw = ask == 3 ? area.width : std::min<uint32_t>(static_cast<uint32_t>(std::max(16, g_askW.load())), w.width), gh = ask == 3 ? area.height : std::min<uint32_t>(static_cast<uint32_t>(std::max(16, g_askH.load())), w.height);
    const uint64_t entry = static_cast<uint64_t>(gw) * gh * 8;
    const char* why = nullptr;
    if (w.format != 0x61 || !w.width || !w.height) why = "the scene colour is not the format expected";
    else if (!(w.usage & 1)) why = "the scene colour cannot be copied from (no TransferSource)";
    else if (w.image.id & (1ull << 24)) why = "the handle is a view, not an image";
    else if (w.passOpen) why = "a render pass is open here";
    else if (w.frames < 1 || w.frames > 8) why = "frames in flight out of range";
    else if (ask == 3 && (!gh || std::fabs(float(gh)/w.height-g_photoFraction.load()) > 0.00001f))
        why = "base capture dimensions changed or no staging space";
    else if (!w.heap || entry * w.frames > w.chunk / 4) why = "too big for a quarter of the staging chunk";
    else if (w.handlesUsed + 128 >= w.handlesMax) why = "too few dynamic buffer handles left";
    if (why) {
        if (g_log) g_log("HD grab: not done: %s", why);
        if (ask == 3) ++g_failSeq;
        return;
    }
    struct Desc {
        uint8_t tag;
        uint8_t pad[7];
        void* heap;
        uint64_t entrySize;
    } desc{0, {}, w.heap, entry};
    g_dl = reinterpret_cast<void* (*)(Alloc*, const Desc*)>(g_fn.create)(&g_alloc, &desc);
    if (!g_dl) {
        if (g_log) g_log("HD grab: the download buffer was refused (staging heap full?)");
        if (ask == 3) ++g_failSeq;
        return;
    }
    Region region{};
    region.aspect = 1, region.layers = 1, region.d = 1;
    region.x = static_cast<int32_t>((w.width - gw) / 2), region.y = static_cast<int32_t>((w.height - gh) / 2), region.w = gw, region.h = gh;
    uint64_t tag[2] = {0x48444731, 0};
    uint32_t result[2] = {0xff, 0};
    reinterpret_cast<void* (*)(void*, void*, void*, const Image*, const Region*, const uint64_t*)>(g_fn.record)(scope, result, g_dl, &w.image, &region, tag);
    g_recordedFrame = w.current, g_w = gw, g_h = gh, g_waited = 0;
    g_popped = (result[0] & 0xff) != 0; // not recorded: straight to the release
    g_toMemory = ask == 3;
    if (g_popped && g_toMemory) ++g_failSeq;
    if (g_log) g_log("HD grab: copy of %ux%u at %d,%d recorded in frame %llu, result %u", gw, gh, region.x, region.y, static_cast<unsigned long long>(g_recordedFrame), result[0] & 0xff);
}

} // namespace grab
