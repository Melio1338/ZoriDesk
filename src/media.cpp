#include "media.h"
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Media.Control.h>
#include <atomic>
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
    std::deque<int> commands;
    Worker(HWND w, UINT m) : window(w), message(m) {}

    bool stopped() const noexcept { return WaitForSingleObject(quit.get(), 0) != WAIT_TIMEOUT; }
    void publish(State next) {
        std::lock_guard<std::mutex> guard(lock);
        if (!window || (state.available == next.available && state.playing == next.playing &&
                        state.artist == next.artist && state.title == next.title)) return;
        state = std::move(next);
        PostMessageW(window, message, 0, 0);
    }

    // WinRT calls may outlive the widget. Their completion handlers only
    // reference a private event and never keep a session or HWND alive.
    template<class T> bool finished(const T& op) {
        auto ready = std::make_shared<winrt::handle>(CreateEventW(nullptr, TRUE, FALSE, nullptr));
        if (!*ready) return false;
        op.Completed([ready](const auto&, AsyncStatus) noexcept { SetEvent(ready->get()); });
        const HANDLE events[]{quit.get(), ready->get()};
        if (WaitForMultipleObjects(2, events, FALSE, 4000) != WAIT_OBJECT_0 + 1) {
            op.Cancel();
            return false;
        }
        return op.Status() == AsyncStatus::Completed;
    }

    State read(const Session& session) {
        State s;
        if (!session) return s;
        auto info = session.GetPlaybackInfo();
        if (!info || info.PlaybackStatus() == Status::Closed) return s;
        s.available = true;
        s.playing = info.PlaybackStatus() == Status::Playing;
        // A play/pause or transport-control event need not fetch the title
        // and artist over WinRT again. Consume the flag before starting the
        // request so an event during the asynchronous call is not lost.
        if (!metadataDirty.exchange(false)) {
            std::lock_guard<std::mutex> guard(lock);
            if (state.available) {
                s.title = state.title;
                s.artist = state.artist;
                return s;
            }
        }
        try {
            auto request = session.TryGetMediaPropertiesAsync();
            if (finished(request)) {
                if (auto properties = request.GetResults()) {
                    s.title = label(properties.Title());
                    s.artist = label(properties.Artist());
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
        // No timeline subscription and no polling while idle.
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
        const HANDLE events[]{quit.get(), update.get()};
        SetEvent(update.get());
        while (WaitForMultipleObjects(2, events, FALSE, INFINITE) == WAIT_OBJECT_0 + 1) {
            std::deque<int> pending;
            {
                std::lock_guard<std::mutex> guard(lock);
                pending.swap(commands);
            }
            auto session = manager.GetCurrentSession();
            if (session != selected) {
                media.revoke();
                playback.revoke();
                selected = session;
                metadataDirty = true;
                // Never send a queued click to a newly selected player.
                pending.clear();
                if (session) {
                    media = session.MediaPropertiesChanged(winrt::auto_revoke, metadata);
                    playback = session.PlaybackInfoChanged(winrt::auto_revoke, signal);
                }
            }
            if (session) for (int id : pending) {
                if (stopped()) return;
                if (id) metadataDirty = true;
                auto op = id < 0 ? session.TrySkipPreviousAsync() :
                          id > 0 ? session.TrySkipNextAsync() : session.TryTogglePlayPauseAsync();
                if (finished(op)) (void)op.GetResults();
            }
            if (!stopped()) publish(read(session));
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
void action(int id) {
    if (!active || id < -1 || id > 1) return;
    std::lock_guard<std::mutex> guard(active->lock);
    if (!active->state.available || active->commands.size() >= 8) return;
    active->commands.push_back(id);
    SetEvent(active->update.get());
}
}
