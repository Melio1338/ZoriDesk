#pragma once
#include "docklook.h"
#include "launcher.h"
// Short interaction transitions never run a permanent frame clock.
struct DashFeedback{
 int active=-1,old=-1;
 ULONGLONG changed=0;
 float from=0;
 bool label=false;
 static constexpr UINT_PTR tween=34,tooltip=35;
 void reset(){KillTimer(ov,tween);KillTimer(ov,tooltip);active=old=-1;label=false;changed=0;}
 void track(int index){
  if(index==active)return;
  old=active;active=index;changed=GetTickCount64();label=false;
  KillTimer(ov,tooltip);
  if(index>=0)SetTimer(ov,tooltip,385,nullptr);
  if(animateUI())SetTimer(ov,tween,16,nullptr);else{changed=0;old=-1;}
 }
 float progress(){
  if(!changed)return 1;
  float f=min(1.f,(GetTickCount64()-changed)*prefs.speed/12000.f);
  if(f>=1){KillTimer(ov,tween);changed=0;old=-1;}
  return 1-(1-f)*(1-f);
 }
} dashFx;
struct DashLayout{
 float step,side,base,height,left,gap;
 int split;
 DashLayout(float w,float h,int n){
  split=!pins.empty()&&int(pins.size())<n?int(pins.size()):-1;
  gap=split>=0?13.f:0.f;
  step=min(float(prefs.icon+prefs.dockPadding),floorf((w-46-gap)/(n+1)));
  side=max(8.f,min(float(prefs.icon),floorf(step*.76f)));
  height=side+32;base=h-height-prefs.dockGap;
  left=roundf((w-step*(n+1)-gap)*.5f);
 }
};
void renderDash(Canvas& c,DashLayout d,int n,float t){
 auto colors=palette();
 float w=c.w;
 float base=d.base+(1-t)*(d.height+prefs.dockGap+2);
 float cx=d.left;
 float r=min(float(prefs.dockRadius),d.height*.5f);
 Box bg=rect(cx-10,base,d.step*(n+1)+20+d.gap,d.height);
 if(prefs.theme!=0||motion.apps>.01f){
  for(int i=1;i<=4;i++){Box sh=pad(bg,-i*1.15f);sh.top+=2;sh.bottom+=3;c.fill(sh,r+i,0,.024f);}
 }
 DockLook::surface(c,bg,r,prefs.dockFinish);
 if(motion.apps>0)c.line(pad(bg,.5f),r,colors.ink,0.05f);
 float mid=base+d.height*.5f;
 int hovered=-1;
 vector<Box> slots;slots.reserve(n+1);
 for(int i=0;i<=n;i++){
  if(i==d.split){
   c.fill(rect(roundf((cx+d.gap/2)*c.s)/c.s,base+16,1/c.s,d.height-32),0,colors.ink,.22f);
   cx+=d.gap;
  }
  Box area=rect(cx,base,d.step,d.height+12);
  if(inside(area,mx,my)&&!dragging)hovered=i;
  slots.push_back(area);hit(i==n?AllApps:Icon,i==n?0:i,area);cx+=d.step;
 }
 if(!motion.duration)dashFx.track(hovered);
 float mix=dashFx.progress();
 int current=dockSlotFor(previous);
 for(int i=0;i<=n;i++){
  Box area=slots[i];float center=area.left+d.step*.5f;
  float on=i==dashFx.active?mix:i==dashFx.old?1-mix:0;
  bool down=GetCapture()==ov&&i==hovered&&!dragging;
  Box tile=rect(area.left+2,base+8,d.step-4,d.height-16);
  DockLook::cell(c,tile,min({17.f,d.step*.27f,float(prefs.dockRadius)}),prefs.dockFinish);
  float a=down?.21f:max(.115f*on,i==n?.13f*motion.apps:0.f);
  if(on>0&&prefs.dockHover>=2)DockLook::highlight(c,tile,min({17.f,d.step*.27f,float(prefs.dockRadius)}),on);
  else if(a>0)c.fill(tile,min({17.f,d.step*.27f,float(prefs.dockRadius)}),colors.ink,a);
  if(i==n){
   Launcher::draw(c,center,mid,down?d.side*.9f:d.side);
  }else{
   int pixels=int(roundf(d.side*c.s));float size=pixels/c.s;
   float side=down?size*.94f:size;
   float lift=prefs.animations&&!prefs.dockHover&&!down?3*on:0;
   Box image=rect(roundf((center-side/2)*c.s)/c.s,roundf((mid-side/2-lift)*c.s)/c.s,side,side);
   drawIcon(dock[i],image,pixels);
   if(prefs.indicators&&running[i]){
    DockLook::status(c,i,current,center,mid-lift,base+d.height-7,side,d.step);
   }
  }
 }
 if(dashFx.label&&hovered>=0&&hovered==dashFx.active&&!motion.duration&&!dragging&&notice.empty()){
  wstring name=hovered==n?ZL(L"Показать приложения",L"Show applications"):dock[hovered].name;
  float tw=clamp(19.f+float(name.size())*7.9f,62.f,275.f);
  Box a=rect(clamp(slots[hovered].left+(d.step-tw)/2,6.f,w-tw-6),base-43,tw,34);
  c.fill(a,15,0x18181a,.97f);c.text(name,pad(a,6),13,0xffffff,true);
 }
}

