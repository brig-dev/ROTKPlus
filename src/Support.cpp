// Support.cpp - small hooks the other modules depend on: hero choice in the selection screen, script calls, ending
// a level on demand
// Language: C++17, MSVC or mingw-w64 g++, Win32.
#include "ROTKPlus.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <string>

void ScreensFrame();   // Screens.cpp

static int Mode() { return *(const int*)0x562AC0; }
static bool InLevel() { return Mode() == 0; }   // 0 = playing (1 is the hero selection screen)

// --- 0x47DF00 / 0x47DF20: hero choice of player 1 / player 2 (selection screen) ---------------------------------
// The selection screen is driven by the screen's script, which calls these two functions. Screens.cpp decides when a
// choice belongs to the third or fourth player instead (CharSelOnChoice).
static void __cdecl SetChoice1(int h)
{
    Log("selection: hero choice of player 1 = %d (mode %d)", h, Mode());
    EowynChoice(CharSelTurnPlayer(1), h);
    if (CharSelOnChoice(1, h)) return;
    if (h > -1 && h < 9) *(int*)0x562A84 = h;
}

static void __cdecl SetChoice2(int h)
{
    Log("selection: hero choice of player 2 = %d (mode %d)", h, Mode());
    EowynChoice(CharSelTurnPlayer(2), h);
    if (CharSelOnChoice(2, h)) return;
    if (h > -1 && h < 9) *(int*)0x562A88 = h;
}

// --- 0x48ED90: calls made by the screens' scripts ----------------------------------------------------------------
// 0x48ED90(type, x, code, args, result, ...) dispatches script calls. Outside the main per-frame update this is the
// only regular place where the selection screen runs, so the deferred actions of Screens.cpp (ScreensFrame) are also
// given a chance after every script call.
static NAKED void ScriptCallOrig()   // mov edx,[esp+4]; sub esp,24h
{
    ASM_BEGIN
    ASM(mov  edx, dword ptr [esp + 4])
    ASM(sub  esp, 0x24)
    ASM(push 0x48ED97)
    ASM(ret)
    ASM_END
}

// [Diag] ScriptRing=1 (08/11/2026, the Top of the Wall's count of the orcs on the wall): the last 400 script calls, with
// their arguments as they are (hex) and the result, written to the log at the end of every level (SupportDumpScriptRing)
struct RingCall { DWORD at; int type, x; uint32_t code, a[3], res; };
static RingCall g_ring[400];
static int      g_ringN, g_ringAt;
static bool     g_ringOn;

void SupportDumpScriptRing(const char* level)
{
    if (!g_ringOn || !g_ringN) return;
    Log("script ring: the last %d script calls of %s (type/code, x, three arguments, result; hex and as floats)", g_ringN, level);
    const int first = g_ringN < 400 ? 0 : g_ringAt;
    for (int i = 0; i < g_ringN; ++i) {
        const RingCall& c = g_ring[(first + i) % 400];
        float f[4];
        memcpy(f, c.a, 12); memcpy(f + 3, &c.res, 4);
        Log("script ring: %u %X/%08X x%X  %08X %08X %08X -> %08X  (%g %g %g -> %g)", (unsigned)c.at, c.type, c.code, c.x,
            c.a[0], c.a[1], c.a[2], c.res, f[0], f[1], f[2], f[3]);
    }
    g_ringN = g_ringAt = 0;
}

// [Diag] MenuScript=1 (13/11/2026, what the character select's script asks when a hero is chosen): in the character
// select, every script call written once, and again whenever its result changes for the same first argument
static void MenuScriptLog(int type, int x, uint32_t code, const float* args, const float* res)
{
    static const int on = IniInt("Diag", "MenuScript", 0);
    if (!on || *(const int*)0x562AC0 != 1) return;
    if (on == 2) {   // 2: all of them for a second and a half after each action (at most 600 lines)
        static int lines;
        if (lines >= 600 || GetTickCount() - EowynLastAction() > 1500) return;
        ++lines;
        Guard([&] {
            uint32_t a[3] = { 0, 0, 0 }, r = 0;
            if (args) memcpy(a, args, 12);
            if (res) memcpy(&r, res, 4);
            float f[4];
            memcpy(f, a, 12); memcpy(f + 3, &r, 4);
            Log("menu script: %X/%08X x%X  %08X %08X %08X -> %08X  (%g %g %g -> %g)", type, code, x, a[0], a[1], a[2], r,
                f[0], f[1], f[2], f[3]);
        });
        return;
    }
    struct Seen { int type; uint32_t code, a0, res; };
    static Seen seen[512];
    static int n;
    Guard([&] {
        uint32_t a[3] = { 0, 0, 0 }, r = 0;
        if (args) memcpy(a, args, 12);
        if (res) memcpy(&r, res, 4);
        for (int i = 0; i < n; ++i)
            if (seen[i].type == type && seen[i].code == code && seen[i].a0 == a[0]) {
                if (seen[i].res == r) return;
                seen[i].res = r;
                goto write;
            }
        if (n < 512) seen[n++] = Seen{ type, code, a[0], r };
    write:
        float f[4];
        memcpy(f, a, 12); memcpy(f + 3, &r, 4);
        Log("menu script: %X/%08X x%X  %08X %08X %08X -> %08X  (%g %g %g -> %g)", type, code, x, a[0], a[1], a[2], r,
            f[0], f[1], f[2], f[3]);
    });
}

static uint32_t __cdecl ScriptCall(int type, int x, uint32_t code, float* args, float* res, int a6, int a7)
{
    const uint32_t r = GameFn((uint32_t(__cdecl*)(int, int, uint32_t, float*, float*, int, int))&ScriptCallOrig)(
        type, x, code, args, res, a6, a7);
    if (g_ringOn && *(const int*)0x562AC0 == 0) {   // in a level, not the menus' scripts
        RingCall& c = g_ring[g_ringAt];
        c = RingCall{ GetTickCount(), type, x, code, { 0, 0, 0 }, 0 };
        Guard([&] { if (args) memcpy(c.a, args, 12); if (res) memcpy(&c.res, res, 4); });
        g_ringAt = (g_ringAt + 1) % 400;
        if (g_ringN < 400) ++g_ringN;
    }
    MenuScriptLog(type, x, code, args, res);
    PlayersScriptCall(type, code, args);
    ScreensFrame();
    return r;
}

// --- ending a level on demand ----------------------------------------------------------------------------------
// The "end of level" case (0x62C3F8B4) of the script dispatcher 0x480830 starts at 0x480B68 and uses: esi = script
// message ([esi+0xC] -> float parameter, 1 victory / 2 defeat), ebx = 0, the frame of 0x480830's prologue.
// EndLevelNow rebuilds the prologue and jumps there: the case ends with the original epilogue and returns here. Used
// by the versus mode (RequestEndLevel) and, with [Diag] VictoryKey=1, by F9 (instant victory, handy for looking at the
// end-of-level screens without playing the level).
static float g_endParam;
static int   g_endMsg[8];

static NAKED void __cdecl EndLevelNow(int* /*msg*/)
{
    ASM_BEGIN
    ASM(push ebp)
    ASM(mov  ebp, esp)
    ASM(and  esp, 0xFFFFFFF8)
    ASM(sub  esp, 0x0C)
    ASM(push ebx)
    ASM(push esi)
    ASM(mov  esi, dword ptr [ebp + 8])
    ASM(xor  ebx, ebx)
    ASM(push edi)
    ASM(push 0x480B68)
    ASM(ret)
    ASM_END
}

static bool g_victoryKey;
static volatile bool g_endPending;   // end of level requested by other modules (Pvp.cpp), run on the next frame

void RequestEndLevel() { g_endPending = true; }

static void EndLevel(const char* why)
{
    g_endParam = 1.0f;
    g_endMsg[0] = 2000;
    g_endMsg[3] = (int)(uintptr_t)&g_endParam;
    Log("end of level: %s", why);
    GameFn(&EndLevelNow)(g_endMsg);
}

// --- detailed log: statistics and snapshots -------------------------------------------------------------------------
// The per-hero statistics records are at 0x5BE05C + hero * 0x3C (15 dwords). Compared with the score screen: dword 6 is
// the hero's level (float), 7 the total experience (float), 8 the experience of the current level (float), 11-14 the
// kills of the level by rating: Perfect, Excellent, Good, Fair ("Superbo", "Ottimo", "Buono", "Medio" in Italian). The
// other dwords are not understood yet: they are dumped as they are, so that a problem with the counters can be studied
// from the log.
extern uint32_t g_players[8];   // Coop.cpp
static const char* const kStatNames[9] = { "Aragorn", "Legolas", "Gimli", "Gandalf", "Sam", "Frodo", "Pippin", "Merry", "Faramir" };

// copies the record of a hero, false if it cannot be read
static bool ReadRecord(int hero, uint32_t out[15])
{
    return Guard([&] { memcpy(out, (const void*)(0x5BE05C + hero * 0x3C), 15 * sizeof(uint32_t)); });
}

void LogStats(const char* when)
{
    if (!LogDetail()) return;
    // the records are built first, so that a periodic snapshot with nothing new does not repeat them
    static std::string last;
    std::string text;
    for (int h = 0; h < 9; ++h) {
        uint32_t r[15];
        if (!ReadRecord(h, r)) { Log("stats (%s): unreadable", when); return; }
        bool any = false;
        char buf[256]; int n = 0;
        for (int i = 0; i < 15; ++i) {
            if (r[i]) any = true;
            n += sprintf_s(buf + n, sizeof buf - n, " %X", r[i]);
        }
        if (!any) continue;
        char line[400];
        sprintf_s(line, "    %s: experience %g kills %u/%u/%u/%u raw%s\n", kStatNames[h], *(const float*)(r + 8), r[11], r[12], r[13],
                  r[14], buf);
        text += line;
    }
    const bool snapshot = !strcmp(when, "snapshot");
    if (snapshot && text == last) { Log("stats (snapshot): unchanged"); return; }
    last = text;
    Log("stats (%s):", when);
    for (size_t p = 0; p < text.size();) {
        const size_t e = text.find('\n', p);
        Log("%s", text.substr(p, e - p).c_str());
        p = e + 1;
    }
}

// Every 60 s in a level: where the players are and their statistics. Also notes when a player's "down" flag (+0x810:
// dead or waiting to respawn) changes, with the position, to help with deaths in odd places.
static void LogSnapshots()
{
    static DWORD last;
    static uint32_t seen[4];
    static uint8_t down[4];
    const DWORD now = GetTickCount();
    bool changed = false;
    for (int i = 0; i < 4; ++i) {
        const uint32_t c = g_players[i];
        if (c != seen[i]) { seen[i] = c; down[i] = 0; changed = true; }
        if (!c) continue;
        Guard([&] {
            const uint8_t d = *(const uint8_t*)(c + 0x810);
            if (d != down[i]) {
                const float* p = (const float*)(c + 0x30);
                Log("player %d: down flag %d -> %d at (%.1f, %.1f, %.1f)", i + 1, down[i], d, p[0], p[1], p[2]);
                down[i] = d;
            }
        });
    }
    if (changed) last = now;
    if (now - last < 60000) return;
    last = now;
    char line[256]; int n = 0;
    for (int i = 0; i < 4; ++i) {
        if (!g_players[i]) continue;
        Guard([&] {
            const float* p = (const float*)(g_players[i] + 0x30);
            n += sprintf_s(line + n, sizeof line - n, " P%d(%.0f,%.0f,%.0f)%s", i + 1, p[0], p[1], p[2], down[i] ? "*" : "");
        });
    }
    if (!n) return;
    Log("snapshot:%s  (* = down)", line);
    LogStats("snapshot");
}

// --- [Diag] EnemyAI=1: the enemies around the players, to find why many of them stand still -------------------------
// Every 2 s in a level, for each player: the enemies within 10 and 20 units, how many of them have that player as their
// target (+0xD4) and how many have not moved since the last look; for players 1 and 2 the game's own count of the
// enemies after them (0x43CF90 writes it to 0x579B38 + index * 4, radius 10); then one line for each enemy within 10
// units of a player: type (+0x78), state (+0x74C), target, distance, life (+0x90), +0x800/+0x804/+0x808 (counters seen
// in the enemies' handler 0x405460) and how far it moved. Every 10 s the raw fields +0x740..+0x83C of up to two
// enemies standing still and two moving, each after a player: what differs between them is the switch to look for.
// An enemy here: +0x70 > 0 (in the list), bit 27 of +0x8C (the enemies' side), not bit 0 of +0x5E8 (an ally), life > 0.
static bool g_aiLog;

struct AiSeen { uint32_t e; float p[3]; };
static AiSeen g_aiSeen[512];
static int    g_aiSeenN;

static bool AiEnemy(const uint8_t* e)
{
    return *(const int*)(e + 0x70) > 0 && (*(const uint32_t*)(e + 0x8C) >> 27 & 1) && !(*(const uint8_t*)(e + 0x5E8) & 1) &&
           *(const int*)(e + 0x90) > 0;
}

static float AiDist(const uint8_t* a, uint32_t b)
{
    const float* p = (const float*)(a + 0x30), *q = (const float*)(uintptr_t)(b + 0x30);
    const float dx = p[0] - q[0], dy = p[1] - q[1], dz = p[2] - q[2];
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

static void AiDump(const char* what, int player, const uint8_t* e)
{
    std::string s;
    char b[16];
    for (int o = 0x740; o < 0x840; o += 4) { snprintf(b, sizeof b, " %08X", *(const uint32_t*)(e + o)); s += b; }
    Log("ai: %s after P%d, type %d, +0x740..:%s", what, player + 1, *(const short*)(e + 0x78), s.c_str());
}

// Sim.cpp ([Debug] AutoFight): the enemy nearest to player p (0-3), as the direction on the ground and the distance;
// false when there is none or the player is not known
bool SupportNearestEnemy(int p, float* dx, float* dz, float* dist)
{
    bool found = false;
    Guard([&] {
        if (p < 0 || p > 3 || !g_players[p]) return;
        const float* me = (const float*)(uintptr_t)(g_players[p] + 0x30);
        float best = 1e9f; int guard = 0;
        for (uint8_t* e = *(uint8_t**)0x579188; e && ++guard < 20000; e = *(uint8_t**)(e + 0x60)) {
            if (!AiEnemy(e)) continue;
            const float* q = (const float*)(e + 0x30);
            const float x = q[0] - me[0], z = q[2] - me[2], d = sqrtf(x * x + z * z);
            if (d < best) { best = d; *dx = x; *dz = z; found = true; }
        }
        *dist = best;
    });
    return found;
}

static void AiWatch()
{
    static DWORD last, lastDump;
    const DWORD now = GetTickCount();
    if (now - last < 2000) return;
    last = now;
    const bool dump = now - lastDump >= 10000;
    if (dump) lastDump = now;
    Guard([&] {
        static AiSeen next[512];
        int nextN = 0, lines = 0, dumpsStill = 0, dumpsMoving = 0;
        int near10[4] = {}, near20[4] = {}, after[4] = {}, still[4] = {};
        int guard = 0;
        for (uint8_t* e = *(uint8_t**)0x579188; e && ++guard < 20000; e = *(uint8_t**)(e + 0x60)) {
            if (!AiEnemy(e)) continue;
            const float* p = (const float*)(e + 0x30);
            float moved = -1;   // -1: not seen at the last look
            for (int k = 0; k < g_aiSeenN; ++k)
                if (g_aiSeen[k].e == (uint32_t)(uintptr_t)e) {
                    const float dx = p[0] - g_aiSeen[k].p[0], dy = p[1] - g_aiSeen[k].p[1], dz = p[2] - g_aiSeen[k].p[2];
                    moved = sqrtf(dx * dx + dy * dy + dz * dz);
                    break;
                }
            if (nextN < 512) { next[nextN].e = (uint32_t)(uintptr_t)e; memcpy(next[nextN].p, p, 12); ++nextN; }
            int nearest = -1; float best = 1e9f;
            for (int i = 0; i < 4; ++i) {
                if (!g_players[i]) continue;
                const float d = AiDist(e, g_players[i]);
                if (d <= 20) ++near20[i];
                if (d <= 10) {
                    ++near10[i];
                    if (*(const uint32_t*)(e + 0xD4) == g_players[i]) ++after[i];
                    if (moved >= 0 && moved < 0.3f) ++still[i];
                }
                if (d < best) { best = d; nearest = i; }
            }
            if (nearest < 0 || best > 10) continue;
            const uint32_t t = *(const uint32_t*)(e + 0xD4);
            int tp = -1;
            for (int i = 0; i < 4; ++i) if (t && t == g_players[i]) tp = i;
            char target[16];
            if (tp >= 0) snprintf(target, sizeof target, "P%d", tp + 1); else snprintf(target, sizeof target, "%s", t ? "other" : "none");
            if (lines < 16) {
                ++lines;
                Log("ai:   %08X type %d state %d target %s, %.1f from P%d, life %d, +800 %08X +804 %08X +808 %.2f, moved %.2f",
                    (uint32_t)(uintptr_t)e, *(const short*)(e + 0x78), *(const int*)(e + 0x74C), target, best, nearest + 1,
                    *(const int*)(e + 0x90), *(const uint32_t*)(e + 0x800), *(const uint32_t*)(e + 0x804), *(const float*)(e + 0x808),
                    moved);
            }
            if (dump && tp >= 0 && moved >= 0) {
                if (moved < 0.3f && dumpsStill < 2) { ++dumpsStill; AiDump("STILL", tp, e); }
                else if (moved >= 0.3f && dumpsMoving < 2) { ++dumpsMoving; AiDump("moving", tp, e); }
            }
        }
        memcpy(g_aiSeen, next, sizeof(AiSeen) * nextN);
        g_aiSeenN = nextN;
        for (int i = 0; i < 4; ++i) {
            if (!g_players[i]) continue;
            const int idx = *(const int*)(uintptr_t)(g_players[i] + 0x690);
            char game[16] = "-";   // (the game's array has two places)
            if (idx == 0 || idx == 1) snprintf(game, sizeof game, "%d", *(const int*)(uintptr_t)(0x579B38 + 4 * idx));
            Log("ai: P%d - within 10: %d (after P%d: %d, still: %d), within 20: %d; the game's count %s", i + 1, near10[i], i + 1,
                after[i], still[i], near20[i], game);
        }
    });
}

static void LevelSync();   // below, with MaxLevel
static bool g_openHeroes;  // [Debug] OpenHeroes=1 (below, with SupportInstall)

void SupportFrame()   // from Pads.cpp, every frame, on the game's thread
{
    static bool down;
    static int lastMode = -12345;
    if (Mode() != lastMode) { lastMode = Mode(); LevelSync(); }   // at every change of screen: the levels from the experience
    if (LogDetail() && InLevel()) LogSnapshots();
    if (g_aiLog && InLevel()) AiWatch();
    NightmareFrame(InLevel());
    EowynProbeFrame();   // [Diag] CharSelProbe=1
    // [Debug] OpenHeroes=1: in the character select the secret heroes (Frodo 1, Merry 2, Pippin 4, Faramir 8 at
    // 0x8E1D5C, read by 0x4E5A70) open as with the game's own codes, in memory only
    if (g_openHeroes && Mode() == 1) *(uint32_t*)0x8E1D5C |= 0xF;
    if (g_endPending && InLevel()) {
        g_endPending = false;
        EndLevel("requested");
    }
    if (!g_victoryKey) return;
    const bool now = (GetAsyncKeyState(VK_F9) & 0x8000) != 0;
    if (now && !down && InLevel()) { PlayersVictoryKey(); EndLevel("F9, instant victory"); }
    down = now;
}

// --- [General] MaxLevel: the heroes' highest level (the game's is 20) ------------------------------------------------
// The level is the hero's statistic 6 and the experience its statistic 7. The experience a level needs (0x50E470 and
// 0x50E4F0) already goes on past 20, 15,000 more for each level, so the game stops at 20 only in three comparisons
// with 0x14: the experience of a kill (0x40D110: "cmp edi,0x14" at 0x40D429 before the loop and at 0x40D458 in it)
// and the one of the end of a level (0x4F95C0: "cmp eax,0x14" at 0x4F971A). Past the highest level the HUD's bar
// counts on in steps of 15,000 (0x4ECD00: "cmp edi,0x14" at 0x4ECE1F, then 0x13's experience as the base), which with
// a higher limit would count the levels past 20 twice: there it becomes 0x7F, never reached.
// A level past 20 gives nothing more for now: life, damage and moves come from what the shop sold, not from the level.
static int g_levelCap = 20;   // the highest level in force (20 also when the change could not be made)

// The level from the experience, at every change of screen, for the heroes already at 20 or past it: the game goes on
// adding experience at 20 (statistic 7, in the kill's and in the level's end), so a hero who played on with the limit
// at 20 and then has it raised shows at once the level its experience is worth (23, say), in the heroes' choice and the
// shop too; with the limit back at 20 a hero past it shows 20 again (and its experience stays, for the next time).
// The records: profile slots -1 (player 2's own) to 2 (the one in play), 0x988 bytes from 0x5BCB08, the heroes' records
// from +0x244, 0x3C bytes each (level +0x18, experience +0x1C, as the statistics 6 and 7 say: 0x5621B0 + n * 0x14).
// 0x50E4F0(hero 0-8, level) is the experience that level needs to go on to the next one, as the kill's loop uses it.
static void LevelSync()
{
    typedef int(__cdecl * NeedFn)(int hero, int level);
    const NeedFn need = (NeedFn)0x50E4F0;
    Guard([&] {
        for (int slot = -1; slot <= 2; ++slot)
            for (int h = 0; h < 9; ++h) {
                uint8_t* r = (uint8_t*)(uintptr_t)(0x5BCB08 + slot * 0x988 + 0x244 + h * 0x3C);
                float* lv = (float*)(r + 0x18);
                const float xp = *(const float*)(r + 0x1C);
                const int was = (int)*lv;
                if (*lv != (float)was || was < 20 || was > 99 || !(xp >= 0 && xp < 1e9f)) continue;   // (not a hero past 19)
                int to = was > g_levelCap ? g_levelCap : was;
                while (to < g_levelCap) {
                    const int n = need(h, to);
                    if (n <= 0 || (float)n > xp) break;
                    ++to;
                }
                if (to == was) continue;
                *lv = (float)to;
                Log("level: hero %d (profile slot %d) from level %d to %d, experience %.0f (highest level %d)", h, slot, was, to, xp,
                    g_levelCap);
            }
    });
}

static void LevelCapInstall(int cap)
{
    if (cap == 20) return;
    if (cap < 20 || cap > 99) { Log("level: MaxLevel=%d left out (20 to 99), the game's 20 kept", cap); return; }
    static const uint8_t kill[] = { 0x83, 0xFF, 0x14 }, end[] = { 0x83, 0xF8, 0x14 };
    const uint8_t killNew[] = { 0x83, 0xFF, (uint8_t)cap }, endNew[] = { 0x83, 0xF8, (uint8_t)cap }, hudNew[] = { 0x83, 0xFF, 0x7F };
    // all four as expected first: a limit changed in one place and not in another would show a wrong bar
    if (memcmp((const void*)0x40D429, kill, 3) || memcmp((const void*)0x40D458, kill, 3) || memcmp((const void*)0x4F971A, end, 3) ||
        memcmp((const void*)0x4ECE1F, kill, 3)) {
        Log("level: the game's code is not what was expected, the game's 20 kept");
        return;
    }
    const bool ok = Patch(0x40D429, kill, killNew, 3) && Patch(0x40D458, kill, killNew, 3) && Patch(0x4F971A, end, endNew, 3) &&
                    Patch(0x4ECE1F, kill, hudNew, 3);
    if (ok) g_levelCap = cap;
    Log("level: the heroes' highest level %d instead of 20 ([General] MaxLevel): %s", cap, ok ? "active" : "NOT (or in part) installed");
}

// --- [General] SpecialSkins=1: Aragorn, Frodo and Sam in their second look in every level ------------------------
// The game has a second playable package for three heroes and uses it in one level only: Aragorn in armour (Char_ArC,
// model ARAc) at the Black Gate (level 5), Frodo and Sam of Mount Doom (Char_FrD, Char_SaC) at level 12. The choice is
// in 0x47FD40 (players) and 0x47FDF0 (allies, Foll_xxx): "level 5 and Aragorn", "level 12 and Sam", "level 12 and
// Frodo", else the table. Four short jumps in each skip the level tests, so the hero alone decides (in the levels
// 0..0x11, as before); PackageOf in Coop.cpp does the same for players 3 and 4.
bool g_specialSkins;

static void SkinsInstall()
{
    struct Jump { uintptr_t at; uint8_t was[2], now[2]; };
    static const Jump kJumps[] = {
        { 0x47FD6F, { 0x75, 0x0A }, { 0x90, 0x90 } },   // players: level 5? - no longer asked
        { 0x47FD73, { 0x75, 0x2F }, { 0x75, 0x06 } },   //   not Aragorn: on to Sam and Frodo, not to the table
        { 0x47FD83, { 0x75, 0x0B }, { 0x90, 0x90 } },   //   level 12? (Sam)
        { 0x47FD98, { 0x75, 0x0A }, { 0x90, 0x90 } },   //   level 12? (Frodo)
        { 0x47FE39, { 0x75, 0x0B }, { 0x90, 0x90 } },   // allies, the same
        { 0x47FE3D, { 0x75, 0x31 }, { 0x75, 0x07 } },
        { 0x47FE4E, { 0x75, 0x0C }, { 0x90, 0x90 } },
        { 0x47FE64, { 0x75, 0x0A }, { 0x90, 0x90 } },
    };
    for (const Jump& j : kJumps)
        if (memcmp((const void*)j.at, j.was, 2)) { Log("skins: the game's code is not what was expected, skins as in the game"); return; }
    bool ok = true;
    for (const Jump& j : kJumps) ok &= Patch(j.at, j.was, j.now, 2);
    g_specialSkins = ok;
    Log("skins: Aragorn in armour, Frodo and Sam of Mount Doom in every level ([General] SpecialSkins=1): %s",
        ok ? "active" : "NOT (or in part) installed");
}

// [Debug] OpenHeroes=1, for tests: the character select's question "can this hero be chosen here?" (0x482530(hero,
// level, co-op), 2 = yes; its calls at 0x455AA4, the states drawn, and 0x48275F / 0x482786, the script's) answered yes for every hero, Faramir too (a secret hero for the game)
static int __cdecl HeroAllowed(int hero, int level, int coop)
{
    const int r = ((int(__cdecl*)(int, int, int))0x482530)(hero, level, coop);
    return r == 2 ? r : 2;
}

void SupportInstall(bool victoryKey)
{
    g_openHeroes = IniInt("Debug", "OpenHeroes", 0) == 1;
    // and the first level's own rule (0x456610, the popup to show for the hero in front: "level 0 and not Gandalf" is 6,
    // "you cannot use this character in this level"): its jne made a jmp
    static const uint8_t firstOld[] = { 0x75, 0x0D }, firstNew[] = { 0xEB, 0x0D };
    if (g_openHeroes)
        Log("debug: every hero can be chosen ([Debug] OpenHeroes=1): %s",
            PatchCall(0x455AA4, 0x482530, (const void*)&HeroAllowed) && PatchCall(0x48275F, 0x482530, (const void*)&HeroAllowed) &&
            PatchCall(0x482786, 0x482530, (const void*)&HeroAllowed) && Patch(0x45665E, firstOld, firstNew, 2)
                ? "active" : "NOT installed");
    g_ringOn = IniInt("Diag", "ScriptRing", 0) != 0;
    if (g_ringOn) Log("script ring: the last 400 script calls written at the end of every level ([Diag] ScriptRing=1)");
    LevelCapInstall(IniInt("General", "MaxLevel", 20));
    if (IniInt("General", "SpecialSkins", 0) == 1) SkinsInstall();
    g_aiLog = IniInt("Diag", "EnemyAI", 0) != 0;
    if (g_aiLog) Log("enemy AI: the enemies around the players written every 2 s in a level ([Diag] EnemyAI=1)");
    static const uint8_t choiceOld[] = { 0x8B, 0x44, 0x24, 0x04, 0x83, 0xF8, 0xFF };
    static const uint8_t scriptOld[] = { 0x8B, 0x54, 0x24, 0x04, 0x83, 0xEC, 0x24 };
    bool ok = PatchJmp(0x47DF00, choiceOld, sizeof choiceOld, (const void*)&SetChoice1);
    ok &= PatchJmp(0x47DF20, choiceOld, sizeof choiceOld, (const void*)&SetChoice2);
    ok &= PatchJmp(0x48ED90, scriptOld, sizeof scriptOld, (const void*)&ScriptCall);
    g_victoryKey = victoryKey;
    Log("hero choice and script hooks: %s%s", ok ? "active" : "NOT installed", victoryKey ? " (F9 = instant victory)" : "");
}
