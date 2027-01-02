#pragma once
#include "docklook.h"
namespace Resident {
HWND wnd{};
constexpr UINT_PTR iconBatch=76,refreshDelay=77;
bool iconsPending=false;
vector<HWND> soleWindows;
void schedule(){
 soleWindows.clear();
 if(wnd&&prefs.resident&&!exiting)SetTimer(control,refreshDelay,120,nullptr);
}
Canvas c;
bool peek=false,layered=true;
StripLayer layer;
EdgeSlide slide;
int hover=-1;
constexpr UINT_PTR hoverTimer=78;
// Keep only cells that are in flight. A quick A -> B -> A reversal starts
// at the current height, even if neither icon completed its previous lift.
struct Lift {
 int slot;
 float from,to;
 ULONGLONG start;
 float duration;
 float value(ULONGLONG now)const{
  float t=min(1.f,float(now-start)/duration);
  float ease=to>from?1-(1-t)*(1-t)*(1-t):t*t*(3-2*t);
  return from+(to-from)*ease;
 }
};
vector<Lift> lifts;
bool allowLift=false;
void stopLifts(HWND h){
 if(!lifts.empty())KillTimer(h,hoverTimer);
 lifts.clear();
}
void resetHover(HWND h){
 stopLifts(h);hover=-1;allowLift=false;
}
float hoverLevel(int slot,ULONGLONG now){
 for(auto& lift:lifts)if(lift.slot==slot)return lift.value(now);
 return slot==hover?1.f:0.f;
}
void moveHover(HWND h,int next){
 auto now=GetTickCount64();
 allowLift=prefs.dockHover!=1&&animateUI();
 if(allowLift){
  bool idle=lifts.empty();
  auto transition=[&](int slot,float target){
   if(slot<0)return;
   float initial=hoverLevel(slot,now);
   auto found=find_if(lifts.begin(),lifts.end(),[&](const Lift& v){return v.slot==slot;});
   if(found!=lifts.end())lifts.erase(found);
   float distance=fabsf(target-initial);
   if(distance>.001f){
    float duration=(target>0?160.f:180.f)*100.f/max(1,prefs.speed)*sqrtf(distance);
    lifts.push_back({slot,initial,target,now,duration});
   }
  };
  transition(hover,0);transition(next,1);
  if(!idle&&lifts.empty())KillTimer(h,hoverTimer);
  if(idle&&!lifts.empty()&&!SetTimer(h,hoverTimer,prefs.frameLimit==3?16:10,nullptr))lifts.clear();
 }else stopLifts(h);
 hover=next;
}
void finishLifts(HWND h,ULONGLONG now){
 if(lifts.empty())return;
 if(!prefs.animations){allowLift=false;stopLifts(h);return;}
 lifts.erase(remove_if(lifts.begin(),lifts.end(),[&](const Lift& v){return now-v.start>=v.duration;}),lifts.end());
 if(lifts.empty())KillTimer(h,hoverTimer);
}
float pitch=0,side=0;
int at(float x){
 if(pitch<=0||x<10||x>=10+pitch*(dock.size()+1))return -1;
 int i=int((x-10)/pitch);
 return i<=int(dock.size())?i:-1;
}
int dragPin=-1,dropPin=-1;
wstring dragIdentity,middleId;
int middleSlot=-1;
int pinHit(LPARAM l){
 float y=GET_Y_LPARAM(l)/c.s;
 if(y<0||y>=c.h||((peek||slide.active())&&y<(1-slide.value)*c.h))return -1;
 int i=at(GET_X_LPARAM(l)/c.s);
 return i>=0&&i<int(pins.size())&&i<int(dock.size())&&dock[i].id==pins[i].id?i:-1;
}
void cancelDrag(HWND h){
 if(dragPin<0)return;
 dragPin=dropPin=-1;dragIdentity.clear();
 if(GetCapture()==h)ReleaseCapture();
 resetHover(h);
 InvalidateRect(h,nullptr,FALSE);
}
#include "dockpreview.h"
void update(bool scan,bool force){
 if(!wnd||opened||menuActive||exiting)return;
 auto mon=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);
 bool visible=loaded&&prefs.resident&&!trayPeek;
 for(auto& p:panels)if(p->mon==mon&&p->hidden&&!peek)visible=false;
 if(!visible){
  if(IsWindowVisible(wnd))ShowWindow(wnd,SW_HIDE);
  if(c.rt)c.release();return;
 }
 if(scan){
  auto old=dock;auto prev=running;
  auto oldCounts=dockCounts;int oldActive=activeDock;
  refreshWindows();
  // Reuse the group sizes already resolved by buildDock.
  soleWindows=running;
  for(size_t i=0;i<running.size();++i)if(dockCounts[i]!=1)soleWindows[i]=nullptr;
  wins.clear();
  bool changed=old.size()!=dock.size()||!equal(old.begin(),old.end(),dock.begin(),[](auto&a,auto&b){return a.id==b.id;});
  if(changed){
   cancelDrag(wnd);
   DockPreview::cycle.reset();
   DockPreview::dismiss();
   c.clearImages();trimIcons(true);
   resetHover(wnd);
  }
  if(!changed&&oldCounts!=dockCounts){
   auto groupChanged=[&](int i){
    return i>=0&&i<int(dockCounts.size())&&(i>=int(oldCounts.size())||oldCounts[i]!=dockCounts[i]);
   };
   if(groupChanged(DockPreview::cycle.index))DockPreview::cycle.reset();
   if(groupChanged(DockPreview::slot))DockPreview::dismiss();
  }
  if(!force&&!changed&&prev==running&&oldCounts==dockCounts&&oldActive==activeDock&&IsWindowVisible(wnd))return;
 }
 MONITORINFO mi{sizeof mi};GetMonitorInfo(mon,&mi);
 auto b=mi.rcMonitor;float s=GetDpiForWindow(wnd)/96.f;
 int n=int(dock.size())+1;
 auto lastSide=side;
 pitch=min(float(prefs.icon+prefs.dockPadding),floorf(((b.right-b.left)/s-42)/n));
 side=min(float(prefs.icon),floorf(pitch*.76f));
 if(lastSide!=side||c.s!=s||c.images.size()>dock.size()+8){c.clearImages();trimIcons(true);}
 int w=int((pitch*n+20)*s),h=int((side+32)*s);
 RECT r{};GetWindowRect(wnd,&r);
 int x=b.left+(b.right-b.left-w)/2,y=min(b.bottom,mi.rcWork.bottom)-h-int(prefs.dockGap*s);
 static int previousRadius=-1;
 int radius=int(lround(2*prefs.dockRadius*s));
 if(previousRadius!=radius||!IsWindowVisible(wnd)||r.left!=x||r.top!=y||r.right-x!=w||r.bottom-y!=h){
  cancelDrag(wnd);
  DockPreview::dismiss();
  if(layered)previousRadius=radius;
  else{
   HRGN shape=CreateRoundRectRgn(0,0,w+1,h+1,radius,radius);
   if(shape){if(SetWindowRgn(wnd,shape,FALSE))previousRadius=radius;else DeleteObject(shape);}
  }
  SetWindowPos(wnd,HWND_TOPMOST,x,y,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
 }
 InvalidateRect(wnd,nullptr,FALSE);
}
void refresh(bool scan){update(scan,true);}
#include "drop.h"
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_CREATE){DragAcceptFiles(h,TRUE);return 0;}
 if(m==WM_DROPFILES){FilePins::drop(reinterpret_cast<HDROP>(w));return 0;}
 if(m==FilePins::pick){FilePins::choose();return 0;}
 if(m==WM_TIMER&&w==DockPreview::delay){KillTimer(h,w);DockPreview::show();return 0;}
 if(m==WM_DESTROY||(m==WM_SHOWWINDOW&&!w)||m==WM_RBUTTONDOWN)DockPreview::dismiss();
 if(m==WM_LBUTTONDOWN){
  KillTimer(h,DockPreview::delay);
  if(editingBars||(w&MK_CONTROL)||at(GET_X_LPARAM(l)/c.s)!=DockPreview::slot)DockPreview::dismiss();
 }
 if(m==WM_CAPTURECHANGED||m==WM_CANCELMODE||m==WM_DESTROY||m==WM_KILLFOCUS||
    (m==WM_SHOWWINDOW&&!w)||m==WM_RBUTTONDOWN||m==WM_LBUTTONDOWN||!editingBars)cancelDrag(h);
 if(editingBars&&m==WM_LBUTTONDOWN){
  int i=pinHit(l);
  if(i>=0){
   SetCapture(h);
   if(GetCapture()==h){
    dragPin=dropPin=i;dragIdentity=pins[i].id;
    InvalidateRect(h,nullptr,FALSE);
   }
  }
  return 0;
 }
 if(editingBars&&m==WM_LBUTTONUP){
  int i=dragPin,j=pinHit(l);
  bool move=GetCapture()==h&&i>=0&&i<int(pins.size())&&j>=0&&i!=j&&pins[i].id==dragIdentity;
  cancelDrag(h);
  if(move){
   auto a=pins[i];pins.erase(pins.begin()+i);pins.insert(pins.begin()+j,a);
   if(!savePins())loadPins();buildDock();refresh(true);
  }
  return 0;
 }
 if(dragPin>=0&&(m==WM_MOUSEMOVE||m==WM_MOUSELEAVE)){
  if(m==WM_MOUSELEAVE||!(w&MK_LBUTTON)||GetCapture()!=h){cancelDrag(h);return 0;}
  int next=pinHit(l);
  if(next!=dropPin){dropPin=next;InvalidateRect(h,nullptr,FALSE);}
  SetCursor(LoadCursor(nullptr,next>=0?IDC_SIZEALL:IDC_NO));return 0;
 }
 if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
 if(m==WM_ERASEBKGND)return 1;
 if((m==WM_SHOWWINDOW&&!w)||m==WM_DESTROY)resetHover(h);
 if(m==WM_TIMER&&w==hoverTimer){
  finishLifts(h,GetTickCount64());
  if(IsWindowVisible(h))InvalidateRect(h,nullptr,FALSE);
  else resetHover(h);
  return 0;
 }
 if(m==WM_PAINT){
  PAINTSTRUCT ps;BeginPaint(h,&ps);auto t=palette();
  auto now=GetTickCount64();
  finishLifts(h,now);
  auto background=prefs.tintedDock?stripColor():t.dash;
  if(IsWindowVisible(h)){
   bool ok=layered?layer.begin(h,c):c.begin(h,background);
   if(ok&&layered){
    float shift=(peek||slide.active())?roundf((1-slide.value)*c.h*c.s)/c.s:0.f;
    c.rt->SetTransform(D2D1::Matrix3x2F::Translation(0,shift));
   }
   if(ok){
   DockLook::surface(c,rect(0,0,c.w,c.h),float(prefs.dockRadius),prefs.dockFinish);
   for(int i=0;i<=int(dock.size());i++){
    float x=10+pitch*(i+.5f),y=c.h/2;
    float glow=hoverLevel(i,now);
    DockLook::cell(c,rect(x-pitch/2+2,7,pitch-4,c.h-14),min(15.f,float(prefs.dockRadius)),prefs.dockFinish);
    DockLook::highlight(c,rect(x-pitch/2+2,7,pitch-4,c.h-14),min(15.f,float(prefs.dockRadius)),glow);
    if(i==dragPin)c.line(rect(x-pitch/2+2,7,pitch-4,c.h-14),10,t.accent,1.8f);
    if(i==dropPin&&i!=dragPin){
     float edge=x+(i<dragPin?-.5f:.5f)*pitch;
     c.fill(rect(edge-1.5f,9,3,c.h-18),1.5f,t.accent);
    }
    // Interpolate only while moving. At rest the icon is pixel-aligned
    // and all frames reuse the same native-resolution bitmap.
    float lift=allowLift&&prefs.animations&&!prefs.dockHover?roundf(4*c.s)*glow/c.s:0.f;
    if(i==int(dock.size())){
     Launcher::draw(c,x,y-lift,side);
    }else{
     drawIcon(dock[i],rect(roundf((x-side/2)*c.s)/c.s,roundf((y-side/2)*c.s)/c.s-lift,side,side),int(roundf(side*c.s)),&c);
     if(prefs.indicators&&running[i])DockLook::status(c,i,activeDock,x,y-lift,c.h-7,side,pitch);
    }
   }
    if(layered){
     c.rt->SetTransform(D2D1::Matrix3x2F::Identity());
     ok=layer.present(h,c);
    }else c.end();
   }
   if(!ok&&layered){
    c.release();layer.clear();layered=false;
    SetWindowLongPtr(h,GWL_EXSTYLE,GetWindowLongPtr(h,GWL_EXSTYLE)&~WS_EX_LAYERED);
    RECT b{};GetClientRect(h,&b);auto radius=MulDiv(2*prefs.dockRadius,GetDpiForWindow(h),96);
    auto region=CreateRoundRectRgn(0,0,b.right+1,b.bottom+1,radius,radius);
    if(region&&!SetWindowRgn(h,region,FALSE))DeleteObject(region);
    InvalidateRect(h,nullptr,FALSE);
   }
  }
  EndPaint(h,&ps);return 0;
 }
 if(m==WM_MOUSELEAVE||m==WM_CANCELMODE||m==WM_DESTROY||m==WM_SHOWWINDOW||
    m==WM_LBUTTONDOWN||m==WM_RBUTTONDOWN||m==WM_MBUTTONDOWN){
  middleSlot=-1;middleId.clear();DockPreview::cycle.reset();
 }
 if(m==WM_MOUSEWHEEL){
  POINT pt{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
  if(GET_KEYSTATE_WPARAM(w)||dragPin>=0||!ScreenToClient(h,&pt)||c.s<=0||
     pt.y<0||pt.y>=c.h*c.s||((peek||slide.active())&&pt.y<(1-slide.value)*c.h*c.s)){
   DockPreview::cycle.reset();return 0;
  }
  DockPreview::cycleIcon(at(pt.x/c.s),GET_WHEEL_DELTA_WPARAM(w));
  return 0;
 }
 if(m==WM_MOUSEMOVE||m==WM_MOUSELEAVE){
  int i=m==WM_MOUSELEAVE?-1:at(GET_X_LPARAM(l)/c.s);
  if(middleSlot>=0&&i!=middleSlot){middleSlot=-1;middleId.clear();}
  if(DockPreview::cycle.index>=0&&i!=DockPreview::cycle.index)DockPreview::cycle.reset();
  if(i!=hover){
   KillTimer(h,DockPreview::delay);
   if(i>=0&&i!=DockPreview::slot){
    DockPreview::dismiss();
    if(prefs.dockPreviews&&!editingBars&&i<int(running.size())&&running[i])SetTimer(h,DockPreview::delay,370,nullptr);
   }
   moveHover(h,i);
   TRACKMOUSEEVENT e{sizeof e,TME_LEAVE,h,0};if(i>=0)TrackMouseEvent(&e);InvalidateRect(h,nullptr,FALSE);}
  return 0;
 }
 if(m==WM_MBUTTONDOWN||m==WM_MBUTTONUP){
  int i=at(GET_X_LPARAM(l)/c.s);
  if(m==WM_MBUTTONDOWN){
   DockPreview::dismiss();
   middleSlot=editingBars?-1:i;
   middleId=i>=0&&i<int(dock.size())?dock[i].id:L"";
   return 0;
  }
  bool same=i>=0&&i==middleSlot&&!editingBars&&(i==int(dock.size())?middleId.empty():dock[i].id==middleId);
  middleSlot=-1;middleId.clear();
  if(!same)return 0;
  if(i>=0&&i<int(dock.size())){auto app=dock[i];DockPreview::dismiss();launchApp(app);}
  else if(i==int(dock.size()))post(FindPage);
  return 0;
 }
 if(m==WM_LBUTTONUP||m==WM_RBUTTONUP){
  int i=at(GET_X_LPARAM(l)/c.s);
  if(i<0){if(m==WM_RBUTTONUP){POINT pt{};GetCursorPos(&pt);if(menu(h,{{7,ZL(L"Закрепить из файла…",L"Pin from file…")}},pt)==7)FilePins::choose();}return 0;}
  if(i==int(dock.size())){if(m==WM_RBUTTONUP)Launcher::choose(h,c);else post(Grid);return 0;}
  auto a=dock[i];auto target=running[i];
  if(m==WM_RBUTTONUP){
   POINT p;GetCursorPos(&p);
   vector<pair<int,wstring>> items={{1,ZL(L"Новое окно",L"New window")},{2,indexOf(pins,a)<0?ZL(L"Закрепить в доке",L"Pin to dock"):ZL(L"Открепить от дока",L"Unpin from dock")},{4,ZL(L"Настройки ZoriDesk…",L"ZoriDesk Settings…")}};
   items.push_back({7,ZL(L"Закрепить из файла…",L"Pin from file…")});
   if(IsWindow(target)){items.push_back({0,L""});items.push_back({3,ZL(L"Закрыть окно",L"Close window")});}
   TaskAction task(target);
   if(task.available())items.push_back({8,ZL(L"Завершить задачу…",L"End task…")});
   int choice=menu(h,items,p);
   if(choice==8)task.ask(h,p);
   if(choice==7){FilePins::choose();return 0;}
   if(choice==1)launchApp(a);
   if(choice==2){togglePin(a);c.clearImages();trimIcons(true);refresh(true);}
   if(choice==3&&task.sameWindow())PostMessage(target,WM_CLOSE,0,0);
   if(choice==4)post(PreferencesPage);
  }else if(IsWindow(target)&&!(GetKeyState(VK_CONTROL)&0x8000)){
   Win selected{};selected.hwnd=target;
   selected.tid=GetWindowThreadProcessId(target,&selected.pid);
   if(DockPreview::show(i)||!selected.tid||!DockPreview::valid(selected))return 0;
   if(GetForegroundWindow()==target&&!IsIconic(target))ShowWindowAsync(target,SW_MINIMIZE);
   else Switcher::selectWindow(move(selected),false);
  }else{DockPreview::dismiss();launchApp(a);}
  return 0;
 }
 return DefWindowProc(h,m,w,l);
}
}
