# Run from the mod root with the installed HD add-on. Compile the production
# painting and hit-filter functions in isolation with a constant cloud texture.
param([string]$HdSource='src/hd_world.inl',[string]$Out='island-test')
$ErrorActionPreference = 'Stop'
$reg=Get-Content src/regions.inl -Raw
$hd=Get-Content $HdSource -Raw
$map=Get-Content src/map_key_panel.cpp -Raw
@'
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <vector>
#include "chest_spawns.h"
#include "shroud_islands.h"
#include "shroud_cleared.h"
#include "shroud_progress.h"
using namespace unlock_map_markers;
constexpr int kWorld=10240,kTilePx=256,kNoShroud=254,kFullShroud=20,kNoRim=0x80,kNight=0x40;
constexpr float kNightR=0.27f,kNightG=0.26f,kNightB=0.48f;
constexpr uint32_t kChestMarkerUidPrefix=0x70000000;
void (*g_log)(const char*,...)=nullptr;
struct Lod{int n;} g_lod[1];
std::vector<uint8_t> g_runs;
std::vector<uint32_t> g_rowAt(kWorld);
std::vector<float> g_cloudRgb(256*256*3,120),g_cloudLum(256*256);
float g_cloudMean[3]={120,120,120};
'@ + $hd.Substring($hd.IndexOf('constexpr int kGridM'),$hd.IndexOf('// A picture from memory')-$hd.IndexOf('constexpr int kGridM')) + $map.Substring($map.IndexOf('struct EquipmentItem {'),$map.IndexOf('struct EquipmentPin {')-$map.IndexOf('struct EquipmentItem {')) + $map.Substring($map.IndexOf('bool SameEquipmentSpot('),$map.IndexOf('bool EquipmentChest(')-$map.IndexOf('bool SameEquipmentSpot(')) + @'
bool IsSanctumType(uint32_t hash){return hash==0x7b4c9e16u;}
namespace halls {bool active=true; bool MapActive(){return active;} int g_mapDungeon=1;}
bool g_liveWorldMap=false;
uint32_t GetMarkerOrigTypeHash(const uint8_t* m){return ((uint32_t*)m)[13];}
struct P{const EquipmentItem* gear;};
std::vector<P> g_equipmentPins;
int EquipmentFloor(const EquipmentItem&,int){return 0;}
'@ + $reg.Substring($reg.IndexOf('bool DungeonEntranceType('),$reg.IndexOf('bool MarkerInOtherHall(')-$reg.IndexOf('bool DungeonEntranceType(')) + $map.Substring($map.IndexOf('bool SkipInteriorPin('),$map.IndexOf('uint64_t DrawPinHook(')-$map.IndexOf('bool SkipInteriorPin(')) + @'
int main(int argc,char** argv){
 FILE* f=fopen(argv[1],"rb"); assert(f); uint32_t header[3];fread(header,4,3,f);
 g_runs.resize(header[2]); fread(g_runs.data(),1,g_runs.size(),f);fclose(f);
 size_t pos=0;
 for(int z=0;z<kWorld;++z){g_rowAt[z]=pos; int x=0;while(x<kWorld){x+=g_runs[pos]+256*g_runs[pos+1];pos+=3;}assert(x==kWorld);}
 assert(pos==g_runs.size());
 uint8_t row[kWorld],high[kWorld]; int total=0;
 for(int z=0;z<kWorld;z++){memset(high,0,kWorld); ZoneRow(z,0,kWorld,row,high);
 total+=std::count(high,high+kWorld,1);
 if(z==1369)assert(row[4390] && !high[4390]);}
 int expected=0;
 for(auto run:kIslands)expected+=run.east-run.west;
 for(auto run:kBridges)expected+=run.east-run.west;
 printf("raised metres %d\n",total);assert(total==expected && total>=672619);
 const uint32_t ground=0xff29bb40;
 auto at=[&](int x,int z,int ppm,int strength){
 g_lod[0].n=kWorld*ppm;std::vector<uint32_t> tile(65536,ground);
 PaintShroud(tile,0,x*ppm/256,z*ppm/256,1,strength);
 return tile[(255-z*ppm%256)*256+x*ppm%256];};
 for(int scale:{1,2,4}){
 assert(at(3625,1728,scale,20)==ground); // wooden span above the valley
 assert(at(3613,1728,scale,20)!=ground);
 assert(at(3637,1728,scale,20)!=ground);
 assert(at(4055,1400,scale,20)!=ground); // partial edge
 {const uint32_t core=at(4052,1404,scale,20);int off=0; // 3x3 core, a metre from a hole: clear to the eye
 for(int c=0;c<24;c+=8)off=std::max(off,std::abs(int(core>>c&255)-int(ground>>c&255)));
 printf("core off by %d of 255 at %d px a metre\n",off,scale);fflush(stdout);assert(off<=6);}
 assert(at(4390,1369,scale,20)!=ground);
 assert(at(4390,1369,scale,0)==ground);}
 // Deshrouded cleared a root's area: no Shroud there, the same Shroud as before outside it.
 {shroud_cleared::Mask cleared; cleared.any=true;
 for(int z=1200/16;z<1500/16;z++)for(int x=4300/16;x<4500/16;x++){const int i=z*shroud_cleared::kSide+x;cleared.bits[i>>3]|=uint8_t(1<<(i&7));}
 for(int ppm:{1,4}){auto with=[&](int x,int z){g_lod[0].n=kWorld*ppm;std::vector<uint32_t> tile(65536,ground);PaintShroud(tile,0,x*ppm/256,z*ppm/256,1,20,cleared);return tile[(255-z*ppm%256)*256+x*ppm%256];};
 assert(with(4390,1369)==ground);assert(with(4055,1400)==at(4055,1400,ppm,20));assert(with(3613,1728)==at(3613,1728,ppm,20));}}
 // Shroud Root Progress: the same Shroud green where its root is destroyed, red where it stands, grey where it is no root's
 {shroud_progress::State p;p.on=true;p.roots=2;p.cleared[0]=1;p.owner.assign(1280*1280,255);
 shroud_cleared::Mask cleared;cleared.any=true;std::fill(cleared.bits.begin(),cleared.bits.end(),uint8_t(255)); // (cleared Shroud is painted too)
 auto with=[&](int root,uint32_t under=0){p.grown.assign(1280*1280,uint8_t(root));g_lod[0].n=kWorld;std::vector<uint32_t> tile(65536,under?under:ground);PaintShroud(tile,0,4390/256,1369/256,1,20|0x20,cleared,&p);return tile[(255-1369%256)*256+4390%256];};
 const uint32_t g=with(0),r=with(1),n=with(255);printf("green %06x red %06x plain %06x\n",g,r,n);fflush(stdout);
 assert((g>>8&255)>(g&255)+45);assert((r&255)>(r>>8&255)+45);
 const uint32_t glow=with(0,0xff3c30a0u);assert((glow>>8&255)>(glow&255)+30); // (over ground that glows red: still green)
 assert(std::abs(int(n&255)-int(n>>8&255))<40 && n!=ground);}
 // The islands' edges fade from pixel to pixel at 4 px a metre, not in blocks of a metre (Nexus 515 bug 1197134): with
 // and without the rim, about as many steps inside a metre's 4 pixels as three quarters of all the steps there are.
 for(int look:{20,20|kNoRim}){
 g_lod[0].n=kWorld*4;std::vector<uint32_t> tile(65536,ground);
 PaintShroud(tile,0,4462*4/256,4373*4/256,5,look);
 int inside=0,all=0;
 const int cx=4462*4%256,cy=255-4373*4%256;
 for(int y=cy-20;y<=cy+20;y++)for(int x=cx-20;x<cx+20;x++)
 if(tile[y*256+x]!=tile[y*256+x+1]){all++;inside+=x%4!=3;}
 printf("island edge steps %d, inside a metre %d\n",all,inside);assert(all>100 && inside*10>all*6);}
 uint32_t marker[40]={}; auto m=(uint8_t*)marker;
 marker[12]=marker[13]=0x41a86870u;
 assert(SkipInteriorPin(m)); halls::active=false;assert(!SkipInteriorPin(m));halls::active=true;
 marker[12]=0xafce0c5fu;assert(!SkipInteriorPin(m));
 unsigned star=0,stars=0; // the Ancestral Star's chest: its number moves when the chest list changes
 for(auto& gear:kEquipmentItems) if(!strcmp(gear.name,"Ancestral Star")) for(unsigned i=0;i<kTotalChestCount;i++){
  uint32_t id=kChestMarkerUidPrefix|(i+1); if(EquipmentContainer(gear,&id)){star=i+1;stars++;}}
 printf("Ancestral Star chest %u (%u match)\n",star,stars);fflush(stdout);assert(stars==1);
 marker[0]=kChestMarkerUidPrefix|star;assert(!SkipInteriorPin(m));
 for(auto& gear:kEquipmentItems) if(!strcmp(gear.name,"Ancestral Star"))g_equipmentPins.push_back({&gear});
 assert(SkipInteriorPin(m));halls::active=false;assert(!SkipInteriorPin(m));halls::active=true;
 marker[0]++;assert(!SkipInteriorPin(m));
 static_assert(sizeof(kBuildingBlocks)/sizeof(*kBuildingBlocks)==23);
 halls::active=false;
 int blockPairs=0;
 for(auto& block:kBuildingBlocks){
  assert(block.blockSource);
  if(block.marker==0x03eddebcu) assert(!strcmp(block.blockSource,"Skeleton") && int(block.x)==6435 && int(block.z)==1483);
  g_equipmentPins.push_back({&block});
  for(unsigned i=0;i<kTotalChestCount;i++){
   marker[0]=kChestMarkerUidPrefix|(i+1);
   if(EquipmentContainer(block,m)){assert(SkipInteriorPin(m));blockPairs++;}
  }
 }
 assert(blockPairs>0);
 int matches=0;
 for(auto& gear:kEquipmentItems) for(unsigned i=0;i<kTotalChestCount;i++){
 uint32_t id=kChestMarkerUidPrefix|(i+1);
 if(EquipmentContainer(gear,&id)) matches++;
 if(!strcmp(gear.name,"Ancestral Star")) assert(EquipmentContainer(gear,&id)==(i+1==star));}
 printf("equipment/chest pairs %d\n",matches);assert(matches>0);
}
'@ | Set-Content build-dev/$Out.cpp -Encoding utf8
cmd.exe /c "call `"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat`" >nul && cl /nologo /O2 /EHsc /std:c++20 /utf-8 /I src build-dev/$Out.cpp /Fo:build-dev/ /Fe:build-dev/$Out.exe && build-dev\$Out.exe `"C:\Program Files (x86)\Steam\steamapps\common\Enshrouded\greeneye\unlock-map-markers\hdzones.bin`""
if ($LASTEXITCODE -ne 0) { throw 'Map regression test failed' }
