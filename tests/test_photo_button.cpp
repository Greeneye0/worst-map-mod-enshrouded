// Base Photo [Update] (src\base_photo_button.h): where it can be used, and what a press does.
#include "../src/base_photo_button.h"
#include <cstdio>
#include <initializer_list>

using namespace base_photo_button;
static int g_failed = 0;
static void Check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += !ok;
}

int main() {
    Now base; // standing in a base, HD Map on, everything known
    base.hdMap = base.camera = base.world = base.inBase = true;
    Now map = base, play = base;
    map.mapCard = true, play.playCard = true;

    Check(Show(map) == kReady, "Settings on the World Map, in a base: ready");
    Check(Show(play) == kReady, "Settings opened while playing, in a base: ready too (IsaacOscar)");
    Check(Show(base) == kOff && Missing(base) == kCardClosed, "no Settings open: nothing to show");

    Check(AskedAfterPress(kReady, false), "a press asks for a photo");
    play.asked = true;
    Check(Show(play) == kWaitsForMap, "asked while playing: waits for the World Map");
    Check(!AskedAfterPress(kWaitsForMap, true), "a second press takes the wish back");
    map.asked = true;
    Check(Show(map) == kReady, "on the World Map nothing is left to wait for");
    map.asked = play.asked = false;

    Now busy = play;
    busy.taking = true;
    Check(Show(busy) == kTaking, "being taken");
    busy.inBase = false;
    Check(Show(busy) == kTaking && AskedAfterPress(kTaking, false) == false, "a press meanwhile does nothing");

    for (Now* card : {&map, &play}) {
        const char* where = card == &map ? "World Map" : "playing";
        std::printf("-- %s\n", where);
        Now n = *card;
        n.inBase = false;
        Check(Show(n) == kOff && Missing(n) == kNotInBase, "outside a base: off, and it says so");
        Check(!AskedAfterPress(Show(n), false), "a press outside a base asks for nothing");
        n = *card, n.hdMap = false;
        Check(Show(n) == kOff && Missing(n) == kHdMapOff, "HD Map off");
        n = *card, n.camera = false;
        Check(Show(n) == kOff && Missing(n) == kNoCamera, "no camera hook");
        n = *card, n.world = false;
        Check(Show(n) == kOff && Missing(n) == kNoWorld, "world not known yet");
    }
    std::printf(g_failed ? "%d FAILED\n" : "all passed\n", g_failed);
    return g_failed ? 1 : 0;
}
