// Included inside hdworld. The Kiln client publishes its own install directory.
// Never retain a mapped view between ticks; unloading the client removes it.
struct KilnHD {
    LONG magic, ready, enabled, shroud, setEnabled, setShroud;
    wchar_t directory[2036];
    // Map Tips (2026-12-19), the next eight bytes of the directory's unused tail: tips = 0 (this build does not say),
    // 1 off, 2 on; setTips = the companion's request, 1 or 2
    LONG tips, setTips;
    // Day and Night Map (2026-12-18), in what was the directory's unused tail, so both sides stay the same size and an
    // older side reads zeros: night = 0 (this build does not say), 1 off, 2 on; setNight = the companion's request, 1 or 2
    LONG night, setNight, nameSize, setNameSize; // steps + 1, zero means unsupported
};
static_assert(sizeof(KilnHD) == 4120);
struct HDView {
    HANDLE file = nullptr;
    KilnHD* data = nullptr;
    HDView() {
        if (!GetModuleHandleW(L"kiln-core.dll")) return;
        wchar_t name[80];
        swprintf_s(name, L"Local\\WorstMap.HD.1.%lu", GetCurrentProcessId());
        file = OpenFileMappingW(FILE_MAP_WRITE, FALSE, name);
        if (file) data = static_cast<KilnHD*>(MapViewOfFile(file, FILE_MAP_WRITE, 0, 0, sizeof(KilnHD)));
    }
    ~HDView() {
        if (data) UnmapViewOfFile(data);
        if (file) CloseHandle(file);
    }
    std::wstring Directory() const {
        if (!data || InterlockedCompareExchange(&data->magic,0,0) != 0x48444D31) return {};
        size_t n = wcsnlen_s(data->directory, 2036);
        if (!n || n == 2036) return {};
        return std::wstring(data->directory,n);
    }
};

// Tile workers keep the pack open. Pin a successful source for this generation.
std::wstring g_kilnDir;
bool g_sourceActive = true;
bool g_hasKilnHD = false;

std::wstring WideHDPath(const std::string& path) {
    int n = MultiByteToWideChar(CP_ACP,0,path.c_str(),-1,nullptr,0);
    if (!n) return {};
    std::wstring out(n,L'\0');
    MultiByteToWideChar(CP_ACP,0,path.c_str(),-1,out.data(),n);
    out.pop_back();
    return out;
}

std::wstring PicturePath(const char* file, const wchar_t* wideName) {
    if (!g_kilnDir.empty()) {
        // (the night and the 8 px a metre pictures can be downloads of their own: they may sit in the game folder while the
        // rest is Kiln's)
        const std::wstring there = g_kilnDir + L"\\" + wideName;
        if (std::strncmp(file, "hdworld_", 8) != 0 || GetFileAttributesW(there.c_str()) != INVALID_FILE_ATTRIBUTES) return there;
    }
    return WideHDPath(AddonPath(file));
}

bool Load();
bool SetMapShroud(int);
int MapShroudShown();
void PollKilnHD() {
    static ULONGLONG next = 0;
    auto now = GetTickCount64();
    if (now < next) return;
    HDView view;
    auto dir = view.Directory();
    next = now + (dir.empty() ? 1000 : 150);
    if (!g_ready && g_kilnDir != dir) {
        g_kilnDir = dir;
        g_tried = false; // late install after a failed standalone lookup
    }
    g_sourceActive = g_kilnDir.empty() || g_kilnDir == dir;
    g_hasKilnHD = !dir.empty();
    if (dir.empty()) return;
    auto& d = *view.data;
    if (!Load()) {
        InterlockedExchange(&d.ready,-1);
        return;
    }
    bool save = false;
    auto enabled = InterlockedCompareExchange(&d.setEnabled,0,0);
    if (enabled == 1 || enabled == 2) {
        g_on = enabled-1;
        save = true;
    }
    auto pct = InterlockedCompareExchange(&d.setShroud,0,0);
    if (pct >= 1 && pct <= 101 && (pct-1)%5 == 0 && SetMapShroud(pct-1)) save = true;
    auto night = InterlockedCompareExchange(&d.setNight,0,0);
    if (night == 1 || night == 2) {
        g_dayNight = night-1;
        save = true;
    }
    InterlockedExchange(&d.night,g_dayNight.load() ? 2 : 1);
    if (night) InterlockedCompareExchange(&d.setNight,0,night);
    const auto tips = InterlockedCompareExchange(&d.setTips,0,0);
    if ((tips == 1 || tips == 2) && g_mapTips != (tips == 2)) {
        g_mapTips = tips == 2;
        save = true;
    }
    InterlockedExchange(&d.tips,g_mapTips ? 2 : 1);
    if (tips) InterlockedCompareExchange(&d.setTips,0,tips);
    const auto names = InterlockedCompareExchange(&d.setNameSize,0,0);
    if (names >= 1 && names <= 16 && g_playerNamePct != (names-1)*10) {
        g_playerNamePct = (names-1)*10;
        save = true;
    }
    InterlockedExchange(&d.nameSize, g_playerNamePct/10+1);
    if (names) InterlockedCompareExchange(&d.setNameSize,0,names);
    if (save) SaveMinimapConfig();
    InterlockedExchange(&d.enabled,g_on.load() ? 1 : 0);
    InterlockedExchange(&d.shroud,MapShroudShown());
    if (enabled) InterlockedCompareExchange(&d.setEnabled,0,enabled);
    if (pct) InterlockedCompareExchange(&d.setShroud,0,pct);
    InterlockedExchange(&d.ready,1);
}
