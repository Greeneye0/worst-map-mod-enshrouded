// Offline test of greeneye::SetSaveDir + save_move (Kiln Library runs): run from a mock game folder.
#include <windows.h>
#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include "../src/greeneye.h"
void LogMessage(const char* fmt, ...) {
    va_list a;
    va_start(a, fmt);
    std::vprintf(fmt, a);
    va_end(a);
    std::printf("\n");
}
#include "../src/save_move.inl"
int wmain(int argc, wchar_t** argv) {
    if (argc < 2) return 2;
    if (greeneye::SetSaveDir(argv[1], "unlock-map-markers")) save_move::Run(argv[1]);
    std::printf("save: %ls\nlooted path: %s\n", greeneye::SaveDirBuffer(), greeneye::SavePath("looted_chests.ini"));
    return 0;
}
