#pragma once
#include <array>
namespace memento::duo {
enum class Gate {Pass,Protected,Nonhuman,Down,Cuffed,Attached,OffFoot,Space,Tagged,Blocked,Unknown0743,Ragdoll,Target,Combat,Melee,Count};
struct Census {
 std::array<int,int(Gate::Count)> n{};
 void add(Gate g){++n[int(g)];}
 int operator[](Gate g)const{return n[int(g)];}
 int sum(Gate a,Gate b)const{int s=0;for(int i=int(a);i<int(b);++i)s+=n[i];return s;}
 const char* hint()const{
  if((*this)[Gate::Pass])return nullptr;
  if(!sum(Gate::Protected,Gate::Count))return "NO NPCS IN CONE";
  const int all=sum(Gate::Protected,Gate::Count);
  if((*this)[Gate::Space]==all)return "SEPARATE AREAS";
  if((*this)[Gate::Protected]==all)return "PROTECTED";
  if((*this)[Gate::Combat]+(*this)[Gate::Melee]==all)return "ALREADY FIGHTING";
  return "NO VALID TARGETS";
 }
};
template<class P> Gate admission(const P& p){
 if(p.protectedActor())return Gate::Protected;
 if(!p.human())return Gate::Nonhuman;
 if(p.down())return Gate::Down;
 if(p.cuffed())return Gate::Cuffed;
 if(p.attached())return Gate::Attached;
 if(!p.onFoot())return Gate::OffFoot;
 if(!p.sameSpace())return Gate::Space;
 if(p.tagged())return Gate::Tagged;
 if(p.blocked())return Gate::Blocked;
 if(p.unknown())return Gate::Unknown0743;
 if(p.ragdoll())return Gate::Ragdoll;
 if(p.targeted())return Gate::Target;
 if(p.combat())return Gate::Combat;
 if(p.melee())return Gate::Melee;
 return Gate::Pass;
}
}
