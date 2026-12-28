#include "src/shop_copy.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace memento;
int main(){
 using namespace phone;
 assert(!strcmp(reason(Purchase::Unavailable,Spell::Oleum),"SEALED."));
 assert(strstr(shopNote(Purchase::Bought,Spell::Manus,false,false),"SAVE FAILED"));
 assert(strstr(shopNote(Purchase::Uncertain,Spell::Manus,true,true),"PENDING"));
 assert(strstr(reason(Purchase::Unavailable,Spell::Tempus),"WALLET"));
 for(Spell s:{Spell::Manus,Spell::Tempus,Spell::Apocalypsis,Spell::Furor}){
  Ledger l{};l.active=0;int calls=0;int64_t oldDisplay=4200,actual=4000;
  auto& b=l.book[0];auto n=index(s);
  auto result=b.buy(s,true,[&]{return actual;},[&](int diff){assert(diff==-price[n]);++calls;return true;},&oldDisplay);
  assert(result==Purchase::Uncertain&&oldDisplay==actual&&calls==1);
  l.paymentsBlocked=true;Debit d{0,n,0,oldDisplay,2000};
  assert(d.poll(l,0,actual,100)==Settlement::Waiting);
  assert(d.poll(l,0,actual-price[n],110)==Settlement::Granted);
  assert(!l.paymentsBlocked&&b.supply.count[n]==1&&!d.active());
  assert(l.spend(s)&&b.supply.count[n]==0&&!l.spend(s));
 }
 puts("PASS RC sealed, unavailable, pending, journal failure, actual debit base, 4 spells single debit and spend");
}
