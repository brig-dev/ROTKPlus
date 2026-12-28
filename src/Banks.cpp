// Banks.cpp - a level's moves for the heroes whose skeleton has a key of ours
//
// The game keeps a hero's animations in "bnk" resources bound to his skeleton ("rcb") by a key of 16 bytes. Most of them
// are in his own file, but those that belong to a place (ladders, wheels, spears, the finishing blows, the scenes) are in
// each level's file, bound to the key of the game's own hero. ROTKPlus gives a key of its own to the skeletons of Eowyn
// and of the "solo" copies (two players with one hero, Eowyn.cpp): the key's highest byte is 0x5E or 0x60-0x7F, never
// used by the game. The level's banks did not find them: no move, and the hero slid along in his last pose (a player's
// report, 27/12/2026).
//
// Here a bank being loaded is also given to every loaded skeleton of ours made from the one it is for. An animation holds
// the list of who is playing it (+0x20), so each skeleton gets a copy of its own. A copy lives as long as the game's bank.
//
// The game's handlers, in its table of resource types (0x567870, rows of {type, load, unload}):
//   bank: load 0x45F240(resource, flag) -> the bank, or null when its skeleton is not there; unload 0x45F390(bank)
//   skeleton: unload 0x45F3D0(skeleton). The skeletons loaded: 0x59A5A0 how many, 0x59A5A8 their addresses
#include "ROTKPlus.h"

#include <malloc.h>
#include <algorithm>
#include <iterator>

struct BankCopy {
    uint8_t* rig;                    // the skeleton of ours it was given to (null: gone)
    uint8_t* data;
    std::vector<uint32_t*> slots;    // the skeleton's places that hold one of its animations
};
struct BankGroup {
    const void* handle;              // what the game was given for its bank, and gives back to unload it
    bool ours;                       // the game had no use for it: the handle is our first copy
    std::vector<BankCopy> copies;
};
struct Buried { uint8_t* data; DWORD at; };

static CRITICAL_SECTION       g_banksLock;
static std::vector<BankGroup> g_banks;
static std::vector<Buried>    g_buried;      // copies no longer used, freed a little later
static int   g_boundBanks, g_boundMoves;     // for the log, since the last line
static volatile DWORD g_loadedAt;            // the last bank loaded (0: told in the log)

static uint32_t D32(const uint8_t* p, size_t at) { return *(const uint32_t*)(p + at); }

static int       RigCount()    { return std::clamp(*(const int*)0x59A5A0, 0, 256); }
static uint8_t*  RigAt(int i)  { return ((uint8_t* const*)0x59A5A8)[i]; }
static bool      RigLoaded(const uint8_t* rig)
{
    for (int i = 0; i < RigCount(); ++i) if (RigAt(i) == rig) return true;
    return false;
}

// a skeleton of ours made from the one with this key
static bool RigOfOurs(const uint8_t* rig, const uint8_t* key)
{
    const uint32_t mark = D32(rig, 8) >> 24;
    if (mark != 0x5E && (mark < 0x60 || mark > 0x7F)) return false;
    return !(D32(key, 0) >> 24) && (D32(rig, 8) & 0xFFFFFF) == D32(key, 0) && !memcmp(rig + 12, key + 4, 12);
}

static void Bury(uint8_t* data) { if (data) g_buried.push_back({ data, GetTickCount() }); }
static void FreeBuried()
{
    const DWORD now = GetTickCount();
    for (size_t i = 0; i < g_buried.size();)
        if (now - g_buried[i].at > 10000) {
            _aligned_free(g_buried[i].data);
            g_buried.erase(g_buried.begin() + (ptrdiff_t)i);
        } else ++i;
}

// the bank's animations put in the skeleton's places of the same name (16 bytes), as 0x45C1B0 does; a place already
// taken (by the hero's own file) is left as it is
static int Attach(BankCopy& c)
{
    int moves = 0;
    const int count = (int)D32(c.data, 0x20), names = (int)D32(c.rig, 0x3C);
    uint8_t* const* anims = *(uint8_t* const* const*)(c.data + 0x24);
    const uint8_t* table = *(const uint8_t* const*)(c.rig + 0x40);
    for (int i = 0; i < count; ++i) {
        uint8_t* a = anims[i];
        memset(a + 0x20, 0, 16);
        bool used = false;
        for (int k = 0; k < names; ++k) {
            const uint8_t* row = table + k * 0x14;
            if (memcmp(row, a + 0x0C, 16)) continue;
            uint32_t* slot = (uint32_t*)(c.rig + D32(row, 0x10) + 8);
            if (*slot) continue;
            *slot = (uint32_t)(uintptr_t)(a + 0x20);
            c.slots.push_back(slot);
            used = true;
        }
        moves += used;
    }
    return moves;
}

static void Detach(BankCopy& c)
{
    const uint32_t from = (uint32_t)(uintptr_t)c.data, to = from + (uint32_t)_aligned_msize(c.data, 16, 0);
    if (c.rig && RigLoaded(c.rig))
        for (uint32_t* slot : c.slots) if (*slot >= from && *slot < to) *slot = 0;   // (another bank's since: not ours to clear)
    c.slots.clear();
    c.rig = nullptr;
}

typedef void*(__cdecl* BankLoadFn)(uint8_t* res, uint8_t* flag);
typedef void(__cdecl* UnloadFn)(void* data);

static void* __cdecl BankLoad(uint8_t* res, uint8_t* flag)
{
    EnterCriticalSection(&g_banksLock);
    FreeBuried();
    BankGroup g{ nullptr, false, {} };
    const uint8_t* raw = *(const uint8_t* const*)res;
    const uint32_t size = D32(res, 0x24);
    if (raw && size > 0x28 && D32(raw, 4) == 6)
        for (int i = 0; i < RigCount(); ++i) {
            if (!RigOfOurs(RigAt(i), raw + 8)) continue;
            // copied before the game sees it: its offsets are made addresses in place
            uint8_t* data = (uint8_t*)_aligned_malloc(size, 16);
            if (!data) break;
            memcpy(data, raw, size);
            g.copies.push_back({ RigAt(i), data, {} });
        }
    LeaveCriticalSection(&g_banksLock);

    void* bank = ((BankLoadFn)0x45F240)(res, flag);
    g_loadedAt = GetTickCount() | 1;
    if (g.copies.empty()) return bank;

    EnterCriticalSection(&g_banksLock);
    int moves = 0;
    for (size_t i = 0; i < g.copies.size();) {
        BankCopy& c = g.copies[i];
        ((int(__cdecl*)(void*))0x45F890)(c.data);   // (offsets into addresses)
        const int n = Attach(c);
        moves += n;
        if (n) { ++i; continue; }
        _aligned_free(c.data);                      // nothing new in it for this skeleton
        g.copies.erase(g.copies.begin() + (ptrdiff_t)i);
    }
    if (!g.copies.empty()) {
        g_boundBanks += (int)g.copies.size();
        g_boundMoves += moves;
        g.ours = bank == nullptr;
        if (g.ours) bank = g.copies[0].data;
        g.handle = bank;
        for (size_t i = 0; i < g_banks.size();)     // (one left there by a bank never given back)
            if (g_banks[i].handle == bank) {
                for (BankCopy& c : g_banks[i].copies) Bury(c.data);
                g_banks.erase(g_banks.begin() + (ptrdiff_t)i);
            } else ++i;
        g_banks.push_back(std::move(g));
    }
    LeaveCriticalSection(&g_banksLock);
    return bank;
}

static void __cdecl BankUnload(void* bank)
{
    bool ours = false;
    EnterCriticalSection(&g_banksLock);
    for (size_t i = 0; bank && i < g_banks.size(); ++i) {
        if (g_banks[i].handle != bank) continue;
        ours = g_banks[i].ours;
        for (BankCopy& c : g_banks[i].copies) { Detach(c); Bury(c.data); }
        g_banks.erase(g_banks.begin() + (ptrdiff_t)i);
        break;
    }
    FreeBuried();
    LeaveCriticalSection(&g_banksLock);
    if (!ours) ((UnloadFn)0x45F390)(bank);
}

static void __cdecl RigUnload(void* rig)
{
    EnterCriticalSection(&g_banksLock);
    for (BankGroup& g : g_banks)
        for (BankCopy& c : g.copies) if (c.rig == rig) { c.rig = nullptr; c.slots.clear(); }
    LeaveCriticalSection(&g_banksLock);
    ((UnloadFn)0x45F3D0)(rig);
}

// once a frame: when a level's banks are in, one line in the log with the moves each hero's skeleton has (a hero with
// fewer than another of his looks would slide where the level needs the missing ones)
void BanksFrame()
{
    if (!g_loadedAt || GetTickCount() - g_loadedAt < 2000) return;
    static const uint32_t kHeroes[] = { 0x1FD11, 0x22094, 0x14CAF, 0x151AF, 0x14B7B, 0x15A96, 0x15F78, 0x16B55, 0x16AAE,
                                        0x2F711, 0x33F7B, 0x44896 };   // Aragorn ... Faramir; Char_ArC, Char_SaC, Char_FrD
    std::string line;
    int banks = 0, moves = 0;
    EnterCriticalSection(&g_banksLock);
    g_loadedAt = 0;
    std::swap(banks, g_boundBanks);
    std::swap(moves, g_boundMoves);
    Guard([&] {
        for (int i = 0; i < RigCount(); ++i) {
            const uint8_t* rig = RigAt(i);
            const uint32_t key = D32(rig, 8);
            if (std::find(std::begin(kHeroes), std::end(kHeroes), key & 0xFFFFFF) == std::end(kHeroes)) continue;
            const int names = (int)D32(rig, 0x3C);
            int have = 0;
            for (int k = 0; k < names; ++k) have += D32(rig, D32(*(const uint8_t* const*)(rig + 0x40) + k * 0x14, 0x10) + 8) != 0;
            char text[48];
            sprintf_s(text, "%s%X %d of %d", line.empty() ? "" : ", ", (unsigned)key, have, names);
            line += text;
        }
    });
    LeaveCriticalSection(&g_banksLock);
    if (!line.empty()) Log("moves: %s; %d from %d of the level's banks given to skeletons of ours", line.c_str(), moves, banks);
}

void BanksInstall()
{
    static bool done;
    if (done) return;
    done = true;
    InitializeCriticalSection(&g_banksLock);
    // all three or none: a bank of ours must never reach the game's own unload
    const bool as = *(const uint32_t*)0x5678EC == 0x45F240 && *(const uint32_t*)0x5678F0 == 0x45F390 && *(const uint32_t*)0x5678E4 == 0x45F3D0;
    const bool ok = as && PatchDword(0x5678F0, 0x45F390, (uint32_t)(uintptr_t)&BankUnload) &&
                    PatchDword(0x5678E4, 0x45F3D0, (uint32_t)(uintptr_t)&RigUnload) &&
                    PatchDword(0x5678EC, 0x45F240, (uint32_t)(uintptr_t)&BankLoad);
    Log("level moves (ladders, wheels, spears) for Eowyn and for two players with one hero: %s", ok ? "active" : "NOT installed");
}
