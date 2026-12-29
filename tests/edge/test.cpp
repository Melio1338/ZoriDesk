#include <cassert>
#include <cstdio>
#include "../../src/edge.h"

struct Monitor { int left, top, width, dpi, protectedWidth; };

static void checkMonitor(Monitor m){
 TopIntent intent;
 auto sample=[&](unsigned long long now,int screenX,int screenY,bool down=false){
  return intent.sample(now,screenX-m.left,screenY-m.top,m.width,m.dpi,down);
 };
 int x=m.left+m.width-m.protectedWidth-1,y=m.top;
 for(int dy=0;dy<3;dy++){
  intent.reset();
  assert(!sample(1000,x,y+dy));
  assert(!sample(1104,x,y+dy));
  assert(sample(1105,x,y+dy));
  assert(sample(1120,x,y+dy));
  assert(!sample(1130,x,y+dy,true));
  assert(!sample(1400,x,y+dy,true));
  assert(!sample(1401,x,y+dy));
  assert(!sample(1505,x,y+dy));
  assert(sample(1506,x,y+dy));
 }
 // Reaching the first protected pixel, the close button, or leaving
 // the monitor cancels a dwell even after a valid activation.
 assert(!sample(2000,x+1,y));
 assert(!sample(2200,x+1,y));
 assert(!sample(2400,m.left+m.width-1,y));
 assert(!sample(2600,m.left+m.width,y));
 assert(!sample(2800,m.left-1,y));
 assert(!sample(3000,m.left,y));
 assert(sample(3105,m.left,y));
 assert(!sample(3110,m.left,y+3));
 assert(!sample(3300,m.left,y-1));
 assert(!sample(3400,m.left,y));
 intent.reset();
 assert(!sample(3550,m.left,y));
 assert(sample(3655,m.left,y));
}

static void checkSlide(int speed){
 EdgeSlide slide;
 auto step=[&](unsigned long long t,bool trigger=false,bool near=false,bool hold=false){
  float previous=slide.value;
  bool changed=slide.tick(t,trigger,near,hold,true,speed);
  assert(changed==(previous!=slide.value));
  assert(slide.value>=0 && slide.value<=1);
  assert(slide.shown?slide.value>=previous:slide.value<=previous);
 };
 step(100,false,true,true);
 assert(!slide.visible()&&!slide.active());
 step(200,true);
 assert(slide.visible()&&slide.active());
 step(700,false,true);
 assert(slide.value==1&&!slide.active());
 step(750);
 step(874);
 assert(slide.shown);
 step(875);
 assert(!slide.shown&&slide.visible()&&slide.active());
 step(895);
 float partial=slide.value;
 assert(partial>0&&partial<1);
 step(896,false,false,true);
 assert(slide.shown&&slide.from==partial&&slide.value>partial&&slide.value<1);
 step(1400,false,true);
 assert(slide.value==1);
 step(1450);
 step(1575);
 step(2000);
 assert(!slide.visible()&&!slide.active()&&slide.value==0);
 step(2100,false,true,true);
 assert(!slide.visible());
 step(2200,true);
 assert(slide.shown&&slide.visible()&&slide.from==0&&slide.value>0);
 step(2700,true);
 assert(slide.value==1&&!slide.active());
}

int main(){
 const Monitor monitors[]={{0,0,1920,96,156},{-1080,-209,1080,120,195},
   {1920,64,2560,144,234},{0,-2160,3840,192,312},{-640,0,640,240,213},
   {0,0,1600,110,179}};
 for(auto m:monitors)checkMonitor(m);
 for(int speed:{50,75,100,125,150})checkSlide(speed);
 EdgeSlide instant;
 assert(instant.tick(100,true,false,false,false,100));
 assert(instant.value==1&&!instant.active());
 assert(!instant.tick(110,false,false,false,false,100));
 assert(instant.tick(235,false,false,false,false,100));
 assert(instant.value==0&&!instant.visible());
 std::puts("PASS: 6 monitor/DPI configurations, hit boundaries, click and dwell cancellation, 5 slide speeds, reverse, hide/reopen and no-animation mode.");
}
