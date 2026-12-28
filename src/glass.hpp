#pragma once
#include "area.hpp"
#include <cstdint>
#include <algorithm>
#include <cmath>

namespace memento::area::glass {
inline float unit(float x){return x<0?0:x>1?1:x;}
inline float ease(float x){x=unit(x);return x*x*(3-2*x);}
inline float bell(float v){const float d=unit(1-v*v);return d*d;}
// Coverage of the caster, computed in camera space. The end points and
// thickness follow the live skeleton at both chase-camera distances.
inline float passage(float x,float y,Point a,Point b,float radius,float focal){
    if(a.z<.16f||b.z<.16f)return 1;
    const Point u{(x-a.x)*1.777778f,y-a.y,0},v{(b.x-a.x)*1.777778f,b.y-a.y,0};
    const float t=unit(dot(u,v)/std::max(.000001f,dot(v,v)));
    const auto offset=u-v*t;
    const float r=radius*focal/(a.z+(b.z-a.z)*t);
    return ease((dot(offset,offset)/(r*r)-.68f)*1.20f);
}
struct Sheet {
    Point origin{},front{},right{},up{},hero{};
    float radius=15.f,distance=0,invFocus=1,opacity=1,interior=0;
    float phase=0,clock=0,breath=0,playerTint=0;
    bool inner=false;
    Sheet(const Projection& cam,Point center,Point player,float elapsed,float size=15.f) {
        origin=cam.at-center;
        front=cam.front;right=cam.right;up=cam.up;
        hero=cam.project(player+Point{0,0,.03f});
        invFocus=1.f/cam.scale;
        distance=origin.size();radius=size;
        inner=distance<size;
        opacity=ease(elapsed*3.4f)*ease((10.f-elapsed)*2.6f);
        interior=ease((size+3.5f-distance)*.29f);
        // A chase camera can lag several metres behind the slowed character.
        // Keep refraction on the sphere and fade the tint over the first metre.
        playerTint=ease((size+.18f-(player-center).size())*.90f);
        clock=elapsed;
        phase=elapsed-std::floor(elapsed);
        breath=.5f+.5f*std::cos(elapsed*tau*.5f);
    }
    Point direction(float x,float y) const {
        return front+right*((x-.5f)*(1.7777778f*invFocus))+up*((.5f-y)*invFocus);
    }
    // Compute both intersections of the camera ray with the sphere.
    // These are view depths. A glancing ray has a short chord.
    struct Hit {
        float nearZ=0,farZ=0,chord=0;
        bool valid()const{return farZ>.08f;}
    };
    Hit surface(Point ray) const {
        const float k=1.f/dot(ray,ray);
        const float axis=-dot(ray,origin)*k;
        const float inside=(radius*radius-dot(origin,origin))*k+axis*axis;
        if(inside<=0)return {};
        const float delta=std::sqrt(inside);
        return {axis-delta,axis+delta,delta/(radius*std::sqrt(k))};
    }
    // A soft ellipse leaves the caster in front of the glass.
    float caster(float x,float y,float z)const {
        if(hero.z<.25f || z<hero.z+.25f)return 1;
        float px=(x-hero.x)*hero.z*invFocus*4.05f;
        float py=(y-hero.y)*hero.z*invFocus*1.03f;
        return ease((px*px+py*py-.55f)*1.6f);
    }
    static uint32_t colour(float r,float g,float b,float a){
        int v=int(255*unit(a)+.5f);
        return (uint32_t(v)<<24)|(uint32_t(unit(r)*v)<<16)|(uint32_t(unit(g)*v)<<8)|uint32_t(unit(b)*v);
    }
    uint32_t floor(float x,float y,bool time,float visible=1.f)const{
        const auto v=direction(x,y);
        if(std::abs(v.z)<.0001f)return 0;
        const float depth=-origin.z/v.z;
        if(depth<.12f || depth>distance+radius+1.f)return 0;
        const auto p=origin+v*depth;
        const float r2=dot(p,p)/(radius*radius);
        if(r2>=1.f)return 0;
        const float r=std::sqrt(r2);
        const float core=bell(r*(time?6.f:9.f));
        const float rim=bell((r-.966f)*26.f);
        const float fade=ease(depth*.36f)*ease((1.f-r)*70.f);
        const float opacity=fade*visible*((time?.145f:.255f)+.10f*r2+.23f*rim+.31f*core);
        return time ? colour(.14f+.53f*rim,.61f+.26f*rim,1.f,opacity)
                    : colour(.96f,.035f+.15f*rim,.065f+.04f*rim,opacity);
    }
    uint32_t shade(float x,float y,float cover) const {
        if(cover<=0 || opacity<=0)return 0;
        const auto ray=direction(x,y);
        const auto hit=surface(ray);
        if(!hit.valid())return 0;
        // Shade each surface at its true intersection. Interpolating the
        // depths makes the floor reflection slide through the sphere.
        const float d=std::max(hit.nearZ,0.f);
        const Point p=origin+ray*d;
        const Point back=origin+ray*hit.farZ;
        const float above=ease((p.z+1.1f)*.84f);
        const float extent=1.f-interior;
        const float tangent=1.f-hit.chord;
        const float rim=unit(tangent*tangent*tangent);
        const float highlight=rim*rim;
        const float gleam=highlight*highlight;
        const float sx=(x-.5f)*2,sy=(y-.5f)*2;
        const float edges=unit((sx*sx+sy*sy)*.72f);
        const float inTint=playerTint*(.053f+edges*edges*(.185f+.024f*breath));
        const float level=unit(p.z/radius);
        const float drift=.5f+.5f*std::sin(p.x*.44f+p.y*.27f+p.z*.34f+clock*.78f);
        const float dust=unit(.33f+level*.38f+.25f*drift+.04f*breath);
        // Wide graduated blue-black edge, thin silver caustic and a
        // second, fainter reflection shifted slightly towards the centre.
        const float silver=(highlight*.70f+gleam*.28f+bell((hit.chord-.225f)*23.f)*.25f)*extent*dust;
        const float band=bell((hit.chord-.38f)*3.45f);
        const float root=bell(p.z*.91f);
        const float cut=bell((p.z-.08f)*2.1f);
        const float beat=bell((level-phase*1.1f)*7.f)*(1.f-phase)*.054f;
        const float flash=bell((clock-.20f)*3.7f)+bell((clock-9.78f)*4.3f);
        const float sheen=above*(.079f+rim*.33f+band*.109f+beat+.04f*drift)*extent;
        // The gentle waves follow the far hemisphere in world space. A
        // shallow view along the inside wall catches more scattered light.
        const float altitude=unit(back.z/radius);
        const float flow=.5f+.5f*std::sin(back.x*.43f+back.y*.28f+back.z*.33f+clock*.61f);
        const float arc=bell((altitude-.17f-.14f*flow)*5.f);
        const float refraction=bell((altitude-.145f-.14f*flow)*22.f);
        const float horizon=bell((altitude-.04f)*9.f);
        const float wall=ease((back.z+1.15f)*.81f)*(.18f+.3f*ease((radius+8.f-distance)*.18f)+.52f*interior);
        const float frost=wall*(.064f+.13f*altitude+.085f*flow+.10f*arc+.23f*rim);
        const float density=inTint+sheen+frost+above*(extent*.105f*root+.07f*flash);
        const float pearl=above*silver+extent*(cut*.24f+root*.048f)+flash*.08f*above+
                         wall*(arc*flow*.14f+.10f*refraction+.105f*horizon+.30f*highlight);
        const float soft=(inner?1.f:ease(hit.chord*7.5f))*ease(hit.farZ*1.5f);
        const float casterWeight=std::min(caster(x,y,d),1.f-wall*(1.f-caster(x,y,hit.farZ)));
        const float alpha=unit(density+pearl)*opacity*cover*casterWeight*soft;
        const float t=unit(pearl*2.35f);
        return colour(.05f+t*.97f+.11f*drift*rim,
                      .145f+.15f*rim+.82f*t,
                      .27f+.2f*rim+.85f*t,alpha);
    }
};
}
