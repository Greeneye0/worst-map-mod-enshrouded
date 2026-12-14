// One native ping per sender. The game replaces its coordinates and
// timestamp when moved, and removes expired entries. Dismissal is local.
namespace map_pings {
// Sample the column in world space so a camera turn doesn't slide the
// visibility boundaries along it. Refine only transitions between samples.
struct Sight {
    uint64_t next=0;
    float edge[16]{},ceiling=0;
    int n=0;
    bool blocked=false,map=false;
};
struct Ping {
    uint32_t owner;
    uint64_t stamp;
    float x,y,z;
    bool hidden;
    float distance=-1;
    Sight sight{};
    uint32_t Color() const { return minimap_players::ColorFor(owner); }
};
Ping list[16]{};
unsigned count = 0;

void Refresh(uint8_t* client) {
    auto* ui = M.pingsOn ? static_cast<uint8_t*>(GetUiG()) : nullptr;
    auto* state = ui ? *reinterpret_cast<uint8_t**>(ui+0xd0) : nullptr;
    const unsigned n = state && *reinterpret_cast<void**>(state) ? state[M.pingCount] : 0;
    if (!n || n>16 || !client[0x1cd8]) { count=0; return; }
    float x=0,y=0,z=0;
    const bool here = GetHudPlayerWorldPos(client,x,z) && LocalPlayerY(client,y);
    Ping next[16]{};
    for (unsigned i=0;i<n;++i) {
        auto* m=state+M.pings+i*0xa0;
        const auto* pos=reinterpret_cast<const int64_t*>(m+0x10);
        Ping& p=next[i];
        p={*reinterpret_cast<const uint32_t*>(m),*reinterpret_cast<const uint64_t*>(m+0x40),
           shared_pins::FromFixed(pos[0]),shared_pins::FromFixed(pos[1]),shared_pins::FromFixed(pos[2]),false};
        for (unsigned j=0;j<count;++j) {
            const Ping& old=list[j];
            if (old.owner==p.owner && old.stamp==p.stamp && old.x==p.x && old.y==p.y && old.z==p.z)
                p=old;
        }
        // A nearby floor above or below must not count as arrival.
        const float dx=x-p.x,dy=y-p.y,dz=z-p.z;
        p.distance=here ? std::sqrt(dx*dx+dy*dy+dz*dz) : -1.f;
        if (here && p.distance<=3.f) p.hidden=true;
    }
    std::copy_n(next,n,list);
    count=n;
}

void Ring(void* w,float x,float y,uint32_t color,float r) {
    const float phase=float(GetTickCount64()%1400)/1400.f, pulse=r*(1+1.6f*phase);
    DrawAssetRectAbs(w,kMapPulseRingPrimitive,x-pulse,y-pulse,2*pulse,2*pulse,color,.85f*(1-phase));
    DrawAssetRectAbs(w,kCirclePrimitive,x-r-2,y-r-2,2*r+4,2*r+4,0xff070808u,.73f);
    DrawAssetRectAbs(w,kCircleOutlinePrimitive,x-r,y-r,2*r,2*r,color,1.f);
    DrawAssetRectAbs(w,kCirclePrimitive,x-r*.3f,y-r*.3f,r*.6f,r*.6f,color,1.f);
}

void Trace(Sight& s,const Ping& p,const float* view,bool map,uint64_t now) {
    if (s.map==map && now<s.next) return;
    s={};
    s.map=map;
    s.next=now+100;
#if defined(UMM_DEV_BRIDGE) || defined(UMM_BASE_PHOTOS)
    auto* client=GetUiClient();
    auto* game=client ? GameClientOf(client) : nullptr;
    if (!game || p.distance>180) return;
    const auto eye=[&](int i){return -(view[i]*view[12]+view[i+1]*view[13]+view[i+2]*view[14]);};
    float from[]={eye(0),eye(4),eye(8)},hit[3];
    // The map's cursor diagnostics belong to its own pick ray.
    struct RestorePick {
        int state=live_view::g_pickState;
        float at[3]={live_view::g_pickAt[0],live_view::g_pickAt[1],live_view::g_pickAt[2]};
        ~RestorePick() {
            live_view::g_pickState=state;
            std::copy_n(at,3,live_view::g_pickAt);
        }
    } restore;
    const float base[]={p.x,p.y+.18f,p.z},sky[]={p.x,p.y+96,p.z};
    if (live_view::LiveRay(game,base,sky,hit) && hit[1]>base[1]+.05f) s.ceiling=hit[1]-p.y;
    // A cutaway camera can be inside the roof it removed. Only use
    // camera-to-column occlusion in the normal gameplay view.
    if (map) return;
    const auto blocked=[&](float h) {
        const float target[]={p.x,p.y+h,p.z};
        if (!live_view::LiveRay(game,from,target,hit)) return false;
        const float dx=target[0]-hit[0],dy=target[1]-hit[1],dz=target[2]-hit[2];
        return dx*dx+dy*dy+dz*dz>.01f;
    };
    float prev=.18f;
    bool last=s.blocked=blocked(prev);
    for (float h : {1.f,2.f,3.f,4.f,6.f,8.f,11.f,15.f,21.f,30.f,45.f,65.f,96.f}) {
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
    auto& sight=p.sight;
    Trace(sight,p,v,map,now);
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
            const float scale=hidden ? .58f : 1.f;
            for (float edge : {-1.f,-.48f,-.18f,-.05f,0.f,.05f,.18f,.48f,1.f}) {
                const float d=std::fabs(edge);
                const float alpha=d==1 ? 0.f : d>.4f ? 42.f : d>.1f ? 160.f : 232.f;
                const uint32_t c=(color&0xffffffu)|(uint32_t(alpha*(hidden ? .65f : .78f+.22f*pulse))<<24);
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
            if (end>start && !hidden) strip(start,end,false);
            if (end>start && hidden) {
                const float step=24.f/len;
                const int pieces=std::min(512,int((end-start)/step)+1);
                for (int k=0;k<pieces;++k) {
                    const float f=start+step*k;
                    if (f<end) strip(f,std::min(end,f+step*.58f),true);
                }
            }
            hidden=!hidden;
            start=end;
        }
        ui_mesh::Draw(w,batch);
        const float contact=along(sight.ceiling);
        const bool onCeiling=sight.ceiling>0 && contact>lo && contact<hi;
        if (onCeiling) {
            const float cx=x+dx*contact,cy=y+dy*contact,r=width*(1.2f+.35f*pulse);
            DrawAssetRectAbs(w,kSoftGlowPrimitive,cx-r,cy-r*.42f,2*r,.84f*r,color,.55f);
            DrawAssetRectAbs(w,kCircleOutlinePrimitive,cx-r*.65f,cy-r*.18f,r*1.3f,r*.36f,color,.85f);
        }
        // Deterministic particles rise from fixed heights along the beam.
        // Ease the light in, then let it fade as each spark peels away.
        if (!map) for (int j=0;j<34;++j) {
            const float age=std::fmod(time*.5f+j*.618034f+p.owner*.17f,1.f);
            const float seed=std::fmod(j*.27439f,1.f);
            const bool spark=j<7 && onCeiling;
            const float height=spark ? sight.ceiling : seed*std::min(14.f,sight.ceiling>0 ? sight.ceiling : 14.f);
            const float f=along(height);
            if (f<lo || f>hi || f==1) continue;
            bool behind=sight.blocked;
            for (int k=0;k<sight.n;++k) if (height>sight.edge[k]) behind=!behind;
            if (behind && !spark) continue;
            const float drift=(j%2 ? -1.f : 1.f)*(.22f+age*(1.f+seed));
            const float lift=width*age*(spark ? -.55f : 1.5f+seed);
            const float cx=x+dx*f+nx*drift+dx/len*lift,cy=y+dy*f+ny*drift+dy/len*lift;
            const float r=(1.9f+seed*1.9f)*(1-.55f*age);
            const float light=std::min(1.f,age*9)*(1-age)*(1-.6f*age);
            DrawAssetRectAbs(w,kSoftGlowPrimitive,cx-3*r,cy-3*r,6*r,6*r,color,.45f*light);
            DrawAssetRectAbs(w,kCirclePrimitive,cx-r,cy-r,2*r,2*r,color,light);
        }
    }
    if (!map && da>=.2f && lo==0) {
        DrawAssetRectAbs(w,kSoftGlowPrimitive,x-34,y-34,68,68,color,.32f);
        Ring(w,x,y,color,11);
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

template<class Project>
Ping* DrawMap(void* w,Project project,bool cursor,float mx,float my) {
    Ping* hit=nullptr;
    float best=18*18,hx=0,hy=0;
    for (unsigned i=0;i<count;++i) {
        auto& p=list[i];
        float x,y;
        if (p.hidden || !project(p,x,y)) continue;
        Ring(w,x,y,p.Color(),13);
        Distance(w,p,x+78,y,p.sight.blocked);
        float dist=(x-mx)*(x-mx)+(y-my)*(y-my);
        if (cursor && dist<best) hit=&p,best=dist,hx=x,hy=y;
    }
    if (hit) {
        DrawSolidRectAbs(w,hx-80,hy-54,160,30,0xff080808u,.9f);
        DrawLabelAbs(hx-80,hy-54,160,30,"Cancel ping",0xffffffffu,1.f,TextAlignH::Center,TextAlignV::Center);
    }
    return hit;
}
}
