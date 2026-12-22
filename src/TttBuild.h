#pragma once
// ROTKPlus (C++17, MSVC or mingw-w64 g++): characters of The Two Towers (the Xbox game, 2002: the player's own disc
// image) as looks of this game's heroes. Read in the way of The Two Towers Recompiled (Gumpolas and contributors, MIT:
// twotowers/src/heroes.c, tools/rig): a level file (worlds\*.bfa) is a list of resources by key and type (100 a model
// " XBG", 150 an animation set "aniz", 300 a texture "xb"); a model has parts, each with its vertices (48 bytes:
// position, normal, uv, two {palette slot * 3, weight}), a triangle strip and a palette {skeleton bone, slot}. No game
// data here: everything is made from the player's own files.
#include <cstdint>
#include <string>
#include <vector>

namespace rotk::ttt {

struct Legs;     // (below)
struct Weapon;   // (below)

// a resource of a level file by key and type: its bytes (to the next resource); empty when none
std::vector<uint8_t> Resource(const std::vector<uint8_t>& level, uint32_t key, uint32_t type);

// A hero's PC model (OBW, "PCsk") with its first part ("01") made of a Two Towers model: its vertices turned and
// scaled into this game's (y up, the arms along z), each of its bones bound to the hero's nearest (by where the
// vertices of each lie), all of it drawn with the hero's texture `body_texture`; the hero's submeshes named in `keep`
// (his scabbard...) stay in that part, his other parts (his sword, staff, shadow) after it.
// `ttt_anim` is its animation set (its skeleton, "aniz"): the model's arms, down in its bind pose, are turned up level
// at the shoulders as this game's heroes stand (their arms straight out), before anything else
bool BuildMesh(const std::vector<uint8_t>& ttt_mesh, const std::vector<uint8_t>& ttt_anim, const std::vector<uint8_t>& hero_mesh,
               const char* body_texture,
               const std::vector<std::string>& keep, std::vector<uint8_t>& out, std::string& why,
               const std::vector<std::string>& drop = {},   // (the hero's parts left out: Aragorn's cloak on Isildur)
               const Legs* legs = nullptr, const Weapon* weapon = nullptr);
// the hero's texture pack with `body_texture`'s pictures made the Two Towers texture's (DXT1, the same size)
// a picture (RGBA) as a Two Towers DXT1 texture with all its smaller pictures ("xb"), for BuildTextures (ours, RPM1)
std::vector<uint8_t> MakeXb(const std::vector<uint8_t>& rgba, int w, int h);
bool BuildTextures(const std::vector<uint8_t>& ttt_texture, const std::vector<uint8_t>& hero_pack, const char* body_texture,
                   std::vector<uint8_t>& out, std::string& why);

// the pixels of a texture that one of the hero's parts kept uses, coloured (Gandalf the Grey's staff, white on the PC's
// Gandalf the White: dark wood). Only those its other parts do not use too; the colour times their light
// Legs from a model of this game in place of the Two Towers character's (test of 14/11/2026: Elrond's legs, on
// Legolas', swelled in his moves; Isildur's long robe): ours under `cut` of the height left out, the model's triangles
// drawn with `textures` under `below` of its height added (on the hero's bones by the hero's nearest leg vertices;
// a cloak's behind the legs left out), drawn with copies of those textures named prefix0, prefix1... coloured
struct Legs {
    const std::vector<uint8_t>* mesh = nullptr;   // its model (PCsk); none: the hero's own
    const std::vector<uint8_t>* pack = nullptr;   // its textures; none: the hero's own (before ours replace any)
    std::vector<std::string> textures;
    float below = 0.47f, cut = 0.40f;
    uint8_t r = 128, g = 128, b = 128;
    const char* prefix = "leg";                   // (at most 6 letters: a texture's name has 8)
    bool cloak = false;                           // the model's cloak instead: its triangles with those textures not
                                                  // taken as legs (behind or at the sides), at any height
    const Legs* next = nullptr;                   // more of them (each its own textures and colour; `cut` the first's)
};
// the copies of the legs' textures added to a pack (from legs.pack, else from `own`), coloured
bool AddLegTextures(std::vector<uint8_t>& pack, const std::vector<uint8_t>& own, const Legs& legs);

// A weapon of The Two Towers, a prop ("prxb", a level's resource of type 200: Sauron's mace in the Last Alliance's
// prologue), in the hero's hand in place of his sword's part (01SWORD: kept, all of it at one point): the prop's origin
// where the hand holds the sword, its +y along the sword toward its tip, on the sword's bones, drawn with the sword's
// texture made the prop's (its texture, type 300, DXT1). Without that part the hero keeps his own
struct Weapon {
    std::vector<uint8_t> prop;
    std::vector<uint8_t> texture;
    const char* replaces = "01SWORD";
};

struct Tint {
    const char* part;      // "01STAFF"
    const char* texture;   // "gansword"
    uint8_t r, g, b;       // their colour where they are white
};

// a hero file (Char_Gan.scw) with its model (by name) and its body texture made the Two Towers character's
bool BuildHeroFile(const std::vector<uint8_t>& hero_file, const char* hero_mesh, const char* body_texture, const std::vector<std::string>& keep,
                   const std::vector<uint8_t>& ttt_mesh, const std::vector<uint8_t>& ttt_anim, const std::vector<uint8_t>& ttt_texture,
                   std::vector<uint8_t>& out, std::string& why, const Tint* tint = nullptr, const std::vector<std::string>& drop = {},
                   const Legs* legs = nullptr, const Weapon* weapon = nullptr);
// the menu's figure of a hero (Fro03's "GANx") made the Two Towers character's: its model and its textures, to be
// loaded beside the game's (Eowyn.cpp, the looks)
bool BuildFigure(const std::vector<uint8_t>& fro03, const char* menu_mesh, const char* body_texture, const std::vector<std::string>& keep,
                 const std::vector<uint8_t>& ttt_mesh, const std::vector<uint8_t>& ttt_anim, const std::vector<uint8_t>& ttt_texture,
                 std::vector<uint8_t>& mesh, std::vector<uint8_t>& textures, std::string& why, const Tint* tint = nullptr,
                 const std::vector<std::string>& drop = {}, const Legs* legs = nullptr, const Weapon* weapon = nullptr);
// a model and its texture pack of a file of this game (a level's: Black Gate's soldier of Gondor, GSWa), by the model's name
bool PcModel(const std::vector<uint8_t>& file, const char* name, std::vector<uint8_t>& mesh, std::vector<uint8_t>& pack);
// a file of the player's Two Towers disc: an Xbox disc image (ISO), or a folder with the disc's files
bool ReadDiscFile(const std::string& disc, const char* path, std::vector<uint8_t>& out);

}  // namespace rotk::ttt
