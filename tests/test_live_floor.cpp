#include "../src/live_floor.h"
#include <cassert>
#include <fstream>
#include <vector>
#include <cstdio>

struct Grid {
    int x0, z0, w, h;
    std::vector<uint16_t> span;
    float lo=0, hi=0;
    live_floor::Rows rows{};
};

int main(int argc, char** argv) {
    namespace deck = live_floor::spire_deck;
    for (float tilt : {0.35f,0.52f,0.85f}) {
        const float vz=-std::cos(tilt),vy=-std::sin(tilt);
        const auto wall=live_floor::SwitchWall(17,1009,1013,3522,1954,1010.75f,0,vy,vz,12);
        auto height=[&](float x,float z) {
            return 1010.75f+wall.lift+wall.gx*(x-3522)+wall.gz*(z-1954);
        };
        assert(height(3523,1946.5f)>1014.8f && height(3523,1946.5f)<1015);
        assert(height(3508,1962)<1011);
        assert(height(3522,1954-12*vz)<1009-12*vy-1);
    }
    assert(live_floor::SwitchWall(17,1009,1013,3508,1962,1010.75f,0,-.5f,-.86f,12).lift==0);
    assert(live_floor::SwitchWall(17,1009,1013,3522,1954,1010.75f,0,-.5f,.86f,12).lift==0);
    Grid swingRoom{3492,1968,1,1,{978,981},977,982};
    Grid underSwing{3492,1958,1,1,{973,974},973,977};
    Grid overSwing{3492,1958,1,1,{993,993},993,997};
    float ledgeY=0;
    assert(live_floor::SwingLedge(17,swingRoom,3492,987,1959.5f,ledgeY) && ledgeY==981);
    assert(!live_floor::SwingLedge(17,underSwing,3492,987,1959.5f,ledgeY));
    assert(!live_floor::SwingLedge(17,overSwing,3492,987,1959.5f,ledgeY));
    assert(!live_floor::SwingLedge(17,swingRoom,3492,987,1930,ledgeY));
    Grid gap{3506,1946,1,6,{981,981,65535,65535,65535,65535,65535,65535,65535,65535,981,981},977,982};
    for (float z : {1946.5f,1957.5f}) {
        assert(live_floor::LedgeHook(17,gap,3508,981,z));
        assert(!live_floor::LedgeHook(17,gap,3508,973,z));
        assert(!live_floor::LedgeHook(17,gap,3508,993,z));
    }
    assert(!live_floor::LedgeHook(17,gap,3508,981,1952));
    assert(!live_floor::LedgeHook(17,gap,3508,978,1946.5f));
    Grid wallRoom{3514,1954,1,10,std::vector<uint16_t>(20,1001),997,1003};
    for (float facing : {-0.6f,0.6f}) {
        const auto wall=live_floor::BoundaryRise(17,wallRoom,3515,1964,1005,0,-0.8f,facing);
        assert(wall.gz*facing>0);
        assert(std::fabs(wall.lift-10*std::fabs(wall.gz))<0.001f);
        const float farRise=wall.lift+10*std::fabs(wall.gz);
        if (facing<0) assert(farRise>2.95f && farRise<4);
        else assert(std::fabs(farRise-2.95f)<0.001f);
    }
    assert(std::fabs(live_floor::BoundaryRise(17,wallRoom,3515,1964,1005,0,-1,0).lift-2.95f)<0.001f);
    assert(live_floor::BoundaryRise(17,wallRoom,3515,1964,1005,0,-0.34f,0.94f).lift>0);
    assert(live_floor::BoundaryRise(16,wallRoom,3515,1964,1005,0,-1,0).lift==0);
    // A remote wing must not lower the shaft wall as the camera tilts.
    Grid wing{3490,1938,13,20,std::vector<uint16_t>(520,65535),997,1003};
    wing.span[0]=wing.span[1]=wing.span[518]=wing.span[519]=1001;
    for (float down : {std::sin(0.35f),0.35f,0.42f,0.53f,0.8f}) {
        const auto plane=live_floor::BoundaryRise(17,wing,3514,1960,1003,0,-down,-std::sqrt(1-down*down));
        const float top=1003+plane.lift-6*plane.gz;
        if (down<0.6f) assert(std::fabs(top-1011)<0.001f);
        else assert(top>1007.95f && top<1009);
        assert(std::fabs(plane.lift+18*plane.gz)<0.001f);
    }
    const auto overhead=live_floor::BoundaryRise(17,wing,3514,1960,1003,0,-1,0);
    assert(std::fabs(1003+overhead.lift-1007.95f)<0.001f);
    const auto close=live_floor::BoundaryRise(17,wing,3514,1960,1003,0,-0.35f,-0.93675f);
    const float lift=live_floor::LandingLift(17,997,3514,1960,0,-0.35f,-0.93675f,12);
    assert(1003+close.lift+12*0.93675f*close.gz<1001+lift+12*0.35f-1);
    assert(live_floor::LandingLift(17,997,3514,1960,0,-1,0,16)==0);
    assert(live_floor::LandingLift(17,997,3514,1960,0,-0.5f,0.866f,16)==0);
    assert(live_floor::LandingLift(17,1009,3514,1960,0,-0.5f,-0.866f,16)==0);
    // Both parts of the floor 3 gallery are hidden, including from
    // an oblique angle. The adjacent spike chamber and upper floor remain.
    assert(deck::HiddenRay(3522,977,1969,0,0));
    assert(deck::HiddenRay(3516,977,1966,0,0));
    assert(deck::HiddenRay(3522,977,1969,-1,-0.6f));
    assert(!deck::HiddenRay(3514,977,1959,0,0));
    assert(!deck::HiddenRay(3516,984,1966,0,0));
    assert(!live_floor::Excluded(17,3516,981,1966));
    // Floor 5 remains hidden while looking down from floor 6.
    assert(deck::HiddenRay(3517.5f,1003,1943.5f,0,0));
    assert(deck::HiddenRay(3517.5f,996,1943.5f,0,0));
    assert(deck::HiddenRay(3523.5f,1003,1943.5f,-0.6f,0));
    // Outer masonry belongs only to the cavity. The opposite partition
    // borders the playable room. Check the ceiling over the west pocket too.
    assert(deck::HiddenRay(3526.5f,997,1943.5f,1,0));
    assert(!deck::HiddenRay(3512.5f,997,1943.5f,-1,0));
    assert(deck::HiddenRay(3490.5f,1009,1943.5f,0,0));
    // Floor 6 above the lava. The playable side continues up from Y993.
    assert(!deck::HiddenRay(3518.5f,1004,1954.5f,0,-1));
    assert(!deck::HiddenRay(3518.5f,1004,1956.5f,1,0));
    // A higher playable slab takes priority over the same cavity.
    assert(deck::HiddenRay(3515.5f,996,1972.5f,0,0));
    assert(!deck::HiddenRay(3515.5f,1003,1972.5f,0,0));
    assert(!deck::HiddenRay(3505.5f,997,1958.5f,0,0));
    assert(!deck::HiddenRay(3515.5f,1026,1949.5f,0,0));
    assert(!live_floor::Excluded(17,3517,981,1943));
    for (const auto& a : deck::decks) {
        for (int z=0;z<a.h;++z) for (int x=0;x<a.w;++x) {
            if (!(a.rows[z] & (1ULL<<x))) continue;
            const float wx=float(a.x0+x)+0.5f,wz=float(a.z0+z)+0.5f;
            assert(deck::HiddenRay(wx,float(a.y)+1,wz,0,0));
            assert(live_floor::Excluded(17,wx,float(a.y),wz));
            assert(!live_floor::Excluded(16,wx,float(a.y),wz));
        }
    }
    assert(live_floor::CompactBand(1031,1037));
    assert(!live_floor::CompactBand(1047,1056));
    assert(live_floor::Entry(12,-1,0)==12);
    assert(live_floor::Entry(12,-1,0.5f)==8);
    assert(live_floor::Entry(12,-1,-0.5f)==24);
    assert(live_floor::Entry(12,-1,-1)>2000);
    assert(live_floor::Entry(-1,-1,0)==0);
    Grid well{0,0,5,5,std::vector<uint16_t>(50,800)};
    live_floor::Rows ring;
    well.span[24]=65535;
    ring.Build(well);
    assert(ring.wells.size()==1 && ring.wells.front().y==800);
    well.span[22]=well.span[20]=65535;
    ring.Build(well);
    assert(ring.wells.empty());
    live_floor::Click click;
    assert(!click.Update(true,1,false,true));
    assert(click.Update(false,1,false,true));
    assert(!click.Update(true,1,false,true));
    assert(!click.Update(false,2,false,true));
    assert(!click.Update(true,0,false,true));
    assert(!click.Update(false,0,true,true));
    assert(!click.Update(true,1,false,true));
    assert(!click.Update(false,1,false,false));
    click.tapped = true;
    assert(click.Update(false,-1,false,true));
    assert(!click.Update(false,-1,false,true));
    click.tapped = true;
    assert(!click.Update(false,0,false,true));
    Grid g{0,0,3,1,{150,152, 412,414, 151,151}};
    float y = -1;
    assert(live_floor::HeightAt(g,3,1,y) && y == 412);
    assert(!live_floor::HeightAt(g,-100,1,y) && y == 412);
    g.span = {740,742, 741,743, 740,742};
    assert(live_floor::HeightAt(g,3,1,y) && y == 740);
    g.span = {65535,65535,65535,65535,65535,65535};
    assert(!live_floor::HeightAt(g,1,1,y));
    for (int hz : {30,60,90,120,240}) {
        float left = 1;
        for (int i=0; i<hz/3; ++i) left *= 1-live_floor::Blend(1.0f/hz, 12);
        assert(std::fabs(left-std::exp(-4.0f)) < 0.0001f);
    }
    if (argc < 2) return 0;
    std::ifstream f(argv[1],std::ios::binary);
    uint32_t header[2]{};
    f.read(reinterpret_cast<char*>(header), sizeof header);
    assert(f && header[0]==0x31524c46);
    Grid lower{}, stairs{}, padRoom{};
    unsigned checked=0, high=0;
    for (unsigned n=0; n<header[1]; ++n) {
        int a[7]{};
        f.read(reinterpret_cast<char*>(a),sizeof a);
        assert(f && a[5]>=0 && a[5]<=4096 && a[6]>=0 && a[6]<=4096);
        Grid level{a[3],a[4],a[5],a[6],{}};
        level.span.resize(size_t(level.w)*level.h*2);
        f.read(reinterpret_cast<char*>(level.span.data()),level.span.size()*2);
        assert(f);
        if (a[0]==17 && a[1]==2 && a[2]==2) {
            level.lo=1009; level.hi=1014;
            level.rows.Build(level);
            assert(level.rows.raisedDeck==1013);
            // The old ray started inside a rib at X3508 Y1011.52 Z1962.
            for (float focus : {1009.f,1010.f}) {
                for (float trim : {0.f,0.08f,1.25f}) {
                    const float cut=focus+2.6f-deck::RoofTrim(17,level.lo,level.rows.raisedDeck,focus,2.6f,trim);
                    assert(cut<1011 && cut>1010.f);
                }
            }
            assert(deck::RoofTrim(17,1009,1013,1013,2.6f,0)==0);
            assert(deck::RoofTrim(16,1009,1013,1009,2.6f,0)==0);
            // Pan from the Y1009 room to the top of its roof and back.
            assert(live_floor::HeightAt(level,3513,1972,y) && y==1013);
            assert(deck::AutoFocus(17,level.lo,level.rows.raisedDeck,y,true,1009)==1009);
            assert(deck::AutoFocus(17,level.lo,level.rows.raisedDeck,y,false,1023)==1009);
            assert(deck::AutoFocus(17,level.lo,level.rows.raisedDeck,y,true,1013)==1013);
            assert(deck::AutoFocus(17,level.lo,level.rows.raisedDeck,1010,true,1009)==1010);
            assert(deck::AutoFocus(16,level.lo,level.rows.raisedDeck,y,true,1009)==1013);
            assert(level.rows.CutTarget(1009,1013,1.5f)==1010.5f);
            assert(level.rows.CutTarget(1013,1013,1.5f)==1014.5f);
            Grid steps{0,0,5,1,{1009,1009,1010,1010,1011,1011,1012,1012,1013,1013},1009,1014};
            steps.rows.Build(steps);
            assert(steps.rows.CutTarget(1009,1013,1.5f)==1014.5f);
        }
        if (a[0]==17 && a[1]==2 && a[2]==1) padRoom=level;
        if (a[0]==17 && a[1]==3) {
            if (a[2]==0) lower=level;
            if (a[2]==1) stairs=level;
        }
        if (level.span.empty()) continue;
        live_floor::Rows rows;
        rows.Build(level);
        std::vector<bool> filled(size_t(level.w)*level.h);
        for (int j=0; j<level.h; ++j)
            for (unsigned k=rows.offset[j]; k<rows.offset[j+1]; ++k)
                for (int i=rows.runs[k].begin; i<rows.runs[k].end; ++i) {
                    assert(i < level.w && !filled[j*level.w+i]);
                    filled[j*level.w+i] = true;
                }
        const auto low=*std::min_element(level.span.begin(),level.span.end());
        for (int j=0;j<level.h;++j) for(int i=0;i<level.w;++i) {
            const int ground=level.span[2*(size_t(j)*level.w+i)];
            assert(filled[j*level.w+i] == (ground!=65535));
            if (ground==65535) continue;
            assert(live_floor::HeightAt(level,float(level.x0+2*i+1),float(level.z0+2*j+1),y));
            assert(std::abs(y-ground)<=2);
            ++checked;
            if (ground-low>=62) ++high;
        }
    }
    // Floor 7 at Y 1009 looks down to the paired pad on floor 6.
    assert(live_floor::LowerLight(padRoom,3516,1968,1009,y) && y==1001);
    assert(!live_floor::LowerLight(padRoom,3516,1968,1004,y));
    assert(!live_floor::LowerLight(padRoom,3516,1968,1023,y));
    assert(!live_floor::LowerLight(padRoom,3490,1900,1009,y));
    // Floor 3 trail from floor 4, a deep shaft, and blocked candidates.
    Grid landing{3494,1960,1,1,{973,973},973,977};
    Grid upperRoom{3494,1960,1,1,{979,979},977,983};
    std::vector<const Grid*> levels{nullptr,&landing};
    auto trail=[&](float focus,float x,float y,float z,float cost) {
        return live_floor::LowerStep(17,focus,x,y,z,upperRoom,levels,[&](const Grid&){ return cost; });
    };
    assert(trail(979,3499,973.05f,1965,0));
    assert(trail(995,3499,973.05f,1965,0));
    assert(!trail(979,3522,973.05f,1969,0));
    assert(!trail(979,3499,980,1965,0));
    assert(!trail(979,3499,973,1965,5));
    assert(live_floor::PadHit(0.2f,-0.15f,0.1f));
    assert(!live_floor::PadHit(0,8,0));
    assert(!live_floor::PadHit(1,0,0));
    assert(!live_floor::PadHit(0,-8,0));
    // Springlands Spire. A hit on floor 8 through a gap on floor 9.
    assert(live_floor::HeightAt(stairs,3519,1955,y) && y>=1035);
    assert(live_floor::HeightAt(lower,3507,1946,y) && y==1023);
    const auto score = [](const Grid& grid) {
        float height=0;
        return live_floor::HeightAt(grid,3507,1946,height) ? std::fabs(height-1023) : 1e9f;
    };
    std::vector<const Grid*> other{nullptr,&lower};
    assert(live_floor::Pickable(stairs,other,true,score));
    assert(!live_floor::Pickable(stairs,other,false,score));
    assert(!live_floor::Pickable(stairs,other,true,[](const Grid&){return 9.0f;}));
    assert(live_floor::Pickable(lower,{},false,score));
    assert(live_floor::Excluded(17,3519,1036,1953));
    assert(!live_floor::Excluded(17,3519,1023,1940));
    assert(!live_floor::Excluded(17,3508,1031,1939));
    assert(!live_floor::Excluded(16,3519,1036,1953));
    namespace jump = live_floor::spire_jump;
    assert(jump::OnFloor(17,1023,1026) && !jump::OnFloor(17,1031,1037));
    assert(!jump::OnFloor(16,1023,1026));
    assert(jump::Landing(17,3516,1023,1950) && jump::Landing(17,3516,1023,1956));
    assert(jump::Landing(17,3524,1023,1953));
    assert(!jump::Landing(17,3519,1020,1953) && !jump::Landing(17,3516,1020,1950));
    assert(!jump::Landing(17,3519,1023,1953) && !jump::Landing(16,3516,1023,1950));
    for (int x=3513; x<3527; ++x)
        for (int z=1946; z<=1960; ++z)
            for (float h : {1020.f,1023.f}) {
                bool covered=false;
                jump::Frame([&](float u,float v,float w) {
                    if (h==v && std::abs(x-u)<=1 && std::abs(z-w)<=1) covered=true;
                });
                assert(covered);
            }
    // Floor 9 looking into the real floor 8 scene, including the gap
    // absent from the walk grid. Floor 10 is a distant teleport section.
    lower.lo=1023; lower.hi=1026;
    lower.rows.Build(lower);
    for (float focus : {1031.f,1047.f,1013.f}) {
        bool pool=false, pillars=false, corridor=false;
        live_floor::FrameCells(17,lower,3519,1953,40,focus,true,[&](float x,float y,float z) {
            if (x==3520 && z==1952 && y==1020) pool=true;
            if (x==3524 && z==1954 && y==1023) pillars=true;
            if (x==3507 && z==1947 && y>1023) corridor=true;
        });
        assert(pool==(focus==1031) && pillars==pool && corridor==pool);
    }
    auto filtered = stairs;
    live_floor::RemoveSealed(filtered,17,3,1);
    assert(!live_floor::Excluded(17,3519,1031,1953));
    assert(filtered.lo==1031 && filtered.hi==1033);
    assert(jump::Window::Active(17,filtered.lo,filtered.hi,1033.6f));
    assert(!jump::Window::Active(17,lower.lo,lower.hi,1026));
    assert(!jump::Window::Active(17,filtered.lo,filtered.hi,1029));
    assert(!jump::Window::Active(16,filtered.lo,filtered.hi,1034));
    assert(jump::Window::Reveal(3519,1955,12)==1);
    assert(jump::Window::Reveal(3519,1955,40)==0);
    assert(jump::Window::Reveal(3505,1954,12)==0);
    assert(jump::Window::Reveal(3519,1955,26)==0.5f);
    assert(jump::Window::Inside(3519,1953));
    assert(!jump::Window::Inside(3508,1939));
    assert(!jump::Window::Inside(3522,1966));
    const auto cell = [&](int x,int z) {
        return 2*((z-stairs.z0)/2*stairs.w+(x-stairs.x0)/2);
    };
    assert(filtered.span[cell(3519,1953)]==65535 && stairs.span[cell(3519,1953)]!=65535);
    assert(filtered.span[cell(3508,1939)]==1031);
    assert(filtered.span[cell(3522,1966)]==1031);
    std::printf("%u floor grids, %u occupied cells checked, %u far above local minimum\n",header[1],checked,high);
}
