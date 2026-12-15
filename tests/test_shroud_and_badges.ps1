# Run from the mod root with the installed HD add-on. Compile the production
# painting and hit-filter functions in isolation with a constant cloud texture.
$ErrorActionPreference = 'Stop'
$reg=Get-Content src/regions.inl -Raw
$hd=Get-Content src/hd_world.inl -Raw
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
using namespace unlock_map_markers;
constexpr int kWorld=10240,kTilePx=256,kNoShroud=254,kFullShroud=20;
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
 assert(at(4052,1404,scale,20)==ground); // 3x3 core
 assert(at(4390,1369,scale,20)!=ground);
 assert(at(4390,1369,scale,0)==ground);}
 uint32_t marker[40]={}; auto m=(uint8_t*)marker;
 marker[12]=marker[13]=0x41a86870u;
 assert(SkipInteriorPin(m)); halls::active=false;assert(!SkipInteriorPin(m));halls::active=true;
 marker[12]=0xafce0c5fu;assert(!SkipInteriorPin(m));
 marker[0]=kChestMarkerUidPrefix|313;assert(!SkipInteriorPin(m));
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
 if(!strcmp(gear.name,"Ancestral Star")) assert(EquipmentContainer(gear,&id)==(i==312));}
 printf("equipment/chest pairs %d\n",matches);assert(matches>0);
}
'@ | Set-Content build-dev/island-test.cpp -Encoding utf8
cmd.exe /c 'call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul && cl /nologo /O2 /EHsc /std:c++20 /utf-8 /I src build-dev/island-test.cpp /Fo:build-dev/ /Fe:build-dev/island-test.exe && build-dev\island-test.exe "C:\Program Files (x86)\Steam\steamapps\common\Enshrouded\greeneye\unlock-map-markers\hdzones.bin"'
if ($LASTEXITCODE -ne 0) { throw 'Map regression test failed' }
