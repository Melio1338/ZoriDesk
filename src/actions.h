#pragma once
#include "traycard.h"
void stockBars(bool);
bool trayPeek=false;
HANDLE trayWorker=nullptr;
constexpr UINT_PTR peekTimer=72,trayTimer=73;
void endTaskbarPeek(){
 KillTimer(control,peekTimer);trayPeek=false;stockBars(false);Resident::refresh(true);
}
void peekTaskbar(){
 if(trayPeek){endTaskbarPeek();return;}
 if(prefs.stock||!SetTimer(control,peekTimer,15000,nullptr))return;
 trayPeek=true;Resident::refresh(false);stockBars(true);
}
void trayUnavailable(){
 if(!exiting)tip(ZL(L"Трей недоступен. ПКМ по верхней панели → Показать панель Windows на 15 с",
                    L"Tray unavailable. Right-click the top bar → Show Windows taskbar for 15 s"));
}
void scheduleTrayPoll(){
 if(SetTimer(control,trayTimer,100,nullptr))return;
 CloseHandle(trayWorker);trayWorker=nullptr;trayUnavailable();
}
void requestTray(POINT at){
 if(trayWorker)return;
 wchar_t exe[2048];GetModuleFileName(nullptr,exe,2048);
 wstring cmd=L"\""+wstring(exe)+L"\" --native-tray "+to_wstring(at.x)+L" "+to_wstring(at.y);
 STARTUPINFO si{sizeof si};PROCESS_INFORMATION pi{};
 if(!CreateProcessW(exe,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){
  trayUnavailable();return;
 }
 CloseHandle(pi.hThread);trayWorker=pi.hProcess;scheduleTrayPoll();
}
void pollTray(){
 if(!trayWorker)return;
 DWORD code=0;
 GetExitCodeProcess(trayWorker,&code);
 if(code==STILL_ACTIVE){scheduleTrayPoll();return;}
 CloseHandle(trayWorker);trayWorker=nullptr;
 if(code!=0&&code!=6)trayUnavailable();
}
void applyPreferences();
// Read transient details only on demand. Device administration remains in Windows.
void systemPanel(int id,POINT p){
 wstring name,detail;
 vector<pair<int,wstring>> rows;
 if(id==WAudio){
  status();name=ZL(L"Звук",L"Sound");detail=muted?ZL(L"Звук отключён",L"Muted"):ZL(L"Громкость системы  ",L"System volume  ")+to_wstring(int(level*100+.5f))+L"%";
  rows={{1,muted?ZL(L"Включить звук",L"Unmute"):ZL(L"Отключить звук",L"Mute")},{2,ZL(L"Громкость и быстрые настройки",L"Volume and quick settings")},{3,ZL(L"Микшер приложений",L"Volume mixer")},{4,ZL(L"Звук и выбор устройства",L"Sound and device selection")}};
 }else if(id==WBlue){
  name=L"Bluetooth";detail=ZL(L"Беспроводные устройства",L"Wireless devices");
  rows={{5,ZL(L"Bluetooth и устройства",L"Bluetooth and devices")},{6,ZL(L"Мышь и указатель",L"Mouse and pointer")},{4,ZL(L"Звук и выбор устройства",L"Sound and device selection")}};
 }else if(id==WNetwork||id==WWifi){
  status();name=ZL(L"Сеть",L"Network");detail=online?ZL(L"Интернет подключён",L"Connected to the internet"):ZL(L"Нет доступа к интернету",L"No internet access");
  if(prefs.placement[WNetwork]&&online)detail=rateText;
  rows={{7,ZL(L"Wi-Fi и доступные сети",L"Wi-Fi and available networks")},{8,ZL(L"Сеть и интернет",L"Network and internet")},{9,ZL(L"Использование данных",L"Data usage")}};
 }else if(id==WDisk){
  name=ZL(L"Системный диск",L"System drive");detail=diskText+ZL(L" свободно",L" free");
  rows={{10,ZL(L"Открыть папку диска",L"Open drive")},{11,ZL(L"Параметры хранилища",L"Storage settings")},{12,ZL(L"Диспетчер задач",L"Task Manager")}};
 }else if(id==WUptime){
  name=widgetNames[id];detail=uptimeLabel(GetTickCount64()/60000,false);
  rows={{12,ZL(L"Диспетчер задач",L"Task Manager")},{13,ZL(L"Сведения о компьютере",L"About this PC")},{16,ZL(L"Параметры энергопотребления",L"Power settings")}};
 }else if(id==WStats){
  name=ZL(L"Производительность",L"Performance");detail=systemText;
  rows={{12,ZL(L"Диспетчер задач",L"Task Manager")},{13,ZL(L"Сведения о компьютере",L"About this PC")},{14,ZL(L"Виджеты панели",L"Panel widgets")}};
 }else if(id==WBattery){
  name=ZL(L"Питание",L"Power");SYSTEM_POWER_STATUS power{};
  if(GetSystemPowerStatus(&power)){
   detail=power.BatteryLifePercent<=100?to_wstring(power.BatteryLifePercent)+L"%   ·   ":L"";
   detail+=power.ACLineStatus==1?ZL(L"Питание от сети",L"Plugged in"):power.ACLineStatus==0?ZL(L"От батареи",L"On battery"):ZL(L"Состояние неизвестно",L"Status unknown");
  }
  rows={{15,ZL(L"Питание и сон",L"Power and sleep")},{16,ZL(L"Параметры энергопотребления",L"Power settings")}};
 }else if(id==WUTC){
  name=ZL(L"Дата и время",L"Date and time");detail=utcText;
  rows={{17,ZL(L"Календарь",L"Calendar")},{18,ZL(L"Параметры даты и времени",L"Date and time settings")}};
 }else{
  name=ZL(L"Уведомления",L"Notifications");detail=ZL(L"Центр уведомлений Windows",L"Windows Notification Center");
  rows={{19,ZL(L"Уведомления Windows",L"Windows notifications")},{20,ZL(L"Параметры уведомлений",L"Notification settings")},{21,ZL(L"Таймер концентрации",L"Focus timer")}};
 }
 int graph=id==WStats?WStats:id==WNetwork&&prefs.placement[WNetwork]?WNetwork:0;
 int choice=panelMenu(control,move(rows),p,name,detail,graph,true);
 PCWSTR uri=nullptr;
 switch(choice){
  case 1:{auto d=audioDevice();if(d&&SUCCEEDED(d->SetMute(!muted,nullptr)))muted=!muted;syncPanels();break;}
  case 2:quick();break;
  case 3:uri=L"ms-settings:apps-volume";break;
  case 4:uri=L"ms-settings:sound";break;
  case 5:uri=L"ms-settings:bluetooth";break;
  case 6:uri=L"ms-settings:mousetouchpad";break;
  case 7:uri=L"ms-settings:network-wifi";break;
  case 8:uri=L"ms-settings:network-status";break;
  case 9:uri=L"ms-settings:datausage";break;
  case 10:{wchar_t root[MAX_PATH]{};if(GetSystemWindowsDirectoryW(root,MAX_PATH)>2){root[3]=0;ShellExecuteW(nullptr,L"open",root,nullptr,nullptr,SW_SHOW);}break;}
  case 11:uri=L"ms-settings:storagesense";break;
  case 12:{wchar_t dir[MAX_PATH]{};GetSystemDirectoryW(dir,MAX_PATH);ShellExecuteW(nullptr,L"open",(wstring(dir)+L"\\Taskmgr.exe").c_str(),nullptr,nullptr,SW_SHOWNORMAL);break;}
  case 13:uri=L"ms-settings:about";break;
  case 14:post(WidgetPage);break;
  case 15:post(PowerPage);break;
  case 16:uri=L"ms-settings:powersleep";break;
  case 17:post(CalendarPage);break;
  case 18:uri=L"ms-settings:dateandtime";break;
  case 19:sendWin('N');break;
  case 20:uri=L"ms-settings:notifications";break;
  case 21:post(FocusPage);break;
 }
 if(uri)ShellExecuteW(nullptr,L"open",uri,nullptr,nullptr,SW_SHOW);
}
void showWidget(int id,HWND source){
 POINT cursor;GetCursorPos(&cursor);RECT r;GetWindowRect(source,&r);
 float scale=GetDpiForWindow(source)/96.f;
 auto slot=Slots((r.right-r.left)/scale).b[id];
 POINT at{r.left+LONG((slot.left+slot.right)*scale/2),r.top+LONG((top+(source==ov?stripMargin():0))*scale)};
 if(id==WCountdown){PostMessage(control,command,CountdownPage,MAKELPARAM(at.x,at.y));return;}
 if(id==WDay)id=WClock;
 if(id==WFind){post(FindPage);return;}
 if(id==WClock||(id>=WCalendar&&id<=WStopwatch)){
  PostMessage(control,command,id==WClock?CalendarPage:CalendarPage+id-WCalendar,MAKELPARAM(at.x,at.y));return;
 }
 if(id==WAdd){go(desks.count());return;}
 if(id==WPower){post(PowerPage);return;}
 if(id==WPrefs){post(PreferencesPage);return;}
 if(id==WDesks){post(Toggle);return;}
 if(id==WApps){if(opened)switchGrid(!grid);else post(Grid);return;}
 if(opened)hide();
 switch(id){
  case WTray:requestTray(at);break;
  case WQuick:{
   float d=(cursor.x-at.x)/scale;
   if(width(slot)>70&&d>12)post(PowerPage);

   else quick();break;
  }
  case WVolume:quick();break;
  case WFiles:post(FilesPage);break;
  case WDownloads:{
   PWSTR path=nullptr;
   if(SUCCEEDED(SHGetKnownFolderPath(id==WDownloads?FOLDERID_Downloads:FOLDERID_Profile,0,nullptr,&path))){
    if(!FileProvider::open(path))ShellExecuteW(nullptr,L"open",path,nullptr,nullptr,SW_SHOW);CoTaskMemFree(path);
   }
   break;
  }
  case WCalculator:ShellExecute(nullptr,L"open",L"calculator:",nullptr,nullptr,SW_SHOW);break;
  case WLocks:ShellExecuteW(nullptr,L"open",L"ms-settings:easeofaccess-keyboard",nullptr,nullptr,SW_SHOW);break;
  case WUptime:case WUTC:case WBattery:systemPanel(id,at);break;
  case WMusic:Player::show(at);break;
  case WLang:{
   HWND h=GetForegroundWindow();
   if(h)PostMessage(h,WM_INPUTLANGCHANGEREQUEST,INPUTLANGCHANGE_FORWARD,0);
   SetTimer(control,74,160,nullptr);break;
  }
  case WTheme:
   prefs.customTheme=false;
   if(lightTheme()){prefs.lightChoice=prefs.theme;prefs.theme=prefs.darkChoice;}
   else{prefs.darkChoice=prefs.theme;prefs.theme=prefs.lightChoice;}
   applyPreferences();break;
  case WBlue:case WWifi:case WAudio:case WNetwork:case WDisk:case WStats:systemPanel(id,at);break;
 }
}
