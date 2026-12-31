#include "apps.h"
#include <appmodel.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <propkey.h>
#include <propvarutil.h>
#include <wrl/client.h>
#include <algorithm>
#include <map>
#include <mutex>

#pragma comment(lib, "ole32")
#pragma comment(lib, "uuid")
#pragma comment(lib, "shell32")
#pragma comment(lib, "propsys")
#pragma comment(lib, "gdi32")
#pragma comment(lib, "user32")

namespace {
using Microsoft::WRL::ComPtr;
using std::wstring;
constexpr wchar_t prefix[] = L"shell:AppsFolder\\";
bool eq(const wstring& a, const wstring& b) {
    return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL;
}
struct Less {
    bool operator()(const wstring& a, const wstring& b) const {
        return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_LESS_THAN;
    }
};
struct Entry {
    // PIDLs are data, not COM interfaces. They can cross STA boundaries.
    std::vector<BYTE> pidl;
    wstring model, target, arguments;
};
using Table = std::map<wstring, Entry, Less>;
Table catalog, pins, imported;
using Index = std::map<wstring, wstring, Less>;
Index byTarget, byPinTarget;
std::mutex guard;
wstring take(PWSTR p) {
    wstring s = p ? p : L"";
    CoTaskMemFree(p);
    return s;
}
wstring display(IShellItem* item, SIGDN kind) {
    PWSTR p = nullptr;
    item->GetDisplayName(kind, &p);
    return take(p);
}
wstring property(IShellItem2* item, REFPROPERTYKEY key) {
    PWSTR p = nullptr;
    item->GetString(key, &p);
    return take(p);
}
const Entry* lookupLocked(const wstring& id) {
    auto a = catalog.find(id);
    if (a != catalog.end()) return &a->second;
    auto p = pins.find(id);
    return p == pins.end() ? nullptr : &p->second;
}
const Entry* identityLocked(const wstring& id) {
    auto it = imported.find(id);
    return it == imported.end() ? lookupLocked(id) : &it->second;
}
std::vector<App> enumerate(IShellItem* root, bool isPin) {
    std::vector<App> result;
    ComPtr<IEnumShellItems> iter;
    if (FAILED(root->BindToHandler(nullptr, BHID_EnumItems, IID_PPV_ARGS(&iter)))) return result;
    Table table;
    Index index;
    for (;;) {
        ComPtr<IShellItem> item;
        if (iter->Next(1, &item, nullptr) != S_OK || !item) break;
        ComPtr<IShellItem2> info;
        if (FAILED(item.As(&info))) continue;
        wstring name = display(item.Get(), SIGDN_NORMALDISPLAY);
        if (name.empty()) continue;
        Entry e;
        e.model = property(info.Get(), PKEY_AppUserModel_ID);
        e.target = property(info.Get(), PKEY_Link_TargetParsingPath);
        if (!e.target.empty()) e.arguments = property(info.Get(), PKEY_Link_Arguments);
        wstring id;
        if (isPin) {
            id = display(item.Get(), SIGDN_FILESYSPATH);
            if (id.size() <= 4 || !eq(id.substr(id.size() - 4), L".lnk")) continue;
        } else if (!e.model.empty()) {
            id = prefix + e.model;
        } else {
            id = display(item.Get(), SIGDN_DESKTOPABSOLUTEPARSING);
        }
        if (id.empty()) continue;
        PIDLIST_ABSOLUTE raw = nullptr;
        if (SUCCEEDED(SHGetIDListFromObject(item.Get(), &raw)) && raw) {
            BYTE* ptr = reinterpret_cast<BYTE*>(raw);
            e.pidl.assign(ptr, ptr + ILGetSize(raw));
            CoTaskMemFree(raw);
        }
        auto inserted = table.emplace(id, std::move(e));
        if (inserted.second) {
            result.push_back({name, id});
            const auto& target = inserted.first->second.target;
            if (!target.empty()) {
                auto unique = index.emplace(target, id);
                if (!unique.second) unique.first->second.clear();
            }
        }
    }
    std::sort(result.begin(), result.end(), [](const App& a, const App& b) {
        return CompareStringEx(LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE | SORT_DIGITSASNUMBERS,
            a.name.c_str(), -1, b.name.c_str(), -1, nullptr, nullptr, 0) == CSTR_LESS_THAN;
    });
    std::lock_guard<std::mutex> lock(guard);
    (isPin ? pins : catalog).swap(table);
    (isPin ? byPinTarget : byTarget).swap(index);
    return result;
}
PIDLIST_ABSOLUTE getPidl(const wstring& id) {
    {
        std::lock_guard<std::mutex> lock(guard);
        const Entry* e = lookupLocked(id);
        if (e && !e->pidl.empty())
            return ILCloneFull(reinterpret_cast<PCIDLIST_ABSOLUTE>(e->pidl.data()));
    }
    PIDLIST_ABSOLUTE pidl = nullptr;
    if (!id.empty()) SHParseDisplayName(id.c_str(), nullptr, &pidl, 0, nullptr);
    return pidl;
}
wstring windowModel(HWND hwnd) {
    ComPtr<IPropertyStore> store;
    if (FAILED(SHGetPropertyStoreForWindow(hwnd, IID_PPV_ARGS(&store)))) return {};
    PROPVARIANT v{};
    wstring result;
    if (SUCCEEDED(store->GetValue(PKEY_AppUserModel_ID, &v)) && v.vt == VT_LPWSTR && v.pwszVal)
        result = v.pwszVal;
    PropVariantClear(&v);
    return result;
}
// Squirrel apps such as Discord run from app-1.2.3\Name.exe, whereas
// their shortcuts point to the stable parent directory's Name.exe.
wstring unversionedTarget(const wstring& path) {
    auto file = path.rfind(L'\\');
    if (file == wstring::npos || file == 0) return {};
    auto parent = path.rfind(L'\\', file - 1);
    if (parent == wstring::npos || file < parent + 6 ||
        !eq(path.substr(parent + 1, 4), L"app-") ||
        path[parent + 5] < L'0' || path[parent + 5] > L'9') return {};
    return path.substr(0, parent) + path.substr(file);
}
// Never guess between shortcuts with distinct arguments, even if their
// executable matches. Shell hosts may be referenced only by an installer.
bool uniqueTargetLocked(const wstring& path) {
    const auto file = path.rfind(L'\\');
    const auto base = path.substr(file == wstring::npos ? 0 : file + 1);
    for (auto host : {L"cmd.exe", L"powershell.exe", L"pwsh.exe", L"rundll32.exe",
                      L"msiexec.exe", L"wscript.exe", L"cscript.exe"})
        if (eq(base, host)) return false;
    auto a = byTarget.find(path), p = byPinTarget.find(path);
    return (a == byTarget.end() || !a->second.empty()) &&
           (p == byPinTarget.end() || !p->second.empty());
}
}

std::vector<App> listApps() {
    ComPtr<IShellItem> root;
    if (FAILED(SHGetKnownFolderItem(FOLDERID_AppsFolder, KF_FLAG_DEFAULT, nullptr, IID_PPV_ARGS(&root)))) return {};
    return enumerate(root.Get(), false);
}

std::vector<App> initialPins() {
    PWSTR raw = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_UserPinned, KF_FLAG_DEFAULT, nullptr, &raw))) return {};
    wstring path = take(raw) + L"\\TaskBar";
    ComPtr<IShellItem> root;
    if (FAILED(SHCreateItemFromParsingName(path.c_str(), nullptr, IID_PPV_ARGS(&root)))) return {};
    return enumerate(root.Get(), true);
}

HICON appIcon(const App& app, int size) {
    if (size < 1 || size > 512 || app.id.empty()) return nullptr;
    HICON icon = nullptr;
    PIDLIST_ABSOLUTE pidl = getPidl(app.id);
    if (!pidl) return nullptr;
    ComPtr<IShellItemImageFactory> factory;
    if (SUCCEEDED(SHCreateItemFromIDList(pidl, IID_PPV_ARGS(&factory)))) {
        HBITMAP rgba = nullptr;
        if (SUCCEEDED(factory->GetImage({size,size}, SIIGBF_ICONONLY, &rgba)) && rgba) {
            BITMAP bm{};
            if (GetObjectW(rgba, sizeof(bm), &bm) && bm.bmWidth && bm.bmHeight) {
                std::vector<BYTE> mask(((bm.bmWidth + 15) / 16) * 2 * bm.bmHeight);
                HBITMAP mono = CreateBitmap(bm.bmWidth, bm.bmHeight, 1, 1, mask.data());
                if (mono) {
                    ICONINFO ii{TRUE, 0, 0, mono, rgba};
                    icon = CreateIconIndirect(&ii);
                    DeleteObject(mono);
                }
            }
            DeleteObject(rgba);
        }
    }
    if (!icon) {
        SHFILEINFOW fi{};
        if (SHGetFileInfoW(reinterpret_cast<LPCWSTR>(pidl), 0, &fi, sizeof(fi),
            SHGFI_PIDL | SHGFI_ICON | SHGFI_LARGEICON)) icon = fi.hIcon;
    }
    CoTaskMemFree(pidl);
    return icon;
}

bool launchApp(const App& app) {
    PIDLIST_ABSOLUTE pidl = getPidl(app.id);
    if (!pidl) return false;
    SHELLEXECUTEINFOW se{};
    se.cbSize = sizeof(se);
    se.fMask = SEE_MASK_INVOKEIDLIST | SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC;
    se.lpIDList = pidl;
    se.nShow = SW_SHOWNORMAL;
    bool ok = ShellExecuteExW(&se) != FALSE;
    CoTaskMemFree(pidl);
    return ok;
}

std::wstring windowAppId(HWND hwnd) {
    DWORD pid = 0;
    if (!GetWindowThreadProcessId(hwnd, &pid) || !pid) return {};
    wstring model = windowModel(hwnd), path;
    if (HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
        wchar_t buf[2048];
        DWORD n = ARRAYSIZE(buf);
        if (QueryFullProcessImageNameW(process, 0, buf, &n)) path.assign(buf,n);
        UINT32 len = ARRAYSIZE(buf);
        if (model.empty() && GetApplicationUserModelId(process,&len,buf) == ERROR_SUCCESS) model = buf;
        CloseHandle(process);
    }
    if (model.empty() && path.size() >= 13 && eq(path.substr(path.size()-13), L"\\explorer.exe"))
        model = L"Microsoft.Windows.Explorer";
    std::lock_guard<std::mutex> lock(guard);
    if (!model.empty()) {
        auto it = catalog.find(prefix + model);
        if (it != catalog.end()) return it->first;
        for (const auto& p : pins) if (eq(p.second.model, model)) return p.first;
    }
    for (const auto& target : {path, unversionedTarget(path)}) {
        if (target.empty() || !uniqueTargetLocked(target)) continue;
        auto a = byTarget.find(target);
        if (a != byTarget.end()) return a->second;
        auto p = byPinTarget.find(target);
        if (p != byPinTarget.end()) return p->second;
    }
    return path.empty() && !model.empty() ? prefix + model : path;
}

// Preserve .lnk identity for launching. Read metadata once at pin/load time;
// never invoke Resolve(), execute the target, or keep COM objects in the cache.
void rememberShortcut(const App& a) {
    if (a.id.size() < 5 || _wcsicmp(a.id.c_str()+a.id.size()-4,L".lnk")) return;
    ComPtr<IShellLinkW> link;
    ComPtr<IPersistFile> file;
    if (FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link))) ||
        FAILED(link.As(&file)) || FAILED(file->Load(a.id.c_str(),STGM_READ))) return;
    wchar_t target[4096]{},args[4096]{};
    if (FAILED(link->GetArguments(args,ARRAYSIZE(args))) || wcslen(args)>=ARRAYSIZE(args)-1) return;
    Entry e;
    e.arguments=args;
    if(link->GetPath(target,ARRAYSIZE(target),nullptr,SLGP_RAWPATH)==S_OK&&target[0]){
        e.target=target;
        if(wcschr(target,L'%')){
            wchar_t expanded[4096]{};
            DWORD n=ExpandEnvironmentStringsW(target,expanded,ARRAYSIZE(expanded));
            if(n&&n<=ARRAYSIZE(expanded))e.target=expanded;
        }
    }
    ComPtr<IPropertyStore> store;
    if(SUCCEEDED(link.As(&store))){
        PROPVARIANT model{};
        if(SUCCEEDED(store->GetValue(PKEY_AppUserModel_ID,&model))&&model.vt==VT_LPWSTR&&model.pwszVal)
            e.model=model.pwszVal;
        PropVariantClear(&model);
    }
    std::lock_guard<std::mutex> lock(guard);
    if(const auto* known=lookupLocked(a.id)){
        if(e.model.empty())e.model=known->model;
        if(e.target.empty())e.target=known->target;
    }
    if(e.model.empty()&&e.target.empty())return;
    if (imported.size()>=512 && !imported.count(a.id))return;
    imported[a.id]=std::move(e);
}

// Windows often omits launch switches on an AppsFolder entry. Bind its live
// windows to the unique pin with that AppUserModelID. Never guess between
// profiles, or use an exe name/title as the only evidence for this fallback.
std::wstring dockWindowId(const wstring& id, const std::vector<App>& pinned) {
    if(id.empty()||pinned.empty())return id;
    std::lock_guard<std::mutex> lock(guard);
    const Entry* window=lookupLocked(id);
    const wstring* model=window?&window->model:nullptr;
    wstring explicitModel;
    if(!model&&id.rfind(prefix,0)==0){
        explicitModel=id.substr(ARRAYSIZE(prefix)-1);
        model=&explicitModel;
    }
    if(!model||model->empty())return id;
    const App* candidate=nullptr;
    for(const auto& pin:pinned){
        if(eq(pin.id,id))return pin.id;
        const Entry* e=identityLocked(pin.id);
        if(!e||!eq(e->model,*model))continue;
        if(window&&!window->target.empty()&&!e->target.empty()&&!eq(e->target,window->target))continue;
        if(window&&!window->arguments.empty()&&window->arguments!=e->arguments)continue;
        if(candidate)return id;
        candidate=&pin;
    }
    return candidate?candidate->id:id;
}

bool sameApp(const App& a, const App& b) {
    if (a.id.empty() || b.id.empty()) return false;
    if (eq(a.id, b.id)) return true;
    if (a.id.rfind(prefix, 0) == 0 && b.id.rfind(prefix, 0) == 0) return false;
    std::lock_guard<std::mutex> lock(guard);
    const Entry* x=identityLocked(a.id);
    const Entry* y=identityLocked(b.id);
    if(x&&y){if(x->arguments!=y->arguments)return false;}
    else if((x&&!x->arguments.empty())||(y&&!y->arguments.empty()))return false;
    if(x&&y&&!x->model.empty()&&!y->model.empty())return eq(x->model,y->model);
    const auto& tx = x ? x->target : a.id;
    return !tx.empty() && eq(tx, y ? y->target : b.id) && uniqueTargetLocked(tx);
}


#include <wincodec.h>
#pragma comment(lib, "windowscodecs")
namespace {
// Read a local icon resource as data. Do not execute its target or resolve
// shortcuts over the network. The Shell's 48px catalog remains separate.
HICON resourceIcon(const wstring& path, int index) {
    if (path.size() < 7 || path[1] != L':' || path[2] != L'\\') return nullptr;
    const auto ext = path.substr(path.size() - 4);
    if (!eq(ext,L".ico") && !eq(ext,L".exe") && !eq(ext,L".dll") && !eq(ext,L".icl")) return nullptr;
    if (GetDriveTypeW(path.substr(0,3).c_str()) != DRIVE_FIXED) return nullptr;
    HICON icon = nullptr;
    PrivateExtractIconsW(path.c_str(), index, 256, 256, &icon, nullptr, 1, LR_DEFAULTCOLOR);
    return icon;
}
HICON loadDockResource(const App& app) {
    wstring target = app.id, model;
    {
        std::lock_guard<std::mutex> lock(guard);
        if (const auto* e = lookupLocked(app.id)) { target=e->target; model=e->model; }
    }
    if (app.id.size() > 4 && eq(app.id.substr(app.id.size()-4), L".lnk")) {
        ComPtr<IShellLinkW> link;
        ComPtr<IPersistFile> file;
        if (SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link))) &&
            SUCCEEDED(link.As(&file)) && SUCCEEDED(file->Load(app.id.c_str(), STGM_READ))) {
            wchar_t path[2048]{}, expanded[2048]{};
            int index=0;
            if (SUCCEEDED(link->GetIconLocation(path,ARRAYSIZE(path),&index)) && *path) {
                auto n=ExpandEnvironmentStringsW(path,expanded,ARRAYSIZE(expanded));
                if (n && n<=ARRAYSIZE(expanded)) if (auto icon=resourceIcon(expanded,index)) return icon;
            }
            if (SUCCEEDED(link->GetPath(path,ARRAYSIZE(path),nullptr,SLGP_RAWPATH)) && *path) target=path;
        }
    }
    if (eq(model,L"Microsoft.Windows.Explorer")) {
        wchar_t windows[MAX_PATH]{};
        if (auto n=GetWindowsDirectoryW(windows,MAX_PATH); n && n<MAX_PATH)
            target=wstring(windows)+L"\\explorer.exe";
    }
    return resourceIcon(target,0);
}
HICON reduceDockResource(HICON icon, UINT size) {
    ComPtr<IWICImagingFactory> wic;
    ComPtr<IWICBitmap> bitmap;
    ComPtr<IWICBitmapSource> premul, straight;
    ComPtr<IWICBitmapScaler> scaled;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic))) ||
        FAILED(wic->CreateBitmapFromHICON(icon,&bitmap)) ||
        FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppPBGRA,bitmap.Get(),&premul)) ||
        FAILED(wic->CreateBitmapScaler(&scaled)) ||
        FAILED(scaled->Initialize(premul.Get(),size,size,WICBitmapInterpolationModeFant)) ||
        FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppBGRA,scaled.Get(),&straight))) return nullptr;
    BITMAPINFO info{};
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=LONG(size);
    info.bmiHeader.biHeight=-LONG(size);
    info.bmiHeader.biPlanes=1;
    info.bmiHeader.biBitCount=32;
    void* bits=nullptr;
    HBITMAP color=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    HICON result=nullptr;
    if (color && bits && SUCCEEDED(straight->CopyPixels(nullptr,size*4,size*size*4,static_cast<BYTE*>(bits)))) {
        std::vector<BYTE> mask(((size + 15) / 16) * 2 * size);
        if (auto mono=CreateBitmap(size,size,1,1,mask.data())) {
            ICONINFO ii{TRUE,0,0,mono,color};
            result=CreateIconIndirect(&ii);
            DeleteObject(mono);
        }
    }
    if (color) DeleteObject(color);
    return result;
}
}

HICON dockIcon(const App& app, int pixels) {
    if (app.id.empty() || pixels < 1 || pixels > 256) return nullptr;
    if (HICON source = loadDockResource(app)) {
        HICON scaled = reduceDockResource(source,UINT(pixels));
        DestroyIcon(source);
        if (scaled) return scaled;
    }
    return appIcon(app, std::min(pixels,48));
}
