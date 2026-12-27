#pragma once
// Where a place's icon goes when a quest's or rumor's pin covers it on the World Map. No Windows, no game memory: tested
// in tests/test_pin_shift.cpp.
//
// Only the zoom, the two icons' own sizes and their places decide, so a shifted icon stands still however the map is
// dragged, whatever is hovered and whichever other icons are drawn. Until 1.5.0 the distance came from a running average
// of the icons drawn last: it changed with every drag and hover, and the shifted icons shook with it (up to 124 of them,
// and by half an icon where the shift's direction tipped over; reported by SnowsongWolf, 2026-12-27).
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace pin_shift {

// The size the game draws a marker type's icon at, not hovered (its DrawPin): the type's own size, shrunk to 18 between
// the zoom step the type names and the next one out. steps: the view's zoom steps, closest first, times scale.
inline float IconSize(float displaySize, unsigned minimizeAboveStep, const float* steps, unsigned stepCount, float scale, float zoom) {
    if (!(displaySize > 1.0f && displaySize < 400.0f)) displaySize = 40.0f;
    if (!steps || minimizeAboveStep + 1 >= stepCount) return displaySize;
    const float in = steps[minimizeAboveStep] * scale, out = steps[minimizeAboveStep + 1] * scale;
    const float t = zoom > in ? 1.0f : zoom < out || in <= out ? 0.0f : (zoom - out) / (in - out);
    return (displaySize - 18.0f) * t + 18.0f;
}

struct Spot {
    float x = 0, z = 0; // metres
    float half = 0;     // half the icon's size, pixels
};

// How far apart (metres) the two icons' middles are when they just touch
inline float Reach(const Spot& a, const Spot& b, float zoom) { return (a.half + b.half) / zoom; }

inline float Distance(const Spot& a, const Spot& b) { return std::hypot(a.x - b.x, a.z - b.z); }

// The nearest pin whose icon the place's overlaps (count: none)
inline size_t Covering(const Spot& place, const Spot* pins, size_t count, float zoom) {
    size_t best = count;
    float nearest = 1e30f;
    for (size_t k = 0; k < count; ++k) {
        const float d = Distance(place, pins[k]);
        if (d < Reach(place, pins[k], zoom) && d < nearest) nearest = d, best = k;
    }
    return best;
}

// The shift (metres), straight away from that pin until the two icons just touch. On (nearly) the pin's own spot there
// is no such way: up and to the right, the next one there turned 60 degrees on (stacked: how many it has already).
inline void Shift(const Spot& place, const Spot& pin, float zoom, int& stacked, float& mx, float& mz) {
    const float reach = Reach(place, pin, zoom), d = Distance(place, pin);
    float dx = place.x - pin.x, dz = place.z - pin.z;
    if (d < reach * 0.05f) {
        const float angle = 0.785398f + 1.047198f * static_cast<float>(stacked++);
        dx = std::cos(angle), dz = std::sin(angle);
    } else {
        dx /= d, dz /= d;
    }
    mx = dx * (reach - d), mz = dz * (reach - d);
}

} // namespace pin_shift
