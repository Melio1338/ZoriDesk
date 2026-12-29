#pragma once
#include <windows.h>
#include <string>

namespace ZoriDeskMedia {
struct State {
    std::wstring title, artist;
    bool available = false, playing = false;
};
// UI-thread API. The worker posts msg with both parameters zero.
State snapshot();
void start(HWND notify, UINT msg);
void stop();
void action(int id); // -1 previous, 0 toggle playback, +1 next
}
