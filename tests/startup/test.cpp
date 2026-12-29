#include <windows.h>
#include "../../src/startup.h"
#include <cstdio>
#include <cassert>
int main(){
 using namespace ZoriStartup;
 assert(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
 wchar_t folder[MAX_PATH]{},id[40]{};GUID guid{};
 assert(GetTempPathW(MAX_PATH,folder)&&SUCCEEDED(CoCreateGuid(&guid))&&StringFromGUID2(guid,id,40));
 wstring dir=wstring(folder)+L"ZoriDesk тест "+id;
 assert(CreateDirectoryW(dir.c_str(),nullptr));
 auto name=dir+L"\\ZoriDesk.lnk",exe=executable(),other=dir+L"\\Программа 2.exe";
 assert(read(name,exe)==State::Off);
 assert(update(name,exe,State::Off,true));
 assert(read(name,exe)==State::Current);
 assert(read(name,other)==State::Previous);
 assert(!update(name,other,State::Off,true));
 assert(update(name,other,State::Previous,true));
 assert(read(name,other)==State::Current);
 assert(update(name,other,State::Current,false));
 assert(read(name,exe)==State::Off);
 HANDLE dummy=CreateFileW(name.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 assert(dummy!=INVALID_HANDLE_VALUE);CloseHandle(dummy);
 assert(read(name,exe)==State::Conflict);
 assert(!update(name,exe,State::Conflict,false)&&!update(name,exe,State::Off,true));
 assert(DeleteFileW(name.c_str())&&RemoveDirectoryW(dir.c_str()));
 CoUninitialize();
 puts("PASS: temporary shortcuts only, spaces, Unicode, previous target, stale state, conflict and removal");
}
