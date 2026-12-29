// The weather clock (src/weather_clock.h) on a made-up weather system laid out like the game's.
#include "../src/weather_clock.h"
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

using namespace weather_clock;
static int fails = 0;
static void Check(bool ok, const char* what)
{
    printf("%s: %s\n", ok ? "ok" : "FAIL", what);
    fails += !ok;
}

// the offsets of the game build of 2026-12-15, as layout_table.cpp reads them
static Layout Game()
{
    Layout w{};
    w.pages = 0x28; w.pageCount = 0x30; w.shift = 0x50; w.mask = 0x60; w.handles = 0x88; w.handleCount = 0x90; w.renderer = 0x148;
    w.startX = 0x8; w.startZ = 0x18; w.speed = 0x28; w.startTime = 0x30; w.drawn = 0x40;
    w.scene = 0xa0; w.drawnLayers = 0x9d0; w.drawnPages = 0x50; w.drawnPageCount = 0x58; w.drawnShift = 0x78; w.drawnMask = 0x88;
    w.drawnStride = 0x68; w.drawnData = 4; w.drawnPlace = 0x34;
    return w;
}

struct World {
    alignas(16) uint8_t system[0x200]{}, renderer[0x200]{}, scene[0x1000]{}, drawn[0x100]{}, page[0x40]{}, drawnPage[0x40]{};
    alignas(16) uint8_t slots[8 * 0x50]{}, shown[8 * 0x68]{};
    uint32_t handles[8]{};
    template <class T> static void Put(uint8_t* p, size_t at, T v) { memcpy(p + at, &v, sizeof(v)); }
    World()
    {
        Put(system, 0x28, page + 0); Put<uint64_t>(system, 0x30, 1); system[0x50] = 3; Put<uint64_t>(system, 0x60, 7);
        Put(system, 0x88, handles + 0); Put(system, 0x148, renderer + 0);
        Put(renderer, 0xa0, scene + 0); Put(scene, 0x9d0, drawn + 0);
        Put(page, 8, slots + 0); Put<uint64_t>(page, 0x10, 8);
        Put(drawn, 0x50, drawnPage + 0); Put<uint64_t>(drawn, 0x58, 1); drawn[0x78] = 3; Put<uint64_t>(drawn, 0x88, 7);
        Put(drawnPage, 8, shown + 0); Put<uint64_t>(drawnPage, 0x10, 8);
    }
    // a layer that started at (x0, z0) at start seconds and has moved for `run` seconds along (dx, dz)
    void Layer(int i, double x0, double z0, float speed, double start, double run, double dx, double dz, bool isShown = true)
    {
        const uint32_t handle = (uint32_t(0x100 + i) << 16) | uint32_t(i);
        handles[i] = handle;
        uint8_t* s = slots + i * 0x50;
        Put<uint32_t>(s, 0, 0x80000000u | (handle >> 16)); // (the top bit is not part of the generation)
        Put<int64_t>(s, 8 + 0x8, int64_t(x0 * 4294967296.0)); Put<int64_t>(s, 8 + 0x18, int64_t(z0 * 4294967296.0));
        Put<float>(s, 8 + 0x28, speed); Put<int64_t>(s, 8 + 0x30, int64_t(start * 1e9));
        Put<uint32_t>(s, 8 + 0x40, isShown ? handle : 0u);
        uint8_t* d = shown + i * 0x68;
        Put<uint32_t>(d, 0, handle >> 16);
        Put<float>(d, 4 + 0x34, float(x0 + dx * speed * run)); Put<float>(d, 4 + 0x38, float(z0 + dz * speed * run));
        Put<uint64_t>(system, 0x90, uint64_t(i + 1));
    }
};

int main()
{
    const Layout w = Game();
    int64_t now = 0;
    {
        World g;
        Check(Now(g.system, w, now) == Result::NoLayers, "no layers: no weather is running");
        Check(Now(nullptr, w, now) == Result::NoClock, "no weather system: no clock");
    }
    {
        World g; // the four layers seen in the running game on 2026-12-29 (speeds and start)
        g.Layer(0, 1000, 2000, 15.22f, 1270, 163.7, 1, 0);
        g.Layer(1, 5000, 100, 3.79f, 1270, 163.7, 0.6, 0.8);
        g.Layer(2, -300, 9000, 3.96f, 1270, 163.7, 0, -1);
        g.Layer(3, 4000, 4000, 1.10f, 1270, 163.7, -0.8, 0.6);
        Check(Now(g.system, w, now) == Result::Found, "moving layers: the clock is found");
        Check(std::fabs(now / 1e9 - 1433.7) < 0.05, "and it is their start time + distance / speed");
        Layout old = w;
        old.scene = 0x98; // what the mod read until 2026-12-29
        Check(Now(g.system, old, now) == Result::NoClock, "the old renderer offset gives no clock (and no crash)");
    }
    {
        World g;
        g.Layer(0, 0, 0, 20.0f, 100, 50, 1, 0, false);
        g.Layer(1, 0, 0, 0.0f, 100, 50, 1, 0);
        Check(Now(g.system, w, now) == Result::NoClock, "only a layer that isn't drawn and one that stands still: no clock");
        g.Layer(2, 10, 10, 2.0f, 100, 50, 1, 0);
        Check(Now(g.system, w, now) == Result::Found && std::fabs(now / 1e9 - 150) < 0.05, "a third one that moves gives it");
        World::Put<uint32_t>(g.shown, 2 * 0x68, 0x999u); // its slot in the renderer now belongs to something else
        Check(Now(g.system, w, now) == Result::NoClock, "a slot given to another layer is not read");
        World::Put<uint64_t>(g.system, 0x90, 1u << 20);
        Check(Now(g.system, w, now) == Result::NoClock, "a nonsense layer count is not walked");
    }
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float clear[4] = {1, 0, 0, 0}, drizzle[4] = {0.95f, 0.05f, 0, 0}, rain[4] = {0.4f, 0.6f, 0, 0}, snow[4] = {0.2f, 0.3f, 0.5f, 0},
                storm[4] = {0, 0.1f, 0.2f, 0.7f}, bad[4] = {nan, nan, nan, nan};
    Check(Word(clear) == 0 && Word(drizzle) == 0 && Word(bad) == 0, "clear, a trace of rain and nonsense: Clear");
    Check(Word(rain) == 1 && Word(snow) == 3 && Word(storm) == 2, "the largest share names the weather");
    printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails != 0;
}
