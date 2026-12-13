// Pure scheduling policy shared with the offline stress test.
#pragma once
#include <cstdint>
#include <cstddef>
namespace hd_pool_policy {
constexpr size_t kSlots = 384; // (96 ran full on the World Map: the desk, roads and ground together; 192 -> 384 when the HD detail
                                // went by real screen pixels, 2026-12-12: up to 160 HD tiles on a 4K screen; 96 MB of GPU images)
constexpr uint32_t kPixels = 256, kBytes = kPixels * kPixels * 4;
constexpr uint32_t kUploadsPerFrame = 8; // (4 took ~40 frames to fill a 4K screen of HD tiles, 2026-12-12)
struct Slot {
    uint64_t key{}, pending{}, lastUse{}, readyFrame{};
    bool valid{}, queued{};
};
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
inline int Victim(const Slot* slots, uint64_t frame, uint32_t framesInFlight) {
    int best=-1;
    for (size_t i=0;i<kSlots;++i) if(Retired(slots[i],frame,framesInFlight)) {
        if(!slots[i].valid)return int(i);
        if(best<0 || slots[i].lastUse<slots[best].lastUse)best=int(i);
    }
    return best;
}
}
