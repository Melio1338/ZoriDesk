#pragma once
#include "traybridge.h"
// This UI lives entirely in the on-demand tray helper. Explorer still owns
// the icons, their hit targets, tooltip windows and context menus.
namespace TrayCard {
constexpr wchar_t cls[]=L"ZoriDeskTray";
struct Geometry {
 RECT card{},native{};
 bool xaml=false;
 bool calculate(POINT anchor,RECT bounds,SIZE popup,float scale){
  auto px=[&](float n){return LONG(lround(n*scale));};
  LONG inset=xaml?px(13):0;
  auto panelW=max(px(204),popup.cx+px(26)-2*inset),panelH=popup.cy+px(59)-2*inset;
  if(popup.cx<=0||popup.cy<=0||panelW+px(12)>bounds.right-bounds.left||panelH+px(12)>bounds.bottom-bounds.top)return false;
  LONG x=clamp(anchor.x-panelW/2,bounds.left+px(6),bounds.right-panelW-px(6));
  LONG y=clamp(anchor.y+px(8),bounds.top+px(6),bounds.bottom-panelH-px(6));
  card={x,y,x+panelW,y+panelH};
  LONG nx=x+(panelW-popup.cx)/2,ny=y+px(46)-inset;
  native={nx,ny,nx+popup.cx,ny+popup.cy};
  return true;
 }
};
struct Card{
 Canvas c;StripLayer layer;
 HWND hwnd=nullptr,popup=nullptr,owner=nullptr;
 Geometry geo;
 POINT anchorPoint{};
 int hot=-1,pressed=-1;
 bool done=false;
 Box setting()const{return rect(c.w-42,7,32,32);}
 Box stock()const{return rect(c.w-122,8,74,30);}
 int at(POINT pt){
  float x=pt.x/c.s,y=pt.y/c.s;
  if(inside(setting(),x,y))return -2;
  if(inside(stock(),x,y))return -3;
  return -1;
 }
 void paint(){
  auto t=palette();
  if(!layer.begin(hwnd,c)){done=true;return;}
  c.fill(rect(0,0,c.w,c.h),skinRadius(21),t.card);c.surface(rect(0,0,c.w,c.h),skinRadius(21),t.accent,.14f);
  c.rt->DrawRoundedRectangle(D2D1::RoundedRect(rect(.5f,.5f,c.w-1,c.h-1),skinRadius(21),skinRadius(21)),c.color(t.ink,.13f),1);
  c.text(ZL(L"Трей",L"Tray"),rect(16,7,c.w-142,32),15,t.ink,true,true);
  c.fill(setting(),skinRadius(16),t.ink,hot==-2?.15f:.06f);
  c.glyph(L"\uE713",setting(),15,t.ink);
  c.fill(stock(),skinRadius(14),t.ink,hot==-3?.15f:.07f);
  c.text(L"Windows",stock(),12,t.sub,true);
  if(FAILED(c.rt->EndDraw())){done=true;return;}
  // Keep the entire live Explorer grid interactive, including rearrangements,
  // scaled glyphs and changing row layouts. No per-icon cutouts or UIA polling.
  GdiFlush();
  const auto& r=geo.native;
  int left=r.left-geo.card.left,top=r.top-geo.card.top;
  int widthPx=r.right-r.left,heightPx=r.bottom-r.top;
  if(left<0||top<0||left+widthPx>layer.size.cx||top+heightPx>layer.size.cy){done=true;return;}
  // The XAML island includes a transparent shadow gutter on Windows 11.
  // Cover it with the card, leaving Explorer's button area untouched.
  int inset=geo.xaml?min(int(lround(13*c.s)),min(widthPx,heightPx)/4):0;
  int radius=min(inset,int(lround(9*c.s)));
  for(int y=inset;y<heightPx-inset;y++){
   double dy=max(0.,radius+.0+inset-min(y+.5,heightPx-y-.5));
   int edge=inset+int(lround(radius-sqrt(max(0.,radius*radius-dy*dy))));
   fill_n(static_cast<DWORD*>(layer.pixels)+(top+y)*layer.size.cx+left+edge,widthPx-2*edge,DWORD(0));
  }
  POINT src{};BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
  if(!UpdateLayeredWindow(hwnd,nullptr,nullptr,&layer.size,layer.dc,&src,0,&blend,ULW_ALPHA))done=true;
 }
 static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
  if(m==WM_NCCREATE)SetWindowLongPtr(h,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCT*)l)->lpCreateParams);
  auto p=(Card*)GetWindowLongPtr(h,GWLP_USERDATA);if(!p)return DefWindowProc(h,m,w,l);
  if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
  if(m==WM_PAINT){PAINTSTRUCT ps;BeginPaint(h,&ps);EndPaint(h,&ps);return 0;}
  if(m==WM_CLOSE||m==WM_DISPLAYCHANGE||m==WM_ENDSESSION){p->done=true;return 0;}
  if(m==WM_TIMER){
   RECT r{};
   DWORD cloaked=0;DwmGetWindowAttribute(p->popup,DWMWA_CLOAKED,&cloaked,sizeof(cloaked));
   if(cloaked||!IsWindowVisible(p->popup)||!GetWindowRect(p->popup,&r)||
      (p->owner&&!IsWindow(p->owner))){p->done=true;return 0;}
   if(!EqualRect(&r,&p->geo.native)){
    MONITORINFO mi{sizeof mi};
    if(!GetMonitorInfoW(MonitorFromPoint(p->anchorPoint,MONITOR_DEFAULTTONEAREST),&mi)||
       !p->geo.calculate(p->anchorPoint,mi.rcMonitor,{r.right-r.left,r.bottom-r.top},p->c.s)){p->done=true;return 0;}
    auto g=p->geo;
    if(!EqualRect(&r,&g.native))SetWindowPos(p->popup,nullptr,g.native.left,g.native.top,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER|SWP_ASYNCWINDOWPOS);
    SetWindowPos(h,HWND_TOPMOST,g.card.left,g.card.top,g.card.right-g.card.left,g.card.bottom-g.card.top,SWP_NOACTIVATE);
    p->paint();
   }
   POINT cursor{};
   if(GetCursorPos(&cursor)){
    ScreenToClient(h,&cursor);auto i=p->at(cursor);
    if(i!=p->hot){p->hot=i;p->paint();}
   }
   return 0;
  }
  if(m==WM_LBUTTONDOWN||m==WM_LBUTTONUP){
   int i=p->at({GET_X_LPARAM(l),GET_Y_LPARAM(l)});
   if(m==WM_LBUTTONDOWN){p->pressed=i;return 0;}
   if(i==p->pressed&&(i==-2||i==-3)){
    p->done=true;
    if(i==-2&&p->owner)PostMessage(p->owner,command,WidgetPage,0);
   }
   p->pressed=-1;return 0;
  }
  return DefWindowProc(h,m,w,l);
 }
 void run(POINT anchor,HWND nativePopup){
  anchorPoint=anchor;popup=nativePopup;owner=FindWindowW(controlClass,nullptr);
  MONITORINFO mi{sizeof mi};if(!GetMonitorInfoW(MonitorFromPoint(anchor,MONITOR_DEFAULTTONEAREST),&mi))return;
  auto instance=GetModuleHandle(nullptr);
  WNDCLASS wc{};wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpfnWndProc=proc;wc.lpszClassName=cls;wc.hInstance=instance;
  if(!RegisterClass(&wc))return;
  hwnd=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_LAYERED,cls,L"ZoriDesk Tray",WS_POPUP,anchor.x,anchor.y,1,1,nullptr,nullptr,instance,this);
  if(!hwnd)return;
  auto s=GetDpiForWindow(hwnd)/96.f;
  wchar_t type[96]{};GetClassNameW(popup,type,96);
  geo.xaml=!wcscmp(type,L"TopLevelWindowForOverflowXamlIsland");
  bool positioned=false;
  // Explorer may reposition its visible XAML island during its initial
  // transition or change its size as it moves to another monitor.
  for(int pass=0;pass<7;pass++){
   if(pass)Sleep(pass==1?65:45);
   RECT r{};if(!IsWindowVisible(popup)||!GetWindowRect(popup,&r))break;
   if(!geo.calculate(anchor,mi.rcMonitor,{r.right-r.left,r.bottom-r.top},s))continue;
   if(EqualRect(&r,&geo.native)){if(pass<1)continue;positioned=true;break;}
   SetWindowPos(popup,nullptr,geo.native.left,geo.native.top,0,0,SWP_ASYNCWINDOWPOS|SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOZORDER);
  }
  if(positioned){
   SetPropW(hwnd,L"ZoriDeskTrayMode",HANDLE(INT_PTR(3)));
   RECT current{};
   if(IsWindowVisible(popup)&&GetWindowRect(popup,&current)&&EqualRect(&current,&geo.native)){
    DWORD style=SWP_NOACTIVATE;
    SetWindowPos(hwnd,HWND_TOPMOST,geo.card.left,geo.card.top,geo.card.right-geo.card.left,geo.card.bottom-geo.card.top,style);
    paint();
    if(!done&&SetTimer(hwnd,1,80,nullptr)){
     SetWindowPos(hwnd,HWND_TOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
     MSG msg{};
     while(!done&&GetMessage(&msg,nullptr,0,0)>0){
      TranslateMessage(&msg);DispatchMessage(&msg);
     }
     KillTimer(hwnd,1);
    }
   }
  }
  RemovePropW(hwnd,L"ZoriDeskTrayMode");DestroyWindow(hwnd);hwnd=nullptr;
 }
};
}
inline int showNativeTray(POINT at){
 if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 3;
 HWND popup=nullptr;int code=TrayBridge::open(popup);
 if(code==0&&graphics()){
  auto base=dataFolder();
  if(!base.empty()){
   settingsPath=base+L"\\settings.ini";
   settingsIO(false);if(prefs.customTheme)CustomTheme::reload();
  }
  TrayCard::Card{}.run(at,popup);
  formats.clear();fonts.Reset();factory.Reset();wic.Reset();
 }
 CoUninitialize();return code;
}
