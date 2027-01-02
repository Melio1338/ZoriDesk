// Include the implementation so tests can populate the normally private Shell
// catalog. No real windows, user shortcuts or profile files are accessed.
#include "apps.cpp"
#include <cassert>
#include <cstdio>
namespace Synthetic {
using namespace std;
struct Win {App app; HWND hwnd;};
vector<Win> wins;
vector<App> pins,dock;
vector<HWND> running;
HWND foreground{};
#define GetForegroundWindow() foreground
void readPins(){}
#define rememberShortcut(a) ((void)0)
// TEST_DOCK_CODE
#undef rememberShortcut
#undef GetForegroundWindow
void check(){
 const wstring model=L"Demo.App";
 const wstring path=L"C:\\Test\\Example.exe";
 App catalogApp{L"App",prefix+model},link{L"App",L"C:\\Demo\\App.lnk"};
 App another{L"App",L"C:\\Demo\\Profile 2.lnk"};
 App other{L"App",L"C:\\Other\\Example.exe"};
 catalog[catalogApp.id]={{},model,path,L""};
 imported[link.id]={{},model,path,L"--switch"};
 imported[another.id]={{},model,path,L"--other"};
 assert(!sameApp(link,another));
 assert(!sameApp(link,catalogApp)); // Distinct launch commands remain pinnable.
 pins={link,link,other};
 loadPins();
 assert(pins.size()==2&&pins[0].id==link.id&&pins[1].id==other.id);
 auto live=dockWindowId(catalogApp.id,pins);
 assert(live==link.id&&dockWindowId(other.id,pins)==other.id);
 auto a=HWND(1),b=HWND(2),c=HWND(3);
 wins={{{L"One",live},a},{{L"Two",live},b},{other,c}};
 dock={catalogApp,other};foreground=b;buildDock();
 assert(dock.size()==2&&dock[0].id==link.id&&running[0]==b&&running[1]==c);
 assert(activeDock==0&&dockCounts==vector<int>({2,1}));
 assert(dockSlotFor(a)==0&&dockSlotFor(b)==0&&dockSlotFor(c)==1);
 foreground=c;buildDock();assert(dock.size()==2&&running[0]==a&&activeDock==1);
 wins.erase(wins.begin()+1);buildDock();
 assert(dockCounts==vector<int>({1,1})&&dockSlotFor(b)==-1);
 wins.clear();buildDock();assert(activeDock==-1&&dockCounts==vector<int>({0,0}));
 wins={{{L"New",L"C:\\Test\\Third.exe"},b}};foreground=b;buildDock();
 assert(activeDock==2&&dockCounts==vector<int>({0,0,1})&&running[2]==b);
 pins={link,another};loadPins();
 assert(pins.size()==2&&dockWindowId(catalogApp.id,pins)==catalogApp.id);
 catalog[catalogApp.id].arguments=L"--other";
 assert(dockWindowId(catalogApp.id,pins)==another.id);
 assert(dockWindowId(catalogApp.id,{link})==catalogApp.id);
 catalog[catalogApp.id].arguments.clear();
 imported[link.id].model=L"Other.App";
 assert(dockWindowId(catalogApp.id,{link})==catalogApp.id);
 imported[link.id].model=model;
 imported[link.id].target=other.id;
 assert(dockWindowId(catalogApp.id,{link})==catalogApp.id);
 assert(dockWindowId(catalogApp.id,{})==catalogApp.id);
 assert(dockWindowId(L"",pins).empty());
}
}
int main(){
 Synthetic::check();
 puts("PASS: dock grouping, unique model, duplicate load, stale slots, foreground, profile ambiguity and conflicting targets");
}
