// "Activating The Gate To The Stars" has you complete six beacon dungeons, but the game gives that step no marker:
// neither map had a Main Quest pin for it, and the minimap's edge pin pointed at a finished step's vault (2026-12-28).
// The entrances left to do carry the quest's pin instead. The Journal: "Their entrances are marked on your map and can
// all be found within Cinder's Cradle."
#pragma once
#include <cstddef>
#include <cstdint>

namespace beacon_quest {

constexpr uint32_t kQuest = 0xc9ffa191u;
constexpr uint32_t kStep = 0xccbcacbfu;      // its objective "Complete All Beacon Dungeons"
constexpr uint32_t kVaultType = 0x549e3dbau; // Ancient Vault: the entrances' own marker type
constexpr uint32_t kPinType = 0xa7cadc08u;   // the game's Main Quest type (a place's id has no quest of its own, so the
                                             // quest / rumor type 0xafce0c5f would draw nothing there)
constexpr int32_t kReach = 40;               // metres between a spot here and its marker

struct Beacon {
    int32_t x, z;           // the entrance in Cinder's Cradle
    int32_t vaultX, vaultZ; // the vault it leads to: asked when the entrance has no marker (one had none on the 12-15 game)
};
constexpr Beacon kBeacons[] = {
    {6439, 7721, 2378, 2138}, {5874, 8450, 4219, 4520}, {7928, 8632, 5398, 2373},
    {7445, 8943, 7983, 3995}, {7554, 8141, 8871, 6985}, {6488, 8748, 3156, 7598},
};
constexpr size_t kCount = sizeof(kBeacons) / sizeof(kBeacons[0]);

// The step is the open one: begun for the world, not done by you. Objectives: 0x50 bytes each, id at +0x00, the
// world's state at +0x18, the character's at +0x1c (1 open, 2 done).
inline bool StepOpen(const uint8_t* quest) {
    if (!quest || *reinterpret_cast<const uint32_t*>(quest) != kQuest) return false;
    const auto* step = *reinterpret_cast<const uint8_t* const*>(quest + 0x28);
    const uint64_t count = *reinterpret_cast<const uint64_t*>(quest + 0x30);
    if (!step || count > 256) return false;
    for (uint64_t i = 0; i < count; ++i, step += 0x50)
        if (*reinterpret_cast<const uint32_t*>(step) == kStep)
            return *reinterpret_cast<const int32_t*>(step + 0x18) == 1 && *reinterpret_cast<const int32_t*>(step + 0x1c) != 2;
    return false;
}

// What is known of the six from one pass over the game's Ancient Vault markers
struct Scan {
    struct Spot {
        uint32_t id = 0; // the entrance marker's id (0: it has no marker)
        bool entranceDone = false, vaultDone = false;
    } spots[kCount];

    static bool Near(int32_t x, int32_t z, int32_t bx, int32_t bz) {
        const int32_t dx = x - bx, dz = z - bz;
        return dx > -kReach && dx < kReach && dz > -kReach && dz < kReach;
    }
    void Vault(int32_t x, int32_t z, uint32_t id, bool done) {
        if (!id) return;
        for (size_t i = 0; i < kCount; ++i) {
            const Beacon& b = kBeacons[i];
            if (Near(x, z, b.x, b.z)) spots[i].id = id, spots[i].entranceDone = done;
            else if (Near(x, z, b.vaultX, b.vaultZ)) spots[i].vaultDone = done;
        }
    }
    bool Left(size_t i) const { return spots[i].id ? !spots[i].entranceDone : !spots[i].vaultDone; }
};

} // namespace beacon_quest
