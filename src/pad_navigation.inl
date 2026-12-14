// Navigation is local to an open map. Sequence it with edits so Ctrl+Z
// always handles the most recent action without persisting camera positions.
struct PadView {
    int site = -1, part = -1, level = 0, zoom = -1, fit = -1;
    float x = 0, z = 0;
    bool outside = false, spin = false, live = false;
    halls::spin::Camera camera{};
    uint64_t seq = 0;
};
std::vector<PadView> g_padUndo, g_padRedo;
PadView g_exitOrigin, g_exitDestination;
uint64_t g_pendingExit = 0, g_returnLive = 0;

void ClearPadRedo() { g_padRedo.clear(); }

PadView CurrentPadView(uint8_t* state) {
    PadView v;
    v.site = halls::g_mapDungeon;
    v.part = halls::g_mapFloor;
    v.level = halls::g_mapLevel;
    v.outside = halls::g_mapOverworld;
    v.spin = halls::spin::g_on;
    v.camera = halls::spin::g_cam;
    v.fit = halls::g_mapFitStep;
    if (auto* mv = *reinterpret_cast<uint8_t**>(state+8)) {
        float height = *reinterpret_cast<float*>(mv+0x3c);
        v.x = *reinterpret_cast<float*>(mv+0x20);
        v.z = (height > 0 ? height : 10240) - *reinterpret_cast<float*>(mv+0x24);
        if (auto idx = *reinterpret_cast<uint64_t**>(mv+0x230); idx && *idx < kMapZoomWindow)
            v.zoom = g_mapZoomWindowStart + int(*idx);
    }
    return v;
}

void PushPadView(PadView v) {
    v.seq = ++g_historySeq;
    g_padUndo.push_back(v);
    if (g_padUndo.size()>50) g_padUndo.erase(g_padUndo.begin());
    g_padRedo.clear();
    g_markRedo.clear();
    g_filterRedo.clear();
}

PadView PadLanding(PadView v,const halls::PadExit& link) {
    const auto& b = link.target;
    v.x = b.x;
    v.z = b.z;
    v.outside = link.outside;
    v.live = false;
    if (v.outside) {
        v.spin = false;
        v.zoom = kOverworldFirstStep;
    } else {
        halls::PlaceLevel(v.site,b.x,b.y,b.z,v.part,v.level);
        v.camera.tx=b.x;
        v.camera.tz=b.z;
        v.camera.h0=b.y;
    }
    return v;
}

void ApplyPadView(uint8_t* state,const PadView& v) {
    if (v.live) {
#ifdef UMM_DEV_BRIDGE
        if (live_view::OpenFromMap(halls::LevelsBelow(v.site,v.part)+v.level)) {
            halls::g_mapOverworld=false;
            g_exitOrigin=v;
            g_returnLive=GetTickCount64()+3000;
        }
#endif
        return;
    }
    g_worldMapOpenCenterFrames=0;
    halls::g_mapRefit=false;
    halls::g_mapOverworld=v.outside;
    if (!v.outside) {
        if (v.part>=0) halls::SelectFloor(v.part);
        halls::ApplyLevel(v.level,true);
    }
    if (v.spin) {
        halls::spin::Enter(v.camera.tx,v.camera.h0,v.camera.tz);
        halls::spin::g_cam=v.camera;
    } else if (halls::spin::g_on) halls::spin::Leave();
    halls::g_mapFitStep=v.fit;
    auto* mv=*reinterpret_cast<uint8_t**>(state+8);
    if (mv && v.zoom>=0 && v.zoom<kMapZoomStepCount && mv[0x54]==kMapZoomWindow) {
        auto idx=*reinterpret_cast<uint64_t**>(mv+0x230);
        const float scale=*reinterpret_cast<float*>(mv+0x58);
        if (idx && scale>0) {
            g_mapZoomWindowStart=std::clamp(v.zoom,0,kMapZoomStepCount-kMapZoomWindow);
            std::memcpy(mv+0x40,kMapZoomSteps+g_mapZoomWindowStart,kMapZoomWindow*sizeof(float));
            *idx=v.zoom-g_mapZoomWindowStart;
            *reinterpret_cast<float*>(mv+0x10)=kMapZoomSteps[v.zoom]*scale;
        }
    }
    CenterMapViewOnWorldPos(state,v.x,v.z);
}

void FollowMapPad(uint8_t* state,int i) {
    halls::PadExit link{};
    if (!halls::MapActive() || !halls::PadLink(halls::g_dungeons[halls::g_mapDungeon],i,link)) return;
    const auto before=CurrentPadView(state);
    PushPadView(before);
    ApplyPadView(state,PadLanding(before,link));
}

bool ReplayPadView(uint8_t* state,bool undo,uint64_t newerThan) {
    auto& from=undo ? g_padUndo : g_padRedo;
    auto& to=undo ? g_padRedo : g_padUndo;
    if (from.empty() || from.back().site!=halls::g_mapDungeon || from.back().seq<=newerThan) return false;
    auto current=CurrentPadView(state);
    current.seq=++g_historySeq;
    to.push_back(current);
    ApplyPadView(state,from.back());
    from.pop_back();
    return true;
}
