#include "../src/player_markers.h"
#include <cassert>
#include <set>
#include <cstdio>
#include <iterator>

int main() {
    using namespace minimap_players;
    MapVertex quad[]={{0,0,0x80415eff,0,0,1},{40,0,0x80415eff,1,0,1},
                      {40,40,0x80415eff,1,1,1},{0,40,0x80415eff,0,1,1}};
    TintArrows(quad,3,kJoinPalette[3]);
    assert(quad[0].color==0x80415eff);
    TintArrows(quad,4,kJoinPalette[3]);
    for (const auto& v:quad) assert(v.color==0x8050c83cu);
    localId=4;
    assert(playerColor==3);
    // Red is a preference like any other, the default too: a player alone in wanting it has it on every screen
    localId=1; playerColor=4; preferred[2]=3;
    ResolveColors(1|2);
    assert(ColorFor(1)==kJoinPalette[3] && ColorFor(2)==kJoinPalette[2]);
    PublishPreferences(); // Town Portal reads them in this process
    assert(!std::memcmp(g_mapColorView,"GMC1\0\x04\x03\0",8));
    ReleasePreferences();
    assert(!g_mapColorView && !g_mapColorMap);
    playerColor=3;        // both want red: the first in has it
    ResolveColors(1|2);
    assert(ColorFor(1)==kJoinPalette[2] && ColorFor(2)==kJoinPalette[1]);
    localId=0;
    ResolveColors(0);
    localId=4;
    preferred[1]=3;
    ResolveColors(1);
    assert(ColorFor(1)==kJoinPalette[2] && ColorFor(4)!=ColorFor(1));
    ResolveColors(4);
    assert(ColorFor(3)==kJoinPalette[2] && ColorFor(4)!=ColorFor(3));
    ResolveColors(0);
    assert(ColorFor(4)==kJoinPalette[2] && playerColor==3);
    localId=0;
    ResolveColors(0);
    localId=4;
    playerColor=7;
    assert(ColorFor(4)==kJoinPalette[6] && ColorFor(2)==kJoinPalette[1]);
    playerColor=0;
    assert(ColorFor(4)==kJoinPalette[3]);
    minimap_players::Roster roster;
    uint32_t ids[64], colors[64];
    // A player's colour depends only on their id, so every screen agrees on it.
    for (unsigned i = 0; i < 64; ++i) {
        ids[i] = 1 + i * 7919;
        colors[i] = roster.Update(ids[i], 1000, 1000).color;
        assert(colors[i] == minimap_players::ColorFor(ids[i]));
    }
    minimap_players::Roster other;
    for (int i = 63; i >= 0; --i) assert(other.Update(ids[i], 1000, 1000).color == colors[i]);
    assert(minimap_players::ColorFor(1) == 0xFF28D2FFu); // the first player in the server is yellow
    std::set<uint32_t> joined(std::begin(minimap_players::kJoinPalette), std::end(minimap_players::kJoinPalette));
    assert(joined.size() == 16);
    std::set<uint32_t> palette;
    for (unsigned slot = 0; slot < 64; ++slot) palette.insert(minimap_players::Color(slot));
    assert(palette.size() == 64);
    auto& moving = roster.Update(ids[0], 1001, 1000);
    assert(moving.dirX == 1 && moving.dirZ == 0);
    assert(roster.Update(ids[0], 1001, 1000).dirX == 1);
    assert(roster.Update(ids[0], 5000, 5000).dirX == 1); // teleport preserves heading
    roster.Retain(ids, 2);
    assert(roster.Update(ids[0], 5000, 5000).color == colors[0]);
    std::puts("PASS: colours shared by id (order independent), join-order palette, 64 distinct hues, movement/idle/teleport headings");
}
