#include <cassert>
#include <cstdio>
#include "../../src/config.h"
#include "../../src/menuanchor.h"
int main(){
 wchar_t temp[MAX_PATH]{},suffix[40]{}; GUID id{};
 assert(GetTempPathW(MAX_PATH,temp)&&SUCCEEDED(CoCreateGuid(&id))&&StringFromGUID2(id,suffix,40));
 settingsPath=std::wstring(temp)+suffix+L".ini";
 assert(themeCount==24);
 for(int i=15;i<themeCount;i++){assert(!builtIn(i).light&&builtIn(i).accent!=builtIn(i).back);}
 englishUI=true;prefs.switchMode=1;prefs.theme=14;prefs.powerLook=5;prefs.customTheme=true;prefs.placement[WUptime]=2;
 prefs.mosaicGap=20;prefs.mosaicShare=65;prefs.mosaicMode=2;prefs.freeDrag=false;
 for(int i=1;i<WCount;i++){prefs.widgetStyle[i]=i%5;prefs.widgetColor[i]=i%7;prefs.widgetRound[i]=i%3;prefs.widgetSpace[i]=i%4;}
 assert(settingsIO(true));englishUI=false;prefs={};
 prefs.switchMode=0;
 assert(settingsIO(false)&&prefs.switchMode==1&&englishUI&&prefs.theme==14&&powerDesign()==4&&prefs.customTheme&&prefs.placement[WUptime]==2);
 assert(!wcscmp(widgetNames[WUptime],L"System uptime"));
 englishUI=false;assert(!wcscmp(widgetNames[WUptime],L"Время работы системы"));
 assert(prefs.mosaicGap==20&&prefs.mosaicShare==65&&prefs.mosaicMode==2&&!prefs.freeDrag);
 for(int i=1;i<WCount;i++)assert(prefs.widgetStyle[i]==i%5&&prefs.widgetColor[i]==i%7&&prefs.widgetRound[i]==i%3&&prefs.widgetSpace[i]==i%4);
 assert(!hasProfile(1)&&!settingsIO(false,-1,1)&&!settingsIO(true,-1,4));
 for(int i=1;i<=3;++i){
  prefs.skin=i;prefs.theme=i+4;prefs.placement[WNotes]=i;prefs.icon=32+8*i;
  assert(settingsIO(true,-1,i)&&hasProfile(i));
 }
 prefs.stock=true;prefs.switchMode=2;
 for(int i=1;i<=3;++i){
  assert(settingsIO(false,-1,i)&&prefs.skin==i&&prefs.theme==i+4&&prefs.icon==32+8*i);
  assert(prefs.stock&&prefs.switchMode==2&&!englishUI&&prefs.placement[WNotes]==i);
 }
 assert(WritePrivateProfileStringW(L"Appearance1",L"Icon",L"999",settingsPath.c_str()));
 assert(!settingsIO(false,-1,1)&&prefs.skin==3&&prefs.icon==56);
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
