#pragma once
// Included by config.h after the built-in Theme table. No browser, style
// engine or external resources: only a single :root block of literal colors.
#include <cstdio>
#include <string_view>
#include <shellapi.h>

namespace CustomTheme {
using Text=std::string_view;
struct Entry {const char* key;unsigned Theme::*member;};
inline constexpr Entry entries[]={
 {"--accent",&Theme::accent},{"--panel",&Theme::panel},{"--dock",&Theme::dash},
 {"--background",&Theme::back},{"--field",&Theme::field},{"--text",&Theme::ink},
 {"--card",&Theme::card},{"--chips",&Theme::chips},{"--muted",&Theme::sub},{"--sky",&Theme::sky}
};
struct Overrides {
 Theme colors{};
 unsigned mask=0;
 int light=-1;
};
inline Overrides cached;
inline unsigned revision=0;
inline constexpr size_t limit=65536;
inline std::wstring path(){
 auto pos=settingsPath.find_last_of(L"\\/");
 if(pos==std::wstring::npos)return {};
 return settingsPath.substr(0,pos+1)+L"theme.css";
}
inline Theme apply(Theme base){
 if(!cached.mask&&cached.light<0)return base;
 for(size_t i=0;i<ARRAYSIZE(entries);++i)
  if(cached.mask&(1u<<i))base.*entries[i].member=cached.colors.*entries[i].member;
 if(cached.light>=0)base.light=cached.light!=0;
 base.name=ZL(L"Своя тема",L"Custom theme");
 return base;
}
inline bool color(Text token,unsigned& out){
 if((token.size()!=4&&token.size()!=7)||token.front()!='#')return false;
 unsigned rgb=0;
 for(char c:token.substr(1)){
  unsigned n=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:16;
  if(n>15)return false;
  rgb=token.size()==4?rgb*256+n*17:rgb*16+n;
 }
 out=rgb;return true;
}
inline bool parse(Text css,Overrides& out){
 if(css.size()>limit||css.find('\0')!=Text::npos)return false;
 if(css.substr(0,3)=="\xef\xbb\xbf")css.remove_prefix(3);
 auto skip=[&](){
  while(!css.empty()){
   if(css.substr(0,2)=="/*"){
    auto end=css.find("*/",2);
    if(end==Text::npos)return false;
    css.remove_prefix(end+2);
   }else if(css.front()==' '||css.front()=='\r'||css.front()=='\n'||css.front()=='\t'||css.front()=='\f')css.remove_prefix(1);
   else break;
  }
  return true;
 };
 auto take=[&](Text token){
  if(!skip()||css.substr(0,token.size())!=token)return false;
  css.remove_prefix(token.size());return true;
 };
 if(!take(":root")||!take("{"))return false;
 Overrides next;
 while(!take("}")){
  if(take(";"))continue;
  if(take("--light")){
   if(!take(":"))return false;
   if(take("1"))next.light=1;
   else if(take("0"))next.light=0;
   else return false;
  }else{
   size_t i=0;
   while(i<ARRAYSIZE(entries)&&!take(entries[i].key))++i;
   if(i==ARRAYSIZE(entries)||!take(":")||!skip())return false;
   auto token=css.substr(0,css.find_first_of(" \t\r\n\f/;}"));
   if(!color(token,next.colors.*entries[i].member))return false;
   css.remove_prefix(token.size());next.mask|=1u<<i;
  }
  if(!take(";")&&(css.empty()||css.front()!='}'))return false;
 }
 if(!skip()||!css.empty()||(!next.mask&&next.light<0))return false;
 out=next;return true;
}
inline bool reload(){
 cached={};++revision;
 auto name=path();if(name.empty())return false;
 HANDLE file=CreateFileW(name.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(file==INVALID_HANDLE_VALUE)return false;
 LARGE_INTEGER size{};
 bool ok=GetFileSizeEx(file,&size)&&size.QuadPart>0&&size.QuadPart<=limit;
 std::string data;
 if(ok){
  data.resize(static_cast<size_t>(size.QuadPart));DWORD read{};
  ok=ReadFile(file,data.data(),DWORD(data.size()),&read,nullptr)&&read==data.size();
 }
 CloseHandle(file);
 return ok&&parse(data,cached);
}
inline std::string example(const Theme& base){
 std::string text=u8"/* ZoriDesk · UTF-8. Use #RGB or #RRGGBB. Omit a property to inherit its built-in value. */\r\n:root {\r\n";
 for(auto& entry:entries){
  char row[64];
  sprintf_s(row,"  %s: #%06X;\r\n",entry.key,base.*entry.member);text+=row;
 }
 text+=base.light?"  --light: 1;\r\n":"  --light: 0;\r\n";
 text+="}\r\n";
 return text;
}
inline bool ensure(){
 auto name=path();if(name.empty())return false;
 auto text=example(themes[std::clamp(prefs.theme,0,int(ARRAYSIZE(themes))-1)]);
 HANDLE file=CreateFileW(name.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(file==INVALID_HANDLE_VALUE){
  if(GetLastError()!=ERROR_FILE_EXISTS)return false;
  DWORD attrs=GetFileAttributesW(name.c_str());
  return attrs!=INVALID_FILE_ATTRIBUTES&&!(attrs&FILE_ATTRIBUTE_DIRECTORY);
 }
 DWORD written{};
 bool ok=WriteFile(file,text.data(),DWORD(text.size()),&written,nullptr)&&written==text.size();
 CloseHandle(file);return ok;
}
inline bool open(HWND owner){
 wchar_t folder[MAX_PATH]{};
 auto n=GetSystemDirectoryW(folder,MAX_PATH);
 if(!n||n>=MAX_PATH||!ensure())return false;
 auto editor=std::wstring(folder)+L"\\notepad.exe";
 auto args=L"\""+path()+L"\"";
 return reinterpret_cast<INT_PTR>(ShellExecuteW(owner,L"open",editor.c_str(),args.c_str(),nullptr,SW_SHOWNORMAL))>32;
}
}
