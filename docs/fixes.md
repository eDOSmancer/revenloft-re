# Fixes of original defects (phase 6)

The fixes of entries of the defect register (docs/refactor/original-bugs.md), each behind its own switch `FIX_<id>` of
include/fixes.h, off by default (docs/REFACTOR.md 6.7, "Status: 6.A"; the mechanism: tools/fixes.py).  The default
build is the original's behaviour; `make FIX=<id>,...` (or `FIX=all`) builds with the named fixes on - DOS (Watcom,
`OW2=1`), the host build (`HOST=1`) and the SDL program (`SDL=1`) - and `make test FIX=...` / `make test HOST=1 FIX=...`
/ `make sdl-test FIX=...` test it.  Per switch: what the original does, the evidence, what the fix does, and which tests
change: its own test (tests/fixes.txt, expected values written by hand in tests/expected-fix/) and the tests of the
manifest that pin the original behaviour and therefore differ with the switch on (tests/fix-expect.txt).

None of these fixes changes the layout of a save or level file, the frame rate or the game's rules beyond the defect
itself - but FIX_B1124 (the world's rate on a machine slower than the original's frame rate) and FIX_B1125 (the
monsters stand still during the rules' redraws: a balance decision); which of them a release turns on is the owner's
decision.

**The release set** (the owner's decisions of 2026-12-11 and, adding FIX_B1131 for release v2.0.0, 2026-12-23): the
released binaries (the GitHub release archive) are built with `FIX=B1122,B1124,B1125,B1130,B1131` - FIX_B1131 the game
pad (docs/gamepad.md; without a pad connected the program behaves as without the switch), FIX_B1122 the dice independent of drawing, FIX_B1124 the world on a fixed clock at
the original rate, FIX_B1125 the rules' redraws without a world step, FIX_B1130 the 3D view drawn at the display's rate
with the camera interpolated between two world steps.  Its one definition is the Makefile's `RELEASE_FIX`; `FIX=release`
names it (`make SDL=1 BITS=64 STANDALONE=1 FIX=release`, the gate rows `... FIX release`, .github/workflows).  The
default `make` (no FIX) stays the faithful program, every switch off: build that one with `make SDL=1 BITS=64
STANDALONE=1` (release v0.1.1 is that build).  The interpolation of FIX_B1130 is turned off at run time with
`RAVENLOFT_PRESENT=0` in the environment, `--present 0` or `present 0` in RAVENLOFT.INI (lane 6.H; the environment wins;
the frames are then drawn once per world step, as the original; tested by the e2e scenario present1 of make sdl-test
whenever the set holds FIX_B1130).

Gate rows (tools/refactor/gates.py; lanes 6.I, 6.U): the routine gate `make gates` (the lean set: gcc, 64 bits, the SDL
direct backend, no DOS build and no DOS run - lane 6.U, the owner's decision of 2026-12-23) builds and tests FIX=release
and FIX=all as the 64-bit standalone SDL direct program (`build SDL standalone 64 FIX [release]`, `sdl-test ...`, `sdl-rt
...`; the e2e steps tests/fix-expect.txt lists for the set - ldmenu with B1122 - against the saved DOS run of the FIX
build, `make fix-goldens FIX=release` / `FIX=all` once per worktree, kept in tests/expected-local-fix/), the hardened
64-bit standalone release build and its ci-test, and the native game suite with FIX=all (`test HOST 64 FIX standalone`).
What the native builds took from the DOS FIX build (the imports of the switched sources and its map: tools/port/hosttest.py
Host.fixdir) comes from the committed facts of FIX=all (link/facts/fix/all/, tools/port/dosfacts.py; the SDL program and
the fake runs never read the FIX build); the DOS FIX builds are FULL=1's (and `make dos-facts`).  `make gates FULL=1`, the
complete matrix, has the rows that follow.  FULL=1: FIX=all - DOS build and suite, Open Watcom 2 build, host build and suite, SDL direct
program and its tests; and (lane 6.F; since 2026-12-11 the release set above, FIX=release) the release set alone - DOS
build and the whole DOS suite (`build FIX release`, `test FIX release`; FIX_B1130 is native-only: the DOS programs compile
its sites' original text, its tests are skipped there), the SDL direct program and `sdl-test` (unit, contract, the e2e
scenarios against the DOS runs of the same set, with FIX_B1130's walk1p / save1p: `build SDL direct FIX release`,
`sdl-test direct FIX release`; about 10 minutes more), and what the release ships - the hardened 64-bit standalone
program with the set and its ci-test (`build SDL standalone 64 hardened release`, `ci-test hardened release`).  Lane 6.F also ran `make sdl-test BACKEND=direct` with FIX=B1122, B1123, B1122,B1124, B1125 and
B1122,B1124,B1125 (each after `make FIX=...` and the DOS runs of the e2e steps, `make test FIX=... T="chars1 sdtitle
sdchars sdgame sdwalk sdinv sdsave ldmenu ldtitle xqsave xqload slsave slload"`): unit, contract and e2e 12 of 12 in
every set, nothing to fix (the steps tests/fix-expect.txt lists for the set - ldmenu with B1122 - compared with the DOS
run of the set).  Other sets are not gated: run them the same way.

## B099 pf_mem_free(0) - FIX_B099

- Original: `pf_mem_free` (src/platform/common/heap.c, both programs; CODE.1's twin is B015) tests the header address
  `ptr - 10` for null, so `pf_mem_free(0)` misses its own "Attempt to free NULL pointer" warning and reads the magic word
  at address 0xfffffffc (a page fault under DOS/4GW, undefined behaviour natively).  Evidence: the code (register
  `certain`); t_mem1 notes it.
- Fix: the null test is made on the pointer.  Nothing else changes.
- Tests: fx_b099 (both programs: the warning, no fatal error, a normal block freed without a warning).  mem1 pins the
  original (its null case calls pf_mem_free(10), which the original's test on ptr - 10 catches): FIX-DIFF under DOS,
  FIX-FAIL natively (the fixed function reads the magic word at address 0).

## B017 / B097 res_font_load's quit flag - FIX_B017 (CODE.1), FIX_B097 (CODE.2)

- Original: `res_font_load` (src/res/font.c) turns the quit key off while a font loads and back on at the end when it
  was on; the flag "was on" is assigned only when it was, so with the quit key off it is read uninitialised (a register
  / stack value) and may turn the quit key on.  Evidence: the code (`certain`).
- Fix: the flag starts at 0.
- Tests: fx_b017 (CODE.1), fx_b097 (CODE.2): key off before (with a stack of 0xff), on before, off again.  No test of the manifest changes.

## B035 rest_party's healing answer - FIX_B035

- Original: `rest_party` (src/game/party/rest.c) assigns `heal_wanted` only when the healing prompt is asked; otherwise
  every step reads it uninitialised and, when non-zero, looks for healing casts.  Evidence: the code (`certain`).  The
  other parts of B035 (the healing cells' tests) are rules and stay (owner decision).
- Fix: `heal_wanted` is 0 unless the prompt is answered.
- Tests: fx_b035 (one step with nobody to heal over a stack of 0xff: no healing cast looked for).  rest1 pins the
  original (FIX-DIFF): in its cases the uninitialised value is non-zero, on DOS and natively alike, so the original
  looks for healing casts every step even though nobody was asked - the effective original behaviour is "the healers
  heal".  Whether the fix should be 0 (as here: no healing without the answer) or the prompt be asked is an owner
  decision; the switch makes the reading defined.

## B050 spell_view_has_monster's scan - FIX_B050

- Original: the monster picker's test (src/game/spells/target.c) scans the draw list entries 0 .. count, one past the
  list: a list without a monster whose stale next entry is no monster counts as "has a monster", and the player gets
  the "pick a monster" prompt with nothing to pick (at 400 entries the scan reads past the page's list).  Evidence: the
  code (`certain`).
- Fix: the scan stops at the count.
- Tests: fx_b050 (lists with and without a monster, the stale entry a monster or not, both pages); tgt1 and spl2 pin the original (FIX-DIFF).

## B058 party_award_xp with nobody able to act - FIX_B058

- Original: `party_award_xp` (src/game/combat/combat.c) divides the award by the number of members who can act;
  with none it divides by zero (a divide fault).  Evidence: the code (`certain`).
- Fix: nothing is awarded when no member can act.
- Tests: fx_b058 (nobody: no change; two members: 50 points each of 100).  No test of the manifest changes.

## B068 story_dissolve_fixture_4e's list move - FIX_B068

- Original: the story effect (src/game/script/dialogue.c) removes the first fixture of type 0x4e by moving n - k + 1
  records up (two more than lie behind it: records n and n + 1 behind the list are read) and keeps the count, so the
  level keeps a copy of record n as a fixture.  Evidence: the code (`certain`).
- Fix: the n - k - 1 records behind it move up and the count goes down by one.  The level file's format is unchanged
  (it holds one fixture less).
- Tests: fx_b068 (the five effect items, the count, the list and the records behind it); dlg1 and dlg2 pin the original (FIX-DIFF).

## B139 interact_click_switch's table end - FIX_B139 (with B900)

- Original: the scan of the switch hit table (src/game/world/interact.c) compares the zero-extended texture word with
  0xffffffff and never ends at the terminator 0xffff: a wall texture that is no switch texture is looked up in the
  tables behind it (texture 0x195 is found in the door sound table) or, matching nothing, through the whole address
  space (B900).  Evidence: the code, inter2 (`certain`).
- Fix: the scan and the "not found" test compare with 0xffff.
- Tests: fx_b139 (entry 0 hit; 0x195, 0x196, 0xfffe, 0xffff are misses with no sound and no script); inter2 pins the original (FIX-DIFF).

## B144 floor_item_drop with a full list - FIX_B144

- Original: with 300 floor items the oldest is dropped and the new one written at 299, but the count still goes up
  to 301; the next drop writes record 301, behind the table.  Evidence: the code, inter2 (`certain`).
- Fix: the count stays at 300.  The level file's format is unchanged.
- Tests: fx_b144 (a drop into 299 and two into 300); inter2 pins the original (FIX-DIFF).

## B200 / B201 / B204 the damage spell fan - FIX_B200, FIX_B201, FIX_B204

- Original (src/game/spells/strike.c, the rules of spell_ray_fan; register B051 sums them up): every cell a ray enters
  appends an effect record without checking the 150 records of the missile table (B200: records over g_party_x,
  g_party_y, ...); the monster loop runs `monster <= n_monsters` (B201: the record behind the last monster is read and
  may be damaged); the map bounds are tested from above only (B204: a ray leaving the map to the top or the left takes a
  negative cell index, reads the map words ahead of the map and may open them).  Evidence: the code, spl2 (`certain`).
- Fix: B200 - with the table full, a cell gets no record and its monsters are not struck (the ray goes on); B201 - the
  loop stops at n_monsters; B204 - positions left of or above the map are outside it, as those right of or below it.
- Tests: fx_b200 (148 records, six cells: 150, the party position behind the table unchanged), fx_b201 (a hunting
  monster record behind the count in the ray's cell is not struck), fx_b204 (a ray from column 0 heading west in row 0:
  no record); spl2 pins the original (FIX-DIFF).

## B202 story_possess_member with nobody to possess - FIX_B202

- Original: Strahd's possession (src/game/script/trigger.c) takes member 4 when no member qualifies and sets the
  possessed bit in a fifth party record (the quest flags behind the party) and portrait flag 4.  Evidence: the code,
  trig1 (`certain`).
- Fix: nobody is marked then; the encounter and the quest flag are as before.
- Tests: fx_b202 (all dead: the quest flags and the byte behind the portrait flags unchanged; member 1 qualifying); script
  pins the original (FIX-DIFF).

## B500 spellpanel_click above the first line - FIX_B500

- Original: the line under a click on an open spell panel (src/game/ui/spellpanel.c) is bounded from above only; a
  click above the first line outside the scroll strip and the level tabs casts through the entry in front of the list
  and uses up a copy there (a read and a write through garbage indices).  Evidence: the code, spanel (`certain`).
- Fix: a negative line is no click.
- Tests: fx_b500 (rows 0x120 and 0x135: nothing; line 1: cast as before).  No test of the manifest changes (spanel avoids those clicks).

## B1064 key codes behind the table - FIX_B1064

- Original: the key readers pf_key_peek / pf_key_wait (src/engine/input/keyread.c, both programs) look the current key
  up in the 89-entry code table without a bound: the presses 0x59 .. 0x80 (the Windows and menu keys, F13 and up, keys
  of Japanese and Brazilian keyboards) read behind it.  Evidence: the code, the backend contract (`certain`).
- Fix: a scan code past the table has the code 0 (a key without a code).
- Tests: fx_b1064 (both programs: 0x1e, 0x01, 0x58 as before; 0x59, 0x5b, 0x5c, 0x5d, 0x64, 0x7f, 0x80 give 0).  The SDL backend contract (tools/port/sdltest.py) pins the original's two reads behind the
  table (scan 59, 80); with the switch on it expects code 000 there (CONTRACT_FIX).

## B1084 spell_play_fx's final copy - FIX_B1084

- Original: with all_members set (src/game/spells/cast.c) the row of the final panel copy is the last living member's;
  with no living member or no frames it is never assigned and the copy takes whatever row the stack held.  Evidence:
  the code, spl2 (`certain`; tests/host-skip.txt spl2 UNINIT).
- Fix: the row starts as member `who`'s (whose portrait the end of the function redraws); a living member's row
  still replaces it as before.
- Tests: fx_b1084 (none alive: the copy at member 3's row; member 1 alive: its row, as before); spl2 pins the original (FIX-DIFF).

## B1122 one random generator for dice and decoration, reseeded from the clock - FIX_B1122

- Original (docs/REFACTOR.md 3.5): the rules and the drawing code share the C library's generator (src/core/rng.c).
  The monster decision reseeds it from the BIOS tick on entry and on exit, the monster attack and the monster respawn
  from the tick counter; the sky, the sprite pass and the item description reseed it with a drawing seed (the facing,
  the monster number, the item number) and then from the tick count; the stone frames of the dialogs and menus, the
  automap, the screen wipe and the music choice draw from it.  So the dice depend on the clock and on what was drawn
  (a redraw or a frame more changes every later roll; two runs of the same input differ).  Evidence: the code
  (`certain`).
- Fix: a second generator for drawing, `rng_draw_seed` / `rng_draw_next` (src/core/rng.c, the same algorithm with its
  own state; with the helper `rng_draw_seed_from_ticks` in src/engine/gfx/draw.c, the twin of `rng_seed_from_ticks`).
  With the switch on every drawing site seeds and draws from it only, with the seeds it passes today (the picture for a
  given seed is the original's), and the four clock reseeds of the game's generator in the monster code are gone: the
  game's generator is seeded at start-up (sys_init, both programs) and on CODE.1's roll screen (chargen_step_review), and
  nowhere else.  The default build has neither the second state nor the helper (gate b4 unchanged: the 4 bytes of rng.o
  stand where the library's seed stood).
- Tests: fx1122m (300 monster decisions, 300 attacks and 40 respawns from one seed with a frozen and with a moving clock:
  the same outcomes, no clock read, other outcomes for another seed; the drawing twin of the tick seeding), fx1122v
  (vcol's sprite collector cases: the draw lists are vcol's expected ones, the game generator untouched; the sky's 32
  cloud tiles equal those of the original's code on the game generator seeded with the facing; whole frames with a sky
  and dying monsters leave the game generator untouched), fx1122i (inv1's title bar and item description cases: the
  drawing logs are inv1's expected ones; the game generator untouched - inv1 shows the tick reseed), fx1122d (hud2's
  stone frames: hud2's logs, the game generator untouched), fx1122a (amap3's automap frame and page: amap3's logs, the
  game generator untouched).  The picture lines of these tests are the expected lines of vcol, inv1, hud2 and amap3 - the
  reference's output for the same seed - with only the game generator's next value written by hand (the first value
  after the case's seed).  Tests of the manifest that pin the shared generator change (tests/fix-expect.txt): unit tests
  that seed the generator before a drawing function or log the reseeds (vcol, shade, hud2, inv1, amap3, amap4, ui1, opts1,
  svgame1, story1, misc2c, comb, comb2, crule1, mon1, rest1, dlg2, fmw - whose fakes have a drawing twin of the tick seeding
  under the switch: the same picture and question, only the game generator's next value changes) and the game runs whose monsters roll differently or whose frames and menus
  draw other tiles (levels1, levels2, combat1, cine1, ldmenu, view1, rstep1, curs2).

The call sites of the generator, both programs (CODE.1 has only the game's: it draws nothing at random).  "Game": the
game's generator in both builds; "drawing": the drawing generator with the switch on; "dropped": a reseed of the game's
generator that the switch removes.

| file:function | sites | generator | why |
|---|---|---|---|
| src/engine/core/sys.c:sys_init (CODE.1 and CODE.2) | seed from the BIOS tick | game | start-up: the seed of the player's game |
| src/game/chargen/chargen.c:chargen_step_review (CODE.1) | seed from the tick count | game | the roll screen: every roll of a new character starts from a fresh seed (the player's reroll) |
| src/core/dice.c:dice_roll (CODE.1, CODE.2) | draws | game | the dice of every rule |
| src/engine/gfx/draw.c:rng_seed_from_ticks (CODE.1, CODE.2) | the seeding helper | game | its callers above and below; the switch adds the twin rng_draw_seed_from_ticks |
| src/game/monster/monster.c:mon_think | two seeds from the BIOS tick (entry, exit) | dropped | a die of the rules must not depend on the clock |
| src/game/combat/combrule.c:combat_monster_strike | seed from the tick counter | dropped | the same (the target picked by the attack) |
| src/game/combat/combat.c:mon_respawn_random_cell | seed from the tick counter | dropped | the same (the cell a dead monster respawns in); not named in REFACTOR.md 3.5, found by the classification |
| src/game/monster/monster.c:mon_think, mon_pick_heading, mon_wander_next_target, mon_think_type8_stalker, mon_think_type15_static | draws | game | monster decisions (mon_think's growl sound chance too: a rule site, drawn in the rule's order) |
| src/game/combat/combrule.c:combat_monster_strike; combat.c:mon_respawn_random_cell | draws | game | the attacked member; the respawn cell |
| src/game/items/itemrule.c:item_staff_hold | draws | game | the hold's duration |
| src/game/level/load.c:story_possessed_speaks | draws | game | which line a possessed member says on entering a level (sets the member's state bit) |
| src/game/combat/missile.c:missile_launch | draws | game | a missile's lifetime |
| src/game/party/restrule.c:rest_step_wander | draws | game | a wandering monster while resting |
| src/game/party/advance.c:advance_drain_level | draws | game | the class that loses the level |
| src/game/spells/strike.c:spell_ray_fan_next | draws (two) | game | the frame of the effect records the spell writes into the missile table (game state, drawn later; rule code, run once per cast) |
| src/game/party/party.c:party_random_able_member | draws | game | the member a rule picks |
| src/game/world/interact.c:mon_snap_to_grid | draws | game | the heading of a monster put on the grid |
| src/game/script/dialogue.c:dialogue_speak_answer | draws | game | which member speaks an answer (becomes g_dialogue_speaker) |
| src/game/story/events.c:story_event_plan | draws (RND, four remarks) | game | which remark a story event plans (rule code, once per event) |
| src/game/script/dialogue.c:script_step (OP_DRAW_PICTURE_RANDOM, RND) | draws | drawing | which picture of a set a dialogue shows: decoration |
| src/engine/view/sprites.c:view_collect_monsters | seed with the monster number, draw, seed from the tick count; type 8's dying frame draws | drawing | the frame of a dying monster (seeded so it does not flicker) |
| src/engine/view/sprites.c:view_collect_missiles | draws | drawing | the flicker of flame missiles |
| src/engine/view/sky.c:view_draw_sky | seed with the facing, 32 draws, seed from the tick count | drawing | the cloud band |
| src/engine/view/sky.c:sky_hourly_update | seed from the tick count | drawing | a reseed only (no draw follows); kept on the drawing side, as in the sky routine |
| src/game/ui/inventory.c:inventory_describe_item, inventory_draw_title_bar | seed with the item number, the bar's draws, seed from the tick count | drawing | the description bar's pieces |
| src/game/ui/automap.c:automap_draw_screen_frame, automap_redraw_page | seeds from the saved seeds (rng_seed_from_ticks), draws | drawing | the automap's floor strip and border |
| src/game/ui/frontend.c:front_manual_word_check | seed from the BIOS tick, the panel's draws, the question's draw | drawing | the stone panel and which manual question is asked: no game state (a wrong answer ends the program) |
| src/game/ui/hud.c:ui_draw_stone_frame | draws | drawing | the stone frame of every dialog |
| src/game/ui/menu.c:options_draw_background, ui_confirm_dialogue | draws | drawing | stone backgrounds and frames |
| src/game/save/save.c:save_draw_slot_screen | draws | drawing | the save / load screen's stones |
| src/engine/gfx/wipe.c:gfx_wipe_random_rows | draws | drawing | the game-over wipe |
| src/app/code2/main.c:snd_update_ambient, snd_start_area_music | draws | drawing | the music's restart chance and song variant: no game state, and run by every redraw (view_redraw_screen) as well as every frame |
| src/platform/fake/mouse_c2.c:pf_mouse_reset; src/platform/sdl/glue.c (lock step) | seed 1 | game | test and lock-step platforms: replace the start-up seed from the BIOS tick by a constant (unchanged) |

Counts: seeding sites 18 (CODE.1 2, CODE.2 16): 3 game (start-up twice, the roll screen), 4 dropped, 11 drawing; functions
that draw: CODE.1 1, CODE.2 33 (18 game, 15 drawing).

Choices for the owner (sites that draw and decide; the reading chosen keeps the game's results independent of drawing):
- the music choice (snd_update_ambient / snd_start_area_music) is put on the drawing generator: it is no game state and
  runs on every redraw (a redraw would otherwise move the dice); the music heard for a given game is then not tied to
  the game's seed;
- the manual question (front_manual_word_check) is drawn with the panel from the drawing generator: the original
  seeded the game's generator from the BIOS tick there (a second start-up seed); with the switch the game's seed is
  sys_init's alone;
- the random picture of a dialogue (OP_DRAW_PICTURE_RANDOM) is decoration: drawing generator;
- kept on the game's generator although they only choose what is shown or said: the effect frames of the ray fan
  (written into the missile table), the remark of a story event, the speaker of a dialogue answer, the possessed
  member's line on entering a level, the monsters' growl chance - each runs once per game event in the rules' order
  and changes no picture-driven count; moving them would change which member speaks or what is said for a given seed;
- mon_respawn_random_cell's reseed is dropped as well (REFACTOR.md 3.5 names only the decision and the attack): the
  spec's rule "seeded only at start-up and on the roll screen" covers it.
## B1123 interrupt-level events through one ring - FIX_B1123

- Original: the timer handler, the keyboard handler and the mouse driver's callback run the game's input logic at
  interrupt time and share its state with the main side, which updates parts of it in several steps without masking
  (docs/REFACTOR.md 5.8, the hazard table; docs/refactor/isr_shared.csv): the current key read and then cleared
  (pf_key_wait), the held-key list changed by the keyboard handler and by the callback's SWIFT axes, the double-click
  group written around a clock read by the callback and read by the timer hook, the click ring with two producers in
  handler context.  Evidence: the code, the review of 5.8, and tests isrhk / isrhm that fire the handler at a call
  between the two halves (`certain`).
- Fix (src/engine/input/queue.c, src/engine/core/hostreg.c, engclock.c, src/engine/input/keyread.c, mouse.c,
  src/game/world/interact.c ui_click_flush; the fake backend's clock src/platform/fake/irq_c2.c): the handlers only
  record what happened into one ring, each record with interrupts off (pf_irq_save / pf_irq_restore): the timer the tick
  (input_rec_tick), the keyboard the byte (input_rec_key), CODE.2's callback the button part of the event - mask,
  buttons, position, the SWIFT axis words (mouse_on_driver -> input_rec_mouse).  The main side drains the ring at the
  points where it polls today (input_drain, the host table's sync): it copies the pending entries and moves the tail
  with interrupts off, then applies the logic functions the handlers ran before, in the recorded order - clock_on_tick
  (the raw tick count, CODE.2's tick hook: the deferred click and the game clock), kbd_on_key (shift bits, held list,
  current key, the hot keys and the requests of 3.2b: quit, Esc, pause, movement intent, Space latch) and CODE.2's
  mouse_on_click (the end of a held click, the deferred right click and the double click, the click ring, the SWIFT
  axes) - and then those requests.  The cursor stays drawn inside the callback, under the stub's save / restore of the
  video state (mouse_follow: the cursor at the new position with the clip rectangle saved around it, the callback's
  button word and position g_mouse_cb_*, the game-menu request at row 0; cursor_show still clamps the pointer to a held
  movement panel or view zone and, on another screen, ends the held click through the game's hook); CODE.1's callback
  only moves the cursor and is unchanged.  The same drain serves the host and SDL builds, whose platforms deliver the
  same three entries between frames; the SDL program's tick read (src/platform/sdl/glue.c pfsdl_ticks), which delivers
  a tick in lock step, applies it (the host table's sync) before it returns the count, as the handler ran there.
- The ring: 64 entries of 18 bytes (g_input_ring, about 1.2 KB; one entry kept free: 63 pending).  An entry is one
  event and the ticks after it: a tick adds to the newest entry not yet taken (an entry of its own only in an empty ring),
  so the ticks keep their place between the events and need no slot while anything is pending.  A move alone (mask 1)
  with no button down only ends a held click and is merged into a newest entry of the same kind; a move with a button
  down does nothing in the button part and is not recorded.  Overflow: a key or mouse event that finds the ring full is
  dropped and counted (g_input_ring.dropped); ticks are never dropped for want of a slot, only past 65535 on one entry
  (an hour without a drain).  A dropped key release leaves the key held until it is pressed and released again or the
  list is cleared.  The drain is not re-entered (a drain asked for by a logic function it runs returns at once); events
  recorded while it applies are taken by the same call.
- Where the drain runs (every wait for a key or a tick drains on every pass): the key readers of keyread.c before they
  read (pf_key_is_down, pf_shift_state, pf_key_clear_held, pf_key_restore_last; pf_key_pending, pf_key_peek after their
  poll) and after (as since 3.2b); pf_key_wait's loop `while no key: poll, drain` - a key already current is taken
  before the drain, so a key that came after the main side saw it stays for the next read; sys_poll_quit (both programs:
  the poll of every wait loop, of mouse_poll_buttons and of the click dispatch); clock_ticks and clock_ticks_set (the
  engine clock: every loop on the raw tick drains, also the frontend's five `while (deadline > clock_ticks())` waits and
  clock_wait_ticks; a backend whose read delivers a tick - the SDL program in lock step - has it applied before the value
  is returned); ui_click_flush (the recorded clicks are queued, then discarded); the main loop's and game_pause's own
  drains (3.2b).  Not drained, as they read the mouse driver and not the ring: the loops on pf_mouse_read_status
  (src/engine/core/wait.c, the release wait of clock_wait_ticks).  Read as of the last drain (not waits): the game clock
  (clock_game_ticks, at most one main-loop iteration behind), the drawing seeds of sky.c / sprites.c, which read
  pf_ticks directly (lane 6.C's sites), and the held-click clamp of cursor_show in the callback (a release ends it at the
  next drain).
- Tests: fx_1123q (both programs: the ring alone - order, ticks, merged moves, wrap, overflow, saturation, nesting, the
  hold, the interrupt flag); fx_1123k (both: the current key with a key fired between the read and the take) and
  fx_1123m (CODE.2: the keyboard inside the mouse event, the timer inside the double-click group's write, a click during
  the dispatch's pops); the handler tests irq, irqint, irqhw, irqauto, keych, kbdev, kbdev2, swift2, mhand2 register the
  recorders and the appliers with the switch on, as sys_register_hooks does, and read after a drain: they pass unchanged.
  tests/fix-expect.txt: isrhk, isrhm (the same cases with the switch off: the loss pinned as characterisation) and hooks3
  (the registration's line of calls) DIFF.  The review of what no test reaches (an interrupt at a chosen instruction):
  docs/REFACTOR.md 6.7 "Status: 6.D", docs/refactor/isr_shared-B1123.csv.

## B1124 the world's speed bound to the frame rate - FIX_B1124

- Original (docs/REFACTOR.md 3.3): the world advances one step per main-loop iteration - inside the frame
  (world_step_and_render runs world_step between the scene and the sprite pass) - and the loop waits until 2 ticks of the
  18.2 Hz clock have passed since the iteration's frame mark (clock_frame_mark, clock_wait_ticks(2, 0)).  Movement (the
  velocities change per iteration), monster timers, missiles, thrown items, fixture animation and the wall texture
  animation have no time delta.  A machine that draws a frame within 2 ticks runs the world at one step per 2 ticks
  (9.1 steps a second); a slower one at its frame rate: the game's speed, and the real time a fight lasts, follow the
  machine.  Evidence: the code; test wclock1 (the default build's main loop on a virtual clock: 120 ticks give 60 steps at
  a drawing cost of 0 .. 2 ticks a frame, 40 at 3, 24 at 5, 6 at 20) - `certain`.
- Fix (src/game/world/frame.c world_clock_begin / world_clock_end, src/app/code2/main.c game_main_loop, the count in
  src/game/monster/monster.c world_step): the world steps on a fixed clock at the original rate, one step per 2 ticks,
  and a frame is drawn whenever there is time.
  - *The clock.*  The due time of the next step moves by 2 ticks with every world step made anywhere (g_world_steps,
    counted by world_step: a redraw of the rules that steps the world - the default build's, see B1125 - counts, so the
    loop waits for it).  At the start of an iteration (its frame mark, no clock read of its own) the lag is the mark
    minus the due time; before the loop's wait the frame mark is set to the due time - 2, so clock_wait_ticks(2, 0) ends
    when the next step is due.  On a machine that keeps the rate the mark is the due time, the decision is "a frame" and
    the mark is the loop's own: every call and every wait is the default build's.
  - *A machine too slow to draw a frame per step (catch-up).*  A step whose iteration starts a whole step (2 ticks) or
    more behind runs without a frame (world_step_unrendered, stage E1: the wall animation, the visibility pass and the
    world step; no page drawn or shown, the party panels not redrawn, the draw page not flipped) - but never more than 4
    steps in a row: a frame at least every fifth step.  So a machine that draws a frame in up to 10 ticks keeps the
    original rate (5 steps a frame).  A lag of more than 10 ticks (5 steps) is not caught up: the due time is set to
    the mark - after a frame slower than that (the world slows down as the original does, at the most 5 steps per
    frame) and after time the loop did not spend stepping: a menu, a dialogue, the pause, the inventory, a story scene,
    a save or load (their time is not handed to the world afterwards, as in the original); likewise a clock more than
    10 ticks ahead (a saved game's tick count restored).  The tests' platforms (the fake backend's virtual clock, the SDL
    program in lock step: every clock read is a tick, an iteration costs hundreds of ticks) are such a slow machine: the
    lag is dropped at every iteration, every step has its frame, and the runs are the default build's.
  - *A machine faster than the original.*  One frame per step; the rest of the 2 ticks is waited, as in the original (a
    second frame of the same step would show the same picture: nothing moved - drawing at the display's rate with
    interpolation is stage E4, a design in docs/REFACTOR.md 6.7).
  - *The data the rules read when no frame was drawn since the last step* (docs/REFACTOR.md 3.4): the map's bit 6 ("in
    view": monster wake-up, mon_think's type 15, the missile sound, the rod / relic uses, rest's ambush check) and bit
    10 ("seen": the automap, saved with the level) and the per-column records (a wall click, the spells aimed at a view
    column) come from the visibility pass of every step - the ray cast without drawing, which casts from the pose of the
    step as the frame's cast does (stage E1's test wstep1: a step without a frame gives the map words, the column records
    but their shade - the sprite pass's light sources, drawing's - and the world's tables of a step inside a frame).  The
    draw lists (target selection, the cursor's shape, sprite clicks, the thrown weapon's target) stay those of the last
    frame drawn, the page on screen: they are read only for input, about what the player sees, and building them is the
    sprite pass (drawing; without FIX_B1122 it also reseeds the game's generator).  The one mismatch: between a step
    without a frame and the next frame the column records (and the cast's camera, which view_pick_wall_point uses for a
    wall click) are of a pose up to 4 steps newer than the picture on screen; the draw list is the picture's.
  - *Dice.*  Without FIX_B1122 a step's dice depend on what was drawn before it (the sky reseeds the game's generator
    from the facing before the step, the sprite pass after it from the monster number and the tick): a step without a
    frame draws other dice than the same step inside a frame.  With FIX_B1122 the dice of a step do not depend on
    whether it had a frame.  The owner's choice: FIX_B1124 together with FIX_B1122.
- Tests: fx1124c (tests/fixes.txt; tests/game/world/t_wclock.c, the default build's twin wclock1 in the manifest): the
  main loop with the real frame entry points on a virtual clock, drawing costs 0, 1, 2 (no slower than the original:
  the default build's lines, calls and waits - written by hand as wclock1's) and 3, 4, 5, 8, 10 (60 steps in 120 ticks,
  less the frame in flight at the end), 12 and 20 (the lag dropped), a scene whose 3 redraws step the world (counted:
  60 steps where the default build makes 74) and a 40-tick pause (not caught up); the expected values written by hand
  from the rule above.  The tests of the manifest with the switch alone (tests/fix-expect.txt; DOS, `make test
  FIX=B1124`): wclock1 DIFF (D = 3 .. 12 and the scene: the default build's frame-bound counts), everything else ok -
  every integration test (the slow platform: every step has its frame), wstep1, main1 (the clock's entry points are
  generated stubs there).

## B1125 a redraw of the rules advances the world - FIX_B1125

- Original (docs/REFACTOR.md 3.3): the game's redraw entry point world_step_and_render runs the world step inside every
  frame, and the rules call it to show what they do: a spell's effect frames (spell_flame_strike and spell_ray_fan 4 each,
  spell_wizard_eye one per cell of the eye's flight), a missile launched next to the party (missile_launch), the mirror
  (story_mirror_touch 3, story_mirror_flight), the story's scenes (story_gather_relics_scene 11, story_strahd_returns,
  story_end_game, the ending item of item_use_hand), the game-over sequence and a revived monster (combat_damage_monster, Strahd),
  and the screen redrawn after a menu, the inventory or a palette change (view_redraw_screen).  Each such redraw is one
  more world step: during a spell's animation the monsters move, count their timers down and attack, missiles fly - the
  14 callers of docs/REFACTOR.md 3.3 are these 13 and the main loop.  Evidence: the code; rstep1 counts the steps per site
  (flame strike 4, ray fan 4, wizard eye 1 / 4, mirror 3, view_redraw_screen 1) - `certain`.  Whether the monsters
  should act during a spell's animation is a rule of the game (balance): the owner's decision (6.7, "6.E").
- Fix (src/game/world/frame.c; the main loop src/app/code2/main.c): world_step_and_render draws the frame without the
  world step (world_render_unstepped, stage E1: the wall textures still animate per drawn frame and the cast's cells are
  applied - the picture's; the monsters, fixtures, thrown items and missiles stand still); the main loop's frame, step and
  render as before, is world_step_frame (the original body).  With FIX_B1124 too the main loop steps through
  world_step_frame or, without a frame, world_step_unrendered; the rules' redraws no longer move the fixed clock's due time.
  Not changed: the game clock (clock_advance_time, spell and hand timers, messages) runs on during a scene as before - it
  is not the world step; the redraws that the rules ask for still cost the time they cost.
- Owner's choices: (1) whether view_redraw_screen - not a rule, the screen redrawn when a menu closes - keeps its step
  (here: it does not; it is one of the 13 callers); (2) whether the wall texture animation, which is saved with the level,
  belongs to the world step (here: it stays with the drawn frame, as texture swaps that a scene sets up must show in its
  next redraw).
- Tests: fx1125r (tests/fixes.txt; tests/integ/unstep1.txt, tests/fake/view/unstep_fk.c with rstep1's site helpers): on
  level 0 one main-loop iteration (1 step: the main loop's frame still steps), view_redraw_screen, spell_flame_strike,
  spell_ray_fan, spell_wizard_eye at two places and story_mirror_touch (0 steps each; the level's monster timers unchanged
  but where a spell damages a monster); the fake checks every count and ends the run with exit code 4d only when all
  held (manifest option verdict).  The default build's counts are rstep1's (characterisation).  The tests of the manifest
  with the switch alone (tests/fix-expect.txt; DOS, `make test FIX=B1125`): rstep1 (the step counts and CRCs of the rule
  sites), hud2 (view_redraw_screen's frame: one call fewer), main1 (the main loop calls world_step_frame, which its
  fakes do not define: a generated stub), and the integration runs whose redraws stepped the world - levels1,
  levels2, cine1, view1 (fk_v_frame is world_step_and_render), curs2, ring1 (other drawn pages and monster records): DIFF;
  wstep1, wclock1 and kbdev2 ok (their fakes stand for world_step_frame with the switch; kbdev2's since lane 6.F - before,
  the real world_step_frame ran the renderer on the driver's empty view state: on DOS the keys of its fake's site were
  not delivered (DIFF), natively view_render_scene read through g_view_scene's null pointers and faulted).

## B1130 the view drawn at the display's rate, the camera interpolated between two steps - FIX_B1130

An enhancement, not a defect fix (lane 6.G, stage E4 option (b) of docs/REFACTOR.md 6.7 "Status: 6.E"; "Status: 6.G").
- Why a FIX_ switch and a register entry: the switch needs everything the FIX mechanism already has - one header the
  build copies with the switch on (include/fixes.h), `make ... FIX=` for the DOS, host and SDL builds, the test selection
  of tests/fixes.txt, `make fix-check`, and the gate rows `build ... FIX` / `test ... FIX` / `sdl-test direct FIX`, which
  build and test FIX=all; a feature switch of its own would need a second copy of all of that, and the FIX=all rows would
  not cover it.  The price is one entry of the register that is no defect of the original's rules: B1130 records the
  presentation limit (the picture's rate bound to the world step) and says that it is an enhancement.  It needs FIX_B1122
  and FIX_B1124: include/fixes.h stops the compile without them (#error) and `FIX=` refuses the set (tools/fixes.py NEEDS).
- Original: the 3D view is drawn once per world step (world_step_and_render inside the main loop's iteration).  With the
  world on its fixed clock (FIX_B1124: 9.1 steps a second) a display of 60 Hz or more shows walking and turning in jumps -
  a turn of 15 degrees or most of a cell per step.  The renderer reads the party's position and facing itself (the ray
  caster, the floor and sky, the sprites' facing frames, the decals' window, the compass), so a picture between two steps
  cannot be drawn without moving the party.  Evidence: the code (docs/REFACTOR.md 3.3, 6.7 E4) - `certain`.
- Where it is built: the native builds only - the host build (its tests) and the SDL program; every site is
  `#if FIX_B1130 && !defined(__WATCOMC__)`.  The DOS builds compile the original text with the switch on (their ray
  caster is the assembler, which reads the party's position by address; the DOS program has no display to draw for):
  the DOS objects of a set with FIX_B1130 are those of the same set without it.  Only the SDL direct backend
  (src/platform/native/video.c) shows frames between the steps; the host backend of the tests and the SDL machine build
  do not (src/platform/video/vga_modex.c: no presenter), and there the game draws one frame per step as before.
- The camera (include/viewscn.h, src/engine/view/scene.c): `struct view_pose { x, y, facing }` (16.16, whole degrees)
  and the engine's `g_view_camera`, 0 always but while a presentation frame is drawn.  Every read of the party's pose in
  the renderer (src/engine/view/raycast.c - the cast's origin, vectors and cache -, frame.c - the sub-cell fractions and
  the plane table's facing -, floor.c, sky.c, sprites.c, decal.c, src/engine/gfx/misc.c's compass) reads
  `CAMERA_OR(member, the original expression)`: with no camera set the original expression - the same values, so every
  frame the game draws as before (the steps', the rules' redraws, the tests' frames) is the original's.  The game sets
  the camera per display frame through the presentation (below); the pose of the steps is the party's.  Game rules read
  no camera: the camera is the engine's, set and taken back inside one presentation frame.
- The steps' poses (src/game/world/frame.c): world_clock_begin keeps the party's pose before the step (before the walk
  of party_motion_update), world_clock_end its pose after the step.  The frames between this step and the next show
  view_pose_lerp(last step's pose, this step's pose, frac) - the picture one step behind, never extrapolated.  The
  position is interpolated in 16.16, the facing in whole degrees the short way round (rounded to the nearest degree, a
  half degree away from the start; a half turn is a cut anyway).  A step is a cut - the picture jumps to the new pose -
  unless the party got there by one step's walk or turn: at most one cell along each axis (the step movement option's
  cell) and at most 90 degrees (its quarter turn), the pose at the start of the step the last step's (nothing moved the
  party between the steps: a load, a click, a menu, a story scene, the spin marker's turn after the wait), the same level,
  and neither level_enter nor party_teleport ran (g_view_pose_cuts, counted there: a teleport into the next cell, a fall
  through a pit, the mirror, the fixtures that take the party to another level).  A blocked walk leaves the pose: nothing
  slides.  The first step after the start is a cut.
- The main loop (src/app/code2/main.c, world_clock_begin's answer 2): when the platform shows frames between the steps
  (asked at every step through the engine: g_view_presenter, the copy view_set_scene takes of include/pf_video.h's
  pf_video_present_next - the game includes no platform header), the step's own frame is drawn as before -
  the visibility pass, the sprite pass and the draw list the rules read are the step's - but not shown or flipped; at the
  step's end (world_clock_end, before the loop's wait) its draw list goes to the slot of the page on screen (the one the
  rules read) and the presentation frames are drawn until the next step is due: per frame the platform gives the
  fraction of the interval, world_present_frame draws the scene, the sprites (at their step positions), the view's frame
  and the compass from the interpolated camera into the draw page, shows it and flips the pages.  On a step without a
  frame (FIX_B1124's catch-up) no frame is drawn between the steps either.
- What a presentation frame does not touch (src/engine/view/scene.c view_present_begin / view_present_end): the engine
  keeps, and puts back after the frame, everything the renderer leaves for the rules or for the next step's cast - the
  per-column records (their shade too), the cast's camera, its scratch and its cache of the last pose, the crossed cells
  (which level_apply_view_cells applies: the map's bits 6 and 10 stay the step's visibility pass), the draw list of the
  page on screen and its count (put into the slot of the page now on screen); the engine clock is held (clock_ticks
  returns the last count, no platform read, no input drained - the frame's resource use stamps see the step's time),
  and the sky and the sprite pass do not reseed the drawing generator from the clock.  None of the game's parts of a
  frame runs: no wall animation, no view bits applied, no world step, no quit poll.  The game's generator is not drawn
  from (FIX_B1122: drawing has its own).
- The platform (src/platform/native/video.c, the SDL direct program, CODE.2): real time - on unless RAVENLOFT_PRESENT=0;
  a frame as often as the page flip's wait for the retrace lets (70 Hz, the rate the front end shows the display at; not
  synchronised with the monitor), the fraction from the tick count and the wall time since it last changed, at least one
  frame per step; the platform's events are delivered between the frames as the wait's clock reads deliver them.  Lock
  step (the tests): off unless RAVENLOFT_PRESENT=N, then N frames per step at the fractions 1/N .. N/N without a clock
  read.  At the end the program writes "presented N frames" to stderr.
- Known limits: one step of latency (the picture runs between the last two steps); monsters, missiles and items are
  drawn at their step positions (stage E4 option (c) is not done), so a sprite does not move between steps and one in a
  cell that the interpolated camera sees but the step's cast did not mark (bit 6) is not drawn until the step; the
  rules' readers of the draw list (target selection, the cursor's shape, sprite clicks) and of the columns (a wall click)
  see the step's view, up to one step's camera motion away from the picture shown; a turn by the spin marker, the view
  spin after the wait and every other change between two steps are shown as jumps.
- Tests (tests/fixes.txt; both `native`: the DOS runs skip them, `make test HOST=1 FIX=...` runs them): fx1130p (the
  interpolation: ends, midpoints, the facing's wrap at 0 / 359 both ways, the rounding, the clamp; the walk / turn rule
  at its bounds; the cuts: the first step, a teleport, a level change, a move between two steps, a longer move, a half
  turn; a blocked walk) and fx1130w (integration, game data: on three levels from saved states, six main-loop steps with
  walking, turning and strafing along five paths - no presenter, a presenter without frames, 1, 3 and 5 frames per
  interval: the same world, the same rules' view of the renderer, the same click results and the same game generator
  on every path; no clock read and no input poll inside the presentation; every frame drawn from the interpolated
  camera).  `make sdl-test BACKEND=direct FIX=...` with FIX_B1130: the scenarios walk1p and save1p - walk1 and save1 in
  lock step with three frames per step: exit codes, files and every screen as the fake and DOS runs (the last frame of an
  interval shows the step's pose), and the program reports the frames it showed.  No test of the manifest changes (with
  no presenter, every frame is the original's): tests/fix-expect.txt has no line for B1130.

## B1131 the party controlled from a game pad - FIX_B1131

An enhancement, not a defect fix (lane 6.H, the owner's design of 2026-12-11: the party moved and fighting from an
XInput-style pad without a cursor; this is its first slice).  Registered as a switch for the reasons of B1130 (one header,
`FIX=`, the test selection, `make fix-check`, the FIX=all gate rows); B1131 records the limit of the controls.
- Original: the party walks with the keypad, the mouse (the movement panel, the view's border zones, mouse look) and
  fights by clicking each member's hand button (or a monster with the active hand): there is no pad, and an attack of
  the whole party takes up to eight clicks.  Evidence: the code - `certain`.
- Where it is built: the native builds only - every game site is `#if FIX_B1131 && !defined(__WATCOMC__)`, the DOS text
  in its `#else` / outside; the DOS objects of a set with FIX_B1131 are those of the set without it.  Only the SDL direct
  program reads a pad; the DOS backend compiled natively (the host build, the SDL machine build) defines
  include/pf_pad.h's reader to 0 (no pad), the fake backend of the integration tests has none (the host runner's stub:
  0), the tests' own helper sets one.  It does not need FIX_B1124: the sticks give per-step values in the units of the
  keypad and the mouse look, so the pad is as frame-bound as they are in the original and no more; with FIX_B1124 the
  steps (and so the pad's speeds) are regular in wall time - recommended, not required.  Nor FIX_B1122.
- The platform (include/pf_pad.h; src/platform/sdl/sdl.c, src/platform/native/events.c, native.c): the first connected
  pad that SDL's gamepad API maps (any XInput / DirectInput / HID pad SDL knows), opened at the start or when it is
  plugged in; unplugged, the next one takes over.  Its raw axes and buttons are posted at every pass of the SDL thread's
  loop; the game reads them through `pf_pad_read` - the sticks and triggers shaped by the pure `pf_pad_shape` (0 inside
  the dead zone, linear from its edge to 1024 at full deflection), the buttons as bits (PF_PAD_A .. PF_PAD_RIGHT, the
  triggers as PF_PAD_LT / PF_PAD_RT from half way, room for every further button), and the user's settings.  In lock step
  (the tests) only a virtual pad counts.  No SDL type above the platform; the platform knows no game rule.
- Settings (the SDL program's options and RAVENLOFT.INI, docs/RUNNING.md "Controls"): pad-deadzone (8000 of 32767),
  pad-forward (120), pad-turn (160), pad-strafe (160) - the speeds at full deflection in the mouse look's units, negative
  turns an axis round -, pad-attack (x, the west face button: the owner's choice; a b x y back guide start ls rs lb rb up down left right lt rt).
- Movement (src/app/code2/main.c game_main_loop; src/game/ui/movepanel.c pad_move_map, pad_move_input): once per world
  step, right after mouse_poll_move_input, the sticks become the step's movement in the mouse look's units: forward =
  ly * 120 / 1024 (the stick pushed up walks ahead), turn = rx * 160 / 1024 (10 degrees a step at full deflection;
  right turns right, as the keypad's 9 and the movement panel's right arrow), strafe = lx * 160 / 1024 (the keypad's
  limit; right as the keypad's 6).  The main loop scales them as the mouse look's (turn * 10 / 8, forward * 20 / 8,
  strafe unscaled): full forward is 45000 of the distance cap 0xafff.  Merged: the forward speed added to the mouse
  look's (within its +-0xa0), the turn added, the sidestep set (the mouse gives none); while a stick is out of its dead
  zone its values replace the keypad's velocities for the step (the loop's mouse-look branch), otherwise the keypad
  works as before.  The left stick gives one axis only: a sidestep replaces the forward speed in party_motion_update
  (the original rule, kept), so the dominant axis is taken - the larger deflection when the stick leaves the centre
  (forward on a tie), the other axis taking over only when it leads by 128 of 1024 (hysteresis).  Step movement
  (interact_toggle_step_mode): any value is a whole cell or a quarter turn, so a stick acts at its edge only (the full
  speed with its sign) and again after it came back to the centre.
- Attack (src/game/items/use.c party_attack_all; called by the main loop after the click dispatch, once per step while
  the button is held, so it repeats as hands become ready): for each member who is there and can act, each hand without
  cooldown that member_hand_usable allows (the class lists, the rear rank, two weapons, the two-handed grip), by what
  item_use_hand would do with it (party_attack_hand_kind, its own order of tests):
  - melee (blunt, edged and thrown-class weapons, the spell items 0x7e .. 0x86, an empty hand) only when
    party_attack_reaches: combat_pick_target finds the monster in reach that party_attack would pick, and the rear
    rank's rule of party_attack_resolve (no sky, member 2 / 3, not two-handed: nobody reached) does not take it away -
    no swing at air (it would cost the cooldown, break Invisibility, play the miss sound, use up a spell item);
  - ranged - everything item_is_throwable accepts (spear, throwing knife, javelin, axe of hurling, dagger of throwing,
    loose stones, loose arrows, oil of fiery burning: the owner's decision of 2026-12-11), the bow with an arrow in the
    quiver, the slings with a stone - only when a hostile is visible ahead (party_target_ahead): a monster of the
    draw list on screen (kind 0), present, hostile (mon_type_is_hostile: the types missiles hit), whose hit box (its
    type's radius around its position, missile_hit_monsters' test) the line from the party along its facing enters,
    walked as a thrown item flies (move_step_vector, 0.75 cell a step, at most 64 steps) before the line reaches the
    map's edge, a solid wall cell (wall set, neither mark nor pass) or a door cell (the second sling, 0x5b, then aims
    itself at a visible monster: the original's item_fire_sling).  A stone held beside a sling is the sling's ammunition: the sling
    fires once, the stone is not thrown by hand as well.  Without an arrow / a stone nothing (no "no arrows" message);
  - anything else never (potions, wands and the holy symbol - their pickers wait for the mouse -, scrolls, documents,
    keys, the story items, the item that ends the game).
  A hand chosen is clicked as its button is (hud_click_hand(member, hand, 1) -> item_use_hand): the rules, cooldowns,
  sounds and messages are the original's.  The tests run just before each click, so a monster an earlier hand killed is
  not swung at.  A hand in cooldown is never clicked (item_use_hand would leave the clock pushed: B520).  Nothing that
  can attack: nothing happens.
- Tests (tests/fixes.txt; all `native`): fx1131p (unit: pf_pad_shape and pf_pad_from_raw - dead zone, scaling,
  saturation, the trigger buttons; pad_move_map - scaling, dominant axis and hysteresis, saturation, custom scales, step
  movement's edges; pad_move_input's merge), fx1131m (integration, game data: the real main loop from saved states on
  level 0 - the pad's sticks against the same values as mouse look, the same pose at every step; a pad present and idle
  against no pad support, the same world; step movement's edges), fx1131a (integration: 34 cases of party_attack_all and
  Attack held over 400 game ticks); the SDL scenario pad1 of `make sdl-test BACKEND=direct FIX=...` with FIX_B1131 (a
  virtual pad attached through SDL: walk, turn, attack).  No test of the manifest changes its game behaviour (without a pad the game is the
  original's); one test of the runner, init, differs natively (host:DIFF in tests/fix-expect.txt: movepanel.c's pad code
  imports one more data object, whose stub lies between the two the test measures).
- Found while testing (not changed): the game's ARROW (item 0x39) has no damage dice, so missile_hit_monsters hurts
  nobody with a plain arrow - shot from the bow or thrown; the test checks that the arrow flies ahead instead.  Oil of fiery burning: its fire (missile 8) stays 20 .. 29 world steps where the flask stopped and burns whoever is
  within 0x8fa0 (about 0.56 cell) on both axes; at the throw the flask is at least 0.75 cell ahead, so Attack cannot burn
  the party (no wounds in the cases at one and two cells), walking into the flames afterwards can.
- Open for the owner: the sidestep that replaces the forward speed (a diagonal of the left stick is one axis, not both);
  the step movement's edge (no repeat while held - lane 6.J: repeats now, below); the "ahead" line ignoring a thrown weapon's range (a target beyond it
  is thrown at and missed); a door cell ends the line even when the door is open.
- Second slice (lane 6.J; docs/gamepad.md 6, docs/REFACTOR.md 6.7 "Status: 6.J"): interact and pick up on A, the focus
  and its marker, LB / RB, the member chooser with the platform overlay, keys and thief's tools on locks, the cursor
  hidden for the pad, step movement's repeat.  Every site native-only as before (`#if FIX_B1131 && !defined(__WATCOMC__)`;
  the engine's cursor_set_suppressed in src/engine/gfx/cursor.c, whose DOS text is the original's).
  - The cursor (the owner's decision A): pad input (a stick out of its dead zone, any button) hides the game's cursor,
    mouse input (the mouse callback's position or buttons changed since the last world step, or the captured mouse
    look moved) shows it; both in one step: shown.  Hidden is cursor_set_suppressed (src/engine/gfx/cursor.c): the
    cursor is handled as a shown one in every respect - position read and clamped, background saved and restored, the
    shape test asked, the show count - but its shape and a carried item's icon are not drawn; the mouse position the
    game uses is unchanged, nothing is clicked, and the menu bar opens only on a mouse event at row 0 (mouse_follow),
    which a hidden cursor at rest never makes (pinned by fx1131i cursor.hide: the cursor at row 0, pad input, no menu
    request, no click queued).  The SDL program's own pointer is hidden always (SDL_HideCursor, lane 5).
  - The focus: a thing the game's click in the 3D view acts on from where the party stands - the click path's own
    tests, not only the cursor test of shape 1 (view_target_at_cursor gives shape 1 for talk targets, bystanders and
    clickable fixtures only; floor items, doors, switches and locks never change the cursor in the original): sprites as
    interact_click_sprites scans them (a floor item, a monster to talk to or that greets, a clickable fixture, at least
    CLICK_MIN_SCALE big, at a point no sprite in front takes - a hostile monster in front would be attacked) and wall
    objects as interact_click's wall branch finds them (a wall column at least 0x2d high; a door that door_try_toggle's
    flags let react, an enabled switch at a point of its hit rectangle, a locked lock at a point of its keyhole, a
    picture; at a point no sprite takes and not below row 0xbc, where a click with a carried item drops it).  The list
    is made from each frame before it is shown (its draw list is the one on screen when A acts); the focus is the one
    nearest the view's centre (a column counted twice), or the one LB / RB chose while it stays in the list (the order:
    column, row, index; wrap at both ends).  Its marker is the game's cursor shape 1 centred on its point, clipped to the
    3D view, drawn only while the cursor is hidden (with FIX_B1130 also on the frames between the steps, at the step's
    point) - and since lane 6.Q only with the setting pad-marker 1 (below: by default it is not drawn).  Reach as the click's: a floor item one cell ahead lies below the 3D view (its box starts below row 0x103),
    three cells ahead it is smaller than CLICK_MIN_SCALE - only about two cells ahead can it be clicked, with the mouse
    as with the pad.
  - A (src/game/world/interact.c pad_ui_map, pad_ui_act): a tap acts when released; held `hold` world steps (default 4)
    on a floor item it opens the chooser, on anything else it is a tap at the release.  The click is pad_click - what
    ui_click_dispatch does for a click of the view (interact_click) - but the original's walk towards a click that
    nothing took is undone (the movement intent, the held zone and the speed limits as they were: the design drops the
    walk-click; it matters for a door that a monster blocks and for a picture, after which the original walks).  A floor
    item: the taker first (the member chosen last - member 0 at the start, not saved - then the next members who are
    there and alive, each by pad_room, the put-away rule of hud_click_member with a carried item: an arrow into the
    container in the quiver slot, a stone into the first sling pouch in hand, anything else and what did not fit into the
    first free pack slot); nobody: the game's "NOT ENOUGH SPACE IN INVENTORY." and no click.  Then the click (the
    original's "You pick up" message and story events) and hud_click_member(taker, 0, 0, 8) - a spell panel open over
    the taker, which would take that click, closed for the call; the message line then reads "NAME takes ITEM [+N]".
    The chooser: the platform's overlay highlights the portraits with the mark of each member's D-pad button; a
    direction gives the item to that member (and makes him the first choice); A released or B pressed without a
    direction cancels.  A lock: the first inventory slot of any member holding a fitting key (item_container_holds: the
    key, or a key ring that holds it), else the thief's tools (0x32), else any key or key ring; the item is taken from its
    slot onto the cursor, the keyhole clicked, and put back into the same slot with its identified flag (tools that
    break are gone - the game's rule); the game's story events report a wrong key (0x3e), a lock that cannot be picked
    (0x3f), a failed pick (0x40), broken tools (0x41); nothing to try: "You have no key." (not a string of the game's).
    An item left on the cursor by the mouse: A puts it away by the same rule (no click).  Not exercised by a test: talk
    (it starts a dialogue, which waits for the mouse) and pictures (their screen waits for a click or a key).
  - The overlay (include/pf_overlay.h): the game describes it (pad_overlay_describe: PADOVL_INTS ints per item - frame,
    fill, member mark - in the coordinates of its 320 x 400 picture; include/padui.h), the main loop turns a member's
    mark into the glyph of the button bound to him and hands the items to the platform (pf_overlay_set); the SDL front
    end draws them after the picture at the window's resolution, cut to the bottom band (rows 0x104 ..: never over the
    3D view; pf_overlay_clip), frames two window pixels or more thick, arrows as triangles, digits from a 3 x 5 font.
    The DOS backend compiled natively and the machine model have none.
  - Step movement (pad_step_due): a stick held acts at its edge, again after `step-delay` world steps (5) and then every
    `step-repeat` steps (1).  Measured on the game's own keyboard path (fx1131i, step 1 / 2): a move request at every
    world step - a key held with the keyboard's typematic repeat, faster than the 9.1 steps a second - moves one cell
    per step, and the stick held gives the same poses as the requests at the steps it acts; the default delay is the
    keyboard's 0.5 s typematic delay in world steps.  Found: the keypad's forward speed builds up while a key is held
    (each request adds the acceleration 0x14, a step without one takes the deceleration 0x14 back), so in step movement
    the party walks on after the key is released for as many cells as requests came (up to the limit 0xa0: 8); the
    stick stops at once.  Turning has no such overshoot (the deceleration 0x50 is larger than the acceleration 0xf).
  - The monsters in step movement (the owner's question C.2): the original already moves them cell by cell, so no rule
    was added.  Evidence: mon_move (src/game/monster/monster.c) takes its step from move_step_vector, which with
    g_opt_step_movement returns whole-cell unit steps (src/game/party/move.c move_step_vector's `else` branch) instead of
    the type's step length (0x5000, 5/16 of a cell), and moves only on even animation frames (monster.c `if
    (!g_opt_step_movement || !(monster->frame & 1))`): a hunting monster goes from cell centre to cell centre every
    other action; interact_toggle_step_mode and level_enter centre the hostile monsters first (mon_snap_to_grid).
    mon_move_ambient moves a whole cell every action through the same function.  Exceptions, left as they are: the
    stalker (type 8) jumps to random points of its area, fractions included (mon_wander_next_target); erratic monsters
    and the random heading of a fourth retry may face diagonally and then step one cell diagonally; monsters that are
    not hostile are not centred by mon_snap_to_grid.  Pinned by fx1131i (monsters in step movement: level 0's hostile
    monsters, three of them put near the party, 60 steps - every move whole cells, the fractions 0x8000).
  - Tests: fx1131u (unit: pad_step_due and the repeat in pad_move_map, pad_cursor_next, pad_focus_pick, pad_ui_map,
    pf_overlay_clip / pf_overlay_to_window), fx1131i (integration, game data, levels 0 and 1: 42 cases and the two
    comparisons above; tests/fake/pad/pad2_fk.c), the SDL scenario pad2 (`make sdl-test BACKEND=direct FIX=...`:
    tests/sdl/pad2.txt - the chooser's overlay, its cancel, a potion picked up into a pack - and tests/sdl/pad2door.txt,
    a door moved by A on level 1 through the program's developer start-up).
- Third slice (lane 6.K; docs/gamepad.md 5, 8, docs/REFACTOR.md 6.7 "Status: 6.K"): the Weapons and Items wheels, Use (Y),
  the favourites file, the overlay's pictures and text, the pause option.  Every site native-only as before; the game's
  sites besides the pad's own blocks: save_write / save_read call the favourites file's writer and reader
  (src/game/save/save.c), spell_pick_direction answers "straight ahead" while the pad uses an item (src/game/spells/cast.c,
  g_pad_aim_ahead), the options screen shows an eleventh option while a pad is connected (src/game/ui/menu.c).
  - Contents (src/game/items/use.c pad_wheel_kind, pad_item_use, pad_wheel_build): Weapons - the pack's weapons
    (item_is_weapon), shields, the slings and the throwing weapons but loose arrows and stones, then "empty hand";
    Items - in both hands and the pack, what item_use_hand uses without a picker (potions 0x3c .. 0x40, the ointment
    0x42, the story items 0x49, 0x61 .. 0x65, 0x7b, 0x7c, the special scrolls) or with a direction (the wands, 0x73, the
    scrolls whose spell asks spell_pick_direction - pad_scroll_spell is item_use_hand's scroll table, pad_spell_target
    spell_cast's pickers), and the ending item 0x79.  Not on the wheel yet: the staff 0x4f and the scrolls whose spell
    picks a monster or a member (slice 4: spell_pick_monster, spell_cast_on_member wait for the mouse), documents, the
    letters, the glass, the picture 0x126, detect enemies 0x4b (its automap) and the tome 0x35 (screens: slice 6).  An
    item number once per wheel (its first slot: the hands, then the pack), "xN" in the line for several.  With a
    favourite of that wheel the member's wheel shows only favourites, else everything of it (the owner's design: "a
    member with no favourites of a kind shows everything usable of that kind").  Eight segments a page.
  - Weapons (pad_wheel_equip): the pointed item lifted from its pack slot onto the cursor (cursor_set_held_item, as the
    inventory lifts it), placed on the hand by hud_click_hand(member, hand, 8) - the game's swap: its refusals (a spell
    item 0x7e .. 0x86 stays in its hand), the hand buttons, hand_ready, the off hand's open-container record - and what
    the hand held put into the slot the item came from with its identified flag; "empty hand": the hand's item into the
    first free pack slot (hud_clear_hand; none: the game's "NOT ENOUGH SPACE IN INVENTORY.").  No hand is emptied for a
    two-handed weapon: the original's hud_click_hand swaps one hand and member_hand_usable blocks the other.
  - Items (pad_wheel_use, pad_use_hand): an item held is used with its hand's button (hud_click_hand(member, hand, 1)
    -> item_use_hand).  From the pack the hand is borrowed: an empty hand first, then a hand holding a shield or another
    item that is no weapon, then a weapon hand - of the hands without cooldown with which the button would use it (the
    member can act, member_hand_usable with the item in that hand: a two-handed weapon in the other hand rules a hand
    out); the item placed on the hand as for Weapons (the hand's item goes into the item's slot meanwhile), the button
    clicked, then put back - what is left of the item into its slot, the hand's own item back into the hand (the hand
    keeps the use's cooldown).  No such hand: the segment is dimmed, "NOT READY", A does nothing.  A direction is
    straight ahead: spell_pick_direction returns spell_direction_default (the party's facing) while g_pad_aim_ahead is
    set - the bearing spell_direction_of_click gives a click on the view's middle column; with step movement off the
    missile starts from the party's position as with the mouse.  The ending item (0x79), when item_relics_complete's
    test holds (all five relics), asks first: "END THE GAME? A: YES" on the line, A again uses it, any other button
    cancels; otherwise it is used at once (the game's story event 0x35).
  - Use (Y; src/game/world/interact.c pad_use_map): a tap (let go before `hold` steps) uses the one item of the Items
    wheel (PADU_SELF or PADU_AHEAD) held by a member who can act in the whole party; none or several: nothing.  Held
    `hold` steps (pad-hold, as A's): the Items wheel of the member who used an item last (g_pad_last_user, at first the
    first member present); a D-pad direction switches member; at the release the pointed item is used if the right stick
    still points (out of 640 of 1024), else nothing (centred: cancelled).
  - The wheel's buttons (pad_wheel_act): a D-pad direction opens that member's wheels on Weapons (no wheel open, the
    chooser closed), another direction switches member (the same wheel, page 1), the same direction closes a wheel the
    D-pad opened, B closes; LB / RB step pages and wheels round (pad_wheel_step); the right stick points
    (pad_wheel_point: the segment whose direction is nearest the stick's, from 640 of 1024 out; nearer the centre the
    segment stays pointed - A and the right stick are under the same thumb); LT / RT equip the pointed weapon into the
    left (hand 0) / right (hand 1) hand and the wheel stays open; A uses the pointed item and the wheel closes (not when
    nothing was used).  While a wheel is open A, LB, RB, B, the triggers and the D-pad are the wheel's, and a button the
    wheel took stays away from the interact machine until it is let go (no pick-up at the release of the A that used an
    item).  The right stick does not turn while a wheel is open.  The member of the last wheel action (an item used, a
    weapon put into a hand) is the pick-up's first choice too (docs/gamepad.md 6).
  - The pause option (g_pad_pause; setting pad-pause, default 1): while a wheel or the chooser is open the main loop
    holds the world as game_pause does - g_world_active 0 and the game clock stopped (clock_state_push(0)) - and per step
    reads the pad, acts on its buttons, hands the overlay over, redraws the party panels and the message line, keeps the
    step's pace (clock_wait_ticks) and its Space latch; nothing else of the step runs (no world step, no frame, no story
    event, no click of the mouse).  With pad-pause 0 the world runs on.  The options screen's eleventh line "Pad Wheels
    Pause" (its check box, drawn and clicked while a pad is connected: g_pad_present) changes it for the session; the
    setting is taken again only when its value changes.  FIX_B1124's world clock does not catch up the time held (its
    MAX_LAG rule, as after the game's pause).
  - The favourites (pad_fav_*; docs/gamepad.md 8): items have no identity in the save - a slot holds an item number,
    the identified flag is the slot's, charges are per kind of charged item (cmbt->item_charges by the item's sub), the
    contents of a container per container kind, a floor item is a number and a flag - so a favourite is an item number
    for the whole party (g_pad_fav, 512 bits): it follows the item between slots, members and the floor, and holds for
    every item of that number.  Kept in WORK\PADFAV.TXT beside SAVE.DAT: written by save_write after SAVE.DAT when a
    favourite is set or a file was read or written in this game (an emptied set replaces the file), read by save_read
    (a slot without the file: none); the slot copy (res_slot_copy, every file of WORK) takes it into SAVEnn and back.
    Text: the header line "RAVENLOFT PAD FAVOURITES 1", one line "item N NAME" per favourite in the order of the numbers
    (NAME for a reader only); read back, other lines and numbers out of range are skipped (slice 4's spell lines).  The
    DOS programs copy the file along and read nothing of it.  Until favourites can be marked (slice 5) the wheels show
    everything (the fallback); the developer's way is the file itself (or, in the tests, pad_fav_set / a poke).
  - The overlay (include/pf_overlay.h): two new kinds - PF_OVL_IMAGE, a picture of an image slot that pf_overlay_image
    filled (palette indices, w x h up to 64, a key colour; the platform draws it in the picture's palette, darkened for
    PF_OVL_DIM), and PF_OVL_TEXT, one line in the platform's 5 x 7 letters (pf_overlay_font, pf_overlay_text_fit); both
    whole or not at all (pf_overlay_clip).  The game describes a picture by the item's number (PADOVL_ICON; the main loop
    asks pad_icon_get - the item type's inventory icon, frame 0, de-planarised by pad_sprite_pixels - and keeps up to 16
    slots) and the line by PADOVL_TEXT (pad_overlay_label).  The wheel (padw_describe): a dim field behind the ring, the
    page's pictures on a ring of radius 22 columns / 44 rows (16 x 32 each, the hand buttons' size) round the member's
    portrait (its centre kept 32 columns from the picture's edges), the pointed one framed, the line at row 0x105 above
    the portraits, a dot per page of the member's wheels at row 0x18b - all in the bottom band, never over the 3D view.
  - Settings (docs/RUNNING.md "Controls"): pad-use (y), pad-left-hand (lt), pad-right-hand (rt), pad-pause (1);
    machine.h PFM_PAD_SETTINGS 19.
  - Tests: fx1131v (unit, hand-written: pad_wheel_point, pad_wheel_pages, pad_wheel_step, pad_use_map, pad_wheel_dpad,
    pad_wheel_centre, pad_wheel_seg_pos, pad_sprite_pixels, pad_scroll_spell, pad_spell_target, pad_fav_encode,
    pad_fav_parse; pf_overlay_clip's new kinds, pf_overlay_text_fit, pf_overlay_font), fx1131w (integration, game data,
    level 0, the real main loop with tests/fake/pad/pad3_fk.c's pad, at 64 bits: 24 cases - the potion and the wand used
    from the pack and a potion through a borrowed weapon hand each against the mouse's original operations (the item put
    into the hand, the hand button, the items put back: the same hit points, hands, slot, charges, cooldowns, missile) -
    and the favourites file through save_write / save_read), the SDL scenario pad3 (tests/sdl/pad3.txt: the Weapons
    wheel's overlay through the platform with its two 16 x 32 pictures, the world standing, a sword into the right hand,
    a potion used from the pack).  fx1131i resets the pad's state at each case (the D-pad of its cursor case now opens a
    wheel).
- Fourth slice (lane 6.L; docs/gamepad.md 5.3, 5.4, 8, docs/REFACTOR.md 6.7 "Status: 6.L"): the Spells wheel, Cast (B),
  the targets of spells and items, the spell favourites.  Every site native-only as before; the game's sites besides the
  pad's own blocks: spell_pick_monster and spell_cast_on_member answer the target the pad picked before the cast
  (src/game/spells/cast.c, g_pad_pick_monster / g_pad_pick_member - index + 1, 0: the picker waits for the mouse as
  before), spellpanel_click records the last cast of a memorised spell (src/game/ui/spellpanel.c, g_pad_last_caster /
  g_pad_last_spell - the mouse's casts too).
  - A member's spells (spellpanel.c pad_spell_left, pad_spell_build): the spell cells of struct party_member
    mage_spell / priest_spell [level][index] - memorised (SPELL_NOT_KNOWN: not in the book) and the copies left; the mage
    spells only when spellpanel_build_list shows them (no body armour, or an elf in elven chain).  The Spells wheel: the
    spells with copies left, level by level, in a level the panel's order (mage spell k, priest spell k); a member
    without caster bits (struct party_member caster, CASTER_*) has none, so LB / RB pass it by.  Spell number = (level -
    1) * 10 + index, + 0x50 for a priest spell (spellpanel_click's).
  - Who can cast (pad_caster_ready): the panel's own tests - caster bits, status below MEMBER_DEAD (spellpanel_toggle's
    and spellpanel_click's: a paralysed member casts, as with the mouse) - and his pair's panel not busy
    (pnl->spellpanel_busy_until[member / 2]: one panel for members 1 / 2, one for 3 / 4; set to the game clock +
    SPELLPANEL_BUSY_TICKS 0x40 by spellpanel_click after every cast; the mouse clears it by opening the panel for a member,
    spellpanel_toggle - the pad keeps the pair busy).  Measured (fx1131y tap.repeat, member.run): with the world running
    the busy time ends in the world step after the cast (the game clock went about 0x11a a step there); it lasts while
    the world is held (pad-pause), so a Spells wheel opened then shows the caster dimmed.
  - The cast (pad_spell_cast): what the mouse does on the panel - the caster's icon (spellpanel_toggle, when the panel
    is not open on him), the spell's level tab, the strip that scrolls the list (down / up), the spell's line, each by
    spellpanel_click at the point the mouse would click; so spell_cast, the copy spent ("CASTS", "THE INCANTATION
    FAILS"), the message and the busy time are the original's.  Then the panel as it was: closed again (the portraits
    redrawn), or open on the member it showed with his level and first line (the member's spell_level_shown /
    spell_first_shown, which the save holds, as before).  A direction is straight ahead (g_pad_aim_ahead, as lane 6.K's
    items: spell_pick_direction's step-movement answer - mode 1 the party's facing, mode 0 the view's middle column for
    Knock and Wizard Lock).
  - The targets (pad_spell_target, pad_item_target): nothing - at once; a direction - straight ahead; a member
    (spell_cast_on_member's spells) - the member pick: the portraits framed, those the spell may reach
    (spell_member_targetable with what spell_cast passes: Raise Dead any member not gone, Remove Paralysis a paralysed
    one, Neutralize Poison a poisoned one, Cure Disease a diseased one, Slow Poison - passed as effect 0x10 - and the rest
    a living one) lit with the mark of their D-pad direction, the others dim; a direction picks, A or B cancels; a monster
    (spell_pick_monster's spells, the staff) - the monster pick: the hostile monsters of the draw list on screen at a
    point of whose screen box the mouse's click (spell_monster_at_click) answers that monster, each framed in the 3D view
    (PADOVL_MARK); the one party_target_ahead finds (Attack's "ahead") is marked first, else the one nearest the view's
    centre (pad_focus_pick); D-pad left / right (members 1 / 4) or LB / RB step (column order, wrap), B confirms, A
    cancels; no monster in view (spell_view_has_monster false; lane 6.M, as the mouse): cast or used at once through the
    game's own path - spell_pick_monster's "no visible creatures upon which to cast this spell." and -1, so Slow, Hold
    Person (mage and priest), Hold Undead and Hold Monster are aborted ("THE SPELL IS ABORTED", nothing spent, the panel
    busy; a scroll goes back), Flame Strike and Ice Storm fail ("THE INCANTATION FAILS", the copy or the scroll spent),
    the staff spends no charge and takes its cooldown; monsters drawn but none the pick can offer (none hostile - the
    mouse's picker would wait for a click): the game's message, nothing cast.  The
    pick is open across steps; pad-pause holds the world during it; with the world running the list is made again each
    step (a monster that leaves the view: the next one, none: the message).  Every named spell of the game falls into
    one class (fx1131x: a direction 05 0a 0d 0e 0f 15 16 1c 28 35; a monster 18 19 1a 1f 29 5c 7a; a member 00 06 0b 17 20
    37 50 51 54 57 5a 5d 64 66 68 6e 71 78 7b 82; the other 123 numbers nothing).  Wizard Eye (0x21) asks for nothing
    (spell_wizard_eye moves the view ahead and back and returns; lane 6.K had it as a screen): its scroll joins the Items
    wheel too.
  - The Items wheel now holds the items that ask for a member or a monster: the scrolls of such spells (the reader's
    class rule, member_can_use_item: a mage scroll needs a mage, a priest scroll a cleric) and the staff (0x4f).  A uses
    one: its pick first (the item still in its slot), then pad_wheel_use as for every item - the hand borrowed, the hand
    button, the items put back.  Use tapped counts them: the one usable item held may be one of them (its pick opens).
  - Cast (B; setting pad-cast; src/game/world/interact.c pad_button_map - Use's machine): tapped, the last cast again
    (g_pad_last_caster / g_pad_last_spell) when he can cast it now (a copy left, not busy, alive): its pick if it asks for
    a target; else nothing.  Held `hold` steps: the Spells wheel of the last caster (none yet or gone: the first member
    with caster bits); a D-pad direction switches member; its release casts the pointed spell if the right stick still
    points (out of 640 of 1024), centred it cancels.  A D-pad wheel's Spells wheel casts with A and closes (a pick that
    opens replaces it, a cast with no monster in view closes it as any cast; a spell that cannot be cast now, or a monster
    spell with monsters drawn but none hostile: nothing, the wheel stays).
    B keeps its meanings elsewhere: it closes a wheel and cancels the pick-up chooser and the member pick (and confirms
    the monster pick); a B pressed there is used up - no tap, no hold until it is let go.
  - The overlay: the Spells wheel's segments are text items (PADOVL_TEXT with mark spell + 1: the main loop asks
    pad_overlay_text for the spell's short name, pad_spell_short - the initials of its words, at most three, a one-word
    name its first three letters; lane 6.V: replaced by the list of full names, pad_spell_short removed), dimmed while the
    spell cannot be cast; the line names the pointed spell and its
    copies ("x2"), "BUSY" / "CANNOT CAST", or the member and "SPELLS n/m" / "NO SPELLS".  The member pick: a frame per
    member present and the D-pad marks of those reachable, the line "SPELL: WHO? A: NO".  The monster pick: a PADOVL_MARK
    per monster (include/pf_overlay.h PF_OVL_MARK: a frame cut to the 3D view - the one kind that may lie over it), the
    marked one lit, the line "SPELL: B: CAST A: NO" ("B: USE" for an item).
  - The spell favourites (docs/gamepad.md 8, by kind as the items): a spell number for the whole party (g_pad_fav_spell,
    160 bits); a member who has memorised a favourite spell (with copies left) shows only the favourites on his Spells
    wheel, else all (the fallback).  In PADFAV.TXT after the item lines: one line "spell N NAME" per favourite (header
    unchanged, version 1: lane 6.K's reader skips these lines, and a file without them loads with no spell favourite).
    Marking them from the pad is the spellbook's (slice 6); until then the file is the developer's way.
  - The conjured weapons (Chill Touch 0x7e, Vampiric Touch, the Claws, the Cause Wounds, Harm, Flame Blade, Lich Touch,
    Magical Stone): spell_conjure_hand_item puts the item into a hand; Attack (section 4's rules) then swings it at a
    monster in reach - checked by fx1131y (conjure.attack), nothing new built.
  - Settings: pad-cast (b); pad-pause and pad-hold also govern the picks / B's hold; machine.h PFM_PAD_SETTINGS 20.
  - Tests: fx1131x (unit, hand-written: pad_button_map, pad_spell_short (until lane 6.V), every spell's pad_spell_target, pad_item_target /
    pad_item_spell of the scrolls and the staff, pad_fav_spell_encode / pad_fav_spell_parse with pad_fav_parse of a
    mixed file, pf_overlay_clip of the mark), fx1131y (integration, game data, level 0, the real main loop with
    tests/fake/pad/pad4_fk.c's pad, at 64 bits: 46 cases - a cast asking for nothing, a direction, a member and a monster
    each against its twin that clicks the spell panel with the mouse through interact_click's click boxes and answers the
    picker with the fake's auto click: the same copies, hit points, effects, monster flags, missile, busy, panel and
    message; the monster pick's step, the picks cancelled, no monster in view, Cast tapped three times, nothing left, Cast
    held (the last caster's wheel, not the first caster's), released centred, busy and dead casters dimmed, favourites
    and the fallback, the armour rule, a member the spell cannot reach, the scroll and the staff with their picks, Use
    tapped with a scroll, the conjured item and Attack, a pick with the world running, the panel put back, the panel's
    strip scrolled, B of the chooser and of a wheel casting nothing; the spell favourites through save_write / save_read
    and a file of lane 6.K; lane 6.M: no monster in view - Slow and Flame Strike from the wheel, a scroll of Ice Storm and
    the staff by Use's tap, each against its twin doing the mouse's clicks (the hand button for the items), Cast held and
    tapped, a scroll from the Items wheel -, a monster drawn but none hostile, three monsters: the one ahead marked first
    where another is nearer the centre, the step's side left and right), the SDL scenario pad4 (tests/sdl/pad4.txt: B held, the Spells wheel's short names through the
    platform, a Cure Light Wounds cast by B's release, its member pick holding the world, the member picked by the D-pad).
    fx1131v's expectation of Wizard Eye's target (0, was 4) and fx1131u's bad overlay kind (one past the mark) changed
    with the code.
- Fifth slice (lane 6.N; docs/gamepad.md 7, 8, docs/REFACTOR.md 6.7 "Status: 6.N"): the inventory screen.  Every site
  native-only as before; the game's sites besides the pad's own blocks: inventory_loop calls the main loop module's step
  of the pad once per pass (g_pad_screen_step, src/app/code2/main.c pad_screen_step; 0 without the switch's app), starts
  the screen's highlight (pad_inv_begin) and, when the screen is left, uses up the buttons still held for the 3D view
  (pad_ui_after_screen: B that left is no Cast, Back does not open it again) - also when the mouse opened the screen.
  - How the screen works (checked in the code, src/game/ui/inventory.c): inventory_loop runs its own loop (the clock
    state pushed: the world stands) until g_ui_screen is not 1; ui_click_dispatch hands the mouse's clicks to
    inventory_panel_click (row x, column y of the 320 x 400 picture; the four member panels are columns of 0x50, the
    description bar runs across at row 0x62).  Per member: the name bar (rows 0 .. 0xf: party_swap_members, which then
    waits for a second click), the portrait box with the status icons (their screens wait for a click), the sheet / pack
    button (rows 0x45 .. 0x60, columns 0x39 .. 0x4d: left this member, right all), the paper doll (inventory_click_doll:
    with an item carried member_doll_slot_for_item picks the slot from its class - ring and hand by the column, the
    left half ring 0 / hand 0 -, body armour refused to a pure mage and a thief; with nothing carried the first of the
    ten hot spots g_doll_hotspots_medium / _small - 10 per race size, the gloves twice - that holds the point and an
    item), the open container window of the off hand (inventory_click_container, rows 0xdb .. 0x11f: container_window_accepts
    by kind, container_exchange_fits by weight), the pack grid (inventory_click_pack_grid: rows 0x129 .., 3 x 4 slots;
    inventory_swap_hand_slot - a carried item clicked on a container in the pack goes inside, container_put_item; the
    spell book scribes a mage scroll; the quest pieces; the spell items 0x7e .. 0x86 never leave).  A right click that
    no handler takes ends the screen (eng_mem_free of the bar, view_redraw_screen); the carried item stays on the cursor
    (the mouse's rule: the screen keeps nothing).  The D key (0x44) drops the carried item with floor_item_drop(0x80, ...,
    thrown 1): 1.5 cells ahead at the party's facing + 10 degrees (column 0x80 against the middle 0xa0), at the party's
    position when blocked.  The 3D view's click with a carried item where nothing takes it throws it
    (thrown_item_throw, column - 0x20; its flight is made at once by thrown_item_launch: the item lies where it fell).
    There is no cursed-item rule in the code (nothing refuses taking an item off).
  - The highlight (pad_inv_layout, pure on the hot spot tables): per member who is there his name bar, and while his
    panel shows the pack the ten hot spots - each at the point nearest its box's centre that the click gives to it (in no
    box before it in the table, not in the open container window: with a window open the right ring is under it and no
    target, the left ring's point is at the panel's edge, the hand and body boxes are framed above the window) -, the
    window's slots and the twelve pack slots; on the sheet his name bar alone.  pad_inv_nav (pure): the nearest target in
    the pushed direction within a cone (the distance along plus twice the distance across, a column counting two rows;
    across at most twice along), none: it stays; pad-doll-order 1: up / down from a paper doll slot to the one ranked
    before / after (head, amulet, body, key / quiver, gloves, left hand, right hand, left ring, right ring), past the ends
    the nearest target outside his paper doll.  The D-pad, else the left stick out half way (its larger axis); at the
    edge, then pad-step-delay / pad-step-repeat as a held stick in step movement; not while A is held.  LB / RB: the same
    place in the previous / next member's column (else his name bar), round the members who are there.
  - The actions, each the click a player makes (padi_click: inventory_panel_click with the click ring's rectangle reset,
    as ui_click_dispatch): A tapped (pad_ui_map, the interact machine of slice 2) lifts the highlighted item, places or
    swaps the carried one (nothing carried and an empty place: no click - a click there could reach a hot spot behind);
    A on a name bar lifts the member (g_panel_selected and his panel redrawn, as party_swap_members' first click), the
    D-pad / LB / RB move along the four name bars, A puts him there (party_swap_members' second half: party_members_swap,
    the sheet modes, the open container windows, the panels; the same bar: put back), B / Back cancels.  A held `hold`
    steps on an item: the give chooser (the members' columns framed with their D-pad marks); a member's direction - his
    first free pack slot (none: "NO ROOM"), the item lifted and placed there by the two clicks; A released or B cancels.
    X: a pack or window item lifted and clicked onto the paper doll (column 0x10 - the left ring / hand - unless the left
    one is taken and the right one free: 0x40); what it replaced (or the item itself when refused: "CANNOT EQUIP") clicked
    back into the slot it came from, else into a free pack slot; a paper doll item into the member's first free pack slot
    (none: "NO ROOM IN THE PACK", nothing lifted).  Y: pad_fav_set of the highlighted item's number (the carried one's
    when one is carried).  LT: the item lifted if none is carried, then the D key's floor_item_drop.  RT: lifted, the screen
    left by the right click, then the view's thrown_item_throw at the middle column (0x80) and the cursor emptied.  R3 /
    L3: the sheet button of the highlighted member, left / right click.  B / Back: a carried item back to the place the
    pad lifted it from if that is empty (a paper doll slot: clicked there, the class decides as for the mouse), else into
    the first free pack slot of the highlighted member, then of the others; with no room "NO ROOM: LT DROPS, B LEAVES",
    and a B while the message shows leaves with the item on the cursor (in the 3D view slice 2's A puts it away).  With
    nothing carried B / Back leave (the right click at the portrait).  The status icons are no targets: their screens wait
    for a mouse click in loops of their own (mouse_poll_buttons) - slice 6.
  - The overlay (pad_inv_describe, pad_inv_label): a dim field and the line over the description bar, the frame round the
    highlighted place (dim on an empty one), the carried item's picture at the highlight while the cursor is hidden for
    the pad (a mouse move shows the game's cursor with it again), the chooser's frames and marks, the party order's frame,
    a star (PF_OVL_STAR) on every item of a favourite number in sight.  The screen is no 3D view: its overlay items are
    `screen` items (include/pf_overlay.h; pad_overlay_screen), which pf_overlay_clip cuts to the picture alone - a mark
    (PF_OVL_MARK) is none there; the 3D view's rules are unchanged.  PF_OVERLAY_MAX 96 (the stars).
  - The left and right hands: hand 0 / ring 0 are the paper doll's left side (the panel's left half), which the Weapons
    wheel's LT fills (pad_wheel_equip hand 0): the line says "LEFT HAND" for slot 14 as the wheel does.
  - Settings: pad-inventory (back), pad-sheet (rs), pad-sheet-all (ls), pad-doll-order (0); X, Y, LT, RT are the attack,
    use, left-hand and right-hand buttons; machine.h PFM_PAD_SETTINGS 24.  The SDL lock step's script gets a service point
    at each pad read (padto; pad, peek, poke and overlay lines run there too), so that a script works inside the screen's
    own loop.
  - Tests: fx1131q (unit, hand-written: pad_inv_layout for both races, with a window and on the sheet; pad_inv_nav's
    moves, its cone and the fixed order; pf_overlay_clip of screen items and the star), fx1131r (integration, game data,
    level 0, the real main loop and the screen's own loop with tests/fake/pad/pad5_fk.c's pad, at 64 bits: 35 cases - lift
    and place, quick equip to the left and the right hand and with a swap, unequip, give, drop, throw, the party order and
    the class rule's refusal, each against a twin that does the mouse's clicks on the screen (the D key's drop, the
    right click and the view's click for the throw, the order's second click by the fake's auto click): the same party
    records, carried item, floor items, missiles, container windows, sheet modes and container contents when the screen
    is left; the screen held (game clock), its overlay anywhere, moves, the chooser cancelled, favourites and stars, the
    sheet buttons, put back, the mouse's carried item stowed, no room, the container window, B after the screen no Cast,
    the fixed order, the stick's repeat, Back leaving, LB / RB, the D-pad while A is held), the SDL scenario pad5 (tests/sdl/pad5.txt: Back, the
    overlay on the screen, lift, move, place, the star, B).
- Sixth slice (lane 6.O; docs/gamepad.md 2, 8, 9, docs/REFACTOR.md 6.7 "Status: 6.O"): every other screen.  The game's
  screens are loops of their own that wait for the mouse or a key; the engine's input layer gives them the pad as the
  mouse and the keyboard they wait for (include/engpad.h, src/engine/input/events.c's native-only block), so that every
  action is the screen's own click or key.  Every site native-only (`#if FIX_B1131 && !defined(__WATCOMC__)`); the engine's
  sites: mouse_poll_buttons (CODE.2) and cursor_poll_buttons (CODE.1) take the pad's buttons from g_epad_buttons_hook,
  sys_poll_quit (both) steps the pad through g_epad_service_hook (both pointers 0 in a test that does not link events.c:
  tools/fixes.py NATIVE_ONLY's zeroed data), the film player and the message box push their screens; the per-program
  helpers mouse_pad_place (the pointer the screens read put at a place as the mouse callback moves it, the cursor not
  drawn: cursor_set_suppressed - CODE.1 has no suppression: its cursor is seen), mouse_pad_queue (CODE.2: ui_click_push)
  and mouse_pad_buttons (the pointer record's buttons) in src/engine/input/mouse.c.
  - The waits: with no screen pushed a wait for a mouse button (a "click to continue": a message, a page of speech, a
    remark, a picture, a document, a status icon's screen, the game over) gets A as the left button and B / Back as the
    right one.  The buttons held when a wait begins after the main loop's step, or when a screen is pushed or popped, are
    used up until let go (the press that opened it is no click in it).  The main loop, at its next pad read after a wait
    read the pad (g_epad_waited), takes the pointer the pad placed for its own (pad_cursor_seen: no "mouse input") and uses
    up the buttons held (pad_ui_after_screen; the inventory's step pad_inv_after_wait).
  - A screen pushes its description (struct epad_screen): EPAD_CLICKS - its targets (id, frame, click point, flags) come
    from its function at every step; the D-pad or the left stick past half way moves the highlight to the nearest target
    that way (epad_nav: as pad_inv_nav without the doll order; `list` screens step through their targets in order: the
    options, the answers up / down, the menu bar left / right), held it repeats after pad-step-delay and every
    pad-step-repeat steps (in ticks, two a step, and never before eight reads of the pad: a wait polls far more often than
    the clock ticks); the pointer is put on the highlight's click point, so that the screen's own hover feedback follows
    (the menu bar's entry, the answer's colour, the title menu's entry, the face cards); A is the left button there while
    held (EPAD_T_DRAG: left / right then move the pointer along the frame - the options' sliders, dragged by their own
    loops), B is the screen's way out (EPAD_BACK_RIGHT the right button, _TARGET a target clicked, _AWAY the pointer put off
    a strip, _KEY a key), a target's own button clicks it (the automap's right stick and LB / RB), the buttons left go to the
    screen (`extra`: the spellbook's Y).  A screen that polls the mouse is stepped by its polls only, not by sys_poll_quit
    (a press read while it does other work - a level written, a picture drawn - would be lost).  EPAD_QUEUE (the automap,
    whose loop takes the click ring): A queues the left click at the target (held on a scroll edge: again as a held
    direction repeats), B a right click on the map.  EPAD_KEYS (films, the intro, the rest, the message box): the buttons
    are keys pressed as the keyboard presses them - pf_host_key, make at the press, break at the release (Esc for B and
    Start; the message box's Y / N, a note's space).  EPAD_TEXT: the letter grid (below).  EPAD_PLAIN: a click to continue
    over a screen whose highlight waits (a page of speech over the answers).  EPAD_POINT: a free point and the pointer
    record's buttons (the magnifying glass).  The highlight is a frame of the overlay (`screen` items); the screen's own
    items (the spellbook's stars) are added; a text entry's grid is drawn there; nothing is drawn into the game's picture.
  - The screens (each the screen's own click targets, from the code): the menu bar (game_menu: its eight entries; Start
    opens it - the pointer put into its strip and g_menu_request, as the mouse at the top edge; B / Start leave the strip),
    the options (options_screen: the eleven rows, the toggles' check boxes, the three sliders at their handles; B its right
    click - step movement is the screen's own tenth row, "Pad Wheels Pause" the pad's eleventh), the confirmation
    (ui_confirm_dialogue: the lower button - 1, yes - first, B the upper one), the save and load screens (the ten slot
    buttons; B the right click; a save's name on the letter grid), the dialogue (dialogue_answer_menu: the answers, B its
    right click - the menu left, the script runs to its end; dialogue_choose_member_to_drop: the portraits not greyed, no
    way out), the spell memorisation (spellbook_menu: the member buttons, "done", every shown spell's [-] and [+]; B "done";
    Y marks the highlighted spell a favourite - pad_fav_spell_set, the spell number of lane 6.L - and a star follows the
    spell's name), the automap (its button rectangles; the right stick the scroll edges, LB / RB the levels; LT opens it from
    the 3D view; the add-note mode a free point over the map two cells a step, the note's text on the letter grid, B the
    add button; the delete mode the notes in sight, B the delete button), the rest (B / Start its Esc), the films (B / Start
    their Esc), the intro's cards (Esc), the title menu (its four entries; no way out but "quit"), the manual's word check
    (the letter grid), character creation (CODE.1: chargen_wait_choice's and the face screen's cards - the offered ones,
    the review's three, the stat card's lines while the abilities are edited, the accept card of the class and face
    screens, the foot card; B the foot card; the name on the letter grid with B as Backspace: Esc leaves character
    creation), the magnifying glass (the lens moved by the D-pad, A / B end it), the engine's message box (the quit
    prompt: A Y, B N), the inventory's status icons (load, ailments, effects: targets of lane 6.N's highlight now, A clicks
    them, their screens' waits end by A or B).  RT in the 3D view presses the T key while held (the main loop's time of
    day), LT opens the automap (both only with no wheel, pick or chooser open: there they are the hands).
  - The letter grid (EPAD_TEXT; pure parts epad_grid_cells / _label / _scan / _place): ten columns of the keys the game
    takes - A .. Z, 0 .. 9, - . , ' (the punctuation of the key table g_kbd_code_table that needs no shift) - and a row of
    SPACE, DEL, OK, ESC; the D-pad moves (round each row), A presses the cell's key (the scan code whose code is its
    character), X Backspace, Y space, Start Enter, B Esc (or the screen's b_scan: CODE.1's name).  Below or above the
    edited place.  The platform's on-screen keyboard is not used (a decision): SDL has one only on some systems (a
    phone, a Steam Deck in its game mode through Steam), it types into a text field the game does not have, and no headless
    test can drive it; the grid works everywhere and types the game's own keys.
  - The items that open a screen are on the Items wheel now (pad_wheel_kind: PADU_SCREEN - the documents, the magnifying
    glass, the automap's item): their screens take the pad.
  - Settings: pad-menu (start; RAVENLOFT.INI / --pad-menu), machine.h PFM_PAD_SETTINGS 25.  The SDL lock step's script:
    `padby N` (the N-th pad read from here: the screens read the pad at every poll), `shot NAME` (a picture, debugging),
    pad / overlay lines also in CODE.1 at its pad reads.  The integration fakes of lanes 6.H - 6.N set g_epad_off (their
    readers model the main loop's and the inventory's pad only).
  - Tests: fx1131s (unit, hand-written: epad_nav's moves, cone and axes; the letter grid's cells, labels, scan codes and
    places), fx1131q (6.N's, with the status icons), the SDL scenarios of pad6 (tests/sdl/pad6*.txt, all with the pad
    alone): a whole dialogue (talk, the answers, a page of speech, the menu left), a save named on the letter grid and its
    load through the menus, the options' step movement / the automap / the time of day / a status icon's screen, the
    spell memorisation against its twin by the mouse's clicks (the same count) and a spell favourite, a document from the
    Items wheel, A on a picture (level 1), and a party of two made in character creation (CHARS written, exit 0a).
- Lane 6.R (docs/gamepad.md 6, docs/REFACTOR.md 6.7 "Status: 6.R"): A acts on a switch or a door only when it is aimed
  at, and LB / RB step the focus only with the marker on.  The owner, after lane 6.Q: "only when aimed, and drop LB / RB
  stepping" - every enabled switch was a focus candidate whether or not the wall's picture shows it (nothing in a
  switch's data tells a hidden one: the difference is the wall's texture), so tapping A along walls pressed secret
  buttons that a mouse player has to find by pointing at them.  A switch or a door is a candidate only when a point of
  its hit area (the switch's hit rectangle of interact_click_switch, the door's leaf) lies in a view column within the
  setting pad-aim (RAVENLOFT.INI / --pad-aim N, 0 .. 128, default 28; include/pf_pad.h PF_PAD_AIM and `aim`, machine.h
  PFM_PAD_SETTINGS 27; the game's g_pad_aim, pad_aim_setting at every pad read) of the view's two middle columns 0x7f,
  0x80 (pad_aim_cut: the object's seen columns cut to that band; the point searched from the middle outwards inside it);
  with the marker on or off.  Doors get the rule too: some doors are drawn with plain walls' textures (levels 12 - 14).
  The other candidates (floor items, talk targets, clickable fixtures, wall pictures, locks - all visible) keep the
  nearest-to-centre rule, and an aimed switch or door competes with them by it.  The default 28: every switch position
  measured on the game's data is aimed facing its wall in step movement (one cell ahead, or for the few switches at the
  side of their texture two cells ahead), and a side wall's switch or door seen while walking past along a corridor's
  middle stays 17 columns outside the band (docs/REFACTOR.md "Status: 6.R" has the measurements).  Without the marker
  LB / RB do nothing in the 3D view (pad_ui_act; a stepped focus is dropped too); with pad-marker 1 they step as before;
  their jobs on the wheels, the inventory, the automap and the picks are unchanged.
  - Tests: fx1131u (pad_aim_cut against hand-written spans: ahead, a texture's side, two cells ahead, side walls, both
    edges of the band, tolerance 0, negative, all); fx1131i (64 bits, the game's data): the switch cases at an angle
    stand where the switch is aimed (their checks kept), new cases - the switch turned away from (25 and 42 degrees: no
    candidate, A changes nothing), the band's edges by the setting (pad-aim 34 / 33 to the right, 21 / 20 to the left),
    walking past a side wall's switch along the corridor with A tapped (never a candidate, never pressed), a floor item
    taken instead of the switch beside it, LB / RB without the marker (the focus stays, A takes the middle item), the
    door of level 1 turned away from (both sides); focus.several runs with pad-marker 1 (LB / RB step as before).  SDL
    pad2 reads the game's pad-aim back (28 by default, 40 from RAVENLOFT.INI).
- Lane 6.Q (docs/gamepad.md 6, docs/REFACTOR.md 6.7 "Status: 6.Q"): the focus marker is not drawn by default.  The owner,
  after playing: the marker on things to interact with gave away secret buttons (an enabled switch is a focus candidate
  wherever it is, hidden in the wall's picture or not - the original's mouse cursor never changes over a switch).  Setting
  pad-marker (RAVENLOFT.INI / --pad-marker 0|1; default 0: never drawn; 1: drawn as lane 6.J built it), include/pf_pad.h
  PF_PAD_MARKER and `marker`, machine.h PFM_PAD_SETTINGS 26; the game keeps it in g_pad_marker (pad_marker_setting, at every
  pad read of the main loop) and pad_focus_draw draws nothing without it (g_pad_marks_drawn counts what it draws, for the
  tests).  The focus list, the focus rule, A, LB / RB and hold A's chooser are the same with the marker or without it;
  the spell target marks of the picks (lane 6.L) and the inventory's highlight are not this marker and stay.  What still
  tells the focus without the marker (not changed; docs/REFACTOR.md "Status: 6.Q" lists it): A acts on whatever is in
  focus, a hidden switch too - tapping A at walls finds secret buttons; hold A opens the chooser only on a floor item.
  - Tests: fx1131i's cases record per step whether the marker is on the page on screen at the focus point (drawn once
    more there it changes nothing); every case of the default checks it never is and that none was drawn, marker.on
    (pad-marker 1: on screen, A takes the potion), marker.off (the default: not on screen, A takes the same potion) and
    marker.off.switch (not on screen, A flips the switch).  The SDL scenario pad2 runs twice: the default (no marker
    drawn) and RAVENLOFT.INI's `pad-marker 1` (markers drawn, the picture with the potion in focus not the default's); both
    pass lane 6.J's checks (the chooser, its cancel, the potion picked up).
- Lane 6.P (docs/REFACTOR.md 6.7 "Status: 6.P"): the sixth slice's test gaps closed; five defects of the slice fixed.
  - An idle pad no longer takes the pointer from the mouse on the game's screens (docs/gamepad.md: the mouse keeps working
    next to the pad).  As built in 6.O every poll of a screen put the pointer back on the pad's highlight and kept the cursor
    hidden: with a pad connected, a mouse click on the menu bar, the options, the answers ... acted on the highlight.  Now the
    pointer is the pad's at a screen's first step and at pad input only (src/engine/input/events.c `place`), and a pointer
    the mouse moved shows the cursor again (src/engine/input/mouse.c mouse_pad_idle).
  - The magnifying glass answers the pad: src/game/items/use.c included fixes.h only below its lens code, so FIX_B1131 read
    as 0 there and the lens's pad code was never compiled - the lens could be neither moved nor left with the pad.  tools/
    fixes.py check now fails a test of a switch before #include "fixes.h".
  - RT held when a screen ends no longer shows the time of day in the 3D view (pad_ui_after_screen's mask; a press in the
    view still does), as B, Start, LT and Back already were used up.
  - The automap's delete mode deletes a note one narrow letter wide ('.', 'I': 2 pixels) with the pad: its click lies one
    column into the note (two columns in fell outside the original's strict hit test).
  - Not changed (as built, like the keyboard): a film reads its Esc only at a frame's end - B or Start must still be held
    then (a short tap between two frame ends is lost, as a short Esc is).
  - Tests: fx1131s (the machinery against a scripted pad, one line per step), fx1131t (integration, fake backend, 64 bits: a
    click to continue, the menu bar's Options with a check box and a slider dragged, the confirmation, a dialogue's answers
    and its B - each against the mouse's input), the SDL scenarios pad7* (the buttons held when a screen ends, the options
    list's other axis, the rest by B and Start against the Esc key, the quit prompt, the game over against the click, the
    ending film and credits, the intro by B / Start, the magnifying glass, the automap's notes with a save and a load
    against the mouse and the keys, a narrow note, the mouse next to an idle pad).
- Lane 6.V (2026-12-23, the owner after playing; docs/REFACTOR.md 6.7 "Status: 6.V"): Use back on Y and the inventory's
  sheet on R3; the wheels pointed with the left stick (or the right one, whichever is pushed further), the sticks neither
  walking nor turning while a wheel is open (also with `pad-pause 0`) and, after it closed, not until both are back in
  the middle (src/app/code2/main.c: a release that used the pointed item left the stick out and the party stepped); a
  game screen ignores a left stick held when it began until it is back in the middle (src/engine/input/events.c).  The
  Spells wheel is a list of the spells' full names with their copies (" xN" for N > 1), eight to a page over the
  portraits: pad_list_step (pure) steps the highlighted line with the stick - down from none to the first line, up from
  the first to none, held again after 4 steps then every 2, waiting for the middle after the list opened or changed
  member, page or wheel -; Cast let go casts the highlighted line wherever the stick is.  The list lines are text items
  with mark line + 1 (pad_overlay_text); pad_spell_short, the ring's initials, is gone, and the main loop compares the
  texts it hands over, not only the marks.  The highlighted line keeps its colour (dimmed when it cannot be cast) and is
  framed.  Every dim fill is a dark backdrop now (sdl.c: black at 170 of 255), and the line above a wheel or a pick
  (pad_text_backdrop: as wide as its letters can be drawn) and the D-pad marks of the chooser and the member pick get
  one.  Tests: fx1131x (pad_list_step's steps, ends, repeat, wait, sideways and short pushes, an empty list, a line
  beyond the list; pad_text_backdrop), fx1131y (the programs reach a spell's line with the stick, `nJ`; the list's lines,
  the framed line, the line stepped back to none and released, the stick in an open wheel walking nothing with
  `pad-pause 0`), fx1131w (run.mode: no walk, no turn with the wheel open, no step after its close until the stick came
  back), fx1131i (the chooser's six items), the SDL scenarios pad4 (the list through the platform, the left stick),
  pad2 (the chooser's backdrops) and pad7m (the lens's pointer: the stick that pointed at the glass held on).
