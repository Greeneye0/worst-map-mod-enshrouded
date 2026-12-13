#pragma once
#include <algorithm>
#include <cstdint>
#include <cstddef>

namespace surface_coverage {
// The upper cell is inclusive even at a pixel boundary, matching roads.bin.
struct Span { int first, end; };
inline Span Range(float start, float stop, int metres, int cells) {
    return {std::clamp(int(start/metres), 0, cells),
            std::clamp(int(stop/metres)+1, 0, cells)};
}
inline float Share(const uint8_t* data, int stride, Span x, Span z, float scale=1.0f) {
    const int width = x.end-x.first, height = z.end-z.first;
    if (width <= 0 || height <= 0) return 0;
    int hits = 0;
    for (int j=z.first; j<z.end; ++j) {
        const auto* p = data + size_t(j)*stride + x.first;
        if (width == 2) hits += (p[0]!=0) + (p[1]!=0);
        else for (int i=0; i<width; ++i) hits += p[i]!=0;
    }
    return hits ? scale*float(hits)/float(width*height) : 0.0f;
}
}
