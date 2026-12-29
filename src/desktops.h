#pragma once
// Windows 11 shell ABI. Based on Ciantic/VirtualDesktopAccessor, see VDA-LICENSE.txt.
#include <windows.h>
#include <shobjidl.h>
#include <wrl/client.h>
#include <vector>
using Microsoft::WRL::ComPtr;
struct __declspec(uuid("3F07F4BE-B107-441A-AF0F-39D82529072C")) Desk: IUnknown {
 virtual HRESULT STDMETHODCALLTYPE Visible(IUnknown*,BOOL*)=0;
 virtual HRESULT STDMETHODCALLTYPE Id(GUID*)=0;
};
struct __declspec(uuid("1841C6D7-4F9D-42C0-AF41-8747538F10E5")) Views: IUnknown {
 virtual HRESULT STDMETHODCALLTYPE All(IObjectArray**)=0;
 virtual HRESULT STDMETHODCALLTYPE Ordered(IObjectArray**)=0;
 virtual HRESULT STDMETHODCALLTYPE Matching(PCWSTR,IObjectArray**)=0;
 virtual HRESULT STDMETHODCALLTYPE View(HWND,IUnknown**)=0;
};
struct __declspec(uuid("53F5CA0B-158F-4124-900C-057158060B27")) Manager: IUnknown {
 virtual HRESULT STDMETHODCALLTYPE Count(UINT*)=0;
 virtual HRESULT STDMETHODCALLTYPE Move(IUnknown*,Desk*)=0;
 virtual HRESULT STDMETHODCALLTYPE CanMove(IUnknown*,BOOL*)=0;
 virtual HRESULT STDMETHODCALLTYPE Current(Desk**)=0;
 virtual HRESULT STDMETHODCALLTYPE All(IObjectArray**)=0;
 virtual HRESULT STDMETHODCALLTYPE Adjacent(Desk*,UINT,Desk**)=0;
 virtual HRESULT STDMETHODCALLTYPE Switch(Desk*)=0;
 virtual HRESULT STDMETHODCALLTYPE SwitchMove(Desk*)=0;
 virtual HRESULT STDMETHODCALLTYPE Create(Desk**)=0;
 virtual HRESULT STDMETHODCALLTYPE Reorder(Desk*,UINT)=0;
 virtual HRESULT STDMETHODCALLTYPE Remove(Desk*,Desk*)=0;
};
struct Desktops{
 ComPtr<Manager> mgr;
 ComPtr<Views> views;
 ComPtr<IVirtualDesktopManager> pub;
 std::vector<ComPtr<Desk>> list;
 std::vector<GUID> ids;
 int active=0;
 int count()const{return int(ids.size());}
 bool connect(){
  mgr.Reset();views.Reset();pub.Reset();
  ComPtr<IServiceProvider> shell;
  CLSID cls,svc;
  CLSIDFromString(L"{C2F03A33-21F5-47FA-B4BB-156362A2F239}",&cls);
  CLSIDFromString(L"{C5E0CDCA-7B6E-41B2-9FC4-D93975CC467B}",&svc);
  CoCreateInstance(CLSID_VirtualDesktopManager,nullptr,CLSCTX_ALL,IID_PPV_ARGS(&pub));
  if(FAILED(CoCreateInstance(cls,nullptr,CLSCTX_LOCAL_SERVER,IID_PPV_ARGS(&shell))))return false;
  shell->QueryService(__uuidof(Views),IID_PPV_ARGS(&views));
  return SUCCEEDED(shell->QueryService(svc,IID_PPV_ARGS(&mgr)));
 }
 bool refresh(){
  ComPtr<IObjectArray> all; ComPtr<Desk> d; UINT n=0; GUID current{};
  list.clear();ids.clear();active=0;
  if(!mgr)connect();
  if(mgr && SUCCEEDED(mgr->Current(&d)) && d && SUCCEEDED(d->Id(&current)) &&
     SUCCEEDED(mgr->All(&all)) && all && SUCCEEDED(all->GetCount(&n)) && n>0 && n<1024){
   for(UINT i=0;i<n;i++){
    ComPtr<Desk> item; GUID id{};
    if(FAILED(all->GetAt(i,IID_PPV_ARGS(&item))) || !item || FAILED(item->Id(&id)))break;
    if(id==current)active=int(i);
    list.push_back(item);ids.push_back(id);
   }
   if(n==list.size())return true;
  }
  mgr.Reset(); list.clear(); ids.assign(1,GUID{});active=0;return false;
 }
 bool go(int i){
  if(!mgr||i<0||i>count())return false;
  ComPtr<Desk> d;
  if(i==count()){if(FAILED(mgr->Create(&d))||!d)return false;}
  else d=list[i];
  return SUCCEEDED(mgr->Switch(d.Get()));
 }
 bool remove(int i){
  return mgr&&count()>1&&i>=0&&i<count()&&SUCCEEDED(mgr->Remove(list[i].Get(),list[i?i-1:1].Get()));
 }
 bool move(HWND h,int i){
  if(!views||!mgr||i<0||i>count())return false;
  ComPtr<IUnknown> v; BOOL ok=FALSE;
  if(FAILED(views->View(h,&v))||!v||FAILED(mgr->CanMove(v.Get(),&ok))||!ok)return false;
  ComPtr<Desk> d;
  if(i==count()){ if(FAILED(mgr->Create(&d))||!d)return false; }
  else d=list[i];
  return SUCCEEDED(mgr->Move(v.Get(),d.Get()));
 }
 bool here(HWND h){
  BOOL yes=TRUE;
  return !pub||FAILED(pub->IsWindowOnCurrentVirtualDesktop(h,&yes))||yes;
 }
};
