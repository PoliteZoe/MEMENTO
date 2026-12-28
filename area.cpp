#include "src/area.hpp"
#include "src/glass.hpp"
#include <cassert>
#include <cstdio>
using namespace memento;
using namespace memento::area;
int main() {
    Point origin{100,30,3};
    assert(glass::passage(.43f,.40f,{.43f,.2f,3},{.43f,.55f,3},.19f,1)==0);
    assert(glass::passage(.72f,.40f,{.43f,.2f,3},{.43f,.55f,3},.19f,1)==1);
    assert(glass::passage(.43f,.40f,{.43f,.4f,3},{.43f,.4f,3},.19f,1)==0);
    {
        Projection view{origin,{0,0,0},55};
        const auto me=origin+Point{-.45f,3,0};
        const auto outer=glass::Sheet(view,origin+view.front*25,me,2);
        const auto middle=outer.surface(outer.direction(.5f,.5f));
        assert(middle.valid() && std::abs(middle.nearZ-10)<.0001f && std::abs(middle.farZ-40)<.0001f);
        assert(!outer.inner && !outer.surface(view.front*(-1.f)).valid());
        assert(outer.caster(outer.hero.x,outer.hero.y,middle.nearZ)==0);
        const auto inner=glass::Sheet(view,origin+view.front*5,me,5);
        assert(inner.inner && inner.surface(inner.direction(.5f,.5f)).nearZ<0);
        for(float distance:{0.f,12.f,14.95f,15.f,15.05f,16.f,18.f,25.f}){
            // The upper wall has area, even on the frame the camera crosses.
            glass::Sheet moving(view,origin+view.front*distance-Point{0,0,1.8f},me,4);
            int filled=0;
            for(int j=1;j<=7;++j)for(int i=1;i<=9;++i)
                filled+=(moving.shade(i*.1f,j*.05f,1)>>24)>13;
            assert(filled>28);
        }
        // Aiming projects onto the ground. Even a hidden centre should
        // remain readable. The sky and ground beyond the circle stay clear.
        for(bool clock:{false,true}){
            float r=radius(clock?Spell::Tempus:Spell::Apocalypsis);
            Point c=origin+view.front*35-Point{0,0,2};
            glass::Sheet area(view,c,c,1,r);
            auto check=[&](Point point){
                auto p=view.project(point);return area.floor(p.x,p.y,clock);
            };
            const auto ink=check(c);
            assert(area.floor(view.project(c).x,view.project(c).y,clock,0)==0);
            assert((ink>>24)>55 && (ink>>24)<225);
            assert(check(c+view.right*(r*.75f))!=0);
            assert(!check(c+view.right*(r+1.f)) && !area.floor(.5f,.08f,clock));
            assert(clock?((ink&255)>((ink>>16)&255)):((ink&255)<((ink>>16)&255)));
        }
        // The camera is still 2 m outside when the player crosses on foot.
        // The sphere stays in world space but the cool edge should follow the player.
        const auto center=origin+view.front*17;
        const auto outside=glass::Sheet(view,center,origin+view.front,4);
        const auto crossed=glass::Sheet(view,center,origin+view.front*3,4);
        const auto faded=glass::Sheet(view,center,origin+view.front*3,10);
        assert(!crossed.inner && !outside.inner && crossed.distance==outside.distance);
        assert((crossed.shade(.03f,.03f,1)>>24)>(outside.shade(.03f,.03f,1)>>24)+24);
        assert(faded.shade(.03f,.03f,1)==0 && crossed.shade(.03f,.03f,0)==0);
        for(int i=0;i<100;i++)for(int j=0;j<100;j++){
            float x=i*.01f,y=j*.01f;
            auto c=outer.shade(x,y,1);
            assert((c>>24)>=((c>>16)&255) && (c>>24)>=((c>>8)&255) && (c>>24)>=(c&255));
            assert(outer.shade(x,y,0)==0);
        }
    }
    for(float x:{-.7f,0.f,.2f})for(float y:{-2.f,-1.f,0.f,1.f,3.f}){
        Projection view{origin,{x,0,y},60};
        auto p=view.project(origin+view.front*12);
        assert(std::abs(p.x-.5f)<.00001f && std::abs(p.y-.5f)<.00001f && p.z>0);
        assert(view.project(origin-view.front*4).z<0);
        assert(view.project(origin+view.front*16+view.right*3).x>.5f);
        assert(view.project(origin+view.front*16+view.up*3).y<.5f);
    }
    assert(inside(origin+Point{15,0,0},origin,15));
    assert(!inside(origin+Point{15.01f,0,0},origin,15));
    assert(!inside(origin+Point{0,0,16},origin,15));
    assert(!inside({NAN,0,0},origin,25));
    Outline skyline;
    assert(!skyline.setup(origin,origin,15));
    assert(!skyline.setup(origin+Point{15,0,0},origin,15));
    assert(!skyline.setup(origin+Point{21,NAN,0},origin,15));
    for(Point eye:{Point{117,29,6},Point{0,30,31},Point{90,6,6},Point{115.3f,30,4}}){
        assert(skyline.setup(eye,origin,15));
        for(int i=0;i<96;i++){
            auto p=skyline.at(float(i)*tau/96.f);
            assert(std::abs((p-origin).size()-15.f)<.001f);
            assert(std::abs(dot(p-eye,p-origin))<.003f);
        }
    }
    assert(reach(Spell::Tempus)==25 && reach(Spell::Apocalypsis)==50);
    static_assert(radius(Spell::Apocalypsis)==12.5f && radius(Spell::Tempus)==15.f); unsigned seen=0,total=0,inner=0,edge=0;
    for(unsigned seed=1;seed<=10000;seed++){
        Rain r;r.plan(seed);
        assert(r.count>=15 && r.count<=25);
        seen|=1u<<(r.count-15);
        for(int i=0;i<r.count;i++){
            const auto& q=r.shots[i];
            assert(q.start>=2 && q.end()<10);
            assert(i==0 || q.start>=r.shots[i-1].start);
            assert(q.offset.size()<=12.5001f); inner+=q.offset.size()<6.25f;edge+=q.offset.size()>12.45f;
            auto first=q.position(origin,q.start);
            auto last=q.position(origin,q.end());
            assert(first.z>=41.9f && (last-origin).size()<.0002f);
            assert(q.position(origin,q.start+.2f).z<first.z);
            total++;
        }
    }
    assert(seen==2047 && edge>0 && inner>total*.24 && inner<total*.26);
    for(int k=1;k<=5;k++){
        Shot test{{12.45f,0,0},2.1f,.82f,{4,2,40}};
        int calls=0,n=0;
        auto hit=resolveShot(test,[&](const Shot& s){
            ++calls;
            assert((calls==1)==(s.drift.x==4.f));
            assert(s.drift.z==40.f && s.offset.size()<=12.5f);
            return Aim{s.offset,calls==k?Aim::Valid:Aim::TooFar};
        },n);
        assert(hit.valid()==(k<5) && calls==std::min(k,4) && n==calls);
        assert(test.start==2.1f && test.flight==.82f);
    }
    std::printf("PASS: projection, 15m boundary, 25/50m range, 10000 storms, %u impacts, all counts 15-25, within 12.5m and 2-10s\n",total);
}


