#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace map_qol {
// Item IDs survive marker rebuilds and alternate rumor locations. -1 means unknown.
struct EquipmentMarks {
    std::map<uint32_t, int> overrides;
    int resolve(uint32_t item, int journal) const {
        const auto it = overrides.find(item);
        return it == overrides.end() ? journal : it->second;
    }
    int toggle(uint32_t item, int journal) {
        const int next = resolve(item, journal) == 1 ? 0 : 1;
        if (next == (journal == 1)) overrides.erase(item);
        else overrides[item] = next;
        return next;
    }
    static bool visible(int found, int mode) { return found != 1 || mode == 1; }
    static float opacity(int found, int delta) {
        return (found == 1 ? 0.6f : 1.f) * (delta ? 0.78f : 1.f);
    }
};

struct MinimapScale { float x, y; };

inline MinimapScale ViewScale(float width, float height, float radius, bool dungeon, bool rotating) {
    // Terrain, HD tiles and roads all use a single zoom. The shorter ornate
    // viewport clips the world vertically. Only static dungeon plans fit both axes.
    const float zoom = (width * 0.5f) / radius;
    return {zoom, dungeon && !rotating ? (height * 0.5f) / radius : zoom};
}

// Both the input and drawing passes can see the button first.
struct MapPress {
    bool held = false, onMap = false;
    bool Update(bool down, bool blocked) {
        if (!down) held = onMap = false;
        else if (!held) {
            held = true;
            onMap = !blocked;
        }
        return onMap;
    }
};

inline float ForestOpacity(float coverage, bool shape, bool hd) {
    const float density = shape ? std::min(1.0f, coverage * 2.0f) : std::sqrt(coverage);
    if (!hd) return density * (shape ? 0.34f : 0.32f);
    // Lift sparse stands above the HD terrain while preserving the density gradient.
    return std::min(1.0f, coverage * 16.0f) * (0.30f + 0.48f * density);
}

// Show Only overrides all locks without changing the locks themselves.
// Build the entire selection before applying it so an absent target is a no-op.
template<class States, class Matches>
bool SelectOnly(States& states, Matches matches) {
    bool found = false;
    for (size_t i = 0; i < states.size(); ++i) {
        auto& [hash, on] = states[i];
        on = matches(i, hash);
        found |= on;
    }
    return found;
}

inline void Remember(std::vector<std::string>& recent, const std::string& query) {
    if (query.empty()) return;
    std::erase(recent, query);
    recent.insert(recent.begin(), query);
    if (recent.size() > 5) recent.resize(5);
}

inline size_t Next(bool repeat, size_t last, size_t count) {
    return repeat && count ? (last + 1) % count : 0;
}

inline std::string Countdown(double seconds) {
    const int t = static_cast<int>(std::clamp(std::ceil(seconds), 0.0, 9999999.0));
    char buf[24];
    std::snprintf(buf, sizeof(buf), "%d:%02d", t / 60, t % 60);
    return buf;
}

// Fixed screen span. Only the measurement changes during a zoom animation.
inline float ScaleMeters(float pixelsPerMeter, float width) {
    if (!(pixelsPerMeter > 0 && width > 0)) return 0;
    const float meters = width / pixelsPerMeter;
    return std::isfinite(meters) ? meters : 0.f;
}

inline std::string Distance(float meters) {
    char buf[32];
    if (meters < 999.5f) std::snprintf(buf, sizeof(buf), "%.0f m", meters);
    else std::snprintf(buf, sizeof(buf), "%.1f km", meters / 1000);
    return buf;
}

inline void Separate(const float* wp, float* quest, float x, float y, float w, float h, float scale) {
    const float gap = 25 * scale;
    if (std::abs(wp[0]-quest[0]) >= gap || std::abs(wp[1]-quest[1]) >= gap) return;
    const int axis = std::abs(quest[0]-x)*h > std::abs(quest[1]-y)*w ? 1 : 0;
    const float mid = axis ? y : x;
    quest[axis] = wp[axis] + (wp[axis] > mid ? -gap : gap);
}
}
