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
        if (settings.WorldMap.HDMap.ShowHDMap || settings.WorldMap.HDMap.MapShroud != 100 || !settings.WorldMap.HDMap.ShroudIslandBorders || settings.WorldMap.HDMap.DayNightMap ||
            typeof(WorldOptions).GetProperty("HDMapLinks") != null) throw new Exception("HD defaults");
        var fields = MapControls.Fields;
        if (settings.PlayerNameSize != 100) throw new Exception("Name scale default");
        if (!settings.WorldMap.MapTips || fields[62].Read(settings)!=1) throw new Exception("Map tips default");
        fields[62].Write(settings,0);
        if (settings.WorldMap.MapTips) throw new Exception("Map tips off");
        fields[62].Write(settings,1);
        if (!settings.Tracking.GlowButtonsAndLevers || fields[63].Read(settings)!=1) throw new Exception("Switch glow default");
        if (settings.WorldMap.Pins.Visibility != PinMode.RevealAll || (int)PinMode.Found != 3) throw new Exception("Pin mode default");
        fields[48].Write(settings,3);
        if (settings.WorldMap.Pins.Visibility != PinMode.Found || fields[48].Read(settings)!=3) throw new Exception("Pin mode found");
        fields[48].Write(settings,2);
        for (int step=0; step<=15; ++step) {
            fields[61].Write(settings,step);
            if (settings.PlayerNameSize!=step*10 || fields[61].Read(settings)!=step) throw new Exception("Name size");
        }
        if (settings.WorldMap.Pins.HoverNameSize != 100) throw new Exception("Hover name size default");
        for (int step=5; step<=15; ++step) {
            fields[65].Write(settings,step);
            if (settings.WorldMap.Pins.HoverNameSize!=step*10 || fields[65].Read(settings)!=step) throw new Exception("Hover name size");
        }
        int[] snapshot = {1,1,1,1,1,1,1,0,0,0,1,0,1,0,0,0,1,1,10,2,0,8,10,4,0,0,0, 2,1,0,1,2,0,1,2,0,2,130,1,0,0,20,45,1,0,1, 0,2,2,2,0,1,1,0,0,0,0,0,0, 1,0,10,1,1,0,12};
        int[] high = {2,10,2,6,2};
        for (int i=0; i<snapshot.Length; i++) fields[i].Write(settings,snapshot[i]);
        if (settings.LevelAreas.TintStrength!=10 || settings.Minimap.Opacity!=100 ||
            settings.Minimap.Rotation!=Orientation.CameraUp || settings.Minimap.BorderStyle!=MinimapBorder.Thin ||
            settings.LevelAreas.BorderStyle!=LevelBorder.Solid || !settings.DungeonMaps.ShowDungeonMaps ||
            settings.DungeonMaps.HideDungeonChests) throw new Exception("Section mapping");
        for (int i=0; i<snapshot.Length; i++) {
            if (MapControls.Slot(i)!=(i<20 ? i+1 : i==24 ? 29 : i==25 ? 31 : i==26 ? 60 : i>=46 ? 2149+i-46 : i>=27 ? 172+i-27 : i+4)) throw new Exception("Bridge slot");
            if (MapControls.RequestSlot(i)-MapControls.Slot(i)!=(i==26 ? 2 : i>=27 && i<46 ? 64 : 32)) throw new Exception("Request slot");
            int changed = i==61 ? 0 : i==65 ? 5 : i>=46 && i<51 ? (snapshot[i]==high[i-46] ? high[i-46]-1 : high[i-46]) : i>=27 && i<37 ? (snapshot[i]+1)%3 : i==37 ? 80 : i>=40 && i<=42 ? 10 : i==26 ? 16 : i>=21 && i<=23 ? 6 : i==17 ? 8 : i==18 ? 2 : i==19 ? 0 : 1-snapshot[i];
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
        Console.WriteLine("PASS: 66 independent settings, percentage scaling and retained level preferences");
        foreach (var section in new[]{"MapMarkerKeys","MapKeyAndFilters","FindOnMapKeys"})
            if (typeof(MapSettings).GetProperty(section)!=null) throw new Exception(section);
        var keys = File.ReadAllLines("bindings.txt");
        foreach (string line in keys) {
            int k=int.Parse(line);
            var chord=KeyChord.Parse(MapControls.DefaultKey(k));
            if(MapControls.Keyboard(chord)!=k+1) throw new Exception(line);
        }
        if(keys.Length!=43 || MapControls.Fields.Length!=66 ||
            MapControls.Pad(KeyChord.Parse("Pad:LT+Up"))!=65537 ||
            MapControls.Keyboard(KeyChord.Parse("None"))!=1) throw new Exception();
        var contexts = new MapControls.ShortcutContexts();
        var defaults=Array.ConvertAll(File.ReadAllLines("slots.txt"),int.Parse);
        var rows = new System.Collections.Generic.List<KeyBinding?>();
        for (int i=0; i<keys.Length; ++i) {
            var id = MapControls.Actions[i];
            var row = contexts.Register(id,MapControls.DefaultKey(int.Parse(keys[i])),MapControls.Label(id),defaults[(6*i)..(6*i+6)]);
            if (row == null && (contexts.Supported || !MapControls.NativeOnly(id))) throw new Exception("Missing "+id);
            if (row != null && row.Consume) throw new Exception("Consumed "+id);
            rows.Add(row);
        }
        if (rows[2]!.KeyboardKey.VirtualKey!=9 || rows[15]!.KeyboardKey.VirtualKey!='C')
            throw new Exception("Tab/C defaults");
        foreach (int area in new[]{2,3,4,5,6,1,2}) {
            contexts.Update(area,rows);
            foreach (int i in new[]{2,15,28,37,38,39,40,41}) {
                if (rows[i] is not KeyBinding row) continue;
                bool active = row.Enabled;
                if (contexts.Supported) {
                    var scope = typeof(KeyBinding).GetField("Scope", System.Reflection.BindingFlags.Instance |
                        System.Reflection.BindingFlags.NonPublic)!.GetValue(row)!;
                    var context = scope.GetType().GetProperty("Context")!.GetValue(scope)!;
                    active &= Equals(context.GetType().GetProperty("Active")!.GetValue(context),
                                     scope.GetType().GetProperty("Value")!.GetValue(scope));
                }
                bool expected = i switch { 28=>area==4, 37 or 38=>area is 2 or 3, 39=>area==5, 41=>area==6, _=>area is 3 or 5 or 6 };
                if (active!=expected || row.Consume) throw new Exception("Area "+area+" action "+MapControls.Actions[i]);
            }
        }
        contexts.Update(3,rows);
        if(rows[12]!.Enabled || !rows[16]!.Enabled) throw new Exception("World map");
        contexts.Update(11,rows);
        if(!rows[12]!.Enabled) throw new Exception("Dungeon");
        contexts.Update(4,rows);
        if(rows[16]!.Enabled || rows[21]!.Enabled || rows[42]?.Enabled==true) throw new Exception("Find");
        contexts.Update(18,rows);
        if(rows[6]!.Enabled || !rows[5]!.Enabled) throw new Exception("Hidden minimap");
        if (contexts.Supported) {
            if(!MapControls.ShortcutContexts.Slots) throw new Exception("Missing slots");
            for(int i=0;i<keys.Length;i++)
                if(MapControls.Pad(rows[i]!.PadKey)!=defaults[i*6+4]) throw new Exception("Controller "+MapControls.Actions[i]+" "+rows[i]!.PadKey);
            var edit=typeof(KeyBindings).GetMethod("EditSlot",System.Reflection.BindingFlags.Static|System.Reflection.BindingFlags.NonPublic)!;
            var values=new int[6];
            void Change(string slot,string? text) {
                if(!(bool)edit.Invoke(null,new object?[]{"worstmap.MinimapZoomIn",slot,text==null?null:KeyChord.Parse(text),false,0L})!) throw new Exception(slot);
                MapControls.ShortcutContexts.ReadSlots(rows[6],values,0);
            }
            Change("controller","Pad:LS+X");
            if(values[4]!=0x4041) throw new Exception("LS+X");
            Change("controller","None");
            Change("keyboard.alt1","J");
            Change("keyboard","None");
            if(values[0]!=1 || values[1]!='J'+1 || values[4]!=1) throw new Exception("Independent clear");
            Change("controller",null);
            if(values[4]!=0 || values[1]!='J'+1 || MapControls.Pad(rows[6]!.PadKey)!=129) throw new Exception("Reset");
            Change("keyboard.alt1",null);
            Change("keyboard",null);
            Console.WriteLine("PASS: controller defaults, alternate rebind, clear and reset");
        }
        Console.WriteLine("PASS: Tab and C pass through, contexts="+contexts.Supported);
        var engine=typeof(KeyBinding).Assembly.GetType("Kiln.UiEngine")!;
        var method=engine.GetMethod("Key",System.Reflection.BindingFlags.Public|System.Reflection.BindingFlags.Static)!;
        var record=method.GetParameters()[0].ParameterType.GetElementType()!;
        foreach(int area in new[]{2,3,4,2}) {
            contexts.Update(area,rows);
            foreach(uint vk in new uint[]{9,67}) {
                foreach(int down in new[]{1,0}) {
                    var ev=Activator.CreateInstance(record)!;
                    foreach(var field in record.GetFields(System.Reflection.BindingFlags.Public|System.Reflection.BindingFlags.NonPublic|System.Reflection.BindingFlags.Instance)) {
                        if(field.Name=="Vk"||field.Name=="Down")field.SetValue(ev,Convert.ChangeType(field.Name=="Vk"?vk:down,field.FieldType));
                    }
                    if ((bool)method.Invoke(null,new object[]{ev,-1,false}[..method.GetParameters().Length])!) throw new Exception("Key eaten "+vk);
                    var expected=down==1 && area==3;
                    if(contexts.Supported && vk==9 && rows[28]!.IsDown!=(area==4 && down==1))
                        throw new Exception("Find Tab context");
                    if(rows[vk==9?2:15]!.IsDown!=expected)throw new Exception("Unexpected state "+area+" "+vk+" "+down);
                }
            }
        }
        Console.WriteLine("PASS actual key dispatch");
        foreach (var row in rows) row?.Dispose();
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
        Console.WriteLine("PASS: " + (contexts.Supported ? "43 Kiln entries" : "29 Kiln entries and 14 local controls") + ", no competing primary defaults");
        Console.WriteLine("PASS: Kiln runtime round-tripped 43 keyboard defaults, pad chord and unbound key");
    }
}
