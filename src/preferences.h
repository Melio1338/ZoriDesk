#pragma once
#include <windowsx.h>
#include <dwmapi.h>
#include <vector>
#include "startup.h"
#include <algorithm>

inline HWND prefWindow=nullptr;
namespace ZoriDeskPreferences {
constexpr wchar_t cls[]=L"ZoriDeskPreferences";
constexpr int W=620,H=572;
inline Canvas cv;
inline float scale=1,ox=0,oy=0;
inline int tab=0,focus=0,hover=-1,pressed=-1;
inline bool keyboard=false,tracking=false;
inline auto startup=ZoriStartup::State::Off;
enum Field {Autostart,Pages,Theme,Icon,Shade,Blur,Animation,Speed,Height,Indicators,Date,Full,Stock,Widget,Style,Margin,Inset,Spacing,Radius,Surface,AccentClock,Numbers,TimeOnly,ShowDock,DockGap,DockRadius,DockPadding,FrameLimit,TintDock,Skin,PowerLook,PreviewPower,DockFinish,DockMark,AppIcon,PreviewMode,Reset};
struct Target {Box r;Field field;int choice,row;};
inline std::vector<Target> targets;
inline constexpr Field rows[7][13]={{Pages,Theme,Icon,Shade,Blur,Animation,Speed,Autostart,Reset},{Pages,Height,TimeOnly,Date,Full,Stock,FrameLimit,Reset},{Pages,Widget,Widget,Widget,Widget,Widget,Widget,Widget,Widget,Widget,Widget,Widget,Reset},{Pages,Theme,Reset},
 {Pages,Style,Surface,Margin,Inset,Spacing,Radius,AccentClock,Numbers,Reset},
 {Pages,DockFinish,ShowDock,Icon,DockGap,DockRadius,DockPadding,TintDock,Indicators,DockMark,AppIcon,PreviewMode,Reset},
 {Pages,Skin,PowerLook,PreviewPower,Reset}};
inline int count(){return tab==0?9:tab==1?8:tab==2?13:tab==3?3:tab==6?5:tab==5?13:10;}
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
 case Indicators:return &prefs.indicators;case Date:return &prefs.clockDay;
 case AccentClock:return &prefs.accentClock;case Numbers:return &prefs.numbers;
 case TintDock:return &prefs.tintedDock;case ShowDock:return &prefs.resident;case TimeOnly:return &prefs.timeOnly;
 case Full:return &prefs.fullscreen;case Stock:return &prefs.stock;default:return nullptr;
 }
}
inline int widgetOffset=0,matchCount=0,widgetIds[WCount]{};
inline bool filtering=false,scrolling=false;
inline int thumbOffset=0;
inline wstring widgetQuery;
inline int lastOffset(){return max(0,matchCount-11);}
inline int widgetRow(int row){
 int n=row-1+widgetOffset;
 return n>=0&&n<matchCount?widgetIds[n]:0;
}
inline void filterWidgets(){
 matchCount=0;
 for(int id=1;id<WCount;id++){
  if(!listed(id))continue;
  PCWSTR alias=id==WStats?L"cpu ram память процессор":id==WMusic?L"media музыка плеер":id==WWifi?L"wifi вайфай сеть":id==WVolume?L"звук громкость":id==WCountdown?L"timer обратный отсчёт":L"";
  auto matches=[](PCWSTR s){return FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,FIND_FROMSTART|NORM_IGNORECASE,s,-1,widgetQuery.c_str(),-1,nullptr,nullptr,nullptr,0)>=0;};
  if(widgetQuery.empty()||matches(widgetNames[id])||(*alias&&matches(alias)))widgetIds[matchCount++]=id;
 }
 widgetOffset=0;hover=-1;focus=matchCount?1:0;redraw();
}
inline float thumbSize(){return matchCount>11?411.f*11/matchCount:411.f;}
inline float thumbY(){return 105.f+(411.f-thumbSize())*widgetOffset/max(1,lastOffset());}
inline void editWidget(int choice);
inline void change(Field f,int n){
 if(f==Autostart){
  using State=ZoriStartup::State;
  auto before=ZoriStartup::status();
  bool enable=n<0?before!=State::Current:n!=0;
  POINT pt{};GetCursorPos(&pt);
  if(before==State::Previous){
   int choice=panelMenu(prefWindow,{{1,L"Отмена"},{2,L"Запускать эту версию"},{3,L"Отключить автозапуск"}},pt,L"Уже выбрана другая версия",L"Изменить ярлык ZoriDesk при входе в Windows?");
   if(choice!=2&&choice!=3){startup=before;redraw();return;}
   enable=choice==2;
  }
  if(before==State::Conflict)
   panelMenu(prefWindow,{{1,L"Понятно"}},pt,L"Не удалось изменить автозапуск",L"Проверьте доступ и ярлык ZoriDesk.lnk в shell:startup");
  else if(!ZoriStartup::update(ZoriStartup::path(),ZoriStartup::executable(),before,enable))
   panelMenu(prefWindow,{{1,L"Понятно"}},pt,L"Не удалось изменить автозапуск",L"Проверьте права на папку автозагрузки");
  startup=ZoriStartup::status();redraw();return;
 }
 if(f==PreviewMode){
  RECT r{};GetWindowRect(prefWindow,&r);POINT pt{r.left+(r.right-r.left)/2,r.bottom-168};
  int value=panelMenu(prefWindow,{{1,L"Не показывать"},{2,L"Только несколько окон"},{3,L"Даже одно окно"}},pt,L"Миниатюры окон",L"При наведении на значок дока");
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
  if(!settingsIO(true)){MessageBoxW(prefWindow,L"Не удалось сохранить текущий стиль.",L"ZoriDesk",MB_ICONWARNING);return;}
  settingsIO(false,n);applyPreferences();redraw();return;
 }
 if(f==Pages){filtering=false;scrolling=false;widgetQuery.clear();if(n==2)filterWidgets();tab=n;focus=0;hover=-1;redraw();return;}
 if(f==Reset){
  RECT rc{};GetWindowRect(prefWindow,&rc);POINT pt{(rc.left+rc.right)/2-170,(rc.top+rc.bottom)/2-65};
  if(panelMenu(prefWindow,{{1,L"Отмена"},{2,L"Сбросить настройки панели и оформления"}},pt,L"Вернуть исходный вид?",L"Закреплённые приложения сохранятся")!=2)return;
  prefs=Preferences{};
 }else if(auto flag=toggle(f)){*flag=n<0?!*flag:n!=0;}
 else switch(f){
 case Theme:prefs.theme=n;break;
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
 case Surface:prefs.surface=n;break;
 case Margin:prefs.margin=n;break;
 case Inset:prefs.inset=n;break;
 case Spacing:prefs.spacing=n;break;
 case Radius:prefs.radius=n;break;
 case DockGap:prefs.dockGap=n;break;
 case DockRadius:prefs.dockRadius=n;break;
 case DockPadding:prefs.dockPadding=n;break;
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
  int id=widgetRow(focus);editWidget(id*10+(cycle?6:1+std::clamp(prefs.mode[id]+d,0,2)));  return;
 }
 if(f==Autostart||toggle(f)){change(f,cycle?-1:(d>0));return;}
 if(f==Reset||f==AppIcon||f==PreviewMode){if(cycle)change(f,0);return;}
 int v=0,lo=0,hi=0,by=1;
 switch(f){
 case Pages:v=tab;hi=6;break;
 case Skin:v=prefs.skin;hi=4;break;
 case PowerLook:v=prefs.powerLook;hi=3;break;
 case PreviewPower:if(cycle)change(f,0);return;
 case Style:v=prefs.style;hi=3;break;
 case Surface:v=prefs.surface;hi=2;break;
 case Margin:v=prefs.margin;hi=12;by=3;break;
 case Inset:v=prefs.inset;hi=12;by=3;break;
 case Spacing:v=prefs.spacing;hi=12;by=3;break;
 case Radius:v=prefs.radius;hi=20;by=4;break;
 case DockGap:v=prefs.dockGap;hi=24;by=12;break;
 case DockRadius:v=prefs.dockRadius;lo=2;hi=26;by=12;break;
 case DockPadding:v=prefs.dockPadding;lo=12;hi=28;by=8;break;
 case DockFinish:v=prefs.dockFinish;hi=4;break;
 case DockMark:v=prefs.dockMark;hi=4;break;
 case FrameLimit:v=prefs.frameLimit;hi=3;break;
 case Theme:v=prefs.theme;hi=11;break;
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
 scale=std::min(cv.w/W,cv.h/H);ox=(cv.w-W*scale)/2;oy=(cv.h-H*scale)/2;
 cv.rt->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale)*D2D1::Matrix3x2F::Translation(ox,oy));
 targets.clear();
 auto ring=[&](Box r,int row){if(keyboard&&focus==row&&GetFocus()==h)cv.line(pad(r,-2),10,p.accent,2);};
 auto pill=[&](Box r,Field f,int n,int row,const std::wstring& text,bool on){
  bool hot=add(r,f,n,row);
  if(on)cv.fill(r,8,f==Pages?p.card:p.accent);
  if(hot)cv.fill(r,8,p.fg,.09f);
  cv.text(text,r,14,on&&f!=Pages?accentInk(p.accent):p.fg,on);
 };
 Box nav=rect(24,12,572,42);cv.fill(nav,12,p.chips);
 PCWSTR names[]={L"Обзор",L"Панели",L"Виджеты",L"Цвета",L"Стиль",L"Док",L"Оболочка"};
 float left=28;constexpr int navWidths[]={72,80,92,72,70,62,116};
 for(int j=0;j<7;++j){pill(rect(left,16,float(navWidths[j]),34),Pages,j,0,names[j],tab==j);left+=navWidths[j];}
 ring(nav,0);
 auto group=[&](float y,float ht){Box b=rect(24,y,572,ht);cv.fill(b,14,p.card);cv.line(b,14,p.fg==0x242424?0xdeddda:0x454347,.8f);};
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
  cv.fill(rect(320,y+12,258,40),11,p.chips);
  for(int j=0;j<size;++j){
   int val=first+delta*j;
   pill(rect(323+dx*j,y+15,dx,34),rows[tab][n],val,n,std::to_wstring(val)+(pct?L"%":L""),active==val);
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
  for(int i=0;i<12;i++){
   auto t=themes[i];float x=24+i%3*193.f,y=72+i/3*114.f;
   Box tile=rect(x,y,186,105);
   bool hot=add(tile,Theme,i,1);
   cv.fill(tile,13,p.card);if(hot)cv.fill(tile,13,p.fg,.08f);
   sample(t,x+8,y+7,170,68);
   cv.text(t.name,rect(x+3,y+75,180,28),13,p.fg,i==prefs.theme);
   if(i==prefs.theme){cv.line(pad(tile,1),12,p.accent,2);
    cv.fill(rect(x+151,y+8,24,24),12,p.accent);
    cv.glyph(L"\uE73E",rect(x+151,y+8,24,24),12,accentInk(p.accent));ring(tile,1);}
  }
 }else if(tab==0){
  auto current=palette();
  group(72,100);Box card=rect(25,73,570,98);
  if(add(card,Pages,3,1))cv.fill(card,14,p.fg,.06f);
  sample(current,40,84,148,76);
  cv.text(L"Оформление",rect(208,91,340,25),14,p.sub,false,true);
  cv.text(current.name,rect(208,116,340,30),18,p.fg,true,true);
  cv.glyph(L"\uE76C",rect(546,103,32,36),15,p.sub);ring(card,1);
 group(188,192);
  row(2,188,L"Размер значков",L"В доке, пикс.",false);
  segments(2,188,32,8,64,prefs.icon,false);
  row(3,252,L"Затемнение",L"Фон сетки приложений",true);
  add(rect(314,262,213,44),Shade,0,3);
  float length=194.f*(std::clamp(prefs.dim,25,75)-25)/50.f;
  cv.fill(rect(323,281,194,6),3,p.chips);cv.fill(rect(323,281,length,6),3,p.accent);
  cv.fill(rect(314+length,275,18,18),9,p.accent);cv.fill(rect(318+length,279,10,10),5,0xffffff);
  cv.text(std::to_wstring(prefs.dim)+L"%",rect(529,263,51,42),14,p.fg,true);
  row(4,316,L"Размытие фона",L"Размывать фон сетки приложений",true);
  group(394,128);
  row(5,394,L"Анимации",L"Плавно открывать обзор и сетку приложений",false);
  row(6,458,L"Скорость переходов",L"100% — обычная скорость",true);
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
  row(6,82,L"Ограничение частоты",L"Кадров в секунду во время анимаций",false);
  PCWSTR limits[]={L"Авто",L"120",L"90",L"60"};
  cv.fill(rect(320,94,258,40),11,p.chips);
  for(int j=0;j<4;j++)pill(rect(323+j*63.f,97,63,34),FrameLimit,j,6,limits[j],prefs.frameLimit==j);
  group(188,192);
  row(1,188,L"Высота верхней панели",L"На всех мониторах, пикс.",false);
  segments(1,188,28,4,40,prefs.panel,false);
  row(2,252,L"Только время",L"Скрыть дату и освободить место на панели",true);
  row(3,316,L"День недели",prefs.timeOnly?L"Сейчас включён режим «Только время»":L"Показывать рядом с часами",true);
  group(394,128);
  row(4,394,L"Скрывать панели у развёрнутых окон",L"Подведите курсор к краю экрана, чтобы вернуть их",false);
  row(5,458,L"Панель задач Windows",L"Оставить стандартную панель вместе с ZoriDesk",true);
 }
 if(tab==0){
  Box button=rect(25,529,386,36);
  bool on=startup==ZoriStartup::State::Current;
  if(add(button,Autostart,-1,7))cv.fill(button,10,p.fg,.08f);
  ring(button,7);
  auto label=startup==ZoriStartup::State::Previous?L"Автозапуск · другая версия":
   startup==ZoriStartup::State::Conflict?L"Автозапуск · проверьте ярлык":L"Запускать при входе в Windows";
  cv.text(label,rect(36,530,305,34),14,p.fg,true,true);
  cv.fill(rect(351,534,47,26),13,on?p.accent:(lightTheme()?0xb4b4b4:0x66646a));
  cv.fill(rect(on?375.f:354.f,537,20,20),10,0xffffff);
 }else if(tab==5){
  auto iconButton=rect(26,530,211,34);
  Box modeButton=rect(244,530,182,34);
  cv.fill(modeButton,12,p.card);
  if(add(modeButton,PreviewMode,0,11))cv.fill(modeButton,12,p.fg,.10f);
  ring(modeButton,11);
  PCWSTR modes[]={L"Превью · выкл.",L"Превью · группы",L"Превью · все"};
  cv.text(modes[prefs.dockPreviews],rect(249,530,153,34),13,p.fg,true);
  cv.glyph(L"\uE70D",rect(397,530,24,34),12,p.sub);
  cv.fill(iconButton,12,p.card);
  if(add(iconButton,AppIcon,0,10))cv.fill(iconButton,12,p.fg,.10f);
  ring(iconButton,10);
  static unsigned cached=0;
  if(cached!=Launcher::revision){cv.images.erase(L"@launcher");cached=Launcher::revision;}
  Launcher::draw(cv,46,547,21);
  cv.text(L"Значок приложений…",rect(66,530,166,34),14,p.fg,true,true);
 }else cv.text(L"Изменения сохраняются сразу",rect(27,530,375,34),13,p.sub,false,true);
 Box reset=rect(433,531,163,32);
 if(add(reset,Reset,0,count()-1))cv.fill(reset,9,p.fg,.1f);
 cv.text(L"Сбросить настройки",reset,13,lightTheme()?0xad2531:0xffa3a0,true);ring(reset,count()-1);
 cv.rt->SetTransform(D2D1::Matrix3x2F::Identity());cv.end();
}
inline int shade(float x){return std::clamp(int(std::lround((x-323)*50/194))+25,25,75);}
inline LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;BeginPaint(h,&ps);paint(h);EndPaint(h,&ps);return 0;}
 case WM_DISPLAYCHANGE:cv.release();redraw();return 0;
 case WM_ACTIVATE:if(LOWORD(wp)!=WA_INACTIVE){startup=ZoriStartup::status();redraw();SetTimer(h,1,180,nullptr);}break;
 case WM_TIMER:if(wp==1){KillTimer(h,1);redraw();return 0;}break;
 case WM_SETFOCUS:case WM_KILLFOCUS:case WM_SIZE:InvalidateRect(h,nullptr,FALSE);return 0;
 case WM_DPICHANGED:{
  auto r=reinterpret_cast<RECT*>(lp);
  SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;
 }
 case WM_CHAR:
  if(tab==2&&filtering&&pressed<0){
   if(wp==8&&!widgetQuery.empty())widgetQuery.pop_back();
   else if(wp>=32&&wp<65536&&widgetQuery.size()<26)widgetQuery.push_back(wchar_t(wp));
   else return 0;
   filterWidgets();return 0;
  }
  break;
 case WM_MOUSEWHEEL:
  if(tab==2&&pressed<0){widgetOffset=std::clamp(widgetOffset+(GET_WHEEL_DELTA_WPARAM(wp)<0?3:-3),0,lastOffset());redraw();return 0;}break;
 case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONUP:{
  float x=(GET_X_LPARAM(lp)/cv.s-ox)/scale,y=(GET_Y_LPARAM(lp)/cv.s-oy)/scale;
  if(tab==2&&msg==WM_LBUTTONDOWN){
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
  int i=hit(x,y);
  if(!tracking){TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,h,0};tracking=TrackMouseEvent(&t)!=0;}
  if(i!=hover){hover=i;redraw();}
  if(i>=0)SetCursor(LoadCursor(nullptr,IDC_HAND));
  if(msg==WM_LBUTTONDOWN&&i>=0){keyboard=false;SetFocus(h);pressed=i;focus=targets[i].row;SetCapture(h);redraw();}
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
  if(tab==2){
   if(wp=='F'&&(GetKeyState(VK_CONTROL)&0x8000)){filtering=true;redraw();return 0;}
   if(wp==VK_ESCAPE&&(filtering||!widgetQuery.empty())){filtering=false;widgetQuery.clear();filterWidgets();return 0;}
   if(filtering&&wp==VK_RETURN){filtering=false;keyboard=true;focus=matchCount?1:0;redraw();return 0;}
   if(filtering&&wp!=VK_TAB&&wp!=VK_DOWN&&wp!=VK_UP)return 0;
   if(filtering){filtering=false;focus=matchCount?1:0;keyboard=true;redraw();return 0;}
   filtering=false;
   if(wp==VK_DOWN&&focus==11&&widgetOffset<lastOffset()){++widgetOffset;redraw();return 0;}
   if(wp==VK_UP&&focus==1&&widgetOffset>0){--widgetOffset;redraw();return 0;}
  }
  if(wp==VK_ESCAPE){DestroyWindow(h);return 0;}
  if(pressed>=0)return 0;
  keyboard=true;hover=-1;
  if(tab==2&&(wp==VK_PRIOR||wp==VK_NEXT))widgetOffset=std::clamp(widgetOffset+(wp==VK_PRIOR?-10:10),0,lastOffset());
  else if(tab==3&&focus==1&&(wp==VK_UP||wp==VK_DOWN))change(Theme,(prefs.theme+(wp==VK_UP?9:3))%12);
  else if(wp==VK_TAB&&(GetKeyState(VK_CONTROL)&0x8000))change(Pages,(tab+1)%7);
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
 case WM_DESTROY:KillTimer(h,1);RemovePropW(h,L"ZoriDeskTab");cv.release();targets.clear();prefWindow=nullptr;tracking=false;hover=pressed=-1;keyboard=false;focus=0;return 0;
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
  auto r=mi.rcWork;DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
  prefWindow=CreateWindowExW(0,wc.lpszClassName,L"Настройки ZoriDesk",style,r.left,r.top,100,100,nullptr,nullptr,wc.hInstance,nullptr);
  if(!prefWindow)return;
  auto dpi=GetDpiForWindow(prefWindow);
  RECT f={};AdjustWindowRectExForDpi(&f,style,FALSE,0,dpi);
  int bw=f.right-f.left,bh=f.bottom-f.top;
  int w=r.right-r.left,h=r.bottom-r.top;
  double k=std::min({dpi/96.,(w-bw-12.)/ZoriDeskPreferences::W,(h-bh-12.)/ZoriDeskPreferences::H});
  int ww=int(ZoriDeskPreferences::W*k)+bw,hh=int(ZoriDeskPreferences::H*k)+bh;
  SetWindowPos(prefWindow,nullptr,r.left+(w-ww)/2,r.top+(h-hh)/2,ww,hh,SWP_NOZORDER|SWP_NOACTIVATE);
  ZoriDeskPreferences::title(prefWindow);
 }
 ShowWindow(prefWindow,IsIconic(prefWindow)?SW_RESTORE:SW_SHOW);
 if(!IsWindowVisible(prefWindow))ShowWindow(prefWindow,SW_SHOW);
 SetForegroundWindow(prefWindow);SetFocus(prefWindow);ZoriDeskPreferences::redraw();
}



