/* The switches of the fixes of original defects (phase 6: docs/REFACTOR.md 6.7, docs/fixes.md; tools/fixes.py).
   One switch per entry of the register docs/refactor/original-bugs.md (its column `fix`), FIX_<id>, 0 here: the
   default build is the original's behaviour.  A source file with a fix includes this header and keeps the original
   text in the #else branch of `#if FIX_<id>`.  A FIX build (`make FIX=B144,...`, `FIX=all`) turns switches on in the
   copy of this header that it gives the compiler; nothing defines them on a command line (`make fix-check`). */
#ifndef FIXES_H
#define FIXES_H
/* B099 pf_mem_free (both programs; CODE.1's twin is B015): the null test on the pointer, not on the header address */
#ifndef FIX_B099
#define FIX_B099 0
#endif

/* B017 res_font_load (CODE.1): the quit flag starts at 0 */
#ifndef FIX_B017
#define FIX_B017 0
#endif
/* B035 rest_party: no healing answer unless the prompt is asked */
#ifndef FIX_B035
#define FIX_B035 0
#endif
/* B050 spell_view_has_monster: the scan stops at the count */
#ifndef FIX_B050
#define FIX_B050 0
#endif
/* B058 party_award_xp: nothing awarded when no member can act */
#ifndef FIX_B058
#define FIX_B058 0
#endif
/* B068 story_dissolve_fixture_4e: the records behind the removed one move up, the count goes down */
#ifndef FIX_B068
#define FIX_B068 0
#endif
/* B097 res_font_load (CODE.2): the quit flag starts at 0 */
#ifndef FIX_B097
#define FIX_B097 0
#endif
/* B139 interact_click_switch: the scan ends at the terminator 0xffff (also B900) */
#ifndef FIX_B139
#define FIX_B139 0
#endif
/* B144 floor_item_drop: the count stays at 300 */
#ifndef FIX_B144
#define FIX_B144 0
#endif
/* B200 spell ray fan: no record (and no damage) in a cell once the missile table is full */
#ifndef FIX_B200
#define FIX_B200 0
#endif
/* B201 spell ray fan: the monster loop stops at n_monsters */
#ifndef FIX_B201
#define FIX_B201 0
#endif
/* B202 story_possess_member: nobody marked when no member qualifies */
#ifndef FIX_B202
#define FIX_B202 0
#endif
/* B204 spell ray fan: positions left of / above the map are outside it */
#ifndef FIX_B204
#define FIX_B204 0
#endif
/* B500 spellpanel_click: a line above the first is no click */
#ifndef FIX_B500
#define FIX_B500 0
#endif
/* B1064 pf_key_peek / pf_key_wait (both programs): scan codes past the 89-entry table have the code 0 */
#ifndef FIX_B1064
#define FIX_B1064 0
#endif
/* B1084 spell_play_fx: the final copy's row starts as member who's */
#ifndef FIX_B1084
#define FIX_B1084 0
#endif
/* B1122 the random generator (CODE.2; lane 6.C): drawing seeds and consumes a generator of its own; the game's is seeded
   only at start-up (and on CODE.1's roll screen), never from the clock in the monster code (docs/fixes.md: the sites) */
#ifndef FIX_B1122
#define FIX_B1122 0
#endif

/* B1123 the interrupt handlers (timer, keyboard, the mouse callback's button part) only record events into one ring;
   the main side drains it and applies the handlers' logic (src/engine/input/queue.c) */
#ifndef FIX_B1123
#define FIX_B1123 0
#endif

/* B1124 the world steps on a fixed clock at the original rate (one step per 2 ticks) whatever the frame rate; a step
   whose iteration is behind runs without a frame, at most 4 in a row (src/game/world/frame.c; lane 6.E) */
#ifndef FIX_B1124
#define FIX_B1124 0
#endif

/* B1125 a redraw asked by the game's rules (world_step_and_render's callers but the main loop) does not run the world
   step; the main loop's frame is world_step_frame (src/game/world/frame.c; lane 6.E, the owner's balance decision) */
#ifndef FIX_B1125
#define FIX_B1125 0
#endif

/* B1130 (an enhancement registered as a switch, lane 6.G; docs/fixes.md "B1130"): the SDL program draws the 3D view at
   the display's rate between the world steps of FIX_B1124, the camera interpolated between the last two steps (one step
   behind); the world keeps its fixed clock.  Native builds only (the host and SDL builds, whose ray caster is the C
   reference): the DOS builds compile the original text with the switch on.  Needs FIX_B1122 and FIX_B1124. */
#ifndef FIX_B1130
#define FIX_B1130 0
#endif
#if FIX_B1130 && !(FIX_B1122 && FIX_B1124)
#error FIX_B1130 needs FIX_B1122 (a generator of the drawing) and FIX_B1124 (the world on a fixed clock)
#endif

/* B1131 (an enhancement registered as a switch, lane 6.H; docs/fixes.md "B1131"): the party is controlled from a game
   pad without a cursor - the left stick walks / sidesteps, the right stick turns (speeds proportional to the
   deflection), one Attack button makes every member whose hand is ready attack where an attack can reach (melee with a
   monster in reach, ranged with a hostile visible ahead).  Native builds only (the SDL direct program reads the pad;
   every other platform answers "no pad"): the DOS builds compile the original text with the switch on. */
#ifndef FIX_B1131
#define FIX_B1131 0
#endif

#endif
