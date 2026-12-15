// Shared by capture and cleanup. Never aim at the center of an entire
// settlement: the camera can only cover one local patch at a time.
bool EntryBox(const uint8_t* reg, uint32_t i, float (&lo)[3], float (&hi)[3]) {
    return Peek(reg + 0x30 + static_cast<size_t>(i) * 0x130 + 0xf0, lo) && Peek(reg + 0x30 + static_cast<size_t>(i) * 0x130 + 0x100, hi);
}
bool ValidBounds(const float (&lo)[3], const float (&hi)[3]) {
    return std::isfinite(hi[0]-lo[0]) && std::isfinite(hi[2]-lo[2]) &&
           lo[0] > -100.f && hi[0] < 20000.f && lo[2] > -100.f && hi[2] < 20000.f &&
           hi[0] - lo[0] >= 20.f && hi[2] - lo[2] >= 20.f;
}
bool SaneBox(const float (&lo)[3], const float (&hi)[3]) {
    return ValidBounds(lo, hi) && hi[0] - lo[0] <= 400.f && hi[2] - lo[2] <= 400.f;
}

template<class Visit>
bool VisitZones(uint8_t* client, const uint8_t* reg, bool trusted, Visit visit) {
    uint32_t count = 0;
    if (!Peek(reg + 0x24, count) || count > 64) return false;
    uint32_t sane = 0;
    for (uint32_t i = 0; i < count; ++i) {
        float lo[3], hi[3];
        if (!EntryBox(reg, i, lo, hi)) return false;
        if (SaneBox(lo, hi)) {
            ++sane;
            visit(BuildZoneBox{lo[0], lo[1], lo[2], hi[0], hi[1], hi[2]});
            continue;
        }
        // Only use oversized bounds at a known registry offset. Corroborate
        // them with live altar markers, never the historical loot save.
        if (!trusted || !ValidBounds(lo, hi)) continue;
        bool matched = false;
        const auto& altars = PhotoAltars(client);
        if (altars.empty()) return false; // incomplete marker load, skip cleanup
        for (const auto& [x, z] : altars) {
            if (x < lo[0] || x >= hi[0] || z < lo[2] || z >= hi[2]) continue;
            // One 160 m patch per altar, with a stable key as the player moves.
            constexpr float half = 80.f;
            visit(BuildZoneBox{x-half, lo[1], z-half, x+half, hi[1], z+half});
            matched = true;
        }
        if (matched) ++sane;
    }
    return sane * 2 >= count;
}

bool ZoneIn(uint8_t* client, const uint8_t* reg, bool trusted, float px, float pz, BuildZoneBox& out) {
    float best = -1.f;
    const bool valid = VisitZones(client, reg, trusted, [&](const BuildZoneBox& z) {
        if (!(px >= z.minX && px < z.maxX && pz >= z.minZ && pz < z.maxZ)) return;
        const float dx = px - (z.minX + z.maxX) * .5f, dz = pz - (z.minZ + z.maxZ) * .5f;
        const float distance = dx*dx + dz*dz;
        if (best < 0 || distance < best) best = distance, out = z;
    });
    return valid && best >= 0;
}
