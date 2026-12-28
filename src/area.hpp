#pragma once
#include "lift.hpp"
#include "grimoire.hpp"
#include <array>
#include <cmath>

namespace memento::area {
using lift::Point;
constexpr float tau=6.28318530718f;
inline bool isArea(Spell s){return s==Spell::Tempus || s==Spell::Apocalypsis;}
inline float reach(Spell s){return s==Spell::Tempus?25.f:50.f;}
inline constexpr float radius(Spell s){return s==Spell::Tempus?15.f:12.5f;}
inline Point polar(float angle,float r,float z=0) {return {r*std::cos(angle),r*std::sin(angle),z};}
inline float dot(Point p,Point q){return p.x*q.x+p.y*q.y+p.z*q.z;}
inline Point cross(Point p,Point q){return {p.y*q.z-p.z*q.y,p.z*q.x-p.x*q.z,p.x*q.y-p.y*q.x};}
inline Point flat(Point v){return {v.x,v.y,0};}
inline bool inside(Point p,Point center,float r) {
    auto x=p-center;
    return x.finite() && dot(x,x)<=r*r;
}
struct Projection {
    Point at{},front{},right{},up{};
    float scale=0;
    Projection(Point p,Point rotation,float fov):at(p) {
        front=lift::camera(rotation.x,rotation.z);
        right={std::cos(rotation.z),std::sin(rotation.z),0};
        up=cross(right,front);
        const auto cs=std::cos(rotation.y),sn=std::sin(rotation.y);
        const auto r=right*cs-up*sn;
        up=up*cs+right*sn;
        right=r;
        scale=.5f/std::tan(std::clamp(fov,10.f,125.f)*tau/720.f);
    }
    Point project(Point p) const {
        auto d=p-at;float z=dot(d,front);
        if(z<.1f)return {0,0,-1};
        return {.5f+dot(d,right)*scale*.5625f/z,.5f-dot(d,up)*scale/z,z};
    }
};
// The apparent edge lies on the cone of tangents from the camera, not on
// the equator. This also keeps the effect anchored when walking past it.
struct Outline {
    Point origin{},u{},v{};
    bool setup(Point eye,Point center,float r) {
        const auto d=eye-center;
        const float h=flat(d).size(),len=d.size();
        if(!d.finite()||h<.1f||r<=0||len<=r+.12f)return false;
        const auto normal=d*(1.f/len);
        const float t=r/len,k=r*std::sqrt(1.f-t*t);
        origin=center+normal*(r*t);
        u=Point{-d.y,d.x,0}*(k/h);
        v=cross(normal,u);
        return true;
    }
    Point at(float a)const{return origin+u*std::cos(a)+v*std::sin(a);}
};
struct Shot {
    Point offset{};
    float start=0,flight=0;
    Point drift{};
    float end() const {return start+flight;}
    Point position(Point ground,float t) const {
        const float u=std::clamp((t-start)/flight,0.f,1.f);
        return ground+drift*(1-u*(.7f+.3f*u));
    }
};
struct Rain {
    std::array<Shot,25> shots{};
    int count=0;
    uint32_t state=0;
    uint32_t next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
    float uniform(){return (next()>>8)/16777216.f;}
    void plan(uint32_t seed) {
        state=seed?seed:0xa001834fu;
        count=15+int(next()%11);
        // Equal-area distribution, independent of the positions of people and cars.
        for(int i=0;i<count;i++){
            const float a=uniform()*tau,r=radius(Spell::Apocalypsis)*std::sqrt(uniform());
            const float flight=.73f+.42f*uniform();
            const float start=2.f+6.8f*(i+uniform())/float(count);
            shots[i]={polar(a,r),start,flight,polar(uniform()*tau,2.f+6.f*uniform(),39+uniform()*15)};
        }
    }
};
struct Aim {
    enum Status { None, Valid, Obstructed, OutsideOnly, NoGround, TooFar };
    Point at{};
    Status status=None;
    bool water=false;
    bool valid()const{return status==Valid && at.finite();}
    const char* text()const{
        switch(status){
            case OutsideOnly:return "OUTSIDE ONLY";
            case TooFar:return "OUT OF RANGE";
            case Obstructed:return "BLOCKED";
            case NoGround:return "NO GROUND";
            default:return "";
        }
    }
};
// A sloped street or roof can move an oblique impact beyond the edge. Keep
// the original plan when possible, then try straight down at the same seed.
// Neither the retry nor the fallback changes the shot's time or seeks actors.
template<class Resolve>
inline Aim resolveShot(Shot& shot,Resolve resolve,int& tries) {
    Aim result{};
    const Point initial=shot.offset;
    for(tries=1;tries<=4;++tries){
        if(tries>1){
            shot.drift.x=shot.drift.y=0.f;
            shot.offset=initial*(tries==2?1.f:tries==3?.65f:.33f);
        }
        result=resolve(shot);
        if(result.valid())return result;
    }
    tries=4;
    return result;
}
}

