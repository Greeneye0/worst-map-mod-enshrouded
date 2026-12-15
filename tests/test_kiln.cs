using System;
using System.IO;
using Kiln;
using WorstMap;
class Test {
    static void Main(){
        if (MapControls.WithDefaults("MinimapZoomIn", "], NumPlus, Pad:RS+Up") != "Minimap zoom in (Num+, Pad RS+Up)" ||
            MapControls.WithDefaults("Glow", "G, NoPad") != MapControls.Label("Glow") ||
            !MapControls.WithDefaults("FindOnMap","NoKeys, Pad:LS+X").Contains("Pad LS+X"))
            throw new Exception("Extra map defaults");
        var settings = new MapSettings();
        if (settings.PreferredPlayerColor != PlayerTint.Red) throw new Exception("Preferred player color default");
        if (settings.WorldMap.ShowHDMap || settings.WorldMap.MapShroudPercent != 100 ||
            typeof(WorldOptions).GetProperty("HDMapLinks") != null) throw new Exception("HD defaults");
        var fields = MapControls.Fields;
        int[] snapshot = {1,1,1,1,1,1,1,0,0,0,1,0,1,0,0,0,1,1,10,2,0,8,10,4,0,0,0};
        for (int i=0; i<snapshot.Length; i++) fields[i].Write(settings,snapshot[i]);
        if (settings.LevelAreas.TintStrength!=10 || settings.Minimap.Opacity!=100 ||
            settings.Minimap.Rotation!=Orientation.CameraUp || settings.Minimap.BorderStyle!=MinimapBorder.Thin ||
            settings.LevelAreas.BorderStyle!=LevelBorder.Solid || !settings.DungeonMaps.ShowDungeonMaps ||
            settings.DungeonMaps.HideDungeonChests) throw new Exception("Section mapping");
        for (int i=0; i<snapshot.Length; i++) {
            if (MapControls.Slot(i)!=(i<20 ? i+1 : i==24 ? 29 : i==25 ? 31 : i==26 ? 60 : i+4)) throw new Exception("Bridge slot");
            int changed = i==26 ? 16 : i>=21 && i<=23 ? 6 : i==17 ? 8 : i==18 ? 2 : i==19 ? 0 : 1-snapshot[i];
            fields[i].Write(settings,changed);
            for (int j=0; j<snapshot.Length; j++)
                if (fields[j].Read(settings)!=(i==j ? changed : snapshot[j])) throw new Exception("Slot "+j);
            fields[i].Write(settings,snapshot[i]);
        }
        settings.LevelAreas.BorderStyle=LevelBorder.Dotted;
        settings.LevelAreas.ShowLevelAreas=true;
        settings.LevelAreas.ShowLevelAreas=false;
        if (fields[9].Read(settings)!=1 || fields[10].Read(settings)!=1 || fields[17].Read(settings)!=1)
            throw new Exception("Lost level area preferences");
        Console.WriteLine("PASS: 27 independent settings, percentage scaling and retained level preferences");
        foreach (var section in new[]{"MapMarkerKeys","MapKeyAndFilters","FindOnMapKeys"})
            if (typeof(MapSettings).GetProperty(section)!=null) throw new Exception(section);
        var keys = File.ReadAllLines("bindings.txt");
        foreach (string line in keys) {
            int k=int.Parse(line);
            var chord=KeyChord.Parse(MapControls.DefaultKey(k));
            if(MapControls.Keyboard(chord)!=k+1) throw new Exception(line);
        }
        if(keys.Length!=43 || MapControls.Fields.Length!=27 ||
            MapControls.Pad(KeyChord.Parse("Pad:LT+Up"))!=65537 ||
            MapControls.Keyboard(KeyChord.Parse("None"))!=1) throw new Exception();
        var used = new System.Collections.Generic.HashSet<int> { MapControls.Keyboard(KeyChord.Parse("PageUp")) };
        var labels = new System.Collections.Generic.HashSet<string>();
        for (int i=0;i<keys.Length;++i) {
            if (MapControls.NativeOnly(MapControls.Actions[i])) continue;
            string id = MapControls.Actions[i], label = MapControls.Label(id);
            if (label == id || !labels.Add(label) || label.Length > 40)
                throw new Exception("Missing, repeated or long label for "+id);
            if (!used.Add(int.Parse(keys[i])+1))
                throw new Exception("Unexpected conflict on "+MapControls.Actions[i]);
        }
        if (!MapControls.Label("Glow").Contains("Double-tap") || !MapControls.Label("MinimapMouse").Contains("Hold"))
            throw new Exception("Missing gestures");
        Console.WriteLine("PASS: 29 unique action labels with double-tap and hold instructions");
        if (used.Count != 30 || labels.Count != 29) throw new Exception("Local bindings");
        Console.WriteLine("PASS: 29 Keys entries, 14 local controls, no competing defaults including chat");
        Console.WriteLine("PASS: Kiln runtime round-tripped 43 keyboard defaults, pad chord and unbound key");
    }
}
