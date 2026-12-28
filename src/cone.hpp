#pragma once
#include "grimoire.hpp"
#include <cmath>
#include <vector>
namespace memento::duo {
constexpr float reach=35.f,angle=90.f,vertical=4.f;
inline bool inside(float dx,float dy,float dz,float fx,float fy,float degrees=angle){
 const double dot=double(dx)*fx+double(dy)*fy;
 const double flat=double(dx)*dx+double(dy)*dy, norm=double(fx)*fx+double(fy)*fy;
 const double c=std::cos(double(degrees)*3.141592653589793/360.);
 return dot>0&&norm>.0001&&flat+double(dz)*dz<=reach*reach&&std::abs(dz)<=vertical&&
        dot*dot>=flat*norm*(c*c-1e-10);
}
struct GroupClock{
 bool paid=false;
 uint64_t until=0;
 bool expired(uint64_t now)const{return paid&&now>=until;}
 bool confirm(Ledger& l,uint64_t now){
  if(paid||!l.spend(Spell::Furor))return false;
  paid=true;until=now+60000;return true;
 }
};
constexpr unsigned budget=6;
template<class T> struct Batch:GroupClock{
 std::vector<T> members;
 size_t cursor=0;
 bool running()const{return !members.empty();}
 template<class Poll>void pump(uint64_t now,Poll poll){
  auto count=members.size();unsigned calls=0;
  while(count--&&calls<budget){
   auto& m=members[cursor];cursor=(cursor+1)%members.size();
   if(m.running()&&now>=m.next){++calls;poll(m);}
  }
 }
 bool empty()const{for(auto& m:members)if(m.running())return false;return true;}
 void release(const char* why){
  for(auto& m:members)if(m.running())m.stop(why);
  members.clear();cursor=0;paid=false;until=0;
 }
};
}
