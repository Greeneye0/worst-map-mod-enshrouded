#pragma once
// The Worst Map Mod's game layout: every game function and patch-sensitive value the map uses, found in the running
// build by layout::Table (layout.h; tools/patchsim/DESIGN.md). The same Resolve runs in the game and in the offline
// replay (tools/patchsim/replay_map). A value that is not found is missing (0 / null), never a stale number: the
// features that need it switch off, the rest of the map runs.
#include "layout.h"
#include "weather_clock.h"
#include "map_natives_table.h"
#include "tombstone.h"

namespace map_layout {

#define MAP_LAYOUT_NATIVE_COUNT(name, signature, offset, follow, key) +1
constexpr size_t kNativeCount = 0 MAP_NATIVE_TABLE(MAP_LAYOUT_NATIVE_COUNT);
#undef MAP_LAYOUT_NATIVE_COUNT

struct Layout {
    // ---- the map key panel and the World Map (the core: without these the map's own UI is off) ----
    uint8_t *beginWidget, *endWidget, *setSize, *uiCtx, *image, *drawImage, *beginLabel, *endLabel, *beginLayer, *endLayer;
    uint8_t *namedWidget, *opaque, *drawMapFilterMenu, *setTypeFilter, *getMarkerType;
    void** uiRoot;                         // G: *G + 0xd0 = the UI state, *G + 0xc8 = the UI assets
    uint8_t *applyTypeFilterDirect, *getMarkerTitleText, *locaIdToText, *checkWidgetButton, *centerMapOnPos, *dialogInit;
    uint8_t *textDialog, *nineSlice, *drawInGameMapPulse, *questById, *activeQuestForMarker, *questByMarkerId, *isLoreRumor;
    uint8_t *resolveAssetSpec, *drawImageSubUv, *drawWorldMapCanvas, *getUiDrawList, *pushClip, *popClip, *pushOpacity, *popOpacity;
    uint8_t *updateMapViewport, *fogColorSite, *fogAlphaSite;
    // hooked by their prologues (each a feature of its own)
    uint8_t *worldMapInput, *playStateUi, *buildWorldMapPlayers, *drawMarkerIcon, *drawPin, *rebuildPinLists, *drawMarkerPlate;
    uint8_t *questCardCall, *fogReveal, *menuBuild, *menuMakeEntry, *menuAddEntry, *menuButton, *menuWindow;
    uint8_t menuNoAction, menuRemoveMarker;   // marker menu actions (the input-less default; Remove Marker, 0: not known)
    uint64_t menuEntrySize, menuEntryCount;    // the marker menu's entries (16 of size; count byte at size * 16)
    uint64_t menuLabelSet;                     // an entry's "label is set" byte (+0x1b up to 11-04, +0x38 since)
    // ---- UI commands: from the dispatcher's own cases ----
    uint8_t *dispatch, *chatAppend;
    uint64_t altarGroups, altarPermissions;
    uint8_t cmdAbandon, cmdReclaim;
    uint8_t *altarRename, *pinEditorCall;      // the game's rename window; the World Map's call of its custom pin name editor
    uint64_t altarNameLimit;                   // UI client: "the used thing has its own name length" byte, read by that window
    uint8_t cmdChat, cmdWaypoint, cmdCustomPin, cmdPing, cmdSetTypeFilter;
    // ---- the UI client (*(UI state + 0x38)): fields the map reads ----
    uint64_t markerArrays[4];                  // quests / custom pins / Hollow Halls / graves marker arrays
    uint64_t markerCount0, markerVersion;     // the first array's count (array + 8); a counter the game bumps when markers change
    uint64_t filterEntries, filterCount;       // the map's type filter entries and their count byte
    uint64_t playerList, playerCount;          // the player list (0x240 apart) and its count
    uint64_t rumorSwapOff;                     // the "hide cleared / swap rumors" byte
    uint64_t questManager, trackedQuest;
    uint64_t loreGroups, loreCount, loreEntryCount; // the lore list (groups, their count, an item's entry count)
    uint64_t daytime, weather;                 // the daytime and weather systems
    uint64_t nearFar;                          // the client's near and far draw distances (two floats)
    uint64_t uiPlayerId, uiPlayerFloatPos;     // the local player's id; its float position (x, y, z)
    uint64_t clientWorld;                      // UI client -> client world (game client + this + 0x1f0)
    uint64_t worldPlayerPos;                   // client world: the player's 32.32 position
    // ---- the UI state (*(G + 0xd0)) ----
    uint64_t waypointSlot, uiPlayerPos, uiPlayerPos2, recenterFlag, recenterTarget, pings, pingCount;
    uint64_t actionBar, settingsValid, textEdit, hintCount, bindings; // bindings: UI state + 0x10 + this
    uint64_t hintEntrySize;
    // ---- other game structs ----
    uint64_t graphicsFrame, graphicsUploadPool; // the graphics device's frame and upload pool
    uint64_t save2Own, save2Slot, save2Replica, save2Allocator; // knowledge containers in Save2
    uint8_t* save2Store;                         // the static initializer that fills the save system's block
    uint8_t* textureHeap;                        // "mov qword [rbp+0xa8], heap size" (the UI texture heap's config)
    // ---- the UI bundle (keen::FbUiBundle), by name ----
    uint64_t primitives, circle, circleOutline, softGlow, attentionColor, checkmark, playerPing, compassPlayer, findStar;
    uint64_t edgeBorder, edgeStrip, boxInnerGlow, glowBoxSmall, roundedBox, namedStyles, locationNameStyle, tooltipStyle, fontLarge;
    // ---- other parts of the map ----
    uint8_t *waterViewInit, *glowNext, *glowSetter, *glowInstance, *glowEntityComponent, *glowCreate, *glowTransform, *glowDelete;
    uint8_t *glowBind, *glowUpload, *glowStage, *glowPalette, *glowFight[2], *glowAlert[2];
    // where a tombstone's effect draws its stone (tombstone.h): the renderer's effect manager, its entries (0xC0 bytes each,
    // as the records) and what an entry holds, the effects' records and their resource
    uint64_t vfxManager, vfxSystem, vfxEntries, vfxCount, vfxHandle, vfxSeed, vfxTransform, vfxEffect, vfxRecords, vfxResource;
    tombstone::Format stone;
    uint8_t *panClampOld, *panClampBlock, *panCanvas, *panTerrain;
    uint8_t *hintBar, *hintEntry;
    uint8_t *shaderMaker, *shaderMakerA;
    uint8_t *pinAdd, *pinRemove;
    uint64_t chatAllowed;
    uint64_t worldTerrain, playerPhysics;
    uint8_t* playerFirst;
    uint8_t *weatherAt, *terrainRay, *objectRay;
    weather_clock::Layout wx;                   // the weather clock's way through the game (weather_clock.h)
    uint8_t* natives[kNativeCount];             // map_natives_table.h, in its order
    // ---- features ----
    bool map, reveal, input, minimap, players, icons, questPins, names, chat, sharedPins, water, glow, tombstones, hints, hallPan, ore, shader;
    bool deskPan, fog, menu, dungeonEntry, hd, knowledge, time, weatherOn, quests, rumors, pingsOn, waypoint, recenter, hud, typing;
    bool clip, heap, images, liveRay;
};

extern Layout M;

void Resolve(layout::Table& t);

} // namespace map_layout
