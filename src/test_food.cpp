#include "food.h"
#include <cstdio>
static int bad = 0;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); bad++; } } while (0)
typedef FoodLogic F;
struct Out { int press, ev[8]; uint64_t first; int st; };
// use at 1000; menu closes at closeAt (0 = never); eating until freeAt; the game takes the key from openAt; menu opens 110 ms after the key
static Out run(uint64_t closeAt, uint64_t freeAt, uint64_t openAt = 0, uint64_t userAt = 0, bool quick = false, int blind = 0, uint64_t otherMenuAt = 0, bool active = true, uint64_t extraEffects = 0, bool elixir = false) {
    F f; Out o{}; uint32_t eff = 0, eats = 0, menus = 5; uint64_t due = 0; bool reopened = false;
    for (uint64_t t = 0; t < 25000; t += 10) {
        if (t == 1000) (elixir ? eff : eats)++;
        if (extraEffects && t == 1000 + extraEffects) eff++;
        if (due && t >= due) { menus++; due = 0; reopened = true; }
        if (otherMenuAt && t == otherMenuAt) { menus++; reopened = true; }
        bool in = !quick && (!closeAt || t < closeAt || reopened);
        int busy = blind ? -1 : (closeAt && t >= closeAt && t < freeAt);
        if (f.step(100000 + t, eff, eats, menus, in ? F::InMenu : F::InGame, busy, userAt && t == userAt, active)) {
            CHECK(!in); if (!o.press++) o.first = t; if (t >= openAt) due = t + 110;
        }
        o.ev[f.ev]++;
    }
    o.st = f.st; return o;
}
int main() {
    Out o = run(1050, 2730); CHECK(o.press == 1 && o.first >= 4220 && o.first <= 4250 && o.ev[F::Reopened] == 1 && !o.st); // food, as measured: 1.7 s of eating
    o = run(1050, 0);        CHECK(o.press == 1 && o.first == 2560 && o.ev[F::Reopened] == 1);       // food without an action
    o = run(1050, 0, 0, 0, false, 0, 0, true, 0, true); CHECK(o.press == 1 && o.first == 2550 && o.ev[F::Reopened] == 1);  // elixir: waits for the cooldown
    o = run(1050, 0, 0, 0, false, 0, 0, true, 30, true); CHECK(o.press == 1 && o.first == 2550);  // elixir with several effects
    o = run(1050, 2730, 4700); CHECK(o.press == 2 && o.ev[F::Reopened] == 1);                         // first key ignored
    o = run(0, 0);           CHECK(o.press == 0 && o.ev[F::StayedOpen] == 1);                         // inventory never closes: the key would close it
    o = run(1800, 0, 0, 1790); CHECK(o.press == 0 && o.ev[F::UserClosed] == 1);                       // player closed it
    o = run(0, 0, 0, 0, true); CHECK(o.press == 0 && o.ev[F::NotFromInventory] == 1);                 // quick slot
    o = run(1050, 0, 0, 0, false, 1); CHECK(o.press == 1 && o.first == 4550);                         // eating state unreadable: fixed wait
    o = run(1050, 2730, 0, 0, false, 0, 2000); CHECK(o.press == 0);                                   // another menu opened meanwhile
    o = run(1050, 2730, 99999); CHECK(o.ev[F::GaveUp] == 1 && o.press <= 13 && !o.st);                // never accepted: stops
    o = run(1050, 99999);    CHECK(o.press == 0 && o.ev[F::GaveUp] == 1);                             // endless action
    o = run(1050, 2730, 0, 0, false, 0, 0, false); CHECK(o.press == 0);                               // game not in front
    o = run(1050, 2730, 0, 0, false, 0, 0, true, 10); CHECK(o.press == 1 && o.first >= 4220 && o.first <= 4250 && o.ev[F::Reopened] == 1);  // effects after an eat request
    CHECK(F::IsEat(0x44) && !F::IsEat(5) && !F::IsEat(0x82) && !F::IsEat(0xFFFF)); // 5 is what elixirs and the dragon horn send
    printf(bad ? "food: %d failed\n" : "food: all passed\n", bad); return bad;
}
