#include "src/pace.hpp"
#include <cassert>
#include <cstdio>

int main(){
    using namespace memento::pace;
    const std::array<double,8> stock={.45,1.36,2,3.85,1.30,2,3.84,4.54};
    auto values=stock;
    int miss=-1;
    auto read=[&](int i,double& value){value=values[i];return true;};
    auto write=[&](int i,double value){if(i==miss)return false;values[i]=value;return true;};
    Bands b;
    for(int tick=0;tick<1200;tick++){
        if(tick==105)values[3]=stock[3];
        assert(b.apply(read,write));
        for(int i=0;i<8;i++)assert(std::abs(values[i]-stock[i]*.30)<.000001);
    }
    assert(b.release(read,write) && values==stock);
    for(int fail=0;fail<8;fail++){
        miss=fail;
        assert(!b.apply(read,write)&&values==stock&&!b.owned);
    }
    miss=-1;
    assert(b.apply(read,write));
    values[2]=4;
    assert(b.apply(read,write) && values[2]==double(1.2f));
    values[4]=1.7;
    assert(b.release(read,write) && values[2]==4 && values[4]==1.7);
    for(auto& v:values)v=float(v);
    values[7]=1.4f;
    const auto source=values;
    auto floatWrite=[&](int i,double v){values[i]=float(v);return true;};
    for(int tick=0;tick<1200;tick++){
        assert(b.apply(read,floatWrite));
        for(int i=0;i<8;i++)assert(values[i]==float(source[i]*.3));
    }
    assert(b.release(read,floatWrite) && values==source);
    for(int fps:{30,60,120}) {
        Road car;
        float dt=1.f/fps;
        assert(std::abs(car.target(14,dt)-4.2f)<.00001f);
        for(int tick=0;tick<4*fps;tick++){
            float v=car.last+dt*4;
            assert(car.target(v,dt)<=v);
        }
        assert(car.last>=4.19f && car.last<4.34f);
        const float coast=car.last;
        car.coast(.09f);
        assert(car.target(coast,dt)==coast);
        assert(std::abs(car.target(3.2f,dt)-3.2f)<.00001f);
        assert(car.target(.05f,dt)==.05f && !car.started);
        assert(car.target(.5f,dt)==.15f);
        car.coast(.41f);
        assert(!car.started);
    }
    std::puts("PASS: 8 local speed bands, 1200 ticks, replacement, rollback, braking and interrupted contact");
}

