# Phase 4 lanes: the partition of the work (docs/REFACTOR.md 6.5; procedure docs/refactor/phase4-rules.md)

All of phase 4 split into lanes that run in separate worktrees, each lane a file set (or, for the type lanes, a
symbol set) sized for one agent session of a few hours. The machine-readable form is docs/refactor/phase4-lanes.csv
(lane, classes, files, functions, prereq, note): `make phase4-work` assigns every row of docs/refactor/phase4-work.csv
to the first lane that matches it (tools/refactor/phase4work.py lane_of), so each lane's work list is
`grep ',4.S9$' docs/refactor/phase4-work.csv`. Counts below are of tag phase3 + the pilot (`make phase4-status`,
2026-11-20): 760 STANDIN marks by standins.py (911 lines with the word), 455 multi-type symbols in 2323 declaration
items (decls.py's rule on the current sources; docs/refactor/multitype.csv with 411 is older), 260 view marks + 535
name views + 70 cross-object accesses, 197 pointer / int casts (gcc64), 250 own C library declarations.

## Order (waves) and concurrency

    wave A  4.T0  ->  {4.T1, 4.T2a, 4.T3a}  ->  {4.T2b, 4.T3b}  ->  4.T3c  ->  4.T4        headers first: types
    wave B  4.S1..4.S18, 4.D, 4.H  (all concurrent; 4.S2 after 4.S1)                       stand-ins and views per module
    wave C  4.M1                                                                           moves per reclass.csv
    wave D  4.V1 || 4.V2 || 4.V3                                                           pass-throughs -> services
    wave E  4.G1 || (4.G2 -> 4.G3 -> 4.G4)                                                  state
    wave F  4.U1 || 4.U2 || 4.U3 || 4.U4                                                    rule / UI splits
    wave G  4.R1, then 4.A1, then 4.X1                                                     renames, layout stand-ins, exit
    any time: 4.C1 (C references of the remaining assembler routines; asm + new cref files only)

Why this order: the type lanes change declarations in headers that almost every file includes and the declaration
lines at the top of almost every C file; a stand-in lane that runs at the same time would conflict on those lines
and, worse, rewrite code against types that are about to change. Inside wave A the lanes own disjoint headers (by the
symbol's area, names/*.csv column `area`); they still edit declaration lines of the same C files, so at most three
run at once and the integrator merges after each group (conflicts there are declaration lines: mechanical). Wave B
lanes own disjoint file sets and run concurrently (the shared files of both programs are in exactly one lane). Moves
(C) come after B because a moved function that a B lane is rewriting would conflict; they are b4-neutral where the
code does not change. Services (D) and state (E) change interfaces many functions use and need the natural-C bodies
of B. The rule / UI splits (F) need the state of E (3.11's deferred functions write UI state). Renames (G) are pure
token changes and go last so that no open lane has to follow them; 4.A1 frees the data layout (fitted BSS names,
filler, farproc.h, xib.asm, db / org lines) once no code depends on the original layout any more; 4.X1 is the exit
check (no mark, no cast view, no warning at the highest level, docs/REFACTOR.md 6.5 exit).

## Lanes

Sizes: F = functions with marks in the lane's files (an upper bound of the functions that change), marks = the rows'
counts by class (tie / copy / other = expression forms; view = STANDIN views + name views + cross-object; cast =
retyping casts + ptr-int). Difficulty from the pilot (section "Calibration"): low = mostly views and casts in class
1 / 2 functions with unit tests; medium = expression forms in large functions or class 3 functions certified by
heavy seeded tests (mutation runs of 30-60 s per jump); high = device code, interrupt-shared state, or functions
only an integration run reaches.

| lane | files / symbols | F | marks (classes) | prereq | tests that guard it | difficulty |
|---|---|---|---|---|---|---|
| 4.T0 | include/ (all headers): self-contained headers (11 arrays of undefined structs), explicit `#pragma pack(1)` around the 80 structs whose layout depends on -zp1, numeric open flags (11) | - | 108 | - | whole suite (headers reach all); pfile, lx1; b4 | low |
| 4.T1 | multi-type symbols of area platform* / res* / lib*: one declaration in pf_*.h / res headers | 119 sym | 613 decl items | 4.T0 | b4; pfile, mem1, strm, res2, vga2, vga3, mlib1, mres, evict1 | medium |
| 4.T2a | multi-type, engine drawing / text / cursor / colormatch | 88 sym | 408 | 4.T0 | b4; gfx, text, text1, mlib1, mlib2, pal2, mdraw, scale | medium |
| 4.T2b | multi-type, the other engine areas (core, audio, view, ui, cine, input) | 84 sym | 424 | 4.T2a | b4; snd, sys1, sys2, time1, mdraw, mou3, mres, clock1, cine | medium |
| 4.T3a | multi-type, game world / level / interact / automap / story / clock / script / view | 58 sym | 455 | 4.T0 | b4; mapq, inter, inter2, dlg1, amap4, comb, levels1, world1 | medium |
| 4.T3b | multi-type, game chargen / app / spells / items / ui / hud / save / menu / options / frontend | 75 sym | 322 | 4.T3a | b4; misc2c, time1, spl2, item | medium |
| 4.T3c | multi-type, the rest (combat, missile, monster, party, advance, symbols without an area) | 31 sym | 101 | 4.T3b | b4; spl2, mon1, view2, comb, comb2, dlg1, spanel | low |
| 4.T4 | record types shared: the per-function view structs of one record (missile / placed object, map cell, monster record and type, item type, container, party member views) -> one type in records.h / world.h / the area header, all users switched | ~25 types | 4 marked + the view structs | 4.T3c | b4; spbk1, kbdev, mlib1, strm + the tests of each changed user | medium |
| 4.S1 | src/game/ui/inventory.c, inventory_data.c (first half of the functions in file order) | 28 | view 133, tie 19, copy 13, dead 5, cast 3 | 4.T4 | inv1, inv2, item, res2, step1 | high |
| 4.S2 | the same files, second half | 28 | (as 4.S1) | 4.S1 | inv1, inv2, item, res2, step1 | high |
| 4.S3 | src/game/spells/cast.c, cast_data.c, target.c | 43 | view 49, tie 10, copy 10, dead 6, cast 16 | 4.T4 | spl2, spl3, spb1, pbf1, som1, tgt1, mapq | high (spl2 is heavy) |
| 4.S4 | src/game/spells/book.c, src/game/ui/spellpanel.c, spellpanel_data.c | 31 | view 25, cast 18, tie 9 | 4.T4 | spbk1, spanel, spells | medium |
| 4.S5 | src/game/items/* | 26 | cast 63, tie 23, copy 20, view 28 | 4.T4 | items, items2, items3, hnd1, res2 | high (pointers in int: 62) |
| 4.S6 | src/game/script/* | 45 | view 48, copy 16, tie 3 | 4.T4 | dlg1, dlg2, script | medium |
| 4.S7 | src/game/world/* | 41 | view 41, tie 5, copy 3 | 4.T4 | inter, inter2, res2 | medium |
| 4.S8 | src/game/ui/automap.c, automap_data.c | 32 | view 31, tie 9, copy 4, dead 4 | 4.T4 | amap1, amap2, amap3, amap4 | medium |
| 4.S9 | src/game/combat/* (missile.c's pilot functions done) | 34 | view 37, copy 7, dead 2 | 4.T4 | comb, comb2, spl2, drop, cdm1 | medium |
| 4.S10 | src/game/monster/*, src/game/story/* | 32 | tie 21, view 20, copy 8, cast 7 | 4.T4 | mon1, cine, story1, view2, dice | medium |
| 4.S11 | src/game/party/*, src/game/clock/* | 46 | view 60, tie 9, dead 3 | 4.T4 | party2, rest1, misc2c, comb, story1, time1, view2 | medium |
| 4.S12 | src/game/ui/* (menu, frontend, credits, hud, movepanel, the data files) and src/game/save/* | 54 | cast 74, view 55, tie 3 | 4.T4 | svgame1, svgame3, svgame4, save3, opts1, ui1, front1, spbk1, strm, fmw | high (pointers in int, file formats) |
| 4.S13 | src/game/level/*, src/app/code2/* | 24 | view 25, tie 1 | 4.T4 | main1, hud2, kbdev2, lev1, time1, mapq, levels1 | medium |
| 4.S14 | src/game/chargen/*, src/app/code1/*, src/core/* (CODE.1; equipment.c done in the pilot) | 78 | view 128, copy 8, dead 2, align 7 | 4.T4 | chgen1, chgen2, chgen4-6, roll1, dice1, mres, chfin, chars1 | medium |
| 4.S15 | src/engine/gfx/* (both programs) | 82 | view 39, cast 36, dos 26 | 4.T4 | gfx, mdraw, cursor, mou3, mlib1, misc, pal, pal2 | medium |
| 4.S16 | src/engine/audio/*, cine/*, ui/*, input/*, core/* (both programs) | 68 | view 72, cast 21, dos 32 | 4.T4 | snd, sys1, sys2, cine, mres, mdraw, kbdev, clock1 | medium |
| 4.S17 | src/engine/view/* (C side) | 24 | view 12, dos 13 | 4.T4 | floor, curs2, decal, view1, rstep1, shade, hud2 | low |
| 4.S18 | src/res/*, src/thirdparty/* | 49 | copy 20, cast 22, view 24 | 4.T4 | strm, sprdat, res2, lx1, ldr1, evict1, sintab, text1 | medium |
| 4.D | src/platform/* (device code; rules section 5) | 151 rows | dos 304, inline pragmas 16, abs. addresses 6 (stay in platform/dos), stand-ins 23 | 4.T4 | pfile, mem1, irq, irqint, irqhw, irqauto, kbdev, mouse3, vga1, mlib1 + test-slow | high |
| 4.H | include/ leftovers (views / casts in headers) | 6 | 38 | the B lanes | whole suite | low |
| 4.M1 | the 34 functions of docs/refactor/reclass.csv (+ res_init_read_entry, gfx_wipe_random_rows) to the directory of their layer; view_render_frame -> game/world | 36 | moves | wave B | b4 (equivalent when unchanged), make layers, their tests | low |
| 4.V1 | files: a res reader / writer per file kind (options, automap, CHARS, INIT, item types), save / level wholly behind the 3.5 codecs, the save-slot directory service (pf_dir_*) | ~30 | callmap entries | 4.M1 | svgame*, save1-3, fmt*, levels1, chars1-3, amap* | high |
| 4.V2 | input: key reads and peeks as engine events (eng_next_event); the fakes stop answering pf_key_peek | ~25 | | 4.M1 | kbdev*, onkey, step1, world1, every screens test | high |
| 4.V3 | drawing primitives that clip (gfx_page_copy_region, hline / vline, image drawers); the allocator as an engine interface; printer behind pf_printer_put | ~30 | | 4.M1 | gfx, mdraw, prn*, mem*, res1 | medium |
| 4.G1 | CODE.1 state struct (c1state.h; the globals of chargen) | ~50 users | | wave D | chgen*, roll1, chars1-3 | medium |
| 4.G2 | struct view_state: the m2c0c0 block tables (B200-B204) | ~40 users | | wave D | view tests, world1, step1 | high |
| 4.G3 | the m307e8 tables and the CODE.2 scalars as state members | ~120 users | | 4.G2 | everything of CODE.2 | high |
| 4.G4 | engine -> game data references through a scene description (layers.py --data) | ~40 | | 4.G3 | view tests, sprites, world1 | high |
| 4.U1 | rule / UI: rest_party, spell_turn_undead, spell_ray_fan, spell_flame_strike, spell_death_spell | 5 (+ UI) | | wave E | rest*, spl2, combat1 | high |
| 4.U2 | rule / UI: party_attack, combat_monster_attack, combat_damage_monster, the other item uses of item_use_hand | 4 + | | wave E | combat1, hnd*, items* | high |
| 4.U3 | rule / UI: script_step and the dialogue opcodes, level_enter, story_event_dispatch | 4 + | | wave E | dlg*, levels1, story*, cine1 | high |
| 4.U4 | screens: frontend, inventory, automap, menus (UI state out of rule code) | many | | wave E | the screens tests, step1 | high |
| 4.R1 | renames: platform wrappers to pf_* (irq_*, kbd_*, mouse_*, mem_*, vga_*, the mode-X gfx_*_sprite), the clock functions under one prefix, STANDIN parameter types of the twins | ~120 names | | wave F | b4 (renames change no code), names-check | low |
| 4.A1 | the data layout set free: fitted _BSS names and BSS blocks (311 names, 32 files), filler / alignment objects, farproc.h, xib.asm, db / org lines in assembler, the dead lib rand object | 29 rows | align 92 | 4.R1 | whole suite incl. PERTURB=1, IMPL=c; adjacent.txt pairs re-expressed (rules section 6) | medium |
| 4.X1 | exit: no STANDIN mark, no cast view, no warning at -wx (original compilers) and OW2 -wx; coverage: every changed function tested (phase4-check); tag phase4 | - | what is left | all | make gates, make warn with an all-zero baseline | low |
| 4.C1 | C references of the assembler routines that have none (docs/REFACTOR.md 4.7; 79 of 142 have one), B154 | - | asm | - | the routines' unit tests, make cref | medium (independent) |

Concurrency summary: wave A at most 3 lanes at once (listed above); wave B 21 lanes at once (4.S2 waits for 4.S1);
4.M1 alone; wave D 3; wave E 2 chains; wave F 4; wave G one after the other; 4.C1 with anything (it touches only
assembler files, new cref files and order.txt `cref` lines).

## Calibration (the pilot of step 4.0)

Measured in docs/REFACTOR.md 6.5 "Status: 4.0": two modules (CODE.1 equipment.c, CODE.2 missile.c), one multi-type
symbol (g_missile_dice) and one shared record type (struct start_equipment). Per function, the wall time is dominated
by the mutation run (one test run per conditional jump: 2.6 s per jump for a small unit test, about 38 s per jump for
spl2), then by the review itself (reading the function at tag phase3 and naming the cases: 5 - 15 minutes for a
function of 20 - 40 branches). A session of four hours does therefore about 15 - 25 functions with light tests or
8 - 12 behind a heavy test; the F column above is sized against that: lanes with F > 40 or a heavy test are split or
marked high. Run the mutation runs of a lane's functions in one background job while reviewing the next function.
