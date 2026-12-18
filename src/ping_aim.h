#pragma once
#include <cmath>
#include <algorithm>
namespace ping_aim {
template<class Binding> bool StripFlightChord(Binding& b) {
    int n=0;
    for(int i=0;i<b.keyCount;++i){
        const auto c=b.keys[i];
        if(c.vk==4 && c.shift && !c.ctrl && !c.alt) continue; // Shift + VK_MBUTTON
        b.keys[n++]=c;
    }
    const bool removed=n!=b.keyCount;
    b.keyCount=n;
    return removed;
}
enum class Action { Idle, Aim, Confirm };
struct MapPress {
    bool held=false;
    bool Step(bool primary,bool chord) {
        const bool start=!held && chord;
        held=primary || chord;
        return start;
    }
};
struct Gesture {
    bool held=false, aiming=false;
    Action Step(bool allowed,bool down,bool click) {
        const bool start=down && !held;
        held=down;
        if (!allowed) aiming=false;
        else if (start) aiming=true;
        if (!aiming) return Action::Idle;
        if (down && !click) return Action::Aim;
        aiming=false;
        return Action::Confirm;
    }
};
struct Ray {
    float eye[3]{}, dir[3]{};
    bool Center(const float* view,const float* proj) {
        if (!(std::abs(proj[0])>.001f && std::abs(proj[5])>.001f)) return false;
        const float vx=-(proj[8]+proj[12])/proj[0], vy=-(proj[9]+proj[13])/proj[5];
        float length=0;
        for(int i=0;i<3;++i) {
            const float* v=view+4*i;
            eye[i]=-(v[0]*view[12]+v[1]*view[13]+v[2]*view[14]);
            dir[i]=vx*v[0]+vy*v[1]+v[2];
            if (!std::isfinite(eye[i])) return false;
            length+=dir[i]*dir[i];
        }
        if (!(length>.01f && std::isfinite(length))) return false;
        for(float& d:dir) d/=std::sqrt(length);
        return true;
    }
    float Depth(const float* p) const {
        return (p[0]-eye[0])*dir[0]+(p[1]-eye[1])*dir[1]+(p[2]-eye[2])*dir[2];
    }
    // A narrow upright target at the creature's position, clipped by the nearest solid surface.
    bool Creature(float x,float y,float z,float& limit) const {
        const float p[]={x,y+.85f,z};
        const float depth=Depth(p);
        if (!(depth>.2f && depth<limit)) return false;
        const float dx=x-eye[0]-depth*dir[0], dz=z-eye[2]-depth*dir[2];
        const float dy=std::max(0.f,std::abs(y+.85f-eye[1]-depth*dir[1])-.55f);
        if (dx*dx+dy*dy+dz*dz>.48f*.48f) return false;
        limit=depth;
        return true;
    }
};
}
