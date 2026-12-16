using System;
using System.Collections.Generic;
using System.IO.MemoryMappedFiles;
using Kiln;

namespace WorstMap;
#pragma warning disable KILNX033 // Optional Kiln swatches, serialized as enum names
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
#pragma warning restore KILNX033
public enum Orientation { NorthUp, FacingUp, CameraUp }

public enum LevelBorder { Solid, Dotted }
public enum MinimapBorder { Ornate, Thin }

public sealed class MapSettings
{
    [Comment("Pause or resume the map. Kiln stays loaded while paused. In Keys, map defaults in parentheses apply unless overridden. Unbound in the controller column keeps the map defaults.")]
    public bool MapEnabled { get; set; } = true;
    [Comment("Choose a preferred color for your map arrows and pings. If it is taken, another color is assigned until yours is available. Auto uses your assigned color, including Town Portal preferences.")]
    public PlayerTint PreferredPlayerColor { get; set; } = PlayerTint.Red;
    public WorldOptions WorldMap { get; set; } = new();
    public LevelOptions LevelAreas { get; set; } = new();
    public DungeonOptions DungeonMaps { get; set; } = new();
    public MinimapOptions Minimap { get; set; } = new();
    public InfoOptions InfoBar { get; set; } = new();

}

public sealed class WorldOptions
{
    [Comment("Use aerial imagery on the world map and minimap. Requires HD Map and Minimap.")]
    public bool ShowHDMap { get; set; }
    [Comment("Shroud opacity on the HD map. Shared with Deshrouded when active.")]
    [Range(0,100,5)] public int MapShroudPercent { get; set; } = 100;
    [Comment("Show a distance scale above the world map controls. It adjusts as you zoom.")]
    public bool ShowScaleBar { get; set; }
    [Comment("Show region names on the world map.")]
    public bool RegionNames { get; set; } = true;
    [Comment("Draw a dark background behind marker names when you hover over them.")]
    public bool HoverPanels { get; set; }
    [Comment("List overlapping map markers so you can select one.")]
    public bool StackedPinsList { get; set; }
    [Comment("Hide chests on the world map while keeping your other chest filters.")]
    public bool HideWorldChests { get; set; }
}

public sealed class LevelOptions
{
    [Comment("Off hides the entire overlay. The numbers, border and tint settings below stay saved and only apply when this is on.")]
    public bool ShowLevelAreas { get; set; }
    [Comment("Show level badges when Level Areas is on. Turning this off leaves the tint and borders visible.")]
    public bool ShowLevelNumbers { get; set; } = true;
    [Comment("Choose solid lines or small dots between level areas. Applies when Level Areas is on.")]
    public LevelBorder BorderStyle { get; set; } = LevelBorder.Solid;
    [Comment("Set the tint percentage for level areas. At zero, borders and any enabled level numbers remain visible.")]
    [ConfigKey("tintStrengthPercent"), Range(0,80,10)] public int TintStrength { get; set; } = 50;
}

public sealed class DungeonOptions
{
    [Comment("Show floor maps in supported dungeons. Turning this off returns to the world map.")]
    public bool ShowDungeonMaps { get; set; } = true;
    [Comment("Hide chest markers when viewing a dungeon floor map.")]
    public bool HideDungeonChests { get; set; }
}

public sealed class MinimapOptions
{
    [Comment("Display the minimap during gameplay. The info bar can stay visible on its own.")]
    public bool ShowMinimap { get; set; } = true;
    [Comment("Show the terrain behind minimap markers.")]
    public bool Terrain { get; set; } = true;
    [Comment("Choose the ornate frame or a thin line around the minimap.")]
    public MinimapBorder BorderStyle { get; set; } = MinimapBorder.Ornate;
    [Comment("Set minimap opacity as a percentage. The minimap becomes opaque while using its cursor.")]
    [ConfigKey("opacityPercent"), Range(20,100,10)] public int Opacity { get; set; } = 100;
    [Comment("Show a distance scale at the bottom of the minimap. It adjusts as you zoom.")]
    public bool ShowScaleBar { get; set; }
    [Comment("Show distances beside off-screen quest and waypoint icons. Turning this off keeps the icons visible.")]
    public bool ShowDistances { get; set; }
    [Comment("Scale the distance text and its background together. 100% is the original size.")]
    [Range(50,150,10)] public int DistanceSizePercent { get; set; } = 80;
    [Comment("Set distance text opacity. At 0% both the text and its background disappear.")]
    [Range(0,100,10)] public int DistanceTextOpacityPercent { get; set; } = 100;
    [Comment("Set the opacity of the dark background behind distances. At 0% only the text remains.")]
    [Range(0,100,10)] public int DistanceBackgroundOpacityPercent { get; set; } = 40;
    [Comment("Keep north, the character's facing direction or the camera direction at the top of the minimap.")]
    public Orientation Rotation { get; set; }
    [Comment("Point the player arrow in the camera direction instead of the character's facing direction.")]
    public bool CameraArrow { get; set; }
}

public sealed class InfoOptions
{
    [Comment("Display the clock and zoom controls even when the minimap is hidden.")]
    public bool ShowInfoBar { get; set; } = true;
    [Comment("Show the weather icon in place of the sun or moon on the info bar.")]
    public bool Weather { get; set; }
    [Comment("Show your position below the info bar.")]
    public bool ShowPosition { get; set; }
}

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
    internal static int Slot(int i) => i switch { < 20 => i+1, 24 => 29, 25 => 31, 26 => 60, _ => i+4 };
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
        Toggle(s=>s.WorldMap.HoverPanels, (s,v)=>s.WorldMap.HoverPanels=v),
        Toggle(s=>s.WorldMap.StackedPinsList, (s,v)=>s.WorldMap.StackedPinsList=v),
        Toggle(s=>s.WorldMap.HideWorldChests, (s,v)=>s.WorldMap.HideWorldChests=v),
        Toggle(s=>s.DungeonMaps.HideDungeonChests, (s,v)=>s.DungeonMaps.HideDungeonChests=v),
        Toggle(s=>s.DungeonMaps.ShowDungeonMaps, (s,v)=>s.DungeonMaps.ShowDungeonMaps=v),
        new(s=>(s.LevelAreas.TintStrength+5)/10, (s,v)=>s.LevelAreas.TintStrength=v*10),
        new(s=>(s.Minimap.Opacity+5)/10, (s,v)=>s.Minimap.Opacity=v*10),
        new(s=>(int)s.Minimap.Rotation, (s,v)=>s.Minimap.Rotation=(Orientation)v),
        new(s=>s.Minimap.ShowDistances ? 1 : 0, (s,v)=>s.Minimap.ShowDistances=v!=0),
        new(s=>(s.Minimap.DistanceSizePercent+5)/10, (s,v)=>s.Minimap.DistanceSizePercent=v*10),
        new(s=>(s.Minimap.DistanceTextOpacityPercent+5)/10, (s,v)=>s.Minimap.DistanceTextOpacityPercent=v*10),
        new(s=>(s.Minimap.DistanceBackgroundOpacityPercent+5)/10, (s,v)=>s.Minimap.DistanceBackgroundOpacityPercent=v*10),
        Toggle(s=>s.WorldMap.ShowScaleBar, (s,v)=>s.WorldMap.ShowScaleBar=v),
        Toggle(s=>s.Minimap.ShowScaleBar, (s,v)=>s.Minimap.ShowScaleBar=v),
        new(s=>(int)s.PreferredPlayerColor, (s,v)=>s.PreferredPlayerColor=(PlayerTint)v)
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
            screen = Activator.CreateInstance(type);
            target = Activator.CreateInstance(type);
            setScreen = setter.CreateDelegate<Action<string?>>(screen);
            setTarget = setter.CreateDelegate<Action<string?>>(target);
        }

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
    MenuEntry? mapSwitch;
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
        var options = config.Value.WorldMap;
        int source = view.ReadInt32(21*4);
        bool save = false;
        bool available = source == 2 || source == 3;
        if (!available) {
            if (options.ShowHDMap != lastHD || options.MapShroudPercent != lastShroud)
                Hud.Toast("Install or enable HD Map and Minimap, then restart the game.");
            lastHD = false;
        } else if (source == lastSource) {
            if (options.ShowHDMap != lastHD) view.Write(54*4,options.ShowHDMap ? 2 : 1);
            if (options.MapShroudPercent != lastShroud)
                view.Write(55*4,1+Math.Clamp((options.MapShroudPercent+2)/5,0,20));
        }
        lastSource = source;
        if (available) {
            lastHD = view.ReadInt32(54*4)==0 ? view.ReadInt32(22*4)!=0 : options.ShowHDMap;
            lastShroud = view.ReadInt32(55*4)==0 ? ReadMapShroud(source) : options.MapShroudPercent;
        }
        if (options.ShowHDMap != lastHD || options.MapShroudPercent != lastShroud) {
            options.ShowHDMap = lastHD;
            options.MapShroudPercent = lastShroud;
            save = true;
        }
        return save;
    }
    bool? displayedState;
    int menuRequest;

    // Kiln uses the first owned pause entry as the Mod Details action.
    // Keep the companion running so the player can enable TWMM again.
    void ShowSwitch(bool enabled)
    {
        if (displayedState == enabled) return;
        string title = enabled ? "Disable Worst Map Mod" : "Enable Worst Map Mod";
        Action click = () => System.Threading.Interlocked.Exchange(ref menuRequest, enabled ? 1 : 2);
        if (mapSwitch == null) mapSwitch = Ui.Menus.Add(MenuLocation.PauseMenu, title, click);
        else {
            mapSwitch.OnClick = click;
            mapSwitch.Text = title;
        }
        displayedState = enabled;
    }

    public override void OnLoad()
    {
        config = Config.Register<MapSettings>(ConfigKind.Client);
        for (int i=0; i<Fields.Length; ++i) last[i] = Fields[i].Read(config.Value);
        file = MemoryMappedFile.CreateNew(@"Local\WorstMap.Controls.1." + Environment.ProcessId,SlotStart+2*slotValues.Length*4);
        view = file.CreateViewAccessor();
        view.Write(126*4,1);
        lastHD = config.Value.WorldMap.ShowHDMap;
        lastShroud = config.Value.WorldMap.MapShroudPercent;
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
        int request = System.Threading.Interlocked.Exchange(ref menuRequest,0);
        if (request != 0) {
            config.Value.MapEnabled = request == 2;
            save = true;
        }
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
            int slot = Slot(i)*4;
            bool color = slot == 60*4;
            if (color && view.ReadInt32(slot) is < 1 or > 17) continue;
            int requestOffset = color ? 62*4 : 128+slot;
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
        if (view.ReadInt32(132) == 0) ShowSwitch(view.ReadInt32(4) != 0);
        if (save) config.Save();
    }

    public override void OnUnload()
    {
        Context.Tick.Pre -= Tick;
        mapSwitch?.Dispose();
        foreach (var key in keys) key?.Dispose();
        keys.Clear();
        view?.Dispose();
        file?.Dispose();
    }
}

