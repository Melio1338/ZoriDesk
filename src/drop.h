#pragma once
// Included inside Resident. WM_DROPFILES transfers ownership of the HDROP only.
namespace FilePins {
constexpr UINT pick=WM_APP+279;
constexpr size_t cap=40;
inline bool parse(const wstring& path,App& result){
 if(path.size()<5||path.size()>8192||path.find(L'\0')!=wstring::npos)return false;
 if(!(path.size()>3&&path[1]==L':'&&path[2]==L'\\')&&path.rfind(L"\\\\",0)!=0)return false;
 auto ext=path.c_str()+path.size()-4;
 if(_wcsicmp(ext,L".lnk")&&_wcsicmp(ext,L".exe"))return false;
 auto start=path.find_last_of(L"\\/");
 if(start==wstring::npos||start+5>=path.size()||path.size()-start-5>4096)return false;
 auto attrs=GetFileAttributesW(path.c_str());
 if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&FILE_ATTRIBUTE_DIRECTORY))return false;
 result={path.substr(start+1,path.size()-start-5),path};
 return true;
}
inline void notify(PCWSTR reason){
 if(!wnd||exiting||menuActive)return;
 RECT r{};GetWindowRect(wnd,&r);
 panelMenu(wnd,{{1,ZL(L"Понятно",L"OK")}},{r.left,r.top},ZL(L"Закрепление в доке",L"Pin to dock"),reason);
}
inline void add(const vector<wstring>& paths,int atIndex){
 if(!loaded||exiting||opened||menuActive||!wnd)return;
 auto next=pins;
 size_t pos=atIndex<0?next.size():min(next.size(),size_t(atIndex));
 int bad=0,duplicates=0;
 for(auto& path:paths){
  App a;
  if(!parse(path,a)){++bad;continue;}
  rememberShortcut(a);
  if(indexOf(next,a)>=0){++duplicates;continue;}
  if(next.size()>=cap){notify(ZL(L"В доке помещается до 40 закреплений",L"You can pin up to 40 apps"));return;}
  next.insert(next.begin()+pos++,move(a));
 }
 if(next.size()==pins.size()){
  notify(bad?ZL(L"Нужен доступный ярлык .lnk или файл .exe",L"Choose an accessible .lnk or .exe file"):ZL(L"Уже закреплено в доке",L"Already pinned to dock"));
  return;
 }
 cancelDrag(wnd);DockPreview::dismiss();
 pins.swap(next);
 if(!savePins()){pins.swap(next);notify(ZL(L"Не удалось сохранить изменения",L"Could not save changes"));return;}
 buildDock();c.clearImages();trimIcons(true);refresh(true);
 if(bad||duplicates)notify(bad?ZL(L"Недоступные или неподходящие файлы пропущены",L"Skipped unavailable or unsupported files"):ZL(L"Повторные закрепления пропущены",L"Skipped duplicates"));
}
inline void drop(HDROP files){
 if(!files)return;
 UINT count=DragQueryFileW(files,0xffffffff,nullptr,0);
 POINT pt{};bool inside=DragQueryPoint(files,&pt)!=FALSE;
 vector<wstring> paths;
 if(count<=cap)for(UINT i=0;i<count;i++){
  auto len=DragQueryFileW(files,i,nullptr,0);
  wstring path;
  if(len&&len<=8192){
   path.resize(len+1);
   if(DragQueryFileW(files,i,path.data(),len+1)==len)path.resize(len);
   else path.clear();
  }
  paths.push_back(move(path));
 }
 DragFinish(files);
 if(count>cap){notify(ZL(L"Выберите не более 40 файлов за один раз",L"Choose up to 40 files at a time"));return;}
 int slot=inside&&pitch>0&&c.s>0?max(0,int((pt.x/c.s-10)/pitch+.5f)):-1;
 if(!paths.empty())add(paths,slot);
}
inline void choose(){
 if(!loaded||exiting||opened||menuActive)return;
 wchar_t path[8193]{};
 OPENFILENAMEW d{sizeof d};d.hwndOwner=wnd;d.lpstrFile=path;d.nMaxFile=ARRAYSIZE(path);
 d.lpstrTitle=ZL(L"Закрепить в доке",L"Pin to dock");
 d.lpstrFilter=ZL(L"Ярлыки и приложения (*.lnk; *.exe)\0*.lnk;*.exe\0\0",L"Shortcuts and applications (*.lnk; *.exe)\0*.lnk;*.exe\0\0");
 d.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT|OFN_NODEREFERENCELINKS;
 menuActive=true;auto ok=GetOpenFileNameW(&d);menuActive=false;
 if(ok)add({path},-1);
 else if(CommDlgExtendedError())notify(ZL(L"Не удалось открыть окно выбора файла",L"Could not open file picker"));
}
}
