// One native ping per sender. The game replaces its coordinates and
// timestamp when moved, and removes expired entries. Dismissal is local.
namespace map_pings {
// Sample the column in world space so a camera turn doesn't slide the
// visibility boundaries along it. Refine only transitions between samples.
struct Sight {
    uint64_t next=0;
    float edge[162]{},ceiling=0;
    int n=0;
    bool blocked=false,map=false;

    // Union a player's projected height with existing terrain shadows.
    void Player(const float* eye,const float* base,float x,float y,float z) {
        const float dx=base[0]-eye[0],dz=base[2]-eye[2],len2=dx*dx+dz*dz;
        if (!(len2>.001f)) return;
        const float t=((x-eye[0])*dx+(z-eye[2])*dz)/len2;
        if (!(t>0 && t<1)) return;
        const float ex=x-eye[0]-dx*t,ez=z-eye[2]-dz*t;
        const float r2=.36f*.36f-ex*ex-ez*ez;
        if (!(r2>0 && std::isfinite(y))) return;
        const float r=std::sqrt(r2);
        const float lo=eye[1]+(y+.30f-r-eye[1])/t-base[1];
        const float hi=eye[1]+(y+1.55f+r-eye[1])/t-base[1];
        if (hi<=0 || n+2>162) return;
        int a=0,b=0;
        while (a<n && edge[a]<lo) ++a;
        b=a;
        while (b<n && edge[b]<=hi) ++b;
        const bool enter=lo>0 && !(blocked ^ (a&1));
        const bool leave=!(blocked ^ (b&1));
        std::memmove(edge+a+enter+leave,edge+b,(n-b)*sizeof(float));
        n+=enter+leave-(b-a);
        if (enter) edge[a++]=lo;
        if (leave) edge[a]=hi;
        if (lo<=0) blocked=true;
    }
};
struct Ping {
    uint32_t owner;
    uint64_t stamp;
    float x,y,z;
    bool hidden;
    float nativeY=0, nativeX=0, nativeZ=0;
    bool following=false;
    uint64_t nextSurface=0;
    float distance=-1;
    Sight sight{};
    uint32_t Color() const { return minimap_players::ColorFor(owner); }
};
Ping list[16]{};
unsigned count = 0;

const ping_surface::Terrain& Terrain() {
    static const auto grid=[] {
        ping_surface::Terrain t;
        t.Load(greeneye::DataPath("ping_surface.bin"));
        return t;
    }();
    return grid;
}

#if defined(UMM_DEV_BRIDGE) || defined(UMM_BASE_PHOTOS)
    struct RestorePick {
        int state=live_view::g_pickState;
        float at[3]={live_view::g_pickAt[0],live_view::g_pickAt[1],live_view::g_pickAt[2]};
        ~RestorePick() {
            live_view::g_pickState=state;
            std::copy_n(at,3,live_view::g_pickAt);
        }
    };
#endif

void Resolve(Ping& p,uint8_t* client,bool here,float x,float y,float z,uint64_t now) {
    // A flat map ping has no altitude. Preserve actual 3D and dungeon targets.
    if (std::fabs(p.nativeY)<.01f && now>=p.nextSurface) {
        p.nextSurface=now+750;
        const float ground=Terrain().At(p.x,p.z);
        float surface=ground>0 ? ground : (here ? y : 0);
#if defined(UMM_DEV_BRIDGE) || defined(UMM_BASE_PHOTOS)
        if (here && std::hypot(x-p.x,z-p.z)<180) {
            RestorePick restore;
            auto* game=GameClientOf(client);
            float a[]={p.x,surface+80,p.z},b[]={p.x,surface-96,p.z},hit[3];
            if (game && live_view::LiveRay(game,a,b,hit) && hit[1]>b[1] && hit[1]<a[1])
                surface=hit[1];
            else if (p.y>0) surface=p.y;
        }
#endif
        if (surface!=p.y) { p.y=surface; p.sight={}; }
    }
    const float dx=x-p.x,dy=y-p.y,dz=z-p.z;
    p.distance=here ? std::sqrt(dx*dx+dy*dy+dz*dz) : -1.f;
    if (here && !p.following && p.distance<=3.f) p.hidden=true;
}

#if defined(UMM_DEV_BRIDGE) && !defined(UMM_PING_LOGIC_TEST)
#include "dev_test_pings.inl"
#endif

void Refresh(uint8_t* client) {
    auto* ui = M.pingsOn ? static_cast<uint8_t*>(GetUiG()) : nullptr;
    auto* state = ui ? *reinterpret_cast<uint8_t**>(ui+0xd0) : nullptr;
    const unsigned n = state && *reinterpret_cast<void**>(state) ? state[M.pingCount] : 0;
#if defined(UMM_DEV_BRIDGE) && !defined(UMM_PING_LOGIC_TEST)
    if (!M.pingsOn || n>16 || !client[0x1cd8]) { count=0; return; }
#else
    if (!n || n>16 || !client[0x1cd8]) { count=0; return; }
#endif
    float x=0,y=0,z=0;
    const bool here = GetHudPlayerWorldPos(client,x,z) && LocalPlayerY(client,y);
    Ping next[16]{};
    for (unsigned i=0;i<n;++i) {
        auto* m=state+M.pings+i*0xa0;
        const auto* pos=reinterpret_cast<const int64_t*>(m+0x10);
        Ping& p=next[i];
        p={*reinterpret_cast<const uint32_t*>(m),*reinterpret_cast<const uint64_t*>(m+0x40),
           shared_pins::FromFixed(pos[0]),shared_pins::FromFixed(pos[1]),shared_pins::FromFixed(pos[2]),false};
        p.nativeX=p.x; p.nativeY=p.y; p.nativeZ=p.z;
        for (unsigned j=0;j<count;++j) {
            const Ping& old=list[j];
            if (old.owner==p.owner && old.stamp==p.stamp && old.nativeX==p.x && old.nativeY==p.nativeY && old.nativeZ==p.z)
                p=old;
        }
        const auto now=GetTickCount64();
        float tx=p.nativeX,ty=p.nativeY,tz=p.nativeZ;
        if (ping_aim::Follow(p.owner,p.stamp,tx,ty,tz,now)) {
            p.x=tx; p.y=ty; p.z=tz; p.following=true;
        } else if (p.following) {
            p.following=false;
            p.hidden=true;
        }
        Resolve(p,client,here,x,y,z,now);
    }
    unsigned used=n;
#if defined(UMM_DEV_BRIDGE) && !defined(UMM_PING_LOGIC_TEST)
    used=AppendTestPings(next,n,client,here,x,y,z);
#endif
    std::copy_n(next,used,list);
    count=used;
}

void Trace(Sight& s,const Ping& p,const float* view,bool map,uint64_t now) {
    if (s.map==map && now<s.next) return;
    s={};
    s.map=map;
    s.next=now+100;
#if defined(UMM_DEV_BRIDGE) || defined(UMM_BASE_PHOTOS)
    auto* client=GetUiClient();
    auto* game=client ? GameClientOf(client) : nullptr;
    if (!game) return;
    const auto eye=[&](int i){return -(view[i]*view[12]+view[i+1]*view[13]+view[i+2]*view[14]);};
    float from[]={eye(0),eye(4),eye(8)},hit[3];
    // The map's cursor diagnostics belong to its own pick ray.
    RestorePick restore;
    const float base[]={p.x,p.y+.18f,p.z},sky[]={p.x,p.y+96,p.z};
    if (p.distance<=180 && live_view::LiveRay(game,base,sky,hit) && hit[1]>base[1]+.05f) s.ceiling=hit[1]-p.y;
    // A cutaway camera can be inside the roof it removed. Only use
    // camera-to-column occlusion in the normal gameplay view.
    if (map) return;
    const float range=std::hypot(p.x-from[0],p.z-from[2]);
    const float ridge=range>128 ? Terrain().Horizon(from,p.x,p.y,p.z,range) : 0;
    const auto blocked=[&](float h) {
        if (h<ridge) return true;
        // Test just the loaded part of long rays. Distant terrain is
        // handled by the ridge estimate above.
        const float k=std::min(1.f,180.f/std::max(1.f,std::hypot(range,p.y+h-from[1])));
        const float target[]={from[0]+k*(p.x-from[0]),from[1]+k*(p.y+h-from[1]),from[2]+k*(p.z-from[2])};
        if (!live_view::LiveRay(game,from,target,hit)) return false;
        const float dx=target[0]-hit[0],dy=target[1]-hit[1],dz=target[2]-hit[2];
        return dx*dx+dy*dy+dz*dz>.01f;
    };
    float prev=.18f;
    bool last=s.blocked=blocked(prev);
    for (float h : {1.f,2.f,3.f,4.f,6.f,8.f,11.f,15.f,21.f,30.f,45.f,65.f,96.f,150.f,240.f,400.f,700.f,1200.f,2200.f,4000.f,8000.f,14000.f,20000.f}) {
        if (h>96 && !last && h>2*range+96 && h>ridge) break;
        if (s.ceiling && from[1]<p.y+s.ceiling && h>=s.ceiling) break;
        const bool hidden=blocked(h);
        if (hidden!=last) {
            float l=prev,r=h;
            for (int i=0;i<5;++i) {
                float m=(l+r)*.5f;
                if (blocked(m)==last) l=m; else r=m;
            }
            s.edge[s.n++]=(l+r)*.5f;
        }
        last=hidden;
        prev=h;
    }
    if (!last && s.ceiling && from[1]<p.y+s.ceiling) s.edge[s.n++]=s.ceiling;
#endif
}

// Space motes in UI units so near and far beams both reach the viewport edge.
struct MoteSpan {
    float first,step;
    int count;
    MoteSpan(float lo,float hi,float length) {
        const float pixels=std::max(0.f,(hi-lo)*length);
        count=static_cast<int>(std::ceil(std::min(96.f,pixels/12.f)));
        step=std::max(12.f,pixels/96.f)/length;
        first=lo;
    }
    float Position(int index,float seed) const { return first+(index+.1f+.8f*seed)*step; }
};

// Recover height above the ping even when the base is clipped behind
// the camera. Taper relative to the camera-to-ping range so a nearby
// column starts shrinking within the first few metres of its rise.
struct MoteScale {
    float startHeight,endHeight,startDepth,endDepth,range;
    float operator()(float f) const {
        const float q=f*startDepth/((1.f-f)*endDepth+f*startDepth);
        const float height=startHeight+q*(endHeight-startHeight);
        const float base=std::min(1.f,std::sqrt(15.f/range));
        return std::max(.12f,base/(1.f+height/(.85f*range)));
    }
};

// Match the player locator's safe edges in UI units, independent of map zoom.
struct MapBounds {
    float left,top,right,bottom;
    struct Point { float x,y; };
    Point occupied[24]{};
    int used=0;
    void Reserve(float x,float y) {
        if (used<24) occupied[used++]={x,y};
    }
    bool Place(float& x,float& y,float& dx,float& dy) {
        const float tx=x,ty=y;
        x=std::clamp(tx,left,right);
        y=std::clamp(ty,top,bottom);
        if (x==tx && y==ty) return false;
        // When a player and a ping are in the same corner, move along
        // the edge and point back to the actual target from the new spot.
        auto freeAt=[&](float a,float b) {
            if (a<left || a>right || b<top || b>bottom) return false;
            for (int i=0;i<used;++i)
                if (std::hypot(a-occupied[i].x,b-occupied[i].y)<94.f) return false;
            return true;
        };
        bool found=freeAt(x,y);
        for (int i=1;!found && i<=used;++i) {
            for (float delta : {98.f*i,-98.f*i}) {
                if (ty!=y && freeAt(x+delta,y)) { x+=delta; found=true; break; }
                if (tx!=x && freeAt(x,y+delta)) { y+=delta; found=true; break; }
            }
        }
        Reserve(x,y);
        const float length=std::hypot(tx-x,ty-y);
        dx=(tx-x)/length;
        dy=(ty-y)/length;
        return true;
    }
};

#ifndef UMM_PING_LOGIC_TEST
void PlayerShadows(Sight& sight,const Ping& p,const float* view) {
    auto* client=GetUiClient();
    if (!client) return;
    const auto eye=[&](int i){return -(view[i]*view[12]+view[i+1]*view[13]+view[i+2]*view[14]);};
    const float from[]={eye(0),eye(4),eye(8)},base[]={p.x,p.y,p.z};
    float x,y,z;
    if (GetHudPlayerWorldPos(client,x,z) && LocalPlayerY(client,y)) sight.Player(from,base,x,y,z);
    if (!M.players) return;
    auto* players=*reinterpret_cast<uint8_t**>(client+M.playerList);
    const auto size=*reinterpret_cast<uint64_t*>(client+M.playerCount);
    if (!players || size>64) return;
    const auto self=*reinterpret_cast<uint32_t*>(client+M.uiPlayerId);
    for (uint64_t i=0;i<size;++i) {
        auto* row=players+i*0x240;
        const auto id=*reinterpret_cast<uint32_t*>(row);
        const auto* pos=reinterpret_cast<float*>(row+0x10);
        if (id && id!=self && pos[0]>100 && pos[2]>100) sight.Player(from,base,pos[0],pos[1],pos[2]);
    }
}
void Marker(void* w,float x,float y,uint32_t color,float r,float opacity=1.f) {
    const float phase=float(GetTickCount64()%1400)/1400.f, pulse=r*(1+1.6f*phase);
    DrawAssetRectAbs(w,kMapPulseRingPrimitive,x-pulse,y-pulse,2*pulse,2*pulse,color,opacity*.85f*(1-phase));
    // The native compass diamond includes its own dark down arrow.
    if (M.playerPing) {
        const float half=1.4f*r;
        DrawAssetRectAbs(w,M.playerPing,x-half,y-half,2*half,2*half,color,opacity);
        return;
    }
    DrawAssetRectAbs(w,kCirclePrimitive,x-r-2,y-r-2,2*r+4,2*r+4,0xff070808u,opacity*.73f);
    DrawAssetRectAbs(w,kCircleOutlinePrimitive,x-r,y-r,2*r,2*r,color,opacity);
    DrawAssetRectAbs(w,kCirclePrimitive,x-r*.3f,y-r*.3f,r*.6f,r*.6f,color,opacity);
}

void Distance(void* w,const Ping& p,float x,float y,bool blocked) {
    if (p.distance<0) return;
    char label[32];
    std::snprintf(label,sizeof(label),"%.0f m",p.distance);
    const float width=p.distance>=1000 ? 112.f : 90.f;
    DrawSolidRectAbs(w,x-width/2,y-16,width,32,0xff100e0cu,.78f);
    DrawSolidRectAbs(w,x-width/2,y-16,3,32,p.Color(),blocked ? .62f : 1.f);
    DrawLabelAbs(x-width/2,y-16,width,32,label,0xffffffffu,1.f,TextAlignH::Center,TextAlignV::Center,nullptr,.86f);
}

// Clip the vertical world segment before emitting a soft strip. Both ends
// can be outside the screen while the column crosses the entire viewport.
void Pillar(void* w,const chest_silhouette::Camera& cam,Ping& p,bool map) {
    float a[]={p.x,p.y,p.z}, b[]={p.x,p.y+20000.f,p.z};
    const auto* v=cam.view;
    const auto* vp=cam.viewport;
    const float da=p.x*v[2]+p.y*v[6]+p.z*v[10]+v[14], db=da+20000.f*v[6];
    if (std::max(da,db)<.2f) return;
    if (da<.2f) a[1]+=(.2f-da)/v[6];
    if (db<.2f) b[1]=p.y+(.2f-da)/v[6];
    float x,y,u,t,depth,endDepth;
    if (!cam.Project(a,x,y,depth) || !cam.Project(b,u,t,endDepth)) return;
    const float dx=u-x,dy=t-y;
    float lo=0,hi=1;
    auto clip=[&](float start,float delta,float minV,float maxV) {
        if (std::fabs(delta)<.0001f) return start>=minV && start<=maxV;
        float l=(minV-start)/delta,h=(maxV-start)/delta;
        lo=std::max(lo,std::min(l,h));
        hi=std::min(hi,std::max(l,h));
        return lo<=hi;
    };
    const float top=map ? 130.f : -40.f, bottom=map ? 200.f : -40.f;
    if (!clip(x,dx,vp[0]-40,vp[0]+vp[2]+40) || !clip(y,dy,vp[1]+top,vp[1]+vp[3]-bottom)) return;
    const uint32_t color=p.Color();
    const float len=std::hypot(dx,dy);
    const uint64_t now=GetTickCount64();
    const float time=float(now%120000)/1000.f;
    const float pulse=.5f-.5f*std::cos(time*3.141593f+p.owner);
    Trace(p.sight,p,v,map,now);
    Sight sight=p.sight;
    if (!map) PlayerShadows(sight,p,v);
    // World height to perspective-correct position on the projected strip.
    auto along=[&](float height) {
        const float q=std::clamp((p.y+height-a[1])/(b[1]-a[1]),0.f,1.f);
        return q*endDepth/((1-q)*depth+q*endDepth);
    };
    if (len>.1f && ui_mesh::Ready()) {
        const float width=std::clamp(vp[3]*.35f/std::max(1.f,depth),6.f,32.f)*(.9f+.2f*pulse);
        const float nx=-dy/len*width,ny=dx/len*width;
        smooth_highlight::Batch batch;
        auto strip=[&](float start,float end,bool hidden) {
            const float scale=hidden ? .76f : 1.f;
            for (float edge : {-1.f,-.48f,-.18f,-.05f,0.f,.05f,.18f,.48f,1.f}) {
                const float d=std::fabs(edge);
                const float alpha=d==1 ? 0.f : d>.4f ? 42.f : d>.1f ? 160.f : 232.f;
                const uint32_t c=(color&0xffffffu)|(uint32_t(alpha*(hidden ? .23f : .78f+.22f*pulse))<<24);
                const auto i=static_cast<uint16_t>(batch.vertices.size());
                for (float f : {start,end})
                    batch.vertices.push_back({x+dx*f+nx*edge*scale,y+dy*f+ny*edge*scale,d==0 && !hidden ? 0xffffffffu : c});
                if (edge!=-1.f) batch.indices.insert(batch.indices.end(),{uint16_t(i-2),uint16_t(i-1),i,i,uint16_t(i-1),uint16_t(i+1)});
            }
        };
        bool hidden=sight.blocked;
        float start=lo;
        for (int j=0;j<=sight.n;++j) {
            const float end=j==sight.n ? hi : std::clamp(along(sight.edge[j]),lo,hi);
            if (end>start) strip(start,end,hidden);
            hidden=!hidden;
            start=end;
        }
        ui_mesh::Draw(w,batch);
        const float contact=along(sight.ceiling);
        const bool onCeiling=sight.ceiling>0 && contact>lo && contact<hi;
        if (onCeiling && !sight.blocked) {
            const float cx=x+dx*contact,cy=y+dy*contact,r=width*(1.2f+.35f*pulse);
            DrawAssetRectAbs(w,kSoftGlowPrimitive,cx-r,cy-r*.42f,2*r,.84f*r,color,.55f);
            DrawAssetRectAbs(w,kCircleOutlinePrimitive,cx-r*.65f,cy-r*.18f,r*1.3f,r*.36f,color,.85f);
        }
        const MoteSpan motes(lo,hi,len);
        const auto eye=[&](int i){return -(v[i]*v[12]+v[i+1]*v[13]+v[i+2]*v[14]);};
        const MoteScale scaleAt{a[1]-p.y,b[1]-p.y,depth,endDepth,
            std::max(4.f,std::hypot(p.x-eye(0),p.y-eye(4),p.z-eye(8)))};
        const int sparks=onCeiling ? 7 : 0;
        if (!map) for (int j=0;j<motes.count+sparks;++j) {
            const float age=std::fmod(time*.5f+j*.618034f+p.owner*.17f,1.f);
            const float seed=std::fmod(j*.27439f,1.f);
            const bool spark=j>=motes.count;
            const float f=spark ? contact : motes.Position(j,seed);
            if (f>hi) continue;
            const float size=scaleAt(f);
            const float drift=size*(j%2 ? -1.f : 1.f)*(.22f+age*(1.f+seed));
            const float lift=size*width*age*(spark ? -.55f : 1.5f+seed);
            const float pos=f+lift/len;
            if (pos<lo || pos>hi) continue;
            bool behind=sight.blocked;
            for (int k=0;k<sight.n;++k) if (pos>along(sight.edge[k])) behind=!behind;
            if (behind || (spark && sight.blocked)) continue;
            const float cx=x+dx*pos+nx*drift,cy=y+dy*pos+ny*drift;
            const float r=size*(1.9f+seed*1.9f)*(1-.55f*age);
            const float light=std::min(1.f,2.f*size)*std::min(1.f,age*9)*(1-age)*(1-.6f*age);
            DrawAssetRectAbs(w,kSoftGlowPrimitive,cx-3*r,cy-3*r,6*r,6*r,color,.45f*light);
            DrawAssetRectAbs(w,kCirclePrimitive,cx-r,cy-r,2*r,2*r,color,light);
        }
    }
    if (!map && da>=.2f && lo==0) {
        if (!sight.blocked) DrawAssetRectAbs(w,kSoftGlowPrimitive,x-34,y-34,68,68,color,.32f);
        Marker(w,x,y,color,11,sight.blocked ? .35f : 1.f);
    }
    if (!map && vp[2]>300 && vp[3]>120) {
        // Keep range readable when looking up along the beam past its foot.
        const float anchor=x+dx*lo;
        const float labelX=anchor+((anchor+140<vp[0]+vp[2]) ? 78.f : -78.f);
        Distance(w,p,labelX,std::clamp(y+dy*lo,vp[1]+42,vp[1]+vp[3]-42),sight.blocked);
    }
}

void Pillars(void* w,const float* view,const float* proj,const float* vp,bool map) {
    // Near top-down the sky projects behind the camera. Keep the foot only.
    if (map && std::fabs(view[6])>.92f) return;
    chest_silhouette::Camera camera;
    std::copy_n(view,16,camera.view);
    std::copy_n(proj,16,camera.projection);
    std::copy_n(vp,4,camera.viewport);
    for (unsigned i=0;i<count;++i) if (!list[i].hidden) Pillar(w,camera,list[i],map);
}

void EdgeLocator(void* w,float x,float y,float dx,float dy,uint32_t color) {
    constexpr uint32_t gold=0xff84c4dfu;
    smooth_highlight::Batch tip;
    tip.vertices={{x+dx*58,y+dy*58,gold},
                  {x+dx*37-dy*10,y+dy*37+dx*10,gold},
                  {x+dx*37+dy*10,y+dy*37-dx*10,gold}};
    tip.indices={0,1,2};
    ui_mesh::Draw(w,tip);
    DrawAssetRectAbs(w,kCirclePrimitive,x-41,y-41,82,82,gold,1.f);
    DrawAssetRectAbs(w,kCirclePrimitive,x-39,y-39,78,78,0xff17131au,1.f);
    Marker(w,x,y,color,15);
}

template<class Project>
Ping* DrawMap(void* w,Project project,bool cursor,float mx,float my,MapBounds bounds,bool panel) {
    if (bounds.right<=bounds.left || bounds.bottom<=bounds.top) return nullptr;
    const float right=bounds.right;
    if (panel) for (const auto& box:g_locators)
        if (box.active) bounds.Reserve((box.x0+box.x1)*.5f,box.y0+50.f);
    bool edgeHit=false;
    Ping* hit=nullptr;
    float best=18*18,hx=0,hy=0;
    for (unsigned i=0;i<count;++i) {
        auto& p=list[i];
        float x,y;
        if (p.hidden || !project(p,x,y)) continue;
        if (!std::isfinite(x) || !std::isfinite(y)) continue;
        bounds.right=right;
        const float row=std::clamp(y,bounds.top,bounds.bottom);
        if (panel && g_lastPanelX>bounds.left+150 && row+60>g_lastPanelY && row-60<g_lastPanelY+g_lastPanelH)
            bounds.right=std::min(right,g_lastPanelX-65);
        float dx,dy;
        const bool edge=bounds.Place(x,y,dx,dy);
        if (edge) EdgeLocator(w,x,y,dx,dy,p.Color());
        else {
            Marker(w,x,y,p.Color(),13);
            Distance(w,p,x+(x+135>bounds.right+60 ? -78 : 78),y,p.sight.blocked);
        }
        float dist=(x-mx)*(x-mx)+(y-my)*(y-my);
        if (cursor && dist<best) hit=&p,best=dist,hx=x,hy=y,edgeHit=edge;
    }
    if (hit) {
        hx=std::clamp(hx,bounds.left+12,std::max(bounds.left+12,right-12));
        if (edgeHit) {
            const bool below=hy<bounds.top+85;
            Distance(w,*hit,hx,hy+(below ? 76.f : -76.f),false);
            hy+=below ? 148.f : -70.f;
        }
        DrawSolidRectAbs(w,hx-80,hy-54,160,30,0xff080808u,.9f);
        DrawLabelAbs(hx-80,hy-54,160,30,"Cancel ping",0xffffffffu,1.f,TextAlignH::Center,TextAlignV::Center);
    }
    return hit;
}
#endif
}
