// Settings > Advanced > Level Areas: the World Map shows the areas of the enemies' levels (levels.h, from the levels
// the game gives its placed objects), each in a colour from green (low) through orange and red to purple and blue
// (high), with dark borders and its level in a box. Drawn over the map (it took the place of Region Colors).
// Included by map_key_panel.cpp after regions.inl.

// The level area at world (x, z) metres, or -1 off the land
int LevelAreaAt(float x, float z) {
    if (!(x >= 0.0f && z >= 0.0f)) return -1;
    const int cx = static_cast<int>(x) / kLevelCellMeters, cz = static_cast<int>(z) / kLevelCellMeters;
    if (cx >= kLevelGridSize || cz >= kLevelGridSize) return -1;
    int at = 0;
    for (uint32_t r = kLevelRowStart[cz]; r < kLevelRowStart[cz + 1]; ++r) {
        at += kLevelRuns[r].cells;
        if (cx < at) return static_cast<int>(kLevelRuns[r].area) - 1;
    }
    return -1;
}

// A level's colour (0xAABBGGRR): blended between stops
uint32_t LevelAreaColor(int area) {
    struct Stop {
        int level;
        uint8_t r, g, b;
    };
    static constexpr Stop kStops[] = {{1, 0x8f, 0xbf, 0x6a},  {9, 0xc8, 0xc0, 0x5a},  {15, 0xd8, 0xa8, 0x48},
                                      {21, 0xe0, 0x88, 0x48}, {27, 0xc8, 0x60, 0x48}, {32, 0xd0, 0x68, 0x7c},
                                      {38, 0xa8, 0x70, 0xb8}, {44, 0x80, 0x78, 0xc8}, {48, 0x68, 0xa8, 0xd0}};
    if (area < 0 || area >= static_cast<int>(kLevelAreaCount)) return 0xff808080u;
    const int level = kLevelAreaLevels[area];
    const Stop* hi = kStops;
    while (hi + 1 < std::end(kStops) && hi->level < level) ++hi;
    const Stop* lo = hi > kStops ? hi - 1 : hi;
    const float t = hi->level > lo->level ? static_cast<float>(level - lo->level) / (hi->level - lo->level) : 0.0f;
    auto mix = [&](uint8_t a, uint8_t b) { return static_cast<uint32_t>(a + (b - a) * std::min(1.0f, std::max(0.0f, t))); };
    return 0xff000000u | mix(lo->b, hi->b) << 16 | mix(lo->g, hi->g) << 8 | mix(lo->r, hi->r);
}

// How much of the level areas shows at world (x, z): 1 inside the regions shown, faint or none outside them
constexpr float kLevelOutsideDim = 0.3f;
float LevelAreaShown(float x, float z) {
    if (!OutsideFocusedRegion(x, z)) return 1.0f;
    return g_regionOutsideHide ? 0.0f : kLevelOutsideDim;
}

// The World Map's view: zoom (px per metre) and where world (0, mapWorldH) sits on screen
bool LevelMapView(uint8_t* mapState, float& zoom, float& originX, float& originY, float& mapWorldH) {
    if (!mapState) return false;
    uint8_t* mapView = *reinterpret_cast<uint8_t**>(mapState + 8);
    if (!mapView) return false;
    zoom = *reinterpret_cast<float*>(mapView + 0x10);
    mapWorldH = *reinterpret_cast<float*>(mapView + 0x3c);
    if (mapWorldH <= 100.0f) mapWorldH = 10240.0f;
    originX = *reinterpret_cast<float*>(mapView + 0x1c8) + *reinterpret_cast<float*>(mapView + 0x188) -
              *reinterpret_cast<float*>(mapView + 0x1d0);
    originY = *reinterpret_cast<float*>(mapView + 0x1cc) + *reinterpret_cast<float*>(mapView + 0x18c) -
              *reinterpret_cast<float*>(mapView + 0x1d4);
    return zoom > 0.0f;
}

// The tint as the areas' triangles (make_level_borders.py: the same smoothed edges as the borders, so the two meet;
// the grid's 40 m squares were jagged against the smooth lines, the user, 2026-12-13), cut at the menu banner
bool DrawLevelTintTriangles(void* widgetRaw, float clipTop, float zoom, float originX, float originY, float mapWorldH) {
    if (!ui_mesh::Ready()) return false;
    // Corners shared between triangles (each corner is one area's): the frame's UI vertices are one 64k buffer for
    // everything drawn, and a tint at 3-4 corners a triangle left no room for the borders zoomed out (2026-12-13)
    smooth_highlight::Batch batch;
    batch.vertices.reserve(kLevelTintPointCount + 512), batch.indices.reserve(kLevelTriangleCount * 3 + 512);
    const float alpha = g_levelTintPct * 0.01f;
    static std::vector<uint8_t> areaOf;
    if (areaOf.size() != kLevelTintPointCount) {
        areaOf.assign(kLevelTintPointCount, 0);
        for (size_t i = 0; i < kLevelTriangleCount; ++i)
            areaOf[kLevelTriangles[i].a] = areaOf[kLevelTriangles[i].b] = areaOf[kLevelTriangles[i].c] = kLevelTriangles[i].area;
    }
    struct P { float x, y, wx, wz; };
    auto at = [&](uint16_t c) {
        const float wx = kLevelTintPoints[c][0], wz = kLevelTintPoints[c][1];
        return P{originX + wx * zoom, originY + (mapWorldH - wz) * zoom, wx, wz};
    };
    auto colourOf = [&](uint8_t area, float wx, float wz) {
        return smooth_highlight::Alpha(LevelAreaColor(area) & 0x00ffffffu, alpha * LevelAreaShown(wx, wz));
    };
    for (size_t c = 0; c < kLevelTintPointCount; ++c) {
        const P p = at(static_cast<uint16_t>(c));
        batch.vertices.push_back({p.x, p.y, colourOf(areaOf[c], p.wx, p.wz)});
    }
    for (size_t i = 0; i < kLevelTriangleCount; ++i) {
        const LevelTriangle& tr = kLevelTriangles[i];
        const uint16_t c[3] = {tr.a, tr.b, tr.c};
        const P p[3] = {at(c[0]), at(c[1]), at(c[2])};
        const int below = (p[0].y >= clipTop) + (p[1].y >= clipTop) + (p[2].y >= clipTop);
        if (!below) continue;
        if (below == 3) {
            for (uint16_t k : c) batch.indices.push_back(k);
            continue;
        }
        if (batch.vertices.size() + 4 > 60000) continue;
        // across the menu banner: the part below it, with its own corners
        P out[4];
        int n = 0;
        for (int k = 0; k < 3; ++k) {
            const P& a = p[k];
            const P& b = p[(k + 1) % 3];
            const bool ain = a.y >= clipTop, bin = b.y >= clipTop;
            if (ain) out[n++] = a;
            if (ain != bin) {
                const float s = (clipTop - a.y) / (b.y - a.y);
                out[n++] = {a.x + (b.x - a.x) * s, clipTop, a.wx + (b.wx - a.wx) * s, a.wz + (b.wz - a.wz) * s};
            }
        }
        const auto base = static_cast<uint16_t>(batch.vertices.size());
        for (int k = 0; k < n; ++k) batch.vertices.push_back({out[k].x, out[k].y, colourOf(tr.area, out[k].wx, out[k].wz)});
        for (int k = 1; k + 1 < n; ++k)
            batch.indices.push_back(base), batch.indices.push_back(static_cast<uint16_t>(base + k)),
                batch.indices.push_back(static_cast<uint16_t>(base + k + 1));
    }
    if (batch.indices.size() > 60000) batch.indices.resize(60000 - 60000 % 3);
    return ui_mesh::Draw(widgetRaw, batch);
}

// The tint (without ui_mesh): sampled on a grid of screen cells (8 px, up to a level cell's size zoomed in: the UI renderer drops draws
// past a few thousand a frame), one strip per run of an area in a row
void DrawLevelAreasOnMap(void* widgetRaw, const float* rootRect, uint8_t* mapState) {
    if (!g_levelAreas || g_levelTintPct <= 0 || !widgetRaw) return; // (Tint 0 %: borders and numbers only)
    float zoom = 0.0f, originX = 0.0f, originY = 0.0f, mapWorldH = 0.0f;
    if (!LevelMapView(mapState, zoom, originX, originY, mapWorldH)) return;
    const float left = rootRect[0], top = rootRect[1] + 114.0f; // below the menu banner
    const float right = rootRect[0] + (rootRect[2] > 100.0f ? rootRect[2] : 1920.0f);
    const float bottom = rootRect[1] + (rootRect[3] > 100.0f ? rootRect[3] : 1080.0f);
    if (DrawLevelTintTriangles(widgetRaw, top, zoom, originX, originY, mapWorldH)) return;
    const float kCell = std::max(8.0f, std::min(24.0f, kLevelCellMeters * zoom));
    for (float y = top; y < bottom; y += kCell) {
        const float wz = mapWorldH - (y + kCell * 0.5f - originY) / zoom;
        int runArea = -1;
        float runShown = 0.0f, runX = left;
        for (float x = left; x <= right; x += kCell) {
            const float wx = (x + kCell * 0.5f - originX) / zoom;
            int a = x < right ? LevelAreaAt(wx, wz) : -1;
            const float shown = a >= 0 ? LevelAreaShown(wx, wz) : 0.0f;
            if (shown <= 0.0f) a = -1;
            if (a == runArea && shown == runShown) continue;
            if (runArea >= 0) DrawSolidRectAbs(widgetRaw, runX, y, x - runX, kCell, LevelAreaColor(runArea),
                                            g_levelTintPct * 0.01f * runShown);
            runArea = a;
            runShown = shown;
            runX = x;
        }
    }
}

// The borders smoothed once: the outlines run on the level grid in straight and 45 degree steps; three rounds of corner
// cutting (Chaikin) turn them into soft curves, ends kept (a closed one, its first point again at the end, stays closed)
const std::vector<std::vector<std::pair<float, float>>>& SmoothLevelOutlines() {
    static const auto lines = [] {
        std::vector<std::vector<std::pair<float, float>>> out(kLevelOutlineCount);
        for (size_t o = 0; o < kLevelOutlineCount; ++o) {
            const LevelOutline& line = kLevelOutlines[o];
            std::vector<std::pair<float, float>> pts;
            for (uint32_t p = line.first; p < line.first + line.count; ++p)
                pts.push_back({float(kLevelOutlinePoints[p][0]), float(kLevelOutlinePoints[p][1])});
            const bool closed = pts.size() > 2 && pts.front() == pts.back();
            for (int round = 0; round < 0 && pts.size() > 2; ++round) { // (smoothed by make_level_borders.py, as the tint)
                std::vector<std::pair<float, float>> next;
                if (!closed) next.push_back(pts.front());
                for (size_t i = 0; i + 1 < pts.size(); ++i) {
                    const auto [ax, ay] = pts[i];
                    const auto [bx, by] = pts[i + 1];
                    next.push_back({ax * 0.75f + bx * 0.25f, ay * 0.75f + by * 0.25f});
                    next.push_back({ax * 0.25f + bx * 0.75f, ay * 0.25f + by * 0.75f});
                }
                if (closed) next.push_back(next.front());
                else next.push_back(pts.back());
                pts.swap(next);
            }
            out[o] = std::move(pts);
        }
        return out;
    }();
    return lines;
}

// The borders as thin dark lines with soft edges (ui_mesh triangles), as Map Biomes Coloured draws its region edges
// (the user, 2026-12-13: "the borders cleaner"); the dotted beads below only without ui_mesh
bool DrawLevelBorderLines(void* widgetRaw, float left, float top, float right, float bottom, float zoom, float originX,
                          float originY, float mapWorldH) {
    if (!ui_mesh::Ready()) return false;
    smooth_highlight::Batch batch;
    batch.vertices.reserve(16384), batch.indices.reserve(24576);
    constexpr float kCore = 1.1f, kSoft = 1.0f; // half the solid width, and the fade beyond it (screen px)
    constexpr uint32_t kInk = 0x00141414u;
    const float clipTop = top + 114.0f;
    // a quad from a to b, half width w, alpha ain at the middle line and aout at the edge
    auto band = [&](float ax, float ay, float bx, float by, float nx, float ny, float w0, float w1, float a0, float a1) {
        if (batch.vertices.size() + 8 > 60000 || batch.indices.size() + 18 > 60000) return;
        const auto base = static_cast<uint16_t>(batch.vertices.size());
        for (int side = -1; side <= 1; side += 2) {
            const uint16_t s = static_cast<uint16_t>(batch.vertices.size());
            batch.vertices.push_back({ax + nx * w0 * side, ay + ny * w0 * side, smooth_highlight::Alpha(kInk, a0)});
            batch.vertices.push_back({bx + nx * w0 * side, by + ny * w0 * side, smooth_highlight::Alpha(kInk, a0)});
            batch.vertices.push_back({ax + nx * w1 * side, ay + ny * w1 * side, smooth_highlight::Alpha(kInk, a1)});
            batch.vertices.push_back({bx + nx * w1 * side, by + ny * w1 * side, smooth_highlight::Alpha(kInk, a1)});
            for (uint16_t i : {0, 1, 2, 1, 3, 2}) batch.indices.push_back(static_cast<uint16_t>(s + i));
        }
        // the solid core between the two inner edges
        for (uint16_t i : {0, 1, 4, 1, 5, 4}) batch.indices.push_back(static_cast<uint16_t>(base + i));
    };
    for (const auto& pts : SmoothLevelOutlines()) {
        // pieces under 5 px merged into the next (zoomed out, every piece as its own band ran past ui_mesh's limit and
        // no border was drawn at all, 2026-12-13)
        for (size_t i = 0, j = 1; j < pts.size(); i = j, ++j) {
            const float sx = pts[i].first * zoom, sy = pts[i].second * zoom;
            while (j + 1 < pts.size() && std::hypot(pts[j].first * zoom - sx, pts[j].second * zoom - sy) < 5.0f) ++j;
            float ax = originX + pts[i].first * zoom, ay = originY + (mapWorldH - pts[i].second) * zoom;
            float bx = originX + pts[j].first * zoom, by = originY + (mapWorldH - pts[j].second) * zoom;
            if (std::max(ax, bx) < left - 4.0f || std::min(ax, bx) > right + 4.0f || std::max(ay, by) < clipTop ||
                std::min(ay, by) > bottom + 4.0f)
                continue;
            // cut at the menu banner
            if (ay < clipTop || by < clipTop) {
                const float t = (clipTop - ay) / (by - ay);
                if (ay < clipTop) ax += (bx - ax) * t, ay = clipTop;
                else bx = ax + (bx - ax) * t, by = clipTop;
            }
            const float dx = bx - ax, dy = by - ay, len = std::sqrt(dx * dx + dy * dy);
            if (len < 0.01f) continue;
            const float shown = LevelAreaShown((ax + bx) * 0.5f / zoom - originX / zoom, mapWorldH - ((ay + by) * 0.5f - originY) / zoom);
            if (shown <= 0.0f) continue;
            // (each piece reaches its core's half width past both ends, so the joins between pieces have no gaps)
            const float ux = dx / len, uy = dy / len, nx = -uy, ny = ux, ext = kCore;
            band(ax - ux * ext, ay - uy * ext, bx + ux * ext, by + uy * ext, nx, ny, kCore, kCore + kSoft, 0.8f * shown, 0.0f);
        }
    }
    return ui_mesh::Draw(widgetRaw, batch);
}

// The borders (dark beads evenly spaced on screen) and each area's level in a light box
void DrawLevelBordersOnMap(void* widgetRaw, const float* rootRect, uint8_t* mapState) {
    if (!g_levelAreas || !widgetRaw) return;
    float zoom = 0.0f, originX = 0.0f, originY = 0.0f, mapWorldH = 0.0f;
    if (!LevelMapView(mapState, zoom, originX, originY, mapWorldH)) return;
    {
        const float l = rootRect[0], tp = rootRect[1];
        const float r = l + (rootRect[2] > 100.0f ? rootRect[2] : 1920.0f), b = tp + (rootRect[3] > 100.0f ? rootRect[3] : 1080.0f);
        if (DrawLevelBorderLines(widgetRaw, l, tp, r, b, zoom, originX, originY, mapWorldH)) return;
    }
    const float left = rootRect[0], top = rootRect[1];
    const float right = left + (rootRect[2] > 100.0f ? rootRect[2] : 1920.0f);
    const float bottom = top + (rootRect[3] > 100.0f ? rootRect[3] : 1080.0f);
    constexpr float kBead = 3.4f;
    constexpr int kMaxBeads = 900; // the UI renderer's budget, shared with the deposits
    // A segment on screen (below the menu banner), in screen pixels
    auto segment = [&](uint32_t p, float& ax, float& ay, float& bx, float& by) {
        ax = originX + kLevelOutlinePoints[p][0] * zoom;
        ay = originY + (mapWorldH - kLevelOutlinePoints[p][1]) * zoom;
        bx = originX + kLevelOutlinePoints[p + 1][0] * zoom;
        by = originY + (mapWorldH - kLevelOutlinePoints[p + 1][1]) * zoom;
        return !(std::max(ax, bx) < left - 8.0f || std::min(ax, bx) > right + 8.0f || std::max(ay, by) < top + 114.0f ||
                 std::min(ay, by) > bottom + 8.0f);
    };
    // Every border on screen gets its beads: 7 px apart, wider when that would run over the budget
    float shownLength = 0.0f;
    for (size_t o = 0; o < kLevelOutlineCount; ++o) {
        const LevelOutline& line = kLevelOutlines[o];
        for (uint32_t p = line.first; p + 1 < line.first + line.count; ++p) {
            float ax, ay, bx, by;
            if (segment(p, ax, ay, bx, by)) shownLength += std::sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
        }
    }
    const float spacing = std::max(7.0f, shownLength / kMaxBeads);
    int beads = 0;
    for (size_t o = 0; o < kLevelOutlineCount && beads < kMaxBeads; ++o) {
        const LevelOutline& line = kLevelOutlines[o];
        float carry = 0.0f;
        for (uint32_t p = line.first; p + 1 < line.first + line.count && beads < kMaxBeads; ++p) {
            float ax, ay, bx, by;
            const bool onScreen = segment(p, ax, ay, bx, by);
            const float len = std::sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
            if (len <= 0.0f) continue;
            if (onScreen) {
                for (float t = spacing - carry; t <= len && beads < kMaxBeads; t += spacing) {
                    const float x = ax + (bx - ax) * t / len, y = ay + (by - ay) * t / len;
                    if (y < top + 114.0f) continue;
                    const float shown = LevelAreaShown((x - originX) / zoom, mapWorldH - (y - originY) / zoom);
                    if (shown <= 0.0f) continue;
                    DrawAssetRectAbs(widgetRaw, kCirclePrimitive, x - kBead * 0.5f, y - kBead * 0.5f, kBead, kBead,
                                     0xff202020u, 0.75f * shown);
                    ++beads;
                }
            }
            carry = std::fmod(carry + len, spacing);
        }
    }

}

// The levels: a dark badge per area piece, on its point deepest inside, its frame in the area's colour. Drawn after the
// mod's icons (with the borders, under them, wooden chests covered the numbers, 2026-11-14)
void DrawLevelBadgesOnMap(void* widgetRaw, const float* rootRect, uint8_t* mapState) {
    if (!g_levelAreas || !g_levelNumbers || !widgetRaw) return; // (Settings > Level Numbers off: tint and borders only)
    float zoom = 0.0f, originX = 0.0f, originY = 0.0f, mapWorldH = 0.0f;
    if (!LevelMapView(mapState, zoom, originX, originY, mapWorldH)) return;
    const float left = rootRect[0], top = rootRect[1];
    const float right = left + (rootRect[2] > 100.0f ? rootRect[2] : 1920.0f);
    const float bottom = top + (rootRect[3] > 100.0f ? rootRect[3] : 1080.0f);
    for (size_t i = 0; i < kLevelLabelCount; ++i) {
        const LevelLabel& l = kLevelLabels[i];
        const float x = originX + l.x * zoom, y = originY + (mapWorldH - l.z) * zoom;
        constexpr float kW = 48.0f, kH = 34.0f;
        if (x < left + kW || x > right - kW || y < top + 114.0f + kH || y > bottom - kH) continue;
        const float shown = LevelAreaShown(l.x, l.z);
        if (shown <= 0.0f) continue;
        char text[8];
        std::snprintf(text, sizeof(text), "%u", static_cast<unsigned>(kLevelAreaLevels[l.area]));
        DrawFramedBoxAbs(widgetRaw, x - kW * 0.5f, y - kH * 0.5f, kW, kH, 0xff141414u, 0.88f * shown, LevelAreaColor(l.area),
                         shown, 5.0f);
        DrawLabelAbs(x - kW * 0.5f, y - kH * 0.5f, kW, kH, text, 0xffffffffu, shown, TextAlignH::Center, TextAlignV::Center,
                     nullptr, 1.5f);
    }
}
