// Eowyn.cpp - [General] Eowyn=1: Éowyn chosen in Faramir's place.
// Language: C++17, MSVC or mingw-w64 g++, Win32.
//
// The way of Athelas' Xbox port (Shagg, MIT: rotk_eowyn.cpp), for the PC. Éowyn is in the game's own data: Pelennor
// Fields (Data/Game/pel/pel02.scw) has her as the hero of its scenes, with a mesh, a skeleton and textures of her own.
// From the player's own files EowynBuild.cpp makes, once, in ROTKPlus_eowyn next to rotk.exe:
//   Char_Far.scw and Foll_Far.scw   Faramir's hero files (playing and as an ally) with her mesh bound to his skeleton,
//                                   his sword, bow and arrow in her hands, her textures, his voice quiet: his moves,
//                                   combos, level, experience and upgrades are hers (she shares his saves);
//   fro03.scw                       the menus' level with her figure in his place on the character select;
//   GlobScen.scw                    the game's shared file with her face as his portrait on the HUD.
// They are made again only when one of the files they come from changes (stamp.txt), on a thread of their own from
// the start. The game reads them because the list of the files a level loads (0x4E0690, the call at 0x4BEDA1, Coop.cpp
// hooks it) is changed to point there ("Data/../ROTKPlus_eowyn/Char_Far.scw": the same names, from the game's folder).
// The name the game shows for Faramir ("faramir", its texts' key, 0x4E3F00) becomes "Eowyn" (the game's fonts have no
// accented capital E). Nothing of the game is in ROTKPlus: what it needs comes from the player's own copy. When
// something is not as expected Faramir stays Faramir, and the log says why.
#include "ROTKPlus.h"
#include <objbase.h>
#include <wincodec.h>
#include "EowynBuild.h"
#include "EowynScx.h"
#include "TttBuild.h"
#include <algorithm>
#include <fstream>
#include <map>
#include <math.h>
#include <iterator>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

static int    g_mode;                            // [General] Eowyn: 1 in Faramir's place, 2 a tenth hero
static bool   g_on;                              // either
static HANDLE g_done;                            // set when the files are ready (or not)
static bool   g_hero, g_follower, g_menu, g_hud; // which ones are
static const char kStampVersion[] = "eowyn 44";   // a new one makes them again
// the tenth hero's place on the turntable (below, with the tenth hero)
static uint8_t* g_tt;            // the turntable that has her figure
static uint32_t g_farFigure;     // its own 9th figure, Faramir's
static bool     g_showEowyn;     // she is the 9th figure now
static bool     g_showSauron;    // Sauron is in Gandalf's place now (the 11th place, right of Gandalf)
static bool     g_eowynHero;     // hero 8 was chosen with her in front by some player: that player is Éowyn
static bool     g_eowynOf[4];    // ... by player 1-4 ([player - 1]); g_farOf: hero 8 chosen with Faramir in front
static bool     g_farOf[4];
static int      g_placeOf[4] = { -1, -1, -1, -1 };   // each player's place (0-8 the game's heroes, 9 Éowyn), -1 none
static int      g_lookOf[4];     // ... and the look it was chosen with (0 the place's own): with the place, who it is
static void     Place(uint32_t from, uint32_t to);
static bool     g_helm;          // her hero file with her helm is there (Eowyn=2: without it by default)
static const char* const kNames[11] = { "Aragorn", "Legolas", "Gimli", "Gandalf", "Sam", "Frodo", "Pippin", "Merry", "Faramir", "Eowyn", "Sauron" };

enum { FIG_EOWYN, FIG_EOWYN_HELM, FIG_EOWYN_ROHAN, FIG_ARAGORN, FIG_SAM, FIG_FRODO, FIG_MERRY, FIG_FARAMIR_GONDOR, FIG_GANDALF_GREY, FIG_SARUMAN, FIG_ISILDUR, FIG_ELROND, FIG_BOROMIR,
       FIG_SAURON, FIG_WITCHKING, FIG_MOUTH, FIG_GALADRIEL,
       FIG_ARWEN, FIG_ARONDIR, FIG_BILBO, FIG_THORIN, FIG_DURIN, FIG_HALBRAND, FIG_NAZGUL, FIG_COUNT };
struct Figure {
    const char* name;       // its files: ROTKPlus_eowyn\figure_<name>_mesh.bin, _textures.bin
    int hero;               // whose figure's template it copies (8 = Faramir's for hers)
    int place;              // its place on the turntable (9 = Éowyn's)
    int look;               // 0 the place's own (Éowyn's without her helm), 1, 2 its other looks, in turn with up and down
    const char* file;       // the look's mesh: the file it is in, its name, its textures' pack, the menu's figure it is
    const char* mesh;       //   bound to
    const char* textures;
    const char* menu;
    const char* keep[5];    // its parts kept (none: all of them)
    bool arms;              // Faramir's sword, bow and arrow added (his looks)
    const char* hide[3];    // parts hidden on the turntable, as the game hides them on its own figures (0x456D70)
    const char* level;      // the levels' package: ours, made from heroFile, in ROTKPlus_eowyn (or the game's:
    const char* heroFile;   //   "Data/Player/...")
    const char* heroMesh;
    const char* heroTextures;
    const char* title;      // its name (the same in every language), or
    int titleText;          //   the name in Players.cpp's texts (PlayersLookName), -1 none
    const char* steel[3];   // its textures made bright steel (Galadriel's armour: Éowyn's leather and mail made silver)
    bool built;             // its files are there
    uint8_t *meshRes, *texRes;   // loaded with the menu
    uint8_t* evtRes;             // hers: Faramir's figure's events, his voice quiet (with the menu too)
    uint32_t entity;        // made for the turntable that has it
};
static const char kBow[] = "01RNGD000_BOW", kArrow[] = "01RNGD000_ARRO", kDagger[] = "01MELE000_DAG";
static Figure g_figs[FIG_COUNT] = {
    { "eowyn", 8, 9, 0, nullptr, nullptr, nullptr, nullptr, {}, false, { kBow, kArrow }, "Char_Far.scw", nullptr, nullptr, nullptr, nullptr, -1 },
    { "eowyn_helm", 8, 9, 1, nullptr, nullptr, nullptr, nullptr, {}, false, { kBow, kArrow }, "Char_Far_helm.scw", nullptr, nullptr, nullptr,
      "Dernhelm", -1 },
    // Éowyn as a soldier of Rohan (Dernhelm: Helm's Deep's archer, RARa: its body, its head and the archer's helm of its
    // parts), with Faramir's sword, bow and arrow as she has them, his voice quiet
    { "eowyn_rohan", 8, 9, 2, "Data/Game/hel/hel01.scw", "RARa", "rpaabda", "FARx", { "01", "05", "01ARCH000_HELM", "01SHLD000_SHLD" }, true,
      { kBow, kArrow }, "Char_Eowyn_rohan.scw", "Data/Player/Char_Far.scw", "FAR", "faramap", nullptr, 4 },
    // The game's own second looks (Char_ArC, Char_SaC, Char_FrD: each for one level) on the heroes' own files: until 1.5.2
    // the levels loaded those packages as they are, but their skeletons have keys of their own, and a level's moves for a
    // hero (ladders, wheels, spears, the finishing blows) are bound to the key of his usual one: they were not found, and
    // the hero slid along in his last pose (a player's report, 27/12/2026)
    { "aragorn", 0, 0, 1, "Data/Player/Char_ArC.scw", "ARAc", "arac", "ARAx", {}, false, { kBow, kArrow, kDagger },
      "Char_Ara_king.scw", "Data/Player/Char_Ara.scw", "ARA", "argbow", nullptr, 5 },
    { "sam", 4, 4, 1, "Data/Player/Char_SaC.scw", "SAMc", "samc", "SAMx", {}, false, { kDagger, "01MELE000_PAN" },
      "Char_Sam_mordor.scw", "Data/Player/Char_Sam.scw", "SAM", "sampan", nullptr, 0 },
    { "frodo", 5, 5, 1, "Data/Player/Char_FrD.scw", "FROd", "froface", "FROx", {}, false, {},
      "Char_Fro_mordor.scw", "Data/Player/Char_Fro.scw", "FRO", "froaface", nullptr, 1 },
    // Merry without his helm (Pelennor Fields' MERb, which has his hair as a part: his own textures); the game's Merry,
    // with his helm, is "Merry of Rohan" (kOwnTitle)
    { "merry_nohelm", 7, 7, 1, "Data/Game/pel/pel02.scw", "MERb", "maramap", "MERx", { "01", "01HAIR", "05" }, false, {},
      "Char_Mer_nohelm.scw", "Data/Player/Char_Mer.scw", "MER", "maramap", nullptr, -1 },
    // Faramir as a soldier of Gondor (the Black Gate's, GSWa), with his own sword, bow and arrow
    { "faramir_gondor", 8, 8, 1, "Data/Game/bla/bla01.scw", "GSWa", "gswaarmr", "FARx", {}, true, { kBow, kArrow },
      "Char_Far_gondor.scw", "Data/Player/Char_Far.scw", "FAR", "faramap", nullptr, 3 },
    // Gandalf the Grey, from the player's Two Towers disc (kTtt): his figure and hero file made from Balin's Tomb's
    { "gandalf_grey", 3, 3, 1, nullptr, nullptr, "ganbody", "GANx", {}, false, {}, "Char_Gan_grey.scw", "Data/Player/Char_Gan.scw",
      "GAN", "ganbody", nullptr, 6 },
    // more from The Two Towers (kTtt): Saruman (Gandalf's), Isildur (Aragorn's), Elrond (Legolas'), Boromir (Faramir's); their
    // names the same in every language. On the PC each takes the hero's texture that only his body uses
    { "saruman", 3, 3, 2, nullptr, nullptr, "ganbody", "GANx", {}, false, {}, "Char_Gan_saruman.scw", "Data/Player/Char_Gan.scw",
      "GAN", "ganbody", "Saruman", -1 },
    { "isildur", 0, 0, 2, nullptr, nullptr, "argbody", "ARAx", {}, false, { kBow, kArrow, kDagger }, "Char_Ara_isildur.scw",
      "Data/Player/Char_Ara.scw", "ARA", "argbody", "Isildur", -1 },
    { "elrond", 1, 1, 1, nullptr, nullptr, "legbhair", "LEGx", {}, false, {}, "Char_Leg_elrond.scw", "Data/Player/Char_Leg.scw",
      "LEG", "legbhair", "Elrond", -1 },
    { "boromir", 8, 8, 2, nullptr, nullptr, "faramapc", "FARx", {}, false, { kBow, kArrow }, "Char_Far_boromir.scw",
      "Data/Player/Char_Far.scw", "FAR", "faramapc", "Boromir", -1 },
    // Sauron (from the player's Two Towers disc, kTtt: the Last Alliance's prologue, with his mace), the eleventh place,
    // right of Gandalf: Gandalf's moves, his own records (Heroes.cpp). The Witch-king (Pelennor Fields' WITb) and the
    // Mouth of Sauron (the Black Gate's MOUa) his other looks, his level shared
    { "sauron", 3, 10, 0, nullptr, nullptr, "ganbody", "GANx", {}, false, {}, "Char_Gan_sauron.scw", "Data/Player/Char_Gan.scw",
      "GAN", "ganbody", "Sauron", -1 },
    { "witchking", 3, 10, 1, "Data/Game/pel/pel02.scw", "WITb", "wkib2bck", "GANx", {}, false, {}, "Char_Gan_witchking.scw",
      "Data/Player/Char_Gan.scw", "GAN", "ganbody", nullptr, 7 },
    { "mouth", 3, 10, 2, "Data/Game/bla/bla01.scw", "MOUa", "mouaa", "GANx", {}, false, {}, "Char_Gan_mouth.scw",
      "Data/Player/Char_Gan.scw", "GAN", "ganbody", nullptr, 8 },
    // Galadriel: Éowyn's body of Pelennor Fields (without her helm and shield), her fair hair and braid, her leather
    // and mail made bright steel as Galadriel's armour; on Legolas, his moves
    // Galadriel (15/11/2026): a model of the player's own (kTtt "local:": ROTKPlus_looks\\galadriel_model.rpm and .png, made
    // from a photo with Pixal3D and Blender, tools/obj_a_rpm.py), on Legolas as Elrond is: his moves, his body texture
    { "galadriel", 1, 1, 2, nullptr, nullptr, "legbhair", "LEGx", {}, false, {}, "Char_Leg_galadriel.scw",
      "Data/Player/Char_Leg.scw", "LEG", "legbhair", "Galadriel", -1 },
    // Six more (14/11/2026), each a model of the game with its textures changed by the player's pictures, one for each
    // texture (ROTKPlus_looks\<look>_<texture>.png, made with tools/personaggi_nuovi.py: colours of the clothes, hair and
    // beard, the face from a photo). Arwen: Éowyn's body on Legolas, as Galadriel; Arondir: Legolas' own; Bilbo: Frodo's;
    // Thorin and Durin IV: Gimli's (his helm a mane of hair); Halbrand: Faramir's (his bow and arrow left out) on Gandalf's
    // moves, Sauron's fourth look. On the turntable their bows and throwing axes hidden (in the left hand, 14/11/2026)
    { "arwen", 1, 1, 3, "Data/Game/pel/pel02.scw", "EOWa", "ewoamapa", "LEGx", { "01", "05", "01HAIR" }, false, {},
      "Char_Leg_arwen.scw", "Data/Player/Char_Leg.scw", "LEG", "legbalph", "Arwen", -1 },
    { "arondir", 1, 1, 4, "Data/Player/Char_Leg.scw", "LEGb", "legbalph", "LEGx", {}, false, { "01RNGD000_BOW", "01RNGD000_ARRO" },
      "Char_Leg_arondir.scw", "Data/Player/Char_Leg.scw", "LEG", "legbalph", "Arondir", -1 },
    { "bilbo", 5, 5, 2, "Data/Player/Char_Fro.scw", "FROa", "froaface", "FROx", {}, false, {},
      "Char_Fro_bilbo.scw", "Data/Player/Char_Fro.scw", "FRO", "froaface", "Bilbo", -1 },
    { "thorin", 2, 2, 1, "Data/Player/Char_Gim.scw", "GIMa", "gimbody", "GIMx", {}, false, { "01RNGD000_AXED" },
      "Char_Gim_thorin.scw", "Data/Player/Char_Gim.scw", "GIM", "gimbody", "Thorin", -1 },
    { "durin", 2, 2, 2, "Data/Player/Char_Gim.scw", "GIMa", "gimbody", "GIMx", {}, false, { "01RNGD000_AXED" },
      "Char_Gim_durin.scw", "Data/Player/Char_Gim.scw", "GIM", "gimbody", "Durin IV", -1 },
    { "halbrand", 3, 10, 3, "Data/Player/Char_Far.scw", "FARa", "faramapa", "GANx", { "01", "05", "01CAPE", "01MELE000_SWD" }, false, {},
      "Char_Gan_halbrand.scw", "Data/Player/Char_Gan.scw", "GAN", "ganbody", "Halbrand", -1 },
    // a Ringwraith (the Black Gate's NAZa, those Aragorn fights at the end): Sauron's fourth look, as the Witch-king
    // (look 4: 3 is Halbrand's, off)
    { "nazgul", 3, 10, 4, "Data/Game/bla/bla01.scw", "NAZa", "naza01", "GANx", { "01", "05" }, false, {}, "Char_Gan_nazgul.scw",
      "Data/Player/Char_Gan.scw", "GAN", "ganbody", nullptr, 9 },
};
// the looks made from The Two Towers (TttBuild.cpp): the level file on the player's disc ([General] TwoTowersDisc, an
// Xbox disc image or its files' folder), the character's model, skeleton and texture there (their keys, as The Two
// Towers Recompiled's heroes.c has them), the submeshes of the hero's own first part kept (his scabbard)
// and the colour of a part of the hero's kept (Gandalf the White's staff, white: Gandalf the Grey's is of dark wood),
// the hero's parts left out (Aragorn's and Faramir's cloaks: the character has his own)
// and its legs from a model of this game (TttBuild Legs): that model's file and name (none: the hero's own), its textures, their
// colour (the character's armour's)
// (cloak: the model's cloak instead of its legs; cut: under it ours are left out, the first's only; 0: 0.40)
struct TttLegs { const char* file; const char* model; const char* textures[3]; uint8_t r, g, b; bool cloak; float cut; };
struct TttWeapon { uint32_t prop, tex; };   // a prop of the level in place of the hero's sword (TttBuild: Weapon)
struct TttLook { int fig; const char* level; uint32_t mesh, anim, tex; const char* keep[3]; rotk::ttt::Tint tint; const char* drop[3]; TttLegs legs[3]; TttWeapon weapon; };
// The European disc (16/11/2026: English, French, German, Spanish, Italian, Dutch; its levels compressed, TttBuild) has
// the same resources as the American one, most of them byte for byte, under other keys: the American key, then its
// European one (found by content; Gandalf the Grey's model differs in 94 bytes of its header, Elrond's texture is the
// same picture compressed again). A key not in the level is looked for under the other
static const uint32_t kTttEuKey[][2] = {
    { 0x3E74698Au, 0xCD18B74Au }, { 0xDDAEA31Cu, 0xB3A517BCu }, { 0xF2BE2DCCu, 0x3583254Cu },   // Gandalf the Grey
    { 0xA6841986u, 0xD685A746u }, { 0xF9C62B16u, 0xC1C87FB6u }, { 0xFD8B0956u, 0xD069A4D6u },   // Boromir
    { 0x8F3B37CAu, 0xEA3AC8BAu }, { 0x56D8D87Cu, 0x5F5831E4u }, { 0xEF4942FDu, 0xA1DA44DDu },   // Saruman
    { 0x1F042846u, 0x2194F9E6u }, { 0xAE864136u, 0xB25F7BA6u }, { 0xDF80247Eu, 0xD9776A2Au },   // Elrond
    { 0x33B93016u, 0xAA42E986u }, { 0xCD95CCEEu, 0x7F646316u }, { 0x1748140Cu, 0xAD7C2DCCu },   // Sauron
    { 0xAD71B240u, 0x6891BC40u }, { 0xB4F6DCDDu, 0x6E01B85Du },                                  // his mace
};
static std::vector<uint8_t> TttResource(const std::vector<uint8_t>& level, uint32_t key, uint32_t type)
{
    std::vector<uint8_t> r = rotk::ttt::Resource(level, key, type);
    if (!r.empty()) return r;
    for (const auto& k : kTttEuKey)
        if (k[0] == key) return rotk::ttt::Resource(level, k[1], type);
    return r;
}

static const TttLook kTtt[] = {
    { FIG_GANDALF_GREY, "Worlds/04balin1.bfa", 0x3E74698Au, 0xDDAEA31Cu, 0xF2BE2DCCu, { "gansword" }, { "01STAFF", "gansword", 120, 84, 52 }, {} },
    // (Orthanc's Saruman: his texture A1R5G5B5, swizzled; his staff black)
    { FIG_SARUMAN, "Worlds/21ORTH2.bfa", 0x8F3B37CAu, 0x56D8D87Cu, 0xEF4942FDu, { "gansword" }, { "01STAFF", "gansword", 52, 52, 58 },
      { "SLEEVES" } },   // (his sleeves' sheets left out: TttBuild)
    // (Isildur in the trousers of the Black Gate's soldier of Gondor, steel as his armour; Elrond in Legolas' legs, the
    // gold of his armour, without Legolas' bow: test of 14/11/2026, their own legs swelled in the heroes' moves)
    // (Isildur's cut low: his mail skirt kept, test of 14/11/2026; under it the soldier's greaves only, his armour's
    // texture: the pieces of his face's texture there came out in grey and black blotches, 16/11/2026; Elrond as Weta's
    // statue: green legs, brown boots, a
    // blue cloak, Legolas' quiver on it; his scabbard, a piece of its own, left out)
    { FIG_ISILDUR, "Worlds/04BALIN1.bfi", 0x37EA8A4Eu, 0x53DFD442u, 0xCD25E3B2u, {}, {}, { "01CLOAK" },
      { { "Data/Game/bla/bla01.scw", "GSWa", { "gswaarmr" }, 66, 66, 74, false, 0.22f } } },
    { FIG_ELROND, "Worlds/00ISUL1.bfa", 0x1F042846u, 0xAE864136u, 0xDF80247Eu, {}, {}, { "01RNGD000_BOW", "ONEPIECE" },
      { { "", nullptr, { "legbhair", "legbbody" }, 58, 74, 50, false, 0.0f }, { "", nullptr, { "legbclok" }, 92, 64, 40, false, 0.0f },
        { "", nullptr, { "legbclok" }, 32, 46, 80, true, 0.0f } } },
    { FIG_BOROMIR, "Worlds/04BALIN1.bfa", 0xA6841986u, 0xF9C62B16u, 0xFD8B0956u, {}, {}, { "01CAPE" } },
    // (a model of the player's, not of the disc: "local:<name>", its files in ROTKPlus_looks; Legolas' bow left out)
    { FIG_GALADRIEL, "local:galadriel", 0, 0, 0, {}, {}, { "01RNGD000_BOW" } },
    // (Sauron: the prologue's, 00ISUL1; his mace, a prop of the level, in place of Gandalf's sword in his hand, the staff
    // and the sword at his side left out)
    { FIG_SAURON, "Worlds/00ISUL1.bfa", 0x33B93016u, 0xCD95CCEEu, 0x1748140Cu, {}, {}, { "01STAFF" }, {}, { 0xAD71B240u, 0xB4F6DCDDu } },
};
static std::string g_tttDisc;   // [General] TwoTowersDisc

// each place's hero package in a level
// each place's picture of the shop (the screen after a level) in the menu's file: its portrait on the left
static const char* const kBack[11] = { "aragback", "legoback", "gimlback", "gandback", "samback", "frodback", "pippback", "merrback",
                                       "faraback", "faraback", "gandback" };
static const char* const kPackage[11] = { "char_ara.scw", "char_leg.scw", "char_gim.scw", "char_gan.scw", "char_sam.scw",
                                         "char_fro.scw", "char_pip.scw", "char_mer.scw", "char_far.scw", "char_far.scw", "char_gan.scw" };
static const int kOwnTitle[11] = { -1, -1, -1, -1, -1, -1, -1, 2, -1, -1, -1 };   // Merry: Merry of Rohan
static const char* const kArmsParts[] = { "01MELE000_SWD", kBow, kArrow };       // in his hero file
static const char* const kMenuArmsParts[] = { "01MELE000_SWRD", kBow, kArrow };  // on his figure of the menu
// the other looks' arms in the levels, the hero's own (their models have one sword, or have it in the body): the parts
// kept of the look's model (none: as on the turntable) and those added, in the order of the hero's model
struct LookArms { const char* look; const char* keep[2]; const char* parts[4]; };
static const LookArms kLookArms[] = {
    { "sam", {}, { "01MELE000_SWD", "01MELE000_STNG", kDagger, "01MELE000_PAN" } },
    { "frodo", { "01", "05" }, { "01MELE000_STNG", "01MELE000_SWD", kDagger } } };

static bool     g_turntable;     // the turntable is ours (Eowyn=2 or Costumes=1)
static bool     g_costumes;      // [General] Costumes=1 (by default)
static uint32_t g_base[9];       // the game's 9 figures of the turntable that has ours
static int      g_alt[11];       // the look shown (by place: 0-8 the game's heroes, 9 Éowyn; 0 the place's own)
static const char* const kGameFace[9] = { "aragorn", "legolas", "gimli", "gandalf", "sam", "frodo", "pippin", "merry", "faramir" };   // their HUD faces in GlobScen
static int TurnLook(int place);   // below, with the players' looks
static int AfterPlace(int hero);
static int      g_costume[11];   // the look chosen: the levels' package (cleared by a new character select)

static void EowynTenthPackages(int count, char (*path)[64]);   // below, the tenth hero

static const char* const kSources[] = { "Data/Game/pel/pel02.scw", "Data/Player/Char_Far.scw", "Data/Player/Foll_Far.scw",
                                        "Data/Game/fro/fro03.scw", "Data/Game/GlobScen.scw", "ROTKPlus_eowyn_portrait.png" };

static std::string InGame(const char* rel)
{
    std::string p = std::string(GameDir()) + "\\" + rel;
    for (char& c : p) if (c == '/') c = '\\';
    return p;
}

static bool ReadAll(const std::string& path, std::vector<uint8_t>& out)
{
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), {});
    return !out.empty();
}

// written to a .tmp first and then put in place: a file half written is never taken for a whole one
static bool WriteAll(const std::string& path, const std::vector<uint8_t>& data)
{
    const std::string tmp = path + ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
        if (!f) return false;
    }
    return MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}

// the files' sizes and times, with the builder's version: the same stamp, the same files made
static std::string Stamp()
{
    std::string s = kStampVersion;
    s += g_mode == 2 ? " tenth" : g_mode == 1 ? " faramir" : " none";
    s += g_costumes ? " costumes" : "";
    if (!g_tttDisc.empty()) {   // the disc: its name and size
        WIN32_FILE_ATTRIBUTE_DATA a;
        char line[64];
        sprintf_s(line, " ttt %lu", GetFileAttributesExA(g_tttDisc.c_str(), GetFileExInfoStandard, &a) ? a.nFileSizeLow : 0ul);
        s += line + std::string(" ") + g_tttDisc;
    }
    for (const char* rel : kSources) {
        WIN32_FILE_ATTRIBUTE_DATA a;
        char line[160];
        if (!GetFileAttributesExA(InGame(rel).c_str(), GetFileExInfoStandard, &a)) sprintf_s(line, "\n%s none", rel);
        else
            sprintf_s(line, "\n%s %lu %lu %lu", rel, a.nFileSizeLow, a.ftLastWriteTime.dwLowDateTime, a.ftLastWriteTime.dwHighDateTime);
        s += line;
    }
    for (const Figure& f : g_figs) {   // the looks' pictures: HUD faces, shop, textures (ROTKPlus_looks\<look>*.png)
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA(InGame((std::string("ROTKPlus_looks\\") + f.name + "*.png").c_str()).c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        std::vector<std::string> lines;
        do {
            char line[200];
            sprintf_s(line, "\nROTKPlus_looks\\%s %lu %lu %lu", fd.cFileName, fd.nFileSizeLow, fd.ftLastWriteTime.dwLowDateTime,
                      fd.ftLastWriteTime.dwHighDateTime);
            lines.push_back(line);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
        std::sort(lines.begin(), lines.end());
        for (const std::string& l : lines) s += l;
    }
    return s + "\n";
}

// --- her portrait from a picture of the player's ------------------------------------------------------------------------
// ROTKPlus_eowyn_portrait.png next to rotk.exe (any picture Windows can read; laid out as the game's portraits, which are
// 64 x 64 with head and shoulders in the top left 33 x 38: a GameCube-like one is 512 x 512 with the bust in its top left
// 260 x 270, on a clear background). Her HUD face is made from it (64 x 64), and the picture itself becomes its
// replacement for ROTK Fix: ROTKFix\textures\replace\ROTKPlus_eowyn\64x64_<fingerprint>.png, the fingerprint ROTK Fix
// gives that face (ROTK Fix reads its replacements when it starts: the next start shows it). The statistics' icon
// ROTKPlus_icons\Hero9.raw is cut from it too. ROTKPlus has no picture of her: without one, her face is made from her
// face texture. Read with Windows' own WIC (ole32 taken when needed: nothing more to link).
static bool LoadPicture(const std::string& path, std::vector<uint8_t>& rgba, int& w, int& h)
{
    typedef HRESULT(WINAPI * CoInitFn)(LPVOID, DWORD);
    typedef HRESULT(WINAPI * CoCreateFn)(const GUID&, LPUNKNOWN, DWORD, const GUID&, LPVOID*);
    typedef void(WINAPI * CoUninitFn)();
    static const GUID kFactory = { 0xcacaf262, 0x9370, 0x4615, { 0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a } };
    static const GUID kFactoryIf = { 0xec5ec8a9, 0xc395, 0x4314, { 0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70 } };
    static const GUID kRgba = { 0xf5c7ad2d, 0x6a8d, 0x43dd, { 0xa7, 0xa8, 0xa2, 0x99, 0x35, 0x26, 0x1a, 0xe9 } };
    HMODULE ole = LoadLibraryA("ole32.dll");
    if (!ole) return false;
    CoInitFn init = (CoInitFn)(void*)GetProcAddress(ole, "CoInitializeEx");
    CoCreateFn create = (CoCreateFn)(void*)GetProcAddress(ole, "CoCreateInstance");
    CoUninitFn uninit = (CoUninitFn)(void*)GetProcAddress(ole, "CoUninitialize");
    if (!init || !create || !uninit) return false;
    const HRESULT ci = init(nullptr, COINIT_MULTITHREADED);
    bool ok = false;
    IWICImagingFactory* fac = nullptr;
    IWICBitmapDecoder* dec = nullptr;
    IWICBitmapFrameDecode* frame = nullptr;
    IWICFormatConverter* conv = nullptr;
    wchar_t wpath[MAX_PATH];
    if (MultiByteToWideChar(CP_ACP, 0, path.c_str(), -1, wpath, MAX_PATH) > 0 &&
        SUCCEEDED(create(kFactory, nullptr, CLSCTX_INPROC_SERVER, kFactoryIf, (void**)&fac)) && fac &&
        SUCCEEDED(fac->CreateDecoderFromFilename(wpath, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec)) && dec &&
        SUCCEEDED(dec->GetFrame(0, &frame)) && frame && SUCCEEDED(fac->CreateFormatConverter(&conv)) && conv &&
        SUCCEEDED(conv->Initialize(frame, kRgba, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
        UINT uw = 0, uh = 0;
        if (SUCCEEDED(conv->GetSize(&uw, &uh)) && uw >= 64 && uh >= 64 && uw <= 4096 && uh <= 4096) {
            rgba.resize(size_t(uw) * uh * 4);
            ok = SUCCEEDED(conv->CopyPixels(nullptr, uw * 4, (UINT)rgba.size(), rgba.data()));
            w = (int)uw;
            h = (int)uh;
        }
    }
    if (conv) conv->Release();
    if (frame) frame->Release();
    if (dec) dec->Release();
    if (fac) fac->Release();
    if (SUCCEEDED(ci)) uninit();
    return ok;
}

// the picture as ROTK Fix's replacement of her face: copied with the face's fingerprint for name (older ones taken away)
// (a costume's: in ROTKPlus_looks\<costume>)
static void PutReplacement(const std::string& picture, unsigned long long fingerprint, const std::string& folder = "ROTKPlus_eowyn")
{
    std::string dir = InGame("ROTKFix");
    const std::string subs = "textures\\replace\\" + folder + "\\";
    for (size_t at = 0, end; (end = subs.find('\\', at)) != std::string::npos; at = end + 1) {
        dir += "\\" + subs.substr(at, end - at);
        CreateDirectoryA(dir.c_str(), nullptr);
    }
    char name[64];
    sprintf_s(name, "64x64_%016llx.png", fingerprint);
    WIN32_FIND_DATAA fd;
    HANDLE f = FindFirstFileA((dir + "\\64x64_*.png").c_str(), &fd);
    if (f != INVALID_HANDLE_VALUE) {
        do if (_stricmp(fd.cFileName, name)) DeleteFileA((dir + "\\" + fd.cFileName).c_str());
        while (FindNextFileA(f, &fd));
        FindClose(f);
    }
    const bool ok = CopyFileA(picture.c_str(), (dir + "\\" + name).c_str(), FALSE) != 0;
    Log("eowyn: the picture as ROTK Fix's replacement of the face: ROTKFix\\textures\\replace\\%s\\%s %s", folder.c_str(), name,
        ok ? "(shown from the next start)" : "NOT written");
}

// the statistics' icon (ROTKPlus_icons\Hero9.raw: "RPI1", width, height, then B, G, R, A): the drawn part of her face, in
// the middle of a square, 128 x 128 (as Icons.cpp makes the others)
static void PutIcon(const std::vector<uint8_t>& rgba, int w, int h, const char* name = "Hero9")
{
    int x0 = w, y0 = h, x1 = -1, y1 = -1;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            if (rgba[(size_t(y) * w + x) * 4 + 3] >= 128) { x0 = x < x0 ? x : x0; y0 = y < y0 ? y : y0; x1 = x > x1 ? x : x1; y1 = y > y1 ? y : y1; }
    if (x1 < x0) return;
    const int side = (x1 - x0 > y1 - y0 ? x1 - x0 : y1 - y0) + 1, cx = (x0 + x1 + 1) / 2, cy = (y0 + y1 + 1) / 2;
    std::vector<uint8_t> out(size_t(128) * 128 * 4, 0);
    for (int y = 0; y < 128; ++y)
        for (int x = 0; x < 128; ++x) {
            int sum[4] = {}, n = 0;
            const int sx0 = cx - side / 2 + x * side / 128, sx1 = cx - side / 2 + (x + 1) * side / 128;
            const int sy0 = cy - side / 2 + y * side / 128, sy1 = cy - side / 2 + (y + 1) * side / 128;
            for (int sy = sy0; sy < (sy1 > sy0 ? sy1 : sy0 + 1); ++sy)
                for (int sx = sx0; sx < (sx1 > sx0 ? sx1 : sx0 + 1); ++sx, ++n)
                    if (sx >= 0 && sy >= 0 && sx < w && sy < h)
                        for (int k = 0; k < 4; ++k) sum[k] += rgba[(size_t(sy) * w + sx) * 4 + k];
            uint8_t* d = &out[(size_t(y) * 128 + x) * 4];
            if (n) { d[0] = uint8_t(sum[2] / n); d[1] = uint8_t(sum[1] / n); d[2] = uint8_t(sum[0] / n); d[3] = uint8_t(sum[3] / n); }
        }
    const std::string dir = InGame("ROTKPlus_icons");
    CreateDirectoryA(dir.c_str(), nullptr);
    std::vector<uint8_t> file(12 + out.size());
    const uint8_t head[12] = { 'R', 'P', 'I', '1', 128, 0, 0, 0, 128, 0, 0, 0 };
    memcpy(file.data(), head, 12);
    memcpy(file.data() + 12, out.data(), out.size());
    if (WriteAll(dir + "\\" + name + ".raw", file)) Log("eowyn: an icon for the statistics: ROTKPlus_icons\\%s.raw", name);
}

// a texture of a pack made bright steel: each block's two colours (RGB565) made the grey of their light, a little
// blue, brighter; the blocks' kind kept (a DXT1 block with its first colour greater has four colours, else three and
// a transparent one: the colours swapped, and the indices with them, when the new ones would change it). DXT5's colour
// part (+8) has four colours whatever their order. Every size of the picture
static bool SteelTexture(std::vector<uint8_t>& pack, const char* name)
{
    using namespace rotk;
    scx::Texture t;
    if (!scx::FindTexture(pack, name, t) || !(scx::IsDxt1(t.format) || scx::IsDxt5(t.format))) return false;
    const bool five = scx::IsDxt5(t.format);
    const uint16_t count = uint16_t(pack[0x12] | pack[0x13] << 8);
    size_t entry = 0;
    for (uint16_t k = 0; k < count; k++) {
        const size_t e = 0x20 + size_t(k) * 0x50;
        if (strnlen((const char*)&pack[e], 8) == strlen(name) && !memcmp(&pack[e], name, strlen(name))) entry = e;
    }
    if (!entry) return false;
    const size_t data = t.at - *(const uint32_t*)&pack[entry + 8];
    auto steel = [](uint16_t c) {
        const int r = (c >> 11 & 31) * 255 / 31, g = (c >> 5 & 63) * 255 / 63, b = (c & 31) * 255 / 31;
        const float l = 0.30f * r + 0.59f * g + 0.11f * b;
        const float v = 40.0f + l * 0.95f;   // (lighter: Éowyn's leather is dark)
        auto clamp = [](float x) { return x < 0 ? 0 : x > 255 ? 255 : (int)x; };
        const int R = clamp(v * 0.94f), G = clamp(v * 0.97f), Bl = clamp(v * 1.06f + 6);
        return uint16_t((R * 31 / 255) << 11 | (G * 63 / 255) << 5 | (Bl * 31 / 255));
    };
    int w = t.w, h = t.h, levels = 0;
    for (int level = 0; level < 8 && w >= 4 && h >= 4; level++, w /= 2, h /= 2) {
        const uint32_t place = *(const uint32_t*)&pack[entry + 8 + 12 * level], size16 = *(const uint32_t*)&pack[entry + 8 + 12 * level + 4];
        const size_t bs = five ? 16 : 8, bytes = size_t(w / 4) * (h / 4) * bs;
        if ((level > 0 && (place == 0 || size16 == 0)) || data + place + bytes > pack.size()) break;
        for (size_t at = data + place; at < data + place + bytes; at += bs) {
            uint8_t* cb = &pack[at + (five ? 8 : 0)];
            const uint16_t c0 = uint16_t(cb[0] | cb[1] << 8), c1 = uint16_t(cb[2] | cb[3] << 8);
            uint16_t n0 = steel(c0), n1 = steel(c1);
            uint32_t idx = uint32_t(cb[4]) | uint32_t(cb[5]) << 8 | uint32_t(cb[6]) << 16 | uint32_t(cb[7]) << 24;
            if (!five) {
                const bool four = c0 > c1;
                if (four && n0 == n1) { if (n0 < 0xFFFF) n0++; else n1--; }
                if (four != (n0 > n1)) {   // swapped: index 0 <-> 1 (and in four colours 2 <-> 3)
                    std::swap(n0, n1);
                    uint32_t o = 0;
                    for (int k = 0; k < 16; k++) {
                        uint32_t x = idx >> (2 * k) & 3;
                        if (x < 2) x ^= 1;
                        else if (four) x ^= 1;
                        o |= x << (2 * k);
                    }
                    idx = o;
                }
            }
            cb[0] = uint8_t(n0); cb[1] = uint8_t(n0 >> 8); cb[2] = uint8_t(n1); cb[3] = uint8_t(n1 >> 8);
            cb[4] = uint8_t(idx); cb[5] = uint8_t(idx >> 8); cb[6] = uint8_t(idx >> 16); cb[7] = uint8_t(idx >> 24);
        }
        ++levels;
    }
    return levels > 0;
}

// a picture over a texture of a pack (ROTKPlus_looks\<look>_skin.png, RGBA as large as the texture or a multiple:
// the actress' face on Galadriel's, made with tools/volto_costumi.py), at each of its sizes: decoded, the picture over
// it by its alpha, made DXT1 again (a DXT5 texture keeps its alpha blocks: the colour part, four colours whatever their
// order, from a DXT1 block with its first colour put first)
static bool SkinTexture(std::vector<uint8_t>& pack, const char* name, const std::vector<uint8_t>& layer, int lw, int lh)
{
    using namespace rotk;
    scx::Texture t;
    if (!scx::FindTexture(pack, name, t) || !(scx::IsDxt1(t.format) || scx::IsDxt5(t.format))) return false;
    const bool five = scx::IsDxt5(t.format);
    const uint16_t count = uint16_t(pack[0x12] | pack[0x13] << 8);
    size_t entry = 0;
    for (uint16_t k = 0; k < count; k++) {
        const size_t e = 0x20 + size_t(k) * 0x50;
        if (strnlen((const char*)&pack[e], 8) == strlen(name) && !memcmp(&pack[e], name, strlen(name))) entry = e;
    }
    if (!entry || lw < t.w || lh < t.h) return false;
    const size_t data = t.at - *(const uint32_t*)&pack[entry + 8];
    int w = t.w, h = t.h, levels = 0;
    for (int level = 0; level < 8 && w >= 4 && h >= 4; level++, w /= 2, h /= 2) {
        const uint32_t place = *(const uint32_t*)&pack[entry + 8 + 12 * level], size16 = *(const uint32_t*)&pack[entry + 8 + 12 * level + 4];
        const size_t bs = five ? 16 : 8, bytes = size_t(w / 4) * (h / 4) * bs;
        if ((level > 0 && (place == 0 || size16 == 0)) || data + place + bytes > pack.size()) break;
        std::vector<uint8_t> px = scx::DecodeDxt(&pack[data + place], w, h, t.format);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {   // (the layer's texels this one covers, averaged)
                const int x0 = x * lw / w, x1 = (std::max)(x0 + 1, (x + 1) * lw / w), y0 = y * lh / h, y1 = (std::max)(y0 + 1, (y + 1) * lh / h);
                unsigned sum[4] = {}, n = 0;
                for (int yy = y0; yy < y1; yy++)
                    for (int xx = x0; xx < x1; xx++, n++)
                        for (int k = 0; k < 4; k++) sum[k] += layer[(size_t(yy) * lw + xx) * 4 + k];
                uint8_t* d = &px[(size_t(y) * w + x) * 4];
                const unsigned a = sum[3] / n;
                for (int k = 0; k < 3; k++) d[k] = uint8_t((sum[k] / n * a + d[k] * (255 - a)) / 255);
            }
        std::vector<uint8_t> opaque = px;
        for (size_t i = 3; i < opaque.size(); i += 4) opaque[i] = 255;
        const std::vector<uint8_t> dxt = scx::EncodeDxt1(opaque, w, h);
        if (dxt.size() != size_t(w / 4) * (h / 4) * 8) break;
        for (size_t b = 0; b < dxt.size() / 8; b++) {
            uint8_t blk[8];
            memcpy(blk, &dxt[b * 8], 8);
            const uint16_t c0 = uint16_t(blk[0] | blk[1] << 8), c1 = uint16_t(blk[2] | blk[3] << 8);
            if (five && c0 < c1) {   // (three colours: the first two swapped, their indices too; the middle stays near)
                std::swap(blk[0], blk[2]);
                std::swap(blk[1], blk[3]);
                uint32_t idx = uint32_t(blk[4]) | uint32_t(blk[5]) << 8 | uint32_t(blk[6]) << 16 | uint32_t(blk[7]) << 24, o = 0;
                for (int k = 0; k < 16; k++) { uint32_t x = idx >> (2 * k) & 3; if (x < 2) x ^= 1; o |= x << (2 * k); }
                blk[4] = uint8_t(o); blk[5] = uint8_t(o >> 8); blk[6] = uint8_t(o >> 16); blk[7] = uint8_t(o >> 24);
            }
            memcpy(&pack[data + place + b * bs + (five ? 8 : 0)], blk, 8);
        }
        ++levels;
    }
    return levels > 0;
}

// a look's texture in high resolution (ROTKPlus_looks\<look>_<texture>_hd.png, made with tools/personaggi_nuovi.py: the
// face from the photo at 4 times the game's size) as ROTK Fix's replacement of that texture as the look has it
// (ROTKFix\textures\replace\ROTKPlus_looks\<look>\<texture>\<w>x<h>_<fingerprint>.png: its fingerprint, as ROTK Fix
// computes it, of the texture's first picture after our layer); none: that folder emptied
static void PutHd(const char* look, const std::string& tex, const std::vector<uint8_t>& pack)
{
    using namespace rotk;
    std::string dir = InGame("ROTKFix");
    for (const std::string& sub : { std::string("textures"), std::string("replace"), std::string("ROTKPlus_looks"), std::string(look), tex }) {
        dir += "\\" + sub;
        CreateDirectoryA(dir.c_str(), nullptr);
    }
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((dir + "\\*.png").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do DeleteFileA((dir + "\\" + fd.cFileName).c_str());
        while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    const std::string hd = InGame((std::string("ROTKPlus_looks\\") + look + "_" + tex + "_hd.png").c_str());
    scx::Texture t;
    if (GetFileAttributesA(hd.c_str()) == INVALID_FILE_ATTRIBUTES || !scx::FindTexture(pack, tex.c_str(), t)) return;
    const bool five = scx::IsDxt5(t.format);
    unsigned long long fp = 1469598103934665603ull;
    fp = (fp ^ unsigned(t.w)) * 1099511628211ull;
    fp = (fp ^ unsigned(t.h)) * 1099511628211ull;
    fp = (fp ^ (five ? 0x35545844u : 0x31545844u)) * 1099511628211ull;   // D3DFMT_DXT5, DXT1
    const size_t n = size_t((t.w + 3) / 4) * size_t((t.h + 3) / 4) * (five ? 16 : 8);
    for (size_t i = 0; i + 8 <= n && t.at + i + 8 <= pack.size(); i += 8) {
        unsigned long long v;
        memcpy(&v, &pack[t.at + i], 8);
        fp = (fp ^ v) * 1099511628211ull;
        fp ^= fp >> 29;
    }
    char name[64];
    sprintf_s(name, "%dx%d_%016llx.png", t.w, t.h, fp);
    const bool ok = CopyFileA(hd.c_str(), (dir + "\\" + name).c_str(), FALSE) != 0;
    Log("eowyn: look %s: %s_hd.png as ROTK Fix's replacement of %s: ROTKPlus_looks\\%s\\%s\\%s %s", look, tex.c_str(), tex.c_str(),
        look, tex.c_str(), name, ok ? "(from the next start)" : "NOT written");
}

// the looks made by recolouring and reshaping the game's own models (14/11/2026: Galadriel, Arwen, Arondir, Bilbo,
// Thorin, Durin IV, Halbrand): off, not good enough to be seen. Their code stays, for better models
static bool FigureOff(const Figure& f)
{
    // (Galadriel: her own model, 15/11/2026, still off: on the turntable its triangles fly apart, the weights to be found)
    static const char* const kOff[] = { "galadriel", "arwen", "arondir", "bilbo", "thorin", "durin", "halbrand" };
    for (const char* n : kOff) if (!strcmp(f.name, n)) return true;
    return false;
}

// what the launcher shows beside the disc (its ROTKPlus tab, 17/11/2026): ROTKPlus_eowyn\TwoTowersDisc.txt with the
// disc, the result (none: no disc; off: no costumes; ok, partial or failed) and the looks made from it or not
static void WriteTttStatus(const std::string& dir, bool froRead)
{
    std::string made, missing;
    int all = 0, done = 0;
    for (const TttLook& l : kTtt) {
        if (!strncmp(l.level, "local:", 6)) continue;
        const Figure& f = g_figs[l.fig];
        ++all;
        std::string& to = f.built ? made : missing;
        if (f.built) ++done;
        to += (to.empty() ? "" : ",") + std::string(f.name);
    }
    const char* result = g_tttDisc.empty() ? "none" : !g_costumes || !froRead ? "off" : done == all ? "ok" : done ? "partial" : "failed";
    const std::string t = "disc=" + g_tttDisc + "\nresult=" + result + "\nmade=" + made + "\nmissing=" + missing + "\n";
    WriteAll(dir + "\\TwoTowersDisc.txt", std::vector<uint8_t>(t.begin(), t.end()));
    Log("eowyn: The Two Towers' looks: %s (%d of %d made)", result, done, all);
}

static void Build()
{
    using namespace rotk;
    const std::string dir = InGame("ROTKPlus_eowyn"), stampFile = dir + "\\stamp.txt", stamp = Stamp();
    auto there = [&](const std::string& name) { return GetFileAttributesA((dir + "\\" + name).c_str()) != INVALID_FILE_ATTRIBUTES; };
    auto figureThere = [&](const Figure& f) {
        return there(std::string("figure_") + f.name + "_mesh.bin") && there(std::string("figure_") + f.name + "_textures.bin");
    };
    // made already from these same files: what was made then (the stamp's last line says which)
    {
        std::ifstream f(stampFile, std::ios::binary);
        std::string old((std::istreambuf_iterator<char>(f)), {});
        if (old.size() > stamp.size() && old.compare(0, stamp.size(), stamp) == 0) {
            const std::string made = " " + old.substr(stamp.size());
            auto has = [&](const std::string& w) { return made.find(" " + w + " ") != std::string::npos; };
            g_hero = has("hero") && there("Char_Far.scw");
            g_helm = has("helm") && there("Char_Far_helm.scw");
            g_follower = has("follower") && there("Foll_Far.scw");
            g_menu = has("menu") && there("fro03.scw");
            g_hud = has("hud") && there("GlobScen.scw");
            for (Figure& fg : g_figs) fg.built = has(std::string("figure_") + fg.name) && figureThere(fg);
            if (g_hero || !g_on) {
                std::string figs;
                for (const Figure& fg : g_figs) if (fg.built) figs += std::string(" ") + fg.name;
                Log("eowyn: the files made before are still good (%s%s%s%s%s; figures:%s)", g_hero ? "hero" : "",
                    g_helm ? ", hero with her helm" : "", g_follower ? ", ally" : "", g_menu ? ", character select" : "",
                    g_hud ? ", HUD face" : "", figs.empty() ? " none" : figs.c_str());
                WriteTttStatus(dir, true);
                return;
            }
        }
    }
    const DWORD t0 = GetTickCount();
    CreateDirectoryA(dir.c_str(), nullptr);
    std::vector<uint8_t> fro;
    const bool froRead = ReadAll(InGame(kSources[3]), fro);
    if (!froRead) Log("eowyn: %s not read", kSources[3]);
    eowyn::Pieces her;
    std::string why;
    bool herOk = false;
    if (g_on) {
        std::vector<uint8_t> pel;
        if (!ReadAll(InGame(kSources[0]), pel)) Log("eowyn: %s not read: Faramir stays Faramir", kSources[0]);
        else if (!eowyn::FindPieces(pel, her, why)) Log("eowyn: Faramir stays Faramir (%s)", why.c_str());
        else herOk = true;
    }
    if (herOk) {
        auto hero = [&](const char* rel, const char* name, bool& made, bool helm) {
            std::vector<uint8_t> f, built;
            std::string w;
            if (!ReadAll(InGame(rel), f)) { Log("eowyn: %s not read", rel); return; }
            if (!eowyn::BuildHero(f, her, built, w, helm)) { Log("eowyn: %s stays Faramir's (%s)", name, w.c_str()); return; }
            if (!w.empty()) Log("eowyn: %s: %s", name, w.c_str());
            made = WriteAll(dir + "\\" + name, built);
            if (!made) Log("eowyn: %s not written in %s", name, dir.c_str());
        };
        // as a tenth hero without her helm, unless chosen with it (up or down on the character select)
        hero(kSources[1], "Char_Far.scw", g_hero, g_mode != 2);
        if (g_mode == 2) hero(kSources[1], "Char_Far_helm.scw", g_helm, true);
        hero(kSources[2], "Foll_Far.scw", g_follower, true);
    }
    if (g_hero && froRead) {
        why.clear();
        if (g_mode == 2) {   // a tenth hero: her figures beside his, Fro03 as it is
            std::vector<uint8_t> mesh, tex, helm;
            if (!eowyn::BuildFigure(fro, her, mesh, tex, why, &helm)) Log("eowyn: no figure of hers for the character select (%s)", why.c_str());
            else {
                g_figs[FIG_EOWYN].built = WriteAll(dir + "\\figure_eowyn_mesh.bin", mesh) && WriteAll(dir + "\\figure_eowyn_textures.bin", tex);
                g_figs[FIG_EOWYN_HELM].built = g_figs[FIG_EOWYN].built && helm != mesh &&
                    WriteAll(dir + "\\figure_eowyn_helm_mesh.bin", helm) && WriteAll(dir + "\\figure_eowyn_helm_textures.bin", tex);
            }
        } else {
            std::vector<uint8_t> menu = fro;
            if (!eowyn::BuildMenu(menu, her, why)) Log("eowyn: the character select keeps Faramir's figure (%s)", why.c_str());
            else {
                if (!why.empty()) Log("eowyn: character select: %s", why.c_str());
                g_menu = WriteAll(dir + "\\fro03.scw", menu);
            }
        }
    }
    if (g_hero) {
        std::vector<uint8_t> glob, picture, face;
        int pw = 0, ph = 0;
        unsigned long long fingerprint = 0;
        const std::string picturePath = InGame(kSources[5]);
        const bool hasPicture = GetFileAttributesA(picturePath.c_str()) != INVALID_FILE_ATTRIBUTES;
        if (hasPicture && !LoadPicture(picturePath, picture, pw, ph)) {
            Log("eowyn: %s could not be read: her face is made from her face texture", kSources[5]);
            picture.clear();
        }
        why.clear();
        std::vector<uint8_t> hisFace;
        if (!ReadAll(InGame(kSources[4]), glob)) Log("eowyn: %s not read", kSources[4]);
        else if (!eowyn::HudFace(glob, "faramir", hisFace) || !WriteAll(dir + "\\face_faramir_game.dxt", hisFace))
            Log("eowyn: Faramir's own HUD face not kept (with both in a game his box shows hers)");
        else
            for (int h = 0; h < 8; ++h) {   // (the others' too: a hero next to one of his looks keeps his own face)
                std::vector<uint8_t> own;
                if (eowyn::HudFace(glob, kGameFace[h], own)) WriteAll(dir + "\\face_" + kGameFace[h] + "_game.dxt", own);
            }
        if (glob.empty()) {}
        else if (!eowyn::BuildPortrait(glob, her, why, picture.empty() ? nullptr : &picture, pw, ph, &face, &fingerprint))
            Log("eowyn: the HUD keeps Faramir's face (%s)", why.c_str());
        else {
            g_hud = WriteAll(dir + "\\GlobScen.scw", glob);
            std::vector<uint8_t> herFace;
            if (eowyn::HudFace(glob, "faramir", herFace)) WriteAll(dir + "\\face_eowyn_hud.dxt", herFace);
            if (!picture.empty()) {
                Log("eowyn: her face from %s (%dx%d)", kSources[5], pw, ph);
                PutReplacement(picturePath, fingerprint);
                PutIcon(picture, pw, ph);
            } else if (GetFileAttributesA(InGame("ROTKPlus_icons\\Hero9.raw").c_str()) == INVALID_FILE_ATTRIBUTES)
                PutIcon(face, 64, 64);
        }
    }
    if (g_costumes && froRead)   // the heroes' other looks: their figures, and their hero files when the game has none
        for (Figure& f : g_figs) {
            if (!f.file || FigureOff(f)) continue;
            std::vector<uint8_t> file, mesh, tex;
            eowyn::Pieces p;
            why.clear();
            std::vector<std::string> keep, arms, menuArms;
            for (const char* k : f.keep) if (k) keep.push_back(k);
            if (f.arms) {
                arms.assign(std::begin(kArmsParts), std::end(kArmsParts));
                menuArms.assign(std::begin(kMenuArmsParts), std::end(kMenuArmsParts));
            }
            if (!ReadAll(InGame(f.file), file)) { Log("eowyn: %s not read", f.file); continue; }
            const bool found = eowyn::FindHeroPieces(file, f.mesh, f.textures, p, why);
            // a look's hair made short (TrimSubmesh): Arondir, Legolas' long hair as his, cut short (14/11/2026)
            // (the hair's boxes in its texture: Legolas' strands at the left, his crown at the top)
            static const struct { const char* look; const char* texture; float cut, keep; float uv[8]; } kTrims[] = {
                { "arondir", "legbhair", 0.92f, 0.15f, { 0.0f, 0.0f, 0.36f, 0.78f, 0.0f, 0.0f, 1.0f, 0.22f } } };
            for (const auto& tr : kTrims)
                if (found && !strcmp(tr.look, f.name))
                    Log("eowyn: look %s: its %s %s", f.name, tr.texture, eowyn::TrimSubmesh(p.mesh, tr.texture, tr.cut, tr.keep, tr.uv, 2) ? "made short" : "NOT made short");
            // a look's head reshaped (eowyn::Reshape, its operations in EowynBuild.cpp; heights in the model's units, its
            // feet at 0): Thorin's beard short, Gimli's helm made long hair (its texels where tools/personaggi_nuovi.py
            // paints hair: the box no other part of the texture uses); Durin's helm a bushy mane; Halbrand's hair long
            static const struct { const char* look; const char* ops; } kShapes[] = {
                { "thorin", "stretch gimface ymin=0.5 to=0.875 f=0.18 in=0.4; cyl gimhelmt ymin=0.86 ax=0.2 box=0.01,0.13,0.36,0.99;"
                            "scale gimhelmt ymin=0.86 ax=0.2 base=0.95 s=0.95 sy=0.75; stretch gimhelmt ymin=0.86 ax=0.2 axmin=0.06 to=0.93 f=3.5" },
                { "durin", "cyl gimhelmt ymin=0.86 ax=0.2 box=0.01,0.13,0.36,0.99; scale gimhelmt ymin=0.86 ax=0.2 base=0.95 s=1.08 sy=0.85;"
                           "stretch gimhelmt ymin=0.86 ax=0.2 axmin=0.06 to=0.93 f=2.5" },
                { "halbrand", "stretch faramapb ymin=0.85 uv=0,0,1,0.8 to=0.935 f=2.3" } };
            for (const auto& sh : kShapes)
                if (found && !strcmp(sh.look, f.name)) {
                    std::string lg;
                    const bool done = eowyn::Reshape(p.mesh, sh.ops, lg);
                    Log("eowyn: look %s: its head reshaped%s:%s", f.name, done ? "" : " (NOT all)", lg.c_str());
                }
            for (const char* t : f.steel)
                if (t && found && !SteelTexture(p.textures, t)) Log("eowyn: look %s: its texture %s not made steel", f.name, t);
            if (found) {   // the player's pictures over the look's textures: <look>_<texture>.png, <look>_skin.png its f.textures
                std::vector<std::string> names;
                const std::vector<uint8_t>& pk = p.textures;
                const unsigned count = pk.size() > 0x20 ? unsigned(pk[0x12] | pk[0x13] << 8) : 0;
                for (unsigned k = 0; k < count && 0x20 + k * 0x50 + 8 <= pk.size(); ++k)
                    names.emplace_back((const char*)&pk[0x20 + k * 0x50], strnlen((const char*)&pk[0x20 + k * 0x50], 8));
                for (const std::string& tn : names)
                    for (const std::string& file : { std::string(f.name) + "_" + tn + ".png", tn == f.textures ? std::string(f.name) + "_skin.png" : std::string() }) {
                        if (file.empty()) continue;
                        const std::string path = InGame((std::string("ROTKPlus_looks\\") + file).c_str());
                        if (GetFileAttributesA(path.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
                        std::vector<uint8_t> layer;
                        int lw = 0, lh = 0;
                        if (LoadPicture(path, layer, lw, lh) && SkinTexture(p.textures, tn.c_str(), layer, lw, lh)) {
                            Log("eowyn: look %s: ROTKPlus_looks\\%s over its texture %s", f.name, file.c_str(), tn.c_str());
                            PutHd(f.name, tn, p.textures);
                        }
                        else Log("eowyn: look %s: ROTKPlus_looks\\%s not put over %s", f.name, file.c_str(), tn.c_str());
                    }
            }
            if (!found ||
                !eowyn::BuildCostume(fro, f.menu, p, mesh, why, keep, menuArms, f.arms ? "faramap" : nullptr, &tex)) {
                Log("eowyn: no look %s for %s (%s)", f.name, kNames[f.hero], why.c_str());
                continue;
            }
            if (!why.empty()) Log("eowyn: look %s on the character select: %s", f.name, why.c_str());
            file.clear();
            file.shrink_to_fit();
            if (f.heroFile) {   // its hero file, for the levels
                std::vector<uint8_t> hero, built;
                why.clear();
                for (const LookArms& a : kLookArms) {
                    if (strcmp(a.look, f.name)) continue;
                    if (a.keep[0]) keep.clear();
                    for (const char* k : a.keep) if (k) keep.push_back(k);
                    for (const char* k : a.parts) if (k) arms.push_back(k);
                }
                if (!ReadAll(InGame(f.heroFile), hero) ||
                    !eowyn::BuildLook(hero, f.heroMesh, f.heroTextures, p, keep, arms, built, why, f.place == 9)) {
                    Log("eowyn: no hero file for the look %s (%s)", f.name, why.c_str());
                    continue;
                }
                if (!why.empty()) Log("eowyn: look %s in the levels: %s", f.name, why.c_str());
                if (!WriteAll(dir + "\\" + f.level, built)) continue;
            }
            f.built = WriteAll(dir + "\\figure_" + f.name + "_mesh.bin", mesh) &&
                      WriteAll(dir + "\\figure_" + f.name + "_textures.bin", tex);
        }
    if (g_costumes && froRead && !g_tttDisc.empty())   // the looks from The Two Towers (their solo copies below)
        for (const TttLook& l : kTtt) {
            Figure& f = g_figs[l.fig];
            std::vector<uint8_t> level, hero, built, mesh, tex;
            std::string w;
            std::vector<std::string> keep;
            for (const char* k : l.keep) if (k) keep.push_back(k);
            std::vector<std::string> drop;
            for (const char* k : l.drop) if (k) drop.push_back(k);
            ttt::Legs legs[3];
            std::vector<uint8_t> lfile[3], lmesh[3], lpack[3];
            const ttt::Legs* legsP = nullptr;
            bool legsOk = true;
            static const char* const kLegPrefix[3] = { "legs", "legsb", "legsc" };
            for (int k = 0; k < 3 && l.legs[k].file; ++k) {
                const TttLegs& tl = l.legs[k];
                for (const char* t : tl.textures) if (t) legs[k].textures.push_back(t);
                legs[k].r = tl.r; legs[k].g = tl.g; legs[k].b = tl.b;
                legs[k].prefix = kLegPrefix[k];
                legs[k].cloak = tl.cloak;
                if (tl.cut > 0) legs[k].cut = tl.cut;
                if (tl.file[0]) {
                    if (!ReadAll(InGame(tl.file), lfile[k]) || !ttt::PcModel(lfile[k], tl.model, lmesh[k], lpack[k])) {
                        Log("eowyn: look %s: the legs' model %s not found in %s", f.name, tl.model, tl.file);
                        legsOk = false;
                        break;
                    }
                    legs[k].mesh = &lmesh[k];
                    legs[k].pack = &lpack[k];
                }
                if (k) legs[k - 1].next = &legs[k];
                legsP = &legs[0];
            }
            if (!legsOk) continue;
            const bool local = !strncmp(l.level, "local:", 6);
            std::vector<uint8_t> tm, ta, tt;
            if (local) {   // the player's own model: ROTKPlus_looks\\<name>_model.rpm (RPM1) and <name>_model.png
                const std::string base = InGame((std::string("ROTKPlus_looks\\") + (l.level + 6) + "_model").c_str());
                std::vector<uint8_t> rgba;
                int pw = 0, ph = 0;
                if (!ReadAll(base + ".rpm", tm) || !LoadPicture(base + ".png", rgba, pw, ph)) {
                    Log("eowyn: look %s: its model %s.rpm / .png not there", f.name, base.c_str());
                    continue;
                }
                tt = ttt::MakeXb(rgba, pw, ph);
            } else {
                if (!ttt::ReadDiscFile(g_tttDisc, l.level, level)) { Log("eowyn: %s not read from the Two Towers disc %s", l.level, g_tttDisc.c_str()); continue; }
                tm = TttResource(level, l.mesh, 100); ta = TttResource(level, l.anim, 150); tt = TttResource(level, l.tex, 300);
                if (tm.empty() || ta.empty() || tt.empty()) { Log("eowyn: look %s: its resources not in %s", f.name, l.level); continue; }
            }
            ttt::Weapon weapon;
            const ttt::Weapon* weaponP = nullptr;
            if (l.weapon.prop) {
                weapon.prop = TttResource(level, l.weapon.prop, 200);
                weapon.texture = TttResource(level, l.weapon.tex, 300);
                if (weapon.prop.empty() || weapon.texture.empty()) Log("eowyn: look %s: its weapon not in %s (the hero's own kept)", f.name, l.level);
                else weaponP = &weapon;
            }
            if (!ReadAll(InGame(f.heroFile), hero) || !ttt::BuildHeroFile(hero, f.heroMesh, f.heroTextures, keep, tm, ta, tt, built, w, l.tint.part ? &l.tint : nullptr, drop, legsP, weaponP)) {
                Log("eowyn: look %s: no hero file (%s)", f.name, w.c_str());
                continue;
            }
            if (!WriteAll(dir + "\\" + f.level, built)) continue;
            w.clear();
            if (!ttt::BuildFigure(fro, f.menu, f.textures, keep, tm, ta, tt, mesh, tex, w, l.tint.part ? &l.tint : nullptr, drop, legsP, weaponP)) { Log("eowyn: look %s: no figure (%s)", f.name, w.c_str()); continue; }
            f.built = WriteAll(dir + "\\figure_" + f.name + "_mesh.bin", mesh) && WriteAll(dir + "\\figure_" + f.name + "_textures.bin", tex);
            Log("eowyn: look %s made from %s", f.name, local ? l.level : (std::string("The Two Towers' ") + l.level).c_str());
            // its picture in high resolution (ROTKPlus_looks\\<look>_<texture>_hd.png, or the local model's own .png) as ROTK
            // Fix's replacement of the body texture, as the look has it in the levels (the same in the menu's figure)
            if (local) {
                const std::string hd = InGame((std::string("ROTKPlus_looks\\") + f.name + "_" + f.heroTextures + "_hd.png").c_str());
                CopyFileA(InGame((std::string("ROTKPlus_looks\\") + (l.level + 6) + "_model.png").c_str()).c_str(), hd.c_str(), FALSE);
            }
            for (const scx::Resource& r : scx::Read(built)) {
                std::vector<uint8_t> d;
                scx::Texture t;
                if (r.type.compare(0, 3, "txf") || !scx::Data(built, r, d) || !scx::FindTexture(d, f.heroTextures, t)) continue;
                PutHd(f.name, f.heroTextures, d);
                break;
            }
        }
    WriteTttStatus(dir, froRead);
    // the costumes' HUD faces, from the player's pictures (ROTKPlus_looks\<costume>.png, laid out as hers):
    // face_<costume>.dxt, put in the shared file at a level's start for a hero chosen with that costume (GlobScenFor);
    // each picture ROTK Fix's replacement of its face
    for (const Figure& f : g_figs) {
        if (!f.look && f.place < 10) continue;   // (Sauron's own too)
        const std::string pic = InGame((std::string("ROTKPlus_looks\\") + f.name + ".png").c_str()), face = dir + "\\face_" + f.name + ".dxt";
        DeleteFileA(face.c_str());
        if (GetFileAttributesA(pic.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
        std::vector<uint8_t> rgba, dxt;
        int pw = 0, ph = 0;
        unsigned long long fp = 0;
        if (!LoadPicture(pic, rgba, pw, ph) || !eowyn::MakeFace(rgba, pw, ph, dxt, fp) || !WriteAll(face, dxt)) {
            Log("eowyn: look %s: ROTKPlus_looks\\%s.png could not be read", f.name, f.name);
            continue;
        }
        Log("eowyn: look %s: its HUD face from ROTKPlus_looks\\%s.png (%dx%d)", f.name, f.name, pw, ph);
        PutReplacement(pic, fp, std::string("ROTKPlus_looks\\") + f.name);
        if (f.place == 10 && !f.look) PutIcon(rgba, pw, ph, "Hero10");   // Sauron's icon for the statistics
    }
    // every look's hero file numbered apart (its resources +0x6000 + 0x100 for each figure, its rigs' keys' high byte
    // 0x60 + the figure's number): a "solo" copy, loaded when another player has the same hero (its own look, or the
    // hero's own file); without it the second player's model had no animations (crash at 0x45F923, 14/11/2026)
    for (size_t i = 0; i < sizeof g_figs / sizeof g_figs[0]; ++i) {
        const Figure& f = g_figs[i];
        if ((!f.look && f.place < 10) || !f.level) continue;   // (Sauron's own too: 14/11/2026, his old copy stayed)
        const std::string src = !strncmp(f.level, "Data/", 5) ? InGame(f.level) : dir + "\\" + f.level;
        std::vector<uint8_t> file;
        std::string rw;
        if (!ReadAll(src, file)) continue;
        if (!eowyn::Renumber(file, 0, 0x6000 + uint32_t(i) * 0x100, rw, uint8_t(0x60 + i)) ||
            !WriteAll(dir + "\\solo_" + f.name + ".scw", file))
            Log("eowyn: look %s: no solo copy (%s): it cannot be played next to its hero", f.name, rw.c_str());
    }
    // the costumes' shop pictures (ROTKPlus_looks\<costume>_shop.png: 1024 x 1024, the photo where the hero's portrait
    // is, made with tools/negozio_costumi.py): put over the hero's shop picture of the menu's file (aragback...
    // faraback, 1024 x 1024 DXT1), written as back_<costume>.bin: the game's fingerprint, ours, the DXT1 picture.
    // Icons.cpp writes it into the game's texture when the game draws it with that costume chosen (EowynShopBack)
    Log("eowyn: solo copies made; the shop pictures next");
    {
        struct Want { const Figure* f; std::vector<uint8_t> layer; bool done; };
        std::vector<Want> want;
        for (const Figure& f : g_figs) {
            DeleteFileA((dir + "\\back_" + f.name + ".bin").c_str());
            const std::string pic = InGame((std::string("ROTKPlus_looks\\") + f.name + "_shop.png").c_str());
            if ((!f.look && f.place < 9) || !froRead || GetFileAttributesA(pic.c_str()) == INVALID_FILE_ATTRIBUTES) continue;   // (Éowyn's own too)
            Want w{ &f, {}, false };
            int pw = 0, ph = 0;
            if (!LoadPicture(pic, w.layer, pw, ph) || pw != 1024 || ph != 1024) {
                Log("eowyn: look %s: ROTKPlus_looks\\%s_shop.png not read (it must be 1024 x 1024)", f.name, f.name);
                continue;
            }
            want.push_back(std::move(w));
        }
        Log("eowyn: %d shop pictures read", (int)want.size());
        const std::vector<scx::Resource> res = want.empty() ? std::vector<scx::Resource>() : scx::Read(fro);
        for (const scx::Resource& r : res) {
            if (r.type.compare(0, 3, "txf")) continue;
            std::vector<uint8_t> d;
            if (!scx::Data(fro, r, d)) continue;
            for (Want& w : want) {
                scx::Texture t;
                if (w.done || !scx::FindTexture(d, kBack[w.f->place], t) || t.w != 1024 || t.h != 1024 || !scx::IsDxt1(t.format)) continue;
                w.done = true;
                std::vector<uint8_t> px = scx::DecodeDxt(&d[t.at], 1024, 1024, t.format);
                for (size_t i = 0; i + 3 < px.size() && i + 3 < w.layer.size(); i += 4) {
                    const unsigned a = w.layer[i + 3];
                    for (int k = 0; k < 3; ++k) px[i + k] = uint8_t((w.layer[i + k] * a + px[i + k] * (255 - a)) / 255);
                    px[i + 3] = 255;
                }
                const std::vector<uint8_t> dxt = scx::EncodeDxt1(px, 1024, 1024);
                if (dxt.size() != 1024 * 1024 / 2) continue;
                const unsigned long long was = eowyn::RotkFixFingerprint(&d[t.at], 1024, 1024), now = eowyn::RotkFixFingerprint(dxt.data(), 1024, 1024);
                std::vector<uint8_t> file(16);
                memcpy(&file[0], &was, 8);
                memcpy(&file[8], &now, 8);
                file.insert(file.end(), dxt.begin(), dxt.end());
                if (WriteAll(dir + "\\back_" + w.f->name + ".bin", file))
                    Log("eowyn: look %s: its shop picture over %s (%016llx), made %016llx", w.f->name, kBack[w.f->place], was, now);
            }
        }
        for (const Want& w : want) if (!w.done) Log("eowyn: look %s: %s not found in the menu's file", w.f->name, kBack[w.f->place]);
    }
    std::string made = stamp;
    made += g_hero ? "hero " : "";
    made += g_helm ? "helm " : "";
    made += g_follower ? "follower " : "";
    made += g_menu ? "menu " : "";
    made += g_hud ? "hud " : "";
    std::string figs;
    for (const Figure& f : g_figs)
        if (f.built) { made += std::string("figure_") + f.name + " "; figs += std::string(" ") + f.name; }
    WriteAll(stampFile, std::vector<uint8_t>(made.begin(), made.end()));
    Log("eowyn: made in %lu ms in ROTKPlus_eowyn: hero %s (with her helm %s), ally %s, character select %s, HUD face %s; figures:%s",
        GetTickCount() - t0, g_hero ? "yes" : "NO", g_helm ? "yes" : "NO", g_follower ? "yes" : "NO", g_menu ? "yes" : "NO",
        g_hud ? "yes" : "NO", figs.empty() ? " none" : figs.c_str());
}

static DWORD WINAPI BuildThread(void*)
{
    const bool ok = Guard([] {
        try {
            Build();
        } catch (...) {
            Log("eowyn: the files could not be made: Faramir stays Faramir");
            g_hero = g_helm = g_follower = g_menu = g_hud = false;
            for (Figure& f : g_figs) f.built = false;
        }
    });
    if (!ok) Log("eowyn: the files' making stopped by an exception (see the lines before)");
    SetEvent(g_done);
    return 0;
}

// The list of a level's files (Coop.cpp, just before the game loads them): Faramir's, the menus' level and the shared
// file from ROTKPlus_eowyn, by their names. Waits for the files if they are still being made (at most 30 s)
void EowynPackages(int count, char (*path)[64])
{
    if ((!g_on && !g_costumes) || !g_done) return;
    if (WaitForSingleObject(g_done, 30000) != WAIT_OBJECT_0) { Log("eowyn: still being made: this level has Faramir"); return; }
    if (g_mode != 1) { EowynTenthPackages(count, path); return; }   // the tenth hero, the costumes: below
    static const struct { const char* name; bool* ready; } kFiles[] = {
        { "char_far.scw", &g_hero }, { "foll_far.scw", &g_follower }, { "fro03.scw", &g_menu }, { "globscen.scw", &g_hud } };
    for (int i = 0; i < count && i < 8; ++i) {
        const char* slash = strrchr(path[i], '/');
        const char* back = strrchr(path[i], '\\');
        const char* name = slash > back ? slash + 1 : back ? back + 1 : path[i];
        for (const auto& f : kFiles) {
            if (!*f.ready || _stricmp(name, f.name) != 0) continue;
            char to[64];
            sprintf_s(to, "Data/../ROTKPlus_eowyn/%s", name);
            Log("eowyn: %s -> %s", path[i], to);
            strcpy_s(path[i], to);
        }
    }
    if (g_costumes) EowynTenthPackages(count, path);   // (the costumes' packages; the menu's characters new)
}

// --- the name: the game's text for "faramir" -------------------------------------------------------------------
// 0x4E3F00(key, language, x) puts the language in EBX and calls 0x4E3E80(key, x). Its first two instructions
// (mov eax,[esp+0Ch]; mov ecx,[esp+4]) make room for the jump to ours
static NAKED void TextOrig()
{
    ASM_BEGIN
    ASM(mov  eax, dword ptr [esp + 0x0C])
    ASM(mov  ecx, dword ptr [esp + 0x04])
    ASM(push 0x4E3F08)
    ASM(ret)
    ASM_END
}

static const char* LookName(const char* key);   // below, with the looks

static const char* __cdecl Text(const char* key, int lang, int x)
{
    if (const char* name = key ? LookName(key) : nullptr) return name;
    return GameFn((const char*(__cdecl*)(const char*, int, int))&TextOrig)(key, lang, x);
}

static int __cdecl LoadOnly(char* list);   // below
static bool TenthInstall();                  // below, the tenth hero
static bool TakenInstall();                  // below, Faramir and Éowyn taken one by one

void EowynInstall(bool coopHooksTheList)
{
    g_mode = IniInt("General", "Eowyn", 0);
    if (g_mode != 1 && g_mode != 2) g_mode = 0;
    g_on = g_mode != 0;
    g_costumes = IniInt("General", "Costumes", 1) == 1;
    {
        char disc[MAX_PATH] = "";
        GetPrivateProfileStringA("General", "TwoTowersDisc", "", disc, sizeof disc, (std::string(GameDir()) + "\\ROTKPlus.ini").c_str());
        g_tttDisc = disc;
        if (!g_tttDisc.empty()) Log("eowyn: The Two Towers' disc for the looks made from it: %s", g_tttDisc.c_str());
    }
    g_turntable = g_mode == 2 || g_costumes;
    if (!g_on && !g_costumes) return;
    g_done = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    static const uint8_t textOld[] = { 0x8B, 0x44, 0x24, 0x0C, 0x8B, 0x4C, 0x24, 0x04 };
    bool ok = PatchJmp(0x4E3F00, textOld, sizeof textOld, (const void*)&Text);   // (her name, the looks' names)
    if (!coopHooksTheList) ok &= PatchCall(0x4BEDA1, 0x4E0690, (const void*)&LoadOnly);
    BanksInstall();
    HANDLE t = g_done ? CreateThread(nullptr, 0, BuildThread, nullptr, 0, nullptr) : nullptr;
    if (t) CloseHandle(t);
    else if (g_done) SetEvent(g_done);
    if (g_turntable) ok &= TenthInstall();
    if (g_turntable && g_mode == 2) ok &= TakenInstall();
    Log("eowyn: %s%s: %s; the files are being made from the game's", g_mode == 2 ? "Eowyn as a tenth hero ([General] Eowyn=2)" :
        g_mode == 1 ? "Eowyn in Faramir's place ([General] Eowyn=1)" : "Eowyn off",
        g_costumes ? ", the heroes' second looks on up and down ([General] Costumes=1)" : "", ok && t ? "hooks active" : "NOT (or in part) installed");
}

// without the co-op (which hooks the list itself): the list's files changed here, then loaded as the game does
static int __cdecl LoadOnly(char* list)
{
    EowynPackages(*(int*)list, (char(*)[64])(list + 4));
    return ((int(__cdecl*)(char*))0x4E0690)(list);
}

// --- [General] Eowyn=2 and [General] Costumes: the character select's turntable --------------------------------------
// The turntable (type 0x4B) takes from its template the ids of 9 figures and 9 rings (+0x5C.., copied to +0xDC.. and
// +0x100..), each an NPC of type 0x21 made by 0x412140 from a template: +0 its list of resources ("LSRa": count, then
// type and resource for each: bnk, scbm the mesh, txfs the textures, bnk, rcb the rig, evt), +4 its data ([0] its id).
// A resource is a block of 0x3C bytes: [0] its data, +0x20 a number (the textures look up the ones loaded by it),
// +0x2C what its type's handler made of it (the handlers' table at 0x567870: type, load, unload; the mesh's 0x49E630,
// the textures' 0x4A0F10). A figure of ours: a hero's figure's template copied, with a mesh and textures of ours loaded
// the game's way; made just before the turntable sets its figures up (its +0x10 in the types' table, 0x55BE30, now
// ours, then the game's 0x456D70), and again with each menu (a level empties the game's tables: kept, the menu after a
// victory crashed at 0x4BCA6A).
// The figures (the game makes them all from one template, changing its data's pointer: each one's template copied as
// it was made):
//   Éowyn without her helm, and her ring (Faramir's ring copied): the tenth hero      (Eowyn=2)
//   Éowyn with her helm                          her costume                           (Eowyn=2)
//   Aragorn in armour (Char_ArC), Sam and Frodo of Mount Doom (Char_SaC, Char_FrD): the costumes of the three heroes
//                                                that have a second look in the game   (Costumes=1)
struct Seen { uint32_t id; uint8_t tmpl[0x20]; };
static Seen     g_seen[256];
static int      g_seenN;


// every character made: its template, by its id (the list starts again with each menu: EowynTenthPackages). Not only
// out of the levels: the menu's first figure, Aragorn's, is made while the screen's number is still 0
void EowynCreated(uint32_t tmpl, uint32_t made)
{
    if (!g_turntable || !tmpl || !made) return;
    Guard([&] {
        const uint32_t d = *(const uint32_t*)(uintptr_t)(tmpl + 4);
        if (!d) return;
        const uint32_t id = *(const uint32_t*)(uintptr_t)d;
        int i = 0;
        while (i < g_seenN && g_seen[i].id != id) ++i;
        if (i == g_seenN) { if (g_seenN == 256) return; ++g_seenN; }
        g_seen[i].id = id;
        memcpy(g_seen[i].tmpl, (const void*)(uintptr_t)tmpl, 0x20);
    });
}

static uint32_t TemplateOf(uint32_t id)
{
    for (int i = 0; i < g_seenN; ++i) if (g_seen[i].id == id) return (uint32_t)(uintptr_t)g_seen[i].tmpl;
    return 0;
}

// a resource of ours like one of his: his block copied, our data in it, loaded by its type's handler
static uint8_t* LoadLike(const uint8_t* his, const std::vector<uint8_t>& data, uintptr_t handler, uint32_t number)
{
    uint8_t* r = new uint8_t[0x40]();
    memcpy(r, his, 0x3C);
    // aligned as the game's own resources are: its skinning reads the vertices with SSE (movaps, 16 bytes), so data
    // from new[] (8) crashed as soon as her figure was drawn (0x4BA71F, 13/11/2026)
    uint8_t* keep = (uint8_t*)VirtualAlloc(nullptr, data.size() + 16, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!keep) { delete[] r; return nullptr; }
    memcpy(keep, data.data(), data.size());
    *(uint8_t**)r = keep;
    if (number) *(uint32_t*)(r + 0x20) = number;
    *(uint32_t*)(r + 0x2C) = 0xFFFFFFFF;
    uint8_t flag = 0;
    const uint32_t made = ((uint32_t(__cdecl*)(uint8_t*, uint8_t*))handler)(r, &flag);
    *(uint32_t*)(r + 0x2C) = made;
    if (!made) { VirtualFree(keep, 0, MEM_RELEASE); delete[] r; return nullptr; }
    return r;
}

static void Unload(uint8_t*& r)
{
    if (r) { VirtualFree(*(void**)r, 0, MEM_RELEASE); delete[] r; r = nullptr; }
}

// a copy of a template with a new id, and, when given, its mesh and textures changed
static uint32_t CopyTemplate(uint32_t tmpl, uint32_t id, uint8_t* mesh, uint8_t* tex, uint8_t* evt = nullptr)
{
    const uint8_t* t0 = (const uint8_t*)(uintptr_t)tmpl;
    const uint8_t* d0 = *(const uint8_t* const*)(t0 + 4);
    uint8_t* t = new uint8_t[0x40]();
    uint8_t* d = new uint8_t[0x200]();
    memcpy(t, t0, 0x20);
    memcpy(d, d0, 0x200);
    *(uint32_t*)d = id;
    *(uint8_t**)(t + 4) = d;
    for (int k = 0; k < 8; ++k) {   // the template's pointers into its data, into the copy's
        const uint32_t v = *(const uint32_t*)(t0 + k * 4);
        if (v >= (uint32_t)(uintptr_t)d0 && v < (uint32_t)(uintptr_t)d0 + 0x200)
            *(uint32_t*)(t + k * 4) = (uint32_t)(uintptr_t)d + (v - (uint32_t)(uintptr_t)d0);
    }
    // its list of resources: "LSRa", its size, its count, then type and resource
    for (int o = 0; o + 12 < 0x1F0; o += 4) {
        if (memcmp(d + o, "LSRa", 4)) continue;
        const uint32_t n = *(const uint32_t*)(d + o + 8);
        for (uint32_t i = 0; i < n && o + 12 + i * 8 + 8 <= 0x200; ++i) {
            uint32_t* e = (uint32_t*)(d + o + 12 + i * 8);
            if (mesh && e[0] == 0x7363626D) e[1] = (uint32_t)(uintptr_t)mesh;
            if (tex && e[0] == 0x74786673) e[1] = (uint32_t)(uintptr_t)tex;
            if (evt && e[0] == 0x65767420) e[1] = (uint32_t)(uintptr_t)evt;
        }
        break;
    }
    return (uint32_t)(uintptr_t)t;
}

static uint32_t ResourceOf(uint32_t tmpl, uint32_t type)
{
    const uint8_t* d = *(const uint8_t* const*)(uintptr_t)(tmpl + 4);
    for (int o = 0; o + 12 < 0x1F0; o += 4) {
        if (memcmp(d + o, "LSRa", 4)) continue;
        const uint32_t n = *(const uint32_t*)(d + o + 8);
        for (uint32_t i = 0; i < n; ++i) {
            const uint32_t* e = (const uint32_t*)(d + o + 12 + i * 8);
            if (e[0] == type) return e[1];
        }
    }
    return 0;
}

static float* At(uint32_t e) { return (float*)(uintptr_t)(e + 0x30); }
static void Pose(uint32_t e, const char* move);   // below

static void Light(const uint8_t* tt, uint32_t e)
{
    const uint32_t light = *(const uint32_t*)(tt + 0x1B8);
    const uint8_t* model = *(const uint8_t* const*)(uintptr_t)(e + 0x64);
    *(uint32_t*)(uintptr_t)(e + 0x8C) = (*(const uint32_t*)(uintptr_t)(e + 0x8C) & 0xDFFFFFFFu) | 0x1000000u;
    if (!model || *model != 1 || !light) return;
    uint8_t* inst = *(uint8_t* const*)(model + 4);
    if (!inst) return;
    *(uint32_t*)(inst + 0x300) = light;
    *(uint32_t*)(inst + 0x30C) = 0x14C00;
    inst[0x318] = 0x80;
}   // where a character stands (x, y, z)

static void __cdecl TurntableSetup(uint8_t* tt)
{
    Guard([&] {
        if (g_figs[FIG_EOWYN].entity || g_figs[FIG_ARAGORN].entity) return;   // (made already for this menu)
        uint32_t top = 0;
        for (int i = 0; i < g_seenN; ++i) top = g_seen[i].id > top ? g_seen[i].id : top;
        const std::string dir = InGame("ROTKPlus_eowyn");
        for (Figure& f : g_figs) {
            if (!f.built || FigureOff(f)) continue;
            const uint32_t id = *(const uint32_t*)(tt + 0xDC + f.hero * 4), tmpl = TemplateOf(id);
            if (!tmpl) { Log("eowyn: the template of figure %X (%s) was not seen", id, f.name); continue; }
            if (!f.meshRes) {
                std::vector<uint8_t> mesh, tex;
                const uint32_t hisMesh = ResourceOf(tmpl, 0x7363626D), hisTex = ResourceOf(tmpl, 0x74786673);
                if (!hisMesh || !hisTex || !ReadAll(dir + "\\figure_" + f.name + "_mesh.bin", mesh) ||
                    !ReadAll(dir + "\\figure_" + f.name + "_textures.bin", tex)) {
                    Log("eowyn: figure %s: its files or the template's resources not there", f.name);
                    continue;
                }
                f.texRes = LoadLike((const uint8_t*)(uintptr_t)hisTex, tex, 0x4A0F10, 0x1E01);
                f.meshRes = f.texRes ? LoadLike((const uint8_t*)(uintptr_t)hisMesh, mesh, 0x49E630, 0) : nullptr;
                // hers: Faramir's figure's events with his voice quiet (the move when chosen gave his shout,
                // 14/11/2026), loaded by the events' handler (0x45F320, table 0x567870)
                const uint32_t hisEvt = f.place == 9 && f.meshRes ? ResourceOf(tmpl, 0x65767420) : 0;
                if (hisEvt && !f.evtRes) {
                    const uint8_t* src = *(const uint8_t* const*)(uintptr_t)hisEvt;
                    const uint32_t size = src ? *(const uint32_t*)src : 0;
                    if (size >= 0x20 && size < 0x100000) {
                        std::vector<uint8_t> evt(src, src + size);
                        if (rotk::eowyn::QuietEvents(evt)) f.evtRes = LoadLike((const uint8_t*)(uintptr_t)hisEvt, evt, 0x45F320, 0);
                    }
                }
                if (!f.meshRes) { Unload(f.texRes); Log("eowyn: figure %s not loaded", f.name); continue; }
            }
            f.entity = ((uint32_t(__cdecl*)(uint32_t, int))0x412140)(CopyTemplate(tmpl, ++top, f.meshRes, f.texRes, f.evtRes), 0);
            Log("eowyn: figure %s made: %08X (id %X, from %X)", f.name, f.entity, top, id);
        }
    });
    ((void(__cdecl*)(uint8_t*))0x456D70)(tt);
    Guard([&] {
        bool any = false;
        for (const Figure& f : g_figs) any |= f.entity != 0;
        if (!any) return;
        g_tt = tt;
        for (int k = 0; k < 9; ++k) g_base[k] = *(const uint32_t*)(tt + 0x148 + k * 4);
        g_farFigure = g_base[8];
        g_showEowyn = false;
        g_showSauron = false;
        for (Figure& f : g_figs)   // standing as the game's (its scale), out of sight until placed
            if (f.entity) { Place(g_base[f.hero], f.entity); At(f.entity)[1] = -1000.0f; }
        for (const Figure& f : g_figs) Pose(f.entity, "ready");   // (made, they would play the first move of their bank)
        // the parts the game hides on its own figures when it sets them up (0x456D70: 0x401850 makes the part's name,
        // 0x4B3890 hides it in the model): Aragorn's bow, arrow and dagger, Sam's dagger and pan. Without, Aragorn in
        // armour held a bow when not in front (13/11/2026)
        for (const Figure& h : g_figs) {
            const uint32_t e = h.entity;
            const uint8_t* model = e ? *(const uint8_t* const*)(uintptr_t)(e + 0x64) : nullptr;
            if (!model || *model != 1 || !*(const uint32_t*)(model + 4)) continue;
            const uint32_t skin = *(const uint32_t*)(*(const uint8_t* const*)(model + 4) + 0x330);
            for (const char* part : h.hide) {
                if (!part) continue;
                uint8_t name[16] = {};
                ((void(__cdecl*)(const char*, uint8_t*))0x401850)(part, name);
                ((void(__cdecl*)(uint8_t*, uint32_t, uint32_t))0x4B3890)(name, e + 0xC0, skin);
            }
        }
        std::string made;
        for (const Figure& f : g_figs) if (f.entity) made += std::string(" ") + f.name;
        Log("eowyn: turntable %08X ready, figures:%s", (uint32_t)(uintptr_t)tt, made.c_str());
    });
}

// --- the ten places and the second looks ------------------------------------------------------------------------------
// The game turns 9 figures (0x456900 puts them: figure i at the angle +0x1C4[(position + i) % 9], x = sin * R (+0xD4),
// z = cos * 2R - 60, its matrix the identity times 0.75, a ring under it times 0.2 at y 0.5; turning, +0x1E8[step]
// added or taken away). Its tables are 9 entries one after the other read from each other's place (+/-0x24), so the
// game keeps its nine and ROTKPlus puts the figures where they are seen, after each of the turntable's updates (its
// +0x20 in the types' table, 0x55BE40): ten places at a tenth of a turn each, Éowyn's between Faramir and Aragorn. The
// game's place of Faramir is both his and hers: going right from Faramir, or left from Aragorn, the next one is
// Éowyn (her figure becomes the game's ninth, +0x168, for its poses and choice), and the game turns only from her to
// Aragorn or from Faramir to Merry. The game's labels of each figure (its level, number, taken) are put again where
// it stands (0x4559E0). Up or down on a hero with a second look (Aragorn, Sam, Frodo, Éowyn's helm) shows it; chosen
// so, that hero plays with that package (Char_ArC, Char_SaC, Char_FrD, her hero file with her helm).
static int TenthPress(int action, const char* how);
static int FrontLook(int place);   // below, with the players' looks
static int g_deferred = -1;   // a press for Faramir <-> Éowyn that came while the turntable was turning to their place
static DWORD g_tenthLastAt;
static int g_tenthLastAction = -1, g_tenthLastResult;
static DWORD g_dropTurnUntil;    // the turntable's next turn messages (0x4B0/0x4B1) are dropped until then
static int   g_dropTurns;        // how many
static int   g_undoAction = -1;  // the action sent after the one of a swap, to put the menu's own count back
static bool  g_hold[4][4];       // a press kept from the game until released (slot; left, right, up, down)
static bool  g_was[4][4];
static float g_shown = -1.0f;    // the place in front, as seen (it moves between places)
static uint8_t g_labels[24][0xB0];   // the labels of the other of a pair (Faramir and Éowyn, Gandalf and Sauron) where it stands (two each; 2 until 14/11/2026: with Sauron four were written, over the turntable press state)
static int     g_labelsN;
static float g_from, g_to = -1.0f;   // a move of ours (Faramir <-> Éowyn): from where, to where, since when
static DWORD g_fromAt;

static void Place(uint32_t from, uint32_t to)   // "to" put where "from" stands, turned the same way
{
    memcpy((void*)(uintptr_t)to, (const void*)(uintptr_t)from, 0x40);
}

static bool HasEowyn() { return g_figs[FIG_EOWYN].entity != 0; }
static bool HasSauron() { return g_figs[FIG_SAURON].entity != 0; }
// Sauron made from the player's Two Towers disc (the Multiplayer page: Sauron against all only with him)
bool EowynSauronReady() { return g_figs[FIG_SAURON].built; }
static int Places() { return 9 + HasEowyn() + HasSauron(); }
// the place a hero of the game's shows now (Faramir's: Éowyn's, 9, when she is in front; Gandalf's: Sauron's, 10)
static int ShownPlace(int hero)
{
    if (hero == 8 && g_showEowyn && HasEowyn()) return 9;
    if (hero == 3 && g_showSauron && HasSauron()) return 10;
    return hero;
}
static int PairShown(int hero) { return hero == 8 ? g_showEowyn : hero == 3 ? g_showSauron : 0; }
static bool HasPair(int hero) { return hero == 8 ? HasEowyn() : hero == 3 ? HasSauron() : false; }
// the place's slot around the turntable: Aragorn, Legolas, Gimli, Gandalf, [Sauron], Sam, Frodo, Pippin, Merry, Faramir,
// [Éowyn]
static int SlotOf(int place)
{
    const int s = HasSauron() ? 1 : 0;
    if (place <= 3) return place;
    if (place == 10) return 4;
    if (place <= 8) return place + s;
    return 9 + s;   // Éowyn
}

// a pose for a figure, the turntable's way: the message 0x3D (0x401780) with the name of a move ("ready" standing,
// "set" the one in front; 0x456B40). The game sends them to its nine only: ours, out of its table, are sent "ready"
// when made, when the character select opens and when they leave its table (they played over and over the first move
// of their bank: Éowyn falling and getting up, 13/11/2026)
static void Pose(uint32_t e, const char* move)
{
    if (!e || !g_tt) return;
    Guard([&] {
        char buf[32];
        ((int(__cdecl*)(char*, const char*, ...))0x511450)(buf, (const char*)0x5379BC, move);
        char* p = buf;
        ((void(__cdecl*)(uint32_t, int, char**, int, uint8_t*))0x401780)(e, 0x3D, &p, 0, g_tt);
    });
}

// the figure of a place's look (0 its own); 0 when that look has none
static uint32_t LookOf(int place, int look)
{
    if (look == 0 && place >= 0 && place < 9) return g_base[place];
    for (const Figure& f : g_figs)
        if (f.place == place && f.look == look) return f.entity;
    return 0;
}

// the figure of a place with a look, its own when that look has none
static uint32_t FigureOf(int place, int look)
{
    const uint32_t e = LookOf(place, look);
    return e ? e : LookOf(place, 0);
}

// a place's next look (dir +1 up, -1 down), round, skipping the ones that were not made
static int NextLook(int place, int look, int dir)
{
    const int kLooks = 8;   // (a place's own and up to seven characters)
    for (int i = 1; i <= kLooks; ++i) {
        const int l = ((look + dir * i) % kLooks + kLooks) % kLooks;
        if (LookOf(place, l)) return l;
    }
    return look;
}

static bool HasLooks(int place) { return NextLook(place, 0, 1) != 0; }

// the game's table of figures as the places show them: Faramir's place has hers when she is in front (or chosen)
static void Table(bool menu)
{
    for (int k = 0; k < 9; ++k) {
        const int place = menu ? ShownPlace(k) : AfterPlace(k);
        const uint32_t e = FigureOf(place, menu ? g_alt[place] : TurnLook(place));
        uint32_t& cur = *(uint32_t*)(g_tt + 0x148 + k * 4);
        if (!e || cur == e) continue;
        Pose(cur, "ready");   // (out of the game's table: standing)
        if (menu) Place(cur, e);   // (where the other one stood, turned and sized as it was: not where it was made)
        if (!menu) {   // after a level (score, shop): where the game put the one it had, the other out of sight
            Place(cur, e);
            At(cur)[1] = -1000.0f;
        }
        cur = e;
    }
}

static float Wrap(float v, float n) { v = fmodf(v, n); return v < 0 ? v + n : v; }

// where the game's turntable stands, as the hero in front (a fraction while it turns: 8.5 is halfway from Faramir to
// Aragorn), the way 0x456900 reckons figure 0's angle
static float GameFront(const uint8_t* tt)
{
    const float* a = (const float*)(tt + 0x1C4);
    const int n = 9, p = *(const int*)(tt + 0x228) % 9, turning = *(const int*)(tt + 0x234);
    const bool other = *(const uint8_t*)(tt + 0x250) != 0;
    const float curve = *(const float*)(tt + 0x1E8 + *(const int*)(tt + 0x238) * 4);
    float ang = a[p];
    if (turning == 1) ang = a[other ? (p - 1 + n) % n : p] + curve;
    else if (turning == 2) ang = a[other ? (p + 1) % n : p] - curve;
    const float step = a[1] - a[0];
    if (fabsf(step) < 1e-4f) return 0.0f;
    return Wrap(9.0f - (ang - a[0]) / step, 9.0f);
}

// the game's front (0..9 around its 9 places) as ours (0..10 around ten): Faramir's place is Éowyn's when she is
// there, and the turn between it and Aragorn's passes by the other
static float OurFront(float s)
{
    if (Places() == 9) return s;
    // each of the game's nine where it is around ours (a pair's: the one in front), the tenth Aragorn's again
    auto at = [](int k) -> float {
        if (k >= 9) return (float)Places();
        return (float)SlotOf(ShownPlace(k));
    };
    const int k = (int)floorf(s);
    const float f = s - (float)k;
    return Wrap(at(k) + (at(k + 1) - at(k)) * f, (float)Places());
}

static void PlaceAll(uint8_t* tt)
{
    const int n = Places();
    const float* a = (const float*)(tt + 0x1C4);
    const float r = *(const float*)(tt + 0xD4), step = (a[1] - a[0]) * 9.0f / (float)n;
    const bool turning = *(const int*)(tt + 0x234) != 0;
    const float want = OurFront(GameFront(tt));
    const DWORD now = GetTickCount();
    if (g_shown < 0.0f || turning) { g_shown = g_to = want; g_fromAt = 0; }
    else {   // still: towards where it should be (Faramir <-> Éowyn) as the game turns, half a second slow at both ends
        if (fabsf(Wrap(want - g_to + n * 0.5f, (float)n) - n * 0.5f) > 0.001f) { g_from = g_shown; g_to = want; g_fromAt = now; }
        const float k = g_fromAt ? fminf(1.0f, (float)(now - g_fromAt) / 530.0f) : 1.0f, e = k * k * (3.0f - 2.0f * k);
        g_shown = Wrap(g_from + (Wrap(g_to - g_from + n * 0.5f, (float)n) - n * 0.5f) * e, (float)n);
        if (k >= 1.0f) { g_shown = g_to; g_fromAt = 0; }
    }
    static const bool log = IniInt("Diag", "TurntableLog", 0) == 1;   // [Diag] TurntableLog=1: the turn, frame by frame
    if (log && (turning || fabsf(Wrap(want - g_shown + n * 0.5f, (float)n) - n * 0.5f) > 0.001f))
        Log("turntable: game %.3f (position %d, turning %d, step %d) -> ours %.3f, shown %.3f", GameFront(tt), *(const int*)(tt + 0x228),
            *(const int*)(tt + 0x234), *(const int*)(tt + 0x238), want, g_shown);
    float where[11][4] = {};
    for (int place = 0; place < 11; ++place) {
        if ((place == 9 && !HasEowyn()) || (place == 10 && !HasSauron())) continue;
        const float rel = Wrap((float)SlotOf(place) - g_shown + n * 0.5f, (float)n) - n * 0.5f;
        const float ang = a[0] + rel * step;
        float* pos = where[place];
        pos[0] = sinf(ang) * r;
        pos[1] = 0.0f;
        pos[2] = cosf(ang) * r * 2.0f - 60.0f;
        pos[3] = 1.0f;
        for (int look = 0; look < 8; ++look) {
            const uint32_t e = LookOf(place, look);
            if (!e) continue;
            float* at = At(e);
            const bool seen = e == FigureOf(place, g_alt[place]);
            at[0] = pos[0];
            at[1] = seen ? 0.0f : -1000.0f;
            at[2] = pos[2];
            bool inTable = false;
            for (int k = 0; k < 9; ++k) inTable |= *(const uint32_t*)(tt + 0x148 + k * 4) == e;
            if (!inTable) Light(tt, e);
        }
        const uint32_t ring = place < 9 ? *(const uint32_t*)(tt + 0x16C + place * 4) : 0;
        if (ring) {
            float* at = At(ring);
            at[0] = pos[0];
            at[1] = 0.5f;
            at[2] = pos[2];
        }
    }
    // The labels over the figures (15/11/2026, a video: "Giocatore 2" over "Livello", "Giocatore 4" over a figure
    // nobody had): the game has one "Player N" mark for player 1 and one for player 2 (+0x2EC/+0x2F4, +0x2F0/+0x2F8), put
    // on a hero in state 4, and in the third and fourth players' turns all the taken heroes are state 4 with those marks'
    // numbers made the turn's; and of a pair (Faramir and Eowyn, Gandalf and Sauron) the game knows one figure. So all of
    // them are drawn by ROTKPlus: for each figure standing (the nine in front and the other of each pair) the game puts
    // its hero's level labels (+0x25C text, +0x280 number) where it stands (0x4559E0, as if free), they are copied (0xB0
    // bytes, drawn after the screen: EowynAfterDraw) and the game's hidden; a figure some player chose (its place and
    // look) shows "Player" and that player's number, the others "Level" and their own level. Locked heroes as the game has
    // them
    g_labelsN = 0;
    const uint8_t* markText = *(const uint8_t* const*)(tt + 0x2EC);
    const uint32_t playerText = markText ? *(const uint32_t*)(markText + 0x8C) : 0;
    static uint16_t shown = 1;   // (the visible flag as the game sets it)
    auto put = [&](int hero, int place) {
        int& st = *(int*)(tt + 0x124 + hero * 4);
        const int was = st;
        float* at = where[place];
        if (was != 4 && was != 5) { ((void(__cdecl*)(uint8_t*, float*, int))0x4559E0)(tt, at, hero); return; }
        st = 5;
        ((void(__cdecl*)(uint8_t*, float*, int))0x4559E0)(tt, at, hero);
        st = was;
        const int look = place == ShownPlace(hero) ? FrontLook(place) : g_alt[place];
        int owner = 0;
        for (int p = 0; p < 4; ++p)
            if (g_placeOf[p] == place && g_lookOf[p] == look) owner = p + 1;
        for (int off : { 0x25C, 0x280 }) {
            uint8_t* el = *(uint8_t* const*)(tt + off + hero * 4);
            if (!el || g_labelsN >= 24) continue;
            if (*(const uint16_t*)(el + 0x74)) shown = *(const uint16_t*)(el + 0x74);
            uint8_t* c = g_labels[g_labelsN++];
            memcpy(c, el, 0xB0);
            *(uint32_t*)(c + 4) = 0;
            *(uint16_t*)(c + 0x74) = shown;
            if (off == 0x25C && owner && playerText) *(uint32_t*)(c + 0x8C) = playerText;
            if (off == 0x280) *(float*)(c + 0x88) = owner ? (float)owner : (float)HeroesLevelOf(place);
            *(uint16_t*)(el + 0x74) = 0;
        }
    };
    // the other of a pair, where it stands: only with the pair in front (it stands a tenth of a turn from its hero, and further
    // back their labels covered each other; raised, one went far up the screen: 15/11/2026)
    const int frontHero = (9 - *(const int*)(tt + 0x228)) % 9;
    for (int hero : { 8, 3 }) {
        const int d = ((hero - frontHero) % 9 + 9) % 9;
        if (HasPair(hero) && d == 0) put(hero, PairShown(hero) ? hero : (hero == 8 ? 9 : 10));
    }
    for (int k = 0; k < 9; ++k) put(k, ShownPlace(k));
    for (int off : { 0x2EC, 0x2F0, 0x2F4, 0x2F8 })   // the game's "Player N" marks: ours instead
        if (uint8_t* el = *(uint8_t* const*)(tt + off)) *(uint16_t*)(el + 0x74) = 0;
}

static void __cdecl TurntableUpdate(uint8_t* tt, float dt)
{
    ((void(__cdecl*)(uint8_t*, float))0x457710)(tt, dt);
    if (tt != g_tt || *(const int*)0x562AC0 != 1) return;
    Guard([&] {
        Table(true);
        PlaceAll(tt);
    });
}

static void ShowEowyn(bool on)
{
    if (on == g_showEowyn || !g_figs[FIG_EOWYN].entity) return;
    g_showEowyn = on;
    Log("eowyn: in Faramir's place on the turntable: %s", on ? "Eowyn" : "Faramir");
}

static void ShowSauron(bool on)
{
    if (on == g_showSauron || !HasSauron()) return;
    g_showSauron = on;
    Log("eowyn: in Gandalf's place on the turntable: %s", on ? "Sauron" : "Gandalf");
}

static void ShowPair(int hero, bool on) { if (hero == 8) ShowEowyn(on); else if (hero == 3) ShowSauron(on); }

static void PlayHer(int k);   // below, her voice

void EowynChoice(int player, int hero)
{
    if (!g_turntable || hero < 0 || hero > 8) return;
    const int place = ShownPlace(hero);
    if (player >= 1 && player <= 4) {
        g_eowynOf[player - 1] = place == 9;
        g_farOf[player - 1] = place == 8;
    }
    g_eowynHero = false;
    for (bool b : g_eowynOf) g_eowynHero |= b;
    g_costume[place] = LookOf(place, g_alt[place]) ? g_alt[place] : 0;
    if (player >= 1 && player <= 4) {
        g_placeOf[player - 1] = place;
        g_lookOf[player - 1] = g_costume[place];
    }
    const char* look = "";
    for (const Figure& f : g_figs) if (f.place == place && f.look == g_costume[place] && g_costume[place]) look = f.name;
    if (place == 9 && g_mode == 2) PlayHer(0);   // her cry as she is chosen (the figure's own shout is quiet)
    Log("eowyn: player %d chose %s%s%s", player, place == 9 ? "Eowyn (Faramir's place, her own saves, level and upgrades)" :
        place == 10 ? "Sauron (Gandalf's place, his own saves, level and upgrades)" : kNames[hero], *look ? ", look " : "", look);
}

// player 1-4 is Éowyn (0: some player)
bool EowynIsPlayer(int player)
{
    if (player >= 1 && player <= 4) return g_eowynOf[player - 1];
    return g_eowynHero;
}

int ScreensOnlySlot();   // Screens.cpp: the extra player's slot (2, 3) in its turn of a screen, -1 otherwise

// whose turn the screen after a level is (Screens.cpp): the score (2) is player 1's after the level and player 2's
// when it comes again; the shop (3) player 1's after the co-op statistics (16) and player 2's after a shop; the third
// and fourth players' rounds are Screens.cpp's own (ScreensOnlySlot)
static int EndTurnPlayer()
{
    const int slot = ScreensOnlySlot();
    if (slot == 2 || slot == 3) return slot + 1;
    const int mode = *(const int*)0x562AC0, prev = *(const int*)0x562AC4;
    if (mode == 2) return prev == 2 ? 2 : 1;
    if (mode == 3) return prev == 3 ? 2 : 1;
    return 1;
}

// --- who each player is: a place and a look (Legolas and Elrond are both the game's Legolas) ---------------------------
static int BaseOf(int place) { return place == 9 ? 8 : place == 10 ? 3 : place; }
static int FrontLook(int place) { return place >= 0 && place < 11 && LookOf(place, g_alt[place]) ? g_alt[place] : 0; }
static bool IdTaken(int place, int look, int except = 0)
{
    for (int p = 0; p < 4; ++p)
        if (p + 1 != except && g_placeOf[p] == place && g_lookOf[p] == look) return true;
    return false;
}
static bool HeroTaken(int hero)
{
    for (int p = 0; p < 4; ++p)
        if (g_placeOf[p] >= 0 && BaseOf(g_placeOf[p]) == hero) return true;
    return false;
}
// two players of one hero of the game, as two of its looks (or Faramir and Éowyn): the turntable's own and the co-op's
// player index for them (Coop.cpp)
static bool SameHeroAllowed() { return g_turntable && CoopSameHeroReady(); }

// the look of a place after a level: the player of the turn's when it is that place, else the first player's of it
static int TurnLook(int place)
{
    const int pl = EndTurnPlayer();
    if (pl >= 1 && pl <= 4 && g_placeOf[pl - 1] == place) return g_lookOf[pl - 1];
    for (int p = 0; p < 4; ++p) if (g_placeOf[p] == place) return g_lookOf[p];
    return g_costume[place];
}

bool EowynPlayerIs(int player, int& place, int& look);   // below
const char* EowynLookFile(int place, int look);

// the HUD faces Icons.cpp may meet (files in ROTKPlus_eowyn, each with the hero of the game whose box shows it): the
// game's own of the nine, hers, the looks'
int EowynFaces(std::string* files, int* heroes, int max)
{
    int n = 0;
    for (int h = 0; h < 9 && n < max; ++h) { files[n] = std::string("face_") + kGameFace[h] + "_game.dxt"; heroes[n++] = h; }
    if (n < max) { files[n] = "face_eowyn_hud.dxt"; heroes[n++] = 8; }
    for (const Figure& f : g_figs)
        if ((f.look || f.place >= 10) && n < max) { files[n] = std::string("face_") + f.name + ".dxt"; heroes[n++] = BaseOf(f.place); }
    return n;
}

// the face file of a player's box (Icons.cpp): hers, its look's, or its hero's own; "" none
std::string EowynFaceOf(int player)
{
    int place, look;
    if (!EowynPlayerIs(player, place, look)) return "";
    if (place == 9) return look ? std::string("") : std::string("face_eowyn_hud.dxt");
    if (const char* name = look || place == 10 ? EowynLookFile(place, look) : nullptr) {
        const std::string f = std::string("face_") + name + ".dxt";
        if (GetFileAttributesA(InGame((std::string("ROTKPlus_eowyn\\") + f).c_str()).c_str()) != INVALID_FILE_ATTRIBUTES) return f;
    }
    return std::string("face_") + kGameFace[BaseOf(place)] + "_game.dxt";
}

// two players of one hero of the game in this level (Icons.cpp: the faces by player)
bool EowynSharedHero()
{
    for (int p = 0; p < 4; ++p)
        for (int q = p + 1; q < 4; ++q)
            if (g_placeOf[p] >= 0 && g_placeOf[q] >= 0 && BaseOf(g_placeOf[p]) == BaseOf(g_placeOf[q])) return true;
    return false;
}

// the place of a hero of the game after a level: the player of the turn's when it is that hero, else the first player's
static int AfterPlace(int hero)
{
    const int pl = EndTurnPlayer();
    if (pl >= 1 && pl <= 4 && g_placeOf[pl - 1] >= 0 && BaseOf(g_placeOf[pl - 1]) == hero) return g_placeOf[pl - 1];
    for (int p = 0; p < 4; ++p) if (g_placeOf[p] >= 0 && BaseOf(g_placeOf[p]) == hero) return g_placeOf[p];
    if (hero == 8 && g_eowynHero) return 9;
    return hero;
}

// a player's place and look (0 and false: none); Icons.cpp, the HUD's faces
bool EowynPlayerIs(int player, int& place, int& look)
{
    if (player < 1 || player > 4 || g_placeOf[player - 1] < 0) return false;
    place = g_placeOf[player - 1];
    look = g_lookOf[player - 1];
    return true;
}

// the name of a player's character, for the versus banners: "Sauron", "Witch-king", "Isildur"; null for a hero's own
const char* EowynCharacterName(int player)
{
    int place = 0, look = 0;
    if (!EowynPlayerIs(player, place, look)) return nullptr;
    if (look)
        for (const Figure& f : g_figs)
            if (f.place == place && f.look == look) {
                if (f.title) return f.title;
                return PlayersLookName(f.titleText, false);
            }
    return place == 9 ? "Eowyn" : place == 10 ? "Sauron" : nullptr;
}

// the figure of a place and look (its name: its files face_<name>.dxt, solo_<name>.scw), null for the place's own
const char* EowynLookFile(int place, int look)
{
    if (!look && place < 9) return nullptr;
    for (const Figure& f : g_figs) if (f.place == place && f.look == look) return f.name;
    return nullptr;
}

static bool FaramirPlayed()
{
    for (bool b : g_farOf) if (b) return true;
    return false;
}

int EowynStatHero(int hero, int player)
{
    if (player >= 1 && player <= 4 && g_placeOf[player - 1] == 10) return 10;   // Sauron (or one of his looks)
    if (hero != 8) return hero;
    if (player >= 1 && player <= 4) return g_eowynOf[player - 1] ? 9 : 8;
    return g_eowynHero && !FaramirPlayed() ? 9 : 8;
}

// Faramir and Éowyn both played (Heroes.cpp: her records chosen by the player the game asks about)
bool EowynWithFaramir() { return g_mode == 2 && g_eowynHero && FaramirPlayed(); }

// Heroes.cpp: her records in Faramir's place while a player is her and nobody is Faramir (the tenth hero only: with
// Eowyn=1 she is Faramir)
bool EowynSwapWanted() { return g_mode == 2 && g_eowynHero && !FaramirPlayed(); }

// Faramir and Éowyn may both be chosen in one game: the tenth hero, the co-op's player index for two players of one
// hero (Coop.cpp); with player 2 on a profile of his own Heroes.cpp moves her record in and out (0x47F990, 0x47F9D0)
bool EowynBothAllowed() { return g_mode == 2 && HasEowyn() && CoopSameHeroReady(); }

// the extra places (0: Éowyn, 9, next to Faramir; 1: Sauron, 10, next to Gandalf), Heroes.cpp: a player is that one
bool EowynIsExtra(int player, int e) { return player >= 1 && player <= 4 && g_placeOf[player - 1] == 9 + e; }
static bool ExtraPlayed(int e) { for (int p = 1; p <= 4; ++p) if (EowynIsExtra(p, e)) return true; return false; }
static bool BaseHeroPlayed(int e)   // another player has the extra's hero of the game (Faramir, Gandalf, or one of theirs)
{
    const int hero = e == 0 ? 8 : 3;
    for (int p = 0; p < 4; ++p) if (g_placeOf[p] >= 0 && g_placeOf[p] != 9 + e && BaseOf(g_placeOf[p]) == hero) return true;
    return false;
}
// her or his records swapped into the hero's place while nobody else has that hero; with both, by the player asked
bool EowynExtraSwap(int e) { return (e == 0 ? g_mode == 2 : HasSauron()) && ExtraPlayed(e) && !BaseHeroPlayed(e); }
bool EowynExtraBoth(int e) { return (e == 0 ? g_mode == 2 : HasSauron()) && ExtraPlayed(e) && BaseHeroPlayed(e); }

// the character the turntable shows for a hero (its place and look) is free for a player though the hero is taken
// (Screens.cpp: the third and fourth players' turns, which keep the others' choices themselves)
bool EowynFrontFree(int hero, int player)
{
    if (!g_tt || hero < 0 || hero > 8 || !SameHeroAllowed() || !HeroTaken(hero)) return false;
    const int place = ShownPlace(hero);
    return !IdTaken(place, FrontLook(place), player);
}

// a player (1-4) may have a hero another player has: nobody else is the same one (place and look)
bool EowynSharesOk(int player)
{
    if (!SameHeroAllowed() || player < 1 || player > 4 || g_placeOf[player - 1] < 0) return false;
    return !IdTaken(g_placeOf[player - 1], g_lookOf[player - 1], player);
}

// --- the character select: Faramir and Éowyn taken one by one --------------------------------------------------------
// 0x456210(turntable, hero) is a place's state: 4 taken (player 1's +0x254 or player 2's +0x258 is that hero), 5 free,
// 1-3 locked. Hero 8 is both: taken only when the one in front was chosen; the other one's state is what the game
// would say without the hero-8 choices (confirm takes 5, 0x457F65)
static bool g_stateFromFrame;   // (TakenState called by TenthMenuFrame, not by the game: not logged)
static int __cdecl TakenState(uint8_t* tt, int hero)
{
    typedef int(__cdecl * StateFn)(uint8_t*, int);
    const StateFn orig = (StateFn)0x456210;
    int r = orig(tt, hero);
    if (r != 4 || tt != g_tt || hero < 0 || hero > 8 || !SameHeroAllowed()) return r;
    // the one this place shows now (Faramir or Éowyn in hero 8's, the look shown): taken only if somebody is it
    const int place = ShownPlace(hero), look = FrontLook(place);
    if (!HeroTaken(hero) || IdTaken(place, look)) return r;
    Guard([&] {
        int& a = *(int*)(tt + 0x254);
        int& b = *(int*)(tt + 0x258);
        const int wasA = a, wasB = b;
        if (a == hero) a = -1;
        if (b == hero) b = -1;
        r = orig(tt, hero);
        a = wasA;
        b = wasB;
    });
    static int logged;
    if (!g_stateFromFrame && logged < 20) { ++logged; Log("eowyn: hero %d taken, but as another of its places or looks: state %d", hero, r); }
    return r;
}

static bool TakenInstall()
{
    static const uintptr_t kAt[] = { 0x456C67, 0x457918, 0x457A2D, 0x457BFF, 0x457F04, 0x457F5D, 0x457F8B, 0x4582C7, 0x458316 };
    for (uintptr_t at : kAt) {
        const uintptr_t cur = at + 5 + *(const int32_t*)(at + 1);
        if (*(const uint8_t*)at != 0xE8 || cur != 0x456210) { Log("eowyn: the character select's states not as expected at %08X", (unsigned)at); return false; }
    }
    bool ok = true;
    for (uintptr_t at : kAt) ok &= PatchCall(at, 0x456210, (const void*)TakenState);
    return ok;
}

// the name the game shows for a hero's key ("aragorn"...): Éowyn's in Faramir's place, a look's own (on the character
// select the look shown, elsewhere the one chosen); none: the game's
static const char* LookName(const char* key)
{
    static const char* const kKeys[9] = { "aragorn", "legolas", "gimli", "gandalf", "sam", "frodo", "pippin", "merry", "faramir" };
    int place = -1;
    for (int k = 0; k < 9; ++k) if (!_stricmp(key, kKeys[k])) place = k;
    if (place < 0) return nullptr;
    const bool menu = *(const int*)0x562AC0 == 1;
    // (after a level, with both in the game: the player of the turn's, as the score's and the shop's picture)
    const bool hersNow = FaramirPlayed() ? EowynIsPlayer(EndTurnPlayer()) : g_eowynHero;
    if (place == 8 && g_hero && (g_mode == 1 || (g_mode == 2 && (menu ? g_showEowyn : hersNow)))) place = 9;
    if (place == 3 && HasSauron() && (menu ? g_showSauron : AfterPlace(3) == 10)) place = 10;
    if (g_turntable && g_costumes) {
        const int look = menu ? g_alt[place] : TurnLook(place);
        for (const Figure& f : g_figs)
            if (look && f.place == place && f.look == look && (f.entity || f.built)) {
                if (f.title) {   // (copied: the game writes into a name with a space as it lays it out, 0x4E9381; a
                                 // constant of ours is read-only: crash with "Durin IV", 14/11/2026)
                    static char buf[FIG_COUNT][48];   // (one each: the game may keep the pointer)
                    char* b = buf[&f - g_figs];
                    if (!b[0]) strncpy_s(b, 48, f.title, _TRUNCATE);
                    return b;
                }
                if (const char* name = PlayersLookName(f.titleText, !menu)) return name;
                return nullptr;   // (the game's own name)
            }
        if (!look && place < 9 && kOwnTitle[place] >= 0) return PlayersLookName(kOwnTitle[place], !menu);
    }
    return place == 9 ? "Eowyn" : place == 10 ? "Sauron" : nullptr;
}

static void TenthMenuFrame()
{
    if (!g_turntable || !g_tt) return;
    const int mode = *(const int*)0x562AC0;
    if (mode != 1) {   // the menus after a level (score, shop): the chosen heroes' figures as they were chosen
        if (mode != 0 && mode != 14)
            Guard([&] {
                if (*(const short*)(g_tt + 0x78) != 0x4B) { g_tt = nullptr; return; }
                Table(false);
                // the shop (3) shows the hero of the turn (player 1's after the co-op statistics, else player 2's,
                // which is the third's or the fourth's in their turns: Screens.cpp): the game hides its own figures of
                // the others, not ours (test of 13/11/2026: four costumes, one over the other by the fourth player)
                int shown = -1;
                if (mode == 3) {
                    shown = *(const int*)0x562AC4 == 3 ? *(const int*)0x562A88 : *(const int*)0x562A84;
                    if (shown >= 0 && shown <= 8) shown = AfterPlace(shown);
                }
                // (each one's place, where Table put it, kept: back there in its hero's turn)
                static uint32_t spotOf[FIG_COUNT];
                static float spot[FIG_COUNT][3];
                for (int i = 0; i < FIG_COUNT; ++i) {
                    const Figure& f = g_figs[i];
                    if (!f.entity) continue;
                    bool inTable = false;
                    for (int k = 0; k < 9; ++k) inTable |= *(const uint32_t*)(g_tt + 0x148 + k * 4) == f.entity;
                    float* at = At(f.entity);
                    if (inTable && spotOf[i] != f.entity && at[1] > -500.0f) { spotOf[i] = f.entity; memcpy(spot[i], at, sizeof spot[i]); }
                    if (!inTable || (shown >= 0 && f.place != shown)) at[1] = -1000.0f;
                    else if (spotOf[i] == f.entity) memcpy(at, spot[i], sizeof spot[i]);
                }
            });
        return;
    }
    Guard([&] {
        if (*(const short*)(g_tt + 0x78) != 0x4B) { g_tt = nullptr; return; }   // (gone)
        const int pos = *(const int*)(g_tt + 0x228), turning = *(const int*)(g_tt + 0x234), to = *(const int*)(g_tt + 0x24C);
        // turning towards Faramir's place: her from Aragorn's side (left, 1), him from Merry's (right, 2); towards
        // Gandalf's: Sauron from Sam's side, Gandalf from Gimli's
        if (turning && to == 1 && pos != 1) ShowEowyn(turning == 1);
        if (turning && to == 6 && pos != 6) ShowSauron(turning == 1);
        if (SameHeroAllowed()) {   // the states the game keeps (labels, help): the ones each place shows now
            g_stateFromFrame = true;
            for (int h = 0; h < 9; ++h) {
                int& st = *(int*)(g_tt + 0x124 + h * 4);
                if (!HeroTaken(h) || (st != 4 && st != 5)) continue;   // (locked ones as the game has them)
                const int want = TakenState(g_tt, h);
                if (st != want) st = want;
                if (want != 4)   // ("player N" over it: hidden, the game shows its level instead)
                    for (int k = 0; k < 2; ++k)
                        if (*(const int*)(g_tt + 0x254 + 4 * k) == h)
                            for (int off : { 0x2EC + 4 * k, 0x2F4 + 4 * k })
                                if (uint8_t* el = *(uint8_t* const*)(g_tt + off)) *(uint16_t*)(el + 0x74) = 0;
            }
            g_stateFromFrame = false;
        }
        if (g_deferred >= 0 && !turning) {   // a press kept while turning (TenthPress): the other of the two now
            const int a = g_deferred;
            g_deferred = -1;
            g_tenthLastAction = -1;
            if ((pos == 1 || pos == 6) && TenthPress(a, "kept") == 2) {
                ScreensGameAction(a);
                EowynAfterAction(a);
            }
        }
        const uint16_t* bit = (const uint16_t*)0x99CB60;
        const uint16_t bu = bit[0] ? bit[0] : 1, bd = bit[1] ? bit[1] : 2, bl = bit[2] ? bit[2] : 4, br = bit[3] ? bit[3] : 8;
        const uint16_t bits[4] = { bl, br, bu, bd };
        static const int kAction[4] = { 5, 4, 0, 2 };   // left, right, up, down as the menus' actions
        for (int s = 0; s < 4; ++s) {
            uint8_t* rec = (uint8_t*)(uintptr_t)(0x99CBA0 + s * 0x58);
            uint16_t& cur = *(uint16_t*)(rec + 0x40);
            uint16_t& last = *(uint16_t*)(rec + 0x42);
            for (int d = 0; d < 4; ++d) {
                const bool on = (cur & bits[d]) != 0, edge = on && !g_was[s][d];
                g_was[s][d] = on;
                if (g_hold[s][d] && !on) g_hold[s][d] = false;
                if (edge && TenthPress(kAction[d], "button") == 1) g_hold[s][d] = true;
                if (g_hold[s][d]) {   // kept from the game while held
                    cur &= (uint16_t)~bits[d];
                    last &= (uint16_t)~bits[d];
                }
            }
        }
    });
}

// a press on the character select (a menu's action: 4 right, 5 left, 0 up, 2 down; the actions were seen so in the
// log of 13/11/2026: 4 sends the turntable 0x4B1, 5 0x4B0). 0 not ours. 1 ours, kept from the game: a second look.
// 2 ours, but the game gets it: Faramir <-> Éowyn, so that the menu does what it does for a turn (its script, its
// sound) while the turntable's turn message is dropped (TurntableMessage). One press is taken once (a pad's button and
// its action, or the same button on two records when one controller drives two players, come within a moment)

static int TenthPress(int action, const char* how)
{
    if (!g_turntable || !g_tt || *(const int*)0x562AC0 != 1) return 0;
    DWORD& lastAt = g_tenthLastAt;
    int& lastAction = g_tenthLastAction;
    int& lastResult = g_tenthLastResult;
    const DWORD now = GetTickCount();
    // up and down come as 0 and 2 from a pad's buttons, as 1 and 3 from the menu's actions: one press
    if (action == 1) action = 0;
    else if (action == 3) action = 2;
    // one press comes twice (a pad's button, then the menu's action some 80 ms later): the second is the same press,
    // whatever the first was. Taken by the game, the turn had begun when the second came, and it looked like a second
    // quick press (to Sauron and on to Gandalf, to Éowyn and on to Faramir: 14/11/2026)
    static const bool dbg = IniInt("Diag", "TurntableLog", 0) == 1;
    if (dbg) Log("tenth: press %d (%s), last %d %lu ms ago, result %d", action, how, lastAction, (unsigned long)(now - lastAt), lastResult);
    if (action == lastAction && now - lastAt < 250) return lastResult;   // (taken already)
    lastAction = action; lastAt = now; lastResult = 0;
    if (*(const int*)(g_tt + 0x234) != 0) {
        // two quick presses from Aragorn to the left (or from Merry to the right): the first turns to their place
        // with the nearer of the two in front, the second is the other one, not one more turn of the game's nine
        // (it went to Merry, video of 14/11/2026). Kept, and done when the turn ends (TenthMenuFrame)
        const int toHero = (9 - *(const int*)(g_tt + 0x24C)) % 9;
        if ((action == 4 || action == 5) && HasPair(toHero) && ((action == 4) != (PairShown(toHero) != 0))) {
            g_deferred = action;
            lastAction = action; lastAt = now; lastResult = 1;
            Log("eowyn: %s while turning to Faramir's place: the other of the two when it stops (%s)", action == 4 ? "right" : "left", how);
            return 1;
        }
        return 0;
    }
    const int pos = *(const int*)(g_tt + 0x228), frontHero = (9 - pos) % 9, front = ShownPlace(frontHero);
    int result = 0;
    if ((action == 4 || action == 5) && HasPair(frontHero) && ((action == 4) != (PairShown(frontHero) != 0))) {
        const uint32_t was = FigureOf(front, g_alt[front]);
        ShowPair(frontHero, action == 4);
        const int place = ShownPlace(frontHero);
        Pose(was, "ready");
        Pose(FigureOf(place, g_alt[place]), "set");
        g_dropTurnUntil = now + 400;
        g_dropTurns = 2;
        g_undoAction = action == 4 ? 5 : 4;
        result = 2;
    } else if ((action == 0 || action == 2) && HasLooks(front)) {
        Pose(FigureOf(front, g_alt[front]), "ready");
        g_alt[front] = NextLook(front, g_alt[front], action == 0 ? 1 : -1);
        Pose(FigureOf(front, g_alt[front]), "set");
        Log("eowyn: %s, look %d (%s)", kNames[front], g_alt[front], how);
        result = 1;
    }
    lastResult = result;
    return result;
}

// the turntable's messages (its +0x30 in the types' table, 0x55BE50 -> 0x457D60): a turn message dropped right after
// Faramir <-> Éowyn (TenthPress), so the menu's press turns nothing
static char __cdecl TurntableMessage(uint8_t* tt, uint8_t* msg)
{
    bool drop = false;
    Guard([&] {
        const uint32_t code = *(const uint32_t*)(msg + 8);
        if (tt == g_tt && (code == 0x4B0 || code == 0x4B1) && g_dropTurns > 0 && GetTickCount() < g_dropTurnUntil) {
            --g_dropTurns;
            drop = true;
        }
    });
    if (drop) return 1;
    return ((char(__cdecl*)(uint8_t*, uint8_t*))0x457D60)(tt, msg);
}

// after the screen's handler had an action (Screens.cpp): the swap's opposite action, so the menu's script, which counts
// the hero in front for itself, is back where it was (its turn message dropped too; it plays the turn's sound once more)
// --- her voice ------------------------------------------------------------------------------------------------------
// The game has no woman's voice for a hero's fight (Éowyn speaks in Pelennor's films only), and Faramir's shouts are
// muted in her files (QuietVoice in EowynBuild.cpp). Her own come from short sounds the player puts in
// <game>\ROTKPlus_voices (16-bit PCM WAV): eowyn_urlo.wav (a full cry: combos, the devastating mode, death),
// eowyn_attacco.wav (a fierce attack, knocked down), eowyn_breve.wav (the end of a quick combo, a blow taken). They are
// played by Windows (winmm PlaySound, one at a time, the newest wins if it matters more), at [General] EowynVoice
// percent (default 0, none: 15/11/2026 in a game they sounded over and over, every blow starting them again). Nothing of the game's.
struct Voice { std::vector<uint8_t> wav; bool tried = false; };
static Voice g_voice[3];
static const char* const kVoiceFile[3] = { "eowyn_urlo.wav", "eowyn_attacco.wav", "eowyn_breve.wav" };

static const std::vector<uint8_t>* VoiceOf(int k)
{
    Voice& v = g_voice[k];
    if (v.tried) return v.wav.empty() ? nullptr : &v.wav;
    v.tried = true;
    std::vector<uint8_t> d;
    if (!ReadAll(InGame((std::string("ROTKPlus_voices\\") + kVoiceFile[k]).c_str()), d) || d.size() < 44 ||
        memcmp(d.data(), "RIFF", 4) || memcmp(d.data() + 8, "WAVE", 4)) return nullptr;
    // the volume: every 16-bit sample of its "data" chunk scaled
    const int pct = IniInt("General", "EowynVoice", 0);
    size_t at = 12;
    bool pcm16 = false;
    while (at + 8 <= d.size()) {
        const uint32_t size = *(const uint32_t*)&d[at + 4];
        if (!memcmp(&d[at], "fmt ", 4) && at + 24 <= d.size())
            pcm16 = *(const uint16_t*)&d[at + 8] == 1 && *(const uint16_t*)&d[at + 22] == 16;
        if (!memcmp(&d[at], "data", 4) && pcm16) {
            int16_t* x = (int16_t*)&d[at + 8];
            const size_t n = std::min<size_t>(size, d.size() - at - 8) / 2;
            for (size_t i = 0; i < n; ++i) x[i] = (int16_t)(x[i] * pct / 100);
            v.wav = std::move(d);
            Log("eowyn: her voice %s ready (%u bytes, %d%%)", kVoiceFile[k], (unsigned)size, pct);
            return &v.wav;
        }
        at += 8 + size + (size & 1);
    }
    Log("eowyn: ROTKPlus_voices/%s is not a 16-bit PCM WAV", kVoiceFile[k]);
    return nullptr;
}

void EowynVoice(int player, int state)
{
    if (g_mode == 0 || !EowynIsPlayer(player) || IniInt("General", "EowynVoice", 0) <= 0) return;
    int k = -1;
    if ((state >= 0x11 && state <= 0x1C) || state == 0x48 || (state >= 0x3C && state <= 0x41) || state == 0x2C ||
        state == 0x2D || state == 0x28) k = 0;                       // combos, the devastating mode, down for good
    else if (state == 0x0E || state == 0x10 || state == 0x2A) k = 1;  // fierce attacks, knocked down
    else if (state == 0x0C || state == 0x29) k = 2;                   // the third quick attack, a blow taken
    if (k < 0) return;
    PlayHer(k);
}

static void PlayHer(int k)
{
    if (IniInt("General", "EowynVoice", 0) <= 0) return;
    static DWORD until;
    static int playing = 3;
    const DWORD now = GetTickCount();
    if (now < until && k >= playing) return;   // (a cry still going on that matters as much or more)
    const std::vector<uint8_t>* w = VoiceOf(k);
    if (!w) return;
    typedef BOOL(WINAPI * PlayFn)(LPCSTR, HMODULE, DWORD);
    static PlayFn play = (PlayFn)(void*)GetProcAddress(LoadLibraryA("winmm.dll"), "PlaySoundA");
    if (!play) return;
    play((LPCSTR)w->data(), nullptr, 0x0004 /*SND_MEMORY*/ | 0x0001 /*SND_ASYNC*/ | 0x0002 /*SND_NODEFAULT*/);
    static const DWORD kLen[3] = { 1300, 620, 340 };
    until = now + kLen[k];
    playing = k;
}

// Faramir and Éowyn: the menu's script counts the hero in front by itself and does not send the confirm (0x4B2) to
// the turntable when it is the hero another player took (hero 8, whichever of the two it was: test of 14/11/2026,
// player 2 could not take Faramir after player 1 took Éowyn). For that one confirm the turntable's marks of hero 8
// taken (+0x254 player 1's, +0x258 player 2's) read 9, a place nobody has, then they are as they were; the
// turntable keeps the new one it writes (+0x258 = 8 for player 2)
static int g_hidden[2] = { -1, -1 }, g_hiddenHero[2] = { -1, -1 };   // the turntable's marks; players 1 and 2's heroes

static void OtherOfTwoConfirm(int action)
{
    g_hidden[0] = g_hidden[1] = -1;
    if (action != 7 || !g_tt || *(const int*)0x562AC0 != 1 || !SameHeroAllowed() || *(const int*)(g_tt + 0x234) != 0) return;
    const int hero = (9 - *(const int*)(g_tt + 0x228)) % 9;
    const int place = ShownPlace(hero), look = FrontLook(place);
    if (!HeroTaken(hero) || IdTaken(place, look)) {   // (nobody has the hero, or this very one is taken)
        if (IniInt("Diag", "TurntableLog", 0))
            Log("eowyn: confirm on %s (look %d): hero %d %s; marks %d %d, heroes %d %d", kNames[place], look, hero,
                HeroTaken(hero) ? "this one taken" : "free", *(const int*)(g_tt + 0x254), *(const int*)(g_tt + 0x258),
                *(const int*)0x562A84, *(const int*)0x562A88);
        return;
    }
    for (int k = 0; k < 2; ++k) {
        int& t = *(int*)(g_tt + 0x254 + 4 * k);
        if (t == hero) { g_hidden[k] = hero; t = 9; }
        int& h = *(int*)(0x562A84 + 4 * k);   // (the players' heroes, which the script compares too)
        g_hiddenHero[k] = -1;
        if (h == hero) { g_hiddenHero[k] = hero; h = -1; }
    }
    if (g_hidden[0] >= 0 || g_hidden[1] >= 0 || g_hiddenHero[0] >= 0 || g_hiddenHero[1] >= 0)
        Log("eowyn: confirm on %s (look %d), another of hero %d taken: its marks hidden for it", kNames[place], look, hero);
}

void EowynAfterAction(int action)
{
    (void)action;
    if (g_tt)
        for (int k = 0; k < 2; ++k)
            if (g_hidden[k] >= 0) {
                int& t = *(int*)(g_tt + 0x254 + 4 * k);
                if (t == 9) t = g_hidden[k];   // (a new 8 written by the turntable is kept)
                g_hidden[k] = -1;
            }
    for (int k = 0; k < 2; ++k)
        if (g_hiddenHero[k] >= 0) {
            int& h = *(int*)(0x562A84 + 4 * k);
            if (h == -1) h = g_hiddenHero[k];   // (one chosen now is kept)
            g_hiddenHero[k] = -1;
        }
    if (g_undoAction < 0) return;
    const int undo = g_undoAction;
    g_undoAction = -1;
    ScreensGameAction(undo);
}

// the help line of the character select (its text element whose key is the game's help, "help" or "infohelp") and the
// heroes' names (keys "aragorn"... "faramir"), searched in the screen's tree (an element's +4: the count of its
// children, then them; +0x8C a text's key). The keys seen go to the log once
static const char* const kNameKeys[9] = { "aragorn", "legolas", "gimli", "gandalf", "sam", "frodo", "pippin", "merry", "faramir" };
static uint8_t* FindHelpLine(uint8_t* root, uint8_t* names[9])
{
    uint8_t* found = nullptr;
    std::string keys;
    std::vector<std::pair<uint8_t*, int>> todo = { { root, 0 } };
    for (int k = 0; k < 9; ++k) names[k] = nullptr;
    Guard([&] {
        while (!todo.empty() && todo.size() < 4000) {
            auto [el, depth] = todo.back();
            todo.pop_back();
            if (!el) continue;
            const char* key = *(const char* const*)(el + 0x8C);
            if (key && !IsBadStringPtrA(key, 32) && key[0]) {
                if (keys.size() < 600) keys += std::string(" ") + key;
                if (!found && (!_stricmp(key, "help") || !_stricmp(key, "infohelp"))) found = el;   // ("help": log of 13/11/2026)
                for (int k = 0; k < 9; ++k) if (!names[k] && !_stricmp(key, kNameKeys[k])) names[k] = el;
            }
            const uint32_t* kids = *(const uint32_t* const*)(el + 4);
            if (!kids || depth > 6 || IsBadReadPtr(kids, 4) || kids[0] > 200) continue;
            for (uint32_t i = 1; i <= kids[0]; ++i) todo.push_back({ (uint8_t*)(uintptr_t)kids[i], depth + 1 });
        }
    });
    int n = 0;
    for (int k = 0; k < 9; ++k) n += names[k] != nullptr;
    Log("eowyn: character select's texts:%s; the help line %s, %d heroes' names", keys.c_str(), found ? "found" : "NOT found", n);
    return found;
}

// after the screen's root is drawn (Hud.cpp): the copied labels on the character select
void EowynAfterDraw(uint32_t e)
{
    if (!g_tt || *(const int*)0x562AC0 != 1 || e != *(const uint32_t*)0x8E2F68) return;
    for (int i = 0; i < g_labelsN; ++i) DrawGameElement(g_labels[i]);
    // a hero with a second look in front, the turntable still: "Up / Down: costume" over its name
    Guard([&] {
        if (*(const int*)(g_tt + 0x234) != 0) return;
        const int pos = *(const int*)(g_tt + 0x228), front = ShownPlace((9 - pos) % 9);
        if (!HasLooks(front)) return;
        // gold arrows, one over the other, to the right of the hero's name, the word "Costume" beside them in the font of
        // the help line ("F1 Guida", which has the accented letters). The name is centred, its letters from y 0.806 to
        // 0.850 (measured on a screenshot of 13/11/2026 at 1920 x 1080), its width measured in its own font (its text
        // the game's for its key, which is the look's: Text above); the elements' own +0x40/+0x44 are 0 (the game
        // places them by their parents). Searched again when the screen is another one
        static uint32_t root;
        static uint8_t* help;
        static uint8_t* names[9];
        if (root != e) { root = e; help = FindHelpLine((uint8_t*)(uintptr_t)e, names); }
        static uint8_t tpl[0xB0];
        if (help) {
            memcpy(tpl, help, 0xB0);
            *(uint32_t*)(tpl + 4) = 0;
        }
        const int key = BaseOf(front);
        const std::string text = LangGameText(kNameKeys[key]);
        float w = names[key] && !text.empty() ? PlayersTextWidth(names[key], text.c_str()) : 0.0f;
        if (w < 0.05f || w > 0.9f) w = 0.022f * float(text.empty() ? 8 : text.size());   // (not measured: a letter about 0.022 wide)
        static std::string logged;
        if (logged != text) { logged = text; Log("eowyn: the costume arrows beside \"%s\", %.3f wide", text.c_str(), w); }
        PlayersDrawCostumeHint(help ? tpl : nullptr, 0.5f + w * 0.5f + 0.012f, 0.806f, 0.850f);
    });
}

static DWORD g_actionAt;   // the last action on the character select (Support.cpp's [Diag] MenuScript=2)
DWORD EowynLastAction() { return g_actionAt; }

bool EowynMenuAction(int action)
{
    if (*(const int*)0x562AC0 == 1) g_actionAt = GetTickCount();
    static int logged;
    if (g_turntable && *(const int*)0x562AC0 == 1 && (logged < 40 || (IniInt("Diag", "TurntableLog", 0) && logged < 2000))) {
        ++logged;
        Log("eowyn: character select, action %d from slot %u", action, *(const uint8_t*)0x8E2111);
    }
    // Sauron against all (Pvp.cpp): player 1 is Sauron or one of his; his confirm is not taken on another hero
    if (action == 7 && g_turntable && g_tt && *(const int*)0x562AC0 == 1 && *(const uint8_t*)0x8E2111 == 0 &&
        PvpSauronGame() && HasSauron()) {
        int front = -1;
        Guard([&] { front = ShownPlace((9 - *(const int*)(g_tt + 0x228)) % 9); });
        if (front != 10) {
            static int told;
            if (told++ < 20) Log("eowyn: Sauron against all: player 1's confirm on place %d not taken (Sauron's place only)", front);
            return true;
        }
    }
    int mine = 0;
    Guard([&] { mine = TenthPress(action, "action"); });
    if (mine != 1) Guard([&] { OtherOfTwoConfirm(action); });
    return mine == 1;
}

// the character select opening: our figures out of the game's table standing
static void TenthOpened()
{
    g_shown = -1.0f;
    g_labelsN = 0;
    if (!g_tt) return;
    for (const Figure& f : g_figs) {
        bool inTable = false;
        for (int k = 0; k < 9; ++k) inTable |= *(const uint32_t*)(g_tt + 0x148 + k * 4) == f.entity;
        if (!inTable) Pose(f.entity, "ready");
    }
}

static bool TenthInstall()
{
    return PatchDword(0x55BE30, 0x456D70, (uint32_t)(uintptr_t)&TurntableSetup) &&
           PatchDword(0x55BE40, 0x457710, (uint32_t)(uintptr_t)&TurntableUpdate) &&
           PatchDword(0x55BE50, 0x457D60, (uint32_t)(uintptr_t)&TurntableMessage);
}

// the shared file (GlobScen) for a level: hers when she was chosen (her face as Faramir's), with the HUD faces of the
// costumes chosen that have one (ROTKPlus_looks), made now as ROTKPlus_eowyn\GlobScen_looks.scw; else the game's
static const char* const kFace[11] = { "aragorn", "legolas", "gimli", "gandalf", "sam", "frodo", "pippin", "merry", "faramir", "faramir", "gandalf" };
static void GlobScenFor(char* to, size_t size)
{
    const bool hers = g_eowynHero && g_hud;
    std::vector<uint8_t> glob;
    std::string put;
    for (const Figure& f : g_figs) {
        // (Sauron and his looks: by the players who chose them, also look 0; Faramir's and Éowyn's place by hers)
        bool chosen = f.look && g_costume[f.place] == f.look;
        if (f.place == 10) {
            chosen = false;
            for (int p = 0; p < 4; ++p) chosen |= g_placeOf[p] == 10 && g_lookOf[p] == f.look;
        }
        if (!chosen || ((f.place == 9) != (g_eowynHero != 0) && (f.place == 8 || f.place == 9))) continue;
        std::vector<uint8_t> dxt;
        if (!ReadAll(InGame((std::string("ROTKPlus_eowyn\\face_") + f.name + ".dxt").c_str()), dxt)) continue;
        if (glob.empty() && !ReadAll(hers ? InGame("ROTKPlus_eowyn\\GlobScen.scw") : InGame(kSources[4]), glob)) break;
        if (rotk::eowyn::PutFace(glob, kFace[f.place], dxt)) put += std::string(" ") + f.name;
        else Log("eowyn: look %s: its HUD face not put in the shared file", f.name);
    }
    if (!put.empty() && WriteAll(InGame("ROTKPlus_eowyn\\GlobScen_looks.scw"), glob)) {
        Log("eowyn: the HUD faces of the costumes chosen:%s", put.c_str());
        strcpy_s(to, size, "Data/../ROTKPlus_eowyn/GlobScen_looks.scw");
    } else if (hers)
        strcpy_s(to, size, "Data/../ROTKPlus_eowyn/GlobScen.scw");
}

// Icons.cpp: a 1024 x 1024 DXT1 texture the game draws, by its fingerprint: when it is the shop picture of a hero chosen
// with a costume that has one (back_<costume>.bin, Build), that picture (DXT1, 512 KB), else null. A costume chosen
// only counts in the shop after its level (on the character select the costume shown is another matter)
bool EowynHasShopBacks()
{
    static int has = -1;
    static DWORD checked;
    if (has < 0 || GetTickCount() - checked > 5000) {   // (Build writes them on its thread, at the start)
        checked = GetTickCount();
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA(InGame("ROTKPlus_eowyn\\back_*.bin").c_str(), &fd);
        has = h != INVALID_HANDLE_VALUE;
        if (h != INVALID_HANDLE_VALUE) FindClose(h);
    }
    return has == 1 && g_costumes;
}

const std::vector<uint8_t>* EowynShopBack(unsigned long long fingerprint)
{
    static std::map<std::string, std::vector<uint8_t>> files;
    // hers or Faramir's: the player of the turn on the score and the shop (player 2's when 0x562AC4 is 3, as the
    // shop's figure, TenthMenuFrame)
    const bool hersNow = EowynIsPlayer(EndTurnPlayer()) || (g_eowynHero && !FaramirPlayed());
    for (const Figure& f : g_figs) {
        const int pl = EndTurnPlayer();
        const bool turns = pl >= 1 && pl <= 4 && g_placeOf[pl - 1] == f.place && g_lookOf[pl - 1] == f.look;
        if ((!f.look && f.place < 9) || !(turns || (pl >= 1 && pl <= 4 && g_placeOf[pl - 1] < 0 && TurnLook(f.place) == f.look &&
                                                     !((f.place == 9) != hersNow && (f.place == 8 || f.place == 9))))) continue;
        auto it = files.find(f.name);
        if (it == files.end()) {
            std::vector<uint8_t> d;
            if (!ReadAll(InGame((std::string("ROTKPlus_eowyn\\back_") + f.name + ".bin").c_str()), d) || d.size() != 16 + 1024 * 1024 / 2) d.clear();
            it = files.emplace(f.name, std::move(d)).first;
        }
        unsigned long long was = 0;
        if (it->second.size() < 16) continue;
        memcpy(&was, it->second.data(), 8);
        if (was != fingerprint) continue;
        Log("eowyn: look %s: its shop picture put in the game's %s", f.name, kBack[f.place]);
        return &it->second;
    }
    return nullptr;
}

// the list of a level's files: a menu loaded again has new characters (ours made again); a level gets her files for
// the player who chose her and the costumes' packages for the heroes chosen with them
static void EowynTenthPackages(int count, char (*path)[64])
{
    for (int i = 0; i < count && i < 8; ++i) {
        if (strstr(path[i], "ro03.scw") || strstr(path[i], "RO03.scw")) {   // the menu loaded again: its characters are new
            for (Figure& f : g_figs) {   // (the old menu is gone, and with it what used them)
                Unload(f.meshRes);
                Unload(f.texRes);
                Unload(f.evtRes);
                f.entity = 0;
            }
            g_seenN = 0;
            g_tt = nullptr;
            g_showEowyn = false;
            g_showSauron = false;
            IconsForgetBacks();   // (its shop pictures are new textures: Icons.cpp looks at them again)
            g_shown = -1.0f;
            return;
        }
    }
    // the players' packages in the list's order (1, 2, then the third and the fourth that Coop.cpp put before the
    // level): the k-th char_ of a hero is the k-th player with that hero; each one gets its own look's file. A look's is
    // its "solo" copy (its resources and rigs numbered apart, Build): two players of one hero load both
    const int heroes[4] = { *(const int*)0x562A84, *(const int*)0x562A98 == 1 ? *(const int*)0x562A88 : -1,
                            HeroOfSlot(2), HeroOfSlot(3) };
    int seen[9] = {};
    for (int i = 0; i < count && i < 8; ++i) {
        const char* slash = strrchr(path[i], '/');
        const char* name = slash ? slash + 1 : path[i];
        char to[64] = "";
        int hero = -1;
        for (int h = 0; h < 9; ++h) if (!_stricmp(name, kPackage[h])) hero = h;
        if (hero >= 0) {
            int who = 0;
            for (int p = 0, k = 0; p < 4; ++p)
                if (heroes[p] == hero && k++ == seen[hero]) { who = p + 1; break; }
            ++seen[hero];
            int place = hero, look = g_costume[hero];
            if (who && g_placeOf[who - 1] >= 0 && BaseOf(g_placeOf[who - 1]) == hero) { place = g_placeOf[who - 1]; look = g_lookOf[who - 1]; }
            else if (hero == 8 && g_eowynHero && !FaramirPlayed()) { place = 9; look = g_costume[9]; }
            bool shared = false;   // another player of this hero: the files numbered apart
            for (int p = 0; p < 4; ++p) if (p + 1 != who && heroes[p] == hero) shared = true;
            if (place == 9 && g_hero) {   // hers, with the look she was chosen with
                const char* file = "Char_Far.scw";
                for (const Figure& f : g_figs)
                    if (f.place == 9 && f.look && f.look == look && (f.look == 1 ? g_helm : f.built)) file = f.level;
                std::string solo;
                if (look && shared) for (const Figure& f : g_figs) if (f.place == 9 && f.look == look) solo = std::string("solo_") + f.name + ".scw";
                if (!solo.empty() && GetFileAttributesA(InGame((std::string("ROTKPlus_eowyn\\") + solo).c_str()).c_str()) != INVALID_FILE_ATTRIBUTES)
                    file = nullptr, sprintf_s(to, "Data/../ROTKPlus_eowyn/%s", solo.c_str());
                if (file) sprintf_s(to, "Data/../ROTKPlus_eowyn/%s", file);
            } else if (look || place == 10)
                for (const Figure& f : g_figs) {   // a look chosen: its package (the game's, or ours; its solo copy if shared)
                    if (f.place != place || f.look != look || !f.built) continue;
                    const std::string solo = std::string("solo_") + f.name + ".scw";
                    if (shared && GetFileAttributesA(InGame((std::string("ROTKPlus_eowyn\\") + solo).c_str()).c_str()) != INVALID_FILE_ATTRIBUTES)
                        sprintf_s(to, "Data/../ROTKPlus_eowyn/%s", solo.c_str());
                    else if (!strncmp(f.level, "Data/", 5)) strcpy_s(to, f.level);
                    else sprintf_s(to, "Data/../ROTKPlus_eowyn/%s", f.level);
                }
            if (to[0] && who) Log("eowyn: %s is player %d's (%s, look %d)", path[i], who, place == 9 ? "Eowyn" : kNames[place], look);
        }
        else if (!_stricmp(name, "globscen.scw"))
            GlobScenFor(to, sizeof to);
        if (!to[0]) continue;
        Log("eowyn: %s -> %s", path[i], to);
        strcpy_s(path[i], to);
    }
}

// --- [Diag] CharSelProbe=1: what the tenth hero needs to know about the character select ----------------------------
// The character select is a turntable (type 0x4B, "Turntable_TURa_Turntable_A" in Fro03, 0x300 bytes in a slot of
// 0xA10 of the large characters' pool): 0x456740 copies from its template the ids of 9 figures (+0x5C.., the NPCs
// "NPCx_ARAx_Aragorn_X"... "NPCx_FARx_Faramir_X") and 9 rings under them (+0x80.., "NPCx_RNGx_AraRing_X"...), and
// 0x456D70 sets them in a circle. A tenth figure, Éowyn, needs a tenth NPC: made from a copy of Faramir's template, with
// an actor of her own. Written here, while the menu is loaded and at the first opening of the character select: every
// character made (its template's data, its type, its id, its model's pointers), the turntable's fields and its figures.
static bool g_probe;
static int  g_probeMade;

static void Hex(const char* what, const uint8_t* p, size_t n)
{
    std::string s;
    char b[8];
    for (size_t i = 0; i < n; ++i) { sprintf_s(b, i % 4 == 0 ? " %02X" : "%02X", p[i]); s += b; }
    Log("probe: %s:%s", what, s.c_str());
}

static void ProbeEntity(const char* what, uint32_t e)
{
    if (!e) { Log("probe: %s: none", what); return; }
    Guard([&] {
        const uint8_t* p = (const uint8_t*)(uintptr_t)e;
        const float* pos = (const float*)(p + 0x30);
        Log("probe: %s %08X type %d id %d pos (%.2f, %.2f, %.2f) +64 %08X +68 %08X +A4 %08X +8C %08X", what, e, *(const short*)(p + 0x78),
            *(const int*)(p + 0x70), pos[0], pos[1], pos[2], *(const uint32_t*)(p + 0x64), *(const uint32_t*)(p + 0x68),
            *(const uint32_t*)(p + 0xA4), *(const uint32_t*)(p + 0x8C));
        Hex("  +00..+C0", p, 0xC0);
        const uint8_t* m = *(const uint8_t* const*)(p + 0x64);
        if (m) {
            Hex("  model +00..+40", m, 0x40);
            const uint8_t* inst = *(const uint8_t* const*)(m + 4);
            if (inst) Hex("  model+4 +2F0..+340", inst + 0x2F0, 0x50);
        }
    });
}

void EowynProbeCreated(uint32_t tmpl, int spawned, uint32_t made)
{
    if (!g_probe || *(const int*)0x562AC0 == 0 || g_probeMade >= 80) return;   // (not in a level)
    ++g_probeMade;
    Guard([&] {
        const uint32_t d = tmpl ? *(const uint32_t*)(uintptr_t)(tmpl + 4) : 0;
        Log("probe: made %08X from template %08X (data %08X, spawned %d), type %d", made, tmpl, d, spawned, d ? *(const int*)(uintptr_t)(d + 4) : -1);
        if (tmpl) Hex("  template", (const uint8_t*)(uintptr_t)tmpl, 0x20);
        if (d) Hex("  data", (const uint8_t*)(uintptr_t)d, 0xC0);
    });
    if (made) ProbeEntity("  entity", made);
}

void EowynProbeFrame()
{
    BanksFrame();
    // a character select opening: nobody has chosen her yet (a level started again without it, after a defeat, keeps
    // the choice)
    static int tenthMode = -1;
    const int nowMode = *(const int*)0x562AC0;
    if (nowMode != tenthMode) {
        if (nowMode == 1) {
            if (g_eowynHero) Log("eowyn: a new character select: Faramir is Faramir until she is chosen");
            g_eowynHero = false;
            for (int p = 0; p < 4; ++p) { g_eowynOf[p] = g_farOf[p] = false; g_placeOf[p] = -1; g_lookOf[p] = 0; }
            for (int& c : g_costume) c = 0;
            TenthOpened();
        }
        tenthMode = nowMode;
    }
    HeroesFrame();      // (her records in Faramir's place while she is chosen, Heroes.cpp)
    TenthMenuFrame();   // (every frame: the tenth hero's place on the turntable)
    if (!g_probe) return;
    // once, as soon as the turntable has its figures (it is made with the menu, before the character select opens),
    // and again when the character select opens
    static int last = -1;
    static bool dumped;
    const int mode = *(const int*)0x562AC0;
    bool now = false;
    if (mode != last) { Log("probe: mode %d -> %d", last, mode); last = mode; now = mode == 1; }
    if (!dumped && mode != 0) {
        static DWORD at;
        if (GetTickCount() - at > 1000) {
            at = GetTickCount();
            Guard([&] {
                int guard = 0;
                for (uint8_t* e = *(uint8_t**)0x579188; e && ++guard < 20000; e = *(uint8_t**)(e + 0x60))
                    if (*(const short*)(e + 0x78) == 0x4B && *(const uint32_t*)(e + 0x148)) now = true;
            });
            if (now) { dumped = true; Log("probe: the turntable has its figures (mode %d)", mode); }
        }
    }
    // in the character select: the turntable's own fields (+0x1B4..+0x260, past its tables) whenever they change
    if (mode == 1) {
        static uint32_t was[0x2C];
        Guard([&] {
            int guard = 0;
            for (uint8_t* e = *(uint8_t**)0x579188; e && ++guard < 20000; e = *(uint8_t**)(e + 0x60)) {
                if (*(const short*)(e + 0x78) != 0x4B) continue;
                const uint32_t* f = (const uint32_t*)(e + 0x228);
                if (memcmp(was, f, sizeof was)) {
                    memcpy(was, f, sizeof was);
                    Hex("turntable +228..+2D8", e + 0x228, 0x34);
                    Hex("  states +124..", e + 0x124, 0x24);
                }
            }
        });
    }
    if (!now) return;
    Guard([&] {
        int guard = 0;
        for (uint8_t* e = *(uint8_t**)0x579188; e && ++guard < 20000; e = *(uint8_t**)(e + 0x60)) {
            if (*(const short*)(e + 0x78) != 0x4B) continue;
            const uint32_t t = (uint32_t)(uintptr_t)e;
            ProbeEntity("turntable", t);
            Hex("  turntable +C0..+300", e + 0xC0, 0x240);
            for (int i = 0; i < 18; ++i) {
                char w[32];
                sprintf_s(w, i < 9 ? "figure %d" : "ring %d", i % 9);
                ProbeEntity(w, *(const uint32_t*)(e + 0x148 + i * 4));
            }
        }
    });
}

void EowynProbeInstall()
{
    g_probe = IniInt("Diag", "CharSelProbe", 0) != 0;
    if (g_probe) Log("probe: the characters made in the menu and the character select's turntable written to the log ([Diag] CharSelProbe=1)");
}
