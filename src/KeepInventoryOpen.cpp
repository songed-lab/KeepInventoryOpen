// Keep Inventory Open - Crimson Desert. After reading a document from the inventory, Esc brings you back to it.
// The game reads the document exactly as before; this only notices the use and reopens the inventory afterwards.
#include <windows.h>
#include "logic.h"
#include "pad.h"
#include "food.h"
#include <cstdio>
#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <initializer_list>

static wchar_t g_dir[MAX_PATH];
static void Log(const char* f, ...) {
    wchar_t p[MAX_PATH]; swprintf_s(p, L"%sKeepInventoryOpen.log", g_dir);
    FILE* h = nullptr; if (_wfopen_s(&h, p, L"a") || !h) return;
    va_list a; va_start(a, f); vfprintf(h, f, a); va_end(a); fputc('\n', h); fclose(h);
}
// -1 = any byte
static int Find(const uint8_t* b, size_t n, const int* s, size_t m, const uint8_t** hit) {
    int c = 0;
    for (size_t i = 0; i + m <= n; i++) {
        if (b[i] != (uint8_t)s[0]) continue;
        size_t k = 1; while (k < m && (s[k] < 0 || b[i + k] == (uint8_t)s[k])) k++;
        if (k == m) { *hit = b + i; if (++c > 1) return c; }
    }
    return c;
}
struct Code {
    uint8_t* p;
    void b(std::initializer_list<int> l) { for (int x : l) *p++ = (uint8_t)x; }
    void q(const void* v) { memcpy(p, &v, 8); p += 8; }
    void jmp(const void* t) { b({0xFF,0x25,0,0,0,0}); q(t); } // keeps registers and flags
};
// use loop: movzx ecx,[rax+18] / cmp cl,F / je / cmp cl,12 / je close / add rbx,4 / cmp rbx,rdi / jne / mov rcx,r12 / call
static const int SIG_AFTER[] = {0x0F,0xB6,0x48,0x18,0x80,0xF9,0x0F,0x74,0x1A,0x80,0xF9,0x12,0x74,0x15,0x48,0x83,0xC3,0x04,
    0x48,0x3B,0xDF,0x75,0xC9,0x49,0x8B,0xCC,0xE8,-1,-1,-1,-1,0xB3,0x01,0xEB,0x75};
// start of "show menu"(root, panel name, sub name)
static const int SIG_MENU[] = {0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x54,0x24,0x10,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,
    0x48,0x83,0xEC,0x60,0x4D,0x8B,0xE0,0x4C,0x8B,0xFA,0x4C,0x8B,0xD1,0x45,0x33,0xED};
#define N(a) (sizeof(a)/sizeof(a[0]))

// start of "send use request"(.., [rsp+38] = kind of use)
static const int SIG_REQ[] = {0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x4C,0x24,0x08,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,
    0x48,0x8D,0x6C,0x24,0xF9,0x48,0x81,0xEC,0xC0,0x00,0x00,0x00,0x41,0x0F,0xB7,0xF9,0x4D,0x8B,0xE8};
static uint8_t* Near(uint8_t* at) {
    for (int64_t d = 0x10000; d < 0x70000000; d += 0x10000)
        for (int s = -1; s <= 1; s += 2) {
            uint8_t* w = (uint8_t*)(((uintptr_t)at + s * d) & ~(uintptr_t)0xFFFF);
            if (void* r = VirtualAlloc(w, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) return (uint8_t*)r;
        }
    return nullptr;
}
static bool Jump(uint8_t* at, const uint8_t* to, size_t len) {
    int64_t r = to - (at + 5); if (r != (int32_t)r) return false;
    uint8_t x[8]; memset(x, 0x90, 8); x[0] = 0xE9; int32_t v = (int32_t)r; memcpy(x + 1, &v, 4);
    DWORD o; if (!VirtualProtect(at, len, PAGE_EXECUTE_READWRITE, &o)) return false;
    memcpy(at, x, len); VirtualProtect(at, len, o, &o); FlushInstructionCache(GetCurrentProcess(), at, len); return true;
}
struct Shared { volatile LONG uses, menus; const char* volatile panel; volatile LONG foods, reqs; volatile uint32_t kind; }; // written by the game code
static Shared* g_sh = nullptr; static uint8_t* g_menu = nullptr;
extern "C" __declspec(dllexport) Shared* KIO_Shared() { return g_sh; }
// 0 = ok. Nothing is written unless both signatures are found exactly once.
extern "C" __declspec(dllexport) int KIO_Apply(uint8_t* base, size_t size) {
    const uint8_t *a = nullptr, *m = nullptr;
    int na = Find(base, size, SIG_AFTER, N(SIG_AFTER), &a), nm = Find(base, size, SIG_MENU, N(SIG_MENU), &m);
    Log("signatures: use=%d menu=%d", na, nm);
    if (na != 1 || nm != 1) return 1;
    uint8_t *use = (uint8_t*)a + 9, *menu = (uint8_t*)m;
    const uint8_t *next = a + 14, *close = a + 35;
    if (close[0] != 0x49 || close[1] != 0x8B) return 2;
    uint8_t* cave = Near(use); if (!cave) return 3;
    int64_t far1 = menu - cave; if (far1 > 0x7FFF0000 || far1 < -0x7FFF0000) return 3;
    static Shared sh; g_sh = &sh;
    Code c{cave};                                                          // document used?
    // effect 12 = read, effect 0 = buff; its kind (+1C) is FFFF for elixirs and 44 for eating. rax, rcx, rdx are free here.
    c.b({0x80,0xF9,0x12,0x74,47, 0x84,0xC9,0x75,29, 0x0F,0xB7,0x48,0x1C, 0x66,0x83,0xF9,0xFF,0x74,6, 0x66,0x83,0xF9,0x44,0x75,13});
    c.b({0x48,0xB8}); c.q((void*)&sh.foods); c.b({0xF0,0xFF,0x00}); c.jmp(next);
    c.b({0x48,0xB8}); c.q((void*)&sh.uses); c.b({0xF0,0xFF,0x00}); c.jmp(close); // count it, close as usual (rax is reloaded there)
    uint8_t* cave2 = cave + 0x100; c.p = cave2;                            // menu opened
    c.b({0x50,0x48,0xB8}); c.q((void*)&sh.panel); c.b({0x48,0x89,0x10});   // push rax / panel = rdx
    c.b({0x48,0xB8}); c.q((void*)&sh.menus); c.b({0xF0,0xFF,0x00,0x58});   // lock inc / pop rax
    c.b({0x48,0x89,0x5C,0x24,0x08}); c.jmp(menu + 5);                      // original first instruction
    const uint8_t* q0 = nullptr; int nq = Find(base, size, SIG_REQ, N(SIG_REQ), &q0); uint8_t *req = (uint8_t*)q0, *cave3 = cave + 0x200;
    if (nq == 1) { int64_t far2 = req - cave; if (far2 > 0x7FFF0000 || far2 < -0x7FFF0000) nq = 0; }
    if (nq == 1) { c.p = cave3;                                            // use request sent
        c.b({0x50,0x51,0x0F,0xB7,0x4C,0x24,0x48});                         // push rax, rcx / movzx ecx,[rsp+38+10]
        c.b({0x48,0xB8}); c.q((void*)&sh.kind); c.b({0x89,0x08});
        c.b({0x48,0xB8}); c.q((void*)&sh.reqs); c.b({0xF0,0xFF,0x00,0x59,0x58});
        c.b({0x48,0x89,0x5C,0x24,0x10}); c.jmp(req + 5); }
    Log("signatures: request=%d", nq);
    g_menu = menu;
    DWORD o; if (!VirtualProtect(cave, 0x1000, PAGE_EXECUTE_READ, &o)) return 4;
    FlushInstructionCache(GetCurrentProcess(), cave, 0x1000);
    if (!Jump(menu, cave2, 5)) return 5;
    if (nq == 1) Jump(req, cave3, 5); // only for the log
    if (!Jump(use, cave, 5)) return 6; // menu hook alone only counts, harmless
    return 0;
}
// Reads which screen is up and whether the character is still eating. The addresses come out of the "show menu" code.
static uint8_t **g_ui = nullptr, **g_pl = nullptr;
extern "C" __declspec(dllexport) bool KIO_FindState() {
    __try {
        uint8_t* p = g_menu + 0xA2; if (p[0] != 0x48 || p[1] != 0x8B || p[2] != 0x05 || p[7] != 0x48 || p[8] != 0x8B || p[9] != 0x88 || *(int*)(p + 10) != 0x98) return false;
        uint8_t* e = g_menu + 0x329; if (e[0] != 0xE8) return false;
        e += 5 + *(int*)(e + 1) + 0x15; if (e[0] != 0x48 || e[1] != 0x8B || e[2] != 0x0D || e[7] != 0x48 || e[8] != 0x8B || e[9] != 0x49 || e[10] != 0x30) return false;
        g_ui = (uint8_t**)(p + 7 + *(int*)(p + 3)); g_pl = (uint8_t**)(e + 7 + *(int*)(e + 3)); return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static uint8_t* P(uint8_t* p, int off) { return p ? *(uint8_t**)(p + off) : nullptr; }
extern "C" __declspec(dllexport) int KIO_Screen() { // raw number: 13 = a menu, 17 = playing
    __try { uint8_t* m = P(*g_ui, 0x98); return m ? m[0x32] : -1; } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
extern "C" __declspec(dllexport) int KIO_Busy() { // 1 = in an action such as eating, 0 = free, -1 = cannot tell
    __try {
        uint8_t* c = P(P(P(P(*g_pl, 0x30), 0x58), 0xD8), 0x68);
        uint8_t* a = P(P(P(P(P(c, 0x40), 0x58), 0), 0x68), 0x40);
        uint8_t* o = P(P(a, 0x88), 0x10); return o && o[0x111] ? !(o[0xF1] & 0x40) : -1;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
static bool Active() { DWORD p = 0; HWND w = GetForegroundWindow(); return w && GetWindowThreadProcessId(w, &p) && p == GetCurrentProcessId(); }
static bool Down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
static void Press(int vk) {
    INPUT i = {}; i.type = INPUT_KEYBOARD; i.ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC); i.ki.dwFlags = KEYEVENTF_SCANCODE;
    SendInput(1, &i, sizeof i); Sleep(60); i.ki.dwFlags |= KEYEVENTF_KEYUP; SendInput(1, &i, sizeof i);
}
static bool IsInventory(const char* p) { __try { return p && !strcmp(p, "InventoryEquipmentPanel"); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
static DWORD WINAPI Main(void*) {
    wchar_t ini[MAX_PATH], lg[MAX_PATH], ks[16]; swprintf_s(ini, L"%sKeepInventoryOpen.ini", g_dir); swprintf_s(lg, L"%sKeepInventoryOpen.log", g_dir);
    DeleteFileW(lg);
    int on = GetPrivateProfileIntW(L"General", L"Enabled", 1, ini); Logic L;
    L.firstDelay = GetPrivateProfileIntW(L"General", L"DelayMs", 400, ini);
    GetPrivateProfileStringW(L"General", L"InventoryKey", L"I", ks, 16, ini);
    int key = towupper(ks[0]); if (ks[1] || !((key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9'))) key = 'I';
    wchar_t pb[16]; GetPrivateProfileStringW(L"General", L"PadButton", L"B", pb, 16, ini); uint16_t padBtn = PadButton(pb);
    Log("Keep Inventory Open 0.4.2  Enabled=%d DelayMs=%u InventoryKey=%c PadButton=%04X", on, L.firstDelay, key, padBtn);
    if (!on) return 0;
    auto m = (uint8_t*)GetModuleHandleW(nullptr); auto nt = (IMAGE_NT_HEADERS*)(m + ((IMAGE_DOS_HEADER*)m)->e_lfanew);
    auto sec = IMAGE_FIRST_SECTION(nt); // game code is the first section
    int r = KIO_Apply(m + sec->VirtualAddress, sec->Misc.VirtualSize);
    Log(r ? "NOT applied (code %d): game version not supported or another mod changed the same code." : "applied (code %d)", r);
    if (r) return 0;
    Pads pads; HMODULE xi = padBtn ? LoadLibraryExW(L"xinput1_4.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32) : nullptr;
    if (xi) pads.read = (PadRead)GetProcAddress(xi, (LPCSTR)2); // ordinal 2 = XInputGetState, the one the game uses
    if (padBtn) Log("pad reading %s", pads.read ? "ready" : "not available");
    uint16_t padWas = 0;
    // The option is a second, empty plugin: ticked in the mod manager = it is loaded
    FoodLogic F; F.firstDelay = L.firstDelay; F.elixirDelay = GetPrivateProfileIntW(L"General", L"ElixirDelayMs", 1500, ini); F.foodDelay = GetPrivateProfileIntW(L"General", L"FoodDelayMs", 1500, ini); bool food = false, state = false, closeWas = false; LONG foodsLog = 0, reqLog = 0; uint32_t eats = 0;
    LONG menus = 0; bool was[256] = {}; uint64_t at[256] = {}; uint64_t t0 = GetTickCount64();
    for (;; Sleep(10)) {
        uint64_t now = GetTickCount64(); bool act = Active();
        for (int k = '0'; k <= 'Z'; k++) { bool d = act && Down(k); if (d && !was[k]) at[k] = now; was[k] = d; }
        LONG mc = g_sh->menus;
        if (mc != menus) { // learn a rebound key: the inventory opened right after exactly one letter/number key
            menus = mc; const char* p = g_sh->panel; bool inv = IsInventory(p); int hit = 0, n = 0;
            for (int k = '0'; k <= 'Z'; k++) if (at[k] && now - at[k] < 250) { hit = k; n++; }
            if (inv && n == 1 && hit != key && !L.trying) { key = hit; Log("%7llu inventory key learned: %c", now - t0, key); }
            Log("%7llu menu opened%s", now - t0, inv ? " (inventory)" : "");
        }
        uint16_t pad = pads.held(now); // logged while a document is out, to tell which button puts it down
        if (L.armed && act && (pad & ~padWas)) Log("%7llu pad button %04X", now - t0, pad & ~padWas);
        padWas = pad;
        if (!food && now - t0 > 3000 && !state) { // other plugins are loaded by now
            state = true; food = GetModuleHandleW(L"KeepInventoryOpen_Food.asi") != nullptr;
            bool ok = food && KIO_FindState(); Log("food and elixir option: %s, ElixirDelayMs=%u FoodDelayMs=%u", !food ? "off" : ok ? "on" : "on, but this game version is not supported", F.elixirDelay, F.foodDelay); food = ok;
        }
        if (g_sh->reqs != reqLog) { // food only shows up as an "eat" request; elixirs show up as an effect
            reqLog = g_sh->reqs; uint32_t kind = g_sh->kind; if (FoodLogic::IsEat(kind)) eats++;
            Log("%7llu item used, kind %04X", now - t0, kind);
        }
        bool closeKey = act && (Down(VK_ESCAPE) || (pad & padBtn) || Down(key)), closeEdge = closeKey && !closeWas; closeWas = closeKey;
        if (food) {
            int scr = KIO_Screen(), busy = KIO_Busy();
            auto s = scr == 13 ? FoodLogic::InMenu : scr == 17 ? FoodLogic::InGame : scr < 0 ? FoodLogic::Unknown : FoodLogic::Other;
            if (g_sh->uses != (LONG)L.useSeen) F.cancel(); // a document was used instead
            bool press = F.step(now, (uint32_t)g_sh->foods, eats, (uint32_t)mc, s, busy, closeEdge, act);
            static const char* fn[] = {"", "food or elixir used", "food or elixir used outside the inventory", "inventory stayed open, nothing to do", "closed by the player", "inventory closed", "inventory reopened after food", "could not reopen after food"};
            if (F.ev) Log("%7llu %s (screen %d, busy %d)", now - t0, fn[F.ev], scr, busy);
            if (press) { Log("%7llu press %c", now - t0, key); Press(key); }
        } else if (g_sh->foods != foodsLog) { foodsLog = g_sh->foods; Log("%7llu food or elixir used (option off)", now - t0); }
        auto a = L.step(now, (uint32_t)g_sh->uses, (uint32_t)mc, Down(VK_ESCAPE) || (pad & padBtn), act);
        static const char* names[] = {"", "document used", "put-down button (Esc or pad) after reading", "inventory reopened", "another menu opened, done", "could not reopen, waiting for the next press", "expired"};
        if (L.ev) Log("%7llu %s", now - t0, names[L.ev]);
        if (a == Logic::PressKey) { Log("%7llu press %c", now - t0, key); Press(key); }
    }
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, void*) {
    if (why != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(h); GetModuleFileNameW(h, g_dir, MAX_PATH); if (wchar_t* s = wcsrchr(g_dir, L'\\')) s[1] = 0;
    wchar_t e[MAX_PATH]; GetModuleFileNameW(nullptr, e, MAX_PATH); const wchar_t* n = wcsrchr(e, L'\\');
    if (n && !_wcsicmp(n + 1, L"CrimsonDesert.exe")) if (HANDLE t = CreateThread(nullptr, 0, Main, nullptr, 0, nullptr)) CloseHandle(t);
    return TRUE;
}
