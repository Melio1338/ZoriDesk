#pragma once
// The installed launcher handles upgrades and single-instance reuse. Never
// resolve an executable via PATH, a command interpreter or the current folder.
namespace FileProvider {
inline std::wstring launcher(){
 wchar_t local[MAX_PATH]{};
 if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,local)))return {};
 std::wstring file=std::wstring(local)+L"\\rustyfiles\\rustyfiles.exe";
 auto attrs=GetFileAttributesW(file.c_str());
 if(attrs==INVALID_FILE_ATTRIBUTES||(attrs&FILE_ATTRIBUTE_DIRECTORY))return {};
 return file;
}
inline bool open(PCWSTR directory=nullptr){
 auto path=launcher();if(path.empty())return false;
 std::wstring args;
 if(directory&&*directory){
  if(wcschr(directory,L'"'))return false;
  args=L"\"";args+=directory;
  if(args.back()==L'\\')args+=L'\\';
  args+=L'"';
 }
 SHELLEXECUTEINFOW info{sizeof info};
 info.fMask=SEE_MASK_FLAG_NO_UI|SEE_MASK_NOASYNC;
 info.lpFile=path.c_str();info.lpParameters=args.empty()?nullptr:args.c_str();
 info.nShow=SW_SHOWNORMAL;
 return ShellExecuteExW(&info)!=FALSE;
}
}
