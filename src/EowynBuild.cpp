// ROTKPlus: from Athelas by Shagg (MIT, Copyright (c) 2026 Shagg), ports/rotk-xbox/rotkxbox/src/game/rotk_eowyn_build.cpp,
// changed for the PC's files: the meshes' vertices and parts as the PC has them (EowynScx.h), Faramir's sword added to
// her with his bow and arrow (the PC's Faramir has it in his mesh), her face texture of 256 x 256 for the portrait.
// Language: C++17, MSVC or mingw-w64 g++.
#include "EowynBuild.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <sstream>
#include <cmath>
#include <cstring>
#include <map>

#include "EowynScx.h"

namespace rotk::eowyn {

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
bool Starts(const std::vector<uint8_t>& d, size_t at, const char* s) {
    size_t n = std::strlen(s);
    return at + n <= d.size() && std::memcmp(&d[at], s, n) == 0;
}

constexpr size_t kMeshName = 0x31C;  // the skin's name, after "PCsk", its version and size
constexpr size_t kMeshKey = 0x80;    // the rig the mesh is skinned for
constexpr size_t kTextureName = 0x20;

// the first resource of a type whose data passes `is`, its data in `out`; -1 none
template <class Is>
long Find(const std::vector<uint8_t>& file, const std::vector<scx::Resource>& res, const char* type, Is is,
          std::vector<uint8_t>& out) {
    for (size_t i = 0; i < res.size(); i++) {
        if (res[i].type != type) continue;
        std::vector<uint8_t> d;
        if (!scx::Data(file, res[i], d) || !is(d)) continue;
        out.swap(d);
        return long(i);
    }
    return -1;
}

// her bones with no match in his skeleton, by name code -> the bone they ride on, by name code: her shield on the
// forearm (not his bow's bone, which is put away when he has no bow out), the top of her hair as her helm (the head)
struct Follow {
    uint64_t bone, on;
};
uint64_t Code(const char* hex) {
    uint64_t v = 0;
    for (int i = 0; i < 8; i++) {
        auto nib = [](char c) { return uint64_t(c <= '9' ? c - '0' : c - 'a' + 10); };
        v |= (nib(hex[2 * i]) << 4 | nib(hex[2 * i + 1])) << (8 * i);
    }
    return v;
}
const Follow kFollow[] = {
    {Code("7d3a38e5f6f90100"), Code("05c539b3a80c0000")},  // shield -> forearm
    {Code("4f1e37baab0b0000"), Code("0f0a4ad57d000000")},  // hair top -> as the helm
};

struct Point {
    double x = 0, y = 0, z = 0;
    int n = 0;
};
std::map<int, Point> Centres(const std::vector<uint8_t>& mesh) {
    std::map<int, Point> c;
    std::vector<scx::Vert> at;
    if (!scx::Vertices(mesh, at)) return c;
    for (const scx::Vert& v : at)
        for (size_t bo : {v.b0, v.b1}) {
            const size_t o = v.at;
            int b = mesh[bo];
            if (b == 255) continue;
            Point& p = c[b];
            p.x += F32(mesh, o);
            p.y += F32(mesh, o + 4);
            p.z += F32(mesh, o + 8);
            p.n++;
        }
    for (auto& [b, p] : c) {
        p.x /= p.n;
        p.y /= p.n;
        p.z /= p.n;
    }
    return c;
}

// each bone of hers her mesh uses -> his: the same name, else as kFollow says, else his nearest (both are posed alike)
bool BoneMap(const Pieces& her, const std::vector<uint8_t>& his_rig, const std::vector<uint8_t>& his_mesh,
             int (&map)[256], std::string& why) {
    std::map<uint64_t, int> his_by_name, her_by_name;
    std::map<int, uint64_t> her_name;
    for (const scx::Bone& b : scx::Bones(his_rig)) his_by_name[b.name] = int(b.index);
    for (const scx::Bone& b : scx::Bones(her.rig)) {
        her_name[int(b.index)] = b.name;
        her_by_name[b.name] = int(b.index);
    }
    if (his_by_name.size() < 20 || her_name.size() < 20) {
        why = "a skeleton's bones were not found";
        return false;
    }
    auto hers = Centres(her.mesh), his = Centres(his_mesh);
    if (hers.empty() || his.empty()) {
        why = "a mesh's vertices were not found";
        return false;
    }
    for (int& m : map) m = -1;
    std::vector<std::pair<int, int>> later;  // bones that ride on another of hers
    for (auto& [b, p] : hers) {
        auto n = her_name.find(b);
        if (n != her_name.end()) {
            auto h = his_by_name.find(n->second);
            if (h != his_by_name.end()) {
                map[b] = h->second;
                continue;
            }
            bool done = false;
            for (const Follow& f : kFollow) {
                if (f.bone != n->second) continue;
                if (auto on = his_by_name.find(f.on); on != his_by_name.end()) map[b] = on->second;
                else if (auto mine = her_by_name.find(f.on); mine != her_by_name.end()) later.push_back({b, mine->second});
                done = true;
            }
            if (done) continue;
        }
        double best = 1e30;
        for (auto& [hb, hp] : his) {
            double d = (p.x - hp.x) * (p.x - hp.x) + (p.y - hp.y) * (p.y - hp.y) + (p.z - hp.z) * (p.z - hp.z);
            if (d < best) {
                best = d;
                map[b] = hb;
            }
        }
    }
    for (auto& [b, on] : later) map[b] = on >= 0 && on < 256 ? map[on] : -1;
    for (auto& [b, p] : hers)
        if (map[b] < 0) {
            why = "a bone of hers has no place on his skeleton";
            return false;
        }
    return true;
}

bool Remap(const std::vector<uint8_t>& her_mesh, const int (&map)[256], uint32_t key, std::vector<uint8_t>& out) {
    out = her_mesh;
    std::vector<scx::Vert> at;
    if (!scx::Vertices(out, at)) return false;
    for (const scx::Vert& v : at)
        for (size_t bo : {v.b0, v.b1})
            if (out[bo] != 255) {
                if (map[out[bo]] < 0) return false;
                out[bo] = uint8_t(map[out[bo]]);
            }
    std::memcpy(&out[kMeshKey], &key, 4);
    return true;
}

// parts of his mesh (by name) added to hers, already on his skeleton: his sword, bow and arrow in her hands. A skin (at
// 0x310) has up to 32 parts: their places at +0x2B0 on the PC (+0x1C on the Xbox), their names at +0x9C (16 bytes
// each), its size at +8. On the PC a part's header ends where its data starts: its indices (+0x50) or its vertices
// (+0x5C), whichever comes first. A part is a
// header (to its first vertex) whose places are from 0x310, then its data; it is copied whole, its places moved by
// as much as it moved (a multiple of 0x100, so its data keeps its alignment). The mesh's data block ("ELDA" at 0x290)
// and the mesh are made as long again, the mesh to a whole KB as the game's are
constexpr size_t kSkin = 0x310, kElda = 0x290, kParts = 0x2B0;
bool AddParts(std::vector<uint8_t>& mesh, const std::vector<uint8_t>& his, const std::vector<const char*>& names) {
    auto skin_ok = [](const std::vector<uint8_t>& m) {
        return m.size() > kSkin + 0x2A0 && Starts(m, kSkin, "PCsk") && Starts(m, kElda, "ELDA") && U32(m, kSkin + 0x18) <= 32 &&
               U32(m, kSkin + 8) >= 0x2A0 && kSkin + U32(m, kSkin + 8) <= m.size();
    };
    if (!skin_ok(mesh) || !skin_ok(his)) return false;
    uint32_t his_count = U32(his, kSkin + 0x18), his_size = U32(his, kSkin + 8);
    std::vector<uint8_t> out(mesh.begin(), mesh.begin() + long(kSkin + U32(mesh, kSkin + 8)));
    uint32_t count = U32(out, kSkin + 0x18);
    for (const char* name : names) {
        uint32_t k = 0;
        while (k < his_count && (std::strlen(name) >= 16 || std::strncmp(reinterpret_cast<const char*>(&his[kSkin + 0x9C + k * 16]), name, 16) != 0))
            k++;
        if (k == his_count || count == 32) return false;
        uint32_t from = U32(his, kSkin + kParts + k * 4);
        uint32_t to = k + 1 < his_count ? U32(his, kSkin + kParts + (k + 1) * 4) : his_size;
        uint32_t first = std::min(U32(his, kSkin + from + 0x50), U32(his, kSkin + from + 0x5C));  // its data: the header's end
        if (from < 0x2A0 || to <= from || to > his_size || first <= from || first > to || ((first - from) & 3)) return false;
        uint32_t at = uint32_t(out.size() - kSkin);
        at += (from - at) & 0xFF;  // the same place in a 0x100 as his
        out.resize(kSkin + at, 0);
        out.insert(out.end(), his.begin() + long(kSkin + from), his.begin() + long(kSkin + to));
        // its places moved as the game moves them when it loads a part (0x4BC180): each {count, place} with a count,
        // the indices' and the vertices' places, each submesh's vertices and indices. Only these: the shadow's part
        // ("05") keeps its vertices and its edges before its indices, and a pair of 16-bit numbers there can look like
        // a place (13/11/2026: an edge {0x45, 2} moved, the game's shadow read vertex 0xD045 and crashed at 0x4B8EB4)
        uint32_t move = at - from;
        auto relocate = [&](uint32_t o) {
            if (o + 4 > first - from) return;
            uint32_t v = U32(out, kSkin + at + o);
            if (v < from || v > to) return;
            v += move;
            std::memcpy(&out[kSkin + at + o], &v, 4);
        };
        for (uint32_t c : {0x10u, 0x1Cu, 0x28u, 0x34u, 0x40u, 0x64u})
            if (U32(out, kSkin + at + c)) relocate(c + 4);
        relocate(0x50);
        relocate(0x5C);
        const uint32_t subs = std::min<uint32_t>(U32(out, kSkin + at + 0x74), 20);
        for (uint32_t k = 0; k < subs; k++) {
            relocate(0x7C + k * 0x40);
            relocate(0x88 + k * 0x40);
        }
        std::memcpy(&out[kSkin + kParts + count * 4], &at, 4);
        std::memset(&out[kSkin + 0x9C + count * 16], 0, 16);
        std::memcpy(&out[kSkin + 0x9C + count * 16], name, std::strlen(name));
        count++;
    }
    uint32_t size = uint32_t(out.size() - kSkin), whole = uint32_t((out.size() + 8 + 0x3FF) & ~size_t(0x3FF));
    std::memcpy(&out[kSkin + 0x18], &count, 4);
    std::memcpy(&out[kSkin + 8], &size, 4);
    uint32_t elda = whole - 8 - uint32_t(kElda);
    std::memcpy(&out[kElda + 4], &elda, 4);
    out.resize(whole, 0);
    mesh.swap(out);
    return true;
}

// the mesh with its first n parts only: its size and count made so, the data block and the mesh to a whole KB as
// AddParts does (a menu figure without her helm, or her shield, when she does not fit in his space)
// ROTKPlus: her own sword is in her body's part ("01": the Pelennor's model has no part of its own for it), bound to
// the weapon's bone alone, so the game can neither hide it (the shop's moves with the bow) nor light it (the
// specials light his sword's part, 01MELE000_SWD / _SWRD). Its triangles are made empty (all three corners the same
// vertex): nothing else of the mesh moves. The weapon's bone is the one his sword's part is bound to. Returns how many.
static int MostBone(const std::vector<uint8_t>& m, const char* part) {
    uint32_t n = U32(m, kSkin + 0x18);
    for (uint32_t k = 0; k < n && k < 32; k++) {
        if (std::strncmp(reinterpret_cast<const char*>(&m[kSkin + 0x9C + k * 16]), part, 16) != 0) continue;
        const size_t hp = kSkin + U32(m, kSkin + kParts + k * 4);
        const uint32_t vc = U32(m, hp + 0x58), vp = U32(m, hp + 0x5C);
        int count[256] = {};
        for (uint32_t i = 0; i < vc && kSkin + vp + size_t(i) * 48 + 48 <= m.size(); i++) count[m[kSkin + vp + size_t(i) * 48 + 32]]++;
        int best = -1;
        for (int b = 0; b < 255; b++) if (count[b] && (best < 0 || count[b] > count[best])) best = b;
        return best;
    }
    return -1;
}
int DropBoneOnly(std::vector<uint8_t>& m, int bone, uint32_t part = 0) {   // (part 0: the first, her body)
    if (bone < 0 || m.size() < kSkin + 0x2B4 || U32(m, kSkin + 0x18) <= part || part >= 32) return 0;
    const size_t hp = kSkin + U32(m, kSkin + kParts + part * 4);
    if (hp + 0x78 > m.size() || U32(m, hp + 0x60) != U32(m, hp + 0x58) * 48) return 0;   // (not the shadow's part)
    const uint32_t nsub = U32(m, hp + 0x74);
    int dropped = 0;
    for (uint32_t s = 0; s < nsub && s < 20; s++) {
        const size_t r = hp + 0x78 + size_t(s) * 0x40;
        const uint32_t vp = U32(m, r + 4), ntri = U32(m, r + 0xC), ip = U32(m, r + 0x10);
        for (uint32_t t = 0; t < ntri; t++) {
            const size_t io = kSkin + ip + 6 * size_t(t);
            if (io + 6 > m.size()) break;
            bool all = true;
            uint16_t ix[3];
            for (int k = 0; k < 3 && all; k++) {
                std::memcpy(&ix[k], &m[io + 2 * k], 2);
                const size_t o = kSkin + vp + size_t(ix[k]) * 48;
                float w = 0;
                if (o + 48 > m.size()) { all = false; break; }
                std::memcpy(&w, &m[o + 12], 4);
                all = m[o + 32] == bone && w > 0.99f;
            }
            if (!all || (ix[0] == ix[1] && ix[1] == ix[2])) continue;
            std::memcpy(&m[io + 2], &ix[0], 2);
            std::memcpy(&m[io + 4], &ix[0], 2);
            dropped++;
        }
    }
    return dropped;
}
int DropHerSword(std::vector<uint8_t>& mesh, const std::vector<uint8_t>& his, const char* his_sword) {
    return DropBoneOnly(mesh, MostBone(his, his_sword));
}
// the same in every part of a look's model (the Black Gate's soldier has his sword in both of his body's parts), before
// the hero's own arms are added
int DropBakedSword(std::vector<uint8_t>& mesh, int weapon_bone) {
    int dropped = 0;
    for (uint32_t k = 0; mesh.size() > kSkin + kParts && k < U32(mesh, kSkin + 0x18) && k < 32; k++)
        if (!Starts(mesh, kSkin + 0x9C + k * 16, "01MELE") && !Starts(mesh, kSkin + 0x9C + k * 16, "01RNGD"))   // (its arms' own parts stay)
            dropped += DropBoneOnly(mesh, weapon_bone, k);
    return dropped;
}
// the textures some parts of a model are drawn with (each submesh's name at +0x20), that a pack does not have
std::vector<std::string> TexturesToAdd(const std::vector<uint8_t>& mesh, const std::vector<std::string>& parts,
                                       const std::vector<uint8_t>& pack) {
    std::vector<std::string> out;
    for (uint32_t k = 0; mesh.size() > kSkin + kParts + 128 && k < U32(mesh, kSkin + 0x18) && k < 32; k++) {
        const char* name = reinterpret_cast<const char*>(&mesh[kSkin + 0x9C + k * 16]);
        if (std::find(parts.begin(), parts.end(), std::string(name, strnlen(name, 16))) == parts.end()) continue;
        const size_t hp = kSkin + U32(mesh, kSkin + kParts + k * 4);
        const uint32_t subs = std::min<uint32_t>(U32(mesh, hp + 0x74), 20);
        for (uint32_t s = 0; s < subs; s++) {
            const size_t at = hp + 0x78 + size_t(s) * 0x40 + 0x20;
            if (at + 8 > mesh.size()) break;
            const std::string t(reinterpret_cast<const char*>(&mesh[at]), strnlen(reinterpret_cast<const char*>(&mesh[at]), 8));
            scx::Texture found;
            if (!t.empty() && !scx::FindTexture(pack, t.c_str(), found) && std::find(out.begin(), out.end(), t) == out.end()) out.push_back(t);
        }
    }
    return out;
}

std::vector<uint8_t> FirstParts(const std::vector<uint8_t>& mesh, uint32_t n) {
    if (mesh.size() < kSkin + kParts + 0x80 || U32(mesh, kSkin + 0x18) <= n || n == 0) return mesh;
    uint32_t end = U32(mesh, kSkin + kParts + n * 4);
    if (end < 0x2A0 || kSkin + size_t(end) > mesh.size()) return mesh;
    std::vector<uint8_t> out(mesh.begin(), mesh.begin() + long(kSkin + end));
    uint32_t whole = uint32_t((out.size() + 8 + 0x3FF) & ~size_t(0x3FF)), elda = whole - 8 - uint32_t(kElda);
    std::memcpy(&out[kSkin + 0x18], &n, 4);
    std::memcpy(&out[kSkin + 8], &end, 4);
    std::memcpy(&out[kElda + 4], &elda, 4);
    out.resize(whole, 0);
    return out;
}

// an event table: its count at +0x18, its events from +0x20 (16 bytes: time, its name's place, how many values, their
// place; a value is 8 bytes, its kind then it). True when a voice event was quietened
bool QuietVoice(std::vector<uint8_t>& evt) {
    uint32_t count = U32(evt, 0x18);
    if (evt.size() < 0x20 || count > (evt.size() - 0x20) / 16) return false;
    static const char kPlay[] = "audio: play";
    bool any = false;
    for (uint32_t i = 0; i < count; i++) {
        size_t e = 0x20 + size_t(i) * 16;
        uint32_t name = U32(evt, e + 4), values = U32(evt, e + 8), at = U32(evt, e + 12);
        if (values != 4 || name > evt.size() - sizeof kPlay || std::memcmp(&evt[name], kPlay, sizeof kPlay) != 0) continue;
        if (at > evt.size() - 32 || U32(evt, at) != 0 || U32(evt, size_t(at) + 4) != 2) continue;
        uint32_t none = 8;
        std::memcpy(&evt[size_t(at) + 4], &none, 4);
        any = true;
    }
    return any;
}

// his mesh (a skin whose name starts so), his rig (the mesh's key) and his textures (the first named so)
struct His {
    long mesh = -1, rig = -1, textures = -1;
    std::vector<uint8_t> mesh_data, rig_data, texture_data;
};
bool FindHis(const std::vector<uint8_t>& file, const std::vector<scx::Resource>& res, const char* mesh_name,
             const char* texture_name, His& h, std::string& why) {
    h.mesh = Find(file, res, "scbm", [&](const std::vector<uint8_t>& d) { return Starts(d, kMeshName, mesh_name); }, h.mesh_data);
    uint32_t key = U32(h.mesh_data, kMeshKey);
    h.rig = h.mesh < 0 ? -1 : Find(file, res, "rcb ", [&](const std::vector<uint8_t>& d) { return scx::Key(d) == key; }, h.rig_data);
    h.textures = Find(file, res, "txfs", [&](const std::vector<uint8_t>& d) { return Starts(d, kTextureName, texture_name); },
                      h.texture_data);
    if (h.mesh < 0 || h.rig < 0 || h.textures < 0) {
        why = std::string("Faramir's ") + (h.mesh < 0 ? "mesh" : h.rig < 0 ? "rig" : "textures") + " not found";
        return false;
    }
    return true;
}

}  // namespace

bool FindPieces(const std::vector<uint8_t>& pel02, Pieces& out, std::string& why) {
    auto res = scx::Read(pel02);
    long mesh = Find(pel02, res, "scbm", [](const std::vector<uint8_t>& d) { return Starts(d, kMeshName, "EOWa"); }, out.mesh);
    uint32_t key = U32(out.mesh, kMeshKey);
    long rig = mesh < 0 ? -1 : Find(pel02, res, "rcb ", [&](const std::vector<uint8_t>& d) { return scx::Key(d) == key; }, out.rig);
    long tex = Find(pel02, res, "txfs", [](const std::vector<uint8_t>& d) { return Starts(d, kTextureName, "ewoamap"); }, out.textures);
    if (mesh < 0 || rig < 0 || tex < 0) {
        why = std::string("her ") + (mesh < 0 ? "mesh" : rig < 0 ? "rig" : "textures") + " not found in pel02.scx";
        return false;
    }
    return true;
}

bool BuildHero(const std::vector<uint8_t>& faramir, const Pieces& her, std::vector<uint8_t>& out, std::string& why, bool helm) {
    auto res = scx::Read(faramir);
    His h;
    if (!FindHis(faramir, res, "FAR", "faramap", h, why)) return false;
    int map[256];
    if (!BoneMap(her, h.rig_data, h.mesh_data, map, why)) return false;
    std::vector<uint8_t> mesh;
    if (!Remap(her.mesh, map, U32(h.mesh_data, kMeshKey), mesh)) {
        why = "her mesh could not be bound";
        return false;
    }
    if (!helm && U32(mesh, kSkin + 0x18) == 5) mesh = FirstParts(mesh, 3);   // ROTKPlus: without helm nor shield (sword only)
    DropHerSword(mesh, h.mesh_data, "01MELE000_SWD");   // ROTKPlus: his sword only (the one the game hides and lights)
    // his voice quiet: his moves' sounds are events in his event tables ("evt "), "audio: play" with four values (a
    // channel of the character's sounds, the sound, two more); channel 2 is his voice (his shouts and grunts as he
    // fights), so those are made a channel the game ignores (8: the sound call 0x7FD40 takes 0-7). Footsteps,
    // swings and hits stay
    std::vector<std::pair<size_t, const std::vector<uint8_t>*>> replace;
    std::vector<std::vector<uint8_t>> events;
    events.reserve(res.size());
    for (size_t i = 0; i < res.size(); i++) {
        std::vector<uint8_t> d;
        if (res[i].type != "evt " || !scx::Data(faramir, res[i], d) || !QuietVoice(d)) continue;
        events.push_back(std::move(d));
        replace.push_back({i, &events.back()});
    }
    // his sword, his bow and its arrow (the bow shown when he shoots), with the textures they are drawn with
    std::vector<uint8_t> textures = her.textures;
    std::vector<uint8_t> armed = mesh, armed_tex = scx::AddTextures(her.textures, h.texture_data,
        TexturesToAdd(h.mesh_data, {"01MELE000_SWD", "01RNGD000_BOW", "01RNGD000_ARRO"}, her.textures));
    if (!armed_tex.empty() && AddParts(armed, h.mesh_data, {"01MELE000_SWD", "01RNGD000_BOW", "01RNGD000_ARRO"})) {
        mesh.swap(armed);
        textures.swap(armed_tex);
    } else {
        why = "his sword and bow could not be added";  // she is still built, without them
    }
    replace.push_back({size_t(h.mesh), &mesh});
    replace.push_back({size_t(h.textures), &textures});
    std::sort(replace.begin(), replace.end());
    out = scx::Rebuild(faramir, res, replace);
    if (out.empty()) why = "the file could not be put together";
    std::string rw;
    if (!out.empty() && !Renumber(out, 0x9471, 0x5000, rw)) why = "renumbered: " + rw;   // (still usable alone)
    return !out.empty();
}

bool BuildFigure(const std::vector<uint8_t>& fro03, const Pieces& her, std::vector<uint8_t>& mesh, std::vector<uint8_t>& textures,
                 std::string& why, std::vector<uint8_t>* with_helm) {
    auto res = scx::Read(fro03);
    His h;
    if (!FindHis(fro03, res, "FARx", "faramap", h, why)) return false;
    int map[256];
    if (!BoneMap(her, h.rig_data, h.mesh_data, map, why)) return false;
    std::vector<uint8_t> whole;
    if (!Remap(her.mesh, map, U32(h.mesh_data, kMeshKey), whole)) {
        why = "her mesh could not be bound";
        return false;
    }
    mesh = whole;
    if (with_helm) *with_helm = whole;
    if (U32(whole, kSkin + 0x18) == 5) mesh = FirstParts(whole, 3);   // without her helm nor her shield
    // ROTKPlus: his sword in place of hers (the shop hides it for the bow's moves, the specials light it)
    const bool swordOut = DropHerSword(mesh, h.mesh_data, "01MELE000_SWRD") > 0;
    if (with_helm && swordOut) DropHerSword(*with_helm, h.mesh_data, "01MELE000_SWRD");
    textures = her.textures;
    // his bow and arrow (the shop's moves of the bow show them; on the turntable they are hidden as on his figure)
    std::vector<uint8_t> tex = scx::AddTextures(her.textures, h.texture_data,
        TexturesToAdd(h.mesh_data, {"01MELE000_SWRD", "01RNGD000_BOW", "01RNGD000_ARRO"}, her.textures));
    if (tex.empty()) tex = scx::AddTextures(her.textures, h.texture_data, {"faramapd", "faramape"});
    if (!tex.empty()) {
        std::vector<uint8_t> a = mesh, b = with_helm ? *with_helm : std::vector<uint8_t>();
        const std::vector<const char*> arms = swordOut ? std::vector<const char*>{"01MELE000_SWRD", "01RNGD000_BOW", "01RNGD000_ARRO"}
                                                       : std::vector<const char*>{"01RNGD000_BOW", "01RNGD000_ARRO"};
        if (AddParts(a, h.mesh_data, arms) && (!with_helm || AddParts(b, h.mesh_data, arms))) {
            mesh.swap(a);
            if (with_helm) with_helm->swap(b);
            textures.swap(tex);
        }
    }
    return true;
}

bool FindHeroPieces(const std::vector<uint8_t>& file, const char* mesh_name, const char* texture_name, Pieces& out,
                    std::string& why) {
    auto res = scx::Read(file);
    long mesh = Find(file, res, "scbm", [&](const std::vector<uint8_t>& d) { return Starts(d, kMeshName, mesh_name); }, out.mesh);
    uint32_t key = U32(out.mesh, kMeshKey);
    long rig = mesh < 0 ? -1 : Find(file, res, "rcb ", [&](const std::vector<uint8_t>& d) { return scx::Key(d) == key; }, out.rig);
    long tex = Find(file, res, "txfs", [&](const std::vector<uint8_t>& d) { return Starts(d, kTextureName, texture_name); }, out.textures);
    if (mesh < 0 || rig < 0 || tex < 0) {
        why = std::string(mesh_name) + "'s " + (mesh < 0 ? "mesh" : rig < 0 ? "rig" : "textures") + " not found";
        return false;
    }
    return true;
}

namespace {
// only the parts named (in the mesh's order for the first ones: FirstParts, then AddParts for the others); the mesh as it
// was when a name is not there
std::vector<uint8_t> KeepParts(const std::vector<uint8_t>& mesh, const std::vector<std::string>& keep) {
    if (keep.empty() || mesh.size() < kSkin + kParts + 0x80) return mesh;
    const uint32_t n = U32(mesh, kSkin + 0x18);
    auto name = [&](uint32_t i) { return std::string(reinterpret_cast<const char*>(&mesh[kSkin + 0x9C + i * 16]), strnlen(reinterpret_cast<const char*>(&mesh[kSkin + 0x9C + i * 16]), 16)); };
    uint32_t k = 0;
    while (k < keep.size() && k < n && name(k) == keep[k]) k++;
    if (k == 0) return mesh;
    std::vector<uint8_t> out = FirstParts(mesh, k);
    std::vector<const char*> rest;
    for (size_t i = k; i < keep.size(); i++) rest.push_back(keep[i].c_str());
    if (!rest.empty() && !AddParts(out, mesh, rest)) return mesh;
    return out;
}
std::vector<const char*> Names(const std::vector<std::string>& v) {
    std::vector<const char*> out;
    for (const std::string& s : v) out.push_back(s.c_str());
    return out;
}
}  // namespace

bool BuildCostume(const std::vector<uint8_t>& fro03, const char* menu_mesh, const Pieces& hero, std::vector<uint8_t>& mesh,
                  std::string& why, const std::vector<std::string>& keep, const std::vector<std::string>& arms,
                  const char* menu_textures, std::vector<uint8_t>* textures) {
    auto res = scx::Read(fro03);
    His h;
    h.mesh = Find(fro03, res, "scbm", [&](const std::vector<uint8_t>& d) { return Starts(d, kMeshName, menu_mesh); }, h.mesh_data);
    uint32_t key = U32(h.mesh_data, kMeshKey);
    h.rig = h.mesh < 0 ? -1 : Find(fro03, res, "rcb ", [&](const std::vector<uint8_t>& d) { return scx::Key(d) == key; }, h.rig_data);
    if (h.mesh < 0 || h.rig < 0) {
        why = std::string("the menu's ") + menu_mesh + (h.mesh < 0 ? " mesh" : " rig") + " not found";
        return false;
    }
    int map[256];
    if (!BoneMap(hero, h.rig_data, h.mesh_data, map, why)) return false;
    if (!Remap(hero.mesh, map, key, mesh)) {
        why = "the mesh could not be bound";
        return false;
    }
    mesh = KeepParts(mesh, keep);
    if (textures) *textures = hero.textures;
    if (!arms.empty() && menu_textures && textures) {
        std::vector<uint8_t> tex;
        Find(fro03, res, "txfs", [&](const std::vector<uint8_t>& d) { return Starts(d, kTextureName, menu_textures); }, tex);
        std::vector<uint8_t> armed = mesh, armed_tex = tex.empty() ? tex : scx::AddTextures(hero.textures, tex, TexturesToAdd(h.mesh_data, arms, hero.textures));
        DropBakedSword(armed, MostBone(h.mesh_data, "01MELE000_SWRD"));
        if (!armed_tex.empty() && AddParts(armed, h.mesh_data, Names(arms))) {
            mesh.swap(armed);
            textures->swap(armed_tex);
        } else {
            why = tex.empty() ? "the arms' textures were not found" : armed_tex.empty() ? "the arms' textures could not be added"
                                                                     : "the arms' parts could not be added";
        }
    }
    return true;
}

bool BuildLook(const std::vector<uint8_t>& hero_file, const char* hero_mesh, const char* hero_textures, const Pieces& look,
               const std::vector<std::string>& keep, const std::vector<std::string>& arms,
               std::vector<uint8_t>& out, std::string& why, bool quiet_voice) {
    auto res = scx::Read(hero_file);
    His h;
    if (!FindHis(hero_file, res, hero_mesh, hero_textures, h, why)) return false;
    int map[256];
    if (!BoneMap(look, h.rig_data, h.mesh_data, map, why)) return false;
    std::vector<uint8_t> mesh;
    if (!Remap(look.mesh, map, U32(h.mesh_data, kMeshKey), mesh)) {
        why = "the mesh could not be bound";
        return false;
    }
    mesh = KeepParts(mesh, keep);
    std::vector<uint8_t> textures = look.textures;
    if (!arms.empty()) {
        // (a sword of the look's own in its body's part could be neither hidden nor lit: seen in the hand of Faramir as a
        // soldier of Gondor while he drew the bow, 27/12/2026)
        std::vector<uint8_t> armed = mesh, armed_tex = scx::AddTextures(look.textures, h.texture_data, TexturesToAdd(h.mesh_data, arms, look.textures));
        DropBakedSword(armed, MostBone(h.mesh_data, "01MELE000_SWD"));
        if (!armed_tex.empty() && AddParts(armed, h.mesh_data, Names(arms))) {
            mesh.swap(armed);
            textures.swap(armed_tex);
        } else {
            why = "the arms could not be added";   // built all the same, without them
        }
    }
    std::vector<std::pair<size_t, const std::vector<uint8_t>*>> replace = {{size_t(h.mesh), &mesh}, {size_t(h.textures), &textures}};
    std::vector<std::vector<uint8_t>> events;
    events.reserve(res.size());
    for (size_t i = 0; quiet_voice && i < res.size(); i++) {
        std::vector<uint8_t> d;
        if (res[i].type != "evt " || !scx::Data(hero_file, res[i], d) || !QuietVoice(d)) continue;
        events.push_back(std::move(d));
        replace.push_back({i, &events.back()});
    }
    std::sort(replace.begin(), replace.end());
    out = scx::Rebuild(hero_file, res, replace);
    if (out.empty()) why = "the file could not be put together";
    return !out.empty();
}

bool AppendParts(std::vector<uint8_t>& mesh, const std::vector<uint8_t>& from, const std::vector<std::string>& names) {
    return names.empty() || AddParts(mesh, from, Names(names));
}

bool BuildMenu(std::vector<uint8_t>& fro03, const Pieces& her, std::string& why) {
    auto res = scx::Read(fro03);
    His h;
    if (!FindHis(fro03, res, "FARx", "faramap", h, why)) return false;
    int map[256];
    if (!BoneMap(her, h.rig_data, h.mesh_data, map, why)) return false;
    std::vector<uint8_t> mesh;
    if (!Remap(her.mesh, map, U32(h.mesh_data, kMeshKey), mesh)) {
        why = "her mesh could not be bound";
        return false;
    }
    // the menu's textures are one picture each: hers made so (DXT5 ones made DXT1 if the room needs it). The
    // textures' space is kept as it was until the mesh fits too
    const scx::Resource& tr = res[size_t(h.textures)];
    std::vector<uint8_t> was(fro03.begin() + long(tr.chunks.front().at), fro03.begin() + long(tr.end));
    uint32_t was_size = U32(fro03, tr.header_at + 32);
    const std::vector<std::vector<std::string>> tries = {{}, {"ewoamapc"}, {"ewoamapa", "ewoamapc"}};
    const bool pc = h.texture_data.size() >= 4 && std::memcmp(h.texture_data.data(), "TXW ", 4) == 0;  // the PC's menu
    bool fits = false;
    for (const auto& to1 : tries) {
        // as large as his (the PC's menu: 128 x 128; the Xbox's: her own size)
        std::vector<uint8_t> tex = scx::FirstPictures(her.textures, to1, pc ? 128 : 0);
        if (!tex.empty() && scx::ReplaceInPlace(fro03, tr, tex)) {
            fits = true;
            break;
        }
    }
    if (!fits) {
        why = "her textures do not fit in the menu's file";
        return false;
    }
    // her whole figure, else without her helm (her fourth part, her shield put back after the hair), else without
    // her helm and her shield (ROTKPlus: on the PC her mesh packs a little larger than his figure's space)
    std::vector<std::vector<uint8_t>> figures = {mesh};
    if (U32(mesh, kSkin + 0x18) == 5) {
        std::vector<uint8_t> no_helm = FirstParts(mesh, 3);
        if (AddParts(no_helm, mesh, {"01SHIELD"})) figures.push_back(no_helm);
        figures.push_back(FirstParts(mesh, 3));
    }
    for (const std::vector<uint8_t>& f : figures)
        if (scx::ReplaceInPlace(fro03, res[size_t(h.mesh)], f)) {
            if (&f != &figures.front()) why = &f == &figures.back() ? "the figure without her helm and shield" : "the figure without her helm";
            return true;
        }
    std::memcpy(&fro03[tr.chunks.front().at], was.data(), was.size());
    std::memcpy(&fro03[tr.header_at + 32], &was_size, 4);
    why = "her mesh does not fit in the menu's file";
    return false;
}

namespace {
struct Image {
    int w = 0, h = 0;
    std::vector<uint8_t> px;  // RGBA
    const uint8_t* at(int x, int y) const { return &px[(size_t(y) * size_t(w) + size_t(x)) * 4]; }
};
// a part of an image scaled to w x h, each pixel the average of the part's pixels it covers
Image Scaled(const Image& src, int x0, int y0, int x1, int y1, int w, int h) {
    Image o{w, h, std::vector<uint8_t>(size_t(w) * size_t(h) * 4)};
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int sx0 = x0 + (x1 - x0) * x / w, sx1 = std::max(sx0 + 1, x0 + (x1 - x0) * (x + 1) / w);
            int sy0 = y0 + (y1 - y0) * y / h, sy1 = std::max(sy0 + 1, y0 + (y1 - y0) * (y + 1) / h);
            int sum[4] = {}, n = 0;
            for (int sy = sy0; sy < sy1; sy++)
                for (int sx = sx0; sx < sx1; sx++, n++)
                    for (int k = 0; k < 4; k++) sum[k] += src.at(sx, sy)[k];
            for (int k = 0; k < 4; k++) o.px[(size_t(y) * size_t(w) + size_t(x)) * 4 + size_t(k)] = uint8_t(sum[k] / n);
        }
    return o;
}
}  // namespace

// Faramir's face (64 x 64, DXT1, the head in its top left 33 x 38): hers, in an oval of her blond hair (darker towards
// its dark edge, as the game's own faces), her face blended into it, from her face texture (ewoamapa, PC: 256 x 256,
// the face unwrapped in its top left with red-brown hair round it, her blond hair in its lower right). Shagg's Xbox
// layout took its fill from the red-brown hair beside the face: on the PC that gave a red oval and a narrow face.
static double EllipseAt(int x, int y, int x0, int y0, int x1, int y1)   // < 1 inside
{
    const double cx = (x0 + x1 + 1) / 2.0, cy = (y0 + y1 + 1) / 2.0, rx = (x1 - x0 + 1) / 2.0, ry = (y1 - y0 + 1) / 2.0;
    const double dx = (x + 0.5 - cx) / rx, dy = (y + 0.5 - cy) / ry;
    return dx * dx + dy * dy;
}
bool BuildPortrait(std::vector<uint8_t>& glob, const Pieces& her, std::string& why, const std::vector<uint8_t>* picture,
                   int picture_w, int picture_h, std::vector<uint8_t>* face64, unsigned long long* fingerprint) {
    scx::Texture face;
    if (!scx::FindTexture(her.textures, "ewoamapa", face) || face.w != face.h || (face.w != 128 && face.w != 256)) {
        why = "her face texture not found";
        return false;
    }
    Image src{face.w, face.h, scx::DecodeDxt(&her.textures[face.at], face.w, face.h, face.format)};
    constexpr int kW = 33, kH = 38;                       // the head
    constexpr int kFW = 23, kFH = 30, kFX = 5, kFY = 5;   // her face in it
    const int s = face.w / 128;                           // (places below in a 128 texture's pixels)
    const Image hair = Scaled(src, 88 * s, 75 * s, 125 * s, 100 * s, kW, kH);
    const Image look = Scaled(src, 18 * s, 6 * s, 67 * s, 80 * s, kFW, kFH);
    Image out{64, 64, std::vector<uint8_t>(64 * 64 * 4, 0)};
    for (int y = 0; y < kH; y++)
        for (int x = 0; x < kW; x++) {
            const double e = EllipseAt(x, y, 0, 0, kW - 1, kH - 1);
            if (e > 1.0) continue;
            uint8_t* d = &out.px[(size_t(y) * 64 + size_t(x)) * 4];
            d[3] = 255;
            if (EllipseAt(x, y, 1, 1, kW - 2, kH - 2) > 1.0) { d[0] = 20; d[1] = 14; d[2] = 10; continue; }   // the edge
            const double shade = 0.62 + 0.38 * (1.0 - e);
            double c[3];
            for (int k = 0; k < 3; k++) c[k] = hair.at(x, y)[k] * shade;
            const int fx = x - kFX, fy = y - kFY;
            if (fx >= 0 && fx < kFW && fy >= 0 && fy < kFH) {
                const double f = EllipseAt(fx, fy, 0, 0, kFW - 1, kFH - 1);
                const double a = f < 0.72 ? 1.0 : std::max(0.0, (1.0 - f) / 0.28);
                for (int k = 0; k < 3; k++) c[k] = look.at(fx, fy)[k] * a + c[k] * (1.0 - a);
            }
            for (int k = 0; k < 3; k++) d[k] = uint8_t(std::min(255.0, c[k]));
        }
    if (picture && picture_w >= 64 && picture_h >= 64 && picture->size() == size_t(picture_w) * size_t(picture_h) * 4)
        out = Scaled(Image{picture_w, picture_h, *picture}, 0, 0, picture_w, picture_h, 64, 64);
    if (face64) *face64 = out.px;
    std::vector<uint8_t> dxt = scx::EncodeDxt1(out.px, 64, 64);
    if (fingerprint && dxt.size() == 64 * 64 / 2) {   // ROTK Fix's (textures.c, examine): size, format, rows of blocks
        unsigned long long f = 1469598103934665603ull;
        f = (f ^ 64u) * 1099511628211ull;
        f = (f ^ 64u) * 1099511628211ull;
        f = (f ^ 0x31545844u) * 1099511628211ull;   // D3DFMT_DXT1
        for (size_t i = 0; i < dxt.size(); i += 8) {   // (16 rows of 128 bytes: whole 8s)
            unsigned long long v;
            std::memcpy(&v, &dxt[i], 8);
            f = (f ^ v) * 1099511628211ull;
            f ^= f >> 29;
        }
        *fingerprint = f;
    }
    auto res = scx::Read(glob);
    for (const scx::Resource& r : res) {
        if (r.type != "txfg") continue;
        std::vector<uint8_t> d;
        scx::Texture t;
        if (!scx::Data(glob, r, d) || !scx::FindTexture(d, "faramir", t)) continue;
        if (t.w != 64 || t.h != 64 || !scx::IsDxt1(t.format)) break;
        if (scx::PatchData(glob, r, t.at, dxt)) return true;
        why = "her face does not fit in the game's file";
        return false;
    }
    why = "Faramir's face not found";
    return false;
}

bool MakeFace(const std::vector<uint8_t>& picture, int picture_w, int picture_h, std::vector<uint8_t>& dxt,
              unsigned long long& fingerprint) {
    if (picture_w < 64 || picture_h < 64 || picture.size() != size_t(picture_w) * size_t(picture_h) * 4) return false;
    const Image out = Scaled(Image{picture_w, picture_h, picture}, 0, 0, picture_w, picture_h, 64, 64);
    dxt = scx::EncodeDxt1(out.px, 64, 64);
    if (dxt.size() != 64 * 64 / 2) return false;
    unsigned long long f = 1469598103934665603ull;   // ROTK Fix's (as BuildPortrait's)
    f = (f ^ 64u) * 1099511628211ull;
    f = (f ^ 64u) * 1099511628211ull;
    f = (f ^ 0x31545844u) * 1099511628211ull;
    for (size_t i = 0; i < dxt.size(); i += 8) {
        unsigned long long v;
        std::memcpy(&v, &dxt[i], 8);
        f = (f ^ v) * 1099511628211ull;
        f ^= f >> 29;
    }
    fingerprint = f;
    return true;
}

unsigned long long RotkFixFingerprint(const uint8_t* dxt, int w, int h) {
    unsigned long long f = 1469598103934665603ull;
    f = (f ^ unsigned(w)) * 1099511628211ull;
    f = (f ^ unsigned(h)) * 1099511628211ull;
    f = (f ^ 0x31545844u) * 1099511628211ull;   // D3DFMT_DXT1
    const size_t n = size_t((w + 3) / 4) * size_t((h + 3) / 4) * 8;
    for (size_t i = 0; i + 8 <= n; i += 8) {   // (rows of whole 8s for any width of 4 or more)
        unsigned long long v;
        std::memcpy(&v, &dxt[i], 8);
        f = (f ^ v) * 1099511628211ull;
        f ^= f >> 29;
    }
    return f;
}

bool PutFace(std::vector<uint8_t>& glob, const char* texture, const std::vector<uint8_t>& dxt) {
    if (dxt.size() != 64 * 64 / 2) return false;
    const auto res = scx::Read(glob);
    for (size_t i = 0; i < res.size(); i++) {
        if (res[i].type != "txfg") continue;
        std::vector<uint8_t> d;
        scx::Texture t;
        if (!scx::Data(glob, res[i], d) || !scx::FindTexture(d, texture, t)) continue;
        if (t.w != 64 || t.h != 64 || !scx::IsDxt1(t.format)) return false;
        if (scx::PatchData(glob, res[i], t.at, dxt)) return true;
        // packed, it does not fit in the place of the game's (a photo packs less): the resource made again
        std::memcpy(&d[t.at], dxt.data(), dxt.size());
        std::vector<uint8_t> out = scx::Rebuild(glob, res, {{i, &d}});
        if (out.empty()) return false;
        glob.swap(out);
        return true;
    }
    return false;
}

// ROTKPlus: her hero file next to Faramir's in one level (two players, one of each). Every resource of a package has
// a header ("SHDR": a flag, its type, its number, its size) and the character's template ("Cact") lists its resources
// by type and number (its "LSRa"); the two files had the same numbers (0x9471...), so the level found only one of
// each and the second player's model had no animations (crash at 0x45F923 as the level began, 14/11/2026). Here the
// numbers from first to first + 0x10 become number + shift, in the headers and in the template's list. The sounds'
// ("shdr", "samp": slot 3, "the next one" for the game) and the package's own ("RPNS") are left as they are.
// (first 0: every number of the file's own resources; keyByte: the keys' high byte)
static bool OwnType(const uint8_t* t) {
    return std::memcmp(t, "rdhs", 4) && std::memcmp(t, "pmas", 4) && std::memcmp(t, "SNPR", 4) && std::memcmp(t, "tcaC", 4);
}
bool Renumber(std::vector<uint8_t>& file, uint32_t first, uint32_t shift, std::string& why, uint8_t keyByte) {
    std::vector<uint32_t> own;
    for (size_t p = 0; p + 20 <= file.size(); p += 4)
        if (!std::memcmp(&file[p], "RDHS", 4) && OwnType(&file[p + 8])) own.push_back(U32(file, p + 12));
    auto mine = [&](uint32_t v) {
        if (first) return v >= first && v < first + 0x10;
        return std::find(own.begin(), own.end(), v) != own.end();
    };
    auto res = scx::Read(file);
    std::vector<uint8_t> cact;
    size_t ci = res.size();
    for (size_t i = 0; i < res.size(); i++)
        if (res[i].type == "Cact" && scx::Data(file, res[i], cact)) { ci = i; break; }
    if (ci == res.size()) { why = "no Cact"; return false; }
    int changed = 0;
    for (size_t o = 0; o + 12 <= cact.size(); o += 4) {
        if (std::memcmp(&cact[o], "LSRa", 4) != 0) continue;
        const uint32_t size = U32(cact, o + 4), n = size >= 12 ? (size - 12) / 8 : 0;   // (its size: +8 is not a count)
        for (uint32_t k = 0; k < n && o + 12 + k * 8 + 8 <= cact.size(); k++) {
            uint32_t v = U32(cact, o + 12 + k * 8 + 4);
            if (mine(v)) { v += shift; std::memcpy(&cact[o + 12 + k * 8 + 4], &v, 4); changed++; }
        }
        break;
    }
    if (!changed) { why = "the template's list not understood"; return false; }
    // the rigs' keys too (+8 of a rig's, bank's or event table's data, +0x80 of a mesh's: what binds them together),
    // each one's high byte made 0x5E
    std::vector<std::vector<uint8_t>> keyed;
    keyed.reserve(res.size());
    std::vector<std::pair<size_t, const std::vector<uint8_t>*>> rep = {{ci, &cact}};
    for (size_t i = 0; i < res.size(); i++) {
        const std::string& t = res[i].type;
        const bool k8 = t == "rcb " || t == "bnk " || t == "evt ", k80 = t == "scbm";
        if (!k8 && !k80) continue;
        std::vector<uint8_t> d;
        if (!scx::Data(file, res[i], d)) continue;
        const size_t at = k8 ? 8 : 0x80;
        if (d.size() < at + 4) continue;
        uint32_t key = U32(d, at);
        if (!key || ((key >> 24) != 0 && (key >> 24) != 0x5E)) continue;   // (0x5E: Éowyn's file, for its solo copy)
        key = (key & 0xFFFFFF) | uint32_t(keyByte) << 24;
        std::memcpy(&d[at], &key, 4);
        keyed.push_back(std::move(d));
        rep.push_back({i, &keyed.back()});
    }
    std::sort(rep.begin(), rep.end());
    std::vector<uint8_t> out = scx::Rebuild(file, res, rep);
    if (out.empty()) { why = "the file could not be put together again"; return false; }
    int heads = 0;
    for (size_t p = 0; p + 20 <= out.size(); p += 4) {   // "SHDR" as it is in the file (little-endian: "RDHS")
        if (std::memcmp(&out[p], "RDHS", 4) != 0) continue;
        if (!OwnType(&out[p + 8])) continue;
        uint32_t v = U32(out, p + 12);
        if (mine(v)) { v += shift; std::memcpy(&out[p + 12], &v, 4); heads++; }
    }
    if (!heads) { why = "no headers to renumber"; return false; }
    file.swap(out);
    return true;
}

// ROTKPlus: a 64 x 64 DXT1 face of the shared file's ("faramir": his HUD face, or hers once BuildPortrait put it there)
bool HudFace(const std::vector<uint8_t>& glob, const char* name, std::vector<uint8_t>& dxt) {
    for (const scx::Resource& r : scx::Read(glob)) {
        if (r.type != "txfg") continue;
        std::vector<uint8_t> d;
        scx::Texture t;
        if (!scx::Data(glob, r, d) || !scx::FindTexture(d, name, t)) continue;
        if (t.w != 64 || t.h != 64 || !scx::IsDxt1(t.format) || t.at + 64 * 64 / 2 > d.size()) return false;
        dxt.assign(d.begin() + long(t.at), d.begin() + long(t.at) + 64 * 64 / 2);
        return true;
    }
    return false;
}

// ROTKPlus: Faramir's voice quiet in an event table of the game (her figure on the turntable, Eowyn.cpp)
bool QuietEvents(std::vector<uint8_t>& evt) { return QuietVoice(evt); }

// ROTKPlus: a submesh of a model's first part (the one drawn with `texture`) made shorter: its vertices under `cut`
// (a fraction of the model's height) brought up, their distance under it times `keep`, and toward the head's middle
// as they come up; behind the head they stay down to the nape (under it there is no head: the face would be seen
// from inside). Only near the head (the collar's pieces with the same texture stay). The game's head has no scalp
// under the hair or the helm: the hair is shortened, not taken away (Arondir: Legolas' long hair, 14/11/2026)
bool TrimSubmesh(std::vector<uint8_t>& mesh, const char* texture, float cut, float keep, const float* uv, int boxes) {
    const size_t S = 0x310;
    if (mesh.size() < S + 0x340) return false;
    auto f = [&](size_t o) { float v; std::memcpy(&v, &mesh[o], 4); return v; };
    auto u = [&](size_t o) { uint32_t v; std::memcpy(&v, &mesh[o], 4); return v; };
    const size_t p = S + u(S + 0x2B0);
    const uint32_t nsub = u(p + 0x74);
    float top = -1e9f, bottom = 1e9f;
    for (uint32_t k = 0; k < nsub && k < 20; k++) {
        const size_t r = p + 0x78 + size_t(k) * 0x40;
        for (uint32_t i = 0; i < u(r); i++) {
            const size_t o = S + u(r + 4) + size_t(i) * 48;
            if (o + 48 > mesh.size()) return false;
            top = std::max(top, f(o + 4));
            bottom = std::min(bottom, f(o + 4));
        }
    }
    const float y = bottom + (top - bottom) * cut;
    bool done = false;
    for (uint32_t k = 0; k < nsub && k < 20; k++) {
        const size_t r = p + 0x78 + size_t(k) * 0x40;
        if (strncmp(reinterpret_cast<const char*>(&mesh[r + 0x20]), texture, 16)) continue;
        double cx = 0, cz = 0;
        int n = 0;
        for (uint32_t i = 0; i < u(r); i++) {
            const size_t o = S + u(r + 4) + size_t(i) * 48;
            if (f(o + 4) >= y) { cx += f(o); cz += f(o + 8); n++; }
        }
        if (!n) continue;
        cx /= n;
        cz /= n;
        float rad = 0;   // the head's half width: the submesh's vertices above the cut
        for (uint32_t i = 0; i < u(r); i++) {
            const size_t o = S + u(r + 4) + size_t(i) * 48;
            if (f(o + 4) >= y) rad = std::max(rad, float(std::hypot(f(o) - cx, f(o + 8) - cz)));
        }
        const float h = top - bottom, span = h * 0.10f, nape = y - h * 0.06f;
        for (uint32_t i = 0; i < u(r); i++) {
            const size_t o = S + u(r + 4) + size_t(i) * 48;
            const float vy = f(o + 4), dx = f(o) - float(cx), dz = f(o + 8) - float(cz);
            if (vy >= y) continue;
            // only the hair's: its texels in the boxes of the texture where the hair is drawn (the collar's pieces, with
            // the same texture, elsewhere; moved, they stretched into flaps: 14/11/2026)
            bool in_box = boxes <= 0;
            float tu = f(o + 40), tv = f(o + 44);
            tu -= std::floor(tu);
            tv -= std::floor(tv);
            for (int b = 0; b < boxes; b++)
                in_box |= tu >= uv[4 * b] && tv >= uv[4 * b + 1] && tu < uv[4 * b + 2] && tv < uv[4 * b + 3];
            if (!in_box) continue;
            const float to = dz < -0.15f * rad ? nape : y;
            if (vy >= to) continue;
            const float ny = to - (to - vy) * keep;
            const float in = std::min(1.0f, (to - vy) / span) * 0.35f;
            const float nx = f(o) - dx * in, nz = f(o + 8) - dz * in;
            std::memcpy(&mesh[o], &nx, 4);
            std::memcpy(&mesh[o + 4], &ny, 4);
            std::memcpy(&mesh[o + 8], &nz, 4);
        }
        done = true;
    }
    return done;
}

// ROTKPlus: a model's first part reshaped by a list of operations (each look's, Eowyn.cpp kShapes), separated by ';':
//   <op> <texture> [ymin=Y] [ymax=Y] [ax=X] [axmin=X] [uv=u0,v0,u1,v1 ...] <the op's own>
// the vertices of the submesh drawn with <texture> that are between ymin and ymax (the model's height, its feet at 0),
// no farther than ax (nor nearer than axmin) from the middle of those vertices across (x), and with their texel in one
// of the uv boxes (none: any). The middle (x, z) is that of the picked vertices.
//   stretch to=Y f=F [in=I]   under Y: their distance under it times F (F < 1 shorter, > 1 longer), and toward the
//                             middle by I as they go down (a beard made short, hair made long)
//   scale base=Y s=S [sy=SY]  around the middle, across times S, above Y their height over it times SY
//   cyl box=u0,v0,u1,v1        their texels laid out anew round the middle (a cylinder, its seam behind), the top at
//                             v0: a helm's texels moved where the look's texture has hair for them
// The game's heads have no skull under hair or helms: they are reshaped, never taken away (14/11/2026)
namespace {
struct Pick {
    std::string texture;
    float ymin = -1e9f, ymax = 1e9f, ax = 1e9f, axmin = 0.0f;
    std::vector<float> uv;
};
bool Floats(const std::string& v, float* out, int n) {
    std::stringstream ss(v);
    std::string x;
    int k = 0;
    while (k < n && std::getline(ss, x, ',')) out[k++] = std::strtof(x.c_str(), nullptr);
    return k == n;
}
}  // namespace

bool Reshape(std::vector<uint8_t>& mesh, const char* ops, std::string& log) {
    const size_t S = 0x310;
    if (mesh.size() < S + 0x340) { log = "the model not understood"; return false; }
    auto f = [&](size_t o) { float v; std::memcpy(&v, &mesh[o], 4); return v; };
    auto u = [&](size_t o) { uint32_t v; std::memcpy(&v, &mesh[o], 4); return v; };
    auto put = [&](size_t o, float v) { std::memcpy(&mesh[o], &v, 4); };
    const size_t p = S + u(S + 0x2B0);
    const uint32_t nsub = u(p + 0x74);
    std::stringstream all(ops);
    std::string one;
    bool ok = true;
    while (std::getline(all, one, ';')) {
        std::stringstream ws(one);
        std::string op, w;
        Pick pk;
        if (!(ws >> op >> pk.texture)) continue;
        std::map<std::string, std::string> kv;
        while (ws >> w) {
            const size_t eq = w.find('=');
            if (eq == std::string::npos) continue;
            const std::string k = w.substr(0, eq), v = w.substr(eq + 1);
            if (k == "uv") { float b[4]; if (Floats(v, b, 4)) pk.uv.insert(pk.uv.end(), b, b + 4); }
            else kv[k] = v;
        }
        auto num = [&](const char* k, float d) { auto it = kv.find(k); return it == kv.end() ? d : std::strtof(it->second.c_str(), nullptr); };
        pk.ymin = num("ymin", pk.ymin); pk.ymax = num("ymax", pk.ymax); pk.ax = num("ax", pk.ax); pk.axmin = num("axmin", pk.axmin);
        // the picked vertices (their places in the mesh)
        std::vector<size_t> at;
        for (uint32_t k = 0; k < nsub && k < 20; k++) {
            const size_t r = p + 0x78 + size_t(k) * 0x40;
            if (strncmp(reinterpret_cast<const char*>(&mesh[r + 0x20]), pk.texture.c_str(), 16)) continue;
            for (uint32_t i = 0; i < u(r); i++) {
                const size_t o = S + u(r + 4) + size_t(i) * 48;
                if (o + 48 > mesh.size()) break;
                const float y = f(o + 4);
                if (y < pk.ymin || y > pk.ymax) continue;
                bool in = pk.uv.empty();
                float tu = f(o + 40), tv = f(o + 44);
                tu -= std::floor(tu);
                tv -= std::floor(tv);
                for (size_t b = 0; b + 4 <= pk.uv.size(); b += 4)
                    in |= tu >= pk.uv[b] && tv >= pk.uv[b + 1] && tu < pk.uv[b + 2] && tv < pk.uv[b + 3];
                if (in) at.push_back(o);
            }
        }
        double cx = 0, cz = 0;
        for (size_t o : at) { cx += f(o); cz += f(o + 8); }
        if (at.empty()) { log += " " + op + " " + pk.texture + ": no vertex;"; ok = false; continue; }
        cx /= double(at.size());
        cz /= double(at.size());
        std::vector<size_t> sel;
        for (size_t o : at) {
            const float d = std::fabs(f(o) - float(cx));
            if (d <= pk.ax && d >= pk.axmin) sel.push_back(o);
        }
        float top = -1e9f, bot = 1e9f;
        for (size_t o : sel) { top = std::max(top, f(o + 4)); bot = std::min(bot, f(o + 4)); }
        if (op == "stretch") {
            const float to = num("to", top), fac = num("f", 1.0f), in = num("in", 0.0f), span = 0.1f;
            for (size_t o : sel) {
                const float vy = f(o + 4);
                if (vy >= to) continue;
                const float k = std::min(1.0f, (to - vy) / span) * in;
                put(o, f(o) + (float(cx) - f(o)) * k);
                put(o + 8, f(o + 8) + (float(cz) - f(o + 8)) * k);
                put(o + 4, to - (to - vy) * fac);
            }
        } else if (op == "scale") {
            const float base = num("base", bot), sc = num("s", 1.0f), sy = num("sy", 1.0f);
            for (size_t o : sel) {
                put(o, float(cx) + (f(o) - float(cx)) * sc);
                put(o + 8, float(cz) + (f(o + 8) - float(cz)) * sc);
                if (f(o + 4) > base) put(o + 4, base + (f(o + 4) - base) * sy);
            }
        } else if (op == "cyl") {
            float b[4] = { 0, 0, 1, 1 };
            Floats(kv["box"], b, 4);
            for (size_t o : sel) {
                const float a = std::atan2(f(o) - float(cx), f(o + 8) - float(cz));   // 0 in front, +-pi behind
                put(o + 40, b[0] + (a / 6.2831853f + 0.5f) * (b[2] - b[0]));
                put(o + 44, b[1] + (top - f(o + 4)) / std::max(1e-4f, top - bot) * (b[3] - b[1]));
            }
        } else { log += " " + op + ": not known;"; ok = false; continue; }
        char line[160];
        std::snprintf(line, sizeof line, " %s %s: %d vertices;", op.c_str(), pk.texture.c_str(), int(sel.size()));
        log += line;
    }
    return ok;
}

}  // namespace rotk::eowyn
