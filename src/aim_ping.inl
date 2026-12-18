namespace ping_aim {
using ::ping_aim::Action;
using ::ping_aim::Gesture;
using ::ping_aim::Ray;
Gesture gesture;
Action action=Action::Idle;
using Creature=creature_live::LiveCreature;
struct Attachment {
    Creature creature{};
    float x=0,y=0,z=0;
    uint64_t deadline=0, stamp=0;
    bool attached=false;
};
Attachment target;

void Cancel() {
    gesture={true,false};
    action=Action::Idle;
    g_aimClickUntil=0;
    g_aimClick=false;
    target={};
}
bool Active() { return action!=Action::Idle; }
void Poll(uint8_t* client,bool focused) {
    const bool allowed=focused && !g_modOff && !g_minimapSettingsOpen && !g_findDialogOpen &&
        PlayKeysFree(client) && M.pingsOn && g_sendCommand && kCmdPing;
    const bool down=BindingDown(g_keys.aimPing);
    const bool clicked=g_aimClick.exchange(false);
    action=gesture.Step(allowed && !(down && GliderReservesPing()),down,clicked);
    g_aimClickUntil=action==Action::Aim ? GetTickCount64()+160 : 0;
    if (!client[0x1cd8]) target={};
}

// Bind only the matching native ping. A replacement at the same spot has a new stamp.
bool Follow(uint32_t owner,uint64_t stamp,float& x,float& y,float& z,uint64_t now) {
    if (!target.deadline || owner!=minimap_players::localId) return false;
    if (target.attached && target.stamp!=stamp) { target={}; return false; }
    if (!target.attached && now>target.deadline) { target={}; return false; }
    if (std::abs(x-target.x)>.1f || std::abs(y-target.y)>.1f || std::abs(z-target.z)>.1f) return false;
    target.attached=true;
    target.stamp=stamp;
    float pos[3];
    if (!creature_live::Position(target.creature,pos) || creature_live::Dead(target.creature)) {
        target={};
        return false;
    }
    x=pos[0]; y=pos[1]+.85f; z=pos[2];
    return true;
}

void Draw(uint8_t* client,void* w,const float* view,const float* proj,const float* vp) {
#if defined(UMM_DEV_BRIDGE) || defined(UMM_BASE_PHOTOS)
    if (!Active()) return;
    const bool confirm=action==Action::Confirm;
    if (confirm) action=Action::Idle;
    auto* game=GameClientOf(client);
    Ray ray;
    if (!game || !ray.Center(view,proj)) return;
    float end[3],hit[3]{};
    constexpr float range=250.f;
    for(int i=0;i<3;++i) end[i]=ray.eye[i]+range*ray.dir[i];
    const int state=live_view::g_pickState;
    float saved[3];
    std::copy_n(live_view::g_pickAt,3,saved);
    const bool ground=live_view::LiveRay(game,ray.eye,end,hit) && ray.Depth(hit)>.1f && ray.Depth(hit)<=range;
    const bool clear=live_view::g_pickState>=3;
    live_view::g_pickState=state;
    std::copy_n(saved,3,live_view::g_pickAt);
    float limit=ground ? ray.Depth(hit) : range;
    float surface[3]{};
    bool object=false;
    if (PingObjectSurface(game,ray.eye,ground ? hit : end,surface)) {
        const float depth=ray.Depth(surface);
        if (depth>.1f && depth<limit) {
            limit=depth;
            object=true;
            std::copy_n(surface,3,hit);
        }
    }
    const Creature* chosen=nullptr;
    float px,pz;
    if (clear && GetHudPlayerWorldPos(client,px,pz)) {
        for (const auto& c:creature_live::Nearby(px,pz,75.f)) {
            float depth=limit;
            if (!c.dead && ray.Creature(c.x,c.y,c.z,depth) && !creature_live::Dead(c)) {
                chosen=&c;
                limit=depth;
            }
        }
    }
    if (confirm) {
#if defined(UMM_DEV_BRIDGE) && !defined(UMM_PING_LOGIC_TEST)
        if (g_log) g_log("Aim Ping: %s at %.1f m from camera",chosen?"creature":object?"object":ground?"terrain":"miss",limit);
#endif
        if (!chosen && !ground && !object) return;
        target={};
        if (chosen) {
            hit[0]=chosen->x; hit[1]=chosen->y+.85f; hit[2]=chosen->z;
            target={*chosen,hit[0],hit[1],hit[2],GetTickCount64()+2500};
        }
        live_view::SendSpot(client,kCmdPing,hit[0],hit[1],hit[2],false);
        return;
    }
    const float x=vp[0]+vp[2]*.5f,y=vp[1]+vp[3]*.5f;
    const uint32_t color=chosen ? 0xff60d9ffu : object ? 0xfff5db76u : ground ? 0xffffffffu : 0xff989898u;
    for(int pass=0;pass<2;++pass) {
        const float pad=pass ? 0.f : 1.f;
        const uint32_t ink=pass ? color : 0xff101010u;
        for(float d:{-14.f,7.f}) {
            DrawSolidRectAbs(w,x+d-pad,y-1-pad,7+2*pad,2+2*pad,ink,.95f);
            DrawSolidRectAbs(w,x-1-pad,y+d-pad,2+2*pad,7+2*pad,ink,.95f);
        }
        if (ground || object || chosen) DrawAssetRectAbs(w,kCirclePrimitive,x-2-pad,y-2-pad,4+2*pad,4+2*pad,ink,1.f);
    }
    if (chosen) DrawAssetRectAbs(w,kCircleOutlinePrimitive,x-19,y-19,38,38,color,.9f);
#endif
}
}
