#pragma once
// Whether the features that call the game's own functions stay off for this session, after sessions that ended badly in
// their first two minutes in a world. Kept apart from the game's code so tests\test_crash_guard.cpp can run it.
//
// The record is one line: "<game build> <state> <mod version>". A record of another build or version does not count.
//   running  in a world, not yet two minutes of play
//   again    the same, and the session before ended there too
//   left     the game closed (or left the world) by itself before the two minutes: a short session, nothing wrong
//   ok       two minutes of play: nothing is recorded any more
//   off      this session runs without the features; the next start tries them again
//
// So a start that finds "again" follows two sessions in a row that crashed, hung or were killed within two minutes.
// Until 1.4.7 a quit could not be told from a crash, and "again" kept the features off until the mod's next version:
// two short sessions after an update took the HD map, base photos and the HD dungeon maps away for good (and going
// back to the version before brought them back). A normal exit takes the game's interface down first, see
// hdpool::RootDestroyHook, which a crash, a hang or a killed process never reaches.
#include <atomic>
#include <cstring>
#include <string>

namespace crash_guard {
template <class Store> // Store: std::string Read(); void Write(const char* state) (adds the build and the version)
class Guard {
public:
    explicit Guard(Store store = {}) : store_(std::move(store)) {}

    // build: "%08lx", version: "v1.2.3". reloaded: a hot reload, so the record is this session's own.
    void Start(const std::string& build, const std::string& version, bool reloaded) {
        const std::string state = StateOf(store_.Read(), build, version);
        if (state == "ok") return;
        if (reloaded) {
            written_ = state == "running" || state == "again" || state == "off";
            tripped_ = state == "off"; // (nothing was hooked when this session began: not in the middle of it either)
            armed_ = !tripped_;
            return;
        }
        tripped_ = state == "again";
        armed_ = !tripped_;
        before_ = state == "running" || state == "off";
        retry_ = state == "off";
    }

    bool Tripped() const { return tripped_; }
    bool Retry() const { return retry_; }

    // Every frame in a world.
    void InWorld() {
        if ((!armed_ && !tripped_) || written_.exchange(true)) return;
        store_.Write(tripped_ ? "off" : before_ ? "again" : "running");
    }

    // The game takes its interface down: it is closing by itself. A teardown that is not the exit is put right by the
    // next frame in the world.
    bool Left() {
        if (!armed_ || !written_.exchange(false)) return false;
        store_.Write("left");
        return true;
    }

    // Two minutes of play in a world.
    void Stable() {
        if (!armed_.exchange(false)) return;
        store_.Write("ok");
    }

    static std::string StateOf(const std::string& line, const std::string& build, const std::string& version) {
        const size_t a = line.find(' '), b = a == std::string::npos ? a : line.find(' ', a + 1);
        if (b == std::string::npos || line.substr(0, a) != build) return {};
        std::string last = line.substr(b + 1);
        while (!last.empty() && (last.back() == '\n' || last.back() == '\r' || last.back() == ' ')) last.pop_back();
        return last == version ? line.substr(a + 1, b - a - 1) : std::string();
    }

private:
    Store store_;
    std::atomic<bool> armed_{false}, written_{false};
    bool tripped_ = false, before_ = false, retry_ = false;
};
} // namespace crash_guard
