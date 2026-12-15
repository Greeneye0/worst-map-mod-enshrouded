#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace ping_surface {
constexpr int side=2560;
struct Terrain {
    std::vector<uint16_t> cells;
    void Load(const char* path) {
        FILE* f=nullptr;
        if (fopen_s(&f,path,"rb") || !f) return;
        cells.resize(side*side);
        if (fread(cells.data(),sizeof(uint16_t),cells.size(),f)!=cells.size() || fgetc(f)!=EOF)
            cells.clear();
        fclose(f);
    }
    float At(float x,float z) const {
        if (cells.empty() || !(x>=0 && x<4*side && z>=0 && z<4*side)) return 0;
        return cells[int(z/4)*side+int(x/4)];
    }
    // Highest intervening ridge projected onto the column. Near the camera
    // use live collision instead, so player edits and interiors are respected.
    float Horizon(const float* eye,float x,float y,float z,float range) const {
        if (cells.empty() || range<=128 || !std::isfinite(range) || range>15000) return 0;
        float height=0;
        for (float d=120;d<range-3;d+=2) {
            const float t=d/range;
            const float ground=At(eye[0]+t*(x-eye[0]),eye[2]+t*(z-eye[2]));
            if (ground>0) height=std::max(height,eye[1]+(ground-eye[1]-2)/t-y);
        }
        return height;
    }
};
}
