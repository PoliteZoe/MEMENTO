#pragma once
namespace memento::duo {
struct Evidence {
 unsigned streak=0;
 bool observe(bool assigned,bool combat,bool melee,bool closeHit,bool fleeing=false){
  if(fleeing||!assigned||!combat){streak=0;return false;}
  return ++streak>=3||melee||closeHit;
 }
};
}
