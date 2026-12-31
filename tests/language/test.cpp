#include <cassert>
#include <cstdio>
#include "../../src/config.h"
#include "../../src/menuanchor.h"
int main(){
 wchar_t temp[MAX_PATH]{},suffix[40]{}; GUID id{};
 assert(GetTempPathW(MAX_PATH,temp)&&SUCCEEDED(CoCreateGuid(&id))&&StringFromGUID2(id,suffix,40));
 settingsPath=std::wstring(temp)+suffix+L".ini";
 englishUI=true;prefs.switchMode=1;prefs.theme=14;prefs.powerLook=5;prefs.customTheme=true;prefs.placement[WUptime]=2;
 assert(settingsIO(true));englishUI=false;prefs={};
 prefs.switchMode=0;
 assert(settingsIO(false)&&prefs.switchMode==1&&englishUI&&prefs.theme==14&&powerDesign()==4&&prefs.customTheme&&prefs.placement[WUptime]==2);
 assert(!wcscmp(widgetNames[WUptime],L"System uptime"));
 englishUI=false;assert(!wcscmp(widgetNames[WUptime],L"Время работы системы"));
 assert(DeleteFileW(settingsPath.c_str()));
 for(int origin:{-1920,0,1920})for(int w:{354,442,531,708})for(int i=0;i<1920;i++){
  int a=origin+i,x=MenuAnchor::left(a,w,origin,origin+1920,6,true);
  assert(x>=origin+6&&x+w<=origin+1914);
  if(x>origin+6&&x+w<origin+1914)assert(x+w/2==a);
 }
 assert(MenuAnchor::top(38,263,38,1080,6,true)==44);
 assert(MenuAnchor::left(700,354,0,1920,6,false)==700);
 puts("PASS: EN/RU, settings persistence, power styles, 23040 widget menu positions");
}
