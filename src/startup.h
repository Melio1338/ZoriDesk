#pragma once
#include <shlobj.h>
#include <wrl/client.h>
#include <string>

namespace ZoriStartup {
using std::wstring;
using Microsoft::WRL::ComPtr;
enum class State { Off, Current, Previous, Conflict };
constexpr wchar_t marker[]=L"ZoriDesk • Start at sign-in";
inline wstring path(){
 PWSTR dir=nullptr;
 if(FAILED(SHGetKnownFolderPath(FOLDERID_Startup,0,nullptr,&dir)))return {};
 wstring file=wstring(dir)+L"\\ZoriDesk.lnk";
 CoTaskMemFree(dir);return file;
}
inline wstring executable(){
 wchar_t exe[4096]{};
 DWORD n=GetModuleFileNameW(nullptr,exe,4096);
 return n&&n<4096?wstring(exe,n):wstring{};
}
inline bool createLink(ComPtr<IShellLinkW>& link,ComPtr<IPersistFile>& file){
 return SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))&&
        SUCCEEDED(link.As(&file));
}
inline State read(const wstring& name,const wstring& exe){
 if(name.empty()||exe.empty())return State::Conflict;
 DWORD attr=GetFileAttributesW(name.c_str());
 if(attr==INVALID_FILE_ATTRIBUTES)return GetLastError()==ERROR_FILE_NOT_FOUND?State::Off:State::Conflict;
 if(attr&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))return State::Conflict;
 ComPtr<IShellLinkW> link;ComPtr<IPersistFile> file;
 wchar_t desc[256]{},target[4096]{},args[256]{};
 if(!createLink(link,file)||FAILED(file->Load(name.c_str(),STGM_READ))||
    FAILED(link->GetDescription(desc,256))||wcscmp(desc,marker)||
    FAILED(link->GetArguments(args,256))||args[0]||
    FAILED(link->GetPath(target,4096,nullptr,SLGP_RAWPATH))||!target[0])return State::Conflict;
 return _wcsicmp(target,exe.c_str())?State::Previous:State::Current;
}
inline bool update(const wstring& name,const wstring& exe,State expected,bool enable){
 if(expected==State::Conflict||read(name,exe)!=expected)return false;
 if(!enable)return expected==State::Off||DeleteFileW(name.c_str())!=FALSE;
 if(expected==State::Current)return true;
 ComPtr<IShellLinkW> link;ComPtr<IPersistFile> file;
 auto folder=exe.substr(0,exe.find_last_of(L'\\'));
 if(!createLink(link,file)||FAILED(link->SetPath(exe.c_str()))||
    FAILED(link->SetWorkingDirectory(folder.c_str()))||FAILED(link->SetDescription(marker)))return false;
 GUID id{};wchar_t suffix[40]{};
 if(FAILED(CoCreateGuid(&id))||!StringFromGUID2(id,suffix,40))return false;
 wstring tmp=name+suffix+L".tmp";
 bool saved=SUCCEEDED(file->Save(tmp.c_str(),FALSE));
 file.Reset();link.Reset();
 if(saved&&read(name,exe)==expected&&MoveFileExW(tmp.c_str(),name.c_str(),
    expected==State::Off?0:MOVEFILE_REPLACE_EXISTING))return true;
 DeleteFileW(tmp.c_str());return false;
}
inline State status(){return read(path(),executable());}
}
