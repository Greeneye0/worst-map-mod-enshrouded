#pragma once
// Settings > World Map > Base Photo [Update], without Windows or the game: what the button shows and what a press does
// (base_photo.inl fills Now every frame; tests/test_photo_button.cpp).
//
// A photo is only ever taken behind the open World Map, where the camera's move can't be seen. The button used to listen
// to the World Map's own Settings card alone: in the card opened while playing (its key, the minimap's cog) it was grey
// in every base, without a word why, and with Vanilla World Map on, where that card is the only one, it could never be
// used (IsaacOscar, Nexus 515, 2026-12-25). A press there is now kept until the map is opened in the base.
namespace base_photo_button {

enum State : int {
    kOff = 0,         // no photo can be taken here: Why says what is missing
    kReady = 1,       // a press takes one (or, while playing, keeps the wish)
    kTaking = 2,      // one is being taken
    kWaitsForMap = 3, // asked for while playing: taken when the World Map is opened here; a press takes the wish back
};
enum Why : int { kNothing = 0, kCardClosed, kHdMapOff, kNoCamera, kNoWorld, kNotInBase };

struct Now {
    bool taking = false;      // the camera is up there, or the worker is at the frame
    bool mapCard = false;     // Settings open on the World Map
    bool playCard = false;    // Settings open while playing
    bool hdMap = false;       // the pictures are there and HD Map is on
    bool camera = false;      // the camera hook is in
    bool world = false;       // the world is known, and its altars are its record's
    bool inBase = false;      // the player stands in a base
    bool asked = false;       // a press is waiting for its photo
};

inline Why Missing(const Now& n) {
    if (!n.mapCard && !n.playCard) return kCardClosed;
    if (!n.hdMap) return kHdMapOff;
    if (!n.camera) return kNoCamera;
    if (!n.world) return kNoWorld;
    if (!n.inBase) return kNotInBase;
    return kNothing;
}
inline State Show(const Now& n) {
    if (n.taking) return kTaking;
    if (Missing(n) != kNothing) return kOff;
    return n.playCard && !n.mapCard && n.asked ? kWaitsForMap : kReady;
}
// The wish after a press of the button as it was shown
inline bool AskedAfterPress(State shown, bool asked) {
    return shown == kReady ? true : shown == kWaitsForMap ? false : asked;
}
inline const char* WhyText(Why why) {
    switch (why) {
        case kHdMapOff: return "HD Map is off";
        case kNoCamera: return "the camera hook is not there (another game build, or another mod has it)";
        case kNoWorld: return "this world's altars are not known yet";
        case kNotInBase: return "you are in no base";
        default: return "";
    }
}

} // namespace base_photo_button
