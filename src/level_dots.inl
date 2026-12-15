// Place dots along whole paths, including both ends of open paths. Match the
// pitch to each path so a closed outline has exactly one dot at its seam.
template<class Segment, class Emit>
void DrawOutlineDots(int budget, Segment segment, Emit emit) {
    float lengths[kLevelOutlineCount]{};
    float visible = 0;
    for (size_t i = 0; i < kLevelOutlineCount; ++i) {
        const auto& line = kLevelOutlines[i];
        for (uint32_t p = line.first; p+1 < line.first+line.count; ++p) {
            float x,y,u,v;
            const bool seen = segment(p,x,y,u,v);
            const float len = std::hypot(u-x,v-y);
            lengths[i] += len;
            if (seen) visible += len;
        }
    }
    // On the sprite fallback count first to avoid dropping the last areas.
    float pitch = 7;
    if (budget) pitch = std::max(pitch, visible / float(budget));
    for (int pass = 0; ; ++pass) {
        int count = 0;
        for (size_t i = 0; i < kLevelOutlineCount; ++i) {
            const auto& line = kLevelOutlines[i];
            if (lengths[i] <= 0) continue;
            const auto& a = kLevelOutlinePoints[line.first];
            const auto& b = kLevelOutlinePoints[line.first+line.count-1];
            const bool closed = a[0]==b[0] && a[1]==b[1];
            const int steps = std::max(1, int(std::round(lengths[i] / pitch)));
            const float spacing = lengths[i] / steps;
            float start = 0;
            int dot = 0;
            for (uint32_t p = line.first; p+1 < line.first+line.count; ++p) {
                float x,y,u,v;
                const bool seen = segment(p,x,y,u,v);
                const float len = std::hypot(u-x,v-y);
                if (len <= 0) continue;
                const float end = start + len;
                if (!seen) dot = std::max(dot, int(std::ceil(end / spacing)));
                else while (dot < steps && dot * spacing <= end) {
                    const float t = std::clamp((dot++ * spacing - start)/len, 0.f, 1.f);
                    if (budget) ++count;
                    else emit(x + (u-x)*t, y + (v-y)*t);
                }
                if (seen && !closed && p+2 == line.first+line.count) {
                    if (budget) ++count;
                    else emit(u,v);
                }
                start = end;
            }
        }
        if (!budget) return;
        if (count <= budget || pass >= 24) budget = 0;
        else pitch *= std::max(1.05f, float(count)/budget);
    }
}
