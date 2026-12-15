// Shared live-map camera anchor and clipped overlay triangles.
namespace spin {
struct Camera { float tx{}, tz{}, h0{}; };
using Vtx = smooth_highlight::Vertex;
struct Emitter {
    smooth_highlight::Batch batch;
    float left, top, right, bottom;
    void* widget;
    uint32_t image = 0;
    const uint32_t* pixels = nullptr; // the image's own (asked for again each frame it is drawn)
    uint64_t key = 0;
    std::shared_ptr<const void> owner; // what holds the pixels
    int drawn = 0, tris = 0, refused = 0, budget = 0;
    // What was sent, kept: while the view rests the same triangles go out again as they are (nothing is worked out)
    struct Kept {
        const uint32_t* pixels;
        uint64_t key;
        std::shared_ptr<const void> owner;
        smooth_highlight::Batch batch;
    };
    std::vector<Kept> kept;
    std::vector<Kept>* collect = nullptr; // (a worker's: its batches for the UI thread to send, in order)
    bool Inside(const Vtx& v) const { return v.x >= left && v.x <= right && v.y >= top && v.y <= bottom; }
    void Flush() {
        if (collect) {
            if (!batch.indices.empty()) collect->push_back({pixels, key, owner, std::move(batch)});
            batch = {};
            return;
        }
        if (!batch.indices.empty()) {
            if (ui_mesh::Draw(widget, batch, image)) ++drawn, tris += static_cast<int>(batch.indices.size() / 3);
            else ++refused;
            kept.push_back({pixels, key, owner, batch});
        }
        batch.vertices.clear(), batch.indices.clear();
    }
    bool Full() const { return batch.vertices.size() > 58000 || batch.indices.size() > 58000; }
    bool Spent() const { return tris + static_cast<int>(batch.indices.size() / 3) >= budget; }
    // A quad a b c d (round its edge), cut to the view's box
    void Quad(const Vtx& a, const Vtx& b, const Vtx& c, const Vtx& d) {
        if (Inside(a) && Inside(b) && Inside(c) && Inside(d)) {
            const uint16_t i = static_cast<uint16_t>(batch.vertices.size());
            batch.vertices.insert(batch.vertices.end(), {a, b, c, d});
            batch.indices.insert(batch.indices.end(), {i, static_cast<uint16_t>(i + 1), static_cast<uint16_t>(i + 2), i,
                                                       static_cast<uint16_t>(i + 2), static_cast<uint16_t>(i + 3)});
            return;
        }
        // (wholly off one side: nothing)
        if ((a.x < left && b.x < left && c.x < left && d.x < left) || (a.x > right && b.x > right && c.x > right && d.x > right) ||
            (a.y < top && b.y < top && c.y < top && d.y < top) || (a.y > bottom && b.y > bottom && c.y > bottom && d.y > bottom))
            return;
        Vtx poly[12] = {a, b, c, d}, next[12];
        int n = 4;
        // each side of the box: keep what is inside, a new corner where an edge crosses
        for (int side = 0; side < 4 && n >= 3; ++side) {
            const auto dist = [&](const Vtx& v) {
                return side == 0 ? v.x - left : side == 1 ? right - v.x : side == 2 ? v.y - top : bottom - v.y;
            };
            int m = 0;
            for (int i = 0; i < n; ++i) {
                const Vtx& p = poly[i];
                const Vtx& q = poly[(i + 1) % n];
                const float dp = dist(p), dq = dist(q);
                if (dp >= 0.0f) next[m++] = p;
                if ((dp >= 0.0f) != (dq >= 0.0f)) {
                    const float t = dp / (dp - dq);
                    Vtx v = p;
                    v.x = p.x + (q.x - p.x) * t, v.y = p.y + (q.y - p.y) * t, v.u = p.u + (q.u - p.u) * t, v.v = p.v + (q.v - p.v) * t;
                    uint32_t col = 0;
                    for (int ch = 0; ch < 4; ++ch) {
                        const float pc = static_cast<float>((p.colour >> (8 * ch)) & 0xff), qc = static_cast<float>((q.colour >> (8 * ch)) & 0xff);
                        col |= static_cast<uint32_t>(pc + (qc - pc) * t) << (8 * ch);
                    }
                    v.colour = col;
                    next[m++] = v;
                }
            }
            n = std::min(m, 11);
            std::memcpy(poly, next, sizeof(Vtx) * static_cast<size_t>(n));
        }
        if (n < 3) return;
        const uint16_t i = static_cast<uint16_t>(batch.vertices.size());
        batch.vertices.insert(batch.vertices.end(), poly, poly + n);
        for (int k = 1; k + 1 < n; ++k)
            batch.indices.insert(batch.indices.end(), {i, static_cast<uint16_t>(i + k), static_cast<uint16_t>(i + k + 1)});
    }
};

}
