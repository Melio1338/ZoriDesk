#pragma once
// Included in Resident. Hover is optional, a direct click always offers a group.
namespace DockPreview {
constexpr UINT_PTR delay=83,entrance=2;
HWND popup=nullptr;
Canvas canvas;
vector<Win> items;
int slot=-1,hot=-1,offset=0,columns=0,down=-1;
LONG span=0,padPx=0;
bool closeHot=false,closeDown=false;
int wheelDelta=0;
// Keep icon scrolling separate from paging in the thumbnail popup. A stable
// snapshot prevents the foreground window jumping to the head after each step.
struct WheelCycle{
 int index=-1,remainder=0,selected=-1;
 ULONGLONG last=0;
 unsigned generation=0;
 vector<Win> group;
 void reset(){
  index=selected=-1;remainder=0;group.clear();++generation;
 }
 int accumulate(int next,int delta,ULONGLONG now){
  if(next!=index||now-last>1400)reset();
  index=next;last=now;
  remainder+=delta;
  int steps=-remainder/WHEEL_DELTA;
  remainder%=WHEEL_DELTA;
  return steps;
 }
 int advance(int steps,decltype(Win::hwnd) current){
  const int count=int(group.size());
  if(!steps||count<2)return -1;
  if(selected<0){
   for(int i=0;i<count;++i)if(group[i].hwnd==current){selected=i;break;}
   if(selected<0)selected=steps>0?-1:0;
  }
  selected=((selected+steps)%count+count)%count;
  return selected;
 }
} cycle;
bool shouldOpen(bool clicked,int mode,size_t count){
 return count>1?(clicked||mode!=0):count==1&&!clicked&&mode==2;
}
float easeIn(ULONGLONG elapsed,int speed){
 float t=min(1.f,float(elapsed)*max(1,speed)/16500.f);
 return 1-(1-t)*(1-t)*(1-t);
}
Box closeBox(int i){
 return rect((padPx+(i+1)*span)/canvas.s-35,canvas.h-37,26,26);
}
bool onClose(int i,LPARAM p){
 return i>=0&&inside(closeBox(i),GET_X_LPARAM(p)/canvas.s,GET_Y_LPARAM(p)/canvas.s);
}
ULONGLONG leftAt=0;
ULONGLONG began=0;
bool entering=false;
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
void cycleIcon(int index,int delta){
 if(index<0||index>=int(dock.size())||index>=int(running.size())||!running[index]||
    editingBars||opened||menuActive||exiting||!IsWindowVisible(wnd)){cycle.reset();return;}
 const int steps=cycle.accumulate(index,delta,GetTickCount64());
 if(!steps)return;
 if(cycle.group.empty()||!all_of(cycle.group.begin(),cycle.group.end(),valid)){
  const auto app=dock[index];
  const auto generation=++cycle.generation;
  vector<Win> all;
  if(popup&&slot==index&&all_of(items.begin(),items.end(),valid))all=items;
  else refreshWindows(&all);
  // Shell calls can dispatch more input or change the dock while enumerating.
  if(cycle.generation!=generation||editingBars||opened||menuActive||exiting||
     !IsWindowVisible(wnd)||index>=int(dock.size())||dock[index].id!=app.id)return;
  cycle.group.clear();cycle.selected=-1;
  for(const auto& v:all)if(valid(v)&&sameApp(v.app,app)){
   Win entry{};entry.hwnd=v.hwnd;entry.pid=v.pid;entry.tid=v.tid;
   cycle.group.push_back(move(entry));
  }
 }
 int next=cycle.advance(steps,GetForegroundWindow());
 if(next<0)return;
 Win target=cycle.group[next];
 dismiss();
 Switcher::selectWindow(move(target),false);
}
void renderThumbs(float progress){
 LONG shift=LONG(lround(padPx*(1-progress)));
 auto opacity=BYTE(lround(255*progress));
 for(int i=0;i<columns;i++){
  auto& v=items[offset+i];
  if(!v.thumb)continue;
  DWM_THUMBNAIL_PROPERTIES p{};
  p.dwFlags=DWM_TNP_VISIBLE|DWM_TNP_RECTDESTINATION|DWM_TNP_OPACITY;
  p.fVisible=TRUE;p.opacity=opacity;p.rcDestination=v.lastRect;
  OffsetRect(&p.rcDestination,0,shift);
  if(FAILED(DwmUpdateThumbnailProperties(v.thumb,&p))){
   DwmUnregisterThumbnail(v.thumb);v.thumb=nullptr;
   InvalidateRect(popup,nullptr,FALSE);
  }
 }
}
void page(bool animate=false){
 if(entering){KillTimer(popup,entrance);entering=false;}
 unregisterPage();
 RECT client{};GetClientRect(popup,&client);
 bool any=false;
 for(int i=0;i<columns;i++){
  auto& v=items[offset+i];
  if(!valid(v)||FAILED(DwmRegisterThumbnail(popup,v.hwnd,&v.thumb)))continue;
  SIZE size{};
  if(FAILED(DwmQueryThumbnailSourceSize(v.thumb,&size))||size.cx<1||size.cy<1){
   DwmUnregisterThumbnail(v.thumb);v.thumb=nullptr;continue;
  }
  LONG w=span-3*padPx,h=client.bottom-7*padPx;
  float fit=min(float(w)/size.cx,float(h)/size.cy);
  LONG dx=LONG(size.cx*fit),dy=LONG(size.cy*fit);
  LONG x=padPx+i*span+(span-dx)/2,y=2*padPx+(h-dy)/2;
  v.lastRect={x,y,x+dx,y+dy};any=true;
 }
 entering=any&&animate&&animateUI()&&SetTimer(popup,entrance,prefs.frameLimit==3?16:10,nullptr);
 began=GetTickCount64();renderThumbs(entering?0.f:1.f);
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
  KillTimer(h,1);KillTimer(h,entrance);entering=false;unregisterPage();items.clear();canvas.release();
  popup=nullptr;slot=down=hot=-1;leftAt=0;wheelDelta=0;closeHot=closeDown=false;return 0;
 case WM_TIMER:{
  if(wp==entrance){
   if(!entering||h!=popup)return 0;
   float progress=prefs.animations?easeIn(GetTickCount64()-began,prefs.speed):1.f;
   if(progress>=1){entering=false;KillTimer(h,entrance);}
   renderThumbs(progress);
   return 0;
  }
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
  else Switcher::selectWindow(move(v),false);
  return 0;
 }
 case WM_PAINT:{
  PAINTSTRUCT ps;BeginPaint(h,&ps);auto t=palette();
  if(canvas.begin(h,t.dash)){
   canvas.surface(rect(0,0,canvas.w,canvas.h),15,t.accent,.13f);
   float s=canvas.s,unit=span/s;
   for(int i=0;i<columns;i++){
    auto& v=items[offset+i];float x=padPx/s+i*unit;
    canvas.fill(rect(x+2,6,unit-4,canvas.h-12),11,t.ink,hot==i?.15f:.055f);
    if(hot==i)canvas.line(rect(x+2,6,unit-4,canvas.h-12),11,t.accent,1.5f);
    if(!v.thumb)canvas.text(v.app.name,rect(x+10,17,unit-20,canvas.h-68),14,t.ink,true);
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
bool show(int clickedSlot=-1){
 bool clicked=clickedSlot>=0;
 const int index=clicked?clickedSlot:hover;
 if((!clicked&&!prefs.dockPreviews)||editingBars||index<0||index>=int(dock.size())||opened||menuActive||exiting||!IsWindowVisible(wnd))return false;
 if(popup){
  if(!clicked)return false;
  if(index==slot&&items.size()>1&&all_of(items.begin(),items.end(),valid)){
   leftAt=0;return true;
  }
  dismiss();
 }
 if((clicked||prefs.dockPreviews==1)&&index<int(running.size())&&index<int(soleWindows.size())&&soleWindows[index]&&soleWindows[index]==running[index])return false;
 POINT pt{};RECT b{};
 if(!GetWindowRect(wnd,&b))return false;
 if(!clicked){
  if(!GetCursorPos(&pt)||!PtInRect(&b,pt)||at((pt.x-b.left)/c.s)!=index)return false;
  if((GetAsyncKeyState(VK_LBUTTON)|GetAsyncKeyState(VK_RBUTTON))&0x8000)return false;
 }
 // Desktop COM calls can pump messages while collecting the snapshot.
 const auto app=dock[index];
 vector<Win> all;refreshWindows(&all);
 if(editingBars||popup||(!clicked&&hover!=index)||index>=int(dock.size())||opened||menuActive||exiting||
    !IsWindowVisible(wnd)||!sameApp(app,dock[index]))return clicked;
 all.erase(remove_if(all.begin(),all.end(),[&](const Win& v){return v.app.id.empty()||!sameApp(v.app,app)||!valid(v);}),all.end());
 if(!shouldOpen(clicked,prefs.dockPreviews,all.size()))return false;
 MONITORINFO mi{sizeof mi};if(!GetMonitorInfo(MonitorFromWindow(wnd,MONITOR_DEFAULTTONEAREST),&mi))return false;
 auto mon=mi.rcWork;auto dpi=GetDpiForWindow(wnd);
 auto px=[&](int n)->LONG{return MulDiv(n,dpi,96);};
 padPx=px(8);span=px(212);
 columns=min({4,int(all.size()),int((mon.right-mon.left-4*padPx)/span)});
 LONG w=columns*span+2*padPx,h=px(166);
 if(columns<1||b.top-h-padPx<mon.top)return false;
 LONG x=clamp(b.left+LONG((10+pitch*(index+.5f))*c.s)-w/2,mon.left+padPx,mon.right-w-padPx);
 WNDCLASS wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandle(nullptr);wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
 wc.lpszClassName=L"ZoriDeskDockPreview";
 if(!RegisterClass(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
 popup=CreateWindowEx(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TOPMOST,wc.lpszClassName,L"ZoriDesk",WS_POPUP,x,b.top-h-padPx,w,h,wnd,nullptr,wc.hInstance,nullptr);
 if(!popup)return false;
 items=move(all);slot=index;offset=0;
 auto shape=CreateRoundRectRgn(0,0,w+1,h+1,px(28),px(28));
 if(shape&&!SetWindowRgn(popup,shape,FALSE))DeleteObject(shape);
 if(!SetTimer(popup,1,85,nullptr)){dismiss();return false;}
 page(true);ShowWindow(popup,SW_SHOWNOACTIVATE);
 return true;
}
}
