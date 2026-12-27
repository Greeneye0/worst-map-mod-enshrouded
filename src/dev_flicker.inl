// Dev builds only (map op "flicker" on / off / read): do the World Map's pins stand still? Every pin the game draws is
// noted in the pass that reaches the screen (its place, its look, left out by the locator) and compared with the frame
// before at the same zoom. A pin that jumps, comes and goes or changes its look while nothing was touched is one that
// flickers on screen; screenshots miss it.
namespace dev_flicker {
struct Pin {
    uint64_t key;
    float x, y;
    float wx, wz;
    uint32_t type, orig;
    bool skipped;
};
bool g_active = false;
std::vector<Pin> g_now, g_before;
float g_zoomNow = 0.0f, g_zoomBefore = 0.0f;
unsigned g_frames = 0, g_jumps = 0, g_comeAndGo = 0, g_looks = 0, g_logged = 0;
float g_worst = 0.0f;
std::unordered_map<uint64_t, unsigned> g_perPin;

void Reset() {
    g_frames = g_jumps = g_comeAndGo = g_looks = g_logged = 0;
    g_worst = 0.0f;
    g_perPin.clear(), g_now.clear(), g_before.clear();
}
void Report() {
    if (!g_log) return;
    g_log("Flicker: %u frames at zoom %.4f, %zu pins: %u jumps on %zu pin(s) (worst %.1f px), %u shown/gone, %u looks",
          g_frames, g_zoomNow, g_before.size(), g_jumps, g_perPin.size(), g_worst, g_comeAndGo, g_looks);
}
// The start of a pass over the map's pins: the last one is complete
void Pass(float zoom) {
    if (!g_active) return;
    if (!g_now.empty()) {
        if (!g_before.empty() && std::fabs(g_zoomNow - g_zoomBefore) < 1e-6f) {
            ++g_frames;
            std::unordered_map<uint64_t, const Pin*> old;
            for (const Pin& p : g_before) old.emplace(p.key, &p);
            for (const Pin& p : g_now) {
                auto it = old.find(p.key);
                if (it == old.end()) {
                    ++g_comeAndGo;
                    if (g_log && g_logged < 60) ++g_logged, g_log("Flicker: pin %08x (%08x) at %.0f,%.0f came", p.type, p.orig, p.wx, p.wz);
                    continue;
                }
                const Pin& o = *it->second;
                const float d = std::hypot(p.x - o.x, p.y - o.y);
                if (d > 0.25f) {
                    ++g_jumps, ++g_perPin[p.key], g_worst = std::max(g_worst, d);
                    if (g_log && g_logged < 60)
                        ++g_logged, g_log("Flicker: pin %08x (%08x) at %.0f,%.0f jumped %.1f,%.1f px", p.type, p.orig,
                                          p.wx, p.wz, p.x - o.x, p.y - o.y);
                }
                if (p.type != o.type || p.skipped != o.skipped) {
                    ++g_looks;
                    if (g_log && g_logged < 60)
                        ++g_logged, g_log("Flicker: pin (%08x) at %.0f,%.0f look %08x -> %08x%s", p.orig, p.wx, p.wz, o.type, p.type,
                                          p.skipped != o.skipped ? (p.skipped ? ", hidden by the locator" : ", back from the locator") : "");
                }
                old.erase(it);
            }
            for (const auto& gone : old) {
                ++g_comeAndGo;
                if (g_log && g_logged < 60) ++g_logged, g_log("Flicker: pin %08x (%08x) at %.0f,%.0f went", gone.second->type, gone.second->orig,
                                                             gone.second->wx, gone.second->wz);
            }
        }
        g_before.swap(g_now), g_zoomBefore = g_zoomNow;
        g_now.clear();
    }
    g_zoomNow = zoom;
}
void Note(const uint8_t* pin) {
    __try {
        const uint8_t* m = *reinterpret_cast<const uint8_t* const*>(pin + 8);
        const uint8_t* type = *reinterpret_cast<const uint8_t* const*>(pin + 0x10);
        if (!m || !type) return;
        // (its place and its number: slots move when the game's list grows)
        const uint64_t key = (static_cast<uint64_t>(*reinterpret_cast<const uint32_t*>(m)) << 32 |
                              *reinterpret_cast<const uint32_t*>(m + 4)) ^ *reinterpret_cast<const uint64_t*>(m + 0x10) * 0x9e3779b97f4a7c15ULL ^
                             *reinterpret_cast<const uint64_t*>(m + 0x20) * 0xc2b2ae3d27d4eb4fULL;
        g_now.push_back({key, *reinterpret_cast<const float*>(pin + 0x1c), *reinterpret_cast<const float*>(pin + 0x20),
                         static_cast<float>(*reinterpret_cast<const int32_t*>(m + 0x14)),
                         static_cast<float>(*reinterpret_cast<const int32_t*>(m + 0x24)),
                         *reinterpret_cast<const uint32_t*>(type + 0x10), GetMarkerOrigTypeHash(m), false});
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
void Skipped() { // (the pin being drawn is under the locator)
    if (g_active && !g_now.empty()) g_now.back().skipped = true;
}
bool Op(const char* value) {
    if (std::strncmp(value, "step ", 5) == 0) return g_devZoomStep = std::atoi(value + 5), true;
    if (std::strncmp(value, "pan ", 4) == 0) return std::sscanf(value + 4, "%f,%f", &g_devPan[0], &g_devPan[1]) == 2;
    if (std::strncmp(value, "select ", 7) == 0) return std::sscanf(value + 7, "%f,%f", &g_devSelect[0], &g_devSelect[1]) == 2;
    if (std::strcmp(value, "read") == 0) return Report(), Reset(), true;
    if (std::strcmp(value, "on") != 0 && std::strcmp(value, "off") != 0) return false;
    Reset();
    g_active = std::strcmp(value, "on") == 0;
    return true;
}
} // namespace dev_flicker
