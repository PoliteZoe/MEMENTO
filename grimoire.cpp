#include "src/grimoire.hpp"
#include <cassert>
#include <cstdio>
using namespace memento;
int main() {
    assert(afterCast(7.5f,Spell::Manus)==7.25f);
    assert(afterCast(-99.75f,Spell::Tempus)==-100.f);
    assert(afterCast(-100.f,Spell::Apocalypsis)==-100.f);
    assert(afterCast(-70.f,Spell::Apocalypsis)==-71.f);
    assert(afterCast(11.f,Spell::Tempus)==11.f);
    assert(afterCast(0,Spell::Fists)==0.f);
    Ledger l;
    assert(!l.spend(Spell::Manus));
    l.active=0;
    auto& j=l.book[0];
    assert(j.open() && !j.open() && j.supply.count[1]==1 && !l.book[1].gift);
    assert(l.spend(Spell::Manus) && !l.can(Spell::Manus) && j.debt==1);
    l.active=1;
    auto& other=l.book[1];
    other.fill();
    l.step(2.f); l.step(-1.f); // a paused gap
    assert(l.cooldown==10 && !l.can(Spell::Tempus));
    for(int i=0;i<40;i++) l.step(.25f);
    assert(l.spend(Spell::Tempus) && !l.spend(Spell::Apocalypsis));
    assert(other.debt==2 && j.debt==1 && !other.open());
    int payments=0;
    int64_t cash=6000;
    auto read=[&](){return cash;};
    auto pay=[&](int diff){++payments;cash+=diff;return true;};
    assert(j.buy(Spell::Manus,false,read,pay)==Purchase::Unsafe);
    assert(j.buy(Spell::Fists,true,read,pay)==Purchase::Unavailable);
    assert(payments==0);
    for(int i=1;i<=3;i++) {
        for(int n=0;n<limits[i];n++)
            assert(j.buy(Spell(i),true,read,pay)==Purchase::Bought);
        assert(j.buy(Spell(i),true,read,pay)==Purchase::Full);
    }
    assert(payments==8 && cash==0 && j.valid());
    Book b;
    assert(b.buy(Spell::Manus,true,read,pay)==Purchase::Funds);
    cash=300;
    assert(b.buy(Spell::Manus,true,read,[](int){return false;})==Purchase::Declined);
    assert(b.buy(Spell::Manus,true,read,[](int){return true;})==Purchase::Uncertain);
    assert(b.supply.count[1]==0);
    assert(b.buy(Spell::Manus,true,read,[&](int diff){cash+=diff;return false;})==Purchase::Bought);
    assert(b.supply.count[1]==1 && cash==0);
    for(int n=0;n<100;n++){
        ShopInput nav;
        for(int i=0;i<=n;i++)assert(nav.read(0x1000,0)==Key::None);
        assert(nav.read(0,0)==Key::None);
        assert(nav.read(0x1000,0)==Key::Buy);
        for(int i=0;i<n;i++)assert(nav.read(0x1000,0)==Key::None);
        assert(nav.read(0x3000,0)==Key::Back);
        assert(nav.read(0,0)==Key::None);
        assert(nav.read(0,-32000)==Key::Down && nav.read(0,-28000)==Key::None);
        assert(nav.read(0,30000)==Key::Up);
    }
    l.active=0;
    int expectedDebt=j.debt;
    for(int i=1;i<=3;i++){
        for(int k=0;k<limits[i];k++){
            for(int t=0;t<40;t++)l.step(.25f);
            assert(l.spend(Spell(i)) && !l.spend(Spell(i)));
        }
        assert(!j.supply.has(Spell(i)));
    }
    assert(j.debt==expectedDebt+13 && j.supply.total()==1);
    assert(other.supply.total()==5 && other.debt==2 && other.supply.has(Spell::Furor) && !other.supply.has(Spell::Oleum));
    for(int k=0;k<6;k++){
        Ledger trial;
        trial.active=0;trial.paymentsBlocked=true;
        Debit order{0,2,0,3200,2100};
        assert(order.poll(trial,0,3200,100)==Settlement::Waiting);
        assert(order.poll(trial,0,-1,125)==Settlement::Waiting);
        if(k==0){
            assert(order.poll(trial,0,700,390)==Settlement::Granted);
            assert(!trial.paymentsBlocked && !order.active());
            assert(order.poll(trial,0,700,400)==Settlement::Locked);
            assert(trial.book[0].supply.count[2]==1);
        } else {
            if(k==4)trial.book[0].supply.count[2]=1;
            if(k==5)order.slot=9;
            assert(order.poll(trial,k==1?1:0,k==2?3199:k==3?3200:700,2200)==Settlement::Locked);
            assert(trial.paymentsBlocked && !order.active());
            assert(trial.book[0].supply.count[2]==(k==4?1:0));
        }
    }
    std::puts("PASS: delayed acknowledgement, wrong lead, wrong balance, timeout, stock mismatch and duplicate acknowledgement");
    std::puts("PASS: two leads, gift once, 8 charges $6000, 3.25 local rep, shared cooldown, payment checks and 100 button holds");
}


