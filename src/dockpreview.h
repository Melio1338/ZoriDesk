#pragma once
// Included in Resident. Only a deliberate hover allocates thumbnails.
namespace DockPreview {
constexpr UINT_PTR delay=83;
HWND popup=nullptr;
Canvas canvas;
vector<Win> items;
int slot=-1,hot=-1,offset=0,columns=0,down=-1;
LONG span=0,padPx=0;
bool closeHot=false,closeDown=false;
int wheelDelta=0;
Box closeBox(int i){
 return rect((padPx+(i+1)*span)/canvas.s-35,canvas.h-37,26,26);
}
bool onClose(int i,LPARAM p){
 return i>=0&&inside(closeBox(i),GET_X_LPARAM(p)/canvas.s,GET_Y_LPARAM(p)/canvas.s);
}
ULONGLONG leftAt=0;
bool contains(POINT pt){
 RECT r{};
 return popup&&GetWindowRect(popup,&r)&&PtInRect(&r,pt);
}
void unregisterPage(){
 for(auto& v:items)if(v.thumb){DwmUnregisterThumbnail(v.thumb);v.thumb=nullptr;}
}
void dismiss(){
 if(wnd)KillTimer(wnd,delay);
 if(popup)DestroyWindow(popup);
}
bool valid(const Win& v){
 DWORD pid=0;
 return GetWindowThreadProcessId(v.hwnd,&pid)==v.tid&&pid==v.pid&&IsWindowVisible(v.hwnd);
}
void page(){
 unregisterPage();
 RECT client{};GetClientRect(popup,&client);
 for(int i=0;i<columns;i++){
  auto& v=items[offset+i];
  if(!valid(v)||FAILED(DwmRegisterThumbnail(popup,v.hwnd,&v.thumb)))continue;
  SIZE size{};
  if(FAILED(DwmQueryThumbnailSourceSize(v.thumb,&size))||size.cx<1||size.cy<1)continue;
  LONG w=span-3*padPx,h=client.bottom-7*padPx;
  float fit=min(float(w)/size.cx,float(h)/size.cy);
  LONG dx=LONG(size.cx*fit),dy=LONG(size.cy*fit);
  LONG x=padPx+i*span+(span-dx)/2,y=2*padPx+(h-dy)/2;
  DWM_THUMBNAIL_PROPERTIES p{};
  p.dwFlags=DWM_TNP_VISIBLE|DWM_TNP_RECTDESTINATION|DWM_TNP_OPACITY;
  p.fVisible=TRUE;p.opacity=255;p.rcDestination={x,y,x+dx,y+dy};
  DwmUpdateThumbnailProperties(v.thumb,&p);
 }
 closeHot=closeDown=false;down=hot=-1;InvalidateRect(popup,nullptr,FALSE);
}
int hitAt(int x){
 if(x<padPx||span<=0)return -1;
 int i=(x-padPx)/span;return i<columns?i:-1;
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
 case WM_ERASEBKGND:return 1;
 case WM_DESTROY:
  KillTimer(h,1);unregisterPage();items.clear();canvas.release();
  popup=nullptr;slot=down=hot=-1;leftAt=0;wheelDelta=0;closeHot=closeDown=false;return 0;
 case WM_TIMER:{
  POINT p{};
  if(editingBars||opened||exiting||menuActive||!IsWindowVisible(wnd)||!GetCursorPos(&p)||
     any_of(items.begin()+offset,items.begin()+offset+columns,[](const Win& v){return !valid(v);})){
   dismiss();return 0;
  }
  if(contains(p)||hover==slot)leftAt=0;
  else if(!leftAt)leftAt=GetTickCount64();
  else if(GetTickCount64()-leftAt>=150)dismiss();
  return 0;
 }
 case WM_MOUSEWHEEL:{
  wheelDelta+=GET_WHEEL_DELTA_WPARAM(wp);
  int steps=wheelDelta/WHEEL_DELTA;wheelDelta%=WHEEL_DELTA;
  int next=clamp(offset-steps,0,int(items.size())-columns);
  if(next!=offset){offset=next;page();}
  return 0;
 }
 case WM_MOUSEMOVE:{
  int i=hitAt(GET_X_LPARAM(lp));
  bool cross=onClose(i,lp);
  if(hot!=i||cross!=closeHot){hot=i;closeHot=cross;InvalidateRect(h,nullptr,FALSE);}
  TRACKMOUSEEVENT e{sizeof e,TME_LEAVE,h,0};TrackMouseEvent(&e);
  return 0;
 }
 case WM_MOUSELEAVE:case WM_CANCELMODE:
  hot=down=-1;closeHot=closeDown=false;InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_LBUTTONDOWN:down=hitAt(GET_X_LPARAM(lp));closeDown=onClose(down,lp);return 0;
 case WM_LBUTTONUP:{
  int i=hitAt(GET_X_LPARAM(lp));
  bool close=onClose(i,lp);
  bool accept=i>=0&&i==down&&close==closeDown;
  down=-1;closeDown=false;
  if(!accept)return 0;
  auto v=items[offset+i];
  if(!valid(v)||!desks.here(v.hwnd)||popup!=h||!valid(v))return 0;
  dismiss();
  if(!valid(v))return 0;
  if(close){PostMessageW(v.hwnd,WM_CLOSE,0,0);schedule();}
  else{if(IsIconic(v.hwnd))ShowWindowAsync(v.hwnd,SW_RESTORE);SetForegroundWindow(v.hwnd);}
  return 0;
 }
 case WM_PAINT:{
  PAINTSTRUCT ps;BeginPaint(h,&ps);auto t=palette();
  if(canvas.begin(h,t.dash)){
   float s=canvas.s,unit=span/s;
   for(int i=0;i<columns;i++){
    auto& v=items[offset+i];float x=padPx/s+i*unit;
    canvas.fill(rect(x+2,6,unit-4,canvas.h-12),11,t.ink,hot==i?.15f:.055f);
    if(hot==i)canvas.line(rect(x+2,6,unit-4,canvas.h-12),11,t.accent,1.5f);
    wstring caption=v.title;
    if(int(items.size())>columns)caption=to_wstring(offset+i+1)+L"/"+to_wstring(items.size())+L"  "+caption;
    canvas.text(caption,rect(x+10,canvas.h-37,unit-49,26),12,t.ink,true,true);
    auto cross=closeBox(i);
    if(hot==i&&closeHot)canvas.fill(cross,13,0xda414d);
    canvas.glyph(L"\uE711",cross,11,hot==i&&closeHot?0xffffff:t.ink);
   }
   canvas.end();
  }
  EndPaint(h,&ps);return 0;
 }
 }
 return DefWindowProc(h,msg,wp,lp);
}
void show(){
 if(!prefs.dockPreviews||editingBars||popup||hover<0||hover>=int(dock.size())||opened||menuActive||exiting||!IsWindowVisible(wnd))return;
 POINT pt{};RECT b{};
 if(!GetCursorPos(&pt)||!GetWindowRect(wnd,&b)||!PtInRect(&b,pt)||at((pt.x-b.left)/c.s)!=hover)return;
 if((GetAsyncKeyState(VK_LBUTTON)|GetAsyncKeyState(VK_RBUTTON))&0x8000)return;
 // Desktop COM calls can pump messages while collecting the snapshot.
 const int index=hover;const auto app=dock[index];
 vector<Win> all;refreshWindows(&all);
 if(editingBars||popup||hover!=index||index>=int(dock.size())||opened||menuActive||exiting||
    !IsWindowVisible(wnd)||!sameApp(app,dock[index]))return;
 all.erase(remove_if(all.begin(),all.end(),[&](const Win& v){return v.app.id.empty()||!sameApp(v.app,app);}),all.end());
 if(all.empty()||!prefs.dockPreviews||(prefs.dockPreviews==1&&all.size()<2))return;
 MONITORINFO mi{sizeof mi};if(!GetMonitorInfo(MonitorFromWindow(wnd,MONITOR_DEFAULTTONEAREST),&mi))return;
 auto mon=mi.rcWork;auto dpi=GetDpiForWindow(wnd);
 auto px=[&](int n)->LONG{return MulDiv(n,dpi,96);};
 padPx=px(8);span=px(212);
 columns=min({4,int(all.size()),int((mon.right-mon.left-4*padPx)/span)});
 LONG w=columns*span+2*padPx,h=px(166);
 if(columns<1||b.top-h-padPx<mon.top)return;
 LONG x=clamp(b.left+LONG((10+pitch*(hover+.5f))*c.s)-w/2,mon.left+padPx,mon.right-w-padPx);
 WNDCLASS wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandle(nullptr);wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
 wc.lpszClassName=L"ZoriDeskDockPreview";
 if(!RegisterClass(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;
 popup=CreateWindowEx(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST,wc.lpszClassName,L"ZoriDesk",WS_POPUP,x,b.top-h-padPx,w,h,wnd,nullptr,wc.hInstance,nullptr);
 if(!popup)return;
 items=move(all);slot=hover;offset=0;
 auto shape=CreateRoundRectRgn(0,0,w+1,h+1,px(28),px(28));
 if(shape&&!SetWindowRgn(popup,shape,FALSE))DeleteObject(shape);
 if(!SetTimer(popup,1,85,nullptr)){dismiss();return;}
 page();ShowWindow(popup,SW_SHOWNOACTIVATE);
}
}
