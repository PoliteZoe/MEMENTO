#pragma once
#include "input.hpp"
#include <array>
#include <cstdint>

namespace memento {
enum class Spell : int { Fists, Manus, Apocalypsis, Tempus, Oleum, Furor };
inline constexpr int index(Spell s) { return static_cast<int>(s); }
inline constexpr const char* names[] = {"FISTS", "MANUS", "APOCALYPSIS", "TEMPUS", "OLEUM", "FUROR"};
struct Supply {
    std::array<int,6> count{0,1,0,0};
    bool has(Spell s) const { return s == Spell::Fists || count[index(s)] > 0; }
    int total() const {
        int n = 1;
        for (int i=1;i<=5;++i) n += (count[i]>0);
        return n;
    }
    int position(Spell s) const {
        int n = 1;
        for (int i=1;i<=index(s);++i) n += (count[i]>0);
        return n;
    }
    Spell cycle(Spell s, int dir) const {
        int n=index(s);
        for(int i=0;i<6;i++) {
            n=(n+dir+6)%6;
            if (has(Spell(n))) return Spell(n);
        }
        return Spell::Fists;
    }
};

struct Sample {
    bool lb=false, cancel=false, tab=false, slowed=false, fists=false;
    int x=0, y=0, lt=0, rt=0;
    unsigned dt=16;
};
inline bool wheelClock(float frame,bool gameplay,bool cinematic,bool lit) {
    // At 30/60 FPS the weapon wheel yielded 3.33/1.67 ms. The post-hospital
    // camera reached 6.67 ms and must not unlock an otherwise hidden wheel.
    return gameplay && lit && !cinematic && frame>0.f && frame<.0058f;
}

// Selection never grants, removes or equips a weapon. The game still owns its wheel.
struct Selection {
    Spell aim=Spell::Fists, equipped=Spell::Fists;
    Trigger left{}, right{};
    Phase phase=Phase::Idle;
    bool inWheel=false, locked=false, sector=false, visible=false;
    bool triggerInWheel=false, guard=false;
    unsigned elapsed=0, releaseWait=0, neutral=0, evidence=0;
    bool blocks() const {
        return guard || equipped!=Spell::Fists || (visible && aim!=Spell::Fists);
    }
    void clearCast() {
        equipped=Spell::Fists;
        phase=Phase::Idle;
        neutral=releaseWait=0;
    }
    void sample(const Sample& p, const Supply& stock) {
        const bool l=left.update(p.lt), r=right.update(p.rt);
        if (p.rt<=24) guard=false;
        if (p.lb) {
            if (!inWheel) {
                aim=equipped;
                inWheel=true;
                clearCast();
                elapsed=evidence=0;
                locked=visible=triggerInWheel=false;
                // With empty hands the game opens on the fists even with a centred stick.
                sector=p.fists;
            }
            elapsed+=p.dt;
            if(p.cancel || p.tab) locked=true; // back or RB switches to the items page
            const int ay=p.y<0 ? -p.y : p.y;
            if (p.x>14500 && ay*100 < p.x*40) sector=true;
            else if (p.x<-9500 || p.x>9500 || ay>9500) {
                sector=false;
                aim=Spell::Fists;
            }
            evidence=p.slowed ? evidence+1 : 0;
            visible=!locked && elapsed>=135 && evidence>=2 && sector && stock.total()>1;
            if (!stock.has(aim)) aim=Spell::Fists;
            if (visible && p.rt>=96) triggerInWheel=true;
            if (visible && l!=r && !(left.down && right.down))
                aim=stock.cycle(aim,r ? 1 : -1);
            return;
        }
        if (inWheel) {
            inWheel=false;
            guard=triggerInWheel && p.rt>24;
            if (visible && !p.cancel && !p.tab && aim!=Spell::Fists && stock.has(aim)) {
                equipped=aim;
                phase=Phase::WaitRelease;
            }
            aim=Spell::Fists;
            visible=false;
            return;
        }
        if (equipped==Spell::Fists) return;
        if (!stock.has(equipped)) { guard=p.rt>24; clearCast(); return; }
        if (phase==Phase::WaitRelease) {
            releaseWait+=p.dt;
            if (!p.fists && releaseWait>=450) { guard=p.rt>24; clearCast(); return; }
            neutral=(p.fists && !p.slowed && p.rt<=24) ? neutral+1 : 0;
            if (neutral>=2) phase=Phase::Ready;
        } else if (!p.fists || p.slowed) {
            guard=p.rt>24;
            clearCast();
        } else if (phase==Phase::Ready && r) {
            if(p.cancel && equipped!=Spell::Manus) {
                phase=Phase::WaitRelease;
                neutral=releaseWait=0;
            } else phase=Phase::Held;
        } else if (phase==Phase::Held && p.cancel && equipped!=Spell::Manus) {
            phase=Phase::WaitRelease;
            neutral=releaseWait=0;
        } else if (phase==Phase::Held && !right.down) {
            phase=Phase::Complete;
        } else if (phase==Phase::Complete) {
            phase=Phase::Ready;
        }
    }
};
}
