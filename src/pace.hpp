#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace memento::pace {
constexpr double rate=.30;
// The game stores these fields as floats. Compare with the written bits,
// otherwise the rounded result could be mistaken for a new walking speed.
inline double scaled(double v){return double(float(v*rate));}
// Store per-actor speed ranges only. The game is allowed to recompute or
// replace any band (e.g. changing gait). A replacement belongs to the game.
struct Bands {
    static constexpr int count=8;
    static constexpr const char* keys[count]={
        "ped.locomotion.low_0","ped.locomotion.low_1","ped.locomotion.low_2","ped.locomotion.low_3",
        "ped.locomotion.high_0","ped.locomotion.high_1","ped.locomotion.high_2","ped.locomotion.high_3"};
    std::array<double,count> original{};
    unsigned owned=0;
    template<class Get,class Set>
    bool release(Get read,Set write) {
        for(int i=0;i<count;i++)if(owned&(1u<<i)){
            double value=0;
            if(!read(i,value))continue;
            if(value==scaled(original[i]) && !write(i,original[i]))continue;
            owned&=~(1u<<i);
        }
        return !owned;
    }
    template<class Get,class Set>
    bool apply(Get read,Set write) {
        double speeds[count]{};
        for(int i=0;i<count;i++){
            if(!read(i,speeds[i]) || !std::isfinite(speeds[i]) || speeds[i]<0. ||
               speeds[i]>25. || (i==7 && speeds[i]<.5 && (!(owned&(1u<<i)) || speeds[i]!=scaled(original[i])))){
                release(read,write);return false;
            }
        }
        for(int i=0;i<count;i++){
            if((owned&(1u<<i)) && speeds[i]==scaled(original[i]))continue;
            owned&=~(1u<<i);
            original[i]=speeds[i];
            if(!speeds[i])continue;
            if(!write(i,scaled(speeds[i]))) {
                release(read,write);return false;
            }
            owned|=1u<<i;
        }
        return true;
    }
};
// There is no permanent vehicle rate change. Limit propulsion, leave
// braking, gravity, collisions and steering to the driver and the game.
struct Road {
    float base=0,last=0;
    float missing=0;
    bool started=false;
    void coast(float dt) {
        missing+=dt;
        if(missing>.4f)*this={};
    }
    float target(float speed,float dt,bool driving=false) {
        if(!std::isfinite(speed)||speed<(started?.10f:.35f)||speed>90.f||!std::isfinite(dt)||dt<0){
            *this={};return speed;
        }
        dt=std::min(dt,.1f);
        if(!started||std::abs(speed-last)>5.f)base=speed;
        else {
            // Moving traffic already had a cruising speed before entering.
            // A car pulling away from a light still needs room to accelerate.
            const float acceleration=driving?2.45f:std::clamp(2.4f-.30f*base,.10f,2.1f);
            const float delta=speed-last;
            if(delta<0.f)base=std::min(base,speed/float(rate));
            else base=std::min(90.f,base+std::min(delta,acceleration*dt));
        }
        started=true;missing=0;
        last=std::min(speed,float(rate)*base);
        return last;
    }
};
}
