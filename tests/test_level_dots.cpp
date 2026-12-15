#include <algorithm>
#include <cmath>
#include <cassert>
#include <cstdio>
#include <vector>
#include "../src/levels.h"
#include "../src/level_dots.inl"

int main() {
    for (float scale : {0.1f, 0.25f, 1.f, 4.f}) {
        auto segment = [=](uint32_t p,float& x,float& y,float& a,float& b) {
            x=kLevelOutlinePoints[p][0]*scale;
            y=kLevelOutlinePoints[p][1]*scale;
            a=kLevelOutlinePoints[p+1][0]*scale;
            b=kLevelOutlinePoints[p+1][1]*scale;
            return true;
        };
        std::vector<std::pair<float,float>> points;
        auto emit = [&](float x,float y){ points.emplace_back(x,y); };
        DrawOutlineDots(0,segment,emit);
        size_t pos=0;
        for (auto& line : kLevelOutlines) {
            float length=0;
            for (auto p=line.first; p+1<line.first+line.count; ++p) {
                float x,y,u,v;
                segment(p,x,y,u,v);
                length+=std::hypot(u-x,v-y);
            }
            if (!length) continue;
            auto point = [=](int i){return std::make_pair(kLevelOutlinePoints[i][0]*scale,kLevelOutlinePoints[i][1]*scale);};
            auto start=point(line.first), end=point(line.first+line.count-1);
            int steps=std::max(1,int(std::round(length/7)));
            assert(points.at(pos)==start);
            for(int i=0;i<steps;++i) {
                auto a=points.at(pos++);
                auto b=i+1==steps ? end : points.at(pos);
                assert(std::hypot(a.first-b.first,a.second-b.second)<=length/steps+.05f);
            }
            if(start!=end) assert(points.at(pos++)==end);
        }
        assert(pos==points.size());
        points.clear();
        DrawOutlineDots(900,segment,emit);
        assert(points.size()<=900 && points.size()>=kLevelOutlineCount);
        printf("PASS: %zu outlines at %.2fx, %zu dots, %zu fallback\n",kLevelOutlineCount,scale,pos,points.size());
    }
}
