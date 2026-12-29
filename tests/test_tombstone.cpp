// Where a tombstone's stone is drawn: the turn from the effect's seed, and which particle draws it and how.
#include <cstdio>
#include <vector>
#include "../src/glow_state.h"
#include "../src/tombstone.h"
using namespace tombstone;
static int failed = 0;
#define CHECK(x) do { if (!(x)) { ++failed; std::printf("line %d: %s\n", __LINE__, #x); } } while (0)

// An effect made up like the tombstone's: nine particles, the fifth (index 4) draws the model.
constexpr Format kFormat{20, 36, 44, 60, 104, 8, 100, 20, 0, 4};
struct Effect {
    std::vector<uint8_t> b;
    size_t particles = 216, models = 216 + 9 * 104, data = 216 + 9 * 104 + 20;
    template <class T>
    void Put(size_t at, T v) { std::memcpy(&b[at], &v, sizeof(v)); }
    void List(size_t field, size_t at, uint32_t count) { Put<int32_t>(field, int32_t(at) - int32_t(field)), Put<uint32_t>(field + 4, count); }
    Effect() : b(216 + 9 * 104 + 20 + 2204) {
        List(20, particles, 9), List(36, 36, 0), List(44, data, 2204), List(60, models, 1);
        const uint16_t depth[9] = {0, 0, 0, 1, 0, 0, 1, 0, 1};
        const uint16_t start[9] = {0, 100, 524, 644, 1092, 1228, 1348, 1792, 1900}, size[9] = {100, 424, 0, 448, 136, 0, 444, 0, 304};
        for (int i = 0; i < 9; ++i) {
            Put(particles + i * 104 + 8, depth[i]);
            Put(particles + i * 104 + 100, start[i]), Put(particles + i * 104 + 102, size[i]);
        }
        Put<uint16_t>(models, 1108), Put<uint16_t>(models + 2, 4);
        std::memcpy(&b[models + 4], glow_state::kTombstoneModel, 16);
        for (int at : {20, 48, 92, 96}) Put<uint32_t>(data + 1092 + at, 1);
        for (int at : {116, 124, 132}) Put<float>(data + 1092 + at, 1.0f);
    }
    bool Find(Stone& s) const { return tombstone::Find(b.data(), kFormat, glow_state::kTombstoneModel, s); }
};

int main() {
    // the generator's first four numbers and the turn of the fourth, worked out apart from this code
    const struct {
        uint64_t seed;
        uint32_t draws[4];
        float yaw;
    } known[] = {
        {0x0ull, {0x30ed45a2, 0x8af31f06, 0xf0696900, 0xbcf1d885}, 3.316392f},
        {0x1ull, {0x4ac0426d, 0xef9bbdd2, 0x5fa1cfde, 0xfd0ddd82}, 2.395373f},
        {0x0123456789abcdefull, {0x513b1556, 0x71b24718, 0xce75cd5c, 0x91426846}, 0.053709f},
        {0xffffffffffffffffull, {0xeeb7e64a, 0x5cd947dd, 0xc2742250, 0xb32dacbd}, 0.892145f},
        {0x9e3779b97f4a7c15ull, {0xf1e21faa, 0xf0e781c1, 0xa76a5b02, 0x989b2043}, 5.965493f},
    };
    for (const auto& k : known) {
        Random r = Seed(k.seed);
        uint32_t state = 0;
        for (uint32_t want : k.draws) CHECK((state = Draw(r)) == want);
        CHECK(std::fabs(Yaw(state) - k.yaw) < 0.0001f);
        float q[4];
        Rotation(k.seed, 4, q);
        CHECK(q[0] == 0.0f && q[2] == 0.0f);
        CHECK(std::fabs(q[1] - std::sin(k.yaw / 2)) < 0.0001f && std::fabs(q[3] - std::cos(k.yaw / 2)) < 0.0001f);
    }

    Stone s;
    CHECK(Effect().Find(s));
    CHECK(s.draw == 4 && s.scale == 1.0f && s.offset[0] == 0.0f && s.offset[1] == 0.0f && s.offset[2] == 0.0f);
    { // moved and scaled by the effect itself
        Effect e;
        e.Put<float>(e.data + 1092 + 84, 0.25f), e.Put<float>(e.data + 1092 + 124, 0.5f), e.Put<float>(e.data + 1092 + 132, 1.5f);
        CHECK(e.Find(s) && s.offset[1] == 0.25f && s.scale == 0.75f);
    }
    { // another particle at the top level before it: the fifth number
        Effect e;
        e.Put<uint16_t>(e.particles + 3 * 104 + 8, 0);
        CHECK(e.Find(s) && s.draw == 5);
    }
    // anything the shader wasn't read with: no stone, never a wrong one
    const auto refused = [](auto change) {
        Effect e;
        change(e);
        Stone none;
        return !e.Find(none);
    };
    CHECK(refused([](Effect& e) { e.b[e.models + 4] ^= 1; }));                             // another effect
    CHECK(refused([](Effect& e) { e.Put<uint32_t>(60 + 4, 0); }));                          // draws no model
    CHECK(refused([](Effect& e) { e.Put<uint32_t>(60 + 4, 5000); }));
    CHECK(refused([](Effect& e) { e.Put<uint32_t>(36 + 4, 1); }));                          // a spring
    CHECK(refused([](Effect& e) { e.Put<uint32_t>(e.data + 1092 + 92, 0); }));              // not at the effect's position
    CHECK(refused([](Effect& e) { e.Put<uint32_t>(e.data + 1092 + 96, 0); }));              // not turned at random
    CHECK(refused([](Effect& e) { e.Put<float>(e.data + 1092 + 108, 0.7f); }));             // turned once more
    CHECK(refused([](Effect& e) { e.Put<uint16_t>(e.particles + 4 * 104 + 102, 140); }));   // other parameters
    CHECK(refused([](Effect& e) { e.Put<uint16_t>(e.models, 1112); }));
    CHECK(refused([](Effect& e) { e.Put<uint16_t>(e.particles + 4 * 104 + 8, 1); }));       // another particle's child
    CHECK(refused([](Effect& e) { e.Put<float>(e.data + 1092 + 124, 0.0f); }));
    CHECK(refused([](Effect& e) { e.Put<float>(e.data + 1092 + 80, NAN); }));
    CHECK(refused([](Effect& e) { e.Put<uint32_t>(44 + 4, 1000); }));                       // the data ends before it
    Stone none;
    CHECK(!tombstone::Find(nullptr, kFormat, glow_state::kTombstoneModel, none));
    std::printf(failed ? "tombstone: %d FAILED\n" : "tombstone: all passed\n", failed);
    return failed != 0;
}
