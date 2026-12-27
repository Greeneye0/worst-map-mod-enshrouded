// The World Map as its own screen and as a tab of the game's menu (src\map_screen.h).
#include "../src/map_screen.h"
#include <cstdio>
#include <initializer_list>

using namespace map_screen;
static int g_failed = 0;
static void Check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += !ok;
}

int main() {
    const int never = 1000;
    Check(Shown(kMap, 0) && Shown(kMap, never), "opened with M");
    for (uint8_t screen : {kMenu, kJournal, kCharacter, kCrafting, kBackpack, kSkills, kSocial}) {
        std::printf("-- menu opened on screen %d\n", screen);
        Check(Shown(screen, 1) && Shown(screen, 2), "its World tab: the map is up (IsaacOscar)");
        Check(CoversWorld(screen, 1, false), "... and covers the world: a base photo can be taken");
        Check(!Shown(screen, kFrames) && !Shown(screen, never), "another tab: it is not");
        Check(CoversWorld(screen, never, false) == (screen == kSkills), "... and only the Skills page covers the world");
    }
    // Right after the map closed its last frame is still fresh
    for (int other : {0, 1, 2, 3, 12, 21, 22, 26}) {
        const uint8_t screen = static_cast<uint8_t>(other);
        Check(!Shown(screen, 1) && !CoversWorld(screen, 1, false), "playing, chests, dialogs, the system menu: never");
    }
    Check(CoversWorld(kMap, 1, false), "opened with M: a base photo can be taken");
    Check(!CoversWorld(kMap, kFrames, false), "... but not on another tab, where the world shows behind (the number stays Map)");
    Check(!CoversWorld(kMap, 1, true) && !CoversWorld(kBackpack, 1, true), "a dungeon's own floor map: no base photo");
    std::printf(g_failed ? "%d FAILED\n" : "all passed\n", g_failed);
    return g_failed ? 1 : 0;
}
