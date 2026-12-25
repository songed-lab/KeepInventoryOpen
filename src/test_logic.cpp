#include "logic.h"
#include <cstdio>
static int bad = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); bad++; } } while (0)
// runs 10 ms steps; Esc held 80 ms at escAt; the game accepts the key from openAt on (a menu opens 30 ms after a press)
struct Out { int presses, reopened, other, gave; uint64_t last; bool armed; };
static Out run(bool use, uint64_t escAt, uint64_t openAt, uint64_t otherMenuAt = 0, uint64_t end = 12000, bool active = true, uint64_t lag = 30) {
    Logic L; Out o{}; uint32_t menus = 3, uses = 0; uint64_t due = 0; L.step(1000, 0, menus, false, true);
    for (uint64_t t = 0; t < end; t += 10) {
        if (use && t == 100) uses = 1;
        if (due && t >= due) { menus++; due = 0; }
        if (otherMenuAt && t == otherMenuAt) menus++;
        auto a = L.step(1000 + t, uses, menus, escAt && t >= escAt && t < escAt + 80, active);
        if (a == Logic::PressKey) { o.presses++; o.last = t; if (t >= openAt) due = t + lag; }
        o.reopened += L.ev == Logic::Reopened; o.other += L.ev == Logic::OtherMenu; o.gave += L.ev == Logic::GaveUp;
    }
    o.armed = L.armed; return o;
}
int main() {
    Out o = run(true, 3000, 0);          CHECK(o.presses == 1 && o.reopened == 1 && !o.armed); // normal
    o = run(true, 3000, 4500);           CHECK(o.presses == 4 && o.reopened == 1);              // game busy putting it away
    o = run(true, 3000, 99999);          CHECK(o.reopened == 0 && o.gave == 1 && o.armed);      // never allowed: stops, next Esc retries
    o = run(false, 3000, 0);             CHECK(o.presses == 0);                                 // Esc without a document does nothing
    o = run(true, 0, 0);                 CHECK(o.presses == 0 && o.armed);                      // still reading
    o = run(true, 3000, 0, 3100);        CHECK(o.presses == 0 && !o.armed);                     // Esc opened a menu itself
    o = run(true, 3000, 0, 2000);        CHECK(o.presses == 0 && o.other == 1);                 // player opened a menu first
    o = run(true, 200, 0);               CHECK(o.presses == 0);                                 // Esc right after use is ignored
    o = run(true, 3000, 0, 0, 12000, false); CHECK(o.presses == 0);                             // game not in front
    printf(bad ? "%d failed\n" : "all passed\n", bad); return bad;
}
