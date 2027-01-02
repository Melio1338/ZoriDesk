#include <windows.h>
#include <algorithm>
#include <vector>
#include <cassert>
#include <cstdio>
using namespace std;

// A simulated Explorer. No calls to the user's real shell.
#define FindWindowW mockFindWindowW
#define FindWindowExW mockFindWindowExW
#define GetWindowThreadProcessId mockGetWindowThreadProcessId
#define GetClassNameW mockGetClassNameW
#define IsWindowVisible mockIsWindowVisible
#define ShowWindowAsync mockShowWindowAsync
#define GetCurrentProcessId mockGetCurrentProcessId
#define SetPropW mockSetPropW
#define RemovePropW mockRemovePropW
#define SetWinEventHook mockSetWinEventHook
#define UnhookWinEvent mockUnhookWinEvent
namespace simulation {
struct {bool stock=false;} prefs;
bool preview=false,exiting=false;
bool trayPeek=false;
DWORD explorer=31;
int installed=0,removed=0;
WINEVENTPROC onShow=nullptr;
struct Window {PCWSTR cls;bool visible;HANDLE owner=nullptr;};
Window a{L"Shell_TrayWnd",true}, b{L"Shell_SecondaryTrayWnd",true}, other{L"CabinetWClass",true};
HWND id(Window& w){return reinterpret_cast<HWND>(&w);}
Window& win(HWND h){return *reinterpret_cast<Window*>(h);}
HWND FindWindowW(PCWSTR,PCWSTR){return id(a);}
HWND FindWindowExW(HWND,HWND prev,PCWSTR cls,PCWSTR){
 return prev?nullptr:id(wcscmp(a.cls,cls)?b:a);
}
void GetWindowThreadProcessId(HWND,DWORD* p){*p=explorer;}
int GetClassNameW(HWND h,PWSTR dst,int n){wcscpy_s(dst,n,win(h).cls);return 1;}
bool IsWindowVisible(HWND h){return win(h).visible;}
void ShowWindowAsync(HWND h,int cmd){win(h).visible=cmd!=SW_HIDE;}
DWORD GetCurrentProcessId(){return 123;}
void SetPropW(HWND h,PCWSTR,HANDLE v){win(h).owner=v;}
void RemovePropW(HWND h,PCWSTR){win(h).owner=nullptr;}
HWINEVENTHOOK SetWinEventHook(DWORD lo,DWORD hi,HMODULE,WINEVENTPROC cb,DWORD pid,DWORD,DWORD){
 assert(pid&&pid==explorer&&lo==EVENT_OBJECT_SHOW&&hi==lo);
 onShow=cb;return reinterpret_cast<HWINEVENTHOOK>(static_cast<ULONG_PTR>(++installed));
}
void UnhookWinEvent(HWINEVENTHOOK){removed++;}
#include "../../src/stockbar.h"
void check(){
 stockBars(false);assert(!installed&&a.visible);
 guardStarted=true;preview=true;stockBars(false);assert(!installed&&a.visible);
 preview=false;stockBars(false);assert(installed==1&&!a.visible&&!b.visible&&stock.size()==2);
 auto old=stockHook;
 auto show=[](Window& w, LONG obj=OBJID_WINDOW){
  w.visible=true;onShow(stockHook,EVENT_OBJECT_SHOW,id(w),obj,0,0,0);
 };
 show(other);assert(other.visible);
 show(b,OBJID_CLIENT);assert(b.visible);
 show(b);assert(!b.visible&&stock.size()==2&&b.owner==stockToken(123));
 stockBars(false);assert(installed==1);
 trayPeek=true;stockBars(true);assert(a.visible&&b.visible&&!a.owner&&!stockHook);
 trayPeek=false;explorer=0;stockBars(false);assert(!stockHook&&!b.visible);
 explorer=42;stockBars(false);assert(installed==2);
 explorer=43;stockBars(false);assert(installed==3&&removed==2);
 a.visible=true;onShow(old,EVENT_OBJECT_SHOW,id(a),0,0,0,0);assert(a.visible);
 show(a);assert(!a.visible);
 prefs.stock=true;show(a);assert(a.visible);
 stockBars(true);assert(!stockHook&&stock.empty()&&b.visible);
 prefs.stock=false;stockBars(false);exiting=true;show(a);assert(a.visible);
 stockBars(true);assert(!stockHook&&installed==removed&&b.visible);
}
}
int main(){simulation::check();puts("Stock taskbar checks passed");}
