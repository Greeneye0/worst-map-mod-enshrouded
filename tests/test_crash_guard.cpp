// The crash guard (src\crash_guard.h) over whole sessions: what a start finds after quits, crashes and kills.
#include "../src/crash_guard.h"
#include <cstdio>

static std::string g_record;
static int g_writes = 0, g_failed = 0;
struct Store {
    std::string build = "6b2124ef", version = "v1.4.8";
    std::string Read() { return g_record; }
    void Write(const char* state) { g_record = build + " " + state + " " + version + "\n"; ++g_writes; }
};
using Guard = crash_guard::Guard<Store>;
enum End { Quit, Crash, Played, MenuOnly };

// One session; true when the features were on in it.
static bool Session(End end, const char* version = "v1.4.8", const char* build = "6b2124ef") {
    Guard g(Store{build, version});
    g.Start(build, version, false);
    const bool on = !g.Tripped();
    if (end == MenuOnly) return on;
    for (int i = 0; i < 3; ++i) g.InWorld();
    if (end == Played) g.Stable(), g.InWorld();
    if (end != Crash) g.Left();
    return on;
}
static void Check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += !ok;
}
static void Fresh(const char* record = "") { g_record = record, g_writes = 0; }

int main() {
    Fresh();
    bool on = true;
    for (int i = 0; i < 10; ++i) on = Session(Quit) && on;
    Check(on, "ten short sessions in a row, each quit normally: always on");

    Fresh();
    Check(Session(Crash) && Session(Crash), "one early crash: the next session still has the features");
    Check(!Session(Quit), "two early crashes in a row: off for the next session");
    Check(Session(Quit), "the session after that tries them again");
    Check(Session(Crash) && Session(Quit), "a normal quit in the retry clears the count");

    Fresh();
    Session(Crash), Session(Crash), Session(Quit);
    Check(Session(Crash), "crash loop: the retry runs with the features");
    Check(!Session(Quit), "crash loop: one more crash is enough to switch them off again");

    Fresh();
    Session(Crash), Session(Crash);
    Check(!Session(MenuOnly) && !Session(MenuOnly), "a start that never enters a world does not use up the session without them");
    Check(!Session(Crash) && Session(Played), "a crash while they are off changes nothing: tried again");
    Check(g_record.find(" ok ") != std::string::npos, "two minutes of play: ok");
    on = true;
    for (int i = 0; i < 5; ++i) on = Session(Crash) && on;
    Check(on && g_record.find(" ok ") != std::string::npos, "after ok nothing is counted on this build and version");

    Fresh();
    Session(Crash), Session(Quit);
    Check(Session(Crash) && Session(Crash) && !Session(Quit), "a quit between two crashes starts the count over");

    Fresh("6b2124ef again v1.4.7\n");
    Check(Session(Quit), "1.4.7's record does not count for this version");
    Fresh("6b2124ef again v1.4.8\n");
    Check(Session(Quit, "v1.4.80"), "nor one of a version that only begins the same");
    Fresh("6b2124ef again v1.4.8\n");
    Check(Session(Quit, "v1.4.8", "6b3000aa"), "nor one of another game build");
    for (const char* junk : {"", " ", "6b2124ef", "6b2124ef again", "again v1.4.8", "\n\n"}) {
        Fresh(junk);
        if (!Session(Quit)) Check(false, "an empty or broken record: on");
    }
    Fresh("6b2124ef again v1.4.8\r\n");
    Check(!Session(Quit), "a record with a Windows line end is read");

    // a teardown that is not the exit: the next frame in the world records the session again
    Fresh();
    {
        Guard g;
        g.Start("6b2124ef", "v1.4.8", false);
        g.InWorld(), g.Left(), g.InWorld();
        Check(g_record.find(" running ") != std::string::npos, "a teardown in mid-session is put right by the next frame");
        const int before = g_writes;
        for (int i = 0; i < 1000; ++i) g.InWorld();
        Check(g_writes == before, "frames in a world write nothing more");
    }
    // hot reloads: the record is this session's own
    Fresh();
    {
        Guard a;
        a.Start("6b2124ef", "v1.4.8", false);
        a.InWorld();
        Guard b;
        b.Start("6b2124ef", "v1.4.8", true);
        b.InWorld();
        Check(!b.Tripped() && g_record.find(" running ") != std::string::npos, "a hot reload does not count as a session");
        Check(b.Left() && Session(Quit), "a quit after a hot reload is a quit");
    }
    Fresh("6b2124ef again v1.4.8\n");
    {
        Guard a;
        a.Start("6b2124ef", "v1.4.8", false);
        a.InWorld();
        Guard b;
        b.Start("6b2124ef", "v1.4.8", true);
        Check(b.Tripped(), "a hot reload in a session without them leaves them off");
    }
    std::printf("%s\n", g_failed ? "crash guard: FAILED" : "crash guard: all passed");
    return g_failed != 0;
}
