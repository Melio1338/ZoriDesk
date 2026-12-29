#pragma once
#include <chrono>
#include <cstdio>

// Wait on the UI thread's message queue and one deadline, whichever comes
// first. The timer is destroyed at the end of a transition. No timeBeginPeriod.
struct FrameClock {
 using Clock=std::chrono::steady_clock;
 HANDLE alarm=nullptr;
 Clock::time_point deadline{};
 Clock::duration step{};
 int hz=60;
 bool armed=false;
 void cancel(){
  if(alarm){CancelWaitableTimer(alarm);CloseHandle(alarm);alarm=nullptr;}
  deadline={};armed=false;
 }
 bool start(HWND window){
  cancel();
  MONITORINFOEX monitor{};monitor.cbSize=sizeof monitor;
  DEVMODE mode{};mode.dmSize=sizeof mode;
  hz=60;
  if(GetMonitorInfo(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor)
     &&EnumDisplaySettings(monitor.szDevice,ENUM_CURRENT_SETTINGS,&mode)&&mode.dmDisplayFrequency>=30)
   hz=std::min(240,int(mode.dmDisplayFrequency));
  constexpr int limits[]={240,120,90,60};
  hz=std::min(hz,limits[prefs.frameLimit]);
  step=std::chrono::nanoseconds(1000000000/hz);
  alarm=CreateWaitableTimerExW(nullptr,nullptr,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_MODIFY_STATE|SYNCHRONIZE);
  return alarm!=nullptr;
 }
 bool due(){
  auto now=Clock::now();
  if(deadline==Clock::time_point{})deadline=now+step;
  if(!armed&&deadline>now){
   LARGE_INTEGER when;
   when.QuadPart=-std::max<LONGLONG>(1,std::chrono::duration_cast<std::chrono::nanoseconds>(deadline-now).count()/100);
   armed=SetWaitableTimer(alarm,&when,0,nullptr,nullptr,FALSE)!=FALSE;
   if(!armed){cancel();return true;}
  }
  if(armed){
   DWORD r=MsgWaitForMultipleObjectsEx(1,&alarm,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
   if(r==WAIT_OBJECT_0+1)return false;
   if(r!=WAIT_OBJECT_0){cancel();return true;}
   armed=false;
  }
  // Do not add draw time to the frame period, or queue obsolete frames.
  now=Clock::now();
  deadline+=step;
  if(deadline<=now)deadline=now+step;
  return true;
 }
} frameClock;

#ifdef ZORIDESK_PROFILE
// CPU-side submission intervals, not a measure of physical panel scanout.
struct FrameSamples {
 using Clock=FrameClock::Clock;
 Clock::time_point requested{},previous{},drawStart{};
 float total[256]{},draw[256]{},delta[256]{};
 unsigned n=0,serial=0;
 int hz=60;
 bool gpu=false;
 const char* action=nullptr;
 static float ms(Clock::duration t){return std::chrono::duration<float,std::milli>(t).count();}
 void finish(){
  if(action&&n){
   wchar_t dir[MAX_PATH+1]{};
   DWORD len=GetTempPathW(MAX_PATH,dir);
   if(len&&len<MAX_PATH){
    FILE* f=nullptr;
    auto name=std::wstring(dir)+L"ZoriDesk-frames.csv";
    if(!_wfopen_s(&f,name.c_str(),L"ab")){
     for(unsigned i=0;i<n;i++)fprintf(f,"%lu,%u,%s,%s,%d,%u,%.3f,%.3f,%.3f\r\n",
      GetCurrentProcessId(),serial,action,gpu?"gpu":"cpu",hz,i,total[i],delta[i],draw[i]);
     fclose(f);
    }
   }
  }
  action=nullptr;n=0;
 }
 void begin(const char* type){
  finish();action=type;++serial;requested=Clock::now();previous={};
 }
 void before(){drawStart=Clock::now();}
 void record(bool accelerated){
  if(!action||n>=256)return;
  auto now=Clock::now();hz=frameClock.hz;gpu=accelerated;
  total[n]=ms(now-requested);delta[n]=n?ms(now-previous):0;draw[n]=ms(now-drawStart);
  previous=now;++n;
 }
} frameLog;
#endif
