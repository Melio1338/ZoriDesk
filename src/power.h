#pragma once
#include "paint.h"
#include <windowsx.h>
#include <powrprof.h>
#include <reason.h>
#pragma comment(lib,"powrprof.lib")

namespace ZoriDeskPower {
inline constexpr wchar_t className[]=L"ZoriDeskPower";
inline HWND window{};
inline Canvas view;
enum Item { None=-1, Lock, Suspend, Restart, Off, Close, Back, Accept };
enum class Page { Actions, Question, Error };
inline constexpr LabelSet<4> names={{L"Блокировка",L"Сон",L"Перезагрузка",L"Выключение"},{L"Lock",L"Sleep",L"Restart",L"Shut down"}};
inline constexpr PCWSTR icons[]={L"\uE72E",L"\uE708",L"\uE72C",L"\uE7E8"};
inline constexpr LabelSet<4> questions={{L"",L"Перейти в спящий режим?",L"Перезагрузить компьютер?",L"Выключить компьютер?"},{L"",L"Put this computer to sleep?",L"Restart this computer?",L"Shut down this computer?"}};
inline constexpr LabelSet<4> commands={{L"",L"Перейти в сон",L"Перезагрузить",L"Выключить"},{L"",L"Sleep",L"Restart",L"Shut down"}};
inline int selected=None,hover=None,pressed=None,focus=None;
inline Page page=Page::Actions;
inline DWORD errorCode=0;
inline UINT_PTR transition=1,armTimer=2;
inline ULONGLONG started=0,readyAt=0;
inline float reveal=1;
inline bool rendering=false;

// Enable only the caller's existing shutdown right, and restore its exact
// previous state immediately after Windows has accepted or denied the request.
inline DWORD request(int action){
 if(action==Lock)return LockWorkStation()?ERROR_SUCCESS:GetLastError();
 if(action<Suspend||action>Off)return ERROR_INVALID_PARAMETER;
 TOKEN_PRIVILEGES desired{},original{};
 desired.PrivilegeCount=1;
 desired.Privileges[0].Attributes=SE_PRIVILEGE_ENABLED;
 if(!LookupPrivilegeValueW(nullptr,SE_SHUTDOWN_NAME,&desired.Privileges[0].Luid))return GetLastError();
 HANDLE token{};
 if(!OpenProcessToken(GetCurrentProcess(),TOKEN_ADJUST_PRIVILEGES|TOKEN_QUERY,&token))return GetLastError();
 DWORD size=0;
 BOOL changed=AdjustTokenPrivileges(token,FALSE,&desired,sizeof original,&original,&size);
 DWORD result=GetLastError();
 if(changed&&result==ERROR_SUCCESS){
  // No force flags. Keep wake events enabled and never substitute hibernation.
  BOOL accepted=action==Suspend?SetSuspendState(FALSE,FALSE,FALSE):
    ExitWindowsEx(action==Restart?EWX_REBOOT:EWX_POWEROFF,SHTDN_REASON_MAJOR_OTHER|SHTDN_REASON_MINOR_OTHER|SHTDN_REASON_FLAG_PLANNED);
  if(!accepted){result=GetLastError();if(!result)result=ERROR_GEN_FAILURE;}
  if(original.PrivilegeCount)AdjustTokenPrivileges(token,FALSE,&original,0,nullptr,nullptr);
 }else if(!result)result=ERROR_PRIVILEGE_NOT_HELD;
 CloseHandle(token);
 return result;
}
inline void dismiss(){
 if(!window)return;
 KillTimer(window,transition);KillTimer(window,armTimer);
 if(GetCapture()==window)ReleaseCapture();
 selected=hover=pressed=focus=None;readyAt=0;page=Page::Actions;
 if(IsWindowVisible(window))ShowWindow(window,SW_HIDE);
 view.release();
}
inline void destroy(){
 if(!window)return;
 dismiss();DestroyWindow(window);window=nullptr;
 UnregisterClassW(className,GetModuleHandleW(nullptr));
}
inline Box button(int i){
 if(i==Close)return rect(view.w-48,14,32,32);
 if(powerDesign()==5){
  float cx=view.w/2,cy=view.h/2;
  if(i==Accept)return rect(cx+6,cy+44,196,48);
  if(i==Back)return rect(cx-(page==Page::Error?98.f:202.f),cy+44,196,48);
  bool grid=view.w<740&&view.h>530;
  float pitch=min(205.f,(view.w-36)/(grid?2:4));
  return rect(cx+((grid?i%2:i)-(grid?1.f:2.f))*pitch+7,cy+(grid?(i/2)*164.f-132:-60),pitch-14,grid?150.f:172.f);
 }
 if(i==Accept)return rect(view.w/2+6,view.h-68,view.w/2-30,44);
 if(i==Back)return page==Page::Error?rect(view.w/2-92,view.h-68,184,44):
                                      rect(24,view.h-68,view.w/2-30,44);
 int layout=powerDesign();
 if(layout==1)return rect(18+(i%2)*233.f,60+(i/2)*73.f,226,66);
 if(layout==2)return rect(18,57+i*38.f,view.w-36,36);
 if(layout==3){
  float pitch=(view.w-28)/4;
  return rect(18+i*pitch,62,pitch-8,144);
 }
 if(layout==4)return rect(196,57+i*38.f,view.w-214,35);
 float step=(view.w-32)/4;
 return rect(16+i*step,66,step,130);
}
inline int hit(float x,float y){
 if(inside(button(Close),x,y))return Close;
 if(page==Page::Actions){
  for(int i=Lock;i<=Off;i++)if(inside(button(i),x,y))return i;
 }else{
  if(inside(button(Back),x,y))return Back;
  if(page==Page::Question&&inside(button(Accept),x,y))return Accept;
 }
 return None;
}
inline void animate(){
 BOOL allow=TRUE;
 SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&allow,0);
 KillTimer(window,transition);started=GetTickCount64();
 reveal=prefs.animations&&allow&&SetTimer(window,transition,12,nullptr)?0.f:1.f;
 InvalidateRect(window,nullptr,FALSE);
}
inline bool armed(){return page==Page::Question&&readyAt&&GetTickCount64()>=readyAt;}
inline bool enabled(int i){
 return i!=None&&(i!=Accept||armed());
}
inline void paint(){
 auto t=palette();auto& c=view;
 if(!c.begin(window,powerDesign()==5?t.back:t.card,powerDesign()==5)){rendering=false;return;}
 if(powerDesign()!=5)c.surface(rect(0,0,c.w,c.h),skinRadius(25),t.accent,.1f);
 unsigned alert=t.light?0xb12131:0xff9292;
 auto ring=[&](int i,Box b,float radius){
  if(i==focus)c.line(pad(b,-3),radius+3,t.accent,2.f);
 };
 auto highlight=[&](int i,Box b,float radius,unsigned fg){
  if(hover==i&&enabled(i))c.fill(b,radius,fg,pressed==i?.20f:.10f);
  ring(i,b,radius);
 };
 c.rt->DrawRoundedRectangle(D2D1::RoundedRect(rect(.6f,.6f,c.w-1.2f,c.h-1.2f),skinRadius(25),skinRadius(25)),c.color(t.ink,.13f),1);
 auto x=button(Close);
 c.fill(x,16,t.ink,.08f);highlight(Close,x,16,t.ink);c.glyph(L"\uE711",x,13,t.ink);
 if(page==Page::Actions){
  if(powerDesign()==5){
   float base=button(0).top;
   SYSTEMTIME now{};GetLocalTime(&now);wchar_t time[8];swprintf_s(time,L"%02d:%02d",now.wHour,now.wMinute);
   c.text(time,rect(0,base-120,c.w,76),58,t.ink,true);
   c.text(ZL(L"Питание",L"Power"),rect(0,base-46,c.w,30),18,t.sub);
   c.text(ZL(L"Esc  ·  Вернуться на рабочий стол",L"Esc  ·  Return to desktop"),rect(0,c.h-64,c.w,36),15,t.sub);
  }else c.text(ZL(L"Питание",L"Power"),rect(58,19,c.w-116,34),21,t.ink,true);
  int layout=powerDesign();
  auto primary=[&](int i){return i==Off?alert:t.accent;};
  int active=hover>=Lock&&hover<=Off?hover:focus>=Lock&&focus<=Off?focus:None;
  if(layout==4){
   // The illustration reflects the highlighted row but is never clickable.
   auto tone=primary(active);
   float y=118+9*(1-reveal),radius=39+7*reveal;
   c.fill(rect(18,57,162,149),skinRadius(20),tone,.08f);
   c.fill(rect(99-radius,y-radius,2*radius,2*radius),radius,tone,.11f);
   c.fill(rect(65,y-34,68,68),34,tone,.17f);
   c.glyph(active==None?L"\uE945":icons[active],rect(65,y-34,68,68),31,active==Off?alert:t.ink);
   c.text(active==None?ZL(L"Питание",L"Power"):names[active],rect(23,166,152,28),15,t.ink,true);
  }
  for(int i=Lock;i<=Off;i++){
   auto b=button(i);
   float shift=(1-reveal)*(7.f+1.8f*i);
   float cx=b.left+width(b)*.5f;
   if(layout==5){
    auto tone=primary(i);bool hot=active==i;
    b.top+=shift*2;b.bottom+=shift*2;
    float cy=b.top+height(b)*.40f;
    c.fill(b,24,t.card);c.surface(b,24,t.accent,hot?.18f:.08f);c.fill(b,24,tone,hot?.17f:.045f);
    if(hot)c.line(pad(b,1),23,tone,2);
    c.fill(rect(cx-34,cy-34,68,68),34,tone,hot?.23f:.1f);
    c.glyph(icons[i],rect(cx-34,cy-34,68,68),pressed==i?25:31,tone);
    c.text(names[i],rect(b.left,b.bottom-53,width(b),30),width(b)<145?13:16,t.ink,true);
    continue;
   }
   if(layout==3){
    auto tone=primary(i);
    bool hot=active==i,down=pressed==i&&hover==i;
    float r=skinRadius(20);
    c.fill(b,r,tone,hot?.18f:.075f);
    if(down)c.fill(b,r,tone,.12f);
    ring(i,b,r);
    float size=down?46.f:hot?54.f:50.f;
    auto disc=rect(cx-size/2,b.top+45+shift-size/2,size,size);
    c.fill(disc,size/2,tone,hot?1.f:.15f);
    c.glyph(icons[i],disc,24,hot?accentInk(tone):i==Off?alert:t.ink);
    c.text(names[i],rect(b.left+2,b.top+79+shift,width(b)-4,28),14,t.ink,true);
    float bar=hot?34.f:14.f;
    c.fill(rect(cx-bar/2,b.bottom-21,bar,4),2,tone,hot?1.f:.48f);
    continue;
   }
   if(layout==4){
    auto tone=primary(i);
    bool hot=active==i;
    float r=skinRadius(12);
    c.fill(b,r,hot?tone:t.ink,hot?.16f:.05f);
    if(pressed==i&&hover==i)c.fill(b,r,tone,.10f);
    ring(i,b,r);
    c.glyph(icons[i],rect(b.left+5+shift,b.top,36,height(b)),17,i==Off?alert:t.ink);
    c.text(names[i],rect(b.left+46+shift,b.top,width(b)-91,height(b)),14,i==Off?alert:t.ink,true,true);
    if(hot)c.glyph(L"\uE76C",rect(b.right-32,b.top,26,height(b)),11,t.ink);
    continue;
   }
   if(layout!=0){
    bool tiles=layout==1;
    auto color=i==Off?alert:t.ink;
    b.top+=shift;b.bottom+=shift;
    float r=skinRadius(tiles?16.f:10.f);
    c.fill(b,r,i==Off?alert:t.ink,tiles?.075f:.042f);highlight(i,b,r,color);
    Box icon=rect(b.left+9,b.top,tiles?48.f:32.f,height(b));
    if(tiles)c.fill(pad(icon,4),skinRadius(15),color,.06f);
    c.glyph(icons[i],icon,tiles?23:17,color);
    c.text(names[i],rect(icon.right+9,b.top,b.right-icon.right-35,height(b)),15,color,true,true);
    c.glyph(L"\uE76C",rect(b.right-31,b.top,26,height(b)),11,t.sub);
    continue;
   }
   Box disc=rect(cx-37,76+shift,74,74);
   bool down=hover==i&&pressed==i;
   unsigned fg=i==Off?alert:t.ink;
   if(down)disc=pad(disc,2);
   c.fill(disc,37,fg,i==Off?.13f:.08f);
   highlight(i,disc,37,fg);
   c.glyph(icons[i],disc,down?27:30,fg);
   c.text(names[i],rect(b.left,161+shift,width(b),27),14,t.ink,true);
  }
 }else{
  bool failed=page==Page::Error;
  unsigned color=failed||selected==Off?alert:t.ink;
  float dy=powerDesign()==5?c.h/2-112:0;
  if(powerDesign()==5)c.fill(rect(c.w/2-235,dy-16,470,250),28,t.card);
  auto disc=rect(c.w/2-28,17+dy,56,56);
  c.fill(disc,28,color,.11f);
  c.glyph(failed?L"\uE7BA":icons[selected],disc,25,color);
  c.text(failed?ZL(L"Не удалось выполнить действие",L"Action failed"):questions[selected],rect(20,79+dy,c.w-40,32),20,t.ink,true);
  wstring message;
  if(failed){
   if(errorCode==ERROR_NOT_ALL_ASSIGNED||errorCode==ERROR_PRIVILEGE_NOT_HELD||errorCode==ERROR_ACCESS_DENIED)
    message=ZL(L"Для этого действия недостаточно прав.",L"You do not have permission to do this.");
   else if(selected==Suspend&&errorCode==ERROR_NOT_SUPPORTED)message=ZL(L"Спящий режим недоступен на этом компьютере.",L"Sleep is unavailable on this computer.");
   else message=ZL(L"Windows отклонила запрос. Код ошибки ",L"Windows denied the request. Error code ")+to_wstring(errorCode)+L".";
  }else if(selected==Suspend)message=ZL(L"Открытые приложения останутся в памяти.",L"Your apps will stay open.");
  else message=ZL(L"Сохраните изменения в открытых приложениях.",L"Save changes in your open applications.");
  c.text(message,rect(16,113+dy,c.w-32,26),14,t.sub);
  auto left=button(Back);
  c.fill(left,skinRadius(22),t.ink,.09f);highlight(Back,left,skinRadius(22),t.ink);
  c.text(failed?ZL(L"Назад",L"Back"):ZL(L"Отмена",L"Cancel"),left,15,t.ink,true);
  if(!failed){
   auto right=button(Accept);
   unsigned bg=selected==Off?0xc6283b:t.accent;
   unsigned ink=accentInk(bg);
   c.fill(right,skinRadius(22),bg);highlight(Accept,right,skinRadius(22),ink);
   c.text(commands[selected],right,15,ink,true);
   if(!armed())c.fill(right,skinRadius(22),t.card,.46f);
  }
 }
 if(reveal<1)c.fill(rect(0,0,c.w,c.h),0,t.card,(1-reveal)*.65f);
 c.end();rendering=!!c.rt;
}
inline void activate(int i){
 if(!window||!IsWindowVisible(window)||GetForegroundWindow()!=window||!rendering||!enabled(i))return;
 if(i==Close){dismiss();return;}
 if(i==Back){
  KillTimer(window,armTimer);page=Page::Actions;readyAt=0;
  focus=focus==None?None:selected;selected=hover=pressed=None;
  animate();return;
 }
 if(page==Page::Actions&&i>=Suspend&&i<=Off){
  selected=i;page=Page::Question;hover=pressed=None;focus=Back;
  UINT guard=max(380u,GetDoubleClickTime());
  readyAt=GetTickCount64()+guard;
  SetTimer(window,armTimer,guard+16,nullptr);
  animate();return;
 }
 if(page==Page::Actions&&i==Lock)selected=Lock;
 else if(i!=Accept||!armed()||selected<Suspend||selected>Off)return;
 // Disarm before dispatch so a queued second release cannot trigger a request.
 readyAt=0;pressed=hover=focus=None;
 DWORD result=request(selected);
 if(!result){dismiss();return;}
 if(!IsWindowVisible(window))return;
 errorCode=result;page=Page::Error;focus=Back;animate();
}
inline void navigate(bool backwards){
 int first=page==Page::Actions?Lock:Back;
 int last=page==Page::Actions?Off:page==Page::Question?Accept:Back;
 if(focus==None||focus==Close)focus=backwards?last:first;
 else if(focus==(backwards?first:last))focus=Close;
 else focus+=backwards?-1:1;
 hover=None;InvalidateRect(window,nullptr,FALSE);
}
inline int actionFocus(int current,WPARAM key,int layout){
 if(key==VK_HOME)return Lock;
 if(key==VK_END)return Off;
 bool reverse=key==VK_LEFT||key==VK_UP;
 if(current<Lock||current>Off)return reverse?Off:Lock;
 // Keep the cursor in the same row/column of the two-by-two grid.
 if(layout==1||(layout==5&&view.w<740&&view.h>530))return current^((key==VK_UP||key==VK_DOWN)?2:1);
 return (current+(reverse?3:1))%4;
}
inline LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){
  PAINTSTRUCT ps;BeginPaint(h,&ps);if(IsWindowVisible(h))paint();EndPaint(h,&ps);return 0;
 }
 if(m==WM_CLOSE||m==WM_DISPLAYCHANGE||(m==WM_ACTIVATE&&LOWORD(w)==WA_INACTIVE)||(m==WM_KEYDOWN&&w==VK_ESCAPE)){
  dismiss();return 0;
 }
 if(m==WM_TIMER&&w==transition){
  float d=1.f-min(1.f,float(GetTickCount64()-started)*prefs.speed/15800.f);
  reveal=1-d*d*d;
  if(!d)KillTimer(h,transition);
  InvalidateRect(h,nullptr,FALSE);return 0;
 }
 if(m==WM_TIMER&&w==armTimer){
  if(armed()||page!=Page::Question)KillTimer(h,armTimer);
  InvalidateRect(h,nullptr,FALSE);return 0;
 }
 if(m==WM_KEYDOWN){
  if((l&(1LL<<30))||pressed!=None)return 0;
  if(page==Page::Actions&&(w==VK_HOME||w==VK_END||w==VK_LEFT||w==VK_RIGHT||w==VK_UP||w==VK_DOWN)){
   focus=actionFocus(focus,w,powerDesign());hover=None;InvalidateRect(h,nullptr,FALSE);
  }
  else if(w==VK_LEFT||w==VK_UP)navigate(true);
  else if(w==VK_RIGHT||w==VK_DOWN||w==VK_TAB)navigate(w==VK_TAB&&(GetKeyState(VK_SHIFT)&0x8000));
  else if(w==VK_SPACE||w==VK_RETURN)activate(focus);
  else if(w==VK_BACK&&page!=Page::Actions)activate(Back);
  return 0;
 }
 if(m==WM_MOUSELEAVE){hover=None;InvalidateRect(h,nullptr,FALSE);return 0;}
 if(m==WM_CAPTURECHANGED){pressed=None;InvalidateRect(h,nullptr,FALSE);return 0;}
 if(m==WM_MOUSEMOVE||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP){
  int i=hit(GET_X_LPARAM(l)/view.s,GET_Y_LPARAM(l)/view.s);
  if(i!=hover){
   hover=i;TRACKMOUSEEVENT t{sizeof t,TME_LEAVE,h,0};TrackMouseEvent(&t);
   InvalidateRect(h,nullptr,FALSE);
  }
  if(m==WM_LBUTTONDOWN){
   focus=None;
   if(enabled(i)){pressed=i;SetCapture(h);}
   InvalidateRect(h,nullptr,FALSE);
  }else if(m==WM_LBUTTONUP){
   bool click=i!=None&&i==pressed&&GetCapture()==h;pressed=None;
   if(GetCapture()==h)ReleaseCapture();
   if(click)activate(i);
  }
  return 0;
 }
 return DefWindowProcW(h,m,w,l);
}
inline void show(POINT anchor){
 if(window&&IsWindowVisible(window)){dismiss();return;}
 MONITORINFO info{sizeof info};
 if(!GetMonitorInfoW(MonitorFromPoint(anchor,MONITOR_DEFAULTTONEAREST),&info))return;
 RECT b=powerDesign()==5?info.rcMonitor:info.rcWork;
 if(!window){
  WNDCLASSW wc{};wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=className;
  wc.style=CS_DROPSHADOW;wc.lpfnWndProc=proc;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
  if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;
  window=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW,className,ZL(L"Питание",L"Power"),WS_POPUP,
    anchor.x,anchor.y,1,1,nullptr,nullptr,wc.hInstance,nullptr);
  if(!window)return;
 }
 SetWindowPos(window,nullptr,(b.left+b.right)/2,(b.top+b.bottom)/2,1,1,SWP_NOACTIVATE|SWP_NOZORDER);
 float s=GetDpiForWindow(window)/96.f;view.s=s;
 int w=int(roundf(496*s)),h=int(roundf(224*s)),radius=int(roundf(2*skinRadius(26)*s));
 if(powerDesign()==5){w=b.right-b.left;h=b.bottom-b.top;radius=0;}
 HRGN region=CreateRoundRectRgn(0,0,w+1,h+1,radius,radius);
 if(region&&!SetWindowRgn(window,region,FALSE))DeleteObject(region);
 selected=hover=pressed=focus=None;page=Page::Actions;readyAt=0;rendering=false;
 animate();
 SetWindowPos(window,HWND_TOPMOST,(b.left+b.right-w)/2,(b.top+b.bottom-h)/2,w,h,SWP_SHOWWINDOW);
 SetForegroundWindow(window);SetFocus(window);
 InvalidateRect(window,nullptr,FALSE);UpdateWindow(window);
}
inline void show(){POINT p{};GetCursorPos(&p);show(p);}
}
