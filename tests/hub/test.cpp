#include <windows.h>
#include <dwmapi.h>
#include <vector>
#include <map>
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.Notifications.Management.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.h>
#include "../../src/hubdata.h"
using namespace std;
struct Prefs{bool autoTile=false,resident=true;int icon=40,dockGap=12,panel=32,margin=6;} prefs;
struct D{bool here(HWND){return true;}} desks;
bool exiting=false;HWND control{};
// Test-only window source. No real desktop enumeration or foreign window movement.
vector<HWND> fixtures;
BOOL WINAPI testEnum(WNDENUMPROC callback,LPARAM data){
 for(auto h:fixtures)if(!callback(h,data))return FALSE;
 return TRUE;
}
#define EnumWindows testEnum
#define GetCurrentProcessId() DWORD(-1)
#include "../../src/mosaic.h"
#undef EnumWindows
#undef GetCurrentProcessId
void live(){
 RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
 vector<RECT> initial;
 for(int i=0;i<3;i++){
  HWND h=CreateWindowEx(WS_EX_APPWINDOW,L"STATIC",L"ZoriDesk tile test",WS_OVERLAPPEDWINDOW,
   work.left+50+i*40,work.top+60+i*50,405,260,nullptr,nullptr,GetModuleHandle(nullptr),nullptr);
  assert(h);ShowWindow(h,SW_SHOWNOACTIVATE);RECT r{};GetWindowRect(h,&r);
  fixtures.push_back(h);initial.push_back(r);
 }
 prefs.autoTile=true;Mosaic::update();
 assert(Mosaic::saved.size()==3);
 for(int i=0;i<3;i++){
  RECT r{};GetWindowRect(fixtures[i],&r);assert(!EqualRect(&r,&initial[i]));
  for(int j=0;j<i;j++){RECT other{},shared{};GetWindowRect(fixtures[j],&other);assert(!IntersectRect(&shared,&r,&other));}
 }
 prefs.autoTile=false;Mosaic::configure(false);
 for(int i=0;i<3;i++){
  RECT r{};GetWindowRect(fixtures[i],&r);assert(EqualRect(&r,&initial[i]));DestroyWindow(fixtures[i]);
 }
 puts("PASS: three isolated Win32 windows tiled and restored.");
}
int wmain(int argc,wchar_t**argv){
 assert(argc>=2);if(argc>2)live();
 for(RECT r: {RECT{0,0,1920,970},RECT{-1080,-200,0,1600}}){
  for(int n=2;n<=12;n++){
   auto boxes=Mosaic::cells(r,n,12);
   assert(boxes.size()==n);
   for(int i=0;i<n;++i){
    auto b=boxes[i];RECT shared{};
    assert(b.left>=r.left&&b.top>=r.top&&b.bottom<=r.bottom&&b.right<=r.right);
    for(int j=0;j<i;++j)assert(!IntersectRect(&shared,&b,&boxes[j]));
   }
  }
 }
 assert(Mosaic::cells({0,0,500,200},3,12).empty());
 assert(Hub::parent(L"C:\\test")==L"C:\\");
 assert(Hub::parent(L"C:\\").empty());
 assert(Hub::match({L"Папка"} ,L"ПАП"));
 Hub::Result test;Hub::list(test,argv[1]);assert(!test.status&&test.rows.size()==2);
 assert(test.rows[0].dir&&test.rows[1].name==L"Файл.txt");
 Hub::Result cancelled;cancelled.cancel=true;Hub::list(cancelled,argv[1]);assert(cancelled.rows.empty());
 Hub::Result missing;Hub::list(missing,Hub::join(argv[1],L"missing"));assert(missing.status==1);
 puts("PASS: Rust directory listing, Unicode filter, cancellation, missing path and 22 mosaic layouts.");
 winrt::init_apartment();
 try{printf("Clipboard history enabled: %d\n",winrt::Windows::ApplicationModel::DataTransfer::Clipboard::IsHistoryEnabled());}catch(...){puts("No clipboard status");}
 using namespace winrt::Windows::UI::Notifications::Management;
 try{printf("Windows notifications allowed: %d\n",UserNotificationListener::Current().GetAccessStatus()==UserNotificationListenerAccessStatus::Allowed);}catch(...){puts("No access to Windows notifications");}
 winrt::uninit_apartment();
}
