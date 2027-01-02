#include <cassert>
#include <cmath>
#include <vector>
#include <cstdio>
#include "../../src/config.h"
#include "../../src/menuanchor.h"
namespace SearchCheck {
using std::wstring;
int hover=0;
void redraw(){}
bool listed(int){return false;}
#include "../../src/prefsearch.h"
void verify(){
 for(bool en:{false,true}){
  englishUI=en;
  for(int i=24;i<themeCount;i++)for(bool nameInEnglish:{false,true}){
   searchTerm=builtIn(i,nameInEnglish).name;
   findSettings();
   bool found=false;
   for(int index:matches)if(indexItems[index].page==3&&indexItems[index].row==1)found=true;
   assert(found&&matchesTheme(i,searchTerm));
  }
 }
 englishUI=false;
}
}
#include "../../src/widgetmotion.h"
void verifyMotion(){
 WidgetMotion fast,slow;
 assert(!fast.tick(0,0,140));
 assert(fast.tick(1,100,140)&&slow.tick(1,100,140));
 for(unsigned i=101;i<170;i++)assert(fast.tick(1,i,140));
 assert(fast.tick(1,170,140)&&slow.tick(1,170,140));
 assert(fast.value==slow.value&&fast.value>0&&fast.value<1);
 float before=fast.value;
 assert(fast.tick(0,170,112)&&before==fast.value);
 assert(fast.tick(0,195,112)&&fast.value<before);
 assert(!fast.tick(0,282,112)&&fast.value==0);
 assert(!slow.tick(1,240,140)&&slow.value==1);
 assert(!slow.tick(0,241,0)&&slow.value==0);
 assert(!slow.tick(0,10000,140));
}
int main(){
 verifyMotion();SearchCheck::verify();
 wchar_t temp[MAX_PATH]{},suffix[40]{}; GUID id{};
 assert(GetTempPathW(MAX_PATH,temp)&&SUCCEEDED(CoCreateGuid(&id))&&StringFromGUID2(id,suffix,40));
 settingsPath=std::wstring(temp)+suffix+L".ini";
 assert(themeCount==28);
 for(int i=15;i<themeCount;i++){assert(builtIn(i).light==(i>=26)&&builtIn(i).accent!=builtIn(i).back);}
 auto lum=[](unsigned c){
  auto channel=[](unsigned v){double s=(v&255)/255.;return s<=.04045?s/12.92:std::pow((s+.055)/1.055,2.4);};
  return .2126*channel(c>>16)+.7152*channel(c>>8)+.0722*channel(c);
 };
 auto readable=[&](unsigned a,unsigned b){double x=lum(a)+.05,y=lum(b)+.05;return x/y>=4.5||y/x>=4.5;};
 for(int i=24;i<themeCount;i++){
  auto t=builtIn(i);
  for(unsigned bg:{t.card,t.chips,t.back,t.panel,t.dash})assert(readable(t.ink,bg)&&readable(t.sub,bg));
  assert(readable(accentInk(t.accent),t.accent));
  prefs.theme=i;prefs.windowCounts=false;prefs.dockFinish=6;prefs.dockHover=3;
  assert(settingsIO(true));prefs={};
  assert(settingsIO(false)&&prefs.theme==i&&!prefs.windowCounts&&prefs.dockFinish==6&&prefs.dockHover==3);
 }
 englishUI=true;prefs.switchMode=1;prefs.theme=14;prefs.powerLook=5;prefs.customTheme=true;prefs.placement[WUptime]=2;
 prefs.mosaicGap=20;prefs.mosaicShare=65;prefs.mosaicMode=2;prefs.freeDrag=false;
 for(int i=1;i<WCount;i++){prefs.widgetStyle[i]=i%5;prefs.widgetColor[i]=i%7;prefs.widgetRound[i]=i%3;prefs.widgetSpace[i]=i%4;prefs.widgetHover[i]=(i+2)%5;}
 assert(settingsIO(true));englishUI=false;prefs={};
 prefs.switchMode=0;
 assert(settingsIO(false)&&prefs.switchMode==1&&englishUI&&prefs.theme==14&&powerDesign()==4&&prefs.customTheme&&prefs.placement[WUptime]==2);
 assert(!wcscmp(widgetNames[WUptime],L"System uptime"));
 englishUI=false;assert(!wcscmp(widgetNames[WUptime],L"Время работы системы"));
 assert(prefs.mosaicGap==20&&prefs.mosaicShare==65&&prefs.mosaicMode==2&&!prefs.freeDrag);
 for(int i=1;i<WCount;i++)assert(prefs.widgetStyle[i]==i%5&&prefs.widgetColor[i]==i%7&&prefs.widgetRound[i]==i%3&&prefs.widgetSpace[i]==i%4&&prefs.widgetHover[i]==(i+2)%5);
 assert(!hasProfile(1)&&!settingsIO(false,-1,1)&&!settingsIO(true,-1,4));
 for(int i=1;i<=3;++i){
  prefs.panelEdge=i+1;prefs.skin=i;prefs.theme=i+4;prefs.placement[WNotes]=i;prefs.icon=32+8*i;
  assert(settingsIO(true,-1,i)&&hasProfile(i));
 }
 prefs.stock=true;prefs.switchMode=2;
 for(int i=1;i<=3;++i){
  assert(settingsIO(false,-1,i)&&prefs.skin==i&&prefs.theme==i+4&&prefs.icon==32+8*i);
  assert(prefs.panelEdge==i+1&&prefs.widgetHover[WStats]==(WStats+2)%5);
  assert(prefs.stock&&prefs.switchMode==2&&!englishUI&&prefs.placement[WNotes]==i);
 }
 assert(WritePrivateProfileStringW(L"Appearance3",L"PanelEdge",nullptr,settingsPath.c_str()));
 assert(WritePrivateProfileStringW(L"Appearance3",L"Decor1",L"419",settingsPath.c_str()));
 assert(settingsIO(false,-1,3)&&prefs.panelEdge==0&&prefs.widgetHover[1]==0&&prefs.widgetRound[1]==2);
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
