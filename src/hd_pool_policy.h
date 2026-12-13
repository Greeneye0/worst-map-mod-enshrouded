// Pure scheduling policy shared with the offline stress test.
#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include <algorithm>
namespace hd_pool_policy {
constexpr size_t kSlots = 384; // (96 ran full on the World Map: the desk, roads and ground together; 192 -> 384 when the HD detail
                                // went by real screen pixels, 2026-12-12: up to 160 HD tiles on a 4K screen; 96 MB of GPU images)
constexpr uint32_t kPixels = 256, kBytes = kPixels * kPixels * 4;
constexpr uint32_t kUploadsPerFrame = 8; // (4 took ~40 frames to fill a 4K screen of HD tiles, 2026-12-12)
struct Slot {
    uint64_t key{}, pending{}, lastUse{}, readyFrame{};
    bool valid{}, queued{};
};
// Maximum intersected tiles at any alignment, including both partial
// edges. Basing detail on the current origin made a pan toggle resolution.
inline int Coverage(float extent, float tile, int across) {
    if (!(extent > 0) || !(tile > 0)) return across;
    return 1 + int(std::min(float(across-1), std::ceil(extent/tile)));
}
// A pending HD upload is only a CPU request. Never touch a submitted
// image or cancel a request still being refreshed by the UI.
inline bool Stale(const Slot& s, uint64_t frame, uint32_t framesInFlight) {
    return s.queued && frame > s.lastUse && frame - s.lastUse > framesInFlight + 2;
}
inline bool Retired(const Slot& s, uint64_t frame, uint32_t framesInFlight) {
    // The native uploader provides GPU synchronization. This guard additionally
    // protects UI commands built on the CPU before they reach the renderer.
    return !s.queued && (!s.valid || (frame > s.lastUse && frame - s.lastUse > framesInFlight + 2));
}
inline int Find(const Slot* slots, uint64_t key) {
    for (size_t i=0;i<kSlots;++i)
        if ((slots[i].valid && slots[i].key==key) || (slots[i].queued && slots[i].pending==key)) return int(i);
    return -1;
}
// A hint only. Validate against the live slot on every hit, including pending
// uploads, so reuse, a scene change or a hot reload needs no invalidation pass.
struct Lookup {
    uint16_t hints[4096]{};
    int Locate(const Slot* slots, uint64_t key) {
        auto& index = hints[((key ^ (key >> 32)) * 0x9e3779b97f4a7c15ull) >> 52];
        const Slot& s = slots[index];
        if ((s.valid && s.key == key) || (s.queued && s.pending == key)) return index;
        const int found = Find(slots, key);
        if (found >= 0) index = static_cast<uint16_t>(found);
        return found;
    }
};
inline int Victim(const Slot* slots, uint64_t frame, uint32_t framesInFlight) {
    int best=-1;
    for (size_t i=0;i<kSlots;++i) if(Retired(slots[i],frame,framesInFlight)) {
        if(!slots[i].valid)return int(i);
        if(best<0 || slots[i].lastUse<slots[best].lastUse)best=int(i);
    }
    return best;
}
}
