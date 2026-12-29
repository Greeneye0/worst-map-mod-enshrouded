// The Worst Map Mod's game layout (see layout_table.h). No game state is touched here: only the exe's code and data are
// read, so this file also builds into the offline replay (tools/patchsim/replay_map).
#include "layout_table.h"
#include "patches.h" // the byte patches that let hidden markers through (main.cpp writes them)
#include <cstdio>

namespace map_layout {

Layout M{};

namespace {

// ---- the UI's widgets (the map key panel draws with these) ----
constexpr char kBeginWidget[] = "40 53 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 48 8B D9 45 33 C0";
constexpr char kEndWidgetTail[] = "80 79 20 00 48 8B D9 74 6A 48";
constexpr char kSetSize[] = "48 89 54 24 08 0F 57 C0 F3 0F 10 54 24 08";
constexpr char kUiCtx[] = "48 8B 05 ?? ?? ?? ?? C3 CC CC CC CC CC CC CC CC 4C 8B 41 28";
constexpr char kImageTail[] = "41 0F 10 10 33 C0 C7 44 24 30 97 69 E8 F9 48 89 44 24 34 48 8B D9 49 8B 48 08 48 8B FA 89 44 24 3C 66 48 0F 7E "
                              "D0 48 0B C8 0F 10 44 24 30 0F 11 54 24 40 0F 11 44 24 50 75 ?? 48 83 C3 10 EB ?? 48 8B 43 10 48 8D 54 24 40 48 "
                              "83 C3 10 45 33 C0";
constexpr char kDrawImage[] = "4D 8B 09 45 8B 00 E9 ?? ?? ?? ?? CC";
constexpr char kBeginLabel[] = "48 89 5C 24 08 48 89 74 24 10 48 89 7C 24 18 41 56 48 83 EC 50 48 8B DA 41 0F B6 F9";
constexpr char kEndLabel[] = "40 55 56 57 48 8D 6C 24 B9 48 81 EC F0 00 00 00 0F 29 BC 24 B0 00 00 00";
constexpr char kBeginLayer[] = "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 50 48 8B 05 ?? ?? ?? ?? 45 8B D9 44 8B 8C 24 80 00 00 00 41 0F B6 D8";
constexpr char kEndLayer[] = "40 53 48 83 EC 20 48 89 74 24 38 48 8B D9 48 8B 35 ?? ?? ?? ?? 48 89 7C 24 40 48 8B 79 10 48 8B 09 E8";
constexpr char kNamedWidget[] = "48 89 5C 24 08 57 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 48 8B F9 48 8B DA 45 33 C0 48 8B 52 10 48 8B 48 18 48 89 0F "
                                "48 C7 47";
constexpr char kOpaque[] = "40 53 48 83 EC 20 F3 0F 10 0D ?? ?? ?? ?? 48 8B D9 48 8B 49 08 0F 28 C1 0F 14 C1 66 48 0F 7E C2 E8";
// ---- the World Map: matched behind the prologues other mods hook ----
constexpr char kDrawMapFilterMenuTail[] = "48 81 EC ?? ?? 00 00 0F 29 70 ?? 4C 8B F9 48 8B 0D";
constexpr char kWorldMapInputTail[] = "48 8D AC 24 ?? F8 FF FF 48 81 EC ?? ?? 00 00 48 8B 05 ?? ?? ?? ?? 4C 8B ?? 4C 8B ?? 08 33 C9";
constexpr char kUpdateMapViewport[] = "48 8B C4 48 89 58 20 55 56 57 41 56 41 57 48 8D 68 98 48 81 EC 40 01 00 00";
constexpr char kApplyTypeFilterDirect[] = "85 D2 0F 84 73 01 00 00 89 54 24 10 53 48 83 EC 20 48 8B D9 48 81 C1 30";
constexpr char kGetMarkerType[] = "85 C9 74 13 48 8B 42 20 48 85 C0 74 0A 8B D1 48 8B C8 E9";
constexpr char kGetMarkerTitleText[] = "48 89 5C 24 10 48 89 7C 24 18 55 48 8B EC 48 83 EC 70 48 8B FA 48 8B D9 48 85 D2 75 27 0F 10 05";
constexpr char kLocaIdToText[] = "48 89 5C 24 10 48 89 74 24 18 55 57 41 55 41 56 41 57 48 8D AC 24 F0 F8 FF FF 48 81 EC 10 08 00";
constexpr char kCheckWidgetButton[] = "40 53 48 83 EC 30 48 8B 05 ?? ?? ?? ?? 48 8B DA 48 8B 49 08 48 8B 50 10 0F B6 44 24 60 88 44 24 20 8B 52 "
                                      "44 E8";
constexpr char kCenterMapOnPos[] = "48 89 5C 24 10 48 89 74 24 18 57 48 83 EC 20 48 8B D9 41 0F B6 F0 48 8B 0D ?? ?? ?? ?? 48 8B FA";
constexpr char kDialogInit[] = "48 83 EC 28 0F 10 0D ?? ?? ?? ?? 48 C7 41 30 0A 00 00 00";
constexpr char kTextDialogBody[] = "48 81 EC ?? ?? 00 00 48 89 ?? 18 48 8D 51 20";
constexpr char kNineSlice[] = "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 20 57 48 83 EC 30 48 8B F2";
constexpr char kDrawInGameMapPulse[] = "48 8B C4 53 48 81 EC C0 00 00 00 0F 29 70 E8 B2 83 0F 29 78 D8 66 48 0F 6E F1";
constexpr char kQuestById[] = "48 89 6C 24 18 56 48 8B 05 ?? ?? ?? ?? 48 8B 90 D0 00 00 00 48 8B 02 48 85 C0 75 09 33 ED BE ?? ?? 01 00";
constexpr char kActiveQuestForMarker[] = "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 48 83 EC 20 48 8B 05 ?? ?? ?? ?? 33 FF 8B D9 8B EF";
constexpr char kIsLoreRumorBody[] = "85 C9 0F 84 ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 48 8B 90 D0 00 00 00 48 8B 02 48 85 C0 74 04 48 8B 40 38 48 69 "
                                    "A8 ?? ?? ?? 00 00 2F 02 00";
constexpr char kResolveAssetSpec[] = "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 20 48 8B 42 08 41 0F B6 F0 48 0B 02";
constexpr char kDrawImageSubUv[] = "48 83 EC 48 48 8B 41 08 48 8B 48 50 48 8B 49 18 48 85 C9 74 36 83 79 08 04";
constexpr char kDrawWorldMapCanvas[] = "40 55 53 56 57 41 55 41 56 48 8D AC 24 28 E9 FF FF B8 D8 17 00 00";
constexpr char kGetUiDrawList[] = "48 85 C9 74 0E 83 79 08 04 75 08 48 8B 81 E0 6C 00 00 C3 33 C0 C3";
constexpr char kPushClip[] = "48 89 5C 24 10 57 48 83 EC 60 0F 29 74 24 50 48 8B F9 48 8B 89 10 42 00 00 0F 57 E4";
constexpr char kPopClip[] = "48 FF 89 B0 01 00 00 83 79 08 04 75 28 4C 8B 81 E0 6C 00 00 49 FF 48 58 49 8B 50 58 49 8B 40 50 0F B7 54 50 FE "
                            "66 41 89 90 2A 52 03 00 41 C6 80 D2 52 03 00 00 E9 ?? ?? ?? ?? CC CC CC CC CC CC";
constexpr char kPushOpacity[] = "48 83 EC 38 83 79 08 04 0F 29 74 24 20 0F 28 F1 75 6A 48 8B 81 E0 6C 00 00 48 89 5C 24 30";
constexpr char kPopOpacity[] = "83 79 08 04 75 0E 48 8B 81 E0 6C 00 00 48 FF 88 C0 00 00 00 C3 CC";
constexpr char kFogColorSite[] = "66 48 0F 7E D0 F3 0F 10 55 30 66 0F 73 D8 08 C7 00 ?? ?? ?? ?? C7 40 04 ?? ?? ?? ?? C7 40 08 ?? ?? ?? ?? F3 0F "
                                 "11 50 0C";
constexpr char kFogAlphaSite[] = "C7 85 10 17 00 00 ?? ?? ?? ?? 48 8D 55 60 C7 85 14 17 00 00 ?? ?? ?? ?? 44 8B C0 4C 8B 8D 10 17 00 00 48 8B CE";
constexpr char kPlayStateUiTail[] = "48 8B 05 ?? ?? ?? ?? 48 8B 88 D0 00 00 00 48 8B 01 48 85 C0 0F 84 ?? ?? ?? ?? 4D 89 73 C8 4C 8B 70 38";
constexpr char kBuildWorldMapPlayersTail[] = "48 81 EC 48 01 00 00 48 8B 05 ?? ?? ?? ?? 48 8B F9 4C 8B A0 D0 00 00 00 4C 89 A5 90 00 00 00";
constexpr char kDrawMarkerIconTail[] = "80 BA 9C 00 00 00 00 49 8B D8 F3 0F 10 05 ?? ?? ?? ?? 0F 29 70 B8 0F 29 78 A8";
constexpr char kDrawPinTail[] = "48 8B 7A 08 4C 8B F2 4C 8B 7A 10 4C 8B E9 44 0F 29 B4 24 B0 02 00 00 44 0F 29 BC 24 A0 02 00 00 80 7F 34";
constexpr char kRebuildPinListsTail[] = "48 8B 05 ?? ?? ?? ?? 4C 8B E9 48 8B 90 D0 00 00 00 48 8B 02 48 85 C0 75 05 45 33 E4 EB 04";
constexpr char kDrawMarkerPlateTail[] = "F3 0F 10 42 20 49 8B F8 F3 0F 10 4A 1C 48 8B F1 F3 0F 5C 42 28 F3 0F 5C 4A 24";
constexpr char kFogReveal[] = "40 53 56 57 41 56 41 57 48 81 EC 80 00 00 00 48 8B 79 08 4C 8B F1 F3 0F 10 05 ?? ?? ?? ?? 44 8B CF";
// the map's call to the marker menu's builder: mov rdx, rsi; call build; movups xmm1, [rip+x]; lea rax, [rbp+x]
constexpr char kMenuBuildCall[] = "48 8B D6 E8 ?? ?? ?? ?? 0F 10 0D ?? ?? ?? ?? 48 8D 85 ?? 00 00 00";
constexpr char kMenuMakeEntry[] = "40 53 48 83 EC ?? 45 33 D2 66 C7 01 ?? 00";
constexpr char kMenuButton[] = "40 55 53 57 48 8D AC 24 C0 FD FF FF 48 81 EC 40 03 00 00";
constexpr char kMenuWindow[] = "48 8B C4 57 48 81 EC A0 00 00 00 48 8B 91 B0 00 00 00";
// the size of each prologue the map hooks over (the "tail" patterns start right after it)
constexpr int kWorldMapInputPrologue = 16, kPlayStatePrologue = 18, kPlayersPrologue = 15, kMarkerIconPrologue = 19;
constexpr int kRebuildPinListsPrologue = 18, kDrawPinPrologue = 29, kMarkerPlatePrologue = 15;

// ---- UI commands ----
constexpr char kDispatchAfter[] = "48 81 EC ?? ?? 00 00 0F B6 02 48 8B F2 FF C8 48 8B F9";
constexpr char kChatCase[] = "80 BF ?? ?? ?? 00 00 75 ?? 80 7A 01 04";
constexpr char kChatAllowed[] = "80 BF ?? ?? ?? ?? 00 75 ?? 80 7A 01 04";
constexpr char kChatAppend[] = "40 55 56 41 54 41 55 41 57 48 83 EC 30 49 8B 41 08 33 ED";

// ---- the UI client's fields (tools/patchcheck/dispsig.py: unique and right in the 11-04, 12-01 and 12-03 builds) ----
constexpr char kMarkers0a[] = "8B 93 ?? ?? ?? ?? 4D 85 C0 74 ?? 48 39 42 40", kMarkers0b[] = "8B 87 ?? ?? ?? ?? 41 81 7C 00 30 E5 EA 93 42";
constexpr char kMarkers1a[] = "8B B0 ?? ?? ?? ?? 49 8B CD 49 03 F4", kMarkers1b[] = "8D B7 ?? ?? ?? ?? 4C 89 A4 24 ?? ?? ?? ??";
constexpr char kMarkers2a[] = "03 98 ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ??", kMarkers2b[] = "8D 8B ?? ?? ?? ?? E8 ?? ?? ?? ?? C6 07 01";
constexpr char kMarkers3a[] = "8B 80 ?? ?? ?? ?? 48 05 94 00 00 00", kMarkers3b[] = "8B B7 ?? ?? ?? ?? 4D 03 F5 49 39 5E 40";
constexpr char kMarkerCountA[] = "8B 87 ?? ?? ?? ?? 48 39 43 18 73 ??", kMarkerCountB[] = "8B 93 ?? ?? ?? ?? F2 0F 10 49 10 33 C9";
constexpr char kMarkerVersion[] = "89 87 ?? ?? ?? ?? 48 8B D3 48 8B CD";
constexpr char kFilterA[] = "8D 89 ?? ?? ?? ?? 32 D2 4C 8D 0C C1", kFilterB[] = "8D 87 ?? ?? ?? ?? 48 8D 14 C8 48 3B C2";
constexpr char kFilterCountA[] = "0F B6 8F ?? ?? ?? ?? 48 8D 87 ?? ?? ?? ??", kFilterCountB[] = "0F B6 81 ?? ?? ?? ?? 49 8D 89 ?? ?? ?? ??";
constexpr char kPlayersA[] = "8D 8E ?? ?? ?? ?? 48 FF C2 45 33 C0", kPlayersB[] = "8B BF ?? ?? ?? ?? 49 03 FE 48 8B 08";
constexpr char kPlayerCountA[] = "8B 8A ?? ?? ?? ?? 48 8B C7 48 85 C9", kPlayerCountB[] = "8B 87 ?? ?? ?? ?? 48 8B F3 48 85 C0";
constexpr char kRumorSwapA[] = "38 B0 ?? ?? ?? ?? 74 ?? 41 0F 28 CA", kRumorSwapB[] = "38 B8 ?? ?? ?? ?? 75 ?? 0F B6 49 2C";
constexpr char kQuestMgrA[] = "8B 97 ?? ?? ?? ?? 8B CB E9 ?? ?? ?? ??", kQuestMgrB[] = "8B 92 ?? ?? ?? ?? 8B 4D 30 E8 ?? ?? ?? ??";
constexpr char kTrackedA[] = "8B 86 ?? ?? ?? ?? 89 03 49 89 5E 08", kTrackedB[] = "39 81 ?? ?? ?? ?? 75 ?? B3 01 EB ??";
constexpr char kLoreA[] = "8B B1 ?? ?? ?? ?? 48 69 89 ?? ?? ?? ?? 00 2F 02 00", kLoreB[] = "8B 82 ?? ?? ?? ?? 48 69 92 ?? ?? ?? ?? 00 2F 02 00";
constexpr char kLoreCountA[] = "69 89 ?? ?? ?? ?? 00 2F 02 00 49 03 CE", kLoreCountB[] = "69 92 ?? ?? ?? ?? 00 2F 02 00 48 03 D0";
constexpr char kLoreEntriesA[] = "89 AE ?? ?? ?? ?? 41 39 AE ?? ?? ?? ??", kLoreEntriesB[] = "8B 83 ?? ?? ?? ?? 44 8B C8 48 8B 52 60";
// the game client's daytime and weather systems (the UI client is the game client + 0x1f0)
constexpr char kDaytimeA[] = "89 9E ?? ?? ?? ?? 48 85 D2 74 ?? 49 8B 0E", kDaytimeB[] = "89 87 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B 57 50";
constexpr char kWeather[] = "89 87 ?? ?? ?? ?? 48 8D 4C 24 40 48 8B 47 58";
constexpr char kNearA[] = "10 9E ?? ?? ?? ?? F3 48 0F 2A D0 8B 45 6B", kNearB[] = "10 9E ?? ?? ?? ?? 0F 57 D2 8B C3 0F 57 C0";
constexpr char kFarA[] = "C7 87 ?? ?? ?? ?? 00 40 1C 46 44 89 BF ?? ?? ?? ??", kFarB[] = "10 8E ?? ?? ?? ?? 48 8D 4F 40 F3 0F 10 9E ?? ?? ?? ??";
constexpr char kWorld1[] = "8B 8F ?? ?? ?? ?? 33 DB 0F 10 72 04", kWorld2[] = "83 B9 ?? ?? ?? ?? 00 8B FA 48 8B D9";
constexpr char kPlayerId[] = "80 BB ?? ?? 00 00 00 0F 84 ?? ?? ?? ?? 8B 4B ?? E8 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 0F 57 F6 48 8D ?? 20 "
                            "F3 48 0F 2A 70 10";
constexpr char kPos1[] = "11 8F ?? ?? ?? ?? 4D 89 AF ?? ?? ?? ??";
constexpr char kPos2[] = "89 BB ?? ?? ?? ?? 48 89 BB ?? ?? ?? ?? 48 89 BB ?? ?? ?? ?? C7 83 ?? ?? ?? ?? 00 00 80 3F";
// ---- the UI state's fields ----
constexpr char kWaypointA[] = "8D 90 ?? ?? ?? ?? 48 0F 45 CA 8B 01", kWaypointB[] = "F6 B9 ?? ?? ?? ?? 0F 28 D7 48 0F 45 C8";
constexpr char kUiPosA[] = "8D 88 ?? ?? ?? ?? 4C 0F 45 C9 49 8B 01", kUiPosB[] = "8D 91 ?? ?? ?? ?? 4C 8D 89 ?? ?? ?? ??";
constexpr char kUiPos2A[] = "00 BE ?? ?? ?? ?? 4C 8B 81 ?? ?? ?? ??", kUiPos2B[] = "00 B9 ?? ?? ?? ?? 48 0F 45 C8 0F 11 7C 24 70";
constexpr char kRecenterA[] = "00 B9 ?? ?? ?? ?? 48 0F 45 C8 48 B8 F8 FF FF FF FF FF FF 1F";
constexpr char kRecenterB[] = "89 B7 ?? ?? ?? ?? 48 89 B7 ?? ?? ?? ?? 48 89 B7 ?? ?? ?? ?? 48 89 B7 ?? ?? ?? ?? 48 89 B7 ?? ?? ?? ?? 48 89 B7 "
                              "?? ?? ?? ?? 89 B7 ?? ?? ?? ?? 48 8D 8F ?? ?? ?? ??";
constexpr char kRecenterTargetA[] = "8D B2 ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ??", kRecenterTargetB[] = "8D 9A ?? ?? ?? ?? C6 45 29 01 44 89 6D 2C";
constexpr char kPings[] = "8D 81 ?? ?? ?? ?? 48 89 44 24 50 48 8D 81 ?? ?? ?? ?? 48 89 44 24 40";
constexpr char kPingCountA[] = "8D B0 ?? ?? ?? ?? 48 8D B0 ?? ?? ?? ??", kPingCountB[] = "8D 81 ?? ?? ?? ?? 48 89 45 78 4C 8D B1 ?? ?? ?? ??";
// Two reads of actionBarVisibility (Never and When Needed). The preceding compare
// checks the same UI settings lifetime in both. Resolve the field directly.
constexpr char kBarA[] = "4C 39 B0 ?? ?? ?? ?? 48 8D 88 ?? ?? ?? ?? 49 0F 46 C8 80 39 02 0F 84";
constexpr char kBarB[] = "48 39 99 ?? ?? ?? ?? 48 8D 81 ?? ?? ?? ?? 48 0F 46 C2 80 38 01 0F 85";
constexpr char kTextEditA[] = "8D 83 ?? ?? ?? ?? 0F 10 81 ?? ?? ?? ??", kTextEditB[] = "8D 81 ?? ?? ?? ?? 48 0F 45 D0 40 38 32";
// the hint list's count: two "lea r, [r + count]" that must agree
constexpr char kHintCountA[] = "8D 81 ?? ?? ?? ?? 48 0F 45 D0 44 88 2A", kHintCountB[] = "8D 86 ?? ?? ?? ?? 4D 85 FF 48 0F 45 C8";
constexpr char kBindingsA[] = "8D 82 ?? ?? ?? ?? 0F 10 00 48 8D 54 24 40", kBindingsB[] = "8D 81 ?? ?? ?? ?? 0F 10 00 48 8D 4C 24 20";
constexpr char kHintStep[] = "48 FF C6 49 83 C6 ?? 49 3B 74 24 08";
constexpr char kHintBar[] = "48 89 5C 24 20 55 56 57 41 54 41 55 48 8D 6C 24 C9 48 81 EC B0 00 00 00";
constexpr char kHintEntryBody[] = "48 81 EC ?? ?? 00 00 F6 41 1A 04";
// ---- the graphics device (*(root + 0x128) + 8) ----
constexpr char kFrameA[] = "8B 98 ?? ?? ?? ?? 48 39 79 20 76 ??", kFrameB[] = "8B B0 ?? ?? ?? ?? 4C 8B 90 ?? ?? ?? ??";
constexpr char kUploadPoolA[] = "8B 87 ?? ?? ?? ?? 89 4D EC 49 8B CC", kUploadPoolB[] = "10 86 ?? ?? ?? ?? F3 0F 10 35 ?? ?? ?? ??";
// ---- Save2: the knowledge containers ----
constexpr char kSave2Store[] = "87 05 ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ?? 66 0F 7F 05 ?? ?? ?? ?? 48 89 05 ?? ?? ?? ?? 0F 57 C0 48 8D 05 ?? ?? ?? "
                               "?? 48 89 0D ?? ?? ?? ?? 48 89 05 ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ?? 48 89 05 ?? ?? ?? ?? 88 0D";
constexpr char kOwnA[] = "8D B9 ?? ?? ?? ?? 83 8D ?? ?? ?? ?? 01", kOwnB[] = "8D 8E ?? ?? ?? ?? 48 89 44 24 40 4C 8D 86 ?? ?? ?? ??";
constexpr char kSlot[] = "8D 8B ?? ?? ?? ?? 89 AB ?? ?? ?? ??";
constexpr char kReplicaA[] = "8B A9 ?? ?? ?? ?? 49 89 73 18 33 F6", kReplicaB[] = "8B 81 ?? ?? ?? ?? 83 88 ?? ?? ?? ?? 20";
// ---- the UI texture heap's config: mov qword [rbp+0xa8], size; [rbp+0xb0] 4 MiB; [rbp+0xb8] ... ----
constexpr char kTextureHeap[] = "48 C7 85 A8 00 00 00 ?? ?? ?? ?? 48 C7 85 B0 00 00 00 00 00 40 00 48 C7 85 B8 00 00 00 00 00 B0 04";

// ---- built water, the chest glow ----
constexpr char kWaterViewInit[] = "48 89 5C 24 10 55 56 57 41 54 41 55 41 56 41 57 48 83 EC 60";
constexpr char kGlowNext[] = "40 57 48 83 EC 20 4C 8B 01 48 8B FA 8B 41 08 4C 8B C9 49 3B 80 ?? 08 00 00";
constexpr char kGlowSetter[] = "48 89 5C 24 08 48 89 74 24 10 48 89 7C 24 18 41 56 48 83 EC 20 33 DB 4D 8B F0 48 8B FA 48 8B F1 48 39 5A 08 76 "
                               "46 66 66 0F 1F 84 00 00 00 00 00 48 8B 07 41 B0 01 48 8B CE 8B 14 98 E8 ?? ?? ?? ?? 48 85 C0 74 1D 49 8B 0E "
                               "0F B6 14 0B 38 50 78";
constexpr char kGlowInstance[] = "85 D2 74 29 48 8B 81 C8 01 00 00 44 8B C2 41 81 E0 FF FF FF 00 C1 EA 18";
constexpr char kGlowEntityComponent[] = "40 53 48 83 EC 20 48 8B D9 E8 ?? ?? ?? ?? 48 8B C3 48 83 C4 20 5B C3 CC CC CC CC CC CC CC CC CC 4C 8B D1";
constexpr char kGlowCreate[] = "40 55 57 41 54 41 56 41 57 48 83 EC 30";
constexpr char kGlowTransform[] = "48 8B C4 44 88 48 20 4C 89 40 18 55";
constexpr char kGlowDelete[] = "48 89 6C 24 20 57 41 54 41 56 48 83 EC 30";
constexpr char kGlowBind[] = "48 89 5C 24 18 48 89 6C 24 20 56 41 54 41 57 48 83 EC 20 45 33 E4";
constexpr char kGlowUpload[] = "48 8B C4 48 89 48 08 55 53 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 88 48 81 EC 78 01 00 00 4C 8B 71 18";
constexpr char kGlowStage[] = "49 8B CC E8 ?? ?? ?? ?? 49 83 BC 24 38 0A 00 00 00 74";
constexpr char kGlowPalette[] = "8B 53 64 E8 ?? ?? ?? ?? 0F 28 C6 0F 28 CE 0F 28 D6 0F 10 18";
constexpr const char* kGlowFight[2] = {"8B 53 58 E8 ?? ?? ?? ?? 0F 28 C6 48 8D 4C 24 70 0F 28 CE", "8B 53 58 E8 ?? ?? ?? ?? 0F 28 C6 0F 28 CE 0F 10 18"};
constexpr const char* kGlowAlert[2] = {"8B 53 5C E8 ?? ?? ?? ?? 0F 28 C6 48 8D 4C 24 70 0F 28 CE",
                                       "8B 53 5C E8 ?? ?? ?? ?? 0F 28 C6 48 8D 8D ?? ?? ?? ?? 0F 28 CE"};
// ---- where a tombstone's effect draws its stone (tombstone.h, grave_glow.inl) ----
// the render side starts an effect: its entry (0xC0 bytes), the entry's effect index, its record (0xC0) and resource; the
// call at the end seeds the effect's generator from the entry's seed
constexpr char kVfxStart[] = "48 8B 02 48 8B F2 45 8B 50 ?? 4D 8B F8 45 8B CA 41 0F B6 CA 49 C1 E9 06 4C 8B 68 ?? 4C 89 6C 24 ?? 49 8B 85 ?? ?? "
                             "?? ?? 4A 8B 14 C8 48 D3 EA F6 C2 01 0F 85 ?? ?? ?? ?? 49 8B 50 ?? 4B 8D 1C 52 48 C1 E3 06 48 8D 4C 24 ?? 49 03 9D "
                             "?? ?? ?? ?? 48 89 9D ?? ?? ?? ?? 48 8B 7B ?? E8";
constexpr int kVfxStartCall = 91;
// the generator's start (all of it) and its step with 0x9069 / 18000, as tombstone.h has them
constexpr char kVfxSeed[] = "69 C2 4D 7A 29 B5 4C 8B D1 48 C1 EA 20 44 8B C0 41 C1 E8 08 44 33 C0 69 C2 B3 85 D6 4A 45 69 C8 A4 1D E3 68 41 8B D1 "
                            "2B D0 8B C2 C1 E8 08 33 C2 69 C8 A4 1D E3 68 8B C1 41 89 0A 41 33 C1 41 89 42 04";
constexpr char kVfxDraw[] = "69 D0 69 90 00 00 C1 EA 10 44 03 D2 41 8B 11 45 89 51 04 0F B7 C2 44 69 C0 50 46 00 00 ?? ?? ?? ?? C1 EA 10 41 C1 E2 "
                            "10 44 03 C2 45 89 01 45 03 D0";
// Vfx_Create: its start, the free entry it takes, the seed and transform it writes, the effect's record
constexpr char kVfxCreate[] = "48 89 6C 24 10 48 89 74 24 18 48 89 7C 24 20 41 56 48 83 EC 20 48 8B 6A ?? 48 8B FA 48 8B 52 ?? 49 8B F1 4D 8B D8 "
                              "4C 8B F1 48 85 D2 0F 84";
constexpr char kVfxCreateEntry[] = "8B 54 90 FC 48 8D 1C 52 48 C1 E3 06 48 03 5F ?? 83 7B ?? 00";
constexpr char kVfxCreateSeed[] = "48 C1 E1 20 48 0B C8 48 89 4B ?? 0F 10 06 0F 11 43 ??";
constexpr char kVfxCreateEffect[] = "89 43 ?? 48 8D 0C 40 48 8B 85 ?? ?? ?? ?? 48 C1 E1 06 80 7E 40 00 48 8B 54 01 ??";
// Vfx_Move: the entry by its handle, its transform
constexpr char kVfxMove[] = "48 83 EC 28 4D 8B C8 4C 8B D1 85 D2 0F 84 ?? ?? ?? ?? 44 0F B7 C2 4C 3B 41 ?? 0F 83 ?? ?? ?? ?? 4B 8D 0C 40 4D 8B 42 ?? "
                            "48 C1 E1 06 42 39 54 01 ?? 0F 85 ?? ?? ?? ?? 49 8B 01 4A 39 44 01 ??";
// the renderer's effects: its call of Vfx_Create, and the loop that ends effects by their handles
constexpr char kVfxOfRenderer[] = "48 83 EC 38 48 8B C2 48 8B 91 ?? ?? ?? ?? 48 85 D2 74 ?? 4C 89 44 24 20 48 8D 4C 24 40 4C 8B C0 E8";
constexpr char kVfxOfRendererB[] = "48 8B 8F ?? ?? ?? ?? 8B D5 E8 ?? ?? ?? ?? 48 FF C6 49 3B 76 08 72";
// ---- dungeon map panning (hall_pan_clamp.inl) ----
// up to 11-04: movups [rsi+0x1c8], xmm2; call; movss xmm0, [rsi+0x1c8] (two clamps); since 12-01 one clamp block
constexpr char kPanClampOld[] = "0F 11 96 C8 01 00 00 E8 ?? ?? ?? ?? F3 0F 10 86 C8 01 00 00";
constexpr char kPanClampBlock[] = "F3 0F 10 4E 20 48 8D 95 ?? ?? ?? ?? F3 0F 10 56 24 F3 41 0F 5F C8 48 8B 0D ?? ?? ?? ?? F3 41 0F 5F D1 0F 28 C6 "
                                  "F3 41 0F 58 C0 F3 0F 5D C8 0F 28 C7 F3 41 0F 58 C1 F3 0F 11 4E 20 F3 0F 5D D0 F3 0F 11 56 24";
constexpr char kPanCanvas[] = "F3 0F 10 4E 20 F3 0F 10 46 24 F3 41 0F 5F C9 F3 41 0F 5F C1 F3 0F 5D CA 0F 10 54 24 40 F3 0F 5D C3 0F C6 D2 D2 "
                              "F3 0F 11 4E 20";
constexpr char kPanTerrain[] = "49 8B D5 48 8D 8D ?? 01 00 00 E8 ?? ?? ?? ?? B2 81 48 8D 8D";
// ---- the minimap shader's module maker, shared pins ----
constexpr char kShaderMaker[] = "48 81 EC 88 00 00 00 4D 8B 08 4D 85 C9 0F 84 ?? ?? ?? ?? 49 8B 40 08 0F 57 C0 4C 8B 81 ?? 12 00 00 0F 11 44 24 "
                                "38 48 89 44 24 38 48 8B 81 ?? 07";
constexpr char kShaderMakerA[] = "40 57 41 56 48 81 EC 88 00 00 00 48 83 7A 18 00 48 8D B9 ?? 16 00 00 4C 8B F2 75 0D 33 C0";
constexpr char kPinAdd[] = "48 89 5C 24 08 48 89 6C 24 10 48 89 74 24 18 57 41 56 41 57 48 83 EC 20 4C 8B F1 41 8B D9 48 8D 4A 40";
constexpr char kPinRemove[] = "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 40 8B FA 48 8B D9 8B C2 83 E7 3F 48 C1 E8 06";
constexpr char kWeatherAt[] = "48 8B C4 48 89 58 18 48 89 48 08 55 56 57 41 54 41 55 41 56 41 57 48 81 EC 20 01 00 00 0F 29 70 B8 4D 8B E8 "
                              "44 8B 42 0C";
// "mov edx,[layer+drawn]; lea r8,[place]; mov rcx,[weather system+renderer]; call": a layer's new place on its way to the renderer
constexpr char kWeatherMove[] = "8B 57 ?? 4C 8D 44 24 20 49 8B 8F ?? ?? ?? ?? E8";
// Two independent uses of the primary ECS world's terrain resource.
constexpr char kWorldTerrainA[] = "48 8B 95 ?? ?? ?? ?? 4C 8D 44 24 30 48 8D 8C 24 90 00 00 00 E8 ?? ?? ?? ??";
constexpr char kWorldTerrainB[] = "49 8B 97 ?? ?? ?? ?? 4C 8D 44 24 50 48 8D 8D 30 00 02 00 E8 ?? ?? ?? ??";
constexpr char kAimPlayerPattern[] =
    "48 89 4C 24 08 55 53 48 8D AC 24 ?? F5 FF FF 48 81 EC ?? 0B 00 00 41 B8 ?? 05 00 00 "
    "48 8D 55 F0 48 8B D9 E8 ?? ?? ?? ?? 41 B8 ?? 05 00 00 48 8D 55 F0 48 8B CB E8 ?? ?? ?? ?? "
    "84 C0 0F 84 ?? ?? ?? ??"; // frame and block sizes wildcarded: the block grew 0x5b0 -> 0x5c8 on 2026-12-01
constexpr char kObjectRay[] = "40 53 48 81 EC B0 00 00 00 48 8B D9 48 8B 8A A0 01 00 00 48 85 C9 74 6C";
constexpr char kTerrainRay[] = "48 8B C4 48 89 50 10 55 53 57 41 54 48 8D A8 58 FF FF FF 48 81 EC 88 01 00 00 41 0F 28 08 48 8B F9";

int64_t RvaOf(const layout::Table& t, const uint8_t* p) { return p ? int64_t(p - t.Src().base) : -1; }

// A function by code inside it (its start from the exe's function table).
uint8_t* FunctionHolding(layout::Table& t, const char* name, const char* features, const char* pattern)
{
    const auto& s = t.Src();
    uint8_t* body = s.find ? s.find(pattern) : nullptr;
    uint8_t* fn = body ? t.FunctionOf(body) : nullptr;
    t.Derived(name, features, RvaOf(t, fn), body ? "no function entry" : "signature not found");
    return fn;
}

// A function or site found by its own signature but recorded under another value's name (the site itself is not
// in the table, only what is derived from it).
uint8_t* Site(layout::Table& t, const char* pattern)
{
    const auto& s = t.Src();
    return s.find ? s.find(pattern) : nullptr;
}

// UiDispatch's jump table (as Quick Deposit reads it): each command number's case code.
struct Cases {
    uint32_t last = 0;
    int32_t bytes = 0, targets = 0;
    uint8_t* Case(const layout::Table& t, uint32_t id) const // id 1..last+1
    {
        const auto& s = t.Src();
        if (!id || id - 1 > last) return nullptr;
        uint8_t entry = 0;
        s.read(s.base + bytes + (id - 1), &entry, 1);
        int32_t target = 0;
        s.read(s.base + targets + 4 * size_t(entry), &target, 4);
        return target > 0 && uint64_t(target) + 0x100 < s.size ? s.base + target : nullptr;
    }
};

bool ReadCases(const layout::Table& t, uint8_t* dispatch, Cases& out)
{
    if (!dispatch) return false;
    const auto& s = t.Src();
    uint8_t head[0x60]{};
    s.read(dispatch, head, sizeof(head));
    // the 20-byte frame, then movzx eax, byte [rdx]; mov rsi, rdx; dec eax; mov rdi, rcx; cmp eax, imm32
    if (head[0x1a] != 0xFF || head[0x1b] != 0xC8 || head[0x1c] != 0x48 || head[0x1d] != 0x8B || head[0x1e] != 0xF9 || head[0x1f] != 0x3D)
        return false;
    memcpy(&out.last, head + 0x20, 4);
    for (size_t i = 0x25; i + 8 <= sizeof(head); ++i) {
        if (!out.bytes && head[i] == 0x0F && head[i + 1] == 0xB6 && head[i + 2] == 0x84) memcpy(&out.bytes, head + i + 4, 4);
        if (!out.targets && head[i] == 0x8B && head[i + 1] == 0x84 && (head[i - 1] & 0xF0) == 0x40) memcpy(&out.targets, head + i + 3, 4);
    }
    return out.last > 0 && out.last < 0x200 && out.bytes > 0 && out.targets > 0 && uint64_t(out.bytes) + out.last < s.size;
}

// Remove Marker in the marker menu's builder: "test rax, rax; je; cmp byte [rax+19h], r; je" (a custom pin), then the
// action the entry gets ("mov dl, X; call makeEntry", or "mov cl, X" and X written to the entry). 0: not found.
int ReadMenuRemoveAction(const layout::Table& t, uint8_t* builder)
{
    uint8_t code[0x400]{};
    if (!builder) return -1;
    t.Src().read(builder, code, sizeof(code));
    for (size_t i = 0; i + 12 < sizeof(code); ++i) {
        if (!(code[i] == 0x48 && code[i + 1] == 0x85 && code[i + 2] == 0xC0 && code[i + 3] == 0x74)) continue;
        size_t k = i + 5;
        if (code[k] == 0x40 || code[k] == 0x41 || code[k] == 0x44) ++k;
        if (!(code[k] == 0x38 && (code[k + 1] & 0xC7) == 0x40 && code[k + 2] == 0x19 && code[k + 3] == 0x74)) continue;
        for (size_t a = k + 5; a + 26 < sizeof(code) && a < k + 0x80; ++a) {
            const uint8_t action = code[a + 1];
            if (code[a] == 0xB2 && code[a + 2] == 0xE8) return action;
            if (code[a] != 0xB1) continue;
            for (size_t b = a + 2; b + 6 <= a + 26; ++b) {
                if (code[b] == 0xC6 && code[b + 1] == 0x45 && code[b + 3] == action) return action;
                if (code[b] == 0x66 && code[b + 1] == 0xC7 && code[b + 2] == 0x45 && code[b + 4] == action && code[b + 5] == 0x01)
                    return action;
            }
        }
        return -1;
    }
    return -1;
}

// The menu list's add (a call in the builder to "sub rsp, 28h; movzx eax, byte [rcx+count]"): count = 16 entries' bytes.
uint8_t* FindMenuAddEntry(const layout::Table& t, uint8_t* build, uint32_t& count)
{
    static const uint8_t kHead[] = {0x48, 0x83, 0xEC, 0x28, 0x0F, 0xB6, 0x81};
    const auto& s = t.Src();
    if (!build) return nullptr;
    uint8_t code[0x400 + 5]{};
    s.read(build, code, sizeof(code));
    for (size_t i = 0x20; i < 0x400; ++i) { // (past the prologue, which the map's own hook rewrites)
        if (code[i] != 0xe8) continue;
        int32_t rel = 0;
        memcpy(&rel, code + i + 1, 4);
        uint8_t* target = build + i + 5 + rel;
        if (target < s.base || target + sizeof(kHead) + 4 > s.base + s.size) continue;
        uint8_t head[sizeof(kHead) + 4]{};
        s.read(target, head, sizeof(head));
        if (memcmp(head, kHead, sizeof(kHead)) != 0) continue;
        uint32_t c = 0;
        memcpy(&c, head + sizeof(kHead), 4);
        if (c % 16 || c / 16 < 0x40 || c / 16 > 0x80) continue;
        count = c;
        return target;
    }
    return nullptr;
}

void ResolveUi(layout::Table& t)
{
    const auto& s = t.Src();
    const char* core = "map";
    M.beginWidget = t.Function("fn.BeginWidget", core, kBeginWidget);
    M.endWidget = t.Function("fn.EndWidget", core, kEndWidgetTail, -15);
    M.setSize = t.Function("fn.SetSize", core, kSetSize);
    M.uiCtx = t.Function("fn.UiCtx", core, kUiCtx);
    M.image = t.Function("fn.Image", core, kImageTail, -15);
    M.drawImage = t.Function("fn.DrawImage", core, kDrawImage);
    M.beginLabel = t.Function("fn.BeginLabel", core, kBeginLabel);
    M.endLabel = t.Function("fn.EndLabel", core, kEndLabel);
    M.beginLayer = t.Function("fn.BeginLayer", core, kBeginLayer);
    M.endLayer = t.Function("fn.EndLayer", core, kEndLayer);
    M.namedWidget = t.Function("fn.NamedWidget", core, kNamedWidget);
    M.opaque = t.Function("fn.Opaque", core, kOpaque);
    M.drawMapFilterMenu = FunctionHolding(t, "fn.DrawMapFilterMenu", core, kDrawMapFilterMenuTail);
    M.getMarkerType = t.Function("fn.GetMarkerType", core, kGetMarkerType);
    // G: BeginWidget's "mov rax, [rip+x]" at +6
    {
        int32_t d = 0;
        if (M.beginWidget) s.read(M.beginWidget + 9, &d, 4);
        M.uiRoot = M.beginWidget ? reinterpret_cast<void**>(M.beginWidget + 13 + d) : nullptr;
        t.Derived("g.slot", core, M.uiRoot ? RvaOf(t, reinterpret_cast<uint8_t*>(M.uiRoot)) : -1, "BeginWidget not found");
    }

    // optional parts of the map (each one's absence is logged by the map and only that part is off)
    M.applyTypeFilterDirect = t.Function("fn.ApplyTypeFilterDirect", core, kApplyTypeFilterDirect);
    M.questCardCall = t.Function("fn.QuestCardCall", "questCard",
        "0F 57 C0 F2 0F 11 4D B0 0F 11 44 24 30 E8 ?? ?? ?? ?? 48 39 5D 88 0F 84", 13);
    M.getMarkerTitleText = t.Function("fn.GetMarkerTitleText", "names", kGetMarkerTitleText);
    M.locaIdToText = t.Function("fn.LocaIdToText", core, kLocaIdToText);
    M.checkWidgetButton = t.Function("fn.CheckWidgetButton", core, kCheckWidgetButton);
    M.centerMapOnPos = t.Function("fn.CenterMapOnPos", "recenter", kCenterMapOnPos);
    M.updateMapViewport = t.Function("fn.UpdateMapViewport", core, kUpdateMapViewport);
    M.dialogInit = t.Function("fn.DialogInit", core, kDialogInit);
    M.textDialog = FunctionHolding(t, "fn.TextDialog", core, kTextDialogBody);
    M.nineSlice = t.Function("fn.NineSlice", core, kNineSlice);
    M.drawInGameMapPulse = t.Function("fn.DrawInGameMapPulse", "minimap", kDrawInGameMapPulse);
    M.questById = t.Function("fn.QuestById", "quests", kQuestById);
    M.activeQuestForMarker = t.Function("fn.ActiveQuestForMarker", "quests", kActiveQuestForMarker);
    M.questByMarkerId = M.activeQuestForMarker ? t.CallTarget(M.activeQuestForMarker + 0x36) : nullptr;
    t.Derived("fn.QuestByMarkerId", "quests", RvaOf(t, M.questByMarkerId), M.activeQuestForMarker ? "no call at +0x36" : "signature not found");
    M.isLoreRumor = FunctionHolding(t, "fn.IsLoreRumorMarkerId", "rumors", kIsLoreRumorBody);
    M.resolveAssetSpec = t.Function("fn.ResolveAssetSpec", core, kResolveAssetSpec);
    M.drawImageSubUv = t.Function("fn.DrawImageSubUv", core, kDrawImageSubUv);
    M.drawWorldMapCanvas = t.Function("fn.DrawWorldMapCanvas", core, kDrawWorldMapCanvas);
    M.getUiDrawList = t.Function("fn.GetUiDrawList", core, kGetUiDrawList);
    M.pushClip = t.Function("fn.PushUiClipRect", core, kPushClip);
    M.popClip = t.Function("fn.PopUiClipRect", core, kPopClip);
    M.pushOpacity = t.Function("fn.PushUiOpacity", core, kPushOpacity);
    M.popOpacity = t.Function("fn.PopUiOpacity", core, kPopOpacity);
    M.fogColorSite = t.Function("fog.colorSite", "fog", kFogColorSite);
    M.fogAlphaSite = t.Function("fog.alphaSite", "fog", kFogAlphaSite);
    M.fogReveal = t.Function("fn.FogReveal", "fog", kFogReveal);

    // hooked behind their prologues
    M.worldMapInput = t.Function("fn.WorldMapInput", "input", kWorldMapInputTail, -kWorldMapInputPrologue);
    M.playStateUi = t.Function("fn.PlayStateUi", "minimap", kPlayStateUiTail, -kPlayStatePrologue);
    M.buildWorldMapPlayers = t.Function("fn.BuildWorldMapPlayers", "players", kBuildWorldMapPlayersTail, -kPlayersPrologue);
    M.drawMarkerIcon = t.Function("fn.DrawWorldMapMarkerIcon", "icons", kDrawMarkerIconTail, -kMarkerIconPrologue);
    M.rebuildPinLists = t.Function("fn.RebuildPinLists", "questPins", kRebuildPinListsTail, -kRebuildPinListsPrologue);
    M.drawPin = t.Function("fn.DrawPin", "questPins", kDrawPinTail, -kDrawPinPrologue);
    M.drawMarkerPlate = t.Function("fn.DrawWorldMapMarkerPlate", "names", kDrawMarkerPlateTail, -kMarkerPlatePrologue);

    // the marker menu
    {
        uint8_t* site = t.Function("menu.buildCall", "menu,dungeonEntry", kMenuBuildCall);
        M.menuBuild = site ? t.CallTarget(site + 3) : nullptr;
        t.Derived("fn.MarkerMenuBuild", "menu,dungeonEntry", RvaOf(t, M.menuBuild), site ? "no call there" : "signature not found");
        const int remove = ReadMenuRemoveAction(t, M.menuBuild);
        M.menuRemoveMarker = (t.Byte("menu.removeMarker", "menu", remove, M.menuBuild ? "no Remove Marker entry in the builder" : "no builder"));
        uint32_t count = 0;
        M.menuAddEntry = FindMenuAddEntry(t, M.menuBuild, count);
        t.Derived("fn.MenuAddEntry", "dungeonEntry", RvaOf(t, M.menuAddEntry), M.menuBuild ? "no list add called" : "no builder");
        M.menuEntryCount = t.Derived("menu.entryCount", "dungeonEntry", M.menuAddEntry ? int64_t(count) : -1, "no list add");
        M.menuEntrySize = t.Derived("menu.entrySize", "dungeonEntry", M.menuAddEntry ? int64_t(count / 16) : -1, "no list add");
        // the label's has-value byte: +0x1b in the 0x48-byte entry, +0x38 since the entry grew to 0x50 (12-01)
        M.menuLabelSet = t.Derived("menu.labelSet", "dungeonEntry",
                                   M.menuEntrySize == 0x48 ? 0x1b : M.menuEntrySize == 0x50 ? 0x38 : -1, "an entry layout not known");
    }
    M.menuMakeEntry = t.Function("fn.MenuMakeEntry", "dungeonEntry", kMenuMakeEntry);
    M.menuNoAction = uint8_t(t.Imm("menu.noAction", "dungeonEntry", kMenuMakeEntry, 12, 1, 0x40, 0xff));
    M.menuButton = t.Function("fn.MenuButton", "dungeonEntry", kMenuButton);
    M.menuWindow = t.Function("fn.MenuWindow", "dungeonEntry", kMenuWindow);
}

void ResolveCommands(layout::Table& t)
{
    M.dispatch = t.Function("fn.UiDispatch", "chat", kDispatchAfter, -13);
    Cases cases;
    const bool have = ReadCases(t, M.dispatch, cases);
    t.Derived("uicmd.cases", "chat", have ? int64_t(cases.bytes) - 1 : -1, "no dispatcher cases"); // command 0's byte-table entry (patch simulator)
    t.Derived("uicmd.casesLast", "chat", have ? int64_t(cases.last) + 1 : -1, "no dispatcher cases");
    t.Derived("uicmd.last", "chat", have ? int64_t(cases.last) : -1, M.dispatch ? "the dispatcher has another shape" : "no dispatcher");
    // send chat: "cmp byte [rdi + allowed], 0; jne; cmp byte [rdx + 1], 4" (text chat off: only type 4 goes)
    int chat = -1, hits = 0;
    if (have)
        for (uint32_t id = 1; id <= cases.last + 1; ++id)
            if (uint8_t* c = cases.Case(t, id); c && t.CountIn(c, layout::Table::PatternLength(kChatCase), kChatCase) == 1) chat = int(id), ++hits;
    if (hits != 1) chat = -1;
    M.cmdChat = (t.Byte("uicmd.chat", "chat", chat, have ? "no case or several cases send chat" : "no dispatcher cases"));
    // The map's other commands, each by its own case's code (one case only; 2026-12-07: they used to be taken at a
    // fixed distance below chat, which a patch renumbering one of them would have made wrong). Each shape matched one
    // case on 11-04, 12-01 and 12-03.
    auto byCase = [&](const char* name, const char* features, const char* shape) {
        int id = -1, n = 0;
        if (have)
            for (uint32_t k = 1; k <= cases.last + 1; ++k)
                if (uint8_t* c = cases.Case(t, k); c && t.CountIn(c, layout::Table::PatternLength(shape), shape) == 1) id = int(k), ++n;
        return t.Byte(name, features, n == 1 ? id : -1, have ? "no case or several cases have its code" : "no dispatcher cases");
    };
    M.altarGroups=t.Code1("altar.groups","altarMenu","4D 8B B5 ?? ?? ?? ?? 48 69 F0 C8 0B 00 00 49 8B 54 36 30",3,4,0x10000,0x900000);
    M.altarPermissions=t.Code1("altar.permissions","altarMenu","F6 86 ?? ?? ?? ?? 10 0F 84 ?? ?? ?? ?? 33 D2 48 8D 8D 10 01 00 00 E8",2,4,1,0x10000);
    // Rename Altar: the game's rename window (its start: "no entity: return false") and the World Map's one call of the
    // custom pin name editor (map state +0xf8 == 4). Both one match on 12-01, 12-03, 12-09 and 12-15.
    M.altarRename=t.Function("fn.RenameDialog","altarMenu","48 89 5C 24 18 48 89 74 24 20 55 48 8D AC 24 ?? ?? FF FF 48 81 EC ?? ?? 00 00 49 8B F0 8B DA 85 D2 75 07 32 C0 E9 ?? ?? 00 00");
    M.pinEditorCall=t.Function("map.pinEditorCall","altarMenu","80 BE F8 00 00 00 04 0F 10 B6 E0 00 00 00 75 ?? 49 8B D6 0F 29 74 24 ?? 48 8D 4C 24 ?? E8",29);
    M.altarNameLimit=t.Code1("altar.nameLimit","altarMenu","44 38 B7 ?? ?? 00 00 74 ?? 0F B7 97 ?? ?? 00 00 48 8B 05 ?? ?? ?? ?? 48 89 95 ?? ?? 00 00 48 8B 88 C8 00 00 00",3,4,1,0x10000);
    // Native FlameAltarEvent cases. Verify both the reflected event ID and
    // the action byte before exposing any world-changing menu command.
    int ids[2]={-1,-1};
    const auto& src=t.Src();
    auto matches=[&](uint8_t* p,const char* pattern) {
        return p && p>=src.base && p<src.base+src.size-64 &&
            t.CountIn(p,layout::Table::PatternLength(pattern),pattern)==1;
    };
    auto relative=[&](uint8_t* p) {
        int32_t disp=0;
        src.read(p,&disp,4);
        return p+4+disp;
    };
    if(have) for(uint32_t i=1;i<=cases.last+1;++i) {
        auto c=cases.Case(t,i);
        if(!matches(c,"48 8B 8F ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 8B D8 48 85 C0 0F 84 ?? ?? ?? ?? E9")) continue;
        auto ctor=t.CallTarget(c+7);
        if(!matches(ctor,"48 83 EC 28 E8 ?? ?? ?? ?? 44 0F B7 0D ?? ?? ?? ?? 41 B8 18 00 00 00 8B 15")) continue;
        auto hash=relative(ctor+25);
        if(hash<src.base || hash>src.base+src.size-4) continue;
        uint32_t type=0; src.read(hash,&type,4);
        auto fill=relative(c+25);
        if(type!=0xed90974au || !matches(fill,"48 8D 8F ?? ?? ?? ?? E8 ?? ?? ?? ?? 89 43 08 8B 4E 04 89 4B 0C C6 43 10")) continue;
        uint8_t action=0; src.read(fill+24,&action,1);
        if(action<2) ids[action]=ids[action]==-1?int(i):-2;
    }
    M.cmdAbandon=t.Byte("altar.abandon","altarMenu",ids[0],"no unique Abandon case");
    M.cmdReclaim=t.Byte("altar.reclaim","altarMenu",ids[1],"no unique Reclaim case");
    // waypoint and ping: a UI event of 0x30 / 0x28 bytes, its position copied from the command
    M.cmdWaypoint = byCase("uicmd.waypoint", "waypoint",
        "48 8B 8F ?? ?? ?? ?? E8 ?? ?? ?? ?? 44 0F B7 0D ?? ?? ?? ?? 41 B8 30 00 00 00 8B 15 ?? ?? ?? ?? 48 8B C8 E8 ?? ?? ?? ?? 48 8B D8 48 85 C0 0F 84 ?? ?? ?? ?? 0F 10 46 08 0F 11 40 10");
    M.cmdPing = byCase("uicmd.ping", "pingsOn",
        "48 8B 8F ?? ?? ?? ?? E8 ?? ?? ?? ?? 44 0F B7 0D ?? ?? ?? ?? 41 B8 28 00 00 00 8B 15 ?? ?? ?? ?? 48 8B C8 E8 ?? ?? ?? ?? 48 8B D8 48 85 C0 0F 84 ?? ?? ?? ?? 0F 10 46 08 0F 11 40 10");
    // custom pin: the marker store, then "cmp byte [rsi+28h], 0" (add or remove)
    M.cmdCustomPin = byCase("uicmd.customPin", "map",
        "48 8B 8F ?? ?? ?? ?? 48 85 C9 0F 84 ?? ?? ?? ?? E8 ?? ?? ?? ?? 4C 8B D0 48 85 C0 0F 84 ?? ?? ?? ?? 80 7E 28 00");
    // type filter: the marker store, then SetTypeFilter(store, [rsi+4], byte [rsi+8])
    M.cmdSetTypeFilter = byCase("uicmd.setTypeFilter", "map",
        "48 8B 8F ?? ?? ?? ?? 48 85 C9 0F 84 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 85 C0 0F 84 ?? ?? ?? ?? 44 0F B6 46 08 48 8B C8 8B 56 04 E8");
    // SetTypeFilter enqueues its command id ("lea eax, [rdx+0Ch]; mov byte [rsi], id; mov [rdi+40h], eax"): five other
    // senders share its code byte for byte, so the id tells them apart
    if (M.cmdSetTypeFilter) {
        char pattern[64];
        snprintf(pattern, sizeof(pattern), "8D 42 0C C6 06 %02X 89 47 40", M.cmdSetTypeFilter);
        uint8_t* mid = Site(t, pattern);
        M.setTypeFilter = mid ? t.FunctionOf(mid) : nullptr;
        t.Derived("fn.SetTypeFilter", "map", RvaOf(t, M.setTypeFilter), mid ? "no function entry" : "its command's sender not found");
    } else {
        t.Derived("fn.SetTypeFilter", "map", -1, "no command id");
    }
    M.chatAppend = t.Function("fn.ChatAppend", "chat", kChatAppend);
    M.chatAllowed = t.Code1("chat.allowed", "sharedPins", kChatAllowed, 2, 4, 1, 0x800000);
    M.pinAdd = t.Function("fn.PinAdd", "sharedPins", kPinAdd);
    M.pinRemove = t.Function("fn.PinRemove", "sharedPins", kPinRemove);
}

void ResolveFields(layout::Table& t)
{
    // the UI client's marker arrays (24-byte array headers: +0 data, +8 count)
    M.markerArrays[0] = t.Code("uiClient.markers.quests", "map", kMarkers0a, 2, kMarkers0b, 2, 0x10000, 0x1000000);
    M.markerArrays[1] = t.Code("uiClient.markers.customPins", "map", kMarkers1a, 2, kMarkers1b, 2, 0x10000, 0x1000000);
    M.markerArrays[2] = t.Code("uiClient.markers.halls", "map", kMarkers2a, 2, kMarkers2b, 2, 0x10000, 0x1000000);
    M.markerArrays[3] = t.Code("uiClient.markers.graves", "map", kMarkers3a, 2, kMarkers3b, 2, 0x10000, 0x1000000);
    M.markerCount0 = t.Code("uiClient.markers.count", "map", kMarkerCountA, 2, kMarkerCountB, 2, 0x10000, 0x1000000);
    t.Check("uiClient.markers.count", M.markerCount0 == M.markerArrays[0] + 8, "not right after the first array's data");
    M.markerVersion = t.Code1("uiClient.markers.version", "map", kMarkerVersion, 2, 4, 0x10000, 0x1000000);
    M.filterEntries = t.Code("uiClient.filters", "map", kFilterA, 2, kFilterB, 2, 0x10000, 0x1000000);
    M.filterCount = t.Code("uiClient.filterCount", "map", kFilterCountA, 3, kFilterCountB, 3, 0x10000, 0x1000000);
    M.playerList = t.Code("uiClient.players", "players", kPlayersA, 2, kPlayersB, 2, 0x10000, 0x1000000);
    M.playerCount = t.Code("uiClient.playerCount", "players", kPlayerCountA, 2, kPlayerCountB, 2, 0x10000, 0x1000000);
    t.Check("uiClient.playerCount", M.playerCount == M.playerList + 8, "not right after the player list");
    M.rumorSwapOff = t.Code("uiClient.rumorSwapOff", "rumors", kRumorSwapA, 2, kRumorSwapB, 2, 0x10000, 0x1000000);
    M.questManager = t.Code("uiClient.questManager", "quests", kQuestMgrA, 2, kQuestMgrB, 2, 0x10000, 0x1000000);
    M.trackedQuest = t.Code("uiClient.trackedQuest", "quests", kTrackedA, 2, kTrackedB, 2, 0x10000, 0x1000000);
    M.loreGroups = t.Code("uiClient.lore", "rumors", kLoreA, 2, kLoreB, 2, 0x10000, 0x1000000);
    M.loreCount = t.Code("uiClient.loreCount", "rumors", kLoreCountA, 2, kLoreCountB, 2, 0x10000, 0x1000000);
    M.loreEntryCount = t.Code("lore.entryCount", "rumors", kLoreEntriesA, 2, kLoreEntriesB, 2, 0x100, 0x10000);
    t.Fixed("lore.layout", "rumors", 0x22f00, "lore groups 0x22f00 bytes (items +0x18, count +0x20), items 0x1748, entries 0xb8 "
                                              "(also checked by IsLoreRumorMarkerId's own signature)");
    {
        const uint64_t g = t.Code("client.daytime", "time", kDaytimeA, 2, kDaytimeB, 2, 0x10000, 0x1000000);
        M.daytime = t.Derived("uiClient.daytime", "time", g > 0x1f0 ? int64_t(g - 0x1f0) : -1, "not found");
        const uint64_t w = t.Code1("client.weather", "weatherOn", kWeather, 2, 4, 0x10000, 0x1000000);
        M.weather = t.Derived("uiClient.weather", "weatherOn", w > 0x1f0 ? int64_t(w - 0x1f0) : -1, "not found");
    }
    M.nearFar = t.Code("uiClient.near", "clip", kNearA, 2, kNearB, 2, 0x10000, 0x1000000);
    const uint64_t farAt = t.Code("uiClient.far", "clip", kFarA, 2, kFarB, 2, 0x10000, 0x1000000);
    t.Check("uiClient.far", M.nearFar && farAt == M.nearFar + 4, "near and far are not side by side");
    {
        const uint64_t w = t.Code("client.world", "map", kWorld1, 2, kWorld2, 2, 0x10000, 0x1000000);
        M.clientWorld = t.Derived("uiClient.world", "map", w > 0x1f0 ? int64_t(w - 0x1f0) : -1, "not found");
    }
    M.worldPlayerPos = t.Code("world.playerPos", "map", kPos1, 2, kPos2, 2, 0x100, 0x100000);
    // the UI client's local player id and, 0x20 after it, its float position (the World Map's own read: "cmp byte [rbx +
    // flag], 0; je; mov ecx, [rbx + id]; call lookup")
    M.uiPlayerId = t.Code1("uiClient.playerId", "map", kPlayerId, 15, 1, 0x10, 0x80);
    M.uiPlayerFloatPos = t.Derived("uiClient.playerFloatPos", "map", M.uiPlayerId ? int64_t(M.uiPlayerId + 0x20) : -1, "no player id");
    t.Fixed("world.explored", "map", 0x3e60, "the client world's explored map and \"my client\" pointers: found in the running game "
                                             "within 0x100 of these (ClientWorldShift)");

    // the UI state
    M.waypointSlot = t.Code("uiState.waypoint", "waypoint", kWaypointA, 2, kWaypointB, 2, 0x1000, 0x100000);
    M.uiPlayerPos = t.Code("uiState.playerPos", "map", kUiPosA, 2, kUiPosB, 2, 0x1000, 0x100000);
    M.uiPlayerPos2 = t.Code("uiState.playerPosZ", "map", kUiPos2A, 2, kUiPos2B, 2, 0x1000, 0x100000);
    t.Check("uiState.playerPosZ", M.uiPlayerPos2 == M.uiPlayerPos + 0x10, "x and z are not 0x10 apart");
    M.recenterFlag = t.Code("uiState.recenter", "recenter", kRecenterA, 2, kRecenterB, 2, 0x1000, 0x100000);
    M.recenterTarget = t.Code("uiState.recenterTarget", "recenter", kRecenterTargetA, 2, kRecenterTargetB, 2, 0x1000, 0x100000);
    M.pings = t.Code1("uiState.pings", "pingsOn", kPings, 2, 4, 0x1000, 0x100000);
    M.pingCount = t.Code("uiState.pingCount", "pingsOn", kPingCountA, 2, kPingCountB, 2, 0x1000, 0x100000);
    t.Check("uiState.pingCount", M.pings && M.pingCount == M.pings + 16 * 0xa0, "not after 16 pings of 0xa0");
    M.actionBar = t.Code("uiState.actionBar", "hud", kBarA, 10, kBarB, 10, 0x1000, 0x100000);
    M.settingsValid = t.Code("uiState.settingsValid", "hud", kBarA, 3, kBarB, 3, 0x1000, 0x100000);
    M.textEdit = t.Code("uiState.textEdit", "typing", kTextEditA, 2, kTextEditB, 2, 0x1000, 0x100000);
    M.hintCount = t.Code("uiState.hintCount", "hints", kHintCountA, 2, kHintCountB, 2, 0x20000, 0x60000);
    M.bindings = t.Code("ui.bindings", "hints", kBindingsA, 2, kBindingsB, 2, 0x1000, 0x100000);
    M.hintEntrySize = t.Imm("hint.entrySize", "hints", kHintStep, 6, 1, 0x40, 0x80);
    t.Check("hint.entrySize", M.hintEntrySize % 8 == 0, "not a multiple of 8");
    M.hintBar = t.Function("fn.HintBar", "hints", kHintBar);
    M.hintEntry = FunctionHolding(t, "fn.HintEntry", "hints", kHintEntryBody);
    t.Fixed("hint.record", "hints", 0xc4, "an action's binding record (0xc4 bytes)");

    // the graphics device
    M.graphicsFrame = t.Code("graphics.frame", "hd", kFrameA, 2, kFrameB, 2, 0x100, 0x1000);
    M.graphicsUploadPool = t.Code("graphics.uploadPool", "hd", kUploadPoolA, 2, kUploadPoolB, 2, 0x100, 0x1000);

    // Save2's knowledge
    {
        uint8_t* store = t.Function("save2.store", "knowledge", kSave2Store);
        M.save2Store = store;
    }
    M.save2Own = t.Code("save2.own", "knowledge", kOwnA, 2, kOwnB, 2, 0x1000, 0x1000000);
    M.save2Slot = t.Code1("save2.slot0", "knowledge", kSlot, 2, 4, 0x1000, 0x1000000);
    M.save2Replica = t.Code("save2.replica", "knowledge", kReplicaA, 2, kReplicaB, 2, 0x1000, 0x1000000);
    // the allocator Save2 keeps (only compared against the block's: a wrong place leaves notes untracked, nothing worse)
    M.save2Allocator = t.Fixed("save2.allocator", "knowledge", 0x70a30, "Save2's allocator, compared with the static block's: no "
                                                                         "code site reads it; a wrong place only leaves notes untracked");

    M.textureHeap = t.Function("heap.config", "heap", kTextureHeap);
}

// Where the jump at fn + at leads (opcode bytes, then rel32), or null outside the exe.
uint8_t* JumpTarget(layout::Table& t, uint8_t* fn, size_t at, size_t opcode)
{
    if (!fn) return nullptr;
    int32_t rel = 0;
    t.Src().read(fn + at + opcode, &rel, 4);
    uint8_t* const to = fn + at + opcode + 4 + rel;
    return to >= t.Src().base && to < t.Src().base + t.Src().size ? to : nullptr;
}

// The weather clock's offsets (weather_clock.h), read from the three game functions that use them: the weather at a place
// (WeatherAt), where a layer is at a time (WeatherAt calls it), and a layer's new place handed to the renderer. All of
// them had the same bytes in the five game builds of 2026-11-04 to 2026-12-15, but for renderer -> scene (0x98, then 0xa0).
void ResolveWeatherClock(layout::Table& t)
{
    const char* const f = "weatherOn";
    auto& w = M.wx;
    uint8_t* const at = M.weatherAt;
    w.handleCount = t.At("weather.handleCount", f, at, 0xe3, "49 39 B4 24 ?? ?? ?? ??", 4);
    w.handles = t.At("weather.handles", f, at, 0xf1, "49 8B 84 24 ?? ?? ?? ??", 4);
    w.shift = t.At("weather.shift", f, at, 0x114, "49 8B 4C 24 ?? 41 0F B7 D0", 4, 1);
    w.mask = t.At("weather.mask", f, at, 0x11f, "49 23 54 24 ?? 48 D3 E8", 4, 1);
    w.pageCount = t.At("weather.pageCount", f, at, 0x127, "49 3B 44 24 ??", 4, 1);
    w.pages = t.At("weather.pages", f, at, 0x133, "4D 8B 4C 24 ?? 48 C1 E0 06", 4, 1);
    t.At("weather.layerSlots", f, at, 0x148, "48 8D 0C 92 41 C1 E8 10 48 C1 E1 ?? 4A 03 4C 08 08", 11, 1, 4, 4); // x5, x16: 0x50 apart

    uint8_t* const placeAt = at ? t.CallTarget(at + 0x2f1) : nullptr;
    w.startTime = t.At("weather.layer.startTime", f, placeAt, 0x9, "48 8B 42 ?? 49 B9 FF FF FF FF FF FF FF 7F", 3, 1);
    w.speed = t.At("weather.layer.speed", f, placeAt, 0x7a, "F3 44 0F 10 4A ??", 5, 1);
    w.startX = t.At("weather.layer.startX", f, placeAt, 0x80, "0F 10 7A ??", 3, 1);
    w.startZ = t.At("weather.layer.startZ", f, placeAt, 0x96, "F2 0F 10 42 ??", 4, 1);

    w.drawn = t.Code1("weather.layer.drawn", f, kWeatherMove, 2, 1);
    w.renderer = t.Code1("weather.renderer", f, kWeatherMove, 11, 4, 8, 0x4000);
    uint8_t* const move = t.Src().find ? t.Src().find(kWeatherMove) : nullptr;
    uint8_t* const toScene = move ? t.CallTarget(move + 15) : nullptr; // "mov rcx,[renderer+scene]; jmp"
    w.scene = t.At("weather.scene", f, toScene, 0, "48 8B 89 ?? ?? ?? ?? E9", 3, 4, 8, 0x4000);
    uint8_t* const toLayers = JumpTarget(t, toScene, 7, 1);            // "mov rcx,[scene+layers]; test; jne"
    w.drawnLayers = t.At("weather.drawn.layers", f, toLayers, 0, "48 8B 89 ?? ?? ?? ?? 48 85 C9 0F 85", 3, 4, 8, 0x10000);
    uint8_t* const set = JumpTarget(t, toLayers, 10, 2);
    w.drawnShift = t.At("weather.drawn.shift", f, set, 0x7, "48 8B 49 ?? 44 0F B7 CA", 3, 1);
    w.drawnMask = t.At("weather.drawn.mask", f, set, 0x15, "49 8B 8B ?? ?? ?? ?? 49 23 C9", 3);
    w.drawnPageCount = t.At("weather.drawn.pageCount", f, set, 0x1f, "4D 3B 53 ??", 3, 1);
    w.drawnPages = t.At("weather.drawn.pages", f, set, 0x25, "49 8B 43 ?? 49 C1 E2 06", 3, 1);
    w.drawnStride = t.At("weather.drawn.stride", f, set, 0x39, "48 6B C9 ?? C1 EA 10", 3, 1);
    w.drawnData = t.At("weather.drawn.data", f, set, 0x50, "49 8D 41 ?? 4D 85 C9", 3, 1);
    w.drawnPlace = t.At("weather.drawn.place", f, set, 0x60, "41 0F 10 00 0F 11 41 ??", 7, 1);
}

void ResolveBundle(layout::Table& t)
{
    const char* B = "keen::FbUiBundle";
    M.primitives = t.Field("bundle.primitives", "images", B, "primitives");
    M.circle = t.Field("bundle.circle", "images", B, "primitives.circle");
    M.circleOutline = t.Field("bundle.circleOutline", "images", B, "primitives.circleOutline");
    M.softGlow = t.Field("bundle.circleSoftGlow", "images", B, "primitives.circleSoftGlow");
    M.attentionColor = t.Field("bundle.attentionColor", "images", B, "globalColors.attentionColor");
    M.checkmark = t.Field("bundle.completed", "images", B, "menu.map.markerIcons.completed");
    M.playerPing = t.Field("bundle.playerPing", "images", B, "menu.map.markerIcons.playerPing");
    M.compassPlayer = t.Field("bundle.compassPlayer", "images", B, "hud.compass.player");
    M.findStar = t.Field("bundle.star5", "images", B, "icons.genericIcons.star5");
    M.edgeBorder = t.Field("bundle.frameInnerGradient", "images", B, "menu.map.frameInnerGradientNominalSize");
    M.edgeStrip = t.Field("bundle.outerCorner", "images", B, "menu.map.outerCornerNominalSize");
    M.boxInnerGlow = t.Field("bundle.boxInnerGlow", "images", B, "primitives.boxInnerGlow");
    M.glowBoxSmall = t.Field("bundle.glowBoxSmall", "images", B, "primitives.glowBoxSmall");
    M.roundedBox = t.Field("bundle.roundedBoxSmall", "images", B, "primitives.roundedBoxSmall");
    M.namedStyles = t.Field("bundle.namedStyles", "images", B, "namedStyles");
    M.locationNameStyle = t.Field("bundle.locationName", "images", B, "namedStyles.map.locationName");
    M.tooltipStyle = t.Field("bundle.mapTooltip", "images", B, "namedStyles.map.tooltip");
    M.fontLarge = t.Field("bundle.fontLarge", "images", B, "fontSizes.large");
}

// A value read from two code sites that must agree, width bytes each (Table::Code reads 4).
uint64_t Pair(layout::Table& t, const char* name, const char* features, const char* p1, int i1, const char* p2, int i2, int width, uint64_t lo, uint64_t hi)
{
    uint8_t* const at[2] = {Site(t, p1), Site(t, p2)};
    const int index[2] = {i1, i2};
    uint64_t v[2] = {};
    std::vector<uint32_t> sites;
    for (int k = 0; k < 2; ++k) {
        if (!at[k]) continue;
        t.Src().read(at[k] + index[k], &v[k], size_t(width));
        sites.push_back(uint32_t(at[k] + index[k] - t.Src().base));
    }
    const char* why = sites.size() < 2 ? "a code site was not found" : v[0] != v[1] ? "code sites disagree" : v[0] < lo || v[0] > hi ? "out of range" : "";
    const uint64_t value = t.Derived(name, features, *why ? -1 : int64_t(v[0]), why);
    t.Sites(name, sites, uint8_t(width));
    return value;
}

void ResolveTombstone(layout::Table& t)
{
    const char* const F = "tombstones";
    M.vfxManager = t.Code("renderer.vfx", F, kVfxOfRenderer, 10, kVfxOfRendererB, 3, 0x100, 0x4000);
    M.vfxSystem = Pair(t, "vfx.system", F, kVfxStart, 27, kVfxCreate, 24, 1, 8, 0x7f);
    M.vfxEntries = Pair(t, "vfx.entries", F, kVfxCreateEntry, 15, kVfxMove, 39, 1, 8, 0x7f);
    M.vfxCount = t.Code1("vfx.count", F, kVfxMove, 25, 1, 8, 0x7f);
    t.Check("vfx.count", M.vfxCount == M.vfxEntries + 8, "not right after the entries");
    M.vfxHandle = Pair(t, "vfx.entry.handle", F, kVfxCreateEntry, 18, kVfxMove, 48, 1, 4, 0x7f);
    M.vfxSeed = Pair(t, "vfx.entry.seed", F, kVfxStart, 59, kVfxCreateSeed, 10, 1, 8, 0x7f);
    M.vfxTransform = Pair(t, "vfx.entry.transform", F, kVfxCreateSeed, 17, kVfxMove, 62, 1, 8, 0x7f);
    M.vfxEffect = Pair(t, "vfx.entry.effect", F, kVfxStart, 9, kVfxCreateEffect, 2, 1, 8, 0x7f);
    M.vfxRecords = t.Code("vfx.records", F, kVfxStart, 76, kVfxCreateEffect, 10, 0x100, 0x10000);
    M.vfxResource = Pair(t, "vfx.record.resource", F, kVfxStart, 90, kVfxCreateEffect, 26, 1, 8, 0x7f);
    // the turn: the same generator, started the same way
    uint8_t* const start = t.Function("fn.VfxStart", F, kVfxStart);
    uint8_t* const seed = start ? t.CallTarget(start + kVfxStartCall) : nullptr;
    const bool known = seed && t.CountIn(seed, layout::Table::PatternLength(kVfxSeed), kVfxSeed) == 1;
    t.Derived("fn.VfxSeed", F, known ? RvaOf(t, seed) : -1, seed ? "another generator" : "no call there");
    t.Function("fn.VfxDraw", F, kVfxDraw);
    // the effect resource, by name
    const char* const R = "keen::VfxResource";
    const char* const P = "keen::VfxParticleResource";
    const char* const D = "keen::VfxModelPatchPoint";
    M.stone.particles = uint32_t(t.Field("vfxResource.particles", F, R, "particles"));
    M.stone.springs = uint32_t(t.Field("vfxResource.springs", F, R, "springs"));
    M.stone.data = uint32_t(t.Field("vfxResource.gpuResourceData", F, R, "gpuResourceData"));
    M.stone.models = uint32_t(t.Field("vfxResource.models", F, R, "models"));
    M.stone.particleSize = uint32_t(t.Size("vfxParticle.size", F, P));
    M.stone.depth = uint32_t(t.Field("vfxParticle.depth", F, P, "depth"));
    M.stone.evaluate = uint32_t(t.Field("vfxParticle.evaluate", F, P, "evaluateParametersGpuResourceDataRange"));
    M.stone.modelSize = uint32_t(t.Size("vfxModel.size", F, D));
    M.stone.modelPatch = uint32_t(t.Field("vfxModel.patchPoint", F, D, "patchPoint"));
    M.stone.modelId = uint32_t(t.Field("vfxModel.model", F, D, "model"));
}

void ResolveParts(layout::Table& t)
{
    M.waterViewInit = t.Function("fn.ViewInit", "water", kWaterViewInit);
    M.glowNext = t.Function("fn.ComponentNext", "glow", kGlowNext);
    M.glowSetter = t.Function("fn.SetHighlight", "glow", kGlowSetter);
    M.glowInstance = t.Function("fn.RenderInstance", "glow", kGlowInstance);
    M.glowEntityComponent = t.Function("fn.GetEntityComponent", "glow", kGlowEntityComponent);
    M.glowCreate = t.Function("fn.RenderInstanceCreate", "glow", kGlowCreate);
    M.glowTransform = t.Function("fn.RenderInstanceTransform", "glow", kGlowTransform);
    M.glowDelete = t.Function("fn.RenderInstanceDelete", "glow", kGlowDelete);
    M.glowBind = t.Function("fn.RenderInstanceBind", "glow", kGlowBind);
    M.glowUpload = t.Function("fn.RenderUpload", "glow", kGlowUpload);
    M.glowStage = t.Function("glow.stageCall", "glow", kGlowStage);
    t.Check("glow.stageCall", M.glowStage && M.glowUpload && t.CallTarget(M.glowStage + 3) == M.glowUpload, "the staging call goes elsewhere");
    M.glowPalette = t.Function("glow.paletteCall", "glow", kGlowPalette);
    static const char* const kFightNames[2] = {"glow.fight0", "glow.fight1"};
    static const char* const kAlertNames[2] = {"glow.alert0", "glow.alert1"};
    for (int k = 0; k < 2; ++k) {
        M.glowFight[k] = t.Function(kFightNames[k], "glow", kGlowFight[k]);
        M.glowAlert[k] = t.Function(kAlertNames[k], "glow", kGlowAlert[k]);
    }

    ResolveTombstone(t);

    // dungeon map panning: one of the clamp's two shapes
    M.panClampOld = Site(t, kPanClampOld);
    M.panClampBlock = Site(t, kPanClampBlock);
    t.Derived("pan.clamp", "hallPan", RvaOf(t, M.panClampBlock ? M.panClampBlock : M.panClampOld), "neither clamp shape found");
    M.panCanvas = t.Function("pan.canvasClamp", "deskPan", kPanCanvas);
    M.panTerrain = t.Function("pan.terrainCall", "hallPan", kPanTerrain);
    t.Fixed("pan.canvas", "hallPan", 0x1c8, "the World Map canvas: bounds +0x1c8 (old clamp shape only), position +0x20/+0x24");

    M.shaderMaker = t.Function("fn.ShaderMakerC", "shader", kShaderMaker);
    M.shaderMakerA = Site(t, kShaderMakerA); // dev: the brick shader (not part of a feature)
    M.weatherAt = t.Function("fn.WeatherAt", "weatherOn", kWeatherAt);
    ResolveWeatherClock(t);
    M.worldTerrain = t.Code("world.terrain", "liveRay", kWorldTerrainA, 3, kWorldTerrainB, 3, 0x100000, 0x2000000);
    if (auto* player=t.Function("fn.AimPlayerSystem","objectRay",kAimPlayerPattern)) {
        uint8_t* site=nullptr;
        const int n=t.CountIn(player,0x400,"48 8B B5 ?? ?? 00 00 4C 8B 75 18 8B 18 48 85 C9",&site);
        if (n==1 && player[53]==0xe8) {
            uint32_t offset=0;
            std::memcpy(&offset,site+3,sizeof(offset));
            if (offset>=0x100 && offset<=0x1000) {
                M.playerPhysics=offset+0x10;
                M.playerFirst=player+53;
            }
        }
    }
    M.objectRay = t.Function("fn.PhysicsRay", "objectRay", kObjectRay);
    M.terrainRay = t.Function("fn.TerrainRay", "liveRay", kTerrainRay);

    // map_natives_table.h: the HD pool and the ore surfaces (functions, or a call followed to its function)
    size_t i = 0;
    auto native = [&](const char* name, const char* signature, int offset, int follow) {
        const char* feature = strncmp(name, "hd_", 3) == 0 ? "hd" : "ore";
        uint8_t* at = t.Function(name, feature, signature, offset);
        if (follow) {
            uint8_t* target = at ? t.CallTarget(at) : nullptr;
            t.Derived((std::string(name) + ".target").c_str(), feature, RvaOf(t, target), at ? "no call there" : "signature not found");
            at = target;
        }
        M.natives[i++] = at;
    };
#define MAP_LAYOUT_NATIVE(name, signature, offset, follow, key) native(#name, signature, offset, follow);
    MAP_NATIVE_TABLE(MAP_LAYOUT_NATIVE)
#undef MAP_LAYOUT_NATIVE
    t.Fixed("ore.mesher", "ore", 0x390, "the mesher's owner +0x390/+0x398/+0x3c8 and upscaler state +0xf38/+0x140/+0x180 (unchanged "
                                        "11-04 to 12-03); the node stride is read from MarkDirty at install");
}

// The byte patches (patches.h): each site by its signature with the game's own bytes in the patched range. main.cpp
// finds them itself in the running code (patched or not, and the older patch shapes); here they are checked against
// the build.
void ResolvePatches(layout::Table& t)
{
    for (const auto& spec : unlock_map_markers::kPatchSites) {
        std::string pattern;
        for (size_t i = 0; i < spec.signatureSize; ++i) {
            const bool patched = i >= spec.patchOffset && i < spec.patchOffset + spec.patchSize;
            char hex[4];
            snprintf(hex, sizeof(hex), "%02X ", patched ? spec.originalBytes[i - spec.patchOffset] : spec.signature[i]);
            pattern += hex;
        }
        pattern.pop_back();
        t.Function((std::string("patch.") + spec.name).c_str(), "reveal", pattern.c_str(), int(spec.patchOffset));
    }
}

void Finish(layout::Table& t)
{
    M.map = t.On("map");
    M.reveal = t.On("reveal");
    M.input = t.On("input");
    M.minimap = t.On("minimap");
    M.players = t.On("players");
    M.icons = t.On("icons");
    M.questPins = t.On("questPins");
    M.names = t.On("names");
    M.chat = t.On("chat");
    t.Requires("sharedPins", "chat");
    M.sharedPins = t.On("sharedPins");
    M.water = t.On("water");
    M.glow = t.On("glow");
    t.Requires("tombstones", "glow");
    M.tombstones = t.On("tombstones");
    M.hints = t.On("hints");
    M.hallPan = t.On("hallPan");
    M.deskPan = t.On("deskPan");
    M.ore = t.On("ore");
    M.shader = t.On("shader");
    M.fog = t.On("fog");
    M.menu = t.On("menu");
    M.dungeonEntry = t.On("dungeonEntry");
    M.hd = t.On("hd");
    M.knowledge = t.On("knowledge");
    M.time = t.On("time");
    M.weatherOn = t.On("weatherOn");
    M.quests = t.On("quests");
    M.rumors = t.On("rumors");
    M.pingsOn = t.On("pingsOn");
    t.Requires("waypoint", "chat");
    M.waypoint = t.On("waypoint");
    M.recenter = t.On("recenter");
    M.hud = t.On("hud");
    M.typing = t.On("typing");
    M.clip = t.On("clip");
    M.heap = t.On("heap");
    M.images = t.On("images");
    M.liveRay = t.On("liveRay");
}

} // namespace

void Resolve(layout::Table& t)
{
    M = Layout{};
    t.Declare("map", "the map key panel, its filters and the World Map's markers");
    t.Declare("reveal", "hidden markers shown (the byte patches)");
    t.Declare("input", "the map's keys on the World Map");
    t.Declare("minimap", "the minimap");
    t.Declare("players", "other players on the map");
    t.Declare("icons", "the map's own marker icons (chests, pins)");
    t.Declare("questPins", "places moved aside from quest pins");
    t.Declare("names", "marker names and hidden markers' names");
    t.Declare("chat", "looted chests shared through the hidden chat channel");
    t.Declare("sharedPins", "custom pins shared with other players");
    t.Declare("water", "wells and barrels players build");
    t.Declare("glow", "G G: chests and creatures outlined");
    t.Declare("tombstones", "G G: your tombstones' stones lit (their icons show without it)");
    t.Declare("hints", "the map's key hints in the game's hint bar");
    t.Declare("hallPan", "the dungeon map held to its hall, the Map Desk's panning");
    t.Declare("deskPan", "the Map Desk's map panned past the canvas edge");
    t.Declare("ore", "ore surfaces in the world");
    t.Declare("shader", "the turned minimap's contour lines");
    t.Declare("fog", "fog color and the fog cleared round you");
    t.Declare("menu", "chest pins without Remove Marker");
    t.Declare("dungeonEntry", "\"Dungeon Map\" in a dungeon pin's menu");
    t.Declare("hd", "reusable GPU images (sharp hall maps)");
    t.Declare("knowledge", "read lore notes and defeated bosses");
    t.Declare("time", "the time of day (looted chest respawns)");
    t.Declare("weatherOn", "the weather on the minimap");
    t.Declare("quests", "quest pins and the tracked quest's edge arrow");
    t.Declare("rumors", "rumors and their lore entries");
    t.Declare("pingsOn", "other players' pings on the minimap");
    t.Declare("waypoint", "the waypoint (set, cleared, shown)");
    t.Declare("recenter", "centering the World Map on a spot");
    t.Declare("hud", "the game's Hide HUD and brightness settings");
    t.Declare("typing", "the map's keys off while a text field is typed in");
    t.Declare("clip", "the far view distance on the 3D map");
    t.Declare("heap", "a larger texture heap for the World Map's tiles");
    t.Declare("images", "the game's images and text styles by name");
    t.Declare("objectRay", "Aim Ping on solid objects");
    t.Declare("liveRay", "the live view's ground marker");
    ResolveUi(t);
    ResolveCommands(t);
    ResolveFields(t);
    ResolveBundle(t);
    ResolveParts(t);
    ResolvePatches(t);
    Finish(t);
}

} // namespace map_layout
