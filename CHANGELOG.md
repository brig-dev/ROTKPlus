# Changelog

## 1.5.3

- The costumes use everything a level has: ladders, wheels and switches, the spears lying around, the finishing blow on
  a fallen enemy. King Elessar, Sam and Frodo of Mordor, Eowyn and Dernhelm slid along in their last pose there, or did
  not strike (reported by a player, with a precise list of who could and who could not). Those moves are in each level's
  file, bound to the skeleton of the game's own hero, and these looks had a skeleton with another key. King Elessar and
  the two of Mordor are now made on the heroes' usual skeletons, and a level's moves are also given to the skeletons that
  must keep a key of their own.
- The same for two players with one hero in different looks (Aragorn and King Elessar, Faramir and Eowyn): the second
  one's skeleton has a key of its own, so it lacked those moves too.
- Faramir as a soldier of Gondor no longer holds his sword in place of the arrow when he shoots: that model has a sword
  drawn into its body, and it is taken out where Faramir's own sword, bow and arrow are put in.
- Sam of Mordor has all of Sam's arms in the levels (sword, Sting, dagger, pan), Frodo of Mordor his Sting and dagger.
- The sword of Faramir's other looks and of Eowyn had lost one of its textures.
- The log says at the start of every level how many moves each hero's skeleton has.
- The looks' files in `ROTKPlus_eowyn` are made again at the first start (a few seconds, once).

## 1.5.2

- No more crash when a level is full of characters (seen by a player in the Escape from Osgiliath with enemies and
  allies x7). The game has 576 collision boxes, one for every body that can be touched; with all of them taken, the next
  character's first move read from a box that was not there. A body without a box is now allowed for, and when fewer than
  64 boxes are left the extra characters wait for room: never fewer at once than in the game itself. The log says how
  few boxes were left at the end of a level.
- An unplugged controller of player 3 or 4 is given back to the system (as in Athelas 1.9.4).
- From Athelas 1.9.1 and 1.9.2, in the launcher: another mod's `d3d8.dll` or `dinput8.dll` is never lost when ROTK Fix is
  put in or taken out, and if a file can't be copied (the game still running) the folder stays as it was; an update that
  changes only the mod reaches the game's folder too; on Wine and Proton only the DLL settings the launcher made itself
  are undone; the newest Vulkan on offer is asked for (Macs with MoltenVK).
- The launcher's ROTK Fix takes these fixes from Athelas 1.9.0 (Shagg88/Athelas): the menus without stutter, the
  subtitle outline as before, the last film frame of the credits fading out full screen, the Perfect Mode ring's glow
  on the ring with a wide screen, no quitting when the Video options ask for 16-bit colour, the game's sound silent
  while it is minimized (instead of a short loop of music), and a few safety fixes in the graphics.
- Behind other windows (Alt-Tab) the game no longer stops with a white window and a loop of music: it goes on, and
  stops only while minimized (`[Window] PauseInBackground = 1` stops it there as before, without the loop);
  `[Window] MuteInBackground = 1` keeps it silent there. The launcher's two options now work.
- The launcher no longer shows *Special looks* (`[General] SpecialSkins`): Aragorn in armour and Frodo and Sam of
  Mount Doom are among the costumes each player chooses on the character select. The key still works in
  `ROTKPlus.ini`, off by default.
- Co-op with three or four players: at the Palantir of Sauron and of Saruman the camera could stay down on the ground,
  among the characters, from a change of wave until the end of the level. The level changes camera only when the two
  points it frames fit the new one, and keeps the camera at its last good place when they do not fit: with the whole
  group framed, a player far from the others (one who fell and got up elsewhere) could block both for good. Now a change
  that does not come within 1.5 s, and the frame check, use players 1 and 2 as in the game with two (`[Coop]
  CameraSwitchFix`, on by default).
- The Multiplayer page in three columns: the modes on the left (each with a line under its name), the rules of the
  chosen mode only in the middle (each on two lines), who plays on the right with the side each one is on (Sun or
  Moon, Sauron or the Fellowship); one line about the mode under them. With a fourth mode the page of two boxes had
  grown crowded.
- **Sauron against all**, a new Versus mode on the Multiplayer page, with 3 or 4 players: player 1 alone against the
  others. On the character select he must take Sauron or one of his (the Witch-king, the Mouth of Sauron, a
  Ringwraith; with The Two Towers' disc, otherwise any hero). He has the lives times the number of his
  opponents (6 against three with 2 lives) and his blows on them hurt half again as much (`[PvP] LoneDamage`, 150%,
  through ROTK Fix's filter of the hits). The game opens with "Alex (Sauron) against everybody!" and the Fellowship's
  names; the Fellowship's players don't hit each other. Last one standing,
  timed games and tournaments as in the other modes.
- **Nightmare**, a harder campaign: a row on the Multiplayer page and on *Who is playing?* with Off, Brutal and
  Infernal (`[Coop] Nightmare`, `SingleNightmare`; never in a Versus game). Their blows on the heroes
  always do 200% (through ROTK Fix's filter of the hits; with a ROTK Fix without it the harder blows are left out); the
  degrees differ by the enemies' eagerness: they wait 12 or 5% of the game's time between two attacks, those within
  24 or 32 units of a player leave the allies and go for the nearest player, they engage from 130 or 160% of their
  distance, and each player has room for more attackers at once (the game lets only a few enemies take a player as
  their target: the others circle around; at Infernal up to the six it can hold). Two red marks and a line of help show the degree chosen.
  `[General] EnemyWait` and `EnemyAggro` set the first two by hand, for tests.
- **Sauron**, an eleventh hero (with `[General] TwoTowersDisc`): his figure of the Last Alliance, from the prologue of
  The Two Towers, with his mace. He stands right of Gandalf on the character select (a turntable of eleven places),
  plays with Gandalf's moves and has records of his own. His other looks come from this game: the Witch-king (Pelennor
  Fields), the Mouth of Sauron and a Ringwraith (the Black Gate).
- More looks from The Two Towers (with the disc): **Saruman** (on Gandalf), **Isildur** (on Aragorn), **Elrond** (on
  Legolas) and **Boromir** (on Faramir), made on the player's PC from that game's models: re-posed, scaled and bound
  to the hero's bones, with legs from a model of this game where theirs did not follow the hero (Isildur in a soldier
  of Gondor's greaves, Elrond in Legolas'), coloured as their armour. Nothing of either game is in ROTKPlus. The
  American disc and the European one (English, French, German, Spanish, Italian, Dutch: its levels compressed, in a
  folder for each language, the same models under other keys) give the same looks; the full disc image (with its
  video partition) is read as well as the game's partition alone.
  Each start the mod writes `ROTKPlus_eowyn\TwoTowersDisc.txt` (the disc, the result, the looks made or missing): the
  launcher shows under the disc's path whether it was imported (a green tick), only in part (what is missing), not
  recognised, or not yet (at the game's next start). Without the disc the game plays as before, without Sauron's place
  and the five looks, and **Sauron against all** stays dimmed on the Multiplayer page ("needs The Two Towers' disc").
- **Characters together**: each player takes a place and a look on the character select, so two looks of the same
  hero can play in one game (Legolas and Elrond, Aragorn and Isildur, Faramir and Éowyn); each has his own HUD face,
  and after the level the score and the shop show the name and the picture of the player whose turn it is. The third
  and fourth players may take a hero's other character too.
- Heroes past the ninth (Éowyn with `Eowyn=2`, Sauron) have records of their own in each profile
  (`ROTKPlus_heroes.sav`, next to the game's saves, which stay untouched).
- Éowyn's voice: short sounds of the player's own in `ROTKPlus_voices` next to `rotk.exe` (16-bit WAV:
  `eowyn_urlo.wav`, `eowyn_attacco.wav`, `eowyn_breve.wav`) played on her combos, fierce attacks and blows taken, at
  `[General] EowynVoice` percent (0 by default: none, as in the game). ROTKPlus ships no sound.
- The character select's labels (Player N, the hero and his look) are drawn by ROTKPlus: the right player's number
  with three and four players, no labels over each other.
- Log: when the game stops drawing (its window inactive or the Direct3D device lost) and when it draws again; the
  crash report also catches a call through a null pointer. For tests, `[Debug] OpenLevels` and `MapPlace` start any
  level of the map, `AutoFight` lets the players fight on their own (see TESTING).
- **Eowyn** (`[General] Eowyn=1`, also in the launcher's Gameplay tab): chosen in Faramir's place on the character
  select, she plays with his moves, sword and bow, his level and his upgrades (she shares his saves). Her mesh,
  skeleton and textures come from the player's own Pelennor Fields, where she is the hero of the scenes: at the first
  start ROTKPlus makes from the game's files Faramir's hero files with her in them, her figure on the character select
  and her face on the HUD, in `ROTKPlus_eowyn` next to `rotk.exe`; nothing of the game is in ROTKPlus. The way of
  Shagg's Xbox port of Athelas (MIT), brought to the PC's files.
  `Eowyn=2` makes her a tenth hero instead: Faramir stays, and she stands on the character select in turn with him
  (right from Faramir brings her, left from her brings him back; turning towards his place from Aragorn's side brings
  her, from Merry's side him). Chosen, she plays in Faramir's place (his saves, level and upgrades) with her hero
  file, her face and her name; chosen Faramir, the level is the game's. She can be chosen where Faramir can, in
  co-op too. After the level the score and the shop show her name and, in the shop, her figure (the picture behind is
  still Faramir's: the game has no picture of her). Her face on the HUD is made again from her blond hair (Shagg's
  Xbox layout took the PC texture's red-brown hair round the face).
- Éowyn as a tenth hero has a place of her own on the character select, between Faramir and Aragorn (ten places
  around the turntable), without her helm by default; her statistics are her own (not Faramir's), in the mod's pages
  and in the launcher. Her HUD face can be made from a picture of the player's: `ROTKPlus_eowyn_portrait.png` next to
  `rotk.exe` (laid out as the game's 64x64 portraits); the picture also becomes ROTK Fix's high-resolution
  replacement of her face and her icon in the statistics. ROTKPlus ships no picture.
- `[General] Costumes=1` (by default): on the character select, up and down on Aragorn, Sam, Frodo and Éowyn show
  their other looks (Aragorn in armour, Sam and Frodo as at Mount Doom, Merry in the armour of Rohan, Faramir as a
  soldier of Gondor, Éowyn with her helm or as a soldier of Rohan); chosen so, the hero plays the level with it (the
  game's Char_ArC, Char_SaC, Char_FrD, or hero files ROTKPlus makes from the player's own game).
- `[General] TwoTowersDisc` (the player's own The Two Towers Xbox disc image, or its files): looks made from that
  game's characters, starting with Gandalf the Grey for Gandalf. Its models are turned into this game's (its arms
  raised level, scaled, bound to the hero's bones) on the player's PC; nothing of either game is in ROTKPlus. Thanks
  to The Two Towers Recompiled (MIT), whose Extra Heroes found where the characters are.
- `[General] SpecialSkins=1`: Aragorn in armour (his look at the Black Gate), Frodo and Sam as at Mount Doom, in
  every level; also in the launcher's Gameplay tab.
- `[General] MaxLevel` (20 to 99, 20 by default as in the game): the heroes' highest level. Past 20 each level needs
  15,000 more experience, the game's own rule; for now a level past 20 gives only the number and the level-up effect.
- `[Diag] EnemyAI=1` (for testing): the enemies around each player in the log every 2 s, to study why many of them
  stand and wait.
- Launcher, with a controller: the question "Update ROTKPlus?" can be answered (Update and Not now were left out of the
  controller's navigation, so neither button could be pressed; the cursor now starts on Update).
- Launcher: the news of a newer version sits on the line of the settings' summary, in short when it doesn't fit; with a
  controller's buttons shown too, their line went below the card at the bottom of the settings.
- Launcher: a Steam Controller under Steam Input is named "Steam Controller" (Steam gave it as
  "#SettingsController_SteamController"); "Update to 1.5.x" and the news of a newer version are translated.

## 1.5.1

- **A new logo**: ROTK, a star of four gems (one for each player's colour) and PLUS, on the launcher's front page; the
  star alone in the pages' header and as the launcher's icon; the pictures for Steam's library made again with it.
- Launcher: clicking quickly through the settings tabs no longer holds the window for 10-15 s (the look at the PC's
  graphics card now runs on a thread of its own), and opening About no longer holds it for about 3 s (ROTK Fix's
  version in the DLLs is read on a thread of its own). A frame slower than 0.7 s is written to ROTKPlus-Launcher.log,
  beside the launcher, with the page it was on.
- Co-op with 3 or 4 players: no crash when two heroes reach the same spear in the same frame (a slip in the game's own
  code, which gave the spear back and then read it again; seen at the Courtyard of Minas Tirith with four players on
  one controller).
- Last game: the level's name as on the statistics page. Pelennor Fields and the two Palantir showed "pel02 ITA" or
  "pal01 ITA" (the game has no text of its own for them).
- Co-op camera: a group wider than 30 units is written to the log with every point framed, to find why the camera
  can get lost in the Palantir of Sauron with four players.

## 1.5.0

- **The ROTKPlus launcher**: a launcher of its own for The Return of the King PC, made from Shagg's Athelas and ROTK
  Fix (MIT). The Fellowship with each player's statistics, deeds and a card to share as a picture, the screenshots
  (by day, copy, use as background), the History of every version, a controller and the buttons for each of the four
  players, and every page usable with a controller, its buttons drawn as on it (Xbox, PlayStation, Nintendo). A guided
  first start (language, game, players), a slowly moving background with embers (Animations, to turn off), ten
  languages, and pictures for Steam's library when ROTKPlus is added there as a non-Steam game.
- Campaign: **more enemies**, chosen on the Multiplayer page (as in the game, x1.5, x2, x3, x5 or x7, with a line of Gimli's at x7; the recommended one follows
  the players: x1.5 with three, x2 with four), and **more allies**, as many as the enemies or a factor of their own. The
  same two choices for a Single game on Who is playing?, kept apart (as in the game unless chosen). At the Top of the
  Wall the level is lost when too many orcs are on the wall: a high factor gets there soon. The levels' spawners let out more of the common enemies (soldiers, shields and archers), and the level
  scripts count them as their own, so the waves end as before; captains, trolls, mumakil, spiders and bosses stay as
  they are. At most 16 alive at once from one spawner (`MoreEnemiesMaxAlive`). Every spawner is written in the log.
- Co-op with 3 or 4 players: whoever keeps running in place for 1.5 s (stuck against a wall or a step) is brought
  next to the nearest teammate (`[Coop] Unstick`), as was already done for whoever is stuck outside the camera frame.
  Only a player trying to move is brought back, never during the level's scenes, and one the level keeps putting back
  (at a ballista) is left alone: at Pelennor Fields a player at a ballista was taken away from it again and again and
  the level stopped going on. Two players stuck together are brought to the group, not one next to the other.
- Co-op with 3 or 4 players: when a level moves players 1 and 2 to another place, the third and fourth come along.
- Co-op with 3 or 4 players: the third or fourth player left far from players 1 and 2 (15 units for 4 s) is brought
  next to the nearer of the two, and both can **press Back** (View, Create) to come back next to player 1 or 2 at any
  time (Start stays the pause). With the keyboard-simulated pads: N for player 3, Numpad 9 for player 4.
- Co-op with 3 or 4 players: during the level's scenes (the controls locked) the camera frames players 1 and 2 only,
  as the scripts expect: at Pelennor Fields, when the oliphants come, the level walks them up the hill and waits.
- More enemies and allies: a spawner that lets out one character only (the story's Dernhelm at Pelennor Fields, a
  captain) is never multiplied: doubled, Dernhelm and Eowyn's scene went wrong.
- Many enemies on screen no longer make the HUD, the kill texts and the enemies themselves flicker or vanish: the
  renderer's queue has room for 8192 items instead of 1024 (`[Coop] MoreDraws`).
- Co-op with 3 or 4 players: the extra players no longer take the numbers of the level's own objects for the game's
  messages (at Pelennor Fields, the Paths of the Dead and the Black Gate they took 3 and 4, so the scripts' messages to
  those objects reached them).
- Many more characters (four players, more enemies and allies) no longer crash the game at 0x4795F7: its 1024 nodes
  for the collision queries are topped up from a reserve of 3072 when they run out.
- The third and fourth player's buttons can be set like the first two's: `[GamepadButtons3]` and `[GamepadButtons4]`
  in `ROTKFix.ini`, the same keys as ROTK Fix's `[GamepadButtons]` (the ROTKPlus launcher writes them on its Controls tab).
  Without them, the original layout as before.
- For testing: `[Debug] SimPads=2`, players 2-4 follow player 1's keyboard and mouse in the levels; `SimPads=3`, player
  1's controller drives all four (videos of a four-player game made by one person).

## 1.4.2

- Versus: **a parry no longer stops everything**. Between players a fierce attack (Triangle), the last move of a combo
  (Orc Slayer's glowing blow, not the X before it) and a fully drawn shot land through a parry; speed attacks, plain
  arrows and spears are parried as before. `[PvP] HeavyUnblockable=0` gives back the game's parry.

## 1.4.1

- Co-op and versus: **Aragorn as third or fourth player at the Black Gate** stayed still in the rest pose (arms open,
  once in mid-air) after the opening scene with the Mouth of Sauron. The extra players always got the hero's plain
  package (`char_ara`), while the game gives Aragorn at the Black Gate his own one (`Char_ArC`, another model), and
  Sam and Frodo at the Crack of Doom theirs (`Char_SaC`, `Char_FrD`). Now the extra players get the same package as
  players 1 and 2; the same rule finds the ally's package (`Foll_ArC`...) when a full list has to drop one.

## 1.4.0

Versus grows up: one Multiplayer page, teams of the Sun and the Moon, heroes only, timed games and tournaments, the
Last game over the map; new fight statistics. It also brings 1.3.0, the Athelas mod build, which shipped inside
Athelas 1.8.1 and was never released here on its own.

- Versus: **knock-downs on the screen**. One message per event at the bottom of the screen, above the HUD boxes, for
  three seconds ("Alex downs Robin", "Alex knocks out Robin" on the last life, "Robin falls" or "Robin is out" when
  nobody did it). Every player's lives left, or the points of a timed game, are in their own HUD box in place of the
  kills, with the heroes only; with the enemies after them, "17 kills, 2 lives" in the game's language. Between the two top boxes: the clock of a timed game, the two
  teams' totals around it in their colours ("3  1:58  0", or "3 - 2" lives left) and the round of a tournament. (The
  first version had a line of lives and the messages under the top boxes: they covered the names above the heads.)
- Versus: the boxes of players down. An eliminated player's box is replaced by "out"; the third and fourth player's
  boxes disappear during the respawn like player 2's, leaving the countdown (they showed player 1's or 2's
  experience). The level's own extras are hidden: the co-op's shared lives (icon and number) and the allies' HUD at the
  top right (a portrait in a ring with the ally's life, the Courtyard's "47/200"), which sat on the third player's box.
- Versus: the banner in the middle is measured and centred (it began at a fixed point and long ones went out on the
  right); a team's Cup is "The Team of the Sun wins the Cup!" where the language wants an article (`TeamCupWinner`).
  The Cup is drawn with an outline, light and shade.
- Versus, timed games: a player gets up after 5 seconds instead of 10 (`[PvP] TimedRespawn`); the countdown goes down
  two a second. The log notes when the HUD is missing during a timed round (the clock stands still then).
- Versus: after the winner's banner the map comes with the **Last game** over it (who won, each player's knock-downs
  and falls); confirm or back closes it and the arena is chosen as usual (`[PvP] LastGame=0`: just the map).
- Versus, timed games: **sudden death**. A round tied at the top when the time is up goes on, the clock at 0:00, until
  a knock-down puts one side ahead (two minutes at most, then a draw; `[PvP] SuddenDeath=0`: a draw at once).
- Statistics, Comparison's Versus tab: **who downed whom**, a row for each player shown ("Downed Alex") with how many
  times each of the others did it; renaming, merging or deleting a name carries it along.
- Versus with the heroes only at the Black Gate: its boss still comes for the opening scene (Frodo's mithril and its
  lines; without it only the voice and the flying mithril were left) and goes away when the fight begins, before it
  can strike (`[PvP] BossScene=0`: no boss at all). The boss's ring at the top right and the level's enemy bar are
  hidden with the heroes only.
- Versus: after the game straight to the map, without the game's score, co-op statistics, shop and save screens (ten
  of them with four players; `[PvP] SkipScoreScreens=0` keeps them).
- Statistics, Fights tab: **speed attacks** and **fierce attacks that hit** an opponent (an enemy, or another player in a
  Versus game; one per swing, and not when a shield stops it), **shields broken** (by any attack: fierce, special, the
  last blow of a combo) and **kicks** (the physical attack), landed / thrown.
- The Last game of a Versus game: how it ended ("The Team of the Sun wins the Cup! (2 - 0)"), what kind of game it was,
  the winners marked in gold, each player's team and, in a tournament, rounds won; "Most knock-downs" in place of
  "Most kills".
- The player's profile: a band with Versus games won of played, Cups and opponents knocked down.
- The pages' shoulder buttons (another player in the statistics, the other box of the Multiplayer page) are read from
  every controller: on SteamOS they did nothing in the menus.
- `[Diag] AudioLog`: its 3000 lines are counted again for every level.
- Versus: **tournaments** at the best of 3 or 5 rounds. A round won is a point; between two rounds the eliminated
  players get up and those standing get their full life back; the first to win more than half takes the **Cup** (a
  banner with a gold cup). A drawn round counts for nobody.
- Versus: **timed** games (2, 3 or 5 minutes): no lives, every knock-down of an opponent is a point, the most points
  win (by player, or by team). The clock runs only while the HUD is on the screen.
- Statistics, Versus tab: opponents eliminated, rounds played and won (in tournaments: a single
  game is not counted as a round), tournaments played, cups won, team games and timed games won, the most knock-downs
  in a timed game.
- **Multiplayer**: one main menu entry in place of Co-op and Versus. Its page chooses, on the left, the mode (campaign,
  everybody against everybody, teams), the players, the enemies, the lives and the teams, and on the right who plays;
  Start goes on to the map. Up/down stay in one box and go on to Start and Back, the shoulder buttons (or Tab, Page Up,
  Page Down) go to the other box, confirm starts from any row. Fellowship moves to the entry Versus leaves free, so the
  English edition keeps its Play Trailer entry. `[Players] MultiplayerPage=0` gives back the two entries.
- 2 vs 2: the teams are the Sun's (gold) and the Moon's (silver-blue), also in the banners (`TeamSun`, `TeamMoon` in
  `ROTKPlus.lang.ini`).
- The menu's glint (the star on the selected entry) is hidden while a page of the mod is open (it stayed over the
  page where the menu's entry was) and comes back on the menu when the page closes.
- The pages' help line: each key in a dark box with a gold edge, then what it does; up/down and left/right as arrows;
  confirm and back are no longer listed.
- The pages' labels, headings and help lines are really dimmer than the entries, as they were meant to be (the
  colour of the menu's label is above the font's own, so the dimming never showed).
- The banners in the middle of the screen (teams, winner) wait for the HUD: the teams' banner used to run out during the
  level's opening cutscene.
- Versus: **2 vs 2** (players 1 and 2 against 3 and 4, `[PvP] Team1` for other pairs): teammates cannot hit each other
  with any attack, the teams are shown at the start, the last team standing wins (both players get the win in the
  statistics).
- Versus: **heroes only**. The characters of the enemy side are not created, neither those placed in the level nor
  those of its spawners; the allies are. Chosen on the Versus entry like the number of players
  (`[PvP] Enemies`).
- Versus: the map offers only three arenas, the Southern Gate, the Courtyard of Minas Tirith and the Black Gate, open
  even if not unlocked yet; the cursor jumps from one to the next (`[PvP] ArenasOnly=0` for every level).
- Versus, experimental: a sound of the level when a player hits another one and a music at the start
  (`[PvP] Cheer_<level>`, `Music_<level>`: audio commands taken from the log, several joined by '+'). The Black Gate has
  its crowd built in: the soldiers around the arena cheer as they do when Aragorn hits its boss. `[Diag] AudioLog=1` now also writes the
  sounds the level scripts play, to find them.

## 1.3.0 (the Athelas mod build, in Athelas 1.8.1)

- ROTKPlus can also be a mod of Athelas: `build.sh` builds `ROTKPlus.dll` with mingw-w64 g++ for `ROTKFix\mods`
  (turned on in the launcher's Mods tab, started by ROTK Fix), from the same sources as `DivxMediaLib.dll`, which is
  still built with MSVC. Settings, statistics and logs stay in the game folder. With both installed only one changes
  the game, and the log says which.
- The log says how ROTKPlus was started (`started as the ...`) and whether `ROTKFix\mods\ROTKPlus.dll` is there.
- README: the game loads `DivxMediaLib.dll` as soon as it starts, not at the first movie (ROTK Fix's
  `SkipOpeningLogos` does not matter for it).

## 1.2.1

- Fixed: on the Fellowship pages Enter sometimes did nothing, or acted on the place under the mouse pointer instead of
  the selected entry. A left mouse button that Windows still reported as held (it can happen after Alt+Tab) made every
  confirm look like a click. Now a click is a press of the button a moment ago, not a button that is only down, and a
  confirm with Enter or Space held is always the keyboard's. The same check is used in the game's own menus, where a
  held button could drop the first player's confirm.
- Known issue: on some setups the game does not turn a left click into a confirm on the Fellowship pages and on the
  Fellowship and Versus entries of the main menu, so the left click does nothing there. Enter and the controllers
  always work; the pointer still selects and the right click still goes back.

## 1.2.0

### Fellowship: names and statistics

A new entry in the main menu, **Fellowship** ("Compagnia" in Italian). `[Players]` in `ROTKPlus.ini`; `Enabled=0`
turns it off.

- **Names.** Each player can have a name, typed with the keyboard or with on-screen letters for controllers. The names
  appear above the players' heads in place of g1-g4 (`HeadNames`), optionally above the HUD boxes (`HudNames=1`), in the
  hero selection ("Player 1 - Alex, select your character") and in the Versus winner banner. The third and fourth
  player's controllers remember the name of their player. Names are compared without regard to capitals.
- **Who is playing?** Confirming Single, Co-op or Versus first shows one row per player with the last line-up used for
  that number of players: left/right changes the name (each controller its own row), Guest plays without statistics,
  "New name..." opens the editor, Start goes on to the hero selection. `[Players] AskWhoPlays=0` keeps the names of the
  Fellowship page instead.
- **The Fellowship page**: the four places (with the favourite hero's portrait and the name between two arrows),
  Comparison, Player profiles, Records, Last game, Manage names; on the right a preview of what the selected entry
  holds; a help line at the bottom.
- **Comparison**: four players side by side in six tabs (Games, Levels, Fights, Enemies, Bosses and combos, Versus).
  Left/right change the tab, the shoulder buttons or Page Up / Page Down the players, up/down scroll the Enemies tab,
  confirm opens the player's profile.
- **Player profile**: the favourite hero, the time played, the main numbers, the nine heroes, the peoples of enemies
  with their captains, the bosses beaten and the levels completed; confirm opens the table of the player's heroes.
- **What is counted**, per name across sessions (`ROTKPlus_players.ini` in the game folder): levels played, won and
  completed (each level by name), time, kills (of which at range, with spears, killing moves, playing alone), assists,
  deaths, kills by rating, experience, favourite hero; kills by kind of enemy (orcs, Uruks, Uruk-hai, berserkers, the
  Dead, Easterlings, spiders, trolls, mumakil, Nazgul, with soldiers, shields, archers and captains apart), the bosses
  (Gollum, Shelob, Gorbag, the King of the Dead, the Mouth of Sauron), combos by name and enemies in one blow; blows and
  arrows parried, ladders pushed down, enemies set on fire, health, arrows and experience picked
  up; Versus games, wins, opponents knocked down and own falls; and the same per hero. Players without a name are
  guests (nothing saved); "Retry" after a defeat is still the same level.
- **Records** in three groups (in a level: kills, Perfect, assists; overall: kills, levels won; Versus: fastest win,
  wins), each with its holders, and who holds the most. **Last game**: the level, how it ended and a row per player
  (hero, kills, assists, deaths), the most kills in gold, the fellowship's total (a short summary also at the top of
  the score screen with `ScoreSummary=1`). **Manage names**: add a name, rename, merge two names, delete (merging and deleting ask
  first; renaming onto another player's name asks as a merge).
- **Portraits** in front of the heroes and the kinds of enemy: ROTKPlus ships no pictures of the game; it makes them on
  your computer from the game's own HUD portraits the first time the game shows them (`ROTKPlus_icons` in the game
  folder, `[Players] CaptureIcons`). The game has no portrait for Shelob, Gorbag and the mumakil: their rows show the
  name only (you can add your own picture, see the README).
- **Mouse**: the game's pointer selects an entry, a left click uses it, a right click goes back; the arrows can be
  clicked; the editor's letters too.
- All the texts in English, Italian, French, German and Spanish (the last three to be checked by native speakers), hero
  names and levels in the game's own words.
- A dated copy of `ROTKPlus_players.ini` in `ROTKPlus_logs` at every start, when it changed (the newest 10 are kept,
  `[Log] StatsBackups`). `ROTKPlus_add.ini` in the game folder, if present, adds its values to the statistics once
  (to correct them by hand) and is then renamed `.done`.

### Other changes

- **Fixed: silent music and sounds with 4 players.** The game keeps the sound banks of a level in tables of 7 places,
  and every hero brings one. With the extra heroes the next bank overwrote the setting that mutes groups of sounds, so
  the music, the voices or the effects (a different set each time) were silent until a cutscene or a big fight reset
  it. The tables now have 32 places (`[Coop] SoundBanks=1`, the default).
- **Faster texts.** The game draws a text one letter at a time, with a lock of the vertex buffer and a draw call for
  every letter; under DXVK the mod's pages fell to 40-55 fps. ROTKPlus now draws each of its texts in one go: 60 fps.
  `[General] FastText=2` does it for the game's own texts too (untested), `0` turns it off.
- The game's menus with the mouse: the pointer selects the main menu's entry under it again, and one click no longer
  does two things. A confirm in the first 150 ms of a new screen is dropped, as the game's own 50 ms pause (removed by
  ROTK Fix) did: leaving Credits no longer chose Single.
- The main menu's demo no longer starts while a ROTKPlus page is being used.
- Logs: `[Log] Detail` is now `0` by default; `1` adds a detailed trace of every level (for reporting problems with the
  statistics). When the game closes, a copy of `ROTKFix.log` (which ROTK Fix overwrites at every start) is put next to
  the session's log (`[Log] CopyRotkFixLog`). Audio diagnostics for testing (`[Diag] AudioLog=1`, off by default). The
  crash log no longer writes, without limit, the access violations that ROTKPlus handles itself. The players' deaths
  are noted even with the Versus mode switched off.
- `tools/check_log.py` knows ROTK Fix up to 1.8.0, the sound banks and the names-and-statistics lines, and `--redact`
  also removes the user name from Linux paths (Proton: `Z:\home\<name>`, `/home/<name>`).
- Test mode without controllers (`SimPads`): Enter, Space, Escape, Backspace and W A S D work for player 2's turns in
  the menus too. `[Debug] StatsTest=1` adds three made-up players with huge numbers to check the pages' layout.
- `TESTING.md`: how to get and run `check_log.py` without the source code; the new pages in the test round.

Upgrading from 1.1.0: replace `DivxMediaLib.dll` in the game folder with the new one (keep `DivxMediaLib_orig.dll`).
Your `ROTKPlus.ini` keeps working; the new keys are optional (see `config/ROTKPlus.ini.example`). The detailed log is
now off by default: add `Detail=1` under `[Log]` if you want it.

## 1.1.0

- **A log for every session.** Each start of the game writes a new log, `ROTKPlus_logs\ROTKPlus_<date>_<time>.log` in
  the game folder, and never deletes or overwrites the earlier ones, so the log of a session that went wrong is still
  there after restarting the game. `ROTKPlus.log` is a copy of the latest session. The log starts with the system
  (Windows, or Wine / Proton) and the sizes of the ROTK Fix files, and ends with a `session end` line (if it is missing,
  the game crashed or was closed abruptly).
- **More detail in the log** (`[Log] Detail=1`, the default): a snapshot of the players every minute in a level, and the
  game's per-hero statistics at the start and at the end of each level. `[Log] Keep` limits how many session logs are
  kept (0, the default, keeps all of them). See `config/ROTKPlus.ini.example`.
- **Fix:** a third or fourth player could start a level with the *Perfect* kills of an earlier level (the other ratings
  were already cleared).
- `tools/check_log.py` reads the newest session log from the game folder, and no longer reports as missing the parts
  that are switched off in `ROTKPlus.ini`.
- `docs/ENGINE_NOTES.md`: the per-hero statistics record.

Upgrading from 1.0.0: replace `DivxMediaLib.dll` in the game folder with the new one (keep `DivxMediaLib_orig.dll`).
Your `ROTKPlus.ini` keeps working; add a `[Log]` section only if you want to change the defaults.

## 1.0.0

First release: co-op with 3 and 4 players, Versus mode for 2 to 4 players, texts in the game's language.
