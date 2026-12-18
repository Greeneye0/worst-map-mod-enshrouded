#pragma once
#include <algorithm>
#include <array>
namespace tracking {
// Store only overrides. A native completion may arrive after a manual mark.
template<class Set, class Key>
bool TogglePlace(Set& marked, Set& cleared, Key key, bool automatic) {
    const bool wasDone = !cleared.count(key) && (automatic || marked.count(key));
    marked.erase(key);
    cleared.erase(key);
    if (automatic && wasDone) cleared.insert(key);
    if (!automatic && !wasDone) marked.insert(key);
    return !wasDone;
}

enum Field { Chests, Bosses, Stones, Equipment, Collectibles, Cosmetics, Lore, Souls, WorldPlaces, MiniPlaces, CheckSize, HideMini, HideGlow, ChestMinutes, BossMinutes, StoneMinutes, KeepChest, KeepBoss, KeepStone, Count };
enum Mode { Hide, Gray, Show };
struct Option { const char *key, *label, *help; int low, high, initial; };
constexpr Option options[Count] = {
    {"Chests", "Looted chests and clams", "Applies while looted. Refilled chests can keep their checkmark.", 0, 2, 0},
    {"Bosses", "Defeated bosses", "Applies until the boss returns or permanently with a zero timer.", 0, 2, 0},
    {"Stones", "Fell Summoning Stones", "Counts defeating the summoned boss. The timer estimates when to show the stone again.", 0, 2, 0},
    {"Equipment", "Unique gear and weapons", "Uses journal progress and manual marks.", 0, 2, 0},
    {"Collectibles", "Collectibles", "Tracks collection history even if the item can spawn again.", 0, 2, 0},
    {"Cosmetics", "Cosmetics", "Tracks collected cosmetics independently of the chest.", 0, 2, 0},
    {"Lore", "Read lore", "Applies to notes you have read or marked.", 0, 2, 0},
    {"Souls", "Rescued souls", "Applies to completed survivor souls.", 0, 2, 0},
    {"WorldPlaces", "Completed places on map", "Your waypoint stays selectable.", 0, 2, 2},
    {"MiniPlaces", "Completed places on minimap", "Independent of completed places on the world map.", 0, 2, 2},
    {"CheckSize", "Checkmark size", "Size of checkmarks drawn by the mod, in percent.", 50, 200, 100},
    {"HideMini", "Hide minimap chests", "Hides chest pins on the minimap only. Map Key filters still apply.", 0, 1, 0},
    {"HideGlow", "Hide chest glow", "Skip chests in Glow. Map Key filters still apply.", 0, 1, 0},
    {"ChestMinutes", "Chest and clam reset", "Minutes away before a refill is expected. Zero keeps completion permanent.", 0, 1440, 30},
    {"BossMinutes", "Boss reset", "Estimated minutes away. Zero keeps defeated bosses marked permanently.", 0, 1440, 30},
    {"StoneMinutes", "Summoning stone reset", "Estimated minutes away after victory. Zero keeps the mark permanent.", 0, 1440, 30},
    {"KeepChest", "Keep check after refill", "Keep a check on refilled chests and clams.", 0, 1, 1},
    {"KeepBoss", "Keep check on returned bosses", "Keep the first victory visible when a boss returns.", 0, 1, 1},
    {"KeepStone", "Keep check on reset stones", "Keep the first victory visible when a stone resets.", 0, 1, 1},
};
using Values = std::array<int,Count>;
constexpr Values Defaults() {
    Values result{};
    for (int i=0;i<Count;++i) result[i]=options[i].initial;
    return result;
}
inline Values value=Defaults();
inline int Bound(int i,int v) { return std::clamp(v,options[i].low,options[i].high); }
inline float Scale() { return value[CheckSize]*0.01f; }
inline int Legacy(int i,int looted,bool hidePlaces,int minutes) {
    if (i<WorldPlaces) return Bound(i,looted);
    if (i<=MiniPlaces) return hidePlaces ? Hide : Show;
    if (i>=ChestMinutes && i<=StoneMinutes) return Bound(i,minutes);
    return options[i].initial;
}
inline bool Expired(double& elapsed,double dt,bool blocked,int minutes) {
    if (blocked) elapsed=0;
    if (blocked || !minutes) return false;
    elapsed+=dt;
    return elapsed>=minutes*60.;
}
inline bool Active(bool history,bool waiting,int minutes) { return history && (waiting || !minutes); }
inline bool Checked(bool history,bool active,int keep) { return history && (active || keep); }
}
