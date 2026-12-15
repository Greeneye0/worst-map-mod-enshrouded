// The map's terrain shader, made to work turned (Settings > Minimap Rotation > Facing Up).
//
// game38_ui/map_renderer.gpc's MapRenderer fragment shader (the World Map's and minimap's terrain) sizes its contour
// lines with dFdx(uv.x * tiles) * 1024: the map's x per screen pixel along the screen's x. Turned a quarter, that is 0,
// and past it negative, so the lines went and the map read as cloud. fwidth (|dFdx| + |dFdy|) is the same number on
// a map that isn't turned (dFdy of it is 0 then) and stays right turned: one SPIR-V opcode, OpDPdx (207) to
// OpFwidth (209), same operands.
//
// The game makes the map's shader modules at start in FUN_140fe3970(device, out, span {SPIR-V, bytes}).
// The hook hands that one module the changed copy (only the map shader's exact bytes, by size and hash; both its
// rgba and bgra variants are these bytes), so it takes a game start to apply.
namespace map_shader {

constexpr uint64_t kBytes = 18612;
constexpr uint64_t kFnv = 0xd8f171462f3aa77eull; // FNV-1a 64 of the 18612 bytes (build of 2026-11-02)
constexpr size_t kWord = 1785;                   // the OpDPdx instruction
constexpr uint32_t kDPdx = 0x000400CFu, kFwidth = 0x000400D1u;

std::atomic<int> g_swapped{0};

uint64_t Fnv(const uint8_t* p, size_t n) {
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 0x100000001b3ull;
    return h;
}

// The code at *codeSlot (sizeSlot its bytes) when it is the map shader, else null
const uint8_t* MapCode(const uint8_t* const* codeSlot, const uint64_t* sizeSlot) {
    __try {
        const uint8_t* code = *codeSlot;
        if (*sizeSlot != kBytes || !code) return nullptr;
        if (*reinterpret_cast<const uint32_t*>(code + kWord * 4) != kDPdx || Fnv(code, kBytes) != kFnv) return nullptr;
        return code;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

#if defined(UMM_DEV_BRIDGE) || defined(UMM_BASE_PHOTOS)
// The voxel ("brick") shading, made to work with the live view's level cut.
//
// The live view cuts the world level by making the level plane the projection's near plane (map_key_panel.cpp,
// live_view::RenderProjDetour). Everything drew right with it but the voxel world's textures: walls, floors and lava
// came out one plain colour each (seen 2026-11-27; Town Portals saw the same "plain-coloured bricks" with its exit
// clip, 2026-11-09). renderer/bricks/brick_renderer.gpc's fill pass works each pixel back to its place with
// pixelToCameraCenteredMatrix: the pixel itself with its depth, and, for the texture's detail level, the rays through
// the next pixel right and up, each taken as normalize(unproject(vec3(pixel + 1, 0.0))): depth 0, the far plane. With
// the plane-clipped projection depth 0 lies BEHIND the camera on those rays, the rays come out backwards, the surface
// is "crossed" nowhere and the texture is read at its coarsest level: one colour. Any depth in front of the camera
// gives the same ray, so the two 0.0 are replaced by the pixel's own depth: same ray on the game's own projection
// (nothing changes there), a right ray on the clipped one.
//
// Found by its shape, not by its bytes (so a game patch that recompiles the shaders keeps it): in one function, a
// vec3(float, float, D) with D = the first component of an image fetch, then vec3(v.x, v.y, 0.0) of one vec2 v: that
// 0.0 operand becomes D. The game's 1,485 shader modules of 2026-11-27 have that shape in 18, all of them
// brick_renderer.gpc's (its 16 fill variants and two more), twice in each.
std::atomic<int> g_brickFixed{0}, g_brickSeen{0};
// (the count outlives a hot reload of the mod: the modules stay as they were made at the game's start)
volatile LONG* BrickKept() {
    static volatile LONG* kept = nullptr;
    if (!kept) {
        const GreeneyeHost* host = greeneye::Host();
        if (host && host->keep) kept = static_cast<volatile LONG*>(host->keep("unlock-map-markers.brick-rays.v1", sizeof(LONG)));
    }
    return kept;
}
// Fills `patch` with up to `room` word indices and `with` with the id to write there; returns how many (0: not that shape)
int BrickRayWords(const uint32_t* w, size_t words, uint32_t* patch, uint32_t* with, int room) {
    int found = 0;
    uint32_t* src = nullptr;
    uint8_t* flag = nullptr; // 1 const 0.0, 2 image fetch, 4 the fetch's first component, 8 vec3 type, 0x10 / 0x20 component x / y of src[id]
    __try {
        if (words < 2000 || w[0] != 0x07230203u) return 0;
        const uint32_t bound = w[3];
        if (bound < 16 || bound > 200000) return 0;
        src = static_cast<uint32_t*>(std::calloc(bound, sizeof(uint32_t)));
        flag = static_cast<uint8_t*>(std::calloc(bound, 1));
        if (src && flag) {
            uint32_t tfloat = 0, depth = 0;
            for (size_t i = 5; i < words;) {
                const uint32_t wc = w[i] >> 16, op = w[i] & 0xffff;
                if (wc == 0 || i + wc > words) break;
                const uint32_t* a = w + i + 1;
                if (op == 22 && wc == 3 && a[1] == 32 && !tfloat) tfloat = a[0];
                else if (op == 23 && wc == 4 && a[1] == tfloat && a[2] == 3 && a[0] < bound) flag[a[0]] |= 8;
                else if (op == 43 && wc == 4 && a[0] == tfloat && a[2] == 0 && a[1] < bound) flag[a[1]] |= 1;
                else if (op == 46 && wc == 3 && a[0] == tfloat && a[1] < bound) flag[a[1]] |= 1;
                else if (op == 95 && wc >= 5 && a[1] < bound) flag[a[1]] |= 2;
                else if (op == 81 && wc == 5 && a[0] == tfloat && a[1] < bound && a[2] < bound) {
                    src[a[1]] = a[2];
                    if (a[3] == 0) flag[a[1]] |= 0x10 | ((flag[a[2]] & 2) ? 4 : 0);
                    else if (a[3] == 1) flag[a[1]] |= 0x20;
                } else if (op == 54) depth = 0;
                else if (op == 80 && wc == 6 && a[0] < bound && (flag[a[0]] & 8) && a[2] < bound && a[3] < bound && a[4] < bound) {
                    if (flag[a[4]] & 4) depth = a[4];
                    else if ((flag[a[4]] & 1) && depth && (flag[a[2]] & 0x10) && (flag[a[3]] & 0x20) && src[a[2]] == src[a[3]] && src[a[2]]) {
                        if (found < room) patch[found] = static_cast<uint32_t>(i + 5), with[found] = depth;
                        ++found;
                    }
                }
                i += wc;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        found = 0;
    }
    std::free(src), std::free(flag);
    return found;
}
bool BrickSlots(const uint8_t* const* codeSlot, const uint64_t* sizeSlot, const uint8_t*& code, uint64_t& bytes) {
    __try {
        code = *codeSlot, bytes = *sizeSlot;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
// The module's code with the rays fixed (kept for good: 18 modules, 1.3 MB), or null when it is not that shader
const uint8_t* BrickCode(const uint8_t* const* codeSlot, const uint64_t* sizeSlot) {
    const uint8_t* code = nullptr;
    uint64_t bytes = 0;
    if (!BrickSlots(codeSlot, sizeSlot, code, bytes)) return nullptr;
    if (!code || bytes < 30000 || bytes > 400000 || (bytes & 3)) return nullptr;
    uint32_t patch[4], with[4];
    const int n = BrickRayWords(reinterpret_cast<const uint32_t*>(code), static_cast<size_t>(bytes / 4), patch, with, 4);
    if (n != 2) return nullptr;
    ++g_brickSeen;
    auto* copy = static_cast<uint32_t*>(std::malloc(static_cast<size_t>(bytes)));
    if (!copy) return nullptr;
    std::memcpy(copy, code, static_cast<size_t>(bytes));
    for (int i = 0; i < n; ++i) copy[patch[i]] = with[i];
    return reinterpret_cast<const uint8_t*>(copy);
}
// The level cut can be used: the voxel shading's modules were changed at this game's start
bool BrickRaysFixed() {
    volatile LONG* kept = BrickKept();
    return (kept ? *kept : g_brickFixed.load()) >= 2; // (the game makes the variants it uses: 2 seen at a start, 2026-11-27)
}
#else
bool BrickRaysFixed() { return false; } // (release: the level cut's shader patch is dev only; the base photos need no cut)
#endif

// The game has three makers of shader modules, each with the code and its size at its own place:
// A FUN_140fd3b90(device, desc): +0x10 code, +0x18 bytes; B FUN_140fe2c10(device, desc): +8 code, +0x10 bytes;
// C FUN_140fe3970(device, out, span): span {code, bytes}
using MakeFn = void* (*)(void*, void*, void*);
MakeFn g_orig[3] = {};
std::atomic<int> g_calls[3];

template <int K, size_t CodeAt, size_t SizeAt, int Arg>
void* Make(void* a, void* b, void* c) {
    greeneye::Lease lease;
    ++g_calls[K];
    uint8_t* desc = static_cast<uint8_t*>(Arg == 1 ? b : c);
    auto** codeSlot = reinterpret_cast<const uint8_t**>(desc + CodeAt);
    const uint8_t* code = lease && desc ? MapCode(codeSlot, reinterpret_cast<const uint64_t*>(desc + SizeAt)) : nullptr;
#if defined(UMM_DEV_BRIDGE) || defined(UMM_BASE_PHOTOS)
    if (!code && lease && desc) {
        if (const uint8_t* fixed = BrickCode(codeSlot, reinterpret_cast<const uint64_t*>(desc + SizeAt))) {
            const uint8_t* own = *codeSlot;
            *codeSlot = fixed;
            void* made = g_orig[K](a, b, c);
            *codeSlot = own;
            const int count = ++g_brickFixed;
            if (volatile LONG* kept = BrickKept()) InterlockedIncrement(kept);
            if (g_log && (count <= 2 || count == 16 || count == 18)) g_log("Brick shader: neighbour rays fixed for the level cut (maker %c, module %d)", 'A' + K, count);
            return made;
        }
    }
#endif
    if (!code) return g_orig[K](a, b, c);
    // The changed copy for this one call (the driver copies the code into its module)
    static uint32_t patched[kBytes / 4];
    std::memcpy(patched, code, kBytes);
    patched[kWord] = kFwidth;
    *codeSlot = reinterpret_cast<const uint8_t*>(patched);
    void* result = g_orig[K](a, b, c);
    *codeSlot = code;
    const int n = ++g_swapped;
    if (g_log) g_log("Map shader: the terrain's contour lines made to work turned (maker %c, module %d)", 'A' + K, n);
    return result;
}

void Install() {
    struct Site {
        const char* pattern;
        size_t length; // whole instructions
        void* detour;
    };
    // Only C makes the map's modules (the game start of 2026-11-12: A 793 modules, B 0, C 1090, the map shader by C)
    const Site sites[1] = {
        // sub rsp, 88h; mov r9, [r8]; test r9, r9
        {"48 81 EC 88 00 00 00 4D 8B 08 4D 85 C9 0F 84 ?? ?? ?? ?? 49 8B 40 08 0F 57 C0 4C 8B 81 ?? 12 00 00 0F 11 44 24 38 48 "
         "89 44 24 38 48 8B 81 ?? 07",
         13, reinterpret_cast<void*>(&Make<2, 0x00, 0x08, 2>)},
    };
    uint8_t* fn = M.shader ? M.shaderMaker : nullptr; // (layout_table.cpp: sites[0].pattern)
    if (fn) g_orig[2] = reinterpret_cast<MakeFn>(InstallHook(fn, sites[0].detour, sites[0].length));
#if defined(UMM_DEV_BRIDGE) || defined(UMM_BASE_PHOTOS)
    // (dev: maker A too, for the brick shader's compute modules; push rdi; push r14; sub rsp, 88h; cmp qword [rdx + 18h], 0)
    uint8_t* fnA = M.shaderMakerA;
    if (fnA) g_orig[0] = reinterpret_cast<MakeFn>(InstallHook(fnA, reinterpret_cast<void*>(&Make<0, 0x10, 0x18, 1>), 16)); // (whole instructions, 12 at least)
    if (g_log) g_log("Brick shader: maker A hook %s", g_orig[0] ? "ready" : "not found");
#endif
    if (g_log)
        g_log("Map shader: %s", g_orig[2] ? "hook ready (applies at game start)"
                                         : "not found in this game build; the turned minimap loses its contour lines");
}

#ifdef UMM_DEV_BRIDGE
// dev: how many modules each maker made since the hooks went in (logged once a minute or so with the minimap)
void LogCalls() {
    static uint64_t last = 0;
    if (!g_log || GetTickCount64() - last < 60000) return;
    last = GetTickCount64();
    g_log("Map shader: modules made A %d, B %d, C %d; map shader swapped %d", g_calls[0].load(), g_calls[1].load(),
          g_calls[2].load(), g_swapped.load());
}
#endif

// The terrain shader was changed at this game's start (else the turned minimap has no contour lines past ~70 deg)
bool Turnable() { return g_swapped.load() > 0; }

} // namespace map_shader
