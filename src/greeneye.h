#pragma once
// Greeneye Loader mod API (see GreeneyeLoader/ and common/README.md). Shared by the loader and
// every mod; plain C data only crosses between them.
//
// The loader (dbgcore.dll, or renamed to umpdc.dll / cfgmgr32.dll) reads greeneye\<id>\mod.json,
// loads greeneye\<id>\<dll> and calls its exported GreeneyeModStart once, before the game's own
// code runs where it can. A mod keeps working under its old proxy name too (standalone), so the
// helpers below also cover that case: the data folder is then the game folder.
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstddef>
#include <cwchar>
#include <cstring>
#include <string>

// The host's API. 3 (loader 1.2.4) only adds GreeneyeHost::loader, so mods keep "api": 2 in
// mod.json and still load under API 2 hosts (older loaders, Kiln's adapter).
constexpr uint32_t kGreeneyeApiVersion = 3;

enum GreeneyeSide : int { kGreeneyeClient = 1, kGreeneyeServer = 2 };

// Passed by the loader. Only ever grows by appending fields; check size before reading new ones.
struct GreeneyeHost {
    // API 1
    uint32_t size;                 // sizeof(GreeneyeHost) as the loader knows it
    uint32_t apiVersion;           // kGreeneyeApiVersion
    int side;                      // GreeneyeSide
    const wchar_t* modDir;         // ...\greeneye\<id>\ (trailing backslash)
    const wchar_t* gameDir;        // folder of the exe (trailing backslash)
    void (*log)(const char* line); // a line into greeneye\loader.log

    // API 2: the loader owns every hook, so a mod can be reloaded while the game runs (hot
    // reload, only with greeneye\hotreload.enable; see GreeneyeLoader/src/hot.cpp). A mod
    // installs its hooks with hook / redirectCall, never by patching itself, and every detour
    // takes a lease (greeneye::Lease) before it touches the mod's state.
    uint32_t generation;           // 1 at game start, 2, 3... for each reload of this mod
    bool hotReload;                // reloads can happen in this process
    void* token;                   // this generation, for enter
    // Lease: true while this generation is the active one (call on to the original when not).
    // Nested calls on one thread are fine. Always pair with leave.
    bool (*enter)(void* token);
    void (*leave)();
    // Unique match of pattern ("48 8B ?? 05") in the exe's code as it was before any of the
    // loader's hooks (also behind another mod's hook); module must be null.
    uint8_t* (*find)(const char* pattern, void* module);
    // The bytes at p as they were before the loader's hooks.
    void (*read)(const void* p, void* out, size_t n);
    // InstallHook: redirect the function at target (first len bytes, whole instructions; the
    // trampoline runs prologue instead of them when given) to detour. Returns what to call on.
    // Since loader 1.2.0, a reload may add hook sites. New sites are prepared during
    // startup and installed at the safe generation swap; see common/README.md.
    void* (*hook)(uint8_t* target, void* detour, size_t len, const uint8_t* prologue, size_t prologueLen);
    // The "call rel32" at call goes to detour instead; returns what it called before.
    void* (*redirectCall)(uint8_t* call, void* detour);
    // A safe point offered by the mod (no lease held): pending reloads may happen here.
    void (*poll)();
    // Zeroed memory of size bytes, the same for every generation of this mod (state that must
    // survive a reload). The first call with a key decides the size.
    void* (*keep)(const char* key, size_t size);

    // API 3 (loader 1.2.4): who runs the mods, e.g. "Greeneye Loader 1.2.4 as dbgcore.dll".
    // Read it only through greeneye::LoaderName / HostNamesLoader (apiVersion >= 3 and size).
    const char* loader;
};

// Exported by every mod: start the mod, return true if it is running.
using GreeneyeModStartFn = bool (*)(const GreeneyeHost* host);
#define GREENEYE_MOD_START extern "C" __declspec(dllexport) bool GreeneyeModStart(const GreeneyeHost* host)

// Optionally exported (GreeneyeModHot) for hot reload: before a newer generation starts, the old
// one is asked to prepare (stop starting new work; false: not now, ask again next frame) until
// ready; if the newer one then fails to start, the old one gets resume.
struct GreeneyeHot {
    uint32_t size; // sizeof(GreeneyeHot)
    bool (*prepare)();
    bool (*ready)();
    void (*resume)();
};
using GreeneyeModHotFn = const GreeneyeHot* (*)();
#define GREENEYE_MOD_HOT extern "C" __declspec(dllexport) const GreeneyeHot* GreeneyeModHot()

namespace greeneye {

// One running copy of a mod per process: the standalone proxy and the loader copy may both be
// installed; whichever starts first wins. The handle stays open for the life of the process.
inline bool ClaimProcess(const wchar_t* mod)
{
    wchar_t name[96];
    swprintf_s(name, L"Local\\Greeneye-%s-%lu", mod, GetCurrentProcessId());
    HANDLE claim = CreateMutexW(nullptr, FALSE, name);
    if (!claim)
        return false;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(claim);
        return false;
    }
    return true;
}

// The folder this mod keeps its settings and logs in: the mod's own folder under the loader,
// the game folder (the exe's) when standalone.
inline wchar_t* DataDirBuffer()
{
    static wchar_t dir[MAX_PATH] = L"";
    return dir;
}

inline void SetDataDir(const wchar_t* dir)
{
    wcsncpy_s(DataDirBuffer(), MAX_PATH, dir, _TRUNCATE);
}

// The exe's folder, with a trailing backslash.
inline void GameDir(wchar_t* out, size_t count)
{
    out[0] = 0;
    if (!GetModuleFileNameW(nullptr, out, static_cast<DWORD>(count)))
        return;
    if (wchar_t* slash = wcsrchr(out, L'\\'))
        slash[1] = 0;
}

// Standalone mode: data stays in the game folder, as before the loader.
inline void UseGameDirForData()
{
    wchar_t dir[MAX_PATH];
    GameDir(dir, MAX_PATH);
    SetDataDir(dir);
}

// Absolute path of file in the data folder; the game folder if no folder was set (an ini path
// must be absolute: GetPrivateProfile* looks for a bare name in the Windows folder).
inline const char* DataPath(const char* file)
{
    static thread_local char path[MAX_PATH * 3];
    char dir[MAX_PATH * 3] = "";
    wchar_t game[MAX_PATH];
    const wchar_t* from = DataDirBuffer();
    if (!*from) {
        GameDir(game, MAX_PATH);
        from = game;
    }
    WideCharToMultiByte(CP_ACP, 0, from, -1, dir, sizeof(dir), nullptr, nullptr);
    snprintf(path, sizeof(path), "%s%s", dir, file);
    return path;
}

// Where files the player makes (settings, looted chests, logs) are kept: the mod's folder in the game's greeneye\
// folder, whichever folder the mod runs from. Kiln runs a mod from its Library (a new folder for every version) when
// the player's own copy is in greeneye\, so files saved beside the DLL there were lost at each update. Empty: the
// data folder (standalone, or before SetSaveDir).
inline wchar_t* SaveDirBuffer()
{
    static wchar_t dir[MAX_PATH] = L"";
    return dir;
}

// The same file or folder on disk, however the two paths are spelled (case, short names, junctions, links): compared by
// volume and file id; by the full path text only when either can't be opened.
inline bool SameOnDisk(const std::wstring& a, const std::wstring& b)
{
    auto id = [](const std::wstring& p, BY_HANDLE_FILE_INFORMATION* info) {
        HANDLE h = CreateFileW(p.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                               FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        if (h == INVALID_HANDLE_VALUE) return false;
        const bool ok = GetFileInformationByHandle(h, info) != 0;
        CloseHandle(h);
        return ok;
    };
    BY_HANDLE_FILE_INFORMATION x{}, y{};
    if (id(a, &x) && id(b, &y))
        return x.dwVolumeSerialNumber == y.dwVolumeSerialNumber && x.nFileIndexHigh == y.nFileIndexHigh && x.nFileIndexLow == y.nFileIndexLow;
    wchar_t fa[MAX_PATH]{}, fb[MAX_PATH]{};
    GetFullPathNameW(a.c_str(), MAX_PATH, fa, nullptr);
    GetFullPathNameW(b.c_str(), MAX_PATH, fb, nullptr);
    return _wcsicmp(fa, fb) == 0;
}

// The mod.json in dir names this id ("id": "<id>").
inline bool FolderHoldsMod(const std::wstring& dir, const char* id)
{
    FILE* f = nullptr;
    if (_wfopen_s(&f, (dir + L"mod.json").c_str(), L"rb") || !f) return false;
    char text[4096]{};
    const size_t n = fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    text[n] = 0;
    const char* key = strstr(text, "\"id\"");
    if (!key) return false;
    const char* colon = strchr(key + 4, ':');
    const char* open = colon ? strchr(colon, '"') : nullptr;
    const char* close = open ? strchr(open + 1, '"') : nullptr;
    return close && size_t(close - open - 1) == strlen(id) && _strnicmp(open + 1, id, strlen(id)) == 0;
}

// modDir in <game>\greeneye\: kept as is (Greeneye Loader, or Kiln's own copy there). Elsewhere (Kiln's Library): the
// folder in <game>\greeneye\ whose mod.json is this mod (the player's own install, under any name), else
// <game>\greeneye\<id>\, made when missing. Returns true when that is not modDir.
inline bool SetSaveDir(const wchar_t* modDir, const char* id)
{
    wchar_t game[MAX_PATH];
    GameDir(game, MAX_PATH);
    const std::wstring root = std::wstring(game) + L"greeneye\\";
    wchar_t full[MAX_PATH]{};
    if (!modDir || !*modDir || !GetFullPathNameW(modDir, MAX_PATH, full, nullptr) || !*game) return false;
    if (_wcsnicmp(full, root.c_str(), root.size()) == 0) {
        wcsncpy_s(SaveDirBuffer(), MAX_PATH, full, _TRUNCATE);
        return false;
    }
    std::wstring dir;
    WIN32_FIND_DATAW fd{};
    HANDLE find = FindFirstFileW((root + L"*").c_str(), &fd);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
            const std::wstring d = root + fd.cFileName + L"\\";
            if (FolderHoldsMod(d, id)) {
                dir = d;
                break;
            }
        } while (FindNextFileW(find, &fd));
        FindClose(find);
    }
    if (dir.empty()) {
        wchar_t wide[64]{};
        MultiByteToWideChar(CP_UTF8, 0, id, -1, wide, 64);
        dir = root + wide + L"\\";
        CreateDirectoryW(root.c_str(), nullptr);
        CreateDirectoryW(dir.c_str(), nullptr);
    }
    wcsncpy_s(SaveDirBuffer(), MAX_PATH, dir.c_str(), _TRUNCATE);
    return !SameOnDisk(dir, modDir); // the same folder reached by another path: nothing to take in
}

// Absolute path of a file the player's game makes (see SaveDirBuffer); DataPath's folder before SetSaveDir.
inline const char* SavePath(const char* file)
{
    if (!*SaveDirBuffer()) return DataPath(file);
    static thread_local char path[MAX_PATH * 3];
    char dir[MAX_PATH * 3] = "";
    WideCharToMultiByte(CP_ACP, 0, SaveDirBuffer(), -1, dir, sizeof(dir), nullptr, nullptr);
    snprintf(path, sizeof(path), "%s%s", dir, file);
    return path;
}

// Under the loader: move file from the game folder into the mod folder once, so existing
// settings carry over. Does nothing if the mod folder already has it or the game folder has not.
inline void Migrate(const char* file)
{
    wchar_t game[MAX_PATH], from[MAX_PATH], to[MAX_PATH], wfile[MAX_PATH];
    GameDir(game, MAX_PATH);
    MultiByteToWideChar(CP_ACP, 0, file, -1, wfile, MAX_PATH);
    swprintf_s(from, L"%s%s", game, wfile);
    swprintf_s(to, L"%s%s", DataDirBuffer(), wfile);
    if (_wcsicmp(from, to) == 0 || GetFileAttributesW(to) != INVALID_FILE_ATTRIBUTES ||
        GetFileAttributesW(from) == INVALID_FILE_ATTRIBUTES)
        return;
    MoveFileExW(from, to, MOVEFILE_COPY_ALLOWED);
}

// True if this DLL is loaded under its standalone proxy name (e.g. L"wsock32.dll").
inline bool LoadedAs(HINSTANCE self, const wchar_t* proxyName)
{
    wchar_t path[MAX_PATH];
    if (!GetModuleFileNameW(self, path, MAX_PATH))
        return false;
    const wchar_t* file = wcsrchr(path, L'\\');
    return _wcsicmp(file ? file + 1 : path, proxyName) == 0;
}

// The host is usable by this mod (right API version, big enough).
inline bool HostOk(const GreeneyeHost* host)
{
    return host && host->apiVersion >= 1 && host->size >= offsetof(GreeneyeHost, generation) && host->modDir;
}

// The loader offers API 2 (hooks through the loader, leases, reloads).
inline bool HostHasHooks(const GreeneyeHost* host)
{
    // Up to keep, the last API 2 field: later fields (loader) are optional, so a host from an older
    // loader or another one still counts.
    return HostOk(host) && host->apiVersion >= 2 && host->size >= offsetof(GreeneyeHost, keep) + sizeof(host->keep) &&
           host->hook && host->enter;
}

// This module's host, once the mod has started under the loader with API 2 (null standalone).
inline const GreeneyeHost*& Host()
{
    static const GreeneyeHost* host = nullptr;
    return host;
}

// The host names its loader (API 3). Both the API version and the size must say so: another
// host built from an API 2 copy of this header may have appended fields of its own after keep,
// and those must never be read as this one.
inline bool HostNamesLoader(const GreeneyeHost* host)
{
    return HostOk(host) && host->apiVersion >= 3 && host->size >= offsetof(GreeneyeHost, loader) + sizeof(host->loader) &&
           host->loader;
}

// Which loader runs this mod, for the mod's own log or a support report.
inline const char* LoaderName(const GreeneyeHost* host)
{
    if (HostNamesLoader(host))
        return host->loader;
    return host ? "a loader that doesn't name itself (Greeneye Loader 1.2.3 or older, or another loader such as Kiln)"
                : "no loader (standalone)";
}

inline void UseHost(const GreeneyeHost* host)
{
    Host() = HostHasHooks(host) ? host : nullptr;
    // A host that doesn't name itself gets one line from each mod's first start, so a log from
    // another loader shows it at once (the Greeneye Loader names itself in its own first line).
    const bool first = host && (host->size < offsetof(GreeneyeHost, generation) + sizeof(host->generation) || host->generation <= 1);
    if (HostOk(host) && first && !HostNamesLoader(host)) {
        char line[256];
        snprintf(line, sizeof(line), "  (this mod runs under %s)", LoaderName(host));
        host->log(line);
    }
}

// A reload (generation 2 and later) belongs to the process the first generation claimed.
inline bool ClaimProcess(const wchar_t* mod, const GreeneyeHost* host)
{
    if (HostHasHooks(host) && host->generation > 1)
        return true;
    return ClaimProcess(mod);
}

// Held by a detour for as long as it runs the mod's code: a reload waits for every lease to end.
// Standalone (no host) it is always active.
class Lease {
public:
    Lease() : host_(Host()), active_(!host_ || host_->enter(host_->token)) {}
    ~Lease()
    {
        if (host_)
            host_->leave();
    }
    explicit operator bool() const { return active_; }
    Lease(const Lease&) = delete;
    Lease& operator=(const Lease&) = delete;

private:
    const GreeneyeHost* host_;
    bool active_;
};

} // namespace greeneye
