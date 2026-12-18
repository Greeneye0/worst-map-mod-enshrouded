#include "../src/find_copies.h"
#include <cassert>
#include <set>
#include <string>

int main() {
    using namespace find_copies;
    assert(Number(L"find.46808.1.dll", 46808) == 1 && Number(L"Find.46808.12.DLL", 46808) == 12);
    assert(Number(L"find.dll", 46808) == 0 && Number(L"find.46808.dll", 46808) == 0);
    assert(Number(L"find.4680.3.dll", 46808) == 0 && Number(L"find.46808.3.dll.bak", 46808) == 0);

    std::set<std::wstring> names;
    int lookups = 0;
    auto loaded = [&](const wchar_t* name) {
        ++lookups;
        auto it = names.find(name);
        return it == names.end() ? nullptr : reinterpret_cast<HMODULE>(const_cast<wchar_t*>(it->c_str()));
    };
    auto is = [](HMODULE m, const wchar_t* name) { return m && !wcscmp(reinterpret_cast<const wchar_t*>(m), name); };

    names = {L"find.7.1.dll"};
    unsigned n = 1;
    assert(!Newer(n, 7, loaded) && n == 1 && lookups == kLookAhead); // nothing new: a few lookups, the copy stays
    names.insert(L"find.7.2.dll"); // a reload; the old copy stays loaded
    assert(is(Newer(n, 7, loaded), L"find.7.2.dll") && n == 2);
    assert(!Newer(n, 7, loaded) && n == 2);
    for (int i = 3; i <= 30; ++i) names.insert(L"find.7." + std::to_wstring(i) + L".dll"); // many between two looks
    assert(is(Newer(n, 7, loaded), L"find.7.30.dll") && n == 30);
    names.insert(L"find.7.33.dll"); // two copies that did not load
    assert(is(Newer(n, 7, loaded), L"find.7.33.dll") && n == 33);
    names.insert(L"find.8.34.dll"); // another process's number
    assert(!Newer(n, 7, loaded) && n == 33);
    n = 0; // find.dll, not hot reloaded
    lookups = 0;
    assert(!Newer(n, 7, loaded) && lookups == 0);
    std::puts("PASS: the newest Find copy after reloads");
}
