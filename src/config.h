#pragma once
#include <windows.h>
#include <shlobj.h>
#include <string>
#include <algorithm>
#include "language.h"
enum WidgetId {WNone=0,WDesks=1,WClock=2,WQuick=3,WTray=4,WMusic=5,WApps=6,WLang=7,WStats=8,WPower=9,WPrefs=10,WAdd=11,WCalendar,WTodos,WNotes,WFocus,WStopwatch,WVolume,WBattery,WUTC,WDownloads,WFiles,WCalculator,WCountdown,WCPU,WRAM,WDisk,WNetwork,WDay,WTheme,WFind,WBlue,WAudio,WWifi,WUptime,WLocks,WCount};
inline constexpr LabelSet<36> widgetNames={{L"",L"Рабочие столы",L"Часы и дата",L"Система и звук",L"Системный трей",L"Музыка",L"Приложения",L"Раскладка",L"Процессор и память",L"Питание",L"Настройки ZoriDesk",L"Новый стол",L"Календарь",L"Задачи",L"Заметки",L"Фокус",L"Секундомер",L"Громкость",L"Батарея",L"Время UTC",L"Загрузки",L"Проводник",L"Калькулятор",L"Таймер",L"Процессор",L"Оперативная память",L"Системный диск",L"Скорость сети",L"Ход дня",L"Смена темы",L"Поиск",L"Bluetooth",L"Аудиоустройства",L"Wi-Fi",L"Время работы системы",L"Caps Lock и Num Lock"},{L"",L"Desktops",L"Clock and date",L"System and sound",L"System tray",L"Music",L"Applications",L"Keyboard layout",L"CPU and memory",L"Power",L"ZoriDesk Settings",L"New desktop",L"Calendar",L"Tasks",L"Notes",L"Focus",L"Stopwatch",L"Volume",L"Battery",L"UTC time",L"Downloads",L"File Explorer",L"Calculator",L"Timer",L"Processor",L"Memory",L"System drive",L"Network speed",L"Day progress",L"Switch theme",L"Search",L"Bluetooth",L"Audio devices",L"Wi-Fi",L"System uptime",L"Caps and Num Lock"}};
inline constexpr PCWSTR widgetGlyphs[]={L"",L"\uE7F4",L"\uE917",L"\uE9E9",L"\uE70E",L"\uE8D6",L"\uE80A",L"\uE765",L"\uE9D9",L"\uE7E8",L"\uE713",L"\uE710",L"\uE787",L"\uE73A",L"\uE70B",L"\uE7C1",L"\uE916",L"\uE995",L"\uE83F",L"\uE909",L"\uE896",L"\uE8B7",L"\uE8EF",L"\uE916",L"\uE9D9",L"\uE950",L"\uEDA2",L"\uE968",L"\uE706",L"\uE708",L"\uE721",L"\uE702",L"\uE7F5",L"\uE701",L"\uE916",L"\uE765"};
inline bool editingBars=false;
inline bool listed(int id){return id!=WPower&&id!=WCPU&&id!=WRAM;}
struct Preferences {
 int mode[WCount]{},widgetStyle[WCount]{},widgetColor[WCount]{},widgetSpace[WCount]{},widgetRound[WCount]{},widgetHover[WCount]{};
 int mosaicMode=0,mosaicShare=55,mosaicGap=12;
 bool freeDrag=true;
 int placement[WCount]={0,1,2,3,3,1,0,0,0};
 int order[WCount]={0,WDesks,WApps,WMusic,WClock,WStats,WLang,WTray,WQuick,WPower,WPrefs,WAdd,WCalendar,WTodos,WNotes,WFocus,WStopwatch,WVolume,WBattery,WUTC,WDownloads,WFiles,WCalculator,WCountdown,WCPU,WRAM,WDisk,WNetwork,WDay,WTheme,WFind,WBlue,WAudio,WWifi,WUptime,WLocks};
 int skin=0,powerLook=0,darkChoice=0,lightChoice=2;
 bool localDesktop=true,autoTile=false;
 int dockFinish=0,dockHover=0,dockMark=0,dockPreviews=1,switchMode=0;
 int theme=0,icon=48,panel=32,speed=100,dim=46;
 int dockGap=12,dockRadius=26,dockPadding=20;
 int style=0,margin=6,spacing=6,inset=6,radius=16,surface=0,panelEdge=0,frameLimit=0;
 bool tintedDock=false,accentClock=false,numbers=false,timeOnly=false;
 bool customTheme=false;
 bool animations=true,blur=true,fullscreen=true,indicators=true,windowCounts=true,clockDay=true,resident=true,stock=false;
};
inline Preferences prefs;
inline int top=32;
inline std::wstring settingsPath;
inline std::wstring dataFolder(){
#ifdef ZORIDESK_PORTABLE
 wchar_t path[32768]{};
 DWORD size=GetModuleFileNameW(nullptr,path,32768);
 if(!size||size>=32768)return {};
 std::wstring file(path,size);
 return file.substr(0,file.find_last_of(L"\\/"))+L"\\Data";
#else
 wchar_t path[MAX_PATH]{};
 if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,path)))return {};
 return std::wstring(path)+L"\\ZoriDesk";
#endif
}
struct Theme {PCWSTR name;unsigned panel,dash,back,field,ink,accent,card,chips,sub,sky;bool light;};
inline constexpr Theme themes[]={
 {L"GNOME",0x000000,0x39393b,0x242426,0x444447,0xffffff,0x3584e4,0x353535,0x464646,0xc2c2c2,0x3469ac,0},
 {L"Графит",0x14181d,0x303840,0x20252c,0x414c59,0xf4f8ff,0x4977a5,0x26292e,0x383c43,0xb9c1ca,0x48566b,0},
 {L"Светлая",0xf5f5f7,0xf6f6f8,0xe2e3e8,0xffffff,0x202127,0x2375d4,0xffffff,0xe8e7e6,0x5c5c5c,0x89b7ee,1},
 {L"Слива",0x211929,0x49374f,0x2c2333,0x58465f,0xfff6ff,0x9655be,0x372c40,0x4b3e57,0xdac4e2,0x77518e,0},
 {L"Catppuccin Mocha",0x11111b,0x313244,0x1e1e2e,0x45475a,0xcdd6f4,0xcba6f7,0x313244,0x45475a,0xbac2de,0xcba6f7,0},
 {L"Catppuccin Latte",0xdce0e8,0xe6e9ef,0xeff1f5,0xdce0e8,0x4c4f69,0x1e66f5,0xe6e9ef,0xccd0da,0x54576f,0x1e66f5,1},
 {L"Nord",0x2e3440,0x3b4252,0x2e3440,0x434c5e,0xeceff4,0x88c0d0,0x3b4252,0x4c566a,0xd8dee9,0x88c0d0,0},
 {L"Dracula",0x191a21,0x343746,0x282a36,0x44475a,0xf8f8f2,0x50fa7b,0x343746,0x44475a,0xd6acff,0x50fa7b,0},
 {L"Tokyo Night",0x0c0e14,0x24283b,0x1a1b26,0x292e42,0xc0caf5,0x7aa2f7,0x1f2335,0x292e42,0xa9b1d6,0x7aa2f7,0},
 {L"Gruvbox Dark",0x1d2021,0x3c3836,0x282828,0x504945,0xfbf1c7,0xfabd2f,0x32302f,0x504945,0xd5c4a1,0xfabd2f,0},
 {L"Rosé Pine Dawn",0xf2e9e1,0xfffaf3,0xfaf4ed,0xf2e9e1,0x464261,0xb4637a,0xfffaf3,0xf2e9e1,0x645f7c,0xd7827e,1},
 {L"Solarized Light",0xeee8d5,0xfdf6e3,0xeee8d5,0xfdf6e3,0x073642,0xcb4b16,0xfdf6e3,0xeee8d5,0x526870,0xcb4b16,1},
 {L"Aurora",0x0e1724,0x152a36,0x101d2b,0x263e50,0xeafffb,0x5aebc0,0x1b3141,0x2a4859,0xa1c5d3,0x226e70,0},
 {L"Apricot",0xffecd9,0xfff8ee,0xfff4e7,0xffe5ce,0x432b30,0xba442a,0xfffdf9,0xf2e1d9,0x785750,0xf3aa7b,1},
 {L"Orbit",0x100f1d,0x27213d,0x19172b,0x332d4a,0xf6f1ff,0xff9bcb,0x28253f,0x413856,0xc4b6d8,0x725ca8,0},
 {L"Pitch Black",0x000000,0x111113,0x070709,0x212124,0xf8f8fa,0xdedee5,0x141416,0x28282d,0xb5b5bc,0x414147,0},
 {L"Violet Haze",0x100f16,0x211e2c,0x15141c,0x353142,0xf6f1ff,0xb49aff,0x24212f,0x39314c,0xcac0dc,0x594a88,0},
 {L"Night Swim",0x04121f,0x10253b,0x081b2e,0x203955,0xe5f5ff,0x54d3ff,0x102b44,0x214762,0xaecae3,0x126599,0},
 {L"Ember",0x170e0c,0x30201b,0x211513,0x47312b,0xffeee6,0xff925c,0x32221d,0x4a3027,0xe1bdae,0x91482d,0},
 {L"Matcha",0x0d140f,0x233326,0x141e17,0x324636,0xecf8ea,0xa5df8b,0x202e23,0x304332,0xb5ccb8,0x406849,0},
 {L"Cherry Noir",0x170b14,0x361929,0x21111c,0x492238,0xffedf5,0xff759f,0x301b28,0x482536,0xdeb6c8,0x943858,0},
 {L"Amethyst Mint",0x110e20,0x2b2240,0x1b162c,0x3c3057,0xf3eeff,0x79f2d0,0x2a233e,0x41335a,0xcabce2,0x624b96,0},
 {L"Black Gold",0x100f0c,0x2b261c,0x181711,0x40392a,0xfff6df,0xeac364,0x26231a,0x383222,0xd3c5a5,0x7d6231,0},
 {L"Glacier",0x0b1216,0x1d2b31,0x121c21,0x314047,0xedfbff,0xaddaef,0x202d33,0x34454d,0xb7cdd4,0x456470,0},
 {L"Уголь",0x181818,0x272727,0x1d1d1d,0x353535,0xf5f5f5,0xd1d1d1,0x292929,0x393939,0xbfbfbf,0x484848,0},
 {L"Сланец",0x202328,0x30343a,0x25282d,0x383e45,0xf3f5f7,0xb1c3d6,0x30343a,0x3e444b,0xc0c7d0,0x525b65,0},
 {L"Фарфор",0xffffff,0xf9fafb,0xeff1f4,0xffffff,0x20242a,0x465b73,0xffffff,0xe7ebef,0x515b67,0xc5cfd9,1},
 {L"Бумага",0xfaf8f3,0xfffcf6,0xf2eee6,0xfffdf9,0x292622,0x65594b,0xfffdf9,0xece7de,0x60594f,0xd7cfc2,1},
};
inline constexpr int themeCount=int(ARRAYSIZE(themes));
inline float skinRadius(float r){
 if(r<3)return r;
 if(prefs.skin==2)return std::min(r,5.f);
 if(prefs.skin==3)return std::min(r,10.f);
 if(prefs.skin==4)return std::min(r,2.f);
 return r;
}
inline int powerDesign(){
 return prefs.powerLook?prefs.powerLook-1:prefs.skin==5?5:prefs.skin==2||prefs.skin==4?2:prefs.skin==3?1:0;
}
#include "customtheme.h"
inline Theme builtIn(int index,bool english=englishUI){
 auto t=themes[std::clamp(index,0,themeCount-1)];
 if(english&&index>=24&&index<=27){
  constexpr PCWSTR names[]={L"Coal",L"Slate",L"Porcelain",L"Paper"};
  t.name=names[index-24];
 }
 if(english&&index>=1&&index<=3){
  constexpr PCWSTR names[]={L"GNOME",L"Graphite",L"Light",L"Plum"};
  t.name=names[index];
 }
 return t;
}
inline unsigned widgetTone(int i,unsigned accent){
 constexpr unsigned colors[]={0,0x9284fc,0x49b8ff,0x42d6ac,0xf5c05a,0xff8676,0xf57bb7};
 return i>0&&i<7?colors[i]:accent;
}
inline Theme palette(){auto t=builtIn(prefs.theme);return prefs.customTheme?CustomTheme::apply(t):t;}
inline bool lightTheme(){return palette().light;}
inline unsigned accentInk(unsigned rgb){return 299*(rgb>>16)+587*((rgb>>8)&255)+114*(rgb&255)>147000?0x15151a:0xffffff;}
inline int stripMargin(){return prefs.style?prefs.margin:0;}
inline unsigned stripColor(){
 auto t=palette();
 if(prefs.surface==0)return t.panel;
 if(prefs.surface==1)return t.card;
 auto channel=[&](int shift){return (((t.card>>shift)&255)*4+((t.accent>>shift)&255))/5;};
 return (channel(16)<<16)|(channel(8)<<8)|channel(0);
}
inline constexpr LabelSet<6> shellNames={{L"Свой стиль",L"GNOME",L"Компакт",L"Острова",L"Контур",L"Orbit"},{L"Custom",L"GNOME",L"Compact",L"Islands",L"Outline",L"Orbit"}};
struct Geometry{int panel,style,margin,spacing,radius,surface,icon,gap,corner,padding;bool tint,numbers,clock;};
inline constexpr Geometry profiles[]={
 {32,1,6,6,16,1,40,12,26,20,false,false,false},
 {32,0,0,6,16,0,48,12,26,20,false,false,false},
 {28,0,0,3,4,1,32,0,2,12,true,true,false},
 {36,2,9,9,20,2,48,24,26,28,true,false,true},
 {32,3,6,6,0,0,40,12,2,20,true,true,true},
 {36,2,6,3,16,2,40,12,14,20,true,false,true}
};
inline void defaultsFor(Preferences& p,int idx){
 auto g=profiles[idx];p.panel=g.panel;p.style=g.style;p.margin=g.margin;p.spacing=g.spacing;
 p.radius=g.radius;p.surface=g.surface;p.icon=g.icon;p.dockGap=g.gap;p.dockRadius=g.corner;
 p.dockFinish=idx==5?2:0;p.dockMark=idx==5?1:0;p.inset=idx==5?9:6;
 p.dockPadding=g.padding;p.tintedDock=g.tint;p.numbers=g.numbers;p.accentClock=g.clock;
}
inline std::wstring profileKey(int slot){return L"Appearance"+std::to_wstring(slot);}
inline bool hasProfile(int slot){
 return slot>=1&&slot<=3&&GetPrivateProfileIntW(profileKey(slot).c_str(),L"Version",0,settingsPath.c_str())==1;
}
inline bool settingsIO(bool save,int switchTo=-1,int slot=0){
 if(slot&&(slot<1||slot>3||switchTo!=-1||(!save&&!hasProfile(slot))))return false;
 Preferences snapshot=prefs;
 const auto key=profileKey(slot);
 std::wstring packed;
 bool ok=true;
 std::wstring section=L"Shell";
 auto field=[&](PCWSTR k,int v,int lo,int hi,int step=1){
  if(slot){
   if(save){
    packed+=k;packed+=L'=';packed+=std::to_wstring(v);packed+=L'\0';return v;
   }
   int n=int(GetPrivateProfileIntW(key.c_str(),k,-1,settingsPath.c_str()));
   if(n<lo||n>hi||(n-lo)%step){ok=false;return v;}
   return n;
  }
  if(save){if(!WritePrivateProfileStringW(section.c_str(),k,std::to_wstring(v).c_str(),settingsPath.c_str()))ok=false;return v;}
  int n=int(GetPrivateProfileIntW(section.c_str(),k,v,settingsPath.c_str()));
  return n<lo||n>hi||(n-lo)%step?v:n;
 };
 auto& p=slot?snapshot:prefs;
 p.skin=switchTo>=0?switchTo:field(L"ShellDesign",p.skin,0,5);
 if(!save&&(switchTo>=0||p.skin!=0))defaultsFor(p,p.skin);
 auto shape=[&](PCWSTR k,int v,int lo,int hi,int step=1){
  if(p.skin)section=L"Layout"+std::to_wstring(p.skin);
  int n=field(k,v,lo,hi,step);
  section=L"Shell";return n;
 };
 if(!slot)englishUI=field(L"English",englishUI,0,1)!=0;
 p.customTheme=field(L"CustomTheme",p.customTheme,0,1)!=0;
 p.powerLook=field(L"PowerDesign",p.powerLook,0,6);
 p.darkChoice=field(L"DarkChoice",p.darkChoice,0,themeCount-1);p.lightChoice=field(L"LightChoice",p.lightChoice,0,themeCount-1);
 p.theme=field(L"Theme",p.theme,0,themeCount-1);p.icon=shape(L"Icon",p.icon,32,64,8);
 p.panel=shape(L"Panel",p.panel,28,40,4);p.speed=field(L"Speed",p.speed,75,150,25);
 p.dim=field(L"Dim",p.dim,25,75);p.animations=field(L"Animations",p.animations,0,1)!=0;
 p.blur=field(L"Blur",p.blur,0,1)!=0;p.fullscreen=field(L"Fullscreen",p.fullscreen,0,1)!=0;
 p.dockPreviews=field(L"DockPreviews",p.dockPreviews,0,2);
 p.windowCounts=field(L"WindowCounts",p.windowCounts,0,1)!=0;
 p.indicators=field(L"Indicators",p.indicators,0,1)!=0;p.clockDay=field(L"ClockDay",p.clockDay,0,1)!=0;
 p.dockFinish=shape(L"DockFinish",p.dockFinish,0,6);
 p.dockHover=shape(L"DockHover",p.dockHover,0,3);
 p.dockMark=shape(L"DockMark",p.dockMark,0,4);
 p.dockGap=shape(L"DockGap",p.dockGap,0,24,6);
 p.dockRadius=shape(L"DockRadius",p.dockRadius,2,26,6);
 p.dockPadding=shape(L"DockPadding",p.dockPadding,12,28,4);
 p.style=shape(L"PanelStyle",p.style,0,3);
 p.margin=shape(L"PanelMargin",p.margin,0,12,3);
 p.spacing=shape(L"PanelSpacing",p.spacing,0,12,3);
 p.inset=shape(L"PanelInset",p.inset,0,12,3);
 p.radius=shape(L"PanelRadius",p.radius,0,20,4);
 if(!slot||save||GetPrivateProfileIntW(key.c_str(),L"PanelEdge",-1,settingsPath.c_str())!=-1)
  p.panelEdge=shape(L"PanelEdge",p.panelEdge,0,4);
 else p.panelEdge=0;
 p.surface=shape(L"PanelSurface",p.surface,0,2);
 p.tintedDock=shape(L"TintedDock",p.tintedDock,0,1)!=0;
 p.accentClock=shape(L"AccentClock",p.accentClock,0,1)!=0;
 p.numbers=shape(L"DeskNumbers",p.numbers,0,1)!=0;
 p.timeOnly=field(L"ClockTimeOnly",p.timeOnly,0,1)!=0;
 if(!slot){
  p.mosaicMode=field(L"MosaicMode",p.mosaicMode,0,2);
  p.mosaicShare=field(L"MosaicShare",p.mosaicShare,40,70,5);
  p.mosaicGap=field(L"MosaicGap",p.mosaicGap,0,24,4);
  p.freeDrag=field(L"MosaicFreeDrag",p.freeDrag,0,1)!=0;
 }
 if(!slot)p.autoTile=field(L"AutoTile",p.autoTile,0,1)!=0;
 if(!slot)p.localDesktop=field(L"LocalDesktop",p.localDesktop,0,1)!=0;
 if(!slot)p.switchMode=field(L"SwitchMode",p.switchMode,0,2);
 p.frameLimit=field(L"FrameLimit",p.frameLimit,0,3);
 p.resident=field(L"DesktopDock",p.resident,0,1)!=0;
 if(!slot)p.stock=field(L"ShowWindowsTaskbar",p.stock,0,1)!=0;
 bool seen[WCount]={},valid=true;
 for(int i=1;i<WCount;i++){
  // One optional value per widget keeps older profile slots readable.
  auto keyName=L"Decor"+std::to_wstring(i);
  if(!slot||save||GetPrivateProfileIntW(key.c_str(),keyName.c_str(),-1,settingsPath.c_str())!=-1){
   int v=field(keyName.c_str(),p.widgetStyle[i]+5*(p.widgetColor[i]+7*(p.widgetSpace[i]+4*(p.widgetRound[i]+3*p.widgetHover[i]))),0,2099);
   p.widgetStyle[i]=v%5;p.widgetColor[i]=v/5%7;p.widgetSpace[i]=v/35%4;p.widgetRound[i]=v/140%3;p.widgetHover[i]=v/420;
  }
  p.mode[i]=field((L"Mode"+std::to_wstring(i)).c_str(),p.mode[i],0,2);
  p.placement[i]=field((L"Widget"+std::to_wstring(i)).c_str(),p.placement[i],0,3);
  auto& j=p.order[i];j=field((L"Order"+std::to_wstring(i)).c_str(),j,1,WCount-1);
  if(seen[j])valid=false;seen[j]=true;
 }
 if(slot&&!valid)return false;
 if(!valid)std::copy_n(Preferences{}.order,WCount,p.order);
 if(p.placement[WCPU]||p.placement[WRAM]){if(!p.placement[WStats])p.placement[WStats]=std::max(p.placement[WCPU],p.placement[WRAM]);p.mode[WStats]=1;}
 if(p.placement[WPower]&&!p.placement[WQuick])p.placement[WQuick]=p.placement[WPower];
 p.placement[WPower]=p.placement[WCPU]=p.placement[WRAM]=0;
 if(slot&&save){
  packed+=L"Version=1";packed+=L'\0';
  return WritePrivateProfileSectionW(key.c_str(),packed.c_str(),settingsPath.c_str())!=FALSE;
 }
 if(slot&&ok)prefs=snapshot;
 return ok;
}
void applyPreferences();
