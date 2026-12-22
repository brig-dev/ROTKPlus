// Nightmare.cpp - the enemies' fighting, studied for a harder mode ([Diag] EnemyDefs=1)
// Language: C++17, MSVC or mingw-w64 g++, Win32.
//
// What is known of how a melee enemy decides (the update of its type, 0x41A150 for the orcs' types):
//  - 0x41D6D0 every frame: 0x41A690 gathers what it sees, 0x41D090 chooses the next state, 0x41B390 enters it;
//  - its sheet: +0x86C -> a record of 0x88 bytes of the table at *0x8E524C (count *0x8E5248), found by 0x50D110 from a
//    four-letter code given by its type ("OSWa" for the orc soldier 3), loaded from the game's data (0x50CD80, keys);
//    +0x24 distance at which it engages, +0x28, +0x30, +0x38, +0x3C distances of its choices, +0x50 the seconds between
//    two attacks on a player and +0x54 on someone else (0x41BB90: allowed when +0x8FC, the time since its last attack,
//    is past it), +0x58 copied to +0x808, +0x2C to +0x904;
//  - its manner: the byte +0x90A (set by its type at its making, 0x41AE..: 5 for type 3, 8 for the shields...) picks a
//    row of 0x38 bytes of the tables at 0x55DD78: lists of { state, chance in percent, up to distance } (0x4025D0 draws
//    one, 0x41B7B0 too, avoiding repeats);
//  - the places around its target: 0x40DCE0 / 0x40DF10 on the target's ring (+0xAC), so few attack at once.
// This file writes those sheets to the log, once per level, to see their values.
#include "ROTKPlus.h"
#include <stdio.h>
#include <string.h>

static bool g_defsLog;
static int  g_wait = 100;     // [General] EnemyWait: the enemies' wait between two attacks, percent of the game's
static int  g_hits, g_hitDamage; // hits on the players since the last line (for the tests)
static DWORD g_hitsSince;
static int  g_aggro;          // [General] EnemyAggro: units around a player in which the enemies pick a player (0 = off)
static int  g_damage = 100;   // the enemies' hits on the players, percent
static int  g_degree;         // the nightmare chosen (0 off, 1 Brutal, 2 Infernal)
static int  g_room;           // points of room for attackers added to each player (AttackRoom, below)
static int  g_engage = 100;   // the distance at which the enemies engage (their sheets' +0x24), percent of the game's
static int  g_iniWait = 100, g_iniAggro;   // [General] EnemyWait / EnemyAggro, for tests, when the nightmare is off
extern uint32_t g_players[8]; // Coop.cpp

void NightmareInstall()
{
    g_defsLog = IniInt("Diag", "EnemyDefs", 0) != 0;
    g_wait = IniInt("General", "EnemyWait", 100);
    g_aggro = g_iniAggro = IniInt("General", "EnemyAggro", 0);
    if (g_aggro) Log("nightmare: the enemies within %d units of a player go for the players ([General] EnemyAggro)", g_aggro);
    if (g_wait < 5) g_wait = 5;
    if (g_wait > 400) g_wait = 400;
    g_iniWait = g_wait;
    // the enemies' hits through ROTK Fix's filter of the hits (run before its own difficulty), when ROTK Fix is there
    if (HMODULE fix = GetModuleHandleA("ROTKFix.dll")) {
        typedef int(__cdecl* Filter)(void*, int*, void*);
        typedef void(__cdecl* RegisterFn)(Filter);
        if (RegisterFn reg = (RegisterFn)(void*)GetProcAddress(fix, "RF_RegisterHitFilter")) {
            reg([](void* who, int* amount, void* by) -> int {
                if (g_damage != 100 && who && by && amount && *amount > 0)
                    Guard([&] {
                        if (*(const short*)((const uint8_t*)who + 0x7A) == 99 && *(const short*)((const uint8_t*)by + 0x7A) != 99)
                        {
                            const int was = *amount;
                            *amount = (*amount * g_damage + 50) / 100;
                            static int told;
                            if (told++ < 5) Log("nightmare: a hit on a player %d -> %d", was, *amount);
                        }
                    });
                if (who && by && amount && *amount > 0)   // one against all: the lone player's blows (Pvp.cpp)
                    Guard([&] { PvpScaleHit((const uint8_t*)who, amount, (const uint8_t*)by); });
                return 1;
            });
            Log("nightmare: the enemies' hits on the players go through ROTK Fix's filter");
        } else Log("nightmare: ROTK Fix has no filter of the hits: the nightmare's harder hits are left out");
    }
    if (g_defsLog) Log("nightmare: the enemies' sheets written at each level ([Diag] EnemyDefs=1)");
    if (g_wait != 100) Log("nightmare: the enemies wait %d%% of the game's time between two attacks ([General] EnemyWait)", g_wait);
}

void NightmareHit(int damage) { ++g_hits; g_hitDamage += damage; }

// the Multiplayer page and Who is playing? (Players.cpp), at the start of a game: the nightmare's degree. Each one
// makes the enemies wait less between two attacks on a player (their sheets' +0x50), sends those near a player after the
// players instead of the allies, and makes their hits harder. Since 18/11/2026 the first degree is the old third
// (Merciless) and the two above it keep its hits (x2): they are harder by the enemies' eagerness alone, with almost no
// wait between two attacks, the players sought from farther and engaged from farther. Since the evening of 18/11/2026
// two degrees only, the two harder ones (Merciless left out): each player's room for attackers (AttackRoom) is the
// other half of them, the six places of the game's being reached at the second
void NightmareConfigure(int degree)
{
    static const int kWait[3] = { 100, 12, 5 }, kAggro[3] = { 0, 24, 32 }, kDamage[3] = { 100, 200, 200 },
                     kEngage[3] = { 100, 130, 160 }, kRoom[3] = { 0, 3, 6 };
    g_degree = degree < 0 ? 0 : degree > 2 ? 2 : degree;
    g_wait = g_degree ? kWait[g_degree] : g_iniWait;
    g_aggro = g_degree ? kAggro[g_degree] : g_iniAggro;
    g_damage = kDamage[g_degree];
    g_engage = kEngage[g_degree];
    g_room = kRoom[g_degree];
    Log("nightmare: degree %d: the enemies wait %d%% between attacks, go for the players within %d, engage at %d%% of "
        "their distance, hit at %d%%, %d more room for attackers", g_degree, g_wait, g_aggro, g_engage, g_damage, g_room);
}

// the sheets' waits (+0x50 on a player, +0x54 on someone else) and their distance of engaging (+0x24) from their own
// values, kept the first time each record is seen (the table may be read again: never scaled twice)
static void ApplyWait()
{
    struct Kept { uint32_t at, code; float w[2], engage; };
    static Kept kept[256]; static int nKept;
    int changed = 0;
    Guard([&] {
        const int n = *(const int*)0x8E5248;
        uint8_t* t = *(uint8_t* const*)0x8E524C;
        for (int i = 0; i < n && i < 256 && t; ++i) {
            uint8_t* r = t + i * 0x88;
            const uint32_t at = (uint32_t)(uintptr_t)r, code = *(const uint32_t*)r;
            int k = 0;
            while (k < nKept && !(kept[k].at == at && kept[k].code == code)) ++k;
            if (k == nKept) {
                if (nKept == 256) continue;
                kept[k] = Kept{ at, code, { *(const float*)(r + 0x50), *(const float*)(r + 0x54) }, *(const float*)(r + 0x24) };
                ++nKept;
            }
            for (int j = 0; j < 2; ++j) {
                const float want = kept[k].w[j] * g_wait / 100.0f;
                if (*(float*)(r + 0x50 + 4 * j) != want) { *(float*)(r + 0x50 + 4 * j) = want; ++changed; }
            }
            // (only a sensible distance: a record whose +0x24 is not one is left as it is)
            const float engage = kept[k].engage * g_engage / 100.0f;
            if (kept[k].engage > 0.0f && kept[k].engage < 1000.0f && *(float*)(r + 0x24) != engage) {
                *(float*)(r + 0x24) = engage;
                ++changed;
            }
        }
    });
    if (changed) Log("nightmare: %d values of the sheets set (waits %d%%, engaging %d%% of the game's)", changed, g_wait, g_engage);
}

// [General] EnemyAggro: every half second each enemy (not on the players' side: bit 0 of +0x5E8; with a sheet, +0x86C)
// within that distance of a player and not already after one is given the nearest player as its preferred target, as
// the game does (0x419BC0 and 0x41D090 read +0x80C, valid while +0x810 is the target's +0x70): it goes for him at its
// next look instead of an ally or of standing about
static void Aggro()
{
    static DWORD at;
    const DWORD now = GetTickCount();
    if (!g_aggro || now - at < 500) return;
    at = now;
    int given = 0;
    Guard([&] {
        int guard = 0;
        for (uint8_t* e = *(uint8_t**)0x579188; e && ++guard < 20000; e = *(uint8_t**)(e + 0x60)) {
            if (*(const short*)(e + 0x7A) == 99 || (*(const uint32_t*)(e + 0x5E8) & 1) || *(const int*)(e + 0x90) <= 0) continue;
            if (!*(const uint32_t*)(e + 0x86C)) continue;
            const uint32_t t = *(const uint32_t*)(e + 0xD4);
            bool onPlayer = false;
            for (int i = 0; i < 4; ++i) if (t && t == g_players[i]) onPlayer = true;
            if (onPlayer) continue;
            const float* p = (const float*)(e + 0x30);
            uint8_t* best = nullptr; float bd = (float)g_aggro * g_aggro;
            for (int i = 0; i < 4; ++i) {
                uint8_t* c = (uint8_t*)(uintptr_t)g_players[i];
                if (!c || c[0x810] || *(const int*)(c + 0x90) <= 0) continue;
                const float* q = (const float*)(c + 0x30);
                const float d = (q[0] - p[0]) * (q[0] - p[0]) + (q[2] - p[2]) * (q[2] - p[2]);
                if (d < bd) { bd = d; best = c; }
            }
            if (!best) continue;
            *(uint32_t*)(e + 0x80C) = (uint32_t)(uintptr_t)best;
            *(uint32_t*)(e + 0x810) = *(const uint32_t*)(best + 0x70);
            ++given;
        }
    });
    static int told;
    if (given && g_defsLog && told++ < 20) Log("nightmare: %d enemies sent after the players", given);
}

// tests of the co-op camera: [Debug] DownPlayer=<seconds> knocks player 3 down that long after the start of a level
// (its life to 0), [Debug] CamTrace=1 writes every 2 s the camera (0x5C04B0 eye, 0x5C04C0 target) and the players
static void CamTests(bool start)
{
    static DWORD t0; static bool downDone;
    static const int down = IniInt("Debug", "DownPlayer", 0), trace = IniInt("Debug", "CamTrace", 0);
    if (start) { t0 = GetTickCount(); downDone = false; return; }
    const DWORD now = GetTickCount();
    // a negative value: that many seconds after the level's second move of players 1 and 2 (a wave of the Palantir)
    DWORD moveAt = 0;
    const int moves = CoopLastLevelMove(&moveAt);
    const bool dueAfterMove = down < 0 && moves >= 2 && moveAt && now - moveAt > (DWORD)(-down) * 1000u;
    if (((down > 0 && now - t0 > (DWORD)down * 1000u) || dueAfterMove) && !downDone) {
        downDone = true;
        Guard([&] { if (uint8_t* c = (uint8_t*)(uintptr_t)g_players[2]) { *(int*)(c + 0x90) = 0; Log("debug: player 3 knocked down ([Debug] DownPlayer)"); } });
    }
    // [Debug] KnockEvery=<seconds> and KnockWho=<players as digits, e.g. 2 or 134>: those players knocked down in turn
    // (their life to 0), one every that many seconds from 20 s into the level: the rules of a versus game tested
    // without anyone fighting
    {
        static const int every = IniInt("Debug", "KnockEvery", 0);
        static char who[8];
        static bool read;
        if (!read) { read = true; IniText("Debug", "KnockWho", who, sizeof who); }
        static DWORD last; static int turn;
        if (every > 0 && who[0] && now - t0 > 20000 && now - last > (DWORD)every * 1000u) {
            last = now;
            const int n = (int)strlen(who);
            for (int tries = 0; tries < n; ++tries) {
                const int k = who[turn++ % n] - '1';
                if (k < 0 || k > 3 || !g_players[k]) continue;
                bool done = false;
                Guard([&] {
                    int* life = (int*)(uintptr_t)(g_players[k] + 0x90);
                    if (*life > 0) { *life = 0; done = true; Log("debug: player %d knocked down ([Debug] KnockWho)", k + 1); }
                });
                if (done) break;
            }
        }
    }
    // the game's camera: +0x80 the level's camera in use (its id), +0x50 the mode (8 = moving from one camera to the
    // next, the old mode in +0x194), +0x88, +0x160 the camera record: every change is written down
    static int lastCam = -2, lastMode = -1, lastSub = -1; static uint32_t lastRec; static int camChanges; static DWORD camAt;
    if (trace) Guard([&] {
        const uint8_t* cam = (const uint8_t*)0x5C04B0;
        const int id = *(const int*)(cam + 0x80), mode = *(const uint16_t*)(cam + 0x50), sub = cam[0x88];
        const uint32_t rec = *(const uint32_t*)(cam + 0x160);
        if (id != lastCam || mode != lastMode || sub != lastSub || rec != lastRec) {
            if (id != lastCam) { ++camChanges; camAt = now; }   // (camAt: [Debug] FarPlayer below)
            Log("cam: camera %d mode %d (before %d) sub %d record %08X, eye %.1f %.1f %.1f", id, mode,
                *(const uint16_t*)(cam + 0x194), sub, rec, *(const float*)cam, *(const float*)(cam + 4), *(const float*)(cam + 8));
            lastCam = id; lastMode = mode; lastSub = sub; lastRec = rec;
        }
    });
    // [Debug] FarPlayer=1: at every change of camera player 3 is held 9 units from player 1 for 6 s (a player far from
    // the others when the level changes camera: the test of CameraSwitchBefore in Coop.cpp)
    static const bool farTest = IniInt("Debug", "FarPlayer", 0) != 0;
    if (farTest && trace && camChanges > 1 && now - camAt < 6000) Guard([&] {
        uint8_t* c3 = (uint8_t*)(uintptr_t)g_players[2]; const uint8_t* c1 = (const uint8_t*)(uintptr_t)g_players[0];
        if (!c3 || !c1) return;
        float q[3]; memcpy(q, c1 + 0x30, 12); q[0] += 9.0f;
        memcpy(c3 + 0x30, q, 12); memcpy(c3 + 0x6E0, q, 12);
    });
    static DWORD at;
    if (!trace || now - at < 2000) return;
    at = now;
    Guard([&] {
        const float* e = (const float*)0x5C04B0; const float* a = (const float*)0x5C04C0;
        char line[400]; int k = sprintf_s(line, "cam: eye %.1f %.1f %.1f target %.1f %.1f %.1f |", e[0], e[1], e[2], a[0], a[1], a[2]);
        for (int i = 0; i < 4; ++i) {
            const uint8_t* c = (const uint8_t*)(uintptr_t)g_players[i];
            if (!c) continue;
            const float* q = (const float*)(c + 0x30);
            k += sprintf_s(line + k, sizeof line - k, " P%d %.1f %.1f %.1f%s life %d", i + 1, q[0], q[1], q[2], c[0x810] ? " (out)" : "", *(const int*)(c + 0x90));
        }
        Log("%s", line);
    });
}

// --- room for attackers around a player (18/11/2026) --------------------------------------------------------------
// Why most enemies near a player do nothing: an enemy takes a player as its target (+0xD4) only if it gets a place
// among the player's attackers (0x419BC0 -> 0x40DBB0 -> 0x40DA00). Each character's sensor block (+0xAC) has a room
// (+0x68, with +0x64 added in the test), what is left of it (+0x6C) and up to 6 attackers (+0x70.., their ids at
// +0x88..); an attacker costs its own block's +4 (0x40DB50 takes it from +0x6C, 0x40D730 gives it back). When the room
// is used up the others stay without a target: in a game at the highest degree, 9 enemies within 10 units of the
// player and 2.5 of them after him (log of 14:00). The two higher degrees give each player more room (the 6 places
// stay the game's).
static void AttackRoom()
{
    static DWORD at;
    const DWORD now = GetTickCount();
    if (now - at < 250) return;
    at = now;
    static uint8_t* seen[4];
    static int base[4], added[4];
    Guard([&] {
        for (int i = 0; i < 4; ++i) {
            uint8_t* c = (uint8_t*)(uintptr_t)g_players[i];
            uint8_t* b = c ? *(uint8_t**)(c + 0xAC) : nullptr;
            if (!b) { seen[i] = nullptr; continue; }
            int* room = (int*)(b + 0x68);
            int* left = (int*)(b + 0x6C);
            if (seen[i] != b || *room != base[i] + added[i]) {   // a new block, or the game set its room again
                if (seen[i] != b) {
                    int attackers = 0;
                    char costs[64] = "";
                    size_t len = 0;
                    for (int k = 0; k < 6; ++k) {
                        const uint8_t* a = *(uint8_t* const*)(b + 0x70 + k * 4);
                        const uint8_t* ab = a ? *(const uint8_t* const*)(a + 0xAC) : nullptr;
                        if (!a) continue;
                        ++attackers;
                        len += _snprintf_s(costs + len, sizeof costs - len, _TRUNCATE, " %d", ab ? *(const int*)(ab + 4) : -1);
                    }
                    Log("nightmare: P%d's room for attackers %d (+%d), left %d, own cost %d, %d attackers (costs%s)", i + 1,
                        *room, *(const int*)(b + 0x64), *left, *(const int*)(b + 4), attackers, costs);
                }
                seen[i] = b;
                base[i] = *room;
                added[i] = 0;
            }
            if (added[i] != g_room) {
                const int d = g_room - added[i];
                *room += d;
                *left += d;
                added[i] = g_room;
                static int told;
                if (told++ < 8) Log("nightmare: P%d's room for attackers %d -> %d", i + 1, base[i], *room);
            }
        }
    });
}

void NightmareFrame(bool inLevel)
{
    static bool written, applied;
    if (!inLevel) { written = applied = false; return; }
    if (!applied) CamTests(true);
    CamTests(false);
    if (!applied) { applied = true; ApplyWait(); g_hits = g_hitDamage = 0; g_hitsSince = GetTickCount(); }
    Aggro();
    AttackRoom();
    if (g_defsLog && GetTickCount() - g_hitsSince >= 30000) {
        Log("nightmare: in the last 30 s the players were hit %d times, %d damage", g_hits, g_hitDamage);
        g_hits = g_hitDamage = 0; g_hitsSince = GetTickCount();
    }
    if (!g_defsLog || written) return;
    written = true;
    Guard([&] {
        const int n = *(const int*)0x8E5248;
        const uint8_t* t = *(const uint8_t* const*)0x8E524C;
        Log("nightmare: %d sheets", n);
        for (int i = 0; i < n && i < 200 && t; ++i) {
            const uint8_t* r = t + i * 0x88;
            char code[5]; memcpy(code, r, 4); code[4] = 0;
            for (char& c : code) if (c && (c < 32 || c > 126)) c = '?';
            char line[900]; size_t len = 0;
            for (int k = 1; k < 0x22; ++k) {
                const float f = *(const float*)(r + 4 * k);
                const uint32_t u = *(const uint32_t*)(r + 4 * k);
                if (u == 0) len += _snprintf_s(line + len, sizeof line - len, _TRUNCATE, " 0");
                else if (u < 0x10000) len += _snprintf_s(line + len, sizeof line - len, _TRUNCATE, " #%u", u);
                else len += _snprintf_s(line + len, sizeof line - len, _TRUNCATE, " %.2f", f);
            }
            Log("nightmare: %s%s", code, line);
        }
        for (int row = 0; row < 12; ++row) {   // the manners' tables: pointers and counts at 0x55DD78 + row * 0x38
            const uint32_t* m = (const uint32_t*)(0x55DD78 + row * 0x38);
            char line[600]; size_t len = 0;
            for (int k = 0; k < 7; ++k) {
                const float* lst = (const float*)(uintptr_t)m[2 * k];
                const int cnt = (int)m[2 * k + 1];
                len += _snprintf_s(line + len, sizeof line - len, _TRUNCATE, " [");
                for (int j = 0; j < cnt && j < 8 && lst; ++j)
                    len += _snprintf_s(line + len, sizeof line - len, _TRUNCATE, "%s%d:%u%%<%.1f", j ? " " : "",
                                       *(const int*)&lst[3 * j], *(const uint32_t*)&lst[3 * j + 1], lst[3 * j + 2]);
                len += _snprintf_s(line + len, sizeof line - len, _TRUNCATE, "]");
            }
            Log("nightmare: manner %d:%s", row, line);
        }
    });
}
