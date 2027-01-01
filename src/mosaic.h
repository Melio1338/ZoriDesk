#pragma once
namespace Mosaic {
inline vector<RECT> cells(RECT r,int count,int gap){
 vector<RECT> result;
 if(count<2||count>12)return result;
 // Main tile plus balanced columns. Stack vertically on portrait displays.
 bool portrait=r.bottom-r.top>r.right-r.left;
 if(portrait){swap(r.top,r.left);swap(r.right,r.bottom);}
 int cols=count<=4?2:count<=8?3:4;
 int remaining=count;
 int width=r.right-r.left,height=r.bottom-r.top;
 for(int col=0;col<cols;col++){
  int n=col==0&&count<=4?1:(remaining+cols-col-1)/(cols-col);
  for(int j=0;j<n;j++){
   RECT b{r.left+width*col/cols+gap/2,r.top+height*j/n+gap/2,
          r.left+width*(col+1)/cols-gap/2,r.top+height*(j+1)/n-gap/2};
   if(portrait){swap(b.top,b.left);swap(b.right,b.bottom);}
   if(b.right-b.left<320||b.bottom-b.top<180)return {};
   result.push_back(b);
  }
  remaining-=n;
 }
 return result;
}
struct Record{DWORD pid,tid;HMONITOR monitor;RECT original;unsigned order;};
inline map<HWND,Record> saved;
inline unsigned serial=0;
inline HWINEVENTHOOK minimizeHook{},moveHook{};
inline constexpr UINT_PTR timer=493;
inline void queue(){if(prefs.autoTile&&!exiting&&control)SetTimer(control,timer,165,nullptr);}
inline void CALLBACK changed(HWINEVENTHOOK,DWORD,HWND,LONG,LONG,DWORD,DWORD){queue();}
inline bool same(HWND h,const Record& r){
 DWORD pid=0;return GetWindowThreadProcessId(h,&pid)==r.tid&&pid==r.pid;
}
inline void place(HWND h,const RECT& r){
 SetWindowPos(h,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,
  SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_NOACTIVATE|SWP_ASYNCWINDOWPOS);
}
inline bool ordinary(HWND h){
 if(!IsWindowVisible(h)||IsIconic(h)||IsZoomed(h)||!IsWindowEnabled(h)||GetWindow(h,GW_OWNER))return false;
 LONG_PTR ex=GetWindowLongPtr(h,GWL_EXSTYLE),style=GetWindowLongPtr(h,GWL_STYLE);
 if((ex&(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE))||!(style&WS_THICKFRAME)||!(style&WS_MAXIMIZEBOX))return false;
 wchar_t name[64]{};GetClassName(h,name,64);
 return wcscmp(name,L"#32770")&&wcscmp(name,L"Shell_TrayWnd")&&wcscmp(name,L"Progman");
}
inline void restore(HWND h,const Record& r){
 if(!same(h,r)||!ordinary(h)||MonitorFromWindow(h,MONITOR_DEFAULTTONULL)!=r.monitor)return;
 MONITORINFO mi{sizeof mi};RECT rect{};
 if(GetMonitorInfo(r.monitor,&mi)&&GetWindowRect(h,&rect)&&
    !(rect.left<=mi.rcMonitor.left&&rect.top<=mi.rcMonitor.top&&rect.right>=mi.rcMonitor.right&&rect.bottom>=mi.rcMonitor.bottom))
  place(h,r.original);
}
inline void configure(bool on){
 if(!on){
  if(control)KillTimer(control,timer);
  for(auto hook:{minimizeHook,moveHook})if(hook)UnhookWinEvent(hook);
  minimizeHook=moveHook=nullptr;
  for(auto& p:saved)restore(p.first,p.second);
  saved.clear();return;
 }
 if(!minimizeHook)minimizeHook=SetWinEventHook(EVENT_SYSTEM_MINIMIZESTART,EVENT_SYSTEM_MINIMIZEEND,nullptr,changed,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
 if(!moveHook)moveHook=SetWinEventHook(EVENT_SYSTEM_MOVESIZEEND,EVENT_SYSTEM_MOVESIZEEND,nullptr,changed,0,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
 queue();
}
inline void update(){
 if(!prefs.autoTile||exiting)return;
 if(GetAsyncKeyState(VK_LBUTTON)&0x8000){queue();return;}
 for(auto it=saved.begin();it!=saved.end();)if(!same(it->first,it->second))it=saved.erase(it);else ++it;
 using Groups=map<HMONITOR,vector<HWND>>;
 Groups groups;
 EnumWindows([](HWND h,LPARAM data)->BOOL{
  DWORD pid{};if(!GetWindowThreadProcessId(h,&pid)||pid==GetCurrentProcessId()||!ordinary(h))return TRUE;
  DWORD cloaked=0;RECT r{};MONITORINFO info{sizeof info};auto screen=MonitorFromWindow(h,MONITOR_DEFAULTTONULL);
  if(!screen||!GetMonitorInfo(screen,&info)||!GetWindowRect(h,&r)||
     (r.left<=info.rcMonitor.left&&r.top<=info.rcMonitor.top&&r.right>=info.rcMonitor.right&&r.bottom>=info.rcMonitor.bottom)||
     FAILED(DwmGetWindowAttribute(h,DWMWA_CLOAKED,&cloaked,sizeof cloaked))||cloaked||!desks.here(h))return TRUE;
  (*reinterpret_cast<Groups*>(data))[screen].push_back(h);
  return TRUE;
 },(LPARAM)&groups);
 for(auto& group:groups){
  MONITORINFO mi{sizeof mi};if(!GetMonitorInfo(group.first,&mi))continue;
  auto& handles=group.second;
  RECT r=mi.rcWork;
  float scale=GetDpiForWindow(handles.front())/96.f;
  if(prefs.resident)r.bottom-=int((prefs.icon+prefs.dockGap+32)*scale);
  r.top=max(r.top,mi.rcMonitor.top+LONG((prefs.panel+prefs.margin)*scale));
  auto boxes=cells(r,int(handles.size()),int(12*scale));
  if(boxes.empty()){
   for(HWND h:handles)if(auto p=saved.find(h);p!=saved.end()){restore(h,p->second);saved.erase(p);}
   continue;
  }
  for(auto h:handles){
   DWORD pid{};auto tid=GetWindowThreadProcessId(h,&pid);RECT old{};
   if(!tid||!GetWindowRect(h,&old))continue;
   auto p=saved.find(h);
   if(p==saved.end()||p->second.monitor!=group.first||!same(h,p->second))saved[h]={pid,tid,group.first,old,++serial};
  }
  stable_sort(handles.begin(),handles.end(),[](HWND a,HWND b){
   auto rank=[](HWND h){auto p=saved.find(h);return p==saved.end()?UINT_MAX:p->second.order;};
   return rank(a)<rank(b);
  });
  for(size_t i=0;i<handles.size();i++){
   auto h=handles[i];auto p=saved.find(h);RECT old{};
   if(p!=saved.end()&&same(h,p->second)&&ordinary(h)&&GetWindowRect(h,&old)&&!EqualRect(&old,&boxes[i]))place(h,boxes[i]);
  }
 }
}
}
