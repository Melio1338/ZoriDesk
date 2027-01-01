#include "../../src/language.h"
#include <windows.h>
#include <cstdint>
#include <cmath>
#include <string>
#include <map>
#include <set>
#include <vector>
#include <algorithm>
#include <cassert>
#include <cstdio>
using namespace std;
struct App{wstring name,id;};
struct Win{HWND hwnd;App app;wstring title;void*thumb{};SIZE size{};RECT start{};DWORD pid{},tid{};};
struct Canvas{float w=1000;void release(){}};
struct Desk{int count(){return 1;}bool here(HWND h){return h!=HWND(10);}}desks;
bool menuActive=false,opened=false,dragging=false;
HWND control=nullptr,ov=HWND(99),activated=nullptr,restored=nullptr;
int pressed=0,builds=0,toggles=0;
vector<Win> wins;vector<int> hits;vector<int> command;
set<int> heldKeys;
DWORD ownerPid=20;
int titleReads=0;bool visible=true;
void unreg(){}
void buildDock(){++builds;}
wstring cachedId(HWND,DWORD,DWORD){return L"C:\\Apps\\Terminal.exe";}
constexpr int Toggle=1,QuickPage=30;
void post(int i){assert(i==Toggle);toggles++;}
#define EnumWindows enumMock
template<class F> void enumMock(F f,LPARAM p){f(HWND(10),p);f(HWND(20),p); }
#define IsWindowVisible(h) (visible && (h))
#define GetShellWindow() nullptr
#undef GetWindowLongPtr
#define GetWindowLongPtr(h,m) 0
#define GetWindow(h,m) nullptr
#define GetWindowThreadProcessId(h,p) (*(p)=ownerPid,35u)
#define GetCurrentProcessId() 23
#undef GetWindowText
#define GetWindowText(h,t,n) (++titleReads,wcscpy_s((t),(n),L"Папка — Документы"),1)
#define DwmGetWindowAttribute(...) ((void)0)
#define GetWindowRect(h,r) (*(r)=RECT{0,0,600,400},true)
bool iconic=true,disabled=false;
HWND foreground=HWND(12),popup=nullptr;
ULONGLONG clockMs=10;
DWORD inputStamp=2;
#define GetForegroundWindow() foreground
#define GetTickCount64() clockMs
#define GetLastInputInfo(p) ((p)->dwTime=inputStamp,true)
#define SetTimer(...) 1
#define IsIconic(h) iconic
#define DwmRegisterThumbnail(...) E_FAIL
#define DwmQueryThumbnailSourceSize(...) ((void)0)
#define GetDpiForWindow(h) 96
#define IntersectRect(...) false
#define rect(...) RECT{}
#define DestroyWindow(...) ((void)0)
#define KillTimer(...) ((void)0)
#define trimIcons(...) ((void)0)
#define ShowWindowAsync(h,n) (restored=h)
#define GetLastActivePopup(h) popup
#define IsWindowEnabled(h) (!disabled||(h)==popup)
#define SetForegroundWindow(h) (activated=h)
#undef PostMessage
vector<HWND> closeRequests;
#define PostMessage(h,m,w,l) ((m)==WM_CLOSE?closeRequests.push_back(h):command.push_back(int(w)),true)
#define GetDoubleClickTime() 500
#define GetAsyncKeyState(vk) (heldKeys.count(vk)?0x8000:0)
#define CallNextHookEx(...) 0
#define SendInput(...) 3
#define MonitorFromWindow(h,f) HMONITOR(((ULONG_PTR)(h)%4)+1)
#define DwmUnregisterThumbnail(...) ((void)0)
namespace DisplayDesktop {constexpr UINT msg=WM_APP+89;bool enabled=true;}
#define GetCursorPos(pt) false
#define MonitorFromPoint(pt,flags) ((HMONITOR)nullptr)
#include "testparts.h"
int fire(int vk,bool up=false){
 KBDLLHOOKSTRUCT e{};e.vkCode=vk;
 auto r=keys(0,up?WM_KEYUP:WM_KEYDOWN,LPARAM(&e));
 if(up)heldKeys.erase(vk);else heldKeys.insert(vk);
 return int(r);
}
int main(){
 using namespace Switcher;
for(int i=1;i<=4;i++){
 monitor=HMONITOR(INT_PTR(i));
 vector<Win> windows(24);
 for(int k=0;k<24;k++)windows[k].hwnd=HWND(INT_PTR(k+1));
 windows.erase(remove_if(windows.begin(),windows.end(),[](const Win& v){return !onScreen(v.hwnd);}),windows.end());
 assert(windows.size()==6);
 for(auto& v:windows)assert(int((ULONG_PTR)v.hwnd%4)+1==i);
}
monitor=nullptr;
 titleReads=0;
 refreshWindows(&list,HMONITOR(2));
 assert(list.empty()&&titleReads==0);
 refreshWindows(&list,HMONITOR(1));
 assert(list.size()==1&&list[0].hwnd==HWND(20)&&titleReads==1);
 hits={5};pressed=1;dragging=true;wins.resize(2);
 refreshWindows(&list);
 assert(wins.size()==2&&hits.size()==1&&pressed==1&&dragging&&builds==0);
 assert(list.size()==1&&list[0].title==L"Папка — Документы"&&list[0].app.name==L"Terminal");
 assert(list[0].hwnd==HWND(20)&&alive(list[0]));
 ownerPid=100;assert(!alive(list[0]));wnd=HWND(40);end(true);assert(!activated);
 ownerPid=20;refreshWindows(&list);wnd=HWND(40);end(true);assert(activated==HWND(20)&&restored==activated);
 // Restore has not completed. Do not repeat the request until it has.
 activated=nullptr;verifyFocus();assert(!activated&&focus.item.hwnd);
 iconic=false;verifyFocus();assert(activated==HWND(20));
 foreground=activated;verifyFocus();assert(!focus.item.hwnd);
 auto queue=[](){
  foreground=HWND(12);refreshWindows(&list);wnd=HWND(40);
  end(true);assert(focus.item.hwnd);activated=nullptr;
 };
 queue();foreground=HWND(50);verifyFocus();assert(!activated&&!focus.item.hwnd);
 queue();++inputStamp;fire(VK_MENU,true);verifyFocus();assert(activated==HWND(20));
 queue();fire('A');verifyFocus();assert(!activated&&!focus.item.hwnd);fire('A',true);
 queue();heldKeys.insert(VK_LBUTTON);verifyFocus();assert(!activated&&!focus.item.hwnd);heldKeys.clear();
 queue();disabled=true;popup=nullptr;verifyFocus();assert(!activated&&focus.item.hwnd);
 popup=HWND(66);verifyFocus();assert(activated==popup);disabled=false;popup=nullptr;
 queue();iconic=true;restored=nullptr;clockMs+=190;verifyFocus();
 assert(restored==HWND(20)&&!activated);
 restored=nullptr;clockMs+=210;verifyFocus();assert(!restored&&!activated&&focus.item.hwnd);
 iconic=false;monitor=HMONITOR(3);verifyFocus();assert(activated==HWND(20));monitor=nullptr;
 queue();ownerPid=100;verifyFocus();assert(!activated&&!focus.item.hwnd);ownerPid=20;
 queue();clockMs+=760;verifyFocus();assert(!activated&&!focus.item.hwnd);
 queue();end(false);verifyFocus();assert(!activated&&!focus.item.hwnd);
 queue();verifyFocus();verifyFocus();verifyFocus();assert(!focus.item.hwnd);
 disabled=true;popup=HWND(66);refreshWindows(&list);wnd=HWND(40);end(true);
 assert(activated==popup);disabled=false;popup=nullptr;
 activated=nullptr;refreshWindows(&list);wnd=HWND(40);end(false);assert(!activated);
 for(int scenario=0;scenario<4;scenario++){
  refreshWindows(&list);list.resize(3,list.front());
  for(int i=0;i<3;i++)list[i].hwnd=HWND(INT_PTR(20+i));
  list[1].pid=99;pos=1;slots=3;wnd=HWND(40);activated=nullptr;
  if(scenario==1){list[0].pid=99;pos=2;}
  if(scenario==2)visible=false;
  end(true,scenario==3);
  assert(activated==(scenario<2?HWND(22):nullptr));visible=true;cancelFocus();
 }
 list.resize(3);
 list[0].hwnd=HWND(20);list[1].hwnd=HWND(30);list[2].hwnd=HWND(40);
 assert(initialSelection(HWND(30),HWND(20),1)==2);
 assert(initialSelection(HWND(30),HWND(20),-1)==0);
 assert(initialSelection(HWND(35),HWND(20),1)==1);
 assert(initialSelection(HWND(35),HWND(37),-1)==2);
 assert(initialSelection(HWND(35),HWND(37),1)==0);
 slots=2;pos=2;
 float left=originX();
 assert(cardAt(left,15)==1&&cardAt(left+pitch,15)==2);
 assert(cardAt(left+pitch-1,30)==-1&&cardAt(left-1,30)==-1);
 assert(cardAt(left,14)==-1&&cardAt(left,197)==-1);
 for(auto& item:list){item.pid=ownerPid;item.tid=35;}
 wnd=HWND(100);
 const float cx=closeX(left);
 assert(onClose(1,cx,166)&&!onClose(1,cx+15,166)&&!onClose(-1,cx,166));
 startClick(cx,166);assert(finishClick(left+5,168)==-1);
 startClick(left+5,168);assert(finishClick(cx,166)==-1);
 startClick(cx,166);assert(finishClick(cx+pitch,166)==-1);
 startClick(cx,166);cancelPress();assert(finishClick(cx,166)==-1);
 startClick(cx,166);ownerPid++;assert(finishClick(cx,166)==-1);ownerPid--;
 startClick(cx,166);list[1].tid++;assert(finishClick(cx,166)==-1);list[1].tid--;
 startClick(cx,166);disabled=true;assert(finishClick(cx,166)==-1);disabled=false;
 startClick(cx,166);list[1].hwnd=HWND(31);assert(finishClick(cx,166)==-1);list[1].hwnd=HWND(30);
 list[1].hwnd=HWND(10);startClick(cx,166);assert(finishClick(cx,166)==-1);list[1].hwnd=HWND(30);
 assert(closeRequests.empty()&&!closeOnly);
 startClick(cx,166);assert(finishClick(cx,166)==-1&&closeOnly);
 startClick(cx,166);assert(finishClick(cx,166)==-1&&closeRequests==vector<HWND>{HWND(30)});
 clockMs+=510;
 startClick(left+5,168);assert(finishClick(left+5,168)==1);
 navigation();assert(!closeOnly);
 assert(!scroll(60)&&!scroll(-60)&&pos==2);
 assert(!scroll(-40)&&!scroll(-40)&&scroll(-40)&&pos==0);
 assert(scroll(WHEEL_DELTA*7)&&pos==2);
 assert(scroll(-WHEEL_DELTA*2)&&pos==1);
 assert(!scroll(WHEEL_DELTA*3)&&pos==1);
 assert(!scroll(45));pressedCard=HWND(30);wnd=HWND(40);end(false);
 assert(!wheelRemainder&&!pressedCard&&list.empty());
 refreshWindows(&list);wnd=HWND(100);slots=1;pos=0;activated=nullptr;
 startClick(closeX(originX()),166);finishClick(closeX(originX()),166);
 assert(closeOnly&&closeRequests.back()==HWND(20));end(true);
 assert(!activated&&!closeOnly&&!pressedCard);
 for(int n=1;n<300;n++){
  assert(advance(-1,n,1)==0&&advance(0,n,-1)==n-1);
  list.resize(n);slots=min(n,8);
  for(pos=0;pos<n;pos++){
   assert(advance(advance(pos,n,1),n,-1)==pos);
   assert(firstSlot()<=pos&&firstSlot()+slots>pos&&firstSlot()+slots<=n);
  }
 }
 assert(advance(0,0,-1)==-1);
 fire(VK_LWIN);fire('E');fire('E',true);fire(VK_LWIN,true);assert(!toggles);
 fire(VK_LWIN);assert(fire(VK_TAB)==1);fire(VK_TAB);fire(VK_TAB,true);fire(VK_LWIN,true);assert(toggles==1);
 fire(VK_LWIN);fire(VK_LWIN,true);assert(toggles==2);
 menuActive=true;fire(VK_MENU);assert(fire(VK_TAB)==0);fire(VK_TAB,true);fire(VK_MENU,true);assert(command.empty());menuActive=false;
 fire(VK_MENU);fire(VK_TAB);fire(VK_TAB,true);fire(VK_SHIFT);fire(VK_TAB);fire(VK_TAB,true);fire(VK_SHIFT,true);fire(VK_MENU,true);
 assert((command==vector<int>{1,-1,0}));command.clear();
 fire(VK_MENU);fire(VK_TAB);fire(VK_TAB,true);assert(fire(VK_ESCAPE)==1);assert(fire(VK_ESCAPE,true)==1);fire(VK_MENU,true);
 assert((command==vector<int>{1,2}));command.clear();
 fire(VK_MENU);fire(VK_TAB);fire(VK_TAB);
 for(int vk:{VK_HOME,VK_END,VK_LEFT,VK_RIGHT}){assert(fire(vk)==1);assert(fire(vk,true)==1);}
 fire(VK_MENU,true);assert(fire(VK_TAB)==1);assert(fire(VK_TAB,true)==1);
 assert((command==vector<int>{1,1,3,4,5,6,0}));command.clear();
 assert(!fire(VK_LEFT));fire(VK_LEFT,true);
 nativeMode=true;fire(VK_MENU);assert(!fire(VK_TAB));fire(VK_TAB,true);fire(VK_MENU,true);assert(command.empty());nativeMode=false;
 fire(VK_CONTROL);fire(VK_MENU);assert(!fire(VK_TAB));fire(VK_TAB,true);fire(VK_MENU,true);fire(VK_CONTROL,true);assert(command.empty());
 puts("PASS: title, isolated snapshot, stale handles, delayed restore, focus timeout, new input, modal dialog, owned app, wheel, card hit testing, cancel, wrapping, Win+Tab, Win+E, Alt+Tab, reverse, Ctrl+Alt+Tab, Escape, native menu fallback.");
}



