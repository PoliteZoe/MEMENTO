#pragma once
#include <algorithm>
#include <cmath>

namespace memento::lift {
struct Point {
    float x=0,y=0,z=0;
    Point operator+(Point b) const {return {x+b.x,y+b.y,z+b.z};}
    Point operator-(Point b) const {return {x-b.x,y-b.y,z-b.z};}
    Point operator*(float f) const {return {x*f,y*f,z*f};}
    float size() const {return std::sqrt(x*x+y*y+z*z);}
    bool finite() const {return std::isfinite(x)&&std::isfinite(y)&&std::isfinite(z);}
};
inline Point camera(float pitch,float yaw) {
    return {-std::sin(yaw)*std::cos(pitch),std::cos(yaw)*std::cos(pitch),std::sin(pitch)};
}
// Shoulder-local coordinates, right / forward / up. Keep a safe forward
// component while the torso catches up to the view, including a 180° pan.
inline Point armReach(float lateral,float vertical){
    const float x=std::clamp(.015f+.50f*lateral,-.15f,.22f);
    return {x,.51f-.40f*std::abs(x),std::clamp(.5f*vertical-.045f,-.18f,.15f)};
}
struct Load {
    float reach=5.25f,up=1.75f,speed=1.f,base=1.f,clearance=.47f,roof=0,halfWidth=0;
};
inline Load vehicle(Point size,float base,bool aircraft=false){
    if(!size.finite()||size.x<=.05f||size.y<=.1f||size.z<=.1f||size.size()>120.f||
       !std::isfinite(base))return {7.4f,2.35f,1.f,.7f};
    // The script ABI exposes the model box, not vehicle weight. Use size as a
    // proxy for inertia. A large model needs more space in front of the caster.
    float length=std::max(size.x,size.y);
    float volume=size.x*size.y*size.z;
    float scale=volume<5.5f?1.18f:volume<16.5f?1.f:volume<28.f?.87f:volume<58.f?.73f:.62f;
    if(aircraft)scale=length>14.f?.46f:.69f;
    return {std::clamp(length*.64f+4.9f+std::max(0.f,size.z-1.6f)*1.55f,6.f,24.f),
            std::clamp(base+1.46f,2.06f,5.75f),scale,std::clamp(base,.23f,4.2f),
            std::clamp(.5f*length+.12f,.65f,15.f),std::clamp(size.z-base,.25f,7.f),
            .5f*std::min(size.x,size.y)};
}
// Project a long vehicle on the sight line. A broadside bus only needs room
// for its width along this axis. Keep the full length for unknown headings.
inline float extent(Load load,Point ray,Point heading){
    float norm=std::hypot(ray.x,ray.y)*std::hypot(heading.x,heading.y);
    if(load.clearance<3.f || !load.halfWidth || !std::isfinite(norm) || norm<.05f)return load.clearance;
    const float along=std::abs(ray.x*heading.x+ray.y*heading.y)/norm;
    const float across=std::abs(ray.x*heading.y-ray.y*heading.x)/norm;
    return .12f+along*(load.clearance-.12f)+across*load.halfWidth;
}
// Shorten the tether when looking through cover. A model must fit between
// the caster and the obstruction, or stay on its last safe side of the wall.
inline bool shorten(Point eye,Point& anchor,float hitDistance,float radius) {
    const Point line=anchor-eye;
    const float span=line.size(),free=hitDistance-radius;
    if(!std::isfinite(span)||!std::isfinite(free)||span<.05f||radius<0||free<radius+1.f)return false;
    anchor=eye+line*std::min(1.f,free/span);
    return true;
}
inline Point anchor(Point me,Point cam,Point forward,Load load,float fov=50.f) {
    float dist=load.reach;
    Point goal = cam+forward*((me-cam).size()+dist);
    goal.z=std::clamp(goal.z+1.35f,me.z+load.up,me.z+6.f);
    if(load.roof>0 && std::isfinite(fov)){
        float side=std::hypot(goal.x-me.x,goal.y-me.y);
        if(side<load.clearance+1.6f) {
            const float length=std::hypot(forward.x,forward.y);
            if(length>.001f){
                const float push=(load.clearance+1.6f)/length;
                goal.x=me.x+forward.x*push;
                goal.y=me.y+forward.y*push;
            }
        }
        // Keep the roof of a tall vehicle below the top edge of the frame,
        // allowing for the near end facing the camera. Never push it into the road.
        const float h=std::hypot(goal.x-cam.x,goal.y-cam.y);
        const float angle=std::asin(std::clamp(forward.z,-1.f,1.f));
        const float half=std::clamp(fov,20.f,100.f)*.00872664626f;
        const float slope=std::tan(std::clamp(angle+std::atan(.82f*std::tan(half)),-1.3f,1.3f));
        const float top=cam.z+slope*std::max(1.f,h-load.clearance*.9f)-load.roof;
        goal.z=std::max(me.z+load.base+.64f,std::min(top,goal.z));
    }
    return goal;
}
inline Point anchor(Point me,Point cam,Point forward,bool car) {
    return anchor(me,cam,forward,car?Load{7.4f,2.35f,1.f,.7f}:Load{});
}
struct Spring {
    Point at{},v{};
    // Closed-form critical damping. Same convergence at 30 and 60 Hz.
    Point follow(Point goal, float seconds, bool car) {
        float w=car ? 5.2f:7.8f;
        const Point err=at-goal;
        const Point j=v+err*w;
        const float k=std::exp(-w*seconds);
        at=goal+(err+j*seconds)*k;
        v=(v-j*(seconds*w))*k;
        return at;
    }
};
inline Point launch(Point forward,float seconds,bool car,float scale=1.f) {
    const float energy=std::clamp(seconds,0.f,1.f);
    const float gain=1.f+.5f*std::clamp(seconds-1.f,0.f,4.f);
    const float speed=((car?7.f:10.f)+(car?19.f:26.f)*energy)*std::clamp(scale,.4f,1.58f);
    return (forward*speed+Point{0,0,(car?2.2f:3.2f)+energy*energy*(car?1.2f:2.f)})*(.70f*gain);
}
struct Charge {
    int left=5;
    float cooldown=0;
    bool commit() {
        if(left<=0 || cooldown>0) return false;
        --left;cooldown=10;return true;
    }
    void advance(float realSeconds) {
        if(realSeconds>0 && realSeconds<=.32f)
            cooldown=std::max(0.f,cooldown-realSeconds);
    }
};
}
