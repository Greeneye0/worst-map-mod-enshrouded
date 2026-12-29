// Where a tombstone's stone is really drawn, for its copy with G G (grave_glow.inl; IsaacOscar, Nexus 2026-12-28: the
// silhouette was smaller than the stone and turned another way).
//
// The stone is one particle of the tombstone's effect (VfxResource 7d1ac2a7...). Its shader takes the effect's position
// and nothing else of the entity: the entity's turn and its 0.6 scale don't count. The scale is the particle's own (1.0),
// and the turn is a random one round the vertical, drawn once from the seed the effect was started with. That seed stays
// in the effect's entry (manager + 0x50, entry + 0x10), so the turn can be worked out here the way the shader does:
// every top-level particle takes one number from the effect's generator, in order; the stone's is the fourth.
// Nothing here touches the game: tests/test_tombstone.cpp.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace tombstone {

// The effect's generator (Marsaglia's multiply-with-carry pair), started from the effect's seed.
struct Random {
    uint32_t w = 0, z = 0;
};
inline Random Seed(uint64_t seed) {
    const uint32_t lo = static_cast<uint32_t>(seed), hi = static_cast<uint32_t>(seed >> 32);
    uint32_t a = lo * 0xB5297A4Du;
    a = ((a >> 8) ^ a) * 0x68E31DA4u;
    uint32_t b = a + hi * 0xB5297A4Du;
    b = ((b >> 8) ^ b) * 0x68E31DA4u;
    Random r{b, b ^ a};
    if (!r.w) r.w = 0x1f123bb5u;
    if (!r.z) r.z = 0x159a55e5u;
    return r;
}
inline uint32_t Draw(Random& r) {
    r.z = (r.z & 0xffff) * 0x9069u + (r.z >> 16);
    r.w = (r.w & 0xffff) * 18000u + (r.w >> 16);
    return (r.z << 16) + r.w;
}
// The shader's turn (radians round the vertical) from its particle's number.
inline float Yaw(uint32_t state) {
    uint32_t v = ((state >> ((state >> 28) + 4)) ^ state) * 277803737u;
    v = (v >> 22) ^ v;
    return static_cast<float>(v) * 2.3283064e-10f * 6.2831855f;
}

// Where the effect resource keeps what is read here (layout_table.cpp, by name from the game's reflection).
struct Format {
    uint32_t particles, springs, data, models; // the resource's lists: {offset from the field itself, count}
    uint32_t particleSize, depth, evaluate;    // a particle; its depth (u16) and its parameters' place in the data (u16 start, count)
    uint32_t modelSize, modelPatch, modelId;   // a model's entry; its place in the data (u16 start, count), its id
};

struct Stone {
    unsigned draw = 0;    // which of the generator's numbers turns it (1: the first)
    float offset[3] = {}; // from the effect's position (m, not turned)
    float scale = 0.0f;
};

namespace detail {
template <class T>
T At(const uint8_t* p) {
    T v;
    std::memcpy(&v, p, sizeof(v));
    return v;
}
// A list of the resource; false: longer than it can be.
inline bool List(const uint8_t* field, uint32_t most, const uint8_t*& first, uint32_t& count) {
    count = At<uint32_t>(field + 4);
    first = field + At<int32_t>(field);
    return count <= most;
}
} // namespace detail

// The particle of an effect that draws the model, and how. Only the parameters the shader was read with are accepted
// (the game's 2026-12-15 build): with any other the stone could stand another way, so there is none.
inline bool Find(const uint8_t* resource, const Format& f, const uint8_t model[16], Stone& out) {
    using detail::At;
    const uint8_t *particles, *springs, *data, *models;
    uint32_t particleCount, springCount, dataSize, modelCount;
    if (!resource || !detail::List(resource + f.models, 64, models, modelCount)) return false;
    unsigned patch = 0, found = 0;
    for (uint32_t i = 0; i < modelCount; ++i) {
        const uint8_t* m = models + static_cast<size_t>(i) * f.modelSize;
        if (std::memcmp(m + f.modelId, model, 16) == 0) patch = At<uint16_t>(m + f.modelPatch), ++found;
    }
    if (found != 1) return false;
    // (springs take numbers from the generator too, before the particles: the tombstone has none)
    if (!detail::List(resource + f.springs, 1024, springs, springCount) || springCount) return false;
    if (!detail::List(resource + f.particles, 256, particles, particleCount)) return false;
    if (!detail::List(resource + f.data, 65536, data, dataSize)) return false;
    unsigned draws = 0;
    for (uint32_t i = 0; i < particleCount; ++i) {
        const uint8_t* p = particles + static_cast<size_t>(i) * f.particleSize;
        if (At<uint16_t>(p + f.depth)) continue; // a particle's own children: seeded another way
        ++draws;
        const unsigned start = At<uint16_t>(p + f.evaluate), size = At<uint16_t>(p + f.evaluate + 2);
        if (patch < start || patch >= start + size) continue;
        if (size != 136 || patch != start + 16 || start + size > dataSize) return false;
        const uint8_t* d = data + start;
        const auto is = [&](unsigned at) { return At<uint32_t>(d + at) == 1; };
        if (!is(20) || !is(48) || !is(92) || !is(96)) return false; // 92: at the effect's position, 96: turned at random
        const float turn[4] = {At<float>(d + 104), At<float>(d + 108), At<float>(d + 112), At<float>(d + 116)};
        if (turn[0] != 0.0f || turn[1] != 0.0f || turn[2] != 0.0f || turn[3] != 1.0f) return false;
        out.draw = draws;
        for (unsigned k = 0; k < 3; ++k) {
            out.offset[k] = At<float>(d + 80 + 4 * k);
            if (!std::isfinite(out.offset[k]) || std::fabs(out.offset[k]) > 10.0f) return false;
        }
        out.scale = At<float>(d + 124) * At<float>(d + 132);
        return std::isfinite(out.scale) && out.scale > 0.05f && out.scale < 20.0f;
    }
    return false;
}

// The stone's rotation (x, y, z, w) in an effect started with that seed.
inline void Rotation(uint64_t seed, unsigned draw, float out[4]) {
    Random r = Seed(seed);
    uint32_t state = 0;
    for (unsigned i = 0; i < draw; ++i) state = Draw(r);
    const float half = Yaw(state) * 0.5f;
    out[0] = 0.0f, out[1] = std::sin(half), out[2] = 0.0f, out[3] = std::cos(half);
}

} // namespace tombstone
