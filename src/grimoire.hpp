#pragma once
#include "selection.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace memento {
inline constexpr int limits[6]={0,5,1,2,2,1};
inline constexpr int price[6]={0,300,2500,1000,500,1000};
inline constexpr int costQuarter[6]={0,1,4,2,1,2};
inline float afterCast(float score,Spell spell) {
    if(index(spell)<=0 || index(spell)>5 || !std::isfinite(score) || score< -100 || score>10)return score;
    return std::max(-100.f,score-costQuarter[index(spell)]*.25f);
}
inline constexpr const char* subtitles[6]={"","TELEKINESIS","METEOR SHOWER","TIME BUBBLE","UNAVAILABLE","FRENZY"};
inline constexpr const char* leads[2]={"JASON","LUCIA"};

enum class Purchase { Ready, Bought, Full, Funds, Unavailable, Unsafe, Declined, Uncertain };
enum class Letter : int { Missing, Unread, Read };
struct Book {
    Supply supply{{0,0,0,0}};
    int debt=0; // quarter points. Kept apart from the game's criminal profile in the lab.
    bool gift=false;
    Letter letter=Letter::Missing;
    bool deliver(){
        if(letter!=Letter::Missing)return false;
        letter=Letter::Unread;
        return true;
    }
    bool read(){
        if(letter!=Letter::Unread)return false;
        letter=Letter::Read;
        return true;
    }
    bool valid() const {
        if(supply.count[0]!=0 || debt<0 || debt>10000000) return false;
        if(letter<Letter::Missing || letter>Letter::Read)return false;
        for(int i=1;i<=5;i++)
            if(supply.count[i]<0 || supply.count[i]>limits[i]) return false;
        return true;
    }
    bool open() {
        if(gift) return false;
        if(supply.count[1]>=limits[1]) return false;
        ++supply.count[1]; gift=true;
        return true;
    }
    void fill() {
        for(int i=1;i<=5;i++) if(i!=index(Spell::Oleum))supply.count[i]=limits[i];
        gift=true;
    }
    Purchase check(Spell s,int64_t cash,bool safe) const {
        const int i=index(s);
        if(i<1 || i>5 || !valid() || cash<0) return Purchase::Unavailable;
        if(s==Spell::Oleum)return Purchase::Unavailable; if(!safe) return Purchase::Unsafe;
        if(supply.count[i]>=limits[i]) return Purchase::Full;
        if(cash<price[i]) return Purchase::Funds;
        return Purchase::Ready;
    }
    // No repeated debits, including after an ambiguous return from the game.
    template<class Read,class Pay>
    Purchase buy(Spell s,bool safe,Read read,Pay pay,int64_t* debitBase=nullptr) {
        const int64_t before=read();
        if(debitBase)*debitBase=before;
        auto result=check(s,before,safe);
        if(result!=Purchase::Ready) return result;
        const int i=index(s);
        const bool ok=pay(-price[i]);
        const int64_t after=read();
        if(after==before-price[i]) {++supply.count[i];return Purchase::Bought;}
        if(!ok && after==before) return Purchase::Declined;
        return Purchase::Uncertain;
    }
};
struct Ledger {
    Book book[2]{};
    int active=-1;
    float cooldown=0;
    bool paymentsBlocked=false;
    bool known() const { return active==0 || active==1; }
    bool can(Spell s) const {
        return known() && index(s)>0 && index(s)<=5 && cooldown<=0 &&
               book[active].supply.has(s);
    }
    bool spend(Spell s) {
        if(!can(s)) return false;
        auto& b=book[active];
        --b.supply.count[index(s)];
        b.debt=std::min(10000000,b.debt+costQuarter[index(s)]);
        cooldown=10;
        return true;
    }
    void step(float dt) {
        if(dt>0 && dt<=.32f)cooldown=std::max(0.f,cooldown-dt);
    }
};
enum class Settlement { Waiting, Granted, Locked };
struct Debit {
    int lead=-1,slot=0,previous=0;
    int64_t before=0;
    uint64_t deadline=0;
    bool active() const { return lead==0 || lead==1; }
    Settlement poll(Ledger& l,int current,int64_t cash,uint64_t now) {
        if(!active())return Settlement::Locked;
        auto& b=l.book[lead];
        if(current==lead && slot>0 && slot<6 && previous==b.supply.count[slot] &&
           previous<limits[slot] && before>=price[slot]) {
            if(cash==before-price[slot]) {
                ++b.supply.count[slot];lead=-1;l.paymentsBlocked=false;
                return Settlement::Granted;
            }
            if((cash==before || cash<0) && now<deadline) return Settlement::Waiting;
        }
        l.paymentsBlocked=true;lead=-1;
        return Settlement::Locked;
    }
};
// Navigate on an edge, not every frame the stick/button is held.
// A and the stick have to return to neutral after choosing a home tile.
enum class Key { None, Up, Down, Buy, Back };
struct ShopInput {
    bool armed=false;
    int previous=0;
    Key read(unsigned pad,int y) {
        int bits=((pad&1) || y>16800 ?1:0) | ((pad&2) || y< -16800 ?2:0) |
                 (pad&0x1000?4:0) | (pad&0x2000?8:0);
        const int rise=bits&~previous;
        previous=bits;
        if(!armed) { armed=bits==0; return Key::None; }
        if(rise&8) return Key::Back;
        if(bits==4 && rise==4) return Key::Buy;
        if(bits==1 && rise==1) return Key::Up;
        if(bits==2 && rise==2) return Key::Down;
        return Key::None;
    }
};
}
