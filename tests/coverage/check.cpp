// Compile the shell's actual timer and coverage handlers against two fake displays.
#include <windows.h>
#include <set>
#include <array>
#include <cassert>
#include <cstdio>
#include "../../src/edge.h"
using namespace std;
using Time=unsigned long long;
struct Panel {
 int hwnd=1,mon=1,hot=0;
 RECT r{0,0,1920,1080};
 bool covered=false,hidden=false,visible=true;
 EdgeSlide slide;
 TopIntent intent;
 struct {void release(){}} c;
} mainPanel,second;
array<Panel*,2> panels={&mainPanel,&second};
struct {bool fullscreen=true,resident=true;int speed=100;} prefs;
bool opened=false,exiting=false,menuActive=false,preview=false,loaded=true,trayPeek=false,animate=true;
unsigned edgePeriod=0;
Time nowMs=1000;
POINT mouse{100,200};
namespace Resident {
 int wnd=3;
 bool peek=false,visible=true;
 EdgeSlide slide;
 void refresh(bool){ visible=prefs.resident&&(!mainPanel.hidden||peek); }
 void schedule(){}
 namespace DockPreview {bool contains(POINT){return false;}}
}
void setEdgePeriod(unsigned n){edgePeriod=n;}
bool animateUI(){return animate;}
bool keepPanelOpen(){return false;}
void reserve(Panel& p){p.intent.reset();p.visible=!p.hidden;}
bool screenCovered(Panel& p,set<HWND>&){return p.covered;}
void watchTopWindows(set<HWND>){}
bool bounds(int id,RECT* b){
 *b=id==3?RECT{400,970,1520,1070}:panels[id-1]->r;
 if(id!=3)b->bottom=b->top+40;
 return true;
}
bool inside(RECT* r,POINT a){return a.x>=r->left&&a.x<r->right&&a.y>=r->top&&a.y<r->bottom;}
#define GetTickCount64() nowMs
#define GetCursorPos(p) (*(p)=mouse,true)
#define MonitorFromPoint(...) 1
#define PtInRect inside
#define GetDpiForWindow(h) ((h)==1?96:144)
#define GetAsyncKeyState(k) 0
#define GetWindowRect bounds
#define IsWindowVisible(h) ((h)==3?Resident::visible:panels[(h)-1]->visible)
#define ShowWindow(h,cmd) (panels[(h)-1]->visible=false)
#define SetWindowPos(h,...) (panels[(h)-1]->visible=true)
#define InvalidateRect(...) ((void)0)
#define RedrawWindow(...) ((void)0)
#define UpdateWindow(...) ((void)0)
#define GetForegroundWindow() nullptr
#define GetWindowThreadProcessId(...) 0
#define GetCurrentProcessId() 1
#include "edges.inc"
void advanceTime(int ms){nowMs+=ms;edges();}
int main(){
 second.hwnd=second.mon=2;second.r={-1920,-100,0,980};
 auto& a=mainPanel;
 a.covered=second.covered=true;checkFullscreen();
 assert(!a.visible&&!second.visible&&!Resident::visible&&edgePeriod==55);
 mouse={1919,0};advanceTime(55);advanceTime(400);assert(!a.visible);
 mouse={-10,-100};advanceTime(55);advanceTime(400);assert(!second.visible);
 mouse={-1200,-100};advanceTime(55);advanceTime(55);assert(!second.visible);
 advanceTime(55);assert(second.visible&&!a.visible&&edgePeriod==12);
 advanceTime(36);auto partial=second.slide.value;
 assert(partial>0&&partial<1);
 second.covered=false;checkFullscreen();
 assert(second.slide.value==partial&&second.slide.active());
 advanceTime(300);assert(!second.slide.active()&&edgePeriod==55&&!Resident::visible);
 mouse={900,1079};advanceTime(55);advanceTime(48);
 assert(Resident::peek&&Resident::slide.active());
 partial=Resident::slide.value;
 a.covered=false;checkFullscreen();
 assert(!Resident::peek&&Resident::slide.value==partial&&a.slide.active()&&edgePeriod==12);
 advanceTime(55);assert(a.slide.value>0&&a.slide.value<1&&Resident::slide.value>partial);
 advanceTime(200);assert(a.visible&&Resident::visible&&edgePeriod==0);
 a.covered=true;checkFullscreen();assert(!a.visible&&!Resident::visible);
 mouse={500,300};a.covered=false;checkFullscreen();advanceTime(40);
 a.covered=true;checkFullscreen();advanceTime(220);
 assert(!a.visible&&!Resident::visible&&!a.slide.visible()&&edgePeriod==55);
 animate=false;a.covered=false;checkFullscreen();
 assert(a.visible&&Resident::visible&&!a.slide.active()&&edgePeriod==0);
 puts("PASS: fullscreen corner exclusion, dual monitors, interrupted return, timer shutdown, no animation");
}
