#pragma once
#include <netlistmgr.h>
#include "audiowatch.h"
// A small, on-demand quick settings flyout. The system controls the devices.
HWND fly;
Canvas qc;
int hoverQuick=-1,pressQuick=-1;
bool audioNotificationsActive(){return AudioWatch::endpoint.Get()!=nullptr;}
bool sliding=false,online=true,muted=false;
float level=.75f;
ComPtr<IAudioEndpointVolume> sliderDevice;
void volume(int);
void volumeWheel(int amount){
 static int remainder=0;static ULONGLONG last=0;
 auto now=GetTickCount64();
 if(now-last>400||amount*remainder<0)remainder=0;
 last=now;remainder+=amount;
 int n=remainder/WHEEL_DELTA;remainder%=WHEEL_DELTA;
 if(n)volume(n);
}
ComPtr<IAudioEndpointVolume> audioDevice(){
 if(AudioWatch::endpoint)return AudioWatch::endpoint;
 ComPtr<IMMDeviceEnumerator> en;ComPtr<IMMDevice> dev;ComPtr<IAudioEndpointVolume> volume;
 if(SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator),NULL,CLSCTX_ALL,IID_PPV_ARGS(&en)))&&
 SUCCEEDED(en->GetDefaultAudioEndpoint(eRender,eMultimedia,&dev)))
  dev->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_ALL,nullptr,&volume);
 return volume;
}
void readSound(){
 auto d=audioDevice();BOOL mute=FALSE;
 if(d){d->GetMasterVolumeLevelScalar(&level);if(SUCCEEDED(d->GetMute(&mute)))muted=mute!=FALSE;}
}
void readNetwork(){
 ComPtr<INetworkListManager> net;VARIANT_BOOL on=0;
 if(SUCCEEDED(CoCreateInstance(CLSID_NetworkListManager,nullptr,CLSCTX_ALL,IID_PPV_ARGS(&net)))&&SUCCEEDED(net->get_IsConnectedToInternet(&on)))online=on!=0;
}
void status(){readSound();readNetwork();}
PCWSTR soundSymbol(){return muted||level<.001f?L"\uE74F":level<.34f?L"\uE993":level<.67f?L"\uE994":L"\uE995";}
PCWSTR netSymbol(){return online?L"\uE839":L"\uE774";}
constexpr UINT mediaChanged=WM_APP+52;
ZoriDeskMedia::State mini;
PlayerSeek::Preview quickSeek;

void miniUpdate(){
 if(!miniActive)return;
 auto next=ZoriDeskMedia::snapshot();
 if(next.artwork!=mini.artwork)qc.images.erase(L"@cover");
 mini=move(next);quickSeek.reconcile(mini,GetTickCount64());
 if(mini.playing&&mini.duration)SetTimer(fly,31,400,nullptr);else KillTimer(fly,31);
 InvalidateRect(fly,nullptr,FALSE);
}
bool quickTools=false;
Box quickShortcut(int i){return rect(16+i*117.f,miniActive?405.f:257.f,112,38);}
ULONGLONG quickStarted=0;
int quickY=0;
void dismissQuick(){
 if(fly)KillTimer(fly,32);
 if(miniActive){
  miniActive=false;mini={};quickSeek={};KillTimer(fly,31);
  if(!IsWindowVisible(Player::window))ZoriDeskMedia::watchTimeline(false);
  if(!prefs.placement[WMusic]&&!IsWindowVisible(Player::window))ZoriDeskMedia::stop();
 }
 if(fly&&IsWindowVisible(fly)){if(GetCapture()==fly)ReleaseCapture();sliderDevice.Reset();ShowWindow(fly,SW_HIDE);sliding=false;qc.release();}
}
void systemPanel(int,POINT);
void quick(){
 if(!fly)return;
 if(IsWindowVisible(fly)){dismissQuick();return;}
 POINT p;GetCursorPos(&p);MONITORINFO mi={sizeof mi};GetMonitorInfo(MonitorFromPoint(p,MONITOR_DEFAULTTOPRIMARY),&mi);
 auto b=mi.rcMonitor;
 SetWindowPos(fly,HWND_TOPMOST,b.right-390,b.top+38,378,264,SWP_NOACTIVATE);
 float s=GetDpiForWindow(fly)/96.f;
 miniActive=b.bottom-b.top>(top+stripMargin()+447)*s;
 if(miniActive){
  ZoriDeskMedia::start(control,mediaChanged);
  ZoriDeskMedia::watchTimeline(true);miniUpdate();
 }
 quickTools=b.bottom-b.top>(top+stripMargin()+(miniActive?475:331))*s;
 int w=int(378*s),h=int(((miniActive?412:268)+(quickTools?46:0))*s);
 status();hoverQuick=pressQuick=-1;
 auto region=CreateRoundRectRgn(0,0,w+1,h+1,int(2*skinRadius(27)*s),int(2*skinRadius(27)*s));
 if(region&&!SetWindowRgn(fly,region,TRUE))DeleteObject(region);
 BOOL allow=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&allow,0);
 quickY=b.top+int((top+stripMargin()+7)*s);quickStarted=GetTickCount64();
 int delta=prefs.animations&&allow&&SetTimer(fly,32,12,nullptr)?int(12*s):0;
 SetWindowPos(fly,HWND_TOPMOST,clamp(int(p.x)-w/2,int(b.left+10*s),max(int(b.left+10*s),int(b.right-w-10*s))),quickY-delta,w,h,SWP_SHOWWINDOW);
 SetForegroundWindow(fly);SetFocus(fly);InvalidateRect(fly,nullptr,FALSE);
}
void drawQuick(){
 const auto t=palette();auto& c=qc;if(!c.begin(fly,t.card))return;
 c.surface(rect(0,0,c.w,c.h),skinRadius(27),t.accent,.13f);
 c.fill(rect(16,65,346,45),15,t.field,.7f);
 c.text(ZL(L"Быстрые настройки",L"Quick settings"),rect(22,10,200,28),16,t.ink,true,true);
 auto minutes=GetTickCount64()/60000;
 c.text(wstring(ZL(L"В работе  ·  ",L"Uptime  ·  "))+to_wstring(minutes/60)+L":"+(minutes%60<10?L"0":L"")+to_wstring(minutes%60),rect(22,37,200,20),12,t.sub,false,true);
 Box power=rect(232,15,37,37);c.fill(power,19,t.chips);
 if(hoverQuick==8)c.fill(power,19,t.ink,.12f);
 c.glyph(L"\uE7E8",power,17,t.ink);
 for(int i=0;i<2;i++){
  Box a=rect(277.f+45*i,15,37,37);c.fill(a,19,t.chips);if(i==hoverQuick)c.fill(a,19,t.ink,.12f);
  c.glyph(i?L"\uE711":L"\uE713",a,16,t.ink);
 }
 c.glyph(soundSymbol(),rect(13,68,40,40),19,hoverQuick==2?t.accent:t.ink);
 c.fill(rect(61,83,247,9),4.5f,t.ink,.18f);c.fill(rect(61,83,247*level,9),4.5f,t.accent);
 c.fill(rect(53+247*level,79,17,17),9,t.ink);
 c.text(to_wstring(int(level*100+.5f))+L"%",rect(312,68,57,40),13,t.ink);
 const wchar_t* labels[]={ZL(L"Сеть",L"Network"),L"Bluetooth",ZL(L"Звук",L"Sound"),ZL(L"Уведомления",L"Notifications")};
 const wchar_t* symbols[]={netSymbol(),L"\uE702",soundSymbol(),L"\uEA8F"};
 for(int i=0;i<4;i++){
  float x=17.f+(i%2)*177,y=121.f+(i/2)*67;Box a=rect(x,y,167,57);
  bool active=i==0&&online;
  auto fg=active?accentInk(t.accent):t.ink;
  c.fill(a,skinRadius(16),active?t.accent:t.chips);
  c.fill(rect(x+8,y+12,32,32),12,fg,.08f);
  if(hoverQuick==4+i)c.fill(a,skinRadius(16),fg,.14f);
  c.glyph(symbols[i],rect(x+7,y,36,57),17,fg);
  c.text(labels[i],rect(x+44,y,103,57),13,fg,true,true);
  c.glyph(L"\uE76C",rect(x+142,y,17,57),11,fg);
 }
 if(miniActive){
  auto card=rect(16,257,346,139);
  c.fill(card,18,t.field);c.surface(card,18,t.accent,.16f);
  if(mini.artwork){
   const auto* px=mini.artwork->pixels;
   auto tone=Player::tint(px[45*128+56],px[76*128+25],50);
   c.fill(card,18,tone,.14f);
  }
  Box cover=rect(28,269,68,68);
  if(!Player::drawCover(c,cover,mini)){
   c.fill(cover,14,t.accent,.18f);
   c.glyph(L"\uE8D6",cover,28,t.ink);
  }
  c.text(mini.title.empty()?ZL(L"Музыка",L"Music"):mini.title,rect(112,274,235,28),16,t.ink,true,true);
  c.text(!mini.available?ZL(L"Нет активного плеера",L"No active player"):mini.artist,rect(112,301,235,26),13,t.sub,false,true);
  auto pos=mini.duration?quickSeek.position(mini,GetTickCount64()):0;
  float fraction=mini.duration?clamp(float(pos)/mini.duration,0.f,1.f):0.f;
  c.fill(rect(29,346,320,5),3,t.ink,.18f);
  if(fraction>0)c.fill(rect(29,346,320*fraction,5),3,t.accent);
  if(hoverQuick==13&&mini.seekable)c.fill(rect(23+320*fraction,342,12,12),6,t.ink);
  c.text(Player::timestamp(pos),rect(22,355,80,37),12,t.sub);
  c.text(Player::timestamp(mini.duration),rect(276,355,80,37),12,t.sub);
  for(int i=0;i<3;i++){
   auto btn=rect(125+46.f*i,355,36,36);
   if(i==1||hoverQuick==10+i)c.fill(btn,18,t.accent,i==1?.88f:.18f);
   c.glyph(i==0?L"\uE892":i==2?L"\uE893":mini.playing?L"\uE769":L"\uE768",btn,16,i==1?accentInk(t.accent):t.ink);
  }
 }
 if(quickTools){
  PCWSTR tools[]={ZL(L"Буфер",L"Clipboard"),ZL(L"Таймер",L"Timer"),ZL(L"Заметки",L"Notes")};
  PCWSTR icons[]={L"\uE77F",L"\uE916",L"\uE70B"};
  for(int i=0;i<3;i++){
   auto b=quickShortcut(i);bool hot=hoverQuick==15+i;
   c.fill(b,12,hot?t.accent:t.chips,hot?.24f:.85f);
   c.glyph(icons[i],rect(b.left+4,b.top,31,38),14,t.ink);
   c.text(tools[i],rect(b.left+35,b.top,74,38),13,t.ink,true,true);
  }
 }
 c.end();
}
LRESULT CALLBACK quickProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_TIMER&&w==32){
  float u=max(0.f,1.f-(GetTickCount64()-quickStarted)/160.f);
  RECT r{};GetWindowRect(h,&r);int y=quickY-int(12*qc.s*u*u*u);
  if(r.top!=y)SetWindowPos(h,nullptr,r.left,y,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER);
  if(!u)KillTimer(h,32);return 0;
 }
 if(m==WM_TIMER&&w==31){if(miniActive)InvalidateRect(h,nullptr,FALSE);return 0;}
 if(m==WM_PAINT){PAINTSTRUCT ps;BeginPaint(h,&ps);if(IsWindowVisible(h))drawQuick();EndPaint(h,&ps);return 0;}
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_CLOSE||m==WM_ACTIVATE&&LOWORD(w)==WA_INACTIVE||m==WM_KEYDOWN&&w==VK_ESCAPE){dismissQuick();return 0;}
 if(m==WM_CAPTURECHANGED||m==WM_CANCELMODE){
  bool wasSliding=sliding;
  pressQuick=-1;sliding=false;sliderDevice.Reset();
  if(wasSliding)syncPanels();
  if(m==WM_CANCELMODE&&GetCapture()==h)ReleaseCapture();
  return 0;
 }
 if(m==WM_MOUSELEAVE){hoverQuick=-1;InvalidateRect(h,nullptr,FALSE);return 0;}
  if(m==WM_MOUSEWHEEL){volumeWheel(GET_WHEEL_DELTA_WPARAM(w));return 0;}
 if(m==WM_MOUSEMOVE||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP){
  float x=GET_X_LPARAM(l)/qc.s,y=GET_Y_LPARAM(l)/qc.s;int t=inside(rect(232,15,37,37),x,y)?8:-1;
  for(int i=0;i<2;i++)if(inside(rect(277.f+45*i,15,37,37),x,y))t=i;
  for(int i=0;i<4;i++)if(inside(rect(17.f+(i%2)*177,121.f+(i/2)*67,167,57),x,y))t=4+i;
  if(inside(rect(13,68,40,40),x,y))t=2;
  if(inside(rect(53,67,263,41),x,y))t=3;
  if(miniActive&&mini.available){
   for(int i=0;i<3;i++)if(inside(rect(125+46.f*i,355,36,36),x,y))t=10+i;
   if(mini.seekable&&mini.duration&&inside(rect(22,338,334,17),x,y))t=13;
   if(inside(rect(28,269,320,68),x,y))t=14;
  }
  if(quickTools)for(int j=0;j<3;j++)if(inside(quickShortcut(j),x,y))t=15+j;
  if(hoverQuick!=t){
   hoverQuick=t;InvalidateRect(h,nullptr,FALSE);
   if(t>=0){TRACKMOUSEEVENT request{sizeof request,TME_LEAVE,h,0};TrackMouseEvent(&request);}
  }
  if(m==WM_LBUTTONDOWN&&t>=0){
   pressQuick=t;SetCapture(h);
   if(GetCapture()!=h){pressQuick=-1;return 0;}
   if(t==3){sliderDevice=audioDevice();sliding=true;}
  }
  if(sliding){
   auto d=sliderDevice;float next=clamp((x-61)/247.f,0.f,1.f);
   if(d&&next!=level&&SUCCEEDED(d->SetMasterVolumeLevelScalar(next,nullptr))){
    level=next;
    if(muted&&level>0&&SUCCEEDED(d->SetMute(FALSE,nullptr)))muted=false;
   }
   if(m==WM_LBUTTONUP&&GetCapture()==h)ReleaseCapture();
   InvalidateRect(h,nullptr,FALSE);return 0;
  }
  if(m==WM_LBUTTONUP){
   bool click=t>=0&&pressQuick==t&&GetCapture()==h;
   if(GetCapture()==h)ReleaseCapture();
   if(!click)return 0;
  }
  if(m==WM_LBUTTONUP&&t>=10){
   if(t>=15){dismissQuick();post(t==15?ClipboardPage:t==16?CountdownPage:NotesPage);return 0;}
   if(t<=12)ZoriDeskMedia::action(t-11,mini.source);
   if(t==13){
    auto target=quickSeek.set(mini,PlayerSeek::at(mini,(x-29)/320.),GetTickCount64());
    ZoriDeskMedia::seek(target,mini.revision);InvalidateRect(h,nullptr,FALSE);
   }
   if(t==14){POINT anchor{};GetCursorPos(&anchor);Player::show(anchor);dismissQuick();}
   return 0;
  }
  if(m==WM_LBUTTONUP&&t==2){
   auto d=audioDevice();if(d&&SUCCEEDED(d->SetMute(!muted,nullptr)))muted=!muted;
   syncPanels();InvalidateRect(h,nullptr,FALSE);return 0;
  }
  if(m==WM_LBUTTONUP&&t>=0&&t!=3){
   dismissQuick();
   if(t==0)post(PreferencesPage);
   else if(t==8)post(PowerPage);
   else if(t==7)post(AlertsPage);
   else if(t>=4&&t<=7){POINT anchor{};GetCursorPos(&anchor);systemPanel(t==4?WNetwork:t==5?WBlue:t==6?WAudio:WNone,anchor);}
  }
  return 0;
 }
 return DefWindowProc(h,m,w,l);
}
