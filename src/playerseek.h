#pragma once
#include "media.h"
#include <algorithm>
#include <cmath>

namespace PlayerSeek {
using ZoriDeskMedia::State;
inline long long at(const State& s,double fraction){
 return std::clamp(std::llround(s.duration*std::clamp(fraction,0.,1.)),s.seekMin,s.seekMax);
}
inline long long clock(const State& s,long long value,ULONGLONG since,ULONGLONG now){
 const auto elapsed=s.playing&&now>since?now-since:0;
 return std::clamp(value+static_cast<long long>(elapsed*s.rate),0LL,s.duration);
}
// Show the requested position while the system player is responding.
// Drop a refused seek after a short grace period, even if paused.
struct Preview {
 ULONGLONG source{},revision{},sent{};
 long long target=-1;
 bool valid(const State& s,ULONGLONG now)const{
  return target>=0&&s.seekable&&source==s.source&&revision==s.revision&&now-sent<900;
 }
 long long position(const State& s,ULONGLONG now)const{
  return valid(s,now)?clock(s,target,sent,now):clock(s,s.position,s.measured,now);
 }
 long long set(const State& s,long long value,ULONGLONG now){
  source=s.source;revision=s.revision;sent=now;
  return target=std::clamp(value,s.seekMin,s.seekMax);
 }
 void reconcile(const State& s,ULONGLONG now){
  if(!valid(s,now)||std::abs(clock(s,s.position,s.measured,now)-position(s,now))<350)target=-1;
 }
};
}
