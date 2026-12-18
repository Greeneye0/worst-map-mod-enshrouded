#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cstdio>
#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <vector>

#include "patches.h"
#include "map_key_panel.h"
#include "scan.h"
#include "greeneye.h"
#include "async_io.h"
#include "layout_table.h"

#ifndef UMM_VERSION // build.bat / build-dev.bat pass mod.json's version
#define UMM_VERSION "dev"
#endif

// The stand-alone HD Map add-on (build-hd.bat): the same source as its own mod, greeneye\hd-map\hd-map.dll, for players
// without The Worst Map Mod. See kHdOnly in map_key_panel.cpp.
#ifdef UMM_HD_ONLY
#define UMM_TITLE "HD Map"
#define UMM_ID "hd-map"
#define UMM_LOG_FILE "hd_map.log"
#define UMM_STATUS_FILE "HDMap.status"
#define UMM_CLAIM L"HDMapStandalone"
#define UMM_KEPT "hd-map.state"
constexpr bool kHdOnlyBuild = true;
#else
#define UMM_TITLE "The Worst Map Mod"
#define UMM_ID "unlock-map-markers"
#define UMM_LOG_FILE "unlock_map_markers.log"
#define UMM_STATUS_FILE "UnlockMapMarkers.status"
#define UMM_CLAIM L"UnlockMapMarkers"
#define UMM_KEPT "unlock-map-markers.state"
constexpr bool kHdOnlyBuild = false;
#endif

namespace {

bool g_patchesApplied = false;
uintptr_t g_imageBase = 0;
unlock_map_markers::ResolvedSite g_resolvedSites[unlock_map_markers::kNumPatchSites]{};

// The log and status file live in the mod's folder (greeneye\unlock-map-markers\). The log is appended by
// async_io's thread, which a hot reload ends after writing what is queued; the next generation appends to the same file.
void LogMessage(const char* fmt, ...) {
    char message[1024]{};
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(message, sizeof(message), fmt, args);
    va_end(args);

    SYSTEMTIME st{};
    GetLocalTime(&st);

    // Written by async_io's thread: a slow disk no longer stalls the game
    char line[1100];
    std::snprintf(line, sizeof(line), "[%04u-%02u-%02u %02u:%02u:%02u.%03u] %s\n", st.wYear, st.wMonth, st.wDay,
                  st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, message);
    async_io::Append(greeneye::SavePath(UMM_LOG_FILE), line);
}

void WriteStatusFile(const char* state) {
    FILE* fp = nullptr;
    if (fopen_s(&fp, greeneye::SavePath(UMM_STATUS_FILE), "w") == 0 && fp) {
        std::fprintf(fp, "state=%s\n", state);
        std::fprintf(fp, "patched=%d\n", g_patchesApplied ? 1 : 0);
        std::fprintf(fp, "image_base=0x%llx\n", static_cast<unsigned long long>(g_imageBase));
        for (size_t i = 0; i < unlock_map_markers::kNumPatchSites; ++i) {
            const auto& spec = unlock_map_markers::kPatchSites[i];
            const auto& site = g_resolvedSites[i];
            const uintptr_t addr = reinterpret_cast<uintptr_t>(site.patchAddress);
            const uintptr_t rva = (addr >= g_imageBase) ? (addr - g_imageBase) : 0;
            std::fprintf(
                fp,
                "site_%zu=%s addr=0x%llx rva=0x%llx matches=%zu\n",
                i + 1,
                spec.name,
                static_cast<unsigned long long>(addr),
                static_cast<unsigned long long>(rva),
                site.matchCount
            );
        }
        std::fclose(fp);
    }
}

bool WriteProcessBytes(uint8_t* address, const uint8_t* bytes, size_t size) {
    if (!address || !bytes || size == 0) {
        return false;
    }
    DWORD oldProtect = 0;
    if (!VirtualProtect(address, size, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        LogMessage("VirtualProtect failed at %p (err=%lu)", address, GetLastError());
        return false;
    }
    std::memcpy(address, bytes, size);
    FlushInstructionCache(GetCurrentProcess(), address, size);
    DWORD dummy = 0;
    VirtualProtect(address, size, oldProtect, &dummy);
    return true;
}

// The byte patches sit inside functions, not where hooks go. They are matched in the live code in
// either state, so a hot-reloaded generation finds them already patched.
bool ResolveAllSites() {
    uint8_t* text = nullptr;
    size_t size = 0;
    if (!unlock_map_markers::GameText(text, size)) {
        LogMessage("ERROR: the game's .text section was not found");
        return false;
    }
    g_imageBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));

    // Each site is one feature (hidden markers, locked spires, real icons under rumors): one that is not found, or
    // not unique, stays off on its own and the rest of the mod goes on.
    size_t found = 0;
    for (size_t i = 0; i < unlock_map_markers::kNumPatchSites; ++i) {
        const auto& spec = unlock_map_markers::kPatchSites[i];
        g_resolvedSites[i] = unlock_map_markers::FindPatchSite(text, size, spec);
        auto& site = g_resolvedSites[i];
        if (site.state == unlock_map_markers::SiteMatchState::NotFound || !site.patchAddress) {
            LogMessage("marker patch %s off: not found in this game build", spec.name);
            site = {};
        } else if (site.matchCount != 1) {
            LogMessage("marker patch %s off: not unique in this game build (%zu matches)", spec.name, site.matchCount);
            site = {};
        } else {
            ++found;
            const uintptr_t rva = reinterpret_cast<uintptr_t>(site.patchAddress) - g_imageBase;
            LogMessage(
                "Resolved %s at %p (RVA 0x%llx, state=%d)",
                spec.name,
                site.patchAddress,
                static_cast<unsigned long long>(rva),
                static_cast<int>(site.state)
            );
        }
    }
    if (found < unlock_map_markers::kNumPatchSites)
        LogMessage("%zu of %zu marker patches found; the others are off", found, unlock_map_markers::kNumPatchSites);
    return true;
}

bool ApplyAllPatches() {
    if (!ResolveAllSites()) {
        WriteStatusFile("error_signature_not_found");
        return false;
    }

    // Settings > Advanced > Vanilla World Map: the game's bytes stay (a hot reload finding them patched leaves that to
    // the mod's switch, which waits until no thread is in them)
    const bool vanilla = kHdOnlyBuild || unlock_map_markers::VanillaWorldMapInConfig();
    bool allPatched = true;
    for (size_t i = 0; i < unlock_map_markers::kNumPatchSites; ++i) {
        const auto& spec = unlock_map_markers::kPatchSites[i];
        const auto& site = g_resolvedSites[i];
        if (!site.patchAddress) {
            allPatched = false;
            continue;
        }
        if (site.state == unlock_map_markers::SiteMatchState::AlreadyPatched) {
            continue;
        }
        if (vanilla) {
            allPatched = false;
            continue;
        }
        if (!WriteProcessBytes(site.patchAddress, spec.replacementBytes, spec.patchSize)) {
            LogMessage("ERROR: Failed to write patch for %s", spec.name);
            WriteStatusFile("error_write_failed");
            return false;
        }
        LogMessage("Applied patch %zu (%s, %zu bytes) at %p", i + 1, spec.name, spec.patchSize, site.patchAddress);
    }
    g_patchesApplied = true;
    unlock_map_markers::SetWorldMapPatchedAtLoad(allPatched);
    if (vanilla) LogMessage("Vanilla World Map: the marker patches are %s; the hooks below still go in",
                            allPatched ? "on, coming off" : "left off");

    if (!unlock_map_markers::InstallMapKeyPanelHook(&LogMessage)) {
        WriteStatusFile("error_hooks_failed");
        return false;
    }

    WriteStatusFile("active");
    if (kHdOnlyBuild) LogMessage("HD Map hooks are ACTIVE (the game's map and markers are left as they are).");
    else LogMessage("All %zu map marker unlock patches + MapKeyPanel hooks are ACTIVE.", unlock_map_markers::kNumPatchSites);
    return true;
}

} // namespace

namespace unlock_map_markers {
// The mod's switch (Ctrl + Shift + F12) puts the game's own bytes back, and the mod's again.
// Ctrl+Shift+F12 switches the patches while the game runs. The marker code they sit in runs on the game's worker
// threads, and a thread inside a site while its bytes change runs half old, half new code (two crashes reported by
// secretroff: an access violation, and the game's heap finding a block freed twice). So, as the loader writes its
// hooks: every other thread suspended, none inside or just before a site. False: one was, every try; nothing written.
// From the first SuspendThread to the last ResumeThread: no allocation, no log.
bool SetMarkerUnlockPatches(bool on) {
    struct Range {
        uintptr_t lo, hi;
    };
    Range ranges[kNumPatchSites]{};
    size_t rangeCount = 0;
    for (size_t i = 0; i < kNumPatchSites; ++i) {
        if (!g_resolvedSites[i].patchAddress) continue;
        const auto at = reinterpret_cast<uintptr_t>(g_resolvedSites[i].patchAddress);
        // Back to the start of the function it is in (sites 1 and 2 are 0x8b9 bytes into replicate_map_markers_for_ui)
        ranges[rangeCount++] = {at - 0x900, at + kPatchSites[i].patchSize};
    }
    if (rangeCount == 0) return true;
    std::vector<HANDLE> threads;
    threads.reserve(256);
    for (int attempt = 0; attempt < 20; ++attempt) {
        threads.clear();
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        if (snapshot == INVALID_HANDLE_VALUE) return false;
        const DWORD process = GetCurrentProcessId(), self = GetCurrentThreadId();
        THREADENTRY32 entry{sizeof(entry)};
        for (BOOL more = Thread32First(snapshot, &entry); more; more = Thread32Next(snapshot, &entry)) {
            if (entry.th32OwnerProcessID != process || entry.th32ThreadID == self) continue;
            if (HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_LIMITED_INFORMATION, FALSE,
                                      entry.th32ThreadID))
                threads.push_back(h);
        }
        CloseHandle(snapshot);
        bool suspended[1024]{};
        const size_t n = std::min<size_t>(threads.size(), 1024);
        bool clear = threads.size() <= 1024;
        for (size_t t = 0; t < n; ++t) suspended[t] = SuspendThread(threads[t]) != static_cast<DWORD>(-1);
        for (size_t t = 0; t < n && clear; ++t) {
            if (!suspended[t]) {
                DWORD code = 0; // only a thread that has ended may refuse
                if (!GetExitCodeThread(threads[t], &code) || code == STILL_ACTIVE) clear = false;
                continue;
            }
            CONTEXT context{};
            context.ContextFlags = CONTEXT_CONTROL; // also waits until the thread has stopped
            if (!GetThreadContext(threads[t], &context)) {
                clear = false;
                continue;
            }
            for (size_t r = 0; r < rangeCount; ++r) {
                if (context.Rip >= ranges[r].lo && context.Rip < ranges[r].hi) clear = false;
            }
        }
        if (clear) {
            for (size_t i = 0; i < kNumPatchSites; ++i) {
                const auto& site = g_resolvedSites[i];
                if (!site.patchAddress) continue;
                // WriteProcessBytes without its log line
                DWORD oldProtect = 0, dummy = 0;
                if (!VirtualProtect(site.patchAddress, kPatchSites[i].patchSize, PAGE_EXECUTE_READWRITE, &oldProtect)) continue;
                std::memcpy(site.patchAddress, on ? kPatchSites[i].replacementBytes : kPatchSites[i].originalBytes,
                            kPatchSites[i].patchSize);
                FlushInstructionCache(GetCurrentProcess(), site.patchAddress, kPatchSites[i].patchSize);
                VirtualProtect(site.patchAddress, kPatchSites[i].patchSize, oldProtect, &dummy);
            }
        }
        for (size_t t = 0; t < threads.size(); ++t) {
            if (t < n && suspended[t]) ResumeThread(threads[t]);
            CloseHandle(threads[t]);
        }
        if (clear) return true;
        Sleep(1);
    }
    return false;
}
} // namespace unlock_map_markers

// The World Map's tiles (a 1 km detail height + fog zone pair each, 100 pairs, about 150 MiB) live in the game's UI
// texture heap, a fixed 128 MiB set once at startup (FUN_140848130: "mov qword [rbp+0xa8], 0x08000000", the heap's
// config). Full, the last rows never load: the map's north drawn dark, with no sea. 256 MiB holds them all. The mod
// starts before the game's own start (the loader runs the mods first), so this lands before the heap is made; in a
// hot reload it only takes effect at the next start. [General] PotatoPC=true in minimap_config.ini keeps the game's.
static void RaiseMapTextureBudget(bool firstStart) {
    if (unlock_map_markers::PotatoPcInConfig()) {
        LogMessage("Map textures: PotatoPC=true, the game's texture memory left as it is (128 MiB)");
        return;
    }
    unlock_map_markers::ResolveLayout(&LogMessage); // the game layout, found once (layout_table.cpp)
    uint8_t* p = map_layout::M.heap ? map_layout::M.textureHeap : nullptr;
    if (!p) {
        LogMessage("Map textures: the heap size was not found (game update?); left at the game's");
        return;
    }
    uint32_t bytes = 0;
    std::memcpy(&bytes, p + 7, sizeof(bytes));
    constexpr uint32_t kWanted = 256u << 20;
    if (bytes >= kWanted) return; // already raised (an earlier generation)
    if (bytes != (128u << 20)) {
        LogMessage("Map textures: the heap is %u MiB, not the 128 expected; left as it is", bytes >> 20);
        return;
    }
    if (!WriteProcessBytes(p + 7, reinterpret_cast<const uint8_t*>(&kWanted), sizeof(kWanted))) return;
    LogMessage("Map textures: UI texture heap raised from 128 to 256 MiB%s", firstStart ? "" : " (from the next start)");
}

#include "save_move.inl"

// The stand-alone HD Map add-on steps aside where The Worst Map Mod is installed: that one draws the HD map itself, from
// the same pictures (it looks for them in this add-on's folder too).
static bool MapModInstalled(const GreeneyeHost* host) {
    wchar_t claim[96];
    swprintf_s(claim, L"Local\\Greeneye-UnlockMapMarkers-%lu", GetCurrentProcessId());
    if (HANDLE m = OpenMutexW(SYNCHRONIZE, FALSE, claim)) { // (it started before this one)
        CloseHandle(m);
        return true;
    }
    wchar_t path[MAX_PATH * 2]{};
    if (!host->modDir || !*host->modDir) return false;
    swprintf_s(path, L"%s\\..\\unlock-map-markers\\unlock-map-markers.dll", host->modDir);
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

// Greeneye Loader (greeneye\unlock-map-markers\unlock-map-markers.dll). With the loader's API 2
// every hook goes through the loader, so the mod can be hot reloaded while the game runs.
GREENEYE_MOD_START
{
    if (!greeneye::HostOk(host) || host->side != kGreeneyeClient) {
        return false;
    }
    greeneye::UseHost(host);
    greeneye::SetDataDir(host->modDir);
    if (!greeneye::ClaimProcess(UMM_CLAIM, host)) {
        return false;
    }
    const bool moved = greeneye::SetSaveDir(host->modDir, UMM_ID);
    if (kHdOnlyBuild && MapModInstalled(host)) {
        LogMessage("HD Map " UMM_VERSION ": The Worst Map Mod is installed and draws the HD map itself; this add-on's own code stays off.");
        WriteStatusFile("off_map_mod_installed");
        return true;
    }
    if (moved && !kHdOnlyBuild) save_move::Run(host->modDir);
    if (!greeneye::Host() || host->generation <= 1u) unlock_map_markers::ImportSharedSettings(&LogMessage); // (not on a hot reload)
    if (greeneye::Host()) {
        unlock_map_markers::UseKeptState(static_cast<unlock_map_markers::KeptState*>(
            host->keep(UMM_KEPT, sizeof(unlock_map_markers::KeptState))));
    }
    LogMessage(UMM_TITLE " " UMM_VERSION " loaded (Greeneye Loader%s, generation %u).",
               greeneye::Host() ? "" : " without hooks API",
               greeneye::Host() ? host->generation : 1u);
    if (!unlock_map_markers::CheckMapMenu(&LogMessage)) {
        LogMessage("Map mod startup skipped before changing the texture heap, markers or GPU hooks.");
        WriteStatusFile("error_hooks_failed");
        return false;
    }
    RaiseMapTextureBudget(!greeneye::Host() || host->generation <= 1u);
    return ApplyAllPatches();
}

// Before a newer generation replaces this one: the minimap's window procedure and mouse lock are
// given back and the Find dialog closes. The new generation sets them up again when needed.
static bool HotPrepare() {
    unlock_map_markers::PrepareMapKeyPanelForReload();
    LogMessage("stopping for a reload");
    async_io::Stop(); // its queue on disk, its thread ended before this copy goes
    return true;
}

static bool HotReady() {
    return unlock_map_markers::MapKeyPanelReloadReady();
}

static void HotResume() {
    unlock_map_markers::ResumeMapKeyPanelAfterFailedReload();
    LogMessage("the reload failed; carrying on");
}

static const GreeneyeHot kHot = {sizeof(GreeneyeHot), &HotPrepare, &HotReady, &HotResume};
GREENEYE_MOD_HOT
{
    return &kHot;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID /*lpReserved*/) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
    }
    return TRUE;
}
