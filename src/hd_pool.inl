// Included in map_key_panel.cpp's private namespace. Never uses MakeUiImage or
// the game's screenshot/UI texture heap. Native evidence: evidence/gpu-pool.
namespace hdpool {
namespace native {
#include "hd_pool_native.h"
}
using hd_pool_policy::kSlots;
using hd_pool_policy::kBaseSlots;
using hd_pool_policy::kPixels;
using hd_pool_policy::kBytes;
using hd_pool_policy::Slot;
template<class T> T& At(void* p, size_t offset) { return *reinterpret_cast<T*>(static_cast<uint8_t*>(p)+offset); }
uint8_t* g_base{};
// The graphics device (*(root+0x128)+8): the 2026-12-01 patch added 8 bytes between +0x280 and +0x510 (its getters FUN_140ff3c60
// / ff3cb0 became +0x570 / +0x5d8; +0x278, +0x280 and +0x440 framesInFlight unchanged).
const size_t& kGraphicsFrame=M.graphicsFrame;           // 0x570; 0x568 up to the 11-04 build (layout_table.cpp)
const size_t& kGraphicsUploadPool=M.graphicsUploadPool; // 0x5d8; 0x5d0
template<class F> F Fn(const native::Entry& e) { return reinterpret_cast<F>(map_natives::At(e.rva)); }
struct Image { uint64_t context{}, id{}; };
struct GpuSlot { Image image{}; void* registry{}; uint32_t ui{}; };
// POD only: the loader retains these native resources across a hot reload.
struct State {
    void* root{}; void* scene{}; void* graphics{};
    uint32_t ticket{}, error{}, framesInFlight{};
    uint64_t frame{}, lastTick{}, allocations{}, releases{}, uploads{}, reused{}, hits{}, deferred{};
    uint64_t count{}; // the slots that have a GPU image (kBaseSlots or kSlots), 0 before the first allocation
    Slot slots[kSlots]{};
    GpuSlot gpu[kSlots]{};
};
State* g_state{};
std::mutex g_lock;
std::array<std::vector<uint32_t>, kSlots> g_pixels;
// For immutable HD tiles, retain the decoded owner only until upload.
// Keep C++ ownership outside the state shared across hot reloads.
std::array<std::shared_ptr<const uint32_t>, kSlots> g_pinned;
std::array<std::vector<uint32_t>, hd_pool_policy::kUploadsPerFrame> g_spares;
size_t g_spareCount = 0;
bool g_enabled{};
#ifdef UMM_DEV_BRIDGE
std::atomic<uint32_t> g_devUploads{0};                    // dev op "hdup <n>": so many a frame
std::atomic<uint64_t> g_upUs{0}, g_upMost{0}, g_upFrames{0}, g_upCount{0}; // microseconds of the frames that uploaded any
std::atomic<uint64_t> g_upSize{0}, g_upUsed{0};           // the game's upload buffer: its bytes, the most in use before ours
#endif
std::atomic<bool> g_releaseRequested{false};
std::atomic<bool> g_testHalls{false};
uint64_t g_viewsFreedLast=0;
uint64_t g_budgetFirst=UINT64_MAX, g_budgetLast=UINT64_MAX;
std::atomic<bool> g_wanted{false};
// The slots the next allocation makes. An allocated pool keeps its size: the images are only given back with the game's
// scene, never in the middle of play.
std::atomic<size_t> g_wantSlots{kBaseSlots};
size_t Slots() { return g_state && g_state->ticket && g_state->count ? static_cast<size_t>(g_state->count) : kBaseSlots; }
// RDX is forwarded by the native scene wrapper to the model update. Ghidra
// under-infers the wrapper as one-argument; dropping RDX hides skinned clothing.
using TickFn=void(*)(void*,const void*);
using DestroyFn=void(*)(void**);
using RootDestroyFn=uint64_t(*)(void*);
using RegistryDestroyFn=void(*)(void*);
RegistryDestroyFn g_registryDestroy{};
TickFn g_tick{}; DestroyFn g_destroy{}; RootDestroyFn g_rootDestroy{};

void Release() { // only before native scene/root destruction, on its own thread
    auto& s=*g_state;
    void* context=s.root?At<void*>(s.root,0x128):nullptr;
    const uint64_t before=context?At<uint64_t>(context,0x410):0;
    for(auto& g:s.gpu) {
        if(g.ui)Fn<void(*)(void*,uint32_t)>(native::unregisterImage)(g.registry,g.ui);
        // A ticket owns the backing allocation; ImageView has a separate native
        // context slot. Mirror 0x0f3970: free the view BEFORE its backing ticket.
        if(g.image.context)Fn<void(*)(void*,Image*)>(native::freeImage)(reinterpret_cast<void*>(g.image.context),&g.image);
        g={};
    }
    const uint64_t after=context?At<uint64_t>(context,0x410):0;
    g_viewsFreedLast=before>=after?before-after:0;
    if(s.ticket && s.root) {
        Fn<void(*)(void*,uint32_t*)>(native::release)(At<void*>(s.root,0x160),&s.ticket);
        ++s.releases;
    }
    s.root=nullptr;s.scene=nullptr;s.graphics=nullptr;s.frame=0;s.lastTick=0;s.error=0;s.count=0;
    for(size_t i=0;i<kSlots;++i){s.slots[i]={};g_pixels[i].clear();g_pinned[i].reset();}
    g_wanted=false;
    if(g_log)g_log("Hollow Halls GPU pool: released (allocations=%llu releases=%llu)",s.allocations,s.releases);
}
bool Allocate(void* scene) {
    auto& s=*g_state;
    s.root=At<void*>(scene,0);s.scene=scene;
    void* context=At<void*>(s.root,0x128);
    s.graphics=At<void*>(context,8);
    s.framesInFlight=At<uint32_t>(s.graphics,0x440);
    if(!s.framesInFlight || s.framesInFlight>8){s.error=1;return false;}
    alignas(16) uint8_t scope[0x180]{},plan[0x20]{},desc[0x30]{},result[16]{};
    Fn<void*(*)(void*,void*,uint8_t)>(native::scope)(scope,context,0);
    Fn<void*(*)(void*,void*,uint32_t,uint64_t,uint8_t)>(native::plan)(plan,scope,At<uint32_t>(s.root,0x270),0,1);
    At<uint32_t>(desc,4)=kPixels;At<uint32_t>(desc,8)=kPixels;At<uint32_t>(desc,12)=1;
    At<uint32_t>(desc,16)=0x1010001;desc[20]=1;desc[21]=0x25;desc[22]=0x46; // sampled + transfer destination + native persistent usage
    s.count=std::min(g_wantSlots.load(),kSlots);
    const size_t count=static_cast<size_t>(s.count);
    for(size_t i=0;i<count;++i)Fn<void(*)(void*,Image*,const void*)>(native::image)(plan,&s.gpu[i].image,desc);
    Fn<void*(*)(void*,void*,uint32_t*,void*)>(native::commit)(scope,result,&s.ticket,At<void*>(s.root,0x160));
    Fn<void(*)(void*)>(native::end)(scope);
    s.error=result[0];
    if(!s.error && !s.ticket)s.error=2;
    for(size_t i=0;i<count;++i)if(!s.gpu[i].image.context)s.error=2;
    if(s.error){
        const auto error=s.error;Release();s.error=error;
        if(g_log)g_log("Hollow Halls GPU pool: allocation failed (%u); plain maps",error);
        return false;
    }
    ++s.allocations;
    if(g_log)g_log("Hollow Halls GPU pool: allocated %u reusable 256x256 images (%u bytes), %u frames in flight",
        unsigned(count),unsigned(count*kBytes),s.framesInFlight);
    return true;
}
// How full the game's upload buffer is: its chunk in use (a ring: +0x60 start, +0x68 bytes used, +0x70 size, as pool +0x10
// says; re/atlas/render-instances.md). False when any of it does not fit together.
bool UploadBufferUse(uint64_t& used,uint64_t& capacity) {
    used=capacity=0;
    __try {
        void* pool=At<void*>(g_state->graphics,kGraphicsUploadPool);
        if(!pool)return false;
        const uint64_t chunk=At<uint64_t>(pool,0x10),count=At<uint64_t>(pool,0x20),index=At<uint64_t>(pool,0xd8);
        auto* chunks=At<uint8_t*>(pool,0x18);
        if(!chunks || !count || count>64 || index>=count)return false;
        const uint64_t size=At<uint64_t>(chunks,index*0x98+0x70),now=At<uint64_t>(chunks,index*0x98+0x68);
        if(size!=chunk || now>size)return false;
        used=now;capacity=size;
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
bool Upload(size_t index) {
    auto& s=*g_state;auto& slot=s.slots[index];
    void* context=At<void*>(s.root,0x128);
    void* pool=At<void*>(s.graphics,kGraphicsUploadPool);
    if(!pool || At<uint64_t>(pool,0x10)<kBytes || (!g_pinned[index] && g_pixels[index].size()!=size_t(kPixels)*kPixels))return false;
    alignas(16) uint8_t result[0x80]{};uint64_t access=0x400;
    Fn<void*(*)(void*,void*,const Image*,uint8_t,const uint64_t*)>(native::upload)
        (result,context,&s.gpu[index].image,7,&access);
    auto* mapped=At<uint8_t*>(result,0);
    const uint64_t bytes=At<uint64_t>(result,8), pitch=At<uint64_t>(result,0x10);
    if(!mapped || pitch<kPixels*4 || pitch>kPixels*4+65536 || bytes<(kPixels-1)*pitch+kPixels*4)return false;
    const auto* pixels = g_pinned[index] ? g_pinned[index].get() : g_pixels[index].data();
    if (pitch == kPixels*4) std::memcpy(mapped, pixels, kBytes);
    else for (uint32_t y=0; y<kPixels; ++y) std::memcpy(mapped+y*pitch,pixels+y*kPixels,kPixels*4);
    g_pinned[index].reset();
    if(slot.valid)++s.reused;
    slot.key=slot.pending;slot.pending=0;slot.queued=false;slot.valid=true;slot.readyFrame=s.frame;
    slot.lastUse=s.frame;g_pixels[index].clear();++s.uploads;
    return true;
}
void Tick(void* scene) {
    auto& s=*g_state;
    if(g_releaseRequested && s.ticket && s.scene==scene){
        const uint64_t frame=At<uint64_t>(s.graphics,kGraphicsFrame);
        bool idle=true;
        for(const auto& slot:s.slots)if(!hd_pool_policy::Retired(slot,frame,s.framesInFlight))idle=false;
        if(idle){Release();g_releaseRequested=false;return;}
    }
    if(s.error || !g_wanted || g_releaseRequested)return;
    if(!s.ticket && !Allocate(scene))return;
    if(s.scene!=scene)return;
    s.frame=At<uint64_t>(s.graphics,kGraphicsFrame);
    if(s.lastTick==s.frame)return;
    s.lastTick=s.frame;
    uint32_t uploaded=0;
    uint64_t bufferUsed=0,bufferSize=0;
    UploadBufferUse(bufferUsed,bufferSize);
    const uint32_t most=
#ifdef UMM_DEV_BRIDGE
        g_devUploads?g_devUploads.load():
#endif
        hd_pool_policy::UploadsFor(bufferUsed,bufferSize);
#ifdef UMM_DEV_BRIDGE
    LARGE_INTEGER from{},till{},rate{};
    QueryPerformanceCounter(&from);
    g_upSize=bufferSize;if(bufferUsed>g_upUsed)g_upUsed=bufferUsed;
#endif
    for(size_t i=0;i<kSlots;++i)if(s.slots[i].queued) {
        auto& slot=s.slots[i];
        if (g_pinned[i] && hd_pool_policy::Stale(slot,s.frame,s.framesInFlight)) {
            slot.queued=false;
            slot.pending=0;
            g_pinned[i].reset();
            continue;
        }
        if (uploaded>=most) continue;
        if(!Upload(i)) {
            s.error=3;
            if(g_log)g_log("Hollow Halls GPU pool: upload failed; plain maps, no retry");
            return;
        }
        // Recycle up to one frame of cleared staging buffers during bursts.
        if (g_pixels[i].capacity()) {
            if (g_spareCount < g_spares.size()) g_spares[g_spareCount++].swap(g_pixels[i]);
            else std::vector<uint32_t>().swap(g_pixels[i]);
        }
        ++uploaded;
    }
#ifdef UMM_DEV_BRIDGE
    if(uploaded){
        QueryPerformanceCounter(&till);QueryPerformanceFrequency(&rate);
        const uint64_t us=uint64_t(till.QuadPart-from.QuadPart)*1000000ull/uint64_t(rate.QuadPart);
        g_upUs+=us;++g_upFrames;g_upCount+=uploaded;if(us>g_upMost)g_upMost=us;
    }
#endif
    static uint64_t logged=0;
    if(s.uploads/100!=logged){
        logged=s.uploads/100;
        if(g_log)g_log("Hollow Halls GPU pool: uploads=%llu reused=%llu hits=%llu deferred=%llu allocations=%llu releases=%llu",
            s.uploads,s.reused,s.hits,s.deferred,s.allocations,s.releases);
    }
}
void TickGuard(void* scene) {
    __try {Tick(scene);} __except(EXCEPTION_EXECUTE_HANDLER) {
        g_state->error=GetExceptionCode();
        if(g_log)g_log("Hollow Halls GPU pool: native exception %08x; plain maps",g_state->error);
    }
}
void TickHook(void* scene,const void* description) {
    UMM_COUNT(HcSceneTick);
    greeneye::Lease lease;
    if(lease && g_enabled){std::lock_guard lock(g_lock);TickGuard(scene);}
    g_tick(scene,description);
}
void DestroyHook(void** scene) {
    greeneye::Lease lease;
    if(lease && g_enabled){std::lock_guard lock(g_lock);if(*scene==g_state->scene)Release();}
    g_destroy(scene);
}
uint64_t RootDestroyHook(void* root) {
    greeneye::Lease lease;
    if(lease && map_natives::NoteTeardown() && g_log)g_log("Native features: the game closed its interface before two minutes of play; not counted as a crash");
    if(lease && g_enabled){std::lock_guard lock(g_lock);if(root==g_state->root)Release();}
    return g_rootDestroy(root);
}
void RegistryDestroyHook(void* registry) {
    greeneye::Lease lease;
    if(lease && g_enabled){
        std::lock_guard lock(g_lock);
        // The native destructor frees its table. Do not unregister later through
        // this pointer; surviving images can register in the replacement table.
        for(auto& g:g_state->gpu)if(g.registry==registry){g.registry=nullptr;g.ui=0;}
    }
    g_registryDestroy(registry);
}
void* Registry(void* widget) {
    auto* header=At<uint8_t*>(widget,8);
    auto* owner=header?At<uint8_t*>(header,0x50):nullptr;
    auto* layer=owner?At<uint8_t*>(owner,0x18):nullptr;
    if(!layer || At<uint32_t>(layer,8)!=4)return nullptr;
    auto* renderer=At<uint8_t*>(layer,0x6ce0);
    return renderer?At<void*>(renderer,0):nullptr;
}
// pixels null: only an image already resident under the key (keeps it from being reused), nothing queued
#ifdef UMM_DEV_BRIDGE
// dev: requests and refusals per caller (owner) in the last finished frame, for the "hdtest" status
constexpr int kOwners = 10;
uint64_t g_ownFrame=0; uint32_t g_ownReq[kOwners]{}, g_ownDef[kOwners]{}, g_ownReqLast[kOwners]{}, g_ownDefLast[kOwners]{};
void OwnerCount(int owner,uint64_t frame,bool deferred){
    if(frame!=g_ownFrame){std::memcpy(g_ownReqLast,g_ownReq,sizeof g_ownReq);std::memcpy(g_ownDefLast,g_ownDef,sizeof g_ownDef);
        std::memset(g_ownReq,0,sizeof g_ownReq);std::memset(g_ownDef,0,sizeof g_ownDef);g_ownFrame=frame;}
    if(owner<0||owner>=kOwners)owner=0;
    ++g_ownReq[owner];if(deferred)++g_ownDef[owner];
}
#endif
// owner (dev counts only): 1 desk 1x, 2 desk fine, 3 desk card, 4 ground, 5 halls, 6 minimap art, 7 boss icon, 8 roads, 9 HD world
template<class TileOwner = void>
uint32_t Request(void* widget,const uint32_t* pixels,uint64_t key,int owner=0,
                 const std::shared_ptr<TileOwner>* immutable=nullptr) {
    (void)owner;
    if(!g_enabled || !key)return 0;
    std::lock_guard lock(g_lock);auto& s=*g_state;
    if(s.error || g_releaseRequested)return 0;
#ifdef UMM_DEV_BRIDGE
    // Read-only measurement during actual UI construction (where g_uiCtx is valid).
    if(g_uiCtx){
        auto* ctx=static_cast<uint8_t*>(g_uiCtx());
        auto* a=ctx?At<uint8_t*>(ctx,0x10):nullptr;
        auto* b=a?At<uint8_t*>(a,0x58):nullptr;
        auto* loader=b?At<uint8_t*>(b,0xe98):nullptr;
        if(loader){g_budgetLast=At<uint64_t>(loader,0x36b8);if(g_budgetFirst==UINT64_MAX)g_budgetFirst=g_budgetLast;}
    }
#endif
    g_wanted=true;
    if(!s.ticket)return 0;
    void* registry=Registry(widget);
    if(!registry)return 0;
    const uint64_t frame=At<uint64_t>(s.graphics,kGraphicsFrame);
    static hd_pool_policy::Lookup lookup; // protected by g_lock, outside the loader's persistent State
    int index=lookup.Locate(s.slots,key,Slots());
#ifdef UMM_DEV_BRIDGE
    if(index>=0 || !pixels)OwnerCount(owner,frame,false);
#endif
    if(index>=0){
        auto& slot=s.slots[index];
        if (!slot.queued || slot.pending==key) slot.lastUse=frame;
        if(slot.queued || !slot.valid || frame<=slot.readyFrame)return 0;
        auto& g=s.gpu[index];
        if(g.registry && g.registry!=registry)return 0; // never use a handle in a different registry
        if(!g.ui){
            g.ui=Fn<uint32_t(*)(void*,const Image*,uint64_t,uint64_t,uint8_t)>(native::registerImage)
                (registry,&g.image,0,(uint64_t(kPixels)<<32)|kPixels,1);
            if(!g.ui){s.error=4;return 0;}
            g.registry=registry;
        }
        if(At<uint32_t>(registry,0x35304))Fn<void(*)(void*,uint32_t,const Image*)>(native::bindImage)
            (At<void*>(registry,0x10),At<uint32_t>(registry,0x35300)+(g.ui&0xfffff),&g.image);
        ++s.hits;return g.ui;
    }
    if(!pixels)return 0;
    index=hd_pool_policy::Victim(s.slots,frame,s.framesInFlight,Slots());
#ifdef UMM_DEV_BRIDGE
    OwnerCount(owner,frame,index<0);
#endif
    if(index<0){++s.deferred;return 0;}
    auto& slot=s.slots[index];slot.pending=key;slot.queued=true;slot.lastUse=frame;
    if (immutable && *immutable) {
        g_pinned[index] = std::shared_ptr<const uint32_t>(*immutable, pixels);
        return 0;
    }
    if (g_spareCount && !g_pixels[index].capacity()) g_pixels[index].swap(g_spares[--g_spareCount]);
    g_pixels[index].assign(pixels,pixels+size_t(kPixels)*kPixels);
    return 0;
}
bool Available() { std::lock_guard lock(g_lock); return g_enabled && g_state && !g_state->error; }

#ifdef UMM_DEV_BRIDGE
// Explicit developer probe: bounded to 60 seconds, only draws on an open map.
// Uses the same allocation, upload, registration and draw path as real HD tiles.
std::atomic<uint64_t> g_testUntil{0};
void DrawTest(void* widget, const float* rootRect) {
    if(GetTickCount64()>=g_testUntil.load() || g_testHalls)return;
    const uint64_t generation=GetTickCount64()/750;
    static std::vector<uint32_t> pixels(size_t(kPixels)*kPixels);
    const uint64_t colour=MakePackedColor(0xffffffffu,1.0f,1.0f);
    for(uint32_t tile=0;tile<32;++tile){
        for(uint32_t y=0;y<kPixels;++y)for(uint32_t x=0;x<kPixels;++x)
            pixels[y*kPixels+x]=0xff000000u | ((x+generation*13)&255) |
                (((y+tile*17)&255)<<8) | (((tile*31+generation*23)&255)<<16);
        uint64_t key=0xf100000000000000ull | (generation<<8) | tile;
        uint32_t id=Request(widget,pixels.data(),key);
        if(id){float rect[4]={rootRect[0]+160.0f+(tile%8)*64,rootRect[1]+170.0f+(tile/8)*64,64,64};
            g_drawImage(widget,rect,&id,&colour);}
    }
}
int Control(const char* action,const char* target,char* out,uint32_t cap) {
    std::lock_guard lock(g_lock);
    if(std::strcmp(action,"hdtest")==0){
        if(std::strcmp(target,"start")==0 || std::strcmp(target,"halls")==0){
            g_testHalls=std::strcmp(target,"halls")==0;g_testUntil=GetTickCount64()+60000;
        } else if(std::strcmp(target,"stop")==0)g_testUntil=0;
        else if(std::strcmp(target,"release")==0){
            g_testUntil=0;
            if(g_state && g_state->ticket){
                g_releaseRequested=true;
                for(size_t i=0;i<kSlots;++i){g_state->slots[i].queued=false;g_state->slots[i].pending=0;g_pixels[i].clear();g_pinned[i].reset();}
            }
        } else return -1;
    }
    const State empty{};const auto& s=g_state?*g_state:empty;
    unsigned resident=0,queued=0,registered=0;
    for(size_t i=0;i<kSlots;++i){resident+=s.slots[i].valid;queued+=s.slots[i].queued;registered+=s.gpu[i].ui!=0;}
    int n=std::snprintf(out,cap,
        "{\"enabled\":%s,\"error\":%u,\"ticket\":%u,\"capacity\":%u,\"bytes\":%u,\"resident\":%u,\"queued\":%u,\"registered\":%u,\"frame\":%llu,\"framesInFlight\":%u,\"allocations\":%llu,\"releases\":%llu,\"uploads\":%llu,\"reused\":%llu,\"hits\":%llu,\"deferred\":%llu,\"viewsFreedLast\":%llu,\"budgetFirst\":%llu,\"budgetLast\":%llu,\"testActive\":%s}",
        g_enabled?"true":"false",s.error,s.ticket,unsigned(Slots()),unsigned(Slots()*kBytes),resident,queued,registered,s.frame,s.framesInFlight,
        s.allocations,s.releases,s.uploads,s.reused,s.hits,s.deferred,g_viewsFreedLast,g_budgetFirst,g_budgetLast,GetTickCount64()<g_testUntil?"true":"false");
    if(n>1 && uint32_t(n)<cap){
        unsigned live=0;for(size_t i=0;i<kSlots;++i)live+=s.slots[i].valid && s.frame && s.slots[i].lastUse+2>=s.frame;
        --n; // over the closing brace
        n+=std::snprintf(out+n,cap-n,",\"live\":%u,\"owners\":[",live);
        for(int k=0;k<kOwners && n>0 && uint32_t(n)<cap;++k)
            n+=std::snprintf(out+n,cap-n,"%s[%u,%u]",k?",":"",g_ownReqLast[k],g_ownDefLast[k]);
        if(n>0 && uint32_t(n)<cap)n+=std::snprintf(out+n,cap-n,"]}");
    }
    return n>0 && uint32_t(n)<cap?1:-4;
}
#endif
bool Init() {
#ifdef UMM_DISABLE_HD_POOL
    if(g_log)g_log("Hollow Halls GPU pool: disabled for character-preview isolation; no pool hooks installed");
    return false;
#else
    g_base=reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
    const native::Entry* entries[]={&native::scope,&native::plan,&native::image,&native::commit,&native::end,
        &native::release,&native::upload,&native::registerImage,&native::unregisterImage,&native::bindImage,
        &native::sceneTick,&native::viewDestroy,&native::rootDestroy,&native::registryDestroy,&native::freeImage};
    map_natives::Ensure(greeneye::Host(),g_log);
    for(auto* e:entries)if(!map_natives::At(e->rva))return false;
    auto* host=greeneye::Host();
    // (a new name whenever State's layout changes: a kept block of the old size read as the new one crashed the game on
    // a hot reload when kSlots went 192 -> 384, 2026-12-12. A dev reload across the change leaves the old block's GPU
    // images behind until the game exits)
    g_state=static_cast<State*>(host->keep("halls.gpu-pool.v4-640",sizeof(State)));
    static_assert(kSlots==640,"State changed size: give the keep() block above a new name");
    if(!g_state)return false;
    // Transient upload buffers belong to the old DLL. Keep only finished GPU contents.
    g_state->error=0;
    for(auto& slot:g_state->slots){slot.queued=false;slot.pending=0;}
    g_wanted=g_state->ticket!=0;
    g_tick=reinterpret_cast<TickFn>(host->hook(map_natives::At(native::sceneTick.rva),reinterpret_cast<void*>(TickHook),16,nullptr,0));
    g_destroy=reinterpret_cast<DestroyFn>(host->hook(map_natives::At(native::viewDestroy.rva),reinterpret_cast<void*>(DestroyHook),12,nullptr,0));
    g_rootDestroy=reinterpret_cast<RootDestroyFn>(host->hook(map_natives::At(native::rootDestroy.rva),reinterpret_cast<void*>(RootDestroyHook),18,nullptr,0));
    g_registryDestroy=reinterpret_cast<RegistryDestroyFn>(host->hook(map_natives::At(native::registryDestroy.rva),reinterpret_cast<void*>(RegistryDestroyHook),16,nullptr,0));
    g_enabled=g_tick && g_destroy && g_rootDestroy && g_registryDestroy;
    if(g_log)g_log("Hollow Halls GPU pool: %s; native UI loader bypassed",g_enabled?"ready":"hooks unavailable");
    return g_enabled;
#endif
}
} // namespace hdpool
