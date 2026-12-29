#pragma once
#include "traycard.h"
void stockBars(bool);
bool trayPeek=false;
HANDLE trayWorker=nullptr;
constexpr UINT_PTR peekTimer=72,trayTimer=73;
void peekTaskbar(){
 trayPeek=true;Resident::refresh(false);stockBars(true);SetTimer(control,peekTimer,15000,nullptr);
}
void requestTray(POINT at){
 if(trayWorker)return;
 wchar_t exe[2048];GetModuleFileName(nullptr,exe,2048);
 wstring cmd=L"\""+wstring(exe)+L"\" --native-tray "+to_wstring(at.x)+L" "+to_wstring(at.y);
 STARTUPINFO si{sizeof si};PROCESS_INFORMATION pi{};
 if(!CreateProcessW(exe,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi)){
  peekTaskbar();return;
 }
 CloseHandle(pi.hThread);trayWorker=pi.hProcess;SetTimer(control,trayTimer,100,nullptr);
}
void pollTray(){
 if(!trayWorker)return;
 DWORD code=0;
 GetExitCodeProcess(trayWorker,&code);
 if(code==STILL_ACTIVE){SetTimer(control,trayTimer,100,nullptr);return;}
 CloseHandle(trayWorker);trayWorker=nullptr;
 if(code!=0&&code!=6)peekTaskbar();
}
void applyPreferences();
// Read transient details only on demand. Device administration remains in Windows.
void systemPanel(int id,POINT p){
 wstring name,detail;
 vector<pair<int,wstring>> rows;
 if(id==WAudio){
  status();name=L"Звук";detail=muted?L"Звук отключён":L"Громкость системы  "+to_wstring(int(level*100+.5f))+L"%";
  rows={{1,muted?L"Включить звук":L"Отключить звук"},{2,L"Громкость и быстрые настройки"},{3,L"Микшер приложений"},{4,L"Звук и выбор устройства"}};
 }else if(id==WBlue){
  name=L"Bluetooth";detail=L"Беспроводные устройства";
  rows={{5,L"Bluetooth и устройства"},{6,L"Мышь и указатель"},{4,L"Звук и выбор устройства"}};
 }else if(id==WNetwork||id==WWifi){
  status();name=L"Сеть";detail=online?L"Интернет подключён":L"Нет доступа к интернету";
  if(prefs.placement[WNetwork]&&online)detail=rateText;
  rows={{7,L"Wi-Fi и доступные сети"},{8,L"Сеть и интернет"},{9,L"Использование данных"}};
 }else if(id==WDisk){
  name=L"Системный диск";detail=diskText+L" свободно";
  rows={{10,L"Открыть папку диска"},{11,L"Параметры хранилища"},{12,L"Диспетчер задач"}};
 }else if(id==WStats){
  name=L"Производительность";detail=systemText;
  rows={{12,L"Диспетчер задач"},{13,L"Сведения о компьютере"},{14,L"Виджеты панели"}};
 }else if(id==WBattery){
  name=L"Питание";SYSTEM_POWER_STATUS power{};
  if(GetSystemPowerStatus(&power)){
   detail=power.BatteryLifePercent<=100?to_wstring(power.BatteryLifePercent)+L"%   ·   ":L"";
   detail+=power.ACLineStatus==1?L"Питание от сети":power.ACLineStatus==0?L"От батареи":L"Состояние неизвестно";
  }
  rows={{15,L"Питание и сон"},{16,L"Параметры энергопотребления"}};
 }else if(id==WUTC){
  name=L"Дата и время";detail=utcText;
  rows={{17,L"Календарь"},{18,L"Параметры даты и времени"}};
 }else{
  name=L"Уведомления";detail=L"Центр уведомлений Windows";
  rows={{19,L"Уведомления Windows"},{20,L"Параметры уведомлений"},{21,L"Таймер концентрации"}};
 }
 int graph=id==WStats?WStats:id==WNetwork&&prefs.placement[WNetwork]?WNetwork:0;
 int choice=panelMenu(control,move(rows),p,name,detail,graph);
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
   else if(width(slot)>70&&d< -12)systemPanel(WNetwork,at);
   else quick();break;
  }
  case WVolume:quick();break;
  case WFiles:case WDownloads:{
   PWSTR path=nullptr;
   if(SUCCEEDED(SHGetKnownFolderPath(id==WDownloads?FOLDERID_Downloads:FOLDERID_Profile,0,nullptr,&path))){
    ShellExecuteW(nullptr,L"open",path,nullptr,nullptr,SW_SHOW);CoTaskMemFree(path);
   }
   break;
  }
  case WCalculator:ShellExecute(nullptr,L"open",L"calculator:",nullptr,nullptr,SW_SHOW);break;
  case WUTC:case WBattery:systemPanel(id,at);break;
  case WMusic:Player::show(at);break;
  case WLang:{
   HWND h=GetForegroundWindow();
   if(h)PostMessage(h,WM_INPUTLANGCHANGEREQUEST,INPUTLANGCHANGE_FORWARD,0);
   SetTimer(control,74,160,nullptr);break;
  }
  case WTheme:
   if(lightTheme()){prefs.lightChoice=prefs.theme;prefs.theme=prefs.darkChoice;}
   else{prefs.darkChoice=prefs.theme;prefs.theme=prefs.lightChoice;}
   applyPreferences();break;
  case WBlue:case WWifi:case WAudio:case WNetwork:case WDisk:case WStats:systemPanel(id,at);break;
 }
}
