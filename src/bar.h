#pragma once
bool animateUI(){
 BOOL yes=TRUE;SystemParametersInfo(SPI_GETCLIENTAREAANIMATION,0,&yes,0);
 return prefs.animations&&yes;
}
int visibleDots(){return clamp(desks.count(),1,9);}
struct DotRow{
 int n,first;float pitch,left;
 DotRow(Box b):n(visibleDots()),first(clamp(desks.active-n/2,0,max(0,desks.count()-n))),
 pitch(min(24.f,max(1.f,(width(b)-6)/n))),left((b.right+b.left-n*pitch)/2){}
 int index(float x)const{return first+clamp(int((x-left)/pitch),0,n-1);}
};
struct DotGesture{
 HWND owner=nullptr;
 int target=-1,origin=-1;
 float start=0;
 vector<GUID> ids;
 void reset(){owner=nullptr;target=origin=-1;ids.clear();}
 int pick(const DotRow& row,float x)const{
  auto diff=x-start;
  if(abs(diff)<7)return origin;
  int i=row.index(x);
  if(i==origin)i+=diff>0?1:-1;
  if(x<row.left-12||x>row.left+row.n*row.pitch+12)
   i=origin+int(roundf(diff/row.pitch));
  return clamp(i,0,max(0,desks.count()-1));
 }
} dotGesture;
void selectDot(int i,bool refreshed=false){
 if(i<0||i>=desks.count())return;
 if(i==desks.active){post(Toggle);return;}
 go(i,refreshed);
}
void symbol(Canvas& c,int id,float cx,float cy,unsigned ink){
 wstring key=L"@symbol"+to_wstring(id)+L":"+to_wstring(ink);
 auto& img=c.images[key];
 if(!img){
  BYTE rgba[4096];
  for(int i=0;i<1024;i++){
   unsigned a=symbols[id][i];rgba[4*i+3]=BYTE(a);
   for(int j=0;j<3;j++)rgba[4*i+j]=BYTE((((ink>>(8*j))&255)*a+127)/255);
  }
  auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
  c.rt->CreateBitmap(D2D1::SizeU(32,32),rgba,128,props,&img);
 }
 if(img)c.rt->DrawBitmap(img.Get(),rect(roundf((cx-8)*c.s)/c.s,roundf((cy-8)*c.s)/c.s,16,16));
}


ZoriDeskMedia::State nowPlaying;
wstring langText=L"RU",systemText=L"CPU  —    RAM  —";
wstring batteryText=L"—",utcText;
int lockFlags=0;
ULONGLONG uptimeMinutes=0;
wstring uptimeLabel(ULONGLONG minutes,bool hoursOnly){
 wchar_t text[48]{};
 auto hours=minutes/60;
 if(hoursOnly)swprintf_s(text,L"%02llu:%02llu",hours,minutes%60);
 else swprintf_s(text,ZL(L"%llu д %02llu:%02llu",L"%llu d %02llu:%02llu"),hours/24,hours%24,minutes%60);
 return text;
}
bool mediaOn=false;
wstring rateText=L"↓ —    ↑ —",diskText=L"—";
int cpuUse=-1,ramUse=-1,dayUse=0,diskUse=-1,batteryPercent=-1;
bool batteryCharging=false;
struct History {
 static constexpr int capacity=32;
 float data[2][capacity]{};
 int size=0,next=0;
 void add(float a,float b){
  data[0][next]=a;data[1][next]=b;size=min(capacity,size+1);next=(next+1)%capacity;
 }
 float at(int row,int age)const{return data[row][(next+capacity-1-age)%capacity];}
 void draw(Canvas& c,int row,Box b,unsigned ink,float peak)const{
  if(!size)return;
  float dx=width(b)/(capacity-1);
  for(int i=0;i<size;i++){
   float x=b.right-i*dx,y=b.bottom-clamp(at(row,i)/peak,0.f,1.f)*height(b);
   if(!i)c.fill(rect(x-2,y-2,4,4),2,ink);
   if(i+1<size){
    float y2=b.bottom-clamp(at(row,i+1)/peak,0.f,1.f)*height(b);
    c.rt->DrawLine({x,y},{x-dx,y2},c.color(ink),1.7f);
   }
  }
 }
} loadHistory,netHistory;
wstring transferRate(ULONGLONG bytes,ULONGLONG ms){
 double k=bytes*1000./ms/1024;
 wchar_t b[36];
 if(k>=1024*1024)swprintf_s(b,ZL(L"%.1f ГБ/с",L"%.1f GB/s"),k/(1024*1024));
 else if(k>=1024)swprintf_s(b,ZL(L"%.1f МБ/с",L"%.1f MB/s"),k/1024);
 else swprintf_s(b,ZL(L"%.0f КБ/с",L"%.0f KB/s"),k);
 return b;
}
// Layout switching and lock keys share a short timer. Keep disk, network
// and system load queries out of its input-sensitive path.
bool updateKeyboardWidgets(){
 bool changed=false;
 if(prefs.placement[WLocks]){
  int flags=(GetKeyState(VK_CAPITAL)&1)|((GetKeyState(VK_NUMLOCK)&1)<<1);
  if(flags!=lockFlags){lockFlags=flags;changed=true;}
 }
 if(prefs.placement[WLang]){
  static LANGID previous=0;
  auto threadId=GetWindowThreadProcessId(GetForegroundWindow(),nullptr);
  LANGID lang=LOWORD((ULONG_PTR)GetKeyboardLayout(threadId));
  wchar_t code[16]{};
  if(lang!=previous&&GetLocaleInfoW(MAKELCID(lang,SORT_DEFAULT),LOCALE_SISO639LANGNAME,code,16)){
   previous=lang;
   CharUpperBuffW(code,DWORD(wcslen(code)));
   if(langText!=code){langText=code;changed=true;}
  }
 }
 return changed;
}
bool updateWidgets(){
 bool changed=updateKeyboardWidgets();
 auto update=[&](wstring& current,wstring next){if(next!=current){changed=true;current=move(next);}};
 auto tick=GetTickCount64();
 if(prefs.placement[WUptime]&&uptimeMinutes!=tick/60000){
  uptimeMinutes=tick/60000;changed=true;
 }
 static ULONGLONG diskTick=0,netTick=0,in=0,out=0,interfaces=0;
 if(prefs.placement[WDay]){
  SYSTEMTIME dt{};GetLocalTime(&dt);int n=(dt.wHour*60+dt.wMinute)*100/1440;
  if(n!=dayUse){dayUse=n;changed=true;}
 }
 if(!prefs.placement[WDisk])diskTick=0;
 else if(!diskTick||tick-diskTick>=60000){
  diskTick=tick;wchar_t root[MAX_PATH]{};ULARGE_INTEGER free{},total{};
  int used=-1;
  if(GetSystemWindowsDirectoryW(root,MAX_PATH)>2){
   root[3]=0;
   if(GetDiskFreeSpaceExW(root,&free,&total,nullptr)&&total.QuadPart){
    used=clamp(int(100.-100.*free.QuadPart/total.QuadPart),0,100);
    update(diskText,wstring(root,2)+L" "+to_wstring(free.QuadPart>>30)+ZL(L" ГБ",L" GB"));
   }
  }
  if(used!=diskUse){diskUse=used;changed=true;}
  if(used<0)update(diskText,L"—");
 }
 if(!prefs.placement[WNetwork]){if(netTick)netHistory={};netTick=0;}
 else if(!netTick||tick-netTick>=1400){
  PMIB_IF_TABLE2 table=nullptr;
  if(GetIfTable2(&table)==NO_ERROR){
   ULONGLONG rx=0,tx=0,links=0;
   for(ULONG j=0;j<table->NumEntries;++j){
    auto& row=table->Table[j];
    if(!row.InterfaceAndOperStatusFlags.HardwareInterface||row.OperStatus!=IfOperStatusUp)continue;
    rx+=row.InOctets;tx+=row.OutOctets;links^=row.InterfaceLuid.Value;
   }
   FreeMibTable(table);
   if(netTick&&interfaces==links&&rx>=in&&tx>=out&&tick-netTick<12000){
    netHistory.add(float(rx-in)/(tick-netTick),float(tx-out)/(tick-netTick));
    update(rateText,L"↓ "+transferRate(rx-in,tick-netTick)+L"   ↑ "+transferRate(tx-out,tick-netTick));
   }else{netHistory={};update(rateText,L"↓ —    ↑ —");}
   interfaces=links;
   in=rx;out=tx;netTick=tick;
  }
 }
 if(prefs.placement[WBattery]){
  SYSTEM_POWER_STATUS s{};
  bool ok=GetSystemPowerStatus(&s)!=FALSE;
  bool absent=ok&&s.BatteryFlag!=255&&(s.BatteryFlag&128);
  batteryPercent=ok&&!absent&&s.BatteryLifePercent<=100?int(s.BatteryLifePercent):-1;
  bool charging=batteryPercent>=0&&s.BatteryFlag!=255&&(s.BatteryFlag&8);
  if(charging!=batteryCharging){batteryCharging=charging;changed=true;}
  update(batteryText,batteryPercent>=0?to_wstring(batteryPercent)+L"%":absent?ZL(L"Сеть",L"AC"):L"—");
 }
 if(prefs.placement[WUTC]){
  SYSTEMTIME t;GetSystemTime(&t);wchar_t time[20]{};swprintf_s(time,L"UTC %02d:%02d",t.wHour,t.wMinute);update(utcText,time);
 }
 // Setting sliders and language changes also call updateWidgets. Don't
 // recompute load over tiny or stale sampling windows during those events.
 static ULONGLONG lastIdle=0,lastTotal=0,lastSample=0;
 if(prefs.placement[WStats]||prefs.placement[WCPU]||prefs.placement[WRAM]){
  auto now=GetTickCount64();
  if(lastSample&&now-lastSample<1000)return changed;
  if(now-lastSample>10000)lastTotal=0;
  FILETIME idle,kernel,user;
  auto stamp=[](FILETIME t){return (ULONGLONG(t.dwHighDateTime)<<32)|t.dwLowDateTime;};
  MEMORYSTATUSEX mem{sizeof mem};
  if(GetSystemTimes(&idle,&kernel,&user)&&GlobalMemoryStatusEx(&mem)){
   auto total=stamp(kernel)+stamp(user),id=stamp(idle);
   if(total>lastTotal){
    auto percent=lastTotal?clamp(int(100.5-100.*(id-lastIdle)/(total-lastTotal)),0,100):-1;
    cpuUse=percent;ramUse=int(mem.dwMemoryLoad);
    if(percent>=0)loadHistory.add(float(percent),float(ramUse));else loadHistory={};
    update(systemText,wstring(L"CPU ")+(percent<0?L"–":to_wstring(percent)+L"%")+L"    RAM "+to_wstring(mem.dwMemoryLoad)+L"%");
    lastTotal=total;lastIdle=id;lastSample=now;
   }
  }
 }else lastSample=lastTotal=0;
 return changed;
}
void widgetSettings(){
 if(bool(prefs.placement[WMusic])!=mediaOn){
  mediaOn=prefs.placement[WMusic]!=0;
  if(mediaOn)ZoriDeskMedia::start(control,mediaChanged);
  else{ZoriDeskMedia::stop();nowPlaying={};Player::dismiss();}
 }
 updateWidgets();
 for(auto&p:panels){
  KillTimer(p->hwnd,23);p->moving=false;p->hot=p->hoverGoal=0;
  fill_n(p->glow,WCount,WidgetMotion{});
 }
}
#include "layout.h"
int zone(float x,float w){return Slots(w).at(x);}
int dropGroup(const Slots& layout,float x,float width){
 int dest=layout.at(x);
 if(dest)return prefs.placement[dest];
 // Preserve the side when dropping between two neighbours, even in a long group.
 for(int g=1;g<=3;g++){
  float lo=width,hi=0;
  for(int i=1;i<WCount;i++)if(prefs.placement[i]==g){
   lo=min(lo,layout.b[i].left);hi=max(hi,layout.b[i].right);
  }
  if(lo<hi&&x>=lo-4&&x<=hi+4)return g;
 }
 return x<width/3?1:x<width*2/3?2:3;
}
void topBar(Canvas& c,int hot,Panel* p=nullptr,int only=0,int sample=-1){
 auto baseColors=palette();auto colors=baseColors;float y=top*.5f;
 int n=visibleDots();Slots layout(c.w,only);
 if(p&&!p->layered)shapePanel(*p,layout);
 else for(int k=0;k<layout.count;k++)c.fill(layout.islands[k],stripRadius(),stripColor());
 if(layout.fallback)c.glyph(L"\uE713",rect(c.w/2-22,0,44,float(top)),16,colors.ink);
 int edge=prefs.panelEdge?prefs.panelEdge:(prefs.skin==5?3:1);
 if(edge>=2)for(int k=0;k<layout.count;k++){
  auto box=layout.islands[k];
  if(edge==4){
   float inset=min(stripRadius(),width(box)*.26f);
   c.fill(rect(box.left+inset,box.bottom-2,max(1.f,width(box)-2*inset),2),1,colors.accent,.85f);
  }
  else c.rt->DrawRoundedRectangle(D2D1::RoundedRect(pad(box,.8f),stripRadius(),stripRadius()),
   c.color(edge==2?colors.ink:colors.accent,edge==2?.21f:.55f),1.25f);
 }
 DotRow row(layout.b[WDesks]);
 int activeDot=p&&p->hwnd==dotGesture.owner?dotGesture.target:desks.active;
 float target=float(clamp(activeDot-row.first,0,n-1)),current=target;
 if(p){
  int next=hot>0&&hot<WCount&&prefs.widgetHover[hot]!=4?hot:0;
  if(!p->hasSelection||next!=p->hoverGoal||target!=p->selection.goal||p->moving){
   if(next!=p->hoverGoal||target!=p->selection.goal)p->allowMotion=animateUI();
   p->hoverGoal=next;
   auto now=std::chrono::duration_cast<std::chrono::milliseconds>(
    std::chrono::steady_clock::now().time_since_epoch()).count();
   auto step=[&](bool enabled){
    unsigned ms=enabled&&prefs.animations?14000/max(1,prefs.speed):0;
    bool active=p->selection.tick(target,now,p->hasSelection?ms*5/4:0);
    for(int i=1;i<WCount;i++){
     if(i!=next&&!p->glow[i].duration&&!p->glow[i].value)continue;
     active|=p->glow[i].tick(i==next?1.f:0.f,now,i==next?ms:ms*4/5);
    }
    return active;
   };
   bool active=step(p->allowMotion);
   if(active&&!p->moving&&!SetTimer(p->hwnd,23,prefs.frameLimit==3?16:10,nullptr))active=step(false);
   if(!active&&p->moving)KillTimer(p->hwnd,23);
   p->moving=active;p->hasSelection=true;
  }
  current=p->selection.value;
 }
 for(int i=1;i<WCount;i++){
  auto b=layout.b[i];float len=width(b);if(len<1)continue;
  float center=b.left+len*.5f;
  auto a=p?p->glow[i].value:(hot==i?1.f:0.f);
  colors=baseColors;
  int deco=prefs.widgetStyle[i];
  colors.accent=widgetTone(prefs.widgetColor[i],colors.accent);
  int mode=prefs.mode[i];
  bool decorate=i!=WClock&&i!=WStats&&i!=WMusic&&i!=WNetwork&&i!=WCountdown&&i!=WDesks&&
    i!=WCalendar&&i!=WTodos&&i!=WFocus&&i!=WStopwatch&&i!=WVolume&&i!=WBattery&&i!=WDay&&i!=WDisk&&i!=WUptime&&i!=WLocks;
  bool marked=deco?deco==4:(i==WClock&&prefs.accentClock)||(decorate&&mode==2);
  auto ink=marked?accentInk(colors.accent):colors.ink;
  if(!marked&&prefs.widgetColor[i]&&!lightTheme())ink=colors.accent;
  float radius=prefs.widgetRound[i]==1?4.f:prefs.widgetRound[i]==2?y-3:prefs.style?stripRadius():y-3;
  Box targetBox=rect(b.left+2,3,max(1.f,len-4),float(top-6));
  if(editingBars&&p)c.line(targetBox,radius,p->movingWidget==i?colors.accent:colors.sub,p->movingWidget==i?2.f:.6f);
  if(marked)c.fill(targetBox,radius,colors.accent);
  if(deco==3)c.fill(targetBox,radius,colors.accent,.17f);
  if(deco==2||(!deco&&decorate&&mode==1))c.line(targetBox,radius,colors.accent,1);
  int effect=sample<0?prefs.widgetHover[i]:sample;
  if(a>0&&effect!=4){
   auto tint=marked?ink:colors.accent;
   switch(effect){
    case 1:c.fill(targetBox,radius,tint,.24f*a);break;
    case 2:{
     float span=max(2.f,min(54.f,len-10))*a;
     c.fill(rect(center-span/2,edge==4?.5f:top-2.5f,span,2),1,colors.accent,a);break;
    }
    case 3:c.rt->DrawRoundedRectangle(D2D1::RoundedRect(pad(targetBox,.8f),radius,radius),c.color(tint,.88f*a),1.5f);break;
    default:c.fill(targetBox,radius,ink,.15f*a);
   }
  }
  // Keep meters, workspace dots and key states visible on a solid accent.
  if(marked)colors.accent=colors.sub=ink;
  switch(i){
   case WUptime:{
    if(mode==2||len<70){c.glyph(widgetGlyphs[i],b,15,ink);break;}
    c.glyph(widgetGlyphs[i],rect(b.left+1,0,21,float(top)),14,ink);
    c.text(uptimeLabel(uptimeMinutes,mode==1),rect(b.left+22,0,len-23,float(top)),12,ink,true);
    break;
   }
   case WLocks:{
    float pitch=mode?len:len*.5f;
    for(int j=0;j<2;j++){
     if(mode&&mode!=j+1)continue;
     bool on=(lockFlags&(1<<j))!=0;
     auto key=rect(b.left+(mode?0:j*pitch)+1,y-10,pitch-2,20);
     c.fill(key,skinRadius(6),on?colors.accent:ink,on?1.f:.08f);
     c.text(pitch<32?(j?L"N":L"C"):(j?L"Num":L"Caps"),key,pitch<20?10:12,on?accentInk(colors.accent):colors.sub,true);
    }
    break;
   }
   case WDesks:{
    for(int j=0;j<n;j++){
     float pos=row.left+(j+.5f)*row.pitch;
     float active=max(0.f,1-abs(j-current));
     if(!mode&&prefs.skin==5){
      float size=min(row.pitch*.82f,9+10*active);
      c.fill(rect(pos-size/2,y-size/2,size,size),size*.37f,colors.accent,.25f+.75f*active);
      if(size>15)c.text(to_wstring(j+row.first+1),rect(pos-10,y-10,20,20),11,accentInk(colors.accent),true);
     }else if((mode==2||(!mode&&prefs.numbers))&&row.pitch>=20){
      Box badge=rect(pos-11,y-10,22,20);
      if(j==int(target))c.fill(badge,10,colors.accent);
      c.text(to_wstring(j+row.first+1),badge,12,j==int(target)?accentInk(colors.accent):ink,true);
     }else{
      float dot=min(row.pitch*.86f,7+active*13),hh=min(dot,7+active);
      c.fill(rect(pos-dot/2,y-hh/2,dot,hh),hh/2,j==int(target)&&p&&dotGesture.owner==p->hwnd?colors.accent:ink,.48f+.52f*active);
     }
    }
    break;
   }
   case WCPU:case WRAM:case WDay:case WDisk:{
    if((i==WDay||i==WDisk)&&mode&&len>=48){
     int percent=i==WDay?dayUse:diskUse;
     if(mode==1){
      auto now=percent<0?L"—":to_wstring(percent)+L"%";
      c.glyph(widgetGlyphs[i],rect(b.left,0,23,float(top)),13,ink);
      c.text(now,rect(b.left+21,0,len-22,float(top)),12,ink,true);
     }else{
      for(int j=0;j<20;++j){
       float dx=(len-13)/10;
       c.fill(rect(b.left+6+(j%10)*dx,y-6+7*(j/10),min(5.f,dx-1),5),2.5f,j*5<percent?colors.accent:ink,j*5<percent?1.f:.21f);
      }
     }
     break;
    }
    if(len<72){c.glyph(widgetGlyphs[i],b,15,ink);break;}
    int n=i==WCPU?cpuUse:i==WRAM?ramUse:i==WDay?dayUse:diskUse;
    wstring s=i==WDisk?diskText:wstring(i==WCPU?L"CPU ":i==WRAM?L"RAM ":ZL(L"День ",L"Day "))+(n<0?L"—":to_wstring(n)+L"%");
    c.text(s,rect(b.left,0,len,float(top)-4),12,ink,true);
    c.fill(rect(b.left+10,top-6.f,len-20,3),1.5f,ink,.18f);
    if(n>0)c.fill(rect(b.left+10,top-6.f,(len-20)*n/100.f,3),1.5f,i!=WDay&&n>=90?0xf67c68:colors.accent);
    break;
   }
   case WNetwork:case WFind:case WCountdown:{
    if(i==WCountdown&&mode==1&&len>=32){c.text(Productivity::label(5),b,12,ink,true);break;}
    if(len<75){c.glyph(widgetGlyphs[i],b,15,ink);break;}
    if(i==WNetwork){
     auto split=rateText.find(L'↑');
     if(!mode||split==wstring::npos)c.text(rateText,b,12,ink,true);
     else c.text(mode==1?rateText.substr(0,split):rateText.substr(split),b,12,ink,true);
    }
    else{
     c.glyph(widgetGlyphs[i],rect(b.left+4,0,25,float(top)),14,ink);
     c.text(i==WFind?ZL(L"Поиск",L"Search"):Productivity::label(5),rect(b.left+27,0,len-33,float(top)),13,ink,true);
    }
    break;
   }
   case WTheme:case WBlue:case WAudio:case WWifi:c.glyph(i==WTheme&&!lightTheme()?L"\uE706":widgetGlyphs[i],b,16,ink);break;
   case WCalendar:case WTodos:case WFocus:case WStopwatch:case WVolume:case WBattery:case WUTC:{
    if(i==WBattery&&batteryPercent>=0&&mode==0&&len>=62){
     // Keep the scale and charge state visible even at low brightness.
     auto tone=batteryCharging?(colors.light?0x157347u:0x6ae5a5u):
       batteryPercent<=15?(colors.light?0xb32039u:0xff9393u):ink;
     float x=b.left+5;
     c.line(rect(x,y-5,19,10),2,tone,1.3f);
     c.fill(rect(x+20.5f,y-2,2,4),1,tone);
     if(batteryPercent)c.fill(rect(x+2,y-3,max(1.f,15.f*batteryPercent/100),6),1,tone);
     if(batteryCharging){
      auto pen=c.color(tone);
      c.rt->DrawLine({x+28,y-5},{x+24,y+.5f},pen,1.7f);
      c.rt->DrawLine({x+24,y},{x+28,y},pen,1.7f);
      c.rt->DrawLine({x+28,y-.5f},{x+24,y+5},pen,1.7f);
     }
     c.text(batteryText,rect(x+29,0,len-35,float(top)),12,tone,true);
     break;
    }
    if(i==WBattery&&mode==2&&batteryPercent>=0&&len>=48){
     for(int j=0;j<16;j++){
      float x=b.left+5+(j%8)*(len-10)/8;
      bool on=j*100<batteryPercent*16;
      c.fill(rect(x,y-6+(j/8)*7.f,4.5f,4.5f),2.25f,on?(batteryPercent<16?0xf67462:colors.accent):ink,on?1.f:.24f);
     }
     break;
    }
    if(len<32||(i!=WUTC&&mode==2)){c.glyph(i==WVolume?soundSymbol():widgetGlyphs[i],b,15,ink);break;}
    if(i==WUTC){c.text(utcText,b,13,ink,true);break;}
    auto label=i==WBattery?batteryText:i==WVolume?(muted?L"0%":to_wstring(int(level*100+.5f))+L"%"):Productivity::label(i-WCalendar);
    if(mode==1||len<55){c.text(label,b,12,ink,true);break;}
    c.glyph(i==WVolume?soundSymbol():widgetGlyphs[i],rect(b.left+5,0,24,float(top)),15,ink);
    c.text(label,rect(b.left+28,0,len-34,float(top)),13,ink,true);
    break;
   }
   case WNotes:case WCalculator:case WFiles:case WDownloads:case WPower:case WPrefs:case WAdd:c.glyph(widgetGlyphs[i],b,16,ink);break;
   case WApps:
    for(int dx=-1;dx<=1;dx++)for(int dy=-1;dy<=1;dy++)
     c.rt->FillEllipse(D2D1::Ellipse({center+dx*5.5f,y+dy*5.5f},1.7f,1.7f),c.color(ink));
    break;
   case WClock:{
    if(len<105||mode!=0||prefs.timeOnly){
     SYSTEMTIME dt{};GetLocalTime(&dt);wchar_t s[32]{};
     if(mode==2&&len>=88)swprintf_s(s,L"%02d.%02d  %02d:%02d",dt.wDay,dt.wMonth,dt.wHour,dt.wMinute);
     else swprintf_s(s,L"%02d:%02d",dt.wHour,dt.wMinute);
     c.text(s,b,len>=88?13:14,ink,true);
    }else c.text(clockText(),b,14,ink,true);
    break;
   }
   case WQuick:
    if(len>70){symbol(c,online?4:5,center-24,y,ink);symbol(c,7,center+24,y,ink);}
    symbol(c,muted||level<.001f?3:level<.34f?2:level<.67f?1:0,center,y,ink);break;
   case WTray:c.glyph(L"\uE70E",b,14,ink);break;
   case WLang:c.text(langText,b,13,ink,true);break;
   case WMusic:
    if(len<60)c.glyph(L"\uE8D6",b,16,ink);
    else{
     c.glyph(nowPlaying.playing?L"\uE995":L"\uE769",rect(b.left+6,0,24,float(top)),15,ink);
     auto& name=mode==1&&!nowPlaying.artist.empty()?nowPlaying.artist:nowPlaying.title;
     c.text(name.empty()?ZL(L"Музыка",L"Music"):name,rect(b.left+29,0,len-34,float(top)),13,ink,true,true);
    }break;
   case WStats:if(len<60)c.glyph(widgetGlyphs[i],b,15,ink);
    else if(mode==2){
     for(int j=0;j<2;j++){
      float x=b.left+len*j/2;int v=j?ramUse:cpuUse;
      c.glyph(j?L"\uE950":L"\uE9D9",rect(x,0,18,float(top)),13,ink);
      c.text(v<0?L"–":to_wstring(v),rect(x+17,0,len/2-17,float(top)),12,ink,true);
     }
    }else if(!mode||len<150)c.text(systemText,b,12,ink,true);
    else for(int j=0;j<2;j++){
     float x=b.left+j*len/2+8,w=len/2-16;int v=j?ramUse:cpuUse;
     c.text(wstring(j?L"RAM ":L"CPU ")+(v<0?L"—":to_wstring(v)+L"%"),rect(x,0,w,top-5.f),12,ink,true);
     c.fill(rect(x,top-6.f,w,3),1,ink,.18f);
     if(v>0)c.fill(rect(x,top-6.f,w*v/100,3),1,v>=90?(colors.light?0xb32039u:0xff9393u):colors.accent);
    }break;
  }
 }
 if(p&&editingBars&&p->movingWidget&&p->dropX>=0){
  float x=p->dropX;
  int g=dropGroup(layout,x,c.w);
  float mark=g==1?5.f:g==2?c.w/2:c.w-5.f;
  for(int k=1;k<WCount;k++){
   int i=prefs.order[k];if(i==p->movingWidget||prefs.placement[i]!=g)continue;
   auto b=layout.b[i];
   if(x<(b.left+b.right)/2){mark=b.left;break;}
   mark=b.right;
  }
  c.fill(rect(mark-1.5f,3,3.f,top-6.f),1.5f,baseColors.accent);
 }
}

