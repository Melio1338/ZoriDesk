#include <windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <wrl/client.h>
#include <atomic>
#include <cassert>
#include <cstdio>
using Microsoft::WRL::ComPtr;
using std::move;
#include "../../src/audiowatch.h"
int main(){
 using namespace AudioWatch;
 if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 2;
 auto h=CreateWindowExW(0,L"STATIC",nullptr,0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
 assert(h);
 auto watcher=new Listener(h);
 for(int n=0;n<1000;n++)watcher->OnNotify(nullptr);
 MSG msg{};
 assert(PeekMessage(&msg,h,message,message,PM_REMOVE));
 assert(!PeekMessage(&msg,h,message,message,PM_REMOVE));
 watcher->pending=false;
 watcher->OnDefaultDeviceChanged(eCapture,eMultimedia,nullptr);
 assert(!watcher->pending);
 watcher->OnDefaultDeviceChanged(eRender,eMultimedia,nullptr);
 assert(watcher->deviceChanged&&PeekMessage(&msg,h,message,message,PM_REMOVE));
 watcher->pending=false;watcher->detach();watcher->OnNotify(nullptr);
 assert(!PeekMessage(&msg,h,message,message,PM_REMOVE));
 watcher->Release();
 int connected=0;
 for(int i=0;i<5;i++){
  start(h);
  if(endpoint){float f=-1;assert(SUCCEEDED(endpoint->GetMasterVolumeLevelScalar(&f))&&f>=0&&f<=1);++connected;}
  stop();assert(!events&&!endpoint&&!devices);
 }
 DestroyWindow(h);CoUninitialize();
 printf("PASS: coalescing, device changes, shutdown, %d/5 read-only endpoint checks\n",connected);
}
