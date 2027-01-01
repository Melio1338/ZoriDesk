#include <windows.h>
#include "hubdata.h"
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.ApplicationModel.DataTransfer.h>
#include <winrt/Windows.UI.Notifications.Management.h>
#include <winrt/Windows.UI.Notifications.h>
#pragma comment(lib,"windowsapp.lib")
namespace Hub {
void windowsFeed(Result& out,bool clipboard){
 using namespace winrt::Windows::ApplicationModel::DataTransfer;
 using namespace winrt::Windows::UI::Notifications;
 using namespace winrt::Windows::UI::Notifications::Management;
 winrt::init_apartment();
 struct Guard{~Guard(){winrt::uninit_apartment();}} guard;
 try{
  if(clipboard){
   if(!Clipboard::IsHistoryEnabled()){out.status=3;return;}
   auto history=Clipboard::GetHistoryItemsAsync().get();
   if(history.Status()!=ClipboardHistoryItemsResultStatus::Success){out.status=4;return;}
   for(auto item:history.Items()){
    if(out.cancel||out.rows.size()>=25)return;
    try{
     auto view=item.Content();
     if(!view.Contains(StandardDataFormats::Text()))continue;
     auto text=view.GetTextAsync().get();
     if(text.empty()||text.size()>65536)continue;
     std::wstring value(text);
     if(std::find_if(out.rows.begin(),out.rows.end(),[&](auto& r){return r.name==value;})==out.rows.end())
      out.rows.push_back({value,std::to_wstring(value.size())});
    }catch(...){}
   }
  }else{
   auto listener=UserNotificationListener::Current();
   if(listener.GetAccessStatus()!=UserNotificationListenerAccessStatus::Allowed){out.status=4;return;}
   auto events=listener.GetNotificationsAsync(NotificationKinds::Toast).get();
   for(auto item:events){
    if(out.cancel||out.rows.size()>=60)return;
    try{
     auto b=item.Notification().Visual().GetBinding(KnownNotificationBindings::ToastGeneric());
     if(!b)continue;
     std::wstring text;
     for(auto line:b.GetTextElements()){
      if(!text.empty())text+=L"  ·  ";
      text+=line.Text();if(text.size()>2048)break;
     }
     if(!text.empty())out.rows.push_back({text,std::wstring(item.AppInfo().DisplayInfo().DisplayName())});
    }catch(...){}
   }
  }
 }catch(...){out.status=4;}
}
}
