#pragma once
#include "paint.h"
#include "media.h"
#include "playerseek.h"
#include <windowsx.h>
#include <endpointvolume.h>

ComPtr<IAudioEndpointVolume> audioDevice();
bool audioNotificationsActive();
extern float level;
extern bool muted;
PCWSTR soundSymbol();
void syncPanels();

inline bool miniActive=false;
namespace Player {
inline HWND window{};
inline Canvas view;
inline ZoriDeskMedia::State state;
inline int hot=-1,pressed=-1;
inline constexpr UINT_PTR entrance=1;
inline constexpr wchar_t className[]=L"ZoriDeskPlayer";
inline ULONGLONG started{};
inline POINT finalPos{};
inline float reveal=1;
inline constexpr UINT_PTR audioTimer=2;
inline ComPtr<IAudioEndpointVolume> output;
inline int wheel=0,lastPercent=-1;
inline bool lastMute=false;
inline constexpr UINT_PTR timelineTimer=3;
inline long long scrub=0,hoverTime=0;
inline bool remaining=false;
inline PlayerSeek::Preview pendingSeek;
inline constexpr UINT_PTR seekTimer=4;
inline void requestSeek(long long value){
 if(!state.seekable)return;
 auto target=pendingSeek.set(state,value,GetTickCount64());
 ZoriDeskMedia::seek(target,state.revision);
 if(!SetTimer(window,seekTimer,920,nullptr))pendingSeek={};
 InvalidateRect(window,nullptr,FALSE);
}
inline Box timelineBox(){return rect(76,102,view.w-152,5);}
inline Box trackBox(){return rect(65,210,view.w-139,6);}
inline long long position(){
 if(pressed==6)return std::clamp(scrub,state.seekMin,state.seekMax);
 return pendingSeek.position(state,GetTickCount64());
}
inline std::wstring timestamp(long long ms){
 int n=int(ms/1000);
 wchar_t buf[24]{};
 if(n>=3600)swprintf_s(buf,L"%d:%02d:%02d",n/3600,n/60%60,n%60);
 else swprintf_s(buf,L"%d:%02d",n/60,n%60);
 return buf;
}
inline void syncClock(){
 if(state.duration&&state.playing)SetTimer(window,timelineTimer,500,nullptr);
 else KillTimer(window,timelineTimer);
}
inline void reflectVolume(){
 int n=output?int(lround(level*100)):-1;
 if(n!=lastPercent||lastMute!=::muted){
  lastPercent=n;lastMute=::muted;
  InvalidateRect(window,nullptr,FALSE);
 }
}
inline void readVolume(){
 auto latest=audioDevice();
 // A drag must never continue on a newly connected speaker.
 if((pressed==4||pressed==5)&&latest.Get()!=output.Get()){
  pressed=-1;
  if(GetCapture()==window)ReleaseCapture();
 }
 output=std::move(latest);
 float v=0;BOOL mute=FALSE;
 if(output&&SUCCEEDED(output->GetMasterVolumeLevelScalar(&v))&&SUCCEEDED(output->GetMute(&mute))){
  if(level!=v||::muted!=(mute!=FALSE)){level=v;::muted=mute!=FALSE;syncPanels();}
 }else output.Reset();
 if(output&&audioNotificationsActive())KillTimer(window,audioTimer);
 else SetTimer(window,audioTimer,1100,nullptr);
 reflectVolume();
}
inline void changeVolume(int percent,bool toggle=false,bool allowUnmute=true){
 if(!output)return;
 float v=std::clamp(percent,0,100)/100.f;
 if(!toggle&&v!=level){
  if(FAILED(output->SetMasterVolumeLevelScalar(v,nullptr))){readVolume();return;}
  level=v;
 }
 if(toggle||(allowUnmute&&::muted&&v>0)){
  if(FAILED(output->SetMute(!::muted,nullptr))){syncPanels();readVolume();return;}
  ::muted=!::muted;
 }
 syncPanels();reflectVolume();
}

inline void update(){
 if(!window||!IsWindowVisible(window))return;
 auto old=state.revision,source=state.source;
 state=ZoriDeskMedia::snapshot();
 pendingSeek.reconcile(state,GetTickCount64());
 const bool changed=old!=state.revision||source!=state.source;
 if(changed||!state.artwork)view.images.erase(L"@cover");
 if(changed||!state.seekable)hot=-1;
 if((pressed>=6&&(!state.seekable||changed))||((pressed>=0&&pressed<3)&&changed)){
  pressed=-1;if(GetCapture()==window)ReleaseCapture();
 }
 syncClock();
 if(!state.available&&hot<3)hot=-1;
 InvalidateRect(window,nullptr,FALSE);
}
inline void dismiss(){
 if(!window)return;
 KillTimer(window,entrance);
 KillTimer(window,seekTimer);pendingSeek={};
 KillTimer(window,timelineTimer);
 if(!miniActive){ZoriDeskMedia::watchTimeline(false);if(!prefs.placement[WMusic])ZoriDeskMedia::stop();}
 KillTimer(window,audioTimer);output.Reset();
 if(GetCapture()==window)ReleaseCapture();
 if(IsWindowVisible(window))ShowWindow(window,SW_HIDE);
 view.release();state={};hot=pressed=-1;
}
inline void destroy(){
 if(!window)return;
 dismiss();DestroyWindow(window);window=nullptr;
 UnregisterClassW(className,GetModuleHandleW(nullptr));
}

// 0 previous, 1 play/pause, 2 next, 3 dismiss, 4 mute, 5 master volume, 6 seek.
inline Box button(int id){
 if(id==7||id==8)return rect(id==7?20.f:view.w-62,134,42,38);
 if(id==9)return rect(view.w-64,88,61,32);
 if(id==4)return rect(17,195,36,36);
 if(id==5)return pad(trackBox(),-10);
 if(id==3)return rect(view.w-46,16,30,30);
 float r=id==1?25.f:20.f;
 return rect(view.w/2+(id-1)*68-r,153-r,2*r,2*r);
}
inline int hitTest(float x,float y){
 if(state.duration&&inside(button(9),x,y))return 9;
 if(state.seekable){
  if(inside(pad(timelineBox(),-10),x,y))return 6;
  for(int i:{7,8})if(inside(button(i),x,y))return i;
 }
 for(int i=state.available?0:3;i<=(output?5:3);i++)if(inside(button(i),x,y))return i;
 return -1;
}
inline unsigned tint(unsigned a,unsigned b,unsigned amount){
 unsigned result=0;
 for(int i=0;i<24;i+=8)result|=((((a>>i)&255)*(100-amount)+((b>>i)&255)*amount)/100)<<i;
 return result;
}
inline bool drawCover(Canvas& c,Box art,const ZoriDeskMedia::State& state=Player::state){
 if(!state.available||!state.artwork)return false;
 auto entry=c.images.try_emplace(L"@cover");
 auto& bitmap=entry.first->second;
 if(entry.second){
  constexpr UINT n=ZoriDeskMedia::Artwork::side;
  auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
  c.rt->CreateBitmap(D2D1::SizeU(n,n),state.artwork->pixels,4*n,props,&bitmap);
 }
 if(!bitmap)return false;
 c.rt->DrawBitmap(bitmap.Get(),art);
 return true;
}
inline void paint(){
 auto p=palette();auto& c=view;
 if(!c.begin(window,p.dash))return;
 unsigned soft=tint(p.ink,p.dash,25),muted=tint(p.ink,p.dash,52);
 c.surface(rect(0,0,c.w,c.h),22,p.accent,.15f);
 c.fill(rect(10,10,c.w-20,78),17,p.back,.45f);
 c.fill(rect(14,14,70,70),16,p.accent,.14f);
 Box art=rect(19,19,60,60);
 c.fill(art,14,p.field);
 if(state.available&&!drawCover(c,art)){
  c.fill(art,14,p.accent,.20f);
  auto disc=[&](float r,unsigned col){c.fill(rect(49-r,49-r,r*2,r*2),r,col);};
  disc(23.5f,prefs.theme==2?p.ink:p.panel);
  for(float r:{20.f,17.f,14.f})
   c.rt->DrawEllipse(D2D1::Ellipse({49,49},r,r),c.color(0xffffff,.16f),.85f);
  disc(10,p.accent);disc(2.7f,p.back);
 }else if(!state.available)c.glyph(L"\uE8D6",art,26,soft);
 const auto label=state.available?
   (state.title.empty()?std::wstring(ZL(L"Без названия",L"Untitled")):state.title):std::wstring(ZL(L"Нет активного плеера",L"No active player"));
 const auto detail=state.available?
   (state.artist.empty()?std::wstring(state.playing?ZL(L"Воспроизводится",L"Playing"):ZL(L"На паузе",L"Paused")):state.artist)
   :std::wstring(ZL(L"Запустите музыку или видео",L"Play music or a video"));
 c.text(label,rect(94,24,c.w-148,26),16,p.ink,true,true);
 c.text(detail,rect(94,50,c.w-114,22),13,soft,false,true);
 if(state.duration){
  auto b=timelineBox();auto value=position();
  float fill=width(b)*float(double(value)/state.duration);
  c.fill(b,2.5f,p.ink,.17f);
  if(fill>0)c.fill(rect(b.left,b.top,fill,5),2.5f,p.accent);
  if(state.seekable){
   float r=(hot==6||pressed==6)?7.f:4.f;
   c.fill(rect(b.left+fill-r,104.5f-r,2*r,2*r),r,p.accent);
  }
  c.text(timestamp(value),rect(5,92,63,24),12,soft,true);
  if(hot==9)c.fill(button(9),10,p.ink,.09f);
  auto total=remaining?L"−"+timestamp(state.duration-value):timestamp(state.duration);
  c.text(total,button(9),total.size()>7?10:12,soft,true);
  if(state.seekable&&(pressed==6||(hot==6&&pressed<0))){
   auto t=pressed==6?value:std::clamp(hoverTime,state.seekMin,state.seekMax);
   auto x=b.left+width(b)*float(double(t)/state.duration);
   c.fill(rect(x-36,68,72,25),10,p.ink);
   c.text(timestamp(t),rect(x-36,68,72,25),12,p.dash,true);
   c.fill(rect(x-1,93,2,11),1,p.ink);
  }
  if(state.seekable)for(int i:{7,8}){
   auto skip=button(i);
   c.fill(skip,13,p.ink,hot==i?(pressed==i?.22f:.14f):.06f);
   c.text(i==7?L"−10":L"+10",skip,13,p.ink,true);
  }
 }else c.text(ZL(L"Пробел · Пауза     ↑ ↓ · Громкость     M · Звук",L"Space · Pause     ↑ ↓ · Volume     M · Mute"),rect(10,92,c.w-20,24),12,soft);
 const wchar_t* symbols[]={L"\uE892",state.playing?L"\uE769":L"\uE768",L"\uE893",L"\uE711"};
 for(int i=0;i<4;i++){
  auto b=button(i);bool active=i==hot,down=active&&i==pressed;
  unsigned ink=state.available||i==3?p.ink:muted;
  if(i==1&&state.available){
   ink=accentInk(p.accent);
   if(state.playing)c.fill(pad(b,-5),30,p.accent,.14f);
   c.fill(b,25,p.accent);
  }else c.fill(b,width(b)*.5f,p.field,i==3||state.available?1.f:.46f);
  if(active)c.fill(b,width(b)*.5f,ink,down?.23f:.11f);
  c.glyph(symbols[i],b,(i==1?21:i==3?12:17)-(down?2:0),ink);
 }
 c.fill(rect(11,190,c.w-22,46),17,p.back,.45f);
 auto track=trackBox();
 bool active=hot==5||pressed==5;
 c.fill(button(4),18,p.field);
 if(hot==4)c.fill(button(4),18,p.ink,pressed==4?.23f:.11f);
 c.glyph(output?soundSymbol():L"\uE74F",button(4),17,output?p.ink:muted);
 c.fill(track,3,p.ink,.17f);
 if(output){
  float filled=width(track)*level,r=active?7.f:5.f;
  unsigned color=::muted?muted:p.accent;
  if(filled>0)c.fill(rect(track.left,track.top,filled,height(track)),3,color);
  c.fill(rect(track.left+filled-r,213-r,2*r,2*r),r,color);
 }
 c.text(output?std::to_wstring(int(lround(level*100)))+L"%":L"—",rect(c.w-64,198,50,30),13,output&&!::muted?soft:muted,true);
 if(reveal<1)c.fill(rect(0,0,c.w,c.h),0,p.dash,(1-reveal)*.5f);
 c.end();
}
inline LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_PAINT){
  PAINTSTRUCT ps;BeginPaint(h,&ps);if(IsWindowVisible(h))paint();EndPaint(h,&ps);return 0;
 }
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_TIMER&&w==seekTimer){
  KillTimer(h,seekTimer);pendingSeek={};InvalidateRect(h,nullptr,FALSE);return 0;
 }
 if(m==WM_TIMER&&w==timelineTimer){
  if(pressed!=6&&IsWindowVisible(h)){
   InvalidateRect(h,nullptr,FALSE);
   if(position()>=state.duration)KillTimer(h,timelineTimer);
  }
  return 0;
 }
 if(m==WM_CLOSE||(m==WM_ACTIVATE&&LOWORD(w)==WA_INACTIVE)||(m==WM_KEYDOWN&&w==VK_ESCAPE)){
  dismiss();return 0;
 }
 if(m==WM_TIMER&&w==audioTimer){
  if(IsWindowVisible(h)&&pressed!=5)readVolume();
  return 0;
 }
 if(m==WM_MOUSEWHEEL){
  wheel+=GET_WHEEL_DELTA_WPARAM(w);
  int steps=wheel/WHEEL_DELTA;wheel%=WHEEL_DELTA;
  if(steps)changeVolume(int(lround(level*100))+steps*2,false,steps>0);
  return 0;
 }
 if(m==WM_KEYDOWN&&(w==VK_UP||w==VK_DOWN||w=='M')){
  if(w!='M'||!(l&(1LL<<30)))changeVolume(int(lround(level*100))+(w==VK_UP?2:-2),w=='M',w==VK_UP);
  return 0;
 }
 if(m==WM_TIMER&&w==entrance){
  if(!IsWindowVisible(h)){KillTimer(h,entrance);return 0;}
  float u=1-std::min(1.f,float(GetTickCount64()-started)*prefs.speed/14500.f);
  reveal=1-u*u*u;
  SetWindowPos(h,nullptr,finalPos.x,finalPos.y-int(roundf(8*view.s*(1-reveal))),0,0,
               SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER);
  if(!u)KillTimer(h,entrance);
  InvalidateRect(h,nullptr,FALSE);return 0;
 }
 if(m==WM_KEYDOWN&&state.available&&!(l&(1LL<<30))){
  if((w==VK_LEFT||w==VK_RIGHT)&&(GetKeyState(VK_CONTROL)&0x8000)){
   if(state.seekable&&pressed<0)requestSeek(position()+(w==VK_LEFT?-10000:10000));
   return 0;
  }
  if(w==VK_SPACE||w==VK_RETURN||w==VK_LEFT||w==VK_RIGHT){
   ZoriDeskMedia::action(w==VK_LEFT?-1:w==VK_RIGHT?1:0,state.source);return 0;
  }
 }
 if(m==WM_MOUSELEAVE){hot=-1;InvalidateRect(h,nullptr,FALSE);return 0;}
 if(m==WM_CAPTURECHANGED){pressed=-1;InvalidateRect(h,nullptr,FALSE);return 0;}
 if(m==WM_MOUSEMOVE||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP){
  int i=hitTest(GET_X_LPARAM(l)/view.s,GET_Y_LPARAM(l)/view.s);
  if(i==6||pressed==6){
   auto b=timelineBox();
   auto t=PlayerSeek::at(state,(GET_X_LPARAM(l)/view.s-b.left)/width(b));
   if(t!=hoverTime){hoverTime=t;InvalidateRect(h,nullptr,FALSE);}
  }
  if(i!=hot){
   hot=i;TRACKMOUSEEVENT track{sizeof track,TME_LEAVE,h,0};TrackMouseEvent(&track);
   InvalidateRect(h,nullptr,FALSE);
  }
  if(m==WM_LBUTTONDOWN&&i>=0){pressed=i;SetCapture(h);InvalidateRect(h,nullptr,FALSE);}
  if(pressed==5&&GetCapture()==h){
   auto b=trackBox();
   int n=std::clamp(int(lround((GET_X_LPARAM(l)/view.s-b.left)*100/width(b))),0,100);
   if(n!=lastPercent||(::muted&&n>0))changeVolume(n);
  }
  if(pressed==6&&GetCapture()==h){
   scrub=hoverTime;
   InvalidateRect(h,nullptr,FALSE);
   if(m==WM_LBUTTONUP)requestSeek(scrub);
  }
  if(m==WM_LBUTTONUP){
   bool click=i>=0&&i==pressed;pressed=-1;
   if(GetCapture()==h)ReleaseCapture();
   if(click&&i==9){remaining=!remaining;InvalidateRect(h,nullptr,FALSE);}
   else if(click&&(i==7||i==8))requestSeek(position()+(i==7?-10000:10000));
   else if(click){if(i==3)dismiss();else if(i==4)changeVolume(0,true);else if(i<3)ZoriDeskMedia::action(i-1,state.source);}
  }
  return 0;
 }
 return DefWindowProcW(h,m,w,l);
}
inline void show(POINT anchor){
 if(window&&IsWindowVisible(window)){dismiss();return;}
 if(!window){
  WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=className;
  wc.style=CS_DROPSHADOW;wc.lpfnWndProc=proc;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
  if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;
  window=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW,className,ZL(L"Медиаплеер",L"Media player"),WS_POPUP,
                         anchor.x,anchor.y,1,1,nullptr,nullptr,wc.hInstance,nullptr);
  if(!window)return;
 }
 MONITORINFO info{sizeof info};
 if(!GetMonitorInfoW(MonitorFromPoint(anchor,MONITOR_DEFAULTTONEAREST),&info))return;
 auto b=info.rcMonitor;
 SetWindowPos(window,nullptr,anchor.x,anchor.y,1,1,SWP_NOACTIVATE|SWP_NOZORDER);
 float s=GetDpiForWindow(window)/96.f;view.s=s;
 int margin=int(roundf(9*s)),w=int(roundf(360*s)),h=int(roundf(246*s)),radius=int(roundf(46*s));
 finalPos={std::max(b.left+margin,std::min(anchor.x-w/2,b.right-w-margin)),
           std::max(b.top+margin,std::min(anchor.y+margin,b.bottom-h-margin))};
 HRGN region=CreateRoundRectRgn(0,0,w+1,h+1,radius,radius);
 if(region&&!SetWindowRgn(window,region,FALSE))DeleteObject(region);
 state=ZoriDeskMedia::snapshot();hot=pressed=-1;
 ZoriDeskMedia::watchTimeline(true);syncClock();
 wheel=0;readVolume();
 BOOL allow=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&allow,0);
 started=GetTickCount64();
 reveal=allow&&prefs.animations&&SetTimer(window,entrance,12,nullptr)?0.f:1.f;
 SetWindowPos(window,HWND_TOPMOST,finalPos.x,finalPos.y-int(8*s*(1-reveal)),w,h,SWP_SHOWWINDOW);
 SetForegroundWindow(window);SetFocus(window);InvalidateRect(window,nullptr,FALSE);UpdateWindow(window);
}
}
