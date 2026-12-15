#pragma once
// Map north is positive Z. Offsets refer to the search marker, not the player.
inline std::string QuestDirections(double east,double north,double up,bool english) {
    if (!std::isfinite(east+up+north)) return {};
    constexpr const char* compass[]={"north","northeast","east","southeast","south","southwest","west","northwest"};
    constexpr const char* shortNames[]={"N","NE","E","SE","S","SW","W","NW"};
    const int sector=(int(std::round(std::atan2(east,north)*4.0/3.141592653589793))+8)%8;
    const double distance=std::hypot(east,north);
    char text[128]{};
    if(distance>=3)
        std::snprintf(text,sizeof(text),english?"%.0f m %s of the marker":"%.0f m %s",
                      distance,english?compass[sector]:shortNames[sector]);
    else if(english) std::snprintf(text,sizeof(text),"At the marker");
    std::string result=text;
    if(std::abs(up)>=4) {
        if(english) std::snprintf(text,sizeof(text),", %.0f m %s",std::abs(up),up>0?"above":"below");
        else std::snprintf(text,sizeof(text),"  %+.0f m",up);
        result+=text;
    }
    return result;
}
