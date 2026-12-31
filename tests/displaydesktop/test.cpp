#include <windows.h>
#include <dwmapi.h>
#include <cassert>
#include <cstdio>
#include <vector>
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"dwmapi.lib")
struct DesktopStub{
 std::vector<GUID> ids{GUID{}};
 int active=0;
 void refresh(){}
 bool here(HWND){return true;}
} desks;
#include "../../src/displaydesktop.h"
using namespace DisplayDesktop;
struct Fake{
 struct Row{Item item;HMONITOR screen;bool iconic;};
 std::vector<Row> rows;
 std::vector<Item> collect(HMONITOR){
  std::vector<Item> out;for(auto r:rows)out.push_back(r.item);return out;
 }
 bool valid(Item i,HMONITOR m,bool state){
  for(auto r:rows)if(i.h==r.item.h&&r.screen==m&&i.pid==r.item.pid&&i.tid==r.item.tid)return r.iconic==state;
  return false;
 }
 bool change(Item i,bool value){for(auto& r:rows)if(r.item.h==i.h)return r.iconic=value,true;return false;}
 bool minimize(Item i){return change(i,true);}
 bool restore(Item i){return change(i,false);}
};
struct TestOnly:Windows{
 std::vector<Item> owned;
 std::vector<Item> collect(HMONITOR){return owned;}
 void add(HMONITOR screen){
  MONITORINFO mi{sizeof mi};assert(GetMonitorInfo(screen,&mi));
  HWND h=CreateWindowEx(WS_EX_APPWINDOW,L"STATIC",L"ZoriDesk display test",WS_OVERLAPPEDWINDOW,
   mi.rcWork.left+60,mi.rcWork.top+60,260,90,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
  assert(h);ShowWindow(h,SW_SHOWNOACTIVATE);
  DWORD pid=0;auto tid=GetWindowThreadProcessId(h,&pid);owned.push_back({h,pid,tid});
 }
 ~TestOnly(){for(auto i:owned)DestroyWindow(i.h);}
};
void pump(){
 auto until=GetTickCount64()+170;MSG m;
 do{while(PeekMessage(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessage(&m);}Sleep(5);}while(GetTickCount64()<until);
}
int main(int argc,char**){
 GUID x{1},y{2};
 auto a=(HMONITOR)1,b=(HMONITOR)2;
 History h;Fake f{{{{(HWND)1,1,1},a,false},{{(HWND)2,2,2},b,false},{{(HWND)3,3,3},a,true},{{(HWND)4,4,4},a,false}}};
 auto& r=f.rows;
 h.toggle(a,x,f);assert(r[0].iconic&&!r[1].iconic&&r[2].iconic&&r[3].iconic);
 h.toggle(b,x,f);assert(r[1].iconic);
 h.toggle(a,y,f);assert(r[0].iconic);
 r[3].item.pid++;
 h.toggle(a,x,f);assert(!r[0].iconic&&r[1].iconic&&r[2].iconic&&r[3].iconic);
 h.toggle(b,x,f);assert(!r[1].iconic);
 puts("PASS: separate displays, virtual desktops, reused handle, previously minimized");
 if(argc==1)return 0;
 std::vector<HMONITOR> screens;
 EnumDisplayMonitors(nullptr,nullptr,[](HMONITOR m,HDC,LPRECT,LPARAM l)->BOOL{
  reinterpret_cast<std::vector<HMONITOR>*>(l)->push_back(m);return TRUE;
 },(LPARAM)&screens);
 TestOnly api;History actual;
 for(auto m:screens)api.add(m);
 pump();
 for(size_t n=0;n<screens.size();++n){
  actual.toggle(screens[n],x,api);pump();
  for(size_t j=0;j<screens.size();++j)assert(!!IsIconic(api.owned[j].h)==(n==j));
  actual.toggle(screens[n],x,api);pump();
  for(auto i:api.owned)assert(!IsIconic(i.h));
 }
 printf("PASS: real test windows on %zu displays\n",screens.size());
}
