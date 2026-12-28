#include "src/retry.hpp"
#include <cassert>
#include <cstdio>
struct Target{int id;bool valid()const{return id>0;}};
struct Slot{
 bool confirmed=false,matching=false;
 unsigned orders=1;
 std::uint64_t nextRetry=3000,deadline=6500;
 Target target{1};
 bool matches()const{return matching;}
 void submit(std::uint64_t now){++orders;deadline=now+6500;nextRetry=now+3000;}
};
int main(){
 int calls=0,id=1;
 auto run=[&](Slot& a,unsigned now){memento::duo::retryPending(a,now,[&](Slot&){++calls;return Target{id};});};
 for(id=1;id<=2;++id){
  Slot a;calls=0;run(a,2999);assert(!calls);run(a,3000);run(a,6000);
  assert(calls==1&&a.orders==2&&a.deadline==6500&&a.target.id==id);
 }
 Slot a;id=0;calls=0;run(a,3000);run(a,4199);
 assert(calls==1&&a.orders==1&&a.target.id==1&&a.deadline==6500);
 id=1;run(a,4200);assert(calls==2&&a.orders==2&&a.deadline==6500);
 Slot b;calls=0;run(b,6500);run(b,6501);b.matching=true;run(b,3000);
 b.matching=false;b.confirmed=true;run(b,3000);b.confirmed=false;b.orders=3;run(b,3000);
 assert(!calls&&b.orders==3);
 puts("PASS FUROR same/new target, invalid, throttle, matches, confirmed, cap, deadline");
}
