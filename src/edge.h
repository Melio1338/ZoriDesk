#pragma once
#include <algorithm>
#include <cmath>
// The right corner belongs to the title bar. Use coordinates relative
// to the current monitor, including monitors left of the primary one.
struct TopIntent {
 unsigned long long since=0;
 void reset(){since=0;}
 bool sample(unsigned long long now,int x,int y,int width,int dpi,bool pressed){
  int buttons=std::min(width/3,(156*dpi+95)/96);
  if(pressed||x<0||x>=width-buttons||y<0||y>=3){reset();return false;}
  if(!since)since=now;
  return now-since>=105;
 }
};
// A reversible slide with no frame counter or permanent animation timer.
struct EdgeSlide{
 using Time=unsigned long long;
 float value=0,from=0;
 bool shown=false;
 Time began=0,leaveAt=0;
 float duration=0;
 bool active()const{return duration>0;}
 bool visible()const{return shown||value>0;}
 bool tick(Time now,bool trigger,bool nearby,bool hold,bool animate,int speed){
  bool want=shown;
  if(trigger||((nearby||hold)&&visible())){leaveAt=0;want=true;}
  else if(shown){
   if(!leaveAt)leaveAt=now+125;
   if(now>=leaveAt)want=false;
  }
  float old=value;
  if(want!=shown){
   shown=want;began=now;from=value;
   float distance=shown?1-value:value;
   duration=(shown?184.f:154.f)*100.f/std::max(1,speed)*std::sqrt(distance);
  }
  if(!animate||!active()||float(now-began)>=duration){
   value=shown?1.f:0.f;duration=0;
  }else{
   float t=std::min(1.f,(now-began+4.f)/duration);
   float ease=shown?1-(1-t)*(1-t)*(1-t):t*t*(3-2*t);
   value=from+((shown?1.f:0.f)-from)*ease;
  }
  return value!=old;
 }
};
