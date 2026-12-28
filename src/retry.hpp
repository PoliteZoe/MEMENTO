#pragma once
#include <cstdint>
namespace memento::duo {
// Only the normal chooser may authorize a target, including the previous one.
template<class A, class Choose>
void retryPending(A& a, std::uint64_t now, Choose chooseTarget){
 if(a.confirmed || a.orders!=1 || now<a.nextRetry || now>=a.deadline || a.matches())return;
 a.nextRetry=now+1200;
 auto t=chooseTarget(a);
 if(!t.valid())return;
 const auto limit=a.deadline;
 a.target=t;
 a.submit(now);
 a.deadline=limit;
}
}
