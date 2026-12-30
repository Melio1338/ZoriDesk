#pragma once
void schedulePrefs();
#include "preferences.h"
constexpr UINT trayEvent=WM_APP+14;
constexpr UINT_PTR saveConfig=42;
NOTIFYICONDATAW trayData={};
void registerTray(){
 if(preview)return;
 auto& d=trayData;d.cbSize=sizeof d;d.hWnd=control;d.uID=1;
 d.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;d.uCallbackMessage=trayEvent;
 if(!d.hIcon)d.hIcon=(HICON)LoadImage(GetModuleHandle(nullptr),MAKEINTRESOURCE(101),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_DEFAULTCOLOR);
 wcscpy_s(d.szTip,L"ZoriDesk • Настройки");
 if(!Shell_NotifyIcon(NIM_ADD,&d))Shell_NotifyIcon(NIM_MODIFY,&d);
}
void unregisterTray(){
 if(trayData.hIcon){Shell_NotifyIcon(NIM_DELETE,&trayData);DestroyIcon(trayData.hIcon);trayData={};}
}
void trayClick(LPARAM event){
 if(event==WM_LBUTTONUP){post(PreferencesPage);return;}
 if(event!=WM_RBUTTONUP&&event!=WM_CONTEXTMENU)return;
 POINT pt;GetCursorPos(&pt);
 int choice=menu(control,{{1,L"Настройки ZoriDesk"},{2,L"Обзор окон"},{3,L"Приложения"},{0,L""},{4,L"Выйти и вернуть панель Windows"}},pt);
 PostMessage(control,WM_NULL,0,0);
 if(choice)post(choice==1?PreferencesPage:choice==2?Show:choice==3?Grid:Quit);
}
bool dirtyPrefs=false;
void flushPrefs(){
 if(!dirtyPrefs)return;
 dirtyPrefs=!settingsIO(true);
 if(dirtyPrefs&&!exiting)MessageBox(prefWindow,L"Не удалось записать настройки в папку ZoriDesk.",L"ZoriDesk",MB_ICONWARNING);
}
void applyPreferences(){
 bool sizeChanged=top!=prefs.panel||allocatedMargin!=stripMargin();top=prefs.panel;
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
