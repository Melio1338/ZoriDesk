#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <netioapi.h>
#pragma comment(lib,"iphlpapi.lib")
#include "desktops.h"
#include "apps.h"
#include "config.h"
#include "paint.h"
#include "symbols.h"
#include "player.h"
#include <windowsx.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <shlobj.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <set>
#include <fstream>
#include <memory>
#include <atomic>
#include <chrono>
#include "frameclock.h"
constexpr UINT command=WM_APP+1,ready=WM_APP+2,iconsDone=WM_APP+3,appbar=WM_APP+4;
enum Action{Toggle=1,Show,Grid,Quit,Dismiss,Reload,Tick,Rebuild,PreferencesPage,WidgetPage,ThemePage,TrayPage,MusicPage,StylePage,PowerPage,AppearancePage,CalendarPage,TodosPage,NotesPage,FocusPage,StopwatchPage,CountdownPage,FindPage,AppIconPage,FilesPage,ClipboardPage,AlertsPage,QuickPage};
extern HWND prefWindow;
void openPreferences();
void clearDash();
constexpr wchar_t controlClass[]=L"ZoriDeskControl",panelClass[]=L"ZoriDeskPanel",overviewClass[]=L"ZoriDeskOverview";
HWND control,ov,previous;
Desktops desks;
#include "layer.h"
#include "edge.h"
#include "widgetmotion.h"
struct Panel{int movingWidget=0;float dropX=-1;TopIntent intent;EdgeSlide slide;StripLayer layer;bool layered=true;HWND hwnd;HMONITOR mon;RECT r;bool attached=false,hidden=false,trackingLeave=false;Canvas c;int hot=0;int shape[2+WCount*2]{};
 int pressedWidget=0,pressedPart=0;
 WidgetMotion glow[WCount]{},selection;int hoverGoal=0;
 bool hasSelection=false,moving=false,allowMotion=false;};
vector<unique_ptr<Panel>> panels;
struct Win{HWND hwnd;App app;wstring title;HTHUMBNAIL thumb=nullptr;SIZE size{};Box pos{},start{};
 RECT lastRect{};BYTE lastAlpha=0;int lastVisible=-1;DWORD pid=0,tid=0;
};
namespace Switcher{void selectWindow(Win,bool);bool sameWindow(const Win&);}
vector<Win> wins;
vector<App> apps,pins,dock;
vector<HWND> running;
Canvas screen;
atomic<bool> menuActive=false;
bool opened=false,grid=false,preview=false,exiting=false,loaded=false,loading=false;
wstring query,notice,pinpath;
int page=0,pages=1,chosen=0;
// Only rendered positions are stored. Reversing a gesture starts at the last frame.
struct Motion {
 float overview=0, apps=0, fromOverview=0, fromApps=0;
 float toOverview=0,toApps=0;
 using Clock=std::chrono::steady_clock;
 Clock::time_point sampled{};
 float elapsed=0;
 HWND focusAfterClose=nullptr;
 bool wallpaperTried=false;
 unsigned duration=0;
 bool closing()const{return duration&&toOverview==0;}
 void stop(){frameClock.cancel();KillTimer(ov,1);duration=0;}
 void begin(float o,float g,unsigned ms){
  if(o>0)focusAfterClose=nullptr;
  if(duration&&toOverview==o&&toApps==g)return;
  stop();fromOverview=overview;fromApps=apps;toOverview=o;toApps=g;
  BOOL enabled=TRUE;SystemParametersInfo(SPI_GETCLIENTAREAANIMATION,0,&enabled,0);
  float dist=max(abs(o-overview),abs(g-apps));
  if(enabled&&prefs.animations&&dist>.005f&&(frameClock.start(ov)||SetTimer(ov,1,12,nullptr))){
   sampled={};elapsed=0;duration=max(60u,unsigned(ms*sqrtf(dist)*100.f/prefs.speed));
#ifdef ZORIDESK_PROFILE
   if(!frameLog.action||overview>0)frameLog.begin(o==0?"exit":g>0?"grid":"windows");
#endif
  }else{overview=o;apps=g;}
  InvalidateRect(ov,nullptr,FALSE);
 }
 // Never charge the transition for creating graphics resources or decoding the wallpaper.
 void presented(){
  if(duration&&sampled==Clock::time_point{}&&IsWindowVisible(ov))sampled=Clock::now();
 }
 void advance(){
  if(!duration)return;
  auto now=Clock::now();
  if(sampled==Clock::time_point{}){sampled=now;return;}
  float dt=std::chrono::duration<float,std::milli>(now-sampled).count();
  sampled=now;
  // Cap a single late frame to avoid skipping the middle of a short transition.
  elapsed+=min(34.f,dt);
  float t=min(1.f,elapsed/duration),u=1-t;
  float k=closing()?t*t*(3-2*t):1-u*u*u*(1+1.55f*t);
  overview=fromOverview+(toOverview-fromOverview)*k;
  apps=fromApps+(toApps-fromApps)*k;
  if(t>=1){overview=toOverview;apps=toApps;stop();}
 }
} motion;
float mx=-100,my=-100;
bool trackingOverview=false,iconFramePending=false;
constexpr UINT_PTR iconTimer=31;
enum Kind{Empty,Task,CloseTask,Icon,AllApps,Program,Folder,FolderBack,Workspace,CloseDesk,NewDesk,Search,Back,Next,Calendar,Settings,Activities,Clear,WidgetHit};
struct Hit{Kind k=Empty;int i=0;Box b{};};
vector<Hit> hits;
Hit pressed;float downx,downy;bool dragging=false;
mutex lockApps;
condition_variable cv;
struct Request{App app;wstring key;int size;};
deque<Request> requests;
set<wstring> pending;
// The single loader may still be in a Shell call when the view closes.
// Protected by lockApps, just like pending and the queued requests.
wstring loadingIcon;
map<wstring,HICON> icons;
vector<App> incoming,original;
atomic<bool> stopping=false;
thread loader;
void readApps(){
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 auto first=initialPins();auto all=listApps();
 {lock_guard<mutex> l(lockApps);incoming=move(all);original=move(first);}
 PostMessage(control,ready,0,0);
 while(!stopping){
  Request a;
  {unique_lock<mutex> l(lockApps);cv.wait(l,[]{return stopping||!requests.empty();});
   if(stopping)break;a=move(requests.front());requests.pop_front();loadingIcon=a.key;}
  auto icon=a.size?dockIcon(a.app,a.size):appIcon(a.app,48);
  bool publish;
  {lock_guard<mutex> l(lockApps);
   publish=!loadingIcon.empty()&&!stopping;
   loadingIcon.clear();
   if(publish){pending.erase(a.key);icons[a.key]=icon;}}
  // A re-open may have already queued the same key. Leave its pending
  // marker intact and never invalidate the desktop for an obsolete reply.
  if(!publish){if(icon)DestroyIcon(icon);continue;}
  PostMessage(control,iconsDone,0,0);
 }
 CoUninitialize();
}
void drawIcon(const App& a,Box b,int size=0,Canvas* dest=&screen){
 wstring key=size?L"#"+to_wstring(size)+L":"+a.id:a.id;
 // The D2D bitmap already belongs to this target. Repainting the dock or
 // an animation frame should not take the loader lock or reload its HICON.
 auto bitmap=dest->images.find(key);
 if(bitmap!=dest->images.end()){
  // A null entry records a failed WIC conversion for this surface. Don't
  // start a Shell request on every animation frame for a corrupt icon.
  if(bitmap->second)dest->rt->DrawBitmap(bitmap->second.Get(),b);
  else dest->image(nullptr,key,b);
  return;
 }
 HICON icon=nullptr;
 {lock_guard<mutex> l(lockApps);
 auto it=icons.find(key);
 if(it!=icons.end()){
  icon=it->second;
  // Unscaled icons are used only by the overview. Transfer ownership to
  // this draw and keep just the D2D bitmap, not a second USER handle.
  if(!size&&icon)icons.erase(it);
 }
 else if(!a.id.empty()&&pending.insert(key).second){if(size)requests.push_front({a,key,size});else requests.push_back({a,key,0});cv.notify_one();}}
 dest->image(icon,key,b);
 if(!size&&icon)DestroyIcon(icon);
}
void trimIcons(bool keepDock=false){
 // Retain only scaled icons that still belong to the dock. Never retain
 // the application grid, and bound handles even after many DPI changes.
 auto keep=[&](const wstring& key){
  if(!keepDock||!prefs.resident||key.empty()||key.front()!=L'#')return false;
  auto split=key.find(L':');if(split==wstring::npos)return false;
  for(const auto& a:dock)if(!key.compare(split+1,wstring::npos,a.id))return true;
  return false;
 };
 lock_guard<mutex> l(lockApps);
 if(!loadingIcon.empty()&&!keep(loadingIcon)){pending.erase(loadingIcon);loadingIcon.clear();}
 unsigned count=0;
 for(auto it=icons.begin();it!=icons.end();){
  if(count<32&&it->second&&keep(it->first)){++count;++it;continue;}
  if(it->second)DestroyIcon(it->second);
  it=icons.erase(it);
 }
 for(auto it=requests.begin();it!=requests.end();){
  if(keep(it->key)){++it;continue;}
  pending.erase(it->key);it=requests.erase(it);
 }
}
void readPins(){
 pins=original;
 ifstream f(pinpath,ios::binary);
 if(!f)return;vector<App> saved;
 for(;;){
  unsigned short n[2];f.read((char*)n,4);if(!f){if(!f.gcount()&&f.eof())pins=move(saved);return;}
  if(!n[0]||!n[1]||n[0]>4096||n[1]>8192||saved.size()>=100)return;
  App a;a.name.resize(n[0]);a.id.resize(n[1]);f.read((char*)a.name.data(),n[0]*2);f.read((char*)a.id.data(),n[1]*2);if(!f)return;saved.push_back(a);
 }
}
void loadPins(){
 readPins();
 // Preserve the first pin and its slot. A load never rewrites pins.dat.
 vector<App> unique;
 unique.reserve(pins.size());
 for(const auto& pin:pins)rememberShortcut(pin);
 for(auto& pin:pins){
  if(none_of(unique.begin(),unique.end(),[&](const auto& a){return sameApp(a,pin);}))
   unique.push_back(move(pin));
 }
 pins=move(unique);
}
namespace Hub {void notice(PCWSTR title,PCWSTR body);}
void tip(wstring t){Hub::notice(L"ZoriDesk",t.c_str());notice=move(t);SetTimer(control,8,2100,NULL);if(opened)InvalidateRect(ov,nullptr,FALSE);}
bool savePins(){
 for(const auto& a:pins)if(a.name.empty()||a.id.empty()||a.name.size()>4096||a.id.size()>8192)return false;
 wstring tmp=pinpath+L".tmp";ofstream f(tmp,ios::binary|ios::trunc);
 for(auto&a:pins){unsigned short n[]={WORD(a.name.size()),WORD(a.id.size())};f.write((char*)n,4);f.write((char*)a.name.data(),n[0]*2);f.write((char*)a.id.data(),n[1]*2);}
 f.close();if(!f||!MoveFileEx(tmp.c_str(),pinpath.c_str(),MOVEFILE_REPLACE_EXISTING)){DeleteFileW(tmp.c_str());tip(ZL(L"Не удалось сохранить избранное",L"Could not save favorites"));return false;}
 return true;
}
int indexOf(const vector<App>& v,const App& a){for(int i=0;i<int(v.size());i++)if(sameApp(v[i],a))return i;return -1;}
vector<int> dockCounts;
vector<pair<HWND,int>> dockSlots;
int activeDock=-1;
int dockSlotFor(HWND h){
 if(h)for(auto& it:dockSlots)if(it.first==h)return it.second;
 return -1;
}
void buildDock(){
 auto previousDock=move(dock);
 dock=pins;
 for(auto& a:previousDock)if(indexOf(dock,a)<0&&any_of(wins.begin(),wins.end(),[&](auto& v){return sameApp(v.app,a);}))dock.push_back(a);
 running.assign(dock.size(),nullptr);
 dockCounts.assign(dock.size(),0);
 dockSlots.clear();
 HWND dockForeground=GetForegroundWindow();
 for(auto &v:wins){
  if(v.app.id.empty())continue;
  int i=indexOf(dock,v.app);
  if(i<0){
   i=int(dock.size());dock.push_back(v.app);
   running.push_back(nullptr);dockCounts.push_back(0);
  }
  if(!running[i]||v.hwnd==dockForeground)running[i]=v.hwnd;
  ++dockCounts[i];dockSlots.emplace_back(v.hwnd,i);
 }
 activeDock=dockSlotFor(dockForeground);
}
void unreg(){for(auto&v:wins)if(v.thumb){DwmUnregisterThumbnail(v.thumb);v.thumb=nullptr;}}
// SHGetPropertyStoreForWindow + per-process queries are expensive and
// stable for a window lifetime. Validate ownership and expire stale IDs.
struct WindowId{DWORD pid,tid;ULONGLONG until;wstring id;};
map<HWND,WindowId> idCache;
wstring cachedId(HWND h,DWORD pid,DWORD tid){
 if(!loaded)return windowAppId(h);
 auto it=idCache.find(h);auto now=GetTickCount64();
 if(it!=idCache.end()&&it->second.pid==pid&&it->second.tid==tid&&now<it->second.until)
  return dockWindowId(it->second.id,pins);
 auto id=windowAppId(h);
 if(idCache.size()>=256)idCache.clear();
 // Cache the raw identity. Changing a pin must immediately rebind existing
 // windows, including preview snapshots created before the cache expires.
 idCache[h]={pid,tid,now+(id.empty()?3000:90000),id};
 return dockWindowId(id,pins);
}
// Alt+Tab requests a title-bearing snapshot independent of the live dock
// and overview. It must not mutate either one or allocate DWM thumbnails.
void refreshWindows(vector<Win>* snapshot=nullptr,HMONITOR filterMonitor=nullptr){
 struct Query{vector<Win>* target;HMONITOR monitor;} context{snapshot,filterMonitor};
 if(snapshot)snapshot->clear();
 else{hits.clear();pressed={};dragging=false;unreg();wins.clear();}
 EnumWindows([](HWND h,LPARAM param)->BOOL {
  auto& query=*reinterpret_cast<Query*>(param);
  auto snapshot=query.target;
  if(!IsWindowVisible(h)||h==GetShellWindow()||h==ov)return TRUE;
  auto style=GetWindowLongPtr(h,GWL_EXSTYLE);
  if((style&(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE))||(!(style&WS_EX_APPWINDOW)&&GetWindow(h,GW_OWNER)))return TRUE;
  DWORD pid=0;auto tid=GetWindowThreadProcessId(h,&pid);if(!tid||pid==GetCurrentProcessId())return TRUE;
  if(query.monitor&&MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST)!=query.monitor)return TRUE;
  wchar_t title[512]={};if(!GetWindowText(h,title,512))return TRUE;
  DWORD cloak=0;DwmGetWindowAttribute(h,DWMWA_CLOAKED,&cloak,sizeof cloak);
  // A single desktop needs no per-window shell RPC on the idle path.
  if(cloak||((snapshot||opened||desks.count()>1)&&!desks.here(h)))return TRUE;
  RECT r{};if(!GetWindowRect(h,&r))return TRUE;if(!IsIconic(h)&&(r.right-r.left<60||r.bottom-r.top<40))return TRUE;
  Win v;v.hwnd=h;v.pid=pid;v.tid=tid;v.app={title,cachedId(h,pid,tid)};
  if(opened||snapshot)v.title=title;
  auto p=v.app.id.find_last_of(L"\\/");if(p!=wstring::npos&&p+1<v.app.id.size()){v.app.name=v.app.id.substr(p+1);if(v.app.name.size()>4&&_wcsicmp(v.app.name.c_str()+v.app.name.size()-4,L".exe")==0)v.app.name.resize(v.app.name.size()-4);}
  if(snapshot){snapshot->push_back(move(v));return TRUE;}
  if(!opened){wins.push_back(move(v));return TRUE;}
  if(SUCCEEDED(DwmRegisterThumbnail(ov,h,&v.thumb)))DwmQueryThumbnailSourceSize(v.thumb,&v.size);
  if(v.size.cx<1||v.size.cy<1)v.size={800,500};
  RECT o;GetWindowRect(ov,&o);float s=GetDpiForWindow(ov)/96.f;
  if(IsIconic(h)||!IntersectRect(&o,&o,&r)){v.start={};}
  else{GetWindowRect(ov,&o);v.start=rect((r.left-o.left)/s,(r.top-o.top)/s,(r.right-r.left)/s,(r.bottom-r.top)/s);}
  wins.push_back(move(v));return TRUE;
 },reinterpret_cast<LPARAM>(&context));
 if(!snapshot)buildDock();
}
void syncPanels(){
 // Edge reveal and reserve() explicitly repaint an appbar as it reappears.
 for(auto&p:panels)if(!p->hidden||IsWindowVisible(p->hwnd))InvalidateRect(p->hwnd,NULL,FALSE);
}
#include "displaydesktop.h"
void post(int action){PostMessage(control,command,action,0);}
namespace Resident{void refresh(bool);void schedule();}
void tick(){desks.refresh();syncPanels();if(opened){refreshWindows();InvalidateRect(ov,NULL,FALSE);}else Resident::schedule();}
namespace Finder{void stop();}
void resumeEdges();
void hide(bool restore=true){
 if(!opened)return;
 Finder::stop();motion.stop();motion={};clearDash();
 KillTimer(ov,iconTimer);trackingOverview=iconFramePending=false;
 opened=false;KillTimer(ov,2);unreg();wins.clear();ShowWindow(ov,SW_HIDE);
 // Reuse the surface for rapid toggles and desktop changes, then evict it.
 screen.clearImages();trimIcons(true);SetTimer(control,9,900,NULL);notice.clear();hits.clear();dragging=false;pressed={};
#ifdef ZORIDESK_PROFILE
 frameLog.finish();
#endif
 if(GetCapture()==ov)ReleaseCapture();
 syncPanels();
 if(!exiting){Resident::refresh(false);Resident::schedule();resumeEdges();}
 if(restore&&IsWindow(previous)&&desks.here(previous))SetForegroundWindow(previous);
}
void closeOverview(){
 if(!opened||motion.closing())return;
 motion.begin(0,0,178);
 if(!motion.duration)hide();
}
void finishClose(){
 HWND target=motion.focusAfterClose;
 if(!target||!IsWindow(target)||!desks.here(target)){hide();return;}
 Win selected{};selected.hwnd=target;
 selected.tid=GetWindowThreadProcessId(target,&selected.pid);
 hide(false);
 if(selected.tid)Switcher::selectWindow(move(selected),false);
}
void activate(HWND h){
 if(!IsWindow(h))return;
 motion.focusAfterClose=h;
 // Windows supplies its own restore animation for minimized apps. Avoid
 // expanding an unrelated monitor's thumbnail or delaying either case.
 for(auto& v:wins)if(v.hwnd==h&&v.thumb&&width(v.start)>0&&!IsIconic(h)){
  motion.begin(0,0,168);
  if(motion.duration)return;
  break;
 }
 finishClose();
}
void sendWin(WORD key){
 INPUT a[4]={};for(int i=0;i<4;i++){a[i].type=INPUT_KEYBOARD;a[i].ki.wVk=(i==0||i==3)?VK_LWIN:key;a[i].ki.dwFlags=i>=2?KEYEVENTF_KEYUP:0;a[i].ki.dwExtraInfo=0x1ABCAA;}
 SendInput(4,a,sizeof(INPUT));
}
int resumeOverview=0;
ULONGLONG resumeAfter=0;
void cancelResume(){
 resumeOverview=0;
 KillTimer(control,5);
}
void go(int i,bool refreshed=false){
 // A disappearing last desktop must not unexpectedly create a replacement.
 const bool create=i==desks.count();
 if(!refreshed)desks.refresh();if(!desks.mgr){hide();sendWin(VK_TAB);return;}
 if(create)i=desks.count();
 else if(i<0||i>=desks.count())return;
 cancelResume();
 if(i==desks.active){hide();return;}
 hide(false);
 if(desks.go(i)){
  if(create)desks.refresh();else desks.active=i;
  syncPanels();SetTimer(control,4,450,nullptr);
 }else sendWin(VK_TAB);

}
#include "power.h"
#include "quick.h"
// Reuse the formatted text across monitors and animation frames. The timer
// tracks its own minute so a hover paint cannot consume the next clock tick.
ULONGLONG clockMinute(const SYSTEMTIME& st){
 return ((((ULONGLONG(st.wYear)*13+st.wMonth)*32+st.wDay)*24+st.wHour)*60+st.wMinute);
}
const wstring& clockText(){
 SYSTEMTIME st;GetLocalTime(&st);
 static ULONGLONG last=0;
 static wstring value;
 auto key=clockMinute(st)*4+2*int(englishUI)+int(prefs.clockDay);
 if(key!=last){
  wchar_t date[80]{},tm[16]{};
  GetDateFormatEx(ZL(L"ru-RU",L"en-US"),0,&st,prefs.clockDay?L"ddd, d MMM":L"d MMM",date,80,nullptr);
  swprintf_s(tm,L"%02d:%02d",st.wHour,st.wMinute);
  value=wstring(date)+L"  "+tm;last=key;
 }
 return value;
}

#include "productivity.h"
#include "bar.h"
void hit(Kind k,int i,Box b){hits.push_back({k,i,b});}
Hit at(float x,float y){for(auto it=hits.rbegin();it!=hits.rend();++it)if(inside(it->b,x,y))return *it;return {};}
// Hover is a set of regions. The close button and the task caption extend
// beyond the clickable rectangle, so comparing the top hit alone is insufficient.
int barHover(float x,float y,float w){
 return y>=stripMargin()&&y<top+stripMargin()&&x>=0&&x<w?zone(x,w):0;
}
bool hoverChanged(float x,float y,const Hit& now){
 Hit old=at(x,y);
 if(old.k!=now.k||old.i!=now.i||barHover(x,y,screen.w)!=barHover(mx,my,screen.w))return true;
 if(!grid)for(auto& v:wins){
  Box hot=pad(v.pos,-23);
  if(inside(hot,x,y)!=inside(hot,mx,my))return true;
 }
 return false;
}
void thumbs(bool visible,float t){
 for(auto& v:wins)if(v.thumb){
  if(!visible&&v.lastVisible==FALSE)continue;
  DWM_THUMBNAIL_PROPERTIES p={};p.dwFlags=DWM_TNP_VISIBLE|DWM_TNP_RECTDESTINATION|DWM_TNP_OPACITY|DWM_TNP_SOURCECLIENTAREAONLY;
  p.fVisible=visible;p.fSourceClientAreaOnly=FALSE;
  bool animate=width(v.start)>0;
  auto lerp=[&](float a,float b){return LONG(roundf((animate?(1-t)*a+t*b:b)*screen.s));};
  p.rcDestination={lerp(v.start.left,v.pos.left),lerp(v.start.top,v.pos.top),lerp(v.start.right,v.pos.right),lerp(v.start.bottom,v.pos.bottom)};
  bool held=dragging&&pressed.k==Task&&pressed.i<int(wins.size())&&wins[pressed.i].hwnd==v.hwnd;
  p.opacity=BYTE((held?115.f:animate?255.f:255.f*t)*clamp((1-motion.apps)*2.5f,0.f,1.f));
  if(motion.focusAfterClose&&motion.focusAfterClose!=v.hwnd)
   p.opacity=BYTE(p.opacity*(t*t*(3-2*t)));
  // DWM keeps live previews up to date without another property submission.
  if(v.lastVisible==p.fVisible&&v.lastAlpha==p.opacity&&EqualRect(&v.lastRect,&p.rcDestination))continue;
  if(SUCCEEDED(DwmUpdateThumbnailProperties(v.thumb,&p))){
   v.lastRect=p.rcDestination;v.lastAlpha=p.opacity;v.lastVisible=p.fVisible;
  }
 }
}
int cols=1,capacity=1;
#include "library.h"
#include "search.h"
#include "workspaces.h"
struct DesktopStrip {
 float rowH,rowW,x;int shown,first;
 DesktopStrip(float w,float h){
  rowH=clamp(h*.115f,50.f,115.f);rowW=clamp(rowH*w/h,90.f,210.f);
  shown=max(1,min(desks.count(),int((w-115)/(rowW+16))));
  first=clamp(desks.active-shown/2,0,max(0,desks.count()-shown));
  x=(w-shown*(rowW+16)-32)/2;
 }
 Box frame(int i)const{return rect(x+(i-first)*(rowW+16),110,rowW,rowH);}
};
void appView(float w,float h,float base){
 auto& c=screen;
 DesktopStrip strip(w,h);auto [rowH,rowW,x,shown,first]=strip;
 if(motion.apps>=1){
 for(int i=first;i<first+shown;i++,x+=rowW+16){
  Box b=rect(x,110,rowW,rowH);c.desk(b,skinRadius(9));
  if(i==desks.active||inside(b,mx,my))c.line(pad(b,-3),11,i==desks.active?palette().accent:palette().sub,2);
  deskBadge(i,x+6,117);hit(Workspace,i,b);workspaceClose(i,b.right-20,130);
 }
 Box add=rect(x,110+rowH/2-18,36,36);plusButton(add);hit(NewDesk,desks.count(),add);
 }
 // Raise the grid from below the moving workspace, without a full-screen opacity layer.
 float rise=1-motion.apps;
 c.rt->SetTransform(D2D1::Matrix3x2F::Translation(0,rise*(h-110-rowH)));
 float y=110+rowH+16;
 if(!alternateQuery.empty()&&base-y>181){
  float labelWidth=min(w-32,400.f);auto t=palette();
  auto label=rect((w-labelWidth)/2,y,labelWidth,28);
  c.fill(label,14,t.card,.94f);
  c.text(ZL(L"Другая раскладка  ·  ",L"Other keyboard layout  ·  ")+alternateQuery,pad(label,4),13,t.ink,true);
  y+=34;
 }
 if(!Library::current.empty()&&query.empty()){
  Box back=rect(w/2-138,y,276,34);c.fill(back,17,palette().card);
  c.text(L"‹    "+Library::current,pad(back,5),14,palette().ink,true);hit(FolderBack,0,back);y+=40;
 }
 float bottom=base-31,area=max(110.f,bottom-y),cw;
 bool compact=prefs.skin==2;
 cols=compact?clamp(int((w-64)/285),1,4):clamp(int((w-100)/124),3,8);
 int rows=compact?clamp(int(area/65),1,8):clamp(int(area/116),1,4);
 capacity=cols*rows;pages=max(1,(int(filtered.size())+capacity-1)/capacity);page=clamp(page,0,pages-1);
 cw=min((w-95)/cols,compact?320.f:160.f);float ch=min(area/rows,compact?72.f:145.f),sz=min({68.f,ch*.53f,cw*.62f});
 y+=(area-rows*ch)*.5f;
 if(answer.kind!=Instant::Kind::None){
  auto t=palette();float wide=min(510.f,w-48),cy=y+min(area*.42f,155.f);
  auto card=rect((w-wide)/2,cy-56,wide,112);
  c.fill(card,skinRadius(18),t.card);
  bool result=answer.kind==Instant::Kind::Result;
  auto title=result?answer.value:answer.kind==Instant::Kind::Zero?ZL(L"На ноль делить нельзя",L"Cannot divide by zero"):L"= (120 + 30) × 15%";
  c.text(title,rect(card.left+10,cy-47,wide-20,54),result?30:21,t.ink,true);
  c.text(result?ZL(L"Enter · Скопировать результат",L"Enter · Copy result"):ZL(L"Введите выражение после знака =",L"Type an expression after ="),rect(card.left+8,cy+10,wide-16,30),14,t.sub);
 }else if(filtered.empty())c.text(loaded?ZL(L"Ничего не найдено",L"No results"):ZL(L"Загрузка приложений…",L"Loading applications…"),rect(0,y,w,area),20,0xeeeeee,true);
 for(int i=0;i<capacity&&i+page*capacity<int(filtered.size());i++){
  int idx=filtered[i+page*capacity];float cx=w/2+((i%cols)-(cols-1)/2.f)*cw,cy=y+ch*(i/cols+.5f)-10;
  Box b=rect(cx-cw*.46f,cy-ch*.45f+10,cw*.92f,ch*.90f);
  if(compact||prefs.skin>=3){
   auto t=palette();float r=skinRadius(19);
   c.fill(b,r,t.card,prefs.skin==4?.74f:.94f);if(prefs.skin!=4)c.surface(b,r,t.accent,.065f);
   if(prefs.skin==4)c.rt->DrawRoundedRectangle(D2D1::RoundedRect(b,r,r),c.color(t.accent,.62f),1);
   if(compact){cx=b.left+sz*.5f+14;cy=(b.top+b.bottom)*.5f;}
  }
  if(inside(b,mx,my)||((!query.empty()||chosen!=page*capacity)&&chosen==i+page*capacity)){c.fill(b,skinRadius(15),palette().accent,.22f);c.line(pad(b,1),skinRadius(15),palette().accent,1.45f);}
  Library::draw(idx,b,cx,cy,sz);
 }
 for(int i=0;i<pages;i++){Box b=rect(w/2+(i-(pages-1)*.5f)*17-3,base-22,6,6);c.fill(i==page?rect(b.left-3,b.top,12,6):b,3,i==page?palette().accent:palette().sub);hit(Next,i,pad(b,-5));}
 if(page){Box b=rect(5,h*.5f-30,45,65);c.glyph(L"\uE76B",b,21);hit(Back,page-1,b);}
 if(page+1<pages){Box b=rect(w-50,h*.5f-30,45,65);c.glyph(L"\uE76C",b,21);hit(Next,page+1,b);}
 c.rt->SetTransform(D2D1::Matrix3x2F::Identity());
}
void windowsView(float w,float h,float base,float t){
 auto& c=screen;
 float dw=min(w*.835f,(base-137)*w/h),dh=dw*h/w;
 Box dest=rect((w-dw)/2,108+(base-120-dh)/2,dw,dh);
 Box b={dest.left*t,dest.top*t,w+(dest.right-w)*t,h+(dest.bottom-h)*t};
 float blend=motion.apps;
 DesktopStrip strip(w,h);
 auto morph=[blend](Box a,Box target){
  return Box{a.left+(target.left-a.left)*blend,a.top+(target.top-a.top)*blend,
             a.right+(target.right-a.right)*blend,a.bottom+(target.bottom-a.bottom)*blend};
 };
 Box paper=morph(b,strip.frame(desks.active));
 c.desk(paper,skinRadius(22)*t*(1-blend)+skinRadius(9)*blend);
 if(!motion.duration&&!dragging&&desks.count()>1){
  float x=w-28;
  auto t=palette();float sw=min(w*.64f,395.f);
  if(x-w*.5f-sw*.5f>=120)
   c.text(ZL(L"Стол ",L"Desk ")+to_wstring(desks.active+1),rect(x-108,53,86,32),14,t.ink,true);
  workspaceClose(desks.active,x,69);
 }
 for(int dir:{-1,1}){
  int i=desks.active+dir;if(i<0)continue;
  Box a=rect(b.left+dir*(width(b)+33),b.top,width(b),height(b));
  if(i==desks.count()){
   a=morph(a,rect(strip.x+strip.shown*(strip.rowW+16),110+strip.rowH/2-18,36,36));
   c.fill(a,22,palette().field);
   Box plus=rect((a.left+min(w,a.right))/2-17,(a.top+a.bottom)/2-17,34,34);
   plusButton(plus);hit(NewDesk,i,a);
  }else{
   a=morph(a,strip.frame(i));c.desk(a,skinRadius(22-13*blend));hit(Workspace,i,a);
   if(!motion.duration&&!dragging){
    float x=dir<0?a.right-22:a.left+22;
    if(x>15&&x<w-15){deskBadge(i,x-15,a.top+9);workspaceClose(i,x,a.top+57);}
   }
  }
  if(!motion.duration&&inside(a,mx,my))c.line(pad(a,-2),24,0xbacafb,3);
 }
 int n=int(wins.size()); if(!n)return;
 int nc=1;float best=0;
 for(int j=1;j<=n;j++){
  int r=(n+j-1)/j;float ww=(dw-15)/j-18,hh=(dh+18)/r-54,sum=0;
  for(auto&v:wins){float k=max(0.f,min(ww/v.size.cx,hh/v.size.cy));sum+=k*k*v.size.cx*v.size.cy;}
  if(sum>best){best=sum;nc=j;}
 }
 int rows=(n+nc-1)/nc;
 float cw=(dw-15)/nc,ch=(dh+14)/rows;
 for(int i=0;i<n;i++){
  auto& v=wins[i];int row=i/nc;int count=min(n-row*nc,nc);
  float cx=w/2+(i%nc-(count-1)*.5f)*cw,cy=dest.top-7+ch*(row+.5f)-8;
  float scale=min({1.f,max(4.f,cw-20)/v.size.cx,max(4.f,ch-54)/v.size.cy});
  float ww=v.size.cx*scale,hh=v.size.cy*scale;
  Box a=rect(cx-ww/2,cy-hh/2,ww,hh);
  Box tab=strip.frame(desks.active);
  v.pos=morph(a,rect(tab.left+(a.left-dest.left)*strip.rowW/dw,
                     tab.top+(a.top-dest.top)*strip.rowH/dh,ww*strip.rowW/dw,hh*strip.rowH/dh));
  bool hot=inside(pad(a,-23),mx,my)&&!dragging;
  if(t>=1&&blend<=0){
   for(int d=9;d>0;d-=3)c.fill(pad(a,-float(d)),float(d+1),0,.11f);
   if(hot)c.line(pad(a,-2),6,palette().accent,2);
   if(!v.thumb){c.fill(a,5,0x323236);c.text(v.title,a);}
   hit(Task,i,pad(a,-7));
   float icon=min(37.f,ch*.20f);
   drawIcon(v.app,rect(cx-icon/2,a.bottom+3,icon,icon));
   if(hot){
    Box close=rect(a.right-13,a.top-22,26,22);
    c.fill(close,11,inside(close,mx,my)?0xc4413b:0x353538);c.glyph(L"\uE711",close,11);hit(CloseTask,i,close);
    float tw=min(360.f,cw-8);
    Box title=rect(cx-tw/2,a.bottom+4,tw,29);c.fill(title,12,palette().card,.97f);c.text(v.title,pad(title,4),13,palette().ink,true);
   }
  }
 }
}
#include "dash.h"
void clearDash(){dashFx.reset();}
void paintOverview(){
 if(iconFramePending){KillTimer(ov,iconTimer);iconFramePending=false;}
 if(!opened||IsIconic(ov))return;
 // Do not strand the user behind a blank topmost window.
 auto gridState=HANDLE(INT_PTR(grid?2:1));
 if(GetPropW(ov,L"ZoriDeskGrid")!=gridState)SetPropW(ov,L"ZoriDeskGrid",gridState);
#ifdef ZORIDESK_PROFILE
 frameLog.before();
#endif
 if(!screen.begin(ov,palette().back,true)){post(Dismiss);return;}

 float w=screen.w,h=screen.h;auto& c=screen;
 if(!c.paper&&!motion.wallpaperTried){motion.wallpaperTried=true;c.wallpaper();}
 float t=motion.overview;
 hits.clear();
 int n=int(dock.size());DashLayout layout(w,h,n);float base=layout.base;
 if(motion.apps>0||motion.toApps>0){if(prefs.blur)c.drawBlur(motion.apps);appView(w,h,base);}
 if(motion.apps<1)windowsView(w,h,base,t);
 {
  
  
  float margin=float(stripMargin());
  c.rt->SetTransform(D2D1::Matrix3x2F::Translation(0,margin));
  topBar(c,barHover(mx,my,w));Slots layoutBar(w);
  for(int i=1;i<WCount;i++)if(prefs.placement[i]){
   Box area=layoutBar.b[i];area.top+=margin;area.bottom+=margin;hit(WidgetHit,i,area);
  }
  if(layoutBar.fallback)hit(WidgetHit,0,rect(w/2-22,margin,44,float(top)));
  c.rt->SetTransform(D2D1::Matrix3x2F::Translation(0,-96*(1-t)));
  c.rt->PushAxisAlignedClip(rect(0,top+96*(1-t),w,h),D2D1_ANTIALIAS_MODE_ALIASED);
  float sy=max(49.f,top+margin+5.f);
  float sw=min(w*.64f,prefs.skin==2?520.f:prefs.skin==3?450.f:395.f);Box search=rect((w-sw)/2,sy,sw,40);
  Finder::draw(c,search);
  c.rt->PopAxisAlignedClip();
  c.rt->SetTransform(D2D1::Matrix3x2F::Identity());
  renderDash(c,layout,n,t);
  if(!notice.empty()){Box a=rect(w/2-195,base-48,390,38);c.fill(a,16,0x111114,.98f);c.text(notice,a);}
  if(dragging){Box a=rect(mx-28,my-28,56,56);c.fill(a,15,0x26262a);if(pressed.k==Task&&pressed.i<int(wins.size()))drawIcon(wins[pressed.i].app,pad(a,5));else if(pressed.k==Program)drawIcon(apps[pressed.i],pad(a,5));else if(pressed.k==Icon)drawIcon(dock[pressed.i],pad(a,5));}
 }
 if(Library::naming){
  auto theme=palette();float x=w/2,y=h/2;
  c.fill(rect(0,0,w,h),0,0,.48f);c.fill(rect(x-190,y-90,380,180),22,theme.card);
  c.text(ZL(L"Название папки",L"Folder name"),rect(x-176,y-79,352,32),18,theme.ink,true);
  c.fill(rect(x-166,y-35,332,43),10,theme.field);
  c.text(Library::editing+L"│",rect(x-152,y-35,304,43),16,theme.ink,false,true);
  c.text(ZL(L"Отмена",L"Cancel"),rect(x-165,y+27,158,38),14,theme.ink,true);
  Box ok=rect(x+7,y+27,158,38);c.fill(ok,14,theme.accent);c.text(ZL(L"Готово",L"Done"),ok,14,accentInk(theme.accent),true);
 }
 thumbs(motion.apps<1,t);c.end();motion.presented();
#ifdef ZORIDESK_PROFILE
 if(IsWindowVisible(ov)){
  frameLog.record(c.gpu);
  if(!motion.duration)frameLog.finish();
 }
#endif
}
namespace Resident{extern HWND wnd;void refresh(bool);}
void suspendEdges();
void show(bool appsMode){
 suspendEdges();
 ZoriDeskPower::dismiss();if(Resident::wnd)ShowWindow(Resident::wnd,SW_HIDE);
#ifdef ZORIDESK_PROFILE
 if(!opened)frameLog.begin(appsMode?"open-grid":"open");
#endif
 KillTimer(control,9);
 dismissQuick();
 if(!opened){
  DWORD cloak=0;DwmGetWindowAttribute(ov,DWMWA_CLOAKED,&cloak,sizeof cloak);
  if(cloak){
   auto fresh=CreateWindowEx(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,overviewClass,L"ZoriDesk Overview",WS_POPUP,0,0,0,0,NULL,NULL,GetModuleHandle(nullptr),NULL);
   if(fresh){screen.release();DestroyWindow(ov);ov=fresh;BOOL val=TRUE;DwmSetWindowAttribute(ov,DWMWA_TRANSITIONS_FORCEDISABLED,&val,sizeof val);}
  }
  previous=GetForegroundWindow();
  POINT pt;GetCursorPos(&pt);MONITORINFO mi={sizeof mi};GetMonitorInfo(MonitorFromPoint(pt,MONITOR_DEFAULTTOPRIMARY),&mi);auto r=mi.rcMonitor;
  if(prefs.blur)screen.frame.capture(r);
  SetWindowPos(ov,HWND_TOPMOST,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE);
  opened=true;desks.refresh();refreshWindows();mx=-100;my=-100;
 }
 Library::reset();query.clear();Finder::stop();filter();grid=appsMode;
 motion.begin(1,grid?1.f:0.f,250);
 // Prime the same surface while hidden. No second full-screen bitmap.
 if(!IsWindowVisible(ov)&&!screen.rt)paintOverview();
 ShowWindow(ov,SW_SHOW);if(!IsWindowVisible(ov))ShowWindow(ov,SW_SHOW);SetForegroundWindow(ov);SetFocus(ov);
 InvalidateRect(ov,NULL,FALSE);UpdateWindow(ov);
}
void switchGrid(bool g){
 if(dragging)return;
 grid=g;Library::reset();query.clear();Finder::stop();filter();motion.begin(1,g?1.f:0.f,235);
}
void togglePin(App a){
 if(!loaded){tip(ZL(L"Список приложений ещё загружается",L"Applications are still loading"));return;}
 auto backup=pins;
 int i=indexOf(pins,a);
 if(i>=0)pins.erase(pins.begin()+i);else if(!a.id.empty()&&pins.size()<40)pins.push_back(a);
 if(!savePins())pins=move(backup);buildDock();InvalidateRect(ov,NULL,FALSE);
}
#include "popup.h"
#include "taskaction.h"
void run(App a){if(launchApp(a))hide(false);else tip(ZL(L"Не удалось запустить приложение",L"Could not start application"));}
void context(Hit b){
 if(b.k==AllApps){post(AppIconPage);return;}
 POINT p;GetCursorPos(&p);
 if(b.k==Workspace||b.k==NewDesk){
  if(b.k==Workspace&&desks.count()>1&&menu(ov,{{1,ZL(L"Закрыть рабочий стол ",L"Close desktop ")+to_wstring(b.i+1)}},p)==1){
   removeWorkspace(b.i);
  }return;
 }
 if(b.k==Folder){
  auto name=Library::folders[-1-b.i];
  int choice=menu(ov,{{1,ZL(L"Открыть папку",L"Open folder")},{2,ZL(L"Переименовать",L"Rename")},{3,ZL(L"Расформировать папку",L"Ungroup folder")}},p);
  if(choice==1)Library::open(b.i);
  if(choice==2)Library::begin(L"",name);
  if(choice==3){for(auto& kv:Library::index)if(kv.second.folder==name)kv.second.folder.clear();Library::update();}
  return;
 }
 if(b.k!=Task&&b.k!=Icon&&b.k!=Program)return;
 App a=b.k==Task?wins[b.i].app:b.k==Icon?dock[b.i]:apps[b.i];
 HWND h=b.k==Task?wins[b.i].hwnd:b.k==Icon?running[b.i]:nullptr;
 vector<pair<int,wstring>> opts={{1,ZL(L"Открыть",L"Open")},{2,indexOf(pins,a)>=0?ZL(L"Открепить от дока",L"Unpin from dock"):ZL(L"Закрепить в доке",L"Pin to dock")}};
 if(b.k==Program){
  auto& v=Library::index[a.id];
  opts.insert(opts.begin()+1,{4,v.favorite?ZL(L"Открепить в меню",L"Unpin from grid"):ZL(L"Закрепить в меню",L"Pin to grid")});
  opts.push_back({0,L""});opts.push_back({5,ZL(L"Создать папку…",L"Create folder…")});
  if(!v.folder.empty())opts.push_back({6,ZL(L"Извлечь из папки",L"Remove from folder")});
  for(int i=0;i<int(Library::folders.size());i++)if(Library::folders[i]!=v.folder)opts.push_back({2000+i,ZL(L"В папку  ›  ",L"Move to  ›  ")+Library::folders[i]});
 }
 TaskAction task(h);
 if(h){opts.push_back({7,ZL(L"Новое окно",L"New window")});opts.push_back({0,L""});for(int i=0;i<desks.count();i++)if(i!=desks.active)opts.push_back({10+i,ZL(L"На рабочий стол ",L"Move to desktop ")+to_wstring(i+1)});
 opts.push_back({10+desks.count(),ZL(L"На новый рабочий стол",L"Move to new desktop")});opts.push_back({0,L""});opts.push_back({3,ZL(L"Закрыть окно",L"Close window")});}
 if(task.available())opts.push_back({8,ZL(L"Завершить задачу…",L"End task…")});
 int sel=menu(ov,opts,p);
 if(sel==1){if(h)activate(h);else run(a);}else if(sel==2)togglePin(a);
 else if(sel==8)task.ask(ov,p);
 else if(sel==3&&task.sameWindow()){PostMessage(h,WM_CLOSE,0,0);SetTimer(control,4,350,nullptr);}
 else if(sel==7)run(a);
 else if(sel==5)Library::begin(a.id,L"");
 else if(sel==4||sel==6||sel>=2000){
  auto& v=Library::index[a.id];if(sel==4)v.favorite=!v.favorite;
  else v.folder=sel==6?L"":Library::folders[sel-2000];
  Library::update();
 }
 else if(sel>=10){if(!desks.move(h,sel-10))tip(ZL(L"Windows не разрешила перенос",L"Windows could not move the window"));tick();}
}
#include "fileprovider.h"
#include "actions.h"
#include "stockbar.h"
void click(Hit b){
 if(b.k!=Search&&b.k!=Clear)Finder::stop();
 switch(b.k){
 case WidgetHit:if(b.i==WDesks)selectDot(DotRow(b.b).index(mx));else if(b.i)showWidget(b.i,ov);else post(WidgetPage);break;
 case Task:activate(wins[b.i].hwnd);break;
 case CloseTask:{
  if(b.i<0||b.i>=int(wins.size()))break;
  auto item=wins[b.i];
  if(desks.here(item.hwnd)&&Switcher::sameWindow(item))PostMessage(item.hwnd,WM_CLOSE,0,0);
  SetTimer(control,4,400,nullptr);break;
 }
 case Icon:if(running[b.i]&&!(GetKeyState(VK_CONTROL)&0x8000))activate(running[b.i]);else run(dock[b.i]);break;
 case Folder:Library::open(b.i);break;
 case FolderBack:Library::open(0);break;
 case Program:run(apps[b.i]);break;
 case AllApps:switchGrid(!grid);break;
 case Search:
  if(!grid){grid=true;filter();motion.begin(1,1,215);}
  Finder::focus(max(0.f,mx-b.b.left-44));break;
 case Clear:query.clear();Finder::cursor=0;Finder::changed();break;
 case Back:case Next:page=b.i;chosen=page*capacity;break;
 case Calendar:post(CalendarPage);break;case Settings:hide(false);quick();break;
 case CloseDesk:removeWorkspace(b.i);break;
 case Workspace:case NewDesk:go(b.i);break;
 default:closeOverview();break;}
}
void drop(Hit b){
 if(pressed.k==Task&&pressed.i<int(wins.size())&&(b.k==Workspace||b.k==NewDesk)){
  if(!desks.move(wins[pressed.i].hwnd,b.i))tip(ZL(L"Windows не разрешила перенос",L"Windows could not move the window"));tick();
 }
 if(pressed.k==Program||pressed.k==Icon){
  if(!loaded){tip(ZL(L"Список приложений ещё загружается",L"Applications are still loading"));return;}
  App a=pressed.k==Program?apps[pressed.i]:dock[pressed.i];int i=indexOf(pins,a);
  if(b.k==Icon||b.k==AllApps){
   if(i>=0)pins.erase(pins.begin()+i);
   if(pins.size()<40)pins.insert(pins.begin()+min<int>(b.k==Icon?b.i:INT_MAX,int(pins.size())),a);
   savePins();buildDock();
  }else if(pressed.k==Icon&&i>=0&&my<screen.h-110)togglePin(a);
 }
}
LRESULT CALLBACK overviewProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){PAINTSTRUCT ps;BeginPaint(h,&ps);paintOverview();EndPaint(h,&ps);return 0;}
 if(m==WM_CLOSE){hide();return 0;}
 if(m==WM_APP+49||(m==WM_TIMER&&w==1&&!frameClock.alarm)){
  if(!opened||!motion.duration)return 0;
  motion.advance();
  if(!motion.duration&&motion.overview==0)finishClose();
  else{InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);}
  return 0;
 }
 if(m==WM_ACTIVATE&&LOWORD(w)==WA_INACTIVE&&opened&&!menuActive)SetTimer(h,2,150,nullptr);
 if(m==WM_TIMER&&w==2){KillTimer(h,2);if(opened&&!menuActive&&GetForegroundWindow()!=h)hide(false);return 0;}
 if(m==WM_TIMER&&(w==DashFeedback::tween||w==DashFeedback::tooltip)){
  if(w==DashFeedback::tooltip){KillTimer(h,w);dashFx.label=true;}
  if(opened)InvalidateRect(h,nullptr,FALSE);else KillTimer(h,w);
  return 0;
 }
 if(m==WM_TIMER&&w==iconTimer){
  KillTimer(h,iconTimer);iconFramePending=false;
  if(opened&&!motion.duration)InvalidateRect(h,nullptr,FALSE);
  return 0;
 }
 if(!opened)return DefWindowProc(h,m,w,l);
 if(m==WM_TIMER&&w==Finder::blink){
  if(!Finder::focused){KillTimer(h,w);return 0;}
  if(!motion.duration&&!menuActive&&!dragging&&!Library::naming&&!Finder::selectAll){
   Finder::lit=!Finder::lit;InvalidateRect(h,nullptr,FALSE);
  }
  return 0;
 }
 if(m==WM_SETCURSOR&&LOWORD(l)==HTCLIENT&&at(mx,my).k==Search){SetCursor(LoadCursor(nullptr,IDC_IBEAM));return TRUE;}
 if(Library::naming){
  if(m==WM_KEYDOWN&&w==VK_ESCAPE)Library::naming=false;
  if(m==WM_CHAR){
   auto& name=Library::editing;
   if(w==13)Library::finish();
   else if(w==8&&!name.empty())name.resize(Finder::prev(name,name.size()));
   else if(w>=32&&name.size()<32)name+=wchar_t(w);
  }
  if(m==WM_LBUTTONUP){
   float dx=GET_X_LPARAM(l)/screen.s-screen.w/2,dy=GET_Y_LPARAM(l)/screen.s-screen.h/2;
   if(dy>=27&&dy<65&&abs(dx)<165){if(dx>0)Library::finish();else Library::naming=false;}
  }
  if(m==WM_KEYDOWN||m==WM_CHAR||m==WM_LBUTTONUP){InvalidateRect(h,nullptr,FALSE);return 0;}
  if(m>=WM_MOUSEFIRST&&m<=WM_MOUSELAST)return 0;
 }
 if(motion.closing()&&(m==WM_KEYDOWN||m==WM_CHAR||m==WM_MOUSEWHEEL))return 0;
 if(dragging&&(m==WM_KEYDOWN||m==WM_CHAR||m==WM_MOUSEWHEEL)){
  if(m==WM_KEYDOWN&&w==VK_ESCAPE){ReleaseCapture();InvalidateRect(h,nullptr,FALSE);}
  return 0;
 }
 if(m==WM_KEYDOWN){
  bool ctrl=(GetKeyState(VK_CONTROL)&0x8000)!=0;
  if(grid&&ctrl&&w=='D'){
   if(!(l&(1LL<<30)))Library::toggleSelectedFavorite();
   return 0;
  }
  if(Finder::key(w,ctrl)){InvalidateRect(h,nullptr,FALSE);return 0;}
  if(w==VK_ESCAPE&&grid&&!Library::current.empty())Library::open(0);
  else if(w==VK_ESCAPE){if(grid)switchGrid(false);else closeOverview();}
  else if(w==VK_TAB)switchGrid(!grid);
  else if(ctrl&&w==VK_DELETE&&!Finder::focused&&!grid&&!motion.duration&&!(l&(1LL<<30)))removeWorkspace(desks.active);
  else if(w==VK_RETURN&&grid&&chosen<int(filtered.size())){int i=filtered[chosen];if(i<0)Library::open(i);else run(apps[i]);}
  else if((w==VK_LEFT||w==VK_RIGHT)&&(!grid||ctrl)){int d=desks.active+(w==VK_RIGHT?1:-1);if(d>=0&&d<desks.count())go(d);}
  else if(ctrl&&w>='1'&&w<='9'&&int(w-'1')<desks.count())go(int(w-'1'));
  else if(ctrl&&!(l&(1LL<<30))&&(w=='N'||w==VK_ADD||w==VK_OEM_PLUS))go(desks.count());
  else if(grid&&!filtered.empty()){
   if(w==VK_LEFT)chosen--;if(w==VK_RIGHT)chosen++;if(w==VK_UP)chosen-=cols;if(w==VK_DOWN)chosen+=cols;
   if(w==VK_NEXT)chosen+=capacity;if(w==VK_PRIOR)chosen-=capacity;
   if(w==VK_HOME)chosen=0;
   if(w==VK_END)chosen=int(filtered.size())-1;
   chosen=clamp(chosen,0,int(filtered.size())-1);page=chosen/capacity;
  }
  InvalidateRect(h,nullptr,FALSE);return 0;
 }
 if(m==WM_CHAR){
  Finder::input(wchar_t(w));return 0;
 }
 if(m==WM_MOUSEWHEEL){
  POINT wheel{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&wheel);
  bool overApps=grid&&wheel.y/screen.s>=110+DesktopStrip(screen.w,screen.h).rowH&&!(w&MK_CONTROL);
  static ULONGLONG last=0;static int residue=0;static bool wasGrid=false;
  auto now=GetTickCount64();
  if(now-last>450||overApps!=wasGrid)residue=0;
  last=now;wasGrid=overApps;
  residue-=GET_WHEEL_DELTA_WPARAM(w);
  int steps=residue/WHEEL_DELTA;residue%=WHEEL_DELTA;
  if(!steps)return 0;
  if(overApps){
   int next=clamp(page+steps,0,pages-1);
   if(next!=page){page=next;chosen=page*capacity;InvalidateRect(h,nullptr,FALSE);}
  }else if(desks.count()>1){residue=0;go((desks.active+(steps>0?1:-1)+desks.count())%desks.count());}
  return 0;
 }
 if(m==WM_MOUSELEAVE){
  trackingOverview=false;
  if(!dragging){mx=my=-100;InvalidateRect(h,nullptr,FALSE);}
  return 0;
 }
 if(m==WM_MOUSEMOVE||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP||m==WM_RBUTTONUP){
  float oldX=mx,oldY=my;
  mx=GET_X_LPARAM(l)/screen.s;my=GET_Y_LPARAM(l)/screen.s;
  if(m==WM_MOUSEMOVE&&!trackingOverview&&!dragging){
   TRACKMOUSEEVENT e={sizeof e,TME_LEAVE,h,0};trackingOverview=TrackMouseEvent(&e)!=FALSE;
  }
  if(motion.duration){
   if(m==WM_LBUTTONUP&&GetCapture()==h)ReleaseCapture();
   if(!motion.closing()&&m==WM_LBUTTONDOWN&&at(mx,my).k==Search)click(at(mx,my));
   return 0;
  }
  Hit b=at(mx,my);
  if(m==WM_MOUSEMOVE&&(w&MK_LBUTTON)&&(pressed.k==Task||pressed.k==Icon||pressed.k==Program)&&hypotf(mx-downx,my-downy)>8)dragging=true;
  if(m==WM_MOUSEMOVE&&!dragging&&!hoverChanged(oldX,oldY,b))return 0;
  if(m==WM_LBUTTONDOWN){pressed=b;downx=mx;downy=my;SetCapture(h);}
  if(m==WM_LBUTTONUP){
   if(dragging)drop(b);else if(GetCapture()==h&&b.k==pressed.k&&b.i==pressed.i)click(b);
   dragging=false;pressed={};ReleaseCapture();
  }
  if(m==WM_RBUTTONUP){Finder::stop();context(b);}
  InvalidateRect(h,nullptr,FALSE);return 0;
 }
 if(m==WM_CAPTURECHANGED){dragging=false;pressed={};}
 return DefWindowProc(h,m,w,l);
}
void applyPreferences();
#include "resident.h"

#include "fullscreen.h"
int allocatedMargin=0;
void reserve(Panel& p){
 allocatedMargin=stripMargin();
 SetPropW(p.hwnd,L"ZoriDeskHidden",HANDLE(INT_PTR(p.hidden?2:1)));
 p.intent.reset();
 auto h=p.hwnd;APPBARDATA a={sizeof a};a.hWnd=h;a.uCallbackMessage=appbar;
 if(!p.attached&&!preview)p.attached=SHAppBarMessage(ABM_NEW,&a)!=0;
 a.uEdge=ABE_TOP;a.rc=p.r;
 auto dpi=GetDpiForWindow(h);
 int margin=MulDiv(stripMargin(),dpi,96),barHeight=MulDiv(top,dpi,96);
 int height=p.hidden?0:barHeight+margin*2;
 a.rc.bottom=a.rc.top+height;
 if(p.attached){SHAppBarMessage(ABM_QUERYPOS,&a);a.rc.bottom=a.rc.top+height;SHAppBarMessage(ABM_SETPOS,&a);}
 SetWindowPos(h,HWND_TOPMOST,a.rc.left,a.rc.top+margin,a.rc.right-a.rc.left,barHeight,SWP_NOACTIVATE|(p.hidden?SWP_HIDEWINDOW:SWP_SHOWWINDOW));
}
void removePanels(){
 for(auto&p:panels){
  if(p->attached){APPBARDATA a={sizeof a};a.hWnd=p->hwnd;SHAppBarMessage(ABM_REMOVE,&a);}
  DestroyWindow(p->hwnd);
 }
 panels.clear();
}
bool makePanels(){
 removePanels();
 EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR mon,HDC,LPRECT r,LPARAM)->BOOL{
  auto p=make_unique<Panel>();p->mon=mon;p->r=*r;
  p->hwnd=CreateWindowEx(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,panelClass,L"ZoriDesk",WS_POPUP,r->left,r->top,r->right-r->left,top,NULL,NULL,GetModuleHandle(nullptr),p.get());
  if(p->hwnd){reserve(*p);panels.push_back(move(p));}return TRUE;
 },0);
 return !panels.empty();
}
constexpr UINT_PTR releaseAudio=312;
ComPtr<IAudioEndpointVolume> wheelAudio;
void volume(int delta){
 if(!delta||sliding)return;
 if(!wheelAudio)wheelAudio=audioDevice();
 if(!wheelAudio)return;
 float v=0;BOOL silence=FALSE;
 if(FAILED(wheelAudio->GetMasterVolumeLevelScalar(&v))||FAILED(wheelAudio->GetMute(&silence))){wheelAudio.Reset();return;}
 float n=clamp(v+.025f*delta,0.f,1.f);
 if(FAILED(wheelAudio->SetMasterVolumeLevelScalar(n,nullptr))){wheelAudio.Reset();return;}
 if(silence&&delta>0&&SUCCEEDED(wheelAudio->SetMute(FALSE,nullptr)))silence=FALSE;
 muted=silence!=0;level=n;
 if(IsWindowVisible(fly))InvalidateRect(fly,nullptr,FALSE);
 if(IsWindowVisible(Player::window))Player::reflectVolume();
 syncPanels();
 if(!SetTimer(control,releaseAudio,420,nullptr))wheelAudio.Reset();
}
LRESULT CALLBACK panelProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_NCCREATE)SetWindowLongPtr(h,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCT*)l)->lpCreateParams);
 auto p=(Panel*)GetWindowLongPtr(h,GWLP_USERDATA);if(!p)return DefWindowProc(h,m,w,l);
 if(m==WM_MOUSELEAVE||(m==WM_SHOWWINDOW&&!w))p->trackingLeave=false;
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){
  PAINTSTRUCT ps;BeginPaint(h,&ps);
  if(p->layered){
   bool ok=p->layer.begin(h,p->c);
   if(ok){
    auto& c=p->c;
    if(p->hidden||p->slide.active())c.rt->SetTransform(D2D1::Matrix3x2F::Translation(0,roundf((p->slide.value-1)*c.h*c.s)/c.s));
    topBar(c,p->hot,p);
    c.rt->SetTransform(D2D1::Matrix3x2F::Identity());
    ok=p->layer.present(h,c);
   }
   if(!ok){
    p->layered=false;p->c.release();p->layer.clear();
    SetWindowLongPtr(h,GWL_EXSTYLE,GetWindowLongPtr(h,GWL_EXSTYLE)&~WS_EX_LAYERED);
   }
  }
  if(!p->layered&&p->c.begin(h,stripColor())){topBar(p->c,p->hot,p);p->c.end();}
  SetPropW(h,L"ZoriDeskSmooth",HANDLE(INT_PTR(p->layered?1:2)));
  EndPaint(h,&ps);return 0;
 }
 if(m==WM_TIMER&&w==23){
  if(p->moving)InvalidateRect(h,nullptr,FALSE);
  return 0;
 }
 if((m==WM_SHOWWINDOW&&!w)||m==WM_DESTROY){
  KillTimer(h,23);p->moving=false;p->hot=p->hoverGoal=0;p->hasSelection=false;
  fill_n(p->glow,WCount,WidgetMotion{});
 }
 if(m==appbar&&w==ABN_FULLSCREENAPP){
  SetTimer(control,coverCheck,40,nullptr);return 0;
 }
 auto& movingWidget=p->movingWidget;
 if(p->pressedWidget&&(m==WM_CAPTURECHANGED||m==WM_CANCELMODE||m==WM_DESTROY||
    (m==WM_SHOWWINDOW&&!w)||m==WM_RBUTTONDOWN)){
  p->pressedWidget=0;
  if(GetCapture()==h)ReleaseCapture();
 }
 if(m==WM_CAPTURECHANGED||m==WM_CANCELMODE||(m==WM_SHOWWINDOW&&!w)||m==WM_DESTROY){
  if(movingWidget){movingWidget=0;p->dropX=-1;if(GetCapture()==h)ReleaseCapture();InvalidateRect(h,nullptr,FALSE);}
 }
 if(editingBars&&m==WM_LBUTTONDOWN){
  movingWidget=zone(GET_X_LPARAM(l)/p->c.s,p->c.w);
  if(movingWidget){SetCapture(h);InvalidateRect(h,nullptr,FALSE);}return 0;
 }
 if(editingBars&&movingWidget&&GetCapture()==h){
  SetCursor(LoadCursor(nullptr,IDC_SIZEALL));
  if(m==WM_MOUSEMOVE){
   auto x=GET_X_LPARAM(l)/p->c.s;
   float next=x>=0&&x<p->c.w&&abs(GET_Y_LPARAM(l)/p->c.s-top*.5f)<60?x:-1.f;
   if(p->dropX!=next){p->dropX=next;InvalidateRect(h,nullptr,FALSE);}
  }
  if(m==WM_LBUTTONUP){
   int id=movingWidget;ReleaseCapture();
   float x=GET_X_LPARAM(l)/p->c.s,w=p->c.w;
   Slots slots(w);int dest=slots.at(x);
   if(dest!=id&&x>=0&&x<w&&abs(GET_Y_LPARAM(l)/p->c.s-top*.5f)<60){
    int group=dropGroup(slots,x,w);
    int order[WCount]{},n=1;bool inserted=false;
    for(int j=1;j<WCount;j++){
     int k=prefs.order[j];if(k==id)continue;
     if(!inserted&&prefs.placement[k]==group&&x<(slots.b[k].left+slots.b[k].right)/2){order[n++]=id;inserted=true;}
     order[n++]=k;
    }
    if(!inserted)order[n]=id;
    copy_n(order,WCount,prefs.order);prefs.placement[id]=group;applyPreferences();
   }
  }
  return 0;
 }
 if(m==WM_LBUTTONDOWN&&zone(GET_X_LPARAM(l)/p->c.s,p->c.w)==WDesks){
  auto& d=dotGesture;
  d.owner=h;d.start=GET_X_LPARAM(l)/p->c.s;d.ids=desks.ids;
  d.origin=d.target=DotRow(Slots(p->c.w).b[WDesks]).index(d.start);
  SetCapture(h);InvalidateRect(h,nullptr,FALSE);return 0;
 }
 if(dotGesture.owner==h){
  auto& d=dotGesture;
  if(m==WM_CAPTURECHANGED||m==WM_CANCELMODE||m==WM_DESTROY){
   d.reset();InvalidateRect(h,nullptr,FALSE);
  }else if(m==WM_MOUSEMOVE||m==WM_LBUTTONUP){
   float x=GET_X_LPARAM(l)/p->c.s,y=GET_Y_LPARAM(l)/p->c.s;
   auto i=d.pick(DotRow(Slots(p->c.w).b[WDesks]),x);
   if(d.target!=i){d.target=i;InvalidateRect(h,nullptr,FALSE);}
   if(m==WM_LBUTTONUP){
    bool valid=y>=-24&&y<=top+24&&GetCapture()==h;
    auto ids=move(d.ids);bool swipe=abs(x-d.start)>=7;
    d.reset();ReleaseCapture();InvalidateRect(h,nullptr,FALSE);
    if(valid&&desks.refresh()&&ids==desks.ids&&(!swipe||i!=desks.active))selectDot(i,true);
    else syncPanels();
   }
   return 0;
  }
 }
 if(m==WM_MOUSEMOVE||m==WM_MOUSELEAVE||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP){
  int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
  bool inside=m!=WM_MOUSELEAVE&&x>=0&&y>=0&&x<p->c.w*p->c.s&&y<p->c.h*p->c.s;
  Slots layout(p->c.w);
  int z=inside?layout.at(x/p->c.s):0;
  if(z!=p->hot){p->hot=z;InvalidateRect(h,nullptr,FALSE);}
  if(m==WM_MOUSEMOVE&&!p->trackingLeave){TRACKMOUSEEVENT e={sizeof e,TME_LEAVE,h,0};p->trackingLeave=TrackMouseEvent(&e)!=FALSE;}
  if(m==WM_LBUTTONDOWN||m==WM_LBUTTONUP){
   // The quick panel has three independent actions. Match showWidget's
   // pixel-rounded anchor and reject drags between adjacent buttons.
   auto part=[&](int px){
    auto b=layout.b[WQuick];
    if(z!=WQuick||width(b)<=70)return 0;
    float d=(px-LONG((b.left+b.right)*p->c.s/2))/p->c.s;
    return d>12?1:d< -12?-1:0;
   };
   int target=z?z:(inside&&layout.fallback?-1:0);
   if(m==WM_LBUTTONDOWN){
    p->pressedWidget=target;p->pressedPart=part(x);
    if(target)SetCapture(h);
   }else if(p->pressedWidget){
    bool click=target==p->pressedWidget&&part(x)==p->pressedPart&&GetCapture()==h;
    p->pressedWidget=0;
    if(GetCapture()==h)ReleaseCapture();
    if(click&&z==WQuick){
     POINT pt{};
     click=GetCursorPos(&pt)&&ScreenToClient(h,&pt)&&layout.at(pt.x/p->c.s)==z&&part(pt.x)==p->pressedPart;
    }
    if(click){if(z)showWidget(z,h);else post(PreferencesPage);}
   }
  }
  return 0;
 }
 if(m==WM_RBUTTONUP){
  POINT pt;GetCursorPos(&pt);
  vector<pair<int,wstring>> opts={{16,editingBars?ZL(L"Закрепить панели",L"Lock panels"):ZL(L"Перемещать виджеты и значки",L"Move widgets and icons")},{15,ZL(L"Календарь и задачи…",L"Calendar and tasks…")},{14,ZL(L"Стиль оболочки…",L"Shell style…")},{13,ZL(L"Оформление панели…",L"Panel appearance…")},{10,prefs.resident?ZL(L"Скрыть нижний док",L"Hide dock"):ZL(L"Показать нижний док",L"Show dock")},{7,ZL(L"Виджеты панели…",L"Panel widgets…")},{8,ZL(L"Темы оформления…",L"Color themes…")},{6,ZL(L"Настройки ZoriDesk…",L"ZoriDesk Settings…")},{0,L""},{1,ZL(L"Обзор окон     Win",L"Window overview     Win")},{2,ZL(L"Приложения",L"Applications")},{0,L""}};
  desks.refresh();for(int i=0;i<desks.count();i++)opts.push_back({100+i,(i==desks.active?L"●   ":L"     ")+wstring(ZL(L"Рабочий стол ",L"Desktop "))+to_wstring(i+1)});
  opts.push_back({17,ZL(L"Свернуть / вернуть окна здесь",L"Show / restore desktop here")});
  opts.push_back({3,ZL(L"＋  Новый рабочий стол",L"＋  New desktop")});
  opts.push_back({0,L""});opts.push_back({11,ZL(L"Заблокировать экран",L"Lock screen")});opts.push_back({12,ZL(L"Питание…",L"Power…")});if(!prefs.stock&&guardStarted)opts.push_back({9,trayPeek?ZL(L"Скрыть панель Windows сейчас",L"Hide Windows taskbar now"):ZL(L"Показать панель Windows на 15 с",L"Show Windows taskbar for 15 s")});opts.push_back({4,ZL(L"Параметры Windows",L"Windows Settings")});opts.push_back({5,ZL(L"Вернуть панель Windows и выйти",L"Restore Windows taskbar and exit")});
  int s=menu(h,opts,pt);if(s==17)PostMessage(control,DisplayDesktop::msg,reinterpret_cast<WPARAM>(MonitorFromPoint(pt,MONITOR_DEFAULTTONULL)),0);else if(s==16){editingBars=!editingBars;syncPanels();if(prefWindow)InvalidateRect(prefWindow,nullptr,FALSE);}else if(s==1)post(Show);else if(s==2)post(Grid);else if(s==3)go(desks.count());else if(s>=100)go(s-100);else if(s==4)ShellExecute(nullptr,L"open",L"ms-settings:",NULL,NULL,SW_SHOW);else if(s==5)post(Quit);else if(s==6)post(PreferencesPage);else if(s==7)post(WidgetPage);else if(s==8)post(ThemePage);else if(s==9)peekTaskbar();
  else if(s==10){prefs.resident=!prefs.resident;applyPreferences();Resident::refresh(true);}
  else if(s==11)LockWorkStation();
  else if(s==12)post(PowerPage);else if(s==13)post(StylePage);else if(s==14)post(AppearancePage);else if(s==15)post(CalendarPage);
  return 0;
 }
 if(m==WM_MOUSEWHEEL||m==WM_MOUSEHWHEEL){
  int delta=GET_WHEEL_DELTA_WPARAM(w)>0?1:-1;
  POINT wheel{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&wheel);
  auto widget=zone(wheel.x/p->c.s,p->c.w);
  if(widget==WDesks){
   static int sum=0;static ULONGLONG last=0;
   auto now=GetTickCount64();int amount=GET_WHEEL_DELTA_WPARAM(w)*(m==WM_MOUSEHWHEEL?1:-1);
   if(now-last>280||sum*amount<0)sum=0;
   last=now;sum+=amount;
   if(abs(sum)>=WHEEL_DELTA){int dir=sum>0?1:-1;sum=0;
    desks.refresh();int n=desks.count();if(n>1)go((desks.active+dir+n)%n,true);
   }
   return 0;
  }
  if(widget==WQuick||widget==WMusic||widget==WVolume){volumeWheel(GET_WHEEL_DELTA_WPARAM(w));}else if(desks.count()>1)go((desks.active-delta+desks.count())%desks.count());return 0;
 }
 if(m==WM_CLOSE){post(Quit);return 0;}
 return DefWindowProc(h,m,w,l);
}
// A tap triggers Overview. Only configured chords are consumed.
#include "switcher.h"
LRESULT CALLBACK keys(int n,WPARAM w,LPARAM l){
 static DWORD tap=0,winHeld=0;auto e=(KBDLLHOOKSTRUCT*)l;
 if(n>=0&&e->dwExtraInfo!=0x1ABCAA){
  bool up=w==WM_KEYUP||w==WM_SYSKEYUP;
  if(!up)++Switcher::pressEpoch;
  if(up&&(e->vkCode==VK_CAPITAL||e->vkCode==VK_NUMLOCK))SetTimer(control,74,100,nullptr);
  static bool cycling=false,tabDown=false,winTab=false,escDown=false;
   if(e->vkCode==VK_ESCAPE&&escDown){if(up)escDown=false;return 1;}
   auto held=[](int vk){return (GetAsyncKeyState(vk)&0x8000)!=0;};
   static bool quickDown=false;
   if(e->vkCode=='A'){
    if(quickDown){if(up)quickDown=false;return 1;}
    if(!up&&winHeld&&held(winHeld)&&!held(VK_CONTROL)&&!held(VK_SHIFT)&&!held(VK_MENU)&&!menuActive){
     tap=winHeld;quickDown=winTab=true;post(QuickPage);return 1;
    }
   }
   static bool desktopDown=false;
   if(e->vkCode=='D'){
    if(desktopDown){if(up)desktopDown=false;return 1;}
    if(!up&&winHeld&&DisplayDesktop::enabled&&held(winHeld)&&
       !held(VK_CONTROL)&&!held(VK_SHIFT)&&!held(VK_MENU)){
     POINT pt{};
     auto screen=GetCursorPos(&pt)?MonitorFromPoint(pt,MONITOR_DEFAULTTONULL):nullptr;
     if(screen&&PostMessage(control,DisplayDesktop::msg,reinterpret_cast<WPARAM>(screen),0)){
      tap=winHeld;desktopDown=winTab=true;return 1;
     }
    }
   }
   if(e->vkCode==VK_TAB){
    if(up&&tabDown){tabDown=false;return 1;}
    if(!up&&!held(VK_CONTROL)){
     if(tap&&!menuActive&&(held(VK_LWIN)||held(VK_RWIN))){
      if(!winTab)post(Toggle);winTab=tabDown=true;return 1;
     }
     if(!menuActive&&!Switcher::nativeMode&&(held(VK_MENU)||(e->flags&LLKHF_ALTDOWN))&&!held(VK_LWIN)&&!held(VK_RWIN)){
      if(PostMessage(control,Switcher::msg,held(VK_SHIFT)?WPARAM(-1):1,0)){
       cycling=tabDown=true;return 1;
      }
     }
    }
    // A held Tab may autorepeat after Alt-up, before its own key-up.
    if(!up&&tabDown)return 1;
   }
   static unsigned navDown=0;
   int nav=e->vkCode==VK_HOME?3:e->vkCode==VK_END?4:e->vkCode==VK_LEFT?5:e->vkCode==VK_RIGHT?6:0;
   if(nav){
    unsigned bit=1u<<nav;
    if(up&&(navDown&bit)){navDown&=~bit;return 1;}
    if(!up&&cycling&&!held(VK_CONTROL)&&!held(VK_LWIN)&&!held(VK_RWIN)&&
       PostMessage(control,Switcher::msg,WPARAM(nav),0)){navDown|=bit;return 1;}
    if(!up&&(navDown&bit))return 1;
   }
   if(cycling&&e->vkCode==VK_ESCAPE&&!up){escDown=true;cycling=false;PostMessage(control,Switcher::msg,2,0);return 1;}
   if(cycling&&up&&(e->vkCode==VK_LMENU||e->vkCode==VK_RMENU||e->vkCode==VK_MENU)){
    cycling=false;PostMessage(control,Switcher::msg,0,0);
   }
   if(e->vkCode==VK_LWIN||e->vkCode==VK_RWIN){
   if(!up)winHeld=e->vkCode;else if(winHeld==e->vkCode)winHeld=0;
   if(!up){
    if(!(GetAsyncKeyState(int(e->vkCode))&0x8000)&&!((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_SHIFT)|GetAsyncKeyState(VK_MENU))&0x8000))tap=e->vkCode;
   }else if(tap==e->vkCode){
    tap=0;
    INPUT a[3]={};
    for(int i=0;i<3;i++){a[i].type=INPUT_KEYBOARD;a[i].ki.wVk=WORD(i==2?e->vkCode:0xE8);a[i].ki.dwFlags=(i?KEYEVENTF_KEYUP:0)|(i==2?KEYEVENTF_EXTENDEDKEY:0);a[i].ki.dwExtraInfo=0x1ABCAA;}
    bool used=winTab;winTab=false;
     if(SendInput(3,a,sizeof(INPUT))==3){if(!used)post(Toggle);return 1;}
   }
  }else if(!up&&!winTab)tap=0;
 }
 return CallNextHookEx(nullptr,n,w,l);
}
// Windows waits for a low-level keyboard hook before delivering input to
// other applications. Never run it on our rendering / shell COM thread.
namespace WinTap {
 HANDLE shutdown{};
 thread worker;
 void start(HINSTANCE inst){
  shutdown=CreateEventW(nullptr,TRUE,FALSE,nullptr);
  if(!shutdown)return; // Ctrl + Alt + Space still works.
  worker=thread([inst]{
   HHOOK hook=SetWindowsHookEx(WH_KEYBOARD_LL,keys,inst,0);
   if(!hook)return;
   MSG msg{};
   while(MsgWaitForMultipleObjectsEx(1,&shutdown,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE)==WAIT_OBJECT_0+1){
    // PeekMessage also dispatches the synchronous hook notifications.
    if(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
     if(msg.message==WM_QUIT)break;
     DispatchMessageW(&msg);
    }
   }
   UnhookWindowsHookEx(hook);
  });
 }
 void stop(){
  if(!shutdown)return;
  SetEvent(shutdown);
  if(worker.joinable())worker.join();
  CloseHandle(shutdown);shutdown=nullptr;
 }
}
int watch(DWORD pid){
 HANDLE parent=OpenProcess(SYNCHRONIZE,FALSE,pid);if(!parent)return 1;
 vector<HWND> restore;
 for(auto cls:{L"Shell_TrayWnd",L"Shell_SecondaryTrayWnd"}){
  HWND h=nullptr;while((h=FindWindowEx(nullptr,h,cls,nullptr)))if(IsWindowVisible(h))restore.push_back(h);
 }
 HANDLE ev=OpenEvent(EVENT_MODIFY_STATE,FALSE,(L"Local\\ZoriDeskReady"+to_wstring(pid)).c_str());if(ev){SetEvent(ev);CloseHandle(ev);}
 WaitForSingleObject(parent,INFINITE);CloseHandle(parent);
 for(auto cls:{L"Shell_TrayWnd",L"Shell_SecondaryTrayWnd"}){
  HWND h=nullptr;while((h=FindWindowEx(nullptr,h,cls,nullptr))){
   auto owner=GetPropW(h,stockOwner);
   if(owner&&owner!=stockToken(pid))continue;
   if(owner)RemovePropW(h,stockOwner);
   if((owner||find(restore.begin(),restore.end(),h)!=restore.end())&&!IsWindowVisible(h))
    ShowWindowAsync(h,SW_SHOWNOACTIVATE);
  }
 }
 return 0;
}
bool startGuard(){
 wchar_t exe[2048];GetModuleFileName(nullptr,exe,2048);
 auto id=to_wstring(GetCurrentProcessId());wstring cmd=L"\""+wstring(exe)+L"\" --guard "+id;
 HANDLE ev=CreateEvent(nullptr,TRUE,FALSE,(L"Local\\ZoriDeskReady"+id).c_str());
 STARTUPINFO si={sizeof si};PROCESS_INFORMATION pi={};
 bool ok=false;
 if(CreateProcess(exe,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){
  CloseHandle(pi.hThread);CloseHandle(pi.hProcess);ok=WaitForSingleObject(ev,2500)==WAIT_OBJECT_0;
 }
 CloseHandle(ev);return ok;
}
#include "mosaic.h"
#include "tray.h"
UINT explorerStarted;
LRESULT CALLBACK ctl(HWND h,UINT m,WPARAM w,LPARAM l){
 if(shellEvent&&m==shellEvent){
  if((w==HSHELL_WINDOWACTIVATED||w==HSHELL_RUDEAPPACTIVATED)&&!opened){
   int next=dockSlotFor(GetForegroundWindow());
   if(next!=activeDock){
    activeDock=next;
    if(prefs.indicators&&Resident::wnd&&IsWindowVisible(Resident::wnd))InvalidateRect(Resident::wnd,nullptr,FALSE);
   }
  }
  if(w==HSHELL_WINDOWCREATED||w==HSHELL_WINDOWDESTROYED||w==HSHELL_WINDOWREPLACED){
   Mosaic::queue();idCache.erase(reinterpret_cast<HWND>(l));
   Resident::schedule();
   if(prefs.fullscreen)SetTimer(h,coverCheck,40,nullptr);
  }
  return 0;
 }
 if(m==AudioWatch::message){
  auto events=AudioWatch::events;if(!events||exiting)return 0;
  events->pending=false;
  const bool changed=events->deviceChanged.exchange(false);
  if(changed){
   wheelAudio.Reset();sliderDevice.Reset();if(sliding&&GetCapture()==fly)ReleaseCapture();
   AudioWatch::bind();
  }
  if(sliding)return 0;
  auto oldLevel=level;auto oldMute=muted;
  readSound();
  if(changed||oldLevel!=level||oldMute!=muted){
   syncPanels();
   if(IsWindowVisible(fly))InvalidateRect(fly,nullptr,FALSE);
   if(IsWindowVisible(Player::window)){if(changed)Player::readVolume();else Player::reflectVolume();}
   if(opened)InvalidateRect(ov,nullptr,FALSE);
  }
  return 0;
 }
 if(m==mediaChanged){
  auto next=ZoriDeskMedia::snapshot();
  // Timeline corrections belong to the popup. Compare only fields painted
  // by the music widget before scheduling any full surface repaints.
  auto name=[](const ZoriDeskMedia::State& v)->const wstring&{
   return prefs.mode[WMusic]==1&&!v.artist.empty()?v.artist:v.title;
  };
  bool repaint=prefs.placement[WMusic]&&prefs.mode[WMusic]!=2&&(
    next.available!=nowPlaying.available||next.playing!=nowPlaying.playing||name(next)!=name(nowPlaying));
  nowPlaying=move(next);Player::update();miniUpdate();
  if(repaint){syncPanels();if(opened)InvalidateRect(ov,nullptr,FALSE);}
  return 0;
 }
 if(m==trayEvent){trayClick(l);return 0;}
 if(m==DisplayDesktop::msg){
  Switcher::end(false);cancelResume();
  if(opened)hide(false);
  DisplayDesktop::toggle(reinterpret_cast<HMONITOR>(w));
  return 0;
 }
 if(m==Switcher::msg){Switcher::step(int(w));return 0;}
 if(m==command){
  if(menuActive&&w!=Quit)return 0;
  if(w!=Tick)Switcher::end(false);
  if(w!=Tick){
   bool pending=resumeOverview!=0;
   cancelResume();
   if(w==Toggle&&pending)return 0;
  }
  if(w==Toggle&&opened&&!motion.closing())closeOverview();
  else if(w==Dismiss)hide();
  else if(w==Grid||w==Toggle||w==Show)show(w==Grid);
  else if(w>=CalendarPage&&w<=CountdownPage){hide(false);dismissQuick();Player::dismiss();Productivity::show(int(w-CalendarPage),l);}
  else if(w>=FilesPage&&w<=AlertsPage){hide(false);dismissQuick();Player::dismiss();if(w==FilesPage){
   if(!FileProvider::open())ShellExecuteW(nullptr,L"open",L"shell:MyComputerFolder",nullptr,nullptr,SW_SHOWNORMAL);
  }else Hub::open(int(w-FilesPage));}
  else if(w==AppIconPage){
   hide(false);Launcher::choose(control,Resident::c);
   if(Resident::wnd)InvalidateRect(Resident::wnd,nullptr,FALSE);
  }
  else if(w==FindPage){if(!opened||motion.closing())show(true);else if(!grid)switchGrid(true);Finder::focus();}
  else if(w==QuickPage){hide(false);Player::dismiss();quick();}
  else if(w==PowerPage){hide(false);dismissQuick();Player::dismiss();ZoriDeskPower::show();}
  else if(w==PreferencesPage||w==WidgetPage||w==ThemePage||w==StylePage||w==AppearancePage){
   hide(false);dismissQuick();Player::dismiss();
   ZoriDeskPreferences::change(ZoriDeskPreferences::Pages,w==WidgetPage?2:w==ThemePage?3:w==StylePage?4:w==AppearancePage?6:0);openPreferences();
  }
  else if(w==TrayPage||w==MusicPage){POINT pt;GetCursorPos(&pt);for(auto&p:panels)if(PtInRect(&p->r,pt))showWidget(w==TrayPage?WTray:WMusic,p->hwnd);}
  else if(w==Quit)PostQuitMessage(0);
  else if(w==Tick)tick();
  else if(w==Rebuild){hide();if(!makePanels()){post(Quit);return 0;}stockBars(false);checkFullscreen();Resident::refresh(true);}
  return 0;
 }
 if(m==WM_CLOSE||m==WM_ENDSESSION&&w){post(Quit);return 0;}
 if(m==WM_HOTKEY&&w>=21&&w<=23){post(int(FilesPage+w-21));return 0;}
 if(m==WM_HOTKEY&&(w==3||w==4)){desks.refresh();if(desks.count()>1)go((desks.active+desks.count()+(w==3?-1:1))%desks.count(),true);return 0;}
 if(m==WM_HOTKEY){post(w==1?Quit:Toggle);return 0;}
 if(m==WM_DISPLAYCHANGE||m==explorerStarted){stockBars(false);DisplayDesktop::history.groups.clear();Switcher::end(false);SetTimer(h,7,1100,nullptr);return 0;}
 if(m==ready){
  if(loaded)return 0;
  if(menuActive||dragging||motion.duration||GetCapture()==ov){SetTimer(control,10,120,nullptr);return 0;}

  {lock_guard<mutex> l(lockApps);apps=move(incoming);}
  loaded=true;loadPins();
  searchNames.clear();
  if(!query.empty()){
   auto saved=move(query);query.clear();filter();query=move(saved);
  }
  filter();if(opened)tick();else Resident::refresh(true);return 0;
 }
 if(m==iconsDone){
  if(Switcher::wnd)InvalidateRect(Switcher::wnd,nullptr,FALSE);
  if(!opened&&Resident::wnd&&!Resident::iconsPending){
   Resident::iconsPending=SetTimer(control,Resident::iconBatch,20,nullptr)!=0;
   if(!Resident::iconsPending)InvalidateRect(Resident::wnd,nullptr,FALSE);
  }
  // Batch icons into a single frame. Animation ticks already draw the latest icons.
  if(opened&&!motion.duration&&!iconFramePending){
   iconFramePending=SetTimer(ov,iconTimer,24,nullptr)!=0;
   if(!iconFramePending)InvalidateRect(ov,nullptr,FALSE);
  }
  return 0;
 }
 if(m==WM_TIMER){

  if(w==Mosaic::timer){KillTimer(h,w);Mosaic::update();return 0;}
  if(w==releaseAudio){KillTimer(h,w);wheelAudio.Reset();return 0;}
  if(w==Switcher::focusTimer){Switcher::verifyFocus();return 0;}
  if(w==edgeTimer){edges();return 0;}if(w!=3)KillTimer(h,w);
  if(w==peekTimer&&trayPeek)endTaskbarPeek();
  if(w==Resident::refreshDelay&&!opened){
   if(menuActive||motion.duration)SetTimer(control,Resident::refreshDelay,350,nullptr);
   else Resident::update(true,false);
  }
  if(w==trayTimer)pollTray();
  if(w==Resident::iconBatch){Resident::iconsPending=false;if(!opened&&Resident::wnd)InvalidateRect(Resident::wnd,nullptr,FALSE);}
  if(w==74){
   if(updateKeyboardWidgets()){
    syncPanels();if(opened)InvalidateRect(ov,nullptr,FALSE);
   }
   return 0;
  }
  if(w==3&&!motion.duration&&updateWidgets())syncPanels();
  if(w==coverCheck){if(motion.duration||menuActive)SetTimer(control,coverCheck,250,nullptr);else checkFullscreen();}
  if(w==3){
   if(motion.duration)return 0;
   // Coalesced shell events handle changes. The slow pass recovers from
   // dropped events and falls back to the old cadence if hooks failed.
   static unsigned cycles=0;
   ++cycles;
   bool reconcile=!shellEvent||!fgEvents||ZoriDeskCoverage::retry||cycles%7==0;
   if(reconcile&&!menuActive)checkFullscreen();
   if(cycles%4==0){
    auto wasMuted=muted,wasOnline=online;auto lv=level;
    if(!AudioWatch::endpoint&&!sliding&&!wheelAudio&&(prefs.placement[WVolume]||prefs.placement[WQuick]||IsWindowVisible(fly))){
     if(AudioWatch::events)AudioWatch::bind();
     readSound();
    }
    if(prefs.placement[WQuick]||IsWindowVisible(fly))readNetwork();
    if(wasMuted!=muted||wasOnline!=online||lv!=level){syncPanels();if(IsWindowVisible(fly))InvalidateRect(fly,nullptr,FALSE);}
   }
   if(prefs.placement[WClock]){
    static ULONGLONG last=0;
    SYSTEMTIME st;GetLocalTime(&st);auto time=clockMinute(st);
    if(time!=last){last=time;syncPanels();if(opened)InvalidateRect(ov,nullptr,FALSE);}
   }
   if(reconcile||stock.empty()||any_of(stock.begin(),stock.end(),[](HWND bar){return !isStockBar(bar)||IsWindowVisible(bar);}))
    stockBars(false);
   if(!opened&&!menuActive){
    auto a=desks.active,n=desks.count();
    if(reconcile){desks.refresh();Resident::update(true,false);}
    else if(desks.mgr&&a>=0&&a<n){
     ComPtr<Desk> current;GUID id{};
     if(SUCCEEDED(desks.mgr->Current(&current))&&current&&SUCCEEDED(current->Id(&id))&&id!=desks.ids[a])
      desks.refresh();
    }
    if(desks.active!=a||desks.count()!=n){Mosaic::queue();syncPanels();Resident::schedule();}
    for(auto&p:panels){DWORD cloak=0;DwmGetWindowAttribute(p->hwnd,DWMWA_CLOAKED,&cloak,sizeof cloak);if(cloak&&IsWindowVisible(p->hwnd)){post(Rebuild);break;}
     if(!p->hidden&&!(GetWindowLongPtr(p->hwnd,GWL_EXSTYLE)&WS_EX_TOPMOST)){
      HWND active=GetForegroundWindow();RECT r{};GetWindowRect(active,&r);
      if(r.top>p->r.top||r.left>p->r.left||r.right<p->r.right||r.bottom<p->r.bottom)
       SetWindowPos(p->hwnd,HWND_TOPMOST,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE);
     }}
   }
  }
  if(w==4){if(menuActive||dragging||motion.duration||GetCapture()==ov)SetTimer(control,4,350,nullptr);else {tick();Mosaic::queue();}}
  if(w==5&&resumeOverview){
   ULONGLONG now=GetTickCount64();
   if(now<resumeAfter&&SetTimer(h,5,UINT(resumeAfter-now),nullptr))return 0;
   int action=resumeOverview;resumeOverview=0;
   if(!opened&&!menuActive){syncPanels();show(action==Grid);}
  }

  if(w==7){registerTray();post(Rebuild);}
  if(w==saveConfig)flushPrefs();
  if(w==10)PostMessage(h,ready,0,0);
  if(w==9&&!opened){
   screen.release();overviewFactory.Reset();
   // Heap-wide compaction on every close causes a burst of CPU work.
   static ULONGLONG nextTrim=0;
   auto now=GetTickCount64();
   if(now>=nextTrim){HeapSetInformation(NULL,HeapOptimizeResources,nullptr,0);nextTrim=now+60000;}
  }
  if(w==8){notice.clear();if(opened)InvalidateRect(ov,NULL,FALSE);}
  return 0;
 }
 return DefWindowProc(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR arg,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 wstring args=arg;
 if(args.find(L"--guard ")==0)return watch(wcstoul(arg+8,nullptr,10));
 if(args.find(L"--native-tray ")==0){POINT a{};return swscanf_s(arg+14,L"%ld %ld",&a.x,&a.y)==2?showNativeTray(a):2;}
 int act=args==L"--files"?FilesPage:args==L"--clipboard"?ClipboardPage:args==L"--alerts"?AlertsPage:args==L"--timer"?CountdownPage:args==L"--find"?FindPage:args==L"--calendar"?CalendarPage:args==L"--tasks"?TodosPage:args==L"--notes"?NotesPage:args==L"--focus"?FocusPage:args==L"--stopwatch"?StopwatchPage:args==L"--appearance"?AppearancePage:args==L"--power"?PowerPage:args==L"--style"?StylePage:args==L"--widgets"?WidgetPage:args==L"--themes"?ThemePage:args==L"--tray"?TrayPage:args==L"--music"?MusicPage:args==L"--settings"?PreferencesPage:args==L"--quit"?Quit:args==L"--apps"?Grid:args==L"--hide"?Dismiss:args==L"--overview"?Show:Toggle;
 if(HWND existing=FindWindow(controlClass,nullptr)){
  DWORD id=0;GetWindowThreadProcessId(existing,&id);
  if(args.empty()){
   HANDLE active=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,id);
   if(active){
    wchar_t other[4096]{},here[4096]{};DWORD cap=4096;
    bool different=QueryFullProcessImageNameW(active,0,other,&cap)&&GetModuleFileNameW(nullptr,here,4096)&&_wcsicmp(other,here);
    CloseHandle(active);
    if(different){
     MessageBoxW(nullptr,ZL(L"Уже запущена другая копия ZoriDesk. Закройте её через Ctrl + Alt + F12 и откройте эту версию снова.",L"Another copy of ZoriDesk is running. Close it with Ctrl + Alt + F12 and start this version again."),L"ZoriDesk",MB_ICONINFORMATION);
     return 0;
    }
   }
  }
  AllowSetForegroundWindow(id);PostMessage(existing,command,act,0);return 0;
 }
 if(act==Quit||act==Dismiss)return 0;
 preview=args==L"--preview";
 CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
 if(!graphics())return 2;
 auto reg=[&](PCWSTR cls,WNDPROC proc){WNDCLASS wc={};wc.lpfnWndProc=proc;wc.hInstance=inst;wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hIcon=LoadIcon(inst,MAKEINTRESOURCE(101));wc.lpszClassName=cls;return RegisterClass(&wc);};
 reg(L"ZoriDeskDock",Resident::proc);reg(controlClass,ctl);reg(panelClass,panelProc);reg(overviewClass,overviewProc);reg(L"ZoriDeskQuick",quickProc);
 explorerStarted=RegisterWindowMessage(L"TaskbarCreated");
 control=CreateWindowEx(WS_EX_TOOLWINDOW,controlClass,L"ZoriDesk",WS_POPUP,0,0,0,0,NULL,NULL,inst,NULL);
 ov=CreateWindowEx((preview?WS_EX_APPWINDOW:WS_EX_TOOLWINDOW)|WS_EX_TOPMOST,overviewClass,L"ZoriDesk Overview",WS_POPUP,0,0,0,0,NULL,NULL,inst,NULL);
 if(!ov||!control)return 3;
 // Consume an inherited hidden startup state before opening interactive surfaces.
 STARTUPINFOW si{};si.cb=sizeof si;GetStartupInfoW(&si);
 if((si.dwFlags&STARTF_USESHOWWINDOW)&&si.wShowWindow==SW_HIDE)ShowWindow(control,SW_HIDE);
 fly=CreateWindowEx(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"ZoriDeskQuick",L"ZoriDesk Settings",WS_POPUP,0,0,0,0,NULL,NULL,inst,NULL);
 status();
 if(!fly)return 3;
 BOOL no=TRUE;DwmSetWindowAttribute(ov,DWMWA_TRANSITIONS_FORCEDISABLED,&no,sizeof no);
 pinpath=dataFolder();
 if(pinpath.empty()||(!CreateDirectoryW(pinpath.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)){
  MessageBoxW(nullptr,ZL(L"Нет доступа к папке настроек. Перенесите ZoriDesk в папку с правом записи.",L"Settings folder unavailable. Move ZoriDesk to a writable location."),L"ZoriDesk",MB_ICONWARNING);return 5;
 }
 settingsPath=pinpath+L"\\settings.ini";
#ifdef ZORIDESK_PORTABLE
 HANDLE configFile=CreateFileW(settingsPath.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(configFile==INVALID_HANDLE_VALUE){MessageBoxW(nullptr,ZL(L"Нет доступа к Data. Распакуйте программу в папку с правом записи.",L"Data folder unavailable. Extract ZoriDesk to a writable location."),L"ZoriDesk Portable",MB_ICONWARNING);return 5;}
 CloseHandle(configFile);
#endif
 settingsIO(false);if(prefs.customTheme)CustomTheme::reload();Library::load();top=prefs.panel;pinpath+=L"\\pins.dat";
 desks.refresh();if(!makePanels())return 4;
 if(!preview)Resident::wnd=CreateWindowEx(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,L"ZoriDeskDock",L"ZoriDesk Dock",WS_POPUP,0,0,0,0,nullptr,nullptr,inst,nullptr);
 loader=thread(readApps);
 if(!preview){
  for(int i=0;i<3;i++)RegisterHotKey(control,21+i,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,"EVN"[i]);
  RegisterHotKey(control,3,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_PRIOR);
  RegisterHotKey(control,4,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_NEXT);
  RegisterHotKey(control,1,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_F12);
  RegisterHotKey(control,2,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_SPACE);
  DisplayDesktop::enabled.store(prefs.localDesktop);
  Switcher::nativeMode.store(prefs.switchMode==2);
  WinTap::start(inst);
  guardStarted=startGuard();stockBars(false);registerTray();trackFullscreen(true);Mosaic::configure(prefs.autoTile);
 }
 SetTimer(control,3,1800,nullptr);
 if(!preview){AudioWatch::start(control);readSound();}
 widgetSettings();syncPanels();
 if(act>=PreferencesPage)post(act);
 if(act==Show||act==Grid||preview)post(act==Grid?Grid:Show);
 MSG msg;
 for(;;){
  if(frameClock.alarm&&motion.duration){
   if(frameClock.due()){
    if(!frameClock.alarm&&!SetTimer(ov,1,12,nullptr))motion.elapsed=float(motion.duration);
    SendMessage(ov,WM_APP+49,0,0);
    // Let input and shutdown through even on machines that miss every deadline.
   }
   if(!PeekMessage(&msg,nullptr,0,0,PM_REMOVE))continue;
   if(msg.message==WM_QUIT)break;
  }else if(GetMessage(&msg,nullptr,0,0)<=0)break;
  TranslateMessage(&msg);DispatchMessage(&msg);
 }
 exiting=true;Mosaic::configure(false);Hub::close();AudioWatch::stop();sliderDevice.Reset();wheelAudio.Reset();Productivity::destroy();WinTap::stop();Switcher::end(false);ZoriDeskPower::destroy();ZoriDeskMedia::stop();Player::destroy();if(trayWorker)CloseHandle(trayWorker);flushPrefs();unregisterTray();closePreferences();trackFullscreen(false);UnregisterHotKey(control,1);UnregisterHotKey(control,2);UnregisterHotKey(control,3);UnregisterHotKey(control,4);
 if(Resident::wnd){DestroyWindow(Resident::wnd);Resident::c.release();}
 hide(false);removePanels();stockBars(true);
 {lock_guard<mutex> lock(lockApps);stopping=true;}cv.notify_all();if(loader.joinable())loader.join();
 dismissQuick();if(fly)DestroyWindow(fly);trimIcons();screen.release();DestroyWindow(ov);DestroyWindow(control);
 desks=Desktops();formats.clear();fonts.Reset();overviewFactory.Reset();factory.Reset();wic.Reset();CoUninitialize();
 return 0;
}


