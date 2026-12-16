#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "../src/pan_operands.inl"

int main() {
    // The failing reload decoded 4 bytes of NOP padding as a displacement.
    constexpr uint64_t siteAtCrash = 0x7ff77e49f670ULL - 0x44;
    static_assert(siteAtCrash + 29 + int32_t(0x90909090u) == 0x7ff70eda86d9ULL);
    uint8_t buf[512]{};
    auto* site = buf + 128;
    auto* stub = buf + 400;
    int32_t disp = 0;
    uint64_t global = 0;
    std::memcpy(site+5, "\x48\x8D\x95", 3);
    std::memcpy(site+22, "\x48\x8B\x0D", 3);
    int32_t offset = -240, rel = -93;
    std::memcpy(site+8, &offset, 4);
    std::memcpy(site+25, &rel, 4);
    assert(ResolvePanOperands(site,stub,disp,global));
    const auto expected = reinterpret_cast<uintptr_t>(buf+64);
    assert(disp == offset && global == expected);
    std::memset(site,0x90,0x44);
    site[0] = 0xE9;
    int32_t jump = int32_t(stub-site-5);
    std::memcpy(site+1,&jump,4);
    for (int i=0;i<100;++i) {
        assert(ResolvePanOperands(site,stub,disp,global));
        assert(disp == offset && global == expected);
    }
    assert(!ResolvePanOperands(site,stub+1,disp,global));
    uint64_t missing = 0;
    assert(!ResolvePanOperands(site,stub,disp,missing));
    site[0] = 0x90;
    assert(!ResolvePanOperands(site,stub,disp,global));
    assert(disp == offset && global == expected);
    puts("PASS: original pan operands, 100 reloads, foreign jump, missing state and invalid block");
}
