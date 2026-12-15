#pragma once
#include <cstddef>
#include "chest_spawns.h"

namespace unlock_map_markers {
// Only for a flat-map teleport with no direct hover. Bound in both world
// and screen space so zooming out cannot pull in a distant chest.
template<class Visible>
size_t ChestNearCursor(double x, double z, double zoom, Visible visible) {
    size_t best = kTotalChestCount;
    if (!(zoom > 0)) return best;
    double limit = 3.5 * 3.5;
    bool tied = false;
    for (size_t c = 0; c < kTotalChestCount; ++c) {
        const auto& sp = kChestSpawns[c];
        const double dx = sp.px1 + sp.px0 / 65536.0 - x;
        const double dz = sp.pz1 + sp.pz0 / 65536.0 - z;
        const double dist = dx*dx + dz*dz;
        if (!(dist <= limit && dist*zoom*zoom <= 28*28) || !visible(c)) continue;
        // Two floors at the same distance need a real hover to disambiguate.
        tied = dist == limit && best != kTotalChestCount;
        best = c;
        limit = dist;
    }
    return tied ? kTotalChestCount : best;
}
}
