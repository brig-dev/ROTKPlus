// Heroes.cpp - heroes past the ninth (9 Éowyn, 10 Sauron): records of their own in each profile, kept in a file of the
// mod next to the game's saves (ROTKPlus_heroes.sav), the game's saves untouched.
// Language: C++17, MSVC or mingw-w64 g++, Win32.
//
// The profiles. In memory four slots of 0x988 bytes from 0x5BC180: -1 (player 2's own, two-player games), 0 (the one
// loaded), 1, 2 (the one in play). In a slot: +0x244 the heroes' records, 0x3C bytes each (statistics 0-14 of the table
// 0x5621A8, kind 2: 2 and up are bits of the moves bought, +0x18 the level as a float, +0x1C the experience); +0x474 a
// record of 8 bytes for each level and hero ((level * 9 + hero) * 8, kind 4), 18 levels: the slot is full to its last
// byte, there is no room for an eleventh hero. Every field is reached through 0x47DF40(base, kind, slot, index, hero):
// it is replaced here, and for heroes 9 and 10 it answers with the mod's records of that slot.
// The saves: one file is a "memory card" of 10 profiles (rotkgame1.sav / rotkgame2.sav, 0x24 bytes of header, then
// 0x98C bytes per profile: a word "used" and the slot's 0x988 bytes), read whole into 0x8E79EC. 0x4BF9F0(who, profile)
// writes slot 0 (or -1: who 1 in a two-player game, 0x562A9C) into the card and the file; 0x4BF940(who, profile)
// reads it into slot 0 (who 0) or -1 (who 1), then slot 0 is copied into 2 (0x47E990, the copy of a slot into another,
// also hooked: the mod's records follow it). A new game zeroes slots 0-2 (0x4805A0) and 0x4821B0 gives every hero its
// first moves (bits 0-7 and 15 of statistic 2); the level is set to 1.0.
//
// Until the game knows heroes 9 and 10 everywhere (the next step: the tables of 9, the menus), Éowyn plays in Faramir's
// place (8): while she is chosen, Faramir's records and hers are swapped in every slot, so the game's level, experience
// and upgrades during the level, the score and the shop are hers; before every save they are swapped back, so the
// card always holds Faramir's and the mod's file hers.
#include "ROTKPlus.h"
#include <stdio.h>
#include <string.h>
#include <string>

static const int kExtra = 2;          // heroes 9 and 10
static const int kLevels = 18;
static const int kSlots = 4;          // -1..2
static const uintptr_t kSlot0 = 0x5BC180;   // slot -1
static const int kSlotSize = 0x988;

struct Extra {
    uint8_t rec[kExtra][0x3C];
    uint8_t lvl[kLevels][kExtra][8];
};
static Extra g_mem[kSlots];           // the slots' records, [slot + 1]
static Extra g_card[2][10];           // the file's: card file 1 or 2, profile 0-9
static uint8_t g_cardUsed[2][10];
static uint8_t g_scratch[0x40];       // an address nobody else uses, for a call the mod does not know
static bool g_loaded, g_on;
static bool g_swapped[2];

bool EowynExtraSwap(int e);   // Eowyn.cpp: extra place e (0 Éowyn, 1 Sauron) played, its hero not: records swapped
bool EowynExtraBoth(int e);   // ... played with its hero: records by the player asked
bool EowynIsExtra(int player, int e);
static const int kPairHero[2] = { 8, 3 };   // the heroes of the game whose place they share (Faramir, Gandalf)

static void Fresh(Extra& e)
{
    memset(&e, 0, sizeof e);
    for (int h = 0; h < kExtra; ++h) {
        *(float*)(e.rec[h] + 0x18) = 1.0f;          // level 1
        *(uint32_t*)(e.rec[h] + 0x08) = 0x80FF;     // the first moves (0x481CE0: 0-7 and 15)
    }
}

static int CardFile() { const int n = *(const int*)0x56C338; return n == 2 ? 1 : 0; }

static std::string FilePath()
{
    std::string dir;
    Guard([&] {
        const char* p = *(const char* const*)0x8DCD0C;   // the card's file (…\rotkgame1.sav)
        if (p && !IsBadStringPtrA(p, MAX_PATH)) {
            dir = p;
            const size_t s = dir.find_last_of("\\/");
            dir = s == std::string::npos ? std::string() : dir.substr(0, s);
        }
    });
    if (dir.empty()) dir = GameDir();
    return dir + "\\ROTKPlus_heroes.sav";
}

static const uint32_t kMagic = 0x53485052;   // "RPHS"
static const uint32_t kVersion = 1;

static void ReadFile()
{
    if (g_loaded) return;
    g_loaded = true;
    for (auto& c : g_card) for (auto& e : c) Fresh(e);
    memset(g_cardUsed, 0, sizeof g_cardUsed);
    const std::string path = FilePath();
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") || !f) { Log("heroes: %s not there yet (made at the first save)", path.c_str()); return; }
    uint32_t head[4] = {};
    bool ok = fread(head, sizeof head, 1, f) == 1 && head[0] == kMagic && head[1] == kVersion && head[2] == sizeof(Extra);
    if (ok) ok = fread(g_cardUsed, sizeof g_cardUsed, 1, f) == 1 && fread(g_card, sizeof g_card, 1, f) == 1;
    fclose(f);
    if (!ok) {
        for (auto& c : g_card) for (auto& e : c) Fresh(e);
        memset(g_cardUsed, 0, sizeof g_cardUsed);
        Log("heroes: %s not readable (another version?): left as it is, the heroes past the ninth start afresh",
            path.c_str());
        return;
    }
    Log("heroes: records of the heroes past the ninth read from %s", path.c_str());
}

static void WriteFile()
{
    const std::string path = FilePath(), tmp = path + ".tmp";
    FILE* f = nullptr;
    if (fopen_s(&f, tmp.c_str(), "wb") || !f) { Log("heroes: %s not writable", tmp.c_str()); return; }
    const uint32_t head[4] = { kMagic, kVersion, (uint32_t)sizeof(Extra), 0 };
    const bool ok = fwrite(head, sizeof head, 1, f) == 1 && fwrite(g_cardUsed, sizeof g_cardUsed, 1, f) == 1 &&
                    fwrite(g_card, sizeof g_card, 1, f) == 1;
    if (fclose(f) != 0 || !ok || !MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        Log("heroes: %s not written", path.c_str());
}

// --- 0x47DF40: the address of a field of a profile ------------------------------------------------------------------
static Extra* ExtraAt(uintptr_t slotBase)
{
    if (slotBase >= kSlot0 && slotBase < kSlot0 + kSlots * kSlotSize && (slotBase - kSlot0) % kSlotSize == 0)
        return &g_mem[(slotBase - kSlot0) / kSlotSize];
    const uintptr_t buf = *(const uintptr_t*)0x8E79EC;   // a profile in the card (the game's list of saves reads it)
    if (buf && slotBase >= buf + 0x28 && slotBase < buf + 0x28 + 10 * 0x98C && (slotBase - buf - 0x28) % 0x98C == 0) {
        ReadFile();
        return &g_card[CardFile()][(slotBase - buf - 0x28) / 0x98C];
    }
    return nullptr;
}

// Faramir and Éowyn in one game: both are hero 8 for the game, so who a record is for comes from the last question
// the game asked about a player's hero (0x47EF60 player 1, 0x47EF80 player 2, or the third or fourth while Coop.cpp
// answers for them): the kill's experience (0x40D110), the level's end (0x480C3D..., Coop.cpp repeats it for the extra
// players) and the shop ask it right before they reach the record. Forgotten at every frame.
static int g_asked;   // player 1-4, 0 none

void HeroesAsked(int player) { g_asked = player; }

static int __cdecl Hero1() ASM_NAME(Hero1);
static int __cdecl Hero1()
{
    g_asked = 1;
    const int h = *(const int*)0x562A84;
    return h < 0 || h > 8 ? -1 : h;
}

static NAKED void Hero1Stub()   // 0x47EF60 keeps every register but eax, as the game's own does
{
    ASM_BEGIN
    ASM(push ecx)
    ASM(push edx)
    ASM(call Hero1)
    ASM(pop  edx)
    ASM(pop  ecx)
    ASM(ret)
    ASM_END
}

// the record a hero of the game's has for the player asked: the extra place's (9, 10) when that player is it
static int AskedHero(uintptr_t s, int hero)
{
    if (!g_asked || s < kSlot0 || s >= kSlot0 + kSlots * kSlotSize) return hero;
    for (int e = 0; e < 2; ++e)
        if (kPairHero[e] == hero && EowynExtraBoth(e) && EowynIsExtra(g_asked, e)) return 9 + e;
    return hero;
}

static uintptr_t __cdecl ProfileField(uintptr_t base, int kind, int slot, int index, int hero)
{
    const uintptr_t s = base + slot * kSlotSize;
    if ((hero == 8 || hero == 3) && (kind == 2 || kind == 4)) hero = AskedHero(s, hero);
    switch (kind) {
    case 0: return s;
    case 1: return s + 4;
    case 2:
        if (hero >= 9 && hero < 9 + kExtra) {
            Extra* e = ExtraAt(s);
            return e ? (uintptr_t)e->rec[hero - 9] : (uintptr_t)g_scratch;
        }
        return s + 0x244 + hero * 0x3C;
    case 3: return s + 0x460 + index;
    case 4:
        if (hero >= 9 && hero < 9 + kExtra) {
            Extra* e = ExtraAt(s);
            return e && index >= 0 && index < kLevels ? (uintptr_t)e->lvl[index][hero - 9] : (uintptr_t)g_scratch;
        }
        return s + 0x474 + (index * 9 + hero) * 8;
    }
    return 0;
}

// --- Éowyn in Faramir's place: the swap -----------------------------------------------------------------------------
static void Exchange(int k, int e)
{
    const int hero = kPairHero[e];
    uint8_t* s = (uint8_t*)(kSlot0 + k * kSlotSize);
    uint8_t t[0x3C];
    uint8_t* his = s + 0x244 + hero * 0x3C;
    memcpy(t, his, 0x3C); memcpy(his, g_mem[k].rec[e], 0x3C); memcpy(g_mem[k].rec[e], t, 0x3C);
    for (int l = 0; l < kLevels; ++l) {
        uint8_t* r = s + 0x474 + (l * 9 + hero) * 8;
        memcpy(t, r, 8); memcpy(r, g_mem[k].lvl[l][e], 8); memcpy(g_mem[k].lvl[l][e], t, 8);
    }
}

static const char* const kExtraName[2] = { "Eowyn", "Sauron" };

static void Swap(int e, bool on, const char* why)
{
    if (on == g_swapped[e]) return;
    for (int k = 0; k < kSlots; ++k) Exchange(k, e);
    g_swapped[e] = on;
    const uint8_t* rec = on ? (const uint8_t*)(kSlot0 + 3 * kSlotSize + 0x244 + kPairHero[e] * 0x3C) : g_mem[3].rec[e];
    Log("heroes: %s's records %s the place of hero %d (%s): level %.0f, experience %.0f", kExtraName[e], on ? "in" : "out of",
        kPairHero[e], why, *(const float*)(rec + 0x18), *(const float*)(rec + 0x1C));
}

static void SwapAll(bool on, const char* why, const bool* to = nullptr)
{
    for (int e = 0; e < 2; ++e) Swap(e, to ? to[e] : on, why);
}

// the level shown for a place (8 Faramir, 9 Éowyn, 3 Gandalf, 10 Sauron, the others the game's) where 0x47F040 reads
// it: slot 0, or -1 in player 2's turn of a two-player game
int HeroesLevelOf(int place)
{
    const int k = (*(const uint8_t*)0x562A9C && *(const int*)0x562AA0 == 1) ? 0 : 1;
    const int hero = place == 9 ? 8 : place == 10 ? 3 : place;
    if (hero < 0 || hero > 8) return 1;
    const uint8_t* his = (const uint8_t*)(kSlot0 + k * kSlotSize + 0x244 + hero * 0x3C);
    const uint8_t* rec = his;
    for (int e = 0; e < 2; ++e)
        if (kPairHero[e] == hero) rec = ((place >= 9) != g_swapped[e]) ? g_mem[k].rec[e] : his;
    const float lv = *(const float*)(rec + 0x18);
    return lv >= 1.0f && lv < 1000.0f ? (int)(lv + 0.5f) : 1;
}

int HeroesLevel(bool eowyn) { return HeroesLevelOf(eowyn ? 9 : 8); }

void HeroesFrame()
{
    g_asked = 0;
    if (!g_on) return;
    for (int e = 0; e < 2; ++e) {
        Swap(e, EowynExtraSwap(e), "the choice");
        static bool both[2];
        if (both[e] != EowynExtraBoth(e)) {
            both[e] = !both[e];
            if (both[e]) Log("heroes: %s and hero %d in one game: the records by player (the game's questions about a hero)",
                             kExtraName[e], kPairHero[e]);
        }
    }
}

// --- the copy of a slot into another (0x47E990), the saves, a new game ----------------------------------------------
static void SlotCopyOrig() ASM_NAME(SlotCopyOrig);
static NAKED void SlotCopyOrig()   // 0x47E990: mov eax,[esp+8]; mov edx,[esp+4]
{
    ASM_BEGIN
    ASM(mov  eax, dword ptr [esp + 8])
    ASM(mov  edx, dword ptr [esp + 4])
    ASM(push 0x47E998)
    ASM(ret)
    ASM_END
}

static void __cdecl SlotCopy(int to, int from)
{
    if (to >= -1 && to <= 2 && from >= -1 && from <= 2) g_mem[to + 1] = g_mem[from + 1];
    ((void(__cdecl*)(int, int))(void*)SlotCopyOrig)(to, from);
}

static int SlotOf(int who) { return who == 1 && *(const uint8_t*)0x562A9C ? -1 : 0; }

static int __cdecl SaveProfile(int who, int profile)
{
    const bool was[2] = { g_swapped[0], g_swapped[1] };
    SwapAll(false, "a save");
    const int slot = SlotOf(who);   // (read before the call, as the game reads it)
    const int r = ((int(__cdecl*)(int, int))0x4BF9F0)(who, profile);
    if (profile >= 0 && profile < 10) {
        ReadFile();
        const int c = CardFile();
        g_card[c][profile] = g_mem[slot + 1];
        g_cardUsed[c][profile] = 1;
        WriteFile();
        Log("heroes: saved with profile %d of card %d (slot %d): Eowyn level %.0f, experience %.0f, Sauron level %.0f, experience %.0f%s",
            profile, c + 1, slot, *(const float*)(g_mem[slot + 1].rec[0] + 0x18), *(const float*)(g_mem[slot + 1].rec[0] + 0x1C),
            *(const float*)(g_mem[slot + 1].rec[1] + 0x18), *(const float*)(g_mem[slot + 1].rec[1] + 0x1C),
            r ? " (the game says the save failed)" : "");
    }
    SwapAll(false, "after the save", was);
    return r;
}

static int __cdecl LoadProfile(int who, int profile)
{
    SwapAll(false, "a load");
    const int r = ((int(__cdecl*)(int, int))0x4BF940)(who, profile);
    if (r == 0 && profile >= 0 && profile < 10) {
        ReadFile();
        const int c = CardFile(), slot = who == 1 ? -1 : 0;
        if (g_cardUsed[c][profile]) g_mem[slot + 1] = g_card[c][profile];
        else Fresh(g_mem[slot + 1]);
        g_mem[2 + 1] = g_mem[0 + 1];   // (the game copied slot 0 into 2 inside the call)
        Log("heroes: profile %d of card %d loaded (slot %d): Eowyn %s, level %.0f, experience %.0f", profile, c + 1, slot,
            g_cardUsed[c][profile] ? "from the file" : "new", *(const float*)(g_mem[slot + 1].rec[0] + 0x18),
            *(const float*)(g_mem[slot + 1].rec[0] + 0x1C));
    }
    return r;
}

static int __cdecl NewGame()
{
    g_swapped[0] = g_swapped[1] = false;   // (slots 0-2 were zeroed: nothing of the heroes' to give back)
    const int r = ((int(__cdecl*)())0x4821B0)();
    for (int k = 1; k < kSlots; ++k) Fresh(g_mem[k]);
    Log("heroes: a new game: the heroes past the ninth start at level 1");
    return r;
}

// player 2 on a profile of his own (0x562A9C): at a level's start 0x47F990 copies his hero's record from slot -1 into
// slot 2 (where the level keeps it), at its end 0x47F9D0 copies it back and slot 0's into slot 2 again. With Faramir
// and Éowyn both, hero 8's record in slot 2 is player 1's: when player 2 is Éowyn her record goes in and out of the
// mod's (hero 9) instead, the game's copy left out (it would put player 2's Faramir over player 1's)
static int P2Extra()   // the extra place (0, 1) player 2 is, next to its hero played by another, -1 none
{
    if (!*(const uint8_t*)0x562A9C) return -1;
    const int hero = *(const int*)0x562A88;
    for (int e = 0; e < 2; ++e)
        if (kPairHero[e] == hero && EowynExtraBoth(e) && EowynIsExtra(2, e)) return e;
    return -1;
}

static void __cdecl P2In()
{
    const int e = P2Extra();
    if (e >= 0) {
        memcpy(g_mem[3].rec[e], g_mem[0].rec[e], 0x3C);
        Log("heroes: player 2's own %s into the level: level %.0f, experience %.0f", kExtraName[e], *(const float*)(g_mem[3].rec[e] + 0x18),
            *(const float*)(g_mem[3].rec[e] + 0x1C));
        return;
    }
    ((void(__cdecl*)())0x47F990)();
}

static void __cdecl P2Out()
{
    const int e = P2Extra();
    if (e >= 0) {
        memcpy(g_mem[0].rec[e], g_mem[3].rec[e], 0x3C);
        memcpy(g_mem[3].rec[e], g_mem[1].rec[e], 0x3C);
        Log("heroes: player 2's own %s back to his profile: level %.0f, experience %.0f", kExtraName[e], *(const float*)(g_mem[0].rec[e] + 0x18),
            *(const float*)(g_mem[0].rec[e] + 0x1C));
        return;
    }
    ((void(__cdecl*)())0x47F9D0)();
}

void HeroesInstall()
{
    for (Extra& e : g_mem) Fresh(e);
    static const uint8_t field[] = { 0x8B, 0x44, 0x24, 0x08, 0x83, 0xF8, 0x04, 0x0F };
    static const uint8_t copy[] = { 0x8B, 0x44, 0x24, 0x08, 0x8B, 0x54, 0x24, 0x04, 0x69, 0xC0, 0x88, 0x09 };
    const auto callTo = [](uintptr_t at, uintptr_t to) {
        const uintptr_t cur = at + 5 + *(const int32_t*)(at + 1);
        return *(const uint8_t*)at == 0xE8 && cur == to;
    };
    // everything checked first: one place changed by somebody else and nothing is done
    if (memcmp((const void*)0x47DF40, field, sizeof field) || memcmp((const void*)0x47E990, copy, sizeof copy) ||
        !callTo(0x4C3134, 0x4BF9F0) || !callTo(0x4C26AA, 0x4BF940) || !callTo(0x4C2704, 0x4BF940) ||
        !callTo(0x480600, 0x4821B0) ||
        !callTo(0x4808D2, 0x47F990) || !callTo(0x481323, 0x47F990) || !callTo(0x4F41C3, 0x47F9D0)) {
        Log("heroes: the game's profile code is not as expected: no records for the heroes past the ninth");
        return;
    }
    bool ok = PatchJmp(0x47DF40, field, 5, (const void*)ProfileField);
    ok = ok && PatchJmp(0x47E990, copy, 5, (const void*)SlotCopy);
    ok = ok && PatchCall(0x4C3134, 0x4BF9F0, (const void*)SaveProfile);
    ok = ok && PatchCall(0x4C26AA, 0x4BF940, (const void*)LoadProfile);
    ok = ok && PatchCall(0x4C2704, 0x4BF940, (const void*)LoadProfile);
    ok = ok && PatchCall(0x480600, 0x4821B0, (const void*)NewGame);
    static const uint8_t hero1[] = { 0xA1, 0x84, 0x2A, 0x56, 0x00 };   // mov eax,[562A84h]
    ok = ok && PatchJmp(0x47EF60, hero1, sizeof hero1, (const void*)Hero1Stub);
    ok = ok && PatchCall(0x4808D2, 0x47F990, (const void*)P2In) && PatchCall(0x481323, 0x47F990, (const void*)P2In);
    ok = ok && PatchCall(0x4F41C3, 0x47F9D0, (const void*)P2Out);
    g_on = ok;
    Log("heroes: records of their own for the heroes past the ninth (Eowyn 9, Sauron 10)%s", ok ? "" : ": NOT all hooks in");
}
