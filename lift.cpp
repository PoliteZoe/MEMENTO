#include "src/lift.hpp"
#include <cassert>
#include <cstdio>
using namespace memento::lift;
int main() {
    const Point cam=camera(0,0);
    assert(cam.x==0 && cam.y==1 && cam.z==0);
    assert(std::abs(camera(0,1.570796327f).x+1)<.00001f);
    Point last{};
    for (bool car:{false,true}) {
        Point goal=anchor({0,0,1},{0,-2,2},cam,car);
        assert(goal.finite() && goal.z>2.5f);
        for(int hz:{30,60,120}) {
            Spring s{{0,22,1},{}};
            float dist=(s.at-goal).size();
            for(int i=0;i<hz;i++) {
                s.follow(goal,1.f/hz,car);
                float next=(s.at-goal).size();
                assert(s.at.finite() && next<=dist+.0001f);
                dist=next;
            }
            if(hz==30) last=s.at;
            else assert((s.at-last).size()<.001f);
        }
        const Point former{0,car?26.f:36.f,car?3.4f:5.2f};
        assert((launch(cam,1,car)-former*.70f).size()<.001f);
        assert((launch(cam,5,car)-former*2.10f).size()<.001f);
        for(float t:{0.f,.25f,1.f,2.5f,4.7f,5.f}){
            for(float mass:{.62f,.87f,1.f,1.18f}){
                const float f=std::min(t,1.f);
                const float k=1.f+std::max(t-1.f,0.f)*.5f;
                Point v=camera(.25f,.76f);
                Point original=v*(((car?7.f:10.f)+f*(car?19.f:26.f))*mass)
                    +Point{0,0,(car?2.2f:3.2f)+(car?1.2f:2.f)*f*f};
                assert((launch(v,t,car,mass)-original*(k*.70f)).size()<.001f);
            }
        }
        float speed=0;
        for(int i=0;i<=500;++i){
            float next=launch(cam,i*.01f,car).size();
            assert(next>speed);
            speed=next;
        }
        assert(launch(cam,8,car).size()==launch(cam,5,car).size());
    }
    assert(launch(cam,3,false).size()>launch(cam,3,true).size());
    for(float side:{-1.f,-.75f,0.f,.75f,1.f}){
        const auto reach=armReach(side,.6f);
        assert(reach.finite() && reach.y>.38f && reach.size()<=.59f);
        assert(reach.x>=-.16f && reach.x<=.23f);
    }
    assert(armReach(-1,0).x<0 && armReach(1,0).x>.15f);
    const auto bike=vehicle({.9f,2.2f,1.4f},.6f);
    const auto coupe=vehicle({1.96f,4.3f,1.36f},.49f);
    const auto suv=vehicle({2.1f,5.f,1.87f},.87f);
    const auto coach=vehicle({3.4f,11.6f,3.54f},1.90f);
    const auto plane=vehicle({20,25,6},2.4f,true);
    assert(bike.speed>coupe.speed && coupe.speed>suv.speed && suv.speed>coach.speed);
    assert(plane.speed<coach.speed && coach.up>suv.up && coach.reach>coupe.reach);
    assert(launch(cam,4,true,coach.speed).size()<launch(cam,4,true,coupe.speed).size());
    assert(vehicle({0,0,0},0).speed==1);
    Point anchorAt{3,4,0};
    assert(shorten({},anchorAt,4,.5f) && std::abs(anchorAt.size()-3.5f)<.001f);
    assert(!shorten({},anchorAt,3,suv.clearance));
    assert(!shorten({},anchorAt,NAN,.5f));
    assert(!shorten({},anchorAt,0,1));
    assert(shorten({},anchorAt,7,.5f) && std::abs(anchorAt.size()-3.5f)<.001f);
    assert(shorten({1,1,1},anchorAt,6,.47f));
    assert(coach.clearance>suv.clearance&&suv.clearance>bike.clearance);
    auto bus=vehicle({3.28f,12.84f,3.35f},.95f);
    Point stop{0,16,0};
    assert(!shorten({},stop,8,extent(bus,cam,cam)));
    assert(shorten({},stop,8,extent(bus,cam,{1,0,0})));
    assert(stop.y>6.f && stop.y<6.3f);
    assert(extent(bus,cam,{})==bus.clearance);
    assert(extent(bus,cam,{0,-1,0})==bus.clearance);
    auto truck=vehicle({3.04f,8.71f,3.26f},1.27f);
    for(auto car:{truck,suv,coach,plane,bike,coupe}){
        for(int pitch=-68;pitch<70;pitch+=2){
            Point eye{0,-2.8f,.64f},v=camera(pitch*.01f,0.f);
            auto a=anchor({},eye,v,car,49.5f);
            assert(a.finite() && a.z>=car.base+.63f && a.z<=6.f);
            assert(std::hypot(a.x,a.y)>=car.clearance+1.59f);
        }
    }
    Point eye{0,-2.8f,.64f};
    auto held=anchor({},eye,camera(-.06f,0),truck,49.5f);
    assert(held.z+truck.roof-eye.z<.314f*(held.y-eye.y-truck.clearance*.9f));
    Charge bag;
    for(int i=0;i<5;i++){
        assert(bag.commit());
        assert(!bag.commit() && bag.left==4-i);
        bag.advance(12); // pause
        assert(bag.cooldown==10);
        for(int j=0;j<39;j++) bag.advance(.25f);
        assert(!bag.commit());
        bag.advance(.25f);
    }
    assert(!bag.commit() && bag.left==0);
    std::puts("PASS: lift convergence 30/60/120, aim, throw, 5 charges and 10 s cooldown");
}

