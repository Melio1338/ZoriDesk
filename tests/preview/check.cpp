#include <windows.h>
#include <windowsx.h>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <vector>
using namespace std;
struct Box{float x,y,w,h;};
Box rect(float x,float y,float w,float h){return {x,y,w,h};}
bool inside(Box b,float x,float y){return x>=b.x&&x<b.x+b.w&&y>=b.y&&y<b.y+b.h;}
struct {float s=1,h=166;}canvas;
struct Win{int hwnd;};
vector<Win> items={{1},{2},{3}};
HWND popup=nullptr;
bool alive=true;
int closed=0,activated=0;
struct {bool here(int){return true;}} desks;
bool valid(Win){return alive;}
void dismiss(){}
void schedule(){}
#define TrackMouseEvent(...) ((void)0)
#define InvalidateRect(...) ((void)0)
#define PostMessageW(h,m,w,l) (assert(m==WM_CLOSE),closed=h)
#define IsIconic(h) false
#define ShowWindowAsync(...) ((void)0)
#define SetForegroundWindow(h) (activated=h)
namespace Switcher{void selectWindow(Win v,bool filtered){assert(!filtered);activated=v.hwnd;}}
#include "preview.inc"
int main(){
 for(int mode=0;mode<3;++mode){
  for(size_t count:{0,1,2,5}){
   assert(shouldOpen(true,mode,count)==(count>=2));
   assert(shouldOpen(false,mode,count)==(mode==2?count>=1:mode==1&&count>=2));
  }
 }
 for(int speed:{50,75,100,125,150}){
  float previous=0;
  assert(easeIn(0,speed)==0);
  for(int ms=1;ms<=350;ms++){
   float next=easeIn(ms,speed);
   assert(next>=previous&&next<=1);
   previous=next;
  }
  assert(previous==1&&easeIn(1000,speed)==1);
 }
 for(float scale:{1.f,1.25f,1.5f,2.f}){
  canvas.s=scale;padPx=LONG(8*scale);span=LONG(212*scale);columns=2;offset=0;
  page();closed=activated=0;
  auto press=[&](int x,int y){eventForTest(WM_LBUTTONDOWN,MAKELPARAM(int(x*scale),int(y*scale)));};
  auto release=[&](int x,int y){eventForTest(WM_LBUTTONUP,MAKELPARAM(int(x*scale),int(y*scale)));};
  release(198,142);
  press(198,142);release(410,142);
  press(198,142);release(100,142);
  press(100,142);release(198,142);
  press(198,142);eventForTest(WM_CANCELMODE,0);release(198,142);
  press(198,142);alive=false;release(198,142);alive=true;
  press(198,142);
  for(int i=0;i<4;++i)eventForTest(WM_MOUSEWHEEL,0,MAKEWPARAM(0,WORD(-30)));
  assert(offset==1);release(198,142);
  assert(closed==0&&activated==0);
  press(198,142);release(198,142);assert(closed==2&&activated==0);
  press(300,75);release(300,75);assert(activated==3&&closed==2);
 }
 puts("PASS: group clicks, 3 hover modes, 5 animation speeds, 4 DPI scales, close, activate, cancel, stale target, wheel and page change. Mock windows only.");
}
