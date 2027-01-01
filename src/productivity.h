#pragma once
#include <dpapi.h>
#include <wincrypt.h>
#include <windowsx.h>
#include <fstream>
#include <vector>
#include <mmsystem.h>
#include <cmath>
#pragma comment(lib,"winmm.lib")
#pragma comment(lib,"crypt32.lib")

namespace Productivity {
inline HWND window{},noteEdit{},taskEdit{};
inline WNDPROC editorBase{};
inline HFONT font{};
inline HBRUSH bgBrush{};
inline Canvas cv;
inline int page=0,hot=-1,down=-1,offset=0,month=0;
inline bool dirty=false,loaded=false,loadError=false,saveError=false;
inline wstring note;
struct Task {wstring text;bool checked;};
inline vector<Task> tasks;
inline int minutes=25,sessions=0;
inline bool rest=false;
struct Counter{
 ULONGLONG saved=0,start=0;
 ULONGLONG elapsed() const {return saved+(start?GetTickCount64()-start:0);}
 void toggle(){if(start){saved=elapsed();start=0;}else start=GetTickCount64();}
};
inline Counter watch,focus,countdown;
inline int timerMinutes=5,timerSeconds=0,timerField=0,typed=0;
inline bool timerDone=false;
inline bool toneStarted=false;
inline void stopAlarm(){
 if(toneStarted){PlaySoundW(nullptr,nullptr,0);toneStarted=false;}
}
inline ULONGLONG timerLimit(){return (timerMinutes*60ULL+timerSeconds)*1000;}
inline void alarmTone(){
 // Short, nonblocking double signal. PCM stays alive until process exit.
 static unsigned char wav[44+16000]{};
 if(!wav[0]){
  auto put=[](int i,DWORD n,int size=4){memcpy(wav+i,&n,size);};
  memcpy(wav,"RIFF",4);put(4,sizeof(wav)-8);memcpy(wav+8,"WAVEfmt ",8);
  put(16,16);put(20,1,2);put(22,1,2);put(24,16000);put(28,32000);
  put(32,2,2);put(34,16,2);memcpy(wav+36,"data",4);put(40,16000);
  for(int i=0;i<8000;i++){
   int j=i%4000;
   if(j<3200){short sample=short(9800*sin(6.283185307*880*j/16000)*sin(3.14159265*j/3200));
    memcpy(wav+44+2*i,&sample,2);}
  }
 }
 toneStarted=PlaySoundW(reinterpret_cast<LPCWSTR>(wav),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT)!=FALSE;
 if(!toneStarted)MessageBeep(MB_ICONEXCLAMATION);
}
inline constexpr int presets[]={1,5,10,15,30};
inline wstring file(){return settingsPath+L".productivity";}
inline void read(){
 if(loaded||settingsPath.empty())return;
 loaded=true;
 auto path=file();
 if(GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND)return;
 loadError=true;
 ifstream in(path,ios::binary|ios::ate);if(!in)return;
 auto n=in.tellg();if(n<1||n>1024*1024)return;
 vector<BYTE> bytes(size_t(n),0);in.seekg(0);if(!in.read((char*)bytes.data(),bytes.size()))return;
 DATA_BLOB data{(DWORD)bytes.size(),bytes.data()},raw{};
 if(!CryptUnprotectData(&data,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&raw))return;
 wstring s((wchar_t*)raw.pbData,raw.cbData/2);SecureZeroMemory(raw.pbData,raw.cbData);LocalFree(raw.pbData);
 if(s.size()<4||s[0]!=L'L'||s[1]!=1||s[2]>128||s[3]>32000||4u+s[3]>s.size())return;
 size_t pos=4+s[3];vector<Task> result;
 for(int i=0;i<s[2];i++){
  if(pos+2>s.size()||s[pos]>1||s[pos+1]>200||pos+2+s[pos+1]>s.size())return;
  result.push_back({s.substr(pos+2,s[pos+1]),s[pos]==1});pos+=2+s[pos+1];
 }
 if(pos!=s.size())return;
 note=s.substr(4,s[3]);tasks=move(result);loadError=false;
}
inline bool write(){
 wstring s{L'L',1,wchar_t(tasks.size()),wchar_t(note.size())};s+=note;
 for(auto& t:tasks){s+=wchar_t(t.checked);s+=wchar_t(t.text.size());s+=t.text;}
 DATA_BLOB raw{DWORD(s.size()*sizeof(wchar_t)),(BYTE*)s.data()},data{};
 if(!CryptProtectData(&raw,L"ZoriDesk",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&data))return false;
 auto path=file(),tmp=path+L".tmp";ofstream f(tmp,ios::binary|ios::trunc);
 f.write((char*)data.pbData,data.cbData);LocalFree(data.pbData);f.close();
 return f.good()&&MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
inline void redraw(){if(window&&IsWindowVisible(window))InvalidateRect(window,nullptr,FALSE);}
inline void flush(){
 if(!dirty||loadError)return;
 saveError=!write();dirty=saveError;redraw();
}
inline void changed(){
 dirty=true;saveError=false;
 if(!SetTimer(window,2,450,nullptr))flush();redraw();
}
inline wstring clockText(ULONGLONG seconds){
 wchar_t out[48];
 if(seconds>=3600)swprintf_s(out,L"%llu:%02llu:%02llu",seconds/3600,seconds/60%60,seconds%60);
 else swprintf_s(out,L"%02llu:%02llu",seconds/60,seconds%60);
 return out;
}
inline ULONGLONG duration(){return (rest?5:minutes)*60000ULL;}
inline wstring label(int tab){
 if(tab==0){SYSTEMTIME now{};GetLocalTime(&now);return to_wstring(now.wDay);}
 if(tab==1){read();if(loadError)return L"!";return to_wstring(count_if(tasks.begin(),tasks.end(),[](const Task& t){return !t.checked;}));}
 if(tab==3)return clockText((duration()-min(duration(),focus.elapsed())+999)/1000);
 if(tab==4)return clockText(watch.elapsed()/1000);
 if(tab==5)return timerDone?ZL(L"Готово",L"Done"):clockText((timerLimit()-min(timerLimit(),countdown.elapsed())+999)/1000);
 return {};
}
inline void pulse(){
 if(focus.elapsed()>=duration()){
  Hub::notice(ZL(L"Фокус",L"Focus"),rest?ZL(L"Перерыв окончен",L"Break finished"):ZL(L"Сеанс завершён",L"Session finished"));
  if(!rest)++sessions;rest=!rest;focus={};
  MessageBeep(MB_OK);
 }
 if(!timerDone&&(countdown.start||countdown.saved)&&countdown.elapsed()>=timerLimit()){
  countdown={};timerDone=true;alarmTone();
  Hub::notice(ZL(L"Таймер",L"Timer"),ZL(L"Время вышло",L"Time’s up"));
 }
 if(watch.start||focus.start||countdown.start){
  // Reuse one clock for running tools and align the last tick to the deadline.
  UINT delay=countdown.start?UINT(min(1000ULL,timerLimit()-min(timerLimit(),countdown.elapsed()))):1000;
  SetTimer(window,1,max(10u,delay),nullptr);
 }else KillTimer(window,1);
 if(page>=3)redraw();
 if(prefs.placement[WFocus]||prefs.placement[WStopwatch]||prefs.placement[WCountdown])syncPanels();
}
inline constexpr LabelSet<6> titles={{L"Календарь",L"Задачи",L"Заметка",L"Фокус",L"Секундомер",L"Таймер"},{L"Calendar",L"Tasks",L"Note",L"Focus",L"Stopwatch",L"Timer"}};
inline constexpr PCWSTR icons[]={L"\uE787",L"\uE73A",L"\uE70B",L"\uE7C1",L"\uE916",L"\uE917"};
struct Hit {Box b;int id;};
inline vector<Hit> hits;
inline void paint(){
 auto t=palette();auto& c=cv;
 if(!c.begin(window,t.back))return;
 c.surface(rect(0,0,c.w,c.h),skinRadius(22),t.accent,.13f);
 c.fill(rect(15,53,390,46),skinRadius(15),t.card);
 hits.clear();
 auto button=[&](int id,Box b,const wstring& text,bool on=false,PCWSTR icon=nullptr){
  hits.push_back({b,id});auto fg=on?accentInk(t.accent):t.ink;
  c.fill(b,skinRadius(12),on?t.accent:t.chips,(id>=0&&id<6&&!on)?.14f:1.f);
  if(hot==id)c.fill(b,skinRadius(12),fg,down==id?.19f:.09f);
  if(icon)c.glyph(icon,b,16,fg);else c.text(text,b,14,fg,true);
 };
 c.fill(rect(19,13,34,34),12,t.accent,.16f);
 c.glyph(icons[page],rect(19,13,34,34),17,t.ink);
 c.text(titles[page],rect(65,12,290,36),19,t.ink,true,true);
 button(6,rect(365,13,32,32),L"",false,L"\uE711");
 for(int i=0;i<6;i++)button(i,rect(20+64.f*i,58,60,36),L"",i==page,icons[i]);
 c.fill(rect(16,108,388,304),skinRadius(18),t.card);c.surface(rect(16,108,388,304),skinRadius(18),t.accent,.065f);
 if(page==0){
  SYSTEMTIME now{};GetLocalTime(&now);
  int y=month/12,m=month%12+1;
  PCWSTR names[]={ZL(L"Январь",L"January"),ZL(L"Февраль",L"February"),ZL(L"Март",L"March"),ZL(L"Апрель",L"April"),ZL(L"Май",L"May"),ZL(L"Июнь",L"June"),ZL(L"Июль",L"July"),ZL(L"Август",L"August"),ZL(L"Сентябрь",L"September"),ZL(L"Октябрь",L"October"),ZL(L"Ноябрь",L"November"),ZL(L"Декабрь",L"December")};
  PCWSTR days[]={ZL(L"пн",L"Mo"),ZL(L"вт",L"Tu"),ZL(L"ср",L"We"),ZL(L"чт",L"Th"),ZL(L"пт",L"Fr"),ZL(L"сб",L"Sa"),ZL(L"вс",L"Su")};
  button(10,rect(28,120,33,32),L"",false,L"\uE76B");
  button(11,rect(359,120,33,32),L"",false,L"\uE76C");
  c.text(wstring(names[m-1])+L" "+to_wstring(y),rect(69,119,282,32),16,t.ink,true);
  for(int i=0;i<7;i++)c.text(days[i],rect(35+i*50.f,157,50,26),13,t.sub,true);
  SYSTEMTIME first{};first.wYear=WORD(y);first.wMonth=WORD(m);first.wDay=1;
  FILETIME ft{};SystemTimeToFileTime(&first,&ft);FileTimeToSystemTime(&ft,&first);
  int start=(first.wDayOfWeek+6)%7;
  constexpr int lengths[]={31,28,31,30,31,30,31,31,30,31,30,31};
  int end=lengths[m-1]+(m==2&&!(y%4)&&(y%100||!(y%400)));
  for(int i=1;i<=end;i++){
   int j=start+i-1;Box b=rect(44+(j%7)*50.f,184+(j/7)*31.f,32,30);
   bool today=y==now.wYear&&m==now.wMonth&&i==now.wDay;
   if(today)c.fill(b,15,t.accent);
   c.text(to_wstring(i),b,14,today?accentInk(t.accent):j%7>=5?t.sub:t.ink,today);
  }
  int elapsed=now.wHour*60+now.wMinute;
  wchar_t info[48];swprintf_s(info,ZL(L"%02d:%02d   ·   Прошло %d%% дня",L"%02d:%02d   ·   %d%% of the day elapsed"),now.wHour,now.wMinute,elapsed*100/1440);
  c.text(info,rect(34,370,232,23),13,t.sub,true,true);
  c.fill(rect(34,396,226,4),2,t.chips);
  if(elapsed)c.fill(rect(34,396,226.f*elapsed/1440,4),2,t.accent);
  button(12,rect(278,373,110,30),ZL(L"Сегодня",L"Today"));
 }else if(page<=2){
  if(page==1){
   c.fill(rect(27,119,316,40),10,t.field);
   button(13,rect(349,119,43,40),L"",false,L"\uE710");
   if(tasks.empty())c.text(ZL(L"Введите задачу и нажмите Enter",L"Enter a task and press Enter"),rect(24,227,372,40),14,t.sub);
   for(int i=offset;i<min(int(tasks.size()),offset+5);i++){
    float y=165+40.f*(i-offset);auto& task=tasks[i];
    hits.push_back({rect(28,y,321,38),100+i});
    if(hot==100+i)c.fill(rect(28,y,321,38),9,t.ink,.06f);
    auto b=rect(35,y+9,20,20);c.line(b,6,task.checked?t.accent:t.sub,1.5f);
    if(task.checked)c.glyph(L"\uE73E",b,13,t.accent);
    c.text(task.text,rect(66,y,279,38),14,task.checked?t.sub:t.ink,false,true);
    button(300+i,rect(357,y+5,31,28),L"",false,L"\uE74D");
   }
   if(offset)button(14,rect(309,371,37,30),L"",false,L"\uE70E");
   if(offset+5<int(tasks.size()))button(15,rect(351,371,37,30),L"",false,L"\uE70D");
  }else c.fill(rect(27,119,366,241),12,t.field);
  c.text(loadError?ZL(L"Не удалось прочитать файл",L"Could not read file"):saveError?ZL(L"Ошибка сохранения",L"Save failed"):dirty?ZL(L"Сохранение…",L"Saving…"):ZL(L"Хранится на этом компьютере",L"Stored on this computer"),rect(31,369,275,34),13,loadError||saveError?0xe96260:t.sub,false,true);
 }else if(page==5){
  bool editing=!countdown.start&&!countdown.saved&&!timerDone;
  c.text(timerDone?ZL(L"Время вышло",L"Time’s up"):editing?ZL(L"Введите минуты и секунды",L"Enter minutes and seconds"):countdown.start?ZL(L"Осталось",L"Remaining"):ZL(L"На паузе",L"Paused"),rect(25,122,370,32),15,timerDone?t.accent:t.sub,true);
  if(editing){
   button(30,rect(34,183,40,40),L"−");
   button(31,rect(346,183,40,40),L"+");
   for(int i=0;i<2;i++){
    float x=83+i*134.f;Box b=rect(x,165,120,75);hits.push_back({b,37+i});
    c.fill(b,13,t.chips);if(timerField==i)c.line(b,13,t.accent,2);
    int v=i?timerSeconds:timerMinutes;
    c.text((v<10?L"0":L"")+to_wstring(v),rect(x,166,120,48),36,t.ink,true);
    c.text(i?ZL(L"сек",L"sec"):ZL(L"мин",L"min"),rect(x,213,120,22),12,t.sub,true);
   }
   for(int i=0;i<5;i++)button(32+i,rect(34+71.f*i,280,67,36),to_wstring(presets[i])+ZL(L" м",L" m"),!timerSeconds&&timerMinutes==presets[i]);
  }else{
   c.text(clockText(timerLimit()/1000),rect(32,280,356,36),14,t.sub,true);
   c.text(timerDone?L"00:00":label(5),rect(77,162,266,82),timerMinutes>=60?40:54,timerDone?t.accent:t.ink,true);
  }
  c.fill(rect(44,253,332,6),3,t.chips);
  float remaining=timerDone||!timerLimit()?0.f:max(0.f,1.f-float(countdown.elapsed())/timerLimit());
  if(remaining>0)c.fill(rect(44,253,332*remaining,6),3,t.accent);
  button(16,rect(33,342,171,46),timerDone?ZL(L"Повторить",L"Retry"):countdown.start?ZL(L"Пауза",L"Pause"):countdown.saved?ZL(L"Продолжить",L"Resume"):ZL(L"Старт",L"Start"),true);
  button(17,rect(216,342,171,46),ZL(L"Сбросить",L"Reset"));
 }else{
  bool pom=page==3;auto& clock=pom?focus:watch;
  c.text(pom?rest?ZL(L"Перерыв",L"Break"):ZL(L"Концентрация",L"Focus"):ZL(L"Время с начала отсчёта",L"Elapsed time"),rect(22,130,376,30),15,t.sub,true);
  c.text(label(page),rect(22,173,376,82),54,t.ink,true);
  if(pom){
   c.fill(rect(48,257,324,5),3,t.chips);
   float progress=min(1.f,float(clock.elapsed())/duration());
   if(progress>0)c.fill(rect(48,257,324*progress,5),3,t.accent);
   int choices[]={15,25,45};
   if(!clock.elapsed()&&!clock.start&&!rest)for(int i=0;i<3;i++)button(20+i,rect(62+101.f*i,282,94,32),to_wstring(choices[i])+ZL(L" мин",L" min"),minutes==choices[i]);
   else c.text(ZL(L"Завершено сеансов  ·  ",L"Sessions completed  ·  ")+to_wstring(sessions),rect(32,281,356,34),14,t.sub);
  }
  button(16,rect(33,342,171,46),clock.start?ZL(L"Пауза",L"Pause"):clock.saved?ZL(L"Продолжить",L"Resume"):ZL(L"Старт",L"Start"),true);
  button(17,rect(216,342,171,46),ZL(L"Сбросить",L"Reset"));
 }
 c.end();
}
inline void today(){SYSTEMTIME n{};GetLocalTime(&n);month=n.wYear*12+n.wMonth-1;}
inline void dismiss(){
 if(!window)return;
 KillTimer(window,3);KillTimer(window,2);flush();
 if(IsWindowVisible(window))ShowWindow(window,SW_HIDE);
 cv.release();hits.clear();hot=down=-1;
}
inline wstring contents(HWND h){
 int n=GetWindowTextLengthW(h);wstring s(n+1,0);int got=GetWindowTextW(h,s.data(),n+1);s.resize(got);return s;
}
inline void select(int i){
 if(i<0||i>5)return;
 page=i;typed=timerField=0;KillTimer(window,3);
 if(i==0){today();SYSTEMTIME n{};GetLocalTime(&n);SetTimer(window,3,60000-n.wSecond*1000-n.wMilliseconds+50,nullptr);}hot=down=-1;hits.clear();
 if(i==1||i==2)read();
 ShowWindow(taskEdit,i==1?SW_SHOW:SW_HIDE);
 ShowWindow(noteEdit,i==2?SW_SHOW:SW_HIDE);
 SetFocus(i==1?taskEdit:i==2?noteEdit:window);redraw();
}
inline void activate(int id){
 if(id<0)return;
 if(id<6){select(id);return;}
 if(id==6){dismiss();return;}
 if(id==10)month=max(1900*12,month-1);
 if(id==11)month=min(9999*12+11,month+1);
 if(id==12)today();
 if(id==13&&!loadError){
  auto title=contents(taskEdit);
  if(title.find_first_not_of(L" \t")!=wstring::npos&&tasks.size()<128){
   tasks.push_back({title,false});SetWindowTextW(taskEdit,L"");
   offset=max(0,int(tasks.size())-5);changed();syncPanels();
  }
  SetFocus(taskEdit);
 }
 if(id==14||id==15)offset=clamp(offset+(id==14?-5:5),0,max(0,int(tasks.size())-5));
 if(id>=100&&id<100+int(tasks.size())){
  auto& t=tasks[id-100];t.checked=!t.checked;changed();syncPanels();
 }
 if(id>=300&&id<300+int(tasks.size())){
  tasks.erase(tasks.begin()+id-300);offset=min(offset,max(0,int(tasks.size())-5));changed();syncPanels();
 }
 if(page==5){
  typed=0;
  if(id==16||id==17)stopAlarm();
  if(id==16&&timerLimit()){timerDone=false;countdown.toggle();}
  if(id==17){countdown={};timerDone=false;}
  if(!countdown.start&&!countdown.saved&&!timerDone){
   if(id==37||id==38)timerField=id-37;
   auto& v=timerField?timerSeconds:timerMinutes;
   if(id==30||id==31)v=clamp(v+(id==30?-1:1),0,timerField?59:9999);
   if(id>=32&&id<=36){timerMinutes=presets[id-32];timerSeconds=timerField=0;}
  }
  pulse();
 }else if(page>=3){
  auto& clock=page==3?focus:watch;
  if(id==16)clock.toggle();
  if(id==17){clock={};if(page==3)rest=false;}
  if(id>=20&&id<=22)minutes=id==20?15:id==21?25:45;
  pulse();
 }
 redraw();
}
inline LRESULT CALLBACK editProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_KEYDOWN){
  if(w==VK_TAB){select((page+((GetKeyState(VK_SHIFT)&0x8000)?5:1))%6);return 0;}
  if(w==VK_ESCAPE){dismiss();return 0;}
  if(h==taskEdit&&w==VK_RETURN){activate(13);return 0;}
  if(w=='A'&&(GetKeyState(VK_CONTROL)&0x8000)){SendMessage(h,EM_SETSEL,0,-1);return 0;}
 }
 if(m==WM_CHAR&&(w==27||w==1||(h==taskEdit&&w==13)))return 0;
 return CallWindowProc(editorBase,h,m,w,l);
}
inline LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){PAINTSTRUCT ps;BeginPaint(h,&ps);if(IsWindowVisible(h))paint();EndPaint(h,&ps);return 0;}
 if(m==WM_TIMER){
  if(w==3){if(page==0&&IsWindowVisible(h)){SetTimer(h,3,60000,nullptr);redraw();}return 0;}
  if(w==2){KillTimer(h,2);flush();}
  if(w==1)pulse();return 0;
 }
 if(m==WM_COMMAND&&HIWORD(w)==EN_CHANGE&&(HWND)l==noteEdit&&!loadError){
  note=contents(noteEdit);changed();return 0;
 }
 if(m==WM_CTLCOLOREDIT||m==WM_CTLCOLORSTATIC){
  auto t=palette();auto rgb=[](unsigned v){return RGB(v>>16,(v>>8)&255,v&255);};
  SetTextColor((HDC)w,rgb(t.ink));SetBkColor((HDC)w,rgb(t.field));return (LRESULT)bgBrush;
 }
 if(m==WM_CLOSE||m==WM_DISPLAYCHANGE||(m==WM_ACTIVATE&&LOWORD(w)==WA_INACTIVE)||(m==WM_KEYDOWN&&w==VK_ESCAPE)){
  dismiss();return 0;
 }
 if(m==WM_KEYDOWN&&page==0){
  if(w==VK_LEFT||w==VK_PRIOR){activate(10);return 0;}
  if(w==VK_RIGHT||w==VK_NEXT){activate(11);return 0;}
  if(w==VK_HOME){activate(12);return 0;}
 }
 if(m==WM_KEYDOWN&&w==VK_TAB){select((page+((GetKeyState(VK_SHIFT)&0x8000)?5:1))%6);return 0;}
 if(m==WM_KEYDOWN&&page==5){
  if(w==VK_RETURN){if(!(l&(1LL<<30)))activate(16);return 0;}
  if(!countdown.start&&!countdown.saved&&!timerDone){
   if(w==VK_LEFT||w==VK_RIGHT||w==VK_OEM_1||w==VK_OEM_PERIOD){activate(w==VK_LEFT?37:38);return 0;}
   int digit=w>='0'&&w<='9'?int(w-'0'):w>=VK_NUMPAD0&&w<=VK_NUMPAD9?int(w-VK_NUMPAD0):-1;
   if(digit>=0||w==VK_BACK||w==VK_DELETE){
    auto& v=timerField?timerSeconds:timerMinutes;
    if(w==VK_BACK){v/=10;typed=v?int(to_wstring(v).size()):0;}
    else if(w==VK_DELETE){v=typed=0;}
    else{
     if(typed>=(timerField?2:4))return 0;
     int next=typed?v*10+digit:digit;
     if(next>(timerField?59:9999))return 0;
     v=next;++typed;
    }
    redraw();syncPanels();return 0;
   }
  }
  if(w==VK_UP||w==VK_DOWN){activate(w==VK_UP?31:30);return 0;}
  if(w==VK_HOME){activate(17);return 0;}
 }
 if(m==WM_KEYDOWN&&w==VK_SPACE&&page>=3&&!(l&(1LL<<30))){activate(16);return 0;}
 if(m==WM_MOUSEWHEEL&&page<=1){activate((page?14:10)+(GET_WHEEL_DELTA_WPARAM(w)<0));return 0;}
 if(m==WM_CAPTURECHANGED){down=-1;return 0;}
 if(m==WM_MOUSELEAVE){hot=-1;redraw();return 0;}
 if(m==WM_MOUSEMOVE||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP){
  int idx=-1;
  for(auto& item:hits)if(inside(item.b,GET_X_LPARAM(l)/cv.s,GET_Y_LPARAM(l)/cv.s)){idx=item.id;break;}
  if(hot!=idx){hot=idx;TRACKMOUSEEVENT track{sizeof track,TME_LEAVE,h,0};TrackMouseEvent(&track);redraw();}
  if(m==WM_LBUTTONDOWN){down=idx;SetCapture(h);}
  if(m==WM_LBUTTONUP){int was=down;ReleaseCapture();if(was==idx)activate(idx);}
  return 0;
 }
 return DefWindowProc(h,m,w,l);
}
inline void show(int i,LPARAM anchor=0){
 if(i<0||i>5)return;
 if(window&&IsWindowVisible(window)){if(page==i)dismiss();else select(i);return;}
 POINT p{};if(anchor)p={GET_X_LPARAM(anchor),GET_Y_LPARAM(anchor)};else GetCursorPos(&p);MONITORINFO mi{sizeof mi};GetMonitorInfo(MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST),&mi);auto b=mi.rcWork;
 auto inst=GetModuleHandle(nullptr);
 if(!window){
  WNDCLASS wc{};wc.hInstance=inst;wc.lpfnWndProc=proc;wc.lpszClassName=L"ZoriDeskProductivity";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.style=CS_DROPSHADOW;
  RegisterClass(&wc);
  window=CreateWindowEx(WS_EX_TOPMOST|WS_EX_TOOLWINDOW,wc.lpszClassName,L"ZoriDesk",WS_POPUP|WS_CLIPCHILDREN,p.x,p.y,1,1,nullptr,nullptr,inst,nullptr);
  if(!window)return;
  read();
  auto editor=[&](bool multi){
   auto h=CreateWindowEx(0,L"EDIT",multi?note.c_str():L"",WS_CHILD|WS_TABSTOP|(multi?(ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN|ES_NOHIDESEL):ES_AUTOHSCROLL),0,0,1,1,window,nullptr,inst,nullptr);
   auto base=(WNDPROC)SetWindowLongPtr(h,GWLP_WNDPROC,(LONG_PTR)editProc);if(base)editorBase=base;
   SendMessage(h,EM_LIMITTEXT,multi?32000:200,0);if(loadError)SendMessage(h,EM_SETREADONLY,TRUE,0);
   return h;
  };
  noteEdit=editor(true);taskEdit=editor(false);
 }
 SetWindowPos(window,nullptr,p.x,p.y,1,1,SWP_NOZORDER|SWP_NOACTIVATE);
 float s=GetDpiForWindow(window)/96.f;
 auto px=[&](float n){return int(roundf(n*s));};
 int w=px(420),h=px(428),r=px(2*skinRadius(24));
 int x=clamp(int(p.x-w/2),int(b.left+6),max(int(b.left+6),int(b.right-w-6)));
 int y=clamp(int(p.y+(anchor?px(8):12)),int(b.top+6),max(int(b.top+6),int(b.bottom-h-6)));
 auto oldFont=font;
 font=CreateFontW(-px(15),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
 for(auto edit:{taskEdit,noteEdit})SendMessage(edit,WM_SETFONT,(WPARAM)font,FALSE);
 if(oldFont)DeleteObject(oldFont);
 if(bgBrush)DeleteObject(bgBrush);auto field=palette().field;bgBrush=CreateSolidBrush(RGB(field>>16,(field>>8)&255,field&255));
 MoveWindow(taskEdit,px(37),px(129),px(297),px(24),FALSE);
 MoveWindow(noteEdit,px(38),px(129),px(344),px(220),FALSE);
 auto region=CreateRoundRectRgn(0,0,w+1,h+1,r,r);if(region&&!SetWindowRgn(window,region,FALSE))DeleteObject(region);
 SetWindowPos(window,HWND_TOPMOST,x,y,w,h,SWP_SHOWWINDOW);
 SetForegroundWindow(window);select(i);UpdateWindow(window);
}
inline void destroy(){
 stopAlarm();
 if(window){dismiss();DestroyWindow(window);window=taskEdit=noteEdit=nullptr;}
 if(font)DeleteObject(font);font=nullptr;if(bgBrush)DeleteObject(bgBrush);bgBrush=nullptr;
}
}
