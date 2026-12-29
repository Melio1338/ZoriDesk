#include <windows.h>
#include <uiautomation.h>
#include <wrl/client.h>
#include <string>
#include <algorithm>
#pragma comment(lib,"oleaut32.lib")
// Run in a short-lived process. UI Automation is only loaded for a tray click.
namespace {
using Microsoft::WRL::ComPtr;
HWND overflow(HWND taskbar){
 DWORD pid=0;GetWindowThreadProcessId(taskbar,&pid);
 for(auto cls:{L"TopLevelWindowForOverflowXamlIsland",L"NotifyIconOverflowWindow"}){
  HWND h=nullptr;while((h=FindWindowExW(nullptr,h,cls,nullptr))){
   DWORD p=0;GetWindowThreadProcessId(h,&p);if(pid==p&&IsWindowVisible(h))return h;
  }
 }
 return nullptr;
}
bool invokeArrow(HWND tray){
 ComPtr<IUIAutomation> u;
 if(FAILED(CoCreateInstance(CLSID_CUIAutomation,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&u))))return false;
 ComPtr<IUIAutomationCondition> all;
 if(FAILED(u->CreateTrueCondition(&all)))return false;
 HWND sub=nullptr;
 while((sub=FindWindowExW(tray,sub,L"Windows.UI.Composition.DesktopWindowContentBridge",nullptr))){
  ComPtr<IUIAutomationElement> root;
  if(FAILED(u->ElementFromHandle(sub,&root))||!root)continue;
  ComPtr<IUIAutomationElementArray> list;
  if(FAILED(root->FindAll(TreeScope_Descendants,all.Get(),&list))||!list)continue;
  int n=0;list->get_Length(&n);
  for(int i=0;i<n;i++){
   ComPtr<IUIAutomationElement> a;
   if(FAILED(list->GetElement(i,&a))||!a)continue;
   BSTR id=nullptr;a->get_CurrentAutomationId(&id);
   bool match=id&&!wcscmp(id,L"SystemTrayIcon");SysFreeString(id);
   if(!match)continue;
   BSTR name=nullptr;a->get_CurrentName(&name);
   std::wstring title=name?name:L"";SysFreeString(name);
   if(title.find(L"скрытые значки")==std::wstring::npos&&title.find(L"hidden icons")==std::wstring::npos)continue;
   ComPtr<IUIAutomationInvokePattern> ip;
   if(SUCCEEDED(a->GetCurrentPatternAs(UIA_InvokePatternId,IID_PPV_ARGS(&ip)))&&ip&&SUCCEEDED(ip->Invoke()))return true;
  }
 }
 return false;
}
}
#include "traybridge.h"
namespace TrayBridge {
int open(HWND& popup){
 HWND taskbar=FindWindowW(L"Shell_TrayWnd",nullptr);if(!taskbar)return 2;
 popup=overflow(taskbar);
 if(!popup){
  if(!invokeArrow(taskbar))return 4;
  for(int i=0;i<30&&!popup;i++){Sleep(25);popup=overflow(taskbar);}
 }
 return popup?0:5;
}
}
