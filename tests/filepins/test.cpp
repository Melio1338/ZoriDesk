#include "../../src/language.h"
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cassert>
#include "apps.h"
using namespace std;
bool loaded=true,opened=false,menuActive=false,exiting=false,save=true;
HWND wnd=HWND(1);
struct TestCanvas{float s=1;void clearImages(){}}c;
float pitch=60;
vector<App> pins;
namespace DockPreview{void dismiss(){}}
void cancelDrag(HWND){}
void panelMenu(HWND,vector<pair<int,wstring>>,POINT,PCWSTR,PCWSTR){}
void trimIcons(bool){}
void refresh(bool){}
void buildDock(){}
bool savePins(){return save;}
int indexOf(const vector<App>& v,const App& a){for(int i=0;i<int(v.size());i++)if(sameApp(v[i],a))return i;return -1;}
#include "drop.h"
int wmain(int argc,wchar_t** argv){
 if(argc!=2)return 2;
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 wstring root=argv[1],exe=root+L"\\pin-test.exe",one=root+L"\\Ярлык.lnk",two=root+L"\\Опции.lnk";
 FilePins::add({one,one,exe,two,root+L"\\test.cpp",root+L"\\missing.exe"},-1);
 assert(pins.size()==2 && pins[0].name==L"Ярлык" && pins[1].name==L"Опции");
 assert(pins[0].id==one && pins[1].id==two);
 pins.clear(); save=false;
 FilePins::add({one},-1); assert(pins.empty());
 save=true;
 HGLOBAL handle=GlobalAlloc(GHND,sizeof(DROPFILES)+(one.size()+2)*sizeof(wchar_t));
 DROPFILES* data=(DROPFILES*)GlobalLock(handle);
 data->pFiles=sizeof(DROPFILES); data->fWide=TRUE;
 memcpy(data+1,one.data(),one.size()*sizeof(wchar_t));GlobalUnlock(handle);
 FilePins::drop((HDROP)handle);
 assert(pins.size()==1&&pins.front().id==one);
 pins.resize(FilePins::cap);
 FilePins::add({two},-1);assert(pins.size()==FilePins::cap&&pins.back().id.empty());
 pins.resize(1);FilePins::add({two},0);
 assert(pins.size()==2&&pins[0].id==two&&pins[1].id==one);
 App result{};
 assert(!FilePins::parse(L"relative.exe",result)&&!FilePins::parse(root+L"\\folder.exe",result));
 CoUninitialize();puts("PASS: HDROP, Unicode .lnk, arguments, .exe dedup, unsupported type, missing path, save rollback");
}
