using System;
using System.Collections.Generic;
using System.IO.MemoryMappedFiles;
using Kiln;

namespace WorstMap;
#pragma warning disable KILNX033 // Optional Kiln swatches, units and previews
public enum PlayerTint {
    [Swatch("#82878F")] Auto,
    [Swatch("#FFD228")] Yellow,
    [Swatch("#2878FF")] Blue,
    [Swatch("#EB3232")] Red,
    [Swatch("#3CC850")] Green,
    [Swatch("#A050E6")] Purple,
    [Swatch("#FF821E")] Orange,
    [Swatch("#28D2DC")] Cyan,
    [Swatch("#F05AAA")] Pink,
    [Swatch("#EBEBEB")] White,
    [Swatch("#AAE628")] Lime,
    [Swatch("#14968C")] Teal,
    [Swatch("#D228D2")] Magenta,
    [Swatch("#965F32")] Brown,
    [Swatch("#2832A0")] Navy,
    [Swatch("#828228")] Olive,
    [Swatch("#8C1E32")] Maroon,
}
public enum Orientation { NorthUp, FacingUp, CameraUp }

public enum LevelBorder { [PreviewImage("previews/level-solid.png")] Solid, [PreviewImage("previews/level-dotted.png")] Dotted }
public enum MinimapBorder { [PreviewImage("previews/border-ornate.png")] Ornate, [PreviewImage("previews/border-thin.png")] Thin }

public sealed class MapSettings
{
    [Comment("Pause or resume the map. Kiln stays loaded while paused. In Keys, map defaults in parentheses apply unless overridden. Unbound in the controller column keeps the map defaults.")]
    [PreviewImage("previews/map-mod.png")] public bool MapEnabled { get; set; } = true;
    [Comment("Choose a preferred color for your map arrows and pings, and for your town portals when their color is Auto. If it is taken, another color is assigned until yours is available. Auto uses your assigned color, including Town Portal preferences.")]
    public PlayerTint PreferredPlayerColor { get; set; } = PlayerTint.Red;
    [Comment("Scale other players’ names on the map and minimap. Set to 0% to hide names and keep their arrows.")]
    [Range(0,150,10,Unit="%")] public int PlayerNameSize { get; set; } = 100;
    [Comment("Share the custom pins you place from now on with other players who have the map mod, and see theirs.")]
    public bool ShareCustomPins { get; set; } = true;
    public WorldOptions WorldMap { get; set; } = new();
    public LevelOptions LevelAreas { get; set; } = new();
    public DungeonOptions DungeonMaps { get; set; } = new();
    public SearchOptions SearchAndFilters { get; set; } = new();
    public MinimapOptions Minimap { get; set; } = new();
    public InfoOptions InfoBar { get; set; } = new();
    public TrackingOptions Tracking { get; set; } = new();
}

// Kiln captions a nested class "Parent · Child". Keep a section's own settings
// above its nested classes so each caption appears once.
public sealed class WorldOptions
{
    [Comment("Explored only keeps the game's fog. Hybrid shades unexplored land so you can still see it. Reveal all removes the fog from the map.")]
    [PreviewImage("previews/fog-explored.png")]
    public FogMode Fog { get; set; }
    [Comment("How far around you the map is uncovered as you explore. 100% is the game's own distance. Areas already uncovered stay uncovered.")]
    [Range(50,500,50,Unit="%")] public int ExplorationRadius { get; set; } = 100;
    [Comment("Show region names on the world map.")]
    public bool RegionNames { get; set; } = true;
    [Comment("Show a distance scale above the world map controls. It adjusts as you zoom.")]
    public bool ShowScaleBar { get; set; }
    [Comment("Show the key hints along the bottom of the world map, the game's and the mod's. Turn it off for a clear view of the map. Every key and button keeps working while the hints are hidden. On by default.")]
    [PreviewImage("previews/map-tips.png")]
    public bool MapTips { get; set; } = true;
    [Comment("Show the Shroud of destroyed Shroud Roots in green and the Shroud of roots still standing in red, with each root's marker in the same color. For the world map and the minimap. Needs the Deshrouded mod with its Shroud Root Progress turned on. Without it, this setting does nothing.")]
    [PreviewImage("previews/shroud-root-progress.png")]
    public bool ShroudRootProgress { get; set; }
    [Comment("Lay the world map on a cartographer's desk. The mod turns this on at first with the game's Ultra graphics preset. Turn it off for a plain background.")]
    [PreviewImage("previews/map-desk.png")] public bool MapDesk { get; set; }
    [Comment("Use the game's own world map without the mod's pins and filters. The minimap stays on. If the game is busy, the switch returns to its old position. Try again in a moment.")]
    public bool VanillaWorldMap { get; set; }
    public PinOptions Pins { get; set; } = new();
    [ConfigKey("HDMap")] public HDOptions HDMap { get; set; } = new();
}

public sealed class PinOptions
{
    [Comment("Explored only shows pins in places you have visited. Hybrid dims the others. Reveal all shows every pin in full color. Found shows a pin only for what you have found yourself: places you have discovered, chests you have opened, notes you have read, bosses you have beaten, creatures you have met, and resources in explored land once you have picked one up. Quests, your altars and your own pins always show. Map Key filters still apply. Reveal all by default.")]
    [PreviewImage("previews/pins-reveal-all.png")]
    public PinMode Visibility { get; set; } = PinMode.RevealAll;
    [Comment("Size of the custom pins you place yourself. Other markers keep their size.")]
    [Range(50,200,25,Unit="%")] public int CustomPinSize { get; set; } = 100;
    [Comment("Draw a dark background behind marker names when you hover over them.")]
    public bool HoverPanels { get; set; }
    [Comment("Size of the name shown when you point at a map marker, together with the lines below it, such as a chest's status. 100% is the game's own size. Quests, rumors and Ancient Spires keep the game's size.")]
    [PreviewImage("previews/hover-name-size.png")]
    [Range(50,150,10,Unit="%")] public int HoverNameSize { get; set; } = 100;
    [Comment("List overlapping map markers so you can select one.")]
    public bool StackedPinsList { get; set; }
    [Comment("Hide chests on the world map while keeping your other chest filters.")]
    public bool HideWorldChests { get; set; }
}

public sealed class HDOptions
{
    [Comment("Use aerial imagery on the world map and minimap. Requires HD Map and Minimap.")]
    [PreviewImage("previews/hd-map.png")]
    public bool ShowHDMap { get; set; }
    [Comment("Shroud opacity on the HD map. Shared with Deshrouded when active.")]
    [PreviewImage("previews/map-shroud.png")]
    [Range(0,100,5,Unit="%")] public int MapShroud { get; set; } = 100;
    [Comment("Draw the pale border around ground that stands out of the Shroud on the HD map.")]
    public bool ShroudIslandBorders { get; set; } = true;
    [Comment("Switch the HD map to its night pictures from the game's nightfall until dawn, and back to the day pictures in the morning. The minimap follows. With it on, a base photo is taken twice in one go, at noon and at midnight, so your bases show their own lights at night; a base that has only a day photo is darkened to match. Off by default: the map stays on the day pictures. Needs HD Map on and HD Map and Minimap 1.3.0 or newer, which includes the night pictures.")]
    [PreviewImage("previews/day-night-map.png")]
    public bool DayNightMap { get; set; }
}

public sealed class LevelOptions
{
    [Comment("Off hides the entire overlay. The numbers, border and tint settings below stay saved and only apply when this is on.")]
    [PreviewImage("previews/level-areas.png")]
    public bool ShowLevelAreas { get; set; }
    [Comment("Show level badges when Level Areas is on. Turning this off leaves the tint and borders visible.")]
    public bool ShowLevelNumbers { get; set; } = true;
    [Comment("Choose solid lines or small dots between level areas. Applies when Level Areas is on.")]
    public LevelBorder BorderStyle { get; set; } = LevelBorder.Solid;
    [Comment("Set how strong the tint over level areas is. At zero, borders and any enabled level numbers remain visible.")]
    [Range(0,80,10,Unit="%")] public int TintStrength { get; set; } = 50;
}

public sealed class DungeonOptions
{
    [Comment("Show floor maps in supported dungeons. Turning this off returns to the world map.")]
    [PreviewImage("previews/dungeon-map.png")]
    public bool ShowDungeonMaps { get; set; } = true;
    [Comment("Hide chest markers when viewing a dungeon floor map.")]
    public bool HideDungeonChests { get; set; }
}

public sealed class SearchOptions
{
    [Comment("When searching the map, match the entire phrase instead of separate words. You can also change this in the search window.")]
    public bool ExactMatch { get; set; }
    [Comment("Add a Region row to the Map Key so you can limit markers to the regions you choose.")]
    [PreviewImage("previews/region-filter.png")] public bool RegionFilter { get; set; }
}

public sealed class MinimapOptions
{
    [Comment("Display the minimap during gameplay. The info bar can stay visible on its own.")]
    [PreviewImage("previews/minimap.png")]
    public bool ShowMinimap { get; set; } = true;
    [Comment("Show the terrain behind minimap markers.")]
    public bool Terrain { get; set; } = true;
    [Comment("Choose the ornate frame or a thin line around the minimap.")]
    public MinimapBorder BorderStyle { get; set; } = MinimapBorder.Thin;
    [Comment("Set how solid the minimap looks. It becomes opaque while using its cursor.")]
    [Range(20,100,10,Unit="%")] public int Opacity { get; set; } = 100;
    [Comment("Keep north, the character's facing direction or the camera direction at the top of the minimap. The picture shows North up, then Camera up.")]
    [PreviewImage("previews/rotation.png")] public Orientation Rotation { get; set; }
    [Comment("Point the player arrow in the camera direction instead of the character's facing direction.")]
    public bool CameraArrow { get; set; }
    [Comment("Show a distance scale at the bottom of the minimap. It adjusts as you zoom.")]
    public bool ShowScaleBar { get; set; }
    [Comment("Hides chest pins on the minimap only. Map Key filters still apply.")]
    public bool HideMinimapChests { get; set; }
    [Comment("Show only the game's own markers on the minimap. Applies when Vanilla world map is on.")]
    public bool VanillaMarkers { get; set; }
    public DistanceOptions Distances { get; set; } = new();
    public CreatureOptions Creatures { get; set; } = new();
}

public sealed class DistanceOptions
{
    [Comment("Show distances beside off-screen quest and waypoint icons. Turning this off keeps the icons visible.")]
    [PreviewImage("previews/distances.png")] public bool ShowDistances { get; set; }
    [Comment("Scale the distance text and its background together. 100% is the original size.")]
    [Range(50,150,10,Unit="%")] public int Size { get; set; } = 80;
    [Comment("Set distance text opacity. At 0% both the text and its background disappear.")]
    [Range(0,100,10,Unit="%")] public int TextOpacity { get; set; } = 100;
    [Comment("Set the opacity of the dark background behind distances. At 0% only the text remains.")]
    [Range(0,100,10,Unit="%")] public int BackgroundOpacity { get; set; } = 40;
}

public sealed class CreatureOptions
{
    [Comment("On the minimap, show the creatures actually near you instead of every place they can appear. Uses the creatures turned on in the Map Key.")]
    public bool NearbyOnly { get; set; }
    [Comment("Also hide the places creatures can appear from the world map. Applies when Nearby only is on.")]
    public bool HideOnWorldMap { get; set; }
}

public sealed class InfoOptions
{
    [Comment("Display the clock and zoom controls even when the minimap is hidden.")]
    [PreviewImage("previews/info-bar.png")]
    public bool ShowInfoBar { get; set; } = true;
    [Comment("Auto follows your game language. Choose 12 hour for 1:00 PM or 24 hour for 13:00.")]
    public TimeFormat TimeFormat { get; set; }
    [Comment("Show the weather icon in place of the sun or moon on the info bar.")]
    public bool Weather { get; set; }
    [Comment("Show your position below the info bar.")]
    public bool ShowPosition { get; set; }
}

public enum FogMode
{
    [PreviewImage("previews/fog-explored.png")] ExploredOnly,
    [PreviewImage("previews/fog-hybrid.png")] Hybrid,
    [PreviewImage("previews/fog-reveal-all.png")] RevealAll
}
// The numbers are the map's own (PinRevealMode): append only.
public enum PinMode
{
    [PreviewImage("previews/pins-explored.png")] ExploredOnly,
    [PreviewImage("previews/pins-hybrid.png")] Hybrid,
    [PreviewImage("previews/pins-reveal-all.png")] RevealAll,
    [PreviewImage("previews/pins-found.png")] Found
}
public enum TimeFormat { Auto, TwelveHour, TwentyFourHour }
public enum CompletedMarker { Hide, Gray, Show }

public sealed class TrackingOptions
{
    [Comment("Applies while looted. Refilled chests can keep their checkmark.")]
    [PreviewImage("previews/looted-chests.png")]
    public CompletedMarker Chests { get; set; }
    [Comment("Applies until the boss returns or permanently with a zero timer.")]
    public CompletedMarker Bosses { get; set; }
    [Comment("Counts defeating the summoned boss. The timer estimates when to show the stone again.")]
    public CompletedMarker FellSummoningStones { get; set; }
    [Comment("Uses journal progress and manual marks.")]
    public CompletedMarker Equipment { get; set; }
    [Comment("Tracks collection history even if the item can spawn again.")]
    public CompletedMarker Collectibles { get; set; }
    [Comment("Tracks collected cosmetics independently of the chest.")]
    public CompletedMarker Cosmetics { get; set; }
    [Comment("Applies to notes you have read or marked.")]
    public CompletedMarker Lore { get; set; }
    [Comment("Applies to completed survivor souls.")]
    public CompletedMarker Souls { get; set; }
    [Comment("Size of checkmarks drawn by the mod.")]
    [Range(50,200,10,Unit="%")] public int CheckmarkSize { get; set; } = 100;
    [Comment("Skip chests when you highlight nearby targets. Map Key filters still apply.")]
    public bool HideChestGlow { get; set; }
    [Comment("Double-tap the glow key to light up buttons, levers, pressure plates and targets near you, along with chests, notes, bosses and quest items. Turn it off to leave them out. Your tombstone lights up too while Player Grave is on in the Map Key. On by default.")]
    [PreviewImage("previews/glow-switches.png")]
    public bool GlowButtonsAndLevers { get; set; } = true;
    public PlaceOptions CompletedPlaces { get; set; } = new();
    public RespawnOptions Respawn { get; set; } = new();
}

public sealed class PlaceOptions
{
    [Comment("Completed places on the world map. Your waypoint stays selectable.")]
    public CompletedMarker OnWorldMap { get; set; } = CompletedMarker.Show;
    [Comment("Completed places on the minimap. Independent of the world map.")]
    public CompletedMarker OnMinimap { get; set; } = CompletedMarker.Show;
}

public sealed class RespawnOptions
{
    [Comment("Minutes away before a refill is expected. Zero keeps completion permanent.")]
    [Range(0,1440,1,Unit="min")] public int ChestReset { get; set; } = 30;
    [Comment("Keep a check on refilled chests and clams.")]
    public bool KeepChestCheck { get; set; } = true;
    [Comment("Estimated minutes away. Zero keeps defeated bosses marked permanently.")]
    [Range(0,1440,1,Unit="min")] public int BossReset { get; set; } = 30;
    [Comment("Keep the first victory visible when a boss returns.")]
    public bool KeepBossCheck { get; set; } = true;
    [Comment("Estimated minutes away after victory. Zero keeps the mark permanent.")]
    [Range(0,1440,1,Unit="min")] public int SummoningStoneReset { get; set; } = 30;
    [Comment("Keep the first victory visible when a stone resets.")]
    public bool KeepStoneCheck { get; set; } = true;
}
#pragma warning restore KILNX033

public sealed class MapControls : Mod
{
    // Slot order matches kiln_controls.inl. The map polls the bindings in context,
    // so there is no second action callback from Kiln for the same key press.
    internal static readonly string[] Actions = {
        "ModOnOff","OpenSettings","PanelToggle","Glow","FindOnMap",
        "ToggleMinimap","MinimapZoomIn","MinimapZoomOut","MapZoomIn","MapZoomOut",
        "FilterUndo","FilterRedo","FloorUp","FloorDown","DungeonMapToggle",
        "HallRecenter","Preset1","Preset2","Preset3","Preset4",
        "Preset5","SavePreset1","SavePreset2","SavePreset3","SavePreset4",
        "SavePreset5","FindFilters","FindExactMatch","FindNext","FindPrevious",
        "FindClose","FindConfirm","FindUp","FindDown","FindPageUp",
        "FindPageDown","MinimapMouse","ChestClick","HideRowClick","RegionOnlyClick",
        "CopyPosition","SavePresetClick","AimPing",
    };
    // Fixed protocol order from kiln_controls.inl. Section order is presentation only.
    internal record Field(Func<MapSettings,int> Read, Action<MapSettings,int> Write);
    static Field Toggle(Func<MapSettings,bool> read, Action<MapSettings,bool> write) =>
        new(s => read(s) ? 1 : 0, (s,v) => write(s,v != 0));

    // Slots 21-23 belong to the optional HD map integration.
    internal static int Slot(int i) => i switch { < 20 => i+1, 24 => 29, 25 => 31, 26 => 60, >= ExtraField => ExtraStart/4+1+i-ExtraField, >= 27 => 172+i-27, _ => i+4 };
    // Settings added after the tracking block get their own space past the key
    // slots: signature, 32 values, 32 requests. Older maps never write the
    // signature, so these settings wait there without sending anything.
    internal const int ExtraField = 46, ExtraSignature = 141, ExtraWords = 65;
    internal static int RequestSlot(int i) => i==26 ? 62 : i>=ExtraField ? Slot(i)+32 : i>=27 ? Slot(i)+64 : Slot(i)+32;
    internal static readonly Field[] Fields = {
        Toggle(s=>s.MapEnabled, (s,v)=>s.MapEnabled=v),
        Toggle(s=>s.Minimap.ShowMinimap, (s,v)=>s.Minimap.ShowMinimap=v),
        Toggle(s=>s.InfoBar.ShowInfoBar, (s,v)=>s.InfoBar.ShowInfoBar=v),
        Toggle(s=>s.Minimap.Terrain, (s,v)=>s.Minimap.Terrain=v),
        new(s=>(int)s.Minimap.BorderStyle, (s,v)=>s.Minimap.BorderStyle=(MinimapBorder)v),
        Toggle(s=>s.InfoBar.ShowPosition, (s,v)=>s.InfoBar.ShowPosition=v),
        Toggle(s=>s.Minimap.CameraArrow, (s,v)=>s.Minimap.CameraArrow=v),
        Toggle(s=>s.InfoBar.Weather, (s,v)=>s.InfoBar.Weather=v),
        Toggle(s=>s.LevelAreas.ShowLevelAreas, (s,v)=>s.LevelAreas.ShowLevelAreas=v),
        new(s=>(int)s.LevelAreas.BorderStyle, (s,v)=>s.LevelAreas.BorderStyle=(LevelBorder)v),
        Toggle(s=>s.LevelAreas.ShowLevelNumbers, (s,v)=>s.LevelAreas.ShowLevelNumbers=v),
        Toggle(s=>s.WorldMap.RegionNames, (s,v)=>s.WorldMap.RegionNames=v),
        Toggle(s=>s.WorldMap.Pins.HoverPanels, (s,v)=>s.WorldMap.Pins.HoverPanels=v),
        Toggle(s=>s.WorldMap.Pins.StackedPinsList, (s,v)=>s.WorldMap.Pins.StackedPinsList=v),
        Toggle(s=>s.WorldMap.Pins.HideWorldChests, (s,v)=>s.WorldMap.Pins.HideWorldChests=v),
        Toggle(s=>s.DungeonMaps.HideDungeonChests, (s,v)=>s.DungeonMaps.HideDungeonChests=v),
        Toggle(s=>s.DungeonMaps.ShowDungeonMaps, (s,v)=>s.DungeonMaps.ShowDungeonMaps=v),
        new(s=>(s.LevelAreas.TintStrength+5)/10, (s,v)=>s.LevelAreas.TintStrength=v*10),
        new(s=>(s.Minimap.Opacity+5)/10, (s,v)=>s.Minimap.Opacity=v*10),
        new(s=>(int)s.Minimap.Rotation, (s,v)=>s.Minimap.Rotation=(Orientation)v),
        new(s=>s.Minimap.Distances.ShowDistances ? 1 : 0, (s,v)=>s.Minimap.Distances.ShowDistances=v!=0),
        new(s=>(s.Minimap.Distances.Size+5)/10, (s,v)=>s.Minimap.Distances.Size=v*10),
        new(s=>(s.Minimap.Distances.TextOpacity+5)/10, (s,v)=>s.Minimap.Distances.TextOpacity=v*10),
        new(s=>(s.Minimap.Distances.BackgroundOpacity+5)/10, (s,v)=>s.Minimap.Distances.BackgroundOpacity=v*10),
        Toggle(s=>s.WorldMap.ShowScaleBar, (s,v)=>s.WorldMap.ShowScaleBar=v),
        Toggle(s=>s.Minimap.ShowScaleBar, (s,v)=>s.Minimap.ShowScaleBar=v),
        new(s=>(int)s.PreferredPlayerColor, (s,v)=>s.PreferredPlayerColor=(PlayerTint)v),
        new(s=>(int)s.Tracking.Chests, (s,v)=>s.Tracking.Chests=(CompletedMarker)v),
        new(s=>(int)s.Tracking.Bosses, (s,v)=>s.Tracking.Bosses=(CompletedMarker)v),
        new(s=>(int)s.Tracking.FellSummoningStones, (s,v)=>s.Tracking.FellSummoningStones=(CompletedMarker)v),
        new(s=>(int)s.Tracking.Equipment, (s,v)=>s.Tracking.Equipment=(CompletedMarker)v),
        new(s=>(int)s.Tracking.Collectibles, (s,v)=>s.Tracking.Collectibles=(CompletedMarker)v),
        new(s=>(int)s.Tracking.Cosmetics, (s,v)=>s.Tracking.Cosmetics=(CompletedMarker)v),
        new(s=>(int)s.Tracking.Lore, (s,v)=>s.Tracking.Lore=(CompletedMarker)v),
        new(s=>(int)s.Tracking.Souls, (s,v)=>s.Tracking.Souls=(CompletedMarker)v),
        new(s=>(int)s.Tracking.CompletedPlaces.OnWorldMap, (s,v)=>s.Tracking.CompletedPlaces.OnWorldMap=(CompletedMarker)v),
        new(s=>(int)s.Tracking.CompletedPlaces.OnMinimap, (s,v)=>s.Tracking.CompletedPlaces.OnMinimap=(CompletedMarker)v),
        new(s=>(int)s.Tracking.CheckmarkSize, (s,v)=>s.Tracking.CheckmarkSize=(int)v),
        Toggle(s=>s.Minimap.HideMinimapChests, (s,v)=>s.Minimap.HideMinimapChests=v),
        Toggle(s=>s.Tracking.HideChestGlow, (s,v)=>s.Tracking.HideChestGlow=v),
        new(s=>(int)s.Tracking.Respawn.ChestReset, (s,v)=>s.Tracking.Respawn.ChestReset=(int)v),
        new(s=>(int)s.Tracking.Respawn.BossReset, (s,v)=>s.Tracking.Respawn.BossReset=(int)v),
        new(s=>(int)s.Tracking.Respawn.SummoningStoneReset, (s,v)=>s.Tracking.Respawn.SummoningStoneReset=(int)v),
        Toggle(s=>s.Tracking.Respawn.KeepChestCheck, (s,v)=>s.Tracking.Respawn.KeepChestCheck=v),
        Toggle(s=>s.Tracking.Respawn.KeepBossCheck, (s,v)=>s.Tracking.Respawn.KeepBossCheck=v),
        Toggle(s=>s.Tracking.Respawn.KeepStoneCheck, (s,v)=>s.Tracking.Respawn.KeepStoneCheck=v),
        // Extra block, see ExtraStart. Append only.
        new(s=>(int)s.WorldMap.Fog, (s,v)=>s.WorldMap.Fog=(FogMode)v),
        new(s=>(s.WorldMap.ExplorationRadius+25)/50, (s,v)=>s.WorldMap.ExplorationRadius=v*50),
        new(s=>(int)s.WorldMap.Pins.Visibility, (s,v)=>s.WorldMap.Pins.Visibility=(PinMode)v),
        new(s=>(s.WorldMap.Pins.CustomPinSize+12)/25-2, (s,v)=>s.WorldMap.Pins.CustomPinSize=(v+2)*25),
        new(s=>(int)s.InfoBar.TimeFormat, (s,v)=>s.InfoBar.TimeFormat=(TimeFormat)v),
        Toggle(s=>s.ShareCustomPins, (s,v)=>s.ShareCustomPins=v),
        Toggle(s=>s.WorldMap.MapDesk, (s,v)=>s.WorldMap.MapDesk=v),
        Toggle(s=>s.WorldMap.VanillaWorldMap, (s,v)=>s.WorldMap.VanillaWorldMap=v),
        Toggle(s=>s.Minimap.VanillaMarkers, (s,v)=>s.Minimap.VanillaMarkers=v),
        Toggle(s=>s.Minimap.Creatures.NearbyOnly, (s,v)=>s.Minimap.Creatures.NearbyOnly=v),
        Toggle(s=>s.Minimap.Creatures.HideOnWorldMap, (s,v)=>s.Minimap.Creatures.HideOnWorldMap=v),
        Toggle(s=>s.SearchAndFilters.RegionFilter, (s,v)=>s.SearchAndFilters.RegionFilter=v),
        Toggle(s=>s.SearchAndFilters.ExactMatch, (s,v)=>s.SearchAndFilters.ExactMatch=v),
        // From here on: only when the map says it publishes that many (word 32 of the block).
        Toggle(s=>s.WorldMap.HDMap.ShroudIslandBorders, (s,v)=>s.WorldMap.HDMap.ShroudIslandBorders=v),
        Toggle(s=>s.WorldMap.HDMap.DayNightMap, (s,v)=>s.WorldMap.HDMap.DayNightMap=v),
        new(s=>s.PlayerNameSize/10, (s,v)=>s.PlayerNameSize=v*10),
        Toggle(s=>s.WorldMap.MapTips, (s,v)=>s.WorldMap.MapTips=v),
        Toggle(s=>s.Tracking.GlowButtonsAndLevers, (s,v)=>s.Tracking.GlowButtonsAndLevers=v),
        Toggle(s=>s.WorldMap.ShroudRootProgress, (s,v)=>s.WorldMap.ShroudRootProgress=v),
        new(s=>s.WorldMap.Pins.HoverNameSize/10, (s,v)=>s.WorldMap.Pins.HoverNameSize=v*10)
    };
    // Older Kiln builds cannot distinguish Find's Tab from the map's Tab.
    internal static bool NativeOnly(string action) => action is
        "FindFilters" or "FindExactMatch" or "FindNext" or "FindPrevious" or "FindClose" or
        "FindConfirm" or "FindUp" or "FindDown" or "FindPageUp" or "FindPageDown" or
        "ChestClick" or "HideRowClick" or "RegionOnlyClick" or "SavePresetClick";
    // Keep one companion binary for pre-33.7 installations. Resolve the optional
    // context API once. Native TWMM polls the assigned chords and owns hit testing.
    internal sealed class ShortcutContexts {
        readonly System.Reflection.MethodInfo? set = typeof(KeyBinding).GetMethod("SetContext");
        readonly System.Reflection.MethodInfo? click = typeof(KeyBindings).GetMethod("RegisterClickModifier");
        readonly object? screen, target;
        readonly Action<string?>? setScreen, setTarget;
        internal bool Supported => screen != null;
        internal ShortcutContexts() {
            if (set == null || click == null) return;
            var type = set.GetParameters()[0].ParameterType;
            var setter = type.GetProperty("Active")?.SetMethod;
            if (setter == null) return;
            // Only the host's KeyContext crosses mod load contexts. TWMM owns
            // screen changes, while each mod owns its native input checks.
            const string slot="Greeneye.Kiln.Screen.v1";
            lock(type) {
                var domain=AppDomain.CurrentDomain;
                screen=domain.GetData(slot);
                if(!type.IsInstanceOfType(screen)) {
                    screen=Activator.CreateInstance(type);
                    domain.SetData(slot,screen);
                }
            }
            target = Activator.CreateInstance(type);
            setScreen = setter.CreateDelegate<Action<string?>>(screen);
            setTarget = setter.CreateDelegate<Action<string?>>(target);
        }

        internal void ReleaseScreen() => setScreen?.Invoke("play");

        internal static string? Scope(string id) => id switch {
            "ChestClick" or "HideRowClick" => "pin",
            "RegionOnlyClick" => "filter",
            "SavePresetClick" => "preset",
            "PanelToggle" or "HallRecenter" or "MapZoomIn" or "MapZoomOut" or
            "FilterUndo" or "FilterRedo" or "FloorUp" or "FloorDown" or
            "DungeonMapToggle" or "FindOnMap" or "CopyPosition" => "map",
            "Glow" or "MinimapZoomIn" or "MinimapZoomOut" or "MinimapMouse" => "play",
            _ when NativeOnly(id) => "find",
            _ => null
        };

        // Optional dev.33.7 API. Keep the same action IDs for existing rebinds.
        static readonly System.Reflection.MethodInfo? registerSlots = typeof(KeyBindings).GetMethod("RegisterSlots");
        static readonly System.Reflection.PropertyInfo? assignments = typeof(KeyBinding).GetProperty("Assignments");
        static readonly Type? slotType = assignments?.PropertyType.GetGenericArguments()[0];
        static readonly System.Reflection.PropertyInfo? slotId = slotType?.GetProperty("Id"),
            slotKey = slotType?.GetProperty("Key"), overridden = slotType?.GetProperty("IsOverridden");
        internal static bool Slots => registerSlots != null && slotId != null && slotKey != null && overridden != null;
        static readonly string[] names = { "keyboard", "keyboard.alt1", "keyboard.alt2", "keyboard.alt3", "controller", "controller.alt1" };

        static Dictionary<string,string> Extras(int[] defaults) {
            var extra = new Dictionary<string,string>();
            for (int i=1;i<names.Length;i++) {
                int value=defaults[i];
                if (value==0) continue;
                string text=i<4 ? DefaultKey(value) : DefaultPad(value);
                if (KeyChord.TryParse(text,out var chord) && (i<4 ? Keyboard(chord)-1 : Pad(chord))==value)
                    extra.Add(names[i],text);
            }
            return extra;
        }

        internal static void ReadSlots(KeyBinding? row, int[] output, int offset) {
            Array.Clear(output,offset,6);
            if (row==null) return;
            foreach (var slot in (System.Collections.IEnumerable)assignments!.GetValue(row)!) {
                if (!(bool)overridden!.GetValue(slot)!) continue;
                int i=Array.IndexOf(names,(string)slotId!.GetValue(slot)!);
                if (i<0) continue;
                var chord=(KeyChord)slotKey!.GetValue(slot)!;
                output[offset+i]=i<4 ? Keyboard(chord) : Pad(chord)+1;
            }
        }

        internal KeyBinding? Register(string id, string key, string label, int[]? defaults=null) {
            if (!Supported && NativeOnly(id)) return null;
            var scope = Scope(id);
            bool modifier = scope is "pin" or "filter" or "preset";
            // Keep a custom native chord if the modifier picker cannot represent it.
            if (modifier && key is not ("Ctrl" or "Shift" or "Alt" or "None")) return null;
            var binding = modifier
                ? (KeyBinding)click!.Invoke(null, new object[]{ "worstmap."+id, key, label, "The Worst Map Mod" })!
                : defaults!=null && Slots
                ? (KeyBinding)registerSlots!.Invoke(null,new object?[]{"worstmap."+id,key,Extras(defaults),null,label,"The Worst Map Mod"})!
                : KeyBindings.Register("worstmap."+id, key, null, label, "The Worst Map Mod");
            // Never swallow a game key, even between two bridge updates or after
            // a native disconnect. There is no Kiln press callback to deliver.
            binding.Consume = false;
            if (Supported && scope != null)
                set!.Invoke(binding, new object?[]{ modifier ? target : screen, scope });
            return binding;
        }

        // Area values match kiln_controls.inl. Unknown/legacy defaults to inactive.
        internal void Update(int area, List<KeyBinding?> rows) {
            bool dungeon=(area&8)!=0, hidden=(area&16)!=0;
            area &= 7;
            string? active = area switch { 2 => "play", 3 or 5 or 6 => "map", 4 => "find", _ => null };
            if (Supported) {
                setScreen!(active);
                setTarget!(area switch { 2 or 3 => "pin", 5 => "filter", 6 => "preset", _ => null });
            }
            for (int i=0; i<rows.Count; ++i) {
                if (rows[i] is not KeyBinding row) continue;
                string id=Actions[i];
                bool enabled=id switch {
                    "FloorUp" or "FloorDown" => dungeon && active=="map",
                    "MinimapZoomIn" or "MinimapZoomOut" => !hidden && active=="play",
                    "ToggleMinimap" or "AimPing" => active is "play" or "map",
                    _ when id.StartsWith("Preset",StringComparison.Ordinal) || id.StartsWith("SavePreset",StringComparison.Ordinal)
                        => active is "play" or "map",
                    _ => true
                };
                if (!Supported && Scope(id) is string scope) enabled &= scope==active;
                if (row.Enabled!=enabled) row.Enabled=enabled;
            }
        }
    }
    readonly ShortcutContexts contexts = new();
    readonly List<KeyBinding?> keys = new();
    readonly int[] last = new int[Fields.Length];
    MemoryMappedFile? file;
    MemoryMappedViewAccessor view = null!;
    ModConfig<MapSettings> config = null!;
    long next;
    bool initial = true;
    bool lastHD;
    int lastShroud, lastSource = -1;
    int ReadMapShroud(int source)
    {
        // The map bridge reports five-point steps. The HD bridge also has
        // Deshrouded's exact percentage. Release the view before an HD reload.
        if (source == 3) {
            try {
                using var hd = MemoryMappedFile.OpenExisting(@"Local\WorstMap.HD.1." + Environment.ProcessId, MemoryMappedFileRights.Read);
                using var snapshot = hd.CreateViewAccessor(0,16,MemoryMappedFileAccess.Read);
                if (snapshot.ReadInt32(0) == 0x48444D31 && snapshot.ReadInt32(4) == 1)
                    return Math.Clamp(snapshot.ReadInt32(12),0,100);
            } catch (System.IO.IOException) { } // HD unloaded between ticks
              catch (UnauthorizedAccessException) { }
        }
        return view.ReadInt32(23*4)*5;
    }
    bool SyncHD()
    {
        var options = config.Value.WorldMap.HDMap;
        int source = view.ReadInt32(21*4);
        bool save = false;
        bool available = source == 2 || source == 3;
        if (!available) {
            if (options.ShowHDMap != lastHD || options.MapShroud != lastShroud)
                Hud.Toast("Install or enable HD Map and Minimap, then restart the game.");
            lastHD = false;
        } else if (source == lastSource) {
            if (options.ShowHDMap != lastHD) view.Write(54*4,options.ShowHDMap ? 2 : 1);
            if (options.MapShroud != lastShroud)
                view.Write(55*4,1+Math.Clamp((options.MapShroud+2)/5,0,20));
        }
        lastSource = source;
        if (available) {
            lastHD = view.ReadInt32(54*4)==0 ? view.ReadInt32(22*4)!=0 : options.ShowHDMap;
            lastShroud = view.ReadInt32(55*4)==0 ? ReadMapShroud(source) : options.MapShroud;
        }
        if (options.ShowHDMap != lastHD || options.MapShroud != lastShroud) {
            options.ShowHDMap = lastHD;
            options.MapShroud = lastShroud;
            save = true;
        }
        return save;
    }


    // The values the native mod last confirmed, kept between game starts in this mod's Kiln data
    // folder. A setting changed in the Kiln launcher while the game was closed differs from them,
    // so the first sync sends it to the mod; a setting that did not change in Kiln follows the
    // mod's own file, as before. With no file yet (first start of this version) the mod's file
    // wins for every setting, so existing settings and hand edits stay.
    const string SyncedHeader = "synced 1";
    string syncedText = "";
    string SyncedPath => System.IO.Path.Combine(Context.DataDirectory,"synced-"+PathKey(config.FilePath)+".txt");
    // One memory per settings file: Kiln profiles keep their own settings but share the data folder.
    internal static string PathKey(string path)
    {
        uint h=2166136261;
        foreach(char c in path.ToUpperInvariant()) h=(h^c)*16777619;
        return h.ToString("x8");
    }

    internal static int[] ParseSynced(string text)
    {
        var parts=text.Split((char[]?)null,StringSplitOptions.RemoveEmptyEntries);
        if(parts.Length<2 || parts[0]+" "+parts[1]!=SyncedHeader) return Array.Empty<int>();
        var values=new int[parts.Length-2];
        for(int i=0;i<values.Length;i++)
            if(!int.TryParse(parts[i+2],out values[i])) return Array.Empty<int>();
        return values;
    }

    int[] LoadSynced()
    {
        try{
            var path=SyncedPath;
            if(!System.IO.File.Exists(path)) return Array.Empty<int>();
            syncedText=System.IO.File.ReadAllText(path).Trim();
            return ParseSynced(syncedText);
        }catch(Exception){ return Array.Empty<int>(); }
    }

    void SaveSynced(IEnumerable<int> values)
    {
        string text=SyncedHeader+" "+string.Join(" ",values);
        if(text==syncedText) return;
        try{ System.IO.Directory.CreateDirectory(Context.DataDirectory); System.IO.File.WriteAllText(SyncedPath,text); syncedText=text; }
        catch(Exception e){ Log.Warn("Could not keep the synced settings: "+e.Message); syncedText=text; }
    }

    public override void OnLoad()
    {
        config = Config.Register<MapSettings>(ConfigKind.Client);
        for (int i=0; i<Fields.Length; ++i) last[i] = Fields[i].Read(config.Value);
        var saved = LoadSynced();
        for (int i=0; i<last.Length && i<saved.Length; ++i) last[i] = saved[i];
        file = MemoryMappedFile.CreateNew(@"Local\WorstMap.Controls.1." + Environment.ProcessId,ExtraStart+ExtraWords*4);
        view = file.CreateViewAccessor();
        view.Write(126*4,1);
        lastHD = config.Value.WorldMap.HDMap.ShowHDMap;
        lastShroud = config.Value.WorldMap.HDMap.MapShroud;
        if (saved.Length >= Fields.Length+2 && saved[Fields.Length] is 0 or 1 && saved[Fields.Length+1] is >= 0 and <= 100) {
            lastHD = saved[Fields.Length] == 1;
            lastShroud = saved[Fields.Length+1];
        }
        // Never replay a navigation action saved before shutdown.
        Context.Tick.Pre += Tick;
    }

    internal static string DefaultKey(int k)
    {
        if (k == 0) return "None";
        uint vk = (uint)(k & 255);
        int mods = k >> 8;
        if (vk == 0) {
            int bit = mods & -mods;
            vk = bit == 1 ? 17u : bit == 2 ? 16u : 18u;
            mods &= ~bit;
        }
        return new KeyChord(vk,(KeyMods)mods).ToString();
    }

    internal static int Keyboard(KeyChord c)
    {
        if (c.VirtualKey > 255) return 0; // wheel events belong to map zoom
        int mod = c.VirtualKey switch { 16 => 2, 17 => 1, 18 => 4, _ => 0 };
        return 1 + ((mod == 0 ? (int)c.VirtualKey : 0) | (((int)c.Mods | mod) << 8));
    }

    static readonly string[] padNames = { "Up","Down","Left","Right","Menu","View","LS","RS","LB","RB","","","A","B","X","Y","LT","RT" };
    internal static string DefaultPad(int bits) {
        var parts=new List<string>();
        foreach (int i in new[]{16,17,8,9,6,7,4,5,12,13,14,15,0,1,2,3})
            if ((bits & (1<<i))!=0) parts.Add(padNames[i]);
        return parts.Count==0 ? "None" : "Pad:"+string.Join("+",parts);
    }

    internal static int Pad(KeyChord c)
    {
        if (!c.IsPad) return 0;
        int bits = 1 << ((int)c.VirtualKey-0x200);
        if ((c.Mods & KeyMods.PadLB)!=0) bits |= 0x100;
        if ((c.Mods & KeyMods.PadRB)!=0) bits |= 0x200;
        if ((c.Mods & KeyMods.PadLT)!=0) bits |= 0x10000;
        if ((c.Mods & KeyMods.PadRT)!=0) bits |= 0x20000;
        // PadLS and PadRS were added after the minimum supported SDK.
        if (((int)c.Mods & 128)!=0) bits |= 0x40;
        if (((int)c.Mods & 256)!=0) bits |= 0x80;
        return bits;
    }

    // Kiln uses the same description in the list and the Binding Inspector.
    // Keep saved binding IDs independent of the wording and the assigned key.
    internal static string Label(string action) => action switch {
        "ModOnOff" => "Pause or resume the map mod",
        "OpenSettings" => "Open map mod settings",
        "PanelToggle" => "Show or hide map filters",
        "Glow" => "Double-tap to highlight nearby targets",
        "FindOnMap" => "Search the world map",
        "ToggleMinimap" => "Show or hide the minimap",
        "MinimapZoomIn" => "Zoom in on the minimap",
        "MinimapZoomOut" => "Zoom out on the minimap",
        "MapZoomIn" => "Zoom in on the world map",
        "MapZoomOut" => "Zoom out on the world map",
        "FilterUndo" => "Undo the last filter change",
        "FilterRedo" => "Redo the last filter change",
        "FloorUp" => "Show the dungeon floor above",
        "FloorDown" => "Show the dungeon floor below",
        "DungeonMapToggle" => "Switch dungeon and world maps",
        "HallRecenter" => "Recenter the map",
        "FindFilters" => "Toggle filters in Find",
        "FindExactMatch" => "Toggle exact match in Find",
        "FindNext" => "Next result in Find",
        "FindPrevious" => "Previous result in Find",
        "FindClose" => "Close Find",
        "FindConfirm" => "Confirm selection in Find",
        "FindUp" => "Move up in Find",
        "FindDown" => "Move down in Find",
        "FindPageUp" => "Page up in Find",
        "FindPageDown" => "Page down in Find",
        "ChestClick" => "Mark or unmark a pin (click)",
        "HideRowClick" => "Hide a pin category (click)",
        "RegionOnlyClick" => "Isolate a filter (click)",
        "SavePresetClick" => "Save a filter preset (click)",
        "MinimapMouse" => "Hold to use the minimap cursor",
        "AimPing" => "Ping the map or hold to aim in play",
        "CopyPosition" => "Copy map coordinates at cursor",
        _ when action.StartsWith("SavePreset", StringComparison.Ordinal) => "Save filters to preset " + action[^1],
        _ when action.StartsWith("Preset", StringComparison.Ordinal) => "Apply filter preset " + action[^1],
        _ => action
    };

    const int ShortcutBytes = 128;
    static readonly int SlotStart=1024+Actions.Length*ShortcutBytes;
    internal static int ExtraStart => SlotStart+2*Actions.Length*6*4;
    readonly int[] slotValues=new int[Actions.Length*6];
    int sequence;

    internal static string WithDefaults(string action, string snapshot)
    {
        var extras = new List<string>();
        bool primary = true;
        foreach (var part in snapshot.Split(',', StringSplitOptions.TrimEntries)) {
            if (part is "" or "NoKeys" or "None" or "NoPad") continue;
            if (part.StartsWith("Pad:", StringComparison.Ordinal)) extras.Add("Pad " + part[4..]);
            else if (primary) primary = false;
            else extras.Add(part.Replace("NumPlus","Num+").Replace("NumMinus","Num-"));
        }
        if (extras.Count == 0) return Label(action);
        var name = action switch {
            "Glow" => "Double-tap to highlight",
            "MinimapZoomIn" => "Minimap zoom in",
            "MinimapZoomOut" => "Minimap zoom out",
            "FilterUndo" => "Undo filter",
            "FilterRedo" => "Redo filter",
            "DungeonMapToggle" => "Switch dungeon/world map",
            "FloorUp" => "Dungeon floor up",
            "FloorDown" => "Dungeon floor down",
            _ => Label(action)
        };
        return name + " (" + string.Join(", ",extras) + ")";
    }

    void Tick(in TickInfo tick)
    {
        long now = Environment.TickCount64;
        if (now < next) return;
        next = now+150;
        // Older builds lack the appended aim or preset-click binding.
        int count = view.ReadInt32(0);
        if (count != Actions.Length && count != 42 && count != 41) return;
        bool save = SyncHD();
        bool extended = count==Actions.Length && ShortcutContexts.Slots && view.ReadInt32(125*4)==1;
        while (keys.Count < count) {
            int i = keys.Count;
            string label = Label(Actions[i]);
            int[]? defaults=null;
            if (extended) {
                defaults=new int[6];
                view.ReadArray(SlotStart+i*24,defaults,0,6);
            } else if (view.ReadInt32(30*4) == 1) {
                var bytes = new byte[ShortcutBytes];
                view.ReadArray(1024+i*ShortcutBytes,bytes,0,bytes.Length);
                label = WithDefaults(Actions[i],System.Text.Encoding.UTF8.GetString(bytes).TrimEnd('\0'));
            }
            keys.Add(contexts.Register(Actions[i], DefaultKey(view.ReadInt32(256+i*4)), label, defaults));
        }
        contexts.Update(view.ReadInt32(127*4), keys);
        if (extended) {
            for (int i=0;i<keys.Count;++i) ShortcutContexts.ReadSlots(keys[i],slotValues,i*6);
            view.Write(124*4,++sequence);
            System.Threading.Thread.MemoryBarrier();
            view.WriteArray(SlotStart+slotValues.Length*4,slotValues,0,slotValues.Length);
            System.Threading.Thread.MemoryBarrier();
            view.Write(124*4,++sequence);
        } else for (int i=0; i<keys.Count; ++i) {
            var (keyboard,pad) = keys[i] is KeyBinding key
                ? (Keyboard(key.KeyboardKey),Pad(key.PadKey))
                : (0,0);
            view.Write(512+i*4,keyboard);
            view.Write(768+i*4,pad);
        }
        for (int i=0; i<Fields.Length; ++i) {
            if (i >= 20 && view.ReadInt32(28*4) != 1) continue;
            if (i >= 24 && view.ReadInt32(32*4) != 1) continue;
            // Tail of the two 64-word binding arrays. Older bridges leave the signature zero.
            if (i>=27 && i<ExtraField && view.ReadInt32(171*4)!=140) continue;
            if (i>=ExtraField && view.ReadInt32(ExtraStart)!=ExtraSignature) continue;
            if (i>=ExtraField+13 && view.ReadInt32(ExtraStart+32*4)<i-ExtraField+1) continue;
            int slot = Slot(i)*4;
            bool color = slot == 60*4;
            if (color && view.ReadInt32(slot) is < 1 or > 17) continue;
            int requestOffset = RequestSlot(i)*4;
            var field = Fields[i];
            int want = field.Read(config.Value);
            // Import map preferences on first contact. Kiln edits and a saved
            // pause take precedence. Wait for confirmation before mirroring.
            if (want != last[i] || (initial && i==0 && want==0)) {
                view.Write(requestOffset,want+1);
                last[i] = want;
            } else if (view.ReadInt32(requestOffset)==0) {
                int got = view.ReadInt32(slot) - (color ? 1 : 0);
                if (got == want) continue;
                field.Write(config.Value,got);
                last[i] = got;
                save = true;
            }
        }
        initial = false;
        if (save) config.Save();
        // Keep only values the mod confirmed: no request may still be waiting.
        bool pending = view.ReadInt32(54*4)!=0 || view.ReadInt32(55*4)!=0;
        for (int i=0; i<Fields.Length && !pending; ++i) pending = view.ReadInt32(RequestSlot(i)*4)!=0;
        if (!pending) SaveSynced(new List<int>(last) { lastHD ? 1 : 0, lastShroud });
    }

    public override void OnUnload()
    {
        Context.Tick.Pre -= Tick;
        contexts.ReleaseScreen();
        foreach (var key in keys) key?.Dispose();
        keys.Clear();
        view?.Dispose();
        file?.Dispose();
    }
}

