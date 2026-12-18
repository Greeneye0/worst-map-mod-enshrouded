#pragma once
// Which loaded copy of Find is the newest. With hot reload on, the Greeneye Loader loads every reload as
// find.<pid>.<number>.dll, counting up, and never unloads a replaced copy: that one keeps its last search's results.
#include <windows.h>
#include <cstdio>
#include <cwchar>

namespace find_copies {

constexpr unsigned kLookAhead = 8; // a copy that could not be loaded leaves a gap in the numbers

// The number in "find.<pid>.<number>.dll"; 0 for any other name (find.dll: hot reload is off).
inline unsigned Number(const wchar_t* base, unsigned long pid) {
    wchar_t prefix[32];
    const int len = swprintf_s(prefix, L"find.%lu.", pid);
    if (_wcsnicmp(base, prefix, len) != 0) return 0;
    wchar_t* end = nullptr;
    const unsigned long n = std::wcstoul(base + len, &end, 10);
    return end != base + len && _wcsicmp(end, L".dll") == 0 ? static_cast<unsigned>(n) : 0;
}

// The newest copy loaded after number, or null; number becomes its own. Only looks up names (loaded(name) -> module),
// so it is cheap next to a walk over all the process's modules. A copy that is not numbered is never replaced.
template <class Loaded>
HMODULE Newer(unsigned& number, unsigned long pid, Loaded&& loaded) {
    HMODULE newest = nullptr;
    if (number == 0) return nullptr;
    for (unsigned n = number + 1, last = number + kLookAhead; n <= last; ++n) {
        wchar_t name[48];
        swprintf_s(name, L"find.%lu.%u.dll", pid, n);
        if (HMODULE m = loaded(name)) newest = m, number = n, last = n + kLookAhead;
    }
    return newest;
}

} // namespace find_copies
