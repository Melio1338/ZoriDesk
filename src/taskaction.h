#pragma once
// A menu can stay open for a long time. Keep a handle to the original
// process so neither PID reuse nor a replaced window can redirect a command.
struct TaskAction {
 HWND window{};
 DWORD pid{},tid{};
 HANDLE process{};
 wstring name;
 explicit TaskAction(HWND h):window(h){
  if(!h||!IsWindowVisible(h))return;
  tid=GetWindowThreadProcessId(h,&pid);
  if(!tid||pid<=4||pid==GetCurrentProcessId())return;
  DWORD shell=0;GetWindowThreadProcessId(GetShellWindow(),&shell);
  if(pid==shell)return;
  DWORD mine=0,theirs=0;
  if(!ProcessIdToSessionId(GetCurrentProcessId(),&mine)||!ProcessIdToSessionId(pid,&theirs)||mine!=theirs)return;
  process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);
  if(!process)return;
  wchar_t file[4096]{};DWORD count=4096;
  if(!QueryFullProcessImageNameW(process,0,file,&count))return;
  PCWSTR base=wcsrchr(file,L'\\');base=base?base+1:file;
  for(auto reserved:{L"explorer.exe",L"ZoriDesk.exe",L"ApplicationFrameHost.exe",L"ShellExperienceHost.exe",L"StartMenuExperienceHost.exe",L"winlogon.exe",L"svchost.exe",L"csrss.exe",L"dwm.exe",L"sihost.exe",L"RuntimeBroker.exe",L"taskhostw.exe",L"conhost.exe"})
   if(!_wcsicmp(base,reserved))return;
  BOOL critical=TRUE;
  if(IsProcessCritical(process,&critical)&&!critical)name=base;
 }
 ~TaskAction(){if(process)CloseHandle(process);}
 TaskAction(const TaskAction&)=delete;
 TaskAction& operator=(const TaskAction&)=delete;
 bool sameWindow()const{
  DWORD id=0;
  return tid&&pid&&IsWindowVisible(window)&&GetWindowThreadProcessId(window,&id)==tid&&id==pid&&(!process||WaitForSingleObject(process,0)==WAIT_TIMEOUT);
 }
 bool same()const{
  DWORD id=0;return process&&WaitForSingleObject(process,0)==WAIT_TIMEOUT&&
    IsWindowVisible(window)&&GetWindowThreadProcessId(window,&id)==tid&&id==pid;
 }
 bool available()const{return !name.empty()&&same();}
 void ask(HWND owner,POINT p){
  if(!available())return;
  if(panelMenu(owner,{{1,ZL(L"Отмена",L"Cancel")},{2,ZL(L"Завершить задачу",L"End task")}},p,ZL(L"Завершить ",L"End ")+name+L"?",ZL(L"Несохранённые данные могут пропасть",L"Unsaved changes may be lost"))!=2)return;
  if(!available())return;
  HANDLE task=OpenProcess(PROCESS_TERMINATE|PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);
  BOOL critical=TRUE;
  bool ok=task&&same()&&IsProcessCritical(task,&critical)&&!critical&&TerminateProcess(task,1);
  if(task)CloseHandle(task);
  if(!ok&&same())panelMenu(owner,{{1,ZL(L"Понятно",L"OK")}},p,ZL(L"Не удалось завершить задачу",L"Could not end task"),ZL(L"Windows не разрешила завершить процесс",L"Windows denied the request to end this process"));
  else SetTimer(control,4,300,nullptr);
 }
};
