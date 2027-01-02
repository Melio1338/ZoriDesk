#pragma once
bool isStockBar(HWND h){
 wchar_t cls[64]{};
 if(!GetClassNameW(h,cls,64))return false;
 return !_wcsicmp(cls,L"Shell_TrayWnd")||!_wcsicmp(cls,L"Shell_SecondaryTrayWnd");
}
vector<HWND> stock;
bool guardStarted=false;
HWINEVENTHOOK stockHook=nullptr;
DWORD stockPid=0;

bool shouldHideStock(){
 return guardStarted&&!preview&&!exiting&&!prefs.stock&&!trayPeek;
}
constexpr wchar_t stockOwner[]=L"ZoriDesk.HiddenTaskbar.Owner";
HANDLE stockToken(DWORD pid){return reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(pid));}
void hideStockBar(HWND h){
 if(!IsWindowVisible(h))return;
 if(find(stock.begin(),stock.end(),h)==stock.end())stock.push_back(h);
 // Also mark replacement windows created after the crash guard started.
 SetPropW(h,stockOwner,stockToken(GetCurrentProcessId()));
 ShowWindowAsync(h,SW_HIDE);
}
// Out-of-context events run on the installing UI thread.
void CALLBACK stockShown(HWINEVENTHOOK hook,DWORD,HWND h,LONG obj,LONG child,DWORD,DWORD){
 if(hook!=stockHook||!h||obj!=OBJID_WINDOW||child!=CHILDID_SELF||!shouldHideStock())return;
 if(isStockBar(h))hideStockBar(h);
}
void watchStockBars(bool enable){
 DWORD pid=0;
 if(enable){
  HWND bar=FindWindowW(L"Shell_TrayWnd",nullptr);
  if(bar)GetWindowThreadProcessId(bar,&pid);
 }
 if(stockHook&&stockPid==pid)return;
 if(stockHook){UnhookWinEvent(stockHook);stockHook=nullptr;}
 stockPid=pid;
 // A zero PID would subscribe to every process on the desktop.
 if(pid)stockHook=SetWinEventHook(EVENT_OBJECT_SHOW,EVENT_OBJECT_SHOW,nullptr,stockShown,
                                 pid,0,WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
}
void stockBars(bool restore){
 watchStockBars(!restore&&shouldHideStock());
 if(!guardStarted||preview||(!restore&&!shouldHideStock()))return;
 stock.erase(remove_if(stock.begin(),stock.end(),[](HWND h){return !isStockBar(h);}),stock.end());
 if(restore){
  for(HWND h:stock){
   ShowWindowAsync(h,SW_SHOWNOACTIVATE);
   RemovePropW(h,stockOwner);
  }
  stock.clear();return;
 }
 for(auto cls:{L"Shell_TrayWnd",L"Shell_SecondaryTrayWnd"}){
  HWND h=nullptr;while((h=FindWindowEx(nullptr,h,cls,nullptr))){
   hideStockBar(h);
  }
 }
}
