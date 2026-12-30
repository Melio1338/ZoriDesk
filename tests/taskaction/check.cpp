#include "../../src/language.h"
// All Win32 types and calls are local stubs. No Windows headers or real handles.
#include <algorithm>
#include <cassert>
#include <cwchar>
#include <cstdio>
#include <vector>
#include <string>
using namespace std;
using DWORD=unsigned;using HWND=int;using HANDLE=int;using BOOL=int;using PCWSTR=const wchar_t*;
struct POINT {int x,y;};
enum{FALSE=0,TRUE=1,WM_CLOSE=16,WAIT_TIMEOUT=258,PROCESS_QUERY_LIMITED_INFORMATION=1,SYNCHRONIZE=2,PROCESS_TERMINATE=4,OV=109,control=7,ov=OV};
struct Model{
 DWORD pid=66,tid=88;
 bool visible=true,critical=false,foreign=false,exit=false,denyRead=false,denyWrite=false,noName=false,noCheck=false,failKill=false;
 wstring image=L"C:\\Demo\\Example.exe";
 int choice=8,confirm=2,kill=0,opened=0,closed=0,asked=0,alerts=0,post=0,write=0,mutate=0,early=0;
 bool exposed=false;
} s;
bool IsWindowVisible(HWND h){return h==3&&s.visible;}
bool IsWindow(HWND h){return h==3;}
DWORD GetWindowThreadProcessId(HWND h,DWORD* p){*p=h==5?21:s.pid;return s.tid;}
HWND GetShellWindow(){return 5;}
DWORD GetCurrentProcessId(){return 72;}
bool ProcessIdToSessionId(DWORD id,DWORD* n){*n=id!=72&&s.foreign?4:3;return true;}
HANDLE OpenProcess(DWORD access,BOOL inherit,DWORD id){
 assert(!inherit&&id==s.pid);bool write=(access&PROCESS_TERMINATE)!=0;
 if(write){assert(s.asked==1&&s.confirm==2);s.write++;}
 if(write?s.denyWrite:s.denyRead)return 0;
 s.opened++;return write?42:41;
}
bool QueryFullProcessImageNameW(HANDLE h,DWORD,wchar_t* dst,DWORD* n){
 assert(h==41);if(s.noName)return false;wcscpy_s(dst,*n,s.image.c_str());*n=DWORD(s.image.size());return true;
}
bool IsProcessCritical(HANDLE h,BOOL* v){assert(h==41||h==42);*v=s.critical;return !s.noCheck;}
bool CloseHandle(HANDLE h){assert(h==41||h==42);s.closed++;return true;}
DWORD WaitForSingleObject(HANDLE h,DWORD ms){assert(h==41&&ms==0);return s.exit?0:WAIT_TIMEOUT;}
bool TerminateProcess(HANDLE h,int code){assert(h==42&&code==1&&!s.critical);s.kill++;return !s.failKill;}
void SetTimer(HWND,int,int,void*){}
bool PostMessage(HWND h,int kind,int,int){assert(h==3&&kind==WM_CLOSE);s.post++;return true;}
void mutate(int n){if(n==1)s.pid++;if(n==2)s.tid++;if(n==3)s.visible=false;if(n==4)s.exit=true;if(n==5)s.critical=true;}
using Rows=vector<pair<int,wstring>>;
int panelMenu(HWND h,Rows items,POINT,wstring title,wstring){
 assert(h==OV);
 if(items.size()==1){s.alerts++;return 1;}
 assert(items[0].first==1&&items[1].first==2&&title.find(L"Example.exe")!=wstring::npos);
 s.asked++;mutate(s.mutate);return s.confirm;
}
int menu(HWND h,Rows rows,POINT){
 assert(h==OV);
 for(auto& r:rows)if(r.first==8){assert(!s.exposed);s.exposed=true;}
 mutate(s.early);return s.choice==8&&!s.exposed?0:s.choice;
}
struct App{};vector<App> pins;
struct{int active=0;int count(){return 2;}}desks;
struct{void clearImages(){}}c;
namespace FilePins{void choose(){}}
void activate(HWND){}void run(App){}void togglePin(App){}void launchApp(App){}int indexOf(const vector<App>&,App){return -1;}
void trimIcons(bool){}void refresh(bool){}
#include "../../src/taskaction.h"
#include "menus.inc"
int main(){
 int total=0,lost=0;
 for(int doc=0;doc<2;doc++){
  auto runCase=[&](HWND h=3){if(doc)dockMenu(h);else mainMenu(h);assert(s.opened==s.closed);++total;};
  s={};runCase();assert(s.exposed&&s.write==1&&s.kill==1&&!s.post&&!s.alerts);
  for(int answer:{0,1}){s={};s.confirm=answer;runCase();assert(s.asked==1&&!s.write&&!s.kill);}
  for(int kind=1;kind<=4;kind++){
   s={};s.early=kind;runCase();assert(!s.asked&&!s.kill&&!s.write);
   s={};s.mutate=kind;runCase();assert(s.asked==1&&!s.kill&&!s.write);
  }
  for(int i=0;i<13;++i){
   s={};switch(i){
    case 0:s.pid=4;break;case 1:s.pid=72;break;case 2:s.pid=21;break;case 3:s.foreign=true;break;
    case 4:s.denyRead=true;break;case 5:s.noName=true;break;case 6:s.noCheck=true;break;
    case 7:s.critical=true;break;case 8:s.image=L"dWm.EXE";break;case 9:s.image=L"example\\Explorer.exe";break;
    case 10:s.tid=0;break;case 11:s.visible=false;break;
   }
   runCase(i==12?0:3);assert(!s.exposed&&!s.asked&&!s.write&&!s.kill);
  }
  s={};s.mutate=5;runCase();assert(!s.kill&&s.alerts);
  s={};s.denyWrite=true;runCase();assert(!s.kill&&s.alerts);
  s={};s.failKill=true;runCase();assert(s.kill==1&&s.alerts);
  s={};s.choice=3;runCase();assert(s.post==1&&!s.kill&&!s.asked);
  s={};s.choice=3;s.early=1;runCase();assert(!s.post);
  s={};s.choice=3;s.pid=21;runCase();if(!s.post)++lost;
 }
 printf("Synthetic cases %d. Explorer WM_CLOSE misses %d/2. No real OS calls.\n",total,lost);
 return lost?1:0;
}
