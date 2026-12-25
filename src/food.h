// Decides when to press the inventory key after food or an elixir. No Windows calls, so it can be tested without the game.
#pragma once
#include <cstdint>
struct FoodLogic {
    enum Ev { Nothing, Eaten, NotFromInventory, StayedOpen, UserClosed, Closed, Reopened, GaveUp };
    enum Screen { Unknown, InMenu, InGame, Other };
    uint32_t firstDelay = 400, retryEvery = 500, pressFor = 6000, waitClose = 3000, longestMeal = 15000, settle = 150, blindMeal = 2000, elixirDelay = 1500, foodDelay = 1500; // foodDelay counts from the end of the meal; // an open menu stops time, and with it the elixir cooldown
    int st = 0; Ev ev = Nothing; // 0 idle, 1 used and waiting for the inventory to close, 2 closed and waiting for the meal to end
    bool elixir = false; uint32_t seen = 0, eatSeen = 0, menuSeen = 0; uint64_t tMenu = 0, tUse = 0, tClosed = 0, tFree = 0, tFirst = 0, tNext = 0; bool hadMenu = false;
    static bool IsEat(uint32_t kind) { return kind == 0x44; }
    void cancel() { st = 0; }
    // effects: counts elixirs (and maybe food), eats: counts "eat" requests, menus: counts opened menus; busy: 1 eating, 0 free, -1 cannot tell; userClose: Esc, pad B or the inventory key went down just now
    bool step(uint64_t now, uint32_t effects, uint32_t eats, uint32_t menus, Screen s, int busy, bool userClose, bool active) { // true = press the key
        ev = Nothing;
        if (s == InMenu) { tMenu = now; hadMenu = true; }
        if (effects != seen || eats != eatSeen) {
            elixir = eats == eatSeen && !(st && !elixir); // an effect that follows an eat request belongs to that food
            seen = effects; eatSeen = eats; menuSeen = menus; st = 0;
            if (!hadMenu || now - tMenu > 250) { ev = NotFromInventory; return false; } // quick slot
            st = 1; tUse = now; ev = Eaten; return false;
        }
        if (!st) { menuSeen = menus; return false; }
        if (menus != menuSeen) { menuSeen = menus; ev = st == 2 ? Reopened : Nothing; st = 0; return false; }
        if (st == 1) {
            if (userClose) { st = 0; ev = UserClosed; return false; }
            if (s == InGame) { st = 2; tClosed = now; tFree = 0; tFirst = 0; ev = Closed; return false; }
            if (now - tUse > waitClose) { st = 0; ev = StayedOpen; }
            return false;
        }
        if (now - tClosed > longestMeal || (tFirst && now - tFirst > pressFor)) { st = 0; ev = GaveUp; return false; }
        if (busy == 1 || s != InGame) tFree = 0; else if (!tFree) tFree = now;
        if (!tFree || now - tFree < (elixir ? settle : foodDelay > settle ? foodDelay : settle) || now - tClosed < (elixir ? elixirDelay : busy < 0 ? blindMeal + foodDelay : firstDelay) || !active || now < tNext) return false;
        if (!tFirst) tFirst = now;
        tNext = now + retryEvery; return true;
    }
};
