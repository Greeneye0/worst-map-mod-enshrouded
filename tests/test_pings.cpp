
#include <cstdint>
#include <cstring>
#include <cassert>
#include <algorithm>
namespace minimap_players {uint32_t ColorFor(uint32_t id){return id;}}
namespace shared_pins {float FromFixed(int64_t i){return float(double(i)/4294967296.0);}}
struct {bool pingsOn=true;unsigned pingCount=16,pings=24;} M;
alignas(8) uint8_t fakeUi[256]{},data[4096]{},fakeClient[8192]{};
void* GetUiG(){return fakeUi;}
float py=850;
bool LocalPlayerY(uint8_t*,float& y){y=py;return true;}
bool GetHudPlayerWorldPos(uint8_t*,float& x,float& z){x=4300;z=1850;return true;}

#include <cmath>
#define UMM_DEV_BRIDGE 1
uint8_t* GetUiClient(){return fakeClient;}
uint8_t* GameClientOf(uint8_t* c){return c;}
namespace live_view {
int g_pickState=0;
float g_pickAt[3]={};
int mode=0;
bool LiveRay(uint8_t*,const float* a,const float* b,float* hit) {
 g_pickState=5;
 if(mode==3 && a[1]>b[1]) {hit[1]=848;return true;}
 if(mode==1 && a[0]==4300){hit[1]=857;return true;}
 if(mode==2 && a[0]!=4300 && b[1]<853){hit[0]=4299;hit[1]=852;hit[2]=1850;return true;}
 return false;
}
}

#include "../src/ping_surface.h"
namespace greeneye {const char* DataPath(const char*){return "data/ping_surface.bin";}}
uint64_t GetTickCount64(){return 1000;}
#define UMM_PING_LOGIC_TEST
#include "../src/ping_aim.h"
#include <atomic>
#include <vector>
namespace minimap_players {uint32_t localId=4;}
namespace creature_live {
struct LiveCreature {float x,y,z;bool dead=false;};
std::vector<LiveCreature> creatures;
const auto& Nearby(float,float,float){return creatures;}
bool Position(const LiveCreature&,float* out){
 if(creatures.empty()) return false;
 auto c=creatures.front();out[0]=c.x;out[1]=c.y;out[2]=c.z;return true;
}
bool Dead(const LiveCreature&){return creatures.empty() || creatures.front().dead;}
}
namespace live_view {
int sent=0;float lastZ=0;
void SendSpot(uint8_t*,int,float,float,float z,bool){++sent;lastZ=z;}
}
int kCmdPing=1,kCirclePrimitive=2,kCircleOutlinePrimitive=3;
bool g_modOff=false,g_minimapSettingsOpen=false,g_findDialogOpen=false,g_sendCommand=true;
std::atomic<bool> g_aimClick{false};
uint64_t g_aimClickUntil=0;
struct {bool aimPing=false;} g_keys;
bool reserve=false;
bool GliderReservesPing(){return reserve;}
bool BindingDown(bool b){return b;}
bool PlayKeysFree(uint8_t* c){return c[0x1cd8]==1;}
template<class... Args> void DrawAssetRectAbs(Args...){}
template<class... Args> void DrawSolidRectAbs(Args...){}
float objectZ=0;
bool PingObjectSurface(uint8_t*,const float*,const float*,float* p){
 p[0]=p[1]=0; p[2]=objectZ;return objectZ!=0;
}
#include "../src/aim_ping.inl"
#include "../src/map_pings.inl"
void TestAim(){
 using namespace ping_aim;
 Gesture g;
 assert(g.Step(false,true,false)==Action::Idle && g.Step(true,true,false)==Action::Idle);
 g.Step(true,false,false);
 assert(g.Step(true,true,false)==Action::Aim && g.Step(true,true,true)==Action::Confirm);
 assert(g.Step(true,false,false)==Action::Idle);
 g.Step(true,true,false);assert(g.Step(false,false,false)==Action::Idle);
 g.Step(true,true,false);assert(g.Step(true,false,false)==Action::Confirm);
 Ray r;
 float matrix[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
 assert(r.Center(matrix,matrix));
 float limit=14;
 assert(!r.Creature(0,-1,15,limit) && !r.Creature(2,-1,8,limit));
 assert(r.Creature(0,-1,10,limit) && r.Creature(0,-1,5,limit) && limit==5);
 assert(!r.Creature(0,-1,7,limit));
 float vp[]={0,0,1920,1080};
 auto frame=[&](bool down){
     g_keys.aimPing=down; Poll(fakeClient,true);
     Draw(fakeClient,nullptr,matrix,matrix,vp);
 };
 fakeClient[0x1cd8]=1;
 frame(true);frame(false);assert(!live_view::sent);
 creature_live::creatures={{0,-.85f,12}};
 struct Key{int vk;bool shift,ctrl,alt;};
 struct {int keyCount;Key keys[3];} binds{3,{{4,true,false,false},{4,true,true,false},{70,false,false,false}}};
 assert(StripFlightChord(binds) && binds.keyCount==2 && binds.keys[0].ctrl && binds.keys[1].vk==70);
 assert(!StripFlightChord(binds));
 reserve=true;
 for(int n=0;n<20;++n){
     frame(true);assert(!Active() && !g_aimClickUntil);
     g_aimClick=true;frame(true);frame(false);assert(!live_view::sent);
 }
 puts("PASS: 20 gliding tricks without aim, click or release pings");
 reserve=true;frame(true);reserve=false;frame(true);frame(false);assert(!live_view::sent);
 frame(true);fakeClient[0x1cd8]=5;frame(false);assert(!live_view::sent);
 fakeClient[0x1cd8]=1;
 frame(true);g_aimClick=true;frame(true);frame(false);
 assert(live_view::sent==1 && live_view::lastZ==12);
 float x=0,y=0,z=12;
 creature_live::creatures[0].x=4;
 assert(!Follow(2,5,x,y,z,1001));
 assert(Follow(4,5,x,y,z,1001) && x==4);
 x=0;assert(!Follow(4,6,x,y,z,1002));
 creature_live::creatures[0].x=0;
 frame(true);frame(false);assert(live_view::sent==2);
 creature_live::creatures[0].dead=true;
 assert(!Follow(4,7,x,y,z,1003));
 objectZ=6;creature_live::creatures[0].dead=false;
 frame(true);frame(false);
 assert(live_view::sent==3 && live_view::lastZ==6 && !target.deadline);
 objectZ=20;
 frame(true);frame(false);
 assert(live_view::sent==4 && live_view::lastZ==12 && target.deadline);
 target={};objectZ=0;
 puts("PASS: nearest object occludes creature, nearer creature remains trackable");
 puts("PASS: aim, menu cancellation, miss, click, release, creature tracking and replacement");
}
int main(){
 {
    for(float tx:{-100.f,800.f,2500.f}) for(float ty:{-400.f,500.f,1400.f}) {
        map_pings::MapBounds bounds{70,180,1850,910};
        float x=tx,y=ty,dx=0,dy=0;
        bool edge=bounds.Place(x,y,dx,dy);
        assert(edge==(tx!=800 || ty!=500));
        assert(x>=70 && x<=1850 && y>=180 && y<=910);
        if(edge) {
            assert(std::abs(std::hypot(dx,dy)-1)<.001f && dx*(tx-x)+dy*(ty-y)>0);
            float x2=tx,y2=ty;
            assert(bounds.Place(x2,y2,dx,dy) && std::hypot(x2-x,y2-y)>90);
        }
        x=500;y=550;
        assert(!bounds.Place(x,y,dx,dy) && x==500 && y==550);
    }
    puts("PASS: ping locators on all edges and corners, overlapping targets and pan back");
 }

 ping_aim::MapPress press;
 assert(press.Step(true,true) && !press.Step(true,true) && !press.Step(true,false));
 assert(!press.Step(false,false) && !press.Step(true,false) && !press.Step(true,true));
 // A 5 m ping viewed upwards. Even the first 10 m used to stay full size.
 for (float slope : {0.f,.6f,.95f}) {
    map_pings::MoteScale scale{0,20000,3,3+20000*slope,5};
    auto at=[&](float h){return scale(h*scale.endDepth/(20000*(3+h*slope)));};
    assert(at(0)==1 && at(2)<.7f && at(5)<.5f && at(10)<.31f);
    assert(at(2)>at(5) && at(5)>at(10) && at(10)>at(50));
    assert(at(20000)==.12f);
 }
 map_pings::MoteScale clipped{5,20000,.2f,16000,5};
 assert(clipped(0)<.5f && clipped(.99999f)<clipped(0));
 puts("PASS: nearby ping motes taper with height at level and steep camera angles");
 const float cameraPos[]={0,1,0},base[]={10,0,0};
 map_pings::Sight mask;
 mask.Player(cameraPos,base,11,0,0);mask.Player(cameraPos,base,5,0,1);
 assert(!mask.blocked && !mask.n);
 mask.Player(cameraPos,base,5,0,0);
 assert(mask.blocked && mask.n==1 && mask.edge[0]>2 && mask.edge[0]<3);
 mask.Player(cameraPos,base,5,3,0);
 assert(mask.n==3);
 mask.Player(cameraPos,base,5,1.5f,0);
 assert(mask.n==1 && mask.edge[0]>8);
 TestAim();
 for(float length:{300.f,1200.f,6000.f}) {
    map_pings::MoteSpan span(.25f,.95f,length);
    assert(span.count<=96 && span.Position(0,.5f)>=.25f);
    assert(span.Position(span.count-1,.5f)>.90f);
 }

 using namespace map_pings;
 fakeClient[0x1cd8]=1;
 *reinterpret_cast<uint8_t**>(fakeUi+0xd0)=data;
 *reinterpret_cast<void**>(data)=fakeUi;
 data[16]=2;
 auto ping=[](int i,int owner,int stamp,int y){
 auto m=data+24+160*i;
 *reinterpret_cast<uint32_t*>(m)=owner;
 *reinterpret_cast<uint64_t*>(m+64)=stamp;
 auto pos=reinterpret_cast<int64_t*>(m+16);
 pos[0]=4300LL<<32;pos[1]=int64_t(y)<<32;pos[2]=1850LL<<32;};
 ping(0,4,9,854);ping(1,2,15,851);
 Refresh(fakeClient);assert(count==2 && list[0].Color()==4 && !list[0].hidden && list[1].hidden);

 assert(list[0].distance==4);
 float view[16]={1,0,0,0,0,1,0,0,0,0,1,0,-4295,-852,-1850,1};
 Ping p=list[1];p.y=850;
 Sight s;
 Trace(s,p,view,false,100);
 assert(s.n==0 && !s.blocked && s.ceiling==0);
 live_view::mode=1; Trace(s,p,view,false,220);
 assert(s.n==1 && !s.blocked && s.edge[0]==7 && s.ceiling==7);
 live_view::mode=2; Trace(s,p,view,false,340);
 assert(s.n==1 && s.blocked && std::fabs(s.edge[0]-3)<.05f && live_view::g_pickState==0);
 py=830;ping(1,4,9,854);ping(0,2,15,851);
 Refresh(fakeClient);assert(list[0].hidden && !list[1].hidden);
 list[1].hidden=true;Refresh(fakeClient);assert(list[1].hidden);
 ping(1,4,10,854);Refresh(fakeClient);assert(!list[1].hidden);
 py=851;Refresh(fakeClient);assert(list[1].hidden);
 // A flat ping without Y uses the overworld grid. A new stamp at
 // the same place with an explicit underground Y must keep that floor.
 live_view::mode=0;
 data[16]=1;ping(0,4,20,0);
 auto pos=reinterpret_cast<int64_t*>(data+24+16);
 pos[0]=3440LL<<32;
 Refresh(fakeClient);
 assert(list[0].y==map_pings::Terrain().At(3440,1850) && list[0].y>500);
 assert(list[0].distance>=860 && list[0].distance<1100);
 list[0].hidden=true;Refresh(fakeClient);assert(list[0].hidden);
 ping(0,4,21,740);Refresh(fakeClient);assert(list[0].y==740 && !list[0].hidden);
 live_view::mode=3;
 ping(0,4,22,0);Refresh(fakeClient);assert(list[0].y==848 && live_view::g_pickState==0);
 // Even when the target is far away, obstruction at the camera is detected.
 live_view::mode=2; p.distance=860; p.x=3435; p.y=850; p.z=1850;
 Trace(s,p,view,false,500);assert(s.blocked && s.n>=1 && s.edge[0]>0);
 float eye[]={100,800,100};
 ping_surface::Terrain grid;grid.cells.resize(2560*2560);
 grid.cells[25*2560+75]=902;
 assert(std::fabs(grid.Horizon(eye,500,800,100,400)-200)<.1f);
 assert(grid.At(-1,100)==0 && grid.At(10240,100)==0);
 puts("PASS: flat ping ground, underground targets, arrival, occlusion, distant ridges");
 data[16]=0;Refresh(fakeClient);assert(!count);
 data[16]=17;Refresh(fakeClient);assert(!count);
}
