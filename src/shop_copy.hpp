#pragma once
#include "grimoire.hpp"
namespace memento::phone {
inline const char* reason(Purchase p,Spell spell=Spell::Fists) {
    if(spell==Spell::Oleum)return "SEALED.";
    switch(p){
        case Purchase::Bought:return "ONE CHARGE ADDED.";
        case Purchase::Full:return "NO ROOM FOR MORE.";
        case Purchase::Funds:return "NOT ENOUGH CASH.";
        case Purchase::Unsafe:return "FIND SAFETY FIRST.";
        case Purchase::Declined:return "TRANSACTION DECLINED.";
        case Purchase::Uncertain:return "PAYMENTS LOCKED.";
        case Purchase::Ready:return "ONE CHARGE PER PURCHASE.";
        default:return "WALLET UNAVAILABLE.";
    }
}
inline const char* shopNote(Purchase p,Spell spell,bool pending,bool writable){
    if(!writable)return "SAVE FAILED. SHOP LOCKED.";
    if(pending)return "PAYMENT PENDING.";
    return reason(p,spell);
}
}
