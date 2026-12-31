#include <cassert>
#include <cstdio>
#include <windows.h>
static unsigned notifications=0;
#define PostMessageW(...) (++notifications)
#include "../../src/media.cpp"
#undef PostMessageW
#include "../../src/playerseek.h"
int main(){
 using namespace ZoriDeskMedia;
 active=std::make_shared<Worker>(HWND(1),WM_APP);
 State s{};
 s.source=3;s.revision=9;s.duration=60000;s.position=1200;s.measured=500;
 s.available=s.playing=s.seekable=true;s.seekMin=1000;s.seekMax=57000;
 PlayerSeek::Preview preview;
 assert(PlayerSeek::at(s,-0.1)==1000&&PlayerSeek::at(s,2.)==57000&&PlayerSeek::at(s,.5)==30000);
 assert(preview.position(s,600)==1300);
 assert(preview.set(s,13000,600)==13000);
 assert(preview.set(s,preview.position(s,700)+10000,700)==23100);
 preview.reconcile(s,800);assert(preview.position(s,800)==23200);
 auto paused=s;paused.playing=false;
 assert(preview.position(paused,1000)==23100&&preview.position(paused,1600)==s.position);
 auto confirmed=s;confirmed.position=23200;confirmed.measured=800;
 preview.reconcile(confirmed,800);assert(preview.target<0);
 assert(preview.set(s,-2000,800)==1000&&preview.set(s,68000,800)==57000);
 auto changed=s;++changed.source;assert(!preview.valid(changed,801));
 changed=s;++changed.revision;assert(!preview.valid(changed,801));
 changed=s;changed.seekable=false;assert(!preview.valid(changed,801));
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
