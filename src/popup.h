#pragma once
#include "menuanchor.h"
namespace Popup {
PCWSTR symbolFor(const wstring& text){
 struct Mark{PCWSTR key,icon;};
 const Mark marks[]={
 {ZL(L"Завершить",L"End task"),L"\uE711"},{ZL(L"Закрыть",L"Close"),L"\uE711"},{ZL(L"Выйти",L"Exit"),L"\uE7E8"},{ZL(L"Питание",L"Power"),L"\uE7E8"},{ZL(L"Вернуть панель",L"Restore taskbar"),L"\uE7E8"},
 {ZL(L"Откреп",L"Unpin"),L"\uE77A"},{ZL(L"Закреп",L"Pin"),L"\uE718"},{ZL(L"Настрой",L"Settings"),L"\uE713"},{ZL(L"Параметры",L"Settings"),L"\uE713"},
 {ZL(L"Заблок",L"Lock"),L"\uE72E"},{ZL(L"Перемещать",L"Move"),L"\uE785"},{ZL(L"Темы",L"Themes"),L"\uE790"},{ZL(L"Стиль",L"Style"),L"\uE790"},
 {ZL(L"Календарь",L"Calendar"),L"\uE787"},{ZL(L"Обзор",L"Overview"),L"\uE7F4"},{ZL(L"Виджеты",L"Widgets"),L"\uE8A9"},{ZL(L"Приложения",L"Applications"),L"\uE80A"},
 {ZL(L"Открыть папку",L"Open folder"),L"\uE8B7"},{ZL(L"Переименовать",L"Rename"),L"\uE70F"},{ZL(L"Создать",L"Create"),L"\uE710"},
 {ZL(L"Новое",L"New"),L"\uE710"},{L"＋",L"\uE710"},{L"●",L"\uE73E"},{ZL(L"Сеть",L"Network"),L"\uE701"},
 {L"Wi-Fi",L"\uE701"},{L"Bluetooth",L"\uE702"},{ZL(L"Звук",L"Sound"),L"\uE995"},{ZL(L"Микшер",L"Mixer"),L"\uE9E9"},
 {ZL(L"Отключить",L"Disable"),L"\uE74F"},{ZL(L"Включить",L"Enable"),L"\uE995"},{ZL(L"Уведомления",L"Notifications"),L"\uEA8F"},
 {ZL(L"Диспетчер",L"Manager"),L"\uE9D9"},{ZL(L"Отмена",L"Cancel"),L"\uE711"},{ZL(L"Сбросить",L"Reset"),L"\uE777"}};
 for(auto& mark:marks)if(text.rfind(mark.key,0)==0)return mark.icon;
 return L"\uE76C";
}
struct State {
 wstring heading,detail;
 int graph=0;
 Canvas c;
 vector<pair<int,wstring>> items;
 int hot=-1,first=0,limit=0,result=0,down=-1;
 bool done=false;
 float y(int i){float a=heading.empty()?7.f:graph?148.f:74.f;for(int k=first;k<i;k++)a+=items[k].first?36:9;return a;}
 int at(float py){
  float top=y(first);
  for(int i=first;i<limit;i++){
   if(items[i].first&&py>=top&&py<top+36)return i;
   top+=items[i].first?36:9;
  }
  return -1;
 }
};
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_NCCREATE)SetWindowLongPtr(h,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCT*)l)->lpCreateParams);
 auto s=(State*)GetWindowLongPtr(h,GWLP_USERDATA);
 if(!s)return DefWindowProc(h,m,w,l);
 auto& a=s->items;
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){
  PAINTSTRUCT ps;BeginPaint(h,&ps);auto& c=s->c;auto t=palette();
  if(c.begin(h,t.card)){
   c.surface(rect(0,0,c.w,c.h),skinRadius(15),t.accent,.085f);
   c.line(rect(.5f,.5f,c.w-1,c.h-1),skinRadius(15),t.chips,1);
   if(!s->heading.empty()){
    c.text(s->heading,rect(19,9,c.w-38,28),17,t.ink,true,true);
    auto& subtitle=s->graph==WStats?systemText:s->graph==WNetwork?rateText:s->detail;
    c.text(subtitle,rect(19,35,c.w-38,24),13,t.sub,false,true);
    if(s->graph){
     bool cpu=s->graph==WStats;auto& series=cpu?loadHistory:netHistory;
     float peak=cpu?100.f:1.f;
     if(!cpu)for(int i=0;i<series.size;i++)peak=max(peak,max(series.at(0,i),series.at(1,i)));
     for(int j=0;j<2;j++){
      float y=62+36.f*j;
      c.text(cpu?(j?L"RAM":L"CPU"):(j?ZL(L"Отдача",L"Upload"):ZL(L"Приём",L"Download")),rect(19,y,63,32),12,t.sub,true,true);
      c.fill(rect(84,y,c.w-104,32),8,t.ink,.055f);
      series.draw(c,j,rect(89,y+5,c.w-114,22),j?t.ink:t.accent,peak);
     }
    }
    c.fill(rect(18,s->graph?139.f:65.f,c.w-36,1),0,t.ink,.14f);
   }
   s->limit=s->first;
   for(int i=s->first;i<int(a.size());i++){
    float y=s->y(i);if(y+32>c.h&&a[i].first)break;s->limit=i+1;
    if(!a[i].first){c.fill(rect(17,y+4,c.w-34,1),0,t.ink,.13f);continue;}
    auto& label=a[i].second;
    bool danger=label.find(ZL(L"Завершить",L"End task"))==0||label.find(ZL(L"Закрыть",L"Close"))==0||label.find(ZL(L"Выйти",L"Exit"))==0||label.find(ZL(L"Сбросить",L"Reset"))==0||label.find(ZL(L"Расформировать",L"Ungroup"))==0||label.find(ZL(L"Вернуть панель",L"Restore taskbar"))==0;
    auto fg=danger?(t.light?0xb32039:0xff9393):t.ink;
    if(s->hot==i){c.fill(rect(7,y+1,c.w-14,34),skinRadius(9),danger?fg:t.accent,.18f);c.fill(rect(7,y+9,3,18),2,danger?fg:t.accent);}
    c.glyph(symbolFor(label),rect(13,y,28,36),14,danger?fg:s->hot==i?t.accent:t.sub);
    auto k=label.find_first_not_of(L" ●＋");
    c.text(k==wstring::npos?label:label.substr(k),rect(49,y,c.w-62,36),14,fg,s->hot==i||label.rfind(L"●",0)==0,true);
   }
   c.end();
  }
  EndPaint(h,&ps);return 0;
 }
 if(m==WM_TIMER&&w==1){InvalidateRect(h,nullptr,FALSE);return 0;}
 if(m==WM_CLOSE||m==WM_CANCELMODE||m==WM_DESTROY||(m==WM_ACTIVATE&&LOWORD(w)==WA_INACTIVE)){s->done=true;return 0;}
 if(m==WM_CAPTURECHANGED){s->down=-1;return 0;}
 if(m==WM_MOUSELEAVE){s->hot=-1;InvalidateRect(h,nullptr,FALSE);return 0;}
 if(m==WM_KEYDOWN){
  if(w==VK_ESCAPE)s->done=true;
  if(w==VK_RETURN&&s->hot>=0){s->result=a[s->hot].first;s->done=true;}
  if(w==VK_UP||w==VK_DOWN||w==VK_HOME||w==VK_END){
   bool backward=w==VK_UP||w==VK_END;
   int n=int(a.size()),j=(w==VK_HOME||w==VK_END||s->hot<0)?(backward?0:-1):s->hot;
   for(int k=0;k<n;k++){j=(j+(backward?-1:1)+n)%n;if(a[j].first)break;}
   s->hot=j;if(j<s->first||j>=s->limit)s->first=max(0,j-3);
   InvalidateRect(h,nullptr,FALSE);
  }
  return 0;
 }
 if(m==WM_MOUSEWHEEL){
  if(GET_WHEEL_DELTA_WPARAM(w)>0)s->first=max(0,s->first-3);
  else if(s->limit<int(a.size()))s->first+=min(3,int(a.size())-1-s->first);
  s->hot=s->down=-1;InvalidateRect(h,nullptr,FALSE);return 0;
 }
 if(m==WM_MOUSEMOVE||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP||m==WM_RBUTTONDOWN){
  float x=GET_X_LPARAM(l)/s->c.s;
  int i=x>=0&&x<s->c.w?s->at(GET_Y_LPARAM(l)/s->c.s):-1;
  if(m==WM_LBUTTONDOWN&&i>=0){s->down=i;SetCapture(h);}
  if(m==WM_LBUTTONUP){
   bool click=i>=0&&s->down==i&&GetCapture()==h;
   s->down=-1;if(GetCapture()==h)ReleaseCapture();
   if(click){s->result=a[i].first;s->done=true;}
  }
  if(m==WM_RBUTTONDOWN)s->done=true;
  if(i!=s->hot){
   s->hot=i;InvalidateRect(h,nullptr,FALSE);
   if(i>=0){TRACKMOUSEEVENT track{sizeof track,TME_LEAVE,h,0};TrackMouseEvent(&track);}
  }
  return 0;
 }
 return DefWindowProc(h,m,w,l);
}
}
int panelMenu(HWND owner,vector<pair<int,wstring>> items,POINT p,wstring heading,wstring detail,int graph=0,bool widget=false){
 if(menuActive||items.empty())return 0;
 Popup::State state;state.items=move(items);state.heading=move(heading);state.detail=move(detail);state.graph=graph;
 WNDCLASS wc{};wc.style=CS_DROPSHADOW;wc.lpfnWndProc=Popup::proc;wc.hInstance=GetModuleHandle(nullptr);
 wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpszClassName=L"ZoriDeskMenu";RegisterClass(&wc);
 HWND h=CreateWindowEx(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,wc.lpszClassName,L"ZoriDesk",WS_POPUP,p.x,p.y,1,1,owner,nullptr,wc.hInstance,&state);
 if(!h)return 0;
 MONITORINFO mi{sizeof mi};if(!GetMonitorInfo(MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST),&mi)){DestroyWindow(h);return 0;}
 auto b=mi.rcWork;float scale=GetDpiForWindow(h)/96.f;
 int width=min(int(b.right-b.left-12),int(354*scale)),height=min(int(b.bottom-b.top-16),int(ceilf((state.y(int(state.items.size()))+7)*scale)));
 int gap=max(4,int(lroundf(6*scale)));
 int x=MenuAnchor::left(p.x,width,b.left,b.right,6,widget);
 int y=MenuAnchor::top(p.y,height,b.top,b.bottom,gap,widget);
 menuActive=true;
 auto region=CreateRoundRectRgn(0,0,width+1,height+1,int(2*skinRadius(15)*scale),int(2*skinRadius(15)*scale));
 if(region&&!SetWindowRgn(h,region,FALSE))DeleteObject(region);
 SetWindowPos(h,HWND_TOPMOST,x,y,width,height,SWP_SHOWWINDOW);SetForegroundWindow(h);SetFocus(h);UpdateWindow(h);
 if(graph)SetTimer(h,1,1800,nullptr);
 MSG msg{};
 while(!state.done){
  auto r=GetMessage(&msg,nullptr,0,0);
  if(r<=0){if(!r)PostQuitMessage(int(msg.wParam));break;}
  if(msg.hwnd!=h&&(msg.message==WM_LBUTTONDOWN||msg.message==WM_RBUTTONDOWN))break;
  TranslateMessage(&msg);DispatchMessage(&msg);
 }
 bool restore=GetForegroundWindow()==h;
 if(IsWindow(h)){
  if(graph)KillTimer(h,1);
  DestroyWindow(h);
 }
 menuActive=false;
 if(owner==ov&&opened){if(restore)SetForegroundWindow(ov);else SetTimer(ov,2,150,nullptr);}
 return state.result;
}
int menu(HWND owner,vector<pair<int,wstring>> items,POINT p){
 return panelMenu(owner,move(items),p,L"",L"");
}
