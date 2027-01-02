#pragma once
void schedulePrefs();
void registerTray();
#include "preferences.h"
#include "hub.h"
constexpr UINT trayEvent=WM_APP+14;
constexpr UINT_PTR saveConfig=42;
NOTIFYICONDATAW trayData={};
void registerTray(){
 if(preview)return;
 auto& d=trayData;d.cbSize=sizeof d;d.hWnd=control;d.uID=1;
 d.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;d.uCallbackMessage=trayEvent;
 if(!d.hIcon)d.hIcon=(HICON)LoadImage(GetModuleHandle(nullptr),MAKEINTRESOURCE(101),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_DEFAULTCOLOR);
 wcscpy_s(d.szTip,ZL(L"ZoriDesk • Настройки",L"ZoriDesk • Settings"));
 if(!Shell_NotifyIcon(NIM_ADD,&d))Shell_NotifyIcon(NIM_MODIFY,&d);
}
void unregisterTray(){
 if(trayData.hIcon){Shell_NotifyIcon(NIM_DELETE,&trayData);DestroyIcon(trayData.hIcon);trayData={};}
}
void trayClick(LPARAM event){
 if(event==WM_LBUTTONUP){post(PreferencesPage);return;}
 if(event!=WM_RBUTTONUP&&event!=WM_CONTEXTMENU)return;
 POINT pt;GetCursorPos(&pt);
 int choice=menu(control,{{1,ZL(L"Настройки ZoriDesk",L"ZoriDesk Settings")},{2,ZL(L"Обзор окон",L"Window overview")},{3,ZL(L"Приложения",L"Applications")},{0,L""},{8,ZL(L"Файлы      Ctrl Alt E",L"Files      Ctrl Alt E")},{9,ZL(L"Буфер обмена      Ctrl Alt V",L"Clipboard      Ctrl Alt V")},{10,ZL(L"Уведомления      Ctrl Alt N",L"Notifications      Ctrl Alt N")},{0,L""},{7,prefs.localDesktop?ZL(L"Win + D   ·   Под курсором ✓",L"Win + D   ·   Under pointer ✓"):ZL(L"Win + D   ·   Windows",L"Win + D   ·   Windows")},{5,ZL(L"Копировать путь к настройкам",L"Copy settings folder path")},{6,ZL(L"Копировать ссылку на обновления",L"Copy releases link")},{0,L""},{4,ZL(L"Выйти и вернуть панель Windows",L"Exit and restore Windows taskbar")}},pt);
 PostMessage(control,WM_NULL,0,0);
 if(choice>=8&&choice<=10){post(FilesPage+choice-8);return;}
 if(choice==7){
  prefs.localDesktop=!prefs.localDesktop;
  DisplayDesktop::enabled.store(prefs.localDesktop);
  schedulePrefs();return;
 }
 if(choice==5||choice==6){
  Finder::copyText(choice==5?dataFolder():wstring(L"https://github.com/Melio1338/ZoriDesk/releases"));
  return;
 }
 if(choice>=1&&choice<=4)post(choice==1?PreferencesPage:choice==2?Show:choice==3?Grid:Quit);
}
bool dirtyPrefs=false;
void flushPrefs(){
 if(!dirtyPrefs)return;
 dirtyPrefs=!settingsIO(true);
 if(dirtyPrefs&&!exiting)MessageBox(prefWindow,ZL(L"Не удалось записать настройки в папку ZoriDesk.",L"Could not write settings to the ZoriDesk folder."),L"ZoriDesk",MB_ICONWARNING);
}
void applyPreferences(){
 Mosaic::configure(prefs.autoTile);
 DisplayDesktop::enabled.store(prefs.localDesktop);
 Switcher::nativeMode.store(prefs.switchMode==2);
 bool sizeChanged=top!=prefs.panel||allocatedMargin!=stripMargin();top=prefs.panel;
 if(prefs.stock&&trayPeek)endTaskbarPeek();
 static bool wasStock=false;
 if(prefs.stock!=wasStock||!prefs.stock){stockBars(prefs.stock);wasStock=prefs.stock;}
 else if(prefs.stock)stockBars(true);
 if(sizeChanged){
  for(auto& p:panels){reserve(*p);}
 }
 widgetSettings();syncPanels();checkFullscreen();
 if(opened)hide(false);
 Resident::refresh(false);
 schedulePrefs();
}
void schedulePrefs(){
 dirtyPrefs=true;if(!SetTimer(control,saveConfig,350,nullptr))flushPrefs();
}
