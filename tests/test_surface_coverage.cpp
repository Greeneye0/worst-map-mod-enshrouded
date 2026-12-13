#include "../src/surface_coverage.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <vector>

int main() {
    unsigned tested=0;
    for (auto file : {"data/roads.bin","data/water.bin"}) {
        std::ifstream f(file,std::ios::binary);
        uint16_t head[4]{};
        f.read(reinterpret_cast<char*>(head),8);
        int n=head[2], metres=head[3];
        assert(f && n>0 && metres>0);
        std::vector<uint8_t> data;
        uint8_t pair[2]{};
        while (f.read(reinterpret_cast<char*>(pair),2)) data.insert(data.end(),pair[0],pair[1]);
        assert(data.size()==size_t(n)*n);
        for (int pixels : {1024,2048,4096}) {
            const float step=10240.0f/pixels;
            for (int j=0;j<pixels;++j) for (int i=0;i<pixels;++i) {
                const float x=i*step,z=j*step;
                const auto a=surface_coverage::Range(x,x+step,metres,n);
                const auto b=surface_coverage::Range(z,z+step,metres,n);
                int cells=0,hits=0;
                for (int y0=int(z/metres); y0<=int((z+step)/metres); ++y0)
                    for (int x0=int(x/metres); x0<=int((x+step)/metres); ++x0)
                        if (x0<n && y0<n) {
                            ++cells;
                            hits+=data[y0*n+x0]!=0;
                        }
                for (float scale : {1.0f,0.45f})
                    assert(surface_coverage::Share(data.data(),n,a,b,scale)==(hits?scale*hits/cells:0.0f));
                ++tested;
            }
        }
    }
    std::printf("%u pixel footprints agree across all road and water tiles\n",tested);
}
