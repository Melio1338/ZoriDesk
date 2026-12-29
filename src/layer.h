#pragma once
// One small premultiplied bitmap per monitor. Pixels between modules have
// zero alpha, so clicks naturally pass to the desktop.
struct StripLayer{
 HDC dc=nullptr;HBITMAP bitmap=nullptr;HGDIOBJ old=nullptr;void* pixels=nullptr;
 SIZE size{};
 void clear(){
  if(dc&&old)SelectObject(dc,old);
  if(bitmap)DeleteObject(bitmap);
  if(dc)DeleteDC(dc);
  dc=nullptr;old=bitmap=nullptr;pixels=nullptr;
 }
 ~StripLayer(){clear();}
 bool begin(HWND h,Canvas& c){
  RECT r{};GetClientRect(h,&r);
  if(!r.right||!r.bottom)return false;
  if(!c.rt||!dc||size.cx!=r.right||size.cy!=r.bottom){
   c.release();clear();size={r.right,r.bottom};
   BITMAPINFO bi{};auto& b=bi.bmiHeader;b.biSize=sizeof b;b.biWidth=size.cx;b.biHeight=-size.cy;
   b.biPlanes=1;b.biBitCount=32;b.biCompression=BI_RGB;
   dc=CreateCompatibleDC(nullptr);if(!dc)return false;
   bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
   if(!bitmap||!pixels)return false;
   old=SelectObject(dc,bitmap);
   ComPtr<ID2D1DCRenderTarget> target;
   auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,
    D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
   if(FAILED(factory->CreateDCRenderTarget(&props,&target))||FAILED(target->BindDC(dc,&r)))return false;
   if(FAILED(target->CreateSolidColorBrush(D2D1::ColorF(0u),&c.brush)))return false;
   c.rt=target;
  }
  c.s=GetDpiForWindow(h)/96.f;c.w=size.cx/c.s;c.h=size.cy/c.s;
  c.rt->SetDpi(96*c.s,96*c.s);c.rt->BeginDraw();
  c.rt->Clear(D2D1::ColorF(0,0.f));
  c.rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
  return true;
 }
 bool present(HWND h,Canvas& c){
  if(FAILED(c.rt->EndDraw()))return false;
  POINT src{};BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
  return UpdateLayeredWindow(h,nullptr,nullptr,&size,dc,&src,0,&blend,ULW_ALPHA)!=FALSE;
 }
};
