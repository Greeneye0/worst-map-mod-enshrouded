// Files this mod saved while Kiln ran it from its Library (<library>\greeneye\<id>\<version>+<hash>\, a new folder for
// every version) are moved into the save folder in the game's greeneye\ once (greeneye::SetSaveDir). Each file of a
// version folder is renamed <name>.merged after it is taken in, so it is added only once.
//   looted_chests.ini: every world record is copied in (a name in use gets "_kiln<n>"); the mod folds split records of
//                      one world itself when that world is played (MatchLootWorld).
//   defeated_bosses.ini: per character, the spots are joined.
//   minimap_config.ini, shared_pins.ini, filter_history.txt, hall_steps_*.bin: the newest copy is kept.
// Included by main.cpp.
#include <string>
#include <vector>

namespace save_move {

bool Exists(const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

ULONGLONG WriteTime(const std::wstring& p) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &a)) return 0;
    return (ULONGLONG(a.ftLastWriteTime.dwHighDateTime) << 32) | a.ftLastWriteTime.dwLowDateTime;
}

// A double-zero ended list from GetPrivateProfileSectionNames / GetPrivateProfileSection, read whole.
template <typename Read>
std::vector<std::wstring> List(Read read) {
    std::vector<wchar_t> buf(64 * 1024);
    for (;;) {
        const DWORD n = read(buf.data(), DWORD(buf.size()));
        if (n + 2 < buf.size() || buf.size() >= (64u << 20)) {
            std::vector<std::wstring> out;
            for (const wchar_t* s = buf.data(); s < buf.data() + n && *s; s += wcslen(s) + 1) out.emplace_back(s);
            return out;
        }
        buf.resize(buf.size() * 4);
    }
}

std::vector<std::wstring> Sections(const std::wstring& ini) {
    return List([&](wchar_t* b, DWORD n) { return GetPrivateProfileSectionNamesW(b, n, ini.c_str()); });
}

std::vector<std::wstring> Lines(const std::wstring& ini, const std::wstring& section) {
    return List([&](wchar_t* b, DWORD n) { return GetPrivateProfileSectionW(section.c_str(), b, n, ini.c_str()); });
}

bool HasSection(const std::wstring& ini, const std::wstring& section) {
    for (const auto& s : Sections(ini))
        if (_wcsicmp(s.c_str(), section.c_str()) == 0) return true;
    return false;
}

bool WriteSection(const std::wstring& ini, const std::wstring& section, const std::vector<std::wstring>& lines) {
    std::wstring block;
    for (const auto& l : lines) block += l + L'\0';
    block += L'\0';
    return WritePrivateProfileSectionW(section.c_str(), block.c_str(), ini.c_str()) != 0;
}

bool MergeLoot(const std::wstring& from, const std::wstring& to) {
    for (const auto& name : Sections(from)) {
        std::wstring target = name;
        for (int n = 2; HasSection(to, target); ++n) target = name + L"_kiln" + std::to_wstring(n);
        if (!WriteSection(to, target, Lines(from, name))) return false;
    }
    return true;
}

// key=a;b;c lists: the spots of both files, each once.
bool MergeBosses(const std::wstring& from, const std::wstring& to) {
    for (const auto& section : Sections(from)) {
        for (const auto& line : Lines(from, section)) {
            const size_t eq = line.find(L'=');
            if (eq == std::wstring::npos) continue;
            const std::wstring key = line.substr(0, eq);
            std::wstring value = line.substr(eq + 1);
            std::vector<wchar_t> have(256 * 1024);
            GetPrivateProfileStringW(section.c_str(), key.c_str(), L"", have.data(), DWORD(have.size()), to.c_str());
            std::wstring joined = have.data();
            for (size_t start = 0; start <= value.size();) {
                size_t end = value.find(L';', start);
                if (end == std::wstring::npos) end = value.size();
                const std::wstring spot = value.substr(start, end - start);
                if (!spot.empty() && (L";" + joined + L";").find(L";" + spot + L";") == std::wstring::npos)
                    joined += (joined.empty() ? L"" : L";") + spot;
                start = end + 1;
            }
            if (!WritePrivateProfileStringW(section.c_str(), key.c_str(), joined.c_str(), to.c_str())) return false;
        }
    }
    return true;
}

bool KeepNewest(const std::wstring& from, const std::wstring& to) {
    if (Exists(to) && WriteTime(to) >= WriteTime(from)) return true;
    return CopyFileW(from.c_str(), to.c_str(), FALSE) != 0;
}

void Take(const std::wstring& dir, const std::wstring& name, const std::wstring& save, bool (*merge)(const std::wstring&, const std::wstring&)) {
    const std::wstring from = dir + name;
    // never the save folder's own file, whatever path reaches it: it is the one kept
    if (!Exists(from) || greeneye::SameOnDisk(from, save + name)) return;
    if (!merge(from, save + name)) {
        LogMessage("Saved files: could not take in %ls", from.c_str());
        return;
    }
    MoveFileExW(from.c_str(), (from + L".merged").c_str(), MOVEFILE_REPLACE_EXISTING);
    LogMessage("Saved files: took in %ls", from.c_str());
}

// modDir and the other versions beside it when it is a Kiln Library folder (...\greeneye\<id>\<version>\), oldest first.
std::vector<std::wstring> StrayFolders(const wchar_t* modDir) {
    wchar_t full[MAX_PATH]{};
    if (!GetFullPathNameW(modDir, MAX_PATH, full, nullptr)) return {};
    std::wstring self(full);
    if (!self.empty() && self.back() != L'\\') self += L'\\';
    std::vector<std::pair<ULONGLONG, std::wstring>> found;
    std::wstring parent = self.substr(0, self.size() - 1);
    const size_t slash = parent.find_last_of(L'\\');
    parent.resize(slash == std::wstring::npos ? 0 : slash);
    const size_t up = parent.find_last_of(L'\\');
    const std::wstring kind = up == std::wstring::npos ? L"" : parent.substr(0, up);
    const size_t kindSlash = kind.find_last_of(L'\\');
    if (!parent.empty() && kindSlash != std::wstring::npos && _wcsicmp(kind.c_str() + kindSlash + 1, L"greeneye") == 0) {
        WIN32_FIND_DATAW fd{};
        HANDLE find = FindFirstFileW((parent + L"\\*").c_str(), &fd);
        if (find != INVALID_HANDLE_VALUE) {
            do {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
                const std::wstring d = parent + L"\\" + fd.cFileName + L"\\";
                found.emplace_back((ULONGLONG(fd.ftLastWriteTime.dwHighDateTime) << 32) | fd.ftLastWriteTime.dwLowDateTime, d);
            } while (FindNextFileW(find, &fd));
            FindClose(find);
        }
    }
    bool hasSelf = false;
    for (const auto& f : found) hasSelf = hasSelf || _wcsicmp(f.second.c_str(), self.c_str()) == 0;
    if (!hasSelf) found.emplace_back(~0ull, self);
    std::sort(found.begin(), found.end());
    std::vector<std::wstring> out;
    for (auto& f : found) out.push_back(std::move(f.second));
    return out;
}

void Run(const wchar_t* modDir) {
    const std::wstring save = greeneye::SaveDirBuffer();
    LogMessage("Saved files: the mod runs from %ls; settings and looted chests are kept in %ls", modDir, save.c_str());
    for (const auto& dir : StrayFolders(modDir)) {
        if (greeneye::SameOnDisk(dir, save)) continue;
        Take(dir, L"looted_chests.ini", save, MergeLoot);
        Take(dir, L"defeated_bosses.ini", save, MergeBosses);
        for (const wchar_t* name : {L"minimap_config.ini", L"shared_pins.ini", L"filter_history.txt"}) Take(dir, name, save, KeepNewest);
        WIN32_FIND_DATAW fd{};
        HANDLE find = FindFirstFileW((dir + L"hall_steps_*.bin").c_str(), &fd);
        if (find != INVALID_HANDLE_VALUE) {
            std::vector<std::wstring> steps;
            do steps.emplace_back(fd.cFileName);
            while (FindNextFileW(find, &fd));
            FindClose(find);
            for (const auto& name : steps) Take(dir, name, save, KeepNewest);
        }
    }
}

}  // namespace save_move
