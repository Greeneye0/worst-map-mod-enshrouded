IN GAME MAP MARKERS AND MINI MAP - THE WORST MAP MOD  -  Enshrouded mod, version 1.5.7
=========================================================================================

Every marker on the world map, every ore deposit, material, plant, bait spot and forest, every
creature's spawn points, lore notes and bosses, a Map Key & Filters panel, Find on the map, fog and pin modes, looted chests,
a minimap on your HUD, and G G to make what's nearby glow through walls.


OPTIONAL KILN CONTROLS
----------------------
In Kiln, import the universal ZIP and keep Greeneye enabled. For Kiln controls, enable
the settings entry named The Worst Map Mod
in the client profile. The Greeneye runtime component must be installed in Kiln.
After entering a world, use Kiln > Keys for map shortcuts and Kiln > Settings >
The Worst Map Mod for map options. Map Enabled pauses or resumes the mod.
If you unbound Tab or C as a workaround, reassign Show or hide map filters to Tab
and Recenter the map to C in Kiln > Keys. Updates preserve your bindings.
Disable both entries in the launcher to skip loading them on the next start.
The normal Greeneye download works on its own and does not require Kiln.

INSTALL
-------
1. Close Enshrouded.
2. In Steam: right-click Enshrouded > Manage > Browse local files.
   This opens the game folder (the one with enshrouded.exe), usually
   C:\Program Files (x86)\Steam\steamapps\common\Enshrouded
3. Copy everything from this zip into that folder, keeping the folders:
       dbgcore.dll                                        next to enshrouded.exe
       greeneye\unlock-map-markers\unlock-map-markers.dll
       greeneye\unlock-map-markers\mod.json
4. Start the game and open the map (M).

Client only: install it on your own game. It works in single player, when you host, and on
any dedicated server, with nothing installed on the server. Other players don't need it.

Vortex: "Mod Manager Download" works with Vortex's Enshrouded extension 0.4.1 or newer, which
puts the Greeneye Loader in place for you.

Linux (Steam Deck, Proton, Wine): after copying the files,
1. rename dbgcore.dll to dinput8.dll (Wine never loads the name dbgcore.dll), and
2. in Steam, right-click Enshrouded > Properties > Launch Options and enter
       WINEDLLOVERRIDES="dinput8=n,b" %command%
greeneye\linux\LINUX.txt has the full guide: Lutris, plain Wine, dedicated servers, and what
to do when another mod already uses dinput8.dll.


THE MAP KEY & FILTERS PANEL
---------------------------
On the right of the world map.
- Every marker type has a row with its icon, how many there are, and an ON/OFF switch.
  Click a row to show or hide that type.
- Ctrl + click a row, custom pin icon or category name to show only that selection. Repeat to
  restore the original filters. Switch directly between selections. Manual changes become the
  next starting point. Show Only ignores all locks and leaves the padlocks unchanged. Ctrl+Z also works. Uses [Keys] RegionOnlyClick.
- On the World Map, right-click a point marker row to center and pulse the nearest match.
  Right-click it again within 14 seconds for the next match. Click the pulsing marker for
  Set as Waypoint. Like Find, this can turn on a hidden row. Trees and Ground are area layers.
- Pause over a row, header or the search box for shortcuts.
- SHOW ALL / HIDE ALL at the top switch every marker type at once.
- Search this list, under them: type part of a row's name and only the matching rows show,
  their sections opened (folded or locked ones too). Esc or the x clears it. From 3 letters it
  also finds places by their name (a lore note, a boss, a place, a pin): the row they're in
  shows with that name after it, even when the row is off. Enter opens Find with that search. Ctrl + Enter
  jumps straight to the nearest top match. Right-click the box to recall your last five submitted
  Map Key searches in this world session. Short queries and long labels can omit the count.
- REGIONS, under them (with Settings > Filters > Region Filter on): a row per region in level
  order (Springlands, Revelwood, Blackmire, Nomad Highlands, Kindlewastes, Albaneve Summits,
  Veilwater Basin, Cinder's Cradle), each with its own ON / OFF, in a drawer + / - folds away.
  Click the row's name to switch them all on or all off; Ctrl + click a region to show only that
  one. Pins outside the regions that are on are dimmed (DIM) or not shown at all (HIDE), and their
  borders are drawn as a dotted gold line. Quest pins, lore rumors and your own pins always show.
- Click a category header (FAST TRAVEL & ALTARS, SHROUD & VAULTS, WORLD & RESOURCES, MINING,
  MATERIALS, PLANTS, BAIT, TREES, QUESTS & RUMORS, CREATURES) to switch the whole category, or + / - to
  fold it; folded categories stay folded the next time you play. Drag a category header up
  or down to move the category; the order is remembered.
- The rows in each category are sorted by name in your language.
- The mouse wheel or the scroll bar scrolls the list.
- Click one of the mod's own icons (a collectible, an ore, a Wooden Chest) for Send Ping and
  Set as Waypoint. Press on a pin and drag to pan the map.
- Mark a place done: Ctrl + left click a town, camp, sanctum, vault or other place for a check
  mark; again clears it. Marked places follow Completed Places in SETTINGS.
- Hide a marker's row from the map: Alt + left click the marker. Ctrl+Z undoes a filter change and Ctrl+Y redoes it.
- Filter presets: the 1 2 3 4 5 buttons under Show All / Hide All. Click one to apply it,
  Ctrl + click (or Ctrl+Alt+1 to Ctrl+Alt+5) to save your current filters and map settings into it, right click to rename
  it. Everything in SETTINGS is kept except the minimap's place, size and zoom. Alt+1 to Alt+5 apply them from the map; on a controller LT + Left/Right steps through
  them. They start as Chests, Mining, Exploring, Bosses and Plants.
  In [Keys], SavePresetClick changes the preset modifier independently of ChestClick (mark a pin)
  and RegionOnlyClick (isolate a filter). All three default to Ctrl. TWMM handles these shortcuts even with Kiln installed.
  On a controller see CONTROLLERS.
- CUSTOM PINS: click a pin icon to show or hide your own map pins of that kind.
- Tab or the - button at the top folds the whole panel away. The cog opens SETTINGS.
  To use another key than Tab, set PanelToggle= under [Keys] in
  greeneye\unlock-map-markers\minimap_config.ini: a letter, a digit, F1 to F12, CapsLock,
  Backquote, Insert, Delete, Home, End, or None for no key. Under [Keys] too: Glow= (G G's
  key, G at first) and MinimapMouse= (the keys held for the minimap's mouse, Shift+Alt at
  first: up to three of Shift, Ctrl, Alt and a key, joined with +).
- Every gold and silver chest in the world is included: all 449 gold and 1031 silver
  chests have their own filter rows. WOODEN CHEST (World & Resources, off at first): the
  world's 1561 wooden chests, wooden sarcophagi and locked wooden chests. The Hollow Halls' 66
  end-room sarcophagi have their own Dungeon Spoils Chests row.
- FILTER LOCKS: the padlock left of a switch locks that filter. A locked filter keeps its ON
  or OFF through SHOW ALL / HIDE ALL, reloads and updates (a locked category also keeps it
  open or closed); you can still click it. Hold SHOW ALL or HIDE ALL to change locked
  filters too. Settings > Filter Locks > Remove All unlocks everything.
- LORE NOTES (QUESTS & RUMORS): every note and diary in the world, 574. Notes you've read
  follow Settings > Tracking & Completion > Read lore; unread ones are drawn
  bigger on an amber ring so they stand out. Hover one for its title. Ctrl + left click one
  to mark it read (or not read) by hand, saved per character.
- BOSSES (WORLD & RESOURCES): the world's bosses, named like their health bar. A boss you've
  beaten gets a check. By default it returns to full color after an estimated 30 minutes
  away or when seen alive. Set Boss reset to Permanent to keep it marked. The
  game keeps no record of beating some of them, and the mod can't see the Fell Critter Queens and
  the Fog Predator: Ctrl + left click a boss on the map to step it: beaten (grayed), came back
  (check mark only), never beaten. The beaten marks are saved per character, the timers per world.
- UNIQUE WEAPONS and UNIQUE EQUIPMENT (WORLD & RESOURCES): the one-of-a-kind weapons (40, like
  the Wailing Blade and Talion's Bow) and rings and gear (16, like the Gemini Ring and the
  Flaming Gauntlets), each at the chest or place it is in, with its own icon and name. It
  counts as found once you've picked it up, however (an enemy's drop, a loot mod), or its gold
  or silver chest is looted; Ctrl + left click one to mark it found by hand, saved per
  character. Find (Shift + F) finds them by name.
- COLLECTIBLES (WORLD & RESOURCES): the journal's collectibles, 133, lying in the world or in a
  chest: fossils, skeleton pieces, the bard's paintings, Drak reliefs, mosaic and map pieces,
  meteorites and more, each with its own icon and name. Found once you've picked it up (or its
  chest is looted); Ctrl + left click one to mark it found by hand (saved per character). Find
  finds them by name.
- COSMETICS (WORLD & RESOURCES): the cosmetic set pieces placed in the world, 115: Efflorescent
  Hope, Mothling, Royal, Winterly, Hollow's Eve and the other sets, each piece with its own icon and
  name. Found once you've picked it up (or its chest is looted); Ctrl + left click one to mark it
  found by hand (saved per character).
- FELL SUMMONING STONES (WORLD & RESOURCES): the 45 stones where Shroud Spores conjure a Fell
  enemy, one tier per region.
- RETURN BEACONS (SHROUD & VAULTS): all 282.
- WATER SOURCE (WORLD & RESOURCES) also shows the world's wells and water barrels you can
  drink from, and the wells and barrels you build (remembered per world).


G G: WHAT'S NEARBY GLOWS
------------------------
Press G twice quickly while playing. For 14 seconds everything within 75 m that isn't done
yet glows through walls and floors: unlooted gold, silver and wooden chests, unread lore notes,
bosses you haven't beaten, and what the quests you're on want there (the quest's item or
place, with its quest icon), while their filters are on. They pulse on the world map and the
minimap too.
Buttons, levers, pressure plates and targets not pressed yet glow as well (Glow buttons and levers
in SETTINGS), and so do your tombstones while Player Grave is on. What you open, press, read or
pick up goes dark right away.
Vein sight: the ore and materials of the Mining and Materials rows you have on show for 30
seconds too, for the deposits the map shows near you. Out to 50 m each vein is outlined on
screen in its ore's color, with the deposit's icon in its middle.
Within 10 m of where you pressed it, the ore of the Mining rows you have on also shows through
the rock for 5 seconds, as see-through shaded surfaces in its ore's color.


MINING, MATERIALS, PLANTS, BAIT, TREES AND GROUND
-------------------------------------------------
Read from the game's own world files, so every spot is where the game put it.
- MINING: every ore deposit, 21 kinds (copper, iron, silver, gold, sulfur, salt...), 7,452 in
  all.
- MATERIALS: farm soil, fertilised farm soil, flower soil, twigs, bones, tar, toxic slime, luminous growth, ice,
  gold coins, archaic essence, Pearl: the underwater clams, tracked like chests once opened, and Beehive: the
  wild hives in trees that drop honey and wax.
- PLANTS: 30 harvestable plants, as patches, and each region's night plants (Midnight Lily,
  Gloomberry, Calla Luna, Shadowbloom, Glimmer Gentian, Stapelia Starflower, Passionflower,
  Gleam Root) where they grow at night.
- BAIT: fireflies, grasshoppers, pillbugs, frogs and more.
- TREES: each forest as a heat map in its tree type's color, as thick as its trees grow,
  18 types; the big ones carry their name.
- GROUND: the rock and sand recipes ask for (Granite, Basalt, Cinder Rock, Shell Limestone,
  Sandstone, Revelwood Stone, Blackmire Stone, Fine Sand, Sand, Veilwater Basin Sand, Cinder's
  Cradle Sand, Moss) as heat maps where they make up the ground.
  Roads and Surface Water (under GROUND): every road on the island, and its lakes, rivers
  and pools as the world starts out, on the World Map and the minimap.
Each kind has its own row, all off at first. Hover an icon on the world map for its name.
Deposits, materials, plants and bait also show on the minimap and in Find.


CREATURES
---------
Where every creature spawns, read from the game's world files: 136 kinds, from the animals you
can tame (Flightless Redtail, Common Goat, Fae Deer, Yak...) and the wildlife to the Fell,
Scavengers, Vukah, Drak'Dal, the Hollow and the Ancient Constructs. Each has its own row in the
CREATURES category, all off at first, with the game's own names; type a name in the Map Key's
search to find it. Spawn points close together make one marker. Creatures also show on the
minimap. Bosses keep their own Boss row.

Nearby Creatures Only (SETTINGS > Minimap) shows the live creatures within 75 m on the minimap
instead of their spawn points, each with a height arrow, and a ring while an enemy fights you
(red) or searches for you (amber). G G then outlines them through walls. Hide on World Map,
under it, keeps their spawn points off the World Map too, except the creatures Find is looking for.


MAP DESK
--------
The World Map lies on a painted cartographer's desk that pans and zooms with it: a gold frame,
a lantern with a soft blue glow, a 3D compass that holds north and swings when you drag the
map, scrolls, a dish of map pins and two survivor notes in the game's language. With it on,
panning stops at the map's edges at every zoom. SETTINGS > Look > Map Desk turns it off; it
starts on only with the game's Ultra graphics preset.


FIND ON THE MAP (Shift+F)
-------------------------
On the world map, press Shift+F or click FIND. Type a name or a kind of place ("gold",
"spire", "garrison"). The list shows every match with its region, its distance from you,
and [Locked] if you haven't unlocked it yet. Click a result twice, double-click it, or press
Enter, and the map moves to show it. "All Matching Places - Zoom to fit" (or Enter with
nothing selected) shows every match at once.
- Words in any order: "chest gold" finds the Gold Chests. Names holding the whole text come first,
  then every word, then only some of them. Enter with nothing selected shows the best matches.
- Exact match (Ctrl+E or the controller's Y) keeps only names holding the whole text.
- F2 (or Ctrl+F) switches whether Find skips marker types you've hidden with the filters.
  Pick a result a filter hides and the Map Key opens its row and flashes it.
- Lore notes and bosses are found by their own names.
- Items the game always puts in one chest or container are found by their names too (ghost
  glider): the result is that chest. Random chest loot isn't known ahead.
- Esc closes it (Shift+F types a capital F in the search).


WORLD MAP ZOOM KEYS
-------------------
On the world map, Page Up / Page Down (or numpad + and -) zoom in and out one step, keeping
the map where it is.


SETTINGS
--------
The cog on the Map Key (and the one under the minimap) opens SETTINGS:
- FOG:
    EXPLORED     the game's own fog: you only see where you've been.
    HYBRID       the whole map is drawn, unexplored land under a light fog.
    REVEAL ALL   no fog at all.
- PINS:
    FOUND        only the places you've found yourself.
    EXPLORED     pins only where you've been.
    HYBRID       pins in unexplored land are grayed out.
    REVEAL ALL   every pin.
  EXPLORED also keeps everything the game itself shows in land still fogged: places it
  knows of, places you've discovered, and lore rumor hints. With EXPLORED and HYBRID, a place
  you haven't discovered yet (the game would hide it) is grayed out, on the world map and the
  minimap, even where the fog is cleared; REVEAL ALL shows it in full color.
Alt+Shift+M (or LB + D-pad Down on a controller; OpenSettings under [Keys]) opens SETTINGS while
you play, even with the minimap and its info bar off.
Shift + middle-click on the map to ping the cursor location. Plain middle-click copies coordinates.
Pan away from a ping and a gold pointer at the map edge shows its direction. Hover for distance or click to dismiss it.
With the map closed, hold Shift + middle mouse to aim. Release the middle button or
left-click to ping. White means terrain, cyan means an object, gold locks onto a nearby creature, and gray
means no target. Your ping follows the creature on your screen until it dies, leaves
range or the ping expires. Other players receive the original position. Rebind in
Kiln Keys or set AimPing=None under [Keys] to turn it off.

Alt+Shift+H (or LB + D-pad Right; ToggleMinimap under [Keys]) hides the minimap and its info bar
while you play, for screenshots, and brings them back. It isn't saved: the next start shows them.
Below FOG and PINS the settings are grouped under WORLD MAP, MINIMAP, LOOK and FILTERS; click a
group's bar (- / +) to open it; one group is open at a time, and it stays open the next time.
The search box at the top narrows SETTINGS to the settings whose name holds what you type,
folded groups included; Esc clears it. While you type, the game and the other Greeneye mods
ignore the keyboard.
- Custom Marker Size   the size of your own pins.
- Map Tips   the key hints along the bottom of the world map. Off hides them; the keys keep working.
- Day and Night Map (under HD Map)   the HD map turns dark at nightfall and back at dawn. Off at
  first. Needs the HD Map add-on 1.3.0 or newer.
- Shroud Root Progress   the Shroud of destroyed Shroud Roots in green, the Shroud of roots still
  standing in red, and each root's marker in the same color, on both maps. Point at a root on the
  world map to light up all the Shroud it clears. Off at first. The row is there only while
  Deshrouded 1.1.0 or newer runs with its own Shroud Root Progress on.
- Show Minimap, Minimap Terrain, Minimap Icon (sun/moon or weather).
- Player name size under Minimap scales other players' names on both maps in 10% steps.
  Choose 0% to keep just their arrows, 100% for the original size or up to 150% to enlarge names.
  The game's own Vanilla World Map mode keeps its normal labels. Thanks to Oller222 for the suggestion!
- Minimap Opacity, under Show Minimap: how see-through the minimap and its info bar are, 20% to
  100% (100% at first). While you hold Shift+Alt to use the minimap it is drawn solid.
- World map scale and Minimap scale each add a distance scale at the bottom of that map.
  Both start off. The bar adjusts to zoom and is independent of quest and waypoint distances.
- Show distances adds distances to off-screen quest and waypoint icons. It starts off.
  Size ranges from 50% to 150% (default 80%). Text and background opacity each range from
  0% to 100% (defaults 100% and 40%). Set background opacity to 0% for text only.
  Setting text opacity to 0% hides both the text and its background. Icons stay visible.
- Minimap Rotation: NORTH UP, FACING UP (the minimap turns with your character; the N
  shows where north is), or CAMERA UP (it turns with the camera, so what's ahead on screen is up).
- Player Arrow: CHARACTER (as before) or CAMERA: your arrow on the minimap and the dungeon maps
  points the way the camera looks instead of the way your character faces. With NORTH UP the
  map stays still and only the arrow turns with the camera.
- Off the minimap: your waypoint and the quest you track in the Journal show on the minimap's
  edge until they come into range (with FACING UP, the N rides the edge too).
- Time Format: 1:00 PM or 13:00 for the minimap's clock (at first it follows Windows).
- Minimap Border: ORNATE or THIN (a fine line, so the map takes less room).
- Minimap Info Bar: off hides the bar under the minimap; the cog moves to the map's
  bottom-left corner, and [ and ] still zoom. With Show Minimap off and the info bar on, the
  bar (time, weather, cog) stays on screen by itself.
- TRACKING & COMPLETION. Choose Hide, Grayed Out or Show for each category.
  Show keeps the usual pin color. Fog, region and Map Key filters still apply.
  Completed places have separate world map and minimap options. Chest visibility
  on the minimap and in Glow is independent of world and dungeon map visibility.
  Glow skips looted chests and defeated bosses.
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
- Filter Locks         how many filters are locked; REMOVE ALL unlocks them.
- Nearby Creatures Only (MINIMAP), off at first: see CREATURES. Hide on World Map is under it.
- Map Desk (LOOK): see MAP DESK.
- Dungeon Maps (LOOK), on at first: the Hollow Hall, vault and spire maps; off, the map
  opens on the hall's entrance.
- Position (X, Y, Z) (MINIMAP), off at first: your position under the minimap (Y is your
  height) and, on the world map, the X and Z under the cursor. Click the copy button (or
  middle click the world map) to copy them, like "X 3215, Z 2051".
- Region Filter (FILTERS), off at first: the Map Key's REGIONS row (see above).
- Chests on World Map (WORLD MAP), Show at first: Hide keeps the gold, silver and wooden chests and
  Dungeon Spoils off the world map; they still show on the minimap, with G G and on dungeon maps.
- Fog Reveal Radius (WORLD MAP), 100% at first: how far round you the map's fog clears as you
  travel, 50% to 500% of the game's own (300 m across). What it clears stays cleared.
- Region Names (WORLD MAP), on at first: each region's name as a faint watermark on the world
  map, in the game's language.
- Stacked Pins List (WORLD MAP), off at first: rest the cursor on pins on top of each other and
  a card beside them lists every one; a row lights its pin, a click opens its menu.
- Hover Name Backgrounds (WORLD MAP), off at first: the dark panel behind a pin's name when you
  hover it. Off: the name alone, in the game's own style.
- Hover Name Size (WORLD MAP), 100% at first: the size of a hovered pin's name and of the lines
  under it, 50% to 150% of the game's own. Quests, rumors and Ancient Spires keep the game's.
- Level Areas (WORLD MAP), off at first: the world map in the areas of the enemies' levels, each
  tinted from green (low) through orange and red to purple and blue (high), with the borders
  between them and each area's level in a badge. Read from the levels the game gives its
  spawners, loot and props. Tint Strength, under it, sets how strongly the colors cover the map
  (10% to 80%, 50% at first); the borders and badges stay.
- Dotted Borders, under Level Areas, off at first: small dots along the level boundaries.
- Level Numbers, under Level Areas, on at first: off hides the level badges and leaves the tint
  and the borders.
- Vanilla World Map (LOOK), off at first: the world map exactly as the game draws it, as your
  friends without the mod see it (the game's markers, fog, zoom and filter menu; no Map Key or
  added pins). The minimap stays, and its cog (hold Shift + Alt so the cursor appears) is then
  the way to Settings.
- Vanilla Minimap (LOOK), under it: the minimap shows only what the game's world map shows,
  the game's own markers and the players, and none of the mod's chests, resources, lore notes,
  portals and the like.
Everything is remembered.


LOOTED CHESTS
-------------
Opening a chest marks it looted (Tracking & Completion). By default a refilled chest keeps
its check mark, so you can see which chests you've looted at least once. On the world map, Ctrl + left
click a chest to step it: looted, refilled (check mark only), never looted. Chests you opened
before installing the mod aren't known to it: they show until you open them again or Ctrl +
left click them. Players who have the mod share their looted chests: open one and it's marked
on their maps too.
With looted chests grayed out, hover a marked chest to see the estimated time left (minutes
and seconds), players nearby, altar protection, or a disabled timer. A player returning to
the area resets the countdown. Server conditions can change this estimate.
A looted chest refills by the game's own rule: the world is cut into 256 m squares, and 30
minutes after every player has left a square's range (258 m from each of its corners) the
game resets it. Its chests refill and its bosses come back. Chests in a Flame Altar's build
zone never come back. On a dedicated server the time you're away counts too, if the server's
clock kept running (one that stands still while nobody is on counts nothing). Looted chests
are saved per world in greeneye\unlock-map-markers\looted_chests.ini. In minimap_config.ini:
    [Chests]
    InteractKey=E          the key you open chests with
    RespawnMinutes=30      0: a looted chest stays looted on the map, even after it refills
    ResetRadius=0          meters; a player this close also holds the 30 minutes (0: only
                           the game's rule)


MINIMAP
-------
A minimap with the World Map's terrain, a compass, the time of day (or the weather) and its
zoom level on your HUD, under the Journal [J] tab at first. Cleared places and looted chests
show a check mark. A gold or silver chest, lore note, boss or mining or materials deposit
within 75 m that is 4 m or more above or below you gets a small green up or orange down caret,
and so do another player and a player grave (on the world map too).
- Hold Shift + Alt: the mouse cursor appears and the camera stops turning, so you can use
  the minimap without swinging your view or attacking.
    drag the minimap                 move it anywhere on screen
    drag its bottom-right corner     make it bigger or smaller
    mouse wheel                      zoom
    double-click the top star        put it back in its default place
- Zoom any time with [ and ] (or numpad - and +), or the - / + buttons under it. The cog
  next to them opens Settings (the cursor appears while it's open).
- Other Players (in the panel's QUESTS & RUMORS group) shows other players on the map, and on
  the minimap as colored arrows that point where they're heading.
- Preferred player color starts at red. Pick a color for your arrow and pings in World Map
  or Kiln. If it is taken, another color is used until your preference becomes available.
  Auto follows Town Portal or join order. Players running this version share preferences.
  Pan away from your player and the gold pointer on the rim shows the way back.
- World map and minimap scale bars are optional. Each stays the same width as you zoom.
  The number shows the distance covered by the bar.
- Town Portals (FAST TRAVEL & ALTARS): with the Town Portal mod, its open portals show on the
  map and the minimap in their owner's portal color.
- Position, size and zoom are saved in greeneye\unlock-map-markers\minimap_config.ini.


HOLLOW HALLS
------------
Inside a Hollow Hall the World Map shows that hall alone, seen from above in the game's own
textures: the floor you're on bright, the hall's other levels dimmed. It opens with the whole
hall in view, in a frame of its own. Its Return Beacons are numbered in the order you reach
them; the end room's chests are Dungeon Spoils (hover one for its name and the Ectoplasm it
takes to open). Overworld Map at the top (or Ctrl+D, LB + D-pad Up on a controller;
DungeonMapToggle under [Keys]) switches to the world, centered on the hall's entrance, and
back; C centers the hall on you. The catacombs under Fort Kelvin have one too.
Ancient Vaults and Spires get the same maps, a floor at a time: teleporters split them into
floors, and - Floor n / m + on the map (or Ctrl+Up/Down) picks one. Traps show live
(fireballs and sparks moving, spikes glowing as they come out, plates their switch turned
off), doors show locked, closed or open, and hovering a teleport pad shows its floor.
On the minimap, footprints show where you've walked in the last 10 minutes or 100 m. Outside, the world
map shows nothing of the Hollow Halls in the corner of the world they're carved in.


LANGUAGES
---------
The mod's text follows the game's language: English, German, French, Italian, Spanish,
Portuguese (Brazil), Polish, Russian, Ukrainian, Turkish, Japanese, Korean, Simplified Chinese,
Traditional Chinese and Thai. Marker and region names come from the game itself.
To use another language, set it in greeneye\unlock-map-markers\minimap_config.ini:
    [General]
    Language=auto          auto follows the game; or english, german, french, italian,
                           spanish, brazilian, polish, russian, ukrainian, turkish, japanese,
                           koreana, schinese, tchinese, thai
Restart the game after changing it. Translations are the author's own: corrections welcome.


GRAPHICS MEMORY
---------------
The game keeps the world map's textures in 128 MB of graphics memory, too little for the
whole map: its north was drawn dark, without sea. The mod gives them 256 MB. On a graphics
card short of memory, keep the game's 128 MB in greeneye\unlock-map-markers\minimap_config.ini:
    [General]
    PotatoPC=true
(change the PotatoPC=false line the mod wrote there; keep just one PotatoPC line).
Restart the game after changing it.


CONTROLLERS
-----------
Map Key with a controller: press View on the World Map to move the controller into the Map Key &
Filters panel; the D-pad steps between its rows and buttons, A clicks, B goes back to the map.
Xbox-style pads (XInput, Steam Input's too).

On the World Map, RS is pressing the right stick in, and the left stick moves the view:
- RS + D-pad Up: mark what is at the middle of the view looted, read or beaten (like Ctrl + click).
- RS + D-pad Down: hide its row (like Alt + click).
- RS + D-pad Left / Right: undo / redo a filter change.
[Keys] in minimap_config.ini rebinds them: MarkChestPad, HideRowPad, FilterUndo, FilterRedo.

The map tells gamepad from mouse, also for pads that are not XInput (Windows joysticks). If
opening the map plays the Windows device connect / disconnect sound, or the game has trouble
with a controller, a wheel or a virtual pad, turn the Windows joystick check off in
greeneye\unlock-map-markers\minimap_config.ini:
    [General]
    WindowsJoysticks=false
Restart the game after changing it.


UNINSTALL
---------
Delete greeneye\unlock-map-markers. If no other mod is left in the greeneye folder, delete
dbgcore.dll and the greeneye folder too.


GOOD TO KNOW
------------
- dbgcore.dll is the Greeneye Loader: it loads the mods in the greeneye folder (Find, Quick
  Deposit, Continue, Embervale Teleport and others share it) and forwards everything else to
  Windows' own dbgcore.dll.
- Works next to other mods. Where another mod hooks the same game function, this one chains
  onto its hook instead of replacing it.
- Made for the current game version. If a game update changes the code it patches, it
  skips that part instead of crashing, and the log says so.
- With the Find mod installed, Find on the map uses Find's own search box.
  With Find 1.2.14 or newer, what a Find search lights shows as gold stars on the World Map
  and the minimap until the search ends.
- Ctrl + Shift + F12 switches the whole mod off and on, to compare with the game as it is
  (best with the world map open).


TROUBLESHOOTING
---------------
If something doesn't work, please post these files with your report (all in the game folder):
- greeneye\unlock-map-markers\unlock_map_markers.log   what the mod found and patched
- greeneye\unlock-map-markers\unlock_map_markers.old.log  the log's earlier part, if there is one
- greeneye\loader.log                                  what the Greeneye Loader did

Nothing loads and greeneye\loader.log doesn't exist? Windows 11's Smart App Control blocks the
Greeneye Loader (dbgcore.dll) because it isn't code-signed; Windows shows "part of this app has
been blocked". The mods only run with Smart App Control off (Windows Security > App & browser
control > Smart App Control). Windows can't turn it back on later without a reinstall, so
decide before you switch it off.


CHANGES
-------
1.5.7
- HD Map: base photos now show your whole base, right up to its border. They used to fade out over the last 8 m. Open the World Map in your base to get the new photo (reported by spyke1021).
- Fell Summoning Stones: if the summoned enemy kills you, the stone now gets its check when you come back within 30 minutes and beat it (reported by IsaacOscar).
- Bosses are only checked off when they really die. Losing sight of one nearby, such as a boss in a cave below you, could count as a kill (reported by IsaacOscar).

1.5.6
- Hollow Halls: Return Beacons and other pins in the hall you're in now show in full color with the minimap off. They were gray with Pins on Hybrid, and hidden with Explored or Found (reported by IsaacOscar).
- Minimap Rotation > Camera Up: north on the minimap now matches the game's compass exactly. It was off by up to 9 degrees while you moved sideways, and lagged behind when the camera turned (reported by AM1908).
- Hiding the minimap with its shortcut, Alt+Shift+H (LB + D-pad Right on a controller), now shows a short message with the shortcut. Show Minimap in Settings then says Off, and turning it on brings the minimap back (thanks to a report by Tom646).

1.5.5
- The Weather text under the minimap works again. Since the game's December 1 update it always said "Clear", even in the rain (reported by ewabs).
- The coordinates under the minimap are now about as large as the time and shrink with the minimap (suggested by ewabs).
- Double-tap G: the lit tombstone now covers the real one exactly. It was smaller and turned another way (reported by IsaacOscar).

1.5.4
- HD Map: ready for HD Map 1.4.0, with new and sharper pictures of the whole world and an optional download with 8 pixels a meter for 4K screens (suggested by IsaacOscar).
- The HD map gets sharp about twice as fast after moving or zooming.
- Base photos: no more haze, dust or gray sky over your base, and night photos match the night map. A world with many bases no longer hitches when it loads. Older photos are taken again the next time you open the World Map there.
- Main quest "Complete All Beacon Dungeons": the beacon dungeons you still have to do now carry the quest's pin on the World Map and the minimap. The minimap's edge pin no longer leads back to a finished one.
- Places and creatures are up to date with the game's December 15 update: more night spawns of Fell Scouts, Fell Soldiers and Fell Sporeheads, new bosses, and the Circular Sawblades quest pin in its new place.
- Pins of loot that lies in a chest, like Exclusive Hollow Pants, now give Embervale Teleport the chest's exact spot (reported by FrostdevFelup).
- Kiln: the launcher tells you when a new version is out.

1.5.3
- Beehives on the map: a new Beehive row under Materials (off at first) shows the wild hives that drop honey and wax, on the World Map and the minimap (suggested by Offshade).
- New setting, Hover Name Size (Settings > World Map, and Kiln): 50% to 150% for the name of a pin you point at and the lines under it (suggested by Grosbrams).
- The name of a pin you point at is no longer drawn twice (reported by Grosbrams).
- Pins no longer cover the Flame level and the altar, craftspeople and water source counts at the bottom left of the World Map.

1.5.2
- G G: your tombstones glow in the shape of the stone, through walls too, instead of only showing an icon (suggested by IsaacOscar).
- G G: buttons, levers and targets that are already pressed no longer light up (suggested by IsaacOscar).
- G G: what you open, press, read or pick up while it glows goes dark right away (suggested by IsaacOscar).

1.5.1
- Icons beside a quest's or rumor's pin no longer shake or flicker on the World Map while you move the map or point at other pins (reported by SnowsongWolf).

1.5.0
- New: Shroud Root Progress (Settings > World Map). The World Map and minimap show the Shroud of destroyed Shroud Roots in green and the Shroud of roots still standing in red, with every root's marker in the same color. Point at a root on the World Map and all the Shroud it clears lights up. Needs Deshrouded 1.1.0 with its own Shroud Root Progress turned on.
- Shroud that Deshrouded cleared for good is gone from the HD map and minimap as well.
- New: PINS: FOUND shows only the places you've found yourself (suggested by TouToTheHouYo).
- New: double-tapping G also lights up buttons, levers, pressure plates, targets and your tombstones, through walls too (suggested by IsaacOscar).
- New: Rename Altar in the menu of your Flame Altars on the World Map (suggested by IsaacOscar).
- Dungeon maps show and copy the height (Y) along with X and Z.
- The map no longer gets stuck with a controller when the Stacked Pins List opens under the pointer (reported by wulfstar1).
- The mod's language follows the language set in the game, not only Steam's (reported by hshemaleh).
- HD Map: Base Photo > Update now works however you open the map. It was gray when a controller player got there through the inventory (reported by IsaacOscar).
- Kiln: a setting changed in the launcher now reaches the game, and the extra button in the pause menu is gone (thanks to a report by JoteRuso).

1.4.9
- HD Map: Base Photo > Update now also works in the Settings you open while playing, where it was always gray. The photo is taken the next time you open the World Map in that base (reported by IsaacOscar).
- HD Map: if you close the map before a photo you asked for is done, it's taken the next time you open the map there.
- HD Map: when you aren't in one of your bases, a line under Base Photo says so.

1.4.8
- HD Map: the HD map no longer turns itself off after two short sessions. Leaving the game normally doesn't count as a crash anymore, and after two real crashes in a row it stays off for one session only (thanks to a report by xdevourx).
- If your HD map disappeared after the last update, this update brings it back.

1.4.7
- HD Map: base photos keep their own colors. A base that fills the photo no longer turns green like the grass under it, and night photos lose their purple cast (reported by FWSWBN).

1.4.6
- HD Map: the open World Map no longer slows the game down. A check added in 1.4.5 could take 15 ms of every frame (reported by aerospace).
- HD Map: the pale borders around Shroud islands are smooth now instead of blocky (reported by IsaacOscar).

1.4.5
- Day and Night Map (Settings > World Map, under HD Map; off by default): the HD map turns dark at nightfall and back at dawn, on the world map and the minimap. Needs HD Map 1.3.0.
- Map Tips (Settings > World Map): turn it off to hide the key hints along the bottom of the world map. The keys keep working.
- Player name size (Settings > Minimap): make other players' names on both maps smaller or larger, or hide them and keep the arrows. Thanks to Oller222 for the suggestion!
- Filter presets now save the rest of your map settings too, such as HD Map, Map Tips and how the minimap looks. Save a preset again to add them. The minimap's place, size and zoom are not included.
- Added the wooden chest that was missing at the start of the game (reported by IsaacOscar).
- HD Map: a base photo is no longer retaken at every start of the game, only when it is ten minutes old. With Day and Night Map on, a midnight photo is taken as well.
- Reported bugs fixed: the map could stop moving with some controllers while the mouse cursor lay over the Map Key (Nosteratou).
- Reported bugs fixed: names of markers were often missing when using a controller (Nosteratou, IsaacOscar).
- Reported bugs fixed: typing C in a marker's name moved the map and closed the window (xdevourx).
- Reported bugs fixed: looted chests came back on the map after you moved a base or took down altars (tesjvcom).
- Reported bugs fixed: seven chests that a game update moved a little lost their looted marks (IsaacOscar). Marks an earlier version already dropped can't be brought back.
- Reported bugs fixed: the HD map could switch off and stay off until a restart (IsaacOscar).
- Fixed base photos of one world being removed or mixed up after switching to another.
- Optional Kiln settings: Day and Night Map, Map Tips and Player name size, with pictures.

1.4.4
- Kiln no longer warns about a clash when this mod and another Greeneye mod change the same game function: the Greeneye loader runs both. Needs Kiln 0.2.0-dev.33.15 or newer.

1.4.3
- New setting Shroud Island Borders (Settings > World Map, under HD Map): turn off the pale rim around ground that stands out of the Shroud on the HD map. Thanks to IsaacOscar for the suggestion and the translations in all 15 languages!
- Search results from Find no longer stay on the maps after Find is reloaded while the game runs; new searches show at once.
- Optional Kiln settings: Shroud Island Borders, and pictures for more settings (minimap rotation and border, level borders, distances, region filter, map desk).

1.4.2
- Hourglass Capsule now shows eight known sites, including five additional loose pickup locations. Nearby intact capsules also appear within 75 m on the world map, minimap and in Find. The count includes nearby detections without double-counting known sites. Thanks to Offshade and their husband for testing and reporting the missing markers.
- Find now includes nearby capsules when searching hidden categories and respects explored-area visibility when filtering.
- Fixed the minimap switching to a dungeon map while standing outside above a vault.

1.4.1
- Unmarking an automatically completed place such as the Blacksmith Ancient Vault now clears its check on both maps. World map and minimap visibility settings work independently.
- Marking or unmarking a chest-linked item no longer changes the chest's loot status.
- Dungeon Spoils now appear on the minimap even when the Gold Chest filter is off.
- Undo and redo restore the original marker and its reset timer, even if marking it hid the pin or another marker overlaps it.

1.4.0
- Added Hourglass Capsule under Shroud & Vaults. Turn it on to see Shroud time refills on the map and minimap, or search for Hourglass Capsule in Find. Thanks to Offshade for the suggestion!
- Choose Hide, Grayed Out or Show per category. Set completed places separately on the world map and minimap, adjust checkmark size and control chest visibility on the minimap and in Glow. Thanks to Pileot, NeesaLily, UnderQuestion, TheAzathos and huaonexus.
- Set separate reset estimates for chests and clams, bosses and Fell Summoning Stones. Choose Permanent to keep marks indefinitely or keep checks after a reset. Thanks to IsaacOscar, izisot, AnkuSol, Mesto84, Loling91 and Oshuka2242.
- Map Key counts show remaining progress out of the total. Hover a tracked row for details or a marked pin for reset information. These tracking settings are also available in Kiln.
- Fixed repeated loader warnings during terrain updates.

1.3.76
- Corrected chest markers and Glow locations, including the silver chest north of Fawnsong Frontier. Removed 47 obsolete positions and added 46 current ones.
- Updated locked chest types and loot tracking. Chests at unchanged locations keep their saved check marks and refill timers. New locations start unmarked.

1.3.75
- Fixed HD Map base photos not being taken since the December 15 game update. Open the World Map while standing in your base and the photo is renewed.
- New: Settings > World Map > Base Photo > Update (under HD Map) takes a fresh photo of the base you are standing in right away, instead of waiting for the 10 minute renewal. Needs the HD Map add-on.
- Reported bugs fixed: base photos staying outdated (Reaper8U).

1.3.74
- Fixed a crash when opening the map after hot-reloading The Worst Map Mod.
- Fixed Kiln shortcuts blocking Tab in the building materials menu and C for crouching during gameplay.
- In Kiln dev.33.7 and newer, Keys lets you rebind Find shortcuts and click modifiers, and change or clear alternate keys and controller buttons independently.
- Fixed controller shortcuts losing their left or right stick modifier in Kiln.
- Scoped filter presets, dungeon floors and minimap zoom to the screens where they work.
- Opening the map at an Ancient Spire summit now shows the world map even after using a dungeon view. Ctrl+D still switches maps.

1.3.73
- Optional Kiln bundle adds map controls to Kiln Settings and Keys. Pause and resume with Map Enabled.
- World Map > Level Areas > Dotted Borders offers small dots instead of solid borders.
- Fixed missing HD base photos in oversized merged build zones. Open the map near each altar to capture its surroundings.
- Minimap distances for off-screen quests and waypoints start off. Enable Show distances to customize them.
- Collected equipment and building block badges now follow Hide or Grayed Out. Ctrl-click a badge to mark or unmark it.

1.3.72
- Fixed the ornate minimap border stretching the map out of alignment with the player arrow and pins. Terrain, roads and markers now use the same scale.
- Fixed pings drawing outside the minimap frame.

1.3.71
- Choose Show Hint on a quest or lore pin for a clue. Show More Hint marks the target when its location is known. Double-tap G nearby to highlight it. Missed quests stay hidden.
- Manage Flame Altars from the map with server permission. Reactivate during the countdown. Upgraded altars and bases with four or more storage chests get an extra warning.
- Try the experimental 3D dungeon map. Rotate the view, switch floors or fly as a wisp. Dungeon maps also show more traps and switches.
- Level Areas now have smoother borders and matching colors.
- Improved dungeon floor ordering and chest targeting.
- Fixed pins drifting out of sync with the HD map while panning with Roads enabled.
- Fixed a base photo capture failure at high resolutions. The mod now fits the whole base into a smaller image when needed.
- The HD map shows small patches of safe ground above the Shroud more clearly. You can keep HD Map 1.1.0.
- Ctrl + click a row or category to isolate it, hiding even locked markers outside the selection. Repeat to restore your filters.
- Right-click a marker row to find the nearest match. Repeat within 14 seconds to cycle through matches.
- In Map Key search, Enter opens Find, Ctrl + Enter jumps to the nearest result, and right-click recalls recent searches.
- Hover over Map Key controls for shortcut hints and marked chests for estimated refill times.
- Off-screen waypoints and tracked quests show their distance on the minimap.
- Dungeon chests show one check mark. Map pins stay behind the shortcut text when it wraps to three rows.

1.3.70
- HD Map: when something went wrong while drawing the map, the HD Map could switch itself off
  until the game was restarted, though Settings still showed it on. It now comes back the next
  time you open the map, and the log names where the problem happened. Reported by IsaacOscar.

1.3.69
- HD Map: a new setting, Shroud on the Map (Settings > World Map, under HD Map), sets how much
  of the Shroud the HD World Map and minimap show, 0 to 100% (100% by default). With Deshrouded
  1.0.3 switched on it shows and changes Deshrouded's "Shroud on the map" value, so either menu
  moves the same setting. Suggested by IsaacOscar.
- HD Map: changing how much Shroud it shows, or reaching a new Flame level, no longer flashes
  the game's plain map while the new pictures are painted; the old ones stay until then.
- HD Map: the Shroud now also covers the narrow seams and pockets between and inside Shroud
  areas, and reaches a little past their edges as it does in the game, so lava there no longer
  shows through as red streaks.
- HD Map: sharper on high-resolution screens such as 4K. The map picked the picture detail by
  the game's interface scale instead of the screen's real pixels, so a 4K screen got half the
  detail the pictures have. It now goes by real pixels. Reported by IsaacOscar.
- HD Map: your own bases now show on it as they are. When you open the World Map while standing
  in one of your bases, the mod photographs that base from straight above and lays the photo
  over the add-on's picture. The camera moves behind the open map, so you never see it, and the
  photo is lit as at noon on your screen only (the time of day isn't changed for anyone). Opened
  again in a base, the photo is renewed every 10 minutes for what you built since. A base you
  remove is taken off the map. The photos are kept in greeneye\unlock-map-markers\hdpatches.bin.
- HD Map: ready for the sharper add-on pictures (HD Map add-on 1.1.0, 4 pixels a meter): more of
  them are kept on hand, so zooming back and forth stays sharp.
- HD Map: the Shroud's edges are soft now, as in the game, instead of a hard stepped line.
- HD Map: zooming is smoother. New detail fades in over the coarser picture instead of snapping
  in all at once, and a renewed picture fades in without a blurry moment first.
- HD Map: the pins no longer swim over the picture by a few pixels while you zoom.

1.3.68
- HD Map: with Deshrouded 1.0.2 on, the World Map and minimap show as much Shroud as its new
  "Shroud on the map" slider asks (none by default, as before).

1.3.67
- Embervale Teleport: holding on empty ground of the World Map no longer jumps to a marker you
  hovered before dragging the map (it landed about 350 m off).
- HD Map: the add-on's pictures are now also found when the game runs through Kiln, and in the
  game's greeneye\unlock-map-markers folder. Reported by SwampyDan.
- With the new mod Deshrouded (https://www.nexusmods.com/enshrouded/mods/518) switched on, the
  HD Map draws no Shroud.

1.3.66
- HD Map: Settings > World Map > HD Map draws the World Map and the minimap as a photo of
  Embervale taken from straight above. The pictures are a separate, optional download: HD Map
  and Mini Map - The Worst Addon (https://www.nexusmods.com/enshrouded/mods/515). Without it
  the setting is grayed out, and clicking it offers to open that page.
- Place names are no longer drawn across the World Map: towns, settlements and other places
  show their icon only.
- Roads and Surface Water no longer flicker while you zoom the World Map.

1.3.65
- Settings > Minimap > Player Arrow: Character or Camera. With Camera, your arrow on the
  minimap and the dungeon maps points the way the camera looks instead of the way your
  character faces. Requested by Offshade and SwampyDan.
- Settings > World Map > Level Numbers, under Level Areas: turn it off to keep the areas' tint
  and borders without the level badges. Requested by HadToRegister.

1.3.64
- Fixed for Kiln users: looted chests, settings and other saved map data could seem lost
  after updating the mod. When your own copy of the mod is in greeneye\, Kiln runs it from
  a new folder for every version, so each update started fresh. Saved files are now always
  kept in the mod's folder in greeneye\, whichever folder runs it, and what was saved in
  Kiln's older version folders is taken back in once.

1.3.63
- More stable: fixes for rare crashes and leaks in the Map Desk, the 3D dungeon view, the
  detailed dungeon maps, shared pins and the log files.
- If a future game update moves something the chest glow uses (G G and Find's glow through
  walls), only the glow switches off instead of the whole mod.

1.3.62
- Sturdier against game updates: if an update changes something the mod uses, only the
  features that need it switch off, the rest of the map keeps working, and the log says
  which ones are off.
Reported bugs fixed:
  - Steam Deck and Linux (Proton): the game crashed as soon as a dungeon map showed (Hollow
    Halls, Ancient Vaults, caves and the rest) (reported by Frag31337).

1.3.61
Reported bugs fixed:
  - The GROUND layers (roads, water and the rest), the Map Desk and the detailed dungeon maps
    could switch off and stay off after a short play session, or one where you opened the map
    or backpack often (reported by Maravae and IsaacOscar). Updating turns them back on.
  - The mod's safety check for new game versions took an ordinary short session for a crash. It
    now waits for two in a row, and a start that stops at the main menu doesn't count.

1.3.60
Reported bugs fixed:
  - The game crashed when the Bait rows of the Map Key came into view: scrolling the list,
    closing a category above them, or filter preset 5. For some it then crashed whenever
    the map opened (reported by Chester141, loikachu, Renbis, 0mgCholesterol, scyberdruid,
    Nov03 and others).
    The cause was a bug: the Grasshoppers icon left the game with the December 1 patch.
  - Pins: EXPLORED showed chests and other pins in places you haven't explored (reported by
    Vastator, Chester141, HariKari1 and JuSpartiate04).
  - A map icon the game no longer has is now left out instead of crashing the game.
  - Works with the Enshrouded hotfix of December 3, 2026.

1.3.59
- Updated for the game's December 1 patch.
- Dungeon maps for over 100 more places: caves, temples, crypts and other dungeons, and the
  floating islands of Cinder's Cradle.
- Dungeon maps are drawn in full detail from above, with their water, and the parts you haven't
  explored stay under fog (it follows your Fog setting; not yet in Hollow Halls).
- 3D dungeon view (feature preview, in progress): the 3D button beside Overworld Map turns the
  dungeon into a model you can spin. Left drag or W A S D moves it, right drag turns and tilts
  it, the mouse wheel zooms, C centers it on you, Reset View puts it back, and 2D or Esc returns
  to the flat map. Mouse and keyboard only for now.
- Dungeon floors follow the rooms you walk through, with one running number (Floor 3 / 7), and a
  player on another floor gets a mark.
- Share Custom Pins (Settings > Look, on by default): the custom pins you place show on the maps
  of other players who have the mod, and theirs on yours.
- Chests on Dungeon Maps (Settings > World Map, Show by default): Hide keeps chests off the
  dungeon maps.
- "Dungeon Map" in a dungeon pin's click menu opens that dungeon's map. With Hollow Halls
  Progression it sits above the Return Beacon list.
- Pins you place on a dungeon map stay on that map and floor.
- An Ancient Vault's entrance tower opens its own vault's map, and a vault's map is subtitled
  with its region ("Springlands Dungeon").
- A chest or creature you pick in Find shows on the map even when chests or creatures are hidden
  there, until your next pick.
- With Embervale Teleport, a teleport to a Return Beacon pin lands you beside the beacon instead
  of inside it.
- After the December 1 patch, opening the World Map could crash the game, pins sat off the
  terrain, your own arrow showed twice on the minimap, and the minimap blinked while G G was
  lit. All fixed.
- Typing g, [ or ] in the chat no longer switches G G or zooms the minimap.
- Comes with Greeneye Loader 1.2.5: installs with Vortex (Enshrouded extension 0.4.1 or newer)
  and runs on Linux (Steam Deck, Proton) as dinput8.dll: see greeneye\linux\LINUX.txt. Nothing
  changes on Windows.
Reported bugs fixed:
- Holding Ctrl to dodge and pressing D while playing: the game never got the D. Ctrl+D now only
  works on the map. Reported by poiuytre52 and Celphia26.

1.3.58
- Your waypoint's pin stays on the map when you turn its filter row off, so you can still click
  it to move or clear the waypoint. The rest of that row still hides.
- The Conservatory's flooded room, reached by swimming down from the halls above it, is now on
  the dungeon map and the minimap, and the minimap keeps showing the floor under you while you
  swim above it. The first Ancient Vault's central pool is mapped too.
Reported bugs fixed:
- Turning a filter row on or off could change how other pins looked until the map redrew: a fast
  travel point flipped between locked and unlocked (Cinder's Cradle - Citadel with Ancient
  Vault), and quest and rumor pins moved or came and went. Every row affected other pins this
  way. Reported by Ykses.
- A place shown as its quest's "!" (Drak'Dal Camp for The Good Old Days) got the place's own
  menu title, drawn one letter per line.
- A chest blown up in an earlier session, or before 1.3.56, kept its marker even with you
  standing beside it. It's now marked looted once you're near its spot. Reported by GillzaSVD.
- "Fell Summoning Stone" kept the English word "Fell" in Russian and six other languages. It now
  uses the game's own word for the Fell in each language. Reported by mano1b.

1.3.57
- Much lighter on frame rate. The game builds its interface four times for every frame it shows,
  and the mod drew its pins, minimap and art in all four; now it draws only in the one that
  reaches the screen. The minimap's frame and the info bar's art (thousands of tiny rectangles,
  drawn even with the minimap hidden) and the boss icon are now a few ready-made images. On the
  test PC the HUD went from about 67 to 86 FPS (about 92 with the mod off), and the World Map
  with every filter on from about 35 to 48 FPS.
- The game's own names on the World Map (quests, rumors, spires and places) now always draw over
  the mod's pins, and pins under a hovered name no longer disappear.
- Moving the World Map no longer leaves gray squares around it while the desk art loads.
- Zoomed far out, place names near the edge of the world stay inside the World Map's frame
  instead of running onto the desk.
Reported bugs fixed:
- The mod cost 20 to 30 FPS during normal play, even with the minimap and every filter off. That
  cost is now much smaller. Reported by LordKeiran.
- Switching the mod off with Ctrl + Shift + F12 while the World Map was open could crash the
  game.

1.3.56
- Quest and rumor pins draw over the places beside them, and a place whose icon would cover a
  quest's "!" or a rumor's "?" moves aside until the two just touch, so both can be read and
  clicked. Its check mark and menu go with it.
Reported bugs fixed:
- With the Map Desk off, roads drew over the map's pins, the key hints and a marker's menu.
  They're under all of them now, with the desk on or off. Reported by Ykses.
- A quest's "!" in an area you haven't explored yet was hidden under a nearby catacomb or camp
  icon. Reported by Ykses.
- A chest blown up along with explosive barrels kept its marker. It's now marked looted like an
  opened one, and comes back when the area resets. Reported by GillzaSVD.
- Without the Find mod installed, moving through the map's search results with a controller
  didn't show which line was selected. The selected line now starts with ">". Reported by
  Ykses.

1.3.55
- Pearl (Materials, off at first): the 99 underwater clams of Veilwater Basin, with the game's
  pearl icon. They work like chests: an opened clam gets a check mark and grays out or hides
  with Looted / Read / Beaten, and comes back with the same area reset as chests. Ctrl + click
  marks one by hand, and G G lights the unopened ones near you. Requested by vavraCZe.
- Plant and bait marks on the minimap get the up / down height arrow when they're 6 m or more
  above or below you, so a patch on a lake bed or up a cliff is easy to tell apart.
- Settings: opening a group folds the others, so the card always fits the screen, and the group
  bars look like the Map Key's category bars.
Reported bugs fixed:
- The Settings card ran past the bottom of the screen with every group open, so the last
  settings couldn't be reached (seen in Simplified Chinese at 4K). Reported by StrangeJoe2613,
  izisot and ItsFireFear.

1.3.54
- With Find 1.2.14 or newer, what a Find search lights (chests, crafting stations, placed
  things) shows as gold stars on the World Map and the minimap, held at the minimap's edge when
  out of range. They go when the search ends. With an older Find they don't show.

1.3.53
- With Embervale Teleport 1.1.13 or newer, a map teleport held on a pin lands you at the pin
  itself, at its height: inside a vault or cave, beside a chest or a collectible. The mod tells
  it which pin is under the cursor, its own icons included.

1.3.52
- Minimap Opacity (Settings > Minimap): how see-through the minimap and its info bar are, 20% to
  100%. Holding Shift+Alt to use the minimap draws it solid. Requested by Meagermean.
- Alt+Shift+H (LB + D-pad Right on a controller; ToggleMinimap under [Keys]) hides the minimap
  and its info bar for screenshots, and brings them back. Requested by yassifecade.
- Minimap Rotation has a third choice, Camera Up: the minimap turns with the camera, so what's
  ahead on screen is up. Requested by Ykses.
- Off the minimap, your waypoint and the quest you track in the Journal show on its edge,
  pointing their way; with Facing Up the N rides the square edge too. Requested by Ykses.
- Chests on World Map (Settings > World Map): Hide keeps the chests and Dungeon Spoils off the
  World Map; they still show on the minimap, with G G and on dungeon maps. Requested by
  TheAzathos.
- Fog Reveal Radius (Settings > World Map): how far round you the map's fog clears as you
  travel, 50% to 500% of the game's own. What it clears stays cleared. Requested by izisot.
- The catacombs under Fort Kelvin get a dungeon map on the World Map and the minimap. Requested
  by HadToRegister.
- Settings: click a group's bar to fold or unfold it, and the search box at the top finds a
  setting by name. While you type, the game and the other Greeneye mods' keys ignore the
  keyboard. Opened while you play, the card sits above the hotbar, and Esc closes it.
- Hover Name Backgrounds (Settings > World Map, off by default): the dark panel behind a pin's
  name. Off, the name is plain text with a faint shadow. Requested by rakeri1.
- G G no longer lights dead creatures, and a creature it lit stops glowing when it dies.
- On a controller, B closes the Nearby Creatures notice first, then Settings, then the Map Key.
Reported bugs fixed:
- For the first seconds after joining, every chest looked unlooted until the Flame Altars had
  loaded. Reported by izisot.
- Some filter locks were lost after restarting the game once many rows were locked. Reported by
  izisot.
- A pin's name stayed on screen after the cursor left it, and two names could flicker in turn.
  Reported by izisot, rakeri1 and GillzaSVD.
- With Facing Up, the frame rate dropped inside Hollow Halls and dungeons: the minimap now draws
  at most the newest 400 footprints. Reported by Ykses.
- Settings opened with Alt+Shift+M and the Nearby Creatures notice didn't take controller focus.
  Reported by Ykses.
- The Map Key's icons and ON/OFF badges vanished while a nearby quest pin was hovered.
- An Ancient Spire's hover label showed its region over its name; it now shows like the game's
  own, and the mod's pins go under it.
- A pin hidden by its filter still showed its name on hover.
- Unique items marked found couldn't be unmarked.
- Town Portals' names drew over the Settings card while playing.

1.3.51
Reported bugs fixed:
- Looted chests lost their check marks after logging back in, mostly on a server: the mod
  chose the world before its Flame Altars had loaded, started a second record for the same
  world, and from then on each session used whichever record the loaded altars matched. It
  now waits for the altars to load, and a world's split records are joined into one the
  first time you join with its altars loaded, keeping every check mark. Check marks made
  in a session that saw only one altar stay in that session's own record.

1.3.50
- Waypoint on the minimap: your waypoint shows where it is, and at the minimap's edge,
  pointing its way, when it's further off. Requested by harag.
- Alt+Shift+M (LB + D-pad Down on a controller; OpenSettings under [Keys]) opens Settings
  while you play, on the World Map, and from the game's own map with Vanilla World Map on.
  Requested by MaZyGer.
- Switching Nearby Creatures Only on shows a notice with the creatures it tracks, or that none
  are on, with Don't show again.
- Dungeon maps show the dungeon's name at the top (a Hollow Hall with its region). Ctrl+D (LB
  + D-pad Up on a controller; DungeonMapToggle under [Keys]) switches between the dungeon's
  map and the overworld's, with its hint in the key bar. Requested by JudgeHellboy.
- In an Ancient Spire, its top, where its teleport lands you, shows the overworld on the World
  Map and the minimap; past its first teleporter, the spire's own map.
- Stacked Pins List (Settings, off by default): rest the cursor on pins on top of each other
  and a card lists them all; a row lights its pin and a click opens its menu.
- Find on the map also finds a place by its unread rumor ("hope set" finds the Sunken Ancient
  City) and by the quest it is shown for, and one click on a result goes there.
- A place with an unread rumor shows the rumor's line under its name, as on the game's own
  map.
- Roads draw closer to their real width. Requested by Maxos5000.
- Opened from a quest's "show on map" prompt, the World Map stays on the quest instead of
  centring on you, and a controller button still held from the prompt no longer opens the Map
  Key. Reported by True2Kozy.
- Esc with Settings open closes Settings and keeps the map open. The Map Key stays folded or
  unfolded as you left it. The cursor's position plate sits at the top, clear of the key
  hints.
- The mod's pins draw under a quest's or rumor's card (with the Map Desk) and under the level
  numbers.
Reported bugs fixed:
- A Night Sanctum or other place inside a quest's search circle disappeared under the quest's
  pin: it keeps its own icon. Reported by Ykses.
- With Facing Up, the minimap in a vault or Hollow Hall stopped turning or turned round the
  wrong spot. Reported by Ykses.
- The Sunken Ancient City showed as Follow The Melody, or as an empty diamond: it shows under
  its own name, follows the Ancient Vault row and is found by Find.
- A dungeon's map had none of the mod's key hints, and the dungeon's map covered the game's
  upper row of hints.
- With Vanilla World Map on and the minimap's info bar off, nothing on a keyboard opened
  Settings. Reported by MaZyGer.
- A Gold Chest inside a quest's search circle showed plain text instead of its name panel.

1.3.49
- Minimap Rotation (Settings > Minimap): Facing Up turns the minimap with your character, so
  the way you face is always up and the N shows where north is. North Up keeps it as before.
- Find on the map matches like Find's own search: words in any order ("chest gold" finds the
  Gold Chests), then names with only some of the words. Enter with nothing selected shows
  only the best matches. Exact match (Ctrl+E or the controller's Y; FindExactMatch under
  [Keys]) keeps only names holding the whole text; with a newer Find it is also a checkbox
  in the box.
- Click one of the mod's own icons (a collectible, a lore note, an ore, a Wooden Chest, a
  Town Portal) for the game's Send Ping and Set as Waypoint. A rumor's "?" the game keeps
  hidden shows its name and opens its menu with Go to Journal.
- F on a Journal entry turns its Map Key row back on when it was off, so what you asked to
  see shows.
- Quests another player finished but you haven't (the Journal's Missed list) show again
  under Main Quest or Side Quest.
- Roads are read from the finer terrain, so a road under a little dirt or moss shows, and on
  the Map Desk they draw under every pin and menu.
- Map Desk: drag the map out over the desk; let go and it floats back until the map's edge
  is mid-screen, so a place at the world's edge can be brought to the middle.
- Press on a pin and drag, and the map pans, on a crowded map too; letting go doesn't open
  the pin's menu.
- Hover names always draw over the pins and never over an open marker menu, and a quest
  pin's name shows on the same dark panel. An icon inside a quest's search circle keeps its
  own name.
Reported bugs fixed:
- With Looted / Read / Beaten on Grayed Out, beaten bosses were so faint they looked gone:
  they now keep a gray ring, their size and the check mark. Reported by izisot.
- Gold and Silver Chest pins offered Remove Marker.
- Clicking an icon inside a quest's search circle opened the quest's menu.

1.3.48
- Map Desk: the World Map now lies on a painted cartographer's desk that pans and zooms with
  it, with a gold frame, a lantern with a soft blue glow, a 3D compass that holds north and
  swings when you drag the map, and two survivor notes written in the game's language. With
  it on, panning stops at the map's edges at every zoom. Settings > Look > Map Desk turns it
  off; it starts on only with the game's Ultra graphics preset.
- Mark places done: Ctrl + click a town, camp, sanctum, vault or other place to give it a
  check mark, and again to clear it. Marked places follow Completed Places: Hide, and Ctrl+Z
  / Ctrl+Y undo and redo marks too. A visited sanctum's check mark can be cleared the same
  way. Elixir Wells and Roots are left to the game.
- Nearby Creatures Only (Settings > Minimap): the minimap shows the live creatures within 75
  m instead of their spawn points, with height arrows and a ring while an enemy fights you
  (red) or searches for you (amber), and G G outlines them through walls. Hide on World Map,
  under it, keeps their spawn points off the World Map too, except the creatures Find is
  looking for. Requested by cutegirl16owo.
- Hover names on the World Map show on a dark panel so they read on a crowded map. The hover
  name, Alt + click and Ctrl + click all follow the marker the game itself highlights.
- A place with both a quest and an unread rumor now shows the quest's name when you hover
  it: the Sunken Ancient City shows Follow The Melody.
- Settings are grouped under World Map, Minimap, Look and Filters. New in Look: Dungeon Maps
  turns the Hollow Hall, vault and spire maps off, and the map then opens on the hall's
  entrance. Requested by izisot.
- Filter presets can be saved from the keyboard with Ctrl+Alt+1 to Ctrl+Alt+5 (SavePreset1
  to SavePreset5 under [Keys]), and the preset keys no longer also reach the game. Requested
  by Ykses.
- Nothing around you is hidden any more: the mod's icons and check marks draw under your
  arrow and its ring, the key hints and the legend instead of being left out. Creature and
  resource pins fill in nearest you first when there are more than the map draws at once.
Reported bugs fixed:
- Alt + click on an Ancient Spire could hide a nearby ore or chest row instead.
- Alt + click didn't hide a lore rumor's "?" pin.
- Ctrl + click on a quest pin marked the place under it done.
- Long names in the Map Key ran under the padlock and ON / OFF, and the presets' tip ran out
  of its box.

1.3.47
- Roads and Surface Water, two new rows under GROUND in the Map Key, on the World Map and
  the minimap. Roads draws every road on the island (dirt, stone, limestone and the
  Kindlewastes' ancient roads) from the game's own world files; Surface Water draws its
  lakes, rivers and pools as the world starts out (water you build or drain isn't shown).
- They're drawn finer the closer you zoom in, and kept in presets like the other rows.

1.3.46
- Filter presets: five slots under Show All / Hide All in the Map Key. Click one to apply
  it, Ctrl + click to save your current filters into it, right click to give it your own
  name. A preset also keeps the map settings: fog and pins (Explored / Hybrid / Reveal All),
  marker size, looted and completed places, the region filter, region names and level areas.
- Alt+1 to Alt+5 apply a preset from the World Map; on a controller LT + Left/Right steps
  through them. They start as Chests, Mining, Exploring, Bosses and Plants, each keeping
  other players, town portals, custom pins and the main quest on.
Reported bugs fixed:
- Inside a Hollow Hall, Pins: Explored hid the hall's chests and notes (Hybrid grayed them),
  even ones already found: the game's fog never clears in the halls' corner. The hall you're
  in now counts as explored (reported by Ykses).
- A new world could take over an old world's looted chests when its first Flame Altar stood
  where one of the old world's did. A world is now recognised by most of its altars, not one
  (reported by FWSWBN).

1.3.45
- Ancient Vaults and Ancient Spires get dungeon maps like the Hollow Halls: the World Map
  and minimap show the floor you're on, with its walls, teleport pads, exits, chests and
  lore notes. Teleporters split a vault or spire into floors: - Floor n / m + on the map
  picks one (Ctrl+Up/Down, or LT+Up/Down on a controller), and the map opens on the floor
  you stand on.
- Their traps are drawn live: fireballs and spark beams move on the map in time with the
  game, spike plates glow red as their spikes come out, and plates turned off by their
  switch show as off. Doors show whether they're locked, closed or open, and barred windows
  that can't be broken show as walls. Hover a teleport pad to see which floor it takes you
  to, up or down.
- On the dungeon maps the player arrow points the way your character faces, not the camera,
  and is a dotted outline when you're on another floor than the one shown. Footprints now
  look like left and right feet, so you can see which way you walked.
- Find on the map is off on a dungeon's own map; Shift+F still searches the skill tree.
- Bosses: the Heavy Ancient Construct's four spots are marked, and a killed boss now counts
  only for its own spot, so spots close together (such as Engine Chambers' S.P.D.R.
  Construct above a camp) track their kills separately.
Reported bugs fixed:
- Inside a vault or spire the minimap showed a fast travel icon.
- G G could light a bowl beside a lore note instead of the note.
- A chest's height arrow on the minimap flickered when the chest was near the height where
  the arrow shows.

1.3.44
- With Completed Places on Hide, a completed place you've put a waypoint on stays on the
  map, so you can click it to clear the waypoint.
Reported bugs fixed:
- A waypoint on a read obelisk or another completed place couldn't be cleared while
  Completed Places was on Hide: only an empty diamond showed.
- Chest outlines (G twice) also lit things standing at a chest or lore note, such as the
  scaffold under a chest, and drew a large flat shape around it. Only the chest or note
  lights up now.

1.3.43
- Each Hollow Halls chest now belongs to one hall, so a hall's World Map and minimap no
  longer show chests from a neighbouring hall. Seven gold and silver chests on ledges and in
  secret rooms now show on their own hall's map.
- On the overworld, wooden chests and resource icons now thin out only as you zoom, no
  longer as you pan.
- With Town Portals 1.0.13, players show on the minimap in the color they picked with its
  PortalColor setting.
Reported bugs fixed:
- Chests from other Hollow Halls showed on a hall's map (reported by Lomack02).
- Some chests on a hall's map appeared and disappeared as you panned. Hall maps now draw
  every chest.

1.3.42
- Controller on the World Map: RS + D-pad Up marks what is at the middle of the view looted,
  read or beaten, like Ctrl + click. RS + D-pad Down hides its row, like Alt + click. RS + D-pad
  Left and Right undo and redo filter changes. RS is pressing the right stick in; the left stick
  moves the view. MarkChestPad, HideRowPad, FilterUndo and FilterRedo under [Keys] rebind them.
- Fixed: a World Map opened from the controller's menu showed none of the mod's tips at the
  bottom.
- With Embervale Teleport installed, the map's tips show its Teleport button, and follow a
  rebind.
- Should fix the Map Key missing controller presses at high frame rates. Reported by Ykses.

1.3.41
- New Plants rows, so the map and its Find box can find them: Date (palms showing fruit) and
  Yucca Fruit, in every language.
- The Find box's list can be hovered and clicked again, and Tab no longer types a space.
  This came from Find 1.2.9: update Find to 1.2.10 as well.

1.3.40
- Every key the map uses can now be rebound, and the controller has more of them: [Keys] in
  minimap_config.ini holds them all, with buttons such as G, Pad:LB+A (chest outlines) and
  Shift+F, Pad:LS+X (Find on the map). Edits apply within two seconds.
- Key and button tips use the game's own look and show your current binding: the rebound key
  on a keyboard, the button icon on a controller. Tested with an emulated controller, not
  yet on a real pad.
- Hiding or changing filters now says what happened: Alt + click, Ctrl+Z and Ctrl+Y show a
  message naming the filter and ON or OFF. Ctrl + click shows what it marked, such as Silver
  Chest - Looted: ON.
- Ctrl + click on a marker that can't be marked (a Shroud Root, an ore, a town) now hides
  its row, like Alt + click. It no longer catches a chest beside it by accident.
- Ctrl + click and Alt + click now only act on what the map draws, not on markers hidden by
  Region > Hide, in the Hollow Halls' corner or in another hall.
Reported bugs fixed:
- Hovering the empty Hollow Halls corner of the overworld map showed tips for the hidden
  markers there.
- Tome of Agony, and two other pins, showed in the wrong Hollow Hall.
- Undiscovered Ancient Spires couldn't be hidden with a click.

1.3.39
- Picking a large group of hidden places in Find on the map, such as every Saffron patch, no
  longer freezes the game.
- The map's logs and settings saves now really run in the background: the game no longer
  waits each frame for them to reach the disk. This may help the freezes HadToRegister
  reported.
- New Bait row: Moth, in every language. Moths only come out at night, so its spots show
  where they can appear.
Reported bugs fixed:
- Moth bait missing from the Bait rows (reported by LordKeiran).
- The game froze after picking many hidden places in Find on the map.

1.3.38
- New Plants rows: Chanterelle, Raw Rice and Banana / Plantain, in every language.
- A game patch that only moves the game's code should no longer need an update: the HD maps,
  heat maps, smooth silhouettes and G G's ore surfaces find the game's functions themselves
  when the mod starts. If a patch changes something they need, they turn off on their own.
- On a new game build, if the game dies within two minutes of play, those features stay off
  on that build at the next start, so they can't crash you in a loop. Delete
  greeneye\unlock-map-markers\untested-build.txt to try again.
- Greeneye Loader 1.2.2: logs are written in the background, so a slow drive can't stall the
  game through them. This may help the freezes HadToRegister reported.
Reported bugs fixed:
- Missing plants (reported by antisocialIan).

1.3.37
- Updated for the 4 November 2026 game patch (game build 1287369): the Hollow Halls HD maps,
  the Ground rows and Trees heat maps, smooth chest silhouettes and G G's ore through the
  rock had turned off on the patched game.
- New: RespawnMinutes=0 under [Chests] in minimap_config.ini keeps every looted chest off
  the map for good, even after the game refills it. With the default, 30, a chest that
  refilled still comes back with its tick.
Reported bugs fixed:
- Looted chests coming back with a tick when you want them gone (asked by izisot, Identico
  and AnkuSol).

1.3.36
- G G shows the ore around you through the rock: for 5 seconds the ore of the Mining rows you
  have on, within 10 m of where you pressed it, draws as see-through shaded surfaces in its
  ore's color, beside the outlines. Your character stays clear of them, and very large
  deposits are simplified so the game keeps its frame rate. GGVeinSurfaces=false under
  [General] in minimap_config.ini turns them off. They only run on the game build they were
  made for: after a game patch G G keeps its outlines until the mod is updated.

1.3.35
- Updated for the 3 November 2026 game patch (game build 1285601): on the patched game the
  Hollow Halls HD maps fell back to plain maps, the Ground rows showed nothing and the Trees
  rows drew as plain rectangles, because all three use a GPU image pool that checks the exact
  game build.
- G G's chest silhouettes through walls are smooth again: on the patched game they fell back
  to a blocky look.
- Find on the map: picking an item the game always puts in one chest (Ghost Glider, recipes,
  blocks, tools...) turns on the row that shows that chest, for example Gold Chest. These
  items are still listed whatever the filters.
- G G vein sight: the yellow build-zone lines within 12 m are gone; they also outlined grass
  and the player. Veins now show as their on-screen outlines out to 50 m with the deposit's
  icon, so the glow on the rock and on the walls of a hole you dig is gone with them.
- Alt + left click can now hide the Fast Travel Points row too, from a locked or an unlocked
  point.
- Reported bugs fixed: the Ground filters did nothing (TheSefer).

1.3.34
- Find on the map finds items the game always puts in one chest or container, by name: type
  ghost glider and it shows the chest it's in. 138 of them (gliders, recipes, building blocks,
  crafting tools and more), besides the unique weapons, equipment, collectibles and cosmetics
  it already found. Random chest loot isn't known ahead, so it isn't included.

1.3.33
- Fixed: 1.3.32 could keep the game on its loading screen forever at start (its new disk
  writer waited on a thread Windows doesn't let run until the game has loaded). Reported by
  gango90 and GodWhat420.
- Settings > Advanced > Tint Strength, under Level Areas: how strongly the level areas'
  colors cover the map, 10% to 80% (50% as before). The borders and the level badges stay as
  they are. Requested by dremen.
- Fixed: with Region Filter on, the check marks on Flame and Night Sanctums you've been to
  (and the height arrows on player graves) stayed outside the regions shown. They now hide and
  dim with their icon. Reported by izisot.
- Bosses: the Vukah Brawler camps that showed as just "Boss" now have their name.
- Map data updated for the 2 November game patch: its new Vukah Brawler camp, and the few
  plant and material spots it moved.

1.3.32
- Fixed: opening a chest could freeze the game for several seconds (the game window lost focus
  and the taskbar showed) when the disk was slow to answer. The mod wrote its log and its
  saves (looted chests, bosses, settings) on the game's own thread; they are now written on a
  thread of their own. Reported by HadToRegister.
- The log rolls over at 10 MB instead of growing forever: the earlier part moves to
  unlock_map_markers.old.log, kept through restarts.

1.3.31
- Updated for the 2 November 2026 game patch (game build 1283531): on the patched game 1.3.30
  showed no Map Key & Filters panel, and the mod's map drawings, the Hollow Halls HD maps and
  G G's chest glow were missing or broken. This version needs the patched game.
- Map Key with a controller: View on the World Map moves the controller into the Map Key &
  Filters panel (and Settings when it is open): the D-pad steps between its rows and buttons, A
  clicks, B goes back to the map. A strip under the panel shows these buttons, in all 15
  languages. With Vanilla World Map on, View on the game's map brings the mod's map back. For
  Xbox-style pads (XInput, Steam Input's too).
- Fixed: a controller switching off or being unplugged with the map open could crash the game.
  Pads are no longer read while Windows' device list is changing, Xbox and Steam Input pads are
  left to XInput, and a fault in the Windows joystick check turns it off for the session.
  Reported by microsoftenator.
- Fixed: with a controller, the mod's keyboard hints at the bottom of the map all showed the A
  button; they're hidden while a controller is in use.
- GGVeinOutlines=false under [General] in minimap_config.ini turns off G G's ore vein outlines;
  the chest glow stays.

1.3.30
- Fixed: with the Find mod installed, Shift+F on the map froze the map until the mod was
  switched off and on. Reported by ecktos1.
- Settable keys: [Keys] in minimap_config.ini now has Glow= (G G's key, G at first) and
  MinimapMouse= (the keys held for the minimap's mouse, Shift+Alt at first). Requested by
  izisot.
- Info bar: with a minimap smaller than the default, the time, weather and buttons shrink with
  it and stay inside its border, Ornate and Thin. Requested by yassifecade.
- Controllers: pads that are not XInput are looked for once, then again only when a device is
  plugged in or out, no longer every 200 ms while the map is open (that could play the Windows
  device sound). WindowsJoysticks=false under [General] turns the check off. Reported by
  TillYouCry.
- Fixed: PotatoPC=true added under the PotatoPC=false line the mod writes was ignored; the
  last PotatoPC line counts now. Reported by TillYouCry.
- Fixed: the log's first line said version 1.3.26 since that version.

1.3.29
- Lore notes: Ctrl + left click one on the World Map or the minimap to mark it read (click
  again for not read), saved per character, like bosses and unique items. Requested by
  reminder86.

1.3.28
- GROUND (a new Map Key section): the rock and sand recipes ask for, Granite, Basalt, Cinder
  Rock, Shell Limestone, Sandstone, Revelwood Stone, Blackmire Stone, Fine Sand, Sand, Veilwater
  Basin Sand, Cinder's Cradle Sand and Moss, shown as heat maps where they make up the ground,
  read from the game's own world.
- Trees are heat maps now: each forest as thick as its trees grow, small groves too.
- Forests and Ground are painted into a few images, so they no longer use up the map's drawing
  budget: more room for everything else.
- Settings > Advanced > Region Names (on at first): each region's name as a faint watermark on
  the World Map, in the game's language.
- The overworld map shows nothing in the Hollow Halls' corner of the world (the halls have their
  own map).
- Chests lit through walls show as smooth outlines.
- Ctrl+Z / Ctrl+Y keep their history when you restart the game.
- Fixed: the game could freeze opening a chest after using the Hollow Halls maps (they filled
  the game's texture memory). They now use images of their own.
- Fixed: gray patches and white flashes on the Hollow Halls minimap.
- Fixed: the World Map's hints (Mark Chest Looted...) showed on the Skills, Backpack and other
  tabs.
- Dungeon Spoils (a new row under the chests): the Hollow Halls' end-room chests, Ranger, Mage
  and Warrior, filtered together. Hover one for its name and the Ectoplasm it takes to open.
- Hollow Halls maps sit in a frame like the overworld map, with nothing of the world around or
  under them, and panning and zoom stay on the hall.
- Fixed: the world map's north was drawn dark, without its sea: the game keeps the map's
  textures in 128 MB of graphics memory, too little for the whole map. The mod gives them
  256 MB; PotatoPC=true in minimap_config.ini keeps the game's 128 MB (see GRAPHICS MEMORY).
- Fixed: pressing 1 inside a Hollow Hall changed the overworld map's filters.
- Fixed: back on the World tab with Q / E, a Hollow Hall's map was off in empty space until you
  pressed C.
- Fixed: the minimap went blank near the edge of the world.
- Fixed: a refilled chest's check mark showed in the Hollow Halls' corner of the overworld map.

1.3.27
- Hollow Halls: inside a hall the World Map shows that hall alone, seen from above in the game's
  own textures, the floor you're on bright and the hall's other levels dimmed. Its Return
  Beacons are numbered in the order you reach them, players show as colored arrows with their
  names, and Overworld Map switches to the world, centered on the hall's entrance. C centers the
  hall on you.
- Hollow Halls minimap: the same textures, and footprints of where you've walked in the last
  10 minutes or 100 m.
- The Hollow Halls' end-room sarcophagi, 66, show as gold chests.
- The world map no longer shows Hollow Halls markers in the corner of the world the halls are
  carved in.
- Cosmetics (World & Resources): the 115 cosmetic set pieces placed in the world, each with its
  icon and name. Requested by FrostyBou.
- Unique gear, collectibles and cosmetics count as found once you've picked them up, however you
  got them (an enemy's drop, a loot mod). Reported by FWSWBN.
- Settings > Looted Chests is now Looted / Read / Beaten: it covers read lore notes and beaten
  bosses too. Thanks to AlianVineck.
- Level Areas follow Regions: outside the regions shown they're dimmed or hidden like the
  markers.
- Fixed: a minimap moved against the left or top edge of the screen lost its place on the next
  start. Reported by Grezexx.
- Fixed: a place's icon could cover a lore "?": it steps aside so the "?" stays readable, and
  only places you've been near count as visited (no rumors or quests). Reported by GARONNN.
- A marker's menu (Fast Travel, Set as Waypoint...) stays clear of the mod's icons, even with
  other mods' buttons in it.

1.3.26
- Settings > Advanced > Level Areas: the world map in the areas of the enemies' levels, from 1
  at the start to 48 in the Albaneve Summits, each tinted by level with its borders and its
  level in a badge. Read from the levels the game gives its spawners, loot and props. It takes
  the place of Region Colors (if you had that on, Level Areas is on).

1.3.25
- Fixed: a lore rumor "?" was covered by the place it points to where the land around it is
  explored but the place isn't discovered yet. The "?" stays until you discover the place, like
  the game. Reported by GARONNN.
- Fixed: G G lit no ore veins on Linux / Proton, where Wine can't unpack the mod's ore file; the
  mod now unpacks it itself, and logs why if it still can't load it. Reported by Halfclick.

1.3.24
- Creatures: a new Map Key category with where every creature spawns, 136 kinds, each with its
  own row: the animals you can tame (to find all the Flightless Redtails, say), the wildlife,
  the Fell, Scavengers, Vukah, Drak'Dal, the Hollow and the Ancient Constructs.
- The Map Key: a name too long for its row is drawn a little smaller instead of running under
  its ON / OFF switch.

1.3.23
- Pins: HYBRID: lore notes and bosses in unexplored fog sit on a gray ring instead of the amber
  one, so they no longer look like places you've been to, and still stand out among the grayed
  chests.

1.3.22
- Bosses gray out by themselves when you beat them, also when you beat one again after it came
  back (the game only records the first kill): the mod sees the boss alive at its spot and gone
  after the fight. Not for the Fell Critter Queens and the Fog Predator, which still need a Ctrl +
  click. Reported by GARONNN.
- A place the game never marks discovered (like a Scavenger Camp west of Pikemead) stops being
  grayed out once you've been there. Reported by GARONNN.
- Fixed: lore rumor "?" pins disappeared where the place they point to has its row switched off.
  They stay now. Reported by GARONNN.

1.3.21
- Settings > Advanced > Vanilla World Map: the world map exactly as the game draws it, so it
  matches what your friends without the mod see, while the minimap stays. Vanilla Minimap, under
  it, makes the minimap show only the game's own markers too. Requested by menelothar.

1.3.20
- Collectibles: 32 more, the ones that sit in a chest or container instead of lying loose: Flame
  Mosaic Piece I, the four Dragon's Map pieces, the Embervale Miniature pieces, the orrery rings
  and a few more (133 in all). One in a chest counts as found once the chest is looted, and G G
  lights them like the rest. Reported by TheSefer.
- The bosses and items you marked by hand are now saved by where they are, so adding pins can't
  move your marks to other pins. Your marks from earlier versions carry over.

1.3.19
- Regions: show several regions at once. The Region row now opens a drawer with every region and
  an ON / OFF switch each, so you can keep Springlands and Revelwood on and add the next region
  when you're ready for it. Click the row's name to switch them all on or all off, Ctrl + click a
  region to show only that one, and + / - folds the drawer away. Pins outside the regions that are
  on are dimmed or hidden as before, and each one's border is drawn. Your region from 1.3.18
  carries over. Requested by FrostyBou.
- Town Portals and the water sources you build now follow the Region filter too.
- Fixed: Ctrl + Shift + F12 could crash the game, rarely, when switching the mod off or on (the
  map's code was rewritten while the game was running it). Reported by secretroff.
- Fixed: with a controller that isn't an XInput pad (a PlayStation controller, for one), the world
  map could stop answering the stick after the Map Key was clicked with the mouse, until the mouse
  moved. Reported by FamanFortune.

1.3.18
- The Hide button under a marker's right-click menu is gone, so the game's menu shows only its own
  buttons. Alt + left click a marker still turns its row off.
- Fixed: the minimap showed locked Ancient Spires and Fast Travel Points as active until you had
  opened the world map that session. It now grays them out like the world map does.

1.3.17
- Wooden chests: all 1562 of the world's wooden chests, wooden sarcophagi and locked wooden
  chests, under World & Resources > Wooden Chest (off at first, switch it on). Looted ones are
  hidden or grayed out and keep their check mark like gold and silver, they glow with G G, and
  Find finds them. Requested by AnkuSol.
- G G also lights what the quests you're on want near you: the quest's item or place, with its
  quest icon, while the Main Quest / Side Quest rows are on. Requested by Gadn.
- Search this list finds places by their name too: type 3 letters or more of a lore note, boss,
  place or pin and its row shows with that name ("Lore Note: Song Of ..."), even when the row is
  off.
- Pins: EXPLORED no longer hides what the game itself shows: places it knows of in land still
  fogged (drawn faded), places you've discovered, and lore rumor hints such as "Undiscovered:
  Shroud Root"; towns like the Alchemist Tower and cave passages get their rumor "?" too. A
  started quest's search area (Cat Search, the Customization quests) shows under its quest's row.
  Reported by secretroff.
- Pins: REVEAL ALL shows every place in full color, the ones you haven't discovered yet too
  (EXPLORED and HYBRID still gray those out). Locked spires and fast travel points keep their
  gray.
- Faster: the minimap and the world map do about half the work they did each frame, and joining a
  world with many locked filters no longer freezes the game for seconds. Reported by kingkongcs.
- Fixed: with a controller, the world map could stop answering it after the mouse was used, until
  the mouse moved again. Reported by FamanFortune.

1.3.16
- Chests you've looted keep their check mark for good: a looted chest is grayed out only until it
  respawns, then shows in full color with its check mark, so you can see which chests you've
  looted at least once. Requested by izisot.
- Chests and bosses come back by the game's own rule: 30 minutes after every player has left the
  256 m square of the world they're in (ResetRadius=0, the new default, means this).
- Bosses you've beaten keep their check mark too, grayed out until they respawn by the same rule.
- Right-click a marker on the world map: a Hide button under the game's menu turns that marker's
  Map Key row off. Alt + left click a marker does it straight away. Works on players, Town
  Portals, quests and rumors too.
- Ctrl+Z / Ctrl+Y on the world map undo and redo filter changes (up to 50), shown on the hint bar
  while there is one to undo or redo.
- Search this list: a box under Show All / Hide All narrows the Map Key to the rows that match
  what you type, opening their sections (folded or locked ones too). Esc clears it. It doesn't
  search the map; Find (Shift+F) does.
- Town Portals (Fast Travel & Altars): with the Town Portal mod, its open portals show on the map
  and the minimap in their owner's color.
- Other players: each player has the same color on every screen, and sees themselves in it (the
  first player in the server yellow, the second blue, then red, green, purple and on).
- Fixed: chests near you that were marked looted came back as not looted a moment later when the
  game still had their loot (a chest hidden with Ctrl + left click, or emptied by another mod).
  Only a chest the game refilled is unmarked now. Reported by izisot and Loling91.
- Fixed: on some setups looted chests never grayed on their own: the mod couldn't tell which of
  two matching chest states to read. Reported by ryuskyn.
- Fixed: Find's results list (Shift+F) didn't scroll with the mouse wheel, and its scroll bar
  couldn't be grabbed. The wheel scrolls it now, and you can drag the scroll bar or click on it to
  jump. Reported by Lomack.

1.3.15
- Fixed: the fog mode (Explored / Hybrid / Reveal All) went back to Explored every time you
  started the game. Reported by Gadn.
- Fixed: Revelwood's Abandoned Farms and Abandoned Windmills, which the game never puts on the
  map, showed grayed out for good. They stay hidden now, like in the vanilla game. Reported by
  BlaineCraner.
- Fixed: a section's ON / OFF stayed ON when one of its rows was locked ON. The switch now changes
  every row in its section, locked rows too; Show All / Hide All still leave locked rows alone.

1.3.14
- Unique Weapons (40) and Unique Equipment (16): every one-of-a-kind weapon, ring and piece of
  gear at the chest or place it is in. Requested by Gadn.
- Collectibles (101): fossils, skeleton pieces, the bard's paintings, Drak reliefs, mosaic
  pieces, meteorites and more. Requested by TheSefer and BlaineCraner.
- Fell Summoning Stones (45): where Shroud Spores conjure a Fell enemy.
- Night plants: each region's plants that grow only at night, as Plants rows.
- Settings > Advanced > Region Filter: a Region row in the Map Key shows one region, the others
  dimmed or hidden, with its border drawn. Requested by VintageMarble.
- Settings > Advanced > Region Colors: each region tinted on the world map. Requested by izisot.
- Settings > Advanced > Position: your X, Y and Z under the minimap, the X and Z under the
  cursor on the world map, with a copy button. Requested by Loling91.
- G G vein sight: the ore of the Mining and Materials rows you have on is outlined, on the rock
  within 12 m and on screen out to 50 m.
- On the minimap, a mining or materials deposit above or below you gets the up or down caret.
- A boss and the unique item in its chest are drawn side by side.
- Fixed: the mod's icons showed on top of a marker's menu.
- Fixed: a capital F typed into a custom pin's name opened Find and closed the name box.
  Reported by dremen.
- The new rows and settings start off.

1.3.13
- Folded Map Key categories stay folded the next time you play. Requested by HadToRegister.
- Ctrl + left click works on every boss: a beaten one can be marked not beaten (with Looted
  Chests: Grayed Out they show to click). Requested by Delacroix.
- Places you haven't discovered yet are grayed out, even where the fog is cleared, so you can
  tell which ones you still have to find. Requested by Delacroix.
- On a dedicated server, a lore note you read hides right away, from what the server sends,
  instead of after the server saves.
- On a dedicated server, time away only brings chests back if the server's clock kept
  running: one that stands still while nobody is on no longer clears your looted chests.

1.3.12
- The key that folds the Map Key panel can be changed: PanelToggle= under [Keys] in
  minimap_config.ini (Tab at first; None for no key). Requested by KazarusKain.
- Bosses the game keeps no record of beating (the Dire Wolf, the Critter Queens, the Fog
  Predator and others): Ctrl + left click one on the map to mark it beaten.
- A player grave 4 m or more above or below you gets the up or down caret, on the minimap and
  the world map.

1.3.11
- World map: Page Up / Page Down (or numpad + and -) zoom in and out one step.
- Map Key: drag a category header to move the category; the rows in each category are sorted
  by name in your language. Water Source moved to World & Resources.
- Settings > Time Format: 1:00 PM or 13:00 for the minimap's clock. Requested by Kriiks.
- Unread lore notes are drawn bigger on an amber ring so they stand out, and Flame and Night
  Sanctums you've visited get a check mark (hidden with Completed Places: HIDE). Requested by
  TheSefer.
- Minimap: another player 4 m or more above or below you gets the up or down caret.
- Reported bugs fixed:
  - The active quest's marker (like the Crucible) hid under Fog: EXPLORED (reported by
    HadToRegister).
  - Shift+F closed Find while typing a capital F, and typing it into the game's text boxes
    (like a pin's name) opened Find (reported by HadToRegister).
  - The Fog Dragon didn't show as beaten.

1.3.10
- Read lore notes and beaten bosses now show on a dedicated server too (they were only
  tracked in single player and when you host).
- On a dedicated server, chests looted before you were away come back on your map when you
  return, since the server kept running (before, only time in that world counted).
- A chest lit by G G and by Find or Quick Deposit at the same time no longer stays lit.

1.3.9
- Reported bug fixed: a locked chest wasn't marked looted after you picked its lock and looted
  it (reported by izisot).

1.3.8
- Reported bug fixed: the quest circle for your first base stayed on the minimap (and in Find)
  after that quest was done (reported by izisot).

1.3.7
- Press G twice while playing: everything near you that isn't done yet glows through walls
  and floors for 14 seconds (unlooted gold and silver chests, unread lore notes, bosses you
  haven't beaten), and pulses on the map and minimap. Requested by nys4nd3r.
- Lore Notes: every note and diary in the world on the map (574); the ones you've read are
  hidden or grayed out like looted chests. Requested by Azirael.
- Bosses: the world's bosses on the map, named like their health bar; beaten ones are hidden
  or grayed out. Requested by apcallover.
- Return Beacons: all 282 in the Shroud group. Requested by MrKrabbe.
- Water Source now also shows the world's wells and water barrels, and the ones you build.
- Filter locks: a padlock keeps a filter through Show All / Hide All, reloads and updates.
- Settings > Completed Places: hide places the game marks done. Requested by DrSmiley79.
- Find: picking a hidden result flashes its row in the Map Key; notes and bosses by name.
- Lore notes and bosses get the minimap's up or down caret too.
- Reported bugs fixed: mining, material and plant names were in English in other languages
  (reported by apcallover); the World Map jumped back to you after Alt-Tab; looted chests
  carried over into a new world; the chest filters turned back on after a restart.

1.3.6
- Finished quests leave the map: a quest you've completed no longer keeps its pin, a main
  quest's area circle goes with it, and a lore rumor about something you've already found is
  gone too (reported by inShaneity).
- The Completed Quests filter is removed: finished quests are always hidden, as in the game.

1.3.5
- Minimap weather now shows the game's real weather: Rain, Snow, and Storm for a blizzard (it
  always said Clear). The game has no fog weather.
- Looted chests stay marked while a player is within 500 m; the game only refills a chest
  after everyone has been that far away for 30 minutes (found by TheSefer). The distance is
  ResetRadius= in minimap_config.ini.
- Smaller text in the Map Key: filter rows, category titles and ON / OFF fit their rows.
  Requested by ZharonJoy.
- Ctrl + Shift + F12 switches the whole mod off and on, to compare with the game as it is.
- Reported bugs fixed:
  - Show on Map for a quest opened the map on the player again (reported by HadToRegister).
  - With the thin minimap border the info bar overlapped the border and its cog was hard to
    reach (reported by HadToRegister and ZharonJoy).
  - Hollow Halls and lore rumors showed with Pins: EXPLORED (reported by ZharonJoy).
  - Clicks over the minimap in the backpack started dragging it, so items stuck to the cursor
    (reported by Jowdan).
  - Find on the map: Tab typed a space instead of picking a result, and Escape could stop
    working.

1.3.4
- Show Minimap off with Minimap Info Bar on keeps the info bar (time, weather, cog) on screen
  by itself, and the two settings sit together. Requested by FWSWBN.
- Reported bugs fixed: none.

1.3.3
- Fertilised Farm Soil has its own row under Materials (it was counted as Farm Soil).
- Zoomed out, forests draw as merged strips and share one budget with the deposit icons, so the
  map keeps drawing with everything on.
- Reported bugs fixed:
  - The game could freeze or crash on the World Map with tree types on, when forest names
    landed on each other (reported by fostot).

1.3.2
- Minimap Border: Thin swaps the ornate frame for a fine line, so the map takes less room.
  Requested by fraidnot, HadToRegister and fostot.
- Minimap Info Bar: turn off the bar under the minimap (time, weather, zoom buttons); the cog
  moves to the map's bottom-left corner. Requested by fostot.
- Reported bugs fixed: none.

1.3.1
- Minimap: nearby chests above or below you get a green up or orange down arrow. Requested
  by Lomack.
- Minimap: other players show in the Hollow Halls too.
- Reported bugs fixed: none.

1.3.0
- Mining: every ore deposit in the world, 21 kinds, on the world map, the minimap and in Find,
  each with its own row in the Map Key.
- Materials, Plants and Bait: farm soil, twigs, tar, ice, 30 plants, fireflies, frogs and
  more, the same way.
- Trees: every forest drawn as a shape in its tree type's color, with the big ones named.
- Two more zoom steps out on the world map. Requested by HadToRegister.
- The Map Key scrolls (mouse wheel or scroll bar), SHOW ALL / HIDE ALL are back at its top,
  and the category bars look like the game's own.
- Looted chests are shared: players who have the mod see the chests the others open.
- Reported bugs fixed:
  - Some quests and lore rumors hid under other icons (reported by Deadcow67 and
    KazarusKain).
  - Show on Map (F) in the Journal opened the map on the player instead of the quest
    (reported by sandesign, Loling91 and KazarusKain).
  - With a gamepad, the map cursor didn't move after tabbing to the map (reported by
    Chocobostew).

1.2.0
- Settings (the cog on the Map Key, and under the minimap): Show All / Hide All, fog, the new
  pin modes, custom marker size, minimap on or off, minimap terrain, sun/moon or weather, and
  looted chests hidden or grayed out.
- Pin modes: EXPLORED shows pins only where you've been, HYBRID grays out pins in unexplored
  land, REVEAL ALL shows them all. Requested by dremen and KazarusKain.
- Completed quests have their own filter (off at first), so Main Quest and Side Quest show
  only the quests you're on. Requested by inShaneity, KazarusKain and Deadcow67.
- Looted chests: open a gold or silver chest and it's marked looted, hidden or grayed out with
  a check mark. Ctrl + left click a chest on the map to mark it or clear the mark. Chests come
  back after 30 minutes of play unless they're in a Flame Altar's build zone. Saved per world.
  Requested by inShaneity and FWSWBN.
- Minimap: the World Map's terrain under it and check marks on cleared places (requested by
  inShaneity), weather in place of the sun or moon (requested by Loling91), an option to hide
  it (requested by FWSWBN), and other players as colored arrows that show where they're
  heading.
- Custom Marker Size for your own pins. Requested by dremen.
- The map's hint bar shows the mod's keys: Ctrl+click, Shift+F and Tab.
- Reported bugs fixed: none.

1.1.0
- The mod's text in all 15 languages the game supports, following the game's language
  (or Language= in minimap_config.ini). The map key widens to fit longer labels.
  Requested by Loling91 on Nexus.
- Find ignores upper and lower case in every script, finds places by their English type name
  in any language, and no longer cuts names in the middle of a character.
- Reported bugs fixed: none.

1.0.0
- First release.
