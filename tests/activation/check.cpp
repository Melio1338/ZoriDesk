#include <windows.h>
#include <thread>
#include <atomic>
#include <utility>
#include <cstdio>
using std::move;
struct Win{HWND hwnd{};DWORD pid{},tid{};};
HWND wnd{},control{},test{};
bool menuActive{},opened{};
struct {bool here(HWND){return true;}} desks;
HMONITOR monitor{};
#include "activate.inc"
HANDLE ready=CreateEvent(nullptr,FALSE,FALSE,nullptr);
HANDLE go=CreateEvent(nullptr,FALSE,FALSE,nullptr);
void targetWindow(){
 test=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"ZoriDesk · test",WS_POPUP|WS_CAPTION,12,120,180,68,nullptr,nullptr,nullptr,nullptr);
 ShowWindow(test,SW_SHOWMINNOACTIVE);
 SetEvent(ready);WaitForSingleObject(go,2000);
 Sleep(385); // Force delayed restoration on the destination thread.
 MSG m{};
 while(IsWindow(test)&&GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}
}
int main(){
 control=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"ZoriDesk · QA",WS_POPUP|WS_CAPTION,12,46,180,68,nullptr,nullptr,nullptr,nullptr);
 ShowWindow(control,SW_SHOWNOACTIVATE);
 if(!control||!ready||!go)return 2;
 std::thread t(targetWindow);
 if(WaitForSingleObject(ready,3000)!=WAIT_OBJECT_0||!test){
  SetEvent(go);t.detach();return 2;
 }
 Win w{test};w.tid=GetWindowThreadProcessId(test,&w.pid);
 bool was=IsIconic(test);SetEvent(go);
 auto start=GetTickCount64();selectWindow(w);
 int callbacks=0;
 do{
  MSG m{};
  while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
   if(m.message==WM_TIMER&&m.hwnd==control&&m.wParam==focusTimer){verifyFocus();callbacks++;}
   else DispatchMessageW(&m);
  }
  if(GetForegroundWindow()==test&&!IsIconic(test)&&!focus.item.hwnd)break;
  Sleep(4);
 }while(GetTickCount64()-start<1050);
 bool restored=!IsIconic(test),active=GetForegroundWindow()==test;
 printf("Real Win32 target, delayed pump: minimized=%d restored=%d foreground=%d checks=%d duration=%llu ms pending=%d\n",was,restored,active,callbacks,GetTickCount64()-start,focus.item.hwnd!=nullptr);
 bool stopped=!focus.item.hwnd;
 cancelFocus();PostMessageW(test,WM_CLOSE,0,0);t.join();DestroyWindow(control);
 CloseHandle(ready);CloseHandle(go);
 return was&&restored&&active&&stopped?0:1;
}
