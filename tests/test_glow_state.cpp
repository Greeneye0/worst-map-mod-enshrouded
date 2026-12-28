// What G G lights: pressed buttons stay dark, each switch reads its own entity, a tombstone is told by its template.
#include <cstdio>
#include "../src/glow_state.h"
using namespace glow_state;
static int failed = 0;
#define CHECK(x) do { if (!(x)) { ++failed; std::printf("line %d: %s\n", __LINE__, #x); } } while (0)

int main() {
    uint8_t toggle[16]{};
    CHECK(!Pressed(toggle, 16));
    toggle[0] = 1;
    CHECK(Pressed(toggle, 16));
    CHECK(!Pressed(toggle, 24) && !Pressed(nullptr, 16)); // another component's size, or nothing there
    toggle[0] = 2;
    CHECK(!Pressed(toggle, 16));

    // two buttons half a meter apart: each keeps its own entity, whichever comes first
    for (int order = 0; order < 2; ++order) {
        Switch s[3] = {{100.0f, 50.0f, 200.0f}, {100.5f, 50.0f, 200.0f}, {300.0f, 50.0f, 200.0f}};
        const float a[3] = {100.0f, 50.0f, 200.0f}, b[3] = {100.5f, 50.0f, 200.0f};
        if (order) Offer(s, 3, 11, b, true), Offer(s, 3, 10, a, false);
        else Offer(s, 3, 10, a, false), Offer(s, 3, 11, b, true);
        CHECK(s[0].entity == 10 && !s[0].pressed);
        CHECK(s[1].entity == 11 && s[1].pressed);
        CHECK(s[2].entity == 0 && !s[2].pressed); // not sent yet: lit, looked for again
    }
    Switch one[1] = {{100.0f, 50.0f, 200.0f}};
    const float above[3] = {100.0f, 53.0f, 200.0f}, beside[3] = {101.0f, 50.0f, 200.0f}, bad[3] = {NAN, 50.0f, 200.0f};
    Offer(one, 1, 5, above, true), Offer(one, 1, 6, beside, true), Offer(one, 1, 7, bad, true);
    CHECK(one[0].entity == 0 && !one[0].pressed);

    uint8_t guid[16];
    std::memcpy(guid, kTombstone, 16);
    CHECK(IsTombstone(guid));
    guid[15] ^= 1;
    CHECK(!IsTombstone(guid) && !IsTombstone(nullptr));
    const float marker[3] = {10.0f, 20.0f, 30.0f}, near1[3] = {10.5f, 21.0f, 30.0f}, far1[3] = {10.0f, 23.5f, 30.0f};
    CHECK(FromMarker(marker, near1) > 1.2f && FromMarker(marker, near1) < 1.3f);
    CHECK(FromMarker(marker, far1) < 0.0f);
    // a copy's renderer: gone only once others have drawn for 3 s without it
    RendererWatch w;
    CHECK(!w.Gone(true, 1000) && !w.Gone(false, 1001) && !w.Gone(false, 3900));
    CHECK(!w.Gone(true, 3990) && !w.Gone(false, 4000) && !w.Gone(false, 7000)); // its own drew in between: counted anew
    CHECK(w.Gone(false, 7001));
    RendererWatch hitch; // the whole game stood still for a minute between two passes
    CHECK(!hitch.Gone(true, 1000) && !hitch.Gone(false, 61000) && !hitch.Gone(true, 61001) && !hitch.Gone(false, 61002));
    std::printf(failed ? "glow state: %d FAILED\n" : "glow state: all passed\n", failed);
    return failed != 0;
}
