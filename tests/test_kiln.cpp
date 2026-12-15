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
bool g_minimapDistances=false, g_worldScaleBar=false, g_miniScaleBar=false;
int g_distanceSizePct=80,g_distanceTextPct=100,g_distanceBackgroundPct=40;
int g_levelTintPct=50,g_minimapOpacityPct=100,g_minimapRotMode=0,saves=0;
void SetModOff(bool v){g_modOff=v;}
void SetDungeonMaps(bool v){g_dungeonMaps=v;}
void SaveMinimapConfig(){++saves;}
void (*g_log)(const char*,...)=nullptr;
namespace hdworld {
    bool available=false, g_hasKilnHD=false;
    std::atomic<int> g_on{0};
    int shroud=90;
    bool Load(){return available;}
    int MapShroudShown(){return shroud;}
    bool SetMapShroud(int v){shroud=v;return true;}
}
#define GetModuleHandleW(x) true
#include "../src/kiln_controls.inl"
int main(){
    using namespace kiln_controls;
    static_assert(N==43);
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
    assert(d[21]==1);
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
}

