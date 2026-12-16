// Layout scans can see the original image on every generation. Only the
// live block tells us whether the first installation has already run.
inline bool ResolvePanOperands(const uint8_t* site, const uint8_t* stub,
                               int32_t& leaDisp, uint64_t& global) {
    const auto base = reinterpret_cast<uintptr_t>(site);
    if (site[0] == 0xE9) {
        int32_t jump;
        std::memcpy(&jump, site + 1, sizeof jump);
        return base + 5 + jump == reinterpret_cast<uintptr_t>(stub) && global != 0;
    }
    // The original LEA and RIP-relative MOV must both still be present.
    if (std::memcmp(site + 5, "\x48\x8D\x95", 3) ||
        std::memcmp(site + 22, "\x48\x8B\x0D", 3)) return false;
    int32_t rel;
    std::memcpy(&rel, site + 25, sizeof rel);
    std::memcpy(&leaDisp, site + 8, sizeof leaDisp);
    global = base + 29 + rel;
    return global != 0;
}
