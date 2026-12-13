// Live View uses the game camera, including its perspective. Keep the floor relief
// and hazards in world metres until the last step. No edits to the 2D trap art.
struct LiveDungeonMesh {
    struct P {
        float x, y, z;
    };
    halls::spin::Emitter out{};
    const float *v, *p, *vp;
    LiveDungeonMesh(void *w, const float *view, const float *proj, const float *viewport) : v(view), p(proj), vp(viewport) {
        out.widget = w;
        out.left = vp[0], out.top = vp[1], out.right = vp[0] + vp[2], out.bottom = vp[1] + vp[3];
    }
    float Depth(P a) const { return a.x * v[2] + a.y * v[6] + a.z * v[10] + v[14]; }
    bool Project(P a, halls::spin::Vtx &q) const {
        const float d = Depth(a);
        if (!(d > 0.5f))
            return false;
        const float x = (a.x * v[0] + a.y * v[4] + a.z * v[8] + v[12]) / d;
        const float y = (a.x * v[1] + a.y * v[5] + a.z * v[9] + v[13]) / d;
        q.x = vp[0] + (1 + x * p[0] + y * p[4] + p[8] + p[12]) * vp[2] * 0.5f;
        q.y = vp[1] + (1 - x * p[1] - y * p[5] - p[9] - p[13]) * vp[3] * 0.5f;
        return std::isfinite(q.x) && std::isfinite(q.y);
    }
    void Face(P a, P b, P c, P d, uint32_t colour) {
        halls::spin::Vtx q[4]{};
        if (!Project(a, q[0]) || !Project(b, q[1]) || !Project(c, q[2]) || !Project(d, q[3]))
            return;
        for (auto &pt : q)
            pt.colour = colour;
        if (out.Full())
            out.Flush();
        out.Quad(q[0], q[1], q[2], q[3]);
    }
    void Strip(P a, P b, float width, uint32_t colour) {
        const float dx = b.x - a.x, dz = b.z - a.z;
        const float f = width * 0.5f / std::max(0.001f, std::sqrt(dx * dx + dz * dz));
        Face({a.x - dz * f, a.y, a.z + dx * f}, {b.x - dz * f, b.y, b.z + dx * f}, {b.x + dz * f, b.y, b.z - dx * f},
             {a.x + dz * f, a.y, a.z - dx * f}, colour);
    }
    // Project only the selected walking cells. A soft border leaves the outer
    // walls and doorways visible, without the terrain and roofs beyond them.
    void FrameFloor(const halls::DetailLevel &lv, float x, float z) {
        if (!ui_mesh::Ready() || lv.w <= 0)
            return;
        constexpr int W = 160, H = 100;
        float mask[H][W]{};
        const float sx = vp[2] / (W - 1), sy = vp[3] / (H - 1);
        const int cx = int((x - lv.x0) * 0.5f), cz = int((z - lv.z0) * 0.5f);
        const int reach = std::min(350, int(g_dist * 1.6f) + 12);
        bool visible = false;
        for (int j = std::max(0, cz - reach); j < std::min(lv.h, cz + reach + 1); ++j)
            for (int i = std::max(0, cx - reach); i < std::min(lv.w, cx + reach + 1); ++i) {
                const size_t idx = 2 * (size_t(j) * lv.w + i);
                if (lv.span[idx] == 65535)
                    continue;
                P a{float(lv.x0 + 2 * i + 1), float(lv.span[idx]) + 0.8f, float(lv.z0 + 2 * j + 1)};
                halls::spin::Vtx q{};
                if (!Project(a, q))
                    continue;
                const float u = (q.x - vp[0]) / sx, t = (q.y - vp[1]) / sy;
                const float r = std::max(2.0f, std::fabs(p[0]) * vp[2] * 3.0f / (Depth(a) * sx));
                if (u < -r || u > W + r || t < -r || t > H + r)
                    continue;
                visible = true;
                for (int row = std::max(0, int(t - r)); row <= std::min(H - 1, int(t + r)); ++row) {
                    const float dy = (row - t) / r;
                    for (int col = std::max(0, int(u - r)); col <= std::min(W - 1, int(u + r)); ++col) {
                        const float dx = (col - u) / r;
                        mask[row][col] = std::max(mask[row][col], 1.0f - dx * dx - dy * dy);
                    }
                }
            }
        if (!visible)
            return;
        auto vertex = [&](int i, int j) {
            const float fade = std::clamp(mask[j][i] * 1.7f, 0.0f, 1.0f);
            return halls::spin::Vtx{vp[0] + sx * i, vp[1] + sy * j, 0x00191310u | (uint32_t(255 * (1 - fade)) << 24)};
        };
        for (int j = 0; j < H - 1; ++j)
            for (int i = 0; i < W - 1;) {
                const auto a = vertex(i, j), d = vertex(i, j + 1);
                int end = i + 1;
                if (a.colour == d.colour)
                    while (end < W - 1 && vertex(end, j).colour == a.colour && vertex(end, j + 1).colour == a.colour &&
                           vertex(end + 1, j).colour == a.colour && vertex(end + 1, j + 1).colour == a.colour)
                        ++end;
                const auto b = vertex(end, j), c = vertex(end, j + 1);
                if ((a.colour | b.colour | c.colour | d.colour) >> 24) {
                    if (out.Full())
                        out.Flush();
                    out.Quad(a, b, c, d);
                }
                i = end;
            }
        out.Flush();
    }
    // Small screen-space arrow. Direction of travel is vertical even overhead.
    void Arrow(float x, float y, float dx, float dy, uint32_t colour) {
        const float len = std::max(0.001f, std::hypot(dx, dy));
        dx /= len;
        dy /= len;
        auto point = [&](float u, float t) { return halls::spin::Vtx{x + dy * u + dx * t, y - dx * u + dy * t, colour}; };
        out.Quad(point(-9, 0), point(0, 10), point(9, 0), point(0, 0));
        out.Quad(point(-3, 0), point(3, 0), point(3, -9), point(-3, -9));
    }
    void Passages(int site, const halls::DetailLevel &floor) {
        if (site < 0 || !ui_mesh::Ready())
            return;
        auto landing = [&](float x, float y, float z, const char *name, bool up, float width) {
            if (halls::LevelScore(floor, x, y, z) > 4.5f || !halls::OnDungeonFloor(x, y, z, site, 5, 4.0f))
                return;
            halls::spin::Vtx q{};
            if (!Project({x, y, z}, q) || !out.Inside(q))
                return;
            const uint32_t colour = up ? 0xffeedd80u : 0xff6ebeffu;
            // Rim at the opening, with short rails fading into the cutaway.
            const float sign = up ? 1.0f : -1.0f;
            const P corners[] = {
                {x - width, y, z - width}, {x + width, y, z - width}, {x + width, y, z + width}, {x - width, y, z + width}};
            for (int i = 0; i < 4; ++i) {
                const P a = corners[i], b = corners[(i + 1) % 4];
                Strip(a, b, 0.34f, 0xff221b14u);
                Strip(a, b, 0.16f, colour);
                for (int k = 0; k < 3; ++k) {
                    P lo = a, hi = a;
                    lo.y += k * sign;
                    hi.y += (k + 1) * sign;
                    const float dx = v[0] * 0.10f, dz = v[8] * 0.10f;
                    Face({lo.x - dx, lo.y, lo.z - dz}, {lo.x + dx, lo.y, lo.z + dz}, {hi.x + dx, hi.y, hi.z + dz},
                         {hi.x - dx, hi.y, hi.z - dz}, (colour & 0xffffffu) | ((215u - k * 65u) << 24));
                }
            }
            out.Flush();
            const float w = umm_lang::TextWidth(name) * 1.3f + 44;
            float ty = q.y;
            for (P c : corners) {
                halls::spin::Vtx edge{};
                if (Project(c,edge)) ty = up ? std::min(ty,edge.y) : std::max(ty,edge.y);
            }
            ty += up ? -45.0f : 17.0f;
            const float tx = q.x - w * 0.5f;
            if (tx < out.left || tx + w > out.right || ty < out.top + 150 || ty + 28 > out.bottom)
                return;
            DrawSolidRectAbs(out.widget, tx, ty, w, 28, 0xff15191au, 0.91f);
            Arrow(tx + 15, ty + 14, 0, -sign, colour);
            out.Flush();
            DrawLabelAbs(tx + 28, ty, w - 31, 28, name, colour, 1, TextAlignH::Center, TextAlignV::Center);
        };
        auto shaft = [&](const halls::LiftShaft &l, const char *name) {
            char text[48];
            std::snprintf(text, sizeof(text), "%s  %.0f m", name, l.top - l.bottom);
            landing(l.x, l.bottom, l.z, text, true, 4);
            landing(l.x, l.top, l.z, text, false, 4);
        };
        for (const auto &l : halls::kLiftShafts)
            shaft(l, "Lift");
        for (const auto &c : halls::kClimbShafts) {
            bool lift = false;
            for (const auto &l : halls::kLiftShafts)
                if (std::fabs(c.x - l.x) < 1 && std::fabs(c.z - l.z) < 1 && std::fabs(c.bottom - l.bottom) < 3)
                    lift = true;
            if (!lift)
                shaft(c, "Climb");
        }
        for (const auto &pad : halls::kJumpPads)
            landing(pad.x, pad.y, pad.z, "Jump", true, 1.8f);
    }
    void Player(P pos, float viewY, int mine, int shown) {
        const bool other = shown >= 0 && mine != shown;
        P mark{pos.x, (other ? viewY : pos.y) + 1, pos.z};
        halls::spin::Vtx q{};
        const float cx = vp[0] + vp[2] * 0.5f, cy = vp[1] + vp[3] * 0.5f;
        bool behind = !Project(mark, q);
        if (behind) {
            // Use direction before perspective division for points behind the eye.
            q.x = cx + p[0] * vp[2] * (mark.x * v[0] + mark.y * v[4] + mark.z * v[8] + v[12]);
            q.y = cy - p[5] * vp[3] * (mark.x * v[1] + mark.y * v[5] + mark.z * v[9] + v[13]);
        }
        if (!std::isfinite(q.x + q.y))
            return;
        const float dx = q.x - cx, dy = q.y - cy;
        const float limit = std::max(std::fabs(dx) / std::max(1.0f, cx - out.left - 26),
                                     std::fabs(dy) / std::max(1.0f, cy - out.top - (dy < 0 ? 183 : 40)));
        const bool edge = limit > 1 || behind;
        if (edge && limit > 0.001f)
            q.x = cx + dx / limit, q.y = cy + dy / limit;
        constexpr uint32_t green = 0xff6ee646u;
        DrawAssetRectAbs(out.widget, edge || other ? kCirclePrimitive : kCircleOutlinePrimitive, q.x - 17, q.y - 17, 34, 34,
                         0xff08280fu, 0.93f);
        DrawAssetRectAbs(out.widget, kCircleOutlinePrimitive, q.x - 15, q.y - 15, 30, 30, green, 1);
        if ((edge || other) && ui_mesh::Ready()) {
            Arrow(q.x, q.y, edge ? dx : 0, edge ? dy : (pos.y > viewY ? -1.0f : 1.0f), green);
            out.Flush();
        } else
            DrawAssetRectAbs(out.widget, kCirclePrimitive, q.x - 4, q.y - 4, 8, 8, green, 1);
        if (other) {
            char text[80];
            std::snprintf(text, sizeof(text), "You   %s %d (%s)", umm_lang::T(umm_lang::Str::Floor), mine + 1,
                          pos.y > viewY ? "above" : "below");
            const float w = umm_lang::TextWidth(text) * 1.3f + 24;
            const float x = std::clamp(q.x - w * 0.5f, out.left + 4, std::max(out.left + 4, out.right - w - 4));
            const float y = q.y + (q.y > out.bottom - 56 ? -50 : 22);
            DrawSolidRectAbs(out.widget, x, y, w, 28, 0xff102216u, 0.95f);
            DrawLabelAbs(x, y, w, 28, text, green, 1, TextAlignH::Center, TextAlignV::Center);
        }
    }

    void Spike(P at, P tip, float radius) {
        const P a{at.x - radius, at.y, at.z}, b{at.x, at.y, at.z + radius}, c{at.x + radius, at.y, at.z}, d{at.x, at.y, at.z - radius};
        Face(a, b, tip, tip, 0xff465598u);
        Face(b, c, tip, tip, 0xff8297eau);
        Face(c, d, tip, tip, 0xffb7d1ffu);
        Face(d, a, tip, tip, 0xff596ac2u);
    }
    void Rod(const halls::Trap &tr, float height) {
        const float dx = tr.pad[1], dz = tr.pad[2];
        const bool across = dx || dz;
        const int count = across ? int(4 * (dx + dz)) : 8;
        // Alternating metal collars and teeth along the moving axis.
        for (int i = 0; i <= count; ++i) {
            const float t = 2.0f * i / count - 1;
            const P a{tr.x + t * dx, height + (across ? 0.0f : 0.2f + 0.48f * i), tr.z + t * dz};
            for (int k = 0; k < 8; ++k) {
                const float angle = k * 0.78539816f;
                const auto ring = [&](float u, float r) -> P {
                    const float s = std::sin(u) * r, c = std::cos(u) * r;
                    return {a.x + (dx ? 0 : c), a.y + (across ? s : 0), a.z + (dz ? 0 : dx ? c : s)};
                };
                P tip = ring(angle, 0.70f), top = a;
                if (dx)
                    top.x += 0.5f;
                else if (dz)
                    top.z += 0.5f;
                else
                    top.y += 0.48f;
                const P l = ring(angle - 0.39f, 0.31f), r = ring(angle + 0.39f, 0.31f);
                if (i < count) {
                    const P step{top.x - a.x, top.y - a.y, top.z - a.z};
                    Face(l, r, {r.x + step.x, r.y + step.y, r.z + step.z}, {l.x + step.x, l.y + step.y, l.z + step.z}, 0xff393142u);
                }
                Face(l, r, tip, tip, k % 2 ? 0xff788adcu : 0xffb2c5ffu);
            }
        }
    }
    template <class Visible> void Hazards(Visible visible) {
        const uint64_t now = GetTickCount64();
        for (size_t n = 0; n < halls::g_traps.size(); ++n) {
            const auto &tr = halls::g_traps[n];
            if (tr.kind < 1 || tr.kind > 4 || !visible(tr))
                continue;
            const float x = tr.x, y = tr.y, z = tr.z;
            if (tr.kind == 4) {
                const float dx = tr.ex - x, dz = tr.ez - z;
                Strip({x - dx, y, z - dz}, {x + dx, y, z + dz}, 0.32f, 0xff282331u);
                Strip({x - dx, y + 0.05f, z - dz}, {x + dx, y + 0.05f, z + dz}, 0.12f, 0xff7398bdu);
            } else if (tr.kind == 1) {
                const bool disabled = n < halls::g_trapLive.size() && halls::g_trapLive[n] == 2;
                const uint16_t mask = n < halls::g_trapMask.size() ? halls::g_trapMask[n] : 0xffff;
                float height = 0.32f;
                if (n < halls::g_spikeTime.size()) {
                    const auto &st = halls::g_spikeTime[n];
                    if (st.tick && st.periodMs) {
                        const float ms = float((now - st.tick) % st.periodMs);
                        height = 0.10f + 1.15f * std::clamp(std::min((ms - 900) / 100, (2167 - ms) / 900), 0.0f, 1.0f);
                    }
                }
                for (int i = 0; i < 16; ++i)
                    if (mask & (1u << i)) {
                        const float a = x - 1.5f + i % 4, b = z + 1.5f - i / 4;
                        Strip({a - 0.48f, y, b}, {a + 0.48f, y, b}, 0.96f, disabled ? 0x99535655u : 0xd52c223fu);
                        if (!disabled)
                            Spike({a, y, b}, {a, y + height, b}, 0.36f);
                    }
            } else if (tr.kind == 3 && (tr.pad[0] & 2)) {
                // Leave the actual launcher meshes visible. Only span steady electric beams.
                Strip({x, y, z}, {tr.ex, y, tr.ez}, 0.14f, 0xffffea80u);
            }
        }
        for (const auto &pose : halls::g_liveRodPoses)
            if (visible(pose.rail))
                Rod(pose.rail, pose.height);
        out.Flush();
        const float dt = std::min(0.25f, (now - halls::g_ballsTick) * 0.001f);
        for (const auto &b : halls::g_balls) {
            halls::Trap tr{};
            tr.kind = b.kind, tr.x = b.x + b.vx * dt, tr.y = b.y, tr.z = b.z + b.vz * dt;
            halls::spin::Vtx q{};
            const P pos{tr.x, tr.y, tr.z};
            if (!visible(tr) || !Project(pos, q) || !out.Inside(q))
                continue;
            const float r = std::clamp(std::fabs(p[0]) * vp[2] * 0.45f / Depth(pos), 2.0f, 80.0f);
            const bool fire = b.kind == 2;
            // The sphere's rim, glow and hot centre. Vertex shading keeps
            // the ball round even at a grazing camera angle.
            const float phase = 0.006f * float(now % 100000);
            auto ring = [&](int band, int i) {
                const float angle = i * 0.26179939f;
                const float radii[] = {0, 0.45f, 0.80f, 1, 1.50f};
                const uint32_t heat[] = {0xffbefaffu, 0xff39bcffu, 0xff094ce4u, 0xee0015aau, 0x000022ffu};
                const uint32_t arc[] = {0xffffffffu, 0xfffeeebbu, 0xfff59944u, 0xeeff4411u, 0x00ff5511u};
                const float wobble = std::sin(5 * angle + phase) * std::cos(3 * angle - phase);
                const float radius = r * radii[band] * (band == 1 || band == 2 ? 1 + 0.18f * wobble : 1);
                const float shift = band < 2 ? r * 0.16f : 0;
                return halls::spin::Vtx{q.x + radius * std::cos(angle) - shift, q.y + radius * std::sin(angle) - shift,
                                        fire ? heat[band] : arc[band]};
            };
            for (int k = 0; k < 4; ++k)
                for (int i = 0; i < 24; ++i) {
                    if (out.Full())
                        out.Flush();
                    out.Quad(ring(k, i), ring(k + 1, i), ring(k + 1, i + 1), ring(k, i + 1));
                }
        }
        out.Flush();
    }
};
