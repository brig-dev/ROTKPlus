// TttBuild.cpp - The Two Towers' characters as this game's heroes' looks (see TttBuild.h)
// Language: C++17, MSVC or mingw-w64 g++, Win32.
#include "TttBuild.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "EowynBuild.h"
#include "EowynScx.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <tuple>

namespace rotk::ttt {
namespace {

uint32_t U32(const std::vector<uint8_t>& d, size_t at) {
    uint32_t v = 0;
    if (at + 4 <= d.size()) std::memcpy(&v, &d[at], 4);
    return v;
}
float F32(const std::vector<uint8_t>& d, size_t at) {
    float v = 0;
    if (at + 4 <= d.size()) std::memcpy(&v, &d[at], 4);
    return v;
}
void Put32(std::vector<uint8_t>& d, size_t at, uint32_t v) { std::memcpy(&d[at], &v, 4); }
void PutF(std::vector<uint8_t>& d, size_t at, float v) { std::memcpy(&d[at], &v, 4); }

struct V3 { float x = 0, y = 0, z = 0; };
V3 Sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// a Two Towers vertex, read
struct TV {
    V3 p, n;
    float u = 0, v = 0;
    int bone[2] = {-1, -1};   // skeleton bones (palette applied)
    float w[2] = {0, 0};
};

// the model's parts: vertices and triangles (from the strips), every vertex with its skeleton bones
bool ReadModel(const std::vector<uint8_t>& m, std::vector<TV>& verts, std::vector<uint32_t>& tris, std::string& why) {
    // ROTKPlus' own simple model ("RPM1", tools/obj_a_rpm.py): a model made elsewhere, already in the heroes' T pose,
    // z up, its front +y; vertices x y z nx ny nz u v, then triangles. No skeleton: its weights come from the hero's
    if (m.size() >= 12 && std::memcmp(m.data(), "RPM1", 4) == 0) {
        const uint32_t nv = U32(m, 4), nt = U32(m, 8);
        if (12 + size_t(nv) * 32 + size_t(nt) * 12 > m.size() || nv == 0 || nt == 0) { why = "the model's file is short"; return false; }
        for (uint32_t i = 0; i < nv; i++) {
            const size_t o = 12 + size_t(i) * 32;
            TV t;
            t.p = {F32(m, o), F32(m, o + 4), F32(m, o + 8)};
            t.n = {F32(m, o + 12), F32(m, o + 16), F32(m, o + 20)};
            t.u = F32(m, o + 24);
            t.v = F32(m, o + 28);
            t.bone[0] = 0;
            t.w[0] = 1.0f;
            verts.push_back(t);
        }
        for (uint32_t i = 0; i < nt; i++) {
            const size_t o = 12 + size_t(nv) * 32 + size_t(i) * 12;
            const uint32_t a = U32(m, o), b = U32(m, o + 4), c = U32(m, o + 8);
            if (a >= nv || b >= nv || c >= nv) { why = "a triangle out of the model"; return false; }
            tris.push_back(a); tris.push_back(b); tris.push_back(c);
        }
        return true;
    }
    if (m.size() < 0x60 || std::memcmp(m.data(), " XBG", 4) != 0) { why = "not a Two Towers model"; return false; }
    const uint32_t parts = U32(m, 0x2C);
    if (parts == 0 || parts > 16) { why = "its parts not understood"; return false; }
    size_t p = 0x30;
    for (uint32_t k = 0; k < parts; k++) {
        const uint32_t vc = U32(m, p), vo = U32(m, p + 8) + uint32_t(p) + 4, ic = U32(m, p + 0x18), io = U32(m, p + 0x1C) + uint32_t(p) + 0x1C,
                       cnt = U32(m, p + 0x20);
        if (cnt > 255 || p + 0x24 + 2 * cnt > m.size() || vo + size_t(vc) * 48 > m.size() || io + size_t(ic) * 2 > m.size()) {
            why = "a part's places not understood";
            return false;
        }
        int slot2bone[256];
        for (int& s : slot2bone) s = -1;
        for (uint32_t i = 0; i < cnt; i++) slot2bone[m[p + 0x24 + 2 * i + 1]] = m[p + 0x24 + 2 * i];
        const uint32_t base = uint32_t(verts.size());
        for (uint32_t i = 0; i < vc; i++) {
            const size_t o = vo + size_t(i) * 48;
            TV t;
            t.p = {F32(m, o), F32(m, o + 4), F32(m, o + 8)};
            t.n = {F32(m, o + 12), F32(m, o + 16), F32(m, o + 20)};
            t.u = F32(m, o + 24);
            t.v = F32(m, o + 28);
            for (int b = 0; b < 2; b++) {
                const float slot = F32(m, o + 32 + 8 * b), w = F32(m, o + 36 + 8 * b);
                const int s = int(slot) / 3;
                if (w > 0 && slot >= 0 && s < 256 && slot2bone[s] >= 0) { t.bone[b] = slot2bone[s]; t.w[b] = w; }
            }
            if (t.bone[0] < 0 && t.bone[1] >= 0) { std::swap(t.bone[0], t.bone[1]); std::swap(t.w[0], t.w[1]); }
            if (t.bone[0] < 0) { why = "a vertex without a bone"; return false; }
            verts.push_back(t);
        }
        // the strip: a triangle at each index, every other one turned; degenerate ones (the joins) dropped
        for (uint32_t i = 2; i < ic; i++) {
            uint32_t a = m[io + 2 * (i - 2)] | m[io + 2 * (i - 2) + 1] << 8, b = m[io + 2 * (i - 1)] | m[io + 2 * (i - 1) + 1] << 8,
                     c = m[io + 2 * i] | m[io + 2 * i + 1] << 8;
            if (a == b || b == c || a == c || a >= vc || b >= vc || c >= vc) continue;
            if (i & 1) std::swap(a, b);
            tris.push_back(base + a);
            tris.push_back(base + b);
            tris.push_back(base + c);
        }
        p = (p + 0x24 + 2 * cnt + 3) & ~size_t(3);
    }
    return !verts.empty() && !tris.empty();
}

constexpr size_t kSkin = 0x310, kParts = 0x2B0;

uint32_t weapon_vc, weapon_tri;   // (AddWeapon's last: its vertices and triangles)
std::string weapon_texture;       // (BuildMesh's last: the texture the weapon is drawn with, "" no weapon)

// the weapon (Weapon) in place of the sword's submesh (its vertices vc at vp): appended to verts and idx (indices from
// its first vertex). The sword's long axis and its second (the guard's) by their spread; the hand where the hero's
// other vertices on the sword's bone lie; the prop scaled as the Two Towers' character (s)
bool AddWeapon(const Weapon& wp, const std::vector<uint8_t>& hero, uint32_t hvp, uint32_t hvc, uint32_t vp, uint32_t vc, float s, float turn,
               const std::string& name, std::vector<uint8_t>& verts, std::vector<uint8_t>& idx, std::string& why) {
    const std::vector<uint8_t>& m = wp.prop;
    if (m.size() < 0x200 || std::memcmp(m.data(), "prxb", 4) != 0) { why = "the weapon not a Two Towers prop"; return false; }
    const uint32_t vbase = U32(m, 0x11C), pvc = U32(m, 0x1D8), pic = U32(m, 0x1DC), ib = vbase + U32(m, 0x1F8);
    if (pvc == 0 || pvc > 8000 || pic < 3 || vbase + size_t(pvc) * 32 > m.size() || ib + size_t(pic) * 2 > m.size() || vc == 0) {
        why = "the weapon's places not understood";
        return false;
    }
    // the sword
    std::vector<V3> sv(vc);
    V3 c;
    for (uint32_t i = 0; i < vc; i++) {
        const size_t o = kSkin + vp + size_t(i) * 48;
        sv[i] = {F32(hero, o), F32(hero, o + 4), F32(hero, o + 8)};
        c.x += sv[i].x; c.y += sv[i].y; c.z += sv[i].z;
    }
    c = {c.x / float(vc), c.y / float(vc), c.z / float(vc)};
    float cov[9] = {};
    for (const V3& p : sv) {
        const float q[3] = {p.x - c.x, p.y - c.y, p.z - c.z};
        for (int a = 0; a < 3; a++)
            for (int b = 0; b < 3; b++) cov[a * 3 + b] += q[a] * q[b];
    }
    auto axis = [&](const float* M, V3 start) {
        V3 v = start;
        for (int it = 0; it < 64; it++) {
            V3 n{M[0] * v.x + M[1] * v.y + M[2] * v.z, M[3] * v.x + M[4] * v.y + M[5] * v.z, M[6] * v.x + M[7] * v.y + M[8] * v.z};
            const float l = std::sqrt(Dot(n, n));
            if (l < 1e-12f) break;
            v = {n.x / l, n.y / l, n.z / l};
        }
        return v;
    };
    V3 d = axis(cov, V3{0.3f, 0.9f, 0.2f});
    const float lam = Dot(d, V3{cov[0] * d.x + cov[1] * d.y + cov[2] * d.z, cov[3] * d.x + cov[4] * d.y + cov[5] * d.z, cov[6] * d.x + cov[7] * d.y + cov[8] * d.z});
    float cov2[9];
    const float dd[3] = {d.x, d.y, d.z};
    for (int a = 0; a < 3; a++)
        for (int b = 0; b < 3; b++) cov2[a * 3 + b] = cov[a * 3 + b] - lam * dd[a] * dd[b];
    V3 e = axis(cov2, Cross(d, std::fabs(d.y) < 0.9f ? V3{0, 1, 0} : V3{1, 0, 0}));
    e = Sub(e, V3{d.x * Dot(e, d), d.y * Dot(e, d), d.z * Dot(e, d)});
    {
        const float l = std::sqrt(Dot(e, e));
        if (l < 1e-6f) { why = "the sword's shape not understood"; return false; }
        e = {e.x / l, e.y / l, e.z / l};
    }
    // the hand: the hero's other vertices of the first part on the sword's bone
    const int sb = hero[kSkin + vp + 32];
    V3 hand;
    int nh = 0;
    for (uint32_t i = 0; i < hvc; i++) {
        const size_t o = kSkin + hvp + size_t(i) * 48;
        if (o >= kSkin + vp && o < kSkin + vp + size_t(vc) * 48) continue;
        if (hero[o + 32] != sb || F32(hero, o + 12) < 0.5f) continue;
        hand.x += F32(hero, o); hand.y += F32(hero, o + 4); hand.z += F32(hero, o + 8);
        nh++;
    }
    V3 g = c;
    if (nh) {
        hand = {hand.x / float(nh), hand.y / float(nh), hand.z / float(nh)};
        const float t = Dot(Sub(hand, c), d);
        g = {c.x + d.x * t, c.y + d.y * t, c.z + d.z * t};
    } else {   // (a bone of the sword's own: the grip at its end nearer the hero's first part, a little in)
        float lo0 = 0, hi0 = 0;
        for (const V3& p : sv) { const float t = Dot(Sub(p, c), d); lo0 = std::min(lo0, t); hi0 = std::max(hi0, t); }
        const V3 ends[2] = {{c.x + d.x * lo0, c.y + d.y * lo0, c.z + d.z * lo0}, {c.x + d.x * hi0, c.y + d.y * hi0, c.z + d.z * hi0}};
        float best[2] = {1e30f, 1e30f};
        for (uint32_t i = 0; i < hvc; i++) {
            const size_t o = kSkin + hvp + size_t(i) * 48;
            const V3 p{F32(hero, o), F32(hero, o + 4), F32(hero, o + 8)};
            for (int k = 0; k < 2; k++) best[k] = std::min(best[k], Dot(Sub(p, ends[k]), Sub(p, ends[k])));
        }
        const int k = best[0] <= best[1] ? 0 : 1;
        const float in = 0.12f * (hi0 - lo0) * (k ? -1.0f : 1.0f);
        g = {ends[k].x + d.x * in, ends[k].y + d.y * in, ends[k].z + d.z * in};
    }
    // the tip: the sword's end further from the hand
    float lo = 0, hi = 0;
    for (const V3& p : sv) { const float t = Dot(Sub(p, g), d); lo = std::min(lo, t); hi = std::max(hi, t); }
    if (-lo > hi) d = {-d.x, -d.y, -d.z};
    const V3 f = Cross(e, d);
    // its bones: the sword's vertex nearest the hand's
    size_t nearest = 0;
    for (size_t i = 1; i < sv.size(); i++) if (Dot(Sub(sv[i], g), Sub(sv[i], g)) < Dot(Sub(sv[nearest], g), Sub(sv[nearest], g))) nearest = i;
    const size_t bo = kSkin + vp + nearest * 48;
    const float hn = std::sqrt(F32(hero, kSkin + hvp + 16) * F32(hero, kSkin + hvp + 16) + F32(hero, kSkin + hvp + 20) * F32(hero, kSkin + hvp + 20) +
                               F32(hero, kSkin + hvp + 24) * F32(hero, kSkin + hvp + 24));
    const size_t first = verts.size();
    verts.resize(first + size_t(pvc) * 48, 0);
    for (uint32_t i = 0; i < pvc; i++) {
        const size_t pi = vbase + size_t(i) * 32, o = first + size_t(i) * 48;
        const float x = F32(m, pi) * s, y = F32(m, pi + 4) * s, z = F32(m, pi + 8) * s;
        const float nx = F32(m, pi + 12), ny = F32(m, pi + 16), nz = F32(m, pi + 20);
        const V3 p{g.x + e.x * x + d.x * y + f.x * z, g.y + e.y * x + d.y * y + f.y * z, g.z + e.z * x + d.z * y + f.z * z};
        V3 n{e.x * nx + d.x * ny + f.x * nz, e.y * nx + d.y * ny + f.y * nz, e.z * nx + d.z * ny + f.z * nz};
        const float nl = std::sqrt(Dot(n, n)) > 0 ? std::sqrt(Dot(n, n)) : 1.0f;
        n = {n.x / nl * (hn > 0 ? hn : 1.0f), n.y / nl * (hn > 0 ? hn : 1.0f), n.z / nl * (hn > 0 ? hn : 1.0f)};
        PutF(verts, o, p.x); PutF(verts, o + 4, p.y); PutF(verts, o + 8, p.z);
        std::memcpy(&verts[o + 12], &hero[bo + 12], 4);   // the sword's weight and bones
        PutF(verts, o + 16, n.x); PutF(verts, o + 20, n.y); PutF(verts, o + 24, n.z);
        Put32(verts, o + 28, 0xFFFFFFFFu);
        std::memcpy(&verts[o + 32], &hero[bo + 32], 8);
        PutF(verts, o + 40, F32(m, pi + 24));
        PutF(verts, o + 44, 1.0f + F32(m, pi + 28));   // (its v from -1 to 0)
    }
    // its strip as triangles, each turned as the hero's are
    uint32_t ntri = 0;
    for (uint32_t i = 2; i < pic; i++) {
        uint32_t a = m[ib + 2 * (i - 2)] | m[ib + 2 * (i - 2) + 1] << 8, b = m[ib + 2 * (i - 1)] | m[ib + 2 * (i - 1) + 1] << 8,
                 q = m[ib + 2 * i] | m[ib + 2 * i + 1] << 8;
        if (a == b || b == q || a == q || a >= pvc || b >= pvc || q >= pvc) continue;
        auto P = [&](uint32_t k) { const size_t o = first + size_t(k) * 48; return V3{F32(verts, o), F32(verts, o + 4), F32(verts, o + 8)}; };
        V3 nn;
        for (uint32_t k : {a, b, q}) { const size_t o = first + size_t(k) * 48; nn.x += F32(verts, o + 16); nn.y += F32(verts, o + 20); nn.z += F32(verts, o + 24); }
        if ((Dot(Cross(Sub(P(b), P(a)), Sub(P(q), P(a))), nn) > 0) != (turn > 0)) std::swap(b, q);
        for (uint32_t k : {a, b, q}) { idx.push_back(uint8_t(k)); idx.push_back(uint8_t(k >> 8)); }
        ntri++;
    }
    weapon_vc = pvc;
    weapon_tri = ntri;
    if (GetEnvironmentVariableA("TTT_MAP", nullptr, 0))
        std::printf("  weapon in place of %s: %u vertices, %u triangles, hand %d vertices, grip %.2f %.2f %.2f, along %.2f %.2f %.2f, scale %.3f\n", name.c_str(), pvc, ntri, nh, g.x, g.y, g.z, d.x, d.y, d.z, s);
    return ntri > 0;
}

// the weapon's texture as the sword's pictures (each of its sizes, from the prop's first picture)
bool WeaponTexture(const std::vector<uint8_t>& tt, std::vector<uint8_t>& pack, const char* name, std::string& why);

}  // namespace

std::vector<uint8_t> Resource(const std::vector<uint8_t>& f, uint32_t key, uint32_t type) {
    if (f.size() < 16 || f[0] != 9) return {};
    const uint32_t n = U32(f, 4), cnt = U32(f, n);
    if (n + 4 + size_t(cnt) * 12 > f.size()) return {};
    uint32_t at = 0, end = n;
    for (uint32_t i = 0; i < cnt; i++)
        if (U32(f, n + 4 + 12 * i) == type && U32(f, n + 4 + 12 * i + 8) == key) at = U32(f, n + 4 + 12 * i + 4);
    if (!at || at >= n) return {};
    for (uint32_t i = 0; i < cnt; i++) {   // to the next resource
        const uint32_t o = U32(f, n + 4 + 12 * i + 4);
        if (o > at && o < end) end = o;
    }
    return std::vector<uint8_t>(f.begin() + at, f.begin() + end);
}

// the skeleton of an animation set ("aniz", its "hier" at +0x40: +8 the bones, +0xC their matrices (128 bytes each: the
// joint's place in the second's last row, floats 28-30), +0x10 their parents (+1, a byte each))
bool ReadSkeleton(const std::vector<uint8_t>& a, std::vector<int>& par, std::vector<V3>& pos) {
    if (a.size() < 0x60 || std::memcmp(a.data(), "aniz", 4) != 0 || std::memcmp(&a[0x40], "hier", 4) != 0) return false;
    const size_t h = 0x40;
    const uint32_t nb = U32(a, h + 8), mo = U32(a, h + 0xC), po = U32(a, h + 0x10);
    if (nb == 0 || nb > 255 || h + mo + size_t(nb) * 128 > a.size() || h + po + nb > a.size()) return false;
    par.resize(nb);
    pos.resize(nb);
    for (uint32_t b = 0; b < nb; b++) {
        par[b] = int(a[h + po + b]) - 1;
        pos[b] = {F32(a, h + mo + size_t(b) * 128 + 28 * 4), F32(a, h + mo + size_t(b) * 128 + 29 * 4), F32(a, h + mo + size_t(b) * 128 + 30 * 4)};
    }
    return true;
}

bool BuildMesh(const std::vector<uint8_t>& tm, const std::vector<uint8_t>& ta, const std::vector<uint8_t>& hero, const char* body_texture,
               const std::vector<std::string>& keep, std::vector<uint8_t>& out, std::string& why, const std::vector<std::string>& drop,
               const Legs* legs, const Weapon* weapon) {
    std::vector<TV> tv;
    std::vector<uint32_t> tris;
    if (!ReadModel(tm, tv, tris, why)) return false;
    if (tv.size() > 65535) { why = "too many vertices"; return false; }
    // its arms up level: each hand (the skeleton's leaf furthest out on its side) and its arm (from the bone that leaves
    // the body's middle), turned about that bone's joint until the hand is as high as it; each vertex as much as its
    // weights on the arm's bones
    const bool own = tm.size() >= 4 && std::memcmp(tm.data(), "RPM1", 4) == 0;   // (ours: already in the T pose)
    std::vector<int> par;
    std::vector<V3> jp;
    if (!own && !ReadSkeleton(ta, par, jp)) { why = "its skeleton not understood"; return false; }
    float shoulder = 0;
    int sides = 0;
    std::vector<int> arm_side;   // each bone: the arm it is in (1, -1), 0 none (the weights' transfer below)
    if (!own) {
        float height = 0;
        for (const V3& p : jp) height = std::max(height, p.z);
        std::vector<bool> leaf(par.size(), true);
        for (int p : par) if (p >= 0 && p < int(par.size())) leaf[size_t(p)] = false;
        for (int side : {1, -1}) {
            int hand = -1;
            for (size_t b = 0; b < par.size(); b++)
                if (leaf[b] && jp[b].x * side > 0 && (hand < 0 || jp[b].x * side > jp[size_t(hand)].x * side)) hand = int(b);
            if (hand < 0) continue;
            int root = hand;   // up the chain while the parent is still out to the side
            for (int guard = 0; guard < 64; guard++) {
                const int p = par[size_t(root)];
                if (p < 0 || std::fabs(jp[size_t(p)].x) < 0.03f * height) break;
                root = p;
            }
            if (root == hand) continue;
            std::vector<bool> arm(par.size(), false);
            arm[size_t(root)] = true;
            for (bool more = true; more;) {
                more = false;
                for (size_t b = 0; b < par.size(); b++)
                    if (!arm[b] && par[b] >= 0 && arm[size_t(par[b])]) { arm[b] = true; more = true; }
            }
            arm_side.resize(par.size(), 0);
            for (size_t b = 0; b < par.size(); b++) if (arm[b]) arm_side[b] = side;
            // the chain from that bone to the hand, each piece of it turned in turn to lie straight out on its side (a
            // single turn about the shoulder left a bent elbow bent: test of 13/11/2026, Elrond's and Saruman's
            // forearms forward). Each arm bone moves as the piece of the chain it hangs from; each vertex as the blend
            // of its bones' moves by its weights (as the game skins it)
            std::vector<int> chain;
            for (int b = hand; b >= 0; b = par[size_t(b)]) { chain.insert(chain.begin(), b); if (b == root) break; }
            struct Tr { float m[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}; V3 t; };
            auto apply = [](const Tr& r, V3 p) { return V3{r.m[0] * p.x + r.m[1] * p.y + r.m[2] * p.z + r.t.x, r.m[3] * p.x + r.m[4] * p.y + r.m[5] * p.z + r.t.y,
                                                         r.m[6] * p.x + r.m[7] * p.y + r.m[8] * p.z + r.t.z}; };
            auto turn = [](const Tr& r, V3 p) { return V3{r.m[0] * p.x + r.m[1] * p.y + r.m[2] * p.z, r.m[3] * p.x + r.m[4] * p.y + r.m[5] * p.z,
                                                        r.m[6] * p.x + r.m[7] * p.y + r.m[8] * p.z}; };
            std::vector<Tr> tr(chain.size());
            std::vector<V3> at(chain.size());
            for (size_t i = 0; i < chain.size(); i++) at[i] = jp[size_t(chain[i])];
            for (size_t i = 0; i + 1 < chain.size(); i++) {
                V3 v = Sub(at[i + 1], at[i]);
                const float len = std::sqrt(Dot(v, v));
                if (len < 1e-6f) continue;
                v = {v.x / len, v.y / len, v.z / len};
                const V3 u{float(side), 0, 0}, k = Cross(v, u);
                const float c = Dot(v, u);
                float R[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
                if (c > -0.999f) {   // Rodrigues: I + [k] + [k]^2 / (1 + c)
                    const float K[9] = {0, -k.z, k.y, k.z, 0, -k.x, -k.y, k.x, 0};
                    float K2[9];
                    for (int r = 0; r < 3; r++)
                        for (int q = 0; q < 3; q++) K2[r * 3 + q] = K[r * 3] * K[q] + K[r * 3 + 1] * K[3 + q] + K[r * 3 + 2] * K[6 + q];
                    for (int e = 0; e < 9; e++) R[e] += K[e] + K2[e] / (1 + c);
                }
                // about at[i]: p -> R (p - at[i]) + at[i], put after the moves so far of piece i and those past it
                Tr rot;
                std::memcpy(rot.m, R, sizeof R);
                const V3 rp = turn(rot, at[i]);
                rot.t = Sub(at[i], rp);
                for (size_t j = i; j < chain.size(); j++) {
                    Tr n;
                    for (int r = 0; r < 3; r++)
                        for (int q = 0; q < 3; q++) n.m[r * 3 + q] = R[r * 3] * tr[j].m[q] + R[r * 3 + 1] * tr[j].m[3 + q] + R[r * 3 + 2] * tr[j].m[6 + q];
                    n.t = apply(rot, tr[j].t);
                    tr[j] = n;
                    if (j > i) at[j] = apply(rot, at[j]);
                }
            }
            // each arm bone: the piece of the chain it hangs from (the nearest of its own or its parents in the chain)
            std::vector<int> piece(par.size(), -1);
            for (size_t bb = 0; bb < par.size(); bb++) {
                if (!arm[bb]) continue;
                for (int x = int(bb), g = 0; x >= 0 && g < 64; x = par[size_t(x)], g++) {
                    const auto it = std::find(chain.begin(), chain.end(), x);
                    if (it != chain.end()) { piece[bb] = int(it - chain.begin()); break; }
                }
            }
            for (TV& t : tv) {
                V3 np, nn;
                float wsum = 0;
                for (int k = 0; k < 2; k++) {
                    const int bn = t.bone[k];
                    if (bn < 0 || t.w[k] <= 0) continue;
                    const int pc = bn < int(piece.size()) ? piece[size_t(bn)] : -1;
                    const V3 q = pc >= 0 ? apply(tr[size_t(pc)], t.p) : t.p, m = pc >= 0 ? turn(tr[size_t(pc)], t.n) : t.n;
                    np = {np.x + q.x * t.w[k], np.y + q.y * t.w[k], np.z + q.z * t.w[k]};
                    nn = {nn.x + m.x * t.w[k], nn.y + m.y * t.w[k], nn.z + m.z * t.w[k]};
                    wsum += t.w[k];
                }
                if (wsum <= 0) continue;
                t.p = {np.x / wsum, np.y / wsum, np.z / wsum};
                t.n = {nn.x / wsum, nn.y / wsum, nn.z / wsum};
            }
            const V3 piv = jp[size_t(root)];
            shoulder += piv.z;
            sides++;
        }
    }
    if (sides) shoulder /= float(sides);
    // the hero's model: its first part, its vertices (where each bone's lie), its triangles' turn
    if (hero.size() < kSkin + 0x340 || std::memcmp(&hero[kSkin], "PCsk", 4) != 0) { why = "the hero's model not understood"; return false; }
    const uint32_t from = U32(hero, kSkin + kParts), hp = uint32_t(kSkin) + from;
    const uint32_t hvc = U32(hero, hp + 0x58), hvp = U32(hero, hp + 0x5C), hic = U32(hero, hp + 0x4C), hip = U32(hero, hp + 0x50);
    const uint32_t first = std::min(hip, hvp);
    if (kSkin + hvp + size_t(hvc) * 48 > hero.size() || kSkin + hip + size_t(hic) * 2 > hero.size() || first <= from) {
        why = "the hero's first part not understood";
        return false;
    }
    std::map<int, V3> centre;
    std::map<int, int> count;
    float hmin[3] = {1e9f, 1e9f, 1e9f}, hmax[3] = {-1e9f, -1e9f, -1e9f};
    for (uint32_t i = 0; i < hvc; i++) {
        const size_t o = kSkin + hvp + size_t(i) * 48;
        const V3 p = {F32(hero, o), F32(hero, o + 4), F32(hero, o + 8)};
        const float pp[3] = {p.x, p.y, p.z};
        for (int a = 0; a < 3; a++) { hmin[a] = std::min(hmin[a], pp[a]); hmax[a] = std::max(hmax[a], pp[a]); }
        const int b = hero[o + 32];
        if (b == 255 || F32(hero, o + 12) < 0.5f) continue;
        V3& c = centre[b];
        c.x += p.x; c.y += p.y; c.z += p.z;
        count[b]++;
    }
    for (auto& [b, c] : centre) { c.x /= float(count[b]); c.y /= float(count[b]); c.z /= float(count[b]); }
    // the hero's triangles: their turn against the normals (the game draws one side)
    float turn = 0;
    {
        const uint32_t nsub = U32(hero, hp + 0x74);
        for (uint32_t s = 0; s < nsub && s < 20; s++) {
            const size_t r = hp + 0x78 + size_t(s) * 0x40;
            const uint32_t vp = U32(hero, r + 4), ntri = U32(hero, r + 0xC), ip = U32(hero, r + 0x10);
            for (uint32_t t = 0; t < ntri && t < 400; t++) {
                V3 q[3], nn;
                for (int k = 0; k < 3; k++) {
                    const uint32_t ix = hero[kSkin + ip + 6 * t + 2 * k] | hero[kSkin + ip + 6 * t + 2 * k + 1] << 8;
                    const size_t o = kSkin + vp + size_t(ix) * 48;
                    q[k] = {F32(hero, o), F32(hero, o + 4), F32(hero, o + 8)};
                    nn.x += F32(hero, o + 16); nn.y += F32(hero, o + 20); nn.z += F32(hero, o + 24);
                }
                turn += Dot(Cross(Sub(q[1], q[0]), Sub(q[2], q[0])), nn) > 0 ? 1.0f : -1.0f;
            }
        }
    }
    // the Two Towers' model into this game's: z up -> y up, the arms along x in both, its front (y) along z; turned, not
    // mirrored (x' = d x, y' = z, z' = -d y); scaled by the arms' span; of the two ways round (front or back) the one
    // whose bones fall nearer the hero's
    float tmin[3] = {1e9f, 1e9f, 1e9f}, tmax[3] = {-1e9f, -1e9f, -1e9f};
    for (const TV& t : tv) {
        const float pp[3] = {t.p.x, t.p.y, t.p.z};
        for (int a = 0; a < 3; a++) { tmin[a] = std::min(tmin[a], pp[a]); tmax[a] = std::max(tmax[a], pp[a]); }
    }
    // scaled by the shoulders' height: the hero's, where his arms' vertices lie (out past 60% of his span), ours the
    // arms' joint; by the span when the arms were not found
    float harm = 0;
    {
        std::vector<float> ys;
        const float out = 0.6f * std::max(hmax[0], -hmin[0]);
        for (uint32_t i = 0; i < hvc; i++) {
            const size_t o = kSkin + hvp + size_t(i) * 48;
            if (std::fabs(F32(hero, o)) > out) ys.push_back(F32(hero, o + 4));
        }
        if (!ys.empty()) { std::sort(ys.begin(), ys.end()); harm = ys[ys.size() / 2]; }
    }
    const float span = tmax[0] - tmin[0], hspan = hmax[0] - hmin[0];
    if (span <= 0 || hspan <= 0) { why = "the models' sizes not understood"; return false; }
    // (ours: by the height, its feet to its head as the hero's; by the arms' span she stood a head taller, 15/11/2026)
    const float s = own && tmax[2] > tmin[2] ? (hmax[1] - hmin[1]) / (tmax[2] - tmin[2])
                  : sides && harm > 0 && shoulder > 0 ? harm / shoulder : hspan / span;
    auto place = [&](V3 p, int dir) { return V3{dir * p.x * s, p.z * s, -dir * p.y * s}; };
    std::map<int, V3> tc;
    std::map<int, int> tn;
    for (const TV& t : tv) {
        if (t.w[0] < 0.5f) continue;
        V3& c = tc[t.bone[0]];
        c.x += t.p.x; c.y += t.p.y; c.z += t.p.z;
        tn[t.bone[0]]++;
    }
    for (auto& [b, c] : tc) { c.x /= float(tn[b]); c.y /= float(tn[b]); c.z /= float(tn[b]); }
    int best_dir = 1;
    std::map<int, int> map;
    float best = 1e30f;
    for (int dir : {1, -1}) {
        std::map<int, int> m;
        float cost = 0;
        for (auto& [b, c] : tc) {
            const V3 q = place(c, dir);
            float d = 1e30f;
            for (auto& [hb, hc] : centre) {
                const V3 e = Sub(q, hc);
                const float dd = Dot(e, e);
                if (dd < d) { d = dd; m[b] = hb; }
            }
            cost += d * float(tn[b]);
        }
        if (cost < best) { best = cost; best_dir = dir; map = m; }
    }
    if (own) {   // (ours faces +y: way round -1 puts its front where the heroes' is; TTT_OWN_DIR for tests)
        char e[8] = {};
        best_dir = GetEnvironmentVariableA("TTT_OWN_DIR", e, sizeof e) && e[0] == '1' ? 1 : -1;
    }
    if (GetEnvironmentVariableA("TTT_MAP", nullptr, 0)) {   // (tests: the bones' match, to the console)
        for (auto& [b, c] : tc) {
            const V3 q = place(c, best_dir), h = centre[map[b]];
            std::printf("  bone %2d (%5d vertices) at %6.3f %6.3f %6.3f -> hero bone %2d at %6.3f %6.3f %6.3f, %.3f away\n", b, tn[b], q.x, q.y, q.z,
                        map[b], h.x, h.y, h.z, std::sqrt(Dot(Sub(q, h), Sub(q, h))));
        }
        std::printf("  way round %d, scale %.4f\n", best_dir, s);
    }
    auto bone_of = [&](int b) {   // a bone with no vertex of its own weight: the hero's nearest to its first vertex's
        auto it = map.find(b);
        return it != map.end() ? it->second : -1;
    };
    // the new first part: the hero's header, the Two Towers' vertices and triangles as one submesh drawn with
    // body_texture, then the hero's submeshes kept
    const uint32_t hdr = first - from;
    std::vector<uint8_t> part(hero.begin() + hp, hero.begin() + hp + hdr);
    std::vector<uint8_t> verts, idx;
    struct Piece { uint32_t vc, vstart, ntri, istart; std::string name; };
    std::vector<Piece> subs;
    // The weights from the hero's own (test of 13/11/2026: matched bone to bone, Saruman's and Elrond's wide sleeves
    // hung from the chest and stretched as wings): each vertex takes the bones and weights of the hero's vertices
    // nearest it (8, by the inverse of their squared distance; the two bones that weigh most), as the game's makers
    // weighted them; an arm's vertices (its sleeve's too) only from the hero's arm on that side, the others only from
    // his body. The bone to bone match stays where the hero has no vertex near
    struct HV { V3 p; int b0, b1; float w0; };
    std::vector<HV> hv;
    // (ours: the hero's cloak's vertices left out of the weights' sources: its bones swing behind him and the body's
    // vertices near it stretched into sails on the turntable, Galadriel on Legolas, 15/11/2026)
    std::vector<std::pair<size_t, size_t>> skip;
    if (own) {
        const uint32_t ns = U32(hero, hp + 0x74);
        for (uint32_t k = 0; k < ns && k < 20; k++) {
            const size_t r = hp + 0x78 + size_t(k) * 0x40;
            const std::string tn(reinterpret_cast<const char*>(&hero[r + 0x20]), strnlen(reinterpret_cast<const char*>(&hero[r + 0x20]), 16));
            // (only his body's and face's vertices: hair, its strands, the cloak hang on bones of their own that swing)
            if (tn.find("body") == std::string::npos && tn.find("face") == std::string::npos)
                skip.emplace_back(kSkin + U32(hero, r + 4), kSkin + U32(hero, r + 4) + size_t(U32(hero, r)) * 48);
        }
    }
    for (uint32_t i = 0; i < hvc; i++) {
        const size_t o = kSkin + hvp + size_t(i) * 48;
        const int b0 = hero[o + 32], b1 = hero[o + 36];
        if (b0 == 255) continue;
        bool cloak = false;
        for (const auto& sk : skip) cloak |= o >= sk.first && o < sk.second;
        if (cloak) continue;
        hv.push_back({{F32(hero, o), F32(hero, o + 4), F32(hero, o + 8)}, b0, b1 == 255 ? -1 : b1, F32(hero, o + 12)});
    }
    const float arm_x = 0.3f * std::max(hmax[0], -hmin[0]);   // out past it, the hero's arms
    // the hero's body's half width (his vertices not on his arms): past it (and a little more) one of ours is a sleeve's,
    // hanging from the arm above it, whatever bone The Two Towers gave it (test of 14/11/2026: the bottoms of Saruman's
    // sleeves, on cloth bones of his body, took the hero's hips' weights and stayed there when the arms came down)
    float body_x = 0;
    for (const HV& h : hv) if (std::fabs(h.p.x) < arm_x) body_x = std::max(body_x, std::fabs(h.p.x));
    auto is_arm = [&](const TV& t) {
        int tb = t.bone[0];
        if (t.bone[1] >= 0 && t.w[1] > t.w[0]) tb = t.bone[1];
        return tb >= 0 && tb < int(arm_side.size()) && arm_side[size_t(tb)] != 0;
    };
    // drop "SLEEVES": a wide sleeve's sheet hanging under the arm left out (Saruman's: in the hero's moves it turns with
    // the arm, a wing, and cannot fall as cloth would: test of 14/11/2026); the sleeve round the arm stays
    const bool cut_sleeves = std::find(drop.begin(), drop.end(), "SLEEVES") != drop.end();
    // drop "ONEPIECE": only the model's largest piece kept (its triangles joined by where their corners are), the others
    // left out (Elrond's scabbard at his belt: test of 14/11/2026)
    std::vector<int> piece_of(tris.size() / 3, 0);
    int main_piece = 0;
    if (std::find(drop.begin(), drop.end(), "ONEPIECE") != drop.end()) {
        std::map<std::tuple<int, int, int>, int> at;
        std::vector<int> weld(tv.size()), up;
        for (size_t i = 0; i < tv.size(); i++) {
            const auto k = std::make_tuple(int(std::lround(tv[i].p.x * 1000)), int(std::lround(tv[i].p.y * 1000)), int(std::lround(tv[i].p.z * 1000)));
            auto it = at.find(k);
            if (it == at.end()) { it = at.emplace(k, int(up.size())).first; up.push_back(int(up.size())); }
            weld[i] = it->second;
        }
        auto root = [&](int x) { while (up[size_t(x)] != x) x = up[size_t(x)] = up[size_t(up[size_t(x)])]; return x; };
        for (size_t t = 0; t + 2 < tris.size(); t += 3) {
            const int a = root(weld[tris[t]]), b = root(weld[tris[t + 1]]), c = root(weld[tris[t + 2]]);
            up[size_t(a)] = b;
            up[size_t(root(b))] = root(c);
        }
        std::map<int, int> size;
        for (size_t t = 0; t + 2 < tris.size(); t += 3) size[piece_of[t / 3] = root(weld[tris[t]])]++;
        int most = -1;
        for (auto& [p, n] : size) if (n > most) { most = n; main_piece = p; }
    }
    auto hanging = [&](V3 p) {   // (lower down only far out: the robe's hem is wider than the hero's body)
        return cut_sleeves && p.y < harm - 0.05f * hmax[1] && std::fabs(p.x) > (p.y > 0.3f * hmax[1] ? 1.15f : 1.6f) * body_x;
    };
    auto transfer = [&](const TV& t, V3 p, int& b0, int& b1, float& w0) {
        int tb = t.bone[0];
        if (t.bone[1] >= 0 && t.w[1] > t.w[0]) tb = t.bone[1];
        int side = tb >= 0 && tb < int(arm_side.size()) ? arm_side[size_t(tb)] * best_dir : 0;   // (the hero's x)
        if (!side && std::fabs(p.x) > 1.15f * body_x && p.y > 0.42f * hmax[1]) side = p.x > 0 ? 1 : -1;
        // an arm's: along the arm above all (a sleeve hangs from the piece of arm over it)
        const float across = side ? 0.08f : 1.0f;
        constexpr int K = 8;
        float bd[K];
        int bi[K];
        int n = 0;
        for (size_t j = 0; j < hv.size(); j++) {
            const float x = hv[j].p.x;
            if (side ? x * float(side) < arm_x : std::fabs(x) > 1.3f * arm_x) continue;
            const V3 e = Sub(hv[j].p, p);
            const float d = e.x * e.x + across * (e.y * e.y + e.z * e.z);
            if (n < K) { bd[n] = d; bi[n] = int(j); n++; }
            else {
                int worst = 0;
                for (int k = 1; k < K; k++) if (bd[k] > bd[worst]) worst = k;
                if (d < bd[worst]) { bd[worst] = d; bi[worst] = int(j); }
            }
        }
        if (n == 0) return false;
        std::map<int, float> wt;
        for (int k = 0; k < n; k++) {
            const HV& h = hv[size_t(bi[k])];
            const float f = 1.0f / (bd[k] + 1e-6f);
            wt[h.b0] += f * h.w0;
            if (h.b1 >= 0) wt[h.b1] += f * (1.0f - h.w0);
        }
        int a = -1, c = -1;
        for (auto& [bn, w] : wt) {
            if (a < 0 || w > wt[a]) { c = a; a = bn; }
            else if (c < 0 || w > wt[c]) c = bn;
        }
        b0 = a;
        b1 = c;
        w0 = c >= 0 ? wt[a] / (wt[a] + wt[c]) : 1.0f;
        if (w0 > 0.97f) { b1 = -1; w0 = 1.0f; }
        return true;
    };
    // ours
    {
        Piece sb{uint32_t(tv.size()), 0, 0, 0, body_texture};
        verts.resize(tv.size() * 48, 0);
        for (size_t i = 0; i < tv.size(); i++) {
            const TV& t = tv[i];
            const size_t o = i * 48;
            const V3 p = place(t.p, best_dir), n = place(t.n, best_dir);
            const float nl = std::sqrt(Dot(n, n)) > 0 ? std::sqrt(Dot(n, n)) : 1.0f;
            int b0 = bone_of(t.bone[0]), b1 = t.bone[1] >= 0 ? bone_of(t.bone[1]) : -1;
            float w0 = t.w[1] > 0 && b1 >= 0 ? t.w[0] / (t.w[0] + t.w[1]) : 1.0f;
            if (b0 < 0 && b1 >= 0) { b0 = b1; b1 = -1; w0 = 1.0f; }
            if (b0 < 0) { b0 = centre.begin()->first; w0 = 1.0f; }
            if (b1 == b0) { b1 = -1; w0 = 1.0f; }
            // (below the hips the bone to bone match stays: the hero's tunic flaps there swing in his moves, and the legs
            // that took their weights swelled: test of 14/11/2026, Elrond on Legolas)
            if (!GetEnvironmentVariableA("TTT_BONES", nullptr, 0) && (own || p.y >= 0.42f * hmax[1] || is_arm(t)))
                transfer(t, p, b0, b1, w0);   // (TTT_BONES: tests, the old match)
            if (own && GetEnvironmentVariableA("TTT_OWN_RIGID", nullptr, 0)) { b0 = hv.empty() ? b0 : hv[0].b0; b1 = -1; w0 = 1.0f; }   // (tests)
            PutF(verts, o, p.x); PutF(verts, o + 4, p.y); PutF(verts, o + 8, p.z);
            PutF(verts, o + 12, w0);
            PutF(verts, o + 16, n.x / nl * s); PutF(verts, o + 20, n.y / nl * s); PutF(verts, o + 24, n.z / nl * s);
            Put32(verts, o + 28, 0xFFFFFFFFu);
            Put32(verts, o + 32, uint32_t(b0));
            Put32(verts, o + 36, b1 >= 0 ? uint32_t(b1) : 255u);
            PutF(verts, o + 40, t.u); PutF(verts, o + 44, t.v);
        }
        // the normals as long as the hero's (they are not unit length in every model: copied from his first vertex)
        const float hn = std::sqrt(F32(hero, kSkin + hvp + 16) * F32(hero, kSkin + hvp + 16) + F32(hero, kSkin + hvp + 20) * F32(hero, kSkin + hvp + 20) +
                                   F32(hero, kSkin + hvp + 24) * F32(hero, kSkin + hvp + 24));
        for (size_t i = 0; i < tv.size(); i++)
            for (int k = 0; k < 3; k++) PutF(verts, i * 48 + 16 + 4 * k, F32(verts, i * 48 + 16 + 4 * k) / s * (hn > 0 ? hn : 1.0f));
        for (size_t t = 0; t + 2 < tris.size(); t += 3) {
            uint32_t a = tris[t], b = tris[t + 1], c = tris[t + 2];
            if (legs && std::max({F32(verts, a * 48 + 4), F32(verts, b * 48 + 4), F32(verts, c * 48 + 4)}) < legs->cut * hmax[1]) continue;
            if (piece_of[t / 3] != main_piece) continue;
            if (cut_sleeves) {
                bool cut = false;
                for (uint32_t q : {a, b, c}) cut |= hanging(V3{F32(verts, q * 48), F32(verts, q * 48 + 4), F32(verts, q * 48 + 8)});
                if (cut) continue;
            }
            const V3 pa = {F32(verts, a * 48), F32(verts, a * 48 + 4), F32(verts, a * 48 + 8)},
                     pb = {F32(verts, b * 48), F32(verts, b * 48 + 4), F32(verts, b * 48 + 8)},
                     pc = {F32(verts, c * 48), F32(verts, c * 48 + 4), F32(verts, c * 48 + 8)};
            V3 nn;
            for (uint32_t q : {a, b, c}) { nn.x += F32(verts, q * 48 + 16); nn.y += F32(verts, q * 48 + 20); nn.z += F32(verts, q * 48 + 24); }
            if ((Dot(Cross(Sub(pb, pa), Sub(pc, pa)), nn) > 0) != (turn > 0)) std::swap(b, c);
            for (uint32_t q : {a, b, c}) { idx.push_back(uint8_t(q)); idx.push_back(uint8_t(q >> 8)); }
            sb.ntri++;
        }
        // each triangle drawn from its back too: The Two Towers draws both sides, this game one (test of 13/11/2026:
        // Isildur's shoulders, one sheet each, seen through from the front)
        // (not ours: a closed model, and the doubled triangles of 9000 went past what the game draws in one submesh)
        for (size_t t = 0, n = own ? 0 : idx.size(); t + 6 <= n; t += 6) {
            const uint8_t tri[6] = {idx[t], idx[t + 1], idx[t + 4], idx[t + 5], idx[t + 2], idx[t + 3]};
            idx.insert(idx.end(), tri, tri + 6);
            sb.ntri++;
        }
        subs.push_back(sb);
    }
    // the legs (Legs)
    for (const Legs* lg = legs; lg; lg = lg->next) {
        const std::vector<uint8_t>& lm = lg->mesh ? *lg->mesh : hero;
        if (lm.size() < kSkin + 0x340 || std::memcmp(&lm[kSkin], "PCsk", 4) != 0) { why = "the legs' model not understood"; return false; }
        const size_t lp = kSkin + U32(lm, kSkin + kParts);
        float lh = 0;
        std::vector<float> zs;
        for (uint32_t s2 = 0; s2 < U32(lm, lp + 0x74) && s2 < 20; s2++) {
            const size_t r = lp + 0x78 + size_t(s2) * 0x40;
            for (uint32_t i = 0; i < U32(lm, r); i++) {
                const size_t o = kSkin + U32(lm, r + 4) + size_t(i) * 48;
                lh = std::max(lh, F32(lm, o + 4));
                if (F32(lm, o + 4) < 0.3f * hmax[1] && std::fabs(F32(lm, o)) < 0.1f * hmax[1]) zs.push_back(F32(lm, o + 8));
            }
        }
        std::sort(zs.begin(), zs.end());
        const float zmid = zs.empty() ? 0.0f : zs[zs.size() / 2];
        // the hero's legs' vertices for their bones: near the middle, low (not the tunic's flaps, out at the sides)
        std::vector<const HV*> hl;
        for (const HV& h : hv) if (lg->cloak || (h.p.y < 0.5f * hmax[1] && std::fabs(h.p.x) < 0.12f * hmax[1])) hl.push_back(&h);
        for (size_t ti = 0; ti < lg->textures.size(); ti++) {
            const std::string name = std::string(lg->prefix) + char('0' + ti);
            Piece pc{0, uint32_t(verts.size() / 48), 0, uint32_t(idx.size() / 2), name};
            for (uint32_t s2 = 0; s2 < U32(lm, lp + 0x74) && s2 < 20; s2++) {
                const size_t r = lp + 0x78 + size_t(s2) * 0x40;
                if (std::strncmp(reinterpret_cast<const char*>(&lm[r + 0x20]), lg->textures[ti].c_str(), 16)) continue;
                const uint32_t vc = U32(lm, r), vp = U32(lm, r + 4), nt = U32(lm, r + 0xC), ip = U32(lm, r + 0x10);
                if (kSkin + vp + size_t(vc) * 48 > lm.size() || kSkin + ip + size_t(nt) * 6 > lm.size()) continue;
                std::map<uint32_t, uint32_t> at;   // its vertex -> ours
                for (uint32_t t = 0; t < nt; t++) {
                    uint32_t q[3];
                    bool ok = true, leg = true;
                    for (int c = 0; c < 3; c++) {
                        q[c] = lm[kSkin + ip + 6 * t + 2 * c] | lm[kSkin + ip + 6 * t + 2 * c + 1] << 8;
                        if (q[c] >= vc) { ok = false; break; }
                        const size_t o = kSkin + vp + size_t(q[c]) * 48;
                        const float y = F32(lm, o + 4), z = F32(lm, o + 8);
                        if (y >= lg->below * lh || z < zmid - 0.07f * hmax[1] || std::fabs(F32(lm, o)) > 0.11f * hmax[1]) leg = false;   // (a cloak hangs behind and at the sides)
                    }
                    if (!ok || leg == lg->cloak) continue;
                    for (int c = 0; c < 3; c++) {
                        auto it = at.find(q[c]);
                        if (it == at.end()) {
                            const size_t o = kSkin + vp + size_t(q[c]) * 48;
                            const uint32_t n = uint32_t(verts.size() / 48);
                            verts.insert(verts.end(), lm.begin() + long(o), lm.begin() + long(o + 48));
                            // its bones: the hero's nearest leg vertices' (4, as transfer does)
                            const V3 p{F32(lm, o), F32(lm, o + 4), F32(lm, o + 8)};
                            std::map<int, float> wt;
                            const HV* best[4] = {};
                            float bd[4] = {1e30f, 1e30f, 1e30f, 1e30f};
                            for (const HV* h : hl) {
                                const V3 e = Sub(h->p, p);
                                const float d = Dot(e, e);
                                int worst = 0;
                                for (int k = 1; k < 4; k++) if (bd[k] > bd[worst]) worst = k;
                                if (d < bd[worst]) { bd[worst] = d; best[worst] = h; }
                            }
                            for (int k = 0; k < 4; k++) {
                                if (!best[k]) continue;
                                const float f = 1.0f / (bd[k] + 1e-6f);
                                wt[best[k]->b0] += f * best[k]->w0;
                                if (best[k]->b1 >= 0) wt[best[k]->b1] += f * (1.0f - best[k]->w0);
                            }
                            int b0 = -1, b1 = -1;
                            for (auto& [bn, w] : wt) {
                                if (b0 < 0 || w > wt[b0]) { b1 = b0; b0 = bn; }
                                else if (b1 < 0 || w > wt[b1]) b1 = bn;
                            }
                            float w0 = b1 >= 0 ? wt[b0] / (wt[b0] + wt[b1]) : 1.0f;
                            if (w0 > 0.97f) { b1 = -1; w0 = 1.0f; }
                            const size_t to = size_t(n) * 48;
                            PutF(verts, to + 12, w0);
                            Put32(verts, to + 32, uint32_t(b0 < 0 ? 0 : b0));
                            Put32(verts, to + 36, b1 >= 0 ? uint32_t(b1) : 255u);
                            it = at.emplace(q[c], n).first;
                            pc.vc++;
                        }
                        const uint32_t v = it->second - pc.vstart;   // (a submesh's indices count from its first vertex)
                        idx.push_back(uint8_t(v));
                        idx.push_back(uint8_t(v >> 8));
                    }
                    pc.ntri++;
                }
            }
            if (pc.ntri) subs.push_back(pc);
        }
        if (verts.size() / 48 > 65535) { why = "too many vertices with the legs"; return false; }
    }
    if (subs.size() > 20) { why = "too many submeshes with the legs"; return false; }
    // the hero's kept
    const uint32_t nsub = U32(hero, hp + 0x74);
    for (uint32_t k = 0; k < nsub && k < 20; k++) {
        const size_t r = hp + 0x78 + size_t(k) * 0x40;
        const std::string name(reinterpret_cast<const char*>(&hero[r + 0x20]), strnlen(reinterpret_cast<const char*>(&hero[r + 0x20]), 16));
        if (std::find(keep.begin(), keep.end(), name) == keep.end()) continue;
        const uint32_t vc = U32(hero, r), vp = U32(hero, r + 4), ntri = U32(hero, r + 0xC), ip = U32(hero, r + 0x10);
        if (kSkin + vp + size_t(vc) * 48 > hero.size() || kSkin + ip + size_t(ntri) * 6 > hero.size()) continue;
        Piece sb{vc, uint32_t(verts.size() / 48), ntri, uint32_t(idx.size() / 2), name};
        verts.insert(verts.end(), hero.begin() + kSkin + vp, hero.begin() + kSkin + vp + size_t(vc) * 48);
        idx.insert(idx.end(), hero.begin() + kSkin + ip, hero.begin() + kSkin + ip + size_t(ntri) * 6);
        subs.push_back(sb);
    }
    // the weapon: in the first part, where the sword's part (weapon->replaces, its first submesh) is; drawn with the
    // sword's texture (weapon_texture, made the weapon's by WeaponTexture); the sword's own part made a point below
    weapon_texture.clear();
    if (weapon) {
        const uint32_t np = U32(hero, kSkin + 0x18);
        for (uint32_t k = 1; k < np && k < 32; k++) {
            if (std::strncmp(reinterpret_cast<const char*>(&hero[kSkin + 0x9C + k * 16]), weapon->replaces, 16)) continue;
            const size_t pp = kSkin + U32(hero, kSkin + kParts + k * 4), r = pp + 0x78;
            if (r + 0x40 > hero.size() || U32(hero, pp + 0x74) == 0) break;
            const uint32_t vc = U32(hero, r), vp = U32(hero, r + 4);
            if (kSkin + vp + size_t(vc) * 48 > hero.size()) break;
            const std::string tex(reinterpret_cast<const char*>(&hero[r + 0x20]), strnlen(reinterpret_cast<const char*>(&hero[r + 0x20]), 16));
            if (!AddWeapon(*weapon, hero, hvp, hvc, vp, vc, s, turn, tex, verts, idx, why)) return false;
            subs.push_back(Piece{weapon_vc, uint32_t(verts.size() / 48) - weapon_vc, weapon_tri, uint32_t(idx.size() / 2) - weapon_tri * 3, tex});
            weapon_texture = tex;
            break;
        }
    }
    if (subs.size() > 20) { why = "too many submeshes"; return false; }
    // the part's places (from the skin): the header, the vertices, the indices
    const uint32_t vplace = from + hdr, iplace = vplace + uint32_t(verts.size());
    for (size_t r = 0x74; r < hdr && r < 0x78 + 20 * 0x40; r++) part[r] = 0;
    Put32(part, 0x4C, uint32_t(idx.size() / 2));
    Put32(part, 0x50, iplace);
    Put32(part, 0x54, uint32_t(idx.size()));
    Put32(part, 0x58, uint32_t(verts.size() / 48));
    Put32(part, 0x5C, vplace);
    Put32(part, 0x60, uint32_t(verts.size()));
    Put32(part, 0x74, uint32_t(subs.size()));
    for (size_t k = 0; k < subs.size(); k++) {
        const size_t r = 0x78 + k * 0x40;
        Put32(part, r, subs[k].vc);
        Put32(part, r + 4, vplace + subs[k].vstart * 48);
        Put32(part, r + 8, 0x30);
        Put32(part, r + 0xC, subs[k].ntri);
        Put32(part, r + 0x10, iplace + subs[k].istart * 2);
        Put32(part, r + 0x14, subs[k].ntri * 6);
        Put32(part, r + 0x18, 0xFF000000u);
        std::memcpy(&part[r + 0x20], subs[k].name.c_str(), std::min<size_t>(subs[k].name.size(), 15));
    }
    part.insert(part.end(), verts.begin(), verts.end());
    part.insert(part.end(), idx.begin(), idx.end());
    while (part.size() % 16) part.push_back(0);
    // the model: the hero's up to his first part, the new part, then his other parts
    std::vector<uint8_t> m(hero.begin(), hero.begin() + hp);
    m.insert(m.end(), part.begin(), part.end());
    const uint32_t n = U32(hero, kSkin + 0x18);
    std::vector<std::string> others;
    for (uint32_t k = 1; k < n && k < 32; k++) {
        const std::string name(reinterpret_cast<const char*>(&hero[kSkin + 0x9C + k * 16]), strnlen(reinterpret_cast<const char*>(&hero[kSkin + 0x9C + k * 16]), 16));
        if (std::find(drop.begin(), drop.end(), name) == drop.end()) others.push_back(name);
    }
    for (uint32_t k = 1; k < 32; k++) { Put32(m, kSkin + kParts + k * 4, 0); std::memset(&m[kSkin + 0x9C + k * 16], 0, 16); }
    Put32(m, kSkin + 0x18, 1);
    Put32(m, kSkin + 8, uint32_t(m.size() - kSkin));
    if (!eowyn::AppendParts(m, hero, others)) { why = "the hero's other parts could not be added"; return false; }
    // the sword's part kept (the game may look for it by name) but all its vertices at one point: nothing drawn
    if (!weapon_texture.empty()) {
        const uint32_t np = U32(m, kSkin + 0x18);
        for (uint32_t k = 1; k < np && k < 32; k++) {
            if (std::strncmp(reinterpret_cast<const char*>(&m[kSkin + 0x9C + k * 16]), weapon->replaces, 16)) continue;
            const size_t pp = kSkin + U32(m, kSkin + kParts + k * 4);
            for (uint32_t sn = 0; sn < U32(m, pp + 0x74) && sn < 20; sn++) {
                const size_t r = pp + 0x78 + size_t(sn) * 0x40;
                const uint32_t vc = U32(m, r), vp = U32(m, r + 4);
                if (!vc || kSkin + vp + size_t(vc) * 48 > m.size()) continue;
                for (uint32_t i = 1; i < vc; i++) std::memcpy(&m[kSkin + vp + size_t(i) * 48], &m[kSkin + vp], 12);
            }
        }
    }
    out.swap(m);
    return true;
}

namespace {
// A Two Towers texture not DXT1: its NV2A format word (+0x38, its colour format in bits 8-15) says how its texels are
// kept, swizzled (in Morton order: x's and y's bits in turn): 0x02 A1R5G5B5, 0x03 X1R5G5B5, 0x04 A4R4G4B4, 0x05 R5G6B5,
// 0x06 A8R8G8B8, 0x07 X8R8G8B8 (Saruman's, Orthanc's: 0x02). Its first picture as RGBA, or empty
std::vector<uint8_t> SwizzledRgba(const std::vector<uint8_t>& tt, uint32_t w, uint32_t h) {
    const unsigned f = (U32(tt, 0x38) >> 8) & 0xFF;
    const int bpp = f >= 0x02 && f <= 0x05 ? 2 : f == 0x06 || f == 0x07 ? 4 : 0;
    if (!bpp || w != h || (w & (w - 1)) || w < 4 || w > 1024 || 0x80 + size_t(w) * h * bpp > tt.size()) return {};
    std::vector<uint8_t> o(size_t(w) * h * 4);
    for (uint32_t y = 0; y < h; y++)
        for (uint32_t x = 0; x < w; x++) {
            uint32_t at = 0;
            for (uint32_t bit = 0, m = 1; m < w; bit++, m <<= 1) at |= ((x & m) ? 1u : 0u) << (2 * bit) | ((y & m) ? 1u : 0u) << (2 * bit + 1);
            const size_t src = 0x80 + size_t(at) * bpp;
            uint8_t* d = &o[(size_t(y) * w + x) * 4];
            if (bpp == 4) { d[0] = tt[src + 2]; d[1] = tt[src + 1]; d[2] = tt[src]; d[3] = f == 0x06 ? tt[src + 3] : 255; continue; }
            const unsigned v = tt[src] | tt[src + 1] << 8;
            if (f == 0x05) { d[0] = uint8_t((v >> 11 & 31) * 255 / 31); d[1] = uint8_t((v >> 5 & 63) * 255 / 63); d[2] = uint8_t((v & 31) * 255 / 31); d[3] = 255; }
            else if (f == 0x04) { d[0] = uint8_t((v >> 8 & 15) * 17); d[1] = uint8_t((v >> 4 & 15) * 17); d[2] = uint8_t((v & 15) * 17); d[3] = uint8_t((v >> 12) * 17); }
            else { d[0] = uint8_t((v >> 10 & 31) * 255 / 31); d[1] = uint8_t((v >> 5 & 31) * 255 / 31); d[2] = uint8_t((v & 31) * 255 / 31); d[3] = f == 0x02 && !(v & 0x8000) ? 0 : 255; }
        }
    return o;
}
// an RGBA picture at w x h, each texel the average of those it covers
std::vector<uint8_t> Shrunk(const std::vector<uint8_t>& src, uint32_t sw, uint32_t sh, uint32_t w, uint32_t h) {
    std::vector<uint8_t> o(size_t(w) * h * 4);
    for (uint32_t y = 0; y < h; y++)
        for (uint32_t x = 0; x < w; x++) {
            const uint32_t x0 = x * sw / w, x1 = std::max(x0 + 1, (x + 1) * sw / w), y0 = y * sh / h, y1 = std::max(y0 + 1, (y + 1) * sh / h);
            unsigned sum[4] = {}, n = 0;
            for (uint32_t yy = y0; yy < y1; yy++)
                for (uint32_t xx = x0; xx < x1; xx++, n++)
                    for (int k = 0; k < 4; k++) sum[k] += src[(size_t(yy) * sw + xx) * 4 + k];
            for (int k = 0; k < 4; k++) o[(size_t(y) * w + x) * 4 + k] = uint8_t(sum[k] / n);
        }
    return o;
}
}  // namespace

std::vector<uint8_t> MakeXb(const std::vector<uint8_t>& rgba, int w, int h) {
    std::vector<uint8_t> out(0x80, 0);
    out[0] = 'x'; out[1] = 'b';
    Put32(out, 4, uint32_t(w)); Put32(out, 8, uint32_t(h)); Put32(out, 0xC, 0x11);
    std::vector<uint8_t> cur = rgba;
    uint32_t cw = uint32_t(w), ch = uint32_t(h);
    while (cw >= 4 && ch >= 4) {
        const std::vector<uint8_t> dxt = scx::EncodeDxt1(cur, int(cw), int(ch));
        out.insert(out.end(), dxt.begin(), dxt.end());
        if (cw == 4 || ch == 4) break;
        cur = Shrunk(cur, cw, ch, cw / 2, ch / 2);
        cw /= 2; ch /= 2;
    }
    return out;
}

bool BuildTextures(const std::vector<uint8_t>& tt, const std::vector<uint8_t>& pack, const char* body_texture,
                   std::vector<uint8_t>& out, std::string& why) {
    if (tt.size() >= 0x88 && tt[0] == 'x' && tt[1] == 'b' && (U32(tt, 0xC) & 0xFF) != 0x11) {
        // not DXT1: its texels (swizzled) made the hero's texture's pictures, each from the first
        const uint32_t w = U32(tt, 4), h = U32(tt, 8);
        std::vector<uint8_t> rgba = SwizzledRgba(tt, w, h);
        // its transparent texels (the end of Saruman's beard: 2659 of them) given their neighbours' colour and made
        // opaque: this game drew them black on his chest
        for (int pass = 0; pass < 64; pass++) {
            bool left = false;
            std::vector<uint8_t> next = rgba;
            for (uint32_t y = 0; y < h; y++)
                for (uint32_t x = 0; x < w; x++) {
                    uint8_t* q = &next[(size_t(y) * w + x) * 4];
                    if (rgba[(size_t(y) * w + x) * 4 + 3] >= 128) continue;
                    unsigned sum[3] = {}, n = 0;
                    for (int dy = -1; dy <= 1; dy++)
                        for (int dx = -1; dx <= 1; dx++) {
                            const int xx = int(x) + dx, yy = int(y) + dy;
                            if (xx < 0 || yy < 0 || xx >= int(w) || yy >= int(h)) continue;
                            const uint8_t* r = &rgba[(size_t(yy) * w + size_t(xx)) * 4];
                            if (r[3] < 128) continue;
                            for (int k = 0; k < 3; k++) sum[k] += r[k];
                            n++;
                        }
                    if (!n) { left = true; continue; }
                    for (int k = 0; k < 3; k++) q[k] = uint8_t(sum[k] / n);
                    q[3] = 255;
                }
            rgba.swap(next);
            if (!left) break;
        }
        for (size_t i = 3; i < rgba.size(); i += 4) rgba[i] = 255;
        scx::Texture t;
        if (rgba.empty()) { why = "the Two Towers texture in a format not read"; return false; }
        if (!scx::FindTexture(pack, body_texture, t) || !scx::IsDxt1(t.format)) { why = std::string("the hero's texture ") + body_texture + " not found"; return false; }
        const uint16_t count = uint16_t(pack[0x12] | pack[0x13] << 8);
        size_t entry = 0;
        for (uint16_t k = 0; k < count; k++) {
            const size_t e = 0x20 + size_t(k) * 0x50;
            if (strnlen(reinterpret_cast<const char*>(&pack[e]), 8) == std::strlen(body_texture) && !std::memcmp(&pack[e], body_texture, std::strlen(body_texture))) entry = e;
        }
        const size_t data = t.at - U32(pack, entry + 8);
        out = pack;
        uint32_t mw = uint32_t(t.w), mh = uint32_t(t.h);
        for (int level = 0; level < 4 && mw >= 4 && mh >= 4; level++, mw /= 2, mh /= 2) {
            const size_t bytes = size_t(mw / 4) * (mh / 4) * 8;
            const uint32_t place = U32(pack, entry + 8 + 12 * level), size16 = U32(pack, entry + 8 + 12 * level + 4);
            if ((level > 0 && (place == 0 || size16 == 0)) || data + place + bytes > out.size()) break;
            const std::vector<uint8_t> dxt = scx::EncodeDxt1(Shrunk(rgba, w, h, mw, mh), int(mw), int(mh));
            if (dxt.size() == bytes) std::memcpy(&out[data + place], dxt.data(), bytes);
        }
        return true;
    }
    if (tt.size() < 0x88 || tt[0] != 'x' || tt[1] != 'b' || (U32(tt, 0xC) & 0xFF) != 0x11) { why = "the Two Towers texture not DXT1"; return false; }
    const uint32_t w = U32(tt, 4), h = U32(tt, 8);
    scx::Texture t;
    if (!scx::FindTexture(pack, body_texture, t) || !scx::IsDxt1(t.format)) { why = std::string("the hero's texture ") + body_texture + " not found"; return false; }
    // its pictures from the one as large as the hero's (the menu's are 128 x 128: the second)
    size_t src = 0x80;
    uint32_t mw = w, mh = h;
    while ((mw != uint32_t(t.w) || mh != uint32_t(t.h)) && mw > 4 && mh > 4) {
        src += size_t((mw + 3) / 4) * ((mh + 3) / 4) * 8;
        mw /= 2;
        mh /= 2;
    }
    if (mw != uint32_t(t.w) || mh != uint32_t(t.h)) { why = "the textures' sizes differ"; return false; }
    // its entry: the pictures at +8 (12 bytes each: place in the data after TXDA + 8, size / 16, ...)
    const uint16_t count = uint16_t(pack[0x12] | pack[0x13] << 8);
    size_t entry = 0;
    for (uint16_t k = 0; k < count; k++) {
        const size_t e = 0x20 + size_t(k) * 0x50;
        if (strnlen(reinterpret_cast<const char*>(&pack[e]), 8) == std::strlen(body_texture) && !std::memcmp(&pack[e], body_texture, std::strlen(body_texture))) entry = e;
    }
    const size_t data = t.at - U32(pack, entry + 8);
    out = pack;
    for (int level = 0; level < 4; level++) {
        const size_t bytes = size_t(std::max(1u, (mw + 3) / 4)) * std::max(1u, (mh + 3) / 4) * 8;
        const uint32_t place = U32(pack, entry + 8 + 12 * level), size16 = U32(pack, entry + 8 + 12 * level + 4);
        if (level > 0 && (place == 0 || size16 == 0)) break;
        if (src + bytes > tt.size() || data + place + bytes > out.size()) break;
        std::memcpy(&out[data + place], &tt[src], bytes);
        src += bytes;
        mw = std::max(1u, mw / 2);
        mh = std::max(1u, mh / 2);
    }
    return true;
}

namespace {
bool WeaponTexture(const std::vector<uint8_t>& tt, std::vector<uint8_t>& pack, const char* name, std::string& why) {
    if (tt.size() < 0x88 || tt[0] != 'x' || tt[1] != 'b' || (U32(tt, 0xC) & 0xFF) != 0x11) { why = "the weapon's texture not DXT1"; return false; }
    const uint32_t w = U32(tt, 4), h = U32(tt, 8);
    if (w < 4 || h < 4 || w > 1024 || h > 1024 || 0x80 + size_t(w / 4) * (h / 4) * 8 > tt.size()) { why = "the weapon's texture not understood"; return false; }
    const std::vector<uint8_t> rgba = scx::DecodeDxt(&tt[0x80], int(w), int(h), 1);
    scx::Texture t;
    if (!scx::FindTexture(pack, name, t) || !scx::IsDxt1(t.format)) { why = std::string("the hero's texture ") + name + " not found"; return false; }
    const uint16_t count = uint16_t(pack[0x12] | pack[0x13] << 8);
    size_t entry = 0;
    for (uint16_t k = 0; k < count; k++) {
        const size_t e = 0x20 + size_t(k) * 0x50;
        if (strnlen(reinterpret_cast<const char*>(&pack[e]), 8) == std::strlen(name) && !std::memcmp(&pack[e], name, std::strlen(name))) entry = e;
    }
    if (!entry) { why = std::string("the hero's texture ") + name + " not found"; return false; }
    const size_t data = t.at - U32(pack, entry + 8);
    uint32_t mw = uint32_t(t.w), mh = uint32_t(t.h);
    for (int level = 0; level < 4 && mw >= 4 && mh >= 4; level++, mw /= 2, mh /= 2) {
        const size_t bytes = size_t(mw / 4) * (mh / 4) * 8;
        const uint32_t place = U32(pack, entry + 8 + 12 * level), size16 = U32(pack, entry + 8 + 12 * level + 4);
        if ((level > 0 && (place == 0 || size16 == 0)) || data + place + bytes > pack.size()) break;
        const std::vector<uint8_t> dxt = scx::EncodeDxt1(Shrunk(rgba, w, h, mw, mh), int(mw), int(mh));
        if (dxt.size() == bytes) std::memcpy(&pack[data + place], dxt.data(), bytes);
    }
    return true;
}

// the first resource of a type whose data starts with a name (a model's, at 0x31C) or holds a texture so named
bool FindRes(const std::vector<uint8_t>& file, const char* type, const char* name, std::vector<uint8_t>& out, size_t& index) {
    auto res = scx::Read(file);
    for (size_t i = 0; i < res.size(); i++) {
        if (res[i].type != type) continue;
        std::vector<uint8_t> d;
        if (!scx::Data(file, res[i], d)) continue;
        scx::Texture tx;
        const bool hit = std::string(type) == "scbm" ? d.size() > 0x330 && !std::strncmp(reinterpret_cast<const char*>(&d[0x31C]), name, std::strlen(name))
                                                     : scx::FindTexture(d, name, tx);
        if (hit) { out.swap(d); index = i; return true; }
    }
    return false;
}

// the texels a PC model's triangles cover in a texture `name` (w x h, its uv repeated), those of the part `part` in
// `mine`, those of every other part (but the shadow's, "05": no uv) in `others`
void CoverTexels(const std::vector<uint8_t>& m, const char* part, const char* name, int w, int h, std::vector<uint8_t>& mine,
                 std::vector<uint8_t>& others) {
    mine.assign(size_t(w) * h, 0);
    others.assign(size_t(w) * h, 0);
    if (m.size() < kSkin + 0x340) return;
    const uint32_t n = std::min<uint32_t>(U32(m, kSkin + 0x18), 32);
    for (uint32_t k = 0; k < n; k++) {
        const size_t p = kSkin + U32(m, kSkin + kParts + k * 4);
        if (p + 0x78 > m.size() || U32(m, p + 0x10)) continue;   // (the shadow's)
        const bool is = !std::strncmp(reinterpret_cast<const char*>(&m[kSkin + 0x9C + k * 16]), part, 16);
        std::vector<uint8_t>& to = is ? mine : others;
        for (uint32_t s = 0; s < std::min<uint32_t>(U32(m, p + 0x74), 20); s++) {
            const size_t r = p + 0x78 + size_t(s) * 0x40;
            if (std::strncmp(reinterpret_cast<const char*>(&m[r + 0x20]), name, 16)) continue;
            const uint32_t vc = U32(m, r), vp = U32(m, r + 4), nt = U32(m, r + 0xC), ip = U32(m, r + 0x10);
            if (kSkin + vp + size_t(vc) * 48 > m.size() || kSkin + ip + size_t(nt) * 6 > m.size()) continue;
            for (uint32_t t = 0; t < nt; t++) {
                float X[3], Y[3];
                bool ok = true;
                for (int c = 0; c < 3; c++) {
                    const uint32_t ix = m[kSkin + ip + 6 * t + 2 * c] | m[kSkin + ip + 6 * t + 2 * c + 1] << 8;
                    if (ix >= vc) { ok = false; break; }
                    X[c] = F32(m, kSkin + vp + size_t(ix) * 48 + 40) * w;   // (as they are: a staff's uv goes round its
                    Y[c] = F32(m, kSkin + vp + size_t(ix) * 48 + 44) * h;   //  texture three times)
                }
                if (!ok) continue;
                const float ox = std::floor(std::min({X[0], X[1], X[2]}) / w) * w, oy = std::floor(std::min({Y[0], Y[1], Y[2]}) / h) * h;
                for (int c = 0; c < 3; c++) { X[c] -= ox; Y[c] -= oy; }   // (from the first repeat it is in)
                const float area = (X[1] - X[0]) * (Y[2] - Y[0]) - (X[2] - X[0]) * (Y[1] - Y[0]);
                const int x0 = std::max(-1, int(std::floor(std::min({X[0], X[1], X[2]}))) - 1), x1 = std::min(8 * w, int(std::ceil(std::max({X[0], X[1], X[2]}))) + 1);
                const int y0 = std::max(-1, int(std::floor(std::min({Y[0], Y[1], Y[2]}))) - 1), y1 = std::min(8 * h, int(std::ceil(std::max({Y[0], Y[1], Y[2]}))) + 1);
                for (int y = y0; y <= y1; y++)
                    for (int x = x0; x <= x1; x++) {
                        bool in = false;   // the texel's middle in it, or the triangle thinner than a texel there
                        if (std::fabs(area) > 1e-6f) {
                            const float px = x + 0.5f, py = y + 0.5f;
                            const float a = ((X[1] - px) * (Y[2] - py) - (X[2] - px) * (Y[1] - py)) / area;
                            const float b = ((X[2] - px) * (Y[0] - py) - (X[0] - px) * (Y[2] - py)) / area;
                            const float e = 1.5f / std::max(1.0f, std::sqrt(std::fabs(area)));   // (a margin of about a texel)
                            in = a >= -e && b >= -e && 1 - a - b >= -e;
                        }
                        if (in) to[size_t(((y % h) + h) % h) * w + size_t(((x % w) + w) % w)] = 1;
                    }
            }
        }
    }
}

// Tint: each picture of the texture (its mipmaps too) with the part's texels coloured
void TintPart(std::vector<uint8_t>& pack, const std::vector<uint8_t>& mesh, const Tint& tint) {
    scx::Texture t;
    if (!scx::FindTexture(pack, tint.texture, t) || !scx::IsDxt1(t.format)) return;
    const uint16_t count = uint16_t(pack[0x12] | pack[0x13] << 8);
    size_t entry = 0;
    for (uint16_t k = 0; k < count; k++) {
        const size_t e = 0x20 + size_t(k) * 0x50;
        if (strnlen(reinterpret_cast<const char*>(&pack[e]), 8) == std::strlen(tint.texture) && !std::memcmp(&pack[e], tint.texture, std::strlen(tint.texture))) entry = e;
    }
    if (!entry) return;
    const size_t data = t.at - U32(pack, entry + 8);
    int w = t.w, h = t.h;
    for (int level = 0; level < 4 && w >= 4 && h >= 4; level++, w /= 2, h /= 2) {
        const uint32_t place = U32(pack, entry + 8 + 12 * level), size16 = U32(pack, entry + 8 + 12 * level + 4);
        const size_t bytes = size_t(w / 4) * (h / 4) * 8;
        if ((level > 0 && (place == 0 || size16 == 0)) || data + place + bytes > pack.size()) break;
        std::vector<uint8_t> mine, others;
        CoverTexels(mesh, tint.part, tint.texture, w, h, mine, others);
        std::vector<uint8_t> px = scx::DecodeDxt(&pack[data + place], w, h, t.format);
        for (int i = 0; i < w * h; i++) {
            if (!mine[i] || others[i] || px[size_t(i) * 4 + 3] < 128) continue;
            uint8_t* q = &px[size_t(i) * 4];
            const float l = (0.30f * q[0] + 0.59f * q[1] + 0.11f * q[2]) / 255.0f, k = std::pow(l, 1.3f);
            q[0] = uint8_t(std::min(255.0f, tint.r * k));
            q[1] = uint8_t(std::min(255.0f, tint.g * k));
            q[2] = uint8_t(std::min(255.0f, tint.b * k));
        }
        const std::vector<uint8_t> dxt = scx::EncodeDxt1(px, w, h);
        if (dxt.size() == bytes) std::memcpy(&pack[data + place], dxt.data(), bytes);
    }
}
}  // namespace

bool BuildHeroFile(const std::vector<uint8_t>& hero_file, const char* hero_mesh, const char* body_texture, const std::vector<std::string>& keep,
                   const std::vector<uint8_t>& tm, const std::vector<uint8_t>& ta, const std::vector<uint8_t>& tt,
                   std::vector<uint8_t>& out, std::string& why, const Tint* tint, const std::vector<std::string>& drop, const Legs* legs,
                   const Weapon* weapon) {
    std::vector<uint8_t> mesh, pack, m2, p2;
    size_t mi = 0, pi = 0;
    if (!FindRes(hero_file, "scbm", hero_mesh, mesh, mi) || !FindRes(hero_file, "txfs", body_texture, pack, pi)) {
        why = "the hero's model or texture not found";
        return false;
    }
    if (!BuildMesh(tm, ta, mesh, body_texture, keep, m2, why, drop, legs, weapon) || !BuildTextures(tt, pack, body_texture, p2, why)) return false;
    if (weapon && !weapon_texture.empty() && !WeaponTexture(weapon->texture, p2, weapon_texture.c_str(), why)) return false;
    if (tint) TintPart(p2, mesh, *tint);
    for (const Legs* lg = legs; lg; lg = lg->next)
        if (!AddLegTextures(p2, pack, *lg)) { why = "the legs' textures not added"; return false; }
    auto res = scx::Read(hero_file);
    std::vector<std::pair<size_t, const std::vector<uint8_t>*>> replace = {{mi, &m2}, {pi, &p2}};
    std::sort(replace.begin(), replace.end());
    out = scx::Rebuild(hero_file, res, replace);
    if (out.empty()) why = "the file could not be put together";
    return !out.empty();
}

bool BuildFigure(const std::vector<uint8_t>& fro03, const char* menu_mesh, const char* body_texture, const std::vector<std::string>& keep,
                 const std::vector<uint8_t>& tm, const std::vector<uint8_t>& ta, const std::vector<uint8_t>& tt,
                 std::vector<uint8_t>& mesh, std::vector<uint8_t>& textures, std::string& why, const Tint* tint,
                 const std::vector<std::string>& drop, const Legs* legs, const Weapon* weapon) {
    std::vector<uint8_t> m, p;
    size_t mi = 0, pi = 0;
    if (!FindRes(fro03, "scbm", menu_mesh, m, mi) || !FindRes(fro03, "txfs", body_texture, p, pi)) {
        why = "the menu's figure or its textures not found";
        return false;
    }
    if (!BuildMesh(tm, ta, m, body_texture, keep, mesh, why, drop, legs, weapon) || !BuildTextures(tt, p, body_texture, textures, why)) return false;
    if (weapon && !weapon_texture.empty() && !WeaponTexture(weapon->texture, textures, weapon_texture.c_str(), why)) return false;
    if (tint) TintPart(textures, m, *tint);
    for (const Legs* lg = legs; lg; lg = lg->next)
        if (!AddLegTextures(textures, p, *lg)) { why = "the legs' textures not added"; return false; }
    return true;
}

bool PcModel(const std::vector<uint8_t>& file, const char* name, std::vector<uint8_t>& mesh, std::vector<uint8_t>& pack) {
    size_t i = 0;
    if (!FindRes(file, "scbm", name, mesh, i)) return false;
    // its pack: the first that has the texture its first part's first submesh draws with
    const size_t p = kSkin + U32(mesh, kSkin + kParts);
    if (p + 0x78 + 0x30 > mesh.size()) return false;
    const std::string tex(reinterpret_cast<const char*>(&mesh[p + 0x78 + 0x20]), strnlen(reinterpret_cast<const char*>(&mesh[p + 0x78 + 0x20]), 16));
    return FindRes(file, "txfs", tex.c_str(), pack, i);
}

bool AddLegTextures(std::vector<uint8_t>& pack, const std::vector<uint8_t>& own, const Legs& legs) {
    const std::vector<uint8_t>& from = legs.pack ? *legs.pack : own;
    for (size_t ti = 0; ti < legs.textures.size(); ti++) {
        std::vector<uint8_t> more = scx::AddTextures(pack, from, {legs.textures[ti]});
        if (more.empty()) return false;
        // the copy, last of the pack's: renamed, its pictures coloured (as the armour: its light kept, about its mean)
        const uint16_t count = uint16_t(more[0x12] | more[0x13] << 8);
        const size_t e = 0x20 + size_t(count - 1) * 0x50;
        const std::string name = std::string(legs.prefix) + char('0' + ti);
        std::memset(&more[e], 0, 8);
        std::memcpy(&more[e], name.c_str(), std::min<size_t>(name.size(), 8));
        scx::Texture t;
        if (!scx::FindTexture(more, name.c_str(), t) || !scx::IsDxt1(t.format)) { pack.swap(more); continue; }
        const size_t data = t.at - U32(more, e + 8);
        int w = t.w, h = t.h;
        float mean = -1;
        for (int level = 0; level < 4 && w >= 4 && h >= 4; level++, w /= 2, h /= 2) {
            const uint32_t place = U32(more, e + 8 + 12 * level), size16 = U32(more, e + 8 + 12 * level + 4);
            const size_t bytes = size_t(w / 4) * (h / 4) * 8;
            if ((level > 0 && (place == 0 || size16 == 0)) || data + place + bytes > more.size()) break;
            std::vector<uint8_t> px = scx::DecodeDxt(&more[data + place], w, h, t.format);
            if (mean < 0) {
                double s = 0;
                for (size_t i = 0; i + 3 < px.size(); i += 4) s += 0.30 * px[i] + 0.59 * px[i + 1] + 0.11 * px[i + 2];
                mean = float(s / (px.size() / 4)) / 255.0f;
                if (mean < 0.05f) mean = 0.05f;
            }
            for (size_t i = 0; i + 3 < px.size(); i += 4) {
                const float l = (0.30f * px[i] + 0.59f * px[i + 1] + 0.11f * px[i + 2]) / 255.0f / mean;
                px[i] = uint8_t(std::min(255.0f, legs.r * l));
                px[i + 1] = uint8_t(std::min(255.0f, legs.g * l));
                px[i + 2] = uint8_t(std::min(255.0f, legs.b * l));
            }
            const std::vector<uint8_t> dxt = scx::EncodeDxt1(px, w, h);
            if (dxt.size() == bytes) std::memcpy(&more[data + place], dxt.data(), bytes);
        }
        pack.swap(more);
    }
    return true;
}

// --- inflate (RFC 1951), for the European disc's compressed levels (below): a plain decoder of the stored, fixed and
// dynamic Huffman blocks, after Mark Adler's puff.c (the way, not its code). Returns false on bad data.
namespace {
struct Inflate {
    const uint8_t* in; size_t n, pos = 0; uint32_t bitbuf = 0; int bitcnt = 0; std::vector<uint8_t>* out; bool bad = false;
    int bits(int need) {
        uint32_t v = bitbuf;
        while (bitcnt < need) {
            if (pos >= n) { bad = true; return 0; }
            v |= uint32_t(in[pos++]) << bitcnt; bitcnt += 8;
        }
        bitbuf = v >> need; bitcnt -= need;
        return int(v & ((1u << need) - 1));
    }
    struct Huff { short count[16]; short symbol[320]; };
    static bool build(Huff& h, const short* length, int n) {
        for (int i = 0; i < 16; i++) h.count[i] = 0;
        for (int i = 0; i < n; i++) h.count[length[i]]++;
        if (h.count[0] == n) return true;
        int left = 1;
        for (int len = 1; len < 16; len++) { left <<= 1; left -= h.count[len]; if (left < 0) return false; }
        short offs[16]; offs[1] = 0;
        for (int len = 1; len < 15; len++) offs[len + 1] = short(offs[len] + h.count[len]);
        for (int i = 0; i < n; i++) if (length[i]) h.symbol[offs[length[i]]++] = short(i);
        return true;
    }
    int decode(const Huff& h) {
        int code = 0, first = 0, index = 0;
        for (int len = 1; len < 16; len++) {
            code |= bits(1);
            if (bad) return -1;
            const int count = h.count[len];
            if (code - count < first) return h.symbol[index + (code - first)];
            index += count; first += count; first <<= 1; code <<= 1;
        }
        bad = true;
        return -1;
    }
    bool codes(const Huff& lencode, const Huff& distcode) {
        static const short lbase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
        static const short lext[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
        static const short dbase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073,
                                         4097, 6145, 8193, 12289, 16385, 24577 };
        static const short dext[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
        for (;;) {
            int sym = decode(lencode);
            if (sym < 0) return false;
            if (sym < 256) { out->push_back(uint8_t(sym)); continue; }
            if (sym == 256) return true;
            sym -= 257;
            if (sym >= 29) return false;
            const int len = lbase[sym] + bits(lext[sym]);
            const int ds = decode(distcode);
            if (ds < 0 || ds >= 30) return false;
            const size_t dist = size_t(dbase[ds] + bits(dext[ds]));
            if (bad || dist > out->size()) return false;
            const size_t from = out->size() - dist;
            for (int i = 0; i < len; i++) out->push_back((*out)[from + i]);
        }
    }
    bool run() {
        int last;
        do {
            last = bits(1);
            const int type = bits(2);
            if (bad) return false;
            if (type == 0) {   // stored
                bitbuf = 0; bitcnt = 0;
                if (pos + 4 > n) return false;
                const unsigned len = in[pos] | in[pos + 1] << 8;
                pos += 4;
                if (pos + len > n) return false;
                out->insert(out->end(), in + pos, in + pos + len);
                pos += len;
            } else if (type == 1) {   // fixed
                static Huff lc, dc;
                static bool made;
                if (!made) {
                    short l[288];
                    int i = 0;
                    for (; i < 144; i++) l[i] = 8;
                    for (; i < 256; i++) l[i] = 9;
                    for (; i < 280; i++) l[i] = 7;
                    for (; i < 288; i++) l[i] = 8;
                    build(lc, l, 288);
                    for (i = 0; i < 30; i++) l[i] = 5;
                    build(dc, l, 30);
                    made = true;
                }
                if (!codes(lc, dc)) return false;
            } else if (type == 2) {   // dynamic
                static const short order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
                const int nlen = bits(5) + 257, ndist = bits(5) + 1, ncode = bits(4) + 4;
                if (bad || nlen > 286 || ndist > 30) return false;
                short l[320] = {};
                for (int i = 0; i < ncode; i++) l[order[i]] = short(bits(3));
                Huff lc, dc;
                if (!build(lc, l, 19)) return false;
                for (int i = 0; i < 320; i++) l[i] = 0;
                int idx = 0;
                while (idx < nlen + ndist) {
                    int sym = decode(lc);
                    if (sym < 0) return false;
                    if (sym < 16) { l[idx++] = short(sym); continue; }
                    short v = 0;
                    int rep;
                    if (sym == 16) { if (!idx) return false; v = l[idx - 1]; rep = 3 + bits(2); }
                    else if (sym == 17) rep = 3 + bits(3);
                    else rep = 11 + bits(7);
                    if (idx + rep > nlen + ndist) return false;
                    while (rep--) l[idx++] = v;
                }
                if (!build(lc, l, nlen) || !build(dc, l + nlen, ndist)) return false;
                if (!codes(lc, dc)) return false;
            } else return false;
        } while (!last && !bad);
        return !bad;
    }
};
}  // namespace

// a zlib stream (2 bytes of header, the deflate data, 4 of check), appended to out
static bool Unzlib(const uint8_t* d, size_t n, std::vector<uint8_t>& out)
{
    if (n < 6 || (d[0] & 0x0F) != 8 || ((d[0] << 8) | d[1]) % 31) return false;
    Inflate z;
    z.in = d + 2; z.n = n - 2; z.out = &out;
    return z.run();
}

static bool ReadDiscRaw(const std::string& disc, const char* path, std::vector<uint8_t>& out);

// --- the player's disc: an Xbox disc image (XDVDFS: its volume at 0x10000 of the game's partition, the root's sector
// and size after the magic; a directory a tree of entries {left, right (in 4 bytes), sector, size, attributes, name
// length, name}) or a folder with its files.
// The European disc (multilingual: English, French, German, Spanish, Italian, Dutch; tried on 16/11/2026) keeps the
// levels in a folder for each language, <language>/Worlds/<NAME>.s?? (.sfa, .sfi... for .bfa, .bfi...), each one
// compressed: a count of blocks, then for each its size, its compressed size and a zlib stream; once uncompressed, the
// same files as the American disc's Worlds/<name>.b??. The English one is taken first (the models are the same).
bool ReadDiscFile(const std::string& disc, const char* path, std::vector<uint8_t>& out) {
    if (ReadDiscRaw(disc, path, out)) return true;
    std::string p = path;
    const size_t slash = p.find_last_of("/\\"), dot = p.find_last_of('.');
    if (slash == std::string::npos || dot == std::string::npos || dot < slash || dot + 2 > p.size() ||
        (p[dot + 1] != 'b' && p[dot + 1] != 'B')) return false;
    std::string name = p.substr(slash + 1);
    name[dot - slash] = 's';
    std::vector<uint8_t> packed;
    for (const char* lang : { "uk", "it", "fr", "de", "es", "nl" }) {
        if (!ReadDiscRaw(disc, (std::string(lang) + "/Worlds/" + name).c_str(), packed)) continue;
        if (packed.size() < 4) return false;
        const uint32_t blocks = U32(packed, 0);
        size_t at = 4;
        out.clear();
        for (uint32_t b = 0; b < blocks && b < 4096; b++) {
            if (at + 8 > packed.size()) return false;
            const uint32_t size = U32(packed, at), csize = U32(packed, at + 4);
            at += 8;
            if (at + csize > packed.size()) return false;
            const size_t was = out.size();
            if (!Unzlib(&packed[at], csize, out) || out.size() - was != size) { out.clear(); return false; }
            at += csize;
        }
        return true;
    }
    return false;
}

static bool ReadDiscRaw(const std::string& disc, const char* path, std::vector<uint8_t>& out) {
    out.clear();
    const DWORD attr = GetFileAttributesA(disc.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES) return false;
    auto read_range = [&](HANDLE f, uint64_t at, size_t n, std::vector<uint8_t>& d) {
        d.resize(n);
        LARGE_INTEGER li;
        li.QuadPart = LONGLONG(at);
        DWORD got = 0;
        return SetFilePointerEx(f, li, nullptr, FILE_BEGIN) && ReadFile(f, d.data(), DWORD(n), &got, nullptr) && got == n;
    };
    if (attr & FILE_ATTRIBUTE_DIRECTORY) {
        std::string p = disc + "\\" + path;
        for (char& ch : p) if (ch == '/') ch = '\\';
        HANDLE f = CreateFileA(p.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (f == INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER sz;
        const bool ok = GetFileSizeEx(f, &sz) && sz.QuadPart < (1 << 30) && read_range(f, 0, size_t(sz.QuadPart), out);
        CloseHandle(f);
        return ok;
    }
    HANDLE f = CreateFileA(disc.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) return false;
    bool ok = false;
    std::vector<uint8_t> d;
    for (uint64_t base : {uint64_t(0), uint64_t(0x18300000), uint64_t(0xFD90000), uint64_t(0x2080000)}) {
        if (!read_range(f, base + 0x10000, 28, d) || std::memcmp(d.data(), "MICROSOFT*XBOX*MEDIA", 20) != 0) continue;
        uint32_t sector = U32(d, 20), size = U32(d, 24);
        std::string rest = path;
        while (!rest.empty() && (rest[0] == '/' || rest[0] == '\\')) rest.erase(0, 1);
        for (;;) {   // one name of the path at a time, in its directory's tree
            const size_t cut = rest.find_first_of("/\\");
            const std::string name = rest.substr(0, cut);
            std::vector<uint8_t> dir;
            if (size == 0 || size > (16u << 20) || !read_range(f, base + uint64_t(sector) * 2048, size, dir)) break;
            bool found = false;
            uint32_t at = 0;
            for (int guard = 0; guard < 4096; guard++) {
                if (size_t(at) * 4 + 14 > dir.size()) break;
                const uint16_t l = uint16_t(dir[at * 4] | dir[at * 4 + 1] << 8), r = uint16_t(dir[at * 4 + 2] | dir[at * 4 + 3] << 8);
                const uint32_t s = U32(dir, at * 4 + 4), n = U32(dir, at * 4 + 8);
                const uint8_t nl = dir[at * 4 + 13];
                if (size_t(at) * 4 + 14 + nl > dir.size()) break;
                const std::string here(reinterpret_cast<const char*>(&dir[at * 4 + 14]), nl);
                const int cmp = _stricmp(name.c_str(), here.c_str());
                if (cmp == 0) { sector = s; size = n; found = true; break; }
                const uint16_t next = cmp < 0 ? l : r;
                if (!next || next == 0xFFFF) break;
                at = next;
            }
            if (!found) break;
            if (cut == std::string::npos) { ok = read_range(f, base + uint64_t(sector) * 2048, size, out); break; }
            rest = rest.substr(cut + 1);
        }
        break;
    }
    CloseHandle(f);
    return ok;
}

}  // namespace rotk::ttt
