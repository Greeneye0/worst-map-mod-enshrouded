// The mod's language follows the game's own text (its Language setting), not only Steam's game language.
#include "../src/lang.cpp"
#include <cstdio>
#include <set>
using namespace umm_lang;
int g_shows = -1; // the language the pretended game shows its text in, -1 no text yet
bool g_firstChanged = false; // the first word reads differently than it did (a game update)
bool GameText(uint32_t id, char* out, size_t cap) {
    if (g_shows < 0) return false;
    for (const GameWord& w : kGameWords)
        if (w.loca == id) {
            std::snprintf(out, cap, "%s%s", w.text[g_shows], g_firstChanged && &w == kGameWords ? "!" : "");
            return true;
        }
    return false;
}
int g_failed = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); ++g_failed; } } while (0)
bool Look(const char* ini = nullptr) { g_lookAt = 0; return EnsureLanguage(ini, &GameText); }
void Fresh() { g_decided = g_followsGame = g_gameKnown = false, g_lang = g_gameLang = Lang::English, g_lookAt = 0; }
int main() {
    SetConsoleOutputCP(CP_UTF8);
    for (const GameWord& w : kGameWords) { // every language's word is its own
        std::set<std::string> all;
        for (const char* t : w.text) { CHECK(t && *t); all.insert(t); }
        CHECK(all.size() == size_t(kLangs));
    }
    CHECK(!Look() && !Decided()); // neither the game's text nor Steam is up
    for (int i = 0; i < kLangs; ++i) {
        Fresh(), g_shows = i, g_firstChanged = i & 1;
        CHECK(Look() && Decided() && FollowsGame() && int(Current()) == i && GameTextInCurrentLanguage());
        CHECK(!Look()); // nothing new
    }
    // changed while playing; not looked at again within two seconds; text gone (the main menu): kept
    Fresh(), g_shows = 0, g_firstChanged = false;
    CHECK(Look() && Current() == Lang::English);
    g_shows = int(Lang::Thai);
    CHECK(!EnsureLanguage(nullptr, &GameText) && Current() == Lang::English);
    CHECK(Look() && Current() == Lang::Thai);
    g_shows = -1;
    CHECK(!Look() && Current() == Lang::Thai);
    // named in the ini: kept, whatever the game shows, and the game's own names are used only when they match
    char dir[MAX_PATH], ini[MAX_PATH];
    GetTempPathA(MAX_PATH, dir);
    std::snprintf(ini, sizeof(ini), "%summ_test_lang_%lu.ini", dir, GetCurrentProcessId());
    WritePrivateProfileStringA("General", "Language", "german", ini);
    Fresh(), g_shows = int(Lang::French);
    CHECK(Look(ini) && Current() == Lang::German && !FollowsGame() && !GameTextInCurrentLanguage());
    CHECK(!Look(ini) && Current() == Lang::German);
    g_shows = int(Lang::German);
    CHECK(!Look(ini) && GameTextInCurrentLanguage());
    WritePrivateProfileStringA("General", "Language", "auto", ini);
    Fresh(), g_shows = int(Lang::French);
    CHECK(Look(ini) && Current() == Lang::French && FollowsGame());
    DeleteFileA(ini);
    std::printf(g_failed ? "language: %d FAILED\n" : "language: all passed\n", g_failed);
    return g_failed != 0;
}
