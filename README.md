# In Game Map Markers and Mini Map — The Worst Map Mod (Enshrouded)

Find resources and places with searchable world map markers and a customizable minimap. The map now shows the exact Shroud percentage shared with HD Map.

## One ZIP for standalone and Kiln

Download **The-Worst-Map-Mod-1.5.7.zip** from [Releases](https://github.com/Greeneye0/worst-map-mod-enshrouded/releases/latest). Kiln is optional. Choose one method.

**Standalone** — Close the game and copy `dbgcore.dll` and the `greeneye` folder beside `enshrouded.exe`. On Linux or Steam Deck, follow `LINUX.txt`.

**Kiln** — Close the game. In your Kiln profile, choose **Add Mod** and select the unopened ZIP. Keep the Greeneye entry enabled to run the mod. Enable the settings entry named **The Worst Map Mod** to use Kiln’s controls, or turn off just that entry for the original controls. Kiln includes the Greeneye runtime by default. If you disabled it, include it again in the runtime installer. Launch through Kiln and enter a world before checking or changing settings. The main menu may show defaults until the first sync.

### Switching from standalone to Kiln

1. Close Enshrouded. Leave the `greeneye` folder in place so the mod can keep using your settings and player data.
2. On Windows, if you're moving all your Greeneye mods to Kiln, move the standalone Greeneye loader (`dbgcore.dll`) out of the game folder. If another mod still needs it, leave it in place and check that mod's instructions before switching.
3. Follow the Kiln steps above.

**Already using Kiln?** Import the updated ZIP into the same profile with **Add Mod**. Keep Greeneye enabled. Your Kiln settings entry can stay off if you prefer the original controls.

![The Worst Map Mod](dist/nexus/images/00-header.jpg)

![The world map with every marker and the Map Key & Filters panel](dist/nexus/images/01-full-map.jpg)

![Mining: every ore deposit](dist/nexus/images/12-mining.jpg)

![Trees: forests by type](dist/nexus/images/15-trees.jpg)

![Fog modes](dist/nexus/images/05-fog-modes.jpg)

![Minimap](dist/nexus/images/06-minimap-setup.jpg)

- **Every marker on the world map**: spires, altars, sanctums, vaults, lairs, towns, camps, mines, caves, garrisons, quests, lore rumors, graves, and all 449 gold and 1031 silver chests.
- **Mining, Materials, Plants, Bait and Trees**: every ore deposit (21 kinds), material, wild beehive, plant patch and bait spot, read from the game's own world files, on the world map, the minimap and in Find; every forest drawn as a shape in its tree type's colour.
- **Map Key & Filters panel** drawn with the game's own UI pieces: icon, count and ON/OFF per marker type, whole categories, custom pin filters, completed quests, SHOW ALL / HIDE ALL. It scrolls; Tab folds it away.
- **Two more zoom steps out** on the world map.
- **Find on the map** (Shift+F): type a name or a kind of place and the map moves to show the matches.
- **Settings** (the cog): fog modes (EXPLORED, HYBRID, REVEAL ALL), pin modes (FOUND: only what you've found yourself; EXPLORED: only where you've been; HYBRID: grayed in unexplored land; REVEAL ALL), custom marker size, the size of the names you point at, and minimap options (a thin border, and hiding the info bar under it).
- **Shroud Root Progress** (Settings > World Map, off by default): the Shroud of destroyed Shroud Roots in green, the Shroud of roots still standing in red, and each root's marker in the same color, on the World Map and the minimap. Point at a root's marker on the World Map to light up all the Shroud that belongs to it. The setting appears only while [Deshrouded](https://www.nexusmods.com/enshrouded/mods/518) runs with its own Shroud Root Progress turned on.
- TRACKING & COMPLETION. Choose Hide, Grayed Out or Show for each category.
  Show keeps the usual pin color. Fog, region and Map Key filters still apply.
  Completed places have separate world map and minimap options. Chest visibility
  on the minimap and in Glow is independent of world and dungeon map visibility.
  Glow skips looted chests and defeated bosses. It also lights buttons, levers,
  pressure plates and targets not pressed yet (Glow buttons and levers), and your
  tombstone while Player Grave is on. What you open, press or pick up stops
  glowing at once.
- **Rename Altar** in a Flame Altar's menu on the world map opens the game's own rename window.
- RESPAWN TRACKING. Use - and + to adjust the estimated minutes away for
  chests and clams, bosses and Fell Summoning Stones. Click the value to restore
  30 minutes. At zero (Permanent), the completion mode applies indefinitely.
  Keep check controls the tick after reset. Turning it off preserves your history.
  These settings affect the map only. They do not change game spawns.
  The optional Kiln companion mirrors these under Tracking and Respawn.
- Map Key counts show how many locations you still need to complete out of the
  total, including locations hidden by filters. Hover the row for a breakdown.
  Hover marked pins for timing. A reset can restore color without changing counts.
- Fell Summoning Stones count when the summoned enemy is defeated. Their timer
  estimates a marker reset. It cannot tell if you have the materials to summon.
- Hourglass Capsule under Shroud & Vaults shows eight known sites plus intact capsules the game has loaded within 75 m horizontally. Nearby detections disappear when you leave range. A site marker does not guarantee a refill is still there.
- **HUD minimap** with the World Map's terrain, a compass, the time of day or the weather, other players as colored arrows, and up/down arrows on nearby chests above or below you: hold Shift + Alt to drag it, resize it from the bottom-right corner and zoom with the wheel. `[` and `]` zoom any time.
- **All 15 game languages**: the mod's text follows the language set in the game (or `Language=` in `minimap_config.ini`). Translations are my own; corrections welcome.
- Client only. Works in single player, hosted games and on any server, with nothing installed on the server.

Download and install instructions: [Nexus Mods page](https://www.nexusmods.com/enshrouded/mods/220). The player-facing readme is [dist/README.txt](dist/README.txt).

## Building

Needs Visual Studio 2022 Build Tools (x64).

```
build.bat   -> bin\loader\unlock-map-markers.dll and mod.json, then runs tests\test_patches.cpp
               (checks every byte patch site against the installed game and server executables)
deploy.py   -> installs the build into the game's greeneye\unlock-map-markers\ (game closed)
```

The mod runs through the Greeneye Loader (API 2, `src/greeneye.h`). All hooks go through the loader, which chains onto other mods' hooks instead of overwriting them (`src/jumppatch.h`). Every detour holds a `greeneye::Lease`, so the mod can be hot reloaded while idle. Code sites are found by unique signature. A site that doesn't match is skipped and logged instead of patched.

- `src/main.cpp`: start-up, byte patches (`src/patches.h`) that send every marker to the map UI.
- `src/map_key_panel.cpp`: the panel, Find, fog modes and the minimap.
- `src/lang.cpp`: the mod's text in every language, language detection (the game's own text, then Steam's game language) and text widths.
- `src/chest_spawns.h`: chest spawn table.
- `src/minimap_art.h`: the minimap frame, tray, N medallion and weather icons as solid rects, generated from
  the vector art in `art/` by `art/gen_minimap_art.py` (needs Microsoft Edge to render the SVG).

## License

MIT, see [LICENSE](LICENSE). Made with the help of AI (Claude by Anthropic, OpenAI Codex and Google Antigravity).

## Keys and controller

`[Keys]` in `minimap_config.ini` holds every key and controller button; edits apply within two seconds. A value is keys
with `Shift+`, `Ctrl+`, `Alt+`, then `Pad:` chords after a comma (`G, Pad:LB+A`); `NoPad`, `NoKeys`, `None` turn things off.

| Setting | Default | Does |
|---|---|---|
| `PanelToggle` | `Tab` | fold the Map Key |
| `Glow` | `G, Pad:LB+A` | pressed twice: outline nearby chests, notes, bosses, switches and your tombstone |
| `MinimapMouse` | `Shift+Alt` | held: the minimap takes the mouse |
| `FindOnMap` | `Shift+F, Pad:LS+X` | open Find on the World Map |
| `MapZoomIn`, `MapZoomOut` | `NumPlus, PageUp`; `NumMinus, PageDown` | zoom the World Map |
| `MinimapZoomIn`, `MinimapZoomOut` | `], NumPlus, Pad:RS+Up`; `[, NumMinus, Pad:RS+Down` | zoom the minimap |
| `FilterUndo`, `FilterRedo` | `Ctrl+Z, Pad:RS+Left`; `Ctrl+Y, Ctrl+Shift+Z, Pad:RS+Right` | undo and redo Map Key changes; a message names the filters changed and ON or OFF |
| `HallRecenter` | `C, Pad:LS` | recentre on you in a dungeon map |
| `ModOnOff` | `Ctrl+Shift+F12` | switch the mod off and on |
| `ChestClick`, `HideRowClick`, `RegionOnlyClick` | `Ctrl`, `Alt`, `Ctrl` | held with a click: mark a chest, boss, lore note or unique item (`ChestClick` on any other marker hides its row, like `HideRowClick`), hide a marker's row, show one region; marks and hiding show a message of what changed |
| `CopyPosition` | `Mouse3` | copy the map position |
| `MarkChestPad`, `HideRowPad` | `Pad:RS+Up`, `Pad:RS+Down` | on the World Map: what `ChestClick` and `HideRowClick` do, at the middle of the view |
| `MapKeyEnter`, `MapKeyBack`, `MapKeyClick` | `View`, `B`, `A` | the Map Key on a controller |
| `MapKeyUp`, `MapKeyDown`, `MapKeyLeft`, `MapKeyRight` | D-pad | move through the Map Key |
| `FindClose`, `FindConfirm` | `Esc, Pad:B`; `Enter, Pad:A` | in Find |
| `FindNext`, `FindPrevious`, `FindUp`, `FindDown`, `FindPageUp`, `FindPageDown`, `FindFilters` | `Tab`, `Shift+Tab`, `Up, Pad:Up`, `Down, Pad:Down`, `PageUp`, `PageDown`, `F2, Ctrl+F` | in Find |

`[Chests] InteractKey` is the key that marks a chest looted; on a controller it follows the game's Interact button.
Other clicks and drags on the map and minimap stay on the mouse.

## Building the optional controls

Run `kiln/build.ps1` with the .NET SDK and Kiln installed to build the optional controls. The standalone build needs neither.
