#pragma once
// The mod's own text in every language Enshrouded supports. The language follows the one the game shows its
// own text in (its Language setting, or Steam's game language), or Language= in minimap_config.ini [General]
// (auto, english, german, ...).
// Marker and region names that come from the game are already in the game's language.

#include <cstddef>
#include <cstdint>
#include <string>

namespace umm_lang {

enum class Lang : int {
    English, German, French, Italian, Spanish, Brazilian, Polish, Russian, Ukrainian, Turkish,
    Japanese, Korean, SChinese, TChinese, Thai,
    Count
};

enum class Str : int {
    MapKeyTitle, Find, FindTitle, Cancel, ShowAll, HideAll,
    Fog, FogExplored, FogHybrid, FogRevealAll, On, Off,
    CatFastTravel, CatShroud, CatWorld, CatQuests, CatCustomPins,
    AncientSpire, FlameAltarHome, FlameSanctum, NightSanctum, GemForge, AncientObelisk, WaterSource,
    FastTravelPoint, ElixirWell, CatacombsTomb, AncientVault, ShroudLair, HollowHalls, HiddenTomb,
    GoldChest, SilverChest, TownSettlement, Farmstead, SurvivorCamp, MineQuarry, CavePassage,
    EnemyEncampment, BalefireGarrison, MainQuest, SideQuest, MissedQuests, CompletedQuests, LoreRumor, PlayerGrave, OtherPlayers,
    GoldSarcophagus, SilverSarcophagus, ChestLocked, CustomPin, MapLocation, OtherPlayer,
    TypeToSearch, MatchesFmt, HiddenFmt, FiltersFmt, AllMatchingFmt, AllNamedFmt, ZeroVisibleFmt,
    LockedTag, HiddenTag,
    Day, Dawn, Dusk, Night, ZoomFmt, Terrain, CompassN, CompassS, CompassW, CompassE,
    Pins, SettingsTitle, PinSize, ShowMinimap, MinimapTerrain, ClockIcon, SunMoon, Weather,
    LootedChests, Hide, GreyedOut, WeatherClear, WeatherRain, WeatherStorm, WeatherSnow, WeatherFog,
    HintClearChest, HintToggleKey, HintFind, CtrlClick, CatMining, CatMaterials, CatPlants, CatBait, CatTrees, CatCreatures,
    MinimapBorder, BorderOrnate, BorderThin, MinimapInfoBar, MinimapRotation, NorthUp, HeadingUp,
    FilterLocks, RemoveAllLocks, HoldForLocked, LockExempt, CompletedPlaces, Show, TimeFormat,
    Advanced, ShowPosition, AllRegions, Dim, HintCopyPosition, RegionFilter, LevelAreas, TownPortals, HintHideFilter, HintUndoFilter, HintRedoFilter, SearchList, NoListMatches, WoodChest, WoodSarcophagus,
    VanillaWorldMap, VanillaMinimap, DungeonMap, OverworldMap, CatGround, RegionNames, DungeonSpoils, RangerChest, MageChest, WarriorChest,
    PadOpenKey, PadKeyNav, LevelTint, Container, MarkRefilled, MarkRespawned, HintTeleport, Floor, TeleportPair, OneWayTeleport, SpikeTrap, FireTrap, ElectricTrap, TrapRail, LockedDoor, ClosedDoor, OpenDoor, PressurePlate, ButtonLever, ShootSwitch, MagicBarrier,
    Presets, PresetChests, PresetMining, PresetExploring, PresetBosses, PresetPlants, PresetTip, PresetApplied, PresetSaved,
    PresetRenameHint, PlaceDone, DungeonMaps, CantMark, MapDesk, NearbyCreatures, SecMap, SecMinimap, SecLook, SecFilters, HideOnWorldMap, ExactMatch, ExactHiddenFmt, NearbyCreaturesTip, Ok, DontShowAgain, NearbyCreaturesTrackedFmt, SpreadPins, HoverPanels, MinimapOpacity, CameraUp, ChestsOnWorldMap, FogReveal,
    SharedPins, ChestsOnDungeonMaps, Teleporter, ResetView, RegionDungeonFmt,
    LiveView, LiveHintMouse, LiveBackToYou, LiveSeeInside, LiveFocus, SetWaypoint, ClearWaypoint, SendPing,
    PlayerArrow, ArrowCharacter, ArrowCamera, LevelNumbers, DottedBorders,
    HdMap, HdMapGet, OpenPage, MapShroud, ShroudIslandBorders, HintSettings, DayNightMap, MapTips,
    QSolo, QNearest, QRecent, QRefill, QDisabled, QProtected, QNearby, QReady,
    HiddenBadge, ShowChestsHint, MixedBadge,
    MinimapDistances, PlayerNameSize, DistanceSize, DistanceTextOpacity, DistanceBackground,
    WorldScaleBar, MiniScaleBar, PlayerColor, AutoColor,
    BasePhoto, UpdatePhoto, PhotoOpenMap, PhotoNotInBase,
    PinsFound, PinsFoundTip, PinsExploredTip, PinsHybridTip, PinsRevealAllTip, RenameAltar,
    GlowSwitches, GlowSwitchesTip, ShroudRootProgress, RootNoShroud, RootsSharedFmt, HoverNameSize,
    Count
};

// The game's own text for a loca id, in the language it shows now; false when it has none (yet).
using GameTextFn = bool (*)(uint32_t locaId, char* out, size_t cap);
// Picks the language: Language= in the ini, else the game's own text, else (while that can't be read) Steam's game
// language, else English. Safe to call every frame: the game's text is looked at every two seconds, so a language
// changed in the game's settings is followed while playing. True when the language was picked or changed just now.
bool EnsureLanguage(const char* configPath, GameTextFn gameText);
bool Decided();
// True when the language came from the game, not from Language= in the ini.
bool FollowsGame();
// True when the game's own text (item names) is in the mod's language: it follows the game, or the ini names
// the game's language.
bool GameTextInCurrentLanguage();
Lang Current();
const char* SteamCode(Lang lang);

// The text for the current language (English when a translation is missing).
const char* T(Str s);

// A resource row's name (ore_deposits.h kOreLabels order) in the current language.
size_t ResourceNameCount();
const char* ResourceName(size_t index);
// The same for the rows added after the Ground rows (index: from kLatePlantsFirst).
const char* LatePlantName(size_t index);

// "1 match" / "12 matches" in English, "Treffer: 12" style elsewhere (no plural rules needed).
std::string FormatMatches(size_t count);

// English shows 12-hour time with AM/PM; every other language 24-hour (unless Settings > Time Format picks one).
bool Uses12HourClock();
void SetClockFormat(int format); // -1 by language, 0 12-hour, 1 24-hour

// Japanese, Korean, Chinese and Thai glyphs stand taller than Latin ones: the panel's rows get more height.
bool TallScript();

// Approximate width of a label at the game's small text size, in UI units (calibrated against
// in-game measurements of the English labels; CJK and Thai estimated from the same em size).
float TextWidth(const char* utf8);

// Cuts a UTF-8 string to at most maxColumns (CJK characters count as two) without splitting a
// character, adding ".." when it was cut.
std::string TruncateColumns(const std::string& utf8, size_t maxColumns);
size_t Columns(const std::string& utf8);

// Lower-cases any script (Latin, Cyrillic, Greek...) for search; CJK and Thai pass through.
std::string ToLowerUtf8(const std::string& utf8);

} // namespace umm_lang
