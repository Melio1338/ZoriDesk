#pragma once
#include "hubdata.h"
namespace Hub {
inline HWND window{};
inline Canvas cv;
inline vector<Row> rows,events;
inline vector<int> visible;
inline vector<wstring> tabs;
inline int tab=0,page=0,selected=0,offset=0,capacity=8,hover=-1,status=0,wheel=0;
inline wstring query,feedback;
inline shared_ptr<Result> pending;
inline atomic<int> workers{0};
inline float mark=0,from=0,slide=0;
inline ULONGLONG start=0;
inline bool tracking=false;
struct Target{Box box;int key;};
inline vector<Target> targets;
inline void redraw(){if(window)InvalidateRect(window,nullptr,FALSE);}
inline void close(){if(window)DestroyWindow(window);}
inline void message(wstring text){feedback=move(text);SetTimer(window,3,2000,nullptr);redraw();}
inline void filter(){
 visible.clear();
 for(int i=0;i<int(rows.size());i++)if(match(rows[i],query))visible.push_back(i);
 selected=offset=0;hover=-1;redraw();
}
inline void notice(PCWSTR title,PCWSTR body){
 SYSTEMTIME t;GetLocalTime(&t);wchar_t time[16];swprintf_s(time,L"%02d:%02d",t.wHour,t.wMinute);
 Row r{body,wstring(title)+L"   ·   "+time};
 events.insert(events.begin(),r);if(events.size()>50)events.pop_back();
 if(window&&page==2){rows.insert(rows.begin(),r);if(rows.size()>110)rows.pop_back();filter();}
}
inline wstring place(int n){
 if(!n)return {};
 static const KNOWNFOLDERID* ids[]={&FOLDERID_Desktop,&FOLDERID_Downloads,&FOLDERID_Documents,&FOLDERID_Pictures,&FOLDERID_Profile};
 PWSTR p=nullptr;if(FAILED(SHGetKnownFolderPath(*ids[n-1],KF_FLAG_DONT_VERIFY,nullptr,&p)))return {};
 wstring s(p);CoTaskMemFree(p);return s;
}
inline void stop(){
 if(pending)pending->cancel=true;
 pending.reset();if(window)KillTimer(window,1);
}
inline void refresh(bool reset=true){
 stop();feedback.clear();status=0;if(reset)query.clear();wheel=0;
 rows=page==2?events:vector<Row>{};filter();
 wstring path=page==0?tabs[tab]:L"";
 if(!page&&path.empty()){
  auto mask=GetLogicalDrives();
  for(int i=0;i<26;i++)if(mask&(1u<<i)){
   wstring root=L"A:\\";root[0]+=wchar_t(i);
   rows.push_back({root,L"",root,true});
  }
  filter();return;
 }
 if(workers>=4){status=5;return;}
 auto job=make_shared<Result>();pending=job;++workers;
 try{
  thread([job,path,mode=page]{
   try{if(mode)windowsFeed(*job,mode==1);else list(*job,path);}
   catch(...){job->status=mode?4:1;}
   job->ready=true;--workers;
  }).detach();
 }catch(...){--workers;pending.reset();status=5;return;}
 SetTimer(window,1,25,nullptr);
}
inline void animate(bool show){
 BOOL effects=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&effects,0);
 from=mark;start=GetTickCount64();slide=show?14.f:0.f;
 if(!effects||!prefs.animations||!SetTimer(window,2,15,nullptr)){mark=float(page);slide=0;start=0;}
}
inline void change(int n,bool show=false){
 page=n;if(show)mark=float(page);animate(show);refresh();
}
inline void navigate(const wstring& path,bool extra=false){
 if(extra&&tabs.size()>=4){message(ZL(L"До четырёх вкладок",L"Up to four tabs"));return;}
 if(extra){tabs.push_back(path);tab=int(tabs.size())-1;}else tabs[tab]=path;
 refresh();
}
inline void removeTab(){
 if(tabs.size()<2){close();return;}
 tabs.erase(tabs.begin()+tab);tab=min(tab,int(tabs.size())-1);refresh();
}
inline void choose(int index){
 selected=clamp(index,0,max(0,int(visible.size())-1));
 offset=clamp(offset,max(0,selected-capacity+1),selected);redraw();
}
inline void copy(const wstring& value){
 message(Finder::copyText(value)?ZL(L"Скопировано",L"Copied"):ZL(L"Буфер занят",L"Clipboard busy"));
}
inline shared_ptr<atomic<int>> transfer;
inline void copyToTab(const Row& r,int index){
 if(transfer||index<0||index>=int(tabs.size())||tabs[index].empty())return;
 auto dest=tabs[index];
 auto source=r.path;
 if(!_wcsicmp(dest.c_str(),tabs[tab].c_str())||!_wcsicmp(dest.c_str(),source.c_str())||
    (r.dir&&_wcsnicmp(join(source,L"").c_str(),dest.c_str(),source.size()+1)==0)){
  message(ZL(L"Выберите другую папку",L"Choose a different folder"));return;
 }
 transfer=make_shared<atomic<int>>(0);
 try{
  thread([task=transfer,source=move(source),dest=move(dest)]()mutable{
   if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))){*task=-1;return;}
   source.push_back(0);dest.push_back(0);
   SHFILEOPSTRUCTW op{};op.wFunc=FO_COPY;op.pFrom=source.c_str();op.pTo=dest.c_str();
   op.fFlags=FOF_RENAMEONCOLLISION|FOF_ALLOWUNDO|FOF_NOCONFIRMMKDIR;
   int result=SHFileOperationW(&op);
   *task=result||op.fAnyOperationsAborted?-1:1;
   CoUninitialize();
  }).detach();
  SetTimer(control,494,300,nullptr);message(ZL(L"Копирование…",L"Copying…"));
 }catch(...){transfer.reset();message(ZL(L"Не удалось начать копирование",L"Could not start copying"));}
}
inline void progress(){
 if(!transfer||transfer->load()!=0){
  KillTimer(control,494);if(!transfer)return;
  bool ok=*transfer==1;transfer.reset();
  PCWSTR text=ok?ZL(L"Копирование завершено",L"Copy finished"):ZL(L"Копирование прервано",L"Copy interrupted");
  notice(ZL(L"Файлы",L"Files"),text);
  if(window&&!page){refresh(false);message(text);}
 }
}
inline void activate(bool extra=false){
 if(selected>=int(visible.size()))return;
 auto r=rows[visible[selected]];
 if(page){copy(r.name);return;}
 if(r.dir){navigate(r.path,extra);return;}
 if(INT_PTR(ShellExecuteW(window,L"open",r.path.c_str(),nullptr,tabs[tab].c_str(),SW_SHOWNORMAL))<=32)
  message(ZL(L"Не удалось открыть файл",L"Cannot open this file"));
}
inline int hit(int x,int y){
 for(auto& t:targets)if(inside(t.box,x/cv.s,y/cv.s))return t.key;
 return -1;
}
inline wstring label(const wstring& path){
 if(path.empty())return ZL(L"Диски",L"Drives");
 if(path.size()<=3)return path;
 return path.substr(path.find_last_of(L'\\')+1);
}
inline void draw(){
 auto p=ZoriDeskPreferences::colors();
 if(!cv.begin(window,p.bg))return;
 targets.clear();
 float w=cv.w,h=cv.h,y=14+slide;
 auto button=[&](int id,Box b,PCWSTR text,bool glyph=false,bool active=false){
  targets.push_back({b,id});
  if(active||hover==id)cv.fill(b,9,active?p.accent:p.fg,active?.20f:.08f);
  if(glyph)cv.glyph(text,b,15,p.fg);else cv.text(text,pad(b,3),13,p.fg,active);
 };
 float col=(w-104)/3;
 cv.fill(rect(14,y,col*3,40),13,p.card);
 cv.fill(rect(18+mark*col,y+4,col-8,32),10,p.accent,.24f);
 button(0,rect(14,y,col,40),ZL(L"Файлы",L"Files"));
 button(1,rect(14+col,y,col,40),ZL(L"Буфер обмена",L"Clipboard"));
 button(2,rect(14+2*col,y,col,40),ZL(L"Уведомления",L"Notifications"));
 button(3,rect(w-80,y,34,40),L"\uE72C",true);
 button(4,rect(w-44,y,34,40),L"\uE8BB",true);
 y+=52;
 float left=16;
 if(!page){
  float tw=(w-98)/4;
  for(int i=0;i<int(tabs.size());i++)button(20+i,rect(16+tw*i,y,tw-4,30),label(tabs[i]).c_str(),false,i==tab);
  if(tabs.size()<4)button(24,rect(16+tw*tabs.size(),y,30,30),L"\uE710",true);
  if(tabs.size()>1)button(25,rect(w-48,y,30,30),L"\uE8BB",true);
  y+=40;
  button(5,rect(14,y,32,32),L"\uE74A",true);
  button(6,rect(w-50,y,32,32),L"\uE8C8",true);
  auto path=tabs[tab];if(path.empty())path=label(path);
  int limit=max(12,int((w-118)/8));if(int(path.size())>limit)path=L"…"+path.substr(path.size()-limit);
  cv.text(path,rect(54,y,w-110,32),13,p.sub,false,true);
  y+=42;
  PCWSTR places[]={ZL(L"Диски",L"Drives"),ZL(L"Рабочий стол",L"Desktop"),ZL(L"Загрузки",L"Downloads"),ZL(L"Документы",L"Documents"),ZL(L"Изображения",L"Pictures"),ZL(L"Мой профиль",L"Home")};
  PCWSTR symbols[]={L"\uE7F4",L"\uE770",L"\uE896",L"\uE8A5",L"\uEB9F",L"\uE80F"};
  for(int i=0;i<6;i++){
   auto b=rect(12,y+i*39,150,35);targets.push_back({b,10+i});
   if(hover==10+i)cv.fill(b,9,p.chips);
   cv.glyph(symbols[i],rect(14,b.top,32,35),15,p.sub);
   cv.text(places[i],rect(49,b.top,111,35),13,p.fg,false,true);
  }
  left=174;
 }
 float width=w-left-16;
 cv.fill(rect(left,y,width,38),12,p.card);
 cv.glyph(L"\uE721",rect(left+4,y,34,38),15,p.sub);
 cv.text(query.empty()?ZL(L"Начните печатать для поиска",L"Type to search"):query,rect(left+40,y,width-78,38),14,query.empty()?p.sub:p.fg,false,true);
 if(!query.empty())button(7,rect(w-51,y,32,38),L"\uE894",true);
 y+=48;
 float rh=page?65.f:41.f;
 capacity=max(1,int((h-y-51)/rh));
 offset=clamp(offset,0,max(0,int(visible.size())-capacity));
 for(int i=offset;i<min(int(visible.size()),offset+capacity);++i){
  auto& r=rows[visible[i]];auto b=rect(left,y,width-6,rh-4);
  targets.push_back({b,100+i});
  if(i==selected||hover==100+i||page)cv.fill(b,10,i==selected?p.accent:hover==100+i?p.chips:p.card,i==selected?.19f:1.f);
  if(i==selected)cv.fill(rect(left+2,y+9,3,rh-22),1.5f,p.accent);
  if(page){
   auto line=r.name.substr(0,320);for(auto& ch:line)if(ch<32)ch=' ';
   cv.text(page==1?r.detail+ZL(L" симв.",L" chars"):r.detail,rect(left+16,y+5,width-68,20),12,p.sub,true,true);
   cv.text(line,rect(left+16,y+25,width-68,30),15,p.fg,false,true);
   cv.glyph(L"\uE8C8",rect(w-62,y,36,60),15,p.sub);
  }else{
   cv.glyph(r.dir?L"\uE8B7":L"\uE8A5",rect(left+7,y,34,37),17,r.dir?0xE2B55D:p.sub);
   cv.text(r.name,rect(left+44,y,width-136,37),14,p.fg,false,true);
   cv.text(r.detail,rect(w-110,y,86,37),12,p.sub);
  }
  y+=rh;
 }
 if(visible.size()>size_t(capacity)){
  float rail=capacity*rh;
  cv.fill(rect(w-17,y-rail+rail*offset/visible.size(),3,max(10.f,rail*capacity/visible.size())),2,p.sub,.6f);
 }
 if(visible.empty())cv.text(pending?ZL(L"Загрузка…",L"Loading…"):!query.empty()?ZL(L"Ничего не найдено",L"No matches"):page==2?ZL(L"Нет уведомлений",L"No notifications"):page?ZL(L"Нет записей с текстом",L"No text entries"):ZL(L"Здесь пусто",L"Empty folder"),rect(left,y+28,width,38),16,p.sub);
 wstring hint=page==1?ZL(L"Нажмите на запись, чтобы скопировать текст",L"Click an entry to copy text"):page?ZL(L"Уведомления за этот сеанс",L"Notifications this session"):ZL(L"Enter  Открыть     Ctrl+C  Путь     Ctrl+T  Вкладка",L"Enter  Open     Ctrl+C  Path     Ctrl+T  Tab");
 if(status==1)hint=ZL(L"Некоторые файлы недоступны",L"Could not read all files");
 if(status==2)hint=ZL(L"Показаны первые 20 000 элементов",L"First 20,000 items shown");
 if(status==3)hint=ZL(L"Включите журнал буфера обмена Windows через Win + V",L"Enable Windows clipboard history with Win + V");
 if(status==4)hint=page==2?ZL(L"Только ZoriDesk · нет доступа к уведомлениям Windows",L"ZoriDesk only · Windows notifications unavailable"):ZL(L"Нет доступа к журналу Windows",L"Windows history unavailable");
 if(status==5)hint=ZL(L"Занято · обновите через F5",L"Busy · press F5 to retry");
 if(!feedback.empty())hint=feedback;
 cv.text(hint,rect(18,h-42,w-155,32),12,p.sub,false,true);
 if(page==2&&!events.empty())button(8,rect(w-137,h-42,121,32),ZL(L"Очистить свои",L"Clear local"));
 else cv.text(to_wstring(visible.size()),rect(w-110,h-42,92,32),13,p.sub,true);
 cv.end();
}
inline LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{PAINTSTRUCT ps;BeginPaint(h,&ps);draw();EndPaint(h,&ps);return 0;}
 case WM_DPICHANGED:{auto r=(RECT*)l;SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;}
 case WM_DESTROY:
  stop();rows.clear();visible.clear();query.clear();targets.clear();tracking=false;cv.release();window=nullptr;return 0;
 case WM_ACTIVATE:if(LOWORD(w)==WA_INACTIVE&&page==1)PostMessage(h,WM_CLOSE,0,0);break;
 case WM_TIMER:
  if(w==1&&pending&&pending->ready){
   auto done=move(pending);KillTimer(h,1);status=done->status;
   for(auto& row:done->rows)rows.push_back(move(row));filter();
  }else if(w==2){
   float t=min(1.f,(GetTickCount64()-start)/170.f),k=(1-t)*(1-t)*(1-t);
   mark=page+(from-page)*k;slide*=min(1.f,k+.25f);
   if(t>=1){slide=0;KillTimer(h,2);}redraw();
  }else if(w==3){KillTimer(h,3);feedback.clear();redraw();}
  return 0;
 case WM_MOUSEMOVE:{
  if(!tracking){TRACKMOUSEEVENT e{sizeof e,TME_LEAVE,h,0};tracking=TrackMouseEvent(&e)!=0;}
  int key=hit(GET_X_LPARAM(l),GET_Y_LPARAM(l));if(key!=hover){hover=key;redraw();}return 0;
 }
 case WM_MOUSELEAVE:tracking=false;hover=-1;redraw();return 0;
 case WM_MOUSEWHEEL:{
  wheel+=GET_WHEEL_DELTA_WPARAM(w);int steps=wheel/WHEEL_DELTA;wheel%=WHEEL_DELTA;
  offset=clamp(offset-steps*3,0,max(0,int(visible.size())-capacity));
  selected=clamp(selected,offset,offset+capacity-1);hover=-1;redraw();return 0;
 }
 case WM_RBUTTONUP:{
  int index=hit(GET_X_LPARAM(l),GET_Y_LPARAM(l))-100;
  if(page||index<0||index>=int(visible.size()))return 0;
  choose(index);Row r=rows[visible[index]];
  POINT pt{};GetCursorPos(&pt);
  vector<pair<int,wstring>> opts={{1,ZL(L"Открыть",L"Open")},{2,ZL(L"Копировать путь",L"Copy path")}};
  if(r.dir)opts.push_back({3,ZL(L"Открыть в новой вкладке",L"Open in new tab")});
  if(!transfer&&r.path.size()>3)for(int i=0;i<int(tabs.size());i++)if(i!=tab&&!tabs[i].empty())
   opts.push_back({10+i,wstring(ZL(L"Копировать в  ·  ",L"Copy to  ·  "))+label(tabs[i])});
  int choice=menu(h,opts,pt);
  if(!window||page)return 0;
  if(choice==1&&selected<int(visible.size())&&rows[visible[selected]].path==r.path)activate();
  if(choice==2)copy(r.path);
  if(choice==3)navigate(r.path,true);
  if(choice>=10)copyToTab(r,choice-10);
  return 0;
 }
 case WM_LBUTTONDBLCLK:case WM_LBUTTONDOWN:case WM_MBUTTONDOWN:{
  int id=hit(GET_X_LPARAM(l),GET_Y_LPARAM(l));
  if(id>=100&&id-100<int(visible.size())){
   choose(id-100);
   if(page||m==WM_LBUTTONDBLCLK||(m==WM_MBUTTONDOWN&&rows[visible[selected]].dir))activate(m==WM_MBUTTONDOWN);
   return 0;
  }
  if(m!=WM_LBUTTONDOWN||id<0)return 0;
  if(id<3)change(id);
  else if(id==3)refresh(false);
  else if(id==4)close();
  else if(id==5)navigate(parent(tabs[tab]));
  else if(id==6&&!tabs[tab].empty())copy(tabs[tab]);
  else if(id==7){query.clear();filter();}
  else if(id==8){events.clear();refresh();}
  else if(id>=10&&id<16)navigate(place(id-10));
  else if(id>=20&&id<24&&id-20<int(tabs.size())){tab=id-20;refresh();}
  else if(id==24)navigate(tabs[tab],true);
  else if(id==25)removeTab();
  return 0;
 }
 case WM_KEYDOWN:{
  bool ctrl=(GetKeyState(VK_CONTROL)&0x8000)!=0;
  if(w==VK_ESCAPE){if(query.empty())close();else{query.clear();filter();}}
  else if(w==VK_F5)refresh(false);
  else if(w==VK_BACK){if(!query.empty()){query.pop_back();filter();}else if(!page)navigate(parent(tabs[tab]));}
  else if(w==VK_UP||w==VK_DOWN)choose(selected+(w==VK_UP?-1:1));
  else if(w==VK_NEXT||w==VK_PRIOR)choose(selected+(w==VK_PRIOR?-capacity:capacity));
  else if(w==VK_HOME||w==VK_END)choose(w==VK_HOME?0:int(visible.size())-1);
  else if(w==VK_RETURN&&!(l&(1<<30)))activate(ctrl);
  else if(ctrl&&w=='C'&&selected<int(visible.size())){auto& r=rows[visible[selected]];copy(page?r.name:r.path);}
  else if(ctrl&&w=='W'){if(page)close();else removeTab();}
  else if(!page&&ctrl&&w=='T')navigate(tabs[tab],true);
  else if(!page&&ctrl&&w==VK_TAB){tab=(tab+1)%tabs.size();refresh();}
  else if(ctrl&&w>='1'&&w<='3')change(int(w-'1'));
  return 0;
 }
 case WM_CHAR:if(w>=32&&w!=127&&query.size()<100&&!(GetKeyState(VK_CONTROL)&0x8000)){query+=wchar_t(w);filter();}return 0;
 }
 return DefWindowProc(h,m,w,l);
}
inline void open(int n){
 if(window&&page==n&&GetForegroundWindow()==window){close();return;}
 if(tabs.empty())tabs.push_back(place(5));
 if(!window){
  WNDCLASS wc{};wc.style=CS_DBLCLKS;wc.hInstance=GetModuleHandle(nullptr);wc.lpfnWndProc=proc;
  wc.lpszClassName=L"ZoriDeskHub";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIcon(wc.hInstance,MAKEINTRESOURCE(101));RegisterClass(&wc);
  POINT pt{};GetCursorPos(&pt);MONITORINFO mi{sizeof mi};GetMonitorInfo(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi);
  auto r=mi.rcWork;
  window=CreateWindowEx(WS_EX_APPWINDOW,wc.lpszClassName,L"ZoriDesk",WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,
   r.left+20,r.top+20,500,400,nullptr,nullptr,wc.hInstance,nullptr);
  if(!window)return;
  auto dpi=GetDpiForWindow(window);int width=min<int>(MulDiv(786,dpi,96),r.right-r.left-16),height=min<int>(MulDiv(656,dpi,96),r.bottom-r.top-16);
  SetWindowPos(window,nullptr,(r.left+r.right-width)/2,(r.top+r.bottom-height)/2,width,height,SWP_NOZORDER|SWP_NOACTIVATE);
  ZoriDeskPreferences::title(window);
 }
 change(n,true);ShowWindow(window,SW_RESTORE);SetForegroundWindow(window);redraw();
}
}
