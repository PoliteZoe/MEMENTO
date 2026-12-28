#include "src/selection.hpp"
#include <cassert>
#include <cstdio>
using namespace memento;
constexpr Supply full{{0,5,1,2}};
struct Steps {
    Selection ui;
    Sample pad{};
    Supply bag=full;
    int releases=0;
    explicit Steps(unsigned dt=16) { pad.dt=dt;pad.fists=true; }
    void tick(int n=1) {
        while(n-->0) {
            ui.sample(pad,bag);
            if(ui.phase==Phase::Complete) ++releases;
        }
    }
    void open(bool point=true) {
        pad.lb=true;pad.slowed=true;
        pad.x=point?32500:0;
        tick(1+260/pad.dt);
    }
    void next() { pad.rt=255;tick(8);pad.rt=0;tick(2); }
    void back() { pad.lt=255;tick(8);pad.lt=0;tick(2); }
    void close() { pad.lb=false;pad.slowed=false;pad.x=0;tick(); }
};
int main() {
    assert(wheelClock(.0034f,true,false,true) && wheelClock(.0017f,true,false,true));
    for(auto time:{.00666f,.0077f,.01667f,.033f,0.f,-.3f})assert(!wheelClock(time,true,false,true));
    assert(!wheelClock(.0033f,false,false,true));
    assert(!wheelClock(.0033f,true,true,true));
    assert(!wheelClock(.0033f,true,false,false));
    int loops=0;
    for(unsigned dt:{16u,17u,33u,34u,50u}) {
        for(unsigned mask=0;mask<8;++mask) {
            Steps s(dt);
            for(int i=1;i<=3;++i) if(!(mask&(1u<<(i-1)))) s.bag.count[i]=0;
            s.open(false);
            assert(s.ui.visible==(mask!=0));
            int position=1;
            for(int i=1;i<=3;++i) if(mask&(1u<<(i-1))) {
                s.next();
                assert(s.ui.aim==Spell(i));
                assert(s.bag.position(s.ui.aim)==++position);
            }
            assert(position==s.bag.total());
            s.next();
            assert(s.ui.aim==Spell::Fists);
            for(int i=3;i>=1;--i) if(mask&(1u<<(i-1))) {
                s.back();assert(s.ui.aim==Spell(i));
            }
            s.back();s.close();s.tick();
            assert(!s.ui.blocks() && s.ui.equipped==Spell::Fists);
            ++loops;
        }
        for (int n=1;n<=3;n++) {
            Steps s(dt);s.open();
            for(int i=1;i<n;i++) s.next();
            s.pad.rt=255;s.tick(6);s.close();s.tick(55);
            assert(s.ui.phase==Phase::WaitRelease && s.ui.blocks() && s.ui.equipped==Spell(n));
            s.pad.rt=0;s.tick();s.pad.rt=200;s.tick();
            assert(s.ui.phase==Phase::WaitRelease);
            s.pad.rt=0;s.tick(2);assert(s.ui.phase==Phase::Ready);
            s.pad.rt=100;s.tick(3);assert(s.ui.phase==Phase::Held);
            s.pad.cancel=true;s.tick();
            s.pad.rt=0;s.tick(4);
            assert(s.releases==(n==1 ? 1:0)); // B cancels only the area spells
            s.pad.cancel=false;
            s.pad.rt=210;s.tick(30);s.pad.rt=0;s.tick(12);
            assert(s.releases==(n==1 ? 2:1));
            s.bag.count[n]=0;s.tick();
            assert(s.ui.equipped==Spell::Fists && !s.ui.blocks());
        }
        Steps tap(dt);tap.pad.lb=true;tap.tick(1);tap.close();
        assert(!tap.ui.blocks()&&!tap.ui.visible);
        Steps normal(dt);normal.pad.lb=true;normal.pad.x=32000;normal.tick(90);
        normal.next();normal.close();assert(!normal.ui.blocks());
        Steps gun(dt);gun.pad.fists=false;gun.open(false);gun.next();assert(!gun.ui.visible);
        gun.open();gun.next();gun.close();gun.tick(35);assert(!gun.ui.blocks());
        Steps moved(dt);moved.open();moved.next();moved.pad.y=30000;moved.tick();moved.close();
        assert(!moved.ui.blocks());
        Steps tab(dt);tab.open();tab.next();tab.pad.tab=true;tab.tick();tab.pad.tab=false;
        tab.next();tab.close();assert(!tab.ui.blocks());
        Steps both(dt);both.open();both.pad.rt=220;both.pad.lt=220;both.tick(8);
        assert(both.ui.aim==Spell::Fists);
        Steps wrap(dt);wrap.open();wrap.back();wrap.pad.rt=255;wrap.tick();wrap.close();
        assert(wrap.ui.blocks() && wrap.ui.equipped==Spell::Fists);
        wrap.pad.rt=0;wrap.tick();assert(!wrap.ui.blocks());
        Steps switchOut(dt);switchOut.open();switchOut.next();switchOut.close();switchOut.tick(3);
        switchOut.pad.fists=false;switchOut.tick();assert(!switchOut.ui.blocks());
        Steps spent(dt);spent.open();spent.next();spent.close();spent.tick(3);
        spent.pad.rt=255;spent.tick();spent.bag.count[1]=0;spent.tick();
        assert(spent.ui.blocks() && spent.ui.equipped==Spell::Fists);
        spent.pad.rt=0;spent.tick();assert(!spent.ui.blocks() && spent.releases==0);
        Steps unplug(dt);unplug.open();unplug.next();unplug.close();unplug.tick(3);
        unplug.pad.rt=255;unplug.tick();unplug.ui={};unplug.tick();unplug.pad.rt=0;unplug.tick();
        assert(!unplug.ui.blocks() && unplug.releases==0);
    }
    std::printf("PASS: %d stock/timing combinations, RT guard, cancellations, interruptions\n",loops);
}

