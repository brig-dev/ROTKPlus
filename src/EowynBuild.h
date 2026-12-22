#pragma once
// ROTKPlus (C++17, MSVC or mingw-w64 g++): from Athelas by Shagg (MIT, Copyright (c) 2026 Shagg), the Xbox port's
// ports/rotk-xbox/rotkxbox/src/game/rotk_eowyn_build.h, for the PC's files (Pelennor Fields is Data\Game\pel\pel02.scw).
// Éowyn in Faramir's place (rotk_eowyn.cpp): her pieces from the player's own Pelennor Fields (pel02.scx) put in
// Faramir's files, as they are read. No game data here.
#include <cstdint>
#include <string>
#include <vector>

namespace rotk::eowyn {

// her pieces: the textures, the mesh and the rig (for its bones) of the player in the level's scenes
struct Pieces {
    std::vector<uint8_t> textures, mesh, rig;
};
bool FindPieces(const std::vector<uint8_t>& pel02, Pieces& out, std::string& why);
bool QuietEvents(std::vector<uint8_t>& evt);
bool HudFace(const std::vector<uint8_t>& glob, const char* name, std::vector<uint8_t>& dxt);
bool Reshape(std::vector<uint8_t>& mesh, const char* ops, std::string& log);   // ROTKPlus: a look's shape (see the .cpp)
bool TrimSubmesh(std::vector<uint8_t>& mesh, const char* texture, float cut, float keep, const float* uv = nullptr, int boxes = 0);   // ROTKPlus: hair made short   // ROTKPlus: a HUD face's DXT1
bool Renumber(std::vector<uint8_t>& file, uint32_t first, uint32_t shift, std::string& why, uint8_t keyByte = 0x5E);   // ROTKPlus: its resources' numbers   // ROTKPlus: the voice's channel (2) of an event table made quiet

// a hero file of Faramir's (Char_Far, Foll_Far) with her mesh and textures: his rig, moves and weapons stay his. Her
// mesh is bound to his skeleton (each of her bones to his of the same name, else the nearest by where it is), with his
// bow and arrow. His voice (his events' channel 2) is made quiet
bool BuildHero(const std::vector<uint8_t>& faramir, const Pieces& her, std::vector<uint8_t>& out, std::string& why,
               bool helm = true);   // ROTKPlus: helm false = without her helm (her shield kept)
// the menus' file (Fro03): Faramir's figure on the character select dressed as her, in place
bool BuildMenu(std::vector<uint8_t>& fro03, const Pieces& her, std::string& why);
// ROTKPlus, for her as a tenth hero: her figure for the character select, bound to the skeleton of Faramir's figure
// there (without her helm), and her textures, to be loaded beside his (Fro03 itself unchanged)
bool BuildFigure(const std::vector<uint8_t>& fro03, const Pieces& her, std::vector<uint8_t>& mesh, std::vector<uint8_t>& textures,
                 std::string& why, std::vector<uint8_t>* with_helm = nullptr);
// ROTKPlus, the costumes on the character select: a hero file's mesh (by its name, "ARAc" in Char_ArC), its rig and its
// textures (the pack whose first picture is named so), and that mesh bound to the skeleton of a figure of the menu
// ("ARAx", Aragorn's)
bool FindHeroPieces(const std::vector<uint8_t>& file, const char* mesh_name, const char* texture_name, Pieces& out,
                    std::string& why);
// keep: the parts kept (by name, the first ones in their order, empty: all); arms: parts of the menu's figure added
// (its sword, bow and arrow), with its textures of those names into textures (else textures is the look's own)
bool BuildCostume(const std::vector<uint8_t>& fro03, const char* menu_mesh, const Pieces& hero, std::vector<uint8_t>& mesh,
                  std::string& why, const std::vector<std::string>& keep = {}, const std::vector<std::string>& arms = {},
                  const char* menu_textures = nullptr, const std::vector<std::string>& arm_textures = {},
                  std::vector<uint8_t>* textures = nullptr);
// a hero file (Char_Mer, Char_Far) with another look: that mesh on the hero's skeleton, its textures, the parts kept as
// above, the hero's own arms parts added with their textures. Its moves, voice, level and upgrades stay the hero's
bool BuildLook(const std::vector<uint8_t>& hero_file, const char* hero_mesh, const char* hero_textures, const Pieces& look,
               const std::vector<std::string>& keep, const std::vector<std::string>& arms,
               const std::vector<std::string>& arm_textures, std::vector<uint8_t>& out, std::string& why,
               bool quiet_voice = false);   // (Éowyn's looks: Faramir's voice quiet, as BuildHero)
// the game's shared file (GlobScen): Faramir's face on the HUD as hers (made from her face texture), in place
// ROTKPlus: or from a picture of the player's (RGBA, any size, laid out as the game's 64 x 64: head and shoulders in its
// top left 33 x 38), scaled to 64 x 64. face64 gets the face as put (RGBA), fingerprint ROTK Fix's for it (the name of
// its replacement in ROTKFix\textures\replace: 64x64_<fingerprint>.png)
bool BuildPortrait(std::vector<uint8_t>& globscen, const Pieces& her, std::string& why,
                   const std::vector<uint8_t>* picture = nullptr, int picture_w = 0, int picture_h = 0,
                   std::vector<uint8_t>* face64 = nullptr, unsigned long long* fingerprint = nullptr);

// ROTKPlus: a HUD face (64 x 64, DXT1, 2048 bytes) from a picture laid out as BuildPortrait's, with ROTK Fix's
// fingerprint for it (the costumes' faces, Eowyn.cpp)
bool MakeFace(const std::vector<uint8_t>& picture, int picture_w, int picture_h, std::vector<uint8_t>& dxt,
              unsigned long long& fingerprint);
// ROTKPlus: ROTK Fix's fingerprint of a DXT1 picture (textures.c, examine: size, format, rows of blocks), the name of
// its replacement in ROTKFix\textures\replace (<w>x<h>_<fingerprint>.png)
unsigned long long RotkFixFingerprint(const uint8_t* dxt1, int w, int h);
// ROTKPlus: the HUD face `texture` (the game's: "gandalf", "faramir"...) of the shared file made `dxt`, in place
bool PutFace(std::vector<uint8_t>& globscen, const char* texture, const std::vector<uint8_t>& dxt);

// ROTKPlus: parts of `from` (by name, already on the same skeleton) added after `mesh`'s (TttBuild.cpp)
bool AppendParts(std::vector<uint8_t>& mesh, const std::vector<uint8_t>& from, const std::vector<std::string>& names);

}  // namespace rotk::eowyn
