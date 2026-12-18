#pragma once

#include <cstdint>

namespace unlock_map_markers {

using LogFn = void (*)(const char* fmt, ...);

// State that outlives a hot reload (Greeneye Loader host->keep): the fog mode patched into the
// game's code.
struct KeptState {
    uint32_t valid;
    int fogMode;
};

// Check the required map entry point before changing any game code.
bool CheckMapMenu(LogFn logger);

// Resolves the UI signatures and hooks the Map Screen (drawMapFilterMenu), world map input, the
// marker type lookup and the HUD (doPlayStateUi). Call once, while the mod starts: under the
// Greeneye Loader hooks can only be installed then, and they stay for the life of the process.
bool InstallMapKeyPanelHook(LogFn logger);

// Under the Greeneye Loader: the kept state, before InstallMapKeyPanelHook.
void UseKeptState(KeptState* kept);

// Before a newer generation takes over: give back the window procedure and the mouse, and close
// the Find dialog.
void PrepareMapKeyPanelForReload();
// After PrepareMapKeyPanelForReload: true once the render hook has deleted the creature copies (or after 2 s)
bool MapKeyPanelReloadReady();
// The reload failed: the creature copies may be made again
void ResumeMapKeyPanelAfterFailedReload();

// main.cpp: the four marker unlock byte patches on (the mod's bytes) or off (the game's own).
bool SetMarkerUnlockPatches(bool on); // false: a thread stood in the code every try; unchanged

// Settings > Advanced > Vanilla World Map, read before the patches are written (on: they aren't), and whether
// they are on once main.cpp is done with them.
bool VanillaWorldMapInConfig();
bool PotatoPcInConfig();
void ImportSharedSettings(LogFn log); // the settings shared with the HD Map add-on / the map mod, from the later file
void SetWorldMapPatchedAtLoad(bool patched);

} // namespace unlock_map_markers
