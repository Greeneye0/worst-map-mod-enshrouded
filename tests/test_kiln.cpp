#define NOMINMAX
#include <windows.h>
#include <atomic>
#include <algorithm>
#include <cassert>
#include <iterator>
#include "../src/input_binds.h"
namespace inp=greeneye::input;
#include "map_keys_test.inl"
MapKeys g_fileKeys;
void ApplyMapKeys(const MapKeys& k){g_keys=k;}
void ApplyKilnBindings(MapKeys&);
bool g_minimapVisible=true, g_minimapInfoBar=true, g_minimapShowTerrain=true,g_minimapThinBorder,
     g_minimapShowPosition,g_minimapArrowCamera,g_minimapClockWeatherMode,g_levelAreas,
     g_dottedBorders,g_levelNumbers,g_regionNames,g_hoverPanels,g_spreadPins,
     g_chestsOffWorldMap,g_chestsOffDungeonMap,g_modOff,g_vanillaWorldMap,g_dungeonMaps,
     g_minimapHeadingUp,g_minimapConfigLoaded=true;
namespace minimap_players {int playerColor=0;}
bool g_minimapDistances=false, g_worldScaleBar=false, g_miniScaleBar=false, g_mapTips=true, g_glowSwitches=true;
int g_playerNamePct=100,g_hoverNamePct=100,g_distanceSizePct=80,g_distanceTextPct=100,g_distanceBackgroundPct=40;
int g_levelTintPct=50,g_minimapOpacityPct=100,g_minimapRotMode=0,saves=0;
void SetModOff(bool v){g_modOff=v;}
void SetDungeonMaps(bool v){g_dungeonMaps=v;}
void SaveMinimapConfig(){++saves;}
void (*g_log)(const char*,...)=nullptr;
namespace shroud_progress { bool g_show=false; }
namespace hdworld {
    bool available=false, g_hasKilnHD=false;
    std::atomic<int> g_on{0}, g_islandBorders{1}, g_dayNight{0};
    int shroud=90;
    bool Load(){return available;}
    int MapShroudShown(){return shroud;}
    bool SetMapShroud(int v){shroud=v;return true;}
}
#define GetModuleHandleW(x) true
#include "../src/tracking.h"
bool g_chestLootDirty=false;
enum class FogRevealMode:int{ExploredOnly,Hybrid,RevealAll} g_fogRevealMode{};
enum class PinRevealMode:int{ExploredOnly,Hybrid,RevealAll,FoundOnly} g_pinRevealMode=PinRevealMode::RevealAll;
constexpr int kPinRevealModes=4;
constexpr int kMarkerScaleCount=7;
int g_fogRevealPct=100,g_customMarkerScaleIdx=2,g_clockFormat=-1,scaled=0,langClock=-1;
bool g_mapDesk=true,g_vanillaMinimap,g_nearCreatures,g_nearCreaturesHideMap,g_regionFilterEnabled,g_findExactMatch,vanillaBusy;
namespace shared_pins{bool g_enabled=true;}
namespace umm_lang{void SetClockFormat(int v){langClock=v;}}
void ApplyFogRevealMode(FogRevealMode v){g_fogRevealMode=v;}
void ApplyCustomMarkerScale(){++scaled;}
bool SetVanillaWorldMap(bool v){if(vanillaBusy)return false;g_vanillaWorldMap=v;return true;}
#include "../src/kiln_controls.inl"
int main(){
    using namespace kiln_controls;
    static_assert(N==43);
    assert(ActiveArea(false,true,false,false,true,true)==Play);
    assert(ActiveArea(true,false,false,false,false,false)==Map);
    assert(ActiveArea(true,false,false,false,true,false)==Filters);
    assert(ActiveArea(true,false,false,false,true,true)==Presets);
    assert(ActiveArea(true,false,true,true,true,true)==Find);
    assert(ActiveArea(true,false,true,false,true,true)==NoneActive);
    for (auto& item:kMapKeySettings) g_fileKeys.*item.field=inp::MakeBinding(item.defaultText);
    ApplyMapKeys(g_fileKeys);
    const auto aiming=[](int k){return k==VK_SHIFT || k==VK_MBUTTON;};
    assert(inp::KeysHeld(g_keys.aimPing,aiming));
    for (int vk : {'W','A','S','D',' '})
        assert(!inp::MatchesKeyDown(g_keys.aimPing,vk,aiming));
    auto rebound=inp::MakeBinding("Shift+K, Shift+Mouse3");
    assert(inp::MatchesKeyDown(rebound,'K',aiming));
    assert(!inp::MatchesKeyDown(rebound,'K',[](int){return false;}));
    assert(!inp::MatchesKeyDown(rebound,'W',[](int k){return k==VK_SHIFT || k=='K';}));
    wchar_t name[80];
    swprintf_s(name,L"Local\\WorstMap.Controls.1.%lu",GetCurrentProcessId());
    HANDLE file=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,1024+128*N,name);
    auto d=(LONG*)MapViewOfFile(file,FILE_MAP_WRITE,0,0,1024+128*N);
    assert(d);
    Poll();
    assert(d[21]==1 && d[127]==NoneActive);
    d[54]=2; d[55]=10;
    Settings(d);
    assert(!d[54] && !d[55] && !hdworld::g_on && hdworld::shroud==90);
    hdworld::available=true;
    Settings(d);
    assert(d[21]==2 && d[22]==0 && d[23]==18);
    hdworld::g_hasKilnHD=true;
    d[54]=2; d[55]=11;
    Settings(d);
    assert(d[21]==3 && d[22]==1 && d[23]==10 && hdworld::shroud==50 && saves==1);
    hdworld::available=false;
    Settings(d);
    assert(d[21]==4);
    assert(!d[24] && d[25]==8 && d[26]==10 && d[27]==4 && d[28]==1);
    saves=0;
    assert(!d[29] && !d[31] && d[32]==1);
    assert(d[60]==1);
    d[62]=17;
    Settings(d);
    assert(d[60]==17 && !d[62] && minimap_players::playerColor==16);
    d[62]=18;
    Settings(d);
    assert(d[60]==17 && !d[62]);
    d[62]=1;
    Settings(d);
    assert(d[60]==1 && !minimap_players::playerColor);
    d[61]=2;
    Settings(d);
    assert(g_worldScaleBar && !g_miniScaleBar && !d[61]);
    d[61]=1; d[63]=2;
    Settings(d);
    assert(!g_worldScaleBar && g_miniScaleBar && !d[63]);
    saves=0;
    d[56]=2; d[57]=16; d[58]=1; d[59]=1;
    Settings(d);
    assert(g_minimapDistances && g_distanceSizePct==150 && !g_distanceTextPct && !g_distanceBackgroundPct);
    assert(!d[56] && !d[57] && !d[58] && !d[59] && saves==1);
    d[56]=1; d[57]=1; d[58]=11; d[59]=11;
    Settings(d);
    assert(!g_minimapDistances && d[25]==5 && d[26]==10 && d[27]==10);
    saves=0;
    assert(d[30]==1);
    for(size_t i=0;i<N;++i)
        assert(inp::BindingToText(g_fileKeys.*actions[i]) == reinterpret_cast<char*>(d)+1024+i*128);
    assert(d[0]==43 && d[1]==1 && d[10]==0 && d[18]==5 && !saves);
    for(size_t i=0;i<N;++i) printf("%ld\n",d[64+i]);
    d[33]=1; d[41]=2; d[42]=2; d[50]=9; d[51]=1; d[52]=3;
    assert(actions[42]==&MapKeys::aimPing && Encode(g_fileKeys.aimPing)==(512|VK_MBUTTON));
    assert(actions[37]==&MapKeys::chestClick && actions[41]==&MapKeys::savePresetClick);
    d[128+37]='J'+1;
    d[128+3]='K'+1+256;
    d[192+3]=0x10001;
    Sleep(1050); Poll();
    assert(g_modOff && g_levelAreas && g_dottedBorders && saves==1);
    assert(g_levelTintPct==80 && g_minimapOpacityPct==20 && g_minimapRotMode==2);
    assert(!d[33] && !d[42] && !d[1] && d[10]==1);
    assert(g_keys.glow.keys[0].vk=='K' && g_keys.glow.keys[0].ctrl);
    assert(g_keys.glow.pads[0].lt && g_keys.glow.pads[0].buttons==1);
    d[33]=2; d[34]=1; g_vanillaWorldMap=true;
    assert(g_keys.chestClick.keys[0].vk=='J' && g_keys.savePresetClick.keys[0].ctrl);
    d[128+41]='K'+1;
    d[128+3]=1;
    Sleep(1050); Poll();
    assert(g_keys.chestClick.keys[0].vk=='J' && g_keys.savePresetClick.keys[0].vk=='K' && g_keys.regionClick.keys[0].ctrl);
    assert(!g_modOff && g_minimapVisible && !g_keys.glow.keyCount);
    CloseHandle(file); UnmapViewOfFile(d);
    Sleep(1050); Poll();
    assert(g_keys.glow.keys[0].vk=='G' && g_keys.glow.padCount==1);
    constexpr DWORD bytes=(words+2*N*slots)*4;
    file=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,bytes,name);
    d=(LONG*)MapViewOfFile(file,FILE_MAP_WRITE,0,0,bytes);
    assert(d);
    d[126]=1;
    Sleep(1050); Poll();
    assert(d[125]==1 && d[words+6*6+4]==0x81);
    FILE* defaults=nullptr;
    fopen_s(&defaults,"slots.txt","w");
    assert(defaults);
    for(size_t j=0;j<N*slots;++j) fprintf(defaults,"%ld\n",d[words+j]);
    fclose(defaults);
    auto zoom=d+words+(N+6)*slots;
    d[124]=1;
    zoom[0]=1; zoom[4]=1;
    Sleep(1050); Poll();
    assert(g_keys.miniZoomIn.keyCount==2);
    d[124]=2;
    Sleep(200); Poll();
    assert(g_keys.miniZoomIn.keyCount==1 && g_keys.miniZoomIn.keys[0].vk==VK_ADD && !g_keys.miniZoomIn.padCount);
    assert(d[171]==140);
    for(int i=0;i<tracking::Count;++i) {
        d[236+i]=tracking::options[i].high+1;
        Settings(d);
        assert(d[236+i]==0 && d[172+i]==tracking::options[i].high);
        d[236+i]=99999;
        Settings(d);
        assert(d[236+i]==0 && d[172+i]==tracking::options[i].high);
    }
    // A view from a companion without the extra block still connects (above).
    assert(words+2*N*slots==extraStart);
    LONG extra[extraWords]{};
    g_vanillaWorldMap=false;
    ExtraSettings(extra);
    const LONG defaults2[]={0,2,2,2,0,1,1,0,0,0,0,0,0};
    static_assert(std::size(defaults2)==13);
    assert(extra[0]==141 && !memcmp(extra+1,defaults2,sizeof defaults2));
    // Shroud Island Borders: the 14th, counted in word 32 for the companion
    assert(extra[32]==20 && extra[20]==10 && extra[19]==0 && extra[18]==1 && extra[16]==10 && extra[14]==1 && extra[15]==0 && extra[17]==1);
    extra[33+13]=1; saves=0;
    ExtraSettings(extra);
    assert(!extra[33+13] && extra[14]==0 && !hdworld::g_islandBorders && saves==1);
    extra[33+13]=2;
    ExtraSettings(extra);
    assert(extra[14]==1 && hdworld::g_islandBorders);
    // Day and Night Map: the 15th, off by default
    extra[33+14]=2; saves=0;
    ExtraSettings(extra);
    assert(!extra[33+14] && extra[15]==1 && hdworld::g_dayNight && saves==1);
    extra[33+14]=1;
    ExtraSettings(extra);
    assert(extra[15]==0 && !hdworld::g_dayNight);
    for (int step : {0, 6, 15, 10}) {
        extra[48]=step+1; saves=0;
        ExtraSettings(extra);
        assert(!extra[48] && extra[16]==step && g_playerNamePct==10*step && saves==1);
    }
    // Map Tips: the 17th, on by default
    extra[49]=1; saves=0;
    ExtraSettings(extra);
    assert(!extra[49] && extra[17]==0 && !g_mapTips && saves==1);
    extra[49]=2;
    ExtraSettings(extra);
    assert(extra[17]==1 && g_mapTips);
    // Glow buttons and levers: the 18th, on by default
    extra[50]=1; saves=0;
    ExtraSettings(extra);
    assert(!extra[50] && extra[18]==0 && !g_glowSwitches && saves==1);
    extra[50]=2;
    ExtraSettings(extra);
    assert(extra[18]==1 && g_glowSwitches);
    // Shroud Root Progress: the 19th, off by default
    assert(extra[19]==0);
    extra[51]=2; saves=0;
    ExtraSettings(extra);
    assert(!extra[51] && extra[19]==1 && shroud_progress::g_show && saves==1);
    extra[51]=1;
    ExtraSettings(extra);
    assert(extra[19]==0 && !shroud_progress::g_show);
    // Hover Name Size: the 20th, 50 to 150 %
    assert(extra[20]==10 && extra[32]==20);
    for (int step : {5, 8, 15, 10}) {
        extra[52]=step+1; saves=0;
        ExtraSettings(extra);
        assert(!extra[52] && extra[20]==step && g_hoverNamePct==10*step && saves==1);
    }
    extra[52]=1;
    ExtraSettings(extra);
    assert(!extra[52] && extra[20]==5 && g_hoverNamePct==50); // the lowest
    const LONG highs[]={2,10,3,6,2,1,1,1,1,1,1,1,1};
    saves=0;
    for(int i=0;i<13;++i) extra[33+i]=highs[i]+1;
    ExtraSettings(extra);
    for(int i=0;i<13;++i) assert(!extra[33+i] && extra[1+i]==highs[i]);
    assert(saves==1 && g_fogRevealPct==500 && scaled==1 && langClock==1 && g_clockFormat==1);
    for(int i=0;i<13;++i) extra[33+i]=99999;
    ExtraSettings(extra);
    for(int i=0;i<13;++i) assert(!extra[33+i] && extra[1+i]==highs[i]);
    vanillaBusy=true;
    extra[33+7]=1; extra[33+1]=1;
    ExtraSettings(extra);
    assert(extra[1+7]==1 && g_vanillaWorldMap && g_fogRevealPct==50); // refused, and the lowest radius is 50%
    extra[33+4]=1; extra[33]=1;
    ExtraSettings(extra);
    assert(g_clockFormat==-1 && langClock==-1 && g_fogRevealMode==FogRevealMode::ExploredOnly);
    zoom[0]=0; zoom[1]='J'+1; zoom[4]=0x4041;
    Sleep(200); Poll();
    assert(g_keys.miniZoomIn.keyCount==2 && g_keys.miniZoomIn.keys[1].vk=='J' && g_keys.miniZoomIn.pads[0].buttons==0x4040);
    CloseHandle(file); UnmapViewOfFile(d);
    Sleep(200); Poll();
    assert(g_keys.miniZoomIn.keys[1].vk==VK_ADD && g_keys.miniZoomIn.pads[0].buttons==0x81);
}

