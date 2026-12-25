#include <windows.h>
#include <xinput.h>
#include "pad.h"
#include "logic.h"
#include <cstdio>
static_assert(sizeof(PadState) == sizeof(XINPUT_STATE) && offsetof(PadState, buttons) == offsetof(XINPUT_STATE, Gamepad), "layout");
static_assert(XINPUT_GAMEPAD_B == 0x2000 && XINPUT_GAMEPAD_A == 0x1000 && XINPUT_GAMEPAD_X == 0x4000 && XINPUT_GAMEPAD_Y == 0x8000, "buttons");
static int bad = 0, calls = 0; static uint16_t fake[4]; static bool on[4];
static unsigned long __stdcall Fake(unsigned long i, PadState* s) { calls++; if (!on[i]) return 1167; s->buttons = fake[i]; return 0; }
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); bad++; } } while (0)
int main() {
    CHECK(PadButton(L"B") == 0x2000 && PadButton(L"b") == 0x2000 && PadButton(L"junk") == 0x2000 && PadButton(L"None") == 0 && PadButton(L"rb") == XINPUT_GAMEPAD_RIGHT_SHOULDER && PadButton(L"LB") == XINPUT_GAMEPAD_LEFT_SHOULDER);
    Pads none; CHECK(none.held(1) == 0);
    Pads p; p.read = Fake; CHECK(p.held(1000) == 0 && calls == 4); p.held(1010); CHECK(calls == 4); // empty slots rest
    on[1] = true; fake[1] = 0x2000; CHECK(p.held(1500) == 0); CHECK(p.held(3000) == 0x2000);          // plugged in later
    on[2] = true; fake[2] = 0x1000; CHECK(p.held(5000) == 0x3000); on[1] = on[2] = false; CHECK(p.held(5010) == 0); // unplugged
    // whole sequence with a pad: use the document, B at 3 s, inventory key once, inventory opens
    Logic L; Pads q; q.read = Fake; on[0] = true; uint32_t uses = 0, menus = 0; int presses = 0, re = 0;
    L.step(1000, 0, 0, false, true);
    for (uint64_t t = 1010; t < 15000; t += 10) {
        if (t == 1100) uses = 1;
        fake[0] = (t < 1200) ? 0x1000 : (t >= 4000 && t < 4100) ? 0x2000 : (t >= 2000 && t < 2100) ? 0x8000 : 0; // A, Y, B
        if (L.step(t, uses, menus, (q.held(t) & PadButton(L"B")) != 0, true) == Logic::PressKey) { presses++; CHECK(t >= 4400); menus++; }
        re += L.ev == Logic::Reopened;
    }
    CHECK(presses == 1 && re == 1);
    HMODULE h = LoadLibraryW(L"xinput1_4.dll"); Pads real; real.read = h ? (PadRead)GetProcAddress(h, (LPCSTR)2) : nullptr;
    CHECK(real.read != nullptr); int n = 0; for (unsigned long i = 0; i < 4 && real.read; i++) { PadState s; n += real.read(i, &s) == 0; }
    printf("real pads connected now: %d\n%s\n", n, bad ? "FAILED" : "pad: all passed"); return bad;
}
