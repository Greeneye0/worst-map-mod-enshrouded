#pragma once
#include <cstdint>

namespace unlock_map_markers {
// Save numbers of chests a game update only shifted: {the retired number, the chest's number now}. Checked by hand:
// same loot ID, same tier, less than 5 m apart. Looted and opened marks saved under the old number stay with the chest
// (dropped since 1.3.76: IsaacOscar). A chest with a new loot ID at an old spot is a new chest and never goes here.
// sync_chests.py prints the candidates after an update; later updates go at the end.
constexpr uint16_t kChestMoves[][2] = {
    // 2026-12-15 update (1.3.76)
    {606, 3230}, {806, 3214}, {1441, 3229}, {1565, 3220}, {1606, 3247}, {1873, 3222}, {2247, 3223},
};
} // namespace unlock_map_markers
