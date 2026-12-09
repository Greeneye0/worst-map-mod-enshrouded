#pragma once
// XPRESS with Huffman, the packing of data\veins.bin and data\detail\*.bin, unpacked without cabinet.dll: Wine / Proton's
// cabinet.dll has no CreateDecompressor, and calling it ended the game (Frag31337, 2026-12-07, dungeon maps on a Steam
// Deck). ntdll's RtlDecompressBufferEx first, the mod's own decoder where it can't (Wine has none for this format).
// tools/xpress_test.cpp unpacks every shipped file both ways and compares.
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

namespace xpress {

// XPRESS Huffman (MS-XCA 2.2.4): per 64 KB of output a 256-byte table of 512 4-bit code lengths (literals, then
// matches), then the bit stream in 16-bit words
inline bool HuffDecode(const uint8_t* in, size_t inSize, uint8_t* out, size_t outSize) {
    thread_local std::vector<uint16_t> table(1u << 15); // symbol | length << 9, by the next 15 bits
    size_t inPos = 0, outPos = 0;
    while (outPos < outSize) {
        if (inPos + 256 + 4 > inSize) return false;
        std::fill(table.begin(), table.end(), uint16_t(0));
        uint32_t code = 0;
        for (unsigned len = 1; len <= 15; ++len) {
            for (unsigned s = 0; s < 512; ++s) {
                if (((in[inPos + s / 2] >> (4 * (s & 1))) & 15u) != len) continue;
                const uint32_t first = code << (15 - len), n = 1u << (15 - len);
                if (first + n > table.size()) return false;
                std::fill(table.begin() + first, table.begin() + first + n, static_cast<uint16_t>(s | len << 9));
                ++code;
            }
            code <<= 1;
        }
        size_t pos = inPos + 256;
        auto read16 = [&](size_t at) -> uint32_t { return at + 1 < inSize ? in[at] | in[at + 1] << 8 : 0u; };
        uint32_t bits = read16(pos) << 16 | read16(pos + 2);
        int validBits = (pos + 2 <= inSize ? 16 : 0) + (pos + 4 <= inSize ? 16 : 0);
        pos += 4;
        int extra = 16;
        auto consume = [&](unsigned n) -> bool {
            if (static_cast<int>(n) > validBits) return false;
            bits = n ? bits << n : bits;
            extra -= static_cast<int>(n);
            validBits -= static_cast<int>(n);
            if (extra < 0) {
                if (pos + 2 <= inSize) {
                    bits |= read16(pos) << -extra;
                    validBits += 16;
                }
                extra += 16;
                pos += 2;
            }
            return true;
        };
        const size_t blockEnd = (std::min)(outSize, outPos + 65536);
        while (outPos < blockEnd) {
            const uint16_t e = table[bits >> 17];
            const unsigned len = e >> 9, sym = e & 511;
            if (!len || !consume(len)) return false;
            if (sym < 256) {
                out[outPos++] = static_cast<uint8_t>(sym);
                continue;
            }
            size_t matchLen = sym & 15;
            const unsigned offBits = (sym >> 4) & 15;
            if (matchLen == 15) {
                if (pos >= inSize) return false;
                matchLen = in[pos++];
                if (matchLen == 255) {
                    if (pos + 2 > inSize) return false;
                    matchLen = read16(pos);
                    pos += 2;
                    if (matchLen == 0) { // a longer one: 32 bits
                        if (pos + 4 > inSize) return false;
                        matchLen = read16(pos) | static_cast<size_t>(read16(pos + 2)) << 16;
                        pos += 4;
                    }
                    if (matchLen < 15) return false;
                    matchLen -= 15;
                }
                matchLen += 15;
            }
            matchLen += 3;
            const size_t offset = (offBits ? bits >> (32 - offBits) : 0u) + (size_t(1) << offBits);
            if (!consume(offBits)) return false;
            if (offset > outPos || matchLen > outSize - outPos) return false;
            for (size_t k = 0; k < matchLen; ++k, ++outPos) out[outPos] = out[outPos - offset];
        }
        inPos = pos;
    }
    return true;
}

// A raw XPRESS Huffman stream (RtlCompressBuffer's output) into exactly outSize bytes. ownUsed: ntdll couldn't.
inline bool Unpack(const uint8_t* in, size_t inSize, uint8_t* out, size_t outSize, bool* ownUsed = nullptr) {
    using DecompressFn = LONG(NTAPI*)(USHORT, PUCHAR, ULONG, PUCHAR, ULONG, PULONG, PVOID);
    using WorkSizeFn = LONG(NTAPI*)(USHORT, PULONG, PULONG);
    static const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    static const auto decompress = reinterpret_cast<DecompressFn>(GetProcAddress(ntdll, "RtlDecompressBufferEx"));
    static const auto workSize = reinterpret_cast<WorkSizeFn>(GetProcAddress(ntdll, "RtlGetCompressionWorkSpaceSize"));
    constexpr USHORT kXpressHuff = 4;
    ULONG ws = 0, fws = 0, got = 0;
    if (ownUsed) *ownUsed = false;
    if (inSize <= ULONG_MAX && outSize <= ULONG_MAX && decompress && workSize && workSize(kXpressHuff, &ws, &fws) == 0) {
        thread_local std::vector<uint8_t> work;
        if (work.size() < ws) work.resize(ws);
        if (decompress(kXpressHuff, out, static_cast<ULONG>(outSize), const_cast<PUCHAR>(in), static_cast<ULONG>(inSize),
                       &got, work.data()) == 0 && got == outSize)
            return true;
    }
    if (ownUsed) *ownUsed = true;
    return HuffDecode(in, inSize, out, outSize);
}

// The Compression API's buffer mode (cabinet.dll Compress with COMPRESS_ALGORITHM_XPRESS_HUFF): a 24-byte header
// (magic 0x0A51E5C0, its size, the algorithm, u64 unpacked size, u64 block size), then each block as u32 packed size and
// a raw stream (stored as is when it would not shrink).
inline bool UnpackCompressApi(const uint8_t* in, size_t inSize, uint8_t* out, size_t outSize, bool* ownUsed = nullptr) {
    if (ownUsed) *ownUsed = false;
    if (inSize < 24 || std::memcmp(in, "\x0a\x51\xe5\xc0", 4) != 0 || in[4] != 24) return false;
    uint64_t total = 0, block = 0;
    std::memcpy(&total, in + 8, 8);
    std::memcpy(&block, in + 16, 8);
    if (total != outSize || block == 0) return false;
    size_t pos = 24, done = 0;
    while (done < outSize) {
        uint32_t packed = 0;
        if (inSize - pos < 4) return false;
        std::memcpy(&packed, in + pos, 4);
        pos += 4;
        const size_t want = static_cast<size_t>((std::min<uint64_t>)(block, outSize - done));
        if (packed == 0 || packed > inSize - pos) return false;
        bool own = false;
        if (packed == want)
            std::memcpy(out + done, in + pos, want);
        else if (!Unpack(in + pos, packed, out + done, want, &own))
            return false;
        if (own && ownUsed) *ownUsed = true;
        pos += packed;
        done += want;
    }
    return pos == inSize;
}

} // namespace xpress
