#pragma once
#include <atomic>
#include <vector>
#include <algorithm>
namespace DisplayDesktop {
constexpr UINT msg=WM_APP+89;
inline std::atomic<bool> enabled{true};
struct Item { HWND h; DWORD pid,tid; };
struct Group { HMONITOR screen; GUID id; std::vector<Item> items; };
struct History {
 std::vector<Group> groups;
 template<class Windows>
 void toggle(HMONITOR screen,GUID id,Windows& api){
  if(!screen)return;
  auto it=std::find_if(groups.begin(),groups.end(),[&](const Group& g){return screen==g.screen&&IsEqualGUID(id,g.id);});
  if(it!=groups.end()){
   auto saved=std::move(it->items);groups.erase(it);
   bool restored=false;
   // Enumerated top first. Restore the previous top window last.
   for(auto i=saved.rbegin();i!=saved.rend();++i)
    if(api.valid(*i,screen,true)&&api.restore(*i))restored=true;
   if(restored)return;
  }
  Group g{screen,id,{}};
  for(auto item:api.collect(screen))
   if(api.valid(item,screen,false)&&api.minimize(item))g.items.push_back(item);
  if(g.items.empty())return;
  if(groups.size()>=64)groups.erase(groups.begin());
  groups.push_back(std::move(g));
 }
};
inline History history;
struct Windows {
 std::vector<Item> collect(HMONITOR screen){
  struct Query {HMONITOR screen;std::vector<Item> items;} q{screen,{}};
  EnumWindows([](HWND h,LPARAM lp)->BOOL{
   auto& q=*reinterpret_cast<Query*>(lp);
   if(!IsWindowVisible(h)||IsIconic(h)||MonitorFromWindow(h,MONITOR_DEFAULTTONULL)!=q.screen)return TRUE;
   DWORD pid{};auto tid=GetWindowThreadProcessId(h,&pid);
   if(tid&&pid!=GetCurrentProcessId())q.items.push_back({h,pid,tid});
   return TRUE;
  },reinterpret_cast<LPARAM>(&q));
  return std::move(q.items);
 }
 bool valid(Item item,HMONITOR screen,bool iconic){
  auto h=item.h;DWORD pid{};
  if(GetWindowThreadProcessId(h,&pid)!=item.tid||pid!=item.pid||!IsWindowVisible(h)||
     !!IsIconic(h)!=iconic||MonitorFromWindow(h,MONITOR_DEFAULTTONULL)!=screen||h==GetShellWindow())return false;
  auto ex=GetWindowLongPtr(h,GWL_EXSTYLE);
  if((ex&(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE))||(!(ex&WS_EX_APPWINDOW)&&GetWindow(h,GW_OWNER)))return false;
  if(!iconic&&(!(GetWindowLongPtr(h,GWL_STYLE)&WS_MINIMIZEBOX)||!IsWindowEnabled(h)))return false;
  DWORD cloak{};
  if(FAILED(DwmGetWindowAttribute(h,DWMWA_CLOAKED,&cloak,sizeof cloak))||cloak)return false;
  return desks.here(h);
 }
 bool minimize(Item i){return ShowWindowAsync(i.h,SW_MINIMIZE)!=FALSE;}
 bool restore(Item i){return ShowWindowAsync(i.h,SW_RESTORE)!=FALSE;}
};
inline void toggle(HMONITOR screen){
 MONITORINFO mi{sizeof mi};
 if(!screen||!GetMonitorInfo(screen,&mi))return;
 desks.refresh();
 Windows api;
 history.toggle(screen,desks.ids.at(desks.active),api);
}
}
