#include "../src/live_floor.h"
#include <cassert>
#include <map>
#include <fstream>
#include <vector>
#include <cstdio>
#include <string>

struct Grid {
    int x0, z0, w, h;
    std::vector<uint16_t> span;
    float lo=0, hi=0;
    live_floor::Rows rows{};
    int fileLevel=0;
};

int main(int argc, char** argv) {
    {
        using namespace live_floor::nomad_basin;
        assert(Top(2,140,254,353,9935,149.5f,210)==160);
        assert(Top(2,122,223,353,9935,149.5f,210)==160);
        assert(Top(2,133,435,353,9935,149.5f,210)==160);
        assert(Top(2,133,435,300,9935,136,158)<158);
        assert(!Top(2,122,237,353,9935,149,210));
        assert(!Top(2,133,435,353,9935,201,240));
        assert(!Top(2,133,435,410,9935,149,210));
        bool bottom=false, pillar=false, landing=false;
        auto sample=[&](float x,float y,float z) {
            assert(x>=180 && x<=365 && z>=9870 && z<=9998);
            if (std::abs(x-280)<4 && std::abs(z-9935)<4) {
                bottom |= y==134;
                pillar |= y==160;
            }
            landing |= std::abs(x-353)<4 && std::abs(z-9935)<4;
        };
        Frame(2,133,435,353,9935,220,160,sample);
        assert(bottom && pillar && landing);
        auto reject=[](float,float,float){assert(false);};
        Frame(2,133,435,1507,10016,700,160,reject);
        Frame(2,133,435,353,9935,220,206,reject);
        Frame(1,133,435,353,9935,220,160,reject);
        Frame(1,133,435,353,9935,220,206,reject,true);
        assert(!InFlightVolume(2,280,280,9935));
        assert(!InFlightVolume(2,1507,205,10016));
        struct Bounds { float minX,minZ,maxX,maxZ; };
        const Bounds bounds{180,9870,365,9998};
        for (int i=212;i<=354;++i) {
            float x=float(i), z=9935;
            live_floor::LimitFlight(bounds,x,z);
            assert(x==i && z==9935);
        }
        float x=170,z=10000;
        live_floor::LimitFlight(bounds,x,z);
        assert(x==180 && z==9998);
        for (float y : {139.f,181.f,185.f,204.5f,240.f}) {
            assert(InFlightVolume(2,280,y,9935));
            bottom=false;
            Frame(2,122,237,280,9935,220,y+2.6f,sample,true);
            assert(bottom);
        }
    }
    {
        live_floor::RemoteLoading loading{};
        assert(loading.Alpha(50,0)==0);
        loading={100};
        assert(loading.Alpha(110,1)==1 && loading.Alpha(1490,1)==1);
        assert(loading.Alpha(1550,7)==1 && loading.Alpha(2100,7)==1);
        assert(loading.Alpha(4300,7)==1 && loading.Alpha(4450,7)==0.5f);
        assert(loading.Alpha(4600,8)==0 && loading.Alpha(4700,9)==0);
        loading={100};
        assert(loading.Alpha(9000,0)==1 && loading.Alpha(18100,0)==1 && loading.Alpha(18400,0)==0);
        loading={100};
        assert(loading.Alpha(18100,8)==1 && loading.Alpha(18400,9)==0);
    }
    {
        for (int hz : {30,60,120}) {
            live_floor::FlightMotion velocity{};
            float moved=0, rise=0;
            const float dt=1.f/hz;
            for (int i=0;i<hz;++i) {
                moved+=velocity.Step(1,0,0,false,dt).forward;
                if (i+1==hz/10) assert(moved>0.29f && moved<0.31f);
            }
            assert(moved>10 && moved<10.01f);
            float coast=0;
            for (int i=0;i<hz;++i) coast+=velocity.Step(0,0,0,false,dt).forward;
            assert(coast<0.31f && velocity.forward==0);
            for (int i=0;i<hz;++i) rise+=velocity.Step(0,0,1,false,dt).up;
            assert(std::fabs(2*rise-moved)<0.001f);
            assert(velocity.Step(0,0,-1,false,dt).up<0);
            velocity={};
            float diagonal=0;
            for (int i=0;i<hz;++i) {
                auto step=velocity.Step(1,1,0,true,dt);
                diagonal+=std::hypot(step.forward,step.right);
            }
            assert(std::fabs(diagonal-2.4f*moved)<0.001f);
        }
    }
    {
        Grid levels[2]{};
        levels[0].lo=850; levels[0].hi=872;
        levels[1].lo=872; levels[1].hi=890;
        live_floor::Flight flight{true,877};
        auto lookup=[&](int i){return &levels[i];};
        auto score=[](const Grid& g,float y){return std::fabs(y-(g.lo==850 ? 867.f : 877.f));};
        assert(flight.Track(0,2,lookup,score)==1 && flight.y==877);
        flight.y=872.25f;
        assert(flight.Track(0,2,lookup,score)==0 && flight.y==872.25f);
        assert(flight.Track(1,2,lookup,score)==1);
        flight.y=849;
        assert(flight.Track(1,2,lookup,score)==0 && flight.y==850);
        flight.y=900;
        assert(flight.Track(0,2,lookup,score)==1 && flight.y==890);
        live_floor::FlightRange site;
        site.Include(0,0);
        site.Include(910,930);
        flight.y=900;
        assert(flight.Track(0,2,lookup,score,site)==1 && flight.y==900);
        flight.y=940;
        assert(flight.Track(0,2,lookup,score,site)==1 && flight.y==930);
        assert(flight.Track(1,2,lookup,[](const Grid&,float){return 1e9f;})==1);
    }
    for (float focus : {4292.f,4300.f,4310.f}) {
        const float rise=live_floor::HunterWallRise(focus,1855,845,-0.84f,851,0.12f,0);
        assert(std::fabs(851+(focus-4262.4f)*(rise-0.12f)-859.25f)<0.01f);
    }
    assert(!live_floor::HunterWallRise(4300,1855,850,0.8f,851,0,0));
    assert(!live_floor::HunterWallRise(4300,1855,850,-0.8f,860,0,0));
    assert(!live_floor::HunterWallRise(4300,1880,850,-0.8f,851,0,0));
    // Pan a sharp silhouette across a vertex in 1/8-cell steps.
    for (float slope : {0.f,0.4f,1.f,-1.f}) {
        float last=0;
        for (int i=-16;i<=16;++i) {
            auto c=live_floor::EdgeCoverage(i/8.f,0, [=](float x,float y) {
                return x+slope*y>0 ? live_floor::Coverage{1,1} : live_floor::Coverage{0,0};
            });
            assert(c.scene>=last && c.scene-last<=0.1875f && c.scene==c.relief);
            last=c.scene;
        }
        assert(last==1);
    }
    live_floor::Coverage grid[]={{0,0},{0,1},{1,0},{1,1}};
    assert((live_floor::ReliefAt<2,2>(grid,0.25f,0.5f)==0.25f));
    assert((live_floor::ReliefAt<2,2>(grid,3.f,2.f)==1));
    // Pan across an edge between two preview floors under the same
    // opaque cavity. Scene and normal relief are identical on both sides.
    float previous=0;
    for (int step=-8;step<=8;++step) {
        live_floor::PreviewSamples samples;
        live_floor::EdgeCoverage(step/8.f,0,[&](float x,float) {
            samples.Add(x>0 ? 981 : 973);
            return live_floor::Coverage{0,0};
        });
        const float weight=samples.Weight(981);
        assert(weight>=previous && weight-previous<=1.f/16);
        assert(weight+samples.Weight(973)==1 && samples.Weight(993)==0);
        previous=weight;
    }
    assert(previous==1);
    for (bool rawFirst : {false,true}) {
        live_floor::WheelSource source;
        live_floor::FloorWheel wheel;
        int floor=8;
        floor+=wheel.Step(source.Read(rawFirst,120,1000),1000);
        floor+=wheel.Step(source.Read(!rawFirst,120,1001),1016);
        assert(floor==9 && wheel.Step(0,1250)==0);
        floor+=wheel.Step(source.Read(!rawFirst,-120,1300),1300);
        floor+=wheel.Step(source.Read(rawFirst,-120,1301),1316);
        assert(floor==8 && wheel.Step(0,1550)==0);
        assert(wheel.Step(60,1600)==0 && wheel.Step(60,1610)==1);
        assert(wheel.Step(120,1640)==0 && wheel.Step(-120,1670)==0);
        assert(wheel.Step(0,1820)==-1);
        assert(wheel.Step(240,2100)==1 && wheel.Step(0,2170)==0);
        assert(wheel.Step(0,2300)==1 && wheel.Step(0,2600)==0);
    }
    Grid room{0,0,6,6,std::vector<uint16_t>(72,100)};
    Grid balcony{0,0,6,6,std::vector<uint16_t>(72,108)};
    const auto survey=[&](float ceiling) {
        return live_floor::SurveyTop(room,&balcony,5,100,5,[&](float,float,float){return ceiling;});
    };
    assert(survey(104)==103.65f && survey(111)==110.65f);
    assert(survey(-1)==0 && survey(0)==109.4f);
    assert(live_floor::GalleryLimit(&balcony,5,100,5,120)==107);
    assert(live_floor::GalleryLimit(&balcony,5,100,5,106)==106);
    assert(live_floor::GalleryLimit(&balcony,30,100,5,120)==120);
    balcony.span.assign(72,112);
    assert(survey(0)==113.4f);
    balcony.span.assign(72,65535);
    assert(survey(0)==0);
    assert(live_floor::GalleryLimit(&balcony,5,100,5,120)==120);
    assert(live_floor::SurveyTop(room,&balcony,5,100,5,[](float x,float,float z){
        return x==5 && z==5 ? 103.f : 109.f;
    })==108.65f);
    assert(live_floor::PoolPreview(3519,1953,.73f,-.52f,.44f)==1);
    assert(live_floor::PoolPreview(3519,1953,.01f,-1,0)==0);
    // Springlands floor 7, orbit from the lava pool toward the doorway.
    assert(live_floor::PoolPreview(3516,1957,.58432f,-.58922f,-.55802f)==1);
    assert(live_floor::PoolPreview(3516,1957,-.55802f,-.58922f,.58432f)==0);
    assert(live_floor::PoolPreview(3516,1957,-.58f,-.59f,-.56f)==0);
    assert(live_floor::PoolPreview(3490,1976,.58f,-.59f,-.56f)==0);
    // Interior gap at X=7. The wall survey must reach the far room
    // and ignore an isolated prop at the perimeter.
    for (int j=0;j<room.h;++j) room.span[2*(j*room.w+3)]=65535;
    auto outer=[](float x,float,float z){
        assert(x==11);
        return z==5 ? 103.f : 114.f;
    };
    assert(live_floor::ExteriorTop(4,room,3,100,5,1,0,outer)==113.85f);
    assert(live_floor::ExteriorTop(4,room,3,100,5,0,0,outer)==0);
    assert(live_floor::ExteriorTop(4,room,3,100,5,1,0,[](float,float,float){return -1.f;})==0);
    assert(live_floor::ShaftCeiling(1959)==1037);
    assert(live_floor::ShaftCeiling(1945)==1029);
    namespace deck = live_floor::spire_deck;
    {
        // Floor 6 from above the southern railing, looking down into Floor 5.
        constexpr float x=3505.8f,y=1024.23f,z=1981.35f;
        const auto cut=deck::Gallery(17,1009,1013,1009,x,y,z);
        assert(cut.At(3504,1953)<1008 && cut.At(3519,1969)<1011);
        assert(cut.At(3524,1949)>=1015.29f);
        const float dx=(3507-x)/(y-993), dz=(1957-z)/(y-993);
        auto hidden=[&](deck::GalleryCut plane,float& hit) {
            const float drop=live_floor::Entry(y-plane.At(x,z),-1,plane.gx*dx+plane.gz*dz);
            return deck::HiddenRay(x+dx*drop,y-drop,z+dz*drop,dx,dz,&hit);
        };
        float hit=0;
        assert(hidden({1015.30f,0,0},hit));
        hit=0;
        assert(!hidden(cut,hit) && hit>=993 && hit<1009);
        assert(deck::Gallery(17,1009,1013,1009,3524,1013,1949).At(3524,1949)<=1011.91f);
        assert(!deck::Gallery(16,1009,1013,1009,x,y,z).top);
        assert(!deck::Gallery(17,1009,1013,1013,x,y,z).top);
    }
    for (float tilt : {0.35f,0.52f,0.85f,1.55f}) {
        for (float facing : {-1.f,1.f}) {
            const float vz=facing*std::cos(tilt),vy=-std::sin(tilt);
            assert(live_floor::RoomTop(17,1009,3522,1954,0,vy,vz)==1015.30f);
            assert(live_floor::RoomTop(17,1009,3508,1962,0,vy,vz)==0);
            assert(live_floor::RoomTop(16,1009,3522,1954,0,vy,vz)==0);
        }
    }
    assert(live_floor::RoomTop(17,1009,3513,1972,0,-1,0)==0);
    assert(live_floor::RoomTop(17,1009,3516,1947,0,-1,0)==1015.30f);
    assert(live_floor::RoomTop(17,973,3522,1957,0,-1,0)==978.95f);
    float hitY=0;
    assert(!deck::HiddenRay(3522.5f,1014.5f,1948.5f,0,-2,&hitY));
    assert(hitY>1013 && hitY<1014.5f);
    assert(!deck::HiddenRay(3522.5f,1014.5f,1954.5f,0,0,&hitY));
    assert(hitY==1009);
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
    Grid wallRoom{3514,1954,2,1,{1001,1001,1001,1001},997,1003};
    int faces=0;
    auto count=[&](float x,float y,float z) {
        assert(x!=3516 || z!=1955);
        if (y==1007.95f) ++faces;
    };
    live_floor::FrameWalls(17,wallRoom,1007.95f,count);
    assert(faces==6);
    faces=0;
    live_floor::FrameWalls(4,wallRoom,1007.95f,count);
    assert(faces==6);
    wallRoom.span[2]=65535;
    faces=0;
    live_floor::FrameWalls(17,wallRoom,1007.95f,[&](float,float y,float) {
        if (y==1007.95f) ++faces;
    });
    assert(faces==4);
    for (float down : {std::sin(0.35f),0.35f,0.42f,0.53f,0.8f}) {
        const float top=live_floor::RoomTop(17,997,3514,1960,0,-down,-std::sqrt(1-down*down));
        if (down<0.6f) assert(std::fabs(top-1011)<0.001f);
        else assert(top>1007.95f && top<1009);
    }
    assert(live_floor::RoomTop(17,997,3514,1960,0,-1,0)==1007.95f);
    assert(live_floor::LandingLift(17,997,3514,1960,0,-1,0,16)==0);
    assert(live_floor::LandingLift(17,997,3514,1960,0,-0.5f,0.866f,16)==0);
    assert(live_floor::LandingLift(17,1009,3514,1960,0,-0.5f,-0.866f,16)==0);
    // Both parts of the floor 2 gallery are hidden, including from
    // an oblique angle. The adjacent spike chamber and upper floor remain.
    assert(deck::HiddenRay(3522,977,1969,0,0));
    assert(deck::HiddenRay(3516,977,1966,0,0));
    assert(deck::HiddenRay(3522,977,1969,-1,-0.6f));
    assert(!deck::HiddenRay(3514,977,1959,0,0));
    // Both arms of the recessed floor between pad B and the lava.
    assert(deck::HiddenRay(3507,996.88f,1951,0,0));
    assert(deck::HiddenRay(3516,996.88f,1948,0,0));
    assert(deck::HiddenRay(3512.07f,996.88f,1951.74f,-0.0178f,0.00009f));
    assert(!deck::HiddenRay(3506.5f,996.88f,1943.5f,0,0));
    assert(!deck::HiddenRay(3508,996.88f,1957,0,0));
    assert(!live_floor::Excluded(17,3514,981,1951));
    assert(!deck::HiddenRay(3516,984,1966,0,0));
    assert(!live_floor::Excluded(17,3516,981,1966));
    // Floor 4 remains hidden while looking down from floor 5.
    assert(deck::HiddenRay(3517.5f,1003,1943.5f,0,0));
    assert(deck::HiddenRay(3517.5f,996,1943.5f,0,0));
    assert(deck::HiddenRay(3523.5f,1003,1943.5f,-0.6f,0));
    // Outer masonry belongs only to the cavity. The opposite partition
    // borders the playable room. Check the ceiling over the west pocket too.
    assert(deck::HiddenRay(3526.5f,997,1943.5f,1,0));
    assert(!deck::HiddenRay(3512.5f,997,1943.5f,-1,0));
    assert(deck::HiddenRay(3490.5f,1009,1943.5f,0,0));
    // Floor 5 above the lava. The playable side continues up from Y993.
    assert(!deck::HiddenRay(3518.5f,1004,1954.5f,0,-1));
    assert(!deck::HiddenRay(3518.5f,1004,1956.5f,1,0));
    // A higher playable slab takes priority over the same cavity.
    assert(deck::HiddenRay(3515.5f,996,1972.5f,0,0));
    assert(!deck::HiddenRay(3515.5f,1003,1972.5f,0,0));
    assert(!deck::HiddenRay(3505.5f,997,1958.5f,0,0));
    assert(!deck::HiddenRay(3515.5f,1026,1949.5f,0,0));
    live_floor::FrameBounds bounds;
    bounds.Include(3512,1946);
    bounds.Include(3528,1961);
    assert(bounds.Outside(3530,1956,0.2f,1));
    assert(!bounds.Outside(3530,1956,-1,0));
    assert(!bounds.Outside(3528,1956,1,0));
    // Floor 4, two stone buttresses and the landing between them.
    for (float x : {3493.5f,3506.5f}) {
        float hit=0;
        assert(!deck::HiddenRay(x,996.88f,1934,0,-0.8f,&hit,993) && !hit);
    }
    // Floor 5: a sealed room shares the outer wall. Its stone face
    // is visible from inside, but looking down into it stays masked.
    float wallY=0;
    assert(!deck::HiddenRay(3503.5f,1007,1940.5f,0,-1,&wallY,1001));
    assert(wallY==1005.5f);
    assert(deck::HiddenRay(3503.5f,1007,1938.5f,0,0,nullptr,1001));
    assert(deck::HiddenRay(3517.5f,1003,1943.5f,0,0,nullptr,1001));
    float balconyY=0;
    assert(!deck::HiddenRay(3500,996.88f,1935,0,0,&balconyY,993) && balconyY==993);
    namespace plan=live_floor::gallery_plan;
    assert(plan::Applies(17,2,2) && !plan::Applies(17,2,1) && !plan::Applies(16,2,2));
    int walk=0,raised=0;
    for (int x=3480;x<3536;++x) for (int z=1928;z<1984;++z) {
        const int y=plan::Floor(x,z);
        if (y) assert(x>=3509 && x<3529 && z>=1946 && z<1965);
        walk+=y==1009;
        raised+=y==1010;
    }
    assert(walk==184 && raised==33);
    struct Tile {
        int x0=3480,z0=1928,w=112,h=112;
        std::vector<uint8_t> flags=std::vector<uint8_t>(112*112,0);
    } tile;
    live_floor::gallery_plan::Filter(tile);
    assert(std::count(tile.flags.begin(),tile.flags.end(),0)==4*(walk+raised));
    assert(tile.flags[2*(1954-1928)*112+2*(3496-3480)]==2);
    assert(tile.flags[2*(1945-1928)*112+2*(3518-3480)]==3);
    assert(!plan::Floor(3496,1954) && !plan::Floor(3507,1964));
    assert(plan::Floor(3522,1963)==1009 && plan::Floor(3510,1949)==1010);
    assert(deck::LeavesTower(3525,1030,1950,1,0));
    assert(!deck::LeavesTower(3525,1030,1950,0,0));
    // The lava-side wall is shared with a sealed room. Its vertical
    // face must survive the mask even where there is no walking grid.
    for (float x : {3520.5f,3521.5f,3523.5f,3525.5f,3526.5f}) {
        for (float dz : {0.5f,1.f,2.f}) {
            hitY=0;
            assert(!deck::HiddenRay(x,1028,1960-3*dz,0,dz,&hitY));
            assert(hitY>=1023 && hitY<=1025);
        }
        assert(deck::HiddenRay(x,1026,1965.5f,0,0));
    }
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
    assert(live_floor::StepHit(0.03f,0.1f,0.02f));
    assert(!live_floor::StepHit(0,0.3f,0)); // floor above
    assert(!live_floor::StepHit(0.25f,0.02f,0)); // wall in front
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
    assert(live_floor::StructuralLayer(17,0,1,955,972));
    assert(!live_floor::StructuralLayer(17,0,1,955,973));
    assert(!live_floor::StructuralLayer(17,1,1,955,972));
    assert(!live_floor::StructuralLayer(17,0,0,955,972));
    if (argc < 2) return 0;
    std::string path=argv[1];
    std::ifstream levelFile(path.substr(0,path.find_last_of("/\\")+1)+"levels.txt");
    int site,part,file,counts[7]={},removed[7]={};
    float lo,hi;
    while (levelFile>>site>>part>>file>>lo>>hi) {
        const bool skip=live_floor::StructuralLayer(site,part,file,lo,hi);
        if (site<12 || site>18) { assert(!skip); continue; }
        if (skip) ++removed[site-12];
        else ++counts[site-12];
        if (site==17 && part==1 && file==0) assert(!skip && counts[5]==2 && lo==973);
    }
    constexpr int expected[]={8,11,9,9,9,9,9};
    for (int i=0;i<7;++i) {
        assert(counts[i]==expected[i]);
        assert(removed[i]==(i==0 || i==2 || i==5 || i==6));
    }
    std::ifstream f(argv[1],std::ios::binary);
    uint32_t header[2]{};
    f.read(reinterpret_cast<char*>(header), sizeof header);
    assert(f && header[0]==0x31524c46);
    Grid lower{}, stairs{}, padRoom{};
    std::map<std::pair<int,int>,std::vector<Grid>> groups;
    levelFile.clear();
    levelFile.seekg(0);
    unsigned checked=0, high=0;
    for (unsigned n=0; n<header[1]; ++n) {
        int a[7]{};
        f.read(reinterpret_cast<char*>(a),sizeof a);
        assert(f && a[5]>=0 && a[5]<=4096 && a[6]>=0 && a[6]<=4096);
        Grid level{a[3],a[4],a[5],a[6],{}};
        level.span.resize(size_t(level.w)*level.h*2);
        f.read(reinterpret_cast<char*>(level.span.data()),level.span.size()*2);
        assert(f);
        if (a[0]==49 && a[1]==0 && a[2]==1) {
            using live_floor::HunterLandingFocus;
            for (float z : {1847.f,1859.9f,1861.f,1862.f})
                assert(HunterLandingFocus(49,level,4306.4f,z,864)==871);
            assert(HunterLandingFocus(49,level,4306,1854,864)==864);
            assert(HunterLandingFocus(49,level,4308,1869,859)==859);
            assert(HunterLandingFocus(17,level,4306,1861,864)==864);
        }
        if (a[0]==49 && a[1]==0 && a[2]==2) {
            level.lo=872; level.hi=890;
            live_floor::RemoveSealed(level,49,0,2);
            level.rows.Build(level);
            float below=0;
            assert(live_floor::HeightAt(level,4291,1856,below) && below==877);
            assert(level.rows.walkY==885 && level.rows.FocusCell(885));
            assert(!level.rows.FocusCell(877) && !level.rows.FocusCell(872));
            assert(!level.rows.FocusCell(889));
            const float gap=level.rows.walkY-below;
            assert(live_floor::OccupiedWeight(true,0,0,gap)==1);
            assert(live_floor::OccupiedWeight(true,6,-6,gap)==1);
            assert(live_floor::OccupiedWeight(true,15,0,gap)==0.5f);
            assert(live_floor::OccupiedWeight(true,18,0,gap)==0);
            assert(live_floor::OccupiedWeight(false,0,0,gap)==0);
        }
        if (a[0]==49 && a[1]==0 && a[2]==0) {
            live_floor::RemoveSealed(level,49,0,0);
            level.rows.Build(level);
            for (float distance : {12.f,40.f,400.f}) {
                float x=4109,z=1856;
                level.rows.LimitFocus(level,distance,x,z);
                assert(x>=4154 && x<4161 && z==1856);
                x=4161; z=1854;
                level.rows.LimitFocus(level,distance,x,z);
                assert(x==4161 && z==1854);
                x=6000; z=3000;
                level.rows.LimitFocus(level,distance,x,z);
                assert(x<=4338 && z<=1920);
            }
        }
        assert(levelFile>>site>>part>>file>>lo>>hi);
        assert(site==a[0] && part==a[1] && file==a[2]);
        if (!live_floor::StructuralLayer(site,part,file,lo,hi)) {
            Grid copy=level;
            copy.lo=lo; copy.hi=hi; copy.fileLevel=file;
            live_floor::RemoveSealed(copy,site,part,file);
            groups[{site,part}].push_back(std::move(copy));
        }
        if (a[0]==17 && a[1]==1 && a[2]==1) {
            level.lo=977; level.hi=983;
            assert(deck::HiddenRay(3514.94f,996.88f,1966.02f,0,0));
            assert(live_floor::Excluded(17,3514.94f,989,1966.02f));
            assert(!live_floor::Excluded(17,3514.94f,981,1966.02f));
            Grid deep{3514,1966,1,1,{973,973},973,974};
            std::vector<const Grid*> candidates{&deep,&level};
            assert(live_floor::CavityPreview(17,candidates,993,3514.94f,989,1966.02f,0,0)==981);
            assert(live_floor::CavityPreview(17,candidates,993,3514.94f,989,1966.02f,10,0)==0);
            assert(live_floor::CavityPreview(17,candidates,973,3514.94f,989,1966.02f,0,0)==0);
            live_floor::PreviewSamples owner[4]{};
            for (auto& sample:owner) sample.Add(981);
            live_floor::Coverage blocked[4]{};
            assert((live_floor::ReliefAt<2,2>(blocked,0.5f,0.5f,owner,981)==1));
            assert((live_floor::ReliefAt<2,2>(blocked,0.5f,0.5f,owner,973)==0));
        }
        if (a[0]==17 && a[1]==0 && a[2]==1) {
            level.lo=955; level.hi=972;
            level.rows.Build(level);
            assert(level.rows.walkY==964 && level.rows.walkHigh==966);
            assert(level.rows.FocusCell(963) && level.rows.FocusCell(966));
            assert(!level.rows.FocusCell(955) && !level.rows.FocusCell(971));
            float landing=0, pit=0;
            assert(live_floor::HeightAt(level,3514,1966,landing) && landing==971);
            assert(live_floor::HeightAt(level,3483,1966,pit) && pit<=956);
            Grid incline{0,0,7,1,{955,955,957,957,959,959,65535,65535,961,961,963,963,965,965},955,966};
            incline.rows.Build(incline);
            assert(!incline.rows.walkY);
        }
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
    // Floor 6 at Y 1009 looks down to the paired pad on floor 5.
    assert(live_floor::LowerLight(padRoom,3516,1968,1009,y) && y==1001);
    assert(!live_floor::LowerLight(padRoom,3516,1968,1004,y));
    assert(!live_floor::LowerLight(padRoom,3516,1968,1023,y));
    assert(!live_floor::LowerLight(padRoom,3490,1900,1009,y));
    // Springlands keeps its entrance and beacon route on the middle sheet.
    for (auto& [key,levels] : groups) {
        const auto count=levels.size();
        live_floor::OrderLevels(levels);
        assert(levels.size()==count);
        for (size_t i=0;i<count;++i)
            for (size_t j=i+1;j<count;++j) {
                assert(levels[i].fileLevel!=levels[j].fileLevel);
                assert(levels[i].lo<levels[j].hi);
            }
        if (argc>2) {
            std::printf("%d,%d",key.first,key.second);
            for (auto& lv:levels) std::printf(",%d",lv.fileLevel);
            std::puts("");
        }
    }
    // Hidden Tomb Entry: the upper hall spans a lower passage. The
    // recessed focus is two metres below the dominant tiles.
    const auto& tomb=groups.at({90,0});
    // Pan from the sarcophagus across the stair lip. The sampled floor
    // varies by six metres, but the overview must stay below the upper hall.
    live_floor::Rows tombRows;
    tombRows.Build(tomb[0]);
    assert(tombRows.deckY==1271 && tombRows.DeckTop(tomb[1].lo)==1274.5f);
    assert(!tombRows.DeckTop(1273) && !tombRows.DeckTop(1281));
    assert(!live_floor::Rows::DominantDeck(tomb[1]));
    Grid slope=tomb[0];
    for (size_t i=0;i<slope.span.size();i+=2)
        if (slope.span[i]!=65535) slope.span[i]=1269+(i/2)%7;
    assert(!live_floor::Rows::DominantDeck(slope));
    for (float focus : {1277.f,1279.f,1280.f})
        for (float eye : {1319.78f,1326.4f,1332.f})
            assert(live_floor::TombHallTop(90,tomb[1].lo,focus,eye)==1284.4f);
    assert(live_floor::TombHallTop(90,tomb[1].lo,1279,1284)<1283);
    assert(!live_floor::TombHallTop(90,tomb[0].lo,1279,1326));
    assert(!live_floor::TombHallTop(90,tomb[1].lo,1294,1326));
    assert(!live_floor::TombHallTop(89,tomb[1].lo,1279,1326));
    assert(live_floor::LevelRoom(tomb[1],6721,1277,6513,31));
    assert(live_floor::LevelRoom(tomb[1],6723,1277,6526,31));
    assert(!live_floor::LevelRoom(tomb[0],6723,1277,6526,31));
    Grid ramp{0,0,12,6,{}};
    for (int i=0;i<72;++i) {
        const uint16_t h=100+i%12;
        ramp.span.insert(ramp.span.end(),{h,h});
    }
    assert(!live_floor::LevelRoom(ramp,12,106,6,30));
    // The pipe and its submerged landing span two teleporter grids.
    assert(live_floor::ConnectedSections(11) && !live_floor::ConnectedSections(10));
    const auto& upper=groups.at({11,1});
    const auto& lowerPart=groups.at({11,0});
    assert(upper.size()==3 && lowerPart.size()==2);
    const auto& drop=live_floor::floodedShafts[0];
    float atPipe=0,atBed=0;
    assert(live_floor::HeightAt(upper[1],3084.22f,7631.05f,atPipe) && std::abs(atPipe-drop.lip)<=2);
    assert(live_floor::HeightAt(lowerPart[1],drop.x,drop.z,atBed) && atBed==drop.bed);
    const auto shaftCost=[](const Grid& g,float x,float y,float z) {
        float h=0;
        return live_floor::HeightAt(g,x,z,h) ? std::abs(h-y) : 1e9f;
    };
    const std::vector<const Grid*> around{&lowerPart[0],&lowerPart[1],&upper[0],&upper[2]};
    assert(live_floor::ShaftBelow(11,upper[1],&upper[0],around,shaftCost)==&lowerPart[1]);
    assert(live_floor::ShaftBelow(10,upper[1],&upper[0],around,shaftCost)==&upper[0]);
    const Grid* ordered[]={&lowerPart[0],&lowerPart[1],&upper[0],&upper[1],&upper[2]};
    live_floor::Flight dive{};
    int showing=3;
    for (int height=760;height>=716;--height) {
        dive.y=float(height);
        showing=dive.Track(showing,5,[&](int i){return ordered[i];},
            [&](const Grid& g,float y){return shaftCost(g,drop.x,y,drop.z);});
        assert(dive.y==height && (showing==3 || showing==1));
        if (height<=727) assert(showing==1);
    }
    // Nomad: the entrance used to share the lowest lava bed's sheet.
    // Each adjacent pair must have direct evidence for ascending order.
    const auto& nomad=groups.at({2,0});
    assert(nomad.size()==6);
    for (size_t i=0;i<nomad.size();++i) {
        assert(nomad[i].fileLevel==int(i));
        if (i) assert(live_floor::ClearlyBelow(nomad[i-1],nomad[i]));
        for (size_t j=0;j<i;++j)
            assert(!live_floor::ClearlyBelow(nomad[i],nomad[j]));
    }
    assert(groups.at({1,0})[0].fileLevel==1);
    assert(groups.at({1,0})[1].fileLevel==2);
    assert(groups.at({49,0})[0].fileLevel==0);
    for (int band=0;band<4;++band) assert(groups.at({134,band}).size()==1);
    const auto& springlands=groups.at({0,0});
    assert(springlands[0].fileLevel==1 && springlands[1].fileLevel==0 && springlands[2].fileLevel==2);
    // Floor 2 trail from floor 3, a deep shaft, and blocked candidates.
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
    // Springlands Spire. A hit on floor 7 through a gap on floor 8.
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
    // Floor 8 looking into the real floor 7 scene, including the gap
    // absent from the walk grid. Floor 9 is a distant teleport section.
    lower.lo=1023; lower.hi=1026;
    lower.rows.Build(lower);
    // The sealed area above the Floor 7 corridor must never mask the
    // corridor as the automatic wall cut rises and falls while panning.
    assert(deck::HiddenRay(3507.5f,1032,1965.5f,0,0));
    for (float top : {1028.f,1029.9f,1030.5f,1032.f,1035.f}) {
        const float cut=top-deck::CeilingTrim(17,lower,top,0,0,3508,1965);
        assert(cut>1025 && cut<1030 && cut<=top);
        assert(!deck::HiddenRay(3507.5f,cut,1965.5f,0,0,&hitY) && hitY==1023);
        assert(deck::CeilingTrim(16,lower,top,0,0,3508,1965)==0);
    }
    for (int i=0;i<=10;++i) {
        const float fraction=i/10.f;
        const float top=1029.85f+7*fraction;
        const float gx=.61f*fraction,gz=.14f*fraction;
        const float trim=deck::CeilingTrim(17,lower,top,gx,gz,3526,1960);
        assert(top-trim-15*gx+9*gz<1030);
        if (i==10) assert(trim==0);
    }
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
    assert(live_floor::NearbyLanding(&filtered,3519,1953,1023,16)==1031);
    assert(jump::Window::Active(17,filtered.lo,filtered.hi,1033.6f));
    assert(!jump::Window::Active(17,lower.lo,lower.hi,1026));
    assert(!jump::Window::Active(17,filtered.lo,filtered.hi,1029));
    assert(!jump::Window::Active(16,filtered.lo,filtered.hi,1034));
    assert(jump::Window::Reveal(3519,1955,12)==1);
    assert(jump::Window::Reveal(3520,1960,18)>0.8f);
    assert(jump::Window::Reveal(3520,1960,18,true)==0);
    assert(jump::Window::Reveal(3519,1955,12,true)==0);
    assert(jump::Window::Reveal(3519,1955,40)==0);
    assert(jump::Window::Reveal(3505,1954,12)==0);
    assert(jump::Window::Reveal(3519,1955,26)==0.5f);
    using Window = jump::Window;
    assert(Window::CutWeight(3519,1953)==1 && Window::CutWeight(3520,1960)==1);
    assert(Window::CutWeight(3500,1953)==0);
    // First solid voxel below the cut in the surveyed tower.
    const auto surface = [](float x,float z) {
        float y=0;
        const float cut=Window::lip+Window::rise*(z-Window::lipZ);
        assert(!deck::HiddenRay(x,cut,z,0,0,&y));
        return y;
    };
    assert(surface(3520.5f,1942.5f)==1023); // teleporter
    assert(surface(3520.5f,1948.5f)==1020); // lava
    assert(surface(3522.5f,1962.5f)==1031); // upper landing
    for (auto pad : jump::platforms)
        assert(surface(pad.x+1,pad.z+1.5f)==1023);
    const auto cell = [&](int x,int z) {
        return 2*((z-stairs.z0)/2*stairs.w+(x-stairs.x0)/2);
    };
    assert(filtered.span[cell(3519,1953)]==65535 && stairs.span[cell(3519,1953)]!=65535);
    assert(filtered.span[cell(3508,1939)]==1031);
    assert(filtered.span[cell(3522,1966)]==1031);
    std::printf("%u floor grids, %u occupied cells checked, %u far above local minimum\n",header[1],checked,high);
}
