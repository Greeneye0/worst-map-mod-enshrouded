// One native ping per sender. The game replaces its coordinates and
// timestamp when moved, and removes expired entries. Dismissal is local.
namespace map_pings {
struct Ping {
    uint32_t owner;
    uint64_t stamp;
    float x,y,z;
    bool hidden;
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
                p.hidden=old.hidden;
        }
        // A nearby floor above or below must not count as arrival.
        const float dx=x-p.x,dy=y-p.y,dz=z-p.z;
        if (here && dx*dx+dy*dy+dz*dz<=9.f) p.hidden=true;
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

// Clip the vertical world segment before emitting a soft strip. Both ends
// can be outside the screen while the column crosses the entire viewport.
void Pillar(void* w,const chest_silhouette::Camera& cam,const Ping& p,bool map) {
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
    if (len>.1f && ui_mesh::Ready()) {
        const float width=std::clamp(vp[3]*.35f/std::max(1.f,depth),6.f,32.f);
        const float nx=-dy/len*width,ny=dx/len*width;
        smooth_highlight::Batch batch;
        for (float edge : {-1.f,-.48f,-.18f,-.05f,0.f,.05f,.18f,.48f,1.f}) {
            const float d=std::fabs(edge);
            const unsigned alpha=d==1 ? 0 : d>.4f ? 42 : d>.1f ? 160 : 232;
            const uint32_t c=d==0 ? 0xffffffffu : (color&0xffffffu)|(alpha<<24);
            const auto i=static_cast<uint16_t>(batch.vertices.size());
            for (float f : {lo,hi}) batch.vertices.push_back({x+dx*f+nx*edge,y+dy*f+ny*edge,c});
            if (i) batch.indices.insert(batch.indices.end(),{uint16_t(i-2),uint16_t(i-1),i,i,uint16_t(i-1),uint16_t(i+1)});
        }
        ui_mesh::Draw(w,batch);
    }
    if (!map && da>=.2f && lo==0) {
        DrawAssetRectAbs(w,kSoftGlowPrimitive,x-34,y-34,68,68,color,.32f);
        Ring(w,x,y,color,11);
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
