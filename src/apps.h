#pragma once
#include <windows.h>
#include <string>
#include <vector>

// Initialize COM on each calling thread. Treat id as an opaque UTF-16 string.
struct App { std::wstring name, id; };
std::vector<App> listApps();
std::vector<App> initialPins();
// Prefer 48px for a full catalog to limit the Windows shell cache.
HICON appIcon(const App&, int size); // caller owns the icon (DestroyIcon)
bool launchApp(const App&);
std::wstring windowAppId(HWND);
// Match a live window to a pin without weakening shortcut-to-shortcut equality.
std::wstring dockWindowId(const std::wstring& id, const std::vector<App>& pinned);
bool sameApp(const App&, const App&);
HICON dockIcon(const App& app, int pixels); // caller owns the icon
void rememberShortcut(const App&); // records shortcut metadata only, no resolution or launch
