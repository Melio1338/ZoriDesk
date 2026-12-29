#pragma once
#include <vector>
#include <algorithm>
#include <tlhelp32.h>
#include <fstream>
#include <string>
#include <filesystem>
// Only read the selected local Wallpaper Engine project. Don't run its scripts.
inline std::wstring wallpaperProject(){
 using namespace std;
 namespace fs=std::filesystem;
 HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(h==INVALID_HANDLE_VALUE)return {};
 PROCESSENTRY32 e={sizeof e};wstring config;
 for(BOOL ok=Process32First(h,&e);ok;ok=Process32Next(h,&e)){
  if(_wcsicmp(e.szExeFile,L"wallpaper64.exe")&&_wcsicmp(e.szExeFile,L"wallpaper32.exe"))continue;
  HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,e.th32ProcessID);
  if(!p)continue;
  wchar_t exe[2048];DWORD n=2048;
  if(QueryFullProcessImageName(p,0,exe,&n))config=(fs::path(exe).parent_path()/L"config.json").wstring();
  CloseHandle(p);break;
 }
 CloseHandle(h);if(config.empty())return {};
 ifstream f(config,ios::binary);if(!f)return {};
 string s(512*1024,0);f.read(s.data(),s.size());s.resize(size_t(f.gcount()));
 size_t i=0;
 for(auto key:{"\"wallpaperconfig\"","\"selectedwallpapers\"","\"Monitor0\"","\"file\""}){
  i=s.find(key,i);if(i==string::npos)return {};
  i+=strlen(key);
 }
 i=s.find('"',i);if(i==string::npos)return {};auto j=s.find('"',++i);
 if(j==string::npos||j-i<4||j-i>1900||s[i+1]!=':'||s[i+2]!='/')return {};
 auto folder=fs::u8path(s.substr(i,j-i)).parent_path();
 error_code ec;
 for(auto file:{L"assets/img/bg.jpg",L"preview.jpg",L"preview.png"}){
  auto path=folder/file;if(fs::is_regular_file(path,ec))return path.wstring();
 }
 return {};
}
// Keep only a heavily reduced and blurred frame, never a full-resolution screen copy.
struct Backdrop {
 std::vector<BYTE> pixels;
 int w=0,h=0;
 void release(){std::vector<BYTE>().swap(pixels);w=h=0;}
 void capture(RECT bounds){
  release();int width=bounds.right-bounds.left,height=bounds.bottom-bounds.top;
  if(width<=0||height<=0)return;
  float ratio=320.f/std::max(width,height);
  w=std::max(1,int(width*ratio+.5f));h=std::max(1,int(height*ratio+.5f));
  BITMAPINFO info={};info.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
  HDC src=GetDC(nullptr);if(!src)return;
  HDC dst=CreateCompatibleDC(src);void* data=nullptr;
  HBITMAP miniBmp=CreateDIBSection(src,&info,DIB_RGB_COLORS,&data,nullptr,0);
  if(dst&&miniBmp&&data){
   auto old=SelectObject(dst,miniBmp);
   SetStretchBltMode(dst,HALFTONE);SetBrushOrgEx(dst,0,0,nullptr);
   if(StretchBlt(dst,0,0,w,h,src,bounds.left,bounds.top,width,height,SRCCOPY|CAPTUREBLT)){
    GdiFlush();pixels.assign((BYTE*)data,(BYTE*)data+w*h*4);
   }
   SelectObject(dst,old);
  }
  if(miniBmp)DeleteObject(miniBmp);if(dst)DeleteDC(dst);ReleaseDC(nullptr,src);
  if(pixels.empty())return;
  std::vector<BYTE> tmp(pixels.size(),255);
  constexpr int radius=4,span=2*radius+1;
  auto blur=[=](const BYTE* in,BYTE* out,int len,int lines,int step,int stride){
   for(int l=0;l<lines;l++)for(int c=0;c<3;c++){
    int pos=l*stride+c;
    auto value=[&](int x){return in[pos+std::clamp(x,0,len-1)*step];};
    int sum=0;for(int i=-radius;i<=radius;i++)sum+=value(i);
    for(int i=0;i<len;i++){
     out[pos+i*step]=BYTE((sum+span/2)/span);
     sum+=value(i+radius+1)-value(i-radius);
    }
   }
  };
  for(int pass=0;pass<3;pass++){blur(pixels.data(),tmp.data(),w,h,4,w*4);blur(tmp.data(),pixels.data(),h,w,w*4,4);}
  for(size_t k=3;k<pixels.size();k+=4)pixels[k]=255;
 }
};

