#include "../../src/language.h"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <vector>
#include <string>
#include <cmath>
using namespace std;
#undef assert
#define assert(expr) do{if(!(expr)){printf("FAIL at %d: %s\n",__LINE__,#expr);exit(1);}}while(0)
int page=5,alarms=0,fallback=0;
UINT delayMs=0;
bool playing=false;
ULONGLONG now=10000;
bool loadError=false;
struct Task{bool checked;};
vector<Task> tasks;
void read(){}
void redraw(){}
enum {WFocus,WStopwatch,WCountdown};
struct {int placement[3]{};} prefs;
int updates=0;
void syncPanels(){++updates;}
BOOL play(const wchar_t* pcm,void*,DWORD flags){
 if(!pcm){playing=false;return TRUE;}
 assert(!playing);
 assert((flags&SND_ASYNC)&&(flags&SND_MEMORY));
 assert(memcmp(pcm,"RIFF",4)==0);
 auto samples=reinterpret_cast<const short*>(reinterpret_cast<const BYTE*>(pcm)+44);
 for(int i=0;i<2;i++){
  auto b=samples+i*4000;assert(*max_element(b,b+3200)>8000);
  assert(all_of(b+3200,b+4000,[](short x){return x==0;}));
 }
 playing=true;alarms++;return TRUE;
}
#define GetTickCount64() now
#define PlaySoundW play
#define MessageBeep(x) (++fallback)
#define KillTimer(h,id) (delayMs=0)
#define SetTimer(h,id,time,cb) (delayMs=(time))
namespace Hub{void notice(PCWSTR,PCWSTR){}}
#include "testparts.h"
int main(){pulse();assert(!updates);prefs.placement[WCountdown]=1;pulse();assert(updates==1);
 key(VK_DELETE);key(VK_RETURN);assert(!countdown.start&&!timerLimit()&&!alarms);
 key(VK_RIGHT);key(VK_NUMPAD5);key('9');assert(timerLimit()==59000);
 key('4');assert(timerSeconds==59);key(VK_BACK);key('7');assert(timerSeconds==57);
 key(VK_LEFT);for(int i=0;i<5;i++)key('9');
 assert(timerMinutes==9999);key(VK_UP);assert(timerMinutes==9999);
 assert(timerLimit()==599997000ULL);
 key(VK_BACK);key('1');assert(timerMinutes==9991);key(VK_DELETE);key(VK_RIGHT);key(VK_DELETE);
 key('6');key('0');assert(timerSeconds<60);
 key(VK_DELETE);key('2');key(VK_RETURN);assert(delayMs==1000&&countdown.start);
 key('5');assert(timerSeconds==2);
 now+=750;key(VK_SPACE);assert(countdown.saved==750&&!countdown.start&&!delayMs);
 now+=3500;pulse();assert(!alarms);key(VK_RETURN);now+=1000;pulse();assert(delayMs==250);
 now+=250;pulse();pulse();assert(timerDone&&!delayMs&&alarms==1&&playing);
 key(VK_HOME);assert(!countdown.start&&!countdown.saved&&!timerDone&&!playing&&timerLimit()==2000);
 activate(33);assert(timerMinutes==5&&!timerSeconds);
 key(VK_SPACE);now+=300000;pulse();assert(alarms==2&&playing);
 key(VK_RETURN);assert(!playing&&countdown.start);now+=300000;pulse();assert(alarms==3&&playing);
 destroy();assert(!playing&&!fallback);
 puts("PASS: numeric input, overflow, backspace, bounds, pause, timing, reset, restart, async PCM and shutdown");
}


