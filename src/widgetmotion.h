#pragma once
// Absolute elapsed time keeps a transition independent of unrelated repaints.
struct WidgetMotion {
 float from=0,value=0,goal=0;
 unsigned long long started=0;
 unsigned duration=0;
 bool tick(float next,unsigned long long now,unsigned ms){
  if(!ms){value=from=goal=next;duration=0;return false;}
  if(duration){
   auto delta=now-started;
   if(delta>=duration){value=goal;duration=0;}
   else{
    float t=1.f-float(delta)/duration;
    value=goal+(from-goal)*t*t*t;
   }
  }
  if(goal!=next){
   from=value;goal=next;started=now;
   duration=from==goal?0:ms;
  }
  return duration!=0;
 }
};
