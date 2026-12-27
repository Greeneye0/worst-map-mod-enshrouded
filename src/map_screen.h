#pragma once
// Is the World Map on screen? Without Windows or the game (tests/test_map_screen.cpp).
//
// The game's menu has tabs, and the screen number stays the one the menu was opened on: M gives Map (5), a controller's
// View button, I or B another one, with the map shown on its World tab. Checks for 5 alone missed the map there: Base
// Photo [Update] stayed grey and no base photo was ever taken (IsaacOscar, Nexus 515 bug 1200724, 2026-12-26).
#include <cstdint>

namespace map_screen {

// keen::HudScreenType
constexpr uint8_t kMenu = 4, kMap = 5, kJournal = 6, kCharacter = 7, kCrafting = 8, kBackpack = 9, kSkills = 10, kSocial = 44;
constexpr int kFrames = 3; // the map draws its filter menu every frame; counted in frames, as a slow one is no closed map

// The screens that are a tab of that menu, the map aside
inline bool Tab(uint8_t screen) {
    return screen == kMenu || screen == kJournal || screen == kCharacter || screen == kCrafting || screen == kBackpack || screen == kSkills || screen == kSocial;
}
// framesSince: frames since the map last drew its filter menu
inline bool Shown(uint8_t screen, int framesSince) { return screen == kMap || (Tab(screen) && framesSince < kFrames); }
// The world is covered completely, so the camera may move for a base photo: the map (dungeonMap: a dungeon's own floor
// map is up instead) or the Skills page. Behind the menu's other tabs the world shows, blurred, and opened with M the
// screen number stays Map on them: only the map being drawn counts.
inline bool CoversWorld(uint8_t screen, int framesSince, bool dungeonMap) {
    return screen == kSkills || (Shown(screen, framesSince) && framesSince < kFrames && !dungeonMap);
}

} // namespace map_screen
