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
#include "preview.inc"
int main(){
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
 puts("PASS: 4 DPI scales, close button, activation, cancel, stale target, partial wheel, page change. Mock windows only.");
}
