# From the byte-exact reconstruction to maintainable source: specification and plan

Status: investigation and plan (branch `refactor`). No source file is changed by this document. Every number in it
comes from a script in `tools/refactor/` or from an experiment listed in section 5.2; statements that were not
checked against the code or by a build are marked *inferred* or listed in section 9.

## 0. Summary

**Goal.** Turn the two byte-exact programs (55 C modules, 11 assembler files, 1018 C functions, 142 assembler
routines, about 570 `STANDIN` marks) into source that can be maintained and improved, with four separated layers,
without losing behaviour on the way. "Without losing" is defined by tests, not by intent (section 5).

**What the code is today.** `CODE.1` is the title sequence and character creation; it writes the file `CHARS` and
exits with code 10. `CODE.2` is the game. Both are started by the launcher `R.EXE`, which passes them the address of
a shared configuration block as a decimal number on the command line. Both programs link the same in-house library
(video, drawing, resources, sprites, text, palette, memory, files, timer / keyboard, mouse, music, sound effects):
12 C modules and 3 assembler files of CODE.1 have a twin in CODE.2 with the same function list, and three more
correspond to parts of CODE.2 files. The library uses the
Miles AIL/32 sound system (assembler, third party) and unchained VGA ("mode X", 320x400).

**Layers (target).** Dependencies point down only:

    app/code1, app/code2      program entry, main loop wiring
    game                      party, characters, combat, spells, items, monsters, level rules, scripts, quest state
    engine                    2D drawing on a surface, text, palette effects, UI helpers, 3D view, audio sequencing,
                              frame loop, save/load framework
    res                       file formats: RESn archives, sprites, LZSS, palettes, strings, level and save formats
    platform                  video surface / pages / palette, input events, timer, audio device, files, memory
                              (backends: dos; later: test/headless, a modern one)

**Where the layers are entangled today** (section 3): the timer and keyboard interrupt handlers write game variables;
the world simulation step is called from inside the frame renderer; the ray caster (assembler) sets the "seen" bits
of the map, which the automap and the monster wake-up rule read; the random generator is reseeded from the timer
inside monster AI, sprite collection and sky drawing; save files are raw dumps of globals and of `struct` arrays;
101 of 398 game functions of CODE.2 call drawing modules directly, 75 call platform modules directly; the mouse driver
callback draws the cursor from interrupt context.

**Oracles** (section 5). A step is allowed only if one of these certifies it:

| | oracle | certifies |
|---|---|---|
| a | SHA-1 of both executables (`make`) | renames, comments, formatting, local names, file names, files assembled from fragments |
| a' | identical loaded image (`tools/refactor/lediff.py`) | the same, where only the order of relocation records moved |
| b | every function and data object byte-equal modulo addresses (`lediff.py`) | splitting and reordering files, new link order |
| c | differential execution of old and new function under an emulator | rewritten function bodies (stand-in removal, C for assembler, interface changes) |
| d | record / replay of whole sessions with frame, state and save-file hashes | changes of structure across functions (state struct, main loop, platform API) |
| e | the same suites on another compiler / platform | compiler and platform independence |

**Measured** (section 5.2, 14 experiments with the real build): renaming all 2087 functions and initialised objects
keeps both SHA-1 values if the names keep their length; with free-length names CODE.1 still matches and CODE.2 keeps
an identical loaded image but 12 of 78 pages have their relocation records in another order (the object writer cuts
records by the length of external names). Removing every comment and blank line, renaming locals at 6238 places,
renaming module files, and compiling a module from `#include`d fragments keep the SHA-1. Splitting a file or swapping
two functions keeps every function byte-equal (oracle b) but not the file. So: **a build mode that translates names
back and concatenates fragments in the original order reproduces the SHA-1 from a reorganised tree**, and oracle a
can stay alive until function bodies change.

**Phases** (section 6): 0 tooling and safety nets; 1 names and types (oracle a); 2 new directory tree with two build
configurations, "exact" and "modular" (a + b); 3 interfaces: platform API, resource loaders, explicit game state,
save format decoupled from memory (c + d); 4 stand-in removal and natural C (c + d); 5 second backend and modern
compiler (d + e); 6 improvements, each behind a default-off switch.

**Decisions for the owner** (section 7), with recommendations: keep two programs but one shared library; keep the
exact build mode until the end of phase 2 as a gate and afterwards as the frozen reference; name completely before
splitting; C reference implementations for all assembler except the AIL library; Open Watcom 2 as the first new
compiler, then a 32-bit gcc/clang build, 64-bit last; bug fixes only behind switches.

**Pilot** (section 8): the LZSS unpacker with the packed-blob resource loader and its file access — the smallest cut
that touches platform, resource and engine code in both programs and exercises oracles a, b, c and d.

Contents: 1 method and tools · 2 inventory · 3 entanglement · 4 target architecture · 5 lossless: oracles and
experiments · 6 phased plan · 7 decisions · 8 pilot · 9 unverified · appendix A file formats · appendix B glossary seed.

## 1. Method and tools

| file | what it is |
|---|---|
| `tools/refactor/inventory.py` | parses the C and assembler text and the WLINK maps (run after `make`); writes the four CSV files below |
| `docs/refactor/modules.csv` | one row per module: layer, twin, target directory, description (from `module_notes.csv`, hand-written) and measured columns: size, functions, stand-ins, call edges out / in, shared objects, platform services, C library calls, file names |
| `docs/refactor/functions.csv` | one row per function (1160): module, address, size, source line, stand-in marks, services |
| `docs/refactor/calls.csv` | the call graph: 3247 edges (caller, callee, their modules) |
| `docs/refactor/globals.csv` | the data access matrix: 794 referenced data objects with defining module and the functions per module that use them |
| `tools/refactor/layers.py` | layer-to-layer call matrix and the upward edges, from the CSV files |
| `tools/refactor/objdiff.py` | compares the objects of two builds and classifies each difference (names / debug / record cuts / relocations / data / code) |
| `tools/refactor/lediff.py` | compares two executables at the levels a, a', b of section 5 |
| `tools/refactor/experiments/` | the source transformations and runners of the experiments in section 5.2 |

How the call graph is derived: a C function definition is `name(...) {` at brace depth 0; every `FUN_` name in its
body (through the macros of the file and of `include/`) is an edge, so calls that `-oe` expanded inline are included.
For assembler, the text between two public `FUN_` labels is one routine. The parse was checked against the maps: 369
of 370 code symbols of CODE.1's modules and all 790 of CODE.2's are found (the one missing is a label inside a
function). Data objects are resolved through the map: a name's address is looked up to find the defining object and
module, so a view (`B00071900_bm`) counts as an access to its container (`B000718e0_iO`).

The descriptions of what the code does come from reading the sources (three read-through passes over all 55 C
files and the assembler, with file formats checked against the game's data files: `SAVE.DAT`, `LEV022.DAT`,
`LEVELS.DAT`, `NPCS.DAT`, `OBJECTS.DAT`, `INIT`, `INFO.DAT` sizes match the layouts in appendix A to the byte).
Some comments in the sources are wrong about purpose; five cases are listed in section 9.

## 2. Inventory

### 2.1 The two programs

| | CODE.1 | CODE.2 |
|---|---|---|
| role | title animation, character creation, writes `CHARS` (4 x 0x248 bytes), `exit(10)` | the game: `main` in `m2c0c0.c`, main loop `FUN_0002fc14` |
| C modules / functions / lines | 20 / 310 / 5178 | 35 / 708 / 24782 |
| assembler files / routines / lines | 5 / 59 / 4497 | 6 / 83 / 9228 |
| code bytes of the modules | 56830 | 228401 |
| `STANDIN` marks in C files | 67 | 499 |
| compiler flags | `-3s -s -of+ -ot -d1+ [-ol]` (9.5b) | `-3s -ox -oe [-oa] -ot [-j]`; four modules `-3s -ot -d2 -oe -s` (10.0a) |
| cross-module call edges | 534 | 1869 |
| data objects referenced / in `_BSS` | 171 / 57 | 623 / 139 |
| objects used by 5 or more modules | 0 | 48 |

Start-up contract (read in `m184d0.c` `FUN_000195bc` / `m3e340.c` `FUN_0003f2ec`, and `main` of both): with
`argc == 2` the argument is the decimal address of a configuration block owned by the parent (`(char *)atoi(argv[1])`,
stored in `DAT_0005f050`); otherwise CODE.2 allocates 0x100 bytes and reads `sound.cfg`. CODE.1 refuses to run without
the argument ("Bad command or file name"). `R.EXE` contains the strings `code.1`, `code.2`, `CHARS`; that it runs
CODE.1 when `CHARS` is missing and restarts on exit codes 10 / 12 is *inferred* (it is not part of the reconstruction).

### 2.2 Code by layer, as it is today

Bytes of code per layer (module-level assignment of `modules.csv`; mixed modules count under their main layer):

| layer | CODE.1 | CODE.2 | modules (CODE.1 / CODE.2) |
|---|---|---|---|
| platform | 8860 | 8810 | m161c0, m16f10, m17f50, m1cef0, a16060, a19ca0 / m411e0, m40d80, m40700, m43aa0, a39922 |
| third party (AIL) | 3240 | (inside a45680) | a1e3b4, m1f750 / part of a45680 |
| resource | 4240 | 7210 | m172d0, a1db80, m1e0d0, m1e190 / m3f960, a476f0, m474e0, m47590, m13810, m26810 |
| engine | 18936 | 55665 | m150c0, m15880, m164b0, m184d0, m19be0, m1b060, m1be70, m1c2d0, a1c7a0 / m29c80, m390d0, m3e340, m37d20, m38210, m42150, m231dc, m3ac80, m414b0, m44bb0, a373e7, a42620, a43de0, a45680 |
| game + app | 21554 | 156716 | m10010, m15d90, (m1dde0, m1ede0) / m10010, m106c0, m13a78, m186c4, m1c704, m1ea90, m1eee0, m23f70, m270ac, m28d90, m2af90, m2c0c0, m307e8, m32e40, m33df0, m3c800 |

One line per module is in `docs/refactor/modules.csv` (column `does`); the table below gives the clusters.

**Shared library (twins).** These pairs have the same function list in both programs (function counts equal; the
analysis project's `docs/TWINS.csv` records 96 matched function pairs among them). The code is the same source
compiled by two compiler versions with different flags, with small differences noted.

| CODE.1 | CODE.2 | functions | subsystem | difference |
|---|---|---|---|---|
| m161c0 | m411e0 | 22 | DOS files, directories, BIOS ticks | - |
| m16f10 | m40d80 | 13 | DPMI / DOS memory, guarded malloc | - |
| m17f50 | m40700 | 19 | int 8 / 9 / 0 handlers, key state | CODE.2's handlers write game variables and call `FUN_00029c80` |
| m1cef0 | m43aa0 | 9 | int 33h mouse | - |
| a19ca0 | a39922 | 25 | mode X video primitives | CODE.2 exports put-pixel in addition |
| m164b0 | m390d0 | 29 | video state, clip, draw wrappers | CODE.1 guards the clip stack with cli/sti |
| m172d0 | m3f960 | 33 | stream reader, sprite loader, font, text | - |
| m184d0 | m3e340 | 53 | resource manager, init, page stack, message box, fatal error | CODE.2: one port sequence more |
| m1be70 | m42150 | 10 | palette effects, `COLORS` | - |
| m1b060 | m38210 | 29 | music (XMIDI over AIL) | - |
| m1c2d0 | m37d20 | 12 | sound effects (VOC over AIL) | - |
| a1db80 | a476f0 | 2 | LZSS unpack, strip merge | - |
| m1e0d0 | m474e0 | 2 | resource type 5 loader | - |
| m1e190 | m47590 | 4 / 2 | packed-blob loader (types 6, 7) | CODE.1 has one copy per type |
| a1e3b4 + m1f750 | part of a45680 | 26 + 3 | AIL run-time, driver DLL loader | the loader is C in CODE.1, assembler in CODE.2 |
| m150c0 + a16060 | part of m29c80 + part of a373e7 | 12 | mouse callback, cursor, page flip | CODE.2's version adds click queue, game clock, joystick mapping |

Only in CODE.1: m10010 (creation screens), m15d90 (starting equipment), m15880 (k-d tree colour match), m19be0 +
a1c7a0 (scaled blits). Only in CODE.2: all game modules, the 3D view (a42620, a43de0, m3ac80, m414b0, m44bb0, the
non-AIL part of a45680), the cinematic player m231dc, m13810 (`SINTAB`).

**Game clusters of CODE.2** (function-level names proposed by the read-through are in appendix B):

| cluster | module(s) | size (bytes) | remarks |
|---|---|---|---|
| main loop, start-up, exit | m2c0c0 (`main`, `FUN_00030440`, `FUN_0002fc14`, `FUN_000305b4`) | part of 18216 | also dice, quest flags, story dispatch, HUD, frame composition, string file |
| party movement and collision | m3c800 | 6976 | calls story scripts from collision queries |
| monsters and world step | m2af90 | 4400 | `FUN_0002bdac` is called by the renderer |
| combat and advancement | m1c704 | 9100 | picks targets from the renderer's draw list |
| spells, missiles, timed effects | m186c4, m32e40 | 20464 | with target pickers that poll the mouse |
| items and item use | m1eee0 (rules part), m33df0 | 31152 | m1eee0 is also the inventory / sheet UI |
| world interaction (clicks) | m307e8 | 9816 | defines the shared world tables |
| level change and level files | m270ac | 7396 | file format and rules in one function (`FUN_000281b4`) |
| trigger scripts | m10010 | 1712 | 13 opcodes |
| dialogue script interpreter | m23f70 | 10400 | about 40 opcodes, draws and waits inside opcodes |
| menus, options, rest, spell books, save / load | m13a78 | 19532 | four subsystems in one file |
| automap | m106c0 | 12624 | includes printing through int 17h |
| front end, credits | m28d90, m1ea90 | 4928 | manual word check |
| static data and new party | m26810 | 2204 | `NPCS.DAT`, `OBJECTS.DAT`, `INIT`, `CHARS` |

### 2.3 Coupling: calls

`tools/refactor/layers.py` (cross-module call edges, caller layer in rows):

    CODE.2        platform   resource   engine   game            CODE.1        platform  thirdparty  resource  engine  game
    platform          12          0       23       0             platform          12        1          0       22      1
    resource          46          7       29       3             resource          23        0         10       26      0
    engine           136         15      196      21             engine           112       54         15       74      2
    game             157         82      634     505             game              38        0         25      110      1

Upward edges (a lower layer calling a higher one): 76 of 1866 in CODE.2 (4.1%), 51 of 527 in CODE.1 (9.7%). They
are few and they are the same few things in both programs:

- the sprite loader and text code call the resource manager and the draw wrappers (`m3f960 -> m3e340` 16 edges,
  `-> m390d0` 10): font drawing loads its font, the loader polls for "quit";
- memory, mouse and interrupt modules call the fatal-error / message-box code of the engine (`m40d80`, `m43aa0`,
  `m40700 -> m3e340`: 17 edges);
- the interrupt handlers call up: `m40700 -> m29c80` (`FUN_00029c80`, game clock and click queue), mouse callback
  `a373e7 -> m29c80` (`FUN_00029d18`);
- engine modules call game code: the cinematic player's close routine (`m231dc -> m2c0c0, m23f70, m270ac, m1ea90`:
  10 edges), the cursor (`m29c80 -> m2c0c0, m307e8`: 6), the sprite pass (`m3ac80 -> m307e8, m2c0c0`: 4), decals
  (`m44bb0 -> m2c0c0`);
- the static-data loader initialises the party (`m26810 -> m13a78, m1c704`).

The downward edges are the larger problem, because they bypass layers: game code calls platform modules directly at
157 edges (75 of 398 game functions: file wrappers, key and mouse state, raw ticks, memory) and drawing modules from
101 functions.

Most-called interfaces in CODE.2 (callers / modules): mouse button poll `FUN_0002a1f4` 30 / 12; resource pointer
`FUN_0003f29c` 44 / 18; allocate `FUN_0004104c` 35 / 18; file read `FUN_000412ec` 33 / 15; dice `FUN_0002c328`
26 / 6; raw ticks `FUN_00040700` 25 / 12; page show `FUN_0002a510` 21 / 7; game clock `FUN_00029cc4` 17 / 5; render
frame `FUN_0002f1c8` 14 / 7; wait ticks `FUN_0003e614` 13 / 10; peek key `FUN_00040b40` 13 / 10.

### 2.4 Coupling: data

CODE.1 has almost no shared data (155 of 171 objects are used by one module; none by five or more). CODE.2 is built
around global tables: 140 of 623 objects are touched by more than one layer, and 85 objects defined by game modules
are used by engine, resource or platform code. The most shared (modules / functions using them):

| object | what | modules | functions |
|---|---|---|---|
| `B00075618_b1` | level header `struct LEV` (0x2a4 bytes) | 19 | 90 |
| `B000755d0_ao`, `B000755d4_ak` | party position, 16.16 | 17 | 54 / 53 |
| `B000718e0_iO` | the four party records `struct PC[4]` | 16 | 133 |
| `DAT_0005c050` | current back page | 16 | 97 |
| `DAT_0005c658` | facing, degrees | 16 | 29 |
| `B000758dc_cl` | base resource id of the UI graphics (from `INIT`) | 15 | 47 |
| `B000698e0_b7` | map, 128 x 128 cell words | 14 | 34 |
| `DAT_0005759c` | 177-byte scratch text buffer (also used as a pixel row) | 14 | 37 |
| `B00064d80_ay` | monsters, 100 x 22 bytes | 12 | 43 |
| `B000755d8_aw` | item type table (from `OBJECTS.DAT`) | 11 | 38 |
| `B00072238_dL` | doors and fixtures, 450 x 22 bytes | 10 | 18 |
| `DAT_00059e31` | mouse record (row, column, buttons) | 7 | 29 |

All shared uninitialised data of CODE.2 is defined by two modules (`docs/BSS.md`): `m2c0c0` (0x64580-0x72220) and
`m307e8` (0x72220-0x75900). That is already close to "one game state object"; section 4.5 uses it.

### 2.5 Platform services in use

Complete list of what the two programs ask of DOS, the BIOS and the hardware (`functions.csv` column `services`
gives the functions; 52 functions of CODE.1 and 56 of CODE.2 use at least one):

| service | where | purpose |
|---|---|---|
| int 31h 0100h / 0101h, `_dos_allocmem` / `_dos_freemem` | `m16f10.c` / `m40d80.c` | DOS (conventional) memory for the sound drivers and the mouse query |
| int 31h 0501h / 0502h, 0500h, 0006h | same | linear memory blocks, free memory information, selector base |
| int 31h 0300h (real-mode int 33h AX=53C1h) | `m1cef0.c` / `m43aa0.c` | pointing device query (*inferred*: Logitech SWIFT) |
| int 33h fn 0, 3, 4, 7, 8 (inline `#pragma aux`), fn 0Bh, fn 0Ch (callback, `int386x`) | `m1cef0.c`, `m43aa0.c`, `m150c0.c`, `m29c80.c` | mouse reset, status, position, ranges, motion counters, event callback |
| int 21h AH=9 (inline), AH=13h FCB delete, 25h / 35h (`_dos_setvect` / `_dos_getvect`), find first / next, drive, disk free, `_harderr` | `m161c0.c` / `m411e0.c`, `m13a78.c`, `m17f50.c` / `m40700.c`, `m3e340.c` | console message, save-slot directory handling, vectors, critical errors |
| C library file calls: `open`, `creat`, `read`, `write`, `lseek`, `close`, `unlink`, `access`, `chdir`, `mkdir`, `getcwd` | `m161c0.c` / `m411e0.c` (wrappers), `m1f750.c`, `m13a78.c` | all file access; binary, sequential or by offset table |
| int 10h AX=13h, AX=3, AH=0Fh; AX=1017h | `a19ca0.asm` / `a39922.asm`; `a373e7.asm` | mode set (then unchained by port writes), text mode, read DAC |
| int 17h | `m106c0.c` `FUN_00012354` | printer status for automap printing |
| VGA ports 3C4h, 3CEh, 3D4h, 3C8h / 3C9h, 3DAh | `a19ca0.asm` / `a39922.asm`, renderer assembler (3C4h map mask), mouse callbacks (save / restore) | planes, latches, CRTC start address and line compare, palette, retrace wait |
| video memory at 0xA0000, two pages of 0x8000 bytes (320x400) or 0x4000 | all drawing assembler | direct writes, 4 planes |
| int 8 handler; PIT ports 40h / 43h | `m17f50.c` / `m40700.c` (handler); `a1e3b4.asm` / `a45680.asm` (AIL reprograms the PIT, `out 43h, 36h`) | tick counter at 18.2 Hz (*inferred*: AIL chains the old handler at the BIOS rate) |
| int 9 handler; ports 60h, 61h, 20h | `m17f50.c` / `m40700.c` | scancode, held-key list, shift bits; no key queue |
| int 0 handler | same | divide error: text mode, restore vectors |
| BIOS tick count at linear 0x46C | `m161c0.c` / `m411e0.c`, `m164b0.c` / `m390d0.c` | random seed |
| PC speaker (`sound` / `nosound`) | `m184d0.c` / `m3e340.c` | beep |
| `outp(io + 4, ...)`, `outp(io + 5, ...)` on the sound card base | `m3e340.c` | one mixer write when the configured device is 0x79 |
| AIL/32 driver interface (`include/snd.h`): driver files `A32*.DLL` named in `SOUND.CFG`, loaded and relocated by the program (minimal LX loader), called through a function-number table in the flat segment | `m1f750.c`, `a1e3b4.asm`, `a45680.asm`, `m1b060.c` / `m38210.c`, `m1c2d0.c` / `m37d20.c` | XMIDI music (timbres from `SAMPLE.AD`) and VOC sample playback |
| `getenv` | `m2c0c0.c` `main` | debug start position (`ALSIU`, `KHSSDKJ`, `CANLW`, `SEPVON`) |
| `exit` codes 0, 1, 10, 12, -1 | `FUN_000305b4`, `FUN_00015014` | contract with the launcher |

### 2.6 Files

| file | opened by | content (details in appendix A) |
|---|---|---|
| `INFO.DAT` | `FUN_00018978` / `m3e340.c` | which `RESn` files are on the second path, and that path |
| `RES0` .. `RES10` | `FUN_00018a04` / twin | resource archives: offset table, typed entries (sprite set, font, XMIDI, VOC, packed blobs) |
| `SOUND.CFG` (or parent block) | system init | device ids, ports, driver file names, brightness |
| `A32*.DLL`, `SAMPLE.AD` | `m1f750.c`, `m1b060.c` / `m38210.c` | AIL drivers; timbre library |
| `COLORS` | `m1be70.c` / `m42150.c` | 15 palettes of 768 bytes |
| `T` | `FUN_0001004c` / `FUN_0002c368` | string table, bytes XOR 0xDC |
| `INIT` | CODE.1 `FUN_00014cb0`, CODE.2 `m26810.c` | resource base ids and small tables |
| `OBJECTS.DAT`, `NPCS.DAT` | `m26810.c` (CODE.1: `FUN_00014d54`) | item types (0x41 bytes each), monster types (0x45) |
| `CHARS` | written by CODE.1 `FUN_00014ef0`, read by CODE.2 `FUN_00026cd0` | `struct PC[4]`, 0x920 bytes |
| `SINTAB` | `m13810.c` | trigonometric tables, shade words and precompiled x86 column scalers |
| `LEVELS.DAT` | `m270ac.c` `FUN_000281b4` | 32 pristine levels |
| `WORK\LEVnnn.DAT`, `WORK\SAVE.DAT`, `SAVEnn\*` | `m270ac.c`, `m13a78.c` | live game and save slots |
| `GAME.OPT` | `m13a78.c` | 14 option bytes |
| `CINEnn.ANM` | `m231dc.c` | cinematics: chunks of palette, RLE frames, music, sound, subtitles |
| `AUTOMAPS\AUTOnnn.MAP` | `m106c0.c` | exported automap |

## 3. Where the layers are entangled

Each item is a kind of work the refactoring has to do; the examples are the evidence (file:line of this branch).

**3.1 Interrupt handlers contain game logic.** The timer handler `LAB_00040708` (`m40700.c:17`) increments the raw
tick counter and calls `FUN_00029c80` (`m29c80.c`), which advances the game clock `DAT_0005a7e4` and finishes
double-click detection for the click queue. The keyboard handler sets the party's movement intent `B000758fc` /
`B000758fe` and the pause flag `B0006457c` directly (`m40700.c:66-73`, `:150`), and the quit request on Alt+Q. There
is no key event queue: readers see one "current scancode" and a list of held keypad keys.

**3.2 The mouse driver callback draws.** `FUN_00037894` (`a373e7.asm`, CODE.1 `a16060.asm`) is called by the mouse
driver, switches stacks, saves VGA registers and 0x55 bytes of the video module's private state, and calls C
(`FUN_00029d18`, `m29c80.c:120-138`) which redraws the cursor, changes the clip rectangle and queues clicks. The
cursor shape depends on game tables (`FUN_0003ae30` reads monsters and quest flags, called at `m29c80.c:601`).

**3.3 The simulation runs inside the renderer.** `FUN_0002f1c8` (render frame, `m2c0c0.c:1116`) calls
`FUN_0002bdac` (monsters, fixtures, missiles: the world step) at `:1165`, between the decal pass and the sprite
pass. Rule code that wants a redraw calls `FUN_0002f1c8` (14 callers in 7 modules, for example spell effects and
item use) and thereby advances the world by one step. Game speed is per frame: the main loop waits until 2 ticks
have passed since the frame mark (`FUN_0003e608` / `FUN_0003e614(2, 0)`), and movement, monster timers and missiles
have no time delta.

**3.4 The renderer writes game state.** The ray caster clears bit 6 of every map cell and sets bits 6 and 10
(`or word ptr [esi + B000698e0_b7], 0x440`, nine places in `a42620.asm`) in the cells a ray crosses. Bit 10 is the
persistent "seen" flag of the automap (saved in the level file); bit 6 is "in view this frame" and is read by the
monster wake-up rule (`m2af90.c:224-229`). Wall texture animation rewrites four members of the level header each
frame (`m2c0c0.c:1005-1045`), and the header is written to the level file as a block. In the other direction, rules
read renderer output: target selection walks the sorted draw list `B00077148_eJ` of the displayed page
(`m1c704.c:639-649`), and "what is in front of the party" reads the per-column records `B00065a18_cn`
(`m186c4.c:1131`, `m307e8.c:1033-1043`).

**3.5 One random generator, reseeded from the clock by non-game code.** All dice go through `FUN_0002c328`
(`rand()`), but `srand` is called from the BIOS tick count twice per monster decision (`m2af90.c:337`, `:409`), from
the raw tick counter in the monster attack (`m1c704.c:543`), with the monster index and then the tick counter inside
the sprite pass (`m3ac80.c:249-253`), with the facing angle in the sky routine (`m414b0.c:20-28`), and with an item
id while drawing an item description (`m1eee0.c:457-459`). Drawing decoration (random border tiles in dialogs and
the automap frame) consumes the same sequence. 32 functions of CODE.2 call `rand`, 6 call `srand`.

**3.6 Save files are memory dumps.** `FUN_000166e8` (`m13a78.c:1324-1445`) writes `WORK\SAVE.DAT` as a sequence of
raw `write` calls on globals: 0x20 bytes of quest flags, ints (level, position, facing, counters), the raw timer
tick, the party table `struct PC[4]` (0x920 bytes) as one block, a counted array of 22-byte records, 938 bytes of
container contents taken from inside an initialised table that also holds layout constants, ten NPC templates of
0x248 bytes, and so on (appendix A.1). One block writes 15 bytes of a 14-byte object (`m13a78.c:1431`; the 15th byte
is the first byte of the next object). `FUN_000271fc` (`m270ac.c:67-146`) writes each visited level the same way:
`struct LEV` (0x2a4 bytes) as a block, map rows, counted 22-byte and 10-byte records. No pointers are written, there
is no compression and no checksum. So the layouts of `struct PC`, `struct LEV`, the 22-byte record frame (`MONR`,
`OBJR`) and the 10-byte cell-object record are file formats, including their padding, and so is the adjacency of
two globals. Loading is tolerant of shorter files for the last three blocks (`m13a78.c:1527-1532`).

**3.7 Loading is mixed with rules and with drawing.** The level loader `FUN_000281b4` (`m270ac.c:279-490`) parses
two formats, expands 11-byte packed records to 22 bytes, rolls monster hit points with `rand()` while reading
(`:382`), sets quest flags, switches the music and can start a story event. The sprite loader `FUN_0001767c` /
twin reads the file, decompresses, converts to planar frames and polls for the quit key in one loop. Text drawing
fetches its font from the resource cache on each call. The memory allocator evicts resources on failure
(`m16f10.c:88`) and the fatal-error path draws a message box with the resource font.

**3.8 UI, input and waiting inside rules.** Spell targeting busy-waits on the mouse button and hit-tests the mouse
record against pixel rectangles inside spell code (`m186c4.c:845-857`); resting is one loop of clock arithmetic,
healing, ambush roll, dialogs and key polling (`m13a78.c:446-680`); trigger-script opcode 7 flips pages, draws a
text box and waits for a click (`m10010.c:209-223`); the dialogue interpreter draws and waits inside opcodes
(`m23f70.c:866-903`); a collision query can trigger the mirror item, which damages the party, loads a level and
renders frames (`m3c800.c:318-345`, reached from `:525`); item use can end the program (`m33df0.c:1179-1184`).
Messages are built with `sprintf` in rule code. Two clocks are mixed in timers: the game clock and the raw tick
counter (which is saved in `SAVE.DAT` and restored into the interrupt handler's counter).

**3.9 Representation assumptions.**
- Byte-offset access to records: `base + i * 0x248 + offset` (58 places in CODE.2, 23 in CODE.1 kept as views after
  the type work of `docs/TYPES.md`), `item * 0x41 + 0x37`, per-function struct types for the 22-byte records that cut
  the same state word into different bit-fields.
- Pointers stored in `int` and the reverse: resource ids held in a `char *` (`B000758dc_cl`), record addresses
  passed as `int` (`m13a78.c:739`), `win * 0x1c + (int)B00065a18_cn` (`m307e8.c:1090`), the configuration block
  address passed as decimal text.
- Packed layouts (`#pragma pack(1)`): the video state record `struct VMODE` with members at odd addresses, 5-byte
  resource headers, 9-byte cache entries, a 10-byte record holding a pointer.
- High halves of 16.16 values addressed as objects of their own (`B000755d2`, `B000755d6`), little-endian.
- Far pointers and segment registers: `__interrupt __far` handlers, `FP_SEG` / `FP_OFF` with `int386x`, a real-mode
  segment shifted by 4.
- Flat reads of absolute addresses: 0x46C, 0xA0000.
- Row / column order: every drawing and mouse call takes (scanline, column); `VMODE.w` is the number of rows.

**3.10 Assembler tied to C objects and to its own encoding.**
- Self-modifying code: `a19ca0.asm` / `a39922.asm` patch immediates of the sprite loops (5 places), `a1c7a0.asm`
  nearly every loop constant, `a42620.asm` the conditional-jump opcode per ray quadrant and a `ret` into scaler
  code, `a43de0.asm` sine / cosine and shade immediates, `a45680.asm` `ret` / `jmp` patches in scaler code.
- Code as data: `SINTAB` contains precompiled x86 column scalers per wall height, which the renderer patches and
  calls (`m13810.c:30-69`, `a45680.asm` `FUN_00046cec`).
- Fixed offsets into C objects: `a42620.asm` addresses members of `struct LEV` and `struct COL` and the high halves
  of 16.16 globals by number; `a19ca0.asm` writes into `struct VMODE` at +1, +3, +5.
- Register conventions outside the C convention: scaler thunks take ESI / EDI / ECX, the AIL thunks the function
  number in EAX and clobber EBX (`include/snd.h`), `FUN_0001aea8` returns in EBX / ECX.
- For the byte-exact build only: instructions written as `db` and `org` lines that reproduce the original
  assembler's encodings and record order (README, "Stand-ins").

**3.11 The source text itself.** A module file is one implicit declaration scope. There are no shared prototypes:
1881 distinct `extern` lines are spread through the 55 files, and 411 symbols (95 in CODE.1, 316 in CODE.2) are
declared with more than one type or shape - partly on purpose, because the type a function sees decides its
instructions. 136 `#define FUN_...`, 166 `#define DAT_...` and 218 `#define B...` lines (with 705 `#undef`) reuse
symbol names as macros. Experiment 14 (section 5.2): cutting `m10010.c` of CODE.1 in two at a function boundary
does not compile, because the second half relies on declarations made in the first.

## 4. Target architecture

### 4.1 Layers and allowed dependencies

    app/code1  app/code2
        |          |
        +--> game ------------------+
        |      |                    |
        +--> engine <---------------+        game may call engine, res (typed assets only) and core
        |      |
        +--> res                             engine may call res and platform
        |      |
        +--> platform (interface)            res may call platform (files, memory) only
               |
            platform/dos | platform/test | platform/<modern>      a backend implements the interface, calls nothing above
        core: fixed-point, byte-order readers, RNG, record types shared by all (no I/O, no state)

Rules:

1. No upward call. Where the lower layer has to reach the upper one today (section 2.3), the upper layer registers a
   callback or polls: the timer backend delivers ticks, the engine owns the clock; the mouse backend delivers events
   into an engine queue, the engine draws the cursor in the frame loop, not in the callback.
2. `game` does not include a platform header. Files reach it as typed assets from `res` or through the engine's
   save / load framework; time as the engine clock; input as engine events.
3. `res` does not draw and has no game rules. It turns bytes into typed in-memory assets and back. The level loader
   returns a level description; rolling hit points, setting quest flags and starting music stay in `game/level`.
4. `engine` does not know game record types except through interfaces the game hands it: the 3D view gets a scene
   description (map cells, lists of sprites to draw), not the monster table.
5. `platform` exposes no DOS types (no `union REGS`, no far pointers, no selectors) in its interface.
6. Rendering does not modify game state. The "seen" and "in view" bits become an output of the view (a visibility
   set per frame) that game code applies to the map in its update step.
7. The simulation step is called by the main loop, not by the renderer.

Rule 6 and 7 change the order of operations inside a frame; they are behaviour-preserving only if done exactly
(section 6, phase 3, steps 3.6 and 3.7).

### 4.2 Directory tree and naming

    src/
      core/            fixed.h (16.16), bytes.h (le16 / le32 readers), rng.c, types.h
      platform/
        platform.h     the interface of 4.3 (one header, split by topic: pf_video.h, pf_input.h, pf_time.h, ...)
        dos/           file.c mem.c irq.c mouse.c mouse_cb.asm vga_modex.asm speaker.c
        test/          headless backend: recording / replay, frame hashing (phase 0 and 3)
      res/             resfile.c stream.c lzss.c sprite.c font.c palette.c strings.c sintab.c
                       gamedata.c (NPCS / OBJECTS / INIT / CHARS)  level_fmt.c  save_fmt.c  anm.c
      engine/
        core/          init.c error.c mem.c idle.c wait.c
        gfx/           surface.c draw.c clip.c blit.c scale.c text.c palette_fx.c cursor.c colormatch.c
        view/          raycast.c walls.c floor.c sprites.c sky.c shade.c decal.c frame.c
        audio/         music.c sfx.c
        ui/            msgbox.c pagestack.c
        cine/          player.c
      thirdparty/ail/  the AIL/32 run-time and driver loader (assembler, unchanged)
      game/
        state.h        the game state (4.5)
        party/ combat/ spells/ items/ monster/ world/ level/ script/ story/ save/ clock/
        ui/            hud.c inventory.c sheet.c spellpanel.c menu.c options.c automap.c frontend.c credits.c dialogue_ui.c
        chargen/       the creation rules of CODE.1 (dice, classes, starting equipment)
      app/
        code1/         main.c, creation screens
        code2/         main.c, main loop
    include/           record types that are file formats (records.h, world.h) until they move to res/ and game/
    link/exact/        order and fragment lists of the byte-exact configuration (phase 2)
    link/modular/      link order of the modular configuration

Shared code between the two programs is one set of source files, built once per program in the exact configuration
(with each program's compiler and flags) and as one library in the modular configuration. Where the twins differ
(section 2.2) the difference becomes a parameter or a hook: the CODE.2 additions to the interrupt handlers are
callbacks that CODE.1 leaves empty - which is what `m1dde0.c` (empty tick hook) and `m1ede0.c` (empty exit hook) of
CODE.1 already are.

Naming conventions:

- Functions: `<area>_<verb>[_<object>]`, lower case: `pf_file_read`, `res_load`, `gfx_draw_sprite`, `view_cast`,
  `combat_damage_member`. Area prefixes are fixed per directory (`pf_`, `res_`, `gfx_`, `view_`, `snd_`, `ui_`;
  game areas use their noun: `party_`, `combat_`, `spell_`, `item_`, `mon_`, `level_`, `script_`, `story_`, `save_`).
- Globals: `g_<area>_<name>` until they become members of the state struct; file-private data `s_<name>`.
- Types: `struct` names in lower case with the area (`struct party_member`, `struct level_header`, `struct view_column`);
  the present tags `PC`, `LEV`, `COL`, `MONR`, `OBJR` are kept as aliases until phase 4.
- Constants: `ENUM_STYLE` in the header of their area; magic offsets (`0x248`, `0x16`, `0x41`) become `sizeof`.
- Coordinates: parameters named `row` / `col` where the code means scanline / column; never `x` / `y` for those.
- Uncertain names carry no marker in the identifier; the confidence is a column of the symbol database (6.2).

### 4.3 The platform interface, derived from the calls in use

Everything in section 2.5 maps to one of these calls; nothing else is needed by the code as it is. The list is the
union over both programs. (Signatures are sketches in portable types; rows and columns as in the present code.)

```c
/* pf_video.h - a 320-wide paletted display with two or more pages */
int   pf_video_set_mode(int mode);              /* 0 text, 1 320x200, 3 320x400; FUN_000164dc / FUN_00019ca0 */
void  pf_video_set_draw_page(int page);         /* FUN_0001a35c */
void  pf_video_show_page(int page);             /* CRTC start address + retrace wait; FUN_0001a36c */
void  pf_video_set_split(int row);              /* line compare; FUN_0001a474 */
void  pf_video_set_palette(const uint8_t *rgb6, int first, int count);   /* FUN_0001a010 */
void  pf_video_wait_retrace(void);
uint8_t *pf_video_lock(int page, int *pitch);   /* new: a linear 8-bit surface; the DOS backend converts to planes */
void  pf_video_unlock(int page, int row0, int col0, int rows, int cols);
void  pf_video_copy(int src_page, int dst_page, int row, int col, int rows, int cols);   /* latch copy; FUN_0001a3e8 */

/* pf_input.h - events instead of interrupt-time globals */
struct pf_event { int type; int code; int row, col; int buttons; uint32_t tick; };  /* key down/up, mouse move/button */
int   pf_input_poll(struct pf_event *ev);       /* drained by the engine once per frame or wait loop */
int   pf_key_is_down(int scancode);             /* FUN_000408bc */
int   pf_shift_state(void);                     /* FUN_00040abc */
void  pf_mouse_set_pos(int row, int col);       /* int 33h fn 4 */
void  pf_mouse_set_range(int row0, int row1, int col0, int col1);        /* fn 7, 8 */
void  pf_mouse_get_motion(int *drow, int *dcol);                         /* fn 0Bh (mouse look) */
int   pf_mouse_present(void);  int pf_pointer_device_kind(void);         /* fn 0; AX=53C1h query */

/* pf_time.h */
uint32_t pf_ticks(void);                        /* the 18.2 Hz counter; FUN_00040700 */
void     pf_ticks_set(uint32_t t);              /* FUN_00040738 (the save file restores it) */
uint32_t pf_boot_ticks(void);                   /* BIOS 0x46C; seed source; FUN_000411e0 */
void     pf_set_tick_callback(void (*fn)(void));/* engine clock hook, called outside interrupt context where possible */
void     pf_sleep_until(uint32_t tick);         /* replaces the busy-wait of FUN_0003e614 */

/* pf_file.h - the wrappers of m161c0 / m411e0, plus what m13a78 does with directories */
int   pf_file_open(const char *name, int mode); int pf_file_create(const char *name);
long  pf_file_read(int fd, void *buf, long n);  long pf_file_write(int fd, const void *buf, long n);
long  pf_file_seek(int fd, long pos, int whence); long pf_file_size(const char *name);
void  pf_file_close(int fd);  int pf_file_delete(const char *name);  int pf_file_exists(const char *name);
int   pf_dir_make(const char *name);  int pf_dir_list(const char *pattern, void (*each)(const char *name, void *), void *);
int   pf_dir_clear(const char *name); int pf_dir_copy(const char *from, const char *to);   /* save slots */
long  pf_disk_free(void);

/* pf_mem.h */
void *pf_mem_alloc(unsigned long n);  void pf_mem_free(void *p);  unsigned long pf_mem_largest(void);
void *pf_mem_alloc_low(unsigned long n, unsigned *handle);   /* DOS memory for the AIL drivers: DOS backend only */

/* pf_audio.h - the level at which a non-DOS backend can replace AIL: what m1b060 / m1c2d0 and twins ask for */
int   pf_audio_init(const struct pf_audio_config *cfg);     void pf_audio_shutdown(void);
int   pf_music_load(const void *xmidi, long n);  void pf_music_start(int seq); void pf_music_stop(int seq);
int   pf_music_status(int seq);  void pf_music_set_volume(int seq, int vol, int ms);  void pf_music_set_tempo(int seq, int pct, int ms);
int   pf_music_install_timbre(int bank, int patch, const void *data);
int   pf_sample_play(const void *voc, long n);   void pf_sample_stop(void);   int pf_sample_status(void);
void  pf_beep(int hz, int ticks);

/* pf_sys.h */
void  pf_init(int argc, char **argv);   void pf_shutdown(void);   void pf_exit(int code);
void  pf_print(const char *text);       void pf_fatal_text_mode(void);
const char *pf_getenv(const char *name);
void *pf_parent_block(void);            /* the configuration block handed over by the launcher, or 0 */
int   pf_printer_ready(void);  void pf_printer_put(int c);  /* automap printing; a backend may return "not ready" */
```

What changes shape: today the drawing assembler writes VGA planes directly, so "the screen" is hardware. The target
is a software surface (`pf_video_lock`) with the mode-X code as one backend. Two ways to get there, to be decided in
the pilot of phase 3 (7.6): (i) keep the planar primitives behind `pf_video_*` blit calls for the DOS backend and
write C reference blits for other backends, or (ii) move all drawing to a linear back buffer in the engine and let
the DOS backend copy it to the planes once per flip. (ii) is the cleaner layer cut and makes frame hashing trivial,
but changes timing on a real 486 and what "page" means for the code that draws to the visible page; (i) preserves
both. Recommendation: (i) first (it is a pure re-wiring), (ii) as a phase 5 backend option.

### 4.4 Interfaces between the other layers (sketch)

```c
/* res: archives and typed assets */
int   res_open_set(const char *base, int nfiles, const char *info_dat);        /* FUN_00018a04 */
const void *res_get(int file, int index);   void res_lock(int file, int index);   void res_unlock(int file, int index);
struct sprite_set *res_sprite_load(int fd);                /* decompress + frames; no planar conversion, no quit poll */
long  lzss_unpack(int (*get)(void *), void *src, void (*put)(void *, int), void *dst);     /* a1db80 / a476f0 */
int   res_palette_load(const char *file, int index, uint8_t rgb6[768]);
int   res_string_get(int id, char *buf, int max);                               /* file T */
int   res_level_read(int level, const char *work_dir, struct level_image *out); /* both formats of FUN_000281b4 */
int   res_level_write(int level, const char *work_dir, const struct level_image *in);
int   res_save_read(const char *path, struct save_image *out);  int res_save_write(const char *path, const struct save_image *in);

/* engine */
void  gfx_set_clip(int row0, int col0, int row1, int col1);  void gfx_draw_sprite(const struct sprite_set *, int frame, int row, int col);
void  text_draw(const struct font *, int row, int col, const char *s);
void  view_render(const struct view_scene *scene, struct view_result *out);  /* out: columns, draw list, cells seen */
uint32_t eng_clock(void);  void eng_wait_ticks(int n);  int eng_next_event(struct eng_event *ev);
void  snd_music_play(int song);  void snd_sfx_play(int id, int priority);

/* game */
void  game_init(struct game_state *g, const struct game_data *d);   void game_step(struct game_state *g, const struct game_input *in);
void  game_build_scene(const struct game_state *g, struct view_scene *scene);
void  game_apply_view_result(struct game_state *g, const struct view_result *r);       /* seen bits, wake-ups */
```

`struct level_image` and `struct save_image` are the file contents as typed data with explicit sizes; the game
converts between them and its state. That is where the file format stops depending on memory layout (6, step 3.5).

### 4.5 Game state

Today: scattered globals, of which the saved ones are enumerated by the two writers (appendix A.1, A.2) and the
shared ones are defined by `m2c0c0.c` and `m307e8.c`. Target: one `struct game_state` (party, quest flags, clock,
position, the current level's tables, script registers) and one `struct view_state` (pages, column records, draw
lists, camera scalars), each passed explicitly. The read-through classified the 48 most shared objects (appendix B.3);
three kinds must not end up in `game_state`: engine state that happens to be saved (the raw tick counter), game
state held in engine modules (held item in the cursor record `DAT_00058600`), and saved data that lives inside a
constant table (container contents inside `DAT_00057330`).

### 4.6 Where the present code goes

Module-level mapping is the column `target` of `docs/refactor/modules.csv`. The modules that have to be cut:

| module | cut into |
|---|---|
| CODE.2 m2c0c0 | `app/code2/main.c` (main, init, loop, exit) · `core/rng.c` + `game/dice` (`FUN_0002c328`) · `game/story/flags.c` (`FUN_0002c124`..`c1dc`) · `game/story/events.c` (`FUN_0002ce68`) · `game/clock` · `game/ui/hud.c` (portraits, messages, dialog frame) · `engine/view/frame.c` (`FUN_0002f1c8` without the world step) · `res/strings.c` (`FUN_0002c368`) |
| CODE.2 m13a78 | `game/spells/book.c` · `game/party/rest.c` · `game/ui/menu.c`, `options.c` · `game/save/save.c` + `res/save_fmt.c` · `platform` directory calls (`FUN_00017378`, `FUN_000173a0`) |
| CODE.2 m29c80 | `platform/dos/mouse.c` (callback install) · `engine/gfx/cursor.c` · `engine/core/clock.c` (`FUN_00029c80`, `FUN_00029cc4`) · `engine` click queue · `game/ui/movepanel.c` |
| CODE.2 m270ac | `res/level_fmt.c` (both formats) · `game/level/enter.c` (rules of `FUN_000281b4`) · `game/monster/daily.c` |
| CODE.2 m26810 | `res/gamedata.c` · `game/party/newparty.c` (`FUN_00026adc`) |
| CODE.2 m1eee0 | `game/items/*.c` (armour class, weights, containers) · `game/ui/inventory.c`, `sheet.c` |
| CODE.2 m3ac80 | `engine/view/sprites.c` · `game/monster/kinds.c` (the type predicates) · `game/ui/target.c` (`FUN_0003ae30`) |
| CODE.2 m231dc | `engine/cine/player.c` + `res/anm.c` · `game/story/cine_end.c` (`FUN_00023c88`) |
| CODE.2 m106c0 | `game/ui/automap.c` · `game/world/automap_cells.c` (`FUN_00011558`) · printing through `pf_printer_*` |
| m184d0 / m3e340 | `res/resfile.c` · `engine/core/init.c`, `error.c`, `wait.c` · `engine/ui/msgbox.c`, `pagestack.c` |
| m172d0 / m3f960 | `res/stream.c`, `res/sprite.c`, `res/font.c` · `engine/gfx/text.c` |
| m17f50 / m40700 | `platform/dos/irq.c` (handlers, key state) with hooks for what CODE.2 adds |
| a373e7 | `engine/gfx/compass.c`, `res/anm.c` decoders (C) · `platform/dos/mouse_cb.asm` |
| a45680 | `core/fixed` + `engine/view/project.c`, `scale.c` (C) · `thirdparty/ail` |

### 4.7 Assembler: what stays, what gets a C reference

| file | stays in assembler | C reference implementation | note |
|---|---|---|---|
| a19ca0 / a39922 (mode X) | yes, as `platform/dos/vga_modex.asm` behind `pf_video_*` and the blit calls | all 25 routines over a 4-plane or linear surface model | one path of the horizontal scroll copies stale latches (*inferred* original defect); the reference has to reproduce it or the path be shown unreachable |
| a1c7a0 (scaled blits, CODE.1) | optional fast path | yes (nearest neighbour) | three self-modifying patches are off by one byte in the original; oracle c decides what the observable behaviour is |
| a1db80 / a476f0 (LZSS, strip merge) | no | yes | trivial; the pilot |
| a16060, mouse stub of a373e7 | yes (driver callback, stack switch) | none needed | DOS backend only |
| a373e7 rest (compass, animation decoders) | no | yes | the screenshot writer is unreferenced: drop after phase 2 |
| a42620 (ray caster, wall columns) | optional fast path | yes; needs a C column scaler replacing the `SINTAB` code blobs (step 0x800000 / height) | sets map bits: rule 6 |
| a43de0 (floor, ceiling, quads) | optional fast path | yes | self-modifying immediates become locals |
| a45680 fixed-point, projection | no | yes | |
| a45680 scaled sprites (`FUN_00046cec`) | optional fast path | yes, with the C column scaler | patches and calls `SINTAB` code |
| a1e3b4 / AIL part of a45680, m1f750 | yes, unchanged, as `thirdparty/ail` | no; other backends implement `pf_audio.h` instead | the drivers are x86 DLLs |

Wherever a C reference exists, the assembler is kept as an alternative implementation of the same function, and
oracle c runs the two against each other permanently. That turns the assembler from a porting obstacle into a test
vector generator.

## 5. Lossless

### 5.1 Definition

A step of the refactoring is *lossless* if, for every input sequence (keyboard, mouse, timer, files) the original
program accepts, the program after the step produces the same sequence of observable outputs: the same frames and
palettes at the same tick, the same commands to the sound driver, the same files written (save slots, `CHARS`,
`GAME.OPT`, level files, automap export), the same exit code - and reads the same files, including save files
written by the original. Timing is part of the definition at the granularity of the 18.2 Hz tick, not of CPU cycles.

Not preserved, by decision: the instruction sequence, addresses and layout (after phase 2), memory contents that no
output depends on, behaviour on input the original rejects or crashes on, and undefined behaviour that happens to
work (the 15-byte write of a 14-byte object is preserved as a file format fact, not as an out-of-bounds read).

A step that changes observable behaviour on purpose is an *improvement* (phase 6) and is never mixed with a
lossless step.

### 5.2 Oracle a: byte-identical executables - what keeps the SHA-1

Experiments, each one a real build with the original compilers in a scratch clone (`tools/refactor/experiments/`;
`xform.py` and `split.py` apply the transformations, `hoisttest.py` and `roundtrip.py` run experiments 9 and 3,
`run.sh` builds and compares). "identical" = both SHA-1 values of
`expected.sha1`.

| # | transformation | scope of the trial | result | conditions / what was learned |
|---|---|---|---|---|
| 1 | rename functions and initialised data, **same name length** (12 characters) | all 2087 `FUN_` / `DAT_` symbols, C + assembler + headers | **identical**, both programs | 5 objects of CODE.2 differ in the alignment bytes behind string literals (compiler memory holds symbol names); `alignfix.csv` patches those |
| 2 | the same, **free-length** names (6..25 characters, mean 15.5) | same | CODE.1 **identical**; CODE.2 **not**: 8 objects (m13810, m13a78, m28d90, m29c80, m2c0c0, m37d20, m3e340, m43aa0) have LEDATA records cut at other offsets; loaded image identical (a'), relocation records of 12 of 78 pages in another order | the 10.0a object writer starts a new record when the names of newly referenced externals fill 192 bytes (analysis project, `docs/MODULES.md` recipe 17); WLINK writes relocation records in record order. One trial only: CODE.1 passing is not a guarantee |
| 3 | translate the names of #2 back with the inverse table | 76 files | text **identical** to the original (76 of 76 files) | so a build step that de-renames while copying the source gives the compiler the present text: identical objects by construction |
| 4 | alias header: sources use new names, `names.h` holds `#define new FUN_x` | all functions | **does not compile** | the files `#define` symbol names themselves (136 `FUN_`, 166 `DAT_`, 218 `B` macros, 705 `#undef`); macro aliasing inside the compiler is not available until those views are gone |
| 5 | remove every comment and blank line | all 55 C files (5829 lines removed) | **identical** | includes `m26810.c`, whose `FUN_00026d04` depends on compiler memory (README, Caveats): unaffected in this trial |
| 6 | rename locals, parameters and members `i j k n fd`, plus #5, plus a 40-line comment at the top of every file | 6238 places, C + headers | **identical** | local names do not reach code, records or layout |
| 7 | rename module files (`m13810.c` -> `sintab.c`, CODE.1 `m15880.c` -> `kdtree.c`, `order.txt` adjusted) | 2 modules | **identical** | the object and module names appear in the map only. Directory moves are invisible to the compiler: `tools/build.py` copies each source to the work directory |
| 8 | compile a module from fragments: the module file is a list of `#include "part_n.inc"` | CODE.2 m3c800 (4 parts, `-d2`), m2c0c0 (6 parts, `-oa`); CODE.1 m10010 (5 parts, `-d1+`) | CODE.2 **identical**; CODE.1 **one byte** differs (0x30062, an alignment gap between two string literals), **identical** after adding that byte to `alignfix.csv` | the patch list pins 44 + 160 bytes; other gap bytes matched by coincidence of tool memory. Phase 0 pins all of them |
| 9 | move declarations to the top of the file (header simulation): every `extern` line whose symbols have one declaration text and no macro of the same name | 769 of 1881 distinct lines; compiled: 13 modules (CODE.2 m1c704, m186c4, m33df0, m3c800, m270ac, m106c0, m23f70, m2c0c0, m1eee0; CODE.1 m172d0, m184d0, m10010, m1b060) | **no code change** in any of the 13 (objects equal, or line-number records only) | the order of unambiguous declarations does not matter to the allocator. The obstacle is the other 1112 lines: 411 symbols declared with several types. Two modules (m2af90, CODE.1 m161c0) failed to compile: an early prototype contradicts a later definition that `-w0` tolerated in file order |
| 10 | split a file into two objects at a function that starts on a 16-byte boundary | CODE.1 m161c0 at `FUN_00016320` | **one byte** differs (0x1631f: the compiler's filler `90` becomes the linker's `00`); functions equivalent (b) | a split is byte-neutral only if the function ahead ends exactly on the paragraph, both parts keep their data order, and no LEDATA record with relocations spans the cut |
| 11 | split at a function that is not on a 16-byte boundary | CODE.1 m161c0 at `FUN_0001633c` | 9 symbols move by 4 bytes, 359 bytes in 6 pages differ; **functions equivalent (b)** | object files are paragraph-aligned, functions dword-aligned |
| 12 | swap two adjacent functions in a file | CODE.1 m161c0, CODE.2 m411e0, m2af90 (`-oa`) | file differs; **functions equivalent (b)**, 2 and 4 symbols moved | not guaranteed in general: `-oe` needs the callee earlier in the same file (3 known sites: `FUN_0001ccf4`, `FUN_00033e1c`, `FUN_0002c1dc` / `FUN_0002c124`), and both compilers compile the first ~60 statements of a file depending on what precedes them (analysis project, `docs/MODULES.md` round 25) |
| 13 | rename uninitialised data without refitting (all 311 names get the suffix `_zz`) | both programs | CODE.1 **identical**; CODE.2 **not**: `_BSS` layout changes, 407 functions get other relocation targets | 9.5b hashes the last three characters only, so any common 3-character ending keeps one chain; 10.0a needs `tools/bssfit.py` to fit each name (`docs/BSS.md`) |
| 14 | cut `m10010.c` (CODE.1) into two files at `FUN_00014cb0`, mechanically | - | **does not compile** | the second part uses functions, data and views declared in the first; a split needs declarations to be made explicit first (phase 1, step 1.5) |

Not tried: names shorter than 12 characters in CODE.2 (expected to move the same record cuts in the other
direction); `m26810.c` built from fragments; a reorder that puts another function first in a file.

Consequences:

- **Renaming** is safe for oracle a if the compiler keeps seeing 12-character linker names. The mechanism is
  experiment 3: the repository holds meaningful names, and the exact build translates them back through the symbol
  database when it copies each file into the work directory (a pure token substitution; `tools/build.py` already
  copies every source). No fitting, no risk from compiler memory, and the uninitialised names keep their fitted
  form for the compiler without anyone reading them.
- **Comments, layout of the text, local names, file names and directories** are free.
- **Declarations** can be collected into headers where a symbol has one type. The 411 symbols with several types need
  the type work of phase 1 / 4 first.
- **File boundaries and function order** are not free; they need oracle b - or the exact build keeps compiling the
  original modules from fragments (experiment 8), which is the basis of phase 2.

### 5.3 Oracle a': identical loaded image

`tools/refactor/lediff.py` reports it: same object table, same page bytes, same *set* of relocation records per
page. It certifies a change that only moved LEDATA record cuts (experiment 2): the program in memory after loading
is bit-identical. It is the fallback if a rename mechanism other than back-translation is ever used, and the check
that an exact build made on another host or DOSBox version differs "only in record order".

### 5.4 Oracle b: function-level equivalence after relinking

Purpose: prove that a change moved code and data but did not change any of it.

Tool: `tools/refactor/lediff.py EXE_A MAP_A EXE_B MAP_B` (implemented for this investigation; used in experiments
10-12). Inputs are two bound executables and their WLINK maps. Method:

1. Load both LE images (objects, pages, relocation records); resolve every relocation to its target address.
2. Take the public symbols of the game modules from map A; for each, its extent is up to the next symbol.
3. Compare the bytes of the symbol in A and B, where (i) a relocated field compares equal if both targets resolve to
   the same symbol + offset in their own map; (ii) a differing rel32 field after a `call` / `jmp` / `jcc` opcode
   (calls inside one object carry no relocation) compares equal if both displacements resolve to the same symbol +
   offset; (iii) the same for a rel8 jump into a neighbouring function; (iv) trailing alignment filler is ignored.
4. Report: equivalent / at another address / different (first difference) / missing.

To be added in phase 0: comparison of string constants and other unnamed `CONST` data by content (today only named
objects are compared, so a changed literal is seen through the functions that reference it only by offset); the
uninitialised segment's layout as a separate verdict ("data layout identical": every data symbol at the same
address - needed by oracle c, 5.5); a name-map option so that A and B may use different names; a per-symbol
allow-list ("these functions are expected to differ") so that phases 3 and 4 can assert *everything else* is
equivalent.

Certifies: file splits, moves between files and directories, link order changes, reordering of functions, merging
the twins into one source compiled twice - any step after which every function is expected to be the same machine
code. A function that does come out different (first-of-file effect, lost inline expansion, another declaration
context) is reported by name and has to be fixed or passed to oracle c.

### 5.5 Oracle c: differential execution of one function

For a function whose body was rewritten: run the old and the new machine code on the same machine state and compare
everything they do.

Harness (to build in phase 0; Unicorn 2.1 is installed with the analysis project's compiler-tracing tools, which
already run 32-bit DOS-extender code under it):

1. **Images.** Load reference image A (the exact build) and candidate image B at their link addresses (code object
   0x10000, data object 0x30000 / 0x50000) in two emulator instances. Requirement: B has the *same data layout* as A
   (oracle b's data-layout verdict), so one memory snapshot fits both. Function pointers stored in data are
   translated through the two maps (they are known: relocation records whose target is in the code object, plus the
   handful of run-time callback variables).
2. **State.** A snapshot is the data object and the heap blocks of a running game. Source: memory dumps from
   DOSBox-X taken at chosen points of a session of the exact build (title, in a level, in combat, inventory open,
   dialogue, after a level change), rebased to link addresses with the load delta. A small corpus (tens of
   snapshots) covers the global state space far better than synthetic state.
3. **Call.** Set up the Watcom stack convention (`-3s`: arguments on the stack, right to left, caller removes them;
   result in EAX; EAX, ECX, EDX scratch, plus EBX for the assembler routines declared `modify [eax ebx ecx edx]`),
   push a return sentinel, run until the sentinel.
4. **Environment.** Calls leaving the function are either executed (both sides run their own callee: tests a whole
   subtree) or intercepted (logged with arguments and answered from a script: isolates the function). Port I/O
   (`in`, `out`), software interrupts and reads of absolute addresses (0x46C, 0xA0000) are hooked: logged, answered
   from a model (a VGA plane model for the drawing code, a constant tick). `rand` is the library's own code, so its
   state is in the snapshot.
5. **Compare.** Return value; every byte of data, heap and the VGA model written by either side (compared per symbol
   through the maps, so a difference is reported as "member X of object Y"); the ordered trace of intercepted calls,
   port writes and interrupts; registers the convention says are preserved. Stack contents below the frame are not
   compared.
6. **Inputs.** (i) Recorded: the phase 0 record build logs arguments at function entry for a play session; (ii)
   generated: for pure functions (dice arithmetic aside from `rand`, armour class, weights, level tables, LZSS, RLE,
   fixed-point, colour matching, blits) exhaustive or random arguments over the declared ranges, on every snapshot.

Certifies: stand-in removal (the function is recompiled from natural C: any difference in observable effect is a
bug), type and interface changes inside a function, C replacing assembler, changed register conventions. It does
not certify changes of *when* a function is called - that is oracle d.

A cheaper variant applies in phase 4: if the natural C compiles, with the original compiler, to the same bytes as
the stand-in version except for register names and operand order, a symbolic comparison is enough (the analysis
project's `tools/semdiff.py` did this for its "semantic audit"); it is a filter in front of the emulator, not a
replacement.

### 5.6 Oracle d: whole-program determinism

Sources of non-determinism found in the code, and how each is pinned:

| source | where | pinned by |
|---|---|---|
| raw tick counter, incremented by int 8 | `LAB_00040708`, read by 25 functions in 12 modules, saved in `SAVE.DAT` | virtual clock: in test mode the counter advances only in `pf_sleep_until` / the frame limiter, by exactly the ticks waited |
| game clock | `FUN_00029c80` from the timer handler | driven by the same virtual tick |
| BIOS tick count as `srand` seed | `FUN_000411e0` -> `FUN_000390d0`: start-up, twice per monster decision, front end | `pf_boot_ticks` returns the virtual tick |
| `rand` state | C library | follows once every `srand` argument is deterministic |
| keyboard state set in the handler; movement intent | `m40700.c` | recorded input: (frame, event) pairs injected at frame boundaries |
| mouse position, buttons, motion counters; click queue filled from the driver callback | `m29c80.c`, `m43aa0.c` | same |
| frame pacing: wait for 2 ticks, retrace waits | `FUN_0003e614`, `a39922.asm` | virtual clock; retrace wait returns at once |
| sound status polled in wait loops ("until the voice ends") | `m23f70.c:289-312`, `m1b060.c:340` | test audio backend with a deterministic model: a sample lasts a fixed number of ticks derived from its length |
| driver callback drawing the cursor at arbitrary times | `FUN_00029d18` | test backend delivers mouse events synchronously at frame boundaries |
| disk state: `WORK\`, save slots, `GAME.OPT` | `m13a78.c`, `m270ac.c` | each run starts from a fixed directory image |
| compiler memory (build only) | `m26810.c` | not a run-time issue |

Design:

- **Reference build R.** The original executable cannot be given a virtual clock. R is the exact source tree with
  only the platform-facing functions replaced by test versions (the handlers and tick functions of `m40700`,
  `FUN_000411e0`, the mouse entry points of `m43aa0` / `m29c80`, the waits of `m3e340`, the sound status calls).
  Oracle b certifies that every *other* function of R is byte-equivalent to the original. The chain is:
  original =(b)= R =(d)= refactored build.
- **Record.** A session is a file of events per frame, produced by playing R (or the original with a recording TSR;
  not needed if R is used). A frame is one pass of the main loop or of any wait loop that polls input.
- **Replay and log.** In replay mode the test backend feeds the events and writes a log: per frame the CRC of the
  shown page and of the palette; every audio command with its arguments; every file written (name, CRC); every N
  frames the CRC of the game state ranges, enumerated per object by the same list the save writer uses (appendix
  A.1, A.2) plus the transient objects of appendix B.3; and the `rand` state. Two builds are equivalent on a session
  if their logs are equal. A difference is located by frame and by object.
- **Sessions.** A set covering: new game through CODE.1 into CODE.2, every screen (inventory, sheet, spell books,
  automap, options, save / load / quick save, dialogue, cinematics), combat with each attack kind, each spell and
  item use (the debug start variables `ALSIU` etc. and prepared save games make targeted sessions short), level
  changes, rest, death, both endings. Coverage is measured per function by the record build; a function no session
  reaches is listed and needs oracle c or a new session before it may be changed.
- **Running.** Headless under DOSBox-X as the build already does (the game needs the CD image mounted for `RES9` /
  `RES10`), later natively with the test backend - which then runs the same sessions in seconds and becomes the
  permanent regression suite.

Certifies: everything oracle c cannot - reordering inside the frame (rules 6 and 7), the event queue replacing
handler-written globals, the state struct, the save format decoupling (logs include the save files byte for byte),
the platform interface, C renderers (frame CRCs), and the other compilers and backends of phase 5.

Limits: it shows equality on the recorded sessions only. That is why changes are kept small and why oracle b's
allow-list bounds what each step may have touched.

### 5.7 Oracle e: compiler and platform independence

| step | what leaves | what breaks, and how it is found |
|---|---|---|
| Open Watcom 2, same flags, DOS | the exact compilers | nothing in the source (same dialect, `-3s`, pragmas, `__interrupt`, `int386`); all code differs, so a and b end; c and d apply unchanged (same calling convention, 32-bit DOS image) |
| 32-bit gcc / clang, DOS (DJGPP) or native with the test backend | Watcom dialect | `#pragma aux` (161 lines, 16 of them inline machine code, the rest register lists for the assembler interface), 33 `#pragma pack(1)` regions, `__interrupt __far`, `int386`, `<i86.h>`, `#pragma pack` spelling, WASM syntax of the assembler kept as fast paths, `_argc` / `_argv`; struct layout is equal if packing is spelled per compiler; `int` / pointer still 32 bits. Found by compiling; behaviour by d |
| 64-bit | `sizeof(void *) == sizeof(int)` | pointers stored in `int` or in saved records (3.9); `struct CONT` and the 10-byte record that hold pointers; resource ids in `char *`; the 9-byte cache entry; `SINTAB` scaler code (x86-32 machine code as data) and all remaining assembler; the AIL drivers. Requires the save / level formats to be serialised field by field (step 3.5) and the C scalers (4.7). Found by `-Wpointer-to-int-cast`-class warnings, static asserts on every record size, and d |
| big-endian | byte order | every raw `read` into a struct; fixed by the `le16` / `le32` readers of `res` (not a goal; falls out of step 3.5) |

A static assertion per file-format record (`sizeof(struct PC) == 0x248`, `sizeof(struct LEV) == 0x2a4`, 22, 10, 0x41,
0x45, 28, 9, 530, 2049) goes in at phase 1 and stays for ever.

## 6. The plan

Order: everything that oracle a certifies first, then what b certifies, then c and d. Each phase ends in a tag on
a state where its oracle passed on both programs. A step names its oracle; a step without one is not done.

### 6.1 Phase 0 - tooling and safety nets (no source change that the compiler sees)

Entry: this branch. Oracle: a (the build must stay OK throughout).

| task | detail | size |
|---|---|---|
| 0.1 pin every alignment byte | extend `link/*/alignfix.csv` from "bytes that differed" to every padding byte behind a string literal and every `CONST` byte no object record covers (experiment 8); generated from the reference build | 2 files |
| 0.2 symbol database | `names/CODE1.csv`, `names/CODE2.csv`: original name, new name, kind, type, layer / area, confidence (certain / likely / guess), evidence, twin. The single source of names. Seeded from the maps (2087 + 311 symbols) and appendix B | 2 files, ~2400 rows |
| 0.3 name translation in the build | `tools/build.py`: when copying a source to the work directory, replace database names by original names (token-exact; fail on an unknown or ambiguous token). Check mode: the translated text of every file equals the text at tag `phase0-base` | build.py |
| 0.4 `lediff.py` completion | 5.4: constants by content, data-layout verdict, name map, allow-list | 1 tool |
| 0.5 exact build from fragments | `link/exact/<PROG>/<module>.lst`: ordered fragment list; the build concatenates fragments into the module's translation unit (experiment 8). Initially one fragment per module file | build.py |
| 0.6 emulator harness for oracle c | 5.5: image loader, snapshot loader, call set-up, hooks, per-symbol memory diff | new tool |
| 0.7 snapshots | procedure and script to take memory dumps of a running exact build under DOSBox-X and rebase them | script + corpus outside the repository (game data) |
| 0.8 reference build R and the test backend, DOS flavour | replacement functions for timer, input, waits, sound status with record / replay and logging (5.6); `make reference` | ~40 functions in 5 modules |
| 0.9 session corpus and coverage | recorded sessions; per-function coverage report against `functions.csv` | outside the repository |
| 0.10 CI entry points | `make` (a), `make check-b`, `make check-c FUNC=...`, `make check-d` | Makefile |

Exit / tag `phase0`: `make` OK; R replays every session with equal logs twice in a row (determinism of the oracle
itself); R is b-equivalent to the exact build outside the replaced functions; coverage report exists.
Risks: DOSBox-X determinism for R (if two replays of R differ, find the remaining source before going on - this is
the main schedule risk of the whole plan); taking usable snapshots. Parallel: 0.1-0.5 (build side), 0.6-0.7
(emulator), 0.8-0.9 (replay) are three independent lines of work.

### 6.2 Phase 1 - names, types, comments (oracle a)

Entry: `phase0`. Every commit builds with both SHA-1 OK. Nothing here changes what the compiler sees after name
translation, except 1.4-1.6, which the SHA-1 test accepts or rejects one by one (the method of `docs/TYPES.md`).

Naming method (how a name is derived, in order of strength of evidence):

1. **Twins**: a name found for one program names the twin (96 recorded pairs; the functions of twin modules pair up by position).
2. **Library and system contact**: a function that wraps one C library or DOS call is named after it
   (`pf_file_read`), the callers after what they pass.
3. **Strings and file names**: error texts name their function ("Page Stack Overflow" -> `pagestack_push`); a function
   that opens `OBJECTS.DAT` loads item types; message texts name game rules ("%s swings and misses.").
4. **File formats**: a field's meaning is fixed by its use in a data file whose content is visible (`OBJECTS.DAT`
   holds "POUCH"; `NPCS.DAT` holds "ZOMBIE").
5. **Game rules**: AD&D second edition terms where the arithmetic matches (THAC0, saving throw, armour class), the
   game manual's vocabulary for screens and spells.
6. **Call position**: remaining helpers by caller (`combat_...` if only combat calls it).

Confidence is recorded per row; "guess" names are allowed (a guessed name is better than an address) and are
revised freely, because renaming costs nothing under oracle a. The glossary (appendix B) fixes the vocabulary:
one word per concept (member, monster, fixture, item, missile, cell, level, quest flag, tick, page).

| task | detail | size |
|---|---|---|
| 1.1 function names | database rows; sources rewritten from the database by script (`names apply`) | 1018 C functions, 142 assembler routines |
| 1.2 data names | initialised data, uninitialised data (the compiler keeps seeing the fitted `B..._xx` names through 0.3), string and pointer tables | 794 referenced objects (+ unreferenced ones in the maps) |
| 1.3 locals, parameters, struct members, tags | free under oracle a (experiment 6); done per function when it is read | all files |
| 1.4 constants and enums | `0x248` -> `sizeof(struct PC)`, opcode numbers, screen modes, effect bits, resource types, key codes; each accepted by the SHA-1 test | per area |
| 1.5 declarations into headers | per area one header with the single-type symbols (experiment 9: no code change); the 411 multi-type symbols stay declared locally and are listed as phase 4 work; static assertions on record sizes | ~770 of 1881 `extern` lines now, the rest in phase 4 |
| 1.6 record types unified where neutral | continue `docs/TYPES.md`: one member access at a time, kept if the SHA-1 holds | 81 byte-offset party accesses, the per-function 22-byte record types |
| 1.7 comments | history comments (rounds, tool paths) removed from the sources and kept in git history; each function gets a comment saying what it does; each `STANDIN` keeps its mark with the reason | 55 files |
| 1.8 fragment markers | each function (with its private declarations) becomes a named fragment; the fragment list of 0.5 is generated | 1018 fragments |
| 1.9 formats written down | appendix A grows into `docs/formats/*.md`, each field with the code that reads it | 15 file types |

Exit / tag `phase1`: `make` OK; no `FUN_` / `DAT_` name left in the sources except in the database; every function
has a name, a layer / area and a one-line description in the database; `functions.csv` regenerated with names.
Size: all 66 files, mechanically. Risk: low (oracle a); the risk is wrong names, which is why confidence is
recorded. Parallel: fully - by module or area, any number of workers, conflicts only in the database rows.

### 6.3 Phase 2 - layout only: the new tree, two build configurations (oracles a and b)

Entry: `phase1`. Decision recorded here (7.2): **the byte-exact build is kept as a second configuration.**

- `make exact`: for each original module, the build concatenates that module's fragments in original order (the
  `.lst` files), translates names, compiles with the original flags and links in the original order. Oracle a.
  Feasibility: experiments 3, 5, 7, 8 - name translation, comments, file names and fragment inclusion all keep the
  SHA-1; the one byte that moved is pinned by 0.1.
- `make modular`: each new source file is one object, compiled with the flags of the module its fragments come
  from, linked in the new order. Oracle b against the exact build: every function and data object equivalent.

So the same files serve both: a fragment is a region of a new file. The fragments of one new file may come from
several original modules only if those modules share flags; otherwise the file is split by flags (the four `-d2`
modules and the `-oa` / non-`-oa` distinction of `link/CODE2/order.txt`).

| task | detail | size |
|---|---|---|
| 2.1 make fragments self-sufficient | each fragment declares (through its area headers) what it uses, so that any subset compiles alone; experiment 14 shows this is not the case today | the 1112 `extern` lines left by 1.5 |
| 2.2 move fragments into the tree of 4.2 | by the `target` column and the cut table of 4.6; the twins become one file used by both programs where their text is equal after naming, two files where it differs | 55 C files -> about 120 |
| 2.3 uninitialised data | each object's definition stays in a per-module "definitions" fragment that the exact build places first (the `/* BSS */` block); the modular build links those blocks as their own objects in the original order, so the data layout stays identical (needed by oracle c) | 32 blocks |
| 2.4 keep-together constraints | the three inline-expansion groups stay in one file, callee first; functions that compile differently at the start of a file (reported by oracle b) get a neighbour or are noted on the allow-list with a c certificate | measured by the tool |
| 2.5 assembler | files move to `platform/dos`, `thirdparty/ail`, `engine/*/x86`; content unchanged; a45680 and a373e7 are *not* split in the exact configuration (record order), only in the modular one | 11 files |
| 2.6 link scripts | `link/modular/<PROG>/order.txt` by layer: platform, res, engine, game, app | 2 files |

Exit / tag `phase2`: `make exact` OK (a); `make modular` b-equivalent with an empty allow-list or one where every
entry has a c certificate; data layout identical; the modular build passes the d sessions (it must: same code).
Risks: functions that change when their file context changes (carried compiler state: the analysis project measured
the effect only near the start of a file); the `-oe` expansions; `m26810.c`'s `FUN_00026d04`, which may come out
different in the modular build - acceptable there, it only has to stay exact in the exact build.
Parallel: by area after 2.1; 2.1 itself by module.

From here on the modular build is the product and the exact build is the reference.

### 6.4 Phase 3 - interfaces (oracles c and d; b for everything not on the allow-list)

Entry: `phase2`. Function bodies change now. Each step lists the functions it may change (allow-list); `lediff.py`
asserts that all others are still b-equivalent to the exact build; the changed ones pass c where a single function's
effect is preserved, and the whole passes d. The exact configuration stops building these files (it stays buildable
at tag `phase2` as the frozen reference).

| step | change | oracle | size (from the inventory) |
|---|---|---|---|
| 3.1 platform header over the existing code | `pf_*` names for the present wrappers; game and engine code calls them instead of `open` / `read` / `int386` / `inp` directly | b (pure renames and moved calls), c for wrappers that gain a parameter | 52 + 56 functions with direct services; 75 game functions calling platform modules |
| 3.2 input events | handlers post events; movement intent, pause, quit request and the space latch are set by an engine function that drains the queue at the points where the globals are read today | d | `m40700.c` (19 functions), `m29c80.c` click queue, 13 + 9 + 30 callers of key / mouse polls |
| 3.3 time | one engine clock module: raw ticks, game clock, frame mark, wait; `FUN_00029c80` leaves the interrupt handler | d | 25 + 17 + 13 + 9 call sites |
| 3.4 random numbers | `core/rng.c` with the library's generator reimplemented (same sequence; c against `rand`); every `srand` site keeps its seed expression but goes through one function, so the test backend can log it | c, d | 32 + 6 functions |
| 3.5 save and level formats | `res/save_fmt.c`, `res/level_fmt.c`: field-by-field readers / writers into `struct save_image` / `struct level_image`; the game copies between image and globals. Certificate: for every save and level file of the session corpus, read -> write reproduces the file byte for byte, and files written by the new code equal those written by R in the same session | c on the writer functions with a file model; d | `FUN_000166e8`, `FUN_00017938`, `FUN_000271fc`, `FUN_000281b4`, `m26810.c`, `FUN_00014ef0` |
| 3.6 world step out of the renderer | `FUN_0002bdac` is called by the caller of `FUN_0002f1c8` at the same point in the sequence (a wrapper "step and render" keeps the 14 call sites identical in effect); only then are the sites that need "render without step" identified, and none is changed in this phase | d | 14 call sites |
| 3.7 view results instead of side effects | the ray caster returns the cells it crossed; game code applies bits 6 and 10 after the cast, before the world step, which is where the assembler does it today. Needs the C ray caster (3.9) or a minimal patch of the assembler | c (the cast against the assembler: same columns, same cell set), d | `a42620.asm`, `m2af90.c`, `m106c0.c` |
| 3.8 resource loaders | `res_sprite_load` without quit poll and planar conversion; font fetched by the caller; allocator eviction through a callback | c, d | `m172d0` / `m3f960` (33), `m184d0` / `m3e340` (53), `m16f10` / `m40d80` (13) |
| 3.9 C reference implementations of the assembler | per 4.7, each run against its assembler original by c with generated inputs over the VGA model, then by d (frame CRCs) | c, d | 142 routines minus AIL; 13725 lines |
| 3.10 game state struct | globals become members of `struct game_state` / `struct view_state`, one group at a time (party, level tables, clock, flags); accesses keep their form (`g->party[i].hp`). The data layout changes, so snapshots are translated per symbol through the database from now on | d; b no longer applies to the touched functions | 140 cross-layer objects, 48 used by 5 or more modules |
| 3.11 UI out of rules | rule functions return a result or request (message id, "need target") and the UI part moves to `game/ui`; one function pair at a time | d | section 3.8 lists the worst: rest, target pickers, script opcodes, mirror, item use |
| 3.12 engine does not call game | cinematic end, cursor shape, sprite pass predicates, decals become callbacks or scene data | d | 21 upward edges of 2.3 |

Exit / tag `phase3`: no upward call (`tools/refactor/layers.py` reports 0); `game` includes no platform header;
`res` calls no draw function; all sessions equal; original save games load and re-save identically.
Risks: 3.6 / 3.7 (order inside a frame; `rand` consumption order), 3.10 (large, mechanical, but ends oracle b), 3.9
(self-modifying loops and the two suspected original defects of 4.7: the reference must reproduce what the original
does, including the defect, until phase 6). Parallel: 3.1-3.5 and 3.8-3.9 are independent of each other; 3.6, 3.7,
3.10-3.12 touch the same functions and go in sequence.

### 6.5 Phase 4 - stand-ins out, natural C (oracles c and d)

Entry: `phase3`. Per function: remove the `STANDIN` constructs, give each record one type, replace byte-offset
views by members, pointer / int casts by typed pointers or handles, per-function record types by the shared ones.

| class (README, "Stand-ins") | count | treatment |
|---|---|---|
| expression forms and temporaries | 389 | rewrite naturally; c per function |
| views (cast macros on symbol names) | 168 (+ the 520 name macros of 3.11) | member access; c |
| dead reads | 12 | delete; c shows no effect |
| `farproc.h`, `xib.asm`, fitted `_BSS` names and blocks, `db` / `org` lines in assembler | - | delete; d |
| 411 multi-type symbols | 411 | one declaration in the area header; c per using function |

Exit / tag `phase4`: no `STANDIN` mark; no cast view; compiles without warnings at the compiler's highest level
under the original compiler and Open Watcom 2; sessions equal. Size: the 47 files with marks; in practice every
function of the 16 game modules is read once more. Risk: per function small, total volume large; a stand-in that
hides a real behaviour (a `volatile` that stood for a hardware read order) - c with the port trace catches it.
Parallel: fully, by function; the allow-list keeps workers from colliding.

### 6.6 Phase 5 - portability (oracles d and e)

Entry: `phase4`. Steps in the order of 5.7: Open Watcom 2 (DOS); native test backend (32-bit host build, sessions
run without DOSBox); a real modern backend (video surface, input, audio through `pf_audio.h` with an XMIDI player
and a VOC mixer replacing AIL; files; the launcher's role taken over by `app/`); 64-bit. Exit / tag per step: all
sessions equal on that configuration (frame CRCs equal where the backend renders through the engine's software
path; audio equal as command streams). Risks: AIL replacement (sound is compared as commands, not as samples -
what the player hears is outside every oracle here), `SINTAB` code blobs, the launcher contract (the configuration
block address in `argv`).

### 6.7 Phase 6 - improvements (not lossless, by definition)

Policy: one switch per change (`FIX_xxx` in one header, default off), a note in `docs/fixes.md` (what the original
does, evidence, what the fix does, which sessions change), and the default configuration keeps passing every
session. A fix is turned on by default only by an explicit decision, after which the affected sessions are
re-recorded and the old logs kept under the previous tag. Candidates seen in this investigation: frame-rate-bound
simulation (3.3), reseeding of `rand` in render code (3.5), the 15-byte write (3.6), the latch copy in horizontal
scrolling and the off-by-one patches of the scaled blits (4.7), `NPCS.DAT` / `OBJECTS.DAT` handles left open when the
count is zero, the early prototypes that contradict definitions (experiment 9).

### 6.8 Summary of oracles per step

| phase / step | a | a' | b | c | d | e |
|---|---|---|---|---|---|---|
| 0 tooling | x | | x (R) | | x (R twice) | |
| 1.1-1.3, 1.7-1.9 names, comments, fragments | x | | | | | |
| 1.4-1.6 constants, headers, types | x | | | | | |
| 2 tree, exact configuration | x | | | | | |
| 2 tree, modular configuration | | | x | (c for allow-list entries) | x | |
| 3.1 platform names | | | x | x | x | |
| 3.2, 3.3, 3.6, 3.10-3.12 structure | | | x (untouched functions) | | x | |
| 3.4, 3.5, 3.7-3.9 function-local | | | x (untouched) | x | x | |
| 4 stand-ins | | | x (untouched) | x | x | |
| 5 compilers, backends | | | | x (same-convention builds) | x | x |
| 6 improvements | | | | | x (default off) | |

## 7. Decisions for the owner

1. **Two programs or one?** CODE.1 and CODE.2 share a library but nothing above it; CODE.1 is 54 game functions.
   *Recommendation:* keep two programs and the launcher contract through phase 4 (it is part of the observable
   behaviour: `CHARS`, exit codes); share the library as one source from phase 2; merge into one executable as a
   phase 5 backend decision, when the launcher is replaced anyway.
2. **How long does the byte-exact mode live?** *Recommendation:* as a live build configuration to the end of phase 2
   (experiments 3, 5, 7, 8 show it is cheap); from phase 3 as the frozen tag `phase2` that produces the reference
   executables and R. Keeping it alive through phase 3 would mean two versions of every changed function.
3. **How far to rename before splitting?** *Recommendation:* completely (phase 1 exit), because renames cost
   nothing while oracle a holds, and a split made with wrong names puts code in the wrong directory.
4. **Name mechanism.** Back-translation in the build (experiment 3) against same-length names (experiment 1)
   against accepting oracle a' for CODE.2 (experiment 2). *Recommendation:* back-translation: free names, exact
   bytes, and the uninitialised names stay fitted without appearing in the sources.
5. **Are the assembler routines rewritten in C?** *Recommendation:* yes, a C reference for everything except AIL and
   the driver callback stub; the assembler stays as the DOS fast path and as the test vector generator (4.7).
6. **Video interface shape.** Planar primitives behind the platform interface (i) or a linear back buffer copied on
   flip (ii) (4.3). *Recommendation:* (i) in phase 3, (ii) as an option in phase 5.
7. **Target compilers and platforms.** *Recommendation:* Open Watcom 2 / DOS first (smallest step, same dialect),
   then a 32-bit host build with the test backend (makes the regression suite fast), then a modern backend, 64-bit
   last. Which modern platform layer (for example SDL) is open.
8. **Save compatibility.** Must saves of the original load for ever, and must new saves stay loadable by the
   original? *Recommendation:* read and write the original format bit-exactly as format version 0 (it is the
   oracle); any new field goes into a versioned extension that the original ignores or a separate file.
9. **Bug policy.** *Recommendation:* 6.7 - default off, one switch each, never inside a lossless step.
10. **Where the test data lives.** Sessions, snapshots and logs contain game data and cannot go into this
    repository. *Recommendation:* a private companion directory referenced by a path in `build.cfg`; the repository
    holds the tools and the expected log hashes only.
11. **Dead and debug code** (unreferenced screenshot writer in `a373e7.asm`, the environment-variable start, the
    "LZW not active" path, 17 unreferenced variables). *Recommendation:* keep through phase 2 (they are bytes of the
    image), remove in phase 4 with a note; keep the debug start, it makes short test sessions possible.
12. **Legal.** The repository is reverse-engineered source of a commercial game under an MIT licence file, without
    original binaries. The refactored source remains a derivative of the original program; nothing in this plan
    changes that, and the plan adds no third-party material to the repository. AIL stays third-party code that is
    present only as transcribed assembler. This is a statement of fact for the owner's attention, not legal advice.

## 8. Pilot: LZSS unpacker + packed-blob loader + file access

The smallest vertical cut that exists in both programs, crosses three layers and exercises every oracle.

Code: `a1db80.asm` `FUN_0001db80` / `a476f0.asm` `FUN_00047700` (LZSS: 4096-byte ring pre-filled with 0xFE, start
0xFEE, flag bits LSB first, 1 = literal, match = 12-bit position + 4-bit length + 3); its byte source
`FUN_00017360` / `FUN_0003f9e4` (1 KB buffered reader on the current file) and sink `FUN_0001738c` /
`FUN_0003fa30`; the start function `FUN_0001746c` / `FUN_0003fb04`; the type 6 / 7 resource loader `m1e190.c` /
`m47590.c` (u16 unpacked size + LZSS stream); the file wrappers `m161c0.c` / `m411e0.c` it reads through. About 12
functions per program. Data to test with: `RES3` and `RES4` hold only such resources.

Steps:

1. *Phase 0 subset.* Pin the alignment bytes (0.1). Seed the symbol database with these functions and their data;
   add name translation to the build (0.3). **Oracle a**: `make` OK with the new names in the sources.
2. *Names and comments* for the 12 + 12 functions, their locals, the stream state variables; write
   `docs/formats/res-packed.md`. **Oracle a.**
3. *Fragments and tree.* Mark the functions as fragments; create `src/res/lzss.asm` (from the two assembler twins:
   check that their text is equal after naming, else keep two), `src/res/stream.c`, `src/res/packed.c`,
   `src/platform/dos/file.c`; exact configuration from fragment lists. **Oracle a** (`make exact`). Modular
   configuration with these as separate objects. **Oracle b** (`lediff.py`: all functions equivalent; expect the
   moved ones "at another address").
4. *Harness.* Build the oracle c harness far enough to call `FUN_00047700` with a scripted byte source and sink
   (intercepted calls). Inputs: every type 6 / 7 entry of `RES3` / `RES4`, plus generated streams (random flags and
   matches, truncated input, matches reaching back over the 0xFE fill, the sink's "done" flag raised mid-match).
5. *C reference.* `src/res/lzss.c` with the interface of 4.4; compiled with the original compiler into the modular
   build in place of the assembler. **Oracle c**: same output bytes, same number of source calls, same sink calls
   and stop position as the assembler on all inputs. Then the loader calls it through a function pointer pair
   instead of the fixed globals. **Oracle c** on the loader (file reads intercepted, compared as a trace).
6. *Platform call.* The loader and the stream reader call `pf_file_read` / `pf_file_seek`. **Oracle b** for the
   wrappers (renamed only), **c** for the two changed callers.
7. *Whole program.* Reference build R with the virtual clock; record one session per program that loads packed
   resources (CODE.2: enter a level and open a screen that uses `RES3`; CODE.1: the title sequence). Replay on R
   and on the modular build with the C unpacker. **Oracle d**: equal logs.
8. *Second compiler.* Compile `lzss.c`, `stream.c`, `packed.c` and a file backend on the host with gcc or clang and
   unpack all of `RES3` / `RES4`; compare with the bytes the emulated original produced in step 4. **Oracle e**
   (for this slice).
9. Write down what each step cost and what broke; adjust sections 5 and 6.

Exit: tag `pilot`; both programs load packed resources through `res/` and `platform/` code in the modular build; the
exact build still gives both SHA-1 values.

## 9. Not verified

- **DOSBox-X determinism for oracle d** was not tested; no record / replay run was made. The pinning table of 5.6
  comes from reading the code. If a source of non-determinism is missing, R's two replays will differ in phase 0.
- **Running the game headless** (CD image mounted, no display) was not tried.
- **Oracle c** is specified, not built. Unicorn is installed and runs 32-bit extender code in the analysis
  project's compiler tracing; calling game functions on memory snapshots was not tried, nor was taking snapshots.
- **Experiment coverage**: each row of 5.2 is one trial. In particular CODE.1 keeping its SHA-1 under free-length
  names (experiment 2) and `m26810.c` surviving text changes (experiments 5, 6) are observations, not rules; short
  names for CODE.2, `m26810.c` from fragments and "another function first in the file" were not tried. Header
  comments were not stripped (only the C files).
- **The modular build of phase 2** was not attempted beyond experiments 10-12 (one small module split, three swaps).
  How many functions change when their file context changes is unknown; the analysis project measured the effect
  only near the start of a file.
- **Function descriptions and proposed names** (appendix B, `modules.csv`) come from one read-through. The large
  assembler files were read in less depth than the C files; three C modules (m186c4, m1eee0, m23f70) were read by
  their in-source descriptions plus selected bodies. Names marked `?` are guesses.
- **Inferred, not read in code**: what `R.EXE` does; the tick rate under AIL (18.2 Hz); the meaning of the int 33h
  AX=53C1h query; `RES9` / `RES10` being on the CD path; which `LEV` members are ceiling / floor textures; the two
  suspected original defects in the assembler (4.7).
- **Source comments found wrong during the read-through** (to be fixed in phase 1): `VMODE.w` is the row count and
  `.h` is 320; `FUN_00019378` is cache eviction, not a menu key; `m19be0.c` dispatches scaled blits, not lines;
  `FUN_0001c4e0` / `FUN_00037f24` play a sample, not music; `FUN_0001cf44` / `FUN_00043af4` call int 33h, not int
  15h; the `OBJECTS.DAT` table is items, not monsters; `FUN_00026524` starts a dialogue script, not a level; the
  ring buffer `DAT_0005a63a` is the click queue, not sound events.
- **The call graph** is textual. It includes calls through macros and inline-expanded calls, and it misses calls
  through function pointers (state machine tables such as `PTR_FUN_0003085c`, hooks, the AIL thunks' targets).
- **Layer assignment** is per module. The percentages of 2.3 would change with a per-function assignment, which
  phase 1 produces.

## Appendix A. File formats read from the code

Sizes were checked against the game's files where a file exists (marked ✓).

### A.1 `SAVE.DAT` (`FUN_000166e8`, `m13a78.c:1324-1445`; read by `FUN_00017938`) ✓ 9288 bytes with N = 0

| offset | size | source object | meaning |
|---|---|---|---|
| 0x000 | 0x32 | `DAT_00056461 + slot * 0x32` | slot name |
| 0x032 | 0x20 | `B00072200_ew` | 256 quest flags |
| 0x052 | 4 | `DAT_0005c6c8` | level |
| 0x056 | 4 + 4 | `B000755d0_ao`, `B000755d4_ak` | party position, 16.16 |
| 0x05e | 4 | `DAT_0005c658` | facing, degrees |
| 0x062 | 2 + 2 + 4 + 2 | `DAT_0005f03c`, `DAT_0005f03e`, `DAT_0005fd08`, `DAT_00056dae` | effect counters (*inferred*) |
| 0x06c | 4 | `FUN_00040700()` | raw timer tick |
| 0x070 | 4 | `DAT_0005cf4c` | time of day, 16.16 hours |
| 0x074 | 2 + 1 | `DAT_00058600`, `DAT_00058602` | held item, identified flag |
| 0x077 | 0x920 | `B000718e0_iO` | `struct PC[4]` |
| 0x997 | 4, N x 0x16 | `DAT_0005c038`, `B000748ec_bk` | counted 22-byte records (missiles / effects) |
| + | 8 | `DAT_0005d8a8`, `DAT_0005d8ac` | spell panel member per side |
| + | 4 | `DAT_0005a7e4` | game clock |
| + | 938 | `DAT_00057330[t].slots[]`, mask byte, t = 0..61 | container contents |
| + | 4 + 4 | `DAT_0005f920`, `DAT_0005f91c` | light levels (meaning open) |
| + | 0xf | `DAT_000567ec` (14 bytes) + 1 byte of the next object | item charges |
| + | 0x16d0 | `DAT_0005a808` | ten NPC templates of 0x248 |
| + | 0x10 | `DAT_00056fa0` | four open-container records |

The last three blocks are optional on load. Level state is not in this file.

### A.2 `WORK\LEVnnn.DAT` (`FUN_000271fc`, `m270ac.c:67-146`) ✓ `LEV022.DAT` 6028 bytes

Byte 0 unwritten; 7 section offsets (u32) at 1; `struct LEV` (0x2a4) at 0x1d; map rows `h x w x 2`; per column a
counted list of 10-byte cell-object records, one byte `DAT_0005cf50`, a second per-column list; monsters
`nent x 0x16`; u16 count + doors `x 0x16`; floor objects `x 0x16`; 50 trigger scripts x 26 bytes; automap: w, h,
`w * h` cell classes, u32 length + notes.

### A.3 `LEVELS.DAT` (`FUN_000281b4`, `m270ac.c:279-490`) ✓ 499878 bytes, 32 levels

u32 count, 32 u32 offsets; per level the header, map and scripts as in A.2, but one per-column list, no count
word, and monsters / doors / floor objects as 11-byte packed records {s16 kind, cell and fraction for two axes, u8
direction} that the loader expands to 22 bytes (rolling hit points while doing so).

### A.4 Others

- `RESn`: u32 count, count u32 offsets; entry = `EH`, u8 type, u16 header length, header, payload. Types: 1 sprite
  set, 2 font (width table + sprite set), 3 u32 length + XMIDI, 4 u32 length + VOC, 5 0x1c-byte header + data,
  6 / 7 u16 unpacked size + LZSS.
- Sprite set: s16 frames, s16 rows, u8 columns / 8, u8 key colour, u8 compression (0 raw, 1 RLE, 3 LZSS), u8 strip
  flag; in memory 8-byte header and per frame 4 planes.
- `INFO.DAT` ✓: 13 ASCII flags, u16 length, path. `COLORS` ✓ 11521 = 1 + 15 x 768. `CHARS`: 0x920. `OBJECTS.DAT` ✓:
  u32 n (336), n x 0x41. `NPCS.DAT` ✓: u32 n (83), n x 0x45. `INIT` ✓ 1879 bytes: 18 u16 base ids, then counted
  tables of 7- and 8-byte records. `T`: u32 offsets at 4 + 4k, string = u16 length + bytes XOR 0xDC. `GAME.OPT`: 14
  bytes from `DAT_0005c025`. `SOUND.CFG`: 0x3b bytes (device words, two driver file names, mode word, brightness at
  0x6c of the block). `SINTAB`: 0x708 sines, 0xe10 tangents, row factors, column angles, shade words, then per
  height a 0x204-byte header + x86 scaler code.

## Appendix B. Glossary seed

### B.1 Vocabulary

member (one of the four party records, `struct PC`, 0x248 bytes) · monster (`MONR`, 22 bytes, 100) · fixture / door
(`OBJR`, 450) · floor item (`OBJR`, 300) · missile (`OBJR`, 150) · cell (map word; bit 6 in view, bit 10 seen) ·
column record (`struct COL`, 28 bytes, one per screen column) · draw list (sorted sprites of one page) · quest flag
(256 bits) · raw tick (18.2 Hz counter) · game clock (ticks while the game runs; 0x438 per hour) · page (one of two
VGA pages) · resource (entry of a `RESn` file) · trigger script (26 bytes, 5-byte operations) · dialogue script
(interpreter of `m23f70.c`) · item type (`OBJECTS.DAT` record) · monster type (`NPCS.DAT` record).

### B.2 Function names proposed by the read-through (selection; the full list goes into the database in 0.2)

Library (CODE.1 name / CODE.2 twin where known): `FUN_000162a8` / `FUN_000412a0` file_open_read ·
`FUN_00016304` / `FUN_000412ec` file_read · `FUN_00016320` / `FUN_00041304` file_write · `FUN_0001633c` /
`FUN_0004131c` file_seek · `FUN_000161c0` / `FUN_000411e0` bios_ticks · `FUN_000171c8` / `FUN_0004104c` mem_alloc ·
`FUN_00017240` / `FUN_000410b0` mem_free · `FUN_00017f50` / `FUN_00040700` ticks · `FUN_0001831c` /
`FUN_00040b40` key_peek · `FUN_000182c0` / `FUN_00040aec` key_get · `FUN_0001954c` / `FUN_0003f29c` res_get ·
`FUN_00018e3c` res_load · `FUN_00019378` res_evict_lru · `FUN_000195bc` / `FUN_0003f2ec` sys_init ·
`FUN_00019814` / `FUN_0003f580` fatal · `FUN_0001767c` sprite_load · `FUN_00017c0c` draw_string ·
`FUN_00016bc0` set_clip · `FUN_00016588` / `FUN_000391b0` set_draw_page · `FUN_00016618` / `FUN_00039234`
set_palette · `FUN_0001db80` / `FUN_00047700` lzss_unpack · `FUN_0001b76c` song_start · `FUN_0001c4e0` /
`FUN_00037f24` sfx_play.

CODE.2 game: `FUN_0002fc14` main_loop · `FUN_00030440` game_init · `FUN_000305b4` game_exit · `FUN_0002f1c8`
render_frame · `FUN_0002bdac` world_step · `FUN_0002c328` roll_dice · `FUN_0002c124` / `c160` / `c1a0` / `c1dc`
quest_flag set / clear / toggle / test · `FUN_0002ce68` story_event_dispatch · `FUN_0003e120` party_motion_update ·
`FUN_0003dbac` party_move · `FUN_0003d5d0` can_stand_at · `FUN_0002b760` monster_think · `FUN_0002bbd8`
monster_move · `FUN_0001e5f0` party_attack · `FUN_0001d550` monster_attacks_party · `FUN_0001e284` damage_monster ·
`FUN_0001cd44` damage_member · `FUN_0001cee4` saving_throw · `FUN_0001dda4` award_xp · `FUN_0001b950` cast_spell ·
`FUN_00018a80` launch_missile · `FUN_0001893c` expire_timed_effects · `FUN_00036018` use_hand · `FUN_0001efa0`
armour_class · `FUN_00023118` inventory_loop · `FUN_000102a8` run_trigger_script · `FUN_00025534` script_step ·
`FUN_00026524` start_encounter · `FUN_000281b4` level_enter · `FUN_000271fc` level_save_work · `FUN_000166e8`
save_write · `FUN_00017938` save_read · `FUN_000180ac` game_menu · `FUN_0001461c` rest_party · `FUN_00013634`
automap_screen · `FUN_00023ef8` play_cinematic · `FUN_00029888` intro_and_title · `FUN_00028d90` manual_word_check ·
`FUN_000434c4` view_cast · `FUN_000435dc` view_draw_walls · `FUN_0003c294` draw_view_sprites · `FUN_00046cec`
draw_scaled_sprite · `FUN_000414b0` draw_sky · `FUN_00029c80` tick_hook · `FUN_00029cc4` game_ticks ·
`FUN_0002a510` page_show · `FUN_0002a1f4` mouse_buttons · `FUN_0003e608` / `FUN_0003e614` frame_mark / wait_ticks.

CODE.1: `FUN_00014dc4` game_init · `FUN_00014978` creation_loop · `FUN_000145fc` title_animation · `FUN_00013884`
roll_character · `FUN_00014ef0` write_chars · `FUN_00015014` finish_and_exit · `FUN_00015f4c`
assign_start_equipment · `FUN_00015b64` kd_nearest.

### B.3 State classification of the most shared objects of CODE.2

- **Game state, saved**: the objects of A.1 and A.2 - party `B000718e0_iO`, quest flags `B00072200_ew`, level
  `DAT_0005c6c8`, position `B000755d0_ao` / `B000755d4_ak`, facing `DAT_0005c658`, time of day `DAT_0005cf4c`, game
  clock `DAT_0005a7e4`, held item `DAT_00058600` / `02`, level header `B00075618_b1`, map `B000698e0_b7`, monsters
  `B00064d80_ay`, fixtures `B00072238_dL`, floor items `B00067618_e7`, missiles `B000748ec_bk`, per-column cell
  object lists `DAT_0005cb3c` / `DAT_0005cd3c`, trigger scripts `*DAT_0005cf44`, automap `DAT_00051760` and notes
  `DAT_00055760`, NPC templates `DAT_0005a808`.
- **Game state, not saved**: pending story event `DAT_0005bf44`, dialogue script registers (`DAT_00057fec`,
  `DAT_00057fd4`, timers `B00064024_ck`), movement intent `B000758fc` / `fe`, speeds `DAT_0005c6e8` / `ec` / `f0`,
  stepping mode `DAT_0005c02f`, monsters-active flag `DAT_0005bf38`.
- **Static game data**: item types `B000755d8_aw`, monster types `B00072230_c4`, `INIT` base ids (`B000758dc_cl`,
  `B000758bc` and others), container layout part of `DAT_00057330`.
- **Engine / view state**: back page `DAT_0005c050`, column records `B00065a18_cn`, draw lists `B00077148_eJ` with
  counts `DAT_0005f038`, camera scalars `B000755e0`..`B00075610`, shade table `B000758c4`, palette `DAT_0005c054`,
  screen mode `DAT_0005d680`, click boxes `DAT_0005d684`, scratch text `DAT_0005759c`, message text `B00064580_eK`.
- **Platform state**: raw ticks `DAT_0005f58c` (also saved: A.1), key state `DAT_0005f570`..`DAT_0005f590`, mouse
  record `DAT_00059e31`, click queue `DAT_0005a63a`, configuration block pointer `DAT_0005f050`, VGA page address
  `DAT_0005fdbc`, DOS find record `B0007b6d0`.
