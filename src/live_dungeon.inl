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
    template<class F> static void Shafts(int site, const halls::DetailLevel &floor, F landing) {
        constexpr P edges[] = {{0,0,0},{5,0,0},{-5,0,0},{0,0,5},{0,0,-5}};
        auto shaft = [&](const halls::LiftShaft &l, const char *name, float width = 4) {
            if (l.x < floor.x0-10 || l.x > floor.x0+2*floor.w+10 ||
                l.z < floor.z0-10 || l.z > floor.z0+2*floor.h+10) return;
            char text[48];
            std::snprintf(text, sizeof(text), "%s  %.0f m", name, l.top - l.bottom);
            for (bool up : {true,false}) {
                const float y = up ? l.bottom : l.top;
                // A shaft centre may be empty. Look for a walkable lip on
                // this storey, including openings with a single entry ledge.
                for (const auto &edge : edges) {
                    const float x = l.x + edge.x, z = l.z + edge.z;
                    if (halls::LevelScore(floor,x,y,z) <= 4.5f && halls::OnDungeonFloor(x,y,z,site,7,4)) {
                        landing(l.x,y,l.z,text,up,width);
                        break;
                    }
                }
            }
        };
        for (const auto& s : live_floor::floodedShafts)
            if (s.site==site) shaft({s.x,s.z,s.bed,s.lip}, "Flooded shaft", 2.5f);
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
        for (const auto &pad : halls::kJumpShafts)
            if (halls::OnDungeonFloor(pad.x,pad.top,pad.z,site,11,4))
                shaft(pad,"Jump",6);
        for (const auto &g : halls::kGrappleShafts)
            if (halls::OnDungeonFloor(g.x,g.bottom,g.z,site,10,4) && halls::OnDungeonFloor(g.x,g.top,g.z,site,10,4))
                shaft(g, "Grapple", 5);
    }
    // Project the selected floor and nearby cells below. A soft border leaves the outer
    // walls and doorways visible, without the terrain and roofs beyond them.
    void FrameFloor(int site, const halls::DetailLevel &lv, float x, float z, float focusY,
                    bool remote, int part, int levelIndex, const std::vector<const halls::DetailLevel*> &others, const halls::DetailLevel* below,
                    const halls::DetailLevel* above, float cavityCut) {
        if (!ui_mesh::Ready() || lv.w <= 0)
            return;
        constexpr int W = 160, H = 100;
        float mask[H][W]{};
        std::vector<live_floor::PreviewSamples> previews(site==17 ? W*H : 0);
        using live_floor::Coverage;
        std::vector<Coverage> coverage(W*H, {1,1});
        const float sx = vp[2] / (W - 1), sy = vp[3] / (H - 1);
        const int cx = int((x - lv.x0) * 0.5f), cz = int((z - lv.z0) * 0.5f);
        const int reach = std::min(350, int(g_dist * 1.6f) + 12);
        // Outside the live terrain footprint, show the mapped surface of
        // this storey at its real elevation. Share the fade with the sky mask.
        const bool basinFlight=g_flight.active && live_floor::nomad_basin::InFlightVolume(site,x,focusY,z);
        const bool basin = basinFlight || (live_floor::nomad_basin::OnSheet(site,lv.lo,lv.hi) &&
            live_floor::nomad_basin::Near(x,z) && cavityCut>=133 && cavityCut<=183);
        const bool wide = remote && (lv.w>44 || lv.h>44);
        // At overview scale the cut plane cannot follow the elevation changes
        // across a whole hall. Blend the centre onto the same surface too.
        const float zoom=std::clamp((g_dist-130.f)/150.f,0.f,1.f);
        const float overview=zoom*zoom*(3-2*zoom);
        const auto distanceFade = [&](float wx,float wz) {
            if (!wide || (basin && live_floor::nomad_basin::Near(wx,wz))) return 0.f;
            const float dx=wx-x,dz=wz-z;
            const float t=std::clamp((dx*dx+dz*dz-44.f*44.f)/(74.f*74.f-44.f*44.f),0.f,1.f);
            return overview+(1-overview)*t*t*(3-2*t);
        };
        bool visible = false;
        live_floor::FrameBounds bounds;
        auto stamp = [&](P a) {
            // Upper passages on this sheet otherwise expose the exterior lava
            // beyond the walls. Keep the approach through the east doorway.
            if (basin && a.x>=180 && a.x<360 && (a.z<9870 || a.z>9998 || a.y>cavityCut+1)) return;
            bounds.Include(a.x,a.z);
            halls::spin::Vtx q{};
            if (!Project(a, q))
                return;
            const float u = (q.x - vp[0]) / sx, t = (q.y - vp[1]) / sy;
            const float r = std::max(2.0f, std::fabs(p[0]) * vp[2] * 3.0f / (Depth(a) * sx));
            if (u < -r || u > W + r || t < -r || t > H + r)
                return;
            visible = true;
            const float live=wide ? (1-distanceFade(a.x,a.z))/1.7f : 1.f;
            if (live<=0) return;
            for (int row = std::max(0, int(t - r)); row <= std::min(H - 1, int(t + r)); ++row) {
                const float dy = (row - t) / r;
                for (int col = std::max(0, int(u - r)); col <= std::min(W - 1, int(u + r)); ++col) {
                    const float dx = (col - u) / r;
                    mask[row][col] = std::max(mask[row][col], std::min(live,1.0f - dx * dx - dy * dy));
                }
            }
        };
        const auto mark = [&](float wx,float wy,float wz) { stamp({wx,wy,wz}); };
        live_floor::FrameCells(site,lv,x,z,reach,focusY,false,mark);
        live_floor::nomad_basin::Frame(site,lv.lo,lv.hi,x,z,reach*2.f,cavityCut,mark,basinFlight);
        if (below)
            live_floor::FrameCells(site,*below,x,z,std::min(reach,90),focusY,true,mark);
        for (const auto& well : lv.rows.wells) {
            if (std::abs(well.x-cx)>reach || std::abs(well.z-cz)>reach) continue;
            stamp({float(lv.x0+2*well.x+1),well.y+0.8f,float(lv.z0+2*well.z+1)});
        }
        // Keep the lip and the first metres of the well out of the
        // exterior fade. Do not reveal the entire neighbouring floor.
        Shafts(site,lv,[&](float x,float y,float z,const char*,bool up,float width) {
            for (int i=-2;i<=2;++i)
                for (int j=-2;j<=2;++j) {
                    P a{x+i*width*0.6f,y,z+j*width*0.6f};
                    stamp(a);
                    if (!up) {
                        for (int k=0; k<4; ++k) { a.y -= 4.5f; stamp(a); }
                    }
                }
        });
        live_floor::FrameWalls(site,lv,cavityCut,mark,cx,cz,std::min(reach,90));
        if (live_floor::spire_jump::OnFloor(site,lv.lo,lv.hi) && cavityCut>0) {
            using Window=live_floor::spire_jump::Window;
            for (int j=int(Window::back);j<int(Window::lipZ);++j) {
                const float wx=Window::right-1;
                const float top=std::min(live_floor::ShaftCeiling(j),cavityCut+LeanAt(wx,j));
                if (top>lv.lo) stamp({wx,top,float(j)});
            }
        }
        // Carry the frame up to any exposed landing, including the
        // edge of the climb outside the selected floor's walking grid.
        if (above && cavityCut>0 && above->w>0 && above->lo<=cavityCut+2) {
            live_floor::FrameCells(site,*above,x,z,std::min(reach,12),focusY,false,
                [&](float wx,float wy,float wz) {
                    if (wy>focusY+1 && wy-0.8f<cavityCut+LeanAt(wx,wz))
                        stamp({wx,wy,wz});
                });
        }
        // The climb ends inside the floor grid, at the lip of the shaft.
        if (site==17 && (lv.lo==997 || lv.lo==1001) && cavityCut>0) {
            for (int i=3510;i<=3519;i+=2) {
                for (float h=997;h<=std::min(cavityCut,1011.0f);h+=3)
                    stamp({float(i),h,1954});
                if (cavityCut>1009) stamp({float(i),1009,1952});
            }
        }
        // The normal edge feather extends six metres around each floor
        // sample. Cut the roof footprint after feathering so nearby
        // rooms cannot paint the roof back over the relief.
        if (cavityCut>0 && std::fabs(p[0])>0.01f && std::fabs(p[5])>0.01f) {
            const auto eye = [&](int i) { return -(v[i]*v[12]+v[i+1]*v[13]+v[i+2]*v[14]); };
            const float ex=eye(0), ey=eye(4), ez=eye(8);
            // The lava room ends at the inside of the climbing wall.
            // The walk grid rounds outwards and the lower floor extends
            // farther east, leaving a sky gap through the sliced buttress.
            if (live_floor::spire_jump::OnFloor(site,lv.lo,lv.hi))
                bounds.right=live_floor::spire_jump::Window::right-1.0f;
            const Lean lean=LeanNow();
            const float above=ey-cavityCut-float(lean.gx*(ex-lean.ax)+lean.gz*(ez-lean.az));
            // The lower Hunter hall ends at the west button wall. The open
            // courtyard beyond it shares this sheet, so the sheet bounds
            // alone reveal sky. Intersect the inclined cut before rejecting
            // upward rays (the camera can be lower than the button).
            const bool hunterHall=site==49 && lv.lo==807 && x>4274 && x<4318 &&
                std::fabs(z-1854.5f)<12 && focusY>=842 && focusY<=855 &&
                v[2]<-0.45f && g_dist<50 && ey<875;
            const auto trace=[&](float i,float j,int* preview=nullptr) -> Coverage {
                const float vy=(1-2.0f*j/(H-1)-p[9]-p[13])/p[5];
                const float vx=(2.0f*i/(W-1)-1-p[8]-p[12])/p[0];
                const float dy=vx*v[4]+vy*v[5]+v[6];
                if (hunterHall && above>0) {
                    const float rx=vx*v[0]+vy*v[1]+v[2], rz=vx*v[8]+vy*v[9]+v[10];
                    const float t=live_floor::Entry(above,dy,lean.gx*rx+lean.gz*rz);
                    // The doorway is recessed between two stepped buttresses.
                    const float side=std::fabs(ez+t*rz-1854.5f);
                    const float west=side<5.5f ? 4263.f : side<14.f ? 4277.f : 4286.f;
                    if (t>=2000 || ex+t*rx<west || side>18.5f) return {0,1};
                    return {1,1};
                }
                if (dy>=-0.01f) return {above>0 ? 0.f : 1.f,1};
                const float dx=(vx*v[0]+vy*v[1]+v[2])/(-dy);
                const float dz=(vx*v[8]+vy*v[9]+v[10])/(-dy);
                const float drop=live_floor::Entry(above,-1,lean.gx*dx+lean.gz*dz);
                if (drop>=2000) return {0,1};
                const float wx=ex+drop*dx, wz=ez+drop*dz;
                if (bounds.Outside(wx,wz,dx,dz)) return {0,1};
                if (site!=17 || cavityCut<=960) return {1,1};
                float hitY=0;
                if (live_floor::spire_deck::HiddenRay(wx,ey-drop,wz,dx,dz,&hitY,lv.lo)) {
                    if (preview)
                        *preview=live_floor::CavityPreview(site,others,focusY,
                            ex+(ey-hitY)*dx,hitY,ez+(ey-hitY)*dz,dx,dz);
                    return {0,0}; // Suppress live geometry and ordinary previews here.
                }
                if (!hitY && ((lv.lo>=973 && lv.lo<1047) ||
                              live_floor::spire_deck::LeavesTower(ex,ey,ez,dx,dz)))
                    return {0,1};
                if (hitY>focusY+1.5f && j>H/2) {
                    const float travel=ey-hitY;
                    const float foreground=(x-ex-travel*dx)*v[2]+(z-ez-travel*dz)*v[10];
                    const float fade=std::clamp((foreground-0.35f*g_dist)/3.f,0.f,1.f)
                                    *std::clamp((hitY-focusY-1.5f)/2.f,0.f,1.f)
                                    *std::clamp((j/H-0.5f)*7.f,0.f,1.f)
                                    *std::clamp((0.8f+v[6])*4.f,0.f,1.f);
                    return {1.f-0.97f*fade,std::max(0.f,1.f-8.f*fade)};
                }
                return {1,1};
            };
            // Refine only mixed neighbourhoods. Keep the first pass immutable
            // so a filtered edge cannot spread across a row as it is drawn.
            std::vector<Coverage> raw(W*H);
            std::vector<int> previewY(previews.size());
            for (int j=0;j<H;++j) for (int i=0;i<W;++i) {
                const auto c=trace(float(i),float(j),previewY.empty() ? nullptr : &previewY[j*W+i]);
                raw[j*W+i]=c;
                if (!c.scene && !c.relief) visible=true;
            }
            for (int j=0;j<H;++j) for (int i=0;i<W;++i) {
                const auto c=raw[j*W+i];
                bool edge=false;
                for (int y0=std::max(0,j-1);y0<=std::min(H-1,j+1) && !edge;++y0)
                    for (int x0=std::max(0,i-1);x0<=std::min(W-1,i+1);++x0)
                        if (c.differs(raw[y0*W+x0]) || (!previewY.empty() &&
                            previewY[j*W+i]!=previewY[y0*W+x0])) { edge=true; break; }
                const int k=j*W+i;
                if (!edge) {
                    coverage[k]=c;
                    if (!previews.empty()) previews[k].Add(previewY[k]);
                    continue;
                }
                coverage[k]=live_floor::EdgeCoverage(float(i),float(j),[&](float u,float t) {
                    int height=0;
                    const auto sample=trace(u,t,&height);
                    if (!previews.empty()) previews[k].Add(height);
                    return sample;
                });
            }
        }
        if (!visible) return;
        for (int j=0;j<H;++j) for (int i=0;i<W;++i) {
            auto& c=coverage[j*W+i];
            c.relief*=1-c.scene*std::clamp(mask[j][i]*3.f,0.f,1.f);
            c.scene*=std::clamp(mask[j][i]*1.7f,0.f,1.f);
        }

        auto vertex = [&](int i, int j) {
            const float fade = coverage[j*W+i].scene;
            constexpr uint32_t rgb = 0x00191310u;
            return halls::spin::Vtx{vp[0]+sx*i, vp[1]+sy*j, rgb | (uint32_t(255*(1-fade))<<24)};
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
        // Keep work bounded even on sprawling Hollow Halls. Draw a muted
        // relief only where the active floor and its shafts are absent.
        int budget = basinFlight ? 0 : 24000;
        for (const auto *level : others) {
            if (!level || level == &lv || budget <= 0) continue;
            const int mx = int((x-level->x0)*0.5f), mz = int((z-level->z0)*0.5f);
            const int r = std::min(reach, 90);
            for (int j = std::max(0, mz - r); j < std::min(level->h, mz + r + 1) && budget > 0; ++j)
                for (unsigned k = level->rows.offset[j]; k < level->rows.offset[j+1] && budget > 0; ++k) {
                    const auto run = level->rows.runs[k];
                    for (int i = std::max(int(run.begin), mx - r); i < std::min(int(run.end), mx + r + 1) && budget > 0; ++i) {
                        const auto low = level->span[2*(size_t(j)*level->w+i)];
                        if (low == 65535 || std::fabs(low-focusY)>60) continue;
                        if (site==17 && live_floor::Excluded(site,float(level->x0+2*i+1),float(low),float(level->z0+2*j+1))) continue;
                        P a{float(level->x0+2*i+1),float(low),float(level->z0+2*j+1)};
                        halls::spin::Vtx q{};
                        if (!Project(a,q) || Depth(a)<g_dist*0.3f) continue;
                        // Nearby overhead previews can otherwise fill the entire
                        // view with oversized opaque blue squares.
                        const float strength = std::clamp((Depth(a)/g_dist-0.30f)*1.6f,0.0f,0.68f);
                        const float u=(q.x-vp[0])/sx, t=(q.y-vp[1])/sy;
                        const bool above = low > focusY;
                        const float margin=above ? 0.f : 2.f*std::fabs(p[0])*vp[2]/(Depth(a)*sx);
                        if (u < -margin || u >= W+margin || t < -margin || t >= H+margin) continue;
                        auto relief=[&](float u,float t) {
                            return live_floor::ReliefAt<W,H>(coverage.data(),u,t,
                                previews.empty() ? nullptr : previews.data(),low);
                        };
                        // A lower tile straddling a shadow must not blink as its
                        // centre moves behind a wall. Sample shared vertices instead.
                        const float center=above ? std::min(1.f,3.f*relief(u,t)) : 1.f;
                        if (center<=0) continue;
                        bool emitted=false;
                        auto tile = [&](P first, P second, P third, P last, uint32_t colour, bool soften=false) {
                            halls::spin::Vtx pts[4]{};
                            if (!Project(first,pts[0]) || !Project(second,pts[1]) ||
                                !Project(third,pts[2]) || !Project(last,pts[3])) return;
                            uint32_t alpha=0;
                            const P world[]={first,second,third,last};
                            for (int n=0;n<4;++n) {
                                auto& pt=pts[n];
                                // Feather the old grid line into the surface instead
                                // of leaving a thin gap that flickers with distance.
                                const float shade=soften
                                    ? 1.f-0.08f*(std::abs(world[n].x-a.x)+std::abs(world[n].z-a.z)) : 1.f;
                                const float opacity=shade*strength*center*relief((pt.x-vp[0])/sx,(pt.y-vp[1])/sy);
                                pt.colour=(colour & 0xffffffu) | (uint32_t((colour>>24)*opacity)<<24);
                                alpha|=pt.colour>>24;
                            }
                            if (!alpha) return;
                            if (!emitted) { --budget; emitted=true; }
                            if (out.Full()) out.Flush();
                            out.Quad(pts[0],pts[1],pts[2],pts[3]);
                        };
                        // Close the subpixel gaps on distant lower tiles.
                        const float h=above ? 0.97f : 1.f;
                        P corners[]={{a.x-h,a.y,a.z-h},{a.x+h,a.y,a.z-h},{a.x+h,a.y,a.z+h},{a.x-h,a.y,a.z+h}};
                        if (above) tile(corners[0],corners[1],corners[2],corners[3],0x9056402bu);
                        else if (site!=17) tile(corners[0],corners[1],corners[2],corners[3],0x90394755u);
                        else {
                            // One-metre spacing keeps the fade local to the edge.
                            for (int dz=-1;dz<1;++dz) for (int dx=-1;dx<1;++dx) {
                                const float x=a.x+dx,z=a.z+dz;
                                tile({x,a.y,z},{x+1,a.y,z},{x+1,a.y,z+1},{x,a.y,z+1},0x90394755u,true);
                            }
                        }
                        const int di[]={0,1,0,-1}, dj[]={-1,0,1,0};
                        for (int k=0;k<4;++k) {
                            const int ni=i+di[k], nj=j+dj[k];
                            if (ni>=0 && nj>=0 && ni<level->w && nj<level->h &&
                                level->span[2*(size_t(nj)*level->w+ni)]!=65535) continue;
                            P l=corners[k], rgt=corners[(k+1)%4];
                            P topL=l,topR=rgt;
                            topL.y+=1.8f; topR.y+=1.8f;
                            tile(l,rgt,topR,topL,above ? 0x99715b3cu : 0x99445c79u);
                            l.y+=1.65f; rgt.y+=1.65f;
                            tile(l,rgt,topR,topL,above ? 0xb0c8af7au : 0xb07fafdbu);
                        }
                    }
                }
        }
        if (wide) {
            // Sample material colours once per visible tile. Retain just the
            // current floor, even if several halls are opened in succession.
            static const halls::DetailLevel* cached=nullptr;
            static std::vector<uint32_t> colours;
            if (cached!=&lv || colours.size()!=lv.span.size()/2) {
                colours.assign(lv.span.size()/2,0);
                cached=&lv;
            }
            std::shared_ptr<const halls::DetailSet> details;
            std::shared_ptr<const halls::Detail> area;
            const auto height=[&](int i,int j) {
                if (i<0 || j<0 || i>=lv.w || j>=lv.h) return 65535;
                return int(lv.span[2*(size_t(j)*lv.w+i)]);
            };
            live_floor::FrameCells(site,lv,x,z,reach,focusY,false,[&](float wx,float wy,float wz) {
                const float fade=distanceFade(wx,wz);
                if (fade<=0) return;
                const int i=int((wx-lv.x0)/2),j=int((wz-lv.z0)/2);
                const int y=height(i,j);
                if (y==65535 || live_floor::Excluded(site,wx,float(y),wz)) return;
                P a{wx,float(y),wz};
                halls::spin::Vtx q{};
                if (!Project(a,q) || Depth(a)<g_dist*.3f || q.x<vp[0]-32 || q.x>vp[0]+vp[2]+32 ||
                    q.y<vp[1]-32 || q.y>vp[1]+vp[3]+32) return;
                auto& c=colours[size_t(j)*lv.w+i];
                if (!c) {
                    if (!details) details=halls::DetailsFor(site,part,levelIndex);
                    if (details && (!area || !area->Holds(wx,wz))) area=details->At(wx,wz);
                    if (area) halls::DetailPixel(*area,wx,wz,2.f,c);
                    if (!c) c=0xff625344u;
                }
                const auto tint=[&](uint32_t rgb) { return (rgb&0xffffffu)|(uint32_t(255*fade)<<24); };
                P corners[]={{wx-1,a.y,wz-1},{wx+1,a.y,wz-1},{wx+1,a.y,wz+1},{wx-1,a.y,wz+1}};
                Face(corners[0],corners[1],corners[2],corners[3],tint(c));
                const int di[]={0,1,0,-1},dj[]={-1,0,1,0};
                for (int k=0;k<4;++k) {
                    const int adjacent=height(i+di[k],j+dj[k]);
                    if (adjacent>=y && adjacent!=65535) continue;
                    P l=corners[k],r=corners[(k+1)%4],b=l,e=r;
                    b.y=e.y=adjacent==65535 ? a.y+2.f : std::max(a.y-5.f,float(adjacent));
                    Face(l,r,e,b,tint(k%2 ? 0x403832u : 0x51463bu));
                    if (adjacent==65535) Strip(b,e,.48f,tint(0x968573u));
                }
            });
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
    // Trace from the rendered cut, not through the roof that was clipped
    // away. The first solid must be at the projected marker's surface.
    bool SurfaceVisible(P target,float focus,uint8_t* client,bool trail=false) const {
        if (!client) return false;
        const Lean lean = LeanNow();
        const float cx = -(v[0]*v[12]+v[1]*v[13]+v[2]*v[14]);
        const float cy = -(v[4]*v[12]+v[5]*v[13]+v[6]*v[14]);
        const float cz = -(v[8]*v[12]+v[9]*v[13]+v[10]*v[14]);
        const float above = cy-focus-CutOver()-LeanAt(cx,cz);
        const float dx=target.x-cx, dy=target.y-cy, dz=target.z-cz;
        if (!trail && dy>=-0.5f) return false;
        const float start=g_cutMode==1 ? live_floor::Entry(above,dy,lean.gx*dx+lean.gz*dz) : 0.f;
        if (start>=1.0f) return false;
        // Stair treads and props may have no voxel floor. Trace only to
        // the actual offset print, allowing a little tread height error.
        const float end=trail ? 1.f : 1.0f-0.8f/dy;
        const float a[3]={cx+dx*start,cy+dy*start,cz+dz*start};
        const float b[3]={cx+dx*end,cy+dy*end,cz+dz*end};
        float hit[3];
        if (!LiveRay(client,a,b,hit)) return trail && g_pickState==4;
        if (trail) return live_floor::StepHit(hit[0]-target.x,hit[1]-target.y,hit[2]-target.z);
        return live_floor::PadHit(hit[0]-target.x,hit[1]-target.y,hit[2]-target.z);
    }
    // A pad's own emissive effect can disappear at oblique cut angles.
    // Mark the disk in world space, only through a clear opening.
    bool LowerPad(int site, const halls::Beacon& pad, const halls::DetailLevel& below, float focus, uint8_t* client) {
        if (site < 0 || !client || !ui_mesh::Ready()) return false;
        if (!live_floor::VisibleBelow(focus,pad.y) || halls::LevelScore(below,pad.x,pad.y,pad.z)>3 ||
            live_floor::Excluded(site,pad.x,pad.y,pad.z)) return false;
        halls::spin::Vtx q{};
        if (!Project({pad.x,pad.y,pad.z},q) || !out.Inside(q)) return false;
        if (!SurfaceVisible({pad.x,pad.y,pad.z},focus,client)) return false;
        auto point = [&](int k, float radius) {
            const float angle=k*0.26179939f;
            return P{pad.x+radius*std::cos(angle),pad.y,pad.z+radius*std::sin(angle)};
        };
        for (int k=0; k<24; ++k) {
            Face(point(k,0.89f),point(k+1,0.89f),point(k+1,0.76f),point(k,0.76f),0xd4aa60ffu);
            Face(point(k,0.76f),point(k+1,0.76f),point(k+1,0.16f),point(k,0.16f),0x428338ffu);
        }
        out.Flush();
        return true;
    }
    template<class Visible> void Footprints(Visible visible) {
        const auto &alpha=halls::StepAlphas();
        const auto &steps=halls::g_steps;
        int remaining=400;
        for (size_t i=steps.size(); i-- && remaining>0;) {
            const auto &s=steps[i];
            if (s.side>1 || alpha[i]<=0) continue;
            const auto &a=i && steps[i-1].side<=1 ? steps[i-1] : s;
            const auto &b=i+1<steps.size() && steps[i+1].side<=1 ? steps[i+1] : s;
            const float len=std::hypot(b.x-a.x,b.z-a.z);
            const float dx=len>0.01f ? (b.x-a.x)/len : 0, dz=len>0.01f ? (b.z-a.z)/len : 1;
            const float off=s.side ? 0.3f : -0.3f;
            const P foot{s.x-dz*off,s.y+0.05f,s.z+dx*off};
            halls::spin::Vtx q{},ahead{};
            if (!Project(foot,q) || !out.Inside(q) ||
                !Project({foot.x+dx,foot.y,foot.z+dz},ahead) || !visible(s,foot)) continue;
            const float x=ahead.x-q.x,y=ahead.y-q.y,n=std::hypot(x,y);
            if (n<0.01f) continue;
            const float size=std::clamp(0.14f*std::fabs(p[0])*vp[2]/Depth(foot),3.0f,12.0f);
            halls::DrawFootprint(out.widget,q.x,q.y,x/n,y/n,size,s.side,0xff1a6cf0u,alpha[i]);
            --remaining;
        }
    }
    void Hooks(int site,const halls::DetailLevel& floor) {
        auto draw=[&](const halls::HookPoint& hook,float ledge,bool hanging) {
            halls::spin::Vtx q{},base{};
            if (!Project({hook.x,hook.y,hook.z},q) || !out.Inside(q) ||
                !Project({hook.x,ledge,hook.z},base)) return;
            // Keep the loop readable even when looking straight down.
            const float r=std::clamp(0.23f*std::fabs(p[0])*vp[2]/Depth({hook.x,hook.y,hook.z}),11.0f,24.0f);
            const float dx=base.x-q.x,dy=base.y-q.y,length=std::hypot(dx,dy);
            for (float d=r+9;d<length && d<r+360;d+=11)
                DrawSolidRectAbs(out.widget,q.x+dx*d/length-1.5f,q.y+dy*d/length-2,3,4,0xffeedd80u,0.72f);
            auto point=[&](int i,float scale,uint32_t color) {
                const float t=i*0.19634954f;
                return halls::spin::Vtx{q.x+scale*r*std::cos(t),q.y+scale*r*std::sin(t),color};
            };
            auto ring=[&](float inner,float outer,uint32_t color) {
                for (int i=0;i<32;++i) {
                    if (out.Full()) out.Flush();
                    out.Quad(point(i,inner,color),point(i,outer,color),
                             point(i+1,outer,color),point(i+1,inner,color));
                }
            };
            ring(0.49f,1.15f,0xff201711u);
            ring(0.64f,1.0f,0xffeedd80u);
            out.Flush();
            const float barY=q.y+(hanging ? -r : r);
            DrawSolidRectAbs(out.widget,q.x-r,barY-4,2*r,7,0xff201711u,1);
            DrawSolidRectAbs(out.widget,q.x-r+2,barY-2,2*r-4,3,0xffeedd80u,1);
            const char* name="Hook";
            const float w=umm_lang::TextWidth(name)*1.3f+18;
            const float left=q.x-w/2,top=q.y-r-38;
            if (left>=out.left && left+w<=out.right && top>out.top+180) {
                DrawSolidRectAbs(out.widget,left,top,w,28,0xff15191au,0.91f);
                DrawLabelAbs(left,top,w,28,name,0xffeedd80u,1,TextAlignH::Center,TextAlignV::Center);
            }
        };
        for (const auto& hook:halls::kSwingHooks) {
            float ledge=0;
            if (live_floor::SwingLedge(site,floor,hook.x,hook.y,hook.z,ledge))
                draw(hook,ledge,true);
        }
        for (const auto& hook:halls::kLedgeHooks) {
            if (live_floor::LedgeHook(site,floor,hook.x,hook.y,hook.z))
                draw(hook,hook.y,false);
        }
    }
    void Passages(int site, const halls::DetailLevel &floor) {
        if (site < 0 || !ui_mesh::Ready())
            return;
        auto landing = [&](float x, float y, float z, const char *name, bool up, float width) {
            if (width < 2 && (halls::LevelScore(floor, x, y, z) > 4.5f || !halls::OnDungeonFloor(x, y, z, site, 5, 4.0f)))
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
                if (width < 2) continue;
                // A translucent section of the well. Limit its projected
                // length at low tilt so it never runs across the room.
                const float depth = 3.0f + 4.0f * std::fabs(v[6]);
                const auto slice = [&](P c, float t) {
                    const float scale = 1.0f - (up ? 0.07f : 0.12f)*t;
                    return P{x+(c.x-x)*scale,y+sign*t*depth,z+(c.z-z)*scale};
                };
                const auto tint = [&](unsigned alpha) { return (colour & 0xffffffu) | (alpha << 24); };
                for (unsigned k=0; k<4; ++k) {
                    const float t=k*0.25f;
                    const P lo=slice(a,t), hi=slice(a,t+0.25f), opposite=slice(b,t+0.25f);
                    Face(lo,slice(b,t),opposite,hi,tint(24-5*k));
                    Strip(hi,opposite,0.10f,tint(170-30*k));
                    const float dx = v[0]*0.08f, dz = v[8]*0.08f;
                    Face({lo.x-dx,lo.y,lo.z-dz},{lo.x+dx,lo.y,lo.z+dz},
                         {hi.x+dx,hi.y,hi.z+dz},{hi.x-dx,hi.y,hi.z-dz},tint(230-40*k));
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
        Hooks(site,floor);
        Shafts(site, floor, landing);
        for (const auto &pad : halls::kJumpPads) {
            bool paired = false;
            for (const auto &well : halls::kJumpShafts)
                if (well.x == pad.x && well.z == pad.z && well.bottom == pad.y &&
                    halls::OnDungeonFloor(well.x,well.top,well.z,site,11,4)) paired = true;
            if (!paired) landing(pad.x, pad.y, pad.z, "Jump", true, 1.8f);
        }
    }
    void Wisp(P focus) {
        struct Sample { P pos; uint64_t stamp; };
        static Sample trail[16]{};
        static unsigned next=0;
        const uint64_t now=GetTickCount64();
        const float t=float(now%60000)*0.001f;
        focus.y+=0.85f+0.07f*std::sin(t*3.14159f);
        halls::spin::Vtx q{};
        if (!Project(focus,q)) return;
        const auto glow=[&](float x,float y,float radius,uint32_t tint,float alpha) {
            DrawAssetRectAbs(out.widget,kSoftGlowPrimitive,x-radius,y-radius,2*radius,2*radius,tint,alpha);
        };
        // Reproject the wake so turning in place never drags it across the map.
        const auto& last=trail[(next+15)%16];
        if (now-last.stamp>400 || std::hypot(last.pos.x-focus.x,last.pos.y-focus.y,last.pos.z-focus.z)>4.f)
            for (auto& s:trail) s.stamp=0;
        if (now-last.stamp>=22) trail[next++%16]={focus,now};
        for (const auto& s:trail) {
            const float life=1.f-float(now-s.stamp)/350.f;
            halls::spin::Vtx pt{};
            if (life<=0 || !Project(s.pos,pt) || std::hypot(pt.x-q.x,pt.y-q.y)<5) continue;
            glow(pt.x,pt.y,4+14*life,0xffffad42u,0.66f*life);
            glow(pt.x,pt.y,2+5*life,0xfffff5aeu,life);
        }
        const float pulse=std::sin(t*3.14159f);
        glow(q.x,q.y,48+4*pulse,0xffff812eu,0.68f);
        glow(q.x,q.y,26+2*pulse,0xffffdc55u,1);
        glow(q.x,q.y,14,0xffffffbau,1);
        DrawAssetRectAbs(out.widget,kCirclePrimitive,q.x-5,q.y-5,10,10,0xffffffffu,1);
        for (int i=0;i<9;++i) {
            const float age=std::fmod(t+float(i)/9,1.f), angle=i*2.4f+age*3;
            const float x=q.x+std::cos(angle)*(8+age*16), y=q.y+std::sin(angle)*9-25*age;
            const float a=std::sin(age*3.14159f);
            glow(x,y,6,0xffffe578u,a);
            DrawAssetRectAbs(out.widget,kCirclePrimitive,x-1.5f,y-1.5f,3,3,0xffffffc8u,a);
        }
    }
    void Player(P pos, float viewY, int mine, int shown) {
        const float delta = pos.y - viewY;
        const bool other = shown >= 0 && (mine != shown || std::fabs(delta) >= 1.0f);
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
        const uint32_t green = minimap_players::LocalColor(0xff6ee646u);
        DrawAssetRectAbs(out.widget, edge || other ? kCirclePrimitive : kCircleOutlinePrimitive, q.x - 17, q.y - 17, 34, 34,
                         0xff08280fu, 0.93f);
        DrawAssetRectAbs(out.widget, kCircleOutlinePrimitive, q.x - 15, q.y - 15, 30, 30, green, 1);
        if ((edge || (other && std::fabs(delta) >= 0.05f)) && ui_mesh::Ready()) {
            Arrow(q.x, q.y, edge ? dx : 0, edge ? dy : (pos.y > viewY ? -1.0f : 1.0f), green);
            out.Flush();
        } else
            DrawAssetRectAbs(out.widget, kCirclePrimitive, q.x - 4, q.y - 4, 8, 8, green, 1);
        if (other) {
            char text[80];
            char distance[40] = "level";
            if (std::fabs(delta) >= 0.05f)
                std::snprintf(distance, sizeof(distance), "%.1f m %s focus", std::fabs(delta), delta > 0 ? "above" : "below");
            std::snprintf(text, sizeof(text), "You   %s %d   %s", umm_lang::T(umm_lang::Str::Floor), mine + 1, distance);
            const float w = umm_lang::TextWidth(text) * 1.3f + 24;
            const float x = std::clamp(q.x - w * 0.5f, out.left + 4, std::max(out.left + 4, out.right - w - 4));
            float y = q.y + (q.y > out.bottom - 56 ? -50 : 22);
            if (std::fabs(q.y-g_curY) < 86 && std::fabs(q.x-g_curX) < w*0.5f+420)
                y = g_curY >= out.top+230 ? std::min(q.y-50, g_curY-70) : std::max(q.y+22, g_curY+42);
            y = std::clamp(y, out.top+154, std::max(out.top+154,out.bottom-32));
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
    template<class Clear> void Rod(const halls::Trap &tr, float height, Clear clear) {
        const float dx = tr.pad[1], dz = tr.pad[2];
        const bool across = dx || dz;
        const int count = across ? int(4 * (dx + dz)) : 8;
        // Alternating metal collars and teeth along the moving axis.
        for (int i = 0; i <= count; ++i) {
            const float t = 2.0f * i / count - 1;
            const P a{tr.x + t * dx, height + (across ? 0.0f : 0.2f + 0.48f * i), tr.z + t * dz};
            if (!clear(a)) continue;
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
    template <class Visible> void Hazards(Visible visible,int site,float focus,uint8_t* client) {
        // Trace from the visible cut, not the camera behind the removed
        // roof. Test each cell separately so a wall can split a plate.
        const Lean lean=LeanNow();
        const float top=focus+CutOver();
        const P eye{-(v[0]*v[12]+v[1]*v[13]+v[2]*v[14]),
                    -(v[4]*v[12]+v[5]*v[13]+v[6]*v[14]),
                    -(v[8]*v[12]+v[9]*v[13]+v[10]*v[14])};
        const float above=eye.y-top-float(lean.gx*(eye.x-lean.ax)+lean.gz*(eye.z-lean.az));
        auto clear=[&](P at) {
            halls::spin::Vtx q{};
            if (!Project(at,q) || !out.Inside(q)) return false;
            const float dx=at.x-eye.x,dy=at.y-eye.y,dz=at.z-eye.z;
            const float t=g_cutMode==1 ? live_floor::Entry(above,dy,lean.gx*dx+lean.gz*dz) : 0;
            if (t>=1) return false;
            const float a[3]={eye.x+t*dx,eye.y+t*dy,eye.z+t*dz};
            if (site==17 && dy<-.01f && at.x>=3480 && at.x<3536 && at.z>=1928 && at.z<1984 && at.y>=960 && at.y<1056) {
                float hit=0;
                live_floor::spire_deck::HiddenRay(a[0],a[1],a[2],dx/-dy,dz/-dy,&hit);
                return hit<=at.y+0.06f;
            }
            const float b[3]={at.x,at.y,at.z};
            float hit[3];
            return !client || !LiveRay(client,a,b,hit);
        };
        auto segments=[&](P a,P b,float width,uint32_t colour) {
            const int count=std::clamp(int(std::ceil(2*std::hypot(b.x-a.x,b.z-a.z))),1,128);
            auto point=[&](float i){return P{a.x+(b.x-a.x)*i/count,a.y,a.z+(b.z-a.z)*i/count};};
            for (int i=0;i<count;++i) {
                P mid=point(i+0.5f);
                mid.y+=0.08f;
                if (clear(mid)) Strip(point(float(i)),point(float(i+1)),width,colour);
            }
        };
        const uint64_t now = GetTickCount64();
        for (size_t n = 0; n < halls::g_traps.size(); ++n) {
            const auto &tr = halls::g_traps[n];
            if (tr.kind < 1 || tr.kind > 4 || !visible(tr))
                continue;
            const float x = tr.x, y = tr.y, z = tr.z;
            if (tr.kind == 4) {
                const float dx = tr.ex - x, dz = tr.ez - z;
                segments({x - dx, y, z - dz}, {x + dx, y, z + dz}, 0.32f, 0xff282331u);
                segments({x - dx, y + 0.05f, z - dz}, {x + dx, y + 0.05f, z + dz}, 0.12f, 0xff7398bdu);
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
                        if (!clear({a,y+0.12f,b})) continue;
                        Strip({a - 0.48f, y, b}, {a + 0.48f, y, b}, 0.96f, disabled ? 0x99535655u : 0xd52c223fu);
                        if (!disabled)
                            Spike({a, y, b}, {a, y + height, b}, 0.36f);
                    }
            } else if (tr.kind == 3 && (tr.pad[0] & 2)) {
                // Leave the actual launcher meshes visible. Only span steady electric beams.
                segments({x, y, z}, {tr.ex, y, tr.ez}, 0.14f, 0xffffea80u);
            }
        }
        for (const auto &pose : halls::g_liveRodPoses)
            if (visible(pose.rail))
                Rod(pose.rail, pose.height,clear);
        out.Flush();
        const float dt = std::min(0.25f, (now - halls::g_ballsTick) * 0.001f);
        for (const auto &b : halls::g_balls) {
            halls::Trap tr{};
            tr.kind = b.kind, tr.x = b.x + b.vx * dt, tr.y = b.y, tr.z = b.z + b.vz * dt;
            halls::spin::Vtx q{};
            const P pos{tr.x, tr.y, tr.z};
            if (!visible(tr) || !clear(pos) || !Project(pos, q) || !out.Inside(q))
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
