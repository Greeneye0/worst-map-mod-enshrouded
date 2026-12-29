// Pure scheduling policy shared with the offline stress test.
#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
#include <algorithm>
namespace hd_pool_policy {
constexpr size_t kBaseSlots = 384; // (96 ran full on the World Map: the desk, roads and ground together; 192 -> 384 when the HD detail
                                // went by real screen pixels, 2026-12-12: up to 160 HD tiles on a 4K screen; 96 MB of GPU images)
constexpr size_t kSlots = 640; // the most there can be: 160 MB of GPU images, only where 8 px a metre pictures meet a screen that shows them
constexpr uint32_t kPixels = 256, kBytes = kPixels * kPixels * 4;
constexpr uint32_t kUploadsPerFrame = 8; // (4 took ~40 frames to fill a 4K screen of HD tiles, 2026-12-12)
// 8 px a metre fills a 4K screen with 340 tiles: 43 frames at 8, however fast they are decoded, while 8 uploads take
// 0.14 ms (measured 2026-12-29). More of them, as long as the game's own upload buffer (a ring of 88 MB for the frames the
// graphics card still works on, which cannot grow) is less than half full; 8 where that cannot be read.
constexpr uint32_t kUploadsMost = 24;
inline uint32_t UploadsFor(uint64_t used, uint64_t capacity) {
    return capacity >= uint64_t{16} * kUploadsMost * kBytes / 2 && used <= capacity && used < capacity / 2 ? kUploadsMost : kUploadsPerFrame;
}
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
// The map's closest zoom, px a metre in the game's own UI units (1,080 a screen height)
constexpr float kClosestZoom = 3.2f;
// The coarsest detail level that still has about a picture pixel for a screen pixel is the one drawn; this says whether
// the finest of the pack is ever that one here. finest, next: px a metre of the pack's first two levels.
inline bool FinestShows(float next, float screenPixelsPerUnit) { return next > 0 && next < kClosestZoom * screenPixelsPerUnit * 0.75f; }
// Pictures of 8 px a metre at the closest zoom of a 4K screen take 20 x 12 tiles, up to 24 x 14 a little further out,
// where the 160 a screen the pool of 384 was made for sent the map back to 4 px a metre (IsaacOscar, 2026-12-28: "it
// looks like it's 4PPM"). Every other pack and screen keeps the smaller pool.
inline size_t SlotsFor(float finest, float next, float screenPixelsPerUnit) { return finest > 6.0f && FinestShows(next, screenPixelsPerUnit) ? kSlots : kBaseSlots; }
// Whether a detail level's tiles fit on the pool: cols x rows is the most any place of the view takes, wide x high the average
inline bool Fits(int cols, int rows, float wide, float high, size_t slots) {
    if (slots > kBaseSlots) return cols * rows <= 340;
    return cols * rows <= 160 || (cols * rows <= 180 && wide * high <= 160.0f);
}
// Decoded tiles kept in memory: two or three screens of them
inline size_t TilesKept(size_t slots) { return slots > kBaseSlots ? 900 : 576; }
// Threads that decode and paint tiles, by the processor cores the game may use: four took all of a small processor for a
// moment (a frame of 119 ms on two cores, 22 ms on four, 2026-12-29).
inline int Workers(int cores) { return cores <= 4 ? 2 : cores <= 6 ? 3 : 4; }
// The detail level a base photo is taken for: the finest one this screen is ever drawn with, but 4 px a metre at least (as
// before 8 px a metre pictures came). A photo of 8 px a metre weighs four times as much in memory and on disk, and only a
// screen from about 3,200 pixels wide shows them. ppm(k): px a metre of level k, the finest first.
template <typename Ppm> int PhotoLevel(int levels, float screenPixelsPerUnit, Ppm ppm) {
    int k = 0;
    while (k + 1 < levels && ppm(k) > 6.0f && ppm(k + 1) > 3.0f && !FinestShows(ppm(k + 1), screenPixelsPerUnit)) ++k;
    return k;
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
inline int Find(const Slot* slots, uint64_t key, size_t count = kSlots) {
    for (size_t i=0;i<count;++i)
        if ((slots[i].valid && slots[i].key==key) || (slots[i].queued && slots[i].pending==key)) return int(i);
    return -1;
}
// A hint only. Validate against the live slot on every hit, including pending
// uploads, so reuse, a scene change or a hot reload needs no invalidation pass.
struct Lookup {
    uint16_t hints[4096]{};
    int Locate(const Slot* slots, uint64_t key, size_t count = kSlots) {
        auto& index = hints[((key ^ (key >> 32)) * 0x9e3779b97f4a7c15ull) >> 52];
        const Slot& s = slots[index]; // (a hint past count is an empty slot)
        if (index < count && (s.valid && s.key == key) || (s.queued && s.pending == key)) return index;
        const int found = Find(slots, key, count);
        if (found >= 0) index = static_cast<uint16_t>(found);
        return found;
    }
};
inline int Victim(const Slot* slots, uint64_t frame, uint32_t framesInFlight, size_t count = kSlots) {
    int best=-1;
    for (size_t i=0;i<count;++i) if(Retired(slots[i],frame,framesInFlight)) {
        if(!slots[i].valid)return int(i);
        if(best<0 || slots[i].lastUse<slots[best].lastUse)best=int(i);
    }
    return best;
}
}
