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
void dismissQuick(){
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
 int w=int(378*s),h=int(268*s);
 status();hoverQuick=pressQuick=-1;
 auto region=CreateRoundRectRgn(0,0,w+1,h+1,int(2*skinRadius(27)*s),int(2*skinRadius(27)*s));
 if(region&&!SetWindowRgn(fly,region,TRUE))DeleteObject(region);
 SetWindowPos(fly,HWND_TOPMOST,clamp(int(p.x)-w/2,int(b.left+10*s),max(int(b.left+10*s),int(b.right-w-10*s))),b.top+int((top+stripMargin()+7)*s),w,h,SWP_SHOWWINDOW);
 SetForegroundWindow(fly);SetFocus(fly);InvalidateRect(fly,nullptr,FALSE);
}
void drawQuick(){
 const auto t=palette();auto& c=qc;if(!c.begin(fly,t.card))return;
 c.text(ZL(L"Быстрые настройки",L"Quick settings"),rect(22,14,200,40),16,t.ink,true,true);
 Box power=rect(232,15,37,37);c.fill(power,19,t.chips);
 if(hoverQuick==8)c.fill(power,19,t.ink,.12f);
 c.glyph(L"\uE7E8",power,17,t.ink);
 for(int i=0;i<2;i++){
  Box a=rect(277.f+45*i,15,37,37);c.fill(a,19,t.chips);if(i==hoverQuick)c.fill(a,19,t.ink,.12f);
  c.glyph(i?L"\uE711":L"\uE713",a,16,t.ink);
 }
 c.glyph(soundSymbol(),rect(13,68,40,40),19,hoverQuick==2?t.accent:t.ink);
 c.fill(rect(61,85,247,5),2.5f,t.ink,.25f);c.fill(rect(61,85,247*level,5),2.5f,t.accent);
 c.fill(rect(53+247*level,79,17,17),9,t.ink);
 c.text(to_wstring(int(level*100+.5f))+L"%",rect(312,68,57,40),13,t.ink);
 const wchar_t* labels[]={ZL(L"Сеть",L"Network"),L"Bluetooth",ZL(L"Звук",L"Sound"),ZL(L"Уведомления",L"Notifications")};
 const wchar_t* symbols[]={netSymbol(),L"\uE702",soundSymbol(),L"\uEA8F"};
 for(int i=0;i<4;i++){
  float x=17.f+(i%2)*177,y=121.f+(i/2)*67;Box a=rect(x,y,167,57);
  bool active=i==0&&online;
  auto fg=active?accentInk(t.accent):t.ink;
  c.fill(a,skinRadius(28),active?t.accent:t.chips);if(hoverQuick==4+i)c.fill(a,skinRadius(28),fg,.10f);
  c.glyph(symbols[i],rect(x+7,y,36,57),17,fg);
  c.text(labels[i],rect(x+44,y,103,57),13,fg,true,true);
  c.glyph(L"\uE76C",rect(x+142,y,17,57),11,fg);
 }
 c.end();
}
LRESULT CALLBACK quickProc(HWND h,UINT m,WPARAM w,LPARAM l){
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
  if(m==WM_LBUTTONUP&&t==2){
   auto d=audioDevice();if(d&&SUCCEEDED(d->SetMute(!muted,nullptr)))muted=!muted;
   syncPanels();InvalidateRect(h,nullptr,FALSE);return 0;
  }
  if(m==WM_LBUTTONUP&&t>=0&&t!=3){
   dismissQuick();
   if(t==0)post(PreferencesPage);
   else if(t==8)post(PowerPage);
   else if(t>=4&&t<=7){POINT anchor{};GetCursorPos(&anchor);systemPanel(t==4?WNetwork:t==5?WBlue:t==6?WAudio:WNone,anchor);}
  }
  return 0;
 }
 return DefWindowProc(h,m,w,l);
}
