#pragma once
#include <windows.h>
#include <string>
#include <memory>

namespace ZoriDeskMedia {
struct Artwork {
    static constexpr unsigned side=128;
    unsigned pixels[side*side];
};
struct State {
    std::wstring title, artist;
    bool available = false, playing = false;
    bool seekable = false;
    long long origin = 0, duration = 0, position = 0; // milliseconds
    ULONGLONG measured = 0, revision = 0, source = 0;
    long long seekMin = 0, seekMax = 0;
    double rate = 1.;
    std::shared_ptr<const Artwork> artwork;
};
// UI-thread API. The worker posts msg with both parameters zero.
State snapshot();
void start(HWND notify, UINT msg);
void stop();
void action(int id, ULONGLONG source); // -1 previous, 0 toggle playback, +1 next
void watchTimeline(bool visible);
void seek(long long position, ULONGLONG revision);
}
