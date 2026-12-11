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
