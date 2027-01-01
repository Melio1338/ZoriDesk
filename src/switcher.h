#pragma once
#include <atomic>
namespace Switcher{
constexpr UINT msg=WM_APP+88;
HWND wnd{};
Canvas c;
vector<Win> list;
int pos=0,slots=1;
int wheelRemainder=0;
HWND pressedCard{};
HWND hotClose{};
bool pressedClose=false,closeOnly=false;
ULONGLONG blockClickUntil=0;
HMONITOR monitor{};
float pitch=238;
bool live=false;
float originX(){return (c.w-slots*pitch+8)*.5f;}
void release(Win& v){if(v.thumb){DwmUnregisterThumbnail(v.thumb);v.thumb=nullptr;}}
bool onScreen(HWND h){return !monitor||MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST)==monitor;}
bool sameWindow(const Win& item){
 DWORD pid=0;
 return IsWindowVisible(item.hwnd)&&GetWindowThreadProcessId(item.hwnd,&pid)==item.tid&&pid==item.pid;
}
bool alive(const Win& item){return sameWindow(item)&&onScreen(item.hwnd);}
int advance(int origin,int count,int dir){
 if(count<=0)return -1;
 int next=(origin+dir)%count;
 return next<0?next+count:next;
}
int firstSlot(){return clamp(pos-slots/2,0,max(0,int(list.size())-slots));}
int cardAt(float x,float y){
 x-=originX();y-=15;
 if(pitch<=8||x<0||x>=slots*pitch||fmodf(x,pitch)>=pitch-8||y<0||y>=182)return -1;
 int index=firstSlot()+int(x/pitch);
 return index<int(list.size())?index:-1;
}
// Keep the button below the DWM preview, which is composited above Direct2D.
constexpr float closeY=166,closeRadius=14;
float closeX(float left){return left+pitch-34;}
bool onClose(int index,float x,float y){
 if(index<0||pitch<120)return false;
 float dx=x-closeX(originX()+(index-firstSlot())*pitch),dy=y-closeY;
 return dx*dx+dy*dy<=closeRadius*closeRadius;
}
void cancelPress(){pressedCard=nullptr;pressedClose=false;}
void startClick(float x,float y){
 cancelPress();
 int i=cardAt(x,y);
 if(i<0||GetTickCount64()<blockClickUntil)return;
 pressedCard=list[i].hwnd;
 pressedClose=onClose(i,x,y);
}
// Return an index only for a regular activation. Never turn a failed close
// into a selection, or allow a second click to close the next card.
int finishClick(float x,float y){
 int i=cardAt(x,y);
 bool close=pressedClose;
 bool same=i>=0&&pressedCard&&pressedCard==list[i].hwnd&&close==onClose(i,x,y);
 cancelPress();
 if(!same)return -1;
 if(!close)return i;
 auto target=list[i];auto panel=wnd;
 if(!panel||!target.pid||!target.tid||!alive(target)||!desks.here(target.hwnd))return -1;
 // Desktop COM calls may process messages. Validate the snapshot again.
 if(wnd!=panel||menuActive||opened||i!=cardAt(x,y)||list[i].hwnd!=target.hwnd||
    !IsWindowEnabled(target.hwnd)||!alive(target))return -1;
 if(PostMessage(target.hwnd,WM_CLOSE,0,0)){
  closeOnly=true;hotClose=nullptr;
  blockClickUntil=GetTickCount64()+GetDoubleClickTime();
 }
 return -1;
}
void navigation(){
 cancelPress();hotClose=nullptr;closeOnly=false;blockClickUntil=0;
}
bool scroll(int delta){
 wheelRemainder+=delta;
 int steps=wheelRemainder/WHEEL_DELTA;
 wheelRemainder%=WHEEL_DELTA;
 if(!steps||list.size()<2)return false;
 int before=pos;
 pos=advance(pos,int(list.size()),-steps);
 return before!=pos;
}
// A separately listed owned app (WS_EX_APPWINDOW) can itself hold focus.
// Fall back to the root owner only when the foreground is an unlisted popup.
int initialSelection(HWND current,HWND root,int dir){
 int origin=dir>0?-1:0;
 for(int i=0;i<int(list.size());i++){
  if(list[i].hwnd==current){origin=i;break;}
  if(list[i].hwnd==root)origin=i;
 }
 return advance(origin,int(list.size()),dir);
}
// Keep the selected HWND when other windows disappear. If the selection
// itself closed, keyboard navigation continues at the next surviving card.
bool pruneClosed(){
 int before=int(list.size());
 for(int i=before-1;i>=0;--i)if(!alive(list[i])){
  release(list[i]);list.erase(list.begin()+i);
  if(i<pos)--pos;
 }
 if(int(list.size())==before)return false;
 pos=list.empty()?0:min(pos,int(list.size())-1);
 slots=min(slots,int(list.size()));
 return true;
}
// SW_RESTORE is queued on the target thread. Check progress briefly after
// Alt is released. Never redirect a later user action to the old selection.
constexpr UINT_PTR focusTimer=313;
// The hook only counts presses. Key releases from the current Alt+Tab chord
// and ordinary mouse movement must not cancel asynchronous restoration.
std::atomic<unsigned> pressEpoch{0};
std::atomic<bool> nativeMode{false};
struct PendingFocus{
 Win item{};
 HWND previous{};
 unsigned epoch{};
 ULONGLONG began{};
 int attempts{};
 bool restoreRetried{};
} focus;
void cancelFocus(){
 if(!focus.item.hwnd)return;
 KillTimer(control,focusTimer);
 focus={};
}
HWND destination(HWND owner){
 if(IsWindowEnabled(owner))return owner;
 HWND dialog=GetLastActivePopup(owner);
 return dialog!=owner&&IsWindowVisible(dialog)&&IsWindowEnabled(dialog)?dialog:nullptr;
}
bool mousePressed(){
 for(int k:{VK_LBUTTON,VK_RBUTTON,VK_MBUTTON,VK_XBUTTON1,VK_XBUTTON2})
  if(GetAsyncKeyState(k)&0x8000)return true;
 return false;
}
void verifyFocus(){
 // Desktop COM calls can dispatch messages. Take a snapshot first and do
 // not use it if another selection replaced the pending one.
 const auto owner=focus.item.hwnd;
 if(!owner)return;
 const auto epoch=focus.epoch;
 const auto began=focus.began;
 const bool here=desks.here(owner);
 if(focus.item.hwnd!=owner||epoch!=focus.epoch||began!=focus.began)return;
 auto age=GetTickCount64()-began;
 if(!here||wnd||opened||menuActive||age>=720||epoch!=pressEpoch.load()||
    mousePressed()||!sameWindow(focus.item)){cancelFocus();return;}
 // A restored window can move to another monitor. Identity is now more
 // important than its transient rectangle.
 auto current=GetForegroundWindow();
 auto dest=destination(owner);
 if(current&&current!=focus.previous&&current!=owner&&current!=dest){
  cancelFocus();return;
 }
 auto minimized=IsIconic(owner)?owner:(dest&&IsIconic(dest)?dest:nullptr);
 if(minimized){
  if(!focus.restoreRetried&&age>=175){
   focus.restoreRetried=true;
   ShowWindowAsync(minimized,SW_RESTORE);
  }
  return;
 }
 if(!dest)return; // disabled owner, dialog still being created
 if(current==dest){cancelFocus();return;}
 if(++focus.attempts>=3)cancelFocus();
 SetForegroundWindow(dest);
 if(focus.item.hwnd==owner&&GetForegroundWindow()==dest)cancelFocus();
}
void selectWindow(Win target,bool fromSwitcher=true){
 cancelFocus();
 unsigned epoch=pressEpoch.load();
 if(!target.hwnd||!(fromSwitcher?alive(target):sameWindow(target))||!desks.here(target.hwnd)||
    !sameWindow(target)||epoch!=pressEpoch.load()||wnd||opened||menuActive)return;
 HWND owner=target.hwnd,previous=GetForegroundWindow();
 auto began=GetTickCount64();
 if(IsIconic(owner))ShowWindowAsync(owner,SW_RESTORE);
 auto dest=destination(owner);
 if(dest){
  if(dest!=owner&&IsIconic(dest))ShowWindowAsync(dest,SW_RESTORE);
  SetForegroundWindow(dest);
  if(GetForegroundWindow()==dest&&!IsIconic(dest)&&!IsIconic(owner))return;
 }
 if(epoch!=pressEpoch.load()||focus.item.hwnd)return;
 focus={move(target),previous,epoch,began,0,false};
 if(!SetTimer(control,focusTimer,45,nullptr))cancelFocus();
}
void end(bool commit,bool exact=false){
 // Releasing Alt after closing a card should not steal focus from a save
 // dialog. A new navigation command or deliberate card click opts back in.
 if(!exact&&(pressedClose||closeOnly))commit=false;
 if(!commit)cancelFocus();
 if(!wnd)return;
 if(commit&&!exact)pruneClosed();
 for(auto& v:list)release(v);
 live=false;wheelRemainder=0;navigation();
 Win target{};
 if(commit&&pos>=0&&pos<int(list.size()))target=move(list[pos]);
 auto old=wnd;wnd=nullptr;KillTimer(old,1);
 DestroyWindow(old);c.release();list.clear();pos=0;
 if(!opened)trimIcons(true);
 if(commit)selectWindow(move(target));
}
bool preview(Win& v,float x){
 if(!live)return false;
 if(!alive(v)){release(v);return false;}
 if(!v.thumb){
  if(FAILED(DwmRegisterThumbnail(wnd,v.hwnd,&v.thumb)))return false;
  v.lastRect={};
  if(FAILED(DwmQueryThumbnailSourceSize(v.thumb,&v.size))||v.size.cx<=0||v.size.cy<=0){release(v);return false;}
 }
 float k=min((pitch-32)/v.size.cx,112.f/v.size.cy);
 float w=k*v.size.cx,h=k*v.size.cy,left=x+(pitch-8-w)*.5f,top=81-h*.5f;
 auto px=[](float a){return LONG(lround(a*c.s));};
 DWM_THUMBNAIL_PROPERTIES p{};
 p.dwFlags=DWM_TNP_VISIBLE|DWM_TNP_RECTDESTINATION;
 p.fVisible=TRUE;p.rcDestination={px(left),px(top),px(left+w),px(top+h)};
 // Live thumbnails update their own content. Moving the selection highlight
 // or loading an icon does not move the preview on the compositor.
 if(EqualRect(&v.lastRect,&p.rcDestination))return true;
 if(FAILED(DwmUpdateThumbnailProperties(v.thumb,&p))){release(v);return false;}
 v.lastRect=p.rcDestination;
 return true;
}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_CLOSE){if(h==wnd)end(false);return 0;}
 if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
 if(m==WM_MOUSEWHEEL&&h==wnd){
  if(scroll(GET_WHEEL_DELTA_WPARAM(w))){navigation();InvalidateRect(h,nullptr,FALSE);}
  return 0;
 }
 if(h==wnd&&(m==WM_MOUSELEAVE||m==WM_CANCELMODE||m==WM_CAPTURECHANGED)){
  cancelPress();hotClose=nullptr;InvalidateRect(h,nullptr,FALSE);return 0;
 }
 if(m==WM_MOUSEMOVE&&h==wnd){
  float x=GET_X_LPARAM(l)/c.s,y=GET_Y_LPARAM(l)/c.s;
  int i=cardAt(x,y);
  HWND over=onClose(i,x,y)?list[i].hwnd:nullptr;
  if(over!=hotClose){
   hotClose=over;
   if(over){TRACKMOUSEEVENT tm{sizeof tm,TME_LEAVE,h,0};TrackMouseEvent(&tm);}
   InvalidateRect(h,nullptr,FALSE);
  }
  if(pressedClose&&pressedCard!=over)cancelPress();
  if(over)SetCursor(LoadCursor(nullptr,IDC_HAND));
  return 0;
 }
 if(m==WM_LBUTTONDOWN&&h==wnd){
  startClick(GET_X_LPARAM(l)/c.s,GET_Y_LPARAM(l)/c.s);
  if(pressedCard){TRACKMOUSEEVENT tm{sizeof tm,TME_LEAVE,h,0};TrackMouseEvent(&tm);}
  return 0;
 }
 if(m==WM_LBUTTONUP&&h==wnd){
  int i=finishClick(GET_X_LPARAM(l)/c.s,GET_Y_LPARAM(l)/c.s);
  if(i>=0){pos=i;end(true,true);}
  else if(h==wnd)InvalidateRect(h,nullptr,FALSE);
  return 0;
 }
 if(m==WM_TIMER&&h==wnd&&w==1){
  if(!(GetAsyncKeyState(VK_MENU)&0x8000)){end(true);return 0;}
  if(!live){live=true;InvalidateRect(h,nullptr,FALSE);}
  if(pruneClosed()){
   hotClose=nullptr;cancelPress();
   if(list.empty()){end(false);return 0;}
   InvalidateRect(h,nullptr,FALSE);
  }
  return 0;
 }
 if(m==WM_PAINT&&h==wnd){
  PAINTSTRUCT ps;BeginPaint(h,&ps);auto t=palette();
  if(pos>=0&&pos<int(list.size())&&c.begin(h,t.card)){
   c.surface(rect(0,0,c.w,c.h),skinRadius(21),t.accent,.09f);
   int start=firstSlot();
   for(int j=0;j<int(list.size());j++)if(j<start||j>=start+slots)release(list[j]);
   for(int i=0;i<slots;i++){
    float x=originX()+i*pitch;auto& v=list[start+i];auto& a=v.app;
    Box b=rect(x,15,pitch-8,182);bool selected=start+i==pos;
    c.fill(b,skinRadius(18),selected?t.accent:t.ink,selected?.16f:.04f);
    if(selected){c.line(b,skinRadius(18),t.accent,2);c.fill(rect(x+pitch*.5f-22,190,36,3),2,t.accent);}
    if(!preview(v,x))drawIcon(a,rect(x+(pitch-62)/2,54,54,54),int(54*c.s),&c);
    drawIcon(a,rect(x+12,155,26,26),int(26*c.s),&c);
    float textWidth=pitch>=120?pitch-100:max(1.f,pitch-65);
    c.text(v.title,rect(x+46,143,textWidth,25),14,t.ink,true,true);
    c.text(a.name,rect(x+46,166,textWidth,22),12,t.sub,false,true);
    if(pitch>=120){
     auto close=rect(closeX(x)-closeRadius,closeY-closeRadius,2*closeRadius,2*closeRadius);
     bool hot=hotClose==v.hwnd;
     c.fill(close,closeRadius,hot?0xc93d50:t.ink,hot?1.f:.08f);
     c.glyph(L"\uE711",close,12,hot?0xffffff:t.ink);
    }
   }
   c.text(list[pos].title,rect(21,203,c.w-110,32),14,t.ink,true,true);
   c.text(to_wstring(pos+1)+L" / "+to_wstring(list.size()),rect(c.w-85,203,73,32),13,t.sub,true);
   c.end();
  }
  EndPaint(h,&ps);return 0;
 }
 return DefWindowProc(h,m,w,l);
}
void step(int dir){
 if(dir>=3&&dir<=6){
  if(wnd&&!list.empty()){
   navigation();
   pos=dir==3?0:dir==4?int(list.size())-1:advance(pos,int(list.size()),dir==5?-1:1);
   InvalidateRect(wnd,nullptr,FALSE);
  }
  return;
 }
 if(!dir||dir==2){end(!dir);return;}
 cancelFocus();
 if(menuActive||nativeMode||(dir!=-1&&dir!=1))return;
 if(!wnd){
  auto current=opened?previous:GetForegroundWindow();
  if(opened)hide(false);
  auto root=current?GetAncestor(current,GA_ROOTOWNER):nullptr;
  POINT pt{};
  monitor=GetCursorPos(&pt)?MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST):MonitorFromWindow(current,MONITOR_DEFAULTTOPRIMARY);
  MONITORINFO mi{sizeof mi};if(!GetMonitorInfo(monitor,&mi))return;
  if(prefs.switchMode==1)monitor=nullptr;
  std::vector<Win> snapshot;
  desks.refresh();refreshWindows(&snapshot,monitor);
  if(wnd||menuActive||opened)return;
  list=move(snapshot);
  if(list.empty())return;
  for(auto& v:list){
   auto& a=v.app;
   auto match=find_if(apps.begin(),apps.end(),[&](const App& entry){return !a.id.empty()&&entry.id==a.id;});
   if(match!=apps.end()&&!match->name.empty())a.name=match->name;
   else if(a.name.size()>4&&!_wcsicmp(a.name.c_str()+a.name.size()-4,L".lnk"))a.name.resize(a.name.size()-4);
   else if(a.id.empty()||a.id.find(L'\\')==wstring::npos||a.name.find(L'!')!=wstring::npos)a.name=L"";
   if(a.name.empty()||a.name==v.title)a.name=IsIconic(v.hwnd)?ZL(L"Свёрнуто",L"Minimized"):ZL(L"Окно",L"Window");
  }
  // Publish a valid selection before showing the HWND, which can paint synchronously.
  pos=initialSelection(current,root,dir);
  slots=1;
  auto b=mi.rcMonitor;
  WNDCLASS wc{};wc.lpfnWndProc=proc;wc.hInstance=GetModuleHandle(nullptr);wc.lpszClassName=L"ZoriDeskSwitcher";wc.style=CS_DROPSHADOW;RegisterClass(&wc);
  wnd=CreateWindowEx(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"ZoriDesk",WS_POPUP,b.left,b.top,1,1,nullptr,nullptr,wc.hInstance,nullptr);
  if(!wnd){list.clear();return;}
  float s=GetDpiForWindow(wnd)/96.f;
  float available=(b.right-b.left)/s-54;
  slots=min(int(list.size()),clamp(int(available/212),1,7));
  pitch=min(248.f,available/slots);
  int width=int((pitch*slots+24)*s),height=int(243*s),r=int(2*skinRadius(26)*s);
  auto region=CreateRoundRectRgn(0,0,width+1,height+1,r,r);
  if(region&&!SetWindowRgn(wnd,region,FALSE))DeleteObject(region);
  SetWindowPos(wnd,HWND_TOPMOST,(b.left+b.right-width)/2,(b.top+b.bottom-height)/2,width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW);
  if(!SetTimer(wnd,1,150,nullptr)){end(false);return;}
 }else{navigation();pos=advance(pos,int(list.size()),dir);}
 InvalidateRect(wnd,nullptr,FALSE);
}
}
