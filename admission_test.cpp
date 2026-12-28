#include "src/admission.hpp"
#include "src/evidence.hpp"
#include <cassert>
#include <cstring>
using namespace memento::duo;
struct Test {
 Gate g;
 #define FLAG(f,v) bool f()const{return g==Gate::v;}
 FLAG(protectedActor,Protected) FLAG(down,Down) FLAG(cuffed,Cuffed) FLAG(attached,Attached)
 FLAG(tagged,Tagged) FLAG(blocked,Blocked) FLAG(unknown,Unknown0743)
 FLAG(ragdoll,Ragdoll) FLAG(targeted,Target) FLAG(combat,Combat) FLAG(melee,Melee)
 bool human()const{return g!=Gate::Nonhuman;}
 bool onFoot()const{return g!=Gate::OffFoot;}
 bool sameSpace()const{return g!=Gate::Space;}
};
int main(){
 Census s;
 assert(!strcmp(s.hint(),"NO NPCS IN CONE"));
 for(int i=1;i<int(Gate::Count);++i){
  auto g=Gate(i); assert(admission(Test{g})==g);s.add(g);
 }
 assert(s.sum(Gate::Protected,Gate::Tagged)==7&&s.sum(Gate::Tagged,Gate::Ragdoll)==3);
 assert(s.sum(Gate::Ragdoll,Gate::Count)==4&&s[Gate::Pass]==0);
 assert(!strcmp(s.hint(),"NO VALID TARGETS"));
 Census unknown;unknown.add(Gate::Unknown0743);assert(!strcmp(unknown.hint(),"NO VALID TARGETS"));
 Census combat;combat.add(Gate::Combat);combat.add(Gate::Melee);assert(!strcmp(combat.hint(),"ALREADY FIGHTING"));
 combat.add(Gate::Attached);assert(!strcmp(combat.hint(),"NO VALID TARGETS"));
 Census guarded;guarded.add(Gate::Protected);assert(!strcmp(guarded.hint(),"PROTECTED"));
 s.add(admission(Test{Gate::Pass}));assert(!s.hint());
 Evidence e;
 for(int i=0;i<20;++i){
  assert(!e.observe(true,false,false,true));
  assert(!e.observe(true,true,false,true,true));
  assert(!e.observe(false,true,false,true));
 }
 assert(!e.observe(true,true,false,false));
 assert(!e.observe(true,true,false,false));
 assert(e.observe(true,true,false,false));
}
