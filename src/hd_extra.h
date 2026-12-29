// The 8 px a metre pictures as a download of their own (2026-12-29, the owner: the 4 px a metre map for everyone, 8 px for
// 4K screens beside it): hdworld_8px.pak holds one detail level, twice as fine as the first one of hdworld.pak, in the same
// format. Whether the file on disk is such a level, and whole (a download or a copy cut short would leave holes in the map).
// Tested in tests/test_hd_extra.cpp.
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>
namespace hd_extra {

enum class Fit { Yes, NotOneLevel, OtherDetail, CutShort };

// first*: the map's own first level; levels, n, across: the file's head
inline Fit Head(uint32_t firstN, uint32_t firstAcross, uint32_t levels, uint32_t n, uint32_t across) {
    if (levels != 1) return Fit::NotOneLevel;
    return firstN && firstAcross && n == firstN * 2 && across == firstAcross * 2 && across <= 1024 ? Fit::Yes : Fit::OtherDetail;
}

// table: {offset, size} for every tile; every picture lies inside the file. Counts the pictures.
inline Fit Table(const std::vector<uint32_t>& table, uint64_t fileBytes, uint64_t& pictures) {
    pictures = 0;
    for (size_t i = 0; i + 1 < table.size(); i += 2) {
        if (!table[i + 1]) continue;
        if (static_cast<uint64_t>(table[i]) + table[i + 1] > fileBytes) return Fit::CutShort;
        ++pictures;
    }
    return pictures ? Fit::Yes : Fit::CutShort;
}

inline const char* Why(Fit fit) {
    return fit == Fit::NotOneLevel ? "not an 8 pixels a meter file"
           : fit == Fit::OtherDetail ? "it doesn't belong to this HD map; update HD Map and Mini Map"
                                     : "the file is incomplete; copy or download it again";
}

} // namespace hd_extra
