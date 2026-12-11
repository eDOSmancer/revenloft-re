# Fixes of original defects (phase 6)

The fixes of entries of the defect register (docs/refactor/original-bugs.md), each behind its own switch `FIX_<id>` of
include/fixes.h, off by default (docs/REFACTOR.md 6.7, "Status: 6.A"; the mechanism: tools/fixes.py).  The default
build is the original's behaviour; `make FIX=<id>,...` (or `FIX=all`) builds with the named fixes on - DOS (Watcom,
`OW2=1`), the host build (`HOST=1`) and the SDL program (`SDL=1`) - and `make test FIX=...` / `make test HOST=1 FIX=...`
/ `make sdl-test FIX=...` test it.  Per switch: what the original does, the evidence, what the fix does, and which tests
change: its own test (tests/fixes.txt, expected values written by hand in tests/expected-fix/) and the tests of the
manifest that pin the original behaviour and therefore differ with the switch on (tests/fix-expect.txt).

None of these fixes changes the layout of a save or level file, the frame rate or the game's rules beyond the defect
itself; which of them a release turns on is the owner's decision.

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
