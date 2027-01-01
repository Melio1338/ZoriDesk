#pragma once
// One layout drives painting, input, and native window clipping.
struct Slots{
 Box b[WCount]{},islands[WCount]{};
 int count=0;
 float moduleInset=0;
 bool fallback=false;
 explicit Slots(float w,int only=0){
  // Spacing is the gap between targets. Don't add large empty margins inside
  // each target, especially when the user has chosen a continuous strip.
  const float icon=prefs.style==3?30.f:25.f;
  float sizes[WCount]={0,visibleDots()*24.f+6,
   prefs.timeOnly?56.f:prefs.clockDay?144.f:117.f,76,icon,icon,icon,32,145,icon,icon,icon,55,62,icon,82,100,75,75,80,icon,icon,icon,100,84,84,101,155,79,icon,82,icon,icon,icon};
  sizes[WUptime]=prefs.mode[WUptime]==2?icon:prefs.mode[WUptime]==1?89.f:110.f;
  sizes[WLocks]=prefs.mode[WLocks]?48.f:94.f;
  if(prefs.mode[WClock])sizes[WClock]=prefs.mode[WClock]==1?56.f:92.f;
  if(nowPlaying.available&&prefs.mode[WMusic]!=2){
   auto& name=prefs.mode[WMusic]==1&&!nowPlaying.artist.empty()?nowPlaying.artist:nowPlaying.title;
   sizes[WMusic]=clamp(38.f+7.f*float(name.size()),90.f,194.f);
  }
  if(prefs.mode[WStats])sizes[WStats]=prefs.mode[WStats]==1?162.f:97.f;
  if(prefs.mode[WFind]==1)sizes[WFind]=icon;
  if(prefs.mode[WNetwork])sizes[WNetwork]=85.f;
  for(int j:{WCalendar,WTodos,WFocus,WStopwatch,WVolume,WBattery,WCountdown})
   if(prefs.mode[j])sizes[j]=prefs.mode[j]==2?icon:max(32.f,sizes[j]-24);
  if(prefs.mode[WBattery]==2)sizes[WBattery]=67;
  if(prefs.mode[WDay])sizes[WDay]=72;
  if(prefs.mode[WDisk])sizes[WDisk]=72;
  for(int j=1;j<WCount;j++)sizes[j]+=prefs.widgetSpace[j]*6.f;
  const float h=float(top);
  if(only>0&&only<WCount){
   float width=min(w-24.f,sizes[only]);b[only]=rect((w-width)/2,0,width,h);
   islands[0]=rect(b[only].left-10,0,width+20,h);count=1;return;
  }
  float edge=prefs.style?max(4.f,stripMargin()*1.6f):0.f;
  float inset=float(prefs.inset);
  float gap=float(prefs.spacing),used[4]{};
  auto measure=[&](){
   fill_n(used,4,0.f);
   for(int i=1;i<WCount;i++){
    int g=prefs.placement[i];if(g)used[g]+=sizes[i]+(used[g]>0?gap:0.f)+(prefs.style==3?inset*2:0.f);
   }
   if(prefs.style==2)for(int g=1;g<=3;g++)if(used[g]>0)used[g]+=2*inset;
   return used[1]+used[2]+used[3]+edge*2+gap*2+(prefs.style<2?inset*2:0.f);
  };
  if(measure()>w)for(int j=1;j<WCount;j++)sizes[j]-=prefs.widgetSpace[j]*6.f;
  // Avoid hiding titles or indicators just to preserve decorative space.
  if(measure()>w&&inset>0){
   float requested=inset;
   int boxes=prefs.style<2?1:0;
   if(prefs.style==2)for(int g=1;g<=3;g++)boxes+=used[g]>0;
   if(prefs.style==3)for(int i=1;i<WCount;i++)boxes+=prefs.placement[i]!=0;
   inset=0;
   float spare=w-measure();
   inset=clamp(spare/(2*max(1,boxes)),0.f,requested);
  }
  if(measure()>w){sizes[WMusic]=icon;sizes[WStats]=icon;sizes[WClock]=56;}
  if(measure()>w){sizes[WDesks]=min(sizes[WDesks],42.f);for(int j=WCalendar;j<WCount;j++)sizes[j]=icon;}
  if(measure()>w){
   // Preserve all three independent quick controls even on a narrow panel.
   // Spend only spare space on gaps before shrinking the other targets.
   int gaps=2;
   for(int i=1;i<WCount;i++)gaps+=prefs.placement[i]!=0;
   for(int g=1;g<=3;g++)gaps-=used[g]>0;
   float requested=gap;
   gap=0;edge=2;inset=0;
   float spare=w-measure();
   if(spare>=0)gap=min(requested,spare/gaps);
   else{
    auto keep=[](int id){return id==WQuick||id==WClock||id==WLang;};
    float flexible=0;
    for(int j=1;j<WCount;++j)if(!keep(j)&&prefs.placement[j])flexible+=sizes[j];
    float ratio=clamp(1+spare/max(1.f,flexible),.01f,1.f);
    for(int j=1;j<WCount;++j)if(!keep(j))sizes[j]*=ratio;
   }
   measure();
  }
  float inner=edge+(prefs.style<2?inset:0.f);
  float lo=inner+used[1]+gap;
  float start[4]={0,inner,clamp((w-used[2])/2,lo,max(lo,w-inner-used[3]-used[2]-gap)),w-inner-used[3]};
  if(!prefs.style)islands[count++]=rect(0,0,w,h);
  if(prefs.style==1)islands[count++]=rect(edge,0,w-2*edge,h);
  if(prefs.style==2)for(int g=1;g<=3;g++)if(used[g]>0){
   islands[count++]=rect(start[g],0,used[g],h);
   start[g]+=inset;
  }
  if(prefs.style==3)moduleInset=inset;
  for(int j=1;j<WCount;j++){
   int i=prefs.order[j],g=prefs.placement[i];if(!g)continue;
   b[i]=rect(start[g]+moduleInset,0,sizes[i],h);
   if(prefs.style==3)islands[count++]=rect(start[g],0,sizes[i]+2*moduleInset,h);
   start[g]+=sizes[i]+2*moduleInset+gap;
  }
  if(used[1]+used[2]+used[3]==0){
   fallback=true;
   if(count==0)islands[count++]=rect(w/2-22,0,44,h);
  }
 }
 int at(float x)const{for(int i=1;i<WCount;i++)if(width(b[i])>0&&x>=b[i].left-moduleInset&&x<b[i].right+moduleInset)return i;return 0;}
};
inline float stripRadius(){return prefs.style?min(top*.5f,float(prefs.radius)):0.f;}
void shapePanel(Panel& p,const Slots& layout){
 // Do not rebuild regions on every animation frame.
 int key[2+WCount*2]={int(lround(2*stripRadius()*p.c.s)),int(lround(top*p.c.s))};
 for(int i=0;i<layout.count;i++){
  key[i*2+2]=int(lround(layout.islands[i].left*p.c.s));
  key[i*2+3]=int(lround(layout.islands[i].right*p.c.s));
 }
 if(!prefs.style){
  if(p.shape[1]&&SetWindowRgn(p.hwnd,nullptr,FALSE))fill_n(p.shape,2+WCount*2,0);
  return;
 }
 if(equal(begin(key),end(key),p.shape))return;
 HRGN r=CreateRectRgn(0,0,0,0);if(!r)return;
 for(int i=0;i<layout.count;i++){
  int x=key[i*2+2],endX=key[i*2+3];
  HRGN a=key[0]?CreateRoundRectRgn(x,0,endX+1,key[1]+1,key[0],key[0]):CreateRectRgn(x,0,endX,key[1]);
  if(!a||CombineRgn(r,r,a,RGN_OR)==ERROR){if(a)DeleteObject(a);DeleteObject(r);return;}
  DeleteObject(a);
 }
 if(SetWindowRgn(p.hwnd,r,FALSE))copy(begin(key),end(key),p.shape);
 else DeleteObject(r);
}
