#include "media.h"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>
#include <wincodec.h>
#include <wrl/client.h>
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
#include <atomic>
#include <algorithm>
#include <cmath>
#include <climits>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#pragma comment(lib, "windowsapp.lib")

namespace ZoriDeskMedia {
namespace {
using namespace winrt::Windows::Media::Control;
using Manager = GlobalSystemMediaTransportControlsSessionManager;
using Session = GlobalSystemMediaTransportControlsSession;
using Status = GlobalSystemMediaTransportControlsSessionPlaybackStatus;
using AsyncStatus = winrt::Windows::Foundation::AsyncStatus;
using Picture = winrt::Windows::Storage::Streams::IRandomAccessStreamReference;

// Decode a bounded in-memory thumbnail on the media thread. Do not use
// provider URLs, fetch tracks, or write cover art to the profile.
std::shared_ptr<const Artwork> decodeArtwork(BYTE* bytes, DWORD count) {
    using Microsoft::WRL::ComPtr;
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    UINT w=0,h=0;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateStream(&stream)) || FAILED(stream->InitializeFromMemory(bytes,count)) ||
        FAILED(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder)) ||
        FAILED(decoder->GetFrame(0,&frame)) || FAILED(frame->GetSize(&w,&h)) ||
        !w || !h || w>4096 || h>4096 || w*h>4194304) return {};
    constexpr UINT n=Artwork::side;
    const int edge=int(std::min(w,h));
    WICRect crop{(int(w)-edge)/2,(int(h)-edge)/2,edge,edge};
    ComPtr<IWICBitmapClipper> clip;
    ComPtr<IWICBitmapScaler> scale;
    ComPtr<IWICBitmapSource> pixels;
    auto art=std::make_shared<Artwork>();
    if (FAILED(factory->CreateBitmapClipper(&clip)) || FAILED(clip->Initialize(frame.Get(),&crop)) ||
        FAILED(factory->CreateBitmapScaler(&scale)) ||
        FAILED(scale->Initialize(clip.Get(),n,n,WICBitmapInterpolationModeLinear)) ||
        FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA,scale.Get(),&pixels)) ||
        FAILED(pixels->CopyPixels(nullptr,4*n,4*n*n,reinterpret_cast<BYTE*>(art->pixels)))) return {};
    // Antialias the corners once instead of allocating a D2D layer per paint.
    constexpr int r=30;
    for(int y=0;y<r;y++)for(int x=0;x<r;x++){
        float dx=r-x-.5f,dy=r-y-.5f;
        float opacity=std::clamp(r+.5f-std::sqrt(dx*dx+dy*dy),0.f,1.f);
        for(UINT row:{UINT(y),n-1-y})for(UINT col:{UINT(x),n-1-x}){
            auto p=reinterpret_cast<BYTE*>(&art->pixels[row*n+col]);
            for(int i=0;i<4;i++)p[i]=BYTE(p[i]*opacity);
        }
    }
    return art;
}

std::wstring label(const winrt::hstring& text) {
    size_t n = text.size() > 256 ? 256 : text.size();
    if (n && IS_HIGH_SURROGATE(text.c_str()[n - 1])) --n;
    std::wstring result(text.c_str(), n);
    for (auto& c : result) if (c < 32) c = L' ';
    return result;
}

struct Worker {
    HWND window;
    UINT message;
    winrt::handle quit{CreateEventW(nullptr, TRUE, FALSE, nullptr)};
    winrt::handle update{CreateEventW(nullptr, FALSE, TRUE, nullptr)};
    std::mutex lock;
    State state;
    std::atomic<bool> metadataDirty{true};
    std::atomic<bool> watching{false};
    ULONGLONG revision = 0, seekRevision = 0, source = 0;
    long long requestedPosition = -1;
    std::deque<int> commands;
    Worker(HWND w, UINT m) : window(w), message(m) {}

    bool stopped() const noexcept { return WaitForSingleObject(quit.get(), 0) != WAIT_TIMEOUT; }
    void publish(State next) {
        std::lock_guard<std::mutex> guard(lock);
        // A player can report the same moving clock many times per second.
        // Only correct meaningful drift. The popup extrapolates in between.
        auto predicted = state.position;
        if (state.playing && state.duration && next.measured >= state.measured) {
            const double elapsed = double(next.measured - state.measured) * state.rate;
            predicted += static_cast<long long>(std::min(elapsed, double(state.duration - predicted)));
        }
        const bool matchingClock = predicted == next.position ||
            (state.playing && next.playing && next.position > 0 && next.position < next.duration &&
             predicted < state.duration && std::abs(predicted - next.position) < 200);
        if (!window || (state.available == next.available && state.playing == next.playing &&
                        state.artwork == next.artwork && state.artist == next.artist && state.title == next.title &&
                        state.revision == next.revision && state.duration == next.duration &&
                        state.source == next.source && state.rate == next.rate &&
                        state.origin == next.origin && matchingClock &&
                        state.seekMin == next.seekMin && state.seekMax == next.seekMax &&
                        state.seekable == next.seekable)) return;
        // A click can arrive during TryGetMediaPropertiesAsync, after the
        // session switch was detected but before the UI knows about it.
        if (state.source != next.source) commands.clear();
        state = std::move(next);
        PostMessageW(window, message, 0, 0);
    }

    // WinRT calls may outlive the widget. Their completion handlers only
    // reference a private event and never keep a session or HWND alive.
    template<class T> bool finished(const T& op, DWORD timeout=4000) {
        auto ready = std::make_shared<winrt::handle>(CreateEventW(nullptr, TRUE, FALSE, nullptr));
        if (!*ready) return false;
        op.Completed([ready](const auto&, AsyncStatus) noexcept { SetEvent(ready->get()); });
        const HANDLE events[]{quit.get(), ready->get()};
        if (WaitForMultipleObjects(2, events, FALSE, timeout) != WAIT_OBJECT_0 + 1) {
            op.Cancel();
            return false;
        }
        return op.Status() == AsyncStatus::Completed;
    }

    void loadArtwork(const Picture& picture, State& s) noexcept {
        using namespace winrt::Windows::Storage::Streams;
        try {
            if(!picture || !watching || metadataDirty || stopped())return;
            auto open=picture.OpenReadAsync();
            if(!finished(open,180)||!watching||metadataDirty)return;
            auto stream=open.GetResults();
            if(!stream)return;
            auto size=stream.Size();
            if(!size||size>2*1024*1024)return;
            Buffer buffer{uint32_t(size)};
            auto read=stream.ReadAsync(buffer,uint32_t(size),InputStreamOptions::None);
            if(!finished(read,180)||!watching||metadataDirty)return;
            auto data=read.GetResults();
            if(!data||data.Length()!=size)return;
            s.artwork=decodeArtwork(data.data(),data.Length());
            if(s.artwork&&watching&&!metadataDirty&&!stopped())publish(std::move(s));
        } catch(...) { /* keep the vinyl fallback */ }
    }

    State read(const Session& session, Picture& picture) {
        State s;
        if (!session) return s;
        auto info = session.GetPlaybackInfo();
        if (!info || info.PlaybackStatus() == Status::Closed) return s;
        s.available = true;
        s.source = source;
        s.playing = info.PlaybackStatus() == Status::Playing;
        if (watching) try {
            auto timeline = session.GetTimelineProperties();
            if (timeline) {
                auto start = timeline.StartTime().count() / 10000;
                auto length = timeline.EndTime().count() / 10000 - start;
                if (length > 0 && length <= 7LL * 86400000) {
                    s.origin = start;
                    s.duration = length;
                    s.measured = GetTickCount64();
                    auto value = timeline.Position().count() / 10000 - start;
                    if (s.playing) {
                        auto rate = info.PlaybackRate();
                        if (rate && std::isfinite(rate.Value())) s.rate = std::clamp(rate.Value(),0.,32.);
                        auto age = winrt::clock::now().time_since_epoch().count() / 10000 -
                                   timeline.LastUpdatedTime().time_since_epoch().count() / 10000;
                        if (age > 0 && age <= length * 32) value += static_cast<long long>(age * s.rate);
                    }
                    s.position = std::clamp<long long>(value, 0, length);
                    auto controls = info.Controls();
                    if (controls && controls.IsPlaybackPositionEnabled() && start >= 0) {
                        auto lo = timeline.MinSeekTime().count() / 10000 - start;
                        auto hi = timeline.MaxSeekTime().count() / 10000 - start;
                        // Some providers leave both bounds at zero.
                        s.seekMin = std::clamp<long long>(lo, 0, length);
                        s.seekMax = hi > lo ? std::clamp<long long>(hi, 0, length) : length;
                        s.seekable = s.seekMin < s.seekMax;
                    }
                }
            }
        } catch (const winrt::hresult_error&) { /* timeline support is optional */ }
        s.revision = revision;
        // A play/pause or transport-control event need not fetch the title
        // and artist over WinRT again. Consume the flag before starting the
        // request so an event during the asynchronous call is not lost.
        if (!metadataDirty.exchange(false)) {
            std::lock_guard<std::mutex> guard(lock);
            if (state.available) {
                s.title = state.title;
                s.artist = state.artist;
                if(watching)s.artwork=state.artwork;
                return s;
            }
        }
        s.revision = ++revision;
        try {
            auto request = session.TryGetMediaPropertiesAsync();
            if (finished(request)) {
                if (auto properties = request.GetResults()) {
                    s.title = label(properties.Title());
                    s.artist = label(properties.Artist());
                    if(watching)try{picture=properties.Thumbnail();}catch(const winrt::hresult_error&){}
                    return s;
                }
            }
        } catch (const winrt::hresult_error&) { /* transport may still work */ }
        metadataDirty = true; // retry on the next event, never poll
        return s;
    }

    void observe(std::weak_ptr<Worker> weak) {
        auto request = Manager::RequestAsync();
        if (!finished(request)) return;
        auto manager = request.GetResults();
        if (!manager || stopped()) return;
        // Subscribe to timeline changes only while the player is visible.
        auto signal = [weak](const auto&, const auto&) noexcept {
            if (auto self = weak.lock()) SetEvent(self->update.get());
        };
        auto metadata = [weak](const auto&, const auto&) noexcept {
            if (auto self = weak.lock()) {
                self->metadataDirty = true;
                SetEvent(self->update.get());
            }
        };
        auto current = manager.CurrentSessionChanged(winrt::auto_revoke, signal);
        auto sessions = manager.SessionsChanged(winrt::auto_revoke, signal);
        Session selected{nullptr};
        Session::MediaPropertiesChanged_revoker media;
        Session::PlaybackInfoChanged_revoker playback;
        Session::TimelinePropertiesChanged_revoker timeline;
        bool observingTimeline = false;
        const HANDLE events[]{quit.get(), update.get()};
        SetEvent(update.get());
        while (WaitForMultipleObjects(2, events, FALSE, INFINITE) == WAIT_OBJECT_0 + 1) {
            std::deque<int> pending;
            long long target = -1;
            {
                std::lock_guard<std::mutex> guard(lock);
                pending.swap(commands);
                if (requestedPosition >= 0 && seekRevision == state.revision && state.seekable)
                    target = state.origin + requestedPosition;
                requestedPosition = -1;
            }
            auto session = manager.GetCurrentSession();
            if (session != selected) {
                media.revoke();
                playback.revoke();
                timeline.revoke(); observingTimeline = false;
                selected = session;
                ++source;
                metadataDirty = true;
                // Never send a queued click to a newly selected player.
                pending.clear();
                target = -1;
                if (session) {
                    media = session.MediaPropertiesChanged(winrt::auto_revoke, metadata);
                    playback = session.PlaybackInfoChanged(winrt::auto_revoke, signal);
                }
            }
            if (session && observingTimeline != watching.load()) {
                if (observingTimeline) { timeline.revoke(); observingTimeline = false; }
                else try {
                    timeline = session.TimelinePropertiesChanged(winrt::auto_revoke, signal);
                    observingTimeline = true;
                } catch (const winrt::hresult_error&) {}
            }
            if (session && target >= 0 && !metadataDirty && pending.empty() &&
                target <= LLONG_MAX / 10000) try {
                auto op = session.TryChangePlaybackPositionAsync(target * 10000);
                if (finished(op)) (void)op.GetResults();
            } catch (const winrt::hresult_error&) { /* remote player rejected seek */ }
            if (session) for (int id : pending) {
                if (stopped()) return;
                if (id) metadataDirty = true;
                auto op = id < 0 ? session.TrySkipPreviousAsync() :
                          id > 0 ? session.TrySkipNextAsync() : session.TryTogglePlayPauseAsync();
                if (finished(op)) (void)op.GetResults();
            }
            if (!stopped()) {
                Picture picture{nullptr};
                auto s=read(session,picture);
                if(!picture)publish(std::move(s));
                else {publish(s);loadArtwork(picture,s);}
            }
        }
    }

    static void run(std::shared_ptr<Worker> self) noexcept {
        try {
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
        } catch (...) { return; }
        try {
            DWORD delay = 2000;
            while (!self->stopped()) {
                try { self->observe(self); } catch (const winrt::hresult_error&) {}
                if (self->stopped()) break;
                self->publish({});
                if (WaitForSingleObject(self->quit.get(), delay) != WAIT_TIMEOUT) break;
                delay = 30000;
            }
        } catch (...) { /* remain usable without the media service */ }
        winrt::uninit_apartment();
    }
};
std::shared_ptr<Worker> active;
}

State snapshot() {
    if (!active) return {};
    std::lock_guard<std::mutex> guard(active->lock);
    return active->state;
}
void stop() {
    if (auto prior = std::move(active)) {
        std::lock_guard<std::mutex> guard(prior->lock);
        prior->window = nullptr;
        SetEvent(prior->quit.get());
    }
}
void start(HWND notify, UINT msg) {
    if (active && active->window == notify && active->message == msg) return;
    stop();
    if (!notify || !msg) return;
    try {
        auto worker = std::make_shared<Worker>(notify, msg);
        if (!worker->quit || !worker->update) return;
        std::thread(Worker::run, worker).detach();
        active = std::move(worker);
    } catch (...) { /* widget stays empty if thread creation fails */ }
}
void action(int id, ULONGLONG source) {
    if (!active || id < -1 || id > 1) return;
    std::lock_guard<std::mutex> guard(active->lock);
    if (!active->state.available || active->state.source != source || active->commands.size() >= 8) return;
    active->commands.push_back(id);
    SetEvent(active->update.get());
}
void watchTimeline(bool visible) {
    if (active && active->watching.exchange(visible) != visible) {
        if(visible)active->metadataDirty=true;
        SetEvent(active->update.get());
    }
}
void seek(long long position, ULONGLONG revision) {
    if (!active) return;
    std::lock_guard<std::mutex> guard(active->lock);
    const auto& s = active->state;
    if (!s.seekable || revision != s.revision) return;
    active->seekRevision = revision;
    active->requestedPosition = std::clamp(position, s.seekMin, s.seekMax);
    SetEvent(active->update.get());
}
}
