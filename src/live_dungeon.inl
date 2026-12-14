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
                    const std::vector<const halls::DetailLevel*> &others, const halls::DetailLevel* below, float cavityCut) {
        if (!ui_mesh::Ready() || lv.w <= 0)
            return;
        constexpr int W = 160, H = 100;
        float mask[H][W]{};
        float foregroundFade[H][W]{};
        const float sx = vp[2] / (W - 1), sy = vp[3] / (H - 1);
        const int cx = int((x - lv.x0) * 0.5f), cz = int((z - lv.z0) * 0.5f);
        const int reach = std::min(350, int(g_dist * 1.6f) + 12);
        bool visible = false;
        live_floor::FrameBounds bounds;
        auto stamp = [&](P a) {
            bounds.Include(a.x,a.z);
            halls::spin::Vtx q{};
            if (!Project(a, q))
                return;
            const float u = (q.x - vp[0]) / sx, t = (q.y - vp[1]) / sy;
            const float r = std::max(2.0f, std::fabs(p[0]) * vp[2] * 3.0f / (Depth(a) * sx));
            if (u < -r || u > W + r || t < -r || t > H + r)
                return;
            visible = true;
            for (int row = std::max(0, int(t - r)); row <= std::min(H - 1, int(t + r)); ++row) {
                const float dy = (row - t) / r;
                for (int col = std::max(0, int(u - r)); col <= std::min(W - 1, int(u + r)); ++col) {
                    const float dx = (col - u) / r;
                    mask[row][col] = std::max(mask[row][col], 1.0f - dx * dx - dy * dy);
                }
            }
        };
        const auto mark = [&](float wx,float wy,float wz) { stamp({wx,wy,wz}); };
        live_floor::FrameCells(site,lv,x,z,reach,focusY,false,mark);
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
        live_floor::FrameWalls(site,lv,cavityCut,mark);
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
            for (int j=0; j<H; ++j) {
                const float vy=(1-2.0f*j/(H-1)-p[9]-p[13])/p[5];
                for (int i=0; i<W; ++i) {
                    const float vx=(2.0f*i/(W-1)-1-p[8]-p[12])/p[0];
                    const float dy=vx*v[4]+vy*v[5]+v[6];
                    if (dy>=-0.01f) {
                        if (above>0) mask[j][i]=0;
                        continue;
                    }
                    const float dx=(vx*v[0]+vy*v[1]+v[2])/(-dy);
                    const float dz=(vx*v[8]+vy*v[9]+v[10])/(-dy);
                    const float drop=live_floor::Entry(above,-1,lean.gx*dx+lean.gz*dz);
                    if (drop>=2000) { mask[j][i]=0; continue; }
                    const float wx=ex+drop*dx, wz=ez+drop*dz;
                    if (bounds.Outside(wx,wz,dx,dz)) { mask[j][i]=0; continue; }
                    if (site!=17 || cavityCut<=960) continue;
                    float hitY=0;
                    if (live_floor::spire_deck::HiddenRay(wx,ey-drop,wz,dx,dz,&hitY))
                    {
                        visible=true;
                        mask[j][i]=-1; // Keep this cavity empty, including relief tiles.
                    } else if (!hitY && live_floor::spire_deck::LeavesTower(ex,ey,ez,dx,dz)) {
                        // Floor feathering extends beyond the outside walls.
                        // Cover sky there without suppressing relief tiles.
                        mask[j][i]=0;
                    } else if (hitY>focusY+1.5f && j>H/2) {
                        // Fade only raised solids between the eye and the map focus.
                        const float travel=ey-hitY;
                        const float foreground=(x-ex-travel*dx)*v[2]+(z-ez-travel*dz)*v[10];
                        const float fade=std::clamp((foreground-0.35f*g_dist)/3.f,0.f,1.f)
                                        *std::clamp((hitY-focusY-1.5f)/2.f,0.f,1.f)
                                        *std::clamp((float(j)/H-0.5f)*7.f,0.f,1.f)
                                        *std::clamp((0.8f+v[6])*4.f,0.f,1.f);
                        foregroundFade[j][i]=fade;
                    }
                }
            }
        }
        if (!visible) return;
        auto vertex = [&](int i, int j) {
            const float fade = std::clamp(mask[j][i]*1.7f,0.0f,1.0f)*(1.f-0.97f*foregroundFade[j][i]);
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
        int budget = 24000;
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
                        if (u < 0 || u >= W || t < 0 || t >= H || mask[int(t)][int(u)]>0.3f) continue;
                        // An upper tile outside the footprint can still project
                        // over the opening when the camera is tilted.
                        if (mask[int(t)][int(u)]<0 || foregroundFade[int(t)][int(u)]>0) continue;
                        --budget;
                        const bool above = low > focusY;
                        auto tile = [&](P first, P second, P third, P last, uint32_t colour) {
                            halls::spin::Vtx pts[4]{};
                            if (!Project(first,pts[0]) || !Project(second,pts[1]) ||
                                !Project(third,pts[2]) || !Project(last,pts[3])) return;
                            for (auto &pt : pts) {
                                const int x0=std::clamp(int((pt.x-vp[0])/sx+0.5f),0,W-1);
                                const int z0=std::clamp(int((pt.y-vp[1])/sy+0.5f),0,H-1);
                                const float m=mask[z0][x0];
                                const float opacity=m<0 || foregroundFade[z0][x0]>0 ? 0.0f :
                                    strength*std::clamp(1-m*3,0.0f,1.0f);
                                pt.colour=(colour & 0xffffffu) | (uint32_t((colour>>24)*opacity)<<24);
                            }
                            if (out.Full()) out.Flush();
                            out.Quad(pts[0],pts[1],pts[2],pts[3]);
                        };
                        const float h=0.97f;
                        P corners[]={{a.x-h,a.y,a.z-h},{a.x+h,a.y,a.z-h},{a.x+h,a.y,a.z+h},{a.x-h,a.y,a.z+h}};
                        tile(corners[0],corners[1],corners[2],corners[3],above ? 0x9056402bu : 0x90394755u);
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
        out.Flush();
    }
    // Small screen-space arrow. Direction of travel is vertical even overhead.
    // The live terrain still contains the ceiling even after its cells are
    // removed from the walking grid. Project the surveyed lower room through
    // a portal, clipping each face against the four planes through the eye.
    void SpireWindow(float cut) {
        using W = live_floor::spire_jump::Window;
        if (!ui_mesh::Ready()) return;
        const P eye{-(v[0]*v[12]+v[1]*v[13]+v[2]*v[14]),
                    -(v[4]*v[12]+v[5]*v[13]+v[6]*v[14]),
                    -(v[8]*v[12]+v[9]*v[13]+v[10]*v[14])};
        if (eye.y <= cut+0.1f) return;
        auto face = [&](P a,P b,P c,P d,uint32_t colour) {
            P poly[12]={a,b,c,d}, tmp[12];
            int n=4;
            for (int edge=0;edge<4;++edge) {
                const auto side = [&](P pt) {
                    const float t=(eye.y-cut)/(eye.y-pt.y);
                    const float x=eye.x+(pt.x-eye.x)*t, z=eye.z+(pt.z-eye.z)*t;
                    const float dist=edge==0 ? x-W::left : edge==1 ? W::right-x :
                                     edge==2 ? z-W::back : W::front-z;
                    return dist*(eye.y-pt.y);
                };
                int m=0;
                for (int i=0;i<n;++i) {
                    P u=poly[i], r=poly[(i+1)%n];
                    const float du=side(u), dr=side(r);
                    if (du>=0) tmp[m++]=u;
                    if ((du>=0)!=(dr>=0)) {
                        const float f=du/(du-dr);
                        tmp[m++]={u.x+(r.x-u.x)*f,u.y+(r.y-u.y)*f,u.z+(r.z-u.z)*f};
                    }
                }
                if (m<3) return;
                std::copy_n(tmp,m,poly);
                n=m;
            }
            for (int i=1;i+1<n;i+=2)
                Face(poly[0],poly[i],poly[i+1],poly[std::min(n-1,i+2)],colour);
        };
        auto flat = [&](float x,float z,float y,float w,float h,uint32_t col) {
            face({x,y,z},{x+w,y,z},{x+w,y,z+h},{x,y,z+h},col);
        };
        // Masonry on the far sides of the opening, then the pool and
        // raised blocks from far to near. Colours are packed ABGR.
        auto wall = [&](float x,float z,float dx,float dz,float low,float high,uint32_t col) {
            face({x,low,z},{x+dx,low,z+dz},{x+dx,high,z+dz},{x,high,z},col);
        };
        const float bottom=1020;
        const float side=eye.x<3520 ? W::right : W::left;
        auto masonry = [&](float x,float z,bool alongX,int length,float top) {
            auto panel = [&](float start,float width,float y,float h,uint32_t col) {
                wall(x+(alongX?start:0),z+(alongX?0:start),alongX?width:0,alongX?0:width,
                     y,std::min(top,y+h),col);
            };
            panel(0,float(length),bottom,top-bottom,0xff252931u);
            for (int j=0;bottom+j*0.75f<top;++j) {
                const float y=bottom+j*0.75f;
                for (int i=-(j&1);i<length;i+=2) {
                    const int start=std::max(0,i), width=std::min(i+2,length)-start;
                    const int light=std::clamp(46+(alongX?9:0)+((i+3)*17+j*29)%10+j*2,40,100);
                    const unsigned glow=unsigned(std::max(0,6-j));
                    const uint32_t col=0xff000000u+light*0x010101u+0x000306u+glow*0x0109u;
                    panel(start+0.02f,width-0.04f,y,0.71f,col);
                    panel(start+0.02f,width-0.04f,y,0.045f,col+0x101010u);
                }
            }
            for (int i=0;i<length;i+=5) {
                panel(float(i),0.56f,bottom,top-bottom,0xff33383du);
                panel(i+0.06f,0.38f,bottom,top-bottom,0xff636b72u);
                panel(i+0.1f,0.06f,bottom,top-bottom,0xff889198u);
                for (float y=bottom+1;y<top;y+=3)
                    panel(float(i),0.56f,y,0.15f,0xff535d69u);
            }
        };
        masonry(side,W::back,false,23,cut);
        if (eye.z>=1947) masonry(W::left,W::back,true,15,cut);
        else {
            // The aperture ends halfway across the pool. Leave its far
            // edge open to the real scene and the exit beyond the ledge.
            masonry(3520,1961,true,7,1031);
            wall(3513,1960,7,0,bottom,1023,0xff383b41u);
        }
        // The lava extends beyond the aperture into the open part of the room.
        static constexpr uint32_t lava[]={0xff111534u,0xff121944u,0xff141c5eu,0xff101982u,
                                         0xff0d25b4u,0xff1036e3u,0xff145bffu,0xff2294ffu};
        for (int j=0;j<56;++j)
            for (int i=0;i<60;++i) {
                const float x=3512+i*0.25f,z=1946+j*0.25f;
                const unsigned h=(unsigned(i)*73856093u)^(unsigned(j)*19349663u);
                const float wave=std::sin(i*0.41f+std::sin(j*0.61f)*2)+std::cos(j*0.37f+i*0.16f);
                const int k=std::clamp(int(5.8f-std::fabs(wave)*3.6f)+int((h>>6)%4)-2,0,7);
                flat(x,z,bottom,0.25f,0.25f,lava[k]);
            }
        if (eye.z<1947) {
            wall(3513,1957,7,0,bottom,1021,0xff303745u);
            wall(3520,1957,0,3,bottom,1021,0xff393e44u);
            flat(3513,1957,1021,7,3,0xff44484au);
            for (int i=0;i<7;++i) for (int j=0;j<3;++j)
                flat(3513.02f+i,1957.02f+j,1021,0.96f,0.96f,0xff54595cu);
        }
        auto block = [&](float x,float z,int w,int h) {
            const float ex=eye.x<x+w*0.5f ? x : x+w, ez=eye.z<z+h*0.5f ? z : z+h;
            masonry(x,ez,true,w,1023);
            masonry(ex,z,false,h,1023);
            flat(x,z,1023,float(w),float(h),w==2 ? 0xff9fadb9u : 0xff363c43u);
            const float inset=w==2 ? 0.14f : 0.02f;
            for (int i=0;i<w;++i) for (int j=0;j<h;++j) {
                const float l=i==0 ? inset : 0.015f, t=j==0 ? inset : 0.015f;
                flat(x+i+l,z+j+t,1023,1-l-(i==w-1 ? inset : 0.015f),1-t-(j==h-1 ? inset : 0.015f),
                     0xff424649u+0x010101u*((i*19+j*31+i*j*7)%14 + (w==2 ? 8 : std::min({i,j,w-1-i,h-1-j})*4)));
            }
            if (w>2) {
                // Arrival pad at the north end of the pool.
                for (int i=0;i<32;++i) {
                    auto rim=[&](int k,float r) {
                        return P{3520+r*std::cos(k*0.19634954f),1023,1942+r*std::sin(k*0.19634954f)};
                    };
                    face(rim(i,1.45f),rim(i+1,1.45f),rim(i+1,1.22f),rim(i,1.22f),0xff516478u);
                    face(rim(i,1.22f),rim(i+1,1.22f),rim(i+1,0.85f),rim(i,0.85f),0xff32363du);
                    face(rim(i,0.85f),rim(i+1,0.85f),rim(i+1,0),rim(i,0),0xff554359u);
                    if (i%8==0) face(rim(i-1,1.45f),rim(i,2.8f),rim(i+1,1.45f),rim(i,1.25f),0xff586c81u);
                }
            }
        };
        struct Block { float x,z,depth; int w,h; };
        Block blocks[4]={{3512,1938,0,15,8}};
        int n=1;
        for (auto pad : live_floor::spire_jump::platforms) blocks[n++]={pad.x,pad.z,0,2,3};
        for (auto& b : blocks) b.depth=Depth({b.x+b.w*0.5f,1023,b.z+b.h*0.5f});
        std::sort(blocks,blocks+4,[](const Block& a,const Block& b){return a.depth>b.depth;});
        for (auto b : blocks) block(b.x,b.z,b.w,b.h);
        out.Flush();
    }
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
    bool SurfaceVisible(P target,float focus,uint8_t* client,bool window=false) const {
        if (!client) return false;
        const Lean lean = LeanNow();
        const float cx = -(v[0]*v[12]+v[1]*v[13]+v[2]*v[14]);
        const float cy = -(v[4]*v[12]+v[5]*v[13]+v[6]*v[14]);
        const float cz = -(v[8]*v[12]+v[9]*v[13]+v[10]*v[14]);
        const float above = cy-focus-CutOver()-LeanAt(cx,cz);
        const float dx=target.x-cx, dy=target.y-cy, dz=target.z-cz;
        if (dy>=-0.5f) return false;
        float start=live_floor::Entry(above,dy,lean.gx*dx+lean.gz*dz);
        if (start>=1.0f) return false;
        if (window && live_floor::spire_jump::Window::Inside(cx+dx*start,cz+dz*start)) {
            const float below=(1027.0f-cy)/dy;
            if (below>=1 || !live_floor::spire_jump::Window::Inside(cx+dx*below,cz+dz*below)) return false;
            start=std::max(start,below);
        }
        const float end=1.0f-0.8f/dy;
        const float a[3]={cx+dx*start,cy+dy*start,cz+dz*start};
        const float b[3]={cx+dx*end,cy+dy*end,cz+dz*end};
        float hit[3];
        return LiveRay(client,a,b,hit) &&
               live_floor::PadHit(hit[0]-target.x,hit[1]-target.y,hit[2]-target.z);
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
        constexpr uint32_t green = 0xff6ee646u;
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
