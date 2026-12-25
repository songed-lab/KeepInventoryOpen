// Decides when to press the inventory key. No Windows calls, so it can be tested without the game.
#pragma once
#include <cstdint>
struct Logic {
    enum Act { None, PressKey };
    enum Ev { Nothing, Armed, Esc, Reopened, OtherMenu, GaveUp, Expired };
    uint32_t firstDelay = 400, retryEvery = 500, giveUpAfter = 6000, expireAfter = 15 * 60000, ignoreEscFor = 500;
    bool armed = false, trying = false, escWas = false; Ev ev = Nothing;
    uint32_t useSeen = 0, menuSeen = 0; uint64_t tUse = 0, tEsc = 0, tNext = 0;
    // uses / menus: counters of "document used" and "menu opened"; esc: key is down; active: game window has focus
    Act step(uint64_t now, uint32_t uses, uint32_t menus, bool esc, bool active) {
        ev = Nothing;
        bool edge = esc && !escWas && active; escWas = esc;
        if (uses != useSeen) { useSeen = uses; menuSeen = menus; armed = true; trying = false; tUse = now; ev = Armed; return None; }
        if (!armed) { menuSeen = menus; return None; }
        if (menus != menuSeen) { menuSeen = menus; ev = trying ? Reopened : OtherMenu; armed = trying = false; return None; }
        if (now - tUse > expireAfter) { armed = trying = false; ev = Expired; return None; }
        if (edge && now - tUse >= ignoreEscFor) { trying = true; tEsc = now; tNext = now + firstDelay; ev = Esc; return None; }
        if (!trying) return None;
        if (now - tEsc > giveUpAfter) { trying = false; ev = GaveUp; return None; }  // stays armed: next Esc tries again
        if (now < tNext || esc || !active) return None;
        tNext = now + retryEvery; return PressKey;
    }
};
