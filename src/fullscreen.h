#pragma once
// Keep the registered appbar area stable so a normal maximized window does
// not oscillate between covering the panel and being resized below it.
namespace ZoriDeskCoverage {
// A widget can sit over a real game or be as large as the desktop itself.
// Ignore those surfaces while looking beneath ordinary floating windows.
inline bool utility(HWND h,DWORD pid){
 wchar_t cls[96]{};
 GetClassNameW(h,cls,96);
 for(auto name:{L"WorkerW",L"Progman",L"Shell_TrayWnd",L"Shell_SecondaryTrayWnd",
                L"RainmeterMeterWindow",L"CEF-OSC-WIDGET",L"XamlExplorerHostIslandWindow",
                L"Windows.UI.Composition.DesktopWindowContentBridge",L"WallpaperEngine" })
  if(!_wcsicmp(cls,name))return true;
 // Avoid querying another process on every move/resize event.
 struct Memo{ULONGLONG expiry;bool skip;};
 static map<DWORD,Memo> memo;
 auto now=GetTickCount64();
 auto it=memo.find(pid);if(it!=memo.end()&&it->second.expiry>now)return it->second.skip;
 if(memo.size()>=128)memo.clear();
 HANDLE proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
 if(!proc)return false; // protected game: still evaluate its geometry
 wchar_t path[1024]{};DWORD size=1024;
 BOOL ok=QueryFullProcessImageNameW(proc,0,path,&size);CloseHandle(proc);
 if(!ok)return false;
 auto slash=wcsrchr(path,L'\\');const wchar_t* file=slash?slash+1:path;
 for(auto name:{L"Rainmeter.exe",L"Widgets.exe",L"WidgetService.exe",L"WidgetBoard.exe",
                L"wallpaper32.exe",L"wallpaper64.exe",L"webwallpaper32.exe",L"webwallpaper64.exe",
                L"Lively.Wallpaper.Cef.exe",L"Lively.Wallpaper.WebView2.exe",L"Lively.Wallpaper.Mpv.exe",
                L"NVIDIA Overlay.exe",L"NVIDIA Share.exe",L"GameBar.exe",L"GameBarFTServer.exe"})
  if(!_wcsicmp(file,name)){memo[pid]={now+30000,true};return true;}
 memo[pid]={now+30000,false};
 return false;
}
inline bool fullscreen(RECT b,RECT r,RECT client,LONG_PTR style,bool zoomed){
 auto covers=[&](RECT a){return a.left<=b.left+1&&a.top<=b.top+1&&a.right>=b.right-1&&a.bottom>=b.bottom-1;};
 if(!covers(r))return false;
 // Zen and custom frame apps can report a screen-sized client even for
 // ordinary maximization. Their resize frame extends past the screen.
 bool framed=(style&(WS_CAPTION|WS_THICKFRAME))!=0;
 bool outside=r.left<b.left-1||r.top<b.top-1||r.right>b.right+1||r.bottom>b.bottom+1;
 if(framed&&(zoomed||outside))return false;
 if(outside&&!(style&WS_POPUP))return false;
 return covers(client)||(!framed&&(style&WS_POPUP));
}
}
// Keep tracking both the dialog and the application that actually covers
// this display; restoring the background application must also wake the bar.
struct CoverState{RECT monitor;HWND top=nullptr,cover=nullptr;};
bool screenCovered(const Panel& p,set<HWND>& watched){
 CoverState state{p.r};
 EnumWindows([](HWND h,LPARAM param)->BOOL{
  auto& s=*reinterpret_cast<CoverState*>(param);auto b=s.monitor;
  if(!IsWindowVisible(h)||IsIconic(h)||h==GetShellWindow())return TRUE;
  DWORD pid=0;if(!GetWindowThreadProcessId(h,&pid)||pid==GetCurrentProcessId())return TRUE;
  RECT r;if(!GetWindowRect(h,&r))return TRUE;
  RECT area;if(!IntersectRect(&area,&b,&r))return TRUE;
  if(area.right-area.left<90||area.bottom-area.top<60)return TRUE;
  auto ex=GetWindowLongPtr(h,GWL_EXSTYLE);
  if((ex&(WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW))&&GetForegroundWindow()!=h)return TRUE;
  if(ZoriDeskCoverage::utility(h,pid))return TRUE;
  DWORD cloaked=0;DwmGetWindowAttribute(h,DWMWA_CLOAKED,&cloaked,sizeof cloaked);
  if(cloaked)return TRUE;
  // A floating dialog is not proof that the monitor is uncovered.
  if(!s.top)s.top=h;
  // Maximized windows occupy the work area, excluding our appbar.
  if(IsZoomed(h)&&MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST)==MonitorFromRect(&b,MONITOR_DEFAULTTONEAREST)){
   s.cover=h;return FALSE;
  }
  if(r.left>b.left+1||r.top>b.top+1||r.right<b.right-1||r.bottom<b.bottom-1)return TRUE;
  // Client bounds avoid the invisible resize border of maximized windows.
  RECT client{};if(!GetClientRect(h,&client))return TRUE;
  MapWindowPoints(h,nullptr,reinterpret_cast<POINT*>(&client),2);
  if(!ZoriDeskCoverage::fullscreen(b,r,client,GetWindowLongPtr(h,GWL_STYLE),IsZoomed(h)!=FALSE))return TRUE;
  s.cover=h;return FALSE;
 },reinterpret_cast<LPARAM>(&state));
 if(state.top)watched.insert(state.top);
 if(state.cover)watched.insert(state.cover);
 return state.cover!=nullptr;
}
constexpr UINT_PTR coverCheck=41;
HWINEVENTHOOK fgEvents{},endEvents{},movedEvents{};
UINT shellEvent{};
namespace ZoriDeskCoverage{
 bool retry=false;
 set<HWND> topWindows;
 map<DWORD,HWINEVENTHOOK> sizes;
}
void CALLBACK windowChange(HWINEVENTHOOK,DWORD event,HWND h,LONG object,LONG child,DWORD,DWORD){
 if(exiting||!control)return;
 if(event==EVENT_OBJECT_LOCATIONCHANGE){
  if(object!=OBJID_WINDOW||child||!ZoriDeskCoverage::topWindows.count(h))return;
 }else if(event!=EVENT_SYSTEM_MOVESIZEEND)Resident::schedule();
 if(prefs.fullscreen)SetTimer(control,coverCheck,40,nullptr);
}
// Desktop-wide location hooks also deliver caret and scrolling events.
// Observe only the owner threads of the top application on each monitor.
void watchTopWindows(set<HWND> active){
 using namespace ZoriDeskCoverage;
 retry=false;
 topWindows=move(active);
 set<DWORD> observed;
 for(HWND h:topWindows)if(auto tid=GetWindowThreadProcessId(h,nullptr))observed.insert(tid);
 for(auto i=sizes.begin();i!=sizes.end();){
  if(observed.count(i->first)){++i;continue;}
  UnhookWinEvent(i->second);i=sizes.erase(i);
 }
 for(auto tid:observed)if(!sizes.count(tid)){
  auto hook=SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE,EVENT_OBJECT_LOCATIONCHANGE,nullptr,windowChange,0,tid,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
  if(hook)sizes[tid]=hook;else retry=true;
 }
}
void reserve(Panel&);
constexpr UINT_PTR edgeTimer=89;
unsigned edgePeriod=0;
void setEdgePeriod(unsigned ms){
 if(edgePeriod==ms)return;
 if(!ms){KillTimer(control,edgeTimer);edgePeriod=0;}
 else if(SetTimer(control,edgeTimer,ms,nullptr))edgePeriod=ms;
}
void suspendEdges(){
 setEdgePeriod(0);Resident::slide={};Resident::peek=false;
 for(auto& p:panels){
  p->intent.reset();p->slide={};
  if(!p->hidden){InvalidateRect(p->hwnd,nullptr,FALSE);continue;}
  p->hot=0;
  if(IsWindowVisible(p->hwnd))ShowWindow(p->hwnd,SW_HIDE);
 }
}
void resumeEdges(){if(prefs.fullscreen&&!preview)SetTimer(control,coverCheck,40,nullptr);}
bool keepPanelOpen(){
 if(dotGesture.owner||menuActive||trayWorker||trayPeek||IsWindowVisible(fly)||IsWindowVisible(Player::window))return true;
 for(auto cls:{L"ZoriDeskTray",L"TopLevelWindowForOverflowXamlIsland",L"NotifyIconOverflowWindow"})
  if(IsWindowVisible(FindWindowW(cls,nullptr)))return true;
 return false;
}
void edges(){
 if(opened||exiting||!prefs.fullscreen){setEdgePeriod(0);return;}
 if(menuActive){setEdgePeriod(55);return;}
 POINT a{};if(!GetCursorPos(&a)){setEdgePeriod(55);return;}
 bool moving=false,hasPanel=false,dockAllowed=false,dockTrigger=false,dockHold=false;
 auto now=GetTickCount64();
 auto primary=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);
 for(auto& p:panels){
  if(!p->hidden){
   if(p->slide.active()){
    p->slide.tick(now,true,false,false,animateUI(),prefs.speed);
    InvalidateRect(p->hwnd,nullptr,FALSE);
    moving|=p->slide.active();
   }
   continue;
  }
  hasPanel=true;
  auto& s=p->slide;
  RECT r=p->r,b{};
  bool within=PtInRect(&r,a)!=FALSE;
  bool trigger=false;
  if(within&&a.y<r.top+3)
   trigger=p->intent.sample(now,a.x-r.left,a.y-r.top,r.right-r.left,GetDpiForWindow(p->hwnd),
    (GetAsyncKeyState(VK_LBUTTON)|GetAsyncKeyState(VK_RBUTTON))&0x8000);
  else p->intent.reset();
  if(trigger||s.visible()){
   bool withinGap=within&&GetWindowRect(p->hwnd,&b)&&a.y<b.bottom+10;
   bool keep=s.visible()&&!withinGap&&keepPanelOpen();
   auto changed=s.tick(now,trigger,withinGap,keep,animateUI(),prefs.speed);
   if(s.visible()){
    if(!IsWindowVisible(p->hwnd)){
     SetWindowPos(p->hwnd,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
     changed=true;
    }
    if(changed)InvalidateRect(p->hwnd,nullptr,FALSE);
   }else{
    p->hot=0;ShowWindow(p->hwnd,SW_HIDE);
   }
   moving|=s.active();
  }
  if(p->mon==primary&&Resident::wnd&&prefs.resident&&loaded&&!trayPeek){
   dockAllowed=true;
   dockTrigger=within&&a.y>=r.bottom-3;
   if(Resident::peek&&within&&GetWindowRect(Resident::wnd,&b))
    dockHold=a.y>=b.top-10&&a.x>=b.left-14&&a.x<b.right+14;
   if(Resident::peek&&Resident::DockPreview::contains(a))dockHold=true;
  }
 }
 auto& slide=Resident::slide;
 if(dockAllowed&&(dockTrigger||slide.visible())){
  bool changed=slide.tick(now,dockTrigger,dockHold,false,animateUI(),prefs.speed);
  if(Resident::peek!=slide.visible()){
   Resident::peek=slide.visible();Resident::refresh(Resident::peek);
  }
  if(changed&&Resident::peek)InvalidateRect(Resident::wnd,nullptr,FALSE);
  moving|=slide.active();
 }else if(!dockAllowed&&!Resident::peek&&slide.active()){
  slide.tick(now,true,false,false,animateUI(),prefs.speed);
  if(Resident::wnd)InvalidateRect(Resident::wnd,nullptr,FALSE);
  moving|=slide.active();
 }else if(!dockAllowed&&Resident::peek){
  slide={};Resident::peek=false;Resident::refresh(false);
 }
 // While hidden, sample only the pointer. A frame timer is needed only
 // during the short slide, never during steady-state fullscreen use.
 setEdgePeriod(moving?12:hasPanel?55:0);
}
void checkFullscreen(){
 if(exiting||preview)return;
 set<HWND> active;
 for(auto& p:panels){
  bool hideNow=prefs.fullscreen&&screenCovered(*p,active);
  if(hideNow==p->hidden)continue;
  // Seed the return before registering the visible appbar. A partially
  // revealed panel continues from its current position.
  bool reveal=!hideNow&&!opened&&prefs.fullscreen&&animateUI();
  auto now=GetTickCount64();
  if(reveal)p->slide.tick(now,true,false,false,true,prefs.speed);
  else p->slide={};
  p->hidden=hideNow;p->hot=0;reserve(*p);
  if(p->mon==MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY)){
   if(reveal&&prefs.resident&&loaded&&!trayPeek)
    Resident::slide.tick(now,true,false,false,true,prefs.speed);
   else Resident::slide={};
   Resident::peek=false;
   Resident::refresh(false);
  }
  if(!hideNow)Resident::schedule();
  if(hideNow){ShowWindow(p->hwnd,SW_HIDE);p->c.release();}
  else{
   RedrawWindow(p->hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW);
   if(reveal&&Resident::wnd&&IsWindowVisible(Resident::wnd))UpdateWindow(Resident::wnd);
  }
 }
 // The foreground window may sit below a small always-on-top utility.
 if(prefs.fullscreen){
  HWND fg=GetForegroundWindow();DWORD pid=0;
  if(fg&&GetWindowThreadProcessId(fg,&pid)&&pid!=GetCurrentProcessId())active.insert(fg);
 }
 watchTopWindows(move(active));
 bool returning=(!Resident::peek&&Resident::slide.active())||
   any_of(panels.begin(),panels.end(),[](auto&p){return !p->hidden&&p->slide.active();});
 if(returning&&!opened&&prefs.fullscreen)setEdgePeriod(12);
 else if(any_of(panels.begin(),panels.end(),[](auto&p){return p->hidden;})){
  if(!opened&&!edgePeriod)setEdgePeriod(55);
 }else{
  setEdgePeriod(0);Resident::slide={};Resident::peek=false;
 }
}
void trackFullscreen(bool on){
 if(on){
  auto watch=[](DWORD first,DWORD last){return SetWinEventHook(first,last,nullptr,windowChange,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);};
  fgEvents=watch(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND);
  movedEvents=watch(EVENT_SYSTEM_MOVESIZEEND,EVENT_SYSTEM_MOVESIZEEND);
  shellEvent=RegisterWindowMessageW(L"SHELLHOOK");
  if(!shellEvent||!RegisterShellHookWindow(control))shellEvent=0;
  endEvents=watch(EVENT_SYSTEM_MINIMIZESTART,EVENT_SYSTEM_MINIMIZEEND);
  checkFullscreen();
 }else{
  if(shellEvent)DeregisterShellHookWindow(control);
  watchTopWindows({});
  for(auto h:{fgEvents,movedEvents,endEvents})if(h)UnhookWinEvent(h);
  setEdgePeriod(0);KillTimer(control,coverCheck);
 }
}
