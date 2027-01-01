#pragma once
#include <d2d1.h>
#include "config.h"
#include "backdrop.h"
#include <dwrite.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <string>
#include <map>
#include <algorithm>
#include <cmath>
using namespace Microsoft::WRL;
using namespace std;
using Box=D2D1_RECT_F;
Box rect(float x,float y,float w,float h){return {x,y,x+w,y+h};}
float width(Box b){return b.right-b.left;}
float height(Box b){return b.bottom-b.top;}
Box pad(Box b,float p){return {b.left+p,b.top+p,b.right-p,b.bottom-p};}
bool inside(Box b,float x,float y){return x>=b.left&&x<b.right&&y>=b.top&&y<b.bottom;}
ComPtr<ID2D1Factory> factory;
// Keep the desktop panels independent of the short-lived GPU surface.
ComPtr<ID2D1Factory> overviewFactory;
ComPtr<IDWriteFactory> fonts;
ComPtr<IWICImagingFactory> wic;
map<int,ComPtr<IDWriteTextFormat>> formats;
bool graphics(){
 return SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf()))&&
 SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),(IUnknown**)fonts.GetAddressOf()))&&
 SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic)));
}
struct Canvas {
 ComPtr<ID2D1RenderTarget> rt;
 ComPtr<ID2D1SolidColorBrush> brush;
 // Two optional gradients per target, invalidated on palette changes.
 ComPtr<ID2D1LinearGradientBrush> dockBrush[2],sheen;
 unsigned sheenKey=0;
 int dockKey[2]={-1,-1};
 unsigned dockRevision[2]{};
 ComPtr<ID2D1Bitmap> paper,blurred;
 ComPtr<ID2D1BitmapBrush> paperBrush;
 bool gpu=false;
 Backdrop frame;
 void drawBlur(float opacity){
  if(opacity<=0||frame.pixels.empty())return;
  if(!blurred){
   auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE));
   rt->CreateBitmap(D2D1::SizeU(frame.w,frame.h),frame.pixels.data(),frame.w*4,props,&blurred);
  }
  if(blurred){
   rt->DrawBitmap(blurred.Get(),rect(0,0,w,h),opacity,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
   fill(rect(0,0,w,h),0,0x101014,opacity*(prefs.dim*.01f));
  }
 }
 map<wstring,ComPtr<ID2D1Bitmap>> images;
 float w=0,h=0,s=1;
 void clearImages(){frame.release();blurred.Reset();images.clear();}
 void release(){sheen.Reset();for(auto& b:dockBrush)b.Reset();clearImages();paperBrush.Reset();paper.Reset();brush.Reset();rt.Reset();gpu=false;}
 bool begin(HWND win,unsigned bg,bool accelerated=false){
  RECT r;GetClientRect(win,&r);s=GetDpiForWindow(win)/96.f;w=r.right/s;h=r.bottom/s;
  auto size=D2D1::SizeU(r.right,r.bottom);
  if(!size.width||!size.height)return false;
  if(!rt){
   // The overview has a frame clock. Waiting for a second vblank here would
   // stall the window thread and leave the DWM thumbnail geometry behind.
   ComPtr<ID2D1HwndRenderTarget> target;
   auto hwndProps=D2D1::HwndRenderTargetProperties(win,size,accelerated?D2D1_PRESENT_OPTIONS_IMMEDIATELY:D2D1_PRESENT_OPTIONS_NONE);
   if(accelerated&&!overviewFactory)D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,overviewFactory.GetAddressOf());
   gpu=accelerated&&overviewFactory&&SUCCEEDED(overviewFactory->CreateHwndRenderTarget(
     D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_HARDWARE),hwndProps,&target));
   if(!gpu){
    hwndProps.presentOptions=D2D1_PRESENT_OPTIONS_NONE;
    if(FAILED(factory->CreateHwndRenderTarget(D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE),hwndProps,&target)))return false;
   }
   rt=target;
   if(FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(0u),&brush))){release();return false;}
  }else if(rt->GetPixelSize().width!=size.width||rt->GetPixelSize().height!=size.height){
   ComPtr<ID2D1HwndRenderTarget> target;
   if(FAILED(rt.As(&target))||FAILED(target->Resize(size))){release();return false;}
  }
  rt->SetDpi(96*s,96*s);rt->BeginDraw();rt->Clear(D2D1::ColorF(bg));return true;
 }
 void end(){if(FAILED(rt->EndDraw()))release();}
 ID2D1Brush* color(unsigned c,float a=1){brush->SetColor(D2D1::ColorF(c,a));return brush.Get();}
 void fill(Box b,float rad,unsigned c,float a=1){rt->FillRoundedRectangle(D2D1::RoundedRect(b,rad,rad),color(c,a));}
 void surface(Box b,float r,unsigned hue,float opacity=.12f){
  if(!rt||width(b)<=1||height(b)<=1)return;
  if(!sheen||sheenKey!=hue){
   sheen.Reset();sheenKey=hue;
   D2D1_GRADIENT_STOP stops[]={{0,D2D1::ColorF(hue,1.f)},{.6f,D2D1::ColorF(hue,.16f)},{1,D2D1::ColorF(hue,0.f)}};
   ComPtr<ID2D1GradientStopCollection> gs;
   if(FAILED(rt->CreateGradientStopCollection(stops,3,&gs))||
      FAILED(rt->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({0,0},{1,1}),gs.Get(),&sheen)))return;
  }
  sheen->SetStartPoint({b.left,b.top});sheen->SetEndPoint({b.right,b.bottom});sheen->SetOpacity(opacity);
  rt->FillRoundedRectangle(D2D1::RoundedRect(b,r,r),sheen.Get());
  rt->DrawRoundedRectangle(D2D1::RoundedRect(pad(b,.55f),r,r),color(hue,opacity*.82f),1);
 }
 void line(Box b,float rad,unsigned c,float sw=1){rt->DrawRoundedRectangle(D2D1::RoundedRect(b,rad,rad),color(c),sw);}
 void text(const wstring& str,Box b,int size=14,unsigned c=0xffffff,bool bold=false,bool left=false,bool sym=false){
  auto& fmt=formats[size*8+bold*4+left*2+sym];
  if(!fmt){
   if(FAILED(fonts->CreateTextFormat(sym?L"Segoe Fluent Icons":L"Segoe UI",nullptr,bold?DWRITE_FONT_WEIGHT_SEMI_BOLD:DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,float(size),ZL(L"ru-RU",L"en-US"),&fmt)))return;
   fmt->SetTextAlignment(left?DWRITE_TEXT_ALIGNMENT_LEADING:DWRITE_TEXT_ALIGNMENT_CENTER);
   fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
   fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
   DWRITE_TRIMMING trim={DWRITE_TRIMMING_GRANULARITY_CHARACTER,0,0};
   ComPtr<IDWriteInlineObject> dots; fonts->CreateEllipsisTrimmingSign(fmt.Get(),&dots);fmt->SetTrimming(&trim,dots.Get());
  }
  rt->DrawText(str.c_str(),UINT32(str.size()),fmt.Get(),b,color(c),D2D1_DRAW_TEXT_OPTIONS_CLIP);
 }
 void glyph(const wchar_t* g,Box b,int size,unsigned c=0xffffff){text(g,b,size,c,false,false,true);}
 void image(HICON ico,const wstring& key,Box b){
  if(!ico){glyph(L"\uECAA",b,int(width(b)*.7));return;}
  auto& v=images[key];if(!v){
   ComPtr<IWICBitmap> bmp;
   ComPtr<IWICBitmapSource> pixels;
   if(SUCCEEDED(wic->CreateBitmapFromHICON(ico,&bmp))&&SUCCEEDED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA,bmp.Get(),&pixels)))rt->CreateBitmapFromWicBitmap(pixels.Get(),nullptr,&v);
  }
  if(v)rt->DrawBitmap(v.Get(),b);
  else glyph(L"\uECAA",b,int(width(b)*.7));
 }
 void wallpaper(){
  wchar_t path[2048]={};auto local=wallpaperProject();if(!local.empty())wcscpy_s(path,local.c_str());else SystemParametersInfoW(SPI_GETDESKWALLPAPER,2048,path,0);
  ComPtr<IWICBitmapDecoder> dec;ComPtr<IWICBitmapFrameDecode> frame;
  ComPtr<IWICBitmapScaler> scaler;ComPtr<IWICFormatConverter> conv;
  if(!path[0]||FAILED(wic->CreateDecoderFromFilename(path,nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&dec))||FAILED(dec->GetFrame(0,&frame)))return;
  UINT x,y;frame->GetSize(&x,&y);if(!x||!y)return;
  float k=min(1.f,1280.f/max(x,y));
  if(SUCCEEDED(wic->CreateBitmapScaler(&scaler))&&SUCCEEDED(scaler->Initialize(frame.Get(),max(1u,UINT(x*k)),max(1u,UINT(y*k)),WICBitmapInterpolationModeLinear))&&
   SUCCEEDED(wic->CreateFormatConverter(&conv))&&SUCCEEDED(conv->Initialize(scaler.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))
    rt->CreateBitmapFromWicBitmap(conv.Get(),nullptr,&paper);
 }
 void desk(Box b,float rad){
  if(!paper){fill(b,rad,0x1b416b);return;}
  auto sz=paper->GetSize();float k=max(width(b)/sz.width,height(b)/sz.height);
  auto& br=paperBrush;
  if(!br&&FAILED(rt->CreateBitmapBrush(paper.Get(),&br))){fill(b,rad,0x1b416b);return;}
  br->SetTransform(D2D1::Matrix3x2F::Scale(k,k)*D2D1::Matrix3x2F::Translation(b.left+(width(b)-sz.width*k)/2,b.top+(height(b)-sz.height*k)/2));
  rt->FillRoundedRectangle(D2D1::RoundedRect(b,rad,rad),br.Get());
 }
};

