PalmWars
========

An old game I wrote for Palm OS, based on MabWar for the BBC Micro.

Palmwars2
---------

Installs **next to** the original: database `Palmwars2`, creator `RML2`
(own saved game / preferences), titles "Palmwars 2", version 2.7.

* **26 sectors**: original A–N unchanged (bytes copied verbatim from
  `Rsc/maps/original_sectors.bin`) + 12 new ones O–Z: Ring, Twin Galaxies,
  Grid, Spiral, Hub, Archipelago, River, Honeycomb, Duel, Fortress, Diamond,
  Constellation. Source `Rsc/maps/new_sectors.txt` (original mapdata format)
  is generated and validated by `tools/mapgen.py` (symmetric links, connected,
  stars ≥ 4 apart, no crossing links, no link over a star);
  `tools/mapbuild.py [--preview maps.png]` writes `Rsc/palmwarsmaps.bin`.
* **Start screen**: Players 1–4, **Palm: Off / Level 1–5**, **Armies 1–9**
  (start armies of players 1–4, default 5; the Palm always starts with 9), and for each
  player a name plus **Human / CPU level 1–5** - any mix of people and
  computers, even an all-computer demo game. Computer players move on
  nilEvents (UI stays responsive), taps are ignored during their moves.
* **Sector screen**: big preview, "Sector C", map name, "3/26", star count,
  thumbnails of the previous/next sector (tap them, the arrows, the scroll
  buttons or the 5-way left/right), Back / Begin.
* **Palm / CPU levels 1–5**:
  1. the original Mabs logic, unchanged
  2. greedy, avoids leaving stars the enemy can take, makes the odd slip
  3. no slips, values attack chances, moves idle armies to the front
  4. plans both moves of the turn together
  5. as 4, and simulates every enemy's reply before deciding

  Palm levels 2–5 obey the same move rules as a human, and never start within
  two jumps of a player (no first-turn kills). AI code: `Src/PalmwarsAI.c`
  (no PalmOS calls). It uses the exact odds of the game's combat routine
  (`tools/combat_tables.py` → `Src/PalmwarsAITables.h`). Fun fact: the
  bigger force always wins, a tie is a coin toss, and only the survivors are
  random.
* Fixes (original bugs): the game hung if the Palm knocked a player out in
  its very first turn (the dead player got the turn), or won in turn 1
  (state was reset to "turn" after the Palm's turn); the game-over message
  is no longer overwritten when the Palm wins during its own turn.
* **Themes**: Options > Dark theme / Light theme (remembered; default dark
  on colour, light on greyscale). Greyscale palette rebuilt from real shades
  (the original fixed indices made the Palm almost the background colour on
  a Visor); every star has a ring, players 3/4 a thick one, so 4-shade
  screens still tell all sides apart. Preview: `docs/themes.png`
  (rendered by `test/render.c` from the real drawing code).
* Every sector is centred when drawn (sector C and others did not use the
  full 1..37 grid and sat off-centre).
* Palm's turn shows "Palm reinforces" and "Palm move 1/2", "2/2".

Ready-made PRC: `release/Palmwars2.prc` (PalmOS 3.5+, HotSync it like any app).

Build: `./build.sh` (prc-tools-remix container; set `PALM_BUILD_HOST` to build
on a remote Linux box). Stock 64-bit PilRC 3.2 misreads BMP headers - the
Makefile uses `tools/pilrc-3.2-fixed` if present, else `pilrc`.
Flow test of the real `Src/Palmwars.c` (stubbed PalmOS, pen taps +
nilEvents, asserts nobody gets more than two moves per turn):
`cd test && cc -w -Istub -I../Src -I../Rsc -o flowtest flowtest.c && CPU=0,3,5,0 ./flowtest 3 5 4`.
AI self-play test: `make -C test selfplay && test/selfplay 15 2 4`
(games per map, number of bot humans, bot level). Human win rate vs Palm
level 1→5 with 2 level-4 bots on all 26 maps: 62% → 52% → 35% → 25% → 22%.
