#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include <utility>

namespace live_floor {
// The engine streams individual regions, with no total or completion event.
// Stop once nearby reads go quiet. Cached views and builds without a mesh
// reader use the bounded no-samples path. Never restart on a late read.
struct RemoteLoading {
    uint64_t start=0, last=0, fade=0;
    unsigned reads=0;
    float Alpha(uint64_t now,unsigned count) {
        if (!start) return 0;
        if (count!=reads) { reads=count; last=now; }
        if (!fade && (now-start>=18000 ||
            // Mesh reads precede visible geometry by up to two seconds
            // in the Hidden Tomb overview. Allow the render queue to drain.
            (last && now-last>=2750))) fade=now;
        if (!fade) return 1;
        if (now-fade>=300) { start=0; return 0; }
        return 1.f-float(now-fade)/300.f;
    }
};
// A teleporter boundary is not a floor boundary when a physical shaft
// crosses it. Keep the original part IDs for tiles, hazards and pad links.
// Conservatory: continuous empty columns at X3087..3089 Z7624..7628,
// water at 727, limestone bed at 716. The pipe lip is on the west side.
struct FloodedShaft {
    int site;
    float x,z,bed,lip;
};
inline constexpr FloodedShaft floodedShafts[]={{11,3087,7626,716,760}};
inline bool ConnectedSections(int site) {
    for (const auto& s:floodedShafts) if (s.site==site) return true;
    return false;
}

// A side room can have an intermediate floor number without passing
// through the shaft. Preview the actual landing under the opening.
template<class Grid,class Score>
const Grid* ShaftBelow(int site,const Grid& floor,const Grid* fallback,
                       const std::vector<const Grid*>& others,Score score) {
    for (const auto& s:floodedShafts) {
        if (site!=s.site || score(floor,s.x,s.lip,s.z)>4.5f) continue;
        for (const auto* other:others)
            if (other && score(*other,s.x,s.bed,s.z)<=4.5f) return other;
    }
    return fallback;
}
// A route starting halfway up a dungeon can span several other levels.
// Compare only columns with separate vertical spans. Crossings and a few
// isolated samples shouldn't decide the order of two whole floors.
template<class Grid>
bool ClearlyBelow(const Grid& a,const Grid& b) {
    if (a.hi<=b.lo) return true;
    if (b.hi<=a.lo || a.span.empty() || b.span.empty()) return false;
    const int dx=a.x0-b.x0, dz=a.z0-b.z0;
    if (dx%2 || dz%2) return false;
    int below=0, above=0;
    for (int j=std::max(0,-dz/2); j<std::min(a.h,b.h-dz/2); ++j)
        for (int i=std::max(0,-dx/2); i<std::min(a.w,b.w-dx/2); ++i) {
            const auto* u=&a.span[2*(size_t(j)*a.w+i)];
            const auto* v=&b.span[2*(size_t(j+dz/2)*b.w+i+dx/2)];
            if (u[0]==65535 || v[0]==65535) continue;
            below+=u[1]<v[0];
            above+=v[1]<u[0];
        }
    return below>=16 && below>2*above;
}

template<class Grid>
void OrderLevels(std::vector<Grid>& levels) {
    // Pairwise evidence can cycle in winding halls. If that happens,
    // restart with only absolute height constraints and stable route ties.
    std::vector<size_t> order;
    order.reserve(levels.size());
    for (bool compareColumns : {true,false}) {
        order.clear();
        std::vector<bool> used(levels.size());
        while (order.size()<levels.size()) {
            size_t i=0;
            for (; i<levels.size(); ++i) {
                if (used[i]) continue;
                bool blocked=false;
                for (size_t j=0; j<levels.size(); ++j) {
                    if (used[j] || j==i) continue;
                    if (compareColumns ? ClearlyBelow(levels[j],levels[i]) : levels[j].hi<=levels[i].lo) {
                        blocked=true;
                        break;
                    }
                }
                if (!blocked) break;
            }
            if (i==levels.size()) break;
            order.push_back(i);
            used[i]=true;
        }
        if (order.size()==levels.size()) {
            std::vector<Grid> sorted;
            sorted.reserve(order.size());
            for (auto i:order) sorted.push_back(std::move(levels[i]));
            levels.swap(sorted);
            return;
        }
    }
}
// Extra entrance-section scans below the first puzzle landing. Match
// reviewed source grids, never displayed numbers. Other spires have
// lower chambers connected to traps or an exterior climbing route.
inline bool StructuralLayer(int site,int part,int fileLevel,float lo,float hi) {
    if (part!=0 || fileLevel!=1) return false;
    switch (site) {
    case 12: return lo==898 && hi==913;   // steppes
    case 14: return lo==852 && hi==900;   // capital, including sealed Y899 slab
    case 17: return lo==955 && hi==972;   // Springlands
    case 18: return lo==1243 && hi==1260; // cold
    default: return false;
    }
}
// Visibility of the game scene and of the muted floor previews behind it.
struct Coverage {
    float scene, relief;
    Coverage mix(Coverage b,float t) const {
        return {scene+(b.scene-scene)*t, relief+(b.relief-relief)*t};
    }
    bool differs(Coverage b) const {
        return std::fabs(scene-b.scene)>0.08f || std::fabs(relief-b.relief)>0.08f;
    }
};
// Stable stratified samples over the vertex footprint. Vary offsets across
// rows and columns so even an axis-aligned edge has 16 coverage steps.
template<class Sample> Coverage EdgeCoverage(float x,float y,const Sample& sample) {
    Coverage sum{};
    for (int j=0;j<4;++j) for (int i=0;i<4;++i) {
        const auto c=sample(x+(4*i+j-7.5f)/8.f,y+(4*j+3-i-7.5f)/8.f);
        sum.scene+=c.scene;
        sum.relief+=c.relief;
    }
    return {sum.scene/16,sum.relief/16};
}
// Keep the floor selected by each subpixel. Two rooms sharing a shadow
// edge must split its opacity, even where the live scene is fully hidden.
struct PreviewSamples {
    uint16_t heights[16]{};
    int count=0;
    void Add(int height) { heights[count++]=uint16_t(height); }
    float Weight(int height) const {
        if (!count || !height) return 0;
        return float(std::count(heights,heights+count,height))/count;
    }
};
template<int W,int H> float ReliefAt(const Coverage* grid,float x,float y,
                                         const PreviewSamples* preview=nullptr,int height=0) {
    x=std::clamp(x,0.f,float(W-1));
    y=std::clamp(y,0.f,float(H-1));
    int i=std::min(int(x),W-2), j=std::min(int(y),H-2);
    const auto sample=[&](int k) {
        auto c=grid[k];
        if (preview) c.relief=std::min(1.f,c.relief+preview[k].Weight(height));
        return c;
    };
    const int k=j*W+i;
    return sample(k).mix(sample(k+1),x-i).mix(sample(k+W).mix(sample(k+W+1),x-i),y-j).relief;
}
// Windows may report a notch through both WM_INPUT and WM_MOUSEWHEEL.
// Use one source for the gesture, even across render frame boundaries.
struct WheelSource {
    uint64_t last=0;
    bool raw=false;
    int Read(bool fromRaw,int delta,uint64_t now) {
        if (!delta) return 0;
        if (!last || now-last>150) raw=fromRaw;
        if (fromRaw!=raw) return 0;
        last=now;
        return delta;
    }
};

// Give each storey time to come into view. Keep at most one extra
// step from a fast spin, and cancel it when the direction reverses.
struct FloorWheel {
    int carry=0;
    uint64_t next=0;
    int Step(int delta,uint64_t now) {
        if (delta && carry && (delta<0)!=(carry<0)) carry=0;
        carry=std::clamp(carry+delta,-240,240);
        if (now<next) {
            carry=std::clamp(carry,-120,120);
            return 0;
        }
        if (std::abs(carry)<120) return 0;
        const int dir=carry>0 ? 1 : -1;
        carry-=dir*120;
        next=now+200;
        return dir;
    }
};

// A lower passage can bias the all-storey slope fit across an otherwise
// level room. Look only at the selected floor near the focus. Count distant
// heights against the majority too, so a ramp cannot masquerade as a deck.
template<class Grid>
bool LevelRoom(const Grid& grid,float x,float y,float z,float radius) {
    if (grid.span.empty()) return false;
    const int cx=int(std::floor((x-grid.x0)*0.5f)), cz=int(std::floor((z-grid.z0)*0.5f));
    const int r=int(std::ceil(radius*0.5f)), base=int(std::round(y));
    int bins[9]{}, total=0;
    for (int j=std::max(0,cz-r);j<=std::min(grid.h-1,cz+r);++j)
        for (int i=std::max(0,cx-r);i<=std::min(grid.w-1,cx+r);++i) {
            const float dx=grid.x0+2*i+1-x, dz=grid.z0+2*j+1-z;
            if (dx*dx+dz*dz>radius*radius) continue;
            const int h=grid.span[2*(size_t(j)*grid.w+i)];
            if (h==65535) continue;
            ++total;
            if (std::abs(h-base)<=4) ++bins[h-base+4];
        }
    if (total<24) return false;
    for (int k=1;k<=7;++k)
        if (bins[k]*3>=total*2 && (bins[k-1]+bins[k]+bins[k+1])*20>=total*17) return true;
    return false;
}

// Nomad Highlands, lower lava bed. Its open cross sections at Y155 give
// these west/east limits every eight metres, including the pillars.
// They only contribute to the live view, never to floor or teleport picks.
namespace nomad_basin {
struct Span { int west, east; };
inline constexpr Span spans[] = {
    {237,309}, {190,338}, {193,341}, {183,363},
    {183,363}, {193,354}, {193,354}, {184,357},
    {184,357}, {194,354}, {193,354}, {194,363},
    {187,363}, {193,344}, {193,340}, {237,309}
};
inline bool OnSheet(int site, int lo, int hi) {
    // Both the lava bed and the landing look into the open chamber.
    // The older five-sheet data grouped the landing with the entrance.
    return site==2 && ((lo==122 && hi==223) || (lo==140 && hi==254) || (lo==133 && hi==435));
}
inline bool Near(float x,float z) {
    return x>=180 && x<=365 && z>=9870 && z<=9998;
}
// The lava is at Y133 and the vault closes around Y260. Free flight
// crosses several numbered sheets before leaving this one open volume.
inline bool InFlightVolume(int site,float x,float y,float z) {
    return site==2 && Near(x,z) && y>=130 && y<=264;
}
inline float Top(int site,int lo,int hi,float x,float z,float focus,float eye) {
    // Keep the pillars above the landing while remaining below the entry roof.
    if (!OnSheet(site,lo,hi) || !Near(x,z) || focus<130 || focus>156) return 0;
    return std::min(160.f,eye-1.1f);
}
template<class Stamp>
void Frame(int site,int lo,int hi,float x,float z,float reach,float cut,Stamp stamp,bool flight=false) {
    const bool volume=flight && site==2 && Near(x,z);
    if ((!volume && (!OnSheet(site,lo,hi) || cut>183)) || cut<133 || cut>270 ||
        x+reach<180 || x-reach>365 || z+reach<9870 || z-reach>9998) return;
    int row=9870;
    for (auto span : spans) {
        for (int wz=row+2; wz<row+8; wz+=4) {
            if (std::fabs(wz-z)>reach) continue;
            for (int wx=span.west+1; wx<=span.east; wx+=4) {
                if (std::fabs(wx-x)>reach) continue;
                // Fill the projected depth as well as the footprint, so the
                // far wall remains visible as the camera tilts toward it.
                for (float y=134; y<cut; y+=8) stamp(float(wx),y,float(wz));
                stamp(float(wx),cut,float(wz));
            }
        }
        row+=8;
    }
}
} // namespace nomad_basin

// Hidden Tomb Entry's upper hall has recessed traps and a tall central
// aisle. Keep one slice through the walls below the side-room roof ribs.
// Leave the raised exit and the lower passage on their own survey.
inline float TombHallTop(int site,int lo,float focus,float eyeY) {
    if (site!=90 || lo!=1276 || focus<1276 || focus>1281) return 0;
    return std::min(1284.4f,eyeY-1.1f);
}

// The exclusive upper bound includes the last metre of stairs. Avoid
// cutting across a short flight as the focus moves between its ends.
inline bool CompactBand(float lo, float hi) {
    return hi > lo && hi - lo <= 6.0f;
}

// Intersect the same inclined clipping plane the renderer uses.
inline float Entry(float cameraAbove, float verticalRate, float slopeRate) {
    if (cameraAbove <= 0) return 0;
    const float closing = slopeRate - verticalRate;
    return closing > 0.0001f ? cameraAbove / closing : 1e9f;
}

template<class Grid, class Score>
bool Pickable(const Grid& selected, const std::vector<const Grid*>& others,
              bool liveSurface, Score score) {
    if (score(selected) <= 3.0f) return true;
    if (liveSurface)
        for (const auto* level : others)
            if (level && score(*level) <= 3.0f) return true;
    return false;
}

// Springlands Spire, floor 8. The walk grid drops the isolated pillars.
// Keep the visual footprint separate from the three measured landing pads.
namespace spire_jump {
constexpr int site = 17, height = 1023;
inline bool OnFloor(int dungeon, float lo, float hi) {
    return dungeon == site && lo == height && hi == 1026;
}
// The reviewed sealed chamber sits directly over the jump puzzle.
// Bound the window to its walls, including when the cut is tilted down.
struct Window {
    static constexpr float left=3512, right=3527, back=1938, front=1957;
    static bool Active(int dungeon, float lo, float hi, float cut) {
        return dungeon==site && lo==1031 && hi==1033 && cut>=1030;
    }
    // Ease into the live room near the opening. Use the focus, never
    // the orbiting eye, so turning in place cannot change the cut.
    static float Reveal(float x, float z, float distance, bool explicitFloor=false) {
        // Looking down through a shaft must not pull a manually selected
        // upper landing back to the pool, eight metres below.
        if (explicitFloor) return 0;
        const auto fade = [](float t) {
            t = std::clamp(t,0.0f,1.0f);
            return 1.0f - t*t*(3.0f-2.0f*t);
        };
        const float dx = x-std::clamp(x,left,right), dz = z-std::clamp(z,back,front);
        return fade((distance-20)/12) * fade((std::sqrt(dx*dx+dz*dz)-2)/5);
    }
    // Z 1960 starts the upper landing at Y 1031. At Z 1946
    // stay below the underside of the stairs at Y 1029.
    static constexpr float lip=1032.4f, lipZ=1960.f, rise=0.32f;
    static float CutWeight(float x,float z) {
        const float dx=x-std::clamp(x,left,right), dz=z-std::clamp(z,back,front+4);
        const float t=std::clamp(std::sqrt(dx*dx+dz*dz)/8,0.f,1.f);
        return 1-t*t*(3-2*t);
    }
};
struct Platform { float x,z; };
inline constexpr Platform platforms[]={{3515,1949},{3523,1952},{3515,1955}};
inline bool Landing(int dungeon, float x, float y, float z) {
    if (dungeon != site || std::fabs(y-height) > 0.5f) return false;
    for (auto pad : platforms)
        if (x>=pad.x && x<pad.x+2 && z>=pad.z && z<pad.z+3) return true;
    return false;
}
template<class Stamp>
void Frame(Stamp stamp) {
    // Cover the pool and the platform plane even at grazing angles.
    for (int z=1946; z<=1960; z+=2)
        for (int x=3514; x<=3526; x+=2) {
            stamp(float(x),1020.0f,float(z));
            stamp(float(x),float(height),float(z));
        }
}
} // namespace spire_jump

// Protect the real scene through openings in the focused storey before
// drawing the exterior fade and relief previews. A distant floor (e.g.
// another teleport section) should still get its normal preview.
inline bool VisibleBelow(float focusY, float ground) {
    const float drop = focusY - ground;
    return drop > 0 && drop <= 16.0f;
}

// Fill an exposed lower room only where the ordinary 4.5 m band stops.
// Exact cell lookup avoids borrowing a neighbouring corridor across a wall.
template<class Grid>
bool LowerLight(const Grid& grid, float x, float z, float focus, float& y) {
    const int i=int(std::floor((x-grid.x0)*0.5f)), j=int(std::floor((z-grid.z0)*0.5f));
    if (i<0 || i>=grid.w || j<0 || j>=grid.h) return false;
    const auto h=grid.span[2*(size_t(j)*grid.w+i)];
    if (h==65535 || focus-h<=4.5f || !VisibleBelow(focus,float(h))) return false;
    y=float(h);
    return true;
}

// A pad marker requires the first terrain hit to be on its own surface.
inline bool StepHit(float dx,float dy,float dz) {
    return dx*dx+dy*dy+dz*dz<=0.14f*0.14f;
}

inline bool PadHit(float dx, float dy, float dz) {
    return std::fabs(dy)<=0.55f && dx*dx+dz*dz<=0.75f*0.75f;
}

// A ray starting beyond every framed wall and pointing away cannot
// reach the dungeon, even if it starts inside a thick outer shell.
struct FrameBounds {
    float left=1e9f,right=-1e9f,back=1e9f,front=-1e9f;
    void Include(float x,float z) {
        left=std::min(left,x); right=std::max(right,x);
        back=std::min(back,z); front=std::max(front,z);
    }
    bool Outside(float x,float z,float dx,float dz) const {
        constexpr float margin=1.0f; // half a walk cell
        return left<=right && ((x<left-margin && dx<=0) || (x>right+margin && dx>=0) ||
                              (z<back-margin && dz<=0) || (z>front+margin && dz>=0));
    }
};

template<class Grid, class Stamp>
void FrameCells(int site, const Grid& grid, float x, float z, int reach,
                float focusY, bool below, Stamp stamp) {
    const int cx = int((x-grid.x0)*0.5f), cz = int((z-grid.z0)*0.5f);
    for (int j=std::max(0,cz-reach); j<std::min(grid.h,cz+reach+1); ++j)
        for (unsigned k=grid.rows.offset[j]; k<grid.rows.offset[j+1]; ++k) {
            const auto run = grid.rows.runs[k];
            for (int i=std::max(int(run.begin),cx-reach); i<std::min(int(run.end),cx+reach+1); ++i) {
                const float y = grid.span[2*(size_t(j)*grid.w+i)];
                if (below && !VisibleBelow(focusY,y)) continue;
                stamp(float(grid.x0+2*i+1),y+0.8f,float(grid.z0+2*j+1));
            }
        }
    if (spire_jump::OnFloor(site,grid.lo,grid.hi) &&
        (!below || VisibleBelow(focusY,spire_jump::height)))
        spire_jump::Frame(stamp);
}

// Only used in the 3D view. Preserve vertically stacked playable rooms.
// Occupancy does not prove accessibility. Keep reviewed cavities hidden
// even when the player stands inside one.
namespace spire_deck {
struct Deck {
    int base, y, x0, z0, w, h;
    uint64_t rows[64];
    bool Inside(float x,float z) const {
        if (!(x>=x0 && x<x0+w && z>=z0 && z<z0+h)) return false;
        return (rows[int(z)-z0] >> (int(x)-x0)) & 1;
    }
};
inline constexpr Deck decks[] = {
#include "live_deck.inc"
};
// Trace the first exposed surface from the actual cut. A lower cavity
// must remain hidden on upper views without masking foreground rooms.
inline constexpr uint64_t columns[3][56*56] = {
#include "live_spire_solids.inc"
};
// Only classify a miss as sky if it leaves the sides of the audited
// volume. A ray reaching its bottom may still see a lower storey.
inline bool LeavesTower(float x,float y,float z,float dx,float dz) {
    const float bx=x+(y-960)*dx, bz=z+(y-960)*dz;
    return bx<3480 || bx>=3536 || bz<1928 || bz>=1984;
}
// The cut can start inside an exterior buttress. Its back face is
// culled by the renderer, so the solid voxel alone cannot prove that
// this pixel shows the tower. Keep the core and air over real balconies.
inline bool InteriorColumn(int x,int z) {
    return x>=3489 && x<3527 && z>=1938 && z<1977;
}
inline bool HiddenRay(float x,float y,float z,float dx,float dz,float* hitY=nullptr,
                      float interiorFloor=0) {
    // Direction is (dx,-1,dz). Traverse voxel boundaries in metres down.
    // A shallow view can enter the tower through a side of the grid.
    float enter=std::max(0.0f,y-1056);
    auto clip=[&](float pos,float dir,float low) {
        if (pos<low && dir>0) enter=std::max(enter,(low-pos)/dir);
        if (pos>=low+56 && dir<0) enter=std::max(enter,(low+56-pos)/dir);
    };
    clip(x,dx,3480);
    clip(z,dz,1928);
    if (enter>y-960) return false;
    x+=enter*dx; z+=enter*dz; y-=enter;
    int ix=int(std::floor(x)), iz=int(std::floor(z)), iy=int(std::ceil(y))-1;
    if (dx<0 && x==ix) --ix;
    if (dz<0 && z==iz) --iz;
    const int sx=dx>=0 ? 1 : -1, sz=dz>=0 ? 1 : -1;
    const float stepX=1/std::max(0.00001f,std::fabs(dx)), stepZ=1/std::max(0.00001f,std::fabs(dz));
    float tx=(sx>0 ? ix+1-x : x-ix)*stepX, tz=(sz>0 ? iz+1-z : z-iz)*stepZ, ty=y-iy;
    bool outside=interiorFloor>=973 && interiorFloor<1047 && !InteriorColumn(ix,iz);
    bool sideFromRoom=false;
    float crossed=0;
    for (int n=0;n<208 && iy>=960;++n) {
        if (ix<3480 || ix>=3536 || iz<1928 || iz>=1984 || iy>=1056) return false;
        const int at=(ix-3480)*56+iz-1928;
        const bool lower=iy<992;
        const uint64_t bit=1ULL<<(iy-(lower ? 960 : 992));
        const bool solid=(columns[lower ? 2 : 0][at]&bit)!=0;
        if (outside) {
            if (iy<interiorFloor-16) return false;
            if (InteriorColumn(ix,iz)) outside=false;
            else if (!solid) {
                // A ledge may project past the main wall. Look for a
                // supporting slab within the visible lower-floor band.
                const int bottom=std::max(960,int(interiorFloor)-17);
                for (int h=iy-1;h>=bottom;--h) {
                    if ((columns[h<992 ? 2 : 0][at]>>(h<992 ? h-960 : h-992))&1) {
                        outside=false;
                        break;
                    }
                }
            }
        }
        if (!outside && solid) {
            if (hitY) *hitY=y-crossed;
            // The shell flag belongs to a voxel, including its top.
            // Keep inward-facing perimeter stone when the ray actually
            // crosses from interior air into its side, never a slab top.
            if (sideFromRoom && (ix<=3490 || ix>=3525 || iz<=1938 || iz>=1975))
                return false;
            return lower ? (columns[2][at]&(bit<<32))!=0 : (columns[1][at]&bit)!=0;
        }
        const float next=std::min(ty,std::min(tx,tz));
        sideFromRoom=interiorFloor>=973 && interiorFloor<1047 && !solid &&
                     InteriorColumn(ix,iz) && next<ty && iy>=interiorFloor;
        crossed=next;
        if (tx<=next) ix+=sx,tx+=stepX;
        if (tz<=next) iz+=sz,tz+=stepZ;
        if (ty<=next) --iy,ty+=1;
    }
    return false;
}
// A sealed deck is hidden from above, but its underside is a ceiling
// for the playable room below. Keep the cut in air, even when adjacent
// tall walls raise the automatic room height. Only use columns with a
// real floor and a continuous air gap beneath the hidden solid.
template<class Grid>
float CeilingTrim(int site,const Grid& grid,float top,float gx,float gz,double ax,double az) {
    if (site!=17 || grid.w<=0 || top<=grid.lo+2) return 0;
    float trim=0;
    for (const auto& deck : decks) {
        if (deck.y<=grid.hi || deck.y>grid.hi+16 || (gx==0 && gz==0 && top<grid.hi)) continue;
        for (int j=0;j<deck.h;++j) for (int i=0;i<deck.w;++i) {
            if (!(deck.rows[j] & (1ULL<<i))) continue;
            const int x=deck.x0+i,z=deck.z0+j;
            if (x<grid.x0 || z<grid.z0) continue;
            const int ix=(x-grid.x0)/2,iz=(z-grid.z0)/2;
            if (ix>=grid.w || iz>=grid.h) continue;
            const int floor=grid.span[2*(size_t(iz)*grid.w+ix)];
            if (floor==65535 || floor<961 || floor>=deck.y-2) continue;
            const int at=(x-3480)*56+z-1928;
            const auto solid=[&](int y) {
                return (columns[y<992 ? 2 : 0][at] >> (y<992 ? y-960 : y-992)) & 1;
            };
            if (!solid(floor-1) || solid(floor) || solid(floor+1)) continue;
            int roof=deck.y-1;
            if (!solid(roof)) continue;
            while (roof>floor+2 && solid(roof-1)) --roof;
            const float high=top+float(gx*(x-ax)+gz*(z-az))+std::max(0.f,gx)+std::max(0.f,gz);
            trim=std::max(trim,high-(roof-0.12f));
        }
    }
    return trim;
}

// One native plane must miss both sealed slabs and still clear the
// switch on the tall wall. Fit through the central slab edge, the
// southern rib and the switch wall, independent of the pan position.
struct GalleryCut {
    static constexpr float x=3511, z=1953;
    float top=0, gx=0, gz=0;
    float At(float wx,float wz) const { return top+gx*(wx-x)+gz*(wz-z); }
};
inline GalleryCut Gallery(int site,float base,int deck,float focus,float eyeX,float eyeY,float eyeZ) {
    if (site!=17 || base!=1009 || deck!=1013 || std::abs(focus-base)>1) return {};
    // Y1008 west slab ends at (3504,1953), Y1011 ribs start at
    // (3519,1969), and the switch wall reaches Y1015.3 at (3524,1949).
    const float west=base-1.15f, south=deck-2.15f, wall=1015.30f;
    const float gx=(4*(wall-west)+(south-west))/(4*20+15);
    const float gz=((south-west)-15*gx)/16;
    GalleryCut cut{west+7*gx,gx,gz};
    // At close range flatten toward a level cut before lowering it.
    const float limit=eyeY-1.1f, rise=cut.At(eyeX,eyeZ)-cut.top;
    if (rise>0 && cut.top+rise>limit) {
        const float scale=std::max(0.f,(limit-cut.top)/rise);
        cut.gx*=scale;
        cut.gz*=scale;
    }
    cut.top=std::min(cut.top,limit);
    return cut;
}

// Springlands' central roof is a separate height tier. The same roof
// that is ignored by the automatic cut must not raise its focus when
// a pan moves beyond the last nearby sample of the playable floor.
inline float AutoFocus(int site, float base, int deck, float target, bool onLevel, float playerY) {
    if (site != 17 || base != 1009 || deck != 1013 || target < deck) return target;
    if (onLevel && playerY >= deck-0.5f) return target;
    return base;
}
// Springlands' Y1013 roof has ribs extending down to Y1011. Keep the
// visible slice and the start of its pick ray in air below those ribs.
inline float RoofTrim(int site, float base, int deck, float focus, float height, float trim) {
    if (site!=17 || base!=1009 || deck!=1013 || focus<base-1 || focus>base+1)
        return trim;
    return std::max(trim,focus+height-(deck-2.25f));
}
}
struct Sealed {
    int site, part, fileLevel, x0, z0, y0, x1, z1, y1;
    bool Contains(float x, float y, float z) const {
        return x >= x0 && x < x1 && z >= z0 && z < z1 && y >= y0-0.5f && y < y1;
    }
};
inline constexpr Sealed sealed[] = {
    // End Hunter Vault at the return beacon courtyard, before the western stairs.
    {49, 0, 0, 4098, 1800, 807, 4154, 1920, 859},
#include "live_sealed.inc"
};
inline bool Excluded(int site, float x, float y, float z) {
    // Reject hidden ground even when seen from a different floor or
    // when the overlay is unavailable. Preserve rooms stacked below it.
    if (site==17) for (const auto& deck : spire_deck::decks)
        if (y>=deck.y-0.5f && y<deck.y+0.5f && deck.Inside(x,z)) return true;
    for (const auto& box : sealed)
        if (box.site == site && box.Contains(x,y,z)) return true;
    return false;
}

// Match the same two-metre tile that FrameFloor projects. Stop at the
// first valid lower surface along the view ray, skipping other cavities.
// This is visual only: it cannot create a pick or a teleport destination.
template<class Grid>
int CavityPreview(int site,const std::vector<const Grid*>& levels,float focus,
                  float x,float hit,float z,float dx,float dz) {
    int best=0;
    for (auto level:levels) {
        if (!level || !level->w || level->lo>=focus || level->lo>=hit) continue;
        const int top=int(std::ceil(std::min({level->hi,focus,hit})))-1;
        const int bottom=std::max(best+1,int(std::ceil(std::max(level->lo,focus-60.f))));
        for (int y=top;y>=bottom;--y) {
            const int i=int(std::floor((x+(hit-y)*dx-level->x0)*0.5f));
            const int j=int(std::floor((z+(hit-y)*dz-level->z0)*0.5f));
            if (i<0 || i>=level->w || j<0 || j>=level->h) continue;
            if (level->span[2*(size_t(j)*level->w+i)]!=y ||
                Excluded(site,float(level->x0+2*i+1),float(y),float(level->z0+2*j+1))) continue;
            best=y;
            break;
        }
    }
    return best;
}

// The Springlands switch gallery's 2D bake also picked up the Y1013
// roof and the disconnected Y1009 cavity. Use the surveyed support and
// headroom at the two actual walking heights, keeping the 3D grid intact.
namespace gallery_plan {
inline bool Applies(int site,int part,int fileLevel) {
    return site==17 && part==2 && fileLevel==2;
}
inline int Floor(int x,int z) {
    if (x<3480 || x>=3536 || z<1928 || z>=1984) return 0;
    const auto bits=spire_deck::columns[0][(x-3480)*56+z-1928];
    for (int y : {1009,1010})
        if (((bits>>(y-993))&7)==1 && !Excluded(17,float(x),float(y),float(z))) return y;
    return 0;
}
template<class Detail> void Filter(Detail& d) {
    for (int j=0;j<d.h;++j) for (int i=0;i<d.w;++i) {
        auto& flag=d.flags[size_t(j)*d.w+i];
        if (flag==2) continue;
        const int x=d.x0+i/2,z=d.z0+j/2;
        if (Floor(x,z)) continue;
        // Only retain actual wall columns bordering the playable room.
        bool wall=false;
        if (x>=3480 && x<3536 && z>=1928 && z<1984 &&
            (spire_deck::columns[0][(x-3480)*56+z-1928] & (1ULL<<(1011-992)))) {
            for (int dx=-1;dx<=1 && !wall;++dx)
                for (int dz=-1;dz<=1 && !wall;++dz) wall=Floor(x+dx,z+dz)!=0;
        }
        flag=wall ? 3 : 2;
    }
}
}

// The east edge of the jump shaft borders the tower exterior. Trace
// the last air column against it, including the underside of the stairs.
inline float ShaftCeiling(int z) {
    constexpr int x=int(spire_jump::Window::right)-1;
    if (z<1928 || z>=1984) return 0;
    const auto bits=spire_deck::columns[0][(x-3480)*56+z-1928];
    for (int y=spire_jump::height+2;y<1056;++y)
        if ((bits>>(y-992))&1) return float(y);
    return 0;
}

// Springlands Spire ceiling undersides from the terrain audit. Leave
// low rooms, sloping routes and the puzzle cutaway on their normal cut.
inline float WallLimit(int site,float base) {
    if (site!=17) return 0;
    if (base==918) return 925.75f;
    if (base==973) return 978.95f;
    if (base==977) return 986.75f;
    if (base==993) return 999.95f;
    if (base==997 || base==1001) return 1007.95f;
    return 0;
}

// Look along parallel rows toward the visible perimeter. A doorway
// or an interior partition has more walk cells beyond it. A sealed
// cavity ends the row even if another room exists behind the cavity.
template<class Grid,class Probe>
float ExteriorTop(int site,const Grid& grid,float x,float floor,float z,float vx,float vz,Probe probe) {
    if (std::hypot(vx,vz)<0.25f || !grid.w || !grid.h) return 0;
    const bool eastWest=std::fabs(vx)>std::fabs(vz);
    const int dir=(eastWest?vx:vz)>0 ? 1 : -1;
    const int cx=int(std::floor((x-grid.x0)/2)), cz=int(std::floor((z-grid.z0)/2));
    float heights[7];
    int n=0;
    for (int row=-3;row<=3;++row) {
        int edge=-1;
        float wx=0,wz=0,y=0;
        for (int k=0;k<(eastWest?grid.w:grid.h);++k) {
            const int i=cx+(eastWest?k*dir:row), j=cz+(eastWest?row:k*dir);
            if (i<0 || j<0 || i>=grid.w || j>=grid.h) break;
            const float a=float(grid.x0+2*i+1), b=float(grid.z0+2*j+1);
            const int h=grid.span[2*(size_t(j)*grid.w+i)];
            if (Excluded(site,a,h==65535?floor:float(h),b)) break;
            if (h==65535) continue;
            wx=a; wz=b; y=float(h); edge=k;
        }
        if (edge<0 || edge>12 || std::fabs(y-floor)>3) continue;
        const float roof=probe(wx,y+1.25f,wz);
        if (roof>y+2) heights[n++]=roof;
    }
    if (n<2) return 0;
    std::sort(heights,heights+n);
    return heights[(n-1)/2]-0.15f;
}

// Return the nearest real walk surface in the local grid. A remote
// room on the next storey must not determine the height of this one.
template<class Grid>
float NearbyLanding(const Grid* upper,float x,float z,float floor,float radius) {
    if (!upper || upper->w<=0) return 0;
    float best=radius*radius, landing=0;
    const int cx=int((x-upper->x0)/2), cz=int((z-upper->z0)/2), r=int(radius/2)+1;
    for (int j=std::max(0,cz-r);j<std::min(upper->h,cz+r+1);++j)
        for (int i=std::max(0,cx-r);i<std::min(upper->w,cx+r+1);++i) {
            const auto y=upper->span[2*(size_t(j)*upper->w+i)];
            if (y==65535 || y<=floor+1) continue;
            const float dx=upper->x0+2*i+1-x, dz=upper->z0+2*j+1-z;
            if (dx*dx+dz*dz<best) best=dx*dx+dz*dz, landing=float(y);
        }
    return landing;
}

// In a tall atrium a probe through the centre can hit a roof above
// the galleries on both sides. Keep the lower room open when several
// upper-floor cells surround the focus. A lone step isn't a ceiling.
template<class Grid>
float GalleryLimit(const Grid* upper,float x,float base,float z,float top) {
    if (!upper || top<=base+8 || upper->span.empty()) return top;
    const int cx=int(std::floor((x-upper->x0)/2)), cz=int(std::floor((z-upper->z0)/2));
    int count=0;
    for (int j=std::max(0,cz-6);j<std::min(upper->h,cz+7);++j)
        for (int i=std::max(0,cx-6);i<std::min(upper->w,cx+7);++i) {
            const auto y=upper->span[2*(size_t(j)*upper->w+i)];
            if (y<base+5 || y>top+2 || y==65535) continue;
            const float dx=upper->x0+2*i+1-x, dz=upper->z0+2*j+1-z;
            if (dx*dx+dz*dz<=144 && ++count>=4) return base+7;
        }
    return top;
}

// Trace vertically from walkable cells. Discard a lone low prop but
// respect a roof supported by multiple samples. A clear shaft can show
// the lip of a nearby upper floor, even when the focus is over a gap.
template<class Grid,class Probe>
float SurveyTop(const Grid& grid,const Grid* upper,float x,float floor,float z,Probe probe) {
    float hits[9];
    int n=0, open=0;
    const float landing=NearbyLanding(upper,x,z,floor,12);
    for (int dz : {-4,0,4}) for (int dx : {-4,0,4}) {
        const int i=int(std::floor((x+dx-grid.x0)/2)), j=int(std::floor((z+dz-grid.z0)/2));
        if (i<0 || j<0 || i>=grid.w || j>=grid.h) continue;
        const auto y=grid.span[2*(size_t(j)*grid.w+i)];
        if (y==65535 || std::fabs(y-floor)>3) continue;
        const float top=probe(grid.x0+2*i+1.f,y+1.25f,grid.z0+2*j+1.f);
        if (top>y+1.8f) hits[n++]=top;
        else if (top==0) ++open;
    }
    if (n>=2) {
        std::sort(hits,hits+n);
        return hits[n>=4 ? 1 : 0]-0.35f;
    }
    return open>=4 && !n && landing>0 ? landing+1.4f : 0;
}

// The two Hunter staircases overlap the hall. The low end of a tile's
// span can be seven metres below the landing. Follow the upper samples
// across the tile seams, tapering back to normal in the central aisle.
template<class Grid>
float HunterLandingFocus(int site,const Grid& grid,float x,float z,float focus) {
    if (site!=49 || grid.x0!=4256 || grid.z0!=1830) return focus;
    // The parallel passages beyond the outside walls descend to Y859.
    if (z<1844 || z>=1866) return focus;
    const int cx=int(std::floor((x-grid.x0)/2)), cz=int(std::floor((z-grid.z0)/2));
    for (int j=std::max(0,cz-3);j<std::min(grid.h,cz+4);++j)
        for (int i=std::max(0,cx-3);i<std::min(grid.w,cx+4);++i) {
            const int high=grid.span[2*(size_t(j)*grid.w+i)+1];
            if (high<867 || high>871) continue;
            const float distance=std::hypot(x-(grid.x0+2*i+1),z-(grid.z0+2*j+1));
            focus=std::max(focus,high-2.5f*std::max(0.f,distance-2.f));
        }
    return focus;
}

// Hunter's west door sits below a Y860 ceiling. The hall descends
// toward it, so the fitted walking slope cuts through the high button.
// Raise the far end only, keeping the near cut below the camera.
inline float HunterWallRise(float x,float z,float y,float forwardX,float top,float gx,float gz) {
    const float run=x-4262.4f;
    if (run<=4 || run>=68 || y<842 || y>855) return 0;
    const auto fade=[](float t) {
        t=std::clamp(t,0.f,1.f);
        return t*t*(3-2*t);
    };
    const float weight=fade((run-4)/8)*fade((68-run)/14)*fade((21-std::fabs(z-1854.5f))/10)
                      *fade((-forwardX-0.08f)/0.35f);
    const float wall=top-run*gx+(1854.5f-z)*gz;
    return weight*std::clamp((859.25f-wall)/run,0.f,0.65f);
}

inline float ShaftWeight(float ax,float az,float vx,float vz) {
    return std::clamp((16-std::hypot(ax-3514,az-1960))/7,0.0f,1.0f)
          *std::clamp((-vz-std::fabs(vx))*3,0.0f,1.0f);
}
inline float LandingPreview(float vy) {
    return std::clamp((0.86f+vy)/0.26f,0.0f,1.0f);
}
// At shallow angles looking toward the climbing grid, expose the
// landing behind it. Keep the normal slice overhead and on reverse views.
inline float PoolPreview(float x,float z,float vx,float vy,float vz) {
    // The east wall remains visible while orbiting past the diagonal.
    // Negative Z must not cancel that sightline. From behind the wall
    // keep the original cut so the staircase cannot cover the pool.
    const float diagonal=std::clamp((vx+vz-0.35f)*2.f,0.f,1.f);
    const float east=std::clamp(vx/0.45f,0.f,1.f);
    const float facing=std::max(diagonal,east*east*(3-2*east));
    return spire_jump::Window::CutWeight(x,z)*LandingPreview(vy)*facing;
}
inline float LandingLift(int site,int base,float ax,float az,float vx,float vy,float vz,float distance) {
    if (site!=17 || (base!=997 && base!=1001)) return 0;
    // At 16 m and 30 degrees the camera itself is level with the
    // landing. Frame the wall halfway up, easing back as we zoom out.
    return ShaftWeight(ax,az,vx,vz)*LandingPreview(vy)*std::clamp(8.0f-distance*0.22f,0.0f,5.5f);
}

// The renderer has one clipping plane. Keep it horizontal across the
// whole room. The switch gallery has a taller ceiling than the central
// roof, whose low ribs still need the normal RoofTrim when focused.
inline float RoomTop(int site,float base,float x,float z,float vx,float vy,float vz) {
    if (site!=17) return 0;
    if (base==1009) {
        // Vote over nearby air columns. Ignore solid walls and open
        // shafts so a pillar or a gap under the cursor cannot set the cut.
        int high=0,low=0;
        for (int i=int(x)-4;i<=int(x)+4;++i) for (int j=int(z)-4;j<=int(z)+4;++j) {
            if (i<3480 || i>=3536 || j<1928 || j>=1984) continue;
            const auto column=spire_deck::columns[0][(i-3480)*56+j-1928]>>(1009-992);
            if (column&3) continue;
            if (column&0x3c) ++low;       // Y1011..1014
            else if (column&0xc0) ++high; // Y1015 ribs and Y1016 slab
        }
        return high>=8 && high>low ? 1015.30f : 0;
    }
    const float top=WallLimit(site,base);
    if (base==997 || base==1001)
        return top+3.05f*ShaftWeight(x,z,vx,vz)*LandingPreview(vy);
    return top;
}

// Preserve the projected face beside a missing or sealed walk cell.
// The final voxel mask can still remove cavity floors behind that face.
template<class Grid,class Stamp>
void FrameWalls(int site,const Grid& grid,float top,Stamp stamp,
                int cx=0,int cz=0,int reach=100000) {
    if (top<=grid.lo || grid.w<=0) return;
    auto valid=[&](int i,int j) {
        if (i<0 || j<0 || i>=grid.w || j>=grid.h) return false;
        const auto y=grid.span[2*(size_t(j)*grid.w+i)];
        return y!=65535 && !Excluded(site,float(grid.x0+2*i+1),y,float(grid.z0+2*j+1));
    };
    for (int j=std::max(0,cz-reach);j<std::min(grid.h,cz+reach+1);++j)
    for (int i=std::max(0,cx-reach);i<std::min(grid.w,cx+reach+1);++i) {
        if (!valid(i,j)) continue;
        const float y=grid.span[2*(size_t(j)*grid.w+i)];
        auto edge=[&](int dx,int dz) {
            if (valid(i+dx,j+dz)) return;
            for (float h=top;h>y+1;h-=3)
                stamp(float(grid.x0+2*i+1+dx),h,float(grid.z0+2*j+1+dz));
        };
        edge(-1,0); edge(1,0); edge(0,-1); edge(0,1);
    }
}

// A visible shaft can be deeper than the light and preview band.
// Validate the offset footprint against lower walk grids before tracing.
template<class Grid,class Score>
bool LowerStep(int site,float focus,float x,float y,float z,const Grid& selected,
               const std::vector<const Grid*>& others,Score score) {
    if (y>=focus || Excluded(site,x,y,z)) return false;
    if (spire_jump::Landing(site,x,y,z)) return true;
    for (const auto* level:others)
        if (level && level->lo<selected.lo && score(*level)<=3) return true;
    return false;
}

// Front hooks sit on the lip of a platform. Allow a neighboring cell
// when the anchor itself falls just outside the walkable surface.
template<class Grid>
bool LedgeHook(int site,const Grid& grid,float x,float y,float z) {
    if (y<grid.lo-1.5f || y>grid.hi+1.5f || x<grid.x0-2 || z<grid.z0-2 ||
        x>grid.x0+2*grid.w+2 || z>grid.z0+2*grid.h+2 || Excluded(site,x,y,z)) return false;
    const int cx=int(std::floor((x-grid.x0)*0.5f)),cz=int(std::floor((z-grid.z0)*0.5f));
    for (int j=std::max(0,cz-1);j<std::min(grid.h,cz+2);++j)
        for (int i=std::max(0,cx-1);i<std::min(grid.w,cx+2);++i) {
            const float a=float(grid.x0+2*i+1),b=float(grid.z0+2*j+1);
            if ((a-x)*(a-x)+(b-z)*(b-z)>6.25f) continue;
            const auto* span=&grid.span[2*(size_t(j)*grid.w+i)];
            for (int k=0;k<2;++k)
                if (std::fabs(span[k]-y)<=1.5f && !Excluded(site,a,span[k],b)) return true;
        }
    return false;
}

// A ceiling hook hangs over a gap. Match its nearby launch ledge,
// skipping the lower room directly beneath the swing.
template<class Grid>
bool SwingLedge(int site,const Grid& grid,float x,float y,float z,float& height) {
    if (y<grid.lo+3 || y>grid.hi+10 || x<grid.x0-13 || z<grid.z0-13 ||
        x>grid.x0+2*grid.w+13 || z>grid.z0+2*grid.h+13) return false;
    const int cx=int(std::floor((x-grid.x0)*0.5f)),cz=int(std::floor((z-grid.z0)*0.5f));
    float best=1e9f;
    for (int j=std::max(0,cz-7);j<std::min(grid.h,cz+8);++j)
        for (int i=std::max(0,cx-7);i<std::min(grid.w,cx+8);++i) {
            const float a=float(grid.x0+2*i+1),b=float(grid.z0+2*j+1);
            const float dist=(a-x)*(a-x)+(b-z)*(b-z);
            if (dist>169) continue;
            const auto* span=&grid.span[2*(size_t(j)*grid.w+i)];
            for (int k=0;k<2;++k) {
                const float h=span[k], drop=y-h;
                if (drop<3 || drop>10 || Excluded(site,a,h,b)) continue;
                const float score=dist+4*(drop-6)*(drop-6);
                if (score<best) best=score,height=h;
            }
        }
    return best<1e9f;
}

template<class Grid>
void RemoveSealed(Grid& grid, int site, int part, int fileLevel) {
    int low = 65535, high = -1;
    for (int j=0; j<grid.h; ++j)
        for (int i=0; i<grid.w; ++i) {
            auto* h = &grid.span[2*(size_t(j)*grid.w+i)];
            if (h[0]==65535) continue;
            const float x = float(grid.x0+2*i), z = float(grid.z0+2*j);
            // One 2 m cell can straddle two steps or the edge of a wall.
            bool blocked = false;
            for (const auto& b : sealed) {
                if (b.site != site || b.part != part || b.fileLevel != fileLevel) continue;
                if (x < b.x1 && x+2 > b.x0 && z < b.z1 && z+2 > b.z0 &&
                    h[0] >= b.y0 && h[1] < b.y1) {
                    blocked = true;
                    break;
                }
            }
            if (blocked) {
                h[0] = h[1] = 65535;
                continue;
            }
            low = std::min(low,int(h[0]));
            high = std::max(high,int(h[1]));
        }
    if (high >= 0) grid.lo = float(low), grid.hi = float(high+1);
}

// Capture a button on press. A quick press and release can both arrive
// between frames. Only replay such a tap on controls, never on a world action.
struct Click {
    bool held = false, tapped = false, cancelled = false;
    int control = 0;
    bool Update(bool down, int over, bool blocked, bool focused) {
        if (down && !held) control = over, cancelled = false;
        if (down && (blocked || !focused)) cancelled = true;
        const bool released = held && !down && !cancelled && !blocked && control == over;
        const bool quick = tapped && !held && !down && over != 0 && !blocked;
        held = down;
        tapped = false;
        if (!down) control = 0;
        return focused && (released || quick);
    }
};

// Store only occupied horizontal runs. Empty cells between rooms must
// never exhaust the preview budget before we reach another storey.
struct Rows {
    struct Run { uint16_t begin, end; };
    std::vector<unsigned> offset;
    std::vector<Run> runs;
    struct Well { uint16_t x, z, y; };
    std::vector<Well> wells;
    // A raised deck can share a floor number with the room beside it.
    // Count the walking surfaces, not the high ends of stacked cells.
    int raisedDeck = 0;
    // A perimeter walk can surround disconnected pits and a small shelf
    // under the next storey. A nearest-cell lookup jumps between all three.
    // Only lock when a narrow, continuous band owns two thirds of the map.
    int walkY = 0, walkLow = 0, walkHigh = 0;
    // A small, mostly horizontal floor immediately under another floor is
    // one cutaway. Moving the cursor across a stair lip must not lift the
    // entire picture through the ceiling. Keep all cells for picking.
    int deckY = 0;
    template<class Grid> static int DominantDeck(const Grid& grid) {
        if (grid.w>64 || grid.h>64 || grid.hi-grid.lo>8 || grid.hi-grid.lo<4) return 0;
        int bins[8]{}, total=0;
        for (size_t i=0;i<grid.span.size();i+=2) {
            if (grid.span[i]==65535) continue;
            const int k=int(grid.span[i])-int(grid.lo);
            if (k<0 || k>=8) return 0;
            ++total;
            ++bins[k];
        }
        if (total<64) return 0;
        for (int k=0;k<8;++k)
            if (bins[k]*5>=total*3) return int(grid.lo)+k;
        return 0;
    }
    float DeckTop(float upperY) const {
        if (!deckY || upperY-deckY<3.5f || upperY-deckY>6.f || raisedDeck || walkY) return 0;
        return std::min(deckY+3.75f,upperY-1.5f);
    }
    // Stay inside the occupied bounds and near at least one room.
    // A wider view can bridge larger gaps between rooms.
    template<class Grid>
    void LimitFocus(const Grid& grid,float distance,float& x,float& z) const {
        if (runs.empty()) return;
        const float margin=std::clamp(distance*.24f,3.f,80.f);
        float left=1e9f,right=-1e9f,south=1e9f,north=-1e9f;
        float best=1e30f,nearX=x,nearZ=z;
        for (int j=0;j<grid.h;++j) {
            if (offset[j]==offset[j+1]) continue;
            const float row=float(grid.z0+2*j);
            south=std::min(south,row);
            north=row+2;
            const float tz=std::clamp(z,row-margin,row+2+margin);
            for (unsigned k=offset[j]; k<offset[j+1]; ++k) {
                const float lo=float(grid.x0+2*runs[k].begin),hi=float(grid.x0+2*runs[k].end);
                left=std::min(left,lo);
                right=std::max(right,hi);
                const float tx=std::clamp(x,lo-margin,hi+margin);
                const float d=(tx-x)*(tx-x)+(tz-z)*(tz-z);
                if (d<best) best=d,nearX=tx,nearZ=tz;
            }
        }
        x=std::clamp(nearX,left,right);
        z=std::clamp(nearZ,south,north);
    }
    bool FocusCell(int y) const {
        return y!=65535 && (!walkY || (y>=walkLow && y<=walkHigh));
    }
    template<class Grid> void FindWalkBand(const Grid& grid) {
        walkY=walkLow=walkHigh=0;
        if (grid.hi-grid.lo<=6 || grid.hi-grid.lo>32) return;
        int bins[32]{}, total=0;
        for (size_t i=0;i<grid.span.size();i+=2) {
            if (grid.span[i]==65535) continue;
            const int k=int(grid.span[i])-int(grid.lo);
            if (k<0 || k>=32) return;
            ++bins[k]; ++total;
        }
        if (!total) return;
        int peak=0;
        for (int k=1;k<32;++k) if (bins[k]>bins[peak]) peak=k;
        // Hunter Vault gallery. Grates expose a second room in the same
        // scan, so the upper walkway wins the histogram but lacks a 2/3
        // majority. Keep the lower samples for picking and rendering.
        if (grid.x0==4272 && grid.z0==1832 && grid.lo==872 && grid.hi==890 &&
            grid.lo+peak==885) {
            walkY=885;
            walkLow=884;
            walkHigh=886;
            return;
        }
        int lo=peak, hi=peak, count=bins[peak];
        for (int k=peak-1;k>=0 && lo-k<=2;--k)
            if (bins[k]) { lo=k; count+=bins[k]; }
        for (int k=peak+1;k<32 && k-hi<=2;++k)
            if (bins[k]) { hi=k; count+=bins[k]; }
        // Require isolated samples both above and below the perimeter,
        // plus a gap under its centre. Do not flatten ordinary split rooms.
        if (hi-lo>4 || count*3<total*2 || lo<3 || grid.lo+hi+3>=grid.hi) return;
        bool lower=false, upper=false;
        for (int k=0;k<lo;++k) lower |= bins[k]>0;
        for (int k=hi+1;k<32;++k) upper |= bins[k]>0;
        if (!lower || !upper || grid.span[2*(size_t(grid.h/2)*grid.w+grid.w/2)]!=65535) return;
        walkY=int(grid.lo)+peak;
        walkLow=int(grid.lo)+lo;
        walkHigh=int(grid.lo)+hi;
    }
    float CutTarget(float focus, float highest, float clearance) const {
        if (raisedDeck && focus <= raisedDeck-3)
            return focus+clearance;
        return highest+clearance;
    }
    template<class Grid>
    void Build(const Grid& grid) {
        raisedDeck = 0;
        FindWalkBand(grid);
        deckY = DominantDeck(grid);
        if (CompactBand(grid.lo,grid.hi) && grid.hi-grid.lo >= 5) {
            unsigned heights = 0;
            for (size_t i=0; i<grid.span.size(); i+=2) {
                const int h = int(grid.span[i])-int(grid.lo);
                if (h>=0 && h<6) heights |= 1u<<h;
            }
            // Keep connected stairs intact. Require two missing metres
            // immediately below a deck at least four metres above base.
            for (int h=4; h<6; ++h)
                if ((heights & 1) && ((heights >> (h-2)) & 7u)==4u)
                    raisedDeck = int(grid.lo)+h;
        }
        runs.clear();
        offset.resize(grid.h+1);
        for (int z=0; z<grid.h; ++z) {
            offset[z] = unsigned(runs.size());
            const auto filled = [&](int x) {
                return grid.span[2*(size_t(z)*grid.w+x)] != 65535;
            };
            for (int x=0; x<grid.w;) {
                if (!filled(x)) { ++x; continue; }
                const int start = x++;
                while (x<grid.w && filled(x)) ++x;
                runs.push_back({uint16_t(start),uint16_t(x)});
            }
        }
        offset[grid.h] = unsigned(runs.size());
        // Find enclosed openings in world space once. A screen-space hole
        // becomes open at the viewport edge as soon as the camera zooms in.
        wells.clear();
        const size_t count = size_t(grid.w)*grid.h;
        if (!count) return;
        std::vector<bool> seen(count);
        std::vector<int> cells;
        for (int start=0; start<int(count); ++start) {
            if (seen[start] || grid.span[2*start]!=65535) continue;
            cells.clear();
            cells.push_back(start);
            seen[start] = true;
            bool enclosed = true;
            int floor = 65535;
            const auto visit = [&](int index) {
                const int y = grid.span[2*index];
                if (y!=65535) floor = std::min(floor,y);
                else if (!seen[index]) {
                    seen[index] = true;
                    cells.push_back(index);
                }
            };
            for (size_t i=0; i<cells.size(); ++i) {
                const int c=cells[i], x=c%grid.w, z=c/grid.w;
                if (!x || !z || x+1==grid.w || z+1==grid.h) enclosed=false;
                if (x) visit(c-1);
                if (x+1<grid.w) visit(c+1);
                if (z) visit(c-grid.w);
                if (z+1<grid.h) visit(c+grid.w);
            }
            // Do not unmask whole landscapes inside a looping hall.
            if (enclosed && cells.size()<=1024)
                for (int c : cells) wells.push_back({uint16_t(c%grid.w),uint16_t(c/grid.w),uint16_t(floor)});
        }
    }
};

// The floor grids contain pairs of metre heights on a two-metre lattice.
// A single level in a Hollow Hall can span hundreds of metres vertically.
// Base the histogram on the nearest sample, never on the whole level's minimum.
template<class Grid>
bool HeightAt(const Grid& grid, float x, float z, float& y) {
    const float fx = (x - grid.x0) * 0.5f, fz = (z - grid.z0) * 0.5f;
    const int cx = int(std::floor(fx)), cz = int(std::floor(fz));
    for (int radius : {3, 12}) {
        const int x0 = std::max(0, cx-radius), z0 = std::max(0, cz-radius);
        const int x1 = std::min(grid.w, cx+radius+1), z1 = std::min(grid.h, cz+radius+1);
        int centre = -1;
        float nearest = 1e9f;
        for (int j = z0; j < z1; ++j)
            for (int i = x0; i < x1; ++i) {
                const int h = grid.span[2*(size_t(j)*grid.w+i)];
                if (h == 0xffff) continue;
                const float dx = i+0.5f-fx, dz = j+0.5f-fz;
                const float d2 = dx*dx+dz*dz;
                if (d2 < nearest) nearest = d2, centre = h;
            }
        if (centre < 0) continue;
        // Smooth over decorative steps. Don't let a distant landing above
        // or below the room under the cursor take over the camera.
        int counts[5]{};
        for (int j = z0; j < z1; ++j)
            for (int i = x0; i < x1; ++i) {
                const int k = int(grid.span[2*(size_t(j)*grid.w+i)]) - centre + 2;
                if (k >= 0 && k < 5) ++counts[k];
            }
        int best = 2;
        for (int k : {1,3,0,4}) if (counts[k] > counts[best]) best = k;
        y = float(centre + best - 2);
        return true;
    }
    return false;
}

// A single numbered floor can include stacked passages. Near the player
// the occupied passage takes precedence over a preferred walking height.
// Blend back to map navigation outside the normal 12 m follow radius.
inline float OccupiedWeight(bool localFloor,float panX,float panZ,float goal) {
    if (!localFloor || std::fabs(goal)<2.f) return 0;
    return std::clamp((18.f-std::hypot(panX,panZ))/6.f,0.f,1.f);
}

// Ease into long moves, brake quickly on release, and give height finer
// control than lateral travel. Integrate the exponential over the frame so
// tapping a direction moves the same distance at different frame rates.
struct FlightMotion {
    float forward=0, right=0, up=0;
    FlightMotion Step(float f,float r,float u,bool boost,float dt) {
        dt=std::clamp(dt,0.f,0.1f);
        const float scale=(boost ? 2.4f : 1.f)/std::max(1.f,std::sqrt(f*f+r*r+u*u));
        const auto move=[&](float& speed,float input) {
            const float target=input*scale;
            if (speed*target<0) speed=0;
            const float rate=std::fabs(speed)>std::fabs(target) ? 40.f : 6.f;
            const float delta=(target-speed)*(1.f-std::exp(-rate*dt));
            speed+=delta;
            if (std::fabs(speed)<0.01f && !target) speed=0;
            return target*dt-delta/rate;
        };
        return {move(forward,12*f),move(right,12*r),move(up,6*u)};
    }
};

// Free flight owns world altitude. Floor changes only select the map
// data and label. Prefer nearby scanned passages, with a small bias
// toward the current floor where the two volumes overlap.
// A flight can cross empty space between disconnected walkable areas.
// Bound it at the dungeon perimeter regardless of the current sheet.
template<class Dungeon>
void LimitFlight(const Dungeon& site,float& x,float& z) {
    x=std::clamp(x,site.minX,site.maxX);
    z=std::clamp(z,site.minZ,site.maxZ);
}

struct FlightRange {
    float bottom=1e9f, top=-1e9f;
    void Include(float lo,float hi) {
        if (hi<=lo) return;
        bottom=std::min(bottom,lo);
        top=std::max(top,hi);
    }
};

struct Flight {
    bool active=false;
    float y=0;
    template<class Lookup,class Score>
    int Track(int current,int count,Lookup lookup,Score score,FlightRange range={}) {
        for (int i=0;i<count;++i) if (const auto* level=lookup(i)) {
            range.Include(level->lo,level->hi);
        }
        if (range.bottom>=range.top) return current;
        y=std::clamp(y,range.bottom,range.top);
        const int previous=current;
        float best=1e9f;
        for (int i=0;i<count;++i) if (const auto* level=lookup(i)) {
            const float cost=score(*level,y)+(i==previous ? 0.f : 0.75f);
            if (cost<best) { best=cost; current=i; }
        }
        return current;
    }
};

inline float Blend(float dt, float rate) {
    return 1.0f - std::exp(-rate * std::clamp(dt, 0.0f, 0.1f));
}
} // namespace live_floor
