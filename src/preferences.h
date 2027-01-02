#pragma once
#include <windowsx.h>
#include <dwmapi.h>
#include <vector>
#include "startup.h"
#include <algorithm>

inline HWND prefWindow=nullptr;
namespace ZoriDeskPreferences {
constexpr wchar_t cls[]=L"ZoriDeskPreferences";
constexpr int rail=228,W=620+rail,H=572;
inline bool filled[3]{};
inline void refreshSlots(){for(int i=0;i<3;i++)filled[i]=hasProfile(i+1);}
inline Canvas cv;
inline float scale=1,ox=0,oy=0;
inline float railPos=0,railFrom=0;
inline ULONGLONG railStart=0;
inline int tab=0,focus=0,hover=-1,pressed=-1;
inline bool keyboard=false,tracking=false;
inline auto startup=ZoriStartup::State::Off;
enum Field {Detail,DetailOption,SearchSettings,SearchResult,TileMode,SavedLook,SwitchMode,Language,CssEdit,CssApply,CssOff,Autostart,Pages,Theme,Icon,Shade,Blur,Animation,Speed,Height,Indicators,Date,Full,Stock,Widget,EnabledOnly,Style,Margin,Inset,Spacing,Radius,PanelEdge,Surface,AccentClock,Numbers,TimeOnly,ShowDock,DockGap,DockRadius,DockPadding,FrameLimit,TintDock,Skin,PowerLook,PreviewPower,DockFinish,DockMark,DockHover,AppIcon,PreviewMode,Reset};
struct Target {Box r;Field field;int choice,row;};
inline std::vector<Target> targets;
inline constexpr Field rows[7][14]={{Pages,Theme,Icon,Shade,Blur,Animation,Speed,Autostart,Language,Reset},{Pages,Height,TimeOnly,Date,Full,Stock,FrameLimit,SwitchMode,Reset},{Pages,Widget,Widget,Widget,Widget,Widget,Widget,Widget,Widget,Widget,Widget,Widget,EnabledOnly,Reset},{Pages,Theme,CssEdit,CssApply,CssOff,Reset},
 {Pages,Style,Surface,Margin,Inset,Spacing,Radius,AccentClock,Numbers,PanelEdge,Reset},
 {Pages,DockFinish,ShowDock,Icon,DockGap,DockRadius,DockPadding,TintDock,Indicators,DockMark,DockHover,AppIcon,PreviewMode,Reset},
 {Pages,Skin,PowerLook,PreviewPower,SavedLook,SavedLook,SavedLook,Reset}};
inline int count(){return tab==0?10:tab==1?9:tab==2?14:tab==3?6:tab==6?8:tab==5?14:tab==4?11:10;}
struct Palette {unsigned bg,card,chips,fg,sub,accent,sky;};
inline Palette colors(){auto t=palette();return {t.back,t.card,t.chips,t.ink,t.sub,t.accent,t.sky};}
inline void title(HWND h){
 BOOL dark=!lightTheme();DwmSetWindowAttribute(h,20,&dark,sizeof dark);
 unsigned c=colors().bg;COLORREF rgb=RGB(c>>16,(c>>8)&255,c&255);
 DwmSetWindowAttribute(h,35,&rgb,sizeof rgb);
}
inline void redraw(){if(prefWindow)InvalidateRect(prefWindow,nullptr,FALSE);}
inline bool* toggle(Field f){
 switch(f){
 case Blur:return &prefs.blur;case Animation:return &prefs.animations;
 case Date:return &prefs.clockDay;
 case AccentClock:return &prefs.accentClock;case Numbers:return &prefs.numbers;
 case TintDock:return &prefs.tintedDock;case ShowDock:return &prefs.resident;case TimeOnly:return &prefs.timeOnly;
 case Full:return &prefs.fullscreen;case Stock:return &prefs.stock;default:return nullptr;
 }
}
inline int widgetOffset=0,matchCount=0,widgetIds[WCount]{};
inline bool filtering=false,scrolling=false,enabledOnly=false;
inline int listedCount=0;
inline int thumbOffset=0;
inline wstring widgetQuery;
inline int lastOffset(){return max(0,matchCount-11);}
inline int widgetRow(int row){
 int n=row-1+widgetOffset;
 return n>=0&&n<matchCount?widgetIds[n]:0;
}
inline void filterWidgets(bool preserveRow=false){
 matchCount=listedCount=0;
 for(int id=1;id<WCount;id++){
  if(!listed(id))continue;
  ++listedCount;
  if(enabledOnly&&!prefs.placement[id])continue;
  PCWSTR alias=id==WUptime?L"uptime":id==WLocks?L"caps num":id==WStats?ZL(L"cpu ram память процессор",L"cpu ram memory processor"):id==WMusic?ZL(L"media музыка плеер",L"media music player"):id==WWifi?ZL(L"wifi вайфай сеть",L"wifi wireless network"):id==WVolume?ZL(L"звук громкость",L"sound volume"):id==WCountdown?ZL(L"timer обратный отсчёт",L"timer countdown"):L"";
  auto matches=[](PCWSTR s){return FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,FIND_FROMSTART|NORM_IGNORECASE,s,-1,widgetQuery.c_str(),-1,nullptr,nullptr,nullptr,0)>=0;};
  if(widgetQuery.empty()||matches(widgetNames[id])||(*alias&&matches(alias)))widgetIds[matchCount++]=id;
 }
 // A row can disappear when disabled. Keep its successor at the same
 // keyboard position, moving back only when the last page gets shorter.
 int selected=preserveRow?widgetOffset+focus-1:0;
 widgetOffset=preserveRow?min(widgetOffset,lastOffset()):0;
 focus=matchCount?clamp(selected,0,matchCount-1)-widgetOffset+1:12;
 hover=-1;redraw();
}
inline float thumbSize(){return matchCount>11?411.f*11/matchCount:411.f;}
inline float thumbY(){return 105.f+(411.f-thumbSize())*widgetOffset/max(1,lastOffset());}
inline void editWidget(int choice);
#include "prefsearch.h"
#include "detailstate.h"
inline void change(Field f,int n){
 if(f==Detail){detail=n;beginSection();keyboard=false;focus=0;hover=-1;redraw();return;}
 if(f==DetailOption){option(n);return;}
 if(f==SearchSettings){detail=0;filtering=false;searching=true;keyboard=false;findSettings();return;}
 if(f==SearchResult){
  if(n<0||n>=int(matches.size()))return;
  auto item=indexItems[matches[n]];auto term=searchTerm;
  change(Pages,item.page);focus=item.row;keyboard=true;
  if(item.page==2&&!term.empty()){
   widgetQuery=term;filterWidgets();
   if(!matchCount){widgetQuery.clear();filterWidgets();}
  }
  if(item.page==1&&!item.row)detail=-1;
  if(item.page==3&&item.row==1&&!term.empty()){
   for(int i=0;i<themeCount;i++)if(matchesTheme(i,term)){themeJump=i;break;}
  }
  redraw();return;
 }
 if(f==SavedLook){
  if(n<1||n>3)return;
  RECT r{};GetWindowRect(prefWindow,&r);POINT pt{r.left+32,r.bottom-208};
  bool exists=hasProfile(n);
  std::wstring label=std::wstring(ZL(L"Профиль ",L"Profile "))+std::to_wstring(n);
  int action=exists?panelMenu(prefWindow,{{1,ZL(L"Применить",L"Apply")},{2,ZL(L"Заменить текущим видом…",L"Replace with current look…")}},pt,label.c_str(),ZL(L"Оформление, панели и виджеты",L"Appearance, panels and widgets")):2;
  if(action==2){
   if(panelMenu(prefWindow,{{1,ZL(L"Отмена",L"Cancel")},{2,exists?ZL(L"Заменить",L"Replace"):ZL(L"Сохранить",L"Save")}},pt,label.c_str(),exists?ZL(L"Заменить сохранённое оформление?",L"Replace the saved appearance?"):ZL(L"Сохранить оформление и виджеты?",L"Save appearance and widgets?"))!=2)return;
  }else if(action!=1)return;
  auto before=prefs;
  bool ok=settingsIO(action==2,-1,n);
  if(ok&&action==1){
   if(prefs.customTheme&&!CustomTheme::reload()){prefs=before;ok=false;}
   else{editingBars=false;title(prefWindow);applyPreferences();}
  }
  if(!ok)panelMenu(prefWindow,{{1,L"OK"}},pt,label.c_str(),ZL(L"Проверьте settings.ini и theme.css",L"Check settings.ini and theme.css"));
  refreshSlots();redraw();return;
 }
 if(f==TileMode){prefs.autoTile=!prefs.autoTile;applyPreferences();redraw();return;}
 if(f==SwitchMode){
  RECT r{};GetWindowRect(prefWindow,&r);
  POINT pt{r.left+32,r.bottom-212};
  auto choice=panelMenu(prefWindow,{{1,ZL(L"На мониторе под курсором",L"Display under the pointer")},{2,ZL(L"На всех мониторах",L"All displays")},{3,ZL(L"Системный Alt + Tab",L"Windows Alt + Tab")}},pt,L"Alt + Tab",ZL(L"Какие окна показывать",L"Choose which windows to show"));
  if(choice>=1&&choice<=3){
   prefs.switchMode=choice-1;applyPreferences();redraw();
  }
  return;
 }
 if(f==EnabledOnly){
  enabledOnly=n<0?!enabledOnly:n!=0;
  filtering=false;filterWidgets();focus=12;return;
 }
 if(f==Language){
  englishUI=!englishUI;formats.clear();widgetQuery.clear();filterWidgets();focus=8;
  SetWindowTextW(prefWindow,ZL(L"Настройки ZoriDesk",L"ZoriDesk Settings"));
  registerTray();applyPreferences();redraw();return;
 }
 if(f==CssEdit||f==CssApply||f==CssOff){
  bool ok=true;
  if(f==CssEdit)ok=CustomTheme::open(prefWindow);
  else{
   if(f==CssApply)ok=CustomTheme::ensure()&&CustomTheme::reload();
   prefs.customTheme=f==CssApply&&ok;
   title(prefWindow);applyPreferences();redraw();
  }
  if(!ok){
   POINT p{};GetCursorPos(&p);
   panelMenu(prefWindow,{{1,L"OK"}},p,ZL(L"Ошибка theme.css",L"theme.css error"),
    f==CssEdit?ZL(L"Проверьте доступ к файлу",L"Check file permissions"):
    ZL(L"Проверьте :root и цвета #RGB или #RRGGBB",L"Check :root and #RGB or #RRGGBB colors"));
  }
  return;
 }
 if(f==Autostart){
  using State=ZoriStartup::State;
  auto before=ZoriStartup::status();
  bool enable=n<0?before!=State::Current:n!=0;
  POINT pt{};GetCursorPos(&pt);
  if(before==State::Previous){
   int choice=panelMenu(prefWindow,{{1,ZL(L"Отмена",L"Cancel")},{2,ZL(L"Запускать эту версию",L"Use this version")},{3,ZL(L"Отключить автозапуск",L"Disable startup")}},pt,ZL(L"Уже выбрана другая версия",L"Another version is selected"),ZL(L"Изменить ярлык ZoriDesk при входе в Windows?",L"Update the ZoriDesk startup shortcut?"));
   if(choice!=2&&choice!=3){startup=before;redraw();return;}
   enable=choice==2;
  }
  if(before==State::Conflict)
   panelMenu(prefWindow,{{1,ZL(L"Понятно",L"OK")}},pt,ZL(L"Не удалось изменить автозапуск",L"Could not update startup"),ZL(L"Проверьте доступ и ярлык ZoriDesk.lnk в shell:startup",L"Check permissions and ZoriDesk.lnk in shell:startup"));
  else if(!ZoriStartup::update(ZoriStartup::path(),ZoriStartup::executable(),before,enable))
   panelMenu(prefWindow,{{1,ZL(L"Понятно",L"OK")}},pt,ZL(L"Не удалось изменить автозапуск",L"Could not update startup"),ZL(L"Проверьте права на папку автозагрузки",L"Check startup folder permissions"));
  startup=ZoriStartup::status();redraw();return;
 }
 if(f==PreviewMode){
  RECT r{};GetWindowRect(prefWindow,&r);POINT pt{r.left+(r.right-r.left)/2,r.bottom-168};
  int value=panelMenu(prefWindow,{{1,ZL(L"Не показывать",L"Off")},{2,ZL(L"Только несколько окон",L"Multiple windows only")},{3,ZL(L"Даже одно окно",L"Even a single window")}},pt,ZL(L"Миниатюры окон",L"Window previews"),ZL(L"При наведении на значок дока",L"When hovering over a dock icon"));
  if(value>=1&&value<=3){
   prefs.dockPreviews=value-1;Resident::DockPreview::dismiss();schedulePrefs();redraw();
  }
  return;
 }
 if(f==AppIcon){
  Launcher::choose(prefWindow,Resident::c);cv.images.erase(L"@launcher");
  if(Resident::wnd)InvalidateRect(Resident::wnd,nullptr,FALSE);
  redraw();return;
 }
 if(f==Widget){editWidget(n);return;}
 if(f==PreviewPower){post(PowerPage);return;}
 if(f==Skin){
  if(n==prefs.skin)return;
  if(!settingsIO(true)){MessageBoxW(prefWindow,ZL(L"Не удалось сохранить текущий стиль.",L"Could not save current style."),L"ZoriDesk",MB_ICONWARNING);return;}
  auto before=prefs;settingsIO(false,n);
  if(n==5){
   prefs.icon=before.icon;prefs.dockFinish=before.dockFinish;prefs.dockMark=before.dockMark;prefs.dockHover=before.dockHover;
   prefs.dockGap=before.dockGap;prefs.dockRadius=before.dockRadius;
   prefs.dockPadding=before.dockPadding;prefs.tintedDock=before.tintedDock;
  }
  applyPreferences();redraw();return;
 }
 if(f==Pages){detail=0;beginSection();tileJump=false;themeJump=-1;searching=false;searchTerm.clear();filtering=false;scrolling=false;enabledOnly=false;widgetQuery.clear();if(n==2)filterWidgets();
  BOOL allow=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&allow,0);
  if(prefWindow&&IsWindowVisible(prefWindow)&&prefs.animations&&allow&&n!=tab&&SetTimer(prefWindow,9,15,nullptr)){
   railFrom=railPos;railStart=GetTickCount64();
  }else{railStart=0;railPos=float(n);}
  tab=n;focus=0;hover=-1;redraw();return;}
 if(f==Reset){
  RECT rc{};GetWindowRect(prefWindow,&rc);POINT pt{(rc.left+rc.right)/2-170,(rc.top+rc.bottom)/2-65};
  if(panelMenu(prefWindow,{{1,ZL(L"Отмена",L"Cancel")},{2,ZL(L"Сбросить настройки панели и оформления",L"Reset panel and appearance")}},pt,ZL(L"Вернуть исходный вид?",L"Restore defaults?"),ZL(L"Закреплённые приложения сохранятся",L"Your pinned apps will be kept"))!=2)return;
  prefs=Preferences{};
  if(tab==2){enabledOnly=false;widgetQuery.clear();filterWidgets();}
 }else if(auto flag=toggle(f)){*flag=n<0?!*flag:n!=0;}
 else switch(f){
 case Theme:prefs.theme=n;prefs.customTheme=false;break;
 case PowerLook:prefs.powerLook=n;break;
 case Icon:prefs.icon=n;break;
 case Shade:
  if(prefs.dim==n)return;
  prefs.dim=n;schedulePrefs();redraw();
  if(opened)InvalidateRect(ov,nullptr,FALSE);
  return;
 case Speed:prefs.speed=n;break;
 case Height:prefs.panel=n;break;
 case Style:prefs.style=n;break;
 case PanelEdge:prefs.panelEdge=n;break;
 case Surface:prefs.surface=n;break;
 case Margin:prefs.margin=n;break;
 case Inset:prefs.inset=n;break;
 case Spacing:prefs.spacing=n;break;
 case Radius:prefs.radius=n;break;
 case DockGap:prefs.dockGap=n;break;
 case DockRadius:prefs.dockRadius=n;break;
 case DockPadding:prefs.dockPadding=n;break;
 case Indicators:prefs.indicators=n!=0;prefs.windowCounts=n==2;break;
 case DockHover:prefs.dockHover=n;break;
 case DockFinish:prefs.dockFinish=n;break;
 case DockMark:prefs.dockMark=n;break;
 case FrameLimit:prefs.frameLimit=n;break;
 default:return;
 }
 if(f==Reset||f==Theme)title(prefWindow);
 applyPreferences();redraw();
}
inline void step(Field f,int d,bool cycle=false){
 if(f==Theme&&tab==0&&cycle){change(Pages,3);return;}
 if(f==Widget){
  int id=widgetRow(focus);editWidget(id*10+(cycle?7:1+std::clamp(prefs.mode[id]+d,0,2)));  return;
 }
 if(f==EnabledOnly||f==Autostart||toggle(f)){change(f,cycle?-1:(d>0));return;}
 if(f==SwitchMode||f==Language||f==CssEdit||f==CssApply||f==CssOff||f==Reset||f==AppIcon||f==PreviewMode){if(cycle)change(f,0);return;}
 int v=0,lo=0,hi=0,by=1;
 switch(f){
 case Pages:v=tab;hi=6;break;
 case Skin:v=prefs.skin;hi=5;break;
 case PowerLook:v=prefs.powerLook;hi=6;break;
 case SavedLook:if(cycle)change(f,focus-3);return;
 case PreviewPower:if(cycle)change(f,0);return;
 case Style:v=prefs.style;hi=3;break;
 case PanelEdge:v=prefs.panelEdge;hi=4;break;
 case Surface:v=prefs.surface;hi=2;break;
 case Margin:v=prefs.margin;hi=12;by=3;break;
 case Inset:v=prefs.inset;hi=12;by=3;break;
 case Spacing:v=prefs.spacing;hi=12;by=3;break;
 case Radius:v=prefs.radius;hi=20;by=4;break;
 case DockGap:v=prefs.dockGap;hi=24;by=6;break;
 case DockRadius:v=prefs.dockRadius;lo=2;hi=26;by=6;break;
 case DockPadding:v=prefs.dockPadding;lo=12;hi=28;by=4;break;
 case Indicators:v=!prefs.indicators?0:prefs.windowCounts?2:1;hi=2;break;
 case DockHover:v=prefs.dockHover;hi=3;break;
 case DockFinish:v=prefs.dockFinish;hi=6;break;
 case DockMark:v=prefs.dockMark;hi=4;break;
 case FrameLimit:v=prefs.frameLimit;hi=3;break;
 case Theme:v=prefs.theme;hi=themeCount-1;break;
 case Icon:v=prefs.icon;lo=32;hi=64;by=8;break;
 case Height:v=prefs.panel;lo=28;hi=40;by=4;break;
 case Shade:v=prefs.dim;lo=25;hi=75;by=5;break;
 case Speed:v=prefs.speed;lo=75;hi=150;by=25;break;
 default:return;
 }
 int next=std::clamp(v+d*by,lo,hi);
 if(cycle&&v==hi)next=lo;
 if(next!=v)change(f,next);
}
inline bool add(Box r,Field f,int val,int row){
 targets.push_back({r,f,val,row});return int(targets.size())-1==hover;
}
inline int hit(float x,float y){
 for(int i=0;i<(int)targets.size();++i)if(inside(targets[i].r,x,y))return i;
 return -1;
}
#include "widgetpage.h"
inline void paint(HWND h){
 SetPropW(h,L"ZoriDeskTab",HANDLE(INT_PTR(tab+1)));
 auto p=colors();if(!cv.begin(h,p.bg))return;
 scale=std::min(cv.w/W,cv.h/H);ox=(cv.w-W*scale)/2+rail*scale;oy=(cv.h-H*scale)/2;
 cv.rt->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale)*D2D1::Matrix3x2F::Translation(ox,oy));
 int previewHover=-1;
 int sampleIndex=keyboard?detailFocus:hover;
 if(detail>0&&sampleIndex>=0&&sampleIndex<int(targets.size())){
  auto sample=targets[sampleIndex];
  if(sample.field==DetailOption&&sample.choice/10==8)previewHover=sample.choice%10;
 }
 targets.clear();
 auto ring=[&](Box r,int row){if(keyboard&&focus==row&&GetFocus()==h)cv.line(pad(r,-2),10,p.accent,2);};
 auto pill=[&](Box r,Field f,int n,int row,const std::wstring& text,bool on){
  bool hot=add(r,f,n,row);
  if(on)cv.fill(r,8,f==Pages?p.card:p.accent);
  if(hot)cv.fill(r,8,p.fg,.09f);
  cv.text(text,r,14,on&&f!=Pages?accentInk(p.accent):p.fg,on);
 };
 #include "prefrail.h"
 cv.rt->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale)*D2D1::Matrix3x2F::Translation(ox,oy+drift*scale));
 if(detail){
  #include "detail.h"
  cv.rt->SetTransform(D2D1::Matrix3x2F::Identity());cv.end();return;
 }
 auto group=[&](float y,float ht){Box b=rect(24,y,572,ht);cv.fill(b,14,p.card);cv.rt->DrawRoundedRectangle(D2D1::RoundedRect(b,14,14),cv.color(p.fg,.08f),1);};
 auto row=[&](int n,float y,const wchar_t* name,const wchar_t* description,bool separator){
  Field f=rows[tab][n];Box b=rect(27,y+3,566,58);ring(b,n);
  if(separator)cv.fill(rect(42,y,536,1),0,p.fg,.1f);
  bool* sw=toggle(f);
  if(sw){
   if(add(b,f,-1,n))cv.fill(b,11,p.fg,.055f);
   cv.fill(rect(531,y+19,47,26),13,*sw?p.accent:(lightTheme()?0xb4b4b4:0x66646a));
   cv.fill(rect(*sw?555.f:534.f,y+22,20,20),10,0xffffff);
  }
  float w=sw?472.f:261.f;
  cv.text(name,rect(43,y+9,w,24),15,p.fg,true,true);
  cv.text(description,rect(43,y+32,w,22),13,p.sub,false,true);
 };
 auto segments=[&](int n,float y,int first,int delta,int last,int active,bool pct){
  int size=(last-first)/delta+1;float dx=252.f/size;
  float inset=tab==5?3.f:0.f;
  cv.fill(rect(320,y+12+inset,258,40-2*inset),11,p.chips);
  for(int j=0;j<size;++j){
   int val=first+delta*j;
   pill(rect(323+dx*j,y+15+inset,dx,34-2*inset),rows[tab][n],val,n,std::to_wstring(val)+(pct?L"%":L""),active==val);
  }
 };
 auto sample=[&](::Theme t,float x,float y,float w,float ht){
  cv.fill(rect(x,y,w,ht),8,t.back);
  cv.fill(rect(x+5,y+4,w-10,8),4,t.panel);
  cv.fill(rect(x+10,y+7,12,2),1,t.ink);
  cv.fill(rect(x+w*.5f-8,y+7,16,2),1,t.ink);
  cv.fill(rect(x+w-17,y+7,8,2),1,t.ink);
  cv.fill(rect(x+12,y+16,w-24,ht-35),4,t.sky);
  cv.fill(rect(x+21,y+21,w*.42f,ht-45),3,t.card);
  cv.fill(rect(x+26,y+26,w*.23f,3),1,t.ink);
  cv.fill(rect(x+26,y+33,w*.16f,2),1,t.sub);
  cv.fill(rect(x+w*.58f,y+21,w*.25f,ht-45),3,t.field);
  cv.fill(rect(x+w/2-31,y+ht-16,62,13),6,t.dash);
  for(int k=0;k<5;k++)cv.fill(rect(x+w/2-25+11.f*k,y+ht-13,7,7),2,k==2?t.accent:t.ink,.92f);
 };
 if(tab==3){
  for(int i=0;i<themeCount;i++){
   auto t=builtIn(i);float x=24+i%4*144.5f,y=65+i/4*65.f;
   Box tile=rect(x,y,138,61);
   bool hot=add(tile,Theme,i,1);
   cv.fill(tile,13,p.card);if(hot)cv.fill(tile,13,p.fg,.08f);
   cv.fill(rect(x+6,y+5,126,34),8,t.back);
   cv.fill(rect(x+12,y+10,114,7),3,t.panel);
   cv.fill(rect(x+17,y+12,14,3),1.5f,t.accent);
   cv.fill(rect(x+61,y+12,16,3),1.5f,t.ink);
   cv.fill(rect(x+13,y+20,64,15),4,t.card);
   cv.fill(rect(x+19,y+23,31,3),1.f,t.ink);
   cv.fill(rect(x+19,y+29,21,2),1.f,t.sub);
   cv.fill(rect(x+81,y+20,44,15),4,t.accent);
   cv.text(t.name,rect(x+2,y+38,134,22),12,p.fg,i==prefs.theme);
   if(i==themeJump&&keyboard)cv.line(pad(tile,-1),13,p.fg,1.5f);
   if(i==prefs.theme&&!prefs.customTheme){cv.line(pad(tile,1),12,p.accent,2);
    cv.fill(rect(x+92,y+14,24,24),12,p.accent);
    cv.glyph(L"\uE73E",rect(x+92,y+14,24,24),12,accentInk(p.accent));ring(tile,1);}
  }
 }else if(tab==0){
  auto current=palette();
  group(72,100);Box card=rect(25,73,398,98);
  Box language=rect(435,100,145,44);
  cv.fill(language,12,p.chips);
  if(add(language,Language,0,8))cv.fill(language,12,p.fg,.1f);
  cv.glyph(L"\uE774",rect(442,100,33,44),16,p.fg);
  cv.text(englishUI?L"Русский":L"English",rect(474,100,97,44),15,p.fg,true);
  ring(language,8);
  if(add(card,Pages,3,1))cv.fill(card,14,p.fg,.06f);
  sample(current,40,84,148,76);
  cv.text(ZL(L"Оформление",L"Appearance"),rect(204,91,182,25),14,p.sub,false,true);
  cv.text(current.name,rect(204,116,183,30),18,p.fg,true,true);
  cv.glyph(L"\uE76C",rect(388,103,32,36),15,p.sub);ring(card,1);
 group(188,192);
  row(2,188,ZL(L"Размер значков",L"Icon size"),ZL(L"В доке, пикс.",L"Dock size, px"),false);
  segments(2,188,32,8,64,prefs.icon,false);
  row(3,252,ZL(L"Затемнение",L"Dimming"),ZL(L"Фон сетки приложений",L"App grid background"),true);
  add(rect(314,262,213,44),Shade,0,3);
  float length=194.f*(std::clamp(prefs.dim,25,75)-25)/50.f;
  cv.fill(rect(323,281,194,6),3,p.chips);cv.fill(rect(323,281,length,6),3,p.accent);
  cv.fill(rect(314+length,275,18,18),9,p.accent);cv.fill(rect(318+length,279,10,10),5,0xffffff);
  cv.text(std::to_wstring(prefs.dim)+L"%",rect(529,263,51,42),14,p.fg,true);
  row(4,316,ZL(L"Размытие фона",L"Background blur"),ZL(L"Размывать фон сетки приложений",L"Blur the app grid background"),true);
  group(394,128);
  row(5,394,ZL(L"Анимации",L"Animations"),ZL(L"Плавно открывать обзор и сетку приложений",L"Animate the overview and app grid"),false);
  row(6,458,ZL(L"Скорость переходов",L"Transition speed"),ZL(L"100% — обычная скорость",L"100% is normal speed"),true);
  segments(6,458,75,25,150,prefs.speed,true);
 }else if(tab==2){widgets(p);}
 else if(tab==6){
#include "appearance.h"
 }
 else if(tab>=4){
#include "stylepage.h"
 }
 else{
  group(72,100);
  row(6,82,ZL(L"Ограничение частоты",L"Frame rate limit"),ZL(L"Кадров в секунду во время анимаций",L"Animation frames per second"),false);
  PCWSTR limits[]={ZL(L"Авто",L"Auto"),L"120",L"90",L"60"};
  cv.fill(rect(320,94,258,40),11,p.chips);
  for(int j=0;j<4;j++)pill(rect(323+j*63.f,97,63,34),FrameLimit,j,6,limits[j],prefs.frameLimit==j);
  group(188,192);
  row(1,188,ZL(L"Высота верхней панели",L"Top panel height"),ZL(L"На всех мониторах, пикс.",L"On all displays, px"),false);
  segments(1,188,28,4,40,prefs.panel,false);
  row(2,252,ZL(L"Только время",L"Time only"),ZL(L"Скрыть дату и освободить место на панели",L"Hide date to save space"),true);
  row(3,316,ZL(L"День недели",L"Day of week"),prefs.timeOnly?ZL(L"Сейчас включён режим «Только время»",L"Time only is currently enabled"):ZL(L"Показывать рядом с часами",L"Show next to the clock"),true);
  group(394,128);
  row(4,394,ZL(L"Скрывать панели у развёрнутых окон",L"Hide panels for maximized windows"),ZL(L"Подведите курсор к краю экрана, чтобы вернуть их",L"Move to the edge of the screen to reveal them"),false);
  row(5,458,ZL(L"Панель задач Windows",L"Windows taskbar"),ZL(L"Оставить стандартную панель вместе с ZoriDesk",L"Keep the Windows taskbar alongside ZoriDesk"),true);
 }
 if(tab==0){
  Box button=rect(25,529,386,36);
  bool on=startup==ZoriStartup::State::Current;
  if(add(button,Autostart,-1,7))cv.fill(button,10,p.fg,.08f);
  ring(button,7);
  auto label=startup==ZoriStartup::State::Previous?ZL(L"Автозапуск · другая версия",L"Startup · other version"):
   startup==ZoriStartup::State::Conflict?ZL(L"Автозапуск · проверьте ярлык",L"Startup · check shortcut"):ZL(L"Запускать при входе в Windows",L"Start when I sign in to Windows");
  cv.text(label,rect(36,530,305,34),14,p.fg,true,true);
  cv.fill(rect(351,534,47,26),13,on?p.accent:(lightTheme()?0xb4b4b4:0x66646a));
  cv.fill(rect(on?375.f:354.f,537,20,20),10,0xffffff);
 }else if(tab==1){
  auto button=rect(24,530,395,34);
  cv.fill(button,11,p.card);
  if(add(button,SwitchMode,0,7))cv.fill(button,11,p.fg,.08f);
  ring(button,7);
  cv.text(L"Alt + Tab",rect(37,530,84,34),14,p.fg,true,true);
  const wchar_t* labels[]={ZL(L"Монитор под курсором",L"Display under pointer"),ZL(L"Все мониторы",L"All displays"),L"Windows"};
  cv.text(labels[prefs.switchMode],rect(119,530,258,34),14,p.sub);
  cv.glyph(L"\uE70D",rect(380,530,31,34),12,p.fg);
 }else if(tab==2){
  Box only=rect(24,530,238,34);
  cv.fill(only,11,p.card);
  if(add(only,EnabledOnly,-1,12))cv.fill(only,11,p.fg,.08f);
  ring(only,12);
  cv.fill(rect(35,536,40,22),11,enabledOnly?p.accent:0x67666a);
  cv.fill(rect(enabledOnly?55.f:38.f,539,16,16),8,0xffffff);
  cv.text(ZL(L"Только включённые",L"Enabled only"),rect(86,530,169,34),14,p.fg,true,true);
  cv.text(to_wstring(matchCount)+L" / "+to_wstring(listedCount),rect(270,530,83,34),14,p.sub,true);
 }else if(tab==3){
  auto cssButton=[&](float x,float w,Field f,int id,PCWSTR label,bool selected){
   Box b=rect(x,530,w,34);cv.fill(b,10,selected?p.accent:p.card);
   if(add(b,f,0,id))cv.fill(b,10,p.fg,.1f);
   cv.text(label,b,13,selected?accentInk(p.accent):p.fg,true);ring(b,id);
  };
  cssButton(24,138,CssEdit,2,L"theme.css  ↗",false);
  cssButton(168,146,CssApply,3,prefs.customTheme?ZL(L"Обновить CSS",L"Reload CSS"):ZL(L"Применить CSS",L"Apply CSS"),prefs.customTheme);
  cssButton(320,106,CssOff,4,ZL(L"Без CSS",L"CSS off"),false);
 }else if(tab==4){
  cv.text(ZL(L"Край",L"Edge"),rect(24,530,51,34),13,p.fg,true,true);
  PCWSTR edges[]={ZL(L"Авто",L"Auto"),ZL(L"Нет",L"None"),ZL(L"Тонкий",L"Fine"),ZL(L"Акцент",L"Accent"),ZL(L"Снизу",L"Bottom")};
  for(int j=0;j<5;j++){
   auto b=rect(76+j*70.f,530,67,34);
   cv.fill(b,9,p.card);
   pill(b,PanelEdge,j,9,edges[j],prefs.panelEdge==j);
   if(prefs.panelEdge==j)ring(b,9);
  }
 }else if(tab==5){
  auto iconButton=rect(26,530,211,34);
  Box modeButton=rect(244,530,182,34);
  cv.fill(modeButton,12,p.card);
  if(add(modeButton,PreviewMode,0,12))cv.fill(modeButton,12,p.fg,.10f);
  ring(modeButton,12);
  PCWSTR modes[]={ZL(L"Превью · выкл.",L"Previews · off"),ZL(L"Превью · группы",L"Previews · groups"),ZL(L"Превью · все",L"Previews · all")};
  cv.text(modes[prefs.dockPreviews],rect(249,530,153,34),13,p.fg,true);
  cv.glyph(L"\uE70D",rect(397,530,24,34),12,p.sub);
  cv.fill(iconButton,12,p.card);
  if(add(iconButton,AppIcon,0,11))cv.fill(iconButton,12,p.fg,.10f);
  ring(iconButton,11);
  static unsigned cached=0;
  if(cached!=Launcher::revision){cv.images.erase(L"@launcher");cached=Launcher::revision;}
  Launcher::draw(cv,46,547,21);
  cv.text(ZL(L"Значок приложений…",L"App launcher icon…"),rect(66,530,166,34),14,p.fg,true,true);
 }else if(tab==6){
  for(int i=1;i<=3;i++){
   auto b=rect(24+(i-1)*135.f,530,129,34);
   cv.fill(b,11,p.card);if(add(b,SavedLook,i,3+i))cv.fill(b,11,p.fg,.1f);
   ring(b,3+i);
   auto label=std::wstring(ZL(L"Профиль ",L"Profile "))+std::to_wstring(i);
   cv.text(label,rect(b.left,b.top,104,34),13,p.fg,true);
   cv.glyph(filled[i-1]?L"\uE73E":L"\uE710",rect(b.left+98,b.top,24,34),13,filled[i-1]?p.accent:p.sub);
  }
 }else cv.text(ZL(L"Изменения сохраняются сразу",L"Changes are saved automatically"),rect(27,530,375,34),13,p.sub,false,true);
 Box reset=rect(433,531,163,32);
 if(add(reset,Reset,0,count()-1))cv.fill(reset,9,p.fg,.1f);
 cv.text(ZL(L"Сбросить настройки",L"Reset settings"),reset,13,lightTheme()?0xad2531:0xffa3a0,true);ring(reset,count()-1);
 cv.rt->SetTransform(D2D1::Matrix3x2F::Identity());cv.end();
}
inline int shade(float x){return std::clamp(int(std::lround((x-323)*50/194))+25,25,75);}
inline LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;BeginPaint(h,&ps);paint(h);EndPaint(h,&ps);return 0;}
 case WM_DISPLAYCHANGE:cv.release();redraw();return 0;
 case WM_ACTIVATE:if(LOWORD(wp)!=WA_INACTIVE){refreshSlots();startup=ZoriStartup::status();redraw();SetTimer(h,1,180,nullptr);}break;
 case WM_TIMER:
  if(wp==10){
   float u=max(0.f,1.f-(GetTickCount64()-driftStart)/180.f);
   drift=12*u*u*u;if(u<=0)KillTimer(h,10);redraw();return 0;
  }
  if(wp==9){
   float u=max(0.f,1.f-(GetTickCount64()-railStart)/175.f);railPos=tab+(railFrom-tab)*u*u*u;
   if(!railStart||u<=0){KillTimer(h,9);railStart=0;railPos=float(tab);}
   redraw();return 0;
  }
  if(wp==1){KillTimer(h,1);redraw();return 0;}break;
 case WM_SETFOCUS:case WM_KILLFOCUS:case WM_SIZE:InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_GETMINMAXINFO:{
  auto mm=reinterpret_cast<MINMAXINFO*>(lp);
  mm->ptMinTrackSize={700,510};return 0;
 }
 case WM_DPICHANGED:{
  auto r=reinterpret_cast<RECT*>(lp);
  SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;
 }
 case WM_CHAR:
  if(searching){
   if(wp==8&&!searchTerm.empty())searchTerm.pop_back();
   else if(wp>=32&&wp<65536&&searchTerm.size()<40)searchTerm+=wchar_t(wp);
   else return 0;
   findSettings();return 0;
  }
  if(!detail&&tab==2&&filtering&&pressed<0){
   if(wp==8&&!widgetQuery.empty())widgetQuery.pop_back();
   else if(wp>=32&&wp<65536&&widgetQuery.size()<26)widgetQuery.push_back(wchar_t(wp));
   else return 0;
   filterWidgets();return 0;
  }
  break;
 case WM_MOUSEWHEEL:
  if(searching){cursor=clamp(cursor+(GET_WHEEL_DELTA_WPARAM(wp)<0?3:-3),0,max(0,int(matches.size())-1));redraw();return 0;}
  if(!detail&&tab==2&&pressed<0){widgetOffset=std::clamp(widgetOffset+(GET_WHEEL_DELTA_WPARAM(wp)<0?3:-3),0,lastOffset());redraw();return 0;}break;
 case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:{
  float x=(GET_X_LPARAM(lp)/cv.s-ox)/scale,y=(GET_Y_LPARAM(lp)/cv.s-oy)/scale;
  if(!detail&&!searching&&tab==2&&msg==WM_LBUTTONDOWN){
   filtering=x>=125&&x<=400&&y>=60&&y<=96;
   redraw();
   if(filtering){
    if(x>366&&!widgetQuery.empty()){widgetQuery.clear();filterWidgets();}
    return 0;
   }
   if(x>=580&&x<=599&&y>=100&&y<=522&&lastOffset()){
    scrolling=true;thumbOffset=int(y>=thumbY()&&y<=thumbY()+thumbSize()?y-thumbY():thumbSize()/2);
    SetCapture(h);
   }
  }
  if(scrolling){
   if(lastOffset())widgetOffset=clamp(int(lround((y-105-thumbOffset)*lastOffset()/(411.f-thumbSize()))),0,lastOffset());
   if(msg==WM_LBUTTONUP){scrolling=false;ReleaseCapture();}
   hover=-1;redraw();return 0;
  }
  int i=hit(x,x>=0&&y>=60&&!searching?y-drift:y);
  if(!tracking){TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,h,0};tracking=TrackMouseEvent(&t)!=0;}
  if(i!=hover){hover=i;redraw();}
  if(i>=0)SetCursor(LoadCursor(nullptr,IDC_HAND));
  if(msg==WM_LBUTTONDOWN&&i>=0){tileJump=false;themeJump=-1;keyboard=false;SetFocus(h);pressed=i;focus=targets[i].row;SetCapture(h);redraw();}
  if(pressed>=0&&pressed<int(targets.size())&&targets[pressed].field==Shade)change(Shade,shade(x));
  if(msg==WM_LBUTTONUP){
   int was=pressed;pressed=-1;if(GetCapture()==h)ReleaseCapture();
   if(was>=0&&was==i&&i<int(targets.size())){auto t=targets[i];if(t.field!=Shade)change(t.field,t.choice);}
  }
  return 0;
 }
 case WM_MOUSELEAVE:tracking=false;hover=-1;redraw();return 0;
 case WM_CAPTURECHANGED:scrolling=false;pressed=-1;return 0;
 case WM_KEYDOWN:{
  if(pressed<0&&(GetKeyState(VK_CONTROL)&0x8000)&&(wp=='K'||(tab!=2&&wp=='F'))){change(SearchSettings,0);return 0;}
  if(searching){
   if(wp==VK_ESCAPE)change(Pages,tab);
   else if(wp==VK_RETURN&&!(lp&(1LL<<30)))change(SearchResult,cursor);
   else if(wp==VK_UP||wp==VK_DOWN){cursor=clamp(cursor+(wp==VK_DOWN?1:-1),0,max(0,int(matches.size())-1));redraw();}
   return 0;
  }
  if(pressed<0&&(GetKeyState(VK_CONTROL)&0x8000)){
   if(wp>='1'&&wp<='7'){change(Pages,int(wp-'1'));return 0;}
   if(wp==VK_TAB){change(Pages,(tab+((GetKeyState(VK_SHIFT)&0x8000)?6:1))%7);return 0;}
  }
  if(detail){
   if(detail>0&&pressed<0&&(GetKeyState(VK_CONTROL)&0x8000)&&(wp=='C'||wp=='V')){
    if(!(lp&(1LL<<30)))option(wp=='C'?90:91);
    return 0;
   }
   if(wp==VK_ESCAPE||wp==VK_BACK)change(Detail,0);
   else if(wp==VK_TAB||wp==VK_RIGHT||wp==VK_LEFT){
    keyboard=true;int size=int(targets.size());
    for(int k=0;k<size;k++){
     detailFocus=(detailFocus+size+(wp==VK_LEFT||GetKeyState(VK_SHIFT)<0?-1:1))%size;
     if(targets[detailFocus].field==DetailOption)break;
    }redraw();
   }else if((wp==VK_RETURN||wp==VK_SPACE)&&detailFocus>=0&&detailFocus<int(targets.size())&&targets[detailFocus].field==DetailOption)option(targets[detailFocus].choice);
   return 0;
  }
  if(tab==2){
   if(wp=='F'&&(GetKeyState(VK_CONTROL)&0x8000)){filtering=true;redraw();return 0;}
   if(wp==VK_ESCAPE&&(filtering||!widgetQuery.empty())){filtering=false;widgetQuery.clear();filterWidgets();return 0;}
   if(wp==VK_ESCAPE&&enabledOnly&&pressed<0){change(EnabledOnly,0);return 0;}
   if(filtering&&wp==VK_RETURN){filtering=false;keyboard=true;focus=matchCount?1:12;redraw();return 0;}
   if(filtering&&wp!=VK_TAB&&wp!=VK_DOWN&&wp!=VK_UP)return 0;
   if(filtering){filtering=false;focus=matchCount?1:12;keyboard=true;redraw();return 0;}
   filtering=false;
   if(wp==VK_DOWN&&focus==11&&widgetOffset<lastOffset()){++widgetOffset;redraw();return 0;}
   if(wp==VK_UP&&focus==1&&widgetOffset>0){--widgetOffset;redraw();return 0;}
  }
  if(wp==VK_ESCAPE){DestroyWindow(h);return 0;}
  if(pressed>=0)return 0;
  keyboard=true;hover=-1;
  if(tileJump&&(wp==VK_RETURN||wp==VK_SPACE)){if(!(lp&(1LL<<30)))change(TileMode,0);return 0;}
  if(themeJump>=0&&(wp==VK_RETURN||wp==VK_SPACE)){change(Theme,themeJump);themeJump=-1;return 0;}
  themeJump=-1;tileJump=false;
  if(tab==2&&(wp==VK_PRIOR||wp==VK_NEXT))widgetOffset=std::clamp(widgetOffset+(wp==VK_PRIOR?-10:10),0,lastOffset());
  else if(tab==3&&focus==1&&(wp==VK_UP||wp==VK_DOWN))change(Theme,(prefs.theme+(wp==VK_UP?themeCount-4:4))%themeCount);
  else if(wp==VK_TAB||wp==VK_UP||wp==VK_DOWN){
   int d=wp==VK_UP||(wp==VK_TAB&&(GetKeyState(VK_SHIFT)&0x8000))?-1:1;
   focus=(focus+d+count())%count();
   if(tab==2&&focus<12&&focus>min(11,matchCount-widgetOffset))focus=d>0?12:min(11,matchCount-widgetOffset);
  }else if(wp==VK_LEFT||wp==VK_RIGHT)step(rows[tab][focus],wp==VK_LEFT?-1:1);
  else if(wp==VK_SPACE||wp==VK_RETURN){if(!(lp&(1LL<<30)))step(rows[tab][focus],1,true);}
  else if(wp==VK_HOME)focus=0;
  else if(wp==VK_END)focus=count()-1;
  redraw();return 0;
 }
 case WM_DESTROY:searching=false;searchTerm.clear();KillTimer(h,1);RemovePropW(h,L"ZoriDeskTab");cv.release();targets.clear();prefWindow=nullptr;tracking=false;hover=pressed=-1;keyboard=false;focus=0;return 0;
 }
 return DefWindowProc(h,msg,wp,lp);
}
}
inline void closePreferences(){if(prefWindow)DestroyWindow(prefWindow);}
inline void openPreferences(){
 if(!prefWindow){
  WNDCLASSW wc={};wc.hInstance=GetModuleHandleW(nullptr);wc.lpfnWndProc=ZoriDeskPreferences::proc;
  wc.lpszClassName=ZoriDeskPreferences::cls;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
  wc.hIcon=LoadIconW(wc.hInstance,MAKEINTRESOURCE(101));RegisterClassW(&wc);
  POINT pt={};GetCursorPos(&pt);MONITORINFO mi={sizeof mi};
  GetMonitorInfo(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi);
  auto r=mi.rcWork;DWORD style=WS_OVERLAPPEDWINDOW;
  prefWindow=CreateWindowExW(0,wc.lpszClassName,ZL(L"Настройки ZoriDesk",L"ZoriDesk Settings"),style,r.left,r.top,100,100,nullptr,nullptr,wc.hInstance,nullptr);
  if(!prefWindow)return;
  auto dpi=GetDpiForWindow(prefWindow);
  RECT f={};AdjustWindowRectExForDpi(&f,style,FALSE,0,dpi);
  int bw=f.right-f.left,bh=f.bottom-f.top;
  int w=r.right-r.left,h=r.bottom-r.top;
  double k=std::min({dpi/80.,(w-bw-12.)/ZoriDeskPreferences::W,(h-bh-12.)/ZoriDeskPreferences::H});
  int ww=int(ZoriDeskPreferences::W*k)+bw,hh=int(ZoriDeskPreferences::H*k)+bh;
  SetWindowPos(prefWindow,nullptr,r.left+(w-ww)/2,r.top+(h-hh)/2,ww,hh,SWP_NOZORDER|SWP_NOACTIVATE);
  ZoriDeskPreferences::title(prefWindow);
 }
 ShowWindow(prefWindow,IsIconic(prefWindow)?SW_RESTORE:SW_SHOW);
 if(!IsWindowVisible(prefWindow))ShowWindow(prefWindow,SW_SHOW);
 SetForegroundWindow(prefWindow);SetFocus(prefWindow);ZoriDeskPreferences::redraw();
}
