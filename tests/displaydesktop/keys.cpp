#include <windows.h>
#include <cassert>
#include <cstdio>
#include <initializer_list>
namespace Switcher { int pressEpoch; bool nativeMode; constexpr int msg=1; }
namespace DisplayDesktop { bool enabled=true; constexpr int msg=2; }
bool menuActive=false,down[256]{};
int Toggle=1,QuickPage=30,quick=0,overview=0,requests=0,masked=0;
HWND control{};
void post(int action){if(action==QuickPage)++quick;else ++overview;}
#undef PostMessage
#define SetTimer(...) (0)
#define CallNextHookEx(...) (0)
#define GetAsyncKeyState(k) (down[k]?0x8000:0)
#define GetCursorPos(p) true
#define MonitorFromPoint(...) ((HMONITOR)42)
#define PostMessage(h,m,w,l) (m==2 && (w)==42 ? ++requests : 0)
#define SendInput(...) (++masked,3)
// INSERT_HOOK
bool key(DWORD code,bool up=false){
 KBDLLHOOKSTRUCT k{};k.vkCode=code;
 auto r=keys(0,up?WM_KEYUP:WM_KEYDOWN,(LPARAM)&k);down[code]=!up;return r==1;
}
int main(){
 for(int win:{VK_LWIN,VK_RWIN}){
  requests=masked=overview=0;
  key(win);assert(key('D'));assert(key('D'));assert(key(win,true));assert(key('D',true));
  assert(requests==1&&masked==1&&!overview);
  key(win);key(win,true);assert(overview==1);
  for(int mod:{VK_CONTROL,VK_SHIFT,VK_MENU}){
   key(win);key(mod);assert(!key('D'));key('D',true);key(mod,true);key(win,true);
   key(mod);key(win);assert(!key('D'));key('D',true);key(win,true);key(mod,true);
  }
  DisplayDesktop::enabled=false;
  key(win);assert(!key('D'));key('D',true);key(win,true);
  DisplayDesktop::enabled=true;
  assert(requests==1&&overview==1);
  quick=0;key(win);assert(key('A'));assert(key('A'));key('A',true);key(win,true);
  assert(quick==1&&overview==1);
 }
 puts("PASS: Win+D hook, both Win keys, autorepeat, modifiers, native mode and overview");
}
