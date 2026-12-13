"""Nexus images for the HD Map add-on (HD Map and Minimap - The Worst Addon). Same look as the map mod's images:
reuses the callout helpers of make_nexus_images.py (Georgia, gold boxes). Raw shots: dist/nexus/hd-map-addon/raw."""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(HERE, "make_nexus_images.py"), encoding="utf-8").read()
exec(src[: src.index("# 00 header banner")])  # GOLD, font, callout, ring, wordmark, save, ...
RAW = "C:/mods/enshrouded/UnlockMapMarkers/dist/nexus/hd-map-addon/raw4/"  # 1.1.0: 4 px/m shots (2026-12-12)
RAW_OLD = "C:/mods/enshrouded/UnlockMapMarkers/dist/nexus/hd-map-addon/raw/"  # 1.0.0 shots
RAW5 = "C:/mods/enshrouded/UnlockMapMarkers/dist/nexus/hd-map-addon/raw5/"  # Settings with Shroud on the Map (2026-12-13)
OUT = "C:/mods/enshrouded/UnlockMapMarkers/dist/nexus/hd-map-addon/images/"
os.makedirs(OUT, exist_ok=True)
CROP = (400, 125, 2560, 1440)  # without the game's top bar, key hints and the stats at the left


def raw(name, crop=CROP):
    path = RAW5 + name + ".png"
    if not os.path.exists(path): path = RAW + name + ".png"
    if not os.path.exists(path): path = RAW_OLD + name + ".png"
    im = Image.open(path).convert("RGB").crop(crop)
    im = ImageEnhance.Contrast(im).enhance(1.05)
    return ImageEnhance.Color(im).enhance(1.05).convert("RGBA")


def mark(im, x=None, y=None):
    wordmark(im, x=x, y=y, sub="HD Map and Minimap add-on")


def tag(im, x, y, text, size=44):
    """a title plate (no sub line)"""
    return callout(im, x, y, text, None, size=size)


def split(a, b, la, lb, title=None, sub=None):
    """both side by side, with a gold seam"""
    w, h = a.size
    out = Image.new("RGBA", (w * 2 + 8, h), GOLD + (255,))
    out.paste(a, (0, 0)); out.paste(b, (w + 8, 0))
    tag(out, 36, 30, la); tag(out, w + 8 + 36, 30, lb)
    if title: callout(out, 36, h - 150, title, sub, size=40)
    return out


def half(name, x0=560, w=1300):  # the middle of a shot, for side-by-side pairs
    return raw(name, (x0, 125, x0 + w, 1440))


# 01 the game's map and the HD Map ---------------------------------------------------------------
im = split(half("w_hd_off"), half("w_hd_on"), "The game's map", "HD Map")
mark(im, x=im.width - 680, y=im.height - 128)
save(im, "01-hd-off-on.jpg", 2400)

# 02 zoomed in -----------------------------------------------------------------------------------
im = raw("w_close")
callout(im, 40, 30, "Zoom all the way in", "4 pixels a meter: trees, paths, roofs, an Ancient Spire from above", size=46)
mark(im)
save(im, "02-zoomed-in.jpg", 2400)

# 02b your base -----------------------------------------------------------------------------------
im = split(half("base_before", 590), half("base_after", 590), "Without a base photo", "With a base photo",
           "Your base, on the map", "photographed while the map is open, renewed every 10 minutes")
save(im, "02b-base-photo.jpg", 2400)

# 03 Shroud by Flame level -----------------------------------------------------------------------
im = split(half("w_flame1"), half("w_flame4"), "Flame level 1", "Flame level 4")
h = im.height
callout(im, 36, h - 150, "Rose is deadly Shroud, gray isn't", None, size=44)
save(im, "03-shroud-flame-level.jpg", 2400)

# 04 roads ---------------------------------------------------------------------------------------
im = split(half("w_roads_off"), half("w_roads_on"), "Roads off", "Roads on",
           "The map mod's layers draw on top", "roads, water, level areas, regions, fog of war")
save(im, "04-roads.jpg", 2400)

# 05 pins ----------------------------------------------------------------------------------------
im = raw("w_pins")
callout(im, 40, 30, "Every pin, on the photo", "spires, altars, vaults, towns, bosses and roads over the HD Map", size=46)
mark(im)
save(im, "05-pins.jpg", 2400)

# 06 the whole world -----------------------------------------------------------------------------
im = raw("w_all", (360, 125, 2560, 1440))
callout(im, 40, 30, "All of Embervale", "10 km by 10 km, shot in the game from straight above", size=46)
mark(im, y=im.height - 128)
save(im, "06-whole-world.jpg", 2400)

# 07 minimap -------------------------------------------------------------------------------------
# 07: the whole game screen, so it reads as a minimap on the HUD
im = raw("mm_on", (0, 0, 2560, 1600))
ring(im, (2016, 300, 2530, 900))
callout(im, 40, im.height - 190, "The minimap on your HUD", "Drawn from the same HD pictures as the World Map", size=46)
save(im, "07-minimap.jpg", 2400)

# 07b: the four states, each with the game around the minimap
MM = (1560, 230, 2560, 930)
tiles = [("mm_off", "HD Map off"), ("mm_on", "HD Map on"), ("mm_out", "Zoomed out"), ("mm_in", "Zoomed in")]
tw, th = 1000, 700
im = Image.new("RGBA", (tw * 2 + 8, th * 2 + 8), GOLD + (255,))
for n, (name, label) in enumerate(tiles):
    t = raw(name, MM)
    ring(t, (2016 - MM[0], 300 - MM[1], 2530 - MM[0], 900 - MM[1]))
    x, y = (n % 2) * (tw + 8), (n // 2) * (th + 8)
    im.paste(t, (x, y))
    tag(im, x + 26, y + 24, "Minimap: " + label, size=46)
save(im, "07b-minimap-states.jpg", 2400)

# 00 banner (description top) --------------------------------------------------------------------
im = raw("w_hd_on", (300, 420, 2500, 970)).resize((2400, 600), Image.LANCZOS)
shade = Image.new("RGBA", im.size, (0, 0, 0, 0))
sd = ImageDraw.Draw(shade)
for x in range(im.width):
    a = int(200 * max(0.0, 1 - abs(x - 1200) / 1000) ** 0.8)
    sd.line((x, 0, x, im.height), fill=(14, 12, 18, a))
im.alpha_composite(shade)
d = ImageDraw.Draw(im)
ft = font(True, 132)
title = "HD MAP & MINIMAP"
tw_ = d.textlength(title, font=ft)
d.text((1200 - tw_ / 2 + 4, 190 + 5), title, font=ft, fill=(0, 0, 0, 200))
d.text((1200 - tw_ / 2, 190), title, font=ft, fill=HOT + (255,))
sub = "T H E   W O R S T   A D D O N"
fs = font(False, 40)
sw = d.textlength(sub, font=fs)
d.text((1200 - sw / 2, 370), sub, font=fs, fill=TXT + (255,))
for y0 in (158, 440):
    d.line((1200 - 520, y0, 1200 - 40, y0), fill=GOLD + (230,), width=3)
    d.line((1200 + 40, y0, 1200 + 520, y0), fill=GOLD + (230,), width=3)
    d.polygon([(1200, y0 - 16), (1216, y0), (1200, y0 + 16), (1184, y0)], outline=GOLD + (255,), width=3)
save(im, "00-header.jpg")


def titled(im, cy, big, small, sub=True):
    """the banner's title block, centred at height cy"""
    cx = im.width // 2
    shade = Image.new("RGBA", im.size, (0, 0, 0, 0))
    sd = ImageDraw.Draw(shade)
    for x in range(im.width):
        a = int(200 * max(0.0, 1 - abs(x - cx) / (im.width * 0.42)) ** 0.8)
        sd.line((x, 0, x, im.height), fill=(14, 12, 18, a))
    im.alpha_composite(shade)
    d = ImageDraw.Draw(im)
    ft = font(True, big)
    title = "HD MAP & MINIMAP"
    w = d.textlength(title, font=ft)
    top = cy - int(big * 0.62)
    d.text((cx - w / 2 + 4, top + 5), title, font=ft, fill=(0, 0, 0, 200))
    d.text((cx - w / 2, top), title, font=ft, fill=HOT + (255,))
    rules = [top - int(big * 0.24)]
    if sub:
        s = "T H E   W O R S T   A D D O N"
        fs = font(False, small)
        d.text((cx - d.textlength(s, font=fs) / 2, top + int(big * 1.36)), s, font=fs, fill=TXT + (255,))
        rules.append(top + int(big * 1.9))
    else:
        rules.append(top + int(big * 1.36))
    k = big / 132
    for y0 in rules:
        d.line((cx - 520 * k, y0, cx - 40 * k, y0), fill=GOLD + (230,), width=3)
        d.line((cx + 40 * k, y0, cx + 520 * k, y0), fill=GOLD + (230,), width=3)
        d.polygon([(cx, y0 - 16 * k), (cx + 16 * k, y0), (cx, y0 + 16 * k), (cx - 16 * k, y0)], outline=GOLD + (255,), width=3)


# preview (the listing's tile), 16:9, the banner's look
im = raw("w_hd_on", (520, 196, 2500, 1310)).resize((1920, 1080), Image.LANCZOS)  # under the coordinate box and the Map Key bar
titled(im, 500, 132, 40)
save(im, "00-preview-16x9.jpg")

# Nexus page header 1300x372: wordmark in the top 55%, no subtitle (Nexus covers the rest)
im = raw("w_hd_on", (300, 420, 2500, 1050)).resize((1300, 372), Image.LANCZOS)
titled(im, 105, 84, 0, sub=False)
save(im, "00-nexus-header.jpg")


# 08 the setting: Settings > World Map > HD Map, on and off ----------------------------------------
def setting(name, rows=(824, 902)):
    x0 = 620
    im = raw(name, (x0, 125, x0 + 1300, 1190))
    ring(im, (1080 - x0, rows[0] - 125, 1886 - x0, rows[1] - 125))
    return im

im = split(setting("set_on_f4"), setting("set_off"), "HD Map: ON", "HD Map: OFF")
callout(im, 36, im.height - 150, "Settings > World Map > HD Map", "The cog on the Map Key opens Settings", size=40)
save(im, "08-setting.jpg", 2400)

# 03b Shroud on the Map: 100 % and 0 % ------------------------------------------------------------
def shroud(name):  # more map beside the panel than setting() shows
    x0, y0 = 400, 125
    im = raw(name, (x0, y0, x0 + 1496, 1440))
    ring(im, (1080 - x0, 864 - y0, 1886 - x0, 902 - y0))
    return im

im = split(shroud("shroud_100"), shroud("shroud_0"), "Shroud on the Map: 100%", "Shroud on the Map: 0%")
callout(im, 36, im.height - 150, "Settings > World Map > Shroud on the Map", "How much of the Shroud the HD map shows, 0 to 100%", size=40)
save(im, "03b-shroud-on-map.jpg", 2400)


# cards: each listing's link to the other, as a picture of its preview card -------------------------
def card(preview, name, line, out):
    W, PH, pad = 900, 506, 30
    pic = Image.open(preview).convert("RGB").resize((W, PH), Image.LANCZOS)
    ft, fa, fs = font(True, 40), font(False, 24), font(False, 27)
    probe = ImageDraw.Draw(Image.new("RGB", (8, 8)))

    def wrap(text, f, width):
        rows, cur = [], ""
        for word in text.split():
            if probe.textlength((cur + " " + word).strip(), font=f) <= width: cur = (cur + " " + word).strip()
            else: rows.append(cur); cur = word
        return rows + [cur]

    title, body = wrap(name, ft, W - pad * 2), wrap(line, fs, W - pad * 2)
    h = PH + 26 + len(title) * 50 + 40 + len(body) * 36 + 84
    im = Image.new("RGB", (W, h), (24, 22, 30))
    im.paste(pic, (0, 0))
    d = ImageDraw.Draw(im)
    y = PH + 22
    for row in title: d.text((pad, y), row, font=ft, fill=HOT); y += 50
    d.text((pad, y + 2), "by GreeneyeDS  ·  Enshrouded  ·  Nexus Mods", font=fa, fill=(170, 164, 150)); y += 44
    for row in body: d.text((pad, y), row, font=fs, fill=TXT); y += 36
    btn = "Open the mod's page  >"
    bw = int(d.textlength(btn, font=fa)) + 36
    d.rounded_rectangle((pad, y + 14, pad + bw, y + 60), radius=8, fill=(44, 38, 30), outline=GOLD, width=2)
    d.text((pad + 18, y + 22), btn, font=fa, fill=HOT)
    d.rounded_rectangle((1, 1, W - 2, h - 2), radius=6, outline=GOLD, width=3)
    im.save(OUT + out, quality=92)
    print(out, im.size)

card(OUT + "00-preview-16x9.jpg", "HD Map and Mini Map - The Worst Addon",
     "The whole of Embervale as a photo from straight above, on the World Map and the minimap of The Worst Map Mod.",
     "card-hd-map-addon.jpg")
card("C:/mods/enshrouded/UnlockMapMarkers/dist/nexus/images/00-preview-16x9.jpg", "In Game Map Markers and Mini Map - The Worst Map Mod",
     "Every marker on the World Map, a Map Key & Filters panel, Find on the map, a minimap on your HUD, and more. Needed for the HD Map.",
     "card-worst-map-mod.jpg")
