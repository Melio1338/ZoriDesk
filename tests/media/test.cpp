#include <cassert>
#include <cstdio>
#include <windows.h>
static unsigned notifications=0;
#define PostMessageW(...) (++notifications)
#include "../../src/media.cpp"
#undef PostMessageW
int main(){
 using namespace ZoriDeskMedia;
 active=std::make_shared<Worker>(HWND(1),WM_APP);
 State s{};
 s.source=3;s.revision=9;s.duration=60000;s.position=1200;s.measured=500;
 s.available=s.playing=s.seekable=true;s.seekMin=1000;s.seekMax=57000;
 active->publish(s);assert(notifications==1);
 s.position+=510;s.measured+=500;active->publish(s);assert(notifications==1);
 s.position+=300;active->publish(s);assert(notifications==2);
 action(0,2);action(5,3);assert(active->commands.empty());
 for(int i=0;i<30;++i)action(1,3);
 assert(active->commands.size()==8);
 seek(13000,8);assert(active->requestedPosition==-1);
 seek(-400,9);assert(active->requestedPosition==1000);
 seek(90000,9);assert(active->requestedPosition==57000);
 seek(55000,9);assert(active->requestedPosition==55000);
 s.source=4;s.revision=10;s.seekable=false;active->publish(s);
 assert(active->commands.empty());action(1,3);assert(active->commands.empty());
 seek(11000,10);assert(active->requestedPosition==55000&&active->seekRevision!=s.revision);
 watchTimeline(true);assert(active->watching);watchTimeline(false);assert(!active->watching);
 stop();assert(!active);seek(1300,10);action(1,4);
 puts("PASS: seek bounds, stale track, provider change, queue cap, clock drift, unsubscribe, shutdown (no playback)");
}
