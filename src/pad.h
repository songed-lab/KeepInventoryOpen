// Reads Xbox-style pads the way the game does (XInputGetState). The reader function is passed in, so it can be tested.
#pragma once
#include <cstdint>
#include <cwchar>
struct PadState { uint32_t packet; uint16_t buttons; uint8_t rest[10]; }; // same layout as XINPUT_STATE
typedef unsigned long(__stdcall* PadRead)(unsigned long, PadState*);
struct Pads {
    PadRead read = nullptr; uint64_t retry[4] = {};
    // all buttons held on any connected pad; an empty slot is looked at again only every 2 s (asking is slow)
    uint16_t held(uint64_t now) {
        uint16_t b = 0; if (!read) return 0;
        for (unsigned long i = 0; i < 4; i++) {
            if (now < retry[i]) continue;
            PadState s = {}; if (read(i, &s) == 0) b |= s.buttons; else retry[i] = now + 2000;
        }
        return b;
    }
};
// 0 = pad support off, unknown names give B
inline uint16_t PadButton(const wchar_t* n) {
    static const struct { const wchar_t* n; uint16_t v; } T[] = {{L"A",0x1000},{L"B",0x2000},{L"X",0x4000},{L"Y",0x8000},{L"LB",0x100},{L"RB",0x200},{L"None",0}};
    for (auto& t : T) if (!_wcsicmp(n, t.n)) return t.v;
    return 0x2000;
}
