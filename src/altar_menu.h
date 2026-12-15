#pragma once
namespace altar_menu {
struct Target {
    uint32_t id=0;
    uint64_t base[2]{};
    bool abandoned=false;
    int64_t deadline=0;
    int registry=-1;
    uint32_t level=0;
    bool operator==(const Target&) const = default;
};
// Round up so 0:00 never appears while time remains.
inline int SecondsLeft(int64_t deadline,int64_t now) {
    if(now<=0 || deadline<=0)return -1;
    if(deadline<=now)return 0;
    constexpr int64_t second=1000000000;
    if(deadline-now>86400*second)return -1;
    return int(1+(deadline-now-1)/second);
}
inline bool Allowed(uint8_t permissions) { return (permissions & 0x10)!=0; }
inline bool StorageChest(uint32_t item) {
    // Prop_Storage boxes and chests, including magic variants.
    switch(item) {
        case 0x01d6411a: case 0xa8ef01ce: case 0xf7d5170c: case 0xfaa0e9f1:
        case 0xdb6ac612: case 0xd919ac26: case 0x92d92d5f: case 0x6a9ed1bd:
        case 0x0cc076a8: case 0xf1147751: case 0x02f09172: case 0x4d9c3cee:
            return true;
        default: return false;
    }
}
inline bool Significant(uint32_t level,int chests) {return level>1 || chests>3;}
struct Confirmation {
    bool warning=false,acknowledged=false,unknown=false;
    void Reset() {armed={};warning=acknowledged=unknown=false;}
    Target armed{};
    uint64_t since=0, lastSeen=0, busyUntil=0;
    bool Show(Target t,uint64_t now) {
        if(!t.id || armed!=t || now-lastSeen>400 || now-since>(warning?20000:4000)) Reset();
        lastSeen=now;
        return armed.id!=0;
    }
    bool Pick(Target shown,Target current,bool confirming,uint64_t now,int chests=0) {
        if(!current.id || current!=shown || now<busyUntil) {Reset();return false;}
        if(!current.abandoned) {
            const bool significant=chests<0 || Significant(current.level,chests);
            if(!confirming || !Show(current,now) || (significant && !warning)) {
                unknown=chests<0;
                warning=significant;
                acknowledged=false;
                armed=current; since=lastSeen=now;
                return false;
            }
            if(now-since<350) return false;
            if(warning && !acknowledged) {
                acknowledged=true;
                since=now;
                return false;
            }
        }
        Reset(); busyUntil=now+2000;
        return true;
    }
};
}
