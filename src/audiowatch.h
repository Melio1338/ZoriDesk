#pragma once
// Windows audio callbacks run on another thread. They never touch the
// graphics state, query audio, unregister themselves or wait on the UI.
namespace AudioWatch {
constexpr UINT message=WM_APP+147;
class Listener final:public IAudioEndpointVolumeCallback,public IMMNotificationClient {
 std::atomic<ULONG> refs{1};
 std::atomic<HWND> receiver;
public:
 std::atomic<bool> pending{false},deviceChanged{false};
 explicit Listener(HWND h):receiver(h){}
 void detach(){receiver.store(nullptr);}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** result) override{
  if(!result)return E_POINTER;
  *result=nullptr;
  if(id==__uuidof(IUnknown)||id==__uuidof(IAudioEndpointVolumeCallback))*result=static_cast<IAudioEndpointVolumeCallback*>(this);
  else if(id==__uuidof(IMMNotificationClient))*result=static_cast<IMMNotificationClient*>(this);
  else return E_NOINTERFACE;
  AddRef();return S_OK;
 }
 ULONG STDMETHODCALLTYPE AddRef() override{return ++refs;}
 ULONG STDMETHODCALLTYPE Release() override{auto left=--refs;if(!left)delete this;return left;}
 void signal(){
  HWND h=receiver.load();
  if(h&&!pending.exchange(true)&&!PostMessage(h,message,0,0))pending=false;
 }
 HRESULT STDMETHODCALLTYPE OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA) override{signal();return S_OK;}
 HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow flow,ERole role,LPCWSTR) override{
  if(flow==eRender&&role==eMultimedia){deviceChanged=true;signal();}
  return S_OK;
 }
 HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR,DWORD) override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override{return S_OK;}
 HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR,const PROPERTYKEY) override{return S_OK;}
};
inline ComPtr<IMMDeviceEnumerator> devices;
inline ComPtr<IAudioEndpointVolume> endpoint;
inline Listener* events=nullptr;
inline void stop(){
 if(events){
  auto old=events;events=nullptr;old->detach();
  if(endpoint)endpoint->UnregisterControlChangeNotify(old);
  if(devices)devices->UnregisterEndpointNotificationCallback(old);
  old->Release();
 }
 endpoint.Reset();devices.Reset();
}
inline bool bind(){
 if(endpoint&&events)endpoint->UnregisterControlChangeNotify(events);
 endpoint.Reset();
 ComPtr<IMMDevice> d;
 if(!events||!devices||FAILED(devices->GetDefaultAudioEndpoint(eRender,eMultimedia,&d)))return false;
 ComPtr<IAudioEndpointVolume> v;
 if(FAILED(d->Activate(__uuidof(IAudioEndpointVolume),CLSCTX_ALL,nullptr,&v))||!v||
    FAILED(v->RegisterControlChangeNotify(events)))return false;
 endpoint=move(v);
 return true;
}
inline void start(HWND h){
 if(events)return;
 if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&devices))))return;
 events=new Listener(h);
 if(FAILED(devices->RegisterEndpointNotificationCallback(events))){
  events->Release();events=nullptr;devices.Reset();return;
 }
 bind();
}
}
