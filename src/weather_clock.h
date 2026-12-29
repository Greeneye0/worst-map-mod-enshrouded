#pragma once
// The weather's own clock, for the Weather word under the minimap.
//
// The game answers "what is the weather here" (WeatherAt) only for a time on its weather clock, which it keeps where the
// mod can't reach it. Every moving layer of weather gives it back: the renderer holds where the layer is now, and it
// moves in a straight line from its start since its start time, so now = start time + distance / speed.
//
// Every offset comes from the game's code (layout_table.cpp, "weather.*"). Until 2026-12-29 they were numbers in here,
// and one of them (renderer -> scene) moved with the 2026-12-01 update: no clock, and the word was always "Clear".
//
// Plain memory reads; the caller guards them. Tested by tests/test_weather_clock.cpp.
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace weather_clock {

struct Layout {
    // the weather system: its layers (pages of slots by handle), the handles in use, the renderer
    uint64_t pages, pageCount, shift, mask, handles, handleCount, renderer;
    // a layer (after the slot's generation): start x / z (32.32), speed (m/s), start time (ns), what the renderer calls it
    uint64_t startX, startZ, speed, startTime, drawn;
    // renderer -> scene -> the drawn layers (pages of slots), and in a slot the place where the layer is now (x, z floats)
    uint64_t scene, drawnLayers, drawnPages, drawnPageCount, drawnShift, drawnMask, drawnStride, drawnData, drawnPlace;
};

constexpr size_t kLayerStride = 0x50; // the game builds it from two shifts (x5, x16), so no single number to read
constexpr size_t kLayerData = 8;      // a slot's generation, then the layer

enum class Result {
    Found,    // the clock is in outNs
    NoLayers, // no weather is running at all (switched off in the world's settings): the sky is clear
    NoClock,  // layers, but none that gives the clock
};

template <class T> T At(const uint8_t* p, uint64_t offset) { return *reinterpret_cast<const T*>(p + offset); }

// The slot a handle (index low 16 bits, generation high 16) names, or null.
inline const uint8_t* Slot(const uint8_t* pages, uint64_t pageCount, uint8_t shift, uint64_t mask, size_t stride, uint32_t handle)
{
    if (!pages || !handle || shift > 31 || !stride) return nullptr;
    const uint32_t index = handle & 0xffffu;
    const uint64_t page = index >> shift, slot = index & mask;
    if (page >= pageCount) return nullptr;
    const uint8_t* record = pages + page * 0x40;
    const uint8_t* slots = At<const uint8_t*>(record, 8);
    if (!slots || slot >= At<uint64_t>(record, 0x10)) return nullptr;
    const uint8_t* s = slots + slot * stride;
    return (At<uint32_t>(s, 0) & 0x7fffffffu) == (handle >> 16) ? s : nullptr;
}

inline Result Now(const uint8_t* system, const Layout& w, int64_t& outNs)
{
    if (!system) return Result::NoClock;
    const uint64_t count = At<uint64_t>(system, w.handleCount);
    if (count == 0) return Result::NoLayers;
    const auto* handles = At<const uint32_t*>(system, w.handles);
    const uint8_t* renderer = At<const uint8_t*>(system, w.renderer);
    const uint8_t* scene = renderer ? At<const uint8_t*>(renderer, w.scene) : nullptr;
    const uint8_t* drawn = scene ? At<const uint8_t*>(scene, w.drawnLayers) : nullptr;
    if (!handles || !drawn || count > 256) return Result::NoClock;
    float bestSpeed = 0.5f; // the fastest layer gives the finest clock
    Result result = Result::NoClock;
    for (uint64_t i = 0; i < count; ++i) {
        const uint8_t* slot = Slot(At<const uint8_t*>(system, w.pages), At<uint64_t>(system, w.pageCount), system[w.shift],
                                   At<uint64_t>(system, w.mask), kLayerStride, handles[i]);
        if (!slot) continue;
        const uint8_t* layer = slot + kLayerData;
        const float speed = At<float>(layer, w.speed);
        if (!(speed > bestSpeed) || !std::isfinite(speed)) continue;
        const uint8_t* shown = Slot(At<const uint8_t*>(drawn, w.drawnPages), At<uint64_t>(drawn, w.drawnPageCount), drawn[w.drawnShift],
                                    At<uint64_t>(drawn, w.drawnMask), size_t(w.drawnStride), At<uint32_t>(layer, w.drawn));
        if (!shown) continue;
        const uint8_t* place = shown + w.drawnData + w.drawnPlace;
        const double dx = At<float>(place, 0) - double(At<int64_t>(layer, w.startX)) * 0x1p-32;
        const double dz = At<float>(place, 4) - double(At<int64_t>(layer, w.startZ)) * 0x1p-32;
        const double moved = std::sqrt(dx * dx + dz * dz);
        if (!std::isfinite(moved) || moved > 1e7) continue;
        outNs = At<int64_t>(layer, w.startTime) + static_cast<int64_t>(moved / speed * 1e9);
        bestSpeed = speed;
        result = Result::Found;
    }
    return result;
}

// The word for the game's answer {clear, rain, snow, blizzard}, each 0 to 1: 0 clear, 1 rain, 2 storm (its blizzard), 3 snow.
inline int Word(const float mix[4])
{
    int best = 0;
    float share = 0.1f;
    const int words[3] = {1, 3, 2};
    for (int k = 0; k < 3; ++k)
        if (std::isfinite(mix[k + 1]) && mix[k + 1] > share) share = mix[k + 1], best = words[k];
    return best;
}

} // namespace weather_clock
