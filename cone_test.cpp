#include "src/cone.hpp"
#include <cassert>
#include <cstdio>
using namespace memento;
using namespace memento::duo;
struct Slot{
 uint64_t next=0;int* restored;bool on=true;
 bool running()const{return on;}
 void stop(const char*){assert(on);++*restored;on=false;}
};
int main(){
 assert(inside(0,35,0,0,1)&&!inside(0,35.001f,0,0,1));
 assert(!inside(0,-1,0,0,1)&&!inside(0,0,0,0,1));
 assert(inside(10,10,0,0,1)&&inside(-10,10,0,0,1)&&!inside(10.01f,10,0,0,1));
 assert(inside(10,0,4,1,0)&&!inside(10,0,4.01f,1,0)&&!inside(35,0,1,1,0));
 assert(inside(-10,-5,0,-1,0)&&!inside(-10,-5,0,1,0)&&!inside(5,5,0,1,0,60));
 assert(!inside(0,2,0,0,0)&&!inside(NAN,0,0,1,0));
 Ledger l;l.active=0;auto& b=l.book[0];b.fill();int before=b.debt;
 Batch<Slot> g;int counts[14]{};
 for(int i=0;i<14;i++)g.members.push_back({0,&counts[i]});
 int n=0;g.pump(10,[&](Slot& s){n++;s.stop("rejected");});
 assert(n==6&&!g.empty()&&!g.paid&&b.supply.count[5]==1);
 g.pump(400,[&](Slot& s){if(!g.paid)assert(g.confirm(l,400));else assert(!g.confirm(l,500));s.next=650;});
 assert(g.paid&&b.supply.count[5]==0&&b.debt==before+costQuarter[5]&&l.cooldown==10);
 assert(!g.expired(60399)&&g.expired(60400));g.release("60s");g.release("duplicate");
 for(int v:counts)assert(v==1);
 b.fill();l.cooldown=0;g.members.push_back({0,&counts[0]});g.release("none");assert(b.supply.count[5]==1&&l.cooldown==0);
 puts("PASS cone, rotation, height, budget, partial success, single charge, expiry, cleanup dispatch, refusal");
}
