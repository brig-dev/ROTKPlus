// Boxes.cpp - the game's collision boxes, when all 576 are taken
//
// Every body in the game's collision system (sweep and prune, 0x478B70) has a box of 0xE0 bytes from a list of 576:
// head 0x5BB9E8, 0x5BB9F0 free, 0x5BB9F4 in use. The list can't simply be made longer: each box holds one bit for every
// other box, twice (18 dwords at +0x50 and 18 at +0x98), and the search goes through those 18.
// With many more characters (Escape from Osgiliath, enemies and allies x7: a player's log, 17/12/2026) the boxes run out:
// 0x478E80 answers null, the body (0x47CF10) keeps null at +0x14, and the first search made with it (0x4795F0) reads from
// it (crash at 0x479630, "read 00000098"); so does giving the body back (0x47D0E0 -> 0x478FD0). Moving it
// (0x478DE0) already allows for a null box. So here a search without a box finds nothing, and no box is given back when
// there was none. Spawners.cpp keeps it from getting there: the extra characters wait while few boxes are left.
#include "ROTKPlus.h"

static bool g_toldNoBox;
static int  g_minFree = 576;   // the fewest free boxes in this level

int BoxesFree()
{
    const int n = *(const volatile int*)0x5BB9F0;
    if (n < g_minFree) g_minFree = n;
    return n;
}

int BoxesFewest(bool reset)   // for the level's line in the log
{
    const int n = g_minFree;
    if (reset) { g_minFree = 576; g_toldNoBox = false; }
    return n;
}

typedef int(__cdecl* SearchFn)(uint8_t* body, void* found);
static int __cdecl Search(uint8_t* body, void* found)
{
    if (body && *(void* const*)(body + 0x14)) return ((SearchFn)0x4795F0)(body, found);
    if (!g_toldNoBox) {
        g_toldNoBox = true;
        Log("collision boxes: none left (%d in use): a search without its box finds nothing", *(const volatile int*)0x5BB9F4);
    }
    return 0;
}

typedef void(__cdecl* GiveBackFn)(void* box);
static void __cdecl GiveBack(void* box) { if (box) ((GiveBackFn)0x478FD0)(box); }

void BoxesInstall()
{
    bool ok = PatchCall(0x47D114, 0x478FD0, (const void*)&GiveBack);
    for (uintptr_t site : { (uintptr_t)0x40A442, (uintptr_t)0x415261, (uintptr_t)0x41545D, (uintptr_t)0x4156F1,
                            (uintptr_t)0x41622F, (uintptr_t)0x4209CC, (uintptr_t)0x43CF20, (uintptr_t)0x43D630, (uintptr_t)0x479717 })
        ok &= PatchCall(site, 0x4795F0, (const void*)&Search);
    Log("collision boxes: a body without one is allowed for when the game's 576 run out: %s", ok ? "active" : "NOT installed");
}
