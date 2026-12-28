// What G G reads about the things it lights in the client's copy of the world (chest_glow.inl, grave_glow.inl): whether a
// button has been pressed, and which entity is a tombstone. Nothing here touches the game: tests/test_glow_state.cpp.
#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace glow_state {

// ClientToggleState (16 bytes): the first u32 is 1 once a button, lever or target is switched on and while a pressure
// plate is held down. Every one of them is placed switched off. (Prop_Logic_Button01 and Prop_Logic_Shootable_B, 15 of
// the 356 placed, don't have it: the client is never told that they were used.)
inline bool Pressed(const uint8_t* toggle, uint16_t size) {
    uint32_t state = 0;
    if (!toggle || size != 16) return false;
    std::memcpy(&state, toggle, sizeof(state));
    return state == 1;
}

struct Switch {
    float x, y, z;
    uint32_t entity = 0; // the one standing at its spot, once the server has sent it (0: not yet)
    bool pressed = false;
    float off = 0.0f; // how far off the spot it stands (m, squared)
};

// An entity with a toggle state at p: the switch whose spot it stands on takes it, the closest one if there are several.
inline void Offer(Switch* switches, size_t count, uint32_t entity, const float p[3], bool pressed) {
    for (size_t i = 0; i < count; ++i) {
        Switch& s = switches[i];
        const float dx = p[0] - s.x, dz = p[2] - s.z, off = dx * dx + dz * dz;
        if (!(off < 0.36f) || !(std::fabs(p[1] - s.y) < 1.2f) || (s.entity && off >= s.off)) continue;
        s.entity = entity, s.pressed = pressed, s.off = off;
    }
}

// Base_LootContainer_Player_LootCorpse_Tombstone, and the stone its effect (VfxResource 7d1ac2a7...) draws, 1.1 x 1.34 m.
constexpr uint8_t kTombstone[16] = {0xef, 0xf3, 0x0d, 0x3a, 0x7c, 0x81, 0xc0, 0x46, 0x97, 0x5f, 0xbd, 0x6b, 0x86, 0xbe, 0x1f, 0x5f};
constexpr uint8_t kTombstoneModel[16] = {0x56, 0x7d, 0xbf, 0x97, 0x5b, 0xd0, 0x4c, 0x4e, 0x81, 0xc4, 0x89, 0x56, 0x3d, 0x5e, 0x5b, 0x94};
constexpr float kTombstoneRadius = 1.367f;

inline bool IsTombstone(const uint8_t* templateGuid) { return templateGuid && std::memcmp(templateGuid, kTombstone, 16) == 0; }

// How far (m, squared) a tombstone at p is from its map marker; < 0: not that marker's.
inline float FromMarker(const float marker[3], const float p[3]) {
    const float dx = p[0] - marker[0], dy = p[1] - marker[1], dz = p[2] - marker[2], off = dx * dx + dy * dy + dz * dz;
    return off < 9.0f ? off : -1.0f;
}

// Whether the renderer that holds a copy is gone (its world was left): others have drawn for 3 s without it. Asked on
// every renderer's pass, own = the copy's. A pause of the whole game doesn't count: both stand still then.
struct RendererWatch {
    uint64_t others = 0; // since when only others have drawn
    bool Gone(bool own, uint64_t now) {
        if (own) others = 0;
        else if (!others) others = now;
        return others && now - others > 3000;
    }
};

} // namespace glow_state
