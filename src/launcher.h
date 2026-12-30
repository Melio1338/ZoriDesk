#pragma once
#include <commdlg.h>
#pragma comment(lib,"comdlg32.lib")
int menu(HWND,vector<pair<int,wstring>>,POINT);
namespace Launcher {
inline unsigned revision=0;
inline int mode=-1;
inline vector<BYTE> rgba;
inline UINT w=0,h=0;
inline wstring path(){return settingsPath+L".launcher.png";}
inline bool decode(PCWSTR file){
 ComPtr<IWICBitmapDecoder> d;ComPtr<IWICBitmapFrameDecode> f;
 ComPtr<IWICBitmapScaler> scaled;ComPtr<IWICBitmapSource> src;
 UINT a=0,b=0;GUID kind{};
 if(!wic||FAILED(wic->CreateDecoderFromFilename(file,nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&d))||
    FAILED(d->GetContainerFormat(&kind))||kind!=GUID_ContainerFormatPng||
    FAILED(d->GetFrame(0,&f))||FAILED(f->GetSize(&a,&b))||!a||!b||a>8192||b>8192||uint64_t(a)*b>24000000)return false;
 auto side=max(a,b);UINT x=a,y=b;
 IWICBitmapSource* input=f.Get();
 if(side>160){
  x=max(1u,a*160/side);y=max(1u,b*160/side);
  if(FAILED(wic->CreateBitmapScaler(&scaled))||FAILED(scaled->Initialize(input,x,y,WICBitmapInterpolationModeFant)))return false;
  input=scaled.Get();
 }
 vector<BYTE> data(x*y*4);
 if(FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA,input,&src))||
    FAILED(src->CopyPixels(nullptr,x*4,x*y*4,data.data())))return false;
 w=x;h=y;rgba.swap(data);return true;
}
inline void init(){
 if(mode!=-1)return;
 mode=int(GetPrivateProfileIntW(L"Launcher",L"Style",0,settingsPath.c_str()));
 if(mode<0||mode>3||(mode==3&&!decode(path().c_str())))mode=0;
}
inline void draw(Canvas& c,float x,float y,float s){
 init();auto t=palette();
 if(mode==3&&!rgba.empty()){
  auto& bmp=c.images[L"@launcher"];
  if(!bmp){
   auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
   c.rt->CreateBitmap(D2D1::SizeU(w,h),rgba.data(),w*4,props,&bmp);
  }
  if(bmp){float k=.91f*s/max(w,h);c.rt->DrawBitmap(bmp.Get(),rect(x-w*k/2,y-h*k/2,w*k,h*k));return;}
 }
 if(mode==1){
  for(int a=-1;a<=1;a++)for(int b=-1;b<=1;b++)
   c.rt->FillEllipse(D2D1::Ellipse({x+a*s*.24f,y+b*s*.24f},s*.065f,s*.065f),c.color(t.ink,.95f));
 }else if(mode==2){
  for(int j=0;j<3;j++){
   float length=s*(j==1?.76f:.52f);
   c.fill(rect(x-length/2,y+(j-1)*s*.232f-.069f*s,length,s*.138f),s*.069f,j==1?t.accent:t.ink);
  }
 }else{
  // Asymmetric panes and a rising sun.
  c.fill(rect(x-.38f*s,y-.38f*s,.32f*s,.76f*s),s*.119f,t.ink);
  c.fill(rect(x+.035f*s,y+.043f*s,.345f*s,.337f*s),s*.102f,t.ink);
  c.rt->FillEllipse(D2D1::Ellipse({x+.205f*s,y-.21f*s},s*.176f,s*.176f),c.color(t.accent,1));
 }
}
inline void choose(HWND owner,Canvas& c){
 init();POINT p{};GetCursorPos(&p);
 vector<pair<int,wstring>> list;
 PCWSTR names[]={ZL(L"Заря",L"Dawn"),ZL(L"Девять точек",L"Nine dots"),ZL(L"Полосы",L"Bars"),ZL(L"Своя картинка PNG…",L"Custom PNG…")};
 for(int i=0;i<4;i++)list.push_back({i+1,wstring(i==mode?L"●   ":L"     ")+names[i]});
 wchar_t cls[64]{};GetClassNameW(owner,cls,64);
 list.push_back({0,L""});
 if(!wcscmp(cls,L"ZoriDeskDock"))list.push_back({6,ZL(L"Закрепить из файла…",L"Pin from file…")});
 if(owner!=prefWindow)list.push_back({5,ZL(L"Настройки ZoriDesk…",L"ZoriDesk Settings…")});
 int n=menu(owner,list,p)-1;
 if(n==5){PostMessageW(owner,WM_APP+279,0,0);return;}
 if(n==4){post(PreferencesPage);return;}
 if(n<0||n>3)return;
 if(n==3){
  wchar_t file[4096]{};OPENFILENAMEW d{sizeof d};d.hwndOwner=owner;
  d.lpstrFilter=L"PNG (*.png)\0*.png\0\0";d.lpstrFile=file;d.nMaxFile=4096;
  d.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT|OFN_PATHMUSTEXIST;
  if(!GetOpenFileNameW(&d))return;
  auto dest=path();auto temp=dest+L".tmp";
  if(!CopyFileW(file,temp.c_str(),FALSE)||!decode(temp.c_str())||!MoveFileExW(temp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING)){
   DeleteFileW(temp.c_str());mode=-1;init();
   MessageBoxW(owner,ZL(L"Не удалось сохранить PNG. Выберите изображение до 24 мегапикселей.",L"Could not save PNG. Choose an image up to 24 megapixels."),L"ZoriDesk",MB_ICONWARNING);return;
  }
 }else vector<BYTE>().swap(rgba);
 mode=n;++revision;
 if(prefWindow)InvalidateRect(prefWindow,nullptr,FALSE);
 if(!WritePrivateProfileStringW(L"Launcher",L"Style",to_wstring(mode).c_str(),settingsPath.c_str()))
  MessageBoxW(owner,ZL(L"Выбранный вид действует до перезапуска. Не удалось сохранить настройки.",L"Could not save settings. This style will last until restart."),L"ZoriDesk",MB_ICONWARNING);
 c.images.erase(L"@launcher");screen.images.erase(L"@launcher");
 InvalidateRect(owner,nullptr,FALSE);
}
}
