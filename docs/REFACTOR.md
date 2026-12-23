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
12 C modules and 3 assembler files of CODE.1 have a twin in CODE.2 with nearly the same function list (6 of the 14
pairs differ in count or order; `docs/refactor/twins.csv` pairs the symbols), and three more correspond to parts of
CODE.2 files. The library uses the Miles AIL/32 sound system (assembler, third party) and
unchained VGA ("mode X", 320x400).

**Layers (target).** Dependencies point down only:

    app/code1, app/code2      program entry, main loop wiring
    game                      party, characters, combat, spells, items, monsters, level rules, scripts, quest state
    engine                    2D drawing on a surface, text, palette effects, UI helpers, 3D view, audio sequencing,
                              frame loop, save/load framework
    res                       file formats: RESn archives, sprites, LZSS, palettes, strings, level and save formats
    platform                  video surface / pages / palette, input events, timer, audio device, files, memory
                              (backends: dos; fake (for tests); later a modern one)

**Where the layers are entangled today** (section 3): the timer and keyboard interrupt handlers write game variables;
the world simulation step is called from inside the frame renderer; the ray caster (assembler) sets the "seen" bits
of the map, which the automap and the monster wake-up rule read; the random generator is reseeded from the timer
inside monster AI, sprite collection and sky drawing; save files are raw dumps of globals and of `struct` arrays;
101 of 398 game functions of CODE.2 call drawing modules directly, 75 call platform modules directly; the mouse driver
callback draws the cursor from interrupt context.

**How a step is certified** (section 5). While the bytes do not change, by comparing bytes; once function bodies
change, by a test suite whose expected values were captured from the byte-exact build (owner decision: unit and
integration tests are preferred to emulated differential execution and session replay; those are described in
appendix C as considered and not chosen).

| | gate | certifies |
|---|---|---|
| a | SHA-1 of both executables (`make`) | renames, comments, formatting, local names, file names, files assembled from fragments |
| a' | identical loaded image (`tools/refactor/lediff.py`) | the same, where only the order of relocation records moved |
| b | every function and data object byte-equal modulo addresses (`lediff.py`) | splitting and reordering files, new link order; and, later, "nothing but the listed functions changed" |
| c' | unit tests: characterisation tests per function or small cluster, expected output captured once from the exact build's own objects | rewritten function bodies (stand-in removal, C for assembler, types) |
| d' | integration tests: subsystems driven through fakes of the platform modules (virtual clock, scripted input, files in a test directory, video read back), expected output from the exact build | changes across functions: interfaces, state struct, save / level formats, frame order |
| e | the same suites built with another compiler / for another platform | compiler and platform independence |

The rule that replaces "no step without an oracle": **a function may not be changed until tests that name it pass
against the unmodified exact build**; tests are written first, on unmodified code, and the exact build stays
buildable as the source of expected values.

**Measured** (sections 5.2, 5.5, 5.6 and 5.8; 32 experiments with the real tools).
- Renaming all 2087 functions and initialised objects keeps both SHA-1 values if the names keep their length; with
  free-length names CODE.1 still matches and CODE.2 keeps an identical loaded image but 12 of 78 pages have their
  relocation records in another order. Removing every comment and blank line, renaming locals at 6238 places,
  renaming module files, and compiling a module from `#include`d fragments keep the SHA-1. Splitting a file or
  swapping two functions keeps every function byte-equal (gate b) but not the file. So a build mode that translates
  names back and concatenates fragments in the original order reproduces the SHA-1 from a reorganised tree.
- A DOS test executable that links an **unmodified object of the exact build** with a test driver and generated
  stubs is compiled, linked and run in one headless DOSBox-X run of **1.3 to 1.5 s** (dice roll and quest flags
  inside the 18 KB module that holds `main`, with 107 function stubs and 62 data stubs generated; the same with the
  9.5b tools for CODE.1); 21 round-trip vectors through the assembler LZSS unpacker take 14.6 s, nearly all of it
  the test's own brute-force compressor under emulation. Functions can therefore be tested before any byte changes.
- Testability (section 5.7, `docs/refactor/testability.csv`): of the 1018 C functions 232 are pure or nearly pure,
  111 transform game state without touching hardware (together 343, 34%, but only 19% of the code bytes), 575 reach
  drawing, input, files, timer or sound through their callees and need the platform seam, 100 are hardware
  functions themselves. Three quarters of the code can only be tested through fakes: the integration level carries
  most of the weight.
- A class 2 (state fixture) unit test works as designed (experiment 31: the character roll of CODE.1, 108 cases in
  2.2 s); its first run found that the function leaves work values in two more module variables than expected.
- The whole unmodified CODE.1 runs headless under DOSBox-X from a 100-line test launcher that supplies the
  configuration block, and ends with exit code 10 on typed Esc keys in 6.4 s (experiment 32). It cannot be driven
  through character creation from outside: creation takes mouse clicks only, and each roll is seeded from the tick
  count at the moment of the click. `CHARS` as a golden therefore needs the relinked program of 5.6.
- Interrupt-level code is testable too (section 5.8, experiments 18-23): the unmodified timer / keyboard module
  installs its handlers in a test executable, the handlers are fired by software (through the vector and with
  `int 8` / `int 9`) and by the emulated timer, scan codes are put into port 60h with keyboard controller command
  D2h, the mouse driver callback is entered through an assembler thunk; 44 deterministic checks run in 1.5 s. The
  same test sources, with the names translated through a twin table, pass on CODE.1's objects with the 9.5b tools
  (experiments 24-30): the tests expose three behavioural differences between the timer / keyboard twins and none
  in the callback stub, the sound modules' quiet state and the LZSS unpacker. One thing differs in the tools: a
  CODE.1 test that executes `int 8` dies under the extender shipped with 9.5 and passes under the game's own. What
  no test shows is a handler preempting other code: for that there is a checklist of the 93 data objects shared
  between handler context and the rest (`docs/refactor/isr_shared.csv`).

**Phases** (section 6): 0 test infrastructure (framework, `make test`, stub generator, capture of expected values
from the exact build, fake platform modules, coverage report); 1 names and types, with unit tests written alongside
(gate a for the sources, tests green on the exact build); 2 new directory tree with two build configurations,
"exact" and "modular" (a + b, tests green on both); 3 interfaces: platform API and the fake backend, handlers split into a hardware shell and a plain logic function,
resource loaders, explicit game state, save format decoupled from memory (c' + d'); 4 stand-in removal and natural C (c');
5 second backend and modern compiler, tests run natively (e); 6 improvements, each behind a default-off switch.

**Decisions for the owner** (section 7), with recommendations: keep two programs but one shared library; keep the
exact build buildable to the end of phase 4 as the source of expected values; name completely before splitting;
C reference implementations for all assembler except the AIL library; expected values made from synthetic vectors
are committed, those derived from the game's data files are generated locally and never committed; coverage gate
per function; Open Watcom 2 as the first new compiler; bug fixes only behind switches.

**Pilot** (section 8): the LZSS unpacker with the packed-blob resource loader and its file access, test first.

Contents: 1 method and tools · 2 inventory · 3 entanglement · 4 target architecture · 5 lossless: gates, experiments,
tests, testability · 6 phased plan · 7 decisions · 8 pilot · 9 unverified · appendix A file formats · appendix B
glossary seed · appendix C considered and not chosen.

## 1. Method and tools

| file | what it is |
|---|---|
| `tools/refactor/inventory.py` | parses the C and assembler text and the WLINK maps (run after `make`); writes the four CSV files below |
| `docs/refactor/modules.csv` | one row per module: layer, twin, target directory, description (from `module_notes.csv`, hand-written) and measured columns: size, functions, stand-ins, call edges out / in, shared objects, platform services, C library calls, file names |
| `docs/refactor/functions.csv` | one row per function (1160): module, address, size, source line, stand-in marks, services |
| `docs/refactor/calls.csv` | the call graph: 3247 edges (caller, callee, their modules) |
| `docs/refactor/globals.csv` | the data access matrix: 794 referenced data objects with defining module and the functions per module that use them |
| `tools/refactor/layers.py` | layer-to-layer call matrix, the upward calls and the upward data references of the modular build, from its objects' fixups (step 3.12; `--inventory`: the phase-0 matrix of section 2.3 from the CSV files; `--check`: exit 1 while an upward call is left) |
| `tools/refactor/objdiff.py` | compares the objects of two builds and classifies each difference (names / debug / record cuts / relocations / data / code) |
| `tools/refactor/lediff.py` | compares two executables at the levels a, a', b of section 5 |
| `tools/refactor/experiments/` | the source transformations and runners of the experiments in section 5.2 |
| `tools/refactor/testexe.py`, `tests/proto/` | prototype of `make test`: builds a DOS test executable from a driver, unmodified objects of the exact build and generated stubs, and runs it in one DOSBox-X run (section 5.5, experiments 15-17) |
| `tools/refactor/testability.py`, `docs/refactor/testability.csv` | testability class of every function with the reason (section 5.7) |
| `tools/refactor/isrshared.py`, `docs/refactor/isr_shared.csv` | data objects shared between interrupt-level code and the rest: the preemption review checklist (section 5.8) |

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

Symbol by symbol the pairs are in `docs/refactor/twins.csv` (`tools/refactor/twins.py`; 401 rows: functions, the
initialised and the uninitialised objects each pair owns, and hand-entered pairs outside whole-module twins). "The
same function list" holds for 8 of the 14 pairs. Not for: `m17f50` / `m40700` (the empty function lies behind the
keyboard handler in CODE.1 and ahead of it in CODE.2; the handler is a `FUN_` in one and a `LAB_` in the other),
`m184d0` / `m3e340` (one function each without counterpart), `m1be70` / `m42150` (CODE.2 has the 3860-byte
`FUN_000425b0`, CODE.1 `FUN_0001c254`), `a19ca0` / `a39922` (22 routines of equal size, one of them at another
place in the file, two without counterpart on each side), `a1db80` / `a476f0` (the unpacker is byte-size equal, the
strip merge is 336 against 328 bytes, CODE.2 has a 16-byte routine more), `m1e190` / `m47590` (4 against 2). The
table pairs C functions by aligning the two size sequences and is a *proposal* per row until a twin test has run on
the pair (5.5): 208 of the 255 paired functions differ in size because two compilers made them.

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
            platform/dos | platform/fake | platform/<modern>      a backend implements the interface, calls nothing above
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
        dos/           file.c mem.c irq.c mouse.c mouse_cb.asm vga_modex.asm speaker.c        fake/          backend for tests: memory surface, scripted input, virtual clock, test directory, audio log (phase 3)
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
/* lane 5.N (owner's decision 2026-12-07): realised at the AIL call level - include/pf_audio.h, 27 calls one to one onto
   the AIL entries and pfa_*; 6.6 "Status: 5.N" */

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
| a1c7a0 (scaled blits, CODE.1) | optional fast path | yes (nearest neighbour) | three self-modifying patches are off by one byte in the original; the goldens taken from the assembler decide what the observable behaviour is |
| a1db80 / a476f0 (LZSS, strip merge) | no | yes | trivial; the pilot |
| a16060, mouse stub of a373e7 | yes (driver callback, stack switch) | none needed | DOS backend only |
| a373e7 rest (compass, animation decoders) | no | yes | the screenshot writer is unreferenced: drop after phase 2 |
| a42620 (ray caster, wall columns) | optional fast path | yes; needs a C column scaler replacing the `SINTAB` code blobs (step 0x800000 / height) | sets map bits: rule 6 |
| a43de0 (floor, ceiling, quads) | optional fast path | yes | self-modifying immediates become locals |
| a45680 fixed-point, projection | no | yes | |
| a45680 scaled sprites (`FUN_00046cec`) | optional fast path | yes, with the C column scaler | patches and calls `SINTAB` code |
| a1e3b4 / AIL part of a45680, m1f750 | yes, unchanged, as `thirdparty/ail` | no; other backends implement `pf_audio.h` instead | the drivers are x86 DLLs |

Wherever a C reference exists, the assembler is kept as an alternative implementation of the same function, and
the same unit tests run against both: the expected values are captured from the assembler object (5.5). That turns
the assembler from a porting obstacle into the source of test vectors.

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

How it is established: by comparing bytes as long as the bytes can stay (gates a, a', b), and afterwards by a test
suite whose expected values were captured from the byte-exact build (gates c', d'). The second is weaker than the
definition: it shows equality on the inputs the tests use. The plan compensates by keeping the byte gates alive as
long as possible, by bounding each later step with gate b ("only the listed functions changed"), and by the rule
that tests exist and pass on unmodified code before that code is changed. Appendix C says what is given up.

### 5.2 Gate a: byte-identical executables - what keeps the SHA-1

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
| 8 | compile a module from fragments: the module file is a list of `#include "part_n.inc"` | CODE.2 m3c800 (4 parts, `-d2`), m2c0c0 (6 parts, `-oa`); CODE.1 m10010 (5 parts, `-d1+`) | CODE.2 **identical**; CODE.1 **one byte** differs (0x30062, an alignment gap between two string literals), **identical** after adding that byte to `alignfix.csv` | the patch list pinned 44 + 160 bytes; other gap bytes matched by coincidence of tool memory. Phase 0 (0.1) pins all of them: 53 + 453 bytes, 0x30062 among them |
| 9 | move declarations to the top of the file (header simulation): every `extern` line whose symbols have one declaration text and no macro of the same name | 769 of 1881 distinct lines; compiled: 13 modules (CODE.2 m1c704, m186c4, m33df0, m3c800, m270ac, m106c0, m23f70, m2c0c0, m1eee0; CODE.1 m172d0, m184d0, m10010, m1b060) | **no code change** in any of the 13 (objects equal, or line-number records only) | the order of unambiguous declarations does not matter to the allocator. The obstacle is the other 1112 lines: 411 symbols declared with several types. Two modules (m2af90, CODE.1 m161c0) failed to compile: an early prototype contradicts a later definition that `-w0` tolerated in file order |
| 10 | split a file into two objects at a function that starts on a 16-byte boundary | CODE.1 m161c0 at `FUN_00016320` | **one byte** differs (0x1631f: the compiler's filler `90` becomes the linker's `00`); functions equivalent (b) | a split is byte-neutral only if the function ahead ends exactly on the paragraph, both parts keep their data order, and no LEDATA record with relocations spans the cut |
| 11 | split at a function that is not on a 16-byte boundary | CODE.1 m161c0 at `FUN_0001633c` | 9 symbols move by 4 bytes, 359 bytes in 6 pages differ; **functions equivalent (b)** | object files are paragraph-aligned, functions dword-aligned |
| 12 | swap two adjacent functions in a file | CODE.1 m161c0, CODE.2 m411e0, m2af90 (`-oa`) | file differs; **functions equivalent (b)**, 2 and 4 symbols moved | not guaranteed in general: `-oe` needs the callee earlier in the same file (3 known sites: `FUN_0001ccf4`, `FUN_00033e1c`, `FUN_0002c1dc` / `FUN_0002c124`), and both compilers compile the first ~60 statements of a file depending on what precedes them (analysis project, `docs/MODULES.md` round 25) |
| 13 | rename uninitialised data without refitting (all 311 names get the suffix `_zz`) | both programs | CODE.1 **identical**; CODE.2 **not**: `_BSS` layout changes, 407 functions get other relocation targets | 9.5b hashes the last three characters only, so any common 3-character ending keeps one chain; 10.0a needs `tools/bssfit.py` to fit each name (`docs/BSS.md`) |
| 14 | cut `m10010.c` (CODE.1) into two files at `FUN_00014cb0`, mechanically | - | **does not compile** | the second part uses functions, data and views declared in the first; a split needs declarations to be made explicit first (phase 1, step 1.5) |

Not tried: names shorter than 12 characters in CODE.2 (expected to move the same record cuts in the other
direction); `m26810.c` built from fragments; a reorder that puts another function first in a file.

Consequences:

- **Renaming** is safe for gate a if the compiler keeps seeing 12-character linker names. The mechanism is
  experiment 3: the repository holds meaningful names, and the exact build translates them back through the symbol
  database when it copies each file into the work directory (a pure token substitution; `tools/build.py` already
  copies every source). No fitting, no risk from compiler memory, and the uninitialised names keep their fitted
  form for the compiler without anyone reading them.
- **Comments, layout of the text, local names, file names and directories** are free.
- **Declarations** can be collected into headers where a symbol has one type. The 411 symbols with several types need
  the type work of phase 1 / 4 first.
- **File boundaries and function order** are not free; they need gate b - or the exact build keeps compiling the
  original modules from fragments (experiment 8), which is the basis of phase 2.

**Phase 0, build side (done; tasks 0.1-0.5 of 6.1).** What the implementation showed:

- *Alignment bytes* (0.1). The bytes between a string literal and the next dword-aligned one are not left out of the
  object records, as assumed above: WCC386 writes them inside its LEDATA records with whatever its output buffer
  held. `tools/alignpin.py` therefore finds them by content (for every address a relocation points to in an
  object's segment part: the bytes behind the first NUL in the last four bytes ahead of it, if the item is a string),
  plus the bytes no record covers (21, all in CONST of C modules; the linker zero-fills those, but a record cut moved
  by another compile could cover them). It recomputes each object's placement (LINK.LNK order, alignment relative
  to the segment start - the rule WLINK follows) and checks every other covered byte against the verified image.
  Result: 53 + 453 bytes in 5 + 20 C modules instead of 44 + 160; 0x30062 of experiment 8 is in the list. Rerun of
  experiment 8 (m10010, m3c800, m2c0c0 from `#include`d fragments): both SHA-1 OK; m2c0c0 came out with other
  alignment bytes (objdiff "residue"), which the list patches.
- *Name translation* (0.2, 0.3). Back-translation is the mechanism, as experiments 2 and 3 said: in a scratch clone
  680 symbols of every kind (101 + 232 functions, 37 + 17 uninitialised objects, views, labels, an alias whose
  `#pragma aux` string names the original) got free-length names of 5 to 33 characters (the appendix B proposals
  among them) through `names.py apply new`; the build translated them back; both SHA-1 OK and every object
  identical to the reference build. The only text that does not come back is prose in comments: a new name that is
  also an English word (`ticks`) is left alone in comments, so the work copy's comments may differ, never its
  code. The check against tag `phase0-base` therefore compares code tokens, not whole texts.
- *Fragments* (0.5). The build concatenates the fragment texts instead of compiling a file of `#include` lines:
  the compiler then reads one file whose text is the original module's, `__FILE__` is the module's name and the line
  numbers are the original ones while the fragments are cut from the module (line numbers only reach the debug
  records, experiment 5). Trial: m2c0c0 (CODE.2) and m10010 (CODE.1) each cut into three files in three
  directories, recompiled: both SHA-1 OK, objects identical.

Experiments 15-17 (test executables built from unmodified objects of the exact build) are in section 5.5.

### 5.3 Gate a': identical loaded image

`tools/refactor/lediff.py` reports it (line `a'`): same object table, same page bytes, same *set* of relocation
records per page. It certifies a change that only moved LEDATA record cuts (experiment 2): the program in memory after loading
is bit-identical. It is the fallback if a rename mechanism other than back-translation is ever used, and the check
that an exact build made on another host or DOSBox version differs "only in record order".

### 5.4 Gate b: function-level equivalence after relinking

Purpose: prove that a change moved code and data but did not change any of it.

Tool: `tools/refactor/lediff.py A B --prog PROG` (two build directories) or `lediff.py EXE_A MAP_A EXE_B MAP_B`;
`make check-b` runs it on the current build against `build/reference` (`make reference` keeps a verified build
there). Inputs are two bound executables, their WLINK maps and the linked objects next to the maps. Method:

1. Load both LE images (objects, pages, relocation records); resolve every relocation to its target address.
2. Take the public symbols of the game modules from map A, and the local ones the objects declare (LPUBDEF, placed as
   WLINK places the objects); for each, its extent is up to the next symbol.
3. Compare the bytes of the symbol in A and B, where (i) a relocated field compares equal if both targets resolve to
   the same symbol + offset in their own map, or, for a target in `CONST` / `CONST2`, to a constant of the same
   content at the same offset; (ii) a differing rel32 field after a `call` / `jmp` / `jcc` opcode
   (calls inside one object carry no relocation) compares equal if both displacements resolve to the same symbol +
   offset; (iii) the same for a rel8 jump into a neighbouring function; (iv) trailing alignment filler is ignored.
4. Report: equivalent / at another address / different (first difference) / missing.

Done in phase 0 (0.4): the unnamed constants (`CONST`, `CONST2`, cut at every relocation target, alignment bytes behind
a string removed) are compared as a multiset of contents; the data layout is a separate verdict ("every data and
uninitialised symbol at the same address"; a condition only with `--require-layout`); `--names-a` / `--names-b`
read a map's names as the `new` names of a symbol database, so A and B may use different names; `--allow FILE`
lists the symbols that are expected to differ (constants that only those use are left out of the multiset), so that
phase 3 can assert that *everything else* is equivalent and the tests only have to carry the listed functions.
Exit status 0 if gate b holds. Verified on real builds: the splits of experiments 10 and 11 and the three swaps of
experiment 12 give "EQUIVALENT" for functions, data objects and constants; a changed function (`FUN_000411e0`, one
byte) and a changed string literal fail with the function, the referencing function and both constants named, and
pass with both functions on the allow-list; a map with 475 names renamed passes with the name table and fails
without it.

From step 3.9z (phase 3) the data may move, and gate b compares it by symbol only. The condition, per program:
(1) every function of the game's objects not on the allow-list is equivalent as in 3. (relocated fields and call
displacements by symbol + offset); (2) every initialised data object not on the allow-list exists in B with the same
size and the same initial bytes, relocated fields by symbol + offset; (3) every uninitialised object not on the
allow-list exists in B with the same size; (4) the constants are the same multiset; (5) the pairs of
`link/modular/adjacent.txt` - objects the original code reaches across at run time, an index past one object into the
next (original defects B098, B149, B161, B162, B163) - keep their distance; (6) new data objects of B are listed with their
sizes. A data object's extent ends at the next symbol or at the end of its object's part of the
segment, whichever comes first, so that alignment gaps and whatever the linker places behind it are not compared; a
part that begins ahead of its object's first symbol (the local data of an assembler file) is compared as a symbol
`@object.SEGMENT` of its own, and references into it resolve there; a reference into the gap between two objects'
parts (an address computed ahead of an object, `tbl - 1` for `tbl[i - 1]`) resolves to the next object's first symbol
with a negative offset; the code of a game assembler object ahead of its first public symbol (local routines,
a42620) is compared as a function named LAB_<object address> (LAB_00042620). A data object moved as a whole (the
IMPL=c code object crossing a 64 KB step) passes. The data layout ("every data and uninitialised
symbol at the same address") is printed as a verdict; `--require-layout` still makes it a condition (diagnostic). What
this keeps: an unchanged function reads and writes the same objects at the same offsets, and every object starts with
the same contents; what it does not see is a run-time index that leaves its object (an overrun into the neighbour):
such reads are original defects (docs/refactor/original-bugs.md) whose tests pin the memory they read, and the
perturbed runs of the suite (`make test PERTURB=1`) show that no test result depends on the layout. `make
PERTURB=1` links the product with two perturbation objects (data, BSS, a constant and code; one ahead of the game's
objects, one in the data spine) and runs gate b on that build: it must pass there too.

Certifies: file splits, moves between files and directories, link order changes, reordering of functions, merging
the twins into one source compiled twice - any step after which every function is expected to be the same machine
code. A function that does come out different (first-of-file effect, lost inline expansion, another declaration
context) is reported by name and has to be fixed, or shown unchanged in behaviour by its unit tests.

### 5.5 Gate c': unit tests (characterisation tests)

A unit test fixes what a function does today. Its expected output is not written by hand: it is **captured once
from the byte-exact build's own code** by running the test against it, and every later version of the function has
to produce the same output. The tests are written before the function is touched.

**Seam: how a function is tested without changing a byte of it.** Every function of both programs is a public
symbol of its module object (one static helper excepted), so a test executable can link the objects of the exact
build as they are:

    test driver (C)  +  module object(s) under test, unmodified (build/<PROG>/cc/*.OBJ)
                     +  fakes: hand-written replacements for what lies below (a byte source, a file, the tick function)
                     +  stubs: generated definitions for every other symbol the objects import
                     +  the same C library

- *Stubs* are generated from the import records of the objects under test (`tools/refactor/testexe.py --stubs`):
  each missing function becomes a stub that reports "unexpected call" and fails the test, each missing data object
  a zero-filled object of the size the program's map gives. A test that needs one of them real links that module's
  object too, or supplies a fake.
- *Fakes* are link-time substitutions: a test-side object that defines the same symbols as a module of the game.
  Nothing in the game source is conditional on being tested.
- The module that defines `main` can be linked as well: the driver comes first in the link and WLINK ignores the
  second `main` (warning 1027). Verified below, with WLINK 10.0a and with WLINK 9.5.
- A function's intra-module callees are the real ones (calls inside one object are not symbols); that is intended:
  the unit is "the function with its module-internal helpers".
- `rand` is the library's; a test pins it with `srand(constant)` before each case.

**Experiment** (three more real runs; scripts and sources in `tools/refactor/testexe.py`, `tests/proto/`):

| # | test | objects of the exact build | generated | result | one DOSBox-X run: compile driver + stubs, link, execute |
|---|---|---|---|---|---|
| 15 | `t_dice.c`: dice roll `FUN_0002c328`, 2340 calls over 9 die sizes with range property; quest flags `FUN_0002c124` / `c160` / `c1a0` / `c1dc`, exhaustive over 256 bits | CODE.2 `M2C0C0.OBJ` (the 18 KB module with `main` and the main loop) | 107 function stubs, 62 data stubs | PASSED | **1.4 - 1.5 s** (three runs) |
| 16 | `t_dice1.c`: the dice roll of the character generator `FUN_00010010` | CODE.1 `M10010.OBJ`, Watcom 9.5b tools | stubs | PASSED | **1.3 s** |
| 17 | `t_lzss.c`: the assembler LZSS unpacker `FUN_00047700` on 21 vectors made by a compressor in the test (fill, ramp, text with overlapping matches, literal-only, lengths 17 / 18 / 19, 12 seeded random alphabets, truncated input) | CODE.2 `A476F0.OBJ` | none; 3 fakes (byte source, byte sink, "done" flag) | PASSED, output equals the plain text in all 20 complete cases | **14.6 s**, nearly all of it the test's brute-force compressor under emulation |

What the first run already showed: the flag test `FUN_0002c1dc` returns -1, not 1, for bit 31 of each flag word
(a signed shift); the test records it as found. That is the purpose of characterisation - the expected values come
from the code, not from what one assumes the code does.

**The two tool chains.** A test executable is built with the tools of the program whose objects it links
(`testexe.py CODE.1 ...` / `CODE.2 ...`); nothing is mixed. What that means for CODE.1, each point verified by the
runs of experiments 16 and 24-31:

| | CODE.2 test | CODE.1 test |
|---|---|---|
| driver and stubs | WCC386 10.0a, `-3s -s` | WCC386 9.5b, `-3s -s`. The same driver sources compile unchanged (`#pragma aux` with assembler text or bytes, `__interrupt __far`, `_dos_getvect`, `<i86.h>`, `<conio.h>`); compiling drivers with 10.0a for a 9.5b object was not needed and is not done: one compiler, one calling convention, one library per executable |
| assembler fixtures | WASM 10.0a | WASM 10.0a as well (the 9.5 set has none; the build assembles CODE.1's own files the same way). The 10.0a installation is mounted as a second drive in the same DOSBox-X run and WASM runs with its own directory on `PATH`; the 32-bit OMF objects link with WLINK 9.5 without complaint |
| linker | WLINK 10.0a | WLINK 9.5; a duplicate symbol is resolved to the first definition with warning 1027, as in 10.0a |
| C library | `CLIB3S.LIB` 10.0a | the library CODE.1 links: `CLIB3S.LIB` 9.5 with the patch libraries of levels B and A ahead of it in the search order (`exit` then comes from patch B, as in the game) |
| stub generation | from the import records and the map | the same code; 76 function and 5 data stubs for `M10010.OBJ` |
| extender the test runs under | `DOS4GW.EXE` of 10.0a | `DOS4GW.EXE` of 9.5 by default: an older extender under which a program that executes the instruction `int 8` ends without a message (experiment 24b). `testexe.py --bind` replaces the stub by the game's DOS/4GW Professional loader as the build does and runs the test under that (one more DOSBox-X start, +0.5 s): the same executable then passes. `make test` should bind every test of both programs, so that tests run under the extender the game runs under |

Each program's tests get their own work directory (`build/test/CODE1`, `build/test/CODE2`); the first CODE.1 run of
a twin test linked a stale object of the CODE.2 run before that was separated.

**Twins: one test source, two programs.** A test of library code is written once, with the CODE.2 names, and run
against both programs' objects. `testexe.py --twin` translates, for CODE.1, every name of
`docs/refactor/twins.csv` token by token in the copies of the driver and of its assembler fixtures before they are
compiled, and maps the module names on the command line (`m40700` -> `m17f50`). The driver is compiled with
`-dTEST_CODE1` or `-dTEST_CODE2`; where the twins behave differently the expected value is written
`V(code1, code2)`, so the differences are listed in the test and nowhere else. When the symbol database exists
(0.2) the test uses the new names and both programs are reached by the build's name translation (0.3); the twin
table becomes the `twin` column of the database. Verified on five pairs (experiments 24-30): one source each
for `m17f50` / `m40700`, `a16060` / `a373e7` (callback stub), `m1c2d0` + `m1b060` / `m37d20` + `m38210`,
`a1db80` / `a476f0`. What the pairing cost: positional pairing was wrong where it was first used
(swapped functions in `m17f50`, a shifted run in `m184d0`, the assembler files), hence the alignment and the
overrides in `twins.py`; a wrong pair shows as a link error or a failing test, not silently, when both sides have
the same arity - which a characterisation golden would not show, so a twin pair counts as confirmed only when its
test has an assertion that is not just a captured value.

**Experiment: a class 2 test with a state fixture** (`tests/proto/t_roll1.c`, experiment 31). Target: the
character roll `FUN_00013884` of CODE.1 (levels from experience, age, six abilities, exceptional strength, racial
limits, class minimums, hit points; 5 callees, 24 data objects in the call tree, `rand`). Fixture: the driver
declares the module's globals `extern` by name - the current slot `DAT_000304cc` and the four character records
`B000367f8_eu` with their type from `include/records.h` - fills the module's whole uninitialised data with a marker
byte, zeroes one record, sets race, sex and classes, pins `srand`, and calls the function. The rule tables are the
module's own initialised data and need nothing. Output per case: abilities, hit points, levels in clear, a CRC of
the record, and a CRC over the rest of the module's uninitialised data. 6 races x 9 class sets x 2 seeds = 108
cases, PASSED, identical text on two runs, **2.1 - 2.2 s**; 76 function stubs, none called. Cost: 58 lines of
driver, two runs. The first run failed the "nothing else changed" property in all 108 cases: `FUN_00013404` leaves
its hit point sum and lowest level in the module variables `B0003711c_eu` / `B00037118_eu`. They are now printed
and excluded - the fixture pattern finds a function's real write set on the first run. What the pattern needs from
the framework (0.6): the CRC helper, "fill a module's data with a marker / CRC it except these objects" given the
first and last object of the module (here taken from the map by hand), and the record types.

Turnaround, for comparison: `make` of both programs is about 70 s. **Measured with `make test` (task 0.7):** all
unit tests of a program are compiled and linked in one DOSBox-X session and run, bound, in a second one: CODE.1 9
tests in 7.6 s + 3.5 s, CODE.2 9 tests in 7.4 s + 3.5 s; the whole unit suite (18 test runs, both programs) in 22 s,
about 1.2 s per test executable including its share of the emulator starts (a hundred: about two minutes).

**Implemented (phase 0, test side).** `tests/t.h` / `tests/t.c` (task 0.6), `tools/refactor/testrun.py` with
`tests/manifest.txt` behind `make test`, `make test-slow`, `make goldens` (0.7 - 0.8b; `testexe.py` is now its
front end for one ad-hoc test), `tools/refactor/coverage.py` behind `make coverage` (0.10). Decisions taken there:
- every test executable is bound with the game's loader and run under it (`--bind` is the only mode);
- expected files: `tests/expected/<code1|code2>/<test>.txt` (committed, synthetic inputs) and
  `tests/expected-local/...` (ignored; tests marked `data`, which need `GAMEDIR` / `GAMEISO` from `build.cfg [tests]`
  and are reported SKIPPED without); header line with the SHA-1 of the driver and of both executables;
- the stub generator writes the stub name table into the test (`t_stub_name`, failure messages name the stub) and a
  table of the linked modules' data regions from `globals.csv` (`t_region("m10010.bss", ...)`); data stubs are one
  generated assembler file **in the program's address order with the map's sizes**, optionally initialised from the
  exact image (`init=`). The first version made each data stub a C array: a struct view across two adjacent
  symbols (the clip record `DAT_0005ef69`, 8 bytes, map size 2) then wrote into unrelated stubs, and the first run of
  `t_mhand2` failed in a way that looked like wrong code;
- the LZSS test's compressor reads the ring virtually instead of copying it per candidate: the same 21 vectors byte
  for byte, 14.9 s -> under 1 s (the host-side generator of section 8 step 1 is not needed);
- a twin test's two expected files are compared by `make test`: the number of differing lines is printed (sndq 39:
  stub names; irq 6: the `V()` lines).
**Class 2 on CODE.2** (`tests/unit/t_drop.c`, `FUN_0001ca38` of `m1c704`): the state lives in four other modules;
those objects are data stubs that the driver sets by name - 128 cases, PASSED, "nothing else changed" holds.

**Framework.** Plain C89, no dependencies, 8.3 file names, one header `tests/t.h` and one source `tests/t.c`
(CRC-32, a line printer, a seeded generator independent of `rand`). It has to compile with Watcom 9.5b and 10.0a
now and with Open Watcom 2 and gcc / clang later. A test is a `main` that prints one line per case:

    <case id> <key>=<value> ...        for example   dice.d20.n3 crc=584824a2

and a last line `PASSED` or `FAILED` (property checks inside the test). The printed text is the result. There are
no hand-written expected values except properties (ranges, round trips, invariants).

**Expected values ("goldens").**
- `make goldens` builds each test against the exact objects, runs it and stores the output as
  `tests/expected/<prog>/<test>.txt` (as built; the plan first said `tests/golden/`). `make test` builds the same driver against the objects of the configuration
  under test (exact, modular, later the refactored tree) and compares text. A difference names the case.
- A golden is regenerated only from the exact build and only when the *test* changed; the file's header records the
  SHA-1 of the test driver and of the two executables of the build it came from.
- Goldens whose input is synthetic (vectors made in the test, tables written in the test) are committed. Goldens
  whose input is the game's data files (resource archives, level and save files) are written to
  `tests/expected-local/` (ignored by git) and generated on each developer's machine from that machine's game files;
  the header records the SHA-1 of every data file read, so that goldens of different game releases cannot be mixed
  up (decision 7.10).

**Choosing inputs.**
1. *Exhaustive* where the domain is small: all 256 quest flags; every item type id (336) and monster type id (83)
   for functions of an id; every class / race / level combination for table lookups; all die sizes and counts in use.
2. *Table-driven from the game's own data*: every entry of the spell tables, the XP tables, the container types
   `DAT_00057330[62]`, every record of `OBJECTS.DAT` / `NPCS.DAT` (local goldens), every resource of a type.
3. *Boundary values*: 0, 1, maxima, the values around every comparison constant in the function (hit point limits,
   level caps, array ends such as party index 3 and inventory slot counts).
4. *Seeded pseudo-random* for the rest: state fixtures with randomised members inside their legal ranges, N cases
   per function, with the seed in the case id.
5. *Round trips* for formats: pack / unpack, write / read / write.

**State fixtures.** A class 2 function reads and writes globals. The test sets them by name (in the exact build
the globals are the module's public data: the driver declares them `extern`; after phase 3 they are members of the
state struct, and the same fixture code goes through one header of accessor macros, `tests/state.h`, that has a
version per configuration). The result is printed as a CRC per object the function is allowed to touch plus one
CRC over everything else in the module's data ("nothing else changed").

**Coverage and the gate.**
- Each test declares its targets: `/* covers: FUN_0002c328 FUN_0002c124 ... */`. `tools/refactor/coverage.py`
  (phase 0) joins the declarations with `docs/refactor/functions.csv` and `testability.csv` and reports per module
  and class: tested (a declared target of a test that passes on the exact build), reached only (called by a
  tested function inside the same link), untested.
- **Gate:** a change to a function's body is accepted only if the function is "tested" at the commit before the
  change and the same tests pass after it. For class 3 glue (a screen loop, a menu) "reached by an integration test
  whose output depends on it" is accepted with a note in the commit; for class 1 and 2 it is not.
- A cheap check that a test constrains its target is part of writing it: the author breaks the function once in a
  scratch copy (a changed constant, a swapped branch) and sees the test fail. Mutation testing as a tool is not
  planned.

**Where tests run.** Phases 0 to 4: as DOS executables under headless DOSBox-X, started by `make test`, results
written to files and compared on the host (the mechanism of experiment 15). Phase 5: the same drivers compiled on
the host against the same goldens.

Certifies: stand-in removal, natural C for a function, type unification, C replacing assembler (the assembler
routine and its C version are two implementations under one test), changed helpers. It certifies what the tests
exercise and nothing else; see appendix C for what is given up.

**Runner additions (phase 1, test side).**
- *Sessions*: the commands of a DOSBox-X session go into a batch file called from the configuration's AUTOEXEC.
  DOSBox-X does not start at all when the AUTOEXEC section exceeds about 4 KB (measured: 190 short lines run, 3.9 KB
  do not), which broke sessions of more than about 10 tests; with the batch, 40 tests build in one session. The
  batch writes an end marker (a session that never ran is reported as such), file names carry the process id (two
  runners in one tree do not collide), `quit warning = false` (a session over its limit is killed, no dialog).
- *Partial output*: the framework's output functions commit stdout (int 21h 68h) after each line, so a test killed
  by its time limit keeps what it printed ("timeout: ... output so far kept"); the limit is the manifest's
  `timeout=`. `t_crc` is table-driven (same values); `t_crc_stubdata()` / `t_stubdata_size()` hash all data stubs
  of a test (bounds generated in `STUBDATA.ASM`).
- *Stable goldens for real-time values*: `t_measure()` prints only whether the value is in range; the value goes to
  `MEASURE.LOG`, which the runner prints and never compares (`irqhw` is now compared in full).
- *Names*: drivers, linked test files, fakes, fixtures and scripts are translated back to the original names through
  `names/*.csv` before compiling (lenient: a token that is no database name stays), so tests may be written with
  either name set; `tools/names.py apply` rewrites the test sources named by the manifest. Trial (scratch clone):
  200 symbols renamed (120 of them used by tests), `names.py apply new` changed 74 files (18 under `tests/`),
  `make` both SHA-1 OK, `make test` 22 of 22 green, `make coverage` unchanged.
- *Break it once* (`make mutate`): for every function a unit test declares and links, the test is rebuilt with that
  function's first byte replaced by RET (patched in the OMF object) and rerun; the result must differ from the
  expected file. 76 of 76 mutants killed (both programs, 77 s); plus a comparison self-check over every expected
  file. Hardware helpers of the interrupt-level tests are in `tests/hw.c` (`tests/include/hw.h`); `init=` is
  exercised by test `init`.

### 5.6 Gate d': integration tests through the platform seam

A subsystem is driven through the lowest layer it needs, with that layer replaced by fakes, and its observable
result is compared with a golden captured from the exact build running the same test through the same fakes.

**Before the platform interface exists** (phases 0 to 2) the seam is the set of twin library modules, replaced at
link time. The integration test executable is: test driver (its own `main`) + **all** game objects of the exact
build + fakes for the modules below. Under DOSBox-X most of the real platform code can stay, because the emulated
machine is there:

| platform piece | in a pre-refactor integration test | why |
|---|---|---|
| timer / keyboard handlers `m40700` (CODE.1 `m17f50`), 19 functions | **replaced** by `tests/fake/irq.c`: no interrupt is hooked; `FUN_00040700` (ticks) is a virtual clock that advances by one on every N-th read, so busy-waits (`FUN_0003e614`, 13 callers) terminate deterministically; key functions answer from a script; the hooks `FUN_00029c80` are called from the fake at tick boundaries | the real handlers make timing non-deterministic; the handlers themselves are tested separately (5.8) |
| BIOS tick read `FUN_000411e0` (CODE.1 `FUN_000161c0`), in the file module `m411e0` / `m161c0` (22 functions) | **replaced** module: the file wrappers copied unchanged, the tick function returns the virtual clock | the BIOS tick count as the game reads it through a function |
| start-up seed: `srand(low word of 0040:006C)`, read **inline** in the video state module (`FUN_000164b0(0)` in `m164b0`, its twin in `m390d0`), called from the start-up | not reachable by replacing a module (the video module stays real). Pinned in two ways (0.9): the test launcher sets 0040:006C to 0 and masks IRQ0 while the program runs (`LAUNCH prog T`), and CODE.2's fake mouse reset - the first call after the seed - calls `srand(1)`; in CODE.1 no `rand` runs before the roll screen reseeds | found while tracing CODE.1's seeds (experiment 32) |
| mouse `m43aa0` (CODE.1 `m1cef0`), 9 functions | **replaced** by `tests/fake/mouse.c`: position and buttons from the script; clicks are pushed into the game's own click queue by calling its callback `FUN_00029d18` between frames | no driver events in a headless run |
| video `a39922` / `a19ca0` and the renderer assembler | **real**, on the emulated VGA; the driver reads the shown page back through the game's own block-read routine and prints a CRC; retrace waits work in the emulator | lets every drawing function be tested before a software surface exists |
| files | **real** DOS files in the test's directory (a copy of the needed game files plus `WORK\`, `SAVEnn\`), compared on the host | - |
| memory `m40d80` / `m16f10` | **real** (DPMI of the emulator) | - |
| sound `m37d20`, `m38210`, AIL | **real code, no device**: the configuration block says "none" (device 0x71), so no driver is loaded and the play calls return early (checked for the two sound modules in experiment 23); what was asked for is logged by wrapping the entry points in the fake (`FUN_00038110` play sound, `FUN_00038e58` play music) | audio is compared as a list of requests |
| start-up `FUN_0003f2ec` / `FUN_00030440` | **real**, with a configuration block made by the driver (the `argv[1]` contract) | initialises resources and tables the subsystems need |

That is three fake modules per program (about 50 small functions each), written once, and it makes these tests
possible on unmodified code:

| test | drives | golden |
|---|---|---|
| level load | `FUN_000281b4(level)` for all 32 levels from `LEVELS.DAT`, then `FUN_000271fc` | bytes of each `WORK\LEVnnn.DAT` written (local) |
| level round trip | load a written level file, write it again | the two files are equal (no golden needed) |
| save round trip | copy the sample `SAVEnn\*` to `WORK\`, `FUN_00017938`, `FUN_000166e8` | the written `SAVE.DAT` equals the one read, for every sample save (no golden needed); plus the bytes for a state made by the test (local) |
| new party | `FUN_00026adc` after loading a `CHARS` made by the test | CRC of the party table and of the save file |
| character creation (CODE.1) | the creation loop with a scripted click list and pinned generator | bytes of `CHARS` |
| world step | N calls of `FUN_0002bdac` from a loaded level with `srand(k)` | level file bytes after the steps (the save writer is the canonical state dump) |
| view | `FUN_0002f1c8` at a list of (level, position, facing) | CRC of the page, of the column records and of the draw list; and the map's seen bits |
| screens | inventory, sheet, spell books, automap, options, save / load menu: open, a scripted click list, close | page CRC after each click, state CRC at the end |
| combat round | `FUN_0001e5f0`, `FUN_0001d550` on a fixture with a monster in front, pinned generator | messages posted (text), state CRC |
| dialogue | `FUN_00026524(n)` for every script with a scripted answer list | text lines shown, flags changed, items given |
| cinematic | `FUN_00023ef8(n)` to its end | page CRC every 10th frame, requests to the sound functions |
| resources | `FUN_0003f29c` for every entry of every `RESn` | CRC of the loaded block per entry (local) |

**After the platform interface exists** (phase 3, step 3.1) the fakes become a backend, `src/platform/fake/`:
an in-memory video surface with palette and pages, a scripted input queue, a virtual clock, a file system rooted in
a temporary directory (or in memory), and an audio backend that logs commands. The integration tests move from
"replace three modules" to "link the fake backend" without changing their drivers' logic; their goldens stay the
ones captured from the exact build, because the drivers print the same things. In phase 5 the fake backend is what
lets the whole suite run natively on the host.

What integration goldens depend on, and therefore what a test must pin: the virtual clock (every wait and every
`srand(ticks)`), the generator seed, the script of input, the starting files. A test that calls into code which
polls real time or the real mouse without going through the three replaced modules hangs or varies; the stub
generator's "unexpected call" does not apply here (everything is linked), so each new integration test is first run
twice against the exact build and must print the same text both times before its golden is accepted.

**CODE.1 end to end: character creation -> `CHARS`** (assessed on the unmodified program, experiment 32;
`tests/proto/launch1.asm`, `tools/refactor/experiments/code1run.py`).

- *What the program needs to start.* `main` exits with "Bad command or file name" unless there is exactly one
  argument; the start-up (`FUN_000195bc`) takes it as the decimal linear address of the launcher's configuration
  block. If byte 0x64 of the block is 0 the program reads the first 0x3b bytes of the block from `SOUND.CFG`
  itself, so a test launcher only has to own 256 zero bytes: `launch1.asm`, a 16-bit `.COM` program (100 lines,
  assembled and linked by the 10.0a tools in the same run), passes the address, executes `CODE.1` and prints the
  exit code. The sound device is chosen by the test's own `SOUND.CFG` (word at offset 8 = 0x71: both init functions
  skipped).
- *Files.* Opened from the current directory: `SOUND.CFG`, `INFO.DAT`, `RES0`..`RES8`, `OBJECTS.DAT`, `INIT`, `T`,
  `COLORS`; and `RES9`.. from the path in `INFO.DAT` (the CD: the image is mounted as a second drive and the drive
  letter in the test's `INFO.DAT` adjusted). Without the CD image the program ends with "Unable to open resource
  file", exit code 1. `CHARS` is deleted, created and written (0x920 bytes) only on the exit path with code 10
  when the first two character slots are filled.
- *Result.* The unmodified `build/CODE.1`, started by the launcher in headless DOSBox-X with
  `AUTOTYPE -w 6 -p 1 esc ...`, runs the title sequence and ends with **exit code 10** after 6.3 - 7.5 s (three runs;
  without keys it is still running when the 30 s limit ends it). Esc sets a quit bit in the keyboard handler; the
  program leaves through the "quit" path, which exits with 10 and writes no `CHARS`.
- *What blocks the full run on the unmodified executable.* (1) Creation is driven by mouse clicks only: the input
  function `FUN_0001043c` waits for a click and hit-tests its position; keys are read on one of the seven screens
  only. `AUTOTYPE` types keys; DOSBox-X offers nothing headless that moves and clicks the emulated mouse. (2) Each
  roll starts with `srand(FUN_00017f50())`, the handler's tick count when the roll screen is entered
  (`FUN_000140fc`): with the real handler the seed is the time the input took. (3) The start-up seed (table above).
- *Therefore* the `CHARS` golden comes from the relinked program, as designed above: all objects of CODE.1 in link
  order with `m17f50` (virtual clock: pins every roll) and `m1cef0` (scripted clicks) replaced, the original `main`
  kept, started by `launch1`. It is the same executable minus two modules, needs no driver, and its click script
  is a list of button positions taken from the hit-test tables of `m10010`. Not built in this investigation (the
  two fakes and the click list are task 0.9). The launcher-based run of the unmodified program stays as the smoke
  test of 5.9 for CODE.1: reaches the title loop, quits on Esc, exit code 10.

**Implemented and proved (task 0.9)** - `tools/refactor/relink.py`, `tests/fake/`, `tests/launch/launch.asm`,
`tests/integ/`; manifest entries with source `program`:

- *The relinked program*: every object of `build/<PROG>/link/LINK.LNK` in its order, the replaced modules' `file`
  lines exchanged for the fakes (compiled with the program's compiler, `-3s -s`), the program's library searched
  after the objects (the fakes use `vsprintf`, `fopen`, ... that the game does not link), the original `main`;
  bound with the game's loader; run in a fresh copy of `GAMEDIR` (`SOUND.CFG` device 0x71, `INFO.DAT` pointed at E:)
  with the CD image `GAMEISO` mounted by `imgmount` as E:, started by the launcher (configuration block from
  `LAUNCH.BLK`; CODE.2: `[0x64] = 1, [8] = 0x71, [0x72] = 1` - loaded, no sound, skip intro and the disk-free
  check). Relink 2.0 - 2.4 s in one DOSBox-X session.
- *Fakes*: `tests/fake/<prog>/irq.c` replaces `m17f50` / `m40700` (every public symbol; no vector hooked; the tick
  function is the virtual clock, +1 per read, low word never 0, CODE.2 calls the hook `FUN_00029c80` per tick; keys
  from the script; CODE.2 counts main-loop iterations in the Space latch `FUN_00040ac8`, called once per iteration,
  and runs the script's `call` events there: `FUN_00017938` load, `FUN_000166e8` save, `FUN_000271fc` level write,
  a state dump, `exit`), `mouse.c` replaces `m1cef0` / `m43aa0` (present, two buttons; positions are delivered by
  entering the game's own callback stub through `tests/fake/fire.asm` as the driver would - the C handler,
  the click queue and the cursor stay real), `script.c` reads `SCRIPT.TXT` (`click`, `key`, `keys`, `tick`,
  `frames`, `call`, `wait`) strictly in order and writes `FAKE.LOG`; a run that waits for an event the script does
  not have ends with exit code 0x60 + k instead of hanging. `m411e0` (file wrappers + BIOS tick) is **not** replaced:
  its tick (CODE.2 `m2af90` reseeds from it on monster moves) is pinned by the launcher's frozen BIOS tick.
- *Time and randomness, both programs* (read in the sources, all pinned): CODE.1 - start-up `srand(BIOS tick)`
  (no `rand` before the next seed), `srand(tick count)` on entering the roll screen (pinned by `tick N` in the
  script), `rand` only in the dice `FUN_00010010`; tick busy-waits (title: 70 x `FUN_000187d8(2,0)`, cursor blink,
  message boxes) end because the clock advances per read; the BIOS tick function `FUN_000161c0` has no caller.
  CODE.2 - start-up `FUN_000390d0(0)` = `srand(BIOS tick)` (re-seeded by the fake mouse reset), `FUN_000390d0` from
  `FUN_000411e0` in `m2af90` / `m28d90` (frozen BIOS tick), six `srand(FUN_00040700())` and the saved tick of
  `m106c0` (virtual clock), the game clock `DAT_0005a7e4` advanced by the hook (virtual clock); no `time()`,
  `clock()`, `_dos_gettime`, `_bios_*` or joystick port. A run of `world1` without the frozen BIOS tick gave the same
  result (200 iterations reach no reseed from it); the pin stays.
- *Video*: real. The dump reads the shown page (`DAT_0005ef4e`) back plane by plane from 0xA0000 through the
  graphics controller's read map register: headless readback works - the four plane CRCs are equal on every run,
  and the page written out once (scratch only) shows the party in the first area. The video module is not faked.

| proof | test | result |
|---|---|---|
| (1) CODE.1 relinked starts with the fakes and exits | `chars1` | the title (ends on time) and the creation screens run; exit 10 |
| (2) scripted creation -> `CHARS`, determinism | `chars1`: 21 clicks at the card centres of the hit-test table `DAT_0003087c`, two names typed, `tick` before each roll | `CHARS` 2336 bytes (two characters, slots 3 and 4 unused), exit 10; **two runs and two separate invocations byte-identical**; 25 s per run (screen fades wait on the emulated retrace) |
| (3) CODE.2 relinked: new game, N iterations, state and screen | `world1`: the `CHARS` of `chars1`, empty `WORK\`, two clicks (the game waits for a press, then a release-and-press, before the first frame), 200 main-loop iterations, dump | exit 0x4d; state CRCs (party, quest flags, palette, the game's whole data 179704 bytes), four plane CRCs, `WORK\SAVE.DAT` and `WORK\LEV022.DAT`; two runs identical; 4.7 s per run |
| (4) save round trip | `save1` (the sample save `SAVE01`), `save2` (the save and level file `world1` wrote): loader, then save and level writer, clock stopped, no frame in between | `SAVE.DAT` identical from byte 0x32 on (bytes 0 - 0x31 are the slot name: "TEMP" for slot -1) for both; `LEVnnn.DAT` identical for the produced one; the sample's differs in byte 0 (never written) and in 41 bytes of the automap cell classes (0x15c8 - 0x1787) - reported by `save1`, cause not read yet; 1.7 s per run |

**Phase 1: scripted play beyond the start-up (task 1.12).** The script language grew (`tests/fake/script.h`):
right clicks, `until` (wait for a game variable), and commands at quiet points - `call` any game function with
arguments, `set` / `copy` / `val` / `crc` / `crcp` named state, `srand`, `file`, `screen`, `dump`, `res` - with game
symbols written by name (original or new): `relink.py` resolves them in `RELINK.MAP` to `@object:offset` plus an
anchor line. Waits the script does not serve are answered by `auto` (a click after 2000 mouse polls without a
main-loop iteration; a key inside a command), or end the run with a code instead of hanging. Mouse clicks are also
delivered at the key peek `FUN_00040b40`: the inventory loop polls only the keyboard and the click ring.
*Executed-function coverage* (`testrun.py --cover`, `make coverage-run`): one extra run per integration test with
`COVER.LST` present; an XI start-up entry (`tests/fake/cover.asm`, before `main`) replaces the first byte of every C
function of the game (`names/*.csv` kind func, minus the fakes) by INT 3 and installs a DPMI exception-3 handler
(int 31h 0203h) that records the function, restores the byte and resumes it - one trap per function, so the run is
the same run: its result equals the normal run's except the CRC of the whole data segment (which contains the
fakes' tables). It is exact for C functions that ran; it does
not see assembler routines, static functions, or code that ran before the C library's initialisers.

| test | script | per run | functions that ran | what it pins / found |
|---|---|---|---|---|
| `chars1` (CODE.1) | 21 clicks, 2 names, 2 ticks | 25.3 s | 149 | (phase 0) |
| `world1` | 2 clicks, 200 iterations | 4.5 s | 192 | (phase 0) |
| `save1`, `save2` | load, save, level write | 1.5 s | 190 | (phase 0) |
| `levels1` | the 32 levels of `LEVELS.DAT` loaded by `FUN_000281b4` at the quiet point, one iteration and a dump each, the 32 level files written (size, CRC) | 7.4 - 8.2 s | 207 | 7 levels show a message on entry that waits for a click: `auto` |
| `res1` | every entry of RES0..RES10 made resident by `FUN_0003ecb4` (6739 entries, 42 unused slots of the offset tables skipped - loading one is a fatal "non-resource" error), released again; NPCS.DAT and OBJECTS.DAT reloaded and hashed | 13.8 s | 189 | all of a group do not fit in memory: entries the game had not loaded are released after hashing; block CRCs from the heap's block size minus 30 (no padding byte), pointers inside some blocks make them layout-dependent |
| `step1` | pinned `srand`; 120 iterations; keypad keys forward 10, turn 6, strafe 4, back 5; a click into the view; inventory (portrait click, right click); rest; save menu slot 0 with Enter on the name; load menu slot 0 | 5.1 s | 243 | movement through the key reader's codes 0x147 - 0x150 (one per iteration); `SAVE01\SAVE.DAT` written |
| `combat1` | pinned `srand`; monster record 0 moved onto the party; 4 rounds of member 0's left hand (`FUN_000314b8`), 30 iterations each; one spell (`FUN_0001b950(1, 0)`) | 4.5 s | 204 | the monster records change in rounds 0 - 1, the party only after the spell: not a full encounter (not read why) |
| `cine1` | `FUN_00023ef8(n)` for n = 0..12, 10 last: the game ends after it with exit code 0 | 55 s | 241 | the CD's CINEnn.ANM; timed by the virtual clock |

All measured runs together: CODE.2 294 C functions not covered by unit tests ran in an integration run (`make
coverage`), CODE.1 134. Not scriptable with polling fakes: loops that wait only on the click ring the mouse
driver's interrupt fills (the automap `FUN_00013634`, which also flushes the ring on entry) - they need events
delivered by an interrupt (an IRQ0-driven fake), left for later; dialogue `FUN_00026524(n)` (range of n unknown);
CODE.1 creation paths other than `chars1`'s and the title to its end (card positions of the other races and classes
not read).

What this means for phases 3 - 4: subsystem behaviour can be certified on the relinked exact build through the
fakes, with the shown screen, the state and the files as goldens; no video fake is needed. Limits found: a world
step is not a main-loop iteration (about 40 other callers of `FUN_0002f1c8`), so tests count iterations; a script
must name every wait the game makes (the two start-up clicks were found by the fakes' call counters in
`FAKE.LOG`); DOSBox-X keeps a file's written data in host buffers until it is closed, so a run killed by the time
limit leaves empty files - the fakes' log is opened and closed per line.

Certifies: the steps that move behaviour between functions - input events instead of handler-written globals, one
clock, the world step leaving the renderer, view results instead of map side effects, the state struct, the
field-by-field save and level formats, resource loaders without drawing - and, in phase 5, other compilers and
backends.

### 5.7 Testability of the code as it is

`tools/refactor/testability.py` classifies every function from the call graph and the service columns of the
inventory (`docs/refactor/testability.csv`, with the reason per function):

| class | meaning | rule |
|---|---|---|
| 1 | pure or nearly pure: arguments and at most two data objects in the whole call tree | no hardware reachable |
| 2 | state transforming: reads / writes game globals | no hardware reachable; more than two data objects in the call tree |
| 3 | needs the platform seam | its callees reach a class 4 function or a blocking wait: it draws, reads input, opens files, waits, plays sound |
| 4 | hardware | uses int 31h / 33h / 21h / 10h, ports, cli / sti, vectors, video memory, a DOS or file call of the C library; interrupt handlers; the AIL run-time |

Calls into the fatal-error functions are not followed (a test replaces them by "fail"); reading a platform-owned
variable (tick counter, key state, mouse record) does not count as hardware, a test sets the variable.

| | class 1 | class 2 | class 3 | class 4 | total |
|---|---|---|---|---|---|
| CODE.1, C functions | 78 | 20 | 164 | 48 | 310 |
| CODE.2, C functions | 154 | 91 | 411 | 52 | 708 |
| **C functions** | **232** | **111** | **575** | **100** | **1018** |
| code bytes, C (both programs) | 16696 | 31571 | 192944 | 12261 | 253472 |
| CODE.1, assembler routines | 10 | 0 | 1 | 48 | 59 |
| CODE.2, assembler routines | 13 | 4 | 4 | 62 | 83 |

By layer, CODE.2 C functions (class 1 / 2 / 3 / 4): game 77 / 64 / 246 / 11; engine 55 / 20 / 117 / 5; resource
9 / 1 / 40 / 0; platform 13 / 6 / 8 / 36. CODE.1: game + app 11 / 9 / 32 / 2; engine 46 / 6 / 90 / 9; resource
7 / 0 / 32 / 0; platform 14 / 5 / 10 / 34.

Class 4 by the way it can be tested (column `sub` of the CSV; C functions + assembler routines, both programs):

| kind | C | assembler | how |
|---|---|---|---|
| handler: the three interrupt handlers, install, restore and tick-set routines of `m40700` / `m17f50` | 10 | 0 | fired by software in a test executable (5.8, experiments 18-20); the other 28 functions of the two modules are class 1-3 and are covered by the same test |
| callback: the mouse driver callback stub and its install call | 2 | 2 | entered through an assembler thunk (experiment 22) |
| device: talks to a device or to DOS - video ports and memory, DPMI, int 33h polls, file and directory calls, speaker, printer | 85 | 48 | runs for real on the emulated machine inside a DOS test executable (the emulated VGA, DPMI host, mouse driver and DOS are there); results read back |
| third party: the AIL run-time and its driver loader | 3 | 60 | not tested; kept quiet by not initialising it (experiment 23) |

So no class is "move only, untested" any more except the third-party sound library.

Reading of the numbers:

- 343 C functions (34%) can have unit tests today with nothing but stubs. They are small: 19% of the code bytes.
- 575 functions (56%, 76% of the bytes) reach hardware through their callees. For most of them the path is one of a
  few functions - a draw wrapper, the mouse poll, the message box, the wait, the file read, program exit - which is
  what the three fake modules and the emulated VGA of 5.6 cover. The large rule functions (cast spell, use item,
  attack, level enter, script step) are all in this class, because they draw and wait inside (section 3.8). They
  get integration tests first; unit tests become possible function by function as phase 3 (step 3.11) separates
  rule from UI, and that separation is itself certified by the integration tests.
- 180 C functions use the random generator somewhere in their call tree (10 in CODE.1, 170 in CODE.2, 148 of those in class 3): every
  test pins the seed, and step 3.4 keeps the sequence.
- The assembler classification is by text and weak (a routine that writes video memory through a pointer without
  port I/O counts as class 1 or 2). For assembler, 4.7 is the plan: one test per routine on vectors, run first
  against the assembler object (golden) and then against the C reference.

Best early return (class 1 + 2 per module; these give tests before any fake exists):

| area | module | class 1 + 2 of functions | examples |
|---|---|---|---|
| dice, quest flags, clocks, limits | CODE.2 m2c0c0 | 22 of 48 | `FUN_0002c328`, `FUN_0002c124`.., `FUN_0002c924`, `FUN_0002e4a0` |
| combat arithmetic and advancement | CODE.2 m1c704 | 20 of 28 | to-hit `FUN_0001c80c`, saving throw `FUN_0001cee4`, XP `FUN_0001dda4`, level drain `FUN_0001d1e0` |
| item rules | CODE.2 m1eee0, m33df0 | 28 of 57, 13 of 29 | armour class `FUN_0001efa0`, weights, containers, XP table `FUN_0001fde4`, `FUN_000340a8` can-use |
| spell slots and rest conditions | CODE.2 m13a78 | 11 of 45 | `FUN_00013a78`, `FUN_00013c04`, `FUN_00015bdc`, `FUN_00014100` |
| monsters, movement tests, predicates | CODE.2 m2af90, m3c800, m3ac80, m307e8 | 4 of 10, 6 of 19, 9 of 15, 9 of 27 | direction helpers, proximity tests, monster type predicates |
| automap cell classification | CODE.2 m106c0 | 11 of 33 | `FUN_00011558` |
| character generation | CODE.1 m10010, m15d90 | 16 of 50, 2 of 2 | `FUN_00010010`, `FUN_0001334c` abilities, `FUN_00013884` roll character, starting equipment |
| colour matching | CODE.1 m15880 | 4 of 4 | k-d tree build and nearest |
| formats | a476f0 / a1db80 (LZSS), RLE readers and stream of m3f960 / m172d0 (with a fake file), palette arithmetic m42150 / m1be70 (5 of 10) | - | section 8 |
| library helpers | m3e340 / m184d0 (25 / 26 of 53), m40700 / m17f50 key tables (11 of 19) | - | page stack, number formatting, cache bookkeeping |

The save and level (de)serialisers are class 3 today (they call the file wrappers): they are the first integration
tests (5.6), and become unit tests on memory buffers when step 3.5 separates format from file.

### 5.8 Interrupt-level code: handler, callback and hardware-fired tests

The interrupt handlers, the mouse driver callback and their install routines are tested like the rest: on the
unmodified objects of the exact build, before any change. Three kinds of test, by what fires the code.

**What the code hooks** (read in `m40700.c` / `m17f50.c`, `m29c80.c` / `m150c0.c`, `a373e7.asm` / `a16060.asm`):

| | vector / entry | installed by | handler | chains / acknowledges |
|---|---|---|---|---|
| timer | int 8, protected-mode vector through the C library (`_dos_getvect` / `_dos_setvect`, DOS 35h / 25h under the extender); old vector saved as a 16:32 far pointer in `DAT_0005f582` | `FUN_00040bb4` (CODE.1 `FUN_00018398`), undone by `FUN_00040c38` (`FUN_00018424`); guard flag `DAT_0005f575` | `LAB_00040708` (CODE.1 `LAB_00017f5c`): `DAT_0005f58c++`, calls `FUN_00029c80` (CODE.1: the empty `FUN_0001dde0`) | calls the old handler on **every** tick (`pushfd` + far call); sends no EOI itself; never touches the PIT |
| keyboard | int 9, same mechanism; old vector in `DAT_0005f576` | same routines | `LAB_000408f8`: reads port 60h, acknowledges on port 61h, updates shift bits, held-key list, current key, movement intent, pause, quit and space latches | does **not** chain; EOI `out 20h, 20h` |
| divide error | int 0; old vector in `DAT_0005f57c` | same routines | `LAB_00040b54`: text mode, mouse reset, restores vectors 9 and 8 | chains to the old handler |
| mouse | int 33h function 0Ch (`int386x`, CX = event mask, ES:EDX = far address of the stub) | `FUN_0002a064` (CODE.1 `FUN_00015230`) | assembler stub `FUN_00037894` (CODE.1 `FUN_00016104`): far entry with AX = event mask, BX = buttons, CX / DX = position, SI = extra word; re-entry guard `DAT_0005d910`; switches to a private stack of about 4 KB; saves the VGA sequencer / graphics registers and 0x55 bytes of the video module's state; calls the C handler `FUN_00029d18(eax, ebx, ecx, edx, (si & 0xffff) << 4)`; restores; `retf` | - |
| AIL timer | int 8 through DOS 3508h / 2508h inside the sound library; reprograms the PIT | the library's start-up, reached only from the two sound init functions | third party | divides down to the old rate when chaining (*inferred*) |

**1. Software-triggered handler tests (deterministic, unit level).** The test executable links the handler
module's object, calls the module's own install routine and checks the vectors and the saved old vectors; masks
IRQ0 and IRQ1 at the interrupt controller so that no real interrupt interferes; fires the handler and inspects every
variable it writes and every call it makes into game code (fakes that count); calls the restore routine and checks
the vectors again. Two ways to fire, both verified: through the vector (`pushfd` + far call to the address
`_dos_getvect` returns - the same sequence the handlers use to chain) and with the instruction `int 8` / `int 9`.

Two things had to be found out (each a failed run first):
- While the handler is fired by software, the saved old timer vector must point to a test function that counts the
  chained calls. With the extender's own handler still chained, DOS/4GW stops the program with "fatal error (1001):
  error in interrupt chain" (and, in the first attempt, with a general protection fault): its handler cannot be
  entered outside a real interrupt. The saved vector is the module's public variable, so the test sets it after
  the install and puts the real one back before the restore is checked.
- Test code that runs in handler context must be compiled without stack checks (`-s`, as the game is): a fake called
  on the callback's private stack otherwise ends the program silently in the compiler's stack overflow check.

**2. The keyboard data port.** The handler takes the scan code from port 60h. Under DOSBox-X the keyboard
controller command D2h ("write keyboard output buffer": `out 64h, D2h`; `out 60h, code`) puts a chosen byte there:
verified, a following `in 60h` returns it. With IRQ1 masked the test injects a code and fires the handler by
software, so every path of the handler is reachable with exact inputs: press and release, the four shift keys, the
keypad keys with the held-key list, Alt+Q, P, Space, F9.

**3. Direct callback tests.** The mouse callback stub is entered through a small assembler thunk
(`tests/proto/fire_mcb.asm`: load the registers, `push cs`, near call - what the driver's far call looks like to
the stub) with the C handler replaced by a fake that records what arrives. The C handler `FUN_00029d18` itself is
an ordinary function of five arguments and is tested as such, with the draw wrappers and the click queue push
replaced by counting fakes: done in 0.11 (`t_mhand2.c`, 17 events: release, press, capture mode, double click in
time and too late - a late second right press queues a plain right click and leaves the double click armed -, the
three joystick axes, cursor move, locked cursor, row 0 opens the game menu, the 3D device; `t_mhand1.c` for CODE.1's
`FUN_000150c0`, which only moves and redraws the cursor). The **divide-error handler** is fired through vector 0 in
`t_irq.c` on both programs: text mode (0xff), mouse reset, vectors 9 and 8 put back, vector 0 kept, chained once.

**4. Hardware-fired property tests.** The same executable with the interrupts unmasked and the real old handler
chained: the emulated timer fires the handler. Assertions are ranges and ratios, never exact counts: ticks per
second of the real-time clock, handler ticks equal to BIOS ticks (the old handler is chained every time), two
reloads of PIT counter 0 per tick (mode 3), and the same after the test reprograms the PIT to another divisor (which
is what the sound library does to the machine). Keys from outside: DOSBox-X's `AUTOTYPE` types into the emulated
keyboard while the test runs, so the scan codes arrive through the controller and the real IRQ1.

**Experiments** (real runs in the scratch clone; `tools/refactor/testexe.py`, sources in `tests/proto/`; time =
one headless DOSBox-X run: compile, assemble, link, execute):

| # | what was linked | what was asserted | result | time |
|---|---|---|---|---|
| 18 | `t_irq.c` + `adj_irq.asm` + CODE.2 `M40700.OBJ` unmodified; the module's 6 imports are fakes in the driver | install: flag, vectors 8 / 9 / 0 point at the three handlers, three old vectors saved, second install is a no-op. Timer handler fired 100 times through the vector with IRQ0 masked: tick counter +100, game hook `FUN_00029c80` called 100 times, old handler (counting stand-in) chained 100 times, BIOS tick count unchanged. Restore: flag, three vectors back | PASSED (part of 44 checks) | 1.5 s |
| 18b | the same, mode `int` | the same with 50 x `int 8` and one `int 9` instruction | PASSED (48 checks) | 1.6 s |
| 19 | the same executable | port 60h returns the injected byte (2 values); then 14 key events through injection + handler: current key, table translation `FUN_00040b40` (and its call of the idle poll), release, keypad Up / Right with axis and sense in `B000758fc` / `B000758fe`, held list and count, fall-back of the current key to the remaining held key, Alt bits, Alt+Q -> quit bit and key swallowed, Shift + Ctrl bits, P -> pause flag, Space -> latch read and cleared, F9 swallowed | PASSED (same 44 checks) | in the 1.5 s |
| 20 | the same, mode `hw`, interrupts unmasked, real old handler chained | 91 ticks in 5 real-time-clock seconds (allowed 68..114); hook calls = ticks; BIOS ticks = handler ticks; 80 PIT reloads per 40 ticks; after reprogramming to divisor 11932: 500 ticks in 5 s (375..625), rate ratio 5.49 (4.4..6.6), 399 reloads per 200 ticks (394..406) | PASSED (7 range checks) | 17.1 s, 12 s of it waiting on the clock |
| 21 | the same, mode `auto`, started after `Z:\BIN\AUTOTYPE -w 1 -p 0.4 a s d up f9 space p` | the handler sees 1e 1f 20 48 48 39 19 within 4 s: the seven keys with F9 swallowed, as the handler does (Up arrives as E0 48 and is seen twice) | PASSED; `AUTOTYPE` exists in DOSBox-X 2026.10.01 and works headless; it is not on the build's `PATH`, the full path is needed | 6.0 s |
| 22 | `t_mcb.c` + `fire_mcb.asm` + CODE.2 `A373E7.OBJ` unmodified + 3 function and 7 data stubs; fake C handler | handler called once per event; arguments = EAX, EBX, ECX, EDX, (SI & 0xffff) << 4; it runs outside the program stack; an event fired from inside the handler is ignored (guard); the handler sees the video state as it was, and its changes to the 0x55 bytes are undone on return; EAX, EBX, ECX, EDX, ESI, EDI, EBP come back unchanged; no other stub is called | PASSED (21 checks) | 1.6 s |
| 23 | `t_sndq.c` + CODE.2 `M37D20.OBJ` + `M38210.OBJ` unmodified + 44 function stubs that count | "no sound device keeps the sound code quiet": with the two init functions not called (the start-up skips both when the device word is 0x71), each of the other 39 functions of the two modules called once with zero arguments | PASSED: 38 reach nothing outside the modules, one (`FUN_00038210`, load `SAMPLE.AD`) reaches the file wrappers and the allocator, **none reaches the sound library** | 1.7 s |

Found on the way, both relevant to every later test of this module:
- `FUN_00040748` reads the last held key as `B0007b6c3_dR[count]`, where `B0007b6c3_dR` is the last byte of the
  module linked *before* `m40700` (`m3f960`'s flag byte) and the list `B0007b6c4_dQ` is `m40700`'s first object. The
  code depends on the two modules being adjacent in the link. A test that links `m40700` alone has to supply that
  byte directly ahead of the module's data (`tests/proto/adj_irq.asm`); phase 4 turns it into `list[count - 1]`.
- The real-time clock has to be read with interrupts off and outside its update, or the "seconds" are garbage
  (first attempts measured 4 and 2 ticks in "3 seconds").

**CODE.1** (the twins `m17f50`, `a16060`, `m1c2d0` + `m1b060`, `a1db80`; unmodified objects of the exact build,
Watcom 9.5b compiler and linker, WASM 10.0a for the fixtures; the test sources are the ones above, run with
`--twin`). CODE.1 hooks the same three vectors by the same mechanism (`FUN_00018398` installs int 9, 8, 0 and
saves the old vectors in `DAT_0003291e` / `2a` / `24`; `FUN_00018424` restores); its callback stub is the whole
assembler file `a16060.asm` (`FUN_00016104`, C handler `FUN_000150c0` in `m150c0`, same save of 0x55 state bytes).

| # | what was linked | what was asserted | result | time |
|---|---|---|---|---|
| 24 | `t_irq.c` + `adj_irq.asm` (both translated) + CODE.1 `M17F50.OBJ`; WCC386 / WLINK 9.5b, WASM 10.0a | the checks of 18 and 19 plus Esc, a key outside the held range, 11 held keys with repeats: install, 100 software-fired ticks (counter, 100 calls of the hook `FUN_0001dde0`, 100 chained calls, BIOS ticks unchanged), port 60h injection, 19 key events, restore | PASSED (49 checks; 6 of them with another expected value than CODE.2, see below) | 1.6 s; 2.1 - 2.3 s with `--bind` |
| 24b | the same, mode `int` | 50 x `int 8`, one `int 9` | under `DOS4GW.EXE` of 9.5: **the program ends silently at the first `int 8`** (output stops after the vector-fired part, no message, no result). The same `TEST.EXE` under `DOS4GW.EXE` of 10.0a: PASSED. Bound with the game's DOS/4GW Professional loader (`--bind`): PASSED (53 checks) | 1.6 s (failed) / 2.1 s (bound) |
| 25 | the same, mode `hw` | 91 ticks in 5 real-time-clock seconds; hook calls = ticks; BIOS ticks = handler ticks; 79 PIT reloads per 40 ticks; at divisor 11932: 500 ticks in 5 s, rate ratio 5.49, 400 reloads per 200 ticks | PASSED (7 range checks) | 17.1 s |
| 26 | the same, mode `auto`, after `AUTOTYPE -w 1 -p 0.4 a s d up f9 space p esc` | the handler sees 1e 1f 20 48 48 39 19 (the eighth key, Esc, falls outside the 4 s window of the test) | PASSED | 5.8 s |
| 27 | `t_mcb.c` + `fire_mcb.asm` + CODE.1 `A16060.OBJ`; no stub needed (the object imports the C handler, the state record and `__GETDS` only) | the 21 checks of 22: argument mapping, private stack, re-entry guard, state bytes saved and restored, registers preserved | PASSED (21 checks), same output as CODE.2 | 1.6 s |
| 28 | `t_sndq.c` + CODE.1 `M1C2D0.OBJ` + `M1B060.OBJ` + 37 counting function stubs | the 39 functions other than the two init functions (`FUN_0001c2d0`, `FUN_0001b0f8`; the start-up skips them for device 0x71 exactly as CODE.2's does), zero arguments | PASSED: 38 reach nothing outside, `FUN_0001b060` (load `SAMPLE.AD`) reaches the file wrappers and the allocator, none reaches the sound library (`a1e3b4`, `m1f750`) - the same picture as CODE.2 | 1.7 s |
| 29 | `t_lzss.c` + CODE.1 `A1DB80.OBJ` (section 5.5's experiment 17 on the twin) | 21 vectors | PASSED; the output text is identical to the CODE.2 run line by line (sizes, call counts, CRCs) | 13.7 s |
| 30 | regression: `t_irq.c` (default and `int`), `t_sndq.c`, `t_lzss.c` in their twin form on the CODE.2 objects | as 18, 18b, 23, 17, plus the five new key checks | PASSED (49 / 53 checks) | 1.9 - 2.0 s, 1.7 s, 14.3 s |

Differences between the twins that the tests expose (each a `V(code1, code2)` line in `t_irq.c`):

| | CODE.1 `m17f50` | CODE.2 `m40700` |
|---|---|---|
| keypad keys | held list only | held list and movement intent (axis / sense `B000758fc` / `fe`) |
| P | an ordinary key | sets the pause request `B0006457c_bO` |
| Esc | sets bit 1 of the quit request byte (`DAT_00032b01 |= 2`); the key stays readable | an ordinary key |
| not behaviour, but layout | held list 24 bytes, translation table 89 entries, empty function behind the keyboard handler | 12 bytes, 90 entries, ahead of it |

Equal in both: tick counter, hook call, chaining on every tick, shift bits, Alt+Q, F9, Space latch, held-list
handling, the adjacency dependence on the last byte of the module linked before (`m172d0` in CODE.1; the same
fixture file serves both). The timer hook is a real difference of the programs, not of the module: CODE.1's is the
empty `FUN_0001dde0`. For the shared library this means `irq` can be one source with three per-program points (a
key hook or table for Esc / P, the movement intent, the tick hook) - which is the handler split of step 3.2a - and
that the callback stub, the two sound modules' entry behaviour and the unpacker need none on the evidence so far.

**AIL and the sound code.** The handler paths do not reach it: the timer handler's call tree is 3 functions
(`FUN_00029c80`, `FUN_00040700`, the click queue push `FUN_00032ce0`), the keyboard handler's 2 (both in its own
module); the mouse callback's tree reaches the sound modules only through the resource loader and the fatal-error
exit (textual call graph). Tests keep the library out by never calling the two init functions - the game's own
start-up does the same for device 0x71 - and experiment 23 shows that the other sound functions then stay inside
their modules (for zero arguments; the guards are flags the init functions set). The library's own timer handler
and its PIT reprogramming are third-party code and are not tested; what the game's handler does on a reprogrammed
timer is covered by experiment 20.

**Phase 1 additions (task 1.13, `t_irq.c`, both programs).** Every byte 01..ff through port 60h and the handler,
in order, with the state after each (current key, last keypad key, shift bits, held count, axis, sense, pause, quit
bits, space latch: 255 lines per program; all 255 differ between the twins, which carry different movement-intent,
pause and Esc state through the sweep - not compared column by column yet) - this
takes every branch of the handler: each shift key down and up, each of the 11 keypad codes (0x47..0x51; the six with
a movement intent and the five without), the hot keys Alt+Q, F9, P, Space, a release of a key that is not held, the
code 0x80 (taken as a press: `k > 0x80` is the release test), and the E0 prefix (seen as the release of 0x60: the
current key falls back to the last keypad key). E0-prefixed sequences (cursor keys, right Ctrl / Alt, the fake
shift) are recorded separately. Held-list overflow: 14 distinct keys through `FUN_000407f0` (the mouse callback's
joystick path, which has no bound check) give count 14 and write two bytes beyond the 12-byte list; the lookup
`FUN_000408bc` finds the 13th; removing them all brings the count back to 0 - recorded as today's behaviour in both
programs. Not done: the multi-step shared-variable hazards of `isr_shared.csv` (a key arriving between the read and
the clear of the current key or the space latch) - a deterministic demonstration needs the handler fired between two
given instructions (single-step trap); the fakes of 5.6 deliver events at polls, where the hazard cannot occur.

**What stays untestable: preemption.** No test here makes a handler interrupt other code at a chosen instruction.
What replaces a test is a review checklist: every data object referenced both from handler context and from the
rest of the program (`tools/refactor/isrshared.py`, `docs/refactor/isr_shared.csv`: 93 objects - 21 in CODE.1, 72 in
CODE.2; per handler in CODE.2: timer 10, keyboard 11, mouse callback 65; in CODE.1: 2, 6, 13). The file gives for
each object the functions on both sides, whether each side writes it (text heuristic), and whether an access is a
single step on this CPU (a scalar of at most 4 bytes: one store or one read-modify-write instruction cannot be
split by an interrupt) or multi-step. The multi-step ones are the real hazards; those found by reading:

| object | hazard today |
|---|---|
| click queue `DAT_0005a63a` (122 bytes: ring and indices) | pushed by `FUN_00032ce0` from the timer handler, from the mouse callback and from main code; popped in main code (`FUN_00032d8c`) without masking |
| held-key list `B0007b6c4_dQ` + count `DAT_0005f588` | changed by `FUN_00040748` / `FUN_000407f0` from the keyboard handler (interrupts off) **and** from the mouse callback (joystick mapping in `FUN_00029d18`), read by `FUN_000408bc` in main code |
| current key `DAT_0005f572`, space latch `DAT_0005f574` | read-then-clear in two instructions (`FUN_00040aec`, `FUN_00040ac8`): a key arriving in between is lost |
| double-click state `DAT_0005a790` / `94` / `98` / `9c` | written as a group by the mouse callback, read as a group by the timer hook |
| video state record `DAT_0005efe0` (0x55 bytes), clip record `DAT_0005ef69`, cursor record | changed by cursor drawing inside the callback while main code draws; the stub's save / restore of the 0x55 bytes is what makes it work |
| raw tick counter `DAT_0005f58c`, game clock `DAT_0005a7e4` | single step on both sides (`inc`, `add`); `FUN_00040738` sets the counter with interrupts off |
| saved old vectors (6 bytes each) | written only during install / restore |

After the handler split (6.4, step 3.2a) the logic runs where the platform delivers the event; on the DOS backend
that is still interrupt context, so the checklist stays valid there and is re-reviewed in that step, object by
object. The fake backend calls the logic functions between frames, where the question does not arise.

### 5.9 Smoke run (not a gate)

Before each tag someone starts the built programs under DOSBox-X with the game's files and plays a fixed short
route (new party in CODE.1, into the first level, one fight, inventory, save, quit, load). It can be automated as
far as "the program reaches the main loop and exits with the expected code when the quit key is injected" (done for CODE.1: experiment 32, launcher + `AUTOTYPE`, exit code 10 in 6.4 s; not tried for CODE.2). It catches gross integration faults of the real platform backend that no test above reaches: the real mouse
driver calling back at arbitrary moments, sound hardware and the sound library's timer, a handler preempting a
frame (5.8). It certifies nothing and no step waits for it.

### 5.10 Gate e: compiler and platform independence

The same test suites, built with another compiler or for another platform, against the same goldens.

| step | what leaves | what breaks, and how it is found |
|---|---|---|
| Open Watcom 2, same flags, DOS | the exact compilers | nothing in the source (same dialect, `-3s`, pragmas, `__interrupt`, `int386`); all code differs, so a and b end; the test executables are built with the new compiler and run under DOSBox-X as before |
| 32-bit gcc / clang, DOS (DJGPP) or native with the fake backend | Watcom dialect | `#pragma aux` (161 lines, 16 of them inline machine code, the rest register lists for the assembler interface), 33 `#pragma pack(1)` regions, `__interrupt __far`, `int386`, `<i86.h>`, `#pragma pack` spelling, WASM syntax of the assembler kept as fast paths, `_argc` / `_argv`; struct layout is equal if packing is spelled per compiler; `int` / pointer still 32 bits. Found by compiling; behaviour by the suite, now run natively |
| 64-bit | `sizeof(void *) == sizeof(int)` | pointers stored in `int` or in saved records (3.9); `struct CONT` and the 10-byte record that hold pointers; resource ids in `char *`; the 9-byte cache entry; `SINTAB` scaler code (x86-32 machine code as data) and all remaining assembler; the AIL drivers. Requires the save / level formats to be serialised field by field (step 3.5) and the C scalers (4.7). Found by `-Wpointer-to-int-cast`-class warnings, static asserts on every record size, and the suite |
| big-endian | byte order | every raw `read` into a struct; fixed by the `le16` / `le32` readers of `res` (not a goal; falls out of step 3.5) |

Row 1 is a build configuration since lane 5.A (6.6 "Status: 5.A"): `make OW2=1`, `make test OW2=1`, `make test-slow
OW2=1`, rows `build OW2`, `test OW2`, `test-slow OW2` of `make gates`.  Gates a, a', b and b4 compare with the original
compilers' output and do not apply to it; they stay as they are for the configurations of the original compilers.
Row 2, native with the fake backend, is one since lane 5.C (6.6 "Status: 5.C"): `make HOST=1` (both programs, gcc -m32;
`HOSTCC=clang`), `make test HOST=1` (the suite natively, the same expected files, tests/host-skip.txt), rows `build
HOST`, `test HOST`.
Row 3, 64-bit, is one since lane 5.U (6.6 "Status: 5.U"): `make SDL=1 BITS=64 [HOSTCC=clang]`, the direct SDL program
with LP64 code and the game's 32-bit data model kept (pointer storage as 4-byte slots below 2 GB, include/p32.h; the
saved formats were already serialised field by field); rows `build SDL direct 64`, `layout-audit SDL direct 64`,
`sdl-test direct 64`, `sdl-rt direct 64` and the same with clang.

A static assertion per file-format record (`sizeof(struct PC) == 0x248`, `sizeof(struct LEV) == 0x2a4`, 22, 10, 0x41,
0x45, 28, 9, 530, 2049) goes in at phase 1 and stays for ever.

## 6. The plan

Order: everything the byte gates certify first (a, then b), then what tests certify. Each phase ends in a tag on a
state where its gates passed on both programs. Tests are written before the code they protect is changed, against
the unmodified exact build; a step that would change a function without tests is not done.

The exact build is the reference for bytes (a, b) and the source of every golden. It has to stay buildable for as
long as new tests are written against original behaviour: **to the end of phase 4**. In phases 3 and 4 it is built
from the tag `phase2` (kept as a second checkout or worktree by `make goldens`), since the working tree no longer
produces it. After phase 4 the goldens are frozen files and the exact build is history.

### 6.1 Phase 0 - test infrastructure and build safety nets (no source change that the compiler sees)

Entry: this branch. Gate: a (the build stays OK throughout).

| task | detail | size |
|---|---|---|
| 0.1 pin every alignment byte | extend `link/*/alignfix.csv` from "bytes that differed" to every padding byte behind a string literal and every `CONST` byte no object record covers (experiment 8); generated from the reference build. **Done**: `tools/alignpin.py generate / check`; 53 + 453 bytes (the padding bytes lie inside the records, 5.2); `make` OK, experiment 8 rerun OK | 2 files, 1 tool |
| 0.2 symbol database | `names/CODE1.csv`, `names/CODE2.csv`: original name, new name, kind, type, layer / area, confidence (certain / likely / guess), evidence, twin, testability class. The single source of names. Seeded from the maps (2087 + 311 symbols) and appendix B; the `twin` column from `docs/refactor/twins.csv`, each row marked proposed / confirmed by test. **Done**: 703 + 1683 rows (every generated-shape name of the code: also views, aliases, file-local names, unused declarations); extra columns `module`, `addr`, `state` (B.3), `proposed` (B.2: 100 names, and 8 of their twins as guesses) and `twin_status`; `new` = `original`. `tools/names.py check / apply / verify / stats / seed` | 2 files, 2386 rows, 1 tool |
| 0.3 name translation in the build | `tools/build.py`: when copying a source to the work directory, replace database names by original names (token-exact; fail on an unknown or ambiguous token). Check mode: the translated text of every file equals the text at tag `phase0-base`. Test drivers go through the same translation. **Done** (build side): `make names-check` (check mode compares code tokens; comments may keep new names that are plain words, 5.2); trial with 680 free-length names: both SHA-1 OK, objects identical. Test drivers: `names.translator(prog)` is the entry point for the test side | build.py |
| 0.4 `lediff.py` completion | 5.4: constants by content, data-layout verdict, name map, allow-list. **Done**, verified on experiments 10-12 and a deliberate change (5.4); `make reference`, `make check-b` | 1 tool |
| 0.5 exact build from fragments | `link/exact/<PROG>/<module>.lst`: ordered fragment list; the build concatenates fragments into the module's translation unit (experiment 8). Initially one fragment per module file. **Done**: 26 + 42 lists, textual concatenation (5.2); a module in three files in three directories builds to the SHA-1 | build.py, 68 lists |
| 0.6 test framework | `tests/t.h`, `tests/t.c` (C89; CRC, line output, seeded generator, state dump helpers); conventions of 5.5. **Done**: compiles with 9.5b and 10.0a; `t_region`, `t_crc_except`, stub table | 2 files |
| 0.7 `make test`, `make goldens` | from `tools/refactor/testexe.py`: per test a manifest line (program, objects under test, fakes, stubs yes / no, data files needed); all tests of a program in one DOSBox-X session; results compared with `tests/golden/` and `tests/golden-local/`; `make goldens` refuses to run on anything but the exact build. **Done** (`testrun.py`; `tests/expected/`, `tests/expected-local/`): 18 unit test runs in 22 s, 4 integration tests in about 80 s, 4 slow ones in 46 s | Makefile, 1 tool |
| 0.8 stub generator | as prototyped (`--stubs`), plus: the table of stub numbers to names in the failure message; data stubs initialised from the exact image on request (a test that needs a constant table of another module without linking that module). **Done** (`init=`); data stubs in address order (5.5) | in the tool |
| 0.7b twin tests | as prototyped (`testexe.py --twin`, `tools/refactor/twins.py`): a manifest line may name both programs; the driver is written once and translated for CODE.1; `-dTEST_CODE1` / `-dTEST_CODE2` and the `V(code1, code2)` macro in `tests/t.h`; one golden per program (`tests/golden/code1`, `code2`), and `make test` prints the diff of the two goldens of a twin test as the list of twin differences. Every twin pair of `twins.csv` gets at least one test with a real assertion before its row counts as confirmed; the 13 unpaired functions and the 6 pairs with differing lists are looked at first. **Done** for the mechanism; 85 of 361 paired rows named by a twin test (`make coverage`); the unpaired functions not read yet | in the tool, `t.h` |
| 0.7c both tool chains | as prototyped: per-program work directories; WASM 10.0a on a second drive for CODE.1 links; CODE.1's patched library search order; every test executable bound with the game's loader and run under it (`--bind`), link and run in two DOSBox-X sessions per program. **Done**, binding is the only mode | in the tool |
| 0.8b interrupt-level test support | as prototyped: assembler fixtures and thunks in a test link, drivers and stubs compiled with `-s`, stub numbers as `STUBS.H`, a DOS command before the test (`AUTOTYPE`), test modes; a shared helper file for: mask / unmask IRQs, fire through a vector, inject a scan code (controller command D2h), read the real-time clock safely, count PIT reloads. **Done** except the helper file: the routines are still in `tests/unit/t_irq.c` (one user so far) | in the tool, 1 helper |
| 0.9 fake platform modules for pre-refactor integration tests | `tests/fake/irq.c`, `file.c`, `mouse.c` per program (5.6): virtual clock, scripted keys and clicks, sound request log; a driver skeleton that runs the game's own start-up with a configuration block; the launcher `launch1.asm` (prototyped) for whole-program runs, and for CODE.1 the relinked program (all objects, `irq` and `mouse` replaced, original `main`) with a click script that creates two characters -> `CHARS`. **Done** for both programs (5.6, "Implemented and proved"): 2 fake modules per program + script + launcher; the file module was not needed | 3 files per program, ~50 functions each |
| 0.10 coverage report | `tools/refactor/coverage.py`: `covers:` declarations x `functions.csv` x `testability.csv` -> tested / reached / untested per module and class; `make coverage`. **Done**: tested 31 of 369 CODE.1 functions, 28 of 791 CODE.2 (by class 1/2/3/4: CODE.1 13/7/5/6, CODE.2 15/4/3/6); integration runs reach most of the rest by the textual call graph | 1 tool |
| 0.11 first tests | the prototypes of `tests/proto` moved onto the framework (twin tests for both programs, the class 2 fixture test); one integration test per program to prove 0.9 (save round trip; character creation -> `CHARS`). **Done**: 18 manifest entries (14 unit of which 2 slow, 4 integration; 8 twin), `tests/proto` removed | 8 tests |
| 0.12 entry points | `make` (a), `make check-b`, `make test`, `make goldens`, `make coverage`. Build side **done**: `make`, `make names-check`, `make reference`, `make check-b`. Test side **done**: `make test`, `make test-slow`, `make goldens`, `make coverage` | Makefile |

Exit / tag `phase0`: `make` OK; `make test` green on the exact build; the save round-trip integration test prints
the same text on two consecutive runs; coverage report exists.
Risks: 0.9 - whether the game's start-up and a frame can run with the three modules replaced and no interrupt
hooked has not been tried (section 9); if the emulated VGA path turns out unreliable headless, the video module is
faked too (then page CRCs come from a memory model and drawing assembler is tested only on vectors).
Parallel: 0.1-0.5 (build side) and 0.6-0.11 (test side) are independent.

### 6.2 Phase 1 - names, types, comments; unit tests for classes 1 and 2 (gate a; tests green on the exact build)

Entry: `phase0`. Every commit builds with both SHA-1 OK. Nothing here changes what the compiler sees after name
translation, except 1.4-1.6, which the SHA-1 test accepts or rejects one by one (the method of `docs/TYPES.md`).
Reading a function to name it is the moment its test is written: the two go together.

Naming method (how a name is derived, in order of strength of evidence):

1. **Twins**: a name found for one program names the twin (96 recorded pairs; `docs/refactor/twins.csv` proposes 255 function pairs - position alone is wrong in 6 of the 14 module pairs, see 2.2 - and a twin test confirms a pair).
2. **Library and system contact**: a function that wraps one C library or DOS call is named after it
   (`pf_file_read`), the callers after what they pass.
3. **Strings and file names**: error texts name their function ("Page Stack Overflow" -> `pagestack_push`); a function
   that opens `OBJECTS.DAT` loads item types; message texts name game rules ("%s swings and misses.").
4. **File formats**: a field's meaning is fixed by its use in a data file whose content is visible (`OBJECTS.DAT`
   holds "POUCH"; `NPCS.DAT` holds "ZOMBIE").
5. **Game rules**: AD&D second edition terms where the arithmetic matches (THAC0, saving throw, armour class), the
   game manual's vocabulary for screens and spells.
6. **Call position**: remaining helpers by caller (`combat_...` if only combat calls it).
7. **Tests**: a characterisation test's output confirms or refutes a name (a function named "armour class" whose
   value does not move with armour is misnamed).

Confidence is recorded per row; "guess" names are allowed (a guessed name is better than an address) and are
revised freely, because renaming costs nothing under gate a. The glossary (appendix B) fixes the vocabulary:
one word per concept (member, monster, fixture, item, missile, cell, level, quest flag, tick, page).

| task | detail | size |
|---|---|---|
| 1.1 function names | database rows; sources rewritten from the database by script (`names apply`). **Done**: 1010 of 1011 C functions, 132 assembler routines, 5 labels, 2 aliases renamed (all but `main` and `FUN_0002c328`, held for the test drivers); `docs/refactor/naming-review.md` | 1018 C functions, 142 assembler routines |
| 1.2 data names | initialised data, uninitialised data (the compiler keeps seeing the fitted `B..._xx` names through 0.3), string and pointer tables. **Done**: 657 initialised, 211 uninitialised (all but `B00075618_b1`, held for the test drivers), 148 views, 179 file-private; together with 1.1: 2359 of 2386 rows renamed - certain 1078, likely 965, guess 316 - 23 declarations of undefined symbols left | 794 referenced objects (+ unreferenced ones in the maps) |
| 1.3 locals, parameters, struct members, tags | free under gate a (experiment 6); done per function when it is read. **Struct part done**: the 17 tags and all members of the shared record headers named (`docs/refactor/member-renames.csv`, `docs/TYPES.md`), 107 members of 25 local views renamed after the header member at their offset. **Locals and parameters done** in all files by the per-file pass (`docs/refactor/perfile/s1.md` .. `s8.md`); from its reports: `monster.absent`, `container_type.slots_per_col` / `slot_y0`, `level_header.respawn_types`, 10 `video_mode` members (`rows` / `cols` were swapped), 4 local views, `CH_STR` / `CH_STR_PCT`; 48 database names corrected (33 CODE.1: sound-effect state, LZSS state, stream / text colour, clip stack, vmode views, scaled blitters; 15 CODE.2), 9 summaries. Open: `monster_type` +0x18.. and `item_type` large-target damage not split, `mouse_state` x / y (= row / col; test drivers), `docs/refactor/unknowns.md` | all files |
| 1.4 constants and enums | `0x248` -> `sizeof(struct PC)`, opcode numbers, screen modes, effect bits, resource types, key codes; each accepted by the SHA-1 test. **Shared part started**: `include/codes.h` (member status bits, sex / race / class / alignment, abilities, caster bits, slots, effect bits, item classes, spell numbers); applied in 234 places where a member is compared with or assigned the code, `0x248` -> `MEMBER_SIZE` (`(int)sizeof(struct party_member)`) in 394 places. **Shared part done**: 253 constants defined once in `codes.h` and the new value-only headers `keys.h`, `pfcodes.h`, `rescodes.h`, `spells.h`, `story.h` (dialogue and trigger opcodes, cut scenes, quest flags, key and scan codes, resource types, record sizes and offsets, monster flags, game clock: 0x438 ticks = one game hour); 370 file-local definitions in 33 files removed, aliases renamed to the shared name; 77 literals replaced where the context proves the meaning (record sizes and offsets next to the tables, clock, Escape). 251 file-local constants remain (concepts of one file). Open: unnamed quest flags, story events, monster / fixture type numbers, resource offsets (`unknowns.md`) | per area |
| 1.5 declarations into headers | per area one header with the single-type symbols (experiment 9: no code change); the 411 multi-type symbols stay declared locally and are listed as phase 4 work; static assertions on record sizes. The headers are what test drivers include. **Done** (`tools/refactor/decls.py`): 28 headers `include/c2*.h` (1147 symbols) and 12 `include/c1*.h` (412), included behind each file's BSS block; 2648 local declarators dropped, no module's code changed except m26810 (FUN_00026d04 changes with the headers included: keeps its own declarations); `docs/refactor/multitype.csv`: 384 symbols with several types + 59 whose type is a file's own record or a system typedef; size checks in `include/sizes.h` | ~770 of 1881 `extern` lines now, the rest in phase 4 |
| 1.6 record types unified where neutral | continue `docs/TYPES.md`: one member access at a time, kept if the SHA-1 holds. **Started**: 4 type corrections of `struct party_member` accepted, 13 local views unified onto header types (`docs/TYPES.md`, Phase 1); open: the byte-offset party accesses, the 22-byte views with other bit-field cuts | 81 byte-offset party accesses, the per-function 22-byte record types |
| 1.7 comments | history comments (rounds, tool paths) removed from the sources and kept in git history; each function gets a comment saying what it does; each `STANDIN` keeps its mark with the reason. **Done** for all C and assembler files (per-file pass; m2c0c0's later functions carry the verified database summaries). Inventories: `docs/refactor/standins.csv` (`tools/refactor/standins.py`; 770 markers: view 262, register tie 128, copy chain 125, retyping cast macro 95, alignment 92, dead read 34, duplicate struct 4, other 30 - the phase 4 worklist), `docs/refactor/original-bugs.md` (99 suspected original bugs, not fixed), `docs/refactor/unknowns.md` (35 open purposes, layout questions, dead code, 306 guess names) | 55 files |
| 1.8 fragment markers | each function (with its private declarations) becomes a named fragment; the fragment list of 0.5 is generated | 1018 fragments |
| 1.9 formats written down | appendix A grows into `docs/formats/*.md`, each field with the code that reads it | 15 file types |
| 1.10 unit tests, classes 1 and 2 | every class 1 and class 2 function becomes a declared target of a passing test; order by the early-return table of 5.7 (rules first: dice, combat arithmetic, items, spell slots, character generation; then library helpers) | 343 C functions |
| 1.11 unit tests, assembler on vectors | LZSS, strip merge, fixed-point, projection; the planar sprite conversions and block copies of the video assembler against a plain memory buffer where the routine takes a pointer | the class 1 / 2 assembler routines and those of 4.7 marked "no" in the first column |
| 1.13 interrupt-level tests on unmodified code (5.8) | per program: handler module test (install / fire / restore; every branch of the keyboard handler: each shift key down and up, each of the 11 keypad codes, each hot key, the extended prefix E0; tick hook with the double-click timeout pending and not), mouse callback stub test, the C mouse handler as a function of five arguments (event masks: move, each button down / up, double click window, the three joystick masks with values around the +-1000 thresholds, cursor shown / hidden), mouse install call; hardware-fired property runs (timer rate at two divisors, `AUTOTYPE` keys) marked slow and run before tags, not on every `make test`; the checklist `isr_shared.csv` reviewed once and annotated (which accesses are safe and why). **Test side, phase 1:** `t_irq.c` drives every byte 01..ff and E0 sequences through the handler (all branches) and the held-list overflow on both programs (5.8); not done: the C mouse handlers' remaining branches beyond 0.11's 17 events, the tick hook variants, the shared-variable hazards (need a single-step trigger), the checklist review | 2 handler modules (19 functions each), 2 callback stubs, 2 C mouse handlers; 93 checklist objects |
| 1.12 integration tests on unmodified code | the table of 5.6, in its order: formats first (levels, save, resources), then view, world step, screens, combat, dialogue, cinematics, character creation. **Test side, phase 1:** `levels1`, `res1`, `step1`, `combat1`, `cine1` (5.6), each run twice identically, executed functions measured (`make coverage-run`); views at chosen positions are the per-level dumps of `levels1` and the movement dumps of `step1`; open: automap and other interrupt-fed loops, dialogue, a real encounter, CODE.1 creation paths | 12 test groups |

What remains of phase 1 (after the per-file pass and its follow-up): 1.3 the record splits and members listed in
`unknowns.md`; 1.4 constants of the remaining literals as their meaning is found; 1.6 the byte-offset party accesses;
1.8 fragment markers; 1.9 formats; 1.10-1.13 the tests (the test port of `tests/` to the new names runs separately);
the two names held for the test drivers (`dice_roll`, `g_level_header`); the 306 `guess` names.

Exit / tag `phase1`: `make` OK; no `FUN_` / `DAT_` name left in the sources except in the database; every function
has a name, a layer / area and a one-line description in the database; `make test` green on the exact build;
coverage: all class 1 and 2 functions tested; the class 4 handler and callback functions tested (5.8); every class 3
function reached by an integration test or listed with the reason it is not (the list is the phase 3 worklist for
step 3.11).
Size: all 66 files, mechanically, plus the tests: on the order of 150 unit test files (several functions each) and
12 integration groups. This is now the largest phase. Risk for the sources: low (gate a). Risk for the tests: tests
that pass for the wrong reason (5.5, the break-it-once check) and class 3 functions that no script reaches.
Parallel: fully - naming and tests by module or area, any number of workers; conflicts only in database rows.

### 6.3 Phase 2 - layout only: the new tree, two build configurations (gates a and b; tests green on both)

Entry: `phase1`. Decision recorded here (7.2): **the byte-exact build is kept as a second configuration.**

- `make exact`: for each original module, the build concatenates that module's fragments in original order (the
  `.lst` files), translates names, compiles with the original flags and links in the original order. Gate a.
  Feasibility: experiments 3, 5, 7, 8 - name translation, comments, file names and fragment inclusion all keep the
  SHA-1; the one byte that moved is pinned by 0.1.
- `make modular`: each new source file is one object, compiled with the flags of the module its fragments come
  from, linked in the new order. Gate b against the exact build: every function and data object equivalent.
- `make test CONFIG=modular`: the whole suite against the modular objects, same goldens. It has to be green if b
  is; running it anyway tests the test set-up against a second object layout (the manifests name functions, not
  module objects, from here on: the tool finds the object that defines a target).

So the same files serve both: a fragment is a region of a new file. The fragments of one new file may come from
several original modules only if those modules share flags; otherwise the file is split by flags (the four `-d2`
modules and the `-oa` / non-`-oa` distinction of `link/CODE2/order.txt`).

| task | detail | size |
|---|---|---|
| 2.1 make fragments self-sufficient | each fragment declares (through its area headers) what it uses, so that any subset compiles alone; experiment 14 shows this is not the case today | the 1112 `extern` lines left by 1.5 |
| 2.2 move fragments into the tree of 4.2 | by the `target` column and the cut table of 4.6; the twins become one file used by both programs where their text is equal after naming, two files where it differs | 55 C files -> about 120 |
| 2.3 uninitialised data | each object's definition stays in a per-module "definitions" fragment that the exact build places first (the `/* BSS */` block); the modular build links those blocks as their own objects in the original order, so the data layout stays identical | 32 blocks |
| 2.4 keep-together constraints | the three inline-expansion groups stay in one file, callee first; functions that compile differently at the start of a file (reported by gate b) get a neighbour, or go on the allow-list if their unit tests pass | measured by the tool |
| 2.5 assembler | files move to `platform/dos`, `thirdparty/ail`, `engine/*/x86`; content unchanged; a45680 and a373e7 are *not* split in the exact configuration (record order), only in the modular one | 11 files |
| 2.6 link scripts | `link/modular/<PROG>/order.txt` by layer: platform, res, engine, game, app | 2 files |
| 2.7 tests follow the tree | `tests/<layer>/<area>/`, mirroring `src/`; the fakes of 0.9 become `tests/fake/<module>` per platform topic | moves only |

Exit / tag `phase2`: `make exact` OK (a); `make modular` b-equivalent with an empty allow-list or one where every
entry is a tested function whose tests pass; data layout identical; `make test` green on both configurations.
Risks: functions that change when their file context changes (carried compiler state: the analysis project measured
the effect only near the start of a file); the `-oe` expansions; `m26810.c`'s `FUN_00026d04`, which may come out
different in the modular build - acceptable there if its tests pass, it only has to stay exact in the exact build.
Parallel: by area after 2.1; 2.1 itself by module.

**Status (branch `refactor-p2`; working notes in `docs/refactor/phase2-log.md`).** Done: the tree of 4.2 and both
configurations.
- *Mechanism.* Fragments are regions of the source files marked by comment lines (`/* @fragment CODE2:m2c0c0:7 */`,
  several tags for a text both programs share; `/* @modular CODE2 */` for lines only the modular build compiles;
  `; @...` in assembler); `tools/fragments.py` generates `link/exact/<PROG>/*.lst` from them and proves every
  module covered by fragments 1..n exactly once (every build checks it). `tools/refactor/relayout.py` applied
  `docs/refactor/layout-plan.txt` (module -> files, by function name) and checks that every module's text comes back
  byte for byte; `docs/refactor/layout.csv` maps all 1019 C functions, 853 data objects and the 13 assembler files
  (module -> file -> fragment).  It is the record of this step, not a current index: no tool reads it (only
  `relayout.py csv` writes it), and it is not rewritten when a function moves later (lane 4.M1's 36 functions are
  still under their phase 2 files); where a function is now: the fragment markers (tools/fragments.py) and the
  definitions found by the tools themselves (testrun.py `link=NAME`, phase4check).
- *Tree.* `src/`: 102 C files (33 of them definitions files `*_data.c`) and 9 assembler files in core, platform/dos,
  res (+x86), engine/{core,gfx,gfx/x86,input,ui,audio,view,view/x86,cine}, thirdparty/ail, game/{chargen,clock,
  combat,items,level,monster,party,save,script,spells,story,ui,world}, app/{code1,code2}; 768 fragments, 146
  `@modular` regions. The 66 modules: 14 C modules stay in one file (by size or by the constraints below), the
  others are cut into 2 to 11 files.
- *Twins.* 34 files hold fragments of both programs (30 C files - the 13 twin module pairs and their definitions
  files, cut alike, plus `core/dice.c`: CODE.1's dice with CODE.2's - and 4 assembler files: mode X, LZSS, AIL,
  `xib`); the twins' texts are mostly not equal (local names, stand-ins,
  comments written separately): 21 functions per program are textually equal and are one shared fragment, the rest
  are per-program fragments interleaved function by function (no `#ifdef`).
- *Gate a.* `make exact`: both SHA-1 OK after every commit (the exact text of every module is its original text).
- *Gate b.* `make modular`: every function, data object and constant equivalent, data layout identical (both
  programs), **empty allow-list**. The modular link order is the data spine (every object holding data, in the
  original order: definitions objects, uncut modules, assembler, C library) followed by the code objects by layer;
  with code first, a code object's 16-aligned `_BSS` realigned the segment.
- *Constraints found* (each recorded in the plan): inline expansion (-oe) keeps callee and caller in one file (the
  stream reader with the sprite loader, m3ac80's type predicates, m1eee0, the quest flags with the event dispatch);
  a string literal used in two files of a module is two constants (the users of "COLORS" stay together; m23f70 uncut
  because a data initialiser shares "IRMGARDE"); cross-function tail jumps need the original neighbour (options_* of
  m13a78, `view_set_palette_set`); an initialised function-local static keeps m13810 whole; m26810 is one fragment.
  The cut table of 4.6 is followed except for those (m3ac80, m1eee0 and m23f70 stay whole; m184d0 / m3e340, m172d0 /
  m3f960, m29c80, m2c0c0, m13a78, m186c4, m1c704, m106c0, m231dc are cut).
- *Tests.* Manifests name source files (`link=src/...`) or functions; `make test CONFIG=modular`; drivers under
  `tests/<layer>/<area>/`, fakes under `tests/fake/{irq,mouse,script}/`. Five tests observed absolute addresses of
  constants (a fake logged a file-name pointer as an int, a region CRC included string and code pointers); they
  were made layout-independent and their expected files regenerated from the exact build. Results (with game
  data): 98 ok on exact, 98 ok on modular; details in `docs/refactor/phase2-log.md`.

From here on the modular build is the product and the exact build (tag `phase2`) is the reference.

### 6.4 Phase 3 - interfaces (gates c' and d'; b for everything not on the allow-list)

Entry: `phase2`. Function bodies change now. Each step lists the functions it may change (allow-list); `lediff.py`
asserts that all others are still b-equivalent to the exact build - so the tests only have to carry the listed
functions. For each step the table says which tests must exist and be green **before** (on the exact build) and
stay green **after**.

| step | change | tests required before = after | size (from the inventory) |
|---|---|---|---|
| 3.1 platform header and the fake backend | `pf_*` names for the present wrappers; game and engine code calls them instead of `open` / `read` / `int386` / `inp` directly; `src/platform/fake/` implements the same header from the fakes of 0.9 | b for the wrappers (renamed only); unit tests of the wrappers' callers that change; the whole integration suite, now linked against the fake backend, with unchanged goldens | 52 + 56 functions with direct services; 75 game functions calling platform modules |
| 3.2a handler split: hardware shell + logic function | each handler becomes a thin shell that only does what needs the machine, and a plain function with everything else: timer shell (chain to the old handler) + `on_tick()` (count, clock hook); keyboard shell (read port 60h, acknowledge on 61h, EOI) + `on_key(scancode)` (shift bits, held list, current key, hot keys); mouse stub (registers, stack switch, save / restore of video state) + `on_mouse(event, buttons, row, col, extra)`. The logic functions take no hardware input, so they are ordinary class 1 / 2 code; the fake backend delivers events by calling them. The shells stay in `platform/dos` and do not change again | before: the handler tests of 1.13, green on the exact build. After: the **same** tests, unchanged, green on the split module (they fire the shell, so they certify shell + logic together); new unit tests that call `on_tick` / `on_key` / `on_mouse` directly, whose expected values are the same check lists (no hardware needed: these run in the fast suite and, from phase 5, natively); the hardware-fired property runs once before the step's tag; `isr_shared.csv` regenerated and compared: the split must not add an object shared with handler context | `m40700` / `m17f50` 3 handlers each, `a373e7` / `a16060` stubs, `FUN_00029d18` / `FUN_000150c0` |
| 3.2b input events | handlers post events; movement intent, pause, quit request and the space latch are set by an engine function that drains the queue at the points where the globals are read today | the direct `on_key` / `on_mouse` unit tests of 3.2a; unit tests of the key translation and held-key functions (class 1 / 2 of `m40700`: 11 of 19); integration "scripted keys -> party position after N frames", "pause", "quit request", for each key the main loop handles; screens tests (they poll keys and mouse) | `m40700.c` (19 functions), `m29c80.c` click queue, 13 + 9 + 30 callers of key / mouse polls |
| 3.3 time | one engine clock module: raw ticks, game clock, frame mark, wait; `on_tick()` of 3.2a becomes the engine clock's entry and the game hook `FUN_00029c80` is registered with it instead of being called by name | the timer handler test and the `on_tick` unit tests of 3.2a; unit tests of the clock functions on the virtual clock (hour roll-over at 0x438, poison period, effect expiry `FUN_0001893c`, `FUN_0002e4a0`); integration "N frames -> clock values, time of day, expired effects"; save round trip (the raw tick is in the file) | 25 + 17 + 13 + 9 call sites |
| 3.4 random numbers | `core/rng.c` with the library's generator reimplemented; every `srand` site keeps its seed expression but goes through one function | unit: the first 100000 values of `rng` equal the library's `rand` for a set of seeds (golden committed: synthetic); all tests of the 180 functions that use the generator stay green without new goldens | 32 + 6 functions |
| 3.5 save and level formats | `res/save_fmt.c`, `res/level_fmt.c`: field-by-field readers / writers into `struct save_image` / `struct level_image`; the game copies between image and globals | integration (5.6): level load for all 32 levels, level round trip, save round trip on every sample save and on fixtures made by the test with every optional block present / absent and N > 0 missiles; after the step additionally unit tests of the serialisers on memory buffers, with the files written before the step as vectors (local goldens) | `FUN_000166e8`, `FUN_00017938`, `FUN_000271fc`, `FUN_000281b4`, `m26810.c`, `FUN_00014ef0` |
| 3.6 world step out of the renderer | `FUN_0002bdac` is called by the caller of `FUN_0002f1c8` at the same point in the sequence (a wrapper "step and render" keeps the 14 call sites identical in effect); the sites that need "render without step" are identified, none is changed in this phase | integration: world step (state after N steps, pinned seed) and view (page, columns, draw list) separately; "step and render" for N frames -> state and page CRC; one test per call site of `FUN_0002f1c8` in rule code (spell effect, item use, mirror, end-game walk) showing the world advanced by exactly one step | 14 call sites |
| 3.7 view results instead of side effects | the ray caster returns the cells it crossed; game code applies bits 6 and 10 after the cast, before the world step | integration: view test extended with the map's bit 6 / bit 10 planes after the cast, at positions chosen so that doors, corners and map edges are in view; monster wake-up test (a sleeper in and out of view); automap cells after a walk | `a42620.asm`, `m2af90.c`, `m106c0.c` |
| 3.8 resource loaders | `res_sprite_load` without quit poll and planar conversion; font fetched by the caller; allocator eviction through a callback | unit: stream reader, RLE and LZSS readers on vectors; sprite set loader on synthetic sprite sets of every compression kind and flag (committed) and on every sprite resource of the game (local); integration: resources test, cache eviction under a small memory limit set by the fake | `m172d0` / `m3f960` (33), `m184d0` / `m3e340` (53), `m16f10` / `m40d80` (13) |
| 3.9 C reference implementations of the assembler | per 4.7; assembler and C are two implementations behind one function name | unit, per routine, on vectors run first against the assembler object (golden): blits and fills over every clip case, plane alignment 0..3, widths 1..9 and full width, key colour on / off, both page sizes; scaled blits over a range of scale factors; ray caster and floor routines through the view integration test at the position list of 3.7 | 142 routines minus AIL; 13725 lines |
| 3.10 game state struct | globals become members of `struct game_state` / `struct view_state`, one group at a time (party, level tables, clock, flags); accesses keep their form (`g->party[i].hp`) | all unit tests of the functions that use the group (their fixtures go through `tests/state.h`, which gets its second version in this step; the printed CRCs are per object, so the goldens do not change); save and level round trips; b no longer applies to the touched functions, so from here the allow-list grows to "all users of the group" | 140 cross-layer objects, 48 used by 5 or more modules |
| 3.11 UI out of rules | rule functions return a result or request (message id, "need target") and the UI part moves to `game/ui`; one function at a time | before: the integration test that reaches the function (screens, combat, dialogue, rest); after: the same test green, plus new unit tests of the extracted rule function, whose goldens are taken from the integration test's state CRCs for the same inputs (the one place where a golden does not come directly from the exact build: the chain is exact build -> integration golden -> unit golden, and the commit says so) | section 3.8 lists the worst: rest, target pickers, script opcodes, mirror, item use; the class 3 game functions: 246 in CODE.2, 32 in CODE.1 |
| 3.12 engine does not call game | cinematic end, cursor shape, sprite pass predicates, decals become callbacks or scene data | cinematic test (state after the end of each cinematic), cursor shape test (cursor id over a list of screen positions with monsters and fixtures in view), view test | 21 upward edges of 2.3 |

Exit / tag `phase3`: no upward call (`tools/refactor/layers.py` reports 0); `game` includes no platform header;
`res` calls no draw function; `make test` green with the DOS objects under DOSBox-X; original save games load and
re-save identically; coverage: every function changed in this phase was "tested" before its change (checked from
the git history by `coverage.py --since phase2`).
Risks: 3.6 / 3.7 (order inside a frame; `rand` consumption order - visible only in tests that run whole frames);
3.10 (large, mechanical, ends gate b for most of the game); 3.9 (self-modifying loops and the two suspected
original defects of 4.7: the reference must reproduce what the assembler does on the vectors, defect included);
3.11 (the weakest certificate of the plan: an integration script only shows the paths it walks).
Parallel: 3.1, 3.2a, 3.4, 3.5 and 3.8-3.9 are independent of each other; 3.2b and 3.3 follow 3.2a; 3.6, 3.7, 3.10-3.12 touch the same functions and go
in sequence.

**Status: 3.0 (branch `refactor-p3`; the procedure for the steps is `docs/refactor/phase3-rules.md`).** The workflow
of this section is in place, no function body has changed yet.
- *Reference.* `make reference` (`tools/refactor/reference.py`) exports tag `phase2` with `git archive` into
  `build/ref/src`, builds its exact configuration there with the export's own tools (tool locations from the working
  tree's `build.cfg`, passed as environment overrides), checks both SHA-1 and keeps objects and maps in
  `build/ref/src/build`; it does nothing when the stamp and both SHA-1 are current.
- *Gate b.* `make` = modular build + `lediff.py` against the reference, `--require-layout`, allow-list
  `link/modular/allow.txt` (`[CODE1:|CODE2:]NAME STEP TESTS`, original or new names). Allowed symbols may differ,
  be missing in B or move; constants only allowed or new symbols use are not compared; entries that are still
  equivalent are reported.
- *Exact and fragments.* `make exact` stays as a diagnostic; its SHA-1 mismatch is not a failure once the allow-list
  has entries. Markers, `link/exact/*.lst` and their check (every build) stay - they describe regions, not bodies,
  and give each program its view of shared files; new code goes into `@modular` regions. `names.py verify --allow`
  skips modules holding an allowed symbol and reports changed headers.
- *Tests.* `CONFIG=modular` (default), `reference`, `exact`. Drivers of the working tree are linked against the
  reference's objects, `src/` items and names resolved in the reference's own tree; data stub sizes and `init=`
  contents come from the reference in every configuration. `make goldens` captures from the reference only. Manifest
  attribute `modular-only`: skipped in the reference with a note. Verdicts per configuration in
  `build/test/results-<config>.json`.
- *Found on the way.* (1) `relink.py` imported a second copy of the runner whose configuration came from the
  environment only: integration tests run without `CONFIG` in the environment (`make goldens`, or the runner
  called directly) relinked the default configuration's objects - the phase 2 result "98 ok on modular" relinked
  the exact objects for the 9 integration tests. (2) Run on the modular objects for real, they showed three
  layout dependences, none a behaviour difference: replacing `src/platform/dos/irq.c` / `mouse.c` kept their
  modules' definitions objects, so WLINK ignored the fakes' own data definitions (W1027) and `chars1` hung - a
  replaced file that holds all of a module's code now drops its definitions object too, as the exact
  configuration drops the module; the fakes' log echoed script addresses (`call @1:16810`), now translated back to
  symbols of `RELINK.MAP` on the host; the CRC of the whole data segment in the dump (code, constant and heap
  pointers) is no longer part of the result (`data crc -`). The local expected files of the integration tests
  were regenerated from the reference; with the same normalisation the old and new files are identical.
- *Coverage gate.* `coverage.py --since phase2` (`make coverage-gate`): every function gate b reports different or
  missing, and every allow-list symbol, must be a `covers:` target of a test whose last reference run passed with
  its current files and expected file.

**Status: 3.1 (branch `refactor-s31`).** Platform headers, the services game and engine asked of DOS directly, the
fake backend.
- *Headers.* `include/pf_file.h`, `pf_mem.h`, `pf_time.h`, `pf_input.h`, `pf_video.h`, `pf_audio.h`, `pf_sys.h` (in
  `include/`, not `src/platform/`: every tool - build, names, tests - takes headers from there).  They declare the
  portable functions made in this step and list the present wrappers of their topic; the wrappers themselves stay
  declared per program in `c1pf.h` / `c2pf.h`, because a header both programs include may only hold names that mean
  one symbol (`names.py check`) and the twin wrappers still differ in their STANDIN parameter types (phase 4).  No
  renames were made: the non-`pf_` wrappers (`irq_*`, `kbd_*`, `mouse_*` of `platform/dos/mouse.c`) touch the files
  of 3.2a and many lines of the parallel steps; they are left for a pass after the merge.
- *Services.* New file `src/platform/dos/services.c` (object `pfsvc`, behind the platform code objects; each
  program gets only what it calls, its modular link holds only the original C library objects):
  `pf_mouse_get_motion` (int 33h 0Bh), `pf_mouse_install_callback` (0Ch, on the program's own register blocks: a test
  sees them), `pf_find_open` / `pf_find_more` (a search with the caller's record `struct pf_find`), `pf_dir_change`,
  `pf_file_delete_fcb`, `pf_disk_free`, `pf_speaker_on` / `pf_speaker_off`, `pf_mixer_write`, `pf_irq_disable` /
  `pf_irq_enable`.  Changed: CODE.2 12 functions + 1 neighbour (`mouse_poll_move_input`, `mouse_toggle_capture`,
  `mouse_install_handler`, the six save-slot directory functions of m13a78, `sys_beep`, `sys_init` (mixer port),
  `sys_check_disk_space`; `mouse_init_cursor` only by the displacement of its call into the same object); CODE.1 7
  (`mouse_install_handler`, `sys_beep`, the five clip-stack draws of m164b0 that masked interrupts).  Certified by
  mou3, cursor, svgame1, svgame3, mdraw, sys2, hud2, gfx (green on the reference before, on the modular build after;
  manifest `newlink=src/platform/dos/services.c`: linked in the modular configuration only).  After the step no game,
  res or engine C function calls a DOS / BIOS service or `inp` / `outp` / `int386` directly except the ones below.
- *Not done, and why.* `main` (CODE.2: `getenv` of the debug start position; no test reaches `main`);
  `_harderr` in both `sys_init` (its handler `sys_critical_error_handler` is engine code; t_sys2 checks the handler
  passed: moving it into the platform is a restructuring, not a re-wiring); `rng_seed_from_ticks` (BIOS tick at
  0x46c; its function is an `srand` site of 3.4); `view_render_frame` (video page address 0xa0000; the function is
  restructured by 3.6); `thirdparty/ail/lx.c` (the driver loader's own file calls; not a game / engine / res layer);
  the save / level formats (3.5) and resource loaders (3.8) already call the `pf_file_*` wrappers only.
- *Fake backend.* `src/platform/fake/irq_c1.c`, `irq_c2.c` (virtual clock, scripted keyboard), `mouse_c1.c`,
  `mouse_c2.c` (scripted mouse), made from tests/fake/irq and tests/fake/mouse; each names the DOS file it replaces on
  its line `backend fake: replaces src/platform/dos/....c`.  The test-only parts of the CODE.2 timer fake (dump /
  screen / res commands, the script's call events) are the harness `tests/fake/script/prog_c2.c` (`fk_quiet_point`).
  Manifest option `backend=fake` (relink.py) links them in place of the DOS files, compiled from the working tree in
  both configurations; the 12 integration tests use it instead of `replace=` + `fakes=` of two modules, with unchanged
  goldens; `replace=` stays for other uses.  Video, files and sound of the integration runs stay as they were (the
  emulated VGA, the run directory, no sound device), and so does services.c (the emulator's mouse driver reports no
  motion, as before).
- *Tools.* testrun.py `newlink=` (and `link_objects` resolves a file made in phase 3 to its own object); relink.py
  `backend=fake`; names.py verify reports a header new in phase 3 instead of failing on it.
- *Found on the way.* opts1, spbk1 and ui1 printed two data addresses (the arguments of `gfx_set_palette` /
  `text_set_colour` in t_fk13a78.c) as absolute numbers, which move with the size of the code of the test program;
  they print the distance from the fake file's own buffer now (expected files regenerated from the reference, only
  those values changed).  The FCB request "???????????" stays built by `save_delete_dir_files` (STANDIN): its literal
  is a constant of m13a78, and moving it to the platform shifted the data layout by 12 bytes.

**Status: 3.2a (branch `refactor-s32a`).** The three handlers of both programs are split; 6 functions changed (3 per
program), 4 functions made per program; the state written is today's (3.2b / 3.3 move it).
- *Shells* (`platform/dos`, bodies changed in their fragments): `irq_timer_handler` = `clock_on_tick()` + chain to the
  old vector; `irq_keyboard_handler` = port 60h, the 61h strobe, interrupts off, `kbd_on_key(scan)`, EOI, interrupts
  on (CODE.2's early returns for F9 / P did the same EOI + `sti`). The mouse stub (`mouse_cb.asm`, the stub in
  `misc.asm`) is unchanged - it already was the hardware half; its C entry `mouse_event_callback` (keeps its name, its
  `#pragma aux ... modify exact` and its fragment in `engine/input/mouse.c`) now only turns the driver position into
  screen coordinates (row = DX, col = CX / 2) and calls `mouse_on_event`.
- *Logic* (engine side, `@modular` code): `src/engine/input/hwevent.c` (new; one object per program with the flags of
  the handler module, after the engine objects in `order.txt`): `clock_on_tick` (per program: `app_tick_hook`, empty
  in CODE.1 as before, / `clock_tick_hook`) and `kbd_on_key` (one text for both programs) with the per-program hot key
  `kbd_hot_key` (CODE.1 Esc -> quit-request bit 1, CODE.2 P -> pause request: the one difference of the twins'
  handlers; the movement intent stays in `kbd_held_add`); `mouse_on_event(event, buttons, row, col, extra)` per
  program in `engine/input/mouse.c` (the old bodies without the halving). No new header: the prototypes are `@modular`
  externs (a new header fails `names verify` against `phase0-base`).
- *Tests.* Before = after, unchanged: `irq`, `irqint` (both programs), `mhand1`, `mhand2`, `mcb`, and `kbd2`, `mlib1`,
  `clock1`, `scale1`, which link the changed files; `irqhw` / `irqauto` (`make test-slow`) green after the change.
  New, `modular-only`: `onkey` (twin; `clock_on_tick` and `kbd_on_key` called directly with the inputs of `t_irq.c`:
  every value line is a line of the reference's `irq` output, the 255-code sweep and the E0 lines identical),
  `onmse1` / `onmse2` (`mouse_on_event` with the inputs of `t_mhand1.c` / `t_mhand2.c`: output identical to the
  reference's `mhand1` / `mhand2` files); each was broken once and failed.
- *Runner* (`tools/refactor/testrun.py`): in the modular configuration a test that links a file also gets the
  objects of phase-3 files that define a symbol the linked game objects import (the logic half follows its shell; the
  manifest can name only what the reference has), and a phase-3 file can be named in `link=`.
- *Checklist re-review* (`isrshared.py` now also reads the functions of `@modular` regions and counts the logic half
  called from a handler root as part of that root; `inventory.py` falls back to the reference's map): the regenerated
  `isr_shared.csv` has the same 107 rows (21 objects in CODE.1, 72 in CODE.2) with the same sizes, step classes and
  main-side counts. Changed: the user names (`kbd_on_key`, `clock_on_tick`, `mouse_on_event`, `kbd_hot_key` instead
  of the shells; the lists are cut at 8 names, so three main-side lists show another eighth name), and CODE.1
  `g_sys_flags` (`DAT_00032b01`) has two handler-side writers (`kbd_on_key`, `kbd_hot_key`) instead of one. On the DOS
  backend the logic runs in the same context as before (keyboard with interrupts off, timer before the chain, mouse
  on the private stack inside the stub's save / restore), so every hazard of 5.8 stands as it was and none is new.
- *Not done:* 3.2b / 3.3 (event queue, engine clock) are later steps; the shells are final for the DOS backend.

**Status: 3.2b (branch `refactor-s32b`).** The handlers no longer write game-visible requests at interrupt time: they
post them to the input event queue `src/engine/input/queue.c` (new, `@modular`, object `inqueue` after `hwevent` in
both `order.txt`; its two slot bytes were first in `src/engine/input/qslots.asm`, object `qslots`, and are static data of
`queue.c` since 3.9z), and `input_drain()` applies
them on the main side.  22 functions changed (CODE.1 9, CODE.2 13), 4 (CODE.1) / 5 (CODE.2) functions made; data
layout, stack and heap start identical.  STANDIN (removed by 3.9z): the slot bytes were in the code segment - as
uninitialised C data they would follow the C library's `_BSS`, whose class ends on a paragraph boundary, and move the
stack by 16 bytes; since 3.9z gate b no longer requires the layout and they are `static` data of `queue.c`.
- *Moved (posted, applied by the drain):* the quit bit (Alt+Q, both: `g_sys_flags |= 1`), the Esc bit (CODE.1, its
  hot key), the pause request (CODE.2, P: `g_pause_requested`), the movement intent (CODE.2 `g_move_intent_a / _b`:
  the key-to-intent switch left `kbd_held_add` and is `input_post_move`, called by `kbd_on_key` and by the SWIFT axes
  of `mouse_on_event` after `kbd_held_add`), the Space latch (both, `g_kbd_space_flag`).  The queue has one slot per
  kind (every request is a plain store or an OR, and no handler reads these globals, so a later request of a pending
  kind replaces it - the same as applying both in order; it cannot overflow): a bit per request and the intent as
  one code; the drain takes the slots with interrupts off (pushfd / cli / popfd) and applies them.
- *Left where it is (still written by the logic halves):* held list, current key, last move key, shift bits (read by
  the polling functions of irq.c); on the mouse side the click ring, the deferred click, the cursor position / redraw,
  `g_menu_request`, the drag flags and `move_reset_limits` (mouse state, read by the polling code of m29c80 and the
  main loop; not certifiable here and not named by the row - steps 3.11 / 3.12 move the cursor work).
- *Readers and drain points.* Readers of the moved globals: `sys_poll_quit` (both; tests and clears `g_sys_flags`),
  `game_main_loop` (pause test, intent block, the writes of -1 / 0), `game_pause` / `game_menu` (clear the pause),
  `mouse_click_move` (writes the intent), `kbd_take_space` / `kbd_restore_last_key` (latch); `sys_fatal` /
  `sys_quit_*` touch bit 7 only (an OR / AND of another bit commutes with the handler's OR: no drain).  `game_menu`
  is left unchanged: its loop polls the mouse through `sys_poll_quit`, which drains, so only a P that falls between
  its last poll and its clear is applied after the clear instead of being lost (a preemption-timing case; a drain
  there moved the data addresses that `opts1` / `spbk1` / `ui1` print, so it is not made).  Rules: (1)
  every reader drains immediately before it reads or overwrites (non-commuting) a moved global; (2) every main-side
  function that reads or writes the key state ends with a drain (`pf_key_is_down`, `pf_shift_state`,
  `pf_key_pending`, `pf_key_get`, `pf_key_peek`, `kbd_clear_held`; `kbd_restore_last_key` between its two stores).
  (2) is what keeps the combinations the original allows: a handler call whose key state the main side has seen has
  its requests applied before the next access of a request, so every run is a run of the original with the interrupt
  at the drain point.  With the fakes a handler fires only at calls of the fakes, so the tests see exactly the
  reference's values; on the hardware the original's value depends on where the interrupt falls (e.g. inside the intent
  block of the main loop, or between the drain and the read of a key reader): the drained version gives one of the
  original's outcomes, the one of the interrupt at the drain.  A request posted after the last drain of a frame is
  seen at the next key read (the main loop drains in `pf_key_peek` each iteration).
- *Tests.* New, reference first (25 of 25 mutants killed): `kbdev` (twin; key readers and `sys_poll_quit` with
  `irq_keyboard_handler` fired from the idle hook and inside the quit prompt), `kbdev2` (CODE.2; the main loop and
  the pause screen with the handler fired at five sites: keypad taps, every key the loop handles, diagonals, a held
  key, pause, Alt+Q, Space - per iteration the movement values handed to the party update), `swift2` (CODE.2; SWIFT
  axes on the real held list).  `t_irq.c` (irq, irqint, irqauto, irqhw) and `t_onkey.c` read the requests after a key
  read (`pf_shift_state(0)`), expected files unchanged.  Runner: `phase3_objects` also takes `asm` files (the slot
  bytes follow `inqueue` into unit links).  Before = after: those, `onmse1` / `onmse2`, `kbd2`, `mlib1`,
  `sys1`, `sys2`, `main1`, `hud2`, `ui1`, `clock1` and the integration suite (`step1`, `world1`, `chars1..3`, ...).
- *isr_shared.csv* regenerated: 8 rows fewer (CODE.1 `g_sys_flags`; CODE.2 `g_pause_requested`, `g_sys_flags`,
  `g_kbd_space_flag`, the two intent shorts under keyboard and mouse), nothing new from the tool; the queue slots are
  `static` and not seen by it: they are the one new shared object, single-byte / word stores on the handler side,
  read and cleared with interrupts off.
- *res1 (CODE.2): DIFF, a test artefact.* The 15 lines of the RES0 fonts (`res 0.0 .. 0.14 type 2`) change; the
  font block holds the heap address of its sprite set, and the CRC length is taken from the heap header
  (`tests/fake/irq/irq_c2.c`: "valid while the code is byte-identical").  Evidence that it is layout, not behaviour:
  a never-called function added to `queue.c` changes the 15 CRCs again (to other values), and so does replacing
  `input_post_move` by a shorter body; everything else of res1 (the other groups, the sprite sets, npcs, objects) is
  identical, and the program sizes (DGROUP, stack, code object pages) are those of 3.2a and the reference.
  It needs a decision on the test (CRC the used bytes only), not a change of the step.
- *Not done:* the integration fakes (`tests/fake/irq`) still return script keys from `pf_key_peek` and never run the
  handler logic, so the integration suite checks only that the drains change nothing when nothing is posted; a fake
  backend that delivers keys through `kbd_on_key` belongs to 3.1.  No `pf_input.h` / `pf_event` yet (no new header,
  as in 3.2a); the drain's pushfd / cli / popfd is the queue's only machine dependence and moves behind the platform
  interface with 3.1.

**Status: 3.3 (branch `refactor-s33`).** One engine clock; 24 functions changed (CODE.2 19, CODE.1 5), 3 made and 1 moved
per program (both programs: one text); behaviour as before (busy waits, the raw tick in `SAVE.DAT`, 0x438 game ticks per hour untouched).
- *Module.* Two new files, both programs, after `hwevent` in `order.txt`: `src/engine/core/engclock.c` (the module
  description; `clock_ticks` / `clock_ticks_set`, the raw tick through `pf_ticks` / `pf_ticks_set`, which only this
  file calls now) and `src/engine/core/engtick.c` (`clock_on_tick`, moved from `hwevent.c`: the timer shell's entry,
  counts the tick and runs the registered hook; `clock_set_tick_hook` and the hook pointer, an initialised static).
  Two objects because the runner links a phase-3 object into every unit test whose game objects import from it: with
  the pointer in the raw-tick object, `spbk1` / `ui1` (which link `save.c`) printed data addresses shifted by 4, and
  as uninitialised data it lay behind the held-key list that `irq` dumps 8 bytes past. The counter `g_ticks` keeps
  its place in the DOS interrupt module: moving it would move the data layout. The rest of
  the clock keeps its fragments and names: game clock `clock_game_ticks` / `clock_set` / `clock_state_push|pop` /
  `clock_tick_hook` (CODE.2), frame mark `sys_frame_mark`, wait `sys_wait_ticks`; their 17 + 9 + 13 (CODE.2) and
  1 + 3 (CODE.1) call sites already went through them and are unchanged (a rename to one prefix touches the lines
  3.2b changes; left for the names pass of phase 4).
- *Registration.* CODE.2 `game_init` registers `clock_tick_hook`, CODE.1 `main` its empty `app_tick_hook`, each as
  the first statement before `sys_init` (CODE.1: before `chargen_init` -> `sys_init`), whose `irq_install` hooks the
  timer: no tick can reach `clock_on_tick` before the hook is set, so every tick runs it as the by-name call did.
- *Raw tick sites.* Of the 25 CODE.2 callers of `pf_ticks`, 17 now call `clock_ticks` (31 calls: save_write,
  member_scribe_scroll, inventory_loop, cine_play_frames, script_step, dialogue_run_timers, the two front-end waits,
  clock_tick_hook, hud_msg_post / _expire, party_poison_disease_tick, game_pause, game_main_loop, sys_frame_mark,
  sys_wait_ticks, res_load) and `save_read` calls `clock_ticks_set`; CODE.1: chargen_edit_name, sys_frame_mark,
  sys_wait_ticks, res_load (8 calls). Left: the 7 + 1 sites that seed the generator from the tick (view_draw_sky,
  sky_hourly_update, view_collect_monsters, combat_monster_attack, mon_respawn_random_cell, inventory_describe_item,
  automap_draw_screen_frame; CODE.1 chargen_step_review: step 3.4) and `mouse_on_event` (step 3.2b owns it; switched to `clock_ticks` at the merge of 3.2b into refactor-int: a
  function made in phase 3, so no allow-list line; certified by onmse2, mhand2, swift2). Every
  changed function differs from the reference only in those call targets (checked field by field), `game_init` /
  `main` by the registration call; gate b: data layout identical in both programs.
- *Tests.* New on the reference first: `front1` (unit, the two front-end waits on a virtual clock), `time1`
  (integration: N frames -> raw tick, game clock, time of day, the hour roll-over one / three hours / past midnight,
  the 0x21c poison period, a hand lock timer and a message deadline expiring, the clock frozen and resumed),
  `covers: main` in `chars1`. Before = after: `irq`, `irqint`, `onkey`, `clock1`, `story1` (roll-over, poison
  period), `spl2` (`party_expire_effects`), `party2` (`party_expire_hand_timers`), `save1` / `save2`, `svgame1`, and
  the tests of every changed function. `irq` / `irqint` register their hook fake under `TEST_MODULAR` (the runner
  defines it in the modular configuration only), `onkey` always: the expected files are unchanged.
- *Found.* The extent gate b gives `FUN_00016c68` (`save_update_fixture_flag`) runs to the next public symbol and holds
  the code of `save_read`, whose database address `FUN_00017938` is a 168-byte function calling only `FUN_000412a0`:
  the allow-list names the extent; the name / address of `save_read` in `names/CODE2.csv` is to be checked.

**Status: 3.4 (branch `refactor-s34`).** Done for both programs. `src/core/rng.c` (`rng_seed`, `rng_next`): the Watcom
generator written out (`state = state * 1103515245 + 12345`, result `(state >> 16) & 0x7fff`, initial state 1); the 9.5
and the 10.0a library print identical lines. Test `rng1` (reference: library `rand` / `srand`: the values without a
seed, the first four and a CRC of 100000 values for 22 seeds, 2000 reseeds in mid-sequence) and its `modular-only`
twin `rng2` (`rng_seed` / `rng_next`), whose expected files are identical line for line, both programs. Every `rand()`
and `srand()` of the game goes through the module: 3 functions of CODE.1 and 36 of CODE.2 changed (only the call
target differs; the seed expressions are untouched, the ticks, the monster number, the facing and the item id stay
where they are), all on the allow-list with their tests; no expected file was touched, which is the certificate that
the sequences are identical. Three functions that had no test got one first (`front_manual_word_check`: `fmw`;
`view_collect_monsters` and `view_collect_missiles`: `vcol`; mutation check killed all). Runner: in the modular
configuration drivers and fakes are compiled with `-drand=rng_next -dsrand=rng_seed` (the drivers keep pinning the
seed with `srand`), and `rng.o` is linked, last, where something uses the generator - its four bytes of data stand in
for the library seed that is no longer linked, so the data addresses the tests print stay equal to the reference's.
Not done: the library `rand` object stays in the link (`lib rand` in the data spine, now dead) because removing it
moves the data layout; it goes with the layout clean-up of phase 4.

**Status: 3.5 (branch `refactor-s35`).** The save file, the level files and CHARS are read and written field by
field through `res`; the bytes written are the original's (decision 7.8: format version 0).
- *Formats* (new, `@modular`, objects `recfmt` (both programs), `savefmt`, `levfmt` (CODE.2) behind the res code
  objects; headers `include/res_fmt.h`, `save_fmt.h`, `lev_fmt.h`): `src/res/record_fmt.c` - little-endian helpers,
  the party member record (0x248), the placed object record (0x16, its state word by explicit bit positions), CHARS;
  `src/res/save_fmt.c` - `struct save_image` (typed fields; the container capacities, which give the block lengths,
  come from the game's table) and `save_fmt_write` / `save_fmt_read` over ranges of blocks; `src/res/level_fmt.c` - the
  level header and the 11-byte LEVELS.DAT record, a level writer (`struct level_writer`: section offsets as the
  file position) and section readers.  Every byte of a record is a field (unknown ones as byte arrays).  A read goes
  over the destination's present value (a scratch buffer holding its encoding), so a short read leaves what the
  original left when it read into the object itself.
- *Why ranges and sections, not one `res_save_read` / `res_level_read` call (4.4):* the unit tests pin the order of
  every file call relative to the other calls (svgame1, svgame3, svgame4, lev1 log the calls): `save_write` samples
  the tick count between two blocks, `save_read` calls `view_set_facing`, `pf_ticks_set`, `cursor_set_held_item`,
  `clock_set` and `mem_alloc` between blocks, `level_enter` allocates each column list between the read of its count
  and its records and runs the monster presence rules (quest flag tests) between the object tables and the scripts,
  `level_save_work` builds the automap cells between two writes and its short write is fatal per write.  So the game
  calls the format a range or a section at a time, in the original order; the rules of `level_enter` (hit point
  rolls, record expansion, quest flags, music, story events) stay where they are (moving them is a later step: their
  tests are the same call logs).
- *Changed* (allow-list, step 3.5): CODE.2 9 - `save_write`, `save_read` (svgame1), `save_update_fixture_flag`
  (unchanged; WCC386 placed the body of `save_read` behind it, so gate b's extent of FUN_00016c68 holds it -
  FUN_00017938 is `save_read`'s entry, the names are right; svgame4), `level_save_work`, `level_enter`,
  `level_write_checked` (unchanged; its address is now passed to the writer and gate b counts it as data ahead of
  `level_save_work`; lev1), `party_load_chars`, `res_load_game_data` (m26810 is one fragment: the first `#include`
  added for `party_load_chars` changed the scheduling of this function, as README "include/" warns; ldr1); CODE.1 1 -
  `chargen_write_chars` (chgen6).  Data layout identical in both programs; the save image (`save_fmt_image`) and the
  scratch buffer are new uninitialised data behind the rest (no new initialised data: it would move the
  uninitialised data of every test program).
- *Tests.* Before (on the reference, committed first): svgame4 (every optional block present / absent, cuts inside
  each, missiles 0 / 1 / 150, round trip), save3 (the sample save with 3 and 150 missile records written, read and
  written again: equal files), levels2 (all 32 levels from LEVELS.DAT, then all from their work files: 64 work files
  as size and CRC).  After, `modular-only`: fmt1 (synthetic: encodings equal the original's memory images of the
  records, the save file equals its blocks put together after A.1, reads and cut reads back), fmt2 (`data`: the sample
  SAVE.DAT and LEV022.DAT decoded and encoded again byte for byte, byte 0 of the level file excepted, and the headers
  and records of all 32 levels of LEVELS.DAT).  Test fixes: ldr1 CRCed absolute pointers into its arena, svgame4 a
  data-stub CRC whose stub set differs between the configurations (both regenerated from the reference); res1 CRCed
  the fonts' pointer to their sprite set (another heap block), and the heap moves with the new uninitialised data:
  the harness (tests/fake/script/prog_c2.c) CRCed it as the distance between the two blocks (local golden
  regenerated from the reference: the 15 font lines; at the merge into refactor-int replaced by the integration
  branch's fix of the same lines: the block from byte 4, continued over the sprite set it points to).  Found by step1 on the way: the tick sampled between the blocks
  advances the game clock (the clock hook), so `save_write` takes the image again after it (the first version wrote
  the clock from before the tick: one tick less in the file).
- *Garbage the original writes or reads, and how the tests pin it:* the slot name block is `g_save_path` after the
  name was copied over the path (bytes behind the terminator: older contents; save1 / save2 compare from 0x32,
  svgame1 pins it for its own path history); 15 bytes of the 14-byte charge table (the 15th is `g_con_hp_bonus[0]`,
  deterministic; svgame4 prints it); byte 0 of a work file is never written (DOSBox gives 0; fmt2 shows 0xdf in the
  sample, so the file system's gap); `save_read` reads level, facing, ticks, held item, missile count, clock and
  light into uninitialised locals: for a file cut inside the mandatory blocks they are stack garbage (svgame4 prints
  only the objects read directly there; the new code starts from the game's values).  Original defects B149 - B153 (B147 - B151 on the branch, renumbered at the merge).
- *Not done, and why.* The game data tables of m26810 (NPCS.DAT, OBJECTS.DAT, INIT: fixture, missile and sky
  tables) stay block reads: the game reads them through byte offsets everywhere (phase 4), and any text change in
  m26810 moves `res_load_game_data`; only CHARS goes through the member codec.  The 10-byte cell object record, the
  trigger scripts, the automap cells and notes are byte data and are copied as they are.  Counts beyond the game's
  tables (an invalid file the original overran) are clipped to the scratch buffer.

**Status: 3.6 (branch `refactor-s36`).** The renderer no longer runs the world step; 1 function changed (CODE.2
`view_render_frame`), 2 made; CODE.1 has no twin (no 3D view, no world step: neither `m2c0c0`'s frame nor `m2af90`
has a CODE.1 counterpart, and names/CODE1.csv has no `view_` / `world_` function), so nothing there.
- *Split.* The original frame ran `world_step` in the middle: after the cast, the planes and the decals, before the
  sprite pass.  It cannot move in front of or behind the whole frame without changing behaviour: the step reads bit 6
  of the cells the cast has just marked (monster wake-up, `mon_move_ambient` / `mon_think`; missile sounds), the sprite
  pass draws the positions after the step, and the generator is consumed in that order (the sky reseeds with the facing
  and draws clouds before the step; the sprite pass reseeds with the monster index and the tick after it).  So the
  renderer is two engine functions in a `@modular` region of `engine/view/frame.c`: `view_render_scene` (page, wall
  textures, cast, plane table, sky / ceiling, floor, decals) and `view_render_finish` (sprite pass and draw list,
  view frame, compass, quit poll); neither calls game code.  `view_render_frame` (FUN_0002f1c8, its fragment) is now
  the wrapper "step and render": `view_render_scene(); world_step(); view_render_finish();`.  The 14 callers (7
  modules) call it as before and are gate-b equivalent.  It keeps its original name and its place in the engine file
  (a body may not leave its fragment); the rename to a `world_` name and the move to `game/world` belong to the names
  pass and phase 4 (a rename now would touch the 8 caller files, a header and about a dozen test drivers that fake it).  No new data: gate b
  PASS, data layout identical in both programs.
- *Tests.* Before (reference, committed first): `rstep1` (new, integration, game data): on level 0, the call sites
  that can run as script commands - one main-loop iteration, `view_redraw_screen`, `spell_flame_strike`,
  `spell_ray_fan`, `spell_wizard_eye` at two positions, `story_mirror_touch` (no mirror flag) - each between two
  counter records of `tests/fake/view/rstep_fk.c` on a cell outside the level (a monster whose timer only the world
  step decrements while `g_world_active` is set, a fixture whose frame only the world step advances): the counts are
  the redraws of the site (1, 1, 4, 4, 1, 4, 3), followed by the CRCs of the monster, fixture, missile, floor item and
  map tables and of the page drawn.  `view1` (existing; `covers: view_render_frame` added): view alone (cast:
  column records, depth, the bit planes), world step alone (1 / 5 / 20 / 50 steps, pinned seed), "step and render" (10
  frames -> tables, draw list, page CRC) and a frame per position (page, draw list, columns).  `hud2` (unit): the call
  order inside the frame in every option combination, with `world_step` logged at its place.  After: all three green on
  the modular build; breaking it once (world step before the scene) made all three DIFF.  Sites that cannot run as
  commands (the virtual clock stands still inside one, or the program ends) keep their certificate in the unit tests,
  which log every redraw call, and the callers are unchanged code: `missile_launch` (spl2; its redraw needs a missile
  that hits in its first step), `story_strahd_returns` (script; its dialogue loops on auto clicks), `story_mirror_flight`
  (story), `game_over_sequence` and `combat_damage_monster` (comb2), `story_gather_relics_scene` (inter2),
  `story_end_game` (items2), `item_use_hand` (items3), `game_main_loop` also in main1 / kbdev2 / time1 / step1.
- *Sites that would want "render without step" (none changed).* Of the 14 callers only `game_main_loop` redraws as
  the game's tick.  Four clear `g_world_active` around their redraw, so the monsters stand but fixtures, thrown floor
  items and missile frames still advance one step: `missile_launch` (missile hits next to the party),
  `story_end_game`, `item_use_hand` (the five-relic ending, the same code in line) and `combat_damage_monster` (the
  type 0x18 encounter on level 0x19).  The others redraw for an animation or a scripted camera with the world running
  one step per picture: `spell_wizard_eye` (one per step of the eye, plus one), `spell_ray_fan` (4),
  `spell_flame_strike` (4; its explosion record is a missile of type 10 whose frame the step animates, so it needs at
  least the missile-frame part), `story_mirror_touch` (3), `story_mirror_flight` (13 of 0x47 pictures),
  `story_gather_relics_scene` (one per turn and walk step of the closing walk), `story_strahd_returns` (1),
  `game_over_sequence` (1), `view_redraw_screen` (1: every screen that closes advances the world one step).
- *For step 3.7 (cast returns crossed cells, game applies bits 6 and 10 after the cast, before the world step).* The
  bits are written only by `view_cast` (`src/engine/view/x86/raycast.asm`): the cell loop at `L_000434ec` clears bit 6
  of every cell (`and byte ptr [ebx*2 + g_level_map], 0xbf`, line 1152), and ten `or word ptr [... + g_level_map],
  0x440` in the ray loop set bits 6 and 10 of each crossed cell (lines 418, 439, 617, 638, 800, 825, 910, 933, 1016,
  1088).  The wrapper is the place: `view_render_scene` casts first, nothing
  of the scene half reads the bits (sky, planes and decals do not), and the world step reads bit 6 next
  (`mon_move_ambient`, `mon_think` for type 0xf, `missile_play_sound`); the sprite pass (`view_collect_*`, in
  `view_render_finish`) reads bit 6 after the step; outside the frame `missile_launch`, `spell_*` targeting
  (cast.c:1268), `combat.c:772` and the automap (bit 10, saved with the level) read them.  So 3.7 can split
  `view_render_scene` after the cast, or apply the returned set in the wrapper before `world_step`, provided the cast's
  clear-then-set order is kept (a cell crossed this frame ends with bit 6 set, every other cell with it clear).  Tests
  that already observe the bits: `view1` (planes of bit 6, bit 10 and the other bits after each cast, map CRC after
  the frames and steps), `rstep1` (map CRC after each site: it changes at the wizard eye and the mirror), the `cast`
  unit test (synthetic map), `step1` / `world1` / `levels1` / `levels2` (the level files hold the map with bit 10),
  `mon1` (wake-up on a synthetic in-view bit).
- *Not done.* The rename / move of the wrapper (above); no caller was switched to the halves.  Original defects: none
  new.
- *Gates.* Gate b PASS in both programs (data layout identical; allow-list 107 entries, +1); tests: modular 173 ok,
  reference 165 ok (8 modular-only skipped), IMPL=c 173 ok, `make cref` 69 / 69, `make test-slow` 4 ok, coverage gate OK.

**Status: 3.7 (branch `refactor-s37`).** The engine's view code no longer writes the game's map; 3 functions changed
(CODE.2 `view_cast`, `pf_video_set_plane_mask` (unchanged code, its gate-b extent holds the new helper),
`view_render_frame`), 1 made; CODE.1 has no 3D view (nothing there).
- *Cast result.* `view_cast` (`src/engine/view/x86/raycast.asm`, assembled by the original WASM as before) leaves the
  cells its rays cross in the engine-owned bit set `g_view_cast_cells` (bit n = cell n, 128 x 128 bits;
  `src/engine/view/x86/castcell.asm`, object `castcell` behind `sprops`): its clear loop clears bits 0 .. width *
  height - 1 of the set (`btr`, the same 8 bytes as the original `and byte ptr [ebx*2 + g_level_map], 0xbf`) and the
  ten `or word ptr [.. + g_level_map], 0x440` of the hit routines became `call L_cast_mark_cell` + 4 `nop` (the same 9
  bytes), a 15-byte helper that sets the bit of `s_cast_cell_index` (at all ten places the ORed word was the one at
  2 * `s_cast_cell_index`), placed in the 15 alignment bytes behind the module's code: no other byte of the module
  moves, the `org` record layout is untouched.  STANDIN (removed by 3.9z): the bit set lay in the code segment like the
  queue slots of 3.2b (as uninitialised data it would move the stack and the heap by 2 KB); since 3.9z it is `_BSS` of
  castcell.asm.
- *Applied by the game.* `level_apply_view_cells` (`src/game/level/viewmark.c`, object `viewmark` behind the game
  code objects): for each of the width * height cells, clear bit 6, then set 0x440 if the cell's bit is set - the same
  words as the original's clear-all-then-OR (the OR is idempotent, the cells independent: duplicates, the map edge,
  the view inside a wall give what the original gives).  Called by the "step and render" wrapper `view_render_frame`
  between `view_render_scene` and `world_step`.  The application point was checked: inside the cast nothing reads
  bits 6 / 10 (the cast tests 0x3f, 0x80, 0x100, 0x200, 0x800, 0x1000, 0xc000; `level_door_open_state` and
  `level_cell_object_facing` read the column object lists, not the map); after it the scene half (plane table, sky /
  ceiling, floor, decals) neither reads nor writes the map; `view_cast` has no caller besides `view_render_scene`
  (wizard eye, automap, mirror and the other rule sites all redraw through `view_render_frame`), and no interrupt
  handler reads the map (isr_shared.csv).  So applying at the wrapper is applying right after the cast.
- *Tests.* Before (reference, committed first): `view1` extended - the bit 6 / bit 10 planes after every frame as
  well as after the cast, a position inside a wall on levels 0, 1 and 19, the monster wake-up (`fk_v_wake`: monster 0
  made an ambient sleeper at cells in view / out of view, within and beyond 4 cells; the in-view near cells wake) and
  a walk through the main loop on level 2 with the bit planes and the automap cells (`automap_build_cells`) after it;
  `cast` extended with the view inside walls and on cells of the open map edge.  After: cast, view1, rstep1, hud2,
  mon1, step1 and the whole suite green on the modular build with the reference's expected files.  The drivers see
  "the cast" as view_cast + level_apply_view_cells under `TEST_MODULAR` (`t_cast.c`, `tests/fake/view/view_fk.c`;
  `relink.py` now passes `-dTEST_MODULAR` to the fakes in the modular configuration, as testrun.py does for the
  drivers; manifest `newlink=src/game/level/viewmark.c` for cast).  Broken once: 0x400 instead of 0x440 made cast,
  view1 and rstep1 DIFF; the application after `world_step` made view1's wake-up lines DIFF.
- *Found.* The cast's walls lines depended on the test program's data layout (the direct scaler reads an
  uninitialised stack slot, B154): the fake `res_get` of t_cast returns with ecx = 0, which fixes one case; near.f200
  keeps the dependence (the slot then holds a pointer into the driver's tile memory; its line changed with the driver,
  not with the step).  view1's dump prints the distance from `g_automap_cells` to the library's `___Argc`, which
  includes the paragraph alignment behind `_DATA`: the modular program has 8 bytes of `_DATA` more than the reference,
  and view_fk.c holds 4 bytes of padding so that both round to the same paragraph.  Gate b does not compare the code
  of a42620 ahead of its first public symbol (the local hit routines, where the ten ORs were): the change is
  certified there by the tests only.  Original defects B154 (uninitialised scaler start position), B155 (0-cell map).
- *Gates.* Gate b PASS in both programs (data layout identical; CODE.2 0 different, 93 allowed to differ; allow-list 110
  entries, +3); tests: modular 173 ok, reference 165 ok (8 modular-only skipped), IMPL=c 173 ok, `make cref` 69 / 69,
  `make test-slow` 4 ok, coverage gate OK.

**Status: 3.8 (branch `refactor-s38`).** The sprite loader and the allocator no longer reach upward by name; 6
functions changed (3 per program: `res_sprite_load`, `lzss_put_byte`, `mem_alloc`), 2 + 2 made per program.
- *Sprite loader.* `res_sprite_load` and the LZSS callback `lzss_put_byte` call two hooks of the program,
  `g_res_sprite_ops.progress()` where they polled the quit key (before each raw / run-length sprite, after each LZSS
  row) and `g_res_sprite_ops.store(index, bytes, chunky, set, key)` for each decoded sprite, instead of
  `sys_poll_quit` and `gfx_sprite_store_chunky`.  The engine defines the hooks (`src/engine/gfx/sprops.c`, object
  `sprops`: `{ sys_poll_quit, gfx_sprite_store_chunky }`), so the order of polls, reads and stores is the one of the
  calls written out (sprdat hashes that order per resource).  Decoding stays in one file with the stream reader that
  CODE.2 expands inline.
- *Allocator.* `mem_alloc` calls the reclaim hook `g_mem_reclaim(stage)` (evict the LRU resource and return 1, else
  do the stage's step and return 0; mem_alloc advances the stage and calls `mem_fatal_error` at stage 2; no hook: the
  stages advance with nothing released).  The cache defines it (`src/res/reclaim.c`, object `reclaim`): CODE.1's
  stage 1 is `res_reload_ui_font`, CODE.2's `res_release_all`.
- *Registration.* Both hooks are registered by static initialisers in the upper layer's file, not by a call: the
  unit tests (strm, mem1, mres, text, ...) run the loader and the allocator without any start-up code, and a call
  in `sys_init` would come after its own first `mem_alloc`.  The three pointers were placed in the code segment
  (`__based(__segname("_CODE"))`): as `_DATA` they fit the 12 bytes of slack before the paragraph-aligned XIB
  segment of the game link, but in the relinked integration programs (fakes in the link) they moved `_BSS` and so
  ring1's dump; in the code object the data layout of every link stayed as it was.  Since 3.9z they are ordinary
  initialised data (`_DATA`) of sprops.c / reclaim.c: the data layout may move, and the tests no longer depend on it.
- *Tests.* New: `sprdat` (twin, game data: all 723 sprite sets and 15 fonts of RES0..RES8 through the loaders and
  the real unpacker; per resource a CRC over the ordered events, the set and the width table) and `evict1` (CODE.2
  integration: heap filled to 300000 free bytes, groups 3, 6, 0 loaded and kept resident; the resident map shows LRU
  eviction, unlock-all and release-all; harness `tests/fake/script/evict_c2.c`, a copy of prog_c2.c, because growing
  prog_c2.c changes the data size printed by dump).  res1 hashed font blocks without their sprite set pointer:
  the heap's linear address moves by a page with the size of the relinked executable (local golden rewritten from
  the reference, only the 15 font lines); at the merge into refactor-int replaced by the integration branch's fix of
  the same lines (the block from byte 4, continued over the sprite set it points to), in evict_c2.c as well.  Certified by strm, sprdat
  (res_sprite_load, lzss_put_byte) and mem1 (mem_alloc), green on the reference before and on the modular build
  after, with evict1, res1, res2, ldrs, ldrs1, lzss, mlib1, text, text1, mres; breaking the reclaim hook once made
  evict1 and mem1 fail.
- *Calls from res into engine / game that remain* (from the modular objects' fixups; removed: `sys_poll_quit` from
  res_sprite_load and lzss_put_byte, and the planar store, in both programs): `sys_fatal` (res_read_info,
  res_open_files, res_read_entry, res_load, res_sprite_load, gfx_grab_sprite: the fatal path draws a message box);
  `snd_music_read_block` / `snd_sfx_read_block` (res_load) and `snd_music_free_block` / `snd_sfx_free_block`
  (res_release): the type loaders of the cache are named, a registered table would need data room or a start-up
  call; `sys_quit_enabled` / `disable` / `enable` (res_font_load: its flag is read uninitialised when the quit key is
  off - moving the calls changes what that read sees); `gfx_get_block` (gfx_grab_sprite, gfx_grab_sprite_into: two
  screen grabbers whose fragments lie in res/sprite.c and may not move); CODE.2 `gamedata.c` (step 3.5).  Data: the
  stream, RLE, LZSS and cache state and the load hook are defined in engine definitions objects (text_data.c,
  sys_data.c), kept for the layout.
- *Not done.* The unpacker through a function pointer pair: `lzss.asm` calls `stream_get_byte` / `lzss_put_byte` by
  name (step 3.9 owns it; its C reference can take the pair).  The font fetched by the caller: the text functions
  (engine) take a font number and call `res_get` (engine -> res, allowed); handing them a font pointer changes every
  caller of the text functions in the game, which no test of this step certifies.

**Status: 3.9a (branch `refactor-s39a`): the mechanism and the first group of C references.** The mechanism of docs/refactor/phase3-rules.md section 8 ("C references of assembler routines") is in place
and used for the first group.  *Mechanism:* `cref` lines in `link/modular/<PROG>/order.txt` (ignored by the default
build); `make IMPL=c[:OBJ,...]` builds `build/modular-c` with the C references linked and the replaced assembler
routines renamed `NAME_asm` (local data labels they use made public; `link/IMPL.TXT`), gate b against the reference
allows exactly the replaced routines there; `make test IMPL=c` runs the same tests and expected files on it
(a unit test that links an assembler file also links the C references of its routines); `make cref` checks
`docs/refactor/cref.csv` (routine, C file, tests, verdicts on the reference and in IMPL=c, the break-it fault).
Headers `include/c1xref.h` / `c2xref.h` (calling conventions; `#pragma aux` for the register call
`vga_pixel_address`).  *First group:* 18 routines, 6 in CODE.1 + 12 in CODE.2: `src/res/lzss.c` (lzss_unpack,
res_sprite_merge_strips; both programs, the ring stays in the assembler object), `src/engine/view/vmath.c`
(fixed_mul_trig, fixed_mul_frac, math_abs, view_hit_column_height, view_project_point; 64-bit product / division
written out), `src/engine/gfx/misc.c` (gfx_put_linear_row, cine_copy_planar_picture, cine_apply_column_delta,
cine_unpack_rle_frame, view_draw_compass; direct outpw + video memory as the assembler), `src/engine/gfx/scaleblt.c`
(the four scaled blitters of CODE.1, the off-by-one patches of x_mapped_keyed reproduced, B124).  Vectors extended
first on the reference (lzss: dry source at every read, the unrefilled ring tail; scale: num wider than 16 bits).
Every reference passes its tests (lzss, strips, strips1, vmath, cast, misc, scale and the other tests linking those
assembler files); each was broken once and caught (cref.csv; the depth clamp 0x1600 of view_hit_column_height
turned out an equivalent mutant, replaced by another fault).  Default configuration unchanged: gate b PASS with an
empty allow-list, 148 tests ok, coverage gate OK.  IMPL=c: gate b PASS (6 + 12 allowed), 147 of 148 tests ok; res1
DIFFs in the 15 font lines of group 0 only because their CRC includes a heap pointer that lies 8 KB higher in the
larger IMPL=c program (solved from the CRC deltas: xor 0x2000 / 0xe000 in bytes 0..3; every C file alone passes
res1) - fixed at the merge into refactor-int: the harness tests/fake/script/prog_c2.c hashes a font block without
the pointer and then the sprite set it points to (res1's local expected file regenerated from the reference: only
the 15 type-2 lines changed).  Not in
3.9a: mode X (vga_modex.asm), ray caster / floor / scaled sprite, AIL, mouse callback stubs, gfx_set_colour_map
(tested by remap; trivial, left for the mode-X part).  Original defects noted: B147, B148 (B124, found by the tests of the phase-3 round, is the third).

**Status: 3.9b (branch `refactor-s39b`): C references of the mode X module.** `src/platform/dos/vga_modex.c` (cref
object `vgaxc`, both programs) is the C twin of `src/platform/dos/vga_modex.asm` (CODE.1 a19ca0, CODE.2 a39922: the
same 4920 code bytes): all 25 public routines of each program, 50 in all - mode set, text mode, draw / visible page,
split row, palette, page copy, row / column scroll, rectangle copy / fill / read / write, line, the four sprite
helpers, the six blits, the sprite remap, and the CODE.2 pixel put / the CODE.1 pixel address register call (edx,
ecx -> ebx, ecx = plane; the C keeps eax / edx / esi / edi, scale.asm uses cl).  The C does the same port accesses
(outp / outpw / inp in the same order and values, index registers left where the assembler leaves them) and video
memory accesses (latch reads into a volatile local, write mode 1 copies byte by byte, forward or backward), keeps
the module's state block in the assembler object (21 labels per program exported in IMPL=c) and updates it as the
assembler does, including the clipped blits' working variables; the counters have the assembler's widths (16-bit
rows / planes where it counts in dx, 16-bit sizes in the mirror); BIOS int 10h and cli / sti are inline pragmas.
Original behaviour reproduced: the positive scroll_cols path copies stale latches from linear memory below the
video window (B001 / B026), the shaded clipped blit skips invisible planes once (B133; registered as B103 on the branch, a duplicate of the test round's entry, merged at the merge into refactor-int).  Not reproduced: the
high half of the scratch dword after a diagonal line (the caller's eax in the assembler; nothing reads it), the
assembler's self-patched immediates (the C passes the values).  Tests extended first on the reference: vga4 / vga5
record the state block's clip variables after every case (`.state` lines), vgapx reaches the code it calls by
address (CODE.1 pixel put, CODE.2 pixel address helper: no public routine of their program) and checks the layout
properties on the renamed assembler copy under IMPL=c (`-dTEST_IMPL_C` from the runner).  Also gfx_set_colour_map
(scale.asm, CODE.1) in `src/engine/gfx/scaleblt.c` (tested by remap).  Each routine was broken once and caught
(cref.csv).  Default configuration unchanged (gate b PASS, empty allow-list, 148 tests ok); IMPL=c: gate b PASS,
147 of 148 ok, res1 DIFF in the 15 font lines of group 0 only (the heap pointer artefact of 3.9a, fixed in the
harness on refactor-int).

**Status: 3.9c (branch `refactor-s37`, after 3.7): C references of the view routines, partly.** 7 routines of CODE.2
get a C twin in the manner of 3.9a / 3.9b (`cref` lines, `include/c2xref.h`, docs/refactor/cref.csv; default build
unchanged): `src/engine/view/floor.c` (object `floorc`): all five routines of `floor.asm` (a43de0) -
`view_fill_floor`, `view_fill_ceiling`, `view_draw_decal_quad`, `view_build_plane_table`,
`view_draw_textured_plane`; the self-modified immediates (the four trig values patched by the table builder into
its own loop, the sub-cell bytes and the row shade patched by the plane drawer) become locals, since each patch is
executed in the call that writes it; the state between calls is `s_plane_row_table` and the quad's edge records,
which stay in the assembler object (15 `s_*` labels).  `src/engine/view/raycast.c` (object `raycastc`):
`view_pick_wall_point`, `pf_video_set_plane_mask`.  Vectors: the unit tests `floor` and `cast` (and `view1`, the
integration run over the 3.7 position list, `vsprite`, every other test in IMPL=c); before the Watcom build the floor
reference was compared with the original code bytes under an emulator on 4927 calls (planes, data block, port
writes: identical).  Each routine broken once and caught (cref.csv).
- *Not linked, and why* (linked by 3.9z, see there). `view_cast`, `view_draw_walls` (raycast.asm) and `view_draw_scaled_sprite` (ail.asm) were
  written too (C files kept outside the repository with the step's report): `view_cast` passed `cast` in IMPL=c, the
  sprite drawer matched the original on 5130 emulated calls and passed `vsprite`.  Linked, they make the IMPL=c code
  object 0x41745 bytes long: it passes 0x50000, and the linker places the data object 64 KB higher, which gate b's
  data layout check (absolute addresses) refuses - with the two files above the code object is 0x3fc25, 971 bytes
  below the boundary.  So any further C reference of size needs gate b to compare data addresses relative to their
  object (the parallel gate work) or a smaller IMPL=c image.  `view_draw_walls` has a second obstacle: its direct
  scaler reads a stack slot it never writes (B154); `cast` now defines that slot through its fake `res_get` (0, or the
  pass-1 tile pointer the scaler thunk saved there), and the draft models the slot as a local with those values; it
  was not run against the changed fake, and in the game the slot holds whatever the game's `res_get` left.
- *Test change.* `cast` (committed first, green on the reference): the fake `res_get` zeroes the stack below its
  frame (three walls lines regenerated from the reference: they depended on the code layout of the test program).
- *Gates.* Default configuration unchanged: gate b PASS in both programs (data layout identical, allow-list 110
  entries), names-check OK, tests modular 173 ok, reference 165 ok, coverage gate OK, `make test-slow` 4 ok; IMPL=c:
  gate b PASS (CODE.2 44 routines replaced), 173 ok; `make cref` 76 / 76.  Original defects B156 - B159.

**Status: 3.9z (branch `refactor-pre310`): data may move.** Preparation of 3.10: no test and no gate depends on
where the linker puts data, BSS, the stack or the heap any more, and the code-segment stand-ins of 3.2b and 3.8 are
ordinary data again.
- *Layout-independence gate.* `make test PERTURB=1` (testrun.py `--perturb`; variant 2 has other sizes) links two
  perturbation objects (initialised data, BSS, a constant, code; odd sizes) into every test program - one first, one
  behind the objects of the first game item (a fixture of `tests/fix` next to it stays there) - and into every
  relinked game (behind istable and in the data spine); same expected files.  `make PERTURB=1` builds the product so
  (`build/modular-p1`) and runs gate b on it.  Both are gates of phase3-rules section 4.
- *Found and fixed (25 tests: the 12 CODE.2 integration runs through their harness, 13 unit tests; irq / irqint
  only after the stand-ins moved).*
  Printed addresses or distances between unrelated objects: the integration harness's data segment size (dump line of
  world1, save1..3, levels1/2, step1, combat1, cine1, time1, ring1, view1), opts1 / spbk1 / ui1 (fake log), dlg2 (tint
  row as address / 256).  Reads outside the test's own objects: amap1 (record -1 of the saved table), inv2 (item ids
  up to 274 in a 200-item table), spl2 / spl3 (the STANDIN view `g_click_boxes - 0x72a` wrote the portrait flags 0x724
  bytes ahead of them: as stubs the two objects were 6 bytes apart; `tests/fix/adj_pf.asm`).  Original reads past an
  object or of uninitialised memory, pinned and registered: text1 (B160, negative character width), cast (B161 plane
  mask past its table, `tests/fix/planemask.asm`; the direct scaler's uninitialised accumulator, B154, which 3.7 pinned
  in parallel through the fake `res_get`: at the merge that pin was kept and the zeroing of those columns dropped),
  item (B162 strength rows past the table, `tests/fix/zerotail.asm`); irq / irqint / onkey
  / kbdev (B098) and strips / strips1 already had fixtures, which the perturbation now keeps next to their module.
  Found by the gate run after the stand-ins moved: irq / irqint (CODE.2) overflow the 12-byte held-key list (B163),
  whose two extra bytes then lay on the queue's slot bytes; `tests/fix/bsstail.asm` pins them (expected unchanged).
  Expected files regenerated from the reference: only those lines changed (listed per test in the commit); mutation
  check of the changed unit tests 140 of 140 killed.
- *Gate b by symbol* (docs 5.4): no layout condition; data objects by size and content with object-part extents,
  uninitialised objects by size (new), `@object.SEGMENT` for unnamed leading data, references into a gap as
  next-object-minus-offset (found by the perturbed product: `tbl - 1` references in automap_pick_wall_tile,
  automap_edit_note, save_edit_slot_name), `link/modular/adjacent.txt` for the cross-object reads and writes of
  B098, B149, B161, B162, B163 (8 pairs), new data listed.
- *Stand-ins removed.* `src/engine/input/qslots.asm` deleted (object `qslots` out of both `order.txt`); the slot bytes
  are `static volatile` data of `queue.c`; `g_res_sprite_ops` (sprops.c) and `g_mem_reclaim` (reclaim.c) are plain
  initialised globals; after the merge of 3.7, its bit set `g_view_cast_cells` (castcell.asm) is `_BSS` instead of
  code.  No function's code changed apart from relocation targets (gate b: equivalent; no allow-list
  line); `_BSS` of both programs moves by 16 bytes, the new data objects are listed by gate b.
- *After the merge of 3.6 / 3.7 / 3.9c.* Defects renumbered B160 - B163 (3.7 / 3.9c used B154 - B159; the scaler's
  uninitialised accumulator is their B154).  3.7's `g_view_cast_cells` is `_BSS`; its `view_fk.c` padding (kept the
  paragraph-rounded dump size equal) is gone; its pin of the scaler's stack slot in the cast fake replaces 3.9z's
  column zeroing.  Gate b compares the code of an assembler object ahead of its first public symbol as
  LAB_<object> (the 3.7 change of the a42620 hit routines got its allow-list line `LAB_00042620 3.7 cast`).  For 3.9c:
  a data object that moves as a whole (the IMPL=c code object past 0x40000) passes gate b now - the three unlinked C
  references (view_cast, view_draw_walls, view_draw_scaled_sprite) are no longer blocked by the gate (not linked here).
  The perturbation in the data spine skips cuts that would separate a pair of adjacent.txt (it once sat between the
  B163 pair and gate b caught it).
- *After the merge with 3.12: the hook tables are the engine's.* `g_cine_story_ops` (src/engine/cine/cinehook.c),
  `g_pointer_game_ops` (src/engine/input/ptrhook.c), `g_view_scene_ops` (src/engine/view/scenehk.c) and CODE.1
  `g_sys_esc_hook` (src/engine/core/sysesc.c) are ordinary initialised data of the engine, initialised to engine
  defaults - the defined unregistered state: every scene may play, no story effect, the music group unchanged, no
  close / redraw action; the pointer over nothing; no wall object in any cell, no clickable fixture; an Esc request
  ignored (the quit prompt given free again) - and set by `cine_set_story_ops` / `pointer_set_game_ops` /
  `view_set_scene_ops` (a copy of the caller's table) / `sys_set_esc_hook`.  The game files keep the functions and a
  `static const` table and register it: `cine_story_register`, `pointer_register`, `scene_ops_register` as the first
  statement of `game_init` (before sys_init installs the mouse and timer handlers and before the intro can play a
  scene), CODE.1 `chargen_register_esc` in `main` before `chargen_init`.  The engine users (cine_play, cine_end,
  cursor_show, mouse_on_event, mouse_get_clamped, decal_draw_all, view_collect_fixtures, sys_poll_quit) are unchanged
  but for relocation targets; game_init and CODE.1 main got allow-list lines (3.9z, main1 / chars1).  Tests: hooks2 /
  hooks1 (new, modular-only: the defaults, then the calls reaching registered functions, the table copied; broken once:
  a default may_play refusing scene 7 made hooks2 DIFF); the unit tests that run the hooked engine functions with the
  game's hooks (cine, mou3, mhand2, onmse2, clock1, vfix, decal; CODE.1 sys1, sys2, kbdev) register them under
  TEST_MODULAR (manifest newlink= the game's hook file): their expected files are unchanged.  `layers.py --data`:
  engine -> game code-refs 0 in both programs (CODE.2 55 data references remain: the game state of step 3.10).
- *The three remaining C references of 3.9c, linked* (IMPL=c only; the default build is unchanged): view_cast and
  view_draw_walls in src/engine/view/raycast.c (the draft of 3.9c: view_cast marks `g_view_cast_cells` as 3.7's
  assembler does), view_draw_scaled_sprite in src/engine/view/sprscale.c (new cref object `sprscc`); include/c2xref.h
  declares the globals and the assembler labels they use.  The IMPL=c code object is now 0x50000 + bytes long and the
  linker places the data object 64 KB higher: gate b passes (data by symbol).  view_draw_walls reads an uninitialised
  stack slot in the original (B154): the C models it as a variable that follows what the module's own routines leave
  there and is 0 after every res_get - what the cast test pins (its fake res_get zeroes the stack below its frame);
  cref.csv says so.  Tests: cast (view_cast, view_draw_walls), vsprite (view_draw_scaled_sprite), every other test in
  IMPL=c; broken once each (mark_cell no-op: cast DIFF in the inview lines; the first mask at +5: cast DIFF in the walls
  lines; the shade >> 2: vsprite DIFF).
- *Still layout-dependent, by design:* the original's cross-object reads listed in adjacent.txt (the product must keep
  those pairs; gate b checks them) and the integration runs' use of the real heap (the fakes and harness hash heap
  blocks without their pointers, since 3.9a).  Not covered by the perturbation: the order of objects inside one module's
  data (every perturbation sits between objects), the stack contents a function inherits (B154 is pinned by the
  cast fake, not perturbed); a reader that walks a run-time index from one object into another that is not in adjacent.txt is not
  seen by gate b - the perturbed suite is the net for those that tests reach.

**Status: 3.10 (branch `refactor-s310`): game state struct, partly (CODE.2 one object, CODE.1 not started).**
`struct game_state g_game` (include/c2state.h, defined in src/game/state.c) holds the eleven tables of the original's
module m2c0c0 (0x64580-0x72220) as members in their original order: message text, monsters, view scale table, view
columns, floor items, tile pointers, the two sintab floor tables, map, party, quest flags (56480 bytes).
- *Design.* One instance per struct in ordinary data, `#define g (&g_game)`: `g->party[k].hp` compiles to the
  instructions of `g_party[k].hp`, the relocation points at g_game + the member's offset.  WCC386 packs structs to one
  byte, so the members follow each other as the objects did.  Gate b reads link/modular/statemap.txt (generated by
  tools/refactor/statemap.py from the struct, which also writes include/c2stchk.h, compile-time checks of every offset
  and size that state.c includes): the rule, also in phase3-rules.md section 4: *in the modular build the state object
  stands for its members, each compared as the original global it replaces (OLD at OBJECT + OFFSET, SIZE bytes): a
  relocation into a member counts as OLD + the offset inside the member, the member's size and initial content are
  compared with OLD's, and a function whose bytes are identical and whose relocations agree after the map is
  equivalent (no allow-list line); a relocation computed ahead of a member (`tbl[k - 1]`, at most the member's size
  ahead) is equivalent when A and B point the same distance ahead of the same member; the members must cover the
  object without a gap.*  With it 2 functions are on the allow-list (`party_drop_pack_inline` - drop,
  `sintab_load` - sintab): their bytes changed only in scheduling, because the members share one symbol for WCC386's
  alias analysis (an indexed store into one member may alias another).  The users were converted by
  tools/refactor/stateconv.py (declarations removed, uses `g->member`, a view `(*(T (*)[])&g->member)` where a file
  declared the global with another type; assembler users name the member `g_name equ g_game+0XXXXh`, kept in step by
  statemap.py); 59 files under src/ and include/
- *What decided the members (measured, not assumed).*  (1) Only arrays and records: a named scalar global is a register
  candidate under -oa and a member is not (docs/TYPES.md), so the scalars of the game state (level, position, facing,
  clocks, ...) stay named globals.  (2) The original reads and writes across its tables at run time (B200 the ray fan
  appending missile records past the table, B201 the monster record behind the last one, B203 the view columns
  256..299, B204 map cells ahead of the map; B202 "member 4" behind the party): a table must keep what lies next to it.
  The first version (party, quest flags, then the level tables of m2c0c0 and m307e8: map, monsters, floor items,
  fixtures, missiles, level header) passed gate b but changed what lies behind the missile and monster tables; so the
  object is the m2c0c0 block whole, in order, which includes what 4.5 calls view state (columns, scale and tile tables,
  the sintab floor tables, the message text) - it moves to a `view_state` when the reads across are bounded (phase 4).
  The m307e8 tables (fixtures, missiles, level header) lie between scalars and stay globals (adjacent.txt: g_missiles /
  g_party_x B200, g_monsters / g_view_scale_table B201).  (3) -oe inline expansion counts front-end nodes:
  `g->party[0].status` has the node count of the original's `(&g_party[0].status)[0]`, the views of use.c's
  party_member_can_act had to be written so, or it is no longer expanded into member_hand_usable.  (4) Cross-object
  views of the original (the monster-type pointer read 0x30 behind the quest flags) are now views of their own object.
- *Tests.* tests/state.h (T_STATEDEF: a fixture's own definition of a member global is a declaration in modular); the
  drivers keep naming the original globals: in modular the runner generates each state object with a label per member
  under the original name (a data stub in a unit test, the product's object replaced by the same uninitialised bytes in
  a relinked game), and describes the stub region and module regions as the reference's sequence of objects (views,
  tests/t.c) where their layout differs.  Found on the way: the reference's stub region wraps at 64 KB in 14 tests
  (WASM's 16-bit PUBDEF offsets put t_stubdata_hi at its offset mod 64 KB; the views reproduce it; not fixed, it would
  change those tests' expected files; lane 4.X2 added a whole-region line instead, manifest `stubcrc`, phase4-rules 8); trig1/trig2, script, spl2, vsprite relied on what their data stubs had next to
  an object (1-byte stubs written as 4-byte flags, B202-B204) and now define those objects with their full size or
  zero what the original reads there: their expected files were regenerated from the reference (17 lines + headers;
  trig2 from the modular build, equal to trig1 without its ui lines); inv1's item table now covers the item ids the
  real container contents name (as inv2's since 3.9z; 2 lines); rest1's stack pin was laid before t_crc's frames
  (moved behind snap(): unchanged).  Save / level round trips (save1-3, svgame1-4, levels1/2, fmt1/2, world1) unchanged.
- *Layers* (`layers.py --data`, CODE.2, before -> after): engine -> app 112 / 39 -> 79 / 30, engine -> game 91 / 33 ->
  124 / 42 (the m2c0c0 tables are game state now: 33 engine references go to members of g_game), resource -> app
  17 / 17 -> 13 / 13, resource -> game 25 / 25 -> 30 / 30.  Remaining engine -> game data references, for phase 4
  (scene description or engine-owned view state): the level header (22), the ray / view scalars (g_ray_*, g_view_*:
  defined in the game file interact_data.c, engine state by 4.5, scalars), the party position, the item / monster /
  fixture type tables and the fixtures / missiles (scene data), g_shade_table, g_text_buf, g_ui_screen, the base ids.
- *Not done.*  CODE.1 (chargen party, front-end state: the same study of its tables, tests and stubs is needed);
  `struct view_state` (its tables are in the m2c0c0 block for the adjacency above; its scalars cannot be members);
  the m307e8 tables; the CODE.2 scalars.  Original defects B200-B204.
- *Gates* (after the merge of refactor 6492e96, game data): gate b PASS in both programs, also with PERTURB=1, IMPL=c
  and IMPL=c PERTURB=1 (CODE.1 331 equivalent, 41 allowed; CODE.2 669 equivalent, 123 allowed, state objects MAPPED,
  adjacent KEPT 8 pairs; allow-list 162 lines, +2); tests modular 203 ok, PERTURB=1 203, IMPL=c 203, IMPL=c PERTURB=1
  203, reference 177 ok (26 modular-only skipped); `make cref` 79 / 79; `make test-slow` 4 ok; coverage gate OK (164
  changed); names-check OK (the modules that include c2state.h or name a state member in assembler are reported, not
  compared); `make layers` 0 upward calls.

**Status: 3.11 (branch `refactor-s311`): UI out of rules, partly.**  14 functions split (CODE.2 13, CODE.1 1) into a
UI wrapper and rule functions; 25 rule functions made in 8 new files with no data (one object each, behind the game
code objects in `order.txt`); prototypes in the new `include/c2rules.h` / `include/c1rules.h`.
- *Mechanics.* A body may not leave its fragment, so the original function keeps its name and fragment and becomes the
  UI half: it asks (prompt, click, key), calls the rule with what was asked and shows the result; the rule takes its
  inputs as arguments, returns a result or a request (an opcode, "died", "all down", a target or -1) and draws, reads
  and waits for nothing.  The order of every call (UI, sound, rng through the dice, the game clock) is the original's;
  where the split moved a pure call relative to plain stores that the call does not read (the Irmgarde lookup in
  combat_damage_member) the commit says so.
- *Split* (wrapper -> rules; tests: before = after, chain test):
  target pickers - `spell_pick_direction`, `spell_pick_monster` -> `spell_direction_of_click`, `spell_direction_default`,
  `spell_view_has_monster`, `spell_monster_at_click` (spells/target.c; spl2, tgt1; tgt2); `spell_cast_on_member` ->
  `spell_member_at_click`, `_targetable`, `_effect_apply`, `_cast_end` (spells/memtgt.c; spl2, som1; som2);
  script opcodes - `script_run_trigger` -> `script_trigger_op`, the state part of an operation, returning TRIG_DONE or
  the opcode the wrapper still handles (script/trigops.c; script, trig1; trig2); mirror - `story_mirror_touch` ->
  `story_mirror_kind` (party/mirror.c; story, mirr1; mirr2); combat resolution - `combat_damage_member` ->
  `combat_member_absorb_damage`, `combat_member_died`, `combat_party_all_down` (combat/damage.c; comb2, cdm1; cdm2);
  spell effects - `spell_strength_boost`, `spell_dexterity_boost`, `spell_party_buff`, `spell_invisibility` ->
  `spell_*_apply` (spells/boost.c; spl2, spb1, pbf1; spb2, pbf2); item use - `hud_clear_hand`, `hud_set_hand_cooldown`,
  `item_potion_heal` -> `member_hand_clear`, `member_hand_cooldown`, `member_needs_healing`, `member_heal`
  (items/hands.c; items2, hnd1; hnd2); CODE.1 character creation - `chargen_edit_attributes`
  -> `chargen_stat_line_at`, `chargen_stat_adjust` (chargen/statedit.c; chgen6, sted1; sted2).
- *Tests and the golden chain.* For each family a new class 3 test (reference first, committed first, make mutate
  killed every mutant) links the original module with fakes for the UI callees; its cases come from a test-side
  generator file (`tests/game/*/<x>case.c`) that both tests link, and it prints the result lines (return values, the
  calls of the non-UI game callees, CRCs of the changed state) apart from the UI log (`ui.` lines).  The new unit test
  of the rules (`modular-only`) links the rule file and the generator only (no fake of drawing, input or sound; the
  non-UI callees are the generator's fakes), does what the wrapper does with the case's answers and prints the result
  lines: its expected file is the before test's expected file without the `ui.` lines (reference build -> before
  golden -> unit golden; checked by diff for each).  Each rule was broken once and both tests DIFFed.  Test fixes on the
  way: objects that the code indexes by member (`g_portrait_dirty`, the spell panel flags) are defined by the
  generators with their full size (as one-element data stubs they run into the next stub); sted1's generator first put
  the strength percentile into dexterity, which the stat panel uses as a table index, and som1's drew animation numbers
  past the table of spell animations (both layout-dependent reads, the second seen with PERTURB=1).  All the new tests
  are ok with PERTURB=1.
- *Not done, for phase 4 (the split would need a state machine or cannot be certified by the chain):* `rest_party`
  (its 10-minute step loop asks up to three confirmations in data-dependent order and polls Escape per step; the
  counting before the rest is observable only through the loop, so no chain golden; the uninitialised `heal_wanted`,
  B035, ties the frame); `spell_turn_undead`, `spell_ray_fan`, `spell_flame_strike`, `spell_death_spell` (a class 3
  `combat_damage_monster` inside the rule loop); `party_attack`, `combat_monster_attack`, `combat_damage_monster` (the
  combat resolution: the damage goes to the class 3 `combat_damage_monster` of the same module, which prints, awards
  experience and can end the game, so the rule part cannot be observed apart from it; it needs the damage result as a
  request first); the other item uses of `item_use_hand` (a dispatch on the item number with the rule inside each UI
  sequence; its five-relic ending check is three lines); `script_step` and the
  dialogue opcodes (an interpreter that draws and waits inside opcodes: resumable state); `item_use_hand`, `level_enter`,
  `story_event_dispatch`, the screens (frontend, inventory, automap, menus: UI themselves).  Until the merge of 3.9z
  the splits were bounded by the IMPL=c code size (0x40000, 3.9c); they grew CODE.2 by 0xf0 bytes before it.
- *Counts.* `testability.csv` (`tools/refactor/testability.py`) classifies the original functions from the phase 1
  inventory, so it is unchanged: class 3 game functions 246 (CODE.2) / 32 (CODE.1); of these, 13 / 1 now have their rule
  part in class 1 / 2 functions with unit tests (the wrappers stay class 3: they draw or wait).  Original defects: B180
  (trigger sound / music ids read as 4 bytes).
- *Gates* (at 68b166a, after the merge of refactor 6a3a1df, game data): gate b PASS in both programs, also with
  PERTURB=1, with IMPL=c and with IMPL=c PERTURB=1 (CODE.1 0 different, 32 allowed; CODE.2 0 different, 113 allowed;
  allow-list 155 lines, +14); names-check OK; tests modular 196 ok, PERTURB=1 196 ok, IMPL=c 196 ok, IMPL=c PERTURB=1
  196 ok, reference 177 ok (19 modular-only skipped); `make cref` 79 / 79; `make test-slow` 4 ok; coverage gate OK
  (145 changed); `layers.py --check` 97 upward calls, as before (none engine -> game / app).

**Status: 3.12 (branch `refactor-s312`): the engine does not call the game.**  No function of src/engine (C or
assembler) calls a function of src/game or src/app any more, in either program; 8 functions changed (CODE.2 7, CODE.1
1) and 3 phase-3 functions (CODE.2 `view_render_scene`, `view_render_finish`, `mouse_on_event`) adjusted, 13 functions
reclassified for phase 4, 4 hook tables made.
- *The real call graph.* `tools/refactor/layers.py` now reads the objects of the modular link (`build/modular/<PROG>/link`,
  `OBJECTS.TXT` for the source file of each object): every FIXUPP of a game object is a reference from the symbol
  whose extent holds it (self-relative to code = call; other references to code = code-ref; to data = data;
  calls inside an object without a fixup are read from E8 / E9 displacements); the layer is the source file's
  directory unless `docs/refactor/reclass.csv` names the function.  `--inventory` prints the old matrix from
  calls.csv; `--check` exits 1 while an upward call is left.  Before the step (4d8c541): CODE.1 47 upward calls of 707
  (platform -> engine 29, resource -> engine 16, engine -> app 1, engine -> game 1), CODE.2 75 of 2291 (platform ->
  engine 28, thirdparty -> engine 1, thirdparty -> resource 1, resource -> engine 19, resource -> game 3, engine ->
  app 2, engine -> game 21).  After: CODE.1 45 of 706, CODE.2 52 of 2297, engine -> game / app 0 in both; what is
  left is platform -> engine (handlers, key readers, mouse wrappers, mem fatal path: 29 / 28), resource -> engine
  (16 / 19, the list of status 3.8 plus CODE.2 `res_load_game_data`'s sound type setters), CODE.2 resource -> game 3
  (`party_init_new` -> `advance_thac0`, `spellbook_init_cleric`, `spellbook_init_paladin`: gamedata.c, step 3.5's
  file) and two thirdparty edges that are local labels of ail.asm (`math_abs` -> `pf_video_set_plane_mask` is the
  extent of an unnamed routine of a45680; `view_draw_scaled_sprite` -> `res_get`).
- *Hooks* (the 3.8 pattern: a table of function pointers defined with a static initialiser in the upper layer's
  file, so that no start-up call is needed and the unit tests run without one; STANDIN: in the code segment, so that
  the data layout does not move; to the data with the layout clean-up, where the registration can become a call -
  done by 3.9z after the merge: the tables are the engine's, in data, and the game registers them):
  `g_cine_story_ops` (src/game/story/cine_story.c: `may_play` - the scene-7-once rule, `closed` - the credits after
  the endings, `effect` - the story effect of each scene, returning the music group, `redraw` - view_redraw_screen)
  for `cine_play` / `cine_end`; `g_pointer_game_ops` (src/game/ui/pointer.c: `target_at` = view_target_at_cursor for
  `cursor_show`, `held_click_ended` = move_reset_limits for `mouse_on_event` and `mouse_get_clamped`);
  `g_view_scene_ops` (src/game/level/scene_ops.c: `cell_object` = level_find_cell_object for `decal_draw_all`,
  `fixture_has_box` = fixture_type_is_clickable for `view_collect_fixtures`, which WCC386 had expanded in line);
  CODE.1 `g_sys_esc_hook` (src/game/chargen/esc_hook.c: chargen_finish_and_exit for `sys_poll_quit`'s Esc request).
  Every hook is called at the place and with the arguments of the call it replaces, so the order of all calls is
  unchanged.  *Wrapper:* `view_render_frame` (game code by reclassification) calls the game's parts of the frame itself:
  `level_animate_wall_textures` before `view_render_scene` (the original ran it right after setting the draw page and
  the page base, which it neither reads nor writes; nothing else lies between) and `hud_draw_view_frame` between
  `view_draw_sprites` and `view_render_finish` (compass, quit poll) - the order of the frame's calls is the original's.
- *Reclassified, not moved* (docs/refactor/reclass.csv; a body may not leave its fragment in phase 3; phase 4 moves
  them): to game - `view_render_frame`, `view_target_at_cursor`, `mon_type_is_hostile`, `mon_type_is_talk_target`,
  `mon_type_is_bystander`, `fixture_type_is_clickable`, `mon_nearest_hostile_dist` (section 4.6: game/ui/target.c,
  game/monster/kinds.c); to engine - `gfx_draw_text_wrapped`, `snd_play_voice` (dialogue.c), `view_sprite_screen_box`,
  `ui_click_push` (interact.c; 4.6: the engine click queue), `gfx_clear_both_pages` (app/code2/main.c), CODE.1
  `app_exit_hook` (the empty exit hook; CODE.2's twin is in lzss.asm).  12 CODE.2 calls and 1 CODE.1 call are upward
  by file only; layers.py lists them separately.  CODE.2 `fixture_type_is_two_layer` (a drawing property) stays engine.
- *Twins.* CODE.1 has no cut-scene player, no 3D view and no target query in its cursor (m150c0's cursor_show draws the
  one image): its only engine -> game call was `sys_poll_quit`'s Esc, and `sys_exit` -> `app_exit_hook`.
- *Tests* (reference first, committed first): `curs2` (new, integration, game data: on levels 0, 1, 2, 5, 11, 19 the
  party next to monsters of every kind and fixtures - clickable ones on level 11 - and the cursor probed over their
  boxes and a grid of the 3D window: view_target_at_cursor's value and the shape cursor_show draws on a cleared block;
  the draw list entries show the clickable fixtures' boxes; the decal cells and the pages drawn next to them),
  `decal` and `vfix` (new, synthetic unit tests of decal_draw_all / decal_draw_square and view_collect_fixtures;
  mutation 3 of 3 killed); `cine` (every scene's end and play, existing) and `cine1` (state after each cinematic,
  existing) are the cinematic tests; `mhand2` / `onmse2` now log move_reset_limits instead of hitting it as a counting
  stub (the stub report's order followed the importing object, i.e. the link layout; mhand2 regenerated from the
  reference, onmse2 identical to it).  Certificates: cine (cine_end, cine_play), mou3 + curs2 (cursor_show), clock1
  (mouse_get_clamped), decal + curs2 (decal_draw_all), vfix + curs2 (view_collect_fixtures), hud2 + rstep1 + view1
  (view_render_frame), sys1 + sys2 + kbdev (CODE.1 sys_poll_quit); onmse2, mhand2, swift2 (mouse_on_event).  Broken
  once: fixture_has_box = the two-layer predicate made vfix and curs2 DIFF, a wrong facing in scene 9's effect cine.
- *Not done.* The unregistered state of the hooks has no test: with static initialisers there is none (a null pointer
  would be a crash, not a behaviour); it comes with registration by call (done by 3.9z: hooks1 / hooks2).  Data references that remain (layers.py
  `--data`): CODE.2 engine -> game 55 data references to 25 objects (level header, fixtures, monsters and their type
  tables, missiles, item types, party position, ray / view parameters the game's sintab owner defines, `g_ui_screen`,
  the movement intents and pause request of the input drain, `g_shade_table`, `g_res_base_*`, `g_snd_base_ui`,
  `g_text_buf`) plus the 7 code-refs to the three hook tables; engine -> app 76 to 33 (main_data.c: draw page,
  options, palette, party record, facing, view tables of m2c0c0); resource -> game 25 to 25 and resource -> app 20 to
  18 (the type tables and base ids res_load_game_data / sintab_load fill, `g_party` of party_load_chars), resource ->
  engine 92 to 27 (the stream / LZSS / cache state in engine definitions objects, status 3.8); CODE.1 engine -> game 1
  (the hook), engine -> app 1 (`g_cursor_res_base`), resource -> engine 70 to 24.  They are the game state of 4.5
  (step 3.10) and the definitions objects kept for the layout.  Original defects: none new.
- *Gates.* Gate b PASS in both programs (data layout identical; CODE.1 339 equivalent, 31 allowed; CODE.2 691
  equivalent, 99 allowed; allow-list 118 entries, +8); names-check OK; tests: modular 176 ok, reference 168 ok (8
  modular-only skipped); coverage gate OK (130 changed); `layers.py --check`: 97 upward calls left, none engine -> game
  / app.

**Status: 3.13 (branch `refactor-s313`): the remaining upward calls.**  `layers.py --check` reports 0 upward calls in
both programs (before: 97 - CODE.1 45: platform -> engine 29, resource -> engine 16; CODE.2 52: platform -> engine 28,
resource -> engine 19, resource -> game 3, thirdparty -> engine 1, thirdparty -> resource 1; after the tool fix below
CODE.2 had 3 more, engine -> game, which the tool had not seen).  `make layers` runs the check (a gate of phase3-rules
section 4 from this step) and prints the two other exit checks.  48 functions changed (CODE.1 23, CODE.2 25), 21
functions reclassified, two host tables made (the platform's, the resource layer's) and the engine's scene hooks
extended by two members.
- *Reclassified, not moved* (docs/refactor/reclass.csv, one line each with the reason; phase 4 moves them): to
  platform - `mouse_present`, `mouse_is_swift`, `mouse_button_count` (both programs: the words of the record that
  mouse_reset returns, read through sys_init's copy of its address; 4.3 `pf_mouse_present`), `mouse_event_callback`
  (both: the driver half of 3.2a, driver to screen coordinates), CODE.2 `pf_video_set_plane_mask` (the sequencer map
  mask, raycast.asm); to engine - `mouse_wait_release`, `mouse_wait_click_or_key` (both: wait loops with the idle
  hook, no driver call of their own), `gfx_grab_sprite`, `gfx_grab_sprite_into` (both: screen grabbers in
  res/sprite.c), CODE.2 `view_draw_scaled_sprite` (the non-AIL part of ail.asm); to game - CODE.2 `party_init_new`,
  `party_clear_start_spells`, `party_load_chars` (gamedata.c: new-party rules; names/CODE2.csv `game:party`).  No
  `core` reclassification was needed: 4.1's core (fixed point, byte order, RNG, record types) has no upward caller.
- *Inverted* (the established pattern: a table of the lower layer, defaults that need nothing above it, registered by
  the upper layer first thing).  `src/platform/dos/pfhost.c` + `include/pf_host.h`: the platform's host table - the
  timer shell's tick (`pf_host_tick`; default: count the raw tick), the keyboard shell's byte (`pf_host_key`; ignore),
  the mouse callback's event (`pf_host_mouse`; ignore), the key readers' poll and sync (`pf_host_poll` /
  `pf_host_sync`; nothing), and the fatal paths' text mode, exit, fatal error, warning and sound shutdowns (the
  divide-error handler, `mem_fatal_error`, `mem_free`, `mouse_reset`'s no-mouse exit; defaults: no mode, the C
  library's exit, exit(1), ignore, nothing).  `src/res/reshost.c` + `include/res_host.h`: the resource layer's table -
  the clock of the use stamps (default `pf_ticks`), the sound block loaders and freers (no sound system: no block,
  nothing freed), the quit-key switch of `res_font_load` (counts as disabled) and CODE.2's sound type setters of
  `res_load_game_data` (not recorded); res's fatal errors go to `pf_host_fatal`.  The callers call the dispatchers by
  name where they called the engine (the source of each changed function differs only in those call targets; not
  checked byte by byte against the build before the step), the order and arguments of all calls are unchanged.  `src/engine/core/hostreg.c`: `sys_register_hooks` fills both
  tables with the functions called by name before; it is the first statement of CODE.2 `game_init` and CODE.1 `main`
  (single added lines), before sys_init installs the handlers and before the first resource is loaded.  The ray
  caster's hit routines (`LAB_00042620`) call `view_scene_door_state` / `view_scene_object_facing` (scenehk.c,
  g_view_scene_ops extended; the game's table in src/game/level/scene_ops.c names level_door_open_state /
  level_cell_object_facing - a data table, no function body there changed) instead of the game by name: the same 5-byte
  call, so no byte of a42620 moves; its C reference raycast.c (IMPL=c) likewise.
- *Interrupt level (5.8).*  The handlers read the table in interrupt context; it is written only by
  `pf_set_host_ops` before the handlers are installed (in the program and in every test that fires them).
  `isrshared.py` follows the dispatchers to the registered functions (and the registered hooks of 3.3 / 3.12 that its
  textual graph had lost); the regenerated `isr_shared.csv` has the same 99 rows with the same handler-side columns
  (sizes, step class, handler functions and writers); only main-side user lists changed (the 3.3 - 3.6 changes).
- *Tests.*  Before (reference, committed first): the unit tests that run the changed functions with fakes register
  their fakes under TEST_MODULAR as the program does (irq / irqint / irqauto / irqhw, onkey, kbdev, kbdev2, swift2,
  kbd2, mhand1, mhand2, mem1, mouse3, res2, strm, sprdat, text1, ldr1, sys2, cast; manifest newlink= for the engine's
  logic halves the shells no longer pull in by name) - expected files unchanged.  New, modular-only: hooks3 / hooks3e /
  hooks3f (twin: both tables' defaults, partial and full registration, the copy, `sys_register_hooks`, the default
  exit and fatal error) and hooks4 (CODE.2: the two scene questions).  Broken once: a default tick counting 2,
  sync registered as the quit poll, a door default of 0x8001 made hooks3 / hooks4 DIFF; without the registration line
  in game_init / main the integration runs did not finish.  Certified (allow-list 3.13, 26 lines): irq, irqint,
  kbdev, kbd2, mlib1, mem1, mouse3, mhand1, mhand2, res2, strm, sprdat, ldr1, cast, view1, main1, chars1.
- *Tools.*  layers.py: the local routines of an assembler object (call targets with an `L_<address>` label in the
  source) and its code ahead of the first symbol (`LAB_<object>`) are symbols of their own; before, their references
  counted to the public symbol ahead of them (`math_abs` -> `pf_video_set_plane_mask` was the scaled sprite drawer's
  helper L_000469d8) or to none (the hit routines of a42620: their three calls of level_door_open_state /
  level_cell_object_facing were invisible, so 3.12's "engine -> game 0" missed them).  `--exit-checks`.  lediff.py: a
  reference to the start of a symbol from the next one (a handler address taken by the install routine) no longer cuts
  the symbol's extent to nothing - `irq_divide_handler` (both programs) was not compared at all before, and
  `level_write_checked` (FUN_000271d0, 3.5) is now compared whole and found equivalent (its 3.5 line is reported as not
  needed).  testrun.py: a phase-3 object is not linked for a symbol the driver or its fakes define.
- *The other exit checks.*  "res calls no draw function" (layers.py `--exit-checks`: calls by a resource-layer
  function of a function of src/engine/gfx, the mode-X module or a gfx_ / pf_video_ / vga_ name; gfx_sprite_data_size is
  arithmetic and excepted): 0 in both programs after the reclassification of the two screen grabbers.  "game includes no
  platform header": 91 includes in 42 files of src/game before; after the merge with 3.11 (refactor-int) the header-only
  part is done.  farproc.h (41 files): its far function pointer typedef (a STANDIN; no code names FARPROC) only gave
  each file a paragraph-aligned _BSS; `include/bssalign.h` does the same with a double typedef.  The 26 game files
  whose include lies in a `@modular` region include bssalign.h; the 15 whose include line is part of a fragment keep
  it (names verify compares the fragments' tokens with phase0-base), and farproc.h itself now holds the double typedef
  under bssalign.h's guard, so it is no platform header any more (also for the engine, app and core files that include
  it).  The unneeded <dos.h>, <direct.h>, <i86.h> are gone from save.c, menu.c, menu_data.c, automap.c,
  automap_data.c, movepanel.c (9 includes; nothing of them was used since step 3.1).  Both programs link byte-identical
  to the build before (same SHA-1; a nested include from farproc.h to bssalign.h did not: it changed the garbage in the
  string padding of CONST that WCC386 leaves from recycled buffers, in music.c and frontend_data.c).  Left: 41 includes in 39 files - c2pf.h 38 / c1pf.h 1 (the declarations of the platform
  functions the game calls), pf_file.h (save.c: the save-slot directory calls), pf_input.h (movepanel.c:
  pf_mouse_get_motion).  They go when the game no longer calls the platform: the work list, game call sites by family
  (layers.py's graph of the modular objects, refactor-int after the merge; sites / distinct callers):

  | family | CODE.2 | CODE.1 | platform functions called | engine / res function to call instead |
  |---|---|---|---|---|
  | file | 88 / 21 | 20 / 6 | pf_file_open_read, _open_rw, _create, _delete, _close, _read, _write, _seek, _seek_entry, _size; pf_dir_change, pf_dir_make, pf_find_open / _more, pf_file_delete_fcb | partly: the record codecs exist (res/save_fmt.c, level_fmt.c, record_fmt.c `chars_fmt_*`) but save_write / save_read, level_enter / level_save_work / level_write_checked, party_load_chars, chargen_write_chars still open, create, close and delete the files themselves; dialogue_load_script reads the resource file directly (res_load / res_get exist); options_load / _save, automap_load_level / _save_file / _print, chargen_load_init / _load_item_types / _text_load, res_init_read_entry: none (a res reader / writer per file); the save-slot directory (save_copy_dir, save_quick_*, save_screen_*, save_list_slots, save_delete_dir_files): none (4.3 pf_dir_* behind a res or engine save-slot service) |
  | keyboard | 22 / 13 | 4 / 2 | pf_key_peek, pf_key_get | waits: sys_wait_ticks(n, WAIT_KEY) exists; a key read or peek: none (an engine input event / key function, 4.4 `eng_next_event`) |
  | mouse | 2 / 1 | 0 | mouse_read_status, pf_mouse_get_motion (mouse_poll_move_input) | buttons: mouse_poll_buttons (engine) exists; motion: none |
  | video | 41 / 25 | 17 / 7 | pf_video_fill_rect, _blit, _copy_page, _copy_rect, _draw_line; gfx_mirror_sprite, gfx_remap_sprite (mode-X module) | page / rectangle copies: gfx_page_copy_region, gfx_page_show exist; axis-parallel lines: gfx_hline / gfx_vline; resource images: gfx_draw_image*; rectangle fill, free line, raw blit, sprite mirror / remap: none (engine/gfx wrappers to make; gfx_mirror_picture / gfx_remap_picture cover pictures only) |
  | sound | 0 | 0 | - | - |
  | time | 8 / 6 | 1 / 1 | pf_ticks (the rng seeds of 3.4), pf_boot_ticks | pf_ticks: clock_ticks (engine clock) exists; boot ticks: none (a seed source in core/rng or the engine clock) |
  | memory | 45 / 17 | 17 / 5 | mem_alloc, mem_free | none (the platform's checked heap; an engine / core allocator interface, or buffers in the state structs of 3.10) |
  | system | 1 / 1 | 0 | pf_printer_ready (automap_print) | none (the automap printing has no engine service) |

  207 sites in 69 functions in CODE.2, 59 in 17 in CODE.1 (the 137 / 35 distinct caller -> callee pairs of the matrix);
  none of it is an upward call.
- *Data references* (`layers.py --data`, not part of the step): CODE.1 core -> engine 2 / 1, platform -> engine 10 /
  8 (before 7 / 7: the reclassified mouse queries read g_mouse_state), platform -> resource 1 / 1, resource -> engine
  70 / 24, engine -> app 1 / 1; CODE.2 core -> engine 2 / 1, platform -> engine 13 / 11 (before 8 / 8), platform ->
  resource 1 / 1, thirdparty -> app 5 / 5 (10 / 10), thirdparty -> engine 1 / 1, thirdparty -> game 12 / 7 (13 / 8),
  resource -> app 17 / 17 (20 / 18), resource -> engine 92 / 27, resource -> game 25 / 25, engine -> app 112 / 39
  (76 / 33), engine -> game 91 / 33 (55 / 25) - references / symbols; the changes are the reclassifications and the
  local routines of the assembler objects now attributed (raycast.asm, ail.asm).
- *After the merge with 3.11 (refactor-int).*  No conflict; 3.11's rule files add no upward call (`make layers`: 0),
  and none of its 18 new tests runs a function that now calls a host table (no registration needed; expected files
  unchanged).  The 3.5 allow-list line of `level_write_checked` is removed (equivalent since the lediff fix); lediff
  prints per program an `allow-list:` line naming every entry that is not needed.  The header part of the exit check
  above and the work list were done here.
- *Gates* (refactor-int, after the merge, game data).  Gate b PASS in both programs (CODE.1 331 equivalent, 41
  allowed; CODE.2 671 equivalent, 121 allowed; every allow-list entry differs; allow-list 160 entries), also with
  PERTURB=1, IMPL=c and IMPL=c PERTURB=1; both programs byte-identical to the merge commit after the header changes;
  `make layers` 0 upward calls (IMPL=c too); names-check OK; tests modular 203 ok, PERTURB=1 203 ok, IMPL=c 203 ok,
  IMPL=c PERTURB=1 203 ok, reference 177 ok (26 modular-only skipped), `make test-slow` 4 ok (modular and
  reference); `make cref` 79 / 79; coverage gate OK (162 changed).
- *Gates* (branch refactor-s313, before the merge).  Gate b PASS in both programs (CODE.1 332 equivalent, 40 allowed to differ; CODE.2 684 equivalent, 108
  allowed; allow-list 147 entries, +26; FUN_000271d0 reported as not needed, see Tools), also with PERTURB=1, IMPL=c and
  IMPL=c PERTURB=1; `make layers` 0 upward calls (IMPL=c too); names-check OK; tests: modular 185 ok, PERTURB=1 185
  ok, IMPL=c 185 ok, IMPL=c PERTURB=1 185 ok, reference 168 ok (17 modular-only skipped), `make test-slow` 4 ok on
  both, `make cref` 79 / 79, coverage gate OK (149 changed).  Original defects: none new.

**Status: 3.14 (branch `refactor-s314`): the game does not call the platform.**  No function of the game layer
(layers.py's classification with reclass.csv) calls a function of the platform layer, and no file under src/game
includes a platform header: `layers.py --exit-checks` reports 0 / 0 / 0 in both programs and is a gate of `make
layers` from this step (before: 207 call sites in 69 functions of CODE.2 and 59 in 17 of CODE.1, 137 / 35 distinct
caller -> callee pairs; 41 includes in 39 files).  No game function body changed: every one of the 86 callers
compiles to the bytes it had, only its call targets moved to pass-throughs, which gate b verifies and maps.
- *Means chosen, per family* (the work list of 3.13).  (a) An existing service with the same behaviour: only the raw
  tick - `clock_ticks` (engclock.c) is `jmp pf_ticks` (CODE.1's engclock object is now compiled `-3s -ox -s`; with
  `-of+` it had a stack frame); `sys_wait_ticks`, `gfx_page_copy_region`, `gfx_hline` / `gfx_vline`, the engine's
  image drawers and `res_load` take other arguments, clip or wait differently: using them changes the callers, which
  is phase 4 work (below).  (b) Pass-throughs where no service existed, one file per area, `@modular CODE1 CODE2`,
  compiled `-3s -ox -s`: `src/res/filesvc.c` (res: `res_file_open_read`, `_open_rw`, `_create`, `_delete`, `_close`,
  `_read`, `_write`, `_seek`, `_seek_entry`, `_size`, `res_dir_make`) and `src/res/slotsvc.c` (CODE.2: the save-slot
  directory calls `res_dir_change`, `res_find_open`, `res_find_more`, `res_file_delete_fcb`; the search record
  `struct res_find`, include/res_svc.h, has the layout of `struct pf_find`), `src/engine/input/inputsvc.c`
  (`eng_key_peek`, `eng_key_get`) and `mousesvc.c` (CODE.2: `eng_mouse_read_status`, `eng_mouse_get_motion`),
  `src/engine/gfx/gfxsvc.c` (`gfx_fill_rect`, `gfx_blit`, `gfx_copy_page`, `gfx_copy_rect`,
  `gfx_draw_line`, `gfx_sprite_mirror`, `gfx_sprite_remap`), `src/engine/core/syssvc.c` (`eng_mem_alloc`,
  `eng_mem_free`, `clock_boot_ticks`, `eng_printer_ready`); 16 functions in CODE.1, 30 in CODE.2.  The functions over
  the platform's services object (services.c, itself made in phase 3) have objects of their own: the runner links a
  phase-3 object into a unit test whose game objects import from it, and with them in filesvc / inputsvc every test of
  a caller of the file or key functions linked services.c and its imports as data stubs - items3 then printed
  `world=1` instead of 0 on 9 lines of the magnifying-glass cases (ui_magnifier_run), a dependence of that test on the
  set of its data stubs that PERTURB does not vary (not investigated further; with the split it is ok again).  (c) No
  reclassification: the two candidates (`res_init_read_entry` of CODE.1, an INIT table reader in chargen.c, and
  `gfx_wipe_random_rows`, a screen wipe in combat.c) call the services like the rest; they are listed for the move of
  phase 4.
- *Why pass-throughs and how they stay lossless.*  A forwarding C function under the build's -3s convention compiles
  to `jmp P` (no arguments) or to k times `push dword [esp+4k]`, `call P`, `add esp,4k`, `ret` (checked with both
  compilers; with `-of+` (CODE.1's usual flags) a frame is added, so the new objects take `-3s -ox -s`).  A `#pragma
  aux` alias would keep the call's relocation on P (the layer graph would still see game -> platform), and an
  assembler thunk per interface would not build on the host (tools/port).  To make the forward exact the files
  declare every function as the stack sees it - each argument a dword, so that a char or short parameter is not
  extended again - and include no header; the callers keep the types they gave the platform function (c1svc.h /
  c2svc.h declare the pass-throughs of the c<n>pf.h functions with c<n>pf.h's types, the others are declared in the
  game files as the platform functions were, `#pragma aux` modify lines included: gfx_sprite_remap).  No variadic or
  struct-by-value callee is among them.  Gate b (phase3-rules section 4, "the call map", lediff.py `--callmap`):
  link/modular/callmap.txt lists the 18 / 32 pairs (with `clock_ticks` / `clock_ticks_set`); each is verified from the
  linked code first (`call map: VERIFIED 18 / 32`; a pass-through with two arguments swapped, tried once, gave
  `BROKEN` and failed the gate), then a direct call or jump to E counts as one to P.  names verify reads E as P and the
  include of c<n>svc.h / res_svc.h as the include of c<n>pf.h / pf_file.h.  The game sources changed only by a token
  rename of the callees (and of `struct pf_find`) and the include lines; every changed object was compiled before and
  after (the real compilers under emulation, then the build) with byte-identical functions; the headers commit linked
  both programs to the SHA-1 of the commit before it.
- *Allow-list.*  No line added; 13 lines of step 3.3 removed (149 lines): the CODE.1 `chargen_edit_name` and the
  shared / CODE.2 `sys_frame_mark`, `sys_wait_ticks`, `cine_play_frames`, `clock_tick_hook`, `dialogue_run_timers`,
  `front_intro_and_title`, `front_play_title_animation`, `hud_msg_expire`, `hud_msg_post`, `inventory_loop`,
  `member_scribe_scroll`, `party_poison_disease_tick` - their only change was `pf_ticks` -> `clock_ticks`, which the
  verified map makes equivalent (gate b reported them as not needed).
- *Headers.*  The 39 game files include c2svc.h / c1svc.h instead of c2pf.h / c1pf.h, save.c res_svc.h instead of
  pf_file.h, movepanel.c c2svc.h instead of pf_input.h (eng_mouse_get_motion).  16 of the include lines lie in
  fragments: 15 in modules names verify does not compare (state struct, allow-listed symbols), one (credits.c, m1ea90)
  in a compared module - compared through the header substitution above.  c1pf.h / c2pf.h themselves are unchanged
  (the engine, res, platform and app files keep including them).
- *Tests.*  New, modular-only: `svc` (twin, synthetic properties: each pass-through reaches its platform function
  once with all 32 bits of every argument word - bytes 0x81 0x82 0x83 0x8n, so a narrowing would show - and returns
  its result; `struct res_find` against `struct pf_find`).  The game functions are certified by gate b (equivalent,
  no allow-list line) and by the tests that ran them before, green in all configurations after each family: the
  save / level round trips (save1-3, svgame1/3/4, levels1-2, lev1, fmt1-2, world1), options (opts1, ui1, spbk1),
  automap (amap1-4, prn1-2), chargen (chars1-3, chgen1-6, chfin, sted1-2), front end (front1, fmw), cinematics
  (cine1), dialogue (dlg1-2) and the rest of the suite.
- *The check one level down* (reported only: `layers.py --exit-checks --report --engine`, printed by `make layers`):
  "the engine reaches the machine only through the pf_ interface of 3.1" - engine files including a DOS header: 32
  includes in 16 files (i86.h / dos.h / conio.h in sys.c, sys_data.c, msgbox.c, cursor.c, draw.c, picture.c, text.c,
  pagestack.c, ... and the C references misc.c, scaleblt.c, floor.c, raycast.c for outp); calls of DOS services of the
  C library: 1 per program (`sys_init` -> `_harderr`, 3.1 not done); calls of platform functions without a pf_ name:
  CODE.1 50 by 31 functions (21 names), CODE.2 54 by 33 (20 names) - the present wrappers `mouse_*`, `kbd_*`,
  `irq_install` / `irq_restore`, `mem_alloc` / `mem_free`, `vga_*`, `gfx_*_sprite` of the mode-X module (3.1 kept
  their names); calls of pf_ functions: CODE.1 86, CODE.2 104 (with the pass-throughs).
- *Not done.*  The C library calls of the game are not counted as platform calls: `fputc` / `fflush` to `stdprn`
  (CODE.2 automap printing: printer output through the library, with a data reference to its stream table; 4.3
  `pf_printer_put`), `exit` (CODE.1 chargen), and string / memory / formatting functions.  Real services instead of
  1:1 pass-throughs (below, phase 4).  Original defects: none new.
- *Gates* (last commit, game data).  At the start (b0e5704, the merge of 3.10 with the phase 5 probe, not gated
  before): all green as reported for 3.10 - gate b PASS in the four configurations (CODE.1 331 / 41, CODE.2 669 / 123),
  tests 203 ok in each, reference 177, cref 79 / 79, test-slow 4, layers 0, coverage OK (164), names-check OK,
  allow-list 162 lines; `make host-test` 56 BUILD-FAIL (none ok: 3.10's stub views `t_views` and `state.h` are unknown
  to the host build; not changed here).  At the end: the table below; `make layers` also with IMPL=c: 0 upward calls,
  the three exit checks 0.

**Phase 3 exit (at branch `refactor-s314`, the last commit of step 3.14; not tagged).**  The criteria of this section
(Exit / tag `phase3`, above) and the gates of docs/refactor/phase3-rules.md section 4, with game data:

| criterion | check | result |
|---|---|---|
| no upward call | `make layers` (layers.py --check) | 0 upward calls in both programs (also IMPL=c); 13 / 29 calls upward by file only (reclass.csv, they move in phase 4) |
| game includes no platform header | layers.py --exit-checks | 0 includes (before 3.13: 91 in 42 files; before 3.14: 41 in 39) |
| game calls no platform function | layers.py --exit-checks (new in 3.14) | CODE.1 0, CODE.2 0 (before 3.14: 35 / 137 caller -> callee pairs) |
| res calls no draw function | layers.py --exit-checks | 0 in both programs |
| `make test` green with the DOS objects under DOSBox-X | make test (and PERTURB=1, IMPL=c, IMPL=c PERTURB=1) | modular 205 ok, PERTURB=1 205 ok, IMPL=c 205 ok, IMPL=c PERTURB=1 205 ok (with GAMEDIR / GAMEISO) |
| original save games load and re-save identically | save1, save2, save3 (the sample SAVE.DAT read and written again: equal files; 3 and 150 missile records), fmt2 (decoded and encoded byte for byte), svgame1-4 | ok in every configuration |
| every function changed in phase 3 was tested before its change | make coverage-gate (coverage.py --since phase2) | OK (149 changed, 0 errors) |
| gate b | make, make PERTURB=1, make IMPL=c, make IMPL=c PERTURB=1 | PASS in all four (CODE.1 334 equivalent, 38 allowed - IMPL=c 302 / 70; CODE.2 681 equivalent, 111 allowed - IMPL=c 636 / 156; state objects MAPPED, adjacent KEPT 2 / 8 pairs, call map VERIFIED 18 / 32; allow-list 149 lines, every entry differs) |
| reference | make test CONFIG=reference | 177 ok (28 modular-only skipped) |
| C references | make cref | 79 / 79 |
| hardware-timed tests | make test-slow | 4 ok |
| names | make names-check | OK (fragments, names check 0 errors, names verify 0 differ) |
| host build of the unit tests (phase 5 probe, not a gate) | make host-test | 56 BUILD-FAIL, as at the start of 3.14 (53 `undefined: t_views`, the stub-region views of 3.10; 3 `state.h` not found): the probe predates 3.10 |

Deferred to phase 4 (gathered from the Status paragraphs 3.1 - 3.14; the reasons are there):
- *Platform interface (3.1, 3.14).*  The pass-throughs of 3.14 become real services: a res reader / writer per file
  kind (options, automap, CHARS, INIT, the item types of chargen) and the save / level files wholly behind the codecs
  of 3.5 (save_write / save_read, level_enter / level_save_work, party_load_chars, chargen_write_chars still open,
  create, close and delete the files); a save-slot directory service (save_copy_dir, save_quick_*, save_screen_*,
  save_list_slots, save_delete_dir_files; 4.3 pf_dir_*); dialogue_load_script through res_load / res_get; key reads and
  peeks as engine input events (4.4 eng_next_event; the integration fakes still return script keys from pf_key_peek,
  3.2b); the drawing calls through engine primitives that clip (gfx_page_copy_region, gfx_hline / gfx_vline, the image
  drawers); the allocator as an engine / core interface (or buffers in the state structs); printer output
  (`fputc` / `fflush` to stdprn, through the C library) behind pf_printer_put.  The present platform wrappers get pf_
  names (irq_*, kbd_*, mouse_*, mem_*, vga_*, the mode-X gfx_*_sprite) and lose the STANDIN parameter types that make
  the twins differ; the DOS headers of the engine files (32 includes in 16) and the remaining direct services:
  `_harderr` in both sys_init, CODE.2 main's getenv, rng_seed_from_ticks (BIOS tick), view_render_frame (video page
  address); thirdparty/ail/lx.c keeps its own file calls.
- *Moves (3.6, 3.11 - 3.14).*  The functions of docs/refactor/reclass.csv (34 lines) move to the directory of their
  layer; `view_render_frame` ("step and render") is renamed and moved to game/world, the sites that need render
  without step are switched; candidates found in 3.14: `res_init_read_entry` (CODE.1, chargen.c: an INIT reader, res)
  and `gfx_wipe_random_rows` (combat.c: a screen wipe, engine).
- *State (3.10).*  CODE.1's state struct; `struct view_state` (its tables are in the m2c0c0 block for the reads across
  B200 - B204, its scalars cannot be members); the m307e8 tables; the CODE.2 scalars; the engine -> game data
  references (layers.py --data: level header, view / ray scalars, party position, type tables, fixtures, missiles,
  g_shade_table, g_text_buf, g_ui_screen, the base ids) through a scene description or engine-owned view state.
- *UI out of rules (3.11).*  rest_party, spell_turn_undead, spell_ray_fan, spell_flame_strike, spell_death_spell,
  party_attack, combat_monster_attack, combat_damage_monster, the other item uses of item_use_hand, script_step and the
  dialogue opcodes, level_enter, story_event_dispatch and the screens (frontend, inventory, automap, menus).
- *Formats and resources (3.5, 3.8).*  The game data tables of m26810 (NPCS.DAT, OBJECTS.DAT, INIT) as typed
  records (the game reads them through byte offsets); the 10-byte cell object record, trigger scripts, automap cells and
  notes as fields; the text functions take a font pointer instead of a font number.
- *Layout and build (3.3, 3.4, 3.9).*  The dead `lib rand` object of the data spine; the clock functions under one
  prefix (names pass); C references for the routines of 4.7 that have none (79 have one: make cref) and the obstacle
  of 3.9c (view_draw_walls' never-written stack slot, B154); the host build (make host-test: every test BUILD-FAIL on
  `t_views`, the stub-region views of 3.10, since the merge of 3.10 with the probe; phase 5).

### 6.5 Phase 4 - stand-ins out, natural C (gate c', with d' as the net)

Entry: `phase3`. Per function: remove the `STANDIN` constructs, give each record one type, replace byte-offset
views by members, pointer / int casts by typed pointers or handles, per-function record types by the shared ones.
Before a function is rewritten its unit tests are reviewed against the function's branches (every `if` and `case`
of the original has a case that takes it; the review is recorded in the test's header). This is the phase where
the gate "tested before changed" does the most work.

| class (README, "Stand-ins") | count | treatment |
|---|---|---|
| expression forms and temporaries | 389 | rewrite naturally; unit tests of the function |
| views (cast macros on symbol names) | 168 (+ the 520 name macros of section 3.11) | member access; unit tests |
| dead reads | 12 | delete; unit tests |
| `farproc.h`, `xib.asm`, fitted `_BSS` names and blocks, `db` / `org` lines in assembler | - | delete; whole suite |
| 411 multi-type symbols | 411 | one declaration in the area header; unit tests of each using function |

Exit / tag `phase4`: no `STANDIN` mark; no cast view; compiles without warnings at the compiler's highest level
under the original compiler and Open Watcom 2; `make test` green; coverage report: no untested function among those
changed. Size: the 47 files with marks; in practice every function of the 16 game modules is read once more.
Risk: per function small, total volume large; a stand-in that hides a real behaviour (a `volatile` that stood for a
hardware read order) in a device-level class 4 function - there the test reads the result back from the emulated device, which shows
the effect but not always the order; those functions are listed and reviewed by hand. Parallel: fully, by function.

After this tag the exact build is no longer needed: no new golden is taken from original code.

**Status: 4.0 (branch `refactor-p40`; the procedure is `docs/refactor/phase4-rules.md`, the partition
`docs/refactor/phase4-lanes.md`).**  Rules, tools, the lane partition and a pilot.
- *What replaces gate b.*  The modular build of tag `phase3` is a second reference (`make phase3ref`,
  tools/refactor/phase3ref.py; build/ref3/src, its build/ref a link to ours): gate **b4** (part of `make` in the
  default configuration) is gate b with that build as A and the phase 4 lists `link/modular/phase4/<lane>.txt` (one
  file per lane, allow.txt's line format, STEP 4.0 / 4.<lane>) as the allow-list; gate b against the reference keeps
  running with allow.txt plus those lists.  At the start b4 guarded CODE.1 466 and CODE.2 991 functions (the phase 2
  reference sees 334 / 681 of them unchanged: b4 also guards the 149 functions changed and the ones made in phase
  3).  Goldens of functions made in phase 3 come from that build (`make test|goldens CONFIG=phase3 T=...`: the
  working tree's tests run by the export's own runner).
- *Tested and reviewed before changed.*  `make mutate-branches F= T=` (testrun.py --mutate-branches): one mutant per
  conditional jump of F, its condition inverted in the OMF object (capstone decodes the function's bytes); each must
  be killed.  The branch review block in the test's own file (rules section 3) names a case of the expected file for
  every `if` / `case` / loop / `?:` of F's text at tag phase3; `make phase4-check` (= coverage.py --since phase3,
  tools/refactor/phase4check.py) checks counts, case ids, the mutation record and survivors, that a test passed on
  the reference (or the phase 3 build) with its current files, and from git that the block was committed before the
  list entry while F still had its phase 3 text.
- *Inventory and status.*  `make phase4-work` writes docs/refactor/phase4-work.csv (prog, file, layer, function,
  class, count, tests, review, lane; 2880 rows), merging standins.py's classes with the port-probe blockers
  (multitype, name-view, cross-object, incomplete-array, packing, open-flags, inline-pragma, absolute-address,
  ptr-int, libc-decl, dos-construct); `make phase4-status` the remaining marks per class and layer, the lists, b4
  counts, host tests and syntax passes.  Counted at the start: 760 STANDIN marks (911 lines with the word), 455
  multi-type symbols in 2323 declaration items (decls.py's rule on today's sources; docs/refactor/multitype.csv,
  regenerated by lane 4.X0, lists the same 455 symbols and 2323 items), 260 + 535 views, 70 cross-object accesses, 197 pointer / int casts, 86 structs that depend on -zp1.
- *Warnings gate.*  `make warn` (tools/refactor/warn.py): every C file compiled once more with its program's original
  compiler at -wx -zs under DOSBox-X and with OW2 / gcc -m32 through tools/port/probe.py (new option --csv);
  docs/refactor/warn-baseline.csv (596 units: wcc 196 units, 240 warnings; OW2 89 errors in 43 units; gcc32-rec 85
  errors, 166 warnings); a file may not get worse; WRITE=1 only lowers the baseline (integration branch).  gates.py
  runs `phase4-check`, `warn` and `host-test` after the phase 3 gates.
- *Lanes.*  41 lanes in seven waves (types first, then 21 concurrent stand-in lanes by module, moves, services,
  state, rule / UI splits, renames and the layout stand-ins, the exit check); docs/refactor/phase4-lanes.csv assigns
  every row of the work list to a lane.
- *Pilot.*  CODE.1 `src/game/chargen/equipment.c` (2 functions: views of the class slots, a register-tie
  initialiser, a duplicated record type; chosen: small, three classes, one original defect on an uninitialised
  value, a thorough unit test chgen1) and CODE.2 `src/game/combat/missile.c` (3 of its 5 functions: a dead read, a
  reused temporary, high-word views, a copy chain, member views through a byte offset; certified only by spl2, a
  heavy seeded class 3 test - the hard case).  Shared record type: `struct start_equipment` (equipment.c,
  equipment_data.c) -> c1chgen.h.  Multi-type symbol: `g_missile_dice` (declared `unsigned char []` in three files,
  defined `unsigned char [36]`, viewed as `struct missile_dice` through a macro in three) -> `struct missile_dice
  g_missile_dice[MISSILE_TYPES]` in c2combat.h, all users switched.  Results: 5 functions on the 4.0
  list (the data object stayed equivalent); branch reviews 23 / 6 / 6 / 29 / 26 conditional jumps, all killed; 4 cases added (chgen1 triple.*); code
  444 -> 228, 276 -> 220, 176 -> 184, 892 -> 888, 760 -> 744 bytes; behaviour risk seen: none on the tests' inputs;
  two pins of original defects on uninitialised values (B220, B221: kept unassigned, not probed).  Time: about 40
  minutes of work per module plus the mutation runs (2.6 s per jump with chgen1, 21 - 38 s per jump with spl2: 25
  minutes for missile.c's three functions).  Problems found in the rules and fixed: a `key=value` first token is
  the case id; editing a test while its mutation run goes on stales the record (the record is now keyed without the
  review blocks, and the rules say: do not edit the test during the run); slow tests in gates-quick can DIFF under
  load (irqhw; ok alone).
- *Not done here.*  The lanes themselves; the map cell record (7 files with local bit-field structs) was sized for
  4.T4 instead of piloted; `make mutate-branches` runs the mutants of one function in one session, one after the
  other (a parallel version would cut the heavy tests' cost by J).

**Status: 4.M1 (branch `refactor-4m1`): the moves.**  The functions of docs/refactor/reclass.csv, the two candidates of
the phase 3 exit and the platform data the stand-in lanes handed over lie in files of their own layer; reclass.csv keeps
two assembler routines.  36 functions and 6 data objects moved, 1 function rewritten (move_step_vector).
- *Moved, code unchanged* (gate b4 equivalent, so no list entry): 36 function bodies (CODE.1 11, CODE.2 25), the text as
  it was, each in a new file compiled with the options of the file it came from (one order.txt line in its layer group);
  the fragment markers stay in the old file, with a comment naming the new one; the new files hold only `@modular`
  regions, so the test runner links them where a linked object imports them (as the files made in phase 3).  CODE.2
  engine/view/sprites.c -> game/monster/kinds.c (fixture_type_is_clickable, the three mon_type_is_* predicates,
  view_target_at_cursor, mon_nearest_hostile_dist - one file in their order: WCC386 -oe expands fixture_type_is_clickable
  and mon_type_is_hostile in line into the two that follow, so view_target_at_cursor stays behind them instead of going
  to game/ui/target.c); game/script/dialogue.c -> engine/gfx/textwrap.c (gfx_draw_text_wrapped), engine/audio/voice.c
  (snd_play_voice); game/world/interact.c -> engine/view/sprbox.c (view_sprite_screen_box), engine/input/clickq.c
  (ui_click_push); app/code2/main.c -> engine/gfx/clear.c (gfx_clear_both_pages); game/combat/combat.c ->
  engine/gfx/wipe.c (gfx_wipe_random_rows); engine/view/frame.c -> game/world/frame.c (view_render_frame, still under the
  original's name: its own name and the render-without-step sites are left to the renames, 4.R1); res/gamedata.c ->
  game/party/newparty.c (party_clear_start_spells, party_init_new, party_load_chars; their table
  g_newparty_mage_clear_spells stays in gamedata.c's data, and res_load_game_data, behind them, kept its code).  CODE.1
  game/chargen/chargen.c -> res/initread.c (res_init_read_entry); app/code1/exit_hook.c -> engine/core/exit_hook.c (the
  whole module m1ede0: the file renamed, its fragment list follows).  Both programs: engine/core/sys.c and
  engine/input/mouse.c -> platform/dos/mousedrv.c (mouse_present, mouse_is_swift, mouse_button_count,
  mouse_event_callback with CODE.2's `#pragma aux`) and platform/dos/criterr.c (sys_critical_error_handler, `__far`,
  installed by sys_init with _harderr); platform/dos/mouse.c -> engine/core/wait.c (mouse_wait_release,
  mouse_wait_click_or_key); res/sprite.c -> engine/gfx/grab.c (gfx_grab_sprite, gfx_grab_sprite_into).  Two code-neutral
  edits for the warnings gate, which counts a new file from 0: the handler's unused parameters are cast to void, and
  CODE.1 gfx_grab_sprite returns `void *` as c1gfx.h declares it (one multi-type declaration less).  names/*.csv: the
  `area` of the moved functions.
- *Data moved*: the register blocks of the platform's int 386x calls (src/platform/dos/services.c) - CODE.1
  g_mouse_sregs, g_mouse_regs_in, g_mouse_regs_out (from the fitted BSS block of engine/gfx/cursor_data.c) and CODE.2
  g_dos_sregs, g_dos_regs_in, g_dos_regs_out (zero-initialised, engine/input/mouse_data.c) - to
  src/platform/dos/regs_data.c, a data object of its own behind the one they came from.  Gate b4 compares by symbol:
  equivalent; the data layout moves (CODE.1 9 BSS objects of m150c0, CODE.2 10 data objects of m29c80).  Every test
  green in the modular, PERTURB=1, IMPL=c and IMPL=c PERTURB=1 configurations; no golden changed.
- *Rewritten* (list link/modular/phase4/4.M1.txt): CODE.2 move_step_vector - the 16.16 distance as `int` instead of a
  union by value (every caller already passed an int), the cap below one cell as one range test; view2 (review
  committed first, 8 of 8 conditional jumps killed); 440 -> 428 bytes.  party_move_dir lost its cast of the function to
  its own type (code unchanged).
- *Left in reclass.csv*, with the reason in its note: CODE.2 pf_video_set_plane_mask (raycast.asm: step 3.7's helper
  L_cast_mark_cell lies behind it in a42620 and view_cast and the hit routines call it by relative calls without a
  fixup, so taking the routine out moves the helper and changes three functions) and view_draw_scaled_sprite (ail.asm:
  its helpers L_000469d8 / L_00046b14 lie in math_abs's extent and it reads a45680's _DATA, so a move changes math_abs and
  the AIL module's data layout).  Both go with their C references becoming the implementation, or with 4.A1.
  `make layers`: 0 upward calls, 2 upward by file only (those two; before the lane 13 in CODE.1 and 29 in CODE.2).
- *Tests.*  The unit tests whose drivers call a moved function link it by name (link=NAME resolves to the defining file
  in the reference, the phase 3 build and the working tree alike): mlib2, dlg1, ldr1, strm, text1, inter2, and strips1 /
  scale1 for app_exit_hook (they named the old path).  onmse2 gets a logged fake of view_target_at_cursor (pointer.c's
  other hook, never reached there): without it the test links kinds.c and with it the game state block, and the host
  build of a modular-only test with state objects then names the Watcom objects' static symbols (LPUBDEF / LEXTDEF) in
  its stub-region view, which gcc cannot link (tools/port/hosttest.py; reported, not changed).  A name link does not
  work for an assembler routine that has a C reference of the same name (testrun.py's index takes the .c file first, and
  the cref object is linked only with IMPL=c).  Expected files: unchanged.
- *Test artefact of tgt1 / som1* (lane 4.X2: the drivers wrote the buttons word through `(&g_mouse_col)[1]`, fixed with
  `span=g_mouse:g_mouse_buttons`): not registered as an original defect - the original reads its mouse record within
  the record (struct mouse_state at g_mouse: B400, no wrong behaviour while the objects lie together); the write past
  g_mouse_col was the drivers' own.  Original defects: none new.
- *Not done*: the integration-test mutation evidence for the two `main` functions (no review block names them yet);
  docs/refactor/layout.csv (the phase 2 layout record) still names the old files.  For 4.H: the declarations of the moved
  functions stay where they were (mouse_wait_* in c1pf.h / c2pf.h, CODE.1 res_init_read_entry in c1chgen.h).

**Status: 4.V3 (branch `refactor-4v3`): drawing, allocator and printer services.**  The engine view no longer knows the
video address, the game no longer names the DOS printer device, two straight lines go through the engine's line
primitives, and the pointers the gfx interfaces carried in `int` are typed where that is type only.
- *Services made* (phase 4, no original; test `vsvc`, modular-only, properties, expected file from the modular build):
  `pf_video_page_base(page)` (src/platform/dos/vpage.c, include/pf_video.h: mode X, 0xa0000 + page * 0x8000), called by
  view_render_scene instead of computing the address; `pf_printer_stream()` (src/platform/dos/printer.c,
  include/pf_sys.h: the C library's stdprn) and the engine's `eng_printer_stream()` (src/engine/core/syssvc.c,
  include/eng_prn.h with eng_printer_ready), on which automap_click prints.  The printer stays a C stream rather than
  4.3's `pf_printer_put`: automap_print / automap_print_note_list write the printout and the text file with the same
  stdio calls, and their test amap4 (reference) calls them with a stream; a put-a-byte interface changes their
  signature, which a driver run on the reference cannot follow (no configuration macro tells the phase 4 build from
  tag phase3's).  What the game lost is the DOS device (`stdprn` is a Watcom / DOS name, not standard C).
- *Changed* (link/modular/phase4/4.V3.txt; all four were on earlier lanes' lists): CODE.2 view_render_scene (vscene),
  credits_draw_lines (underline through gfx_vline, cred1), automap_click (amap4); CODE.1 chargen_flip_cards (card line
  through gfx_hline, chgen4).  The test commit came first: fakes at the new boundary that the old code never calls
  (vscene's pf_video_page_base answers the mode X address without a log entry; cred1 / f_chgen's gfx_vline / gfx_hline
  log the platform line they draw; amap4's pf_printer_stream returns stdprn), a 4.V3 line in each review block, the
  mutation runs again: 11 / 11, 4 / 4, 55 / 55, 27 / 27 killed.  Expected files unchanged.
- *Type only* (gate b4 equivalent, no list entry): both programs gfx_draw_image_mono, gfx_draw_image_mono_clipped,
  gfx_draw_image_remap, gfx_set_palette_range (pointers), g_text_colour (`unsigned char *`, same four zero bytes);
  CODE.2 gfx_draw_picture_clip, gfx_draw_res_strips (two STANDIN cast macros and one res_get macro deleted); CODE.1
  gfx_draw_picture, gfx_draw_sprite_scaled_x; ui_magnifier_save_rect / ui_magnifier_run (the lens picture as void *).
- *Left, with the reason.*  The other gfxsvc.c forwards (gfx_fill_rect, gfx_copy_page, gfx_copy_rect, gfx_blit,
  gfx_sprite_mirror, gfx_sprite_remap, and gfx_draw_line for the automap's free line): the engine has no primitive of
  the same behaviour - gfx_page_copy_region / gfx_page_show_back carry the cursor along, the image drawers test for a
  null image and call the idle hook, nothing in the engine fills - so the forwards are the engine's interface for
  these; using the cursor-aware or idle-calling ones would change behaviour where the tests do not look.  CODE.1
  gfx_draw_line has no caller left; it stays because svc's expected file checks it.  The allocator: eng_mem_alloc /
  eng_mem_free stay forwards to the checked heap - res allocates through the same heap and the reclaim hook is res's
  (step 3.8), so the heap cannot move up into the engine, which res may not call; the platform's mem_alloc / mem_free
  get pf_ names with 4.R1.  The engine's own callers of the forwards (gfx_wipe_random_rows: gfx_copy_rect,
  eng_mem_alloc / free) are unchanged: gate b4 does not use the call map, so switching them is a reviewed change behind
  comb2, not done.  For 4.A1: CODE.1 gfx_draw_image (int image; chargen passes g_card_sprites / g_card_sprite_name, ints
  of the data layout, also cast at gfx_draw_image_remap's three calls), CODE.1 g_draw_page (`unsigned char [4]`).  For
  4.G4: g_ray_column_base (int; the C reference raycast.c treats it as an address register in u32 arithmetic beside
  the assembler, so a pointer type is a rewrite of the reference, not a retype).
- *Gates* at the last commit: see the lane report (make gates J=4).  Original defects: none new (B780-B799 unused).

**Status: 4.V1 (branch `refactor-4v1`): file services.**  The game reads and writes its files through res readers /
writers per file kind and the codecs of step 3.5; the save slots are directories of a res service.
- *Interfaces* (include/resfiles.h; save_fmt.h, lev_fmt.h for the codecs' files).  CODE.2 src/res/gamefile.c:
  res_options_read / res_options_write (GAME.OPT; options_load / options_save), res_automap_create / res_automap_close
  (AUTOnnn.MAP; automap_save_file), res_script_load (a dialogue script of a resource group; dialogue_load_script).
  src/res/fmtfile.c (both programs; a file of its own so that fmt1 / fmt2 link the codecs alone): save_fmt_create /
  save_fmt_open / save_fmt_close / save_fmt_read_name (save_write, save_read, save_list_slots), level_fmt_create /
  level_fmt_open / level_fmt_close / level_fmt_write (level_save_work, level_enter, level_write_checked),
  level_fmt_get_work_fixtures / level_fmt_get_work_automap (automap_load_level: the work file's layout is no longer
  known to the automap), chars_fmt_save (CODE.1 chargen_write_chars) / chars_fmt_load (party_load_chars).  The save-slot
  directory service, src/res/slotdir.c (4.3 pf_dir_*): res_dir_delete_files (the FCB request built in the caller's
  buffer g_fcb_wildcard, which svgame3 reads), res_slot_check, res_slot_clear, res_slot_prepare (make + clear) with the
  results RES_SLOT_OK / _MISSING / _NO_WAY_BACK, res_slot_copy (the copy, its paths now its own locals: g_copy_dir_mask
  / g_copy_src_path / g_copy_dst_path are no longer written) - used by save_delete_dir_files, save_copy_dir,
  save_quick_save / _load, save_screen_save / _load, which keep the decisions and the messages.  CODE.1
  src/res/initread.c: res_init_open / res_init_close, res_text_open / res_text_close / res_text_load (T's offset table
  and xor; chargen_text_load), res_item_types_load (OBJECTS.DAT; chargen_load_item_types).  Every function makes the
  platform calls the game made, in its order, so no expected line changed; res calls the platform directly (pf_*,
  mem_alloc where the game called the pass-through eng_mem_alloc).
- *Functions changed* (list link/modular/phase4/4.V1.txt): CODE.2 18 (save_read and automap_load_level were on the lists
  of 4.S12 / 4.S8 already, their reviews reused), CODE.1 5 (chargen_write_chars with the review of 4.S14).  Reviews: one
  block each, mutation on the reference: all conditional jumps killed except the library expansions of strcat "\\" in
  save_write / save_copy_dir (equivalent, named) and save_quick_load's if#1, whose mutant runs the FCB delete outside the
  run directory and deletes the harness's DOSBox-X configuration (killed, but tools/dos.py then aborts the run, so the
  function has no record: its jumps were run one by one with F=M13A78:A-B).  Cases added: svgame3 reaches the
  directories of save_screen_save / save_screen_load (the outside clicks, the name kept / cancelled, SAVE01 made or a
  file, a failing save, a missing work directory, a failing copy).  b4: CODE.1 435 -> 431, CODE.2 819 -> 803 equivalent.
- *Pass-throughs left*: res_file_write, by automap_print / automap_print_note_list (the text output goes either to the
  printer stream through fputc or to the file; one stream for both belongs with 4.V3's pf_printer_put).  The other
  pass-throughs of filesvc.c / slotsvc.c have no game caller any more; they stay, with their callmap lines, for the
  test svc that tests them (the integrator may delete them with svc's cases).  Handed over and done: CODE.1
  pf_file_exists / pf_find_first / pf_dir_make take const char * (no CODE.1 caller, code unchanged); the declaration of
  res_init_read_entry moved to c1res.h.
- *Original defects*: B740 (automap_load_level: the work file's section offsets and notes length read into an unassigned
  word, pinned in level_fmt_get_work_*), B741 (CODE.1 OBJECTS.DAT closed only for a non-zero count, the twin of B069).
- *Problems of the procedure*: new header names must be 8.3 (the DOS compilers: resfiles.h, not res_files.h); a new
  file's static data fails the names check (no database row), so the slot copy keeps its paths on the stack; see the
  survivor above for a mutation that destroys the harness.
**Status: 4.V2 (branch `refactor-4v2`): input events.**  The key reads and peeks of 17 functions (19 with the twins) are engine input
events; the platform has a key event source; the input queue's interrupt bracket is a platform call pair.
- *Interfaces.*  include/pf_input.h: `struct pf_event { type, code }`, `pf_input_poll(ev, how)` (PF_INPUT_PEEK: the
  poll hook once, the current key reported and left; PF_INPUT_WAIT: the poll hook until there is a key, which is
  taken; type PF_EVENT_KEY when the code is not 0) - backends src/platform/dos/keyev.c (over the DOS key readers
  pf_key_peek / pf_key_get, an object of its own so that the unit tests' logged reader fakes stay as they are) and
  the fake keyboard (src/platform/fake/irq_c1.c / irq_c2.c answer it from the script; src/platform/fake/keyev.c takes
  the DOS keyev.c out of the relinked program; their pf_key_peek / pf_key_get go through it, for the configurations
  of tags phase2 / phase3 and the callers left below); `pf_irq_save` / `pf_irq_restore` (src/platform/dos/intflag.c:
  pushfd / cli ... popfd, until now inline pragmas of queue.c).  include/engevent.h, src/engine/input/events.c:
  `struct eng_event { type, code }`, `eng_next_event(ev, ENG_EVENT_PEEK | ENG_EVENT_WAIT)` (4.4), included by
  c1svc.h / c2svc.h for the game.
- *Changed* (list link/modular/phase4/4.V2.txt, 19 lines, 21 functions; every review committed before its entry, all conditional
  jumps killed except one equivalent mutant): input_drain (both; the bracket through the platform, device line in
  its review), and the key reads / peeks as events in ui_msg_box_wait, front_intro_and_title,
  front_play_title_animation, front_manual_word_check, credits_run, ui_show_picture, story_mirror_flight,
  automap_edit_note, rest_party (CODE.2 game), chargen_wait_choice, chargen_edit_name (CODE.1 game), cine_play_frames,
  game_pause, sys_check_disk_space, game_main_loop (CODE.2 engine / app), sys_wait_ticks, ui_msgbox (both).  The
  calls of the platform's readers stay the same in the same order: no expected line changed.  Pass-throughs:
  eng_key_peek / eng_key_get (inputsvc.c, callmap) stay for the callers left.
- *Left* (they still call eng_key_peek / eng_key_get or pf_key_get, so the fake keyboard still serves those through
  its pf_key_* wrappers): CODE.2 inventory_loop (inv2 never has a message that is still due: `clock_ticks() >
  g_desc_msg_until` is never false), item_read_document (items2: the release wait never sees the button held),
  save_edit_slot_name (svgame1: the width bound of a name is never what stops it), spell_pick_monster (tgt1 never
  waits with the button, spl2 decides the rest only inside a seeded CRC, and no case presses Esc while waiting for the
  press) - each needs cases first; mouse_wait_click_or_key (both; mlib2 runs only the key and the no-mouse paths over
  DOSBox-X's driver, and the function has no caller).  pf_key_pending (is a key waiting) is not an event yet: the
  fakes answer it.
- *Tests.*  main1: 6 cases added (goldens from the reference, lines only added).  Tools: tools/refactor/relink.py
  links no fake for a DOS file that the configuration's tree lacks (keyev.c in the reference and phase 3 builds).  tools/port/host/dosshim.c: host stand-ins of intflag.c's two
  inline helpers (as for the old pragmas).
  Declarations: mouse_wait_release / mouse_wait_click_or_key in c1eng.h / c2eng.h (src/engine/core/wait.c).
- *Original defects*: B760 (the timed message box returns its unassigned key; pinned), B761 (the main loop's
  axis-5 velocity seed is a no-op).
**Status: 4.X3 (branch `refactor-4x3`): tools for the later lanes.**  No source change; tools, test infrastructure and
docs only.
- *Test configuration macro.*  `TEST_PHASE3`: with `CONFIG=phase3` every test-side C file (drivers, link= C files, the
  fakes of integration tests) gets `#define TEST_PHASE3 1` as its first line (testrun.PHASE3_LINE; not a -d option:
  127-character DOS command line, and the tool cache keys the text).  phase4-rules 2b: the macro table and the form of
  a signature change (the old call under `!defined(TEST_MODULAR) || defined(TEST_PHASE3)`, the expected file
  unchanged) - what 4.V3 lacked for a put-a-byte printer interface.
- *A function changed by a second lane* (phase4-rules 2a, phase4check.later_lane_check): the later entry needs a
  `STEP:` line in the block (or a `(STEP)` block) first committed after the earlier entry's commit and before its own,
  on the text the change starts from, and a mutation record (when there is one) of a modular configuration made after
  the earlier change; entries on parallel lines of history or in one commit fail.  210 entries: 0 failing before and
  after (the four 4.V3 entries pass as "reviewed again for 4.V3").
- *Runner fixes.*  hosttest.py: a modular-only test with state objects no longer names the Watcom objects' statics in its
  stub view (onmse2 without its fake: BUILD-FAIL before, ok after).  testrun.py: `link=NAME` of an assembler routine
  with a C reference resolves to the assembler file in every configuration (IMPL=c adds the C reference as for a path
  link; the C file alone, as before, also missed the assembler data it reads).  A script's `#` review block is left
  out of the files key as a C block is.
- *Harness safety* (lane 4.V1's mutant +0x24 of save_quick_load, svgame3: `..` then the FCB wildcard delete in D:\
  removed the DOSBox-X configuration, and dos.py aborted).  The configuration lies in build/dos/, which no drive
  mounts; C: (the compilers) is read-only; in the unit tests' run session each test has D: remounted to a wrapper
  directory that holds only its own directory (D:\NAME as before), the batch on a read-only X:.  What a DOS program
  can write: unit tests - its wrapper build/test/<PROG>[/jobs/<k>]/_W<NAME>/ (its own directory inside); data tests
  the same, the game data on G: read-only; integration runs - its run directory build/test/<PROG>/run/<NAME>/ (a copy
  of the game files), the CD image on E: read-only; the build sessions run only the compilers, D: their work
  directory, C: and CODE.1's E: (9.5 tools) read-only.  The mutant now gets its verdict: 5 of 5 killed.
- *Rules for pass-through switches* (phase4-rules 4): gate b4 unchanged; the rules have no reduced form - full review
  and mutation evidence of the caller, a test that logs the call, a target fake writing the old log line.
- *main.*  Review blocks for CODE.1 main (chars1) and CODE.2 main (world1, which now declares it): one `if` each, 1 of 1
  killed (reference and modular).
- *layout.csv* is the phase 2 record; no tool reads it (README, 6.3, relayout.py say so).  *phase4-status* runs the
  probe when its data is absent or stale (PROBE=0: never, and the total line says what is then not counted): the totals
  were 639 without diags.txt and 665 with it on the same tree; now 665.
- *Gates* at the last commit: see the lane report (make gates J=4).

**Status: 4.V4 (branch `refactor-4v4`): the service leftovers of wave D.**  The last key reads of the game are engine
events; the game's plain drawing goes through engine primitives with a contract of their own instead of the gfxsvc.c
pass-throughs; the file pass-throughs without callers stay (golden policy).
- *Input.*  inventory_loop, item_read_document, save_edit_slot_name, spell_pick_monster (CODE.2) and
  mouse_wait_click_or_key (both programs, engine/core/wait.c) read and peek through eng_next_event.  Cases first: inv2
  loop_due.0 (a description message not yet due), items2 read_document_held / read_document_late (the button held
  after the press; the key at the third peek - it kills the key operand of the press wait, which survived), svgame1
  edit_wide.0 (the width bound stops a name), tgt1 esc.0 .. esc.2 (the button held when the wait starts, Esc in either
  wait), and the new twin test mwait: the mouse module's status read answered by a protected-mode int 33h handler of
  the driver (DOS/4GW passes the software interrupt to it), so the release, the press and the click are seen on the
  reference.  items2 / tgt1 keep the data stub region (through its view) around the added cases, so their stubcrc line
  stays the earlier cases' state.  No game or engine function calls eng_key_peek / eng_key_get / pf_key_get /
  pf_key_peek any more: inputsvc.c's two forwards and their callmap lines remain only for svc (for 4.R1, with
  pf_key_pending as an event).
- *Drawing.*  include/engdraw.h, src/engine/gfx/prims.c: gfx_rect_fill, gfx_page_duplicate, gfx_rect_copy, gfx_line,
  gfx_image_mirror (both), gfx_image_blit, gfx_image_remap (CODE.2) - the operation of the platform's mode-X primitive
  named in the header on the draw page or the picture, nothing clipped, no cursor handling, no idle hook, no null test
  (what gfx_page_copy_region / gfx_page_show_back and the image drawers add); test eprims (twin, modular-only,
  properties).  Switched (list 4.V4, reviews committed first, all jumps killed): the 22 CODE.2 callers -
  item_read_with_glass, save_edit_slot_name, dialogue_draw_party_panel, script_run_trigger, spellbook_draw_list,
  spellbook_leave_palette, automap_draw_facing_marker, automap_edit_note, automap_note_mode, credits_run,
  front_manual_word_check, front_recolour_cursor, front_play_title_animation, hud_draw_hand_button,
  hud_draw_party_panels, inventory_draw_portrait_box, inventory_draw_open_container, inventory_draw_paper_doll,
  inventory_swap_hand_slot, options_drag_click_speed / _palette / _distancing - and the engine's
  gfx_wipe_random_rows (also the platform heap instead of eng_mem_alloc / eng_mem_free).  Every switched call is
  reached by its test: a sabotaged prims.c (each primitive's first argument moved) turned all their tests DIFF.  New
  cases: amap2 marker2.*, amap3 notemode2.column, hud2 hand2.* / panels2.mid (hud2's eight-entry loop writes past
  g_hand_glyph_mask, int [2], into g_active_hand, so its cs=9 never had the active hand - a test artefact, noted at
  the new cases).  Left: the CODE.1 callers (chargen_deal_cards, chargen_edit_name, chargen_edit_attributes,
  chargen_step_review, chargen_draw_title_sign, chargen_title_animation: reached by chgen4 / chgen5 / chgen6 / sted1,
  but chargen.c is lane 4.G1's in this wave; three of them have no review block yet), so CODE.1's gfx_fill_rect /
  gfx_copy_page / gfx_copy_rect / gfx_sprite_mirror forwards stay; CODE.2's seven forwards have no caller and stay
  with their callmap lines for svc.
- *Files.*  The pass-throughs of src/res/filesvc.c / slotsvc.c without a caller are not removed: phase4-rules
  section 4 allows no change of an expected file but added lines, and svc's expected files check them; a rule is
  proposed in the lane report.  res_file_write (automap_print / automap_print_note_list) and pf_printer_put wait for
  the tools lane's test-configuration macro.
- *Rule 2a* (arrived with the merge of refactor-int after the change): the 14 switched callers already on earlier lists
  had their `4.V4:` review lines committed before the change, but their mutation runs were on the reference; the
  modular runs were made afterwards on the code the switch starts from (the switch taken out of the working tree for
  the runs) and recorded in their blocks (one survivor, spellbook_draw_list's known equivalent one).
- *Original defects*: none new (B840-B859 unused).
**Status: 4.G2 (branch `refactor-4g2`): struct view_state, partly - a type inside the game state, not an object of its own.**
The view's five tables of the m2c0c0 block are two structs of include/c2state.h, nested in `struct game_state` at the
places their tables had: `struct view_state view` (scale_table = g_view_scale_table, columns = g_view_columns) and
`struct view_tiles tiles` (tile_data = g_tile_data_ptr; floor_hm / floor_dl = g_sintab_table_hm / _dl, now `short [320]`,
as every user reads them).  Users: `g->view.columns[i]`, `g->tiles.floor_dl[k]` (frame.c, decal.c, sprites.c, cast.c,
interact.c, sintab.c and the C references raycast.c, sprscale.c, floor.c - floor.c without its two short views).  The
assembler keeps its `g_name equ g_game+0XXXXh` operands (statemap.txt is unchanged).  Code: gate b4 equivalent for every
function (CODE.2 791 equivalent before and after), so no phase-4 list entry, no review block, no test commit.
- *Tool.*  tools/refactor/statemap.py reads a member `struct TAG name;` of a struct of the header that has no object of
  its own as that struct's members (`name.member`); statemap.txt is the same, c2stchk.h checks the nested members with
  STATE_CHECKM.
- *Adjacency.*  link/modular/adjacent.txt gets the two reads across that the nesting keeps but no line guarded:
  g_view_columns / g_floor_items (B203) and g_sintab_table_dl / g_level_map (B204); the comments at the members of
  struct game_state name B201 - B204.
- *Why not an object of its own (what blocks it).*  (1) Layout: the original reads across the view tables at run time,
  in both directions - monsters -> scale table (B201), column records -> floor items (B203, assembler:
  view_draw_scaled_sprite, observable: vsprite), map -> the tables ahead of it (B204: a fan ray reaches up to `range`
  steps ahead of the map, through floor_dl, floor_hm, the tile pointers into the floor items; observable: spl2; also
  automap_cells' relocations ahead of the map).  The order mon | scale cols | floor | tiles | map is the only one that
  keeps all of them; a contiguous view object cannot sit between both pairs.  The one split that keeps B203 and B204
  is g_view {scale_table, columns} directly ahead of g_game {floor_items, tiles, level_map, party, quest_flags,
  msg_text, monsters} (an adjacent.txt pair across the two objects, as B200), which gives up only B201 - unreachable in
  the program: n_monsters is set only from the level files and the 32 levels of LEVELS.DAT have at most 90 monsters,
  so record n_monsters always lies inside the 100-record table.  (2) Gate b4 compares the phase 3 build's g_game by
  offset (lediff without a state map on either side): removing the two tables from g_game moves every member behind
  them, and 197 functions (C and assembler) refer to those members - all of them would leave the b4 set for an address
  change only.  Gate b against the reference has the state-map rule for this (a relocation into a member is compared as
  the original global); b4 would need the same with tag phase3's statemap.txt for A and the current one for B
  (phase3ref.py b4 / lediff.main).  That is a gate tool change, not made here (the lane briefs forbid editing gate
  tools): an owner's decision.  (3) The test runner orders the state objects of a unit test by name
  (testrun.state_asm, hosttest.py: `sorted`); g_view must lie directly ahead of g_game in the stub region as in the
  program (vsprite), so the order would have to follow statemap.txt.
- *For 4.G3 / 4.G4.*  struct view_state is the home of the view's scalars (g_ray_*, g_view_*, camera), but it cannot grow
  while it is nested: anything added moves floor_items and everything behind it (b4, as above).  With the b4 change, the
  split of (1) is mechanical: struct view_state ahead in c2state.h, `extern struct view_state g_view;` defined in an
  engine file linked directly ahead of game/state.c (or in state.c), the users switched from `g->view.` to
  `g_view.` (12 functions: cast.c spell_lock_door / spell_knock, interact.c interact_wall_hit_far / interact_click,
  sprites.c view_add_light_source, frame.c view_render_scene, decal.c decal_draw_square, sintab.c sintab_load, and the assembler routines of a42620 / a45680, whose
  equ lines statemap.py rewrites; extrn g_view in raycast.asm and ail.asm), the adjacent.txt pair
  g_monsters / g_view_scale_table replaced by a B201 pin, the members of g_game reordered as in (1).  The SINTAB tables
  (tiles) stay ahead of the map in g_game in every layout (B204), so 4.G4's scene description has to hand them to
  the engine (or the engine owns g_game's tiles member by reference).
- *Gates* at the last commit: see the lane report (make gates J=4).  Original defects: none new (B820-B839 unused).

**Status: 4.X4 (branch `refactor-4x4`, tools lane): gate b4's state-map rule, state stubs in map order, goldens
CONFIG=phase3, the do-while count; the g_view split not made.**
- *Gate b4 state-map rule (gate change mirroring gate b; approved by the owner on 2026-11-25).*  phase3ref.py b4 reads
  the state map on both sides (lediff.py `--statemap-a`): A by tag phase3's statemap.txt and names table, B by the
  working tree's.  A relocation into a member compares as its original global (names database, column original) + the
  offset inside it, whatever object holds it, at whatever offset; a member on one side and a global of its own of the
  same original name on the other are the same object.  Everything else differs as in gate b (another member or offset,
  any byte outside a relocated field: instruction, operand size, addressing form such as base + disp8 for an absolute
  disp32); gate b's `tbl[k - 1]` rule (the same distance ahead of the same member) applies unchanged; a member name that
  is also a symbol of its own is an error.  Text: docs/refactor/phase4-rules.md section 8.  Self-test
  tools/refactor/b4rule.py (23 cases, run first by every b4).  Evidence (throw-away experiments, not committed):
  today's tree unchanged (functions CODE1 428 / CODE2 791 equivalent, 38 / 200 allowed; CODE2's uninitialised count
  142 -> 152, g_game now compared member by member); a dummy 16-byte member behind msg_text: old rule 124 functions
  different (+1 allowed), new 0, counts as before; the uses of floor_hm / floor_dl swapped in floor.asm's FUN_00044998:
  different under both; an offset inside a member changed (raycast.asm LAB_00042620 +4, decal_draw_square index + 1):
  different under both; g_piece_count moved into g_game: its users equivalent, nothing else changed.  The g_view split
  of the recipe below (built, not committed): old rule 126 functions different, new 0, gate b PASS with the B203 pair.
- *Stubs.*  testrun.state_objects gives the statemap.txt order (not by name); state_asm puts consecutive objects in one
  segment while they fit in 64 KB, relink.py and hosttest.py take that order, the host stub aligns only the first: a
  second object lies directly behind the one ahead of it.  Today's STATEDAT / STATEn are byte-identical.
- *Goldens.*  `make goldens CONFIG=phase3` without T= writes every modular-only test that can run there (32 written,
  vsvc skipped; the committed files differ in their header line only).
- *phase4check.*  A brace-less `do x; while (c);` is one loop (the while that ends a do is found by skipping the do's
  statement); also a `while` loop directly behind a block now counts.  Required loop lines changed for ui_msgbox
  (CODE1 / CODE2) 5 -> 3, automap_draw_cell_objects 6 -> 5, game_menu 3 -> 4, options_drag_distancing 0 -> 1; every
  block already had enough.
- *Why the g_view split is not made.*  The recipe of "Status: 4.G2" (g_view {scale_table, columns} ahead of g_game
  {floor_items, tiles, level_map, party, quest_flags, msg_text, monsters}) builds, passes gate b and b4 (0 different)
  and keeps vsprite, spl2, sintab ok, but breaks move2 (modular: 328 lines differ): t_move2 probes movers up to 399
  (monster_table[who] in move_fixture_blocks / the door code) and defines 400 monster records, 6600 bytes more than the
  member; in the original those bytes are g_view's tables, after the recipe they lie past g_game (in the unit test the
  init tables TIB / XI and the BSS behind the state segment).  A test that relies on what lies behind the monster table
  in the same way as B201, which the recipe gives up; its expected lines cannot change.  Variant that keeps everything
  (tried, not committed): three objects in the original order, {msg_text, monsters} | g_view | g_game {floor_items,
  tiles, level_map, party, quest_flags}: gate b PASS with all pairs (B201 kept, no pin), b4 0 different, vsprite / move2
  / spl2 / sintab ok; it changes 162 uses of g->monsters / g->msg_text in 17 files and adds a game-state object of its
  own - a design decision for the owner / 4.G3 / 4.G4, not made here.
- *For 4.G3 / 4.G4 / 4.G1.*  Moving members within or between state objects, or a scalar into one, no longer takes a
  function out of the b4 set when its code changes only in the relocation (the users need no list entry); a function
  whose bytes change otherwise still does.  The stub order follows the header.  A new state object must be defined in
  its own file linked at the place its neighbours require (one file per object: WCC386 orders a file's BSS itself).
- *Gates* at the last commit: see the lane report (make gates J=4).  Original defects: none (B860-B869 unused).
**Status: 4.G1 (branch `refactor-4g1`): the CODE.1 state object.**  The globals of character generation are members of
one object, `struct chargen_state g_chargen` (include/c1state.h, `#define cg (&g_chargen)`, defined with its initial
values in src/game/chargen/state.c, object `state1`; link/modular/statemap.txt and include/c1stchk.h by statemap.py), the
mechanism of CODE.2's g_game (3.10).
- *Members* (17, original globals): the party records, the member being made, the current screen, the card table, the
  selected stat line, the hit point bounds, the text file handle and buffer, the item types and their count, the
  portrait / sound bases, the title sprite, the fade tables, the card edge colour and the grey tables.  Scalars are
  members too: chargen.c, equipment.c and statedit.c compile without -oa, so a member costs no register.  The users were
  converted by stateconv.py (no views: the declared types agree); main_data.c's BSS block and data lose the moved objects.
- *Left as they are* (4.A1, the data layout): g_chargen_made / g_chargen_made_1, g_card_sprites / g_card_sprite_name /
  g_member_card_0 / _1, g_chargen_buttons (entry 0 of CON_HP_TABLE), g_text_colour_map / _hi, g_draw_page; engine
  objects named by chargen: g_palette, g_cursor_res_base (cursor.c reads it), g_chargen_msg (cursor_data.c).
- *Code.*  Every function that names a member is on the list link/modular/phase4/4.G1.txt (44 functions; the 17 data
  objects too: gate b4, which has no state map, finds them missing).  Against the build before the change, compared
  through the state map (lediff --statemap), 43 of them are the same bytes with their relocations into g_chargen;
  chargen_step_select_member stores the step increment before the two cooldown stores instead of after them (one
  object for the alias analysis; plain stores, no call between).  Gate b against the reference: equivalent but for the
  lists, as before.
- *Reviews.*  17 new branch review blocks (chgen1 / p_palmap.c, chgen4, chgen5, chgen6, sted2), a 4.G1 line in the 27
  existing blocks, all mutation runs repeated: every conditional jump killed.  Cases added (lines only added): chgen5
  sex.s5.first5, class.x0.race1, class.x1.race0; chgen6 attr.x0.slot0, attr.x1.slot0 (the reference's editor holds the
  editing rules that 3.11 moved to chargen_stat_adjust; five of its jumps survived the old cases); sted2 sted.paths (path
  counters of the seeded adjustments).  The 17 data entries have `none:` blocks in t_chgen6.c, which declares them
  (covers:) and prints or hashes every one per case: phase4check.py checks list entries as functions.
- *Test runner.*  testrun.state_asm gives a member whose original object had a non-zero initial content that content
  (unit-test stubs; the relinked game's replacement object then is initialised data): before, the tests linked
  main_data.c's definitions object and got it from there (chgen4's card CRCs differed with zeroed stubs).  c2state.h's
  members are all zero: their stubs are generated as before.
- *Original defects*: B800 (the fifth fade table lies in g_card_edge_colour; found by chgen6 when the first member order
  had the two apart: the two members stay adjacent, in that order).

**Status: 4.G3 (branch `refactor-4g3`): the BSS of m307e8 is three state objects in the original order - g_world (game),
g_camera (engine), g_world_data (game); the initialised CODE.2 scalars outside it are left to 4.A1.**
- *Done (fifth pass).*  (1) *The blocker of the fourth pass* was the test, not the conversion: the draw-list CRC of
  vcol / vfix / vflr covers (count + 2) entries, at the cap on page 1 44 bytes behind the 800-entry list - g_view_group_dir,
  g_view_group_fixture and 4 bytes behind m3ac80's BSS, i.e. whatever object the unit-test link puts next.  That was
  world_data.c's object (g_snd_base_dialogue, zero) while it was linked into the test, and the first pointer of
  g_view_scene (&g_level_header, an address of the test image: the 0x001b8610 of the fourth pass, misread there as
  g_view_group_fixture[2..3]) once the state object took its place.  The drivers no longer read those 4 bytes (four zero
  bytes in the CRC: the reference's lines; expected files unchanged), their five records rerun.  (2) *g_world_data*
  (src/game/world/world_data.c; `gd->`, 20 members: the level header, the INIT bases, the type counts, the shade table
  pointer, the movement intent): 31 functions differ from the build before - 12 new review blocks (dialogue_say_line,
  save_draw_slot_screen, spell_lock_door, automap_draw_cell, front_animate_title_logo, ui_draw_stone_frame,
  inventory_show_effects, inventory_show_ailments, ui_confirm_dialogue, mouse_click_move, spellpanel_draw,
  interact_click_switch) and 19 `4.G3:` parts (rule 2a).  Cases added first: dlg2 say_line.voice-click / .no-voice /
  .reply-click / .reply-ends (six jumps of the waits survived), inv2 show_effects.held* / show_ailments.held* (the
  story-item rule of the cursor rectangle, expanded into both, survived).  (3) *g_world* (src/game/world/wstate.c, a
  definitions file of its own - the relinked game of the integration tests replaces a state object's defining object,
  which interact_data.c with the module's initialised data cannot be; `gw->`, 14 members: ray_max_depth, the string file
  handle, the unnamed int at 0x72228, the message rectangle, the type table pointers, fixtures, ray_aux_x / _y, missiles,
  the party position): 43 functions differ from the build of (2) - 7 new blocks (gfx_page_show_with_item,
  gfx_page_copy_region_with_item, combat_member_attack_roll, combat_apply_resistance, mon_respawn_random_cell,
  rest_area_enclosed, spell_mark_undead), 2 first entries on blocks of lane 4.S10 (mon_think_type15_static,
  mon_cannot_see_party), 32 `4.G3:` parts; case added: comb place.small (the `absent` test of the respawn survived).
  Five of the 43 are the phase 3 build's code again: main (its 4.G3 line is gone), item_count_in_container (list 4.S6),
  party_wears_body_armour, item_armour_ac_value, item_container_weight (list 4.S1) - b4 reports these lines as not
  needed (integrator); script_dialogue_op (made in phase 4) is on no list.  (4) *Numbers*: list 4.G3.txt 60 functions;
  gate b4 CODE2 equivalent 743 -> 731 -> 727; every mutation run of the lane's functions on record (tests/mutation/),
  survivors only where a block already named them (spellbook_draw_list 1, game_main_loop 1,
  party_armour_class 4, inventory_describe_item 21, combat_apply_resistance 1: B055).  Records of other lanes' functions
  in dlg2 / inv2 (staled by the new cases) rerun on today's code, a mutate-branches line added to the blocks whose
  numbers were those of the code before a later lane's change; comb2's two records were of the tree before 4.U2 and are
  rerun (5 of 5, 3 of 3).  (5) *Test side*: T_STATEDEF4 at the fixtures' own definitions (t_kbdev, t_queue, t_onkey,
  t_irq, t_shade, t_cast, t_story, t_mfix, t_move2), in the commits of the changes (rule 2b); the game headers keep the
  old declarations under `#ifdef TEST_CODE2` for about 45 drivers.  docs/refactor/globals.csv: one row (0x72228).
- *After the merge of lane 4.V6 (refactor-int 044a59f).*  4.V6 rewrote cast.c, strike.c and restrule.c (the rules no
  longer call the presentation); its text is taken and its uses of the members converted again (stateconv, 103 uses).
  Against the build of refactor-int, through the state maps, 65 CODE.2 functions differ: the 59 of list 4.G3.txt that
  the two objects change (automap_draw_cell_objects, its 60th line, is that build's code again: g_world undoes what
  g_world_data did to it), the five that are the phase 3 build's code again and script_dialogue_op - none of 4.V6's
  functions beyond their relocations.  The records that the merge or this lane's test edits staled are rerun
  (inter2, comb, dlg2, story, mfix, move2, queue: 19 runs, numbers as in the blocks); `phase4check.py --strict` has 0
  failing of 459, and `make gates` runs the row strict from here (`make phase4-check STRICT=1`).
- *Left.*  (a) The initialised CODE.2 scalars outside m307e8's BSS (lane 4.A1; not moved): they are initialised data,
  so their object is initialised as g_chargen's, and -oa scalars of the same kind as here.  Game state among them:
  src/app/code2/main_data.c (59 scalars: g_level = -1, g_party_facing, g_time_of_day - saved; g_world_active,
  g_pending_story_event, the clock marks, the options g_opt_*, g_missile_count, the movement speeds g_move_forward /
  _turn / _strafe, g_doors_moving, the message and portrait flags, g_active_hand, g_view_spin; engine and resource
  values in the same file: g_draw_page (isr_shared), the SINTAB parameters and blocks, g_view_fog_limit,
  g_view_overlay_mode, g_palette_set), src/engine/input/mouse_data.c (g_held_item / _flag, saved, among the mouse
  callback's isr-shared scalars), src/game/script/dialogue.c (14: g_dialogue_id, _pc, the bases, the flags),
  src/game/ui/inventory_data.c (7), automap_data.c (13), menu_data.c (3: g_rest_enclosed), spellpanel_data.c (2),
  src/game/party/move_data.c (3: g_party_last_col / _row, g_party_teleported), src/game/combat/combat_data.c (the
  THAC0 / saving throw tables' first elements); g_game_clock (m29c80, written by the timer handler, isr_shared.csv).
  (b) The engine members kept at their original places inside the game's objects (ray_max_depth, ray_aux_x / _y in
  g_world; shade_table in g_world_data): they move with the B200 / fixtures[-1] reads (4.A1), as 4.G4's inventory says.
  (c) t_spl2.c's covers line names a stale spell_mark_undead_visible (t_spl3.c's note); the runner's extent of
  spell_mark_undead in the reference object runs into spell_cast's switch table (two "survivors" that are data).
- *Second pass (history; after the owner authorised the runner change).*  (1) tools/refactor/testrun.py and tools/port/hosttest.py:
  `span_states` - a state object whose members lie contiguous in the reference map at the addresses of the originals
  they stand for, and which a span= range of the test covers, is written into the stub region (the object's label at its
  first member, the members as data stubs with state_asm's content rule) instead of a segment of its own;
  `span_skip_objects` - a phase 3 / 4 object of uninitialised data only that defines an object inside a span is not
  linked automatically, its objects are stubs there.  No-ops on a tree without such objects; with them spl2 and mon1
  differ without the change and pass with it (the evidence: the commit of g_camera).  stateconv.py skips a struct without
  an object of its own.  The 64 KB refusal of state_asm stays (three small objects).  (2) interact_data.c keeps
  0x72220 - 0x755e0 (globals); src/engine/view/camera.c defines `struct view_camera g_camera` (include/c2state.h, 13
  members, 0x755e0 - 0x75614, `cam->view_cos`; raycast.asm / ail.asm equ lines); src/game/world/world_data.c holds the
  tail 0x75614 - 0x75900 (globals, the fitted declaration order); linked one behind the other; adjacent.txt pairs
  g_fixture_types / g_view_param_a and g_ray_aux_offset / g_snd_base_dialogue (B200 across the boundaries).  Code: b4
  equivalent but `main` (4.G3.txt, world1: its 4.X3 review block).  layers.py --data: engine -> game 124 / 42 -> 100 / 30,
  thirdparty -> game 12 / 7 -> 0.  (3) frontend.c's dead `#pragma aux gfx_sprite_remap` removed (after lane 4.V5).
- *Third pass (history: what was measured and prepared; done in the fifth pass above; on the tree after wave F, adf73f5).*  g_world_data
  (the tail with the level header) changes 32 functions - 12 on no list (dialogue_say_line, save_draw_slot_screen,
  spell_lock_door, automap_draw_cell, front_animate_title_logo, ui_draw_stone_frame, inventory_show_effects,
  inventory_show_ailments, ui_confirm_dialogue, mouse_click_move, spellpanel_draw, interact_click_switch), 20 on lists
  (2a: script_step, dialogue_speak_answer, dialogue_draw_party_panel, res_load_game_data, view_render_scene,
  combat_damage_monster, party_attack, missile_play_sound, member_hand_can_attack, member_hand_usable, mon_think,
  spellbook_draw_list, spell_conjure_hand_item, spell_cast, automap_draw_cell_objects, options_drag_palette, game_menu,
  thrown_item_launch, door_play_sound, game_main_loop).  Prepared and checked, not committed (the procedure for the 32 is
  not done): the conversion (worktree build/lane/g_world_data-conv.patch, made by build/lane/mkobj.py g_world_data) and
  its test side (build/lane/g_world_data-tests.patch).  With both, the whole modular suite and the edited tests on the
  reference and the phase 3 build are ok.  What it took: (1) the header declarations that stateconv removes stay for the
  test drivers under `#ifdef TEST_CODE2` (about 45 drivers name g_level_header and the bases through world.h /
  c2world.h; the game code does not see them); (2) T_STATEDEF4 (tests/state.h, committed) at the fixtures' own
  definitions in t_kbdev, t_queue, t_onkey, t_irq (CODE.2 only: CODE.1 keeps the plain definition), t_shade, t_cast,
  t_story, t_mfix, t_move2 - these edits go into the commit of the change (they do not link before it), and story's
  record story_mirror_flight is then stale (rerun).  The level header's party position views (PARTY_X / PARTY_Y,
  `&g_level_header - 0x48`) reach g_party_x across the objects: gate b's rule for addresses ahead of a member holds
  them, the adjacency of the three files keeps them (for 4.A1).  g_world (the head) after it.
- *Fourth pass (history; after 4.G4, 60dfb9c; the cause is in (1) above).*  g_world_data changes 31 functions (view_render_scene no longer); conversion and
  test side re-made (scene_ops.c takes `&gd->level_header` and the bases), whole modular suite ok but vcol, vfix and
  vflr (4.G4's view tests): their CRC of the draw list reads (count + 2) entries, past the 800-entry table for page 1,
  into g_view_group_dir / g_view_group_fixture; with g_world_data a state object, view_collect_fixtures leaves
  g_view_group_fixture[2..3] = 0x8610, 0x001b in the unit test (0 on the reference and before the change), while the
  product code is b4-equivalent: a value the code under test takes from the layout of the unit test, not found in this
  pass; span= over the draw list and its neighbours (to g_party_prev_row) does not change it.  Until it is found the
  conversion is not committed (an expected line would change).  main's mutation record on world1 is now in
  tests/mutation/ (the strict phase4-check failed on it).
- *First pass (the measurements that decided the design; the blocking runner behaviour is fixed above).*
- *Design (the target).*  m307e8's BSS (0x72220 - 0x75900) as three state objects of include/c2state.h in the original
  order, each in a file of its own, linked one directly behind the other: `struct world_state g_world` (game; 0x72220 -
  0x755e0: ray_max_depth, the string file handle, the HUD's saved message rectangle, the type table pointers, fixtures,
  missiles, the party position; src/game/world/wstate.c), `struct view_camera g_camera` (engine view state: view_param_a,
  ray_column_base, the ray position and origin, the facing's cosine and sine, the ray steps, view_scale, ray_aux_offset;
  0x755e0 - 0x75614; src/engine/view/camera.c), `struct world_data g_world_data` (game; 0x75614 - 0x75900: the level
  header, the INIT resource and sound bases, the type counts, the movement intent; src/game/world/wdata.c).  Not
  nested in g_game: (1) g_game is 56480 bytes, with m307e8 more than 64 KB, which a unit test's state stub segment cannot
  hold (testrun.state_asm); (2) the camera is engine state; (3) the original reads across this block, so the order is
  kept whole: B200 (spl2's ray fan reaches 154 records, four past the table: 88 bytes over the party position, the type
  tables, the camera, g_snd_base_dialogue and the first bytes of the level header), amap1's fixtures[-1] (the 22 bytes
  ahead of g_fixtures), and the span= ranges of spl2, mon1, inv1, inv2, amap1.  The few engine members left in g_world /
  g_world_data (ray_max_depth, ray_aux_x / _y, msgline_saved_rect, shade_table) stay at their places for those reads (for
  4.A1 / 4.G4).  Built: gate b PASS (state objects MAPPED, adjacent KEPT, g_fixture_types / g_view_param_a would be a pair
  across objects as B200), names-check OK.
- *What the move changes (b4 through the state map, against the build before the change).*  70 CODE.2 functions, 21 on
  no phase-4 list and 49 on lists of earlier lanes (section 2a).  Two mechanisms, both by construction of natural C:
  a scalar member is no `-oa` memory node (registers of every user that the allocator gave one: res_base_hud 15 users,
  item_types 24, the party position 20, monster_types 14, the sound bases ...), and a member of a member costs `-oe` nodes
  (member_hand_can_attack is no longer expanded into member_hand_usable when only g_level_header is a member; the tables
  alone change 3 listed functions).  Free of changes are only the camera (with it as the only state object b4 lists main
  alone), the shade table, the four type counts, the string file handle, the message rectangle and ray_aux_x / _y.  The
  tail behind the level header alone changes 32 functions (10 on no list), the rest the others.
- *What blocked it in the first pass (test runner, tools; solved in the second pass).*  The unit tests lay out the original data around a span (manifest span=: the
  reference's objects at their map distances in the stub region).  A member of a state object is no stub: its object is a
  segment of its own (state_asm), so the span gets filler where the member was.  A definitions file without fragments
  (camera.c, world_data.c even with plain globals) is linked automatically into every test that imports one of its
  symbols (testrun.phase3_objects), so its objects lie in that object, not in the span either.  Either way spl2 (7 lines:
  effexp / expfx / playfx / dispel CRCs, `rayfan.s0` count 154 -> 0) and mon1 (property failures 9773: its snapshot runs
  from g_world_active to g_snd_base_monster + 4 over the stub region) differ - for g_camera alone, and for the split of
  interact_data.c's BSS into three files with globals only, which builds a byte-identical CODE.2 (and moves layers.py
  --data engine -> game 124 / 42 -> 100 / 30, thirdparty -> game 12 / 7 -> 0).  Needed first (a tools lane): the runner
  places a state object, or a phase-4 definitions object, whose objects are contiguous in the reference map at its
  first object's map address when a span= range of the test covers them.  The full move also needs test-side lines:
  extern declarations in drivers that took them from the game headers (spl2, inv2: `B000755d8_aw`, `B00075618_b1` not
  declared once c2world.h loses them) and T_STATEDEF at the fixtures' own definitions (t_cast, t_move2, t_mfix, t_story,
  t_shade, t_irq, t_queue, t_onkey, t_kbdev) - test edits that stale the mutation records of those tests.
- *Then the procedure.*  For the 70 functions: tests exist for every one (covers:); 21 new branch review blocks
  (dialogue_say_line, gfx_page_show_with_item, gfx_page_copy_region_with_item, combat_member_attack_roll,
  combat_apply_resistance, mon_respawn_random_cell, mon_think_type15_static, mon_cannot_see_party, rest_area_enclosed,
  save_draw_slot_screen, spell_lock_door, spell_mark_undead, automap_draw_cell, front_animate_title_logo,
  ui_draw_stone_frame, inventory_show_effects, inventory_show_ailments, ui_confirm_dialogue, mouse_click_move,
  spellpanel_draw, interact_click_switch) and 49 `4.G3:` lines with modular mutation runs (section 2a).
- *CODE.2 scalars outside m307e8* (g_level, g_party_facing, g_time_of_day, g_game_clock, the movement speeds, ...): not
  attempted.  They are initialised data of m2c0c0 / m29c80 (g_level = -1; g_game_clock written by the timer handler,
  isr_shared.csv), so their object is initialised data as g_chargen, and they are -oa scalars of the same kind.
- *Gates* at the last commit: see the lane report (make gates J=4).  Original defects: none new (B880-B899 unused).

**Status: 4.V5 (branch `refactor-4v5`): leftovers of the service and state waves, tool fixes.**
- *Mutation records in the repository (tools).*  `make mutate-branches` writes one file per test, program and function,
  tests/mutation/<test>/<CODE1|CODE2>/<F>.json (tools/refactor/mutrec.py; sorted keys, no shared file, so lanes merge
  without conflict), with the commit HEAD named at the run (`base`); phase4check reads the store, and rule 2a's "made
  after commit C" is decided by `base` (C an ancestor of it; a record without `base`, imported, by its time as before).
  The 79 records of the integration tree imported; phase4-check 343 entries, 0 failing before and after; a record of
  other test files is still refused, a base before the earlier change fails (phase4-rules 2 step 4, 2a).  A list entry
  `# deleted: ...` (a pass-through deleted with its call-map line) is checked by phase4check.deleted_check.
- *inter2 (B900).*  Case sw.overrun tex=fffe: the switch table scan of B139 finds no match in the program, runs through
  the whole address space, wraps at 4 GB and stopped in DOS's memory below 1 MB (linear 0x4030 alone), whose contents
  depend on what ran before in the DOSBox session - the DIFF of two full gate runs.  The driver puts a guard entry (a
  miss, the result of the run alone) in its own BSS at the first 6-byte step of the scan; expected file unchanged.
- *List 4.G1.*  With b4's state-map rule its 18 functions and 17 data objects that b4 reported "on the list but
  equivalent" are no longer listed (chgen6's data blocks stay, unchecked); the 26 functions that differ from the phase 3
  build through earlier lanes keep their entries.  Rules section 7: a moved data object and a user changed only in its
  relocations are not listed.
- *CODE.1 drawing (list 4.V5).*  chargen_deal_cards, chargen_edit_name, chargen_edit_attributes, chargen_step_review,
  chargen_draw_title_sign, chargen_title_animation draw through include/engdraw.h (gfx_image_mirror, gfx_rect_fill,
  gfx_rect_copy, gfx_page_duplicate); 4.V5 lines in their blocks and modular mutation runs first (all jumps killed);
  every switched call reached (a sabotaged prims.c: chgen4 / chgen5 / chgen6 / sted1 DIFF).  res_init_read_entry
  (CODE.1 res) calls pf_file_seek / pf_file_read itself (it was the last caller of res_file_seek / res_file_read).
- *Automap printout.*  include/eng_out.h, src/engine/core/textout.c: `struct eng_out` (printer or file),
  eng_out_printer / eng_out_file / eng_out_write / eng_out_put / eng_out_flush; the printer byte by byte through the
  platform's new pf_printer_put / pf_printer_flush (printer.c, over pf_printer_stream: PRN stays in the platform), a
  file one pf_file_write per block - the platform sees the calls the game made.  automap_print / automap_print_note_list
  take the output (the arms of the note list that wrote the same bytes are one write), automap_save_file and
  automap_click hand it over.  amap4 in the 2b form (old signature for the reference / tag phase3, eng_out for phase 4,
  fakes of pf_printer_put / flush), expected file unchanged; automap_print got its first review block and cases
  print.6 / print.7 (a picked wall tile among the glyph tiles: if#6 taken had no case).  Test eout (modular-only,
  properties).  res_file_write had no caller left.
- *Deleted pass-throughs* (no call, jump or relocation in the linked programs; owner's rule "Deleting a
  pass-through"): src/res/filesvc.c, slotsvc.c, src/engine/input/inputsvc.c, src/engine/gfx/gfxsvc.c - both programs
  res_file_open_read / _open_rw / _create / _delete / _close / _read / _seek, eng_key_peek / eng_key_get, gfx_fill_rect,
  gfx_copy_page, gfx_copy_rect, gfx_draw_line, gfx_sprite_mirror; CODE.2 res_file_write / _size / _seek_entry,
  res_dir_make, res_dir_change, res_find_open / _more, res_file_delete_fcb, gfx_blit, gfx_sprite_remap - with their
  order.txt and call-map lines, declarations and svc cases (the counter skips their numbers: no other line changed).
  Left: eng_mem_alloc / eng_mem_free (callers in both games), the mouse forwards (move panel), clock_* and
  eng_printer_ready (callers); eng_printer_stream (no caller now, but not a call-map pass-through and vsvc checks it in
  one line with pf_printer_stream, which pf_printer_put uses); frontend.c's `#pragma aux gfx_sprite_remap` (no code;
  4.G3's file).
- *Original defects*: B900.

**Status: 4.U2 (branch `refactor-4u2`): rule / UI split of the combat resolution and the item uses.**  The four CODE.2
functions of 3.11's "not done" list for this lane keep their names and places as the UI halves; their rules are 17 new
functions in two files of the game layer with no data (`@modular`, order.txt behind hands; prototypes in c2rules.h).
- *Combat* (src/game/combat/combrule.c).  combat_monster_attack -> combat_monster_strike (kind of attack, reach,
  target by facing with the clock-seeded generator, the target search, the Vladislav lookup, the attack roll, the damage
  dice, ward and level-drain decision: MSTRIKE_* plus a `struct monster_blow`), combat_monster_slays (type 0xf),
  combat_monster_afflict (strength drain, paralysis with the panel close, poison, disease, the wound test),
  combat_ward_damage / combat_ward_spent; combat_damage_monster -> combat_monster_take_damage (flee, timer, hit
  points, hostility, the death effects of the types: MDMG_*), combat_monster_remove (respawn or absent); party_attack
  -> party_attack_resolve (target, invisibility, reach, roll, damage: `struct member_blow`), party_attack_recovery
  (Vampiric Touch, recovery, ready time).  The "damage result as a request" that 3.11 asked for is the return code: the
  wrapper plays the sounds and messages and calls what draws or posts itself - combat_damage_member,
  combat_damage_monster, missile_launch (it renders the view when the missile hits at once), advance_drain_level (its
  message; the strike rule stops at the drain decision so that the afflictions after it still follow it),
  party_award_xp, party_check_all_down, the scripts and music of type 8, the redraw and encounter of a revival.
- *Item uses* (src/game/items/itemrule.c).  item_charge_left / item_charge_spend, item_wand_missile (the three wand arms
  and the three potion arms of the dispatch are one arm each now), member_detect_enemies, item_staff_hold,
  item_potion_drink, member_ointment_helps (B083 kept at the site), item_relics_complete (story event 0x35).  The
  pickers, missiles, hand buttons, sounds, messages and screens stay in item_use_hand; documents, scrolls and the story
  items were calls already.
- *Order of calls.*  Unchanged by construction and by the tests: comb2 and items3 (reference goldens) are unchanged; a
  sabotaged rule DIFFs both.  Two orders were made explicit: the potions roll their dice before the clock read (read
  from the reference object; items3 does not log the clock), and the strength drain's `clock_game_ticks() +
  dice_roll(..) * K` leaves the order to the compiler - the host build of crule1 called the clock first, Watcom the
  dice: two statements now.  The original combat.c / use.c expressions of that kind outside this lane remain (phase 5).
- *Procedure.*  Rule 2a for all four (lists 4.S9 / 4.S5): 4.U2 lines in their blocks (combat_damage_monster: cond#1 for
  4.S9's `mode ? 1 : 2`), modular mutation records 49 / 49, 22 / 22, 34 / 36 (the two B057 charge tests survive, as on
  the reference), 90 / 90, committed before the change.  The rules are new (not listed); their unit tests crule1 /
  irule1 (modular-only, every callee a logging fake, no UI linked; expected files from the modular build at the split,
  as no reference can express them) run natively (tests/host.txt).
- *Left.*  The rules still call two functions that post a message of their own (combat_monster_attack_roll through
  spell_effect_expire when a Stoneskin is used up; spell_apply_cure is called by the dispatch, not by a rule); 0x73's
  ray fan is 4.U1's spell_ray_fan.  No CODE.1 twin.  Original defects: none new (B940-B959 unused).

**Status: 4.U3 (branch `refactor-4u3`): rule / UI split of the dialogue interpreter, the story events and the level
change.**  4 functions changed (CODE.2; no CODE.1 twins: the three live in CODE.2 only), each under rule 2a (their
earlier lanes 4.S6, 4.S10, 4.V1): the `4.U3:` part in the existing block, a modular mutation record on the earlier
lane's code, committed with the test before the change; list link/modular/phase4/4.U3.txt.  The rules are new functions
in an `@modular` region at the end of the function's own file (so that no test's link line and no other lane's
mutation record changes), declared in include/c2rules.h.
- *script_step* (dlg2, dlgop): `script_dialogue_op(op)` performs the operations that change only the dialogue and game
  state (bases, answer slots, the jumps on items, the fifteen pieces, quest and local flags, the flags, timers, the floor
  drop, the monster hiding with B510, the stop codes) and returns the step result or SCRIPT_OP_UI; script_step keeps
  the abort test, the opcode read and what is shown, played, asked or loaded (the spoken line, the NPC join, the cursor
  item given / taken, the answer texts read through res_string_get, the pictures, the page, the sub-script call, sound,
  music, cinematic).  Each opcode lies wholly on one side, so no call moved.  New test dlgop (golden from the
  reference: the driver runs script_step there and the rule on the phase 4 build, rules 2b; 3000 seeded instructions),
  on tests/host.txt (natively ok).
- *party_npc_join* (dlg2), a dialogue opcode: the free slot and the replacement after the player's choice are the
  rules party_npc_join_free_slot / party_npc_replace; the choice and the spell panel stay.
- *story_event_dispatch* (story1, natively ok as before): the switch is the rule `story_event_plan(event, steps)`,
  which tests the flags, items and members, rolls the random lines, sets the flags set before anything is said and
  returns at most two ordered steps (remark, the line of event 51, the elf vision, a flag set after its remark - events
  10 / 28 / 56, whose flag is the remark's own one-shot flag, so it must follow it); the dispatch plays them.  The
  relics test of event 47 is logged after the first remark, so it is made when its remark is played
  (story_relics_line) - the one place where the decision stays interleaved with the presentation.
- *level_enter* (lev1; levels1, levels2): ordered steps, as the music fade sits between the header and the map reads
  and the possession between the arrival rules: level_entry_flags, level_open (path, file through the level codec,
  header), level_read (map, lists, records, scripts, automap, close), the record rules level_place_monster / _fixture
  / _floor_item (plain record in, state out), level_settle (clock pop, missiles, fog), level_arrival_events,
  level_arrival_quests; level_enter keeps the music, shading, sky, palette, possession, party-down check and the order.
- *Left*: dialogue_say_line (presentation; its rule, dialogue_select_variant, is a function already; the reply-voice
  choice is four lines inside the voice wait), dialogue_choose_member_to_drop (the greying and the hand-over are
  interleaved with the click loop and the farewell, which speaks), party_give_item / party_remove_item (the cursor item:
  items lane), the answer-text operations (dialogue_add_answer / _remove_answer / op 4 reload texts through
  res_string_get: kept with the wrapper as resource loading).  No host test of the level steps: lev1 ends by signal
  natively (exit -11, as before this lane) and a golden of the steps alone would have no reference; lev1 certifies them.
- *Original defects*: none new (B510 kept in the rule).

**Status: 4.U4 (branch `refactor-4u4`): the screens - rule / UI splits of the inventory, options and automap.**
- *Inventory of the row* (CODE.2 src/game/ui/inventory.c, menu.c, automap.c, frontend.c; CODE.1 has none of these
  screens - its screens are character generation's, chargen_edit_attributes split in 3.11), the functions that change
  game state between drawing, input and waits, by benefit over cost: (1) the item and equipment rules of the inventory
  clicks - inventory_swap_hand_slot, inventory_click_container, inventory_click_doll, member_scribe_scroll,
  party_swap_members (inv2) and container_put_item (item, a rule function that set the draw page itself); (2) the note
  chain of the automap - automap_edit_note, automap_delete_note_mode (amap3), the copy of the live notes in
  automap_load_level / automap_screen (amap4); (3) the view distance computed by options_drag_distancing (opts1);
  (4) low: game_menu's level-save bracket around level_save_work, front_manual_word_check's answer compare (copy
  protection, config flag only).  UI only, nothing to split: inventory_enter, inventory_toggle_sheet (panel modes),
  inventory_panel_click, inventory_show_effects / _load / _ailments (read through the existing queries),
  debug_pick_item, inventory_loop (the drop key already calls the rule floor_item_drop), options_screen and the other
  sliders (the option bytes are the settings themselves; the sound switches are presentation), automap_click /
  automap_scroll / automap_note_mode (the automap's view state), ui_confirm_dialogue, ui_msg_panel,
  front_title_menu, front_intro_and_title; automap_build_cells is a rule function already.
- *Done* (list link/modular/phase4/4.U4.txt, 11 functions, all CODE.2, every one on an earlier list: rule 2a - 4.U4
  lines in the existing blocks and modular mutation runs on the earlier lanes' code, committed before each change; all
  conditional jumps killed, 190 of 190).  New rule files of the game layer, declarations in include/c2scrn.h:
  src/game/items/invrules.c (member_insert_quest_piece, member_slot_store, member_equipment_changed,
  member_doll_slot_for_item, container_window_accepts, container_exchange_fits, container_slot_store,
  container_put_slot), src/game/spells/scribe.c (member_scribe_check, member_learn_spell), src/game/party/order.c
  (party_members_swap), src/game/level/fog.c (view_fog_limit_for), src/game/level/amnotes.c (automap_note_start,
  automap_notes_have_room, automap_note_end, automap_note_remove, automap_notes_stash, automap_notes_restore; struct
  automap_note moved there from automap.c).  The screen functions keep their names, the hit tests, the drawing, the
  description bar and the cursor, and call the rules where the state changed: the logged calls keep their order, no
  expected line changed.  Two orders of plain stores moved: party_swap_members exchanges the missile and floor item
  owners before redrawing the two panels (which read neither), automap_load_level clears the size of the notes copy
  after the free.  Each new rule was broken once and its screen test DIFFed (inv2, item, opts1, amap3, amap4).
- *Tests.*  invr (invrules.c, scribe.c, order.c, fog.c) and amnr (amnotes.c), modular-only, with logging fakes of the
  game callees only: seeded cases plus hand-computed checks; goldens from the modular build after the split, certified
  by the unchanged screen tests (reference -> inv2 / item / opts1 / amap3 / amap4 -> invr / amnr); ok in PERTURB=1,
  IMPL=c and natively (both in tests/host.txt); mutate-branches of the rules 68 of 68 killed.
- *Left*: the low items of (4) and the UI-only functions above.  Original defects: none new (B980-B999 unused); B063
  (an unset spell index for a scroll above 201) stays pinned, now in member_scribe_check.

**Status: 4.U1 (branch `refactor-4u1`): rule / UI split of the rest and the damage spells.**  Four of the five CODE.2
functions of the row are split (rest_party, spell_ray_fan, spell_flame_strike, spell_death_spell, and rest_cast_cure with
rest_party); they keep their names and places as the UI side, their rules are 16 new functions in two files of the game
layer with no data (`@modular`, order.txt behind 4.U2's files; prototypes in the new include/c2rest.h and
include/c2strike.h).
- *Rest* (src/game/party/restrule.c).  Ordered steps over `struct rest_state` (rest_party's former locals): rest_begin
  (paralysis, the counts), rest_heal_prompt_due, rest_finished, rest_step_time (ten minutes, the daily refresh, expiry,
  the wandering monster), rest_step_affliction (poison / disease up to the next prompt), rest_heal_next / rest_heal_cured
  (one cure cell at a time, as a request), rest_step_recover (hourly Lay on Hands, daily hit points), rest_relearn_next
  (one relearned spell at a time); the cure itself rest_cure_begin / rest_cure_cast / rest_cure_cast_done, the panels drawn
  between cast and done as before.  A step that stops for the UI keeps its cursor in the state and goes on at the next
  call, so every prompt, panel redraw, announcement and key event stays where it was; whether a member is alive is still
  decided once before its poison, and the mage relearning gate is still tested once, after the priests.  B035 kept:
  rs.heal_wanted is assigned only when the prompt was asked (rest1's stack pattern reaches the member as it reached the
  local).
- *Damage spells* (src/game/spells/strike.c).  spell_ray_fan_fire (the rays, records and damage; 0 for a ray that starts
  off the map, B200 / the n_monsters + 1 loop kept), spell_missiles_remove_kind, spell_flame_strike_hit (record, 6d8,
  damage), spell_death_spell_strike (the cells around the party with the kill count as input: the 4d20 roll comes before
  the spell's sound, so it stays in the UI side).  The sounds, the four frames, the step movement switch and Flame
  Strike's record removal stay in cast.c.  The damage still goes through combat_damage_monster, 4.U2's UI wrapper (its
  messages, experience, game end): switching these rules to 4.U2's combat_monster_take_damage request is a follow-up.
- *Not split: spell_turn_undead.*  It has no drawing, sound, message, wait or input call of its own (dice, the class
  level, the turning table, flags and combat_damage_monster): the function is the rule already; unchanged.
- *Procedure.*  Rule 2a for all five (lists 4.S11, 4.V2, 4.S3): 4.U1 lines in the rest1 / spl2 blocks and modular mutation
  runs on the code the split starts from, committed first (102/102, 10/10, 13/13, 39/39, 1/1 killed); list
  link/modular/phase4/4.U1.txt (5 entries).  Gate b4 names no other function (spell_cast and turn undead unchanged).
  rest1 and spl2 unchanged, and every test linking rest.c (spells, view, opts1, spbk1, ui1, svgame1 / 3 / 4).
- *Rule tests* (modular-only, in tests/host.txt: both pass natively with gcc -m32).  rest2 links restrule.c alone and does
  what the UI side does between the steps on rest1's 27 cases plus two of its own; golden chain: the clock, time of day,
  hit points, status and party CRC of each of rest1's cases equal rest1's expected file (reference), checked by script.
  strike1 links strike.c alone with seeded cases as spl2's.  Every conditional jump of the 16 rule functions killed
  (two rest2 cases added for three survivors: the second and third cure cell, the relearning level bound).
- *Original defects*: none new (B920 - B939 unused).

**Status: 4.G4 (branch `refactor-4g4`): engine -> game data references through a scene description - partly: the
C side of the renderer reads the game's world through g_view_scene; the assembler, the view tables in g_game and the
non-view engine users are left.**
- *Interface.*  include/viewscn.h: `struct view_scene` (pointers into the game's objects: the level header, the map,
  monsters, fixtures, floor items, missiles and their count, a pointer to each type table pointer, the party position
  and records, the HUD / texture / interface-sound bases - pointers, not copies, so the engine always sees the current
  values and the type pointers and bases set later by res_load_game_data), `g_view_scene` and `view_set_scene` in
  src/engine/view/scene.c (engine; copied on registration, as g_view_scene_ops).  The game fills it: scene_ops_register
  (src/game/level/scene_ops.c, first thing in game_init) holds the description as a static initialised table and hands
  it over with the hooks.  Unit tests register it as the program does: vcol, view2, vflr, vscene and hud2 link
  scene_ops.c and call scene_ops_register in the modular build (vfix, vdraw, decal did already); shade registers its
  own fixtures with view_set_scene in the phase 4 configuration (newlink of scene.c).  An experiment with the
  unregistered description poisoned (every pointer 0x7ff00000; not committed) showed hud2 as the only further test
  that reaches the changed code without registering.
- *Done (12 CODE.2 functions, list 4.G4.txt, every one tested first, all mutants killed).*  view_collect_monsters /
  _fixtures / _floor_items / _missiles, view_pick_sprite_frame, view_draw_sprites (2a, 4.S17), decal_draw_square,
  decal_draw_all, view_render_scene (2a, 4.S17 / 4.V3), light_party_boost, sky_hourly_update, scene_ops_register.
  Tests added: vflr (view_collect_floor_items had none); cases added: vcol `lights` (both light branches survived),
  view2 `pick.layer` (the two-layer fixtures were never reached).
- *Numbers* (layers.py --data, CODE.2 engine -> game): 100 references to 30 symbols before, 69 to 22 after; gone
  completely: g_fixtures, g_fixture_types, g_floor_items, g_monsters, g_monster_types, g_missiles, g_missile_types,
  g_res_base_textures (and engine -> app g_missile_count).  Gate b4 CODE2 equivalent 753 -> 743.
- *Inventory of what is left (22 symbols), by benefit over cost.*  (1) Engine state defined in game files (a
  relocation would do): g_ray_max_depth, g_ray_aux_x / _y (interact_data.c), g_shade_table (world_data.c) - left to
  4.G3's state objects, as the brief asks (their m307e8 neighbours and B200 span keep them where they are); the view
  tables g->view (columns, scale_table) and g->tiles (tile_data, floor_hm / floor_dl) inside g_game - the g_view split
  of "Status: 4.X4" (three objects {msg_text, monsters} | g_view | g_game) changes the text of 162 uses of
  g->monsters / g->msg_text in 17 files, most of them in the 4.U lanes' functions: after their merge; g_pause_requested
  (m2af90's BSS in src/game/monster/monster_data.c): tried, b4 equivalent, but mon1 / mon2 snapshot m2af90's BSS region
  and differ (2 lines each) - needs those drivers' regions changed first; g_text_buf (inventory_data.c): the 256-byte
  fills of B261 / B550 and B120 overrun into its neighbours, which must move with it; g_ui_screen (interact_data.c, read
  by the mouse callback mouse_on_event: device rules).  (2) Read-only through the description, code to change:
  cine_begin (g_party), cine_run_command (g_snd_base_ui; a large switch), mouse_init_cursor (g_res_base_hud),
  cursor_set_held_item / gfx_page_copy_region_with_item / gfx_page_show_with_item (g_item_types; test mou3) - not
  renderer code: they belong to a cursor / cine description (or the pointer and cine hook tables) rather than the view
  scene; input_drain writes the game's movement intent g_move_intent_a / _b (an event for the game, not a read).  (3) The
  assembler (raycast.asm view_cast, view_draw_walls, view_pick_wall_point, the hit routines; floor.asm
  view_build_plane_table; the scaled sprite drawer; misc.asm view_draw_compass) addresses g_level_header, the map, the
  party position, the view tables, g_tile_data_ptr and g_shade_table directly; an equ / extern line cannot turn an
  absolute operand into a load through a pointer without changing the code, so nothing there is behaviour-neutral -
  they go with the C references (IMPL=c) or with the objects becoming engine state.
- *Gates* at the last commit: see the lane report (make gates J=3).  Original defects: none (B1000-B1019 unused).

**Status: 4.V6 (branch `refactor-4v6`): leftovers - strict phase4-check, tool nits, rules that called presentation,
lev1 natively.**
- *Strict phase4-check.*  `phase4check.py --strict` failed 341 of 394 entries on a fresh tree (76 once the reference results
  were current): mutation records missing.  The causes: records of the lanes before 4.V5 lived in per-worktree
  build/test/mutate-branches.json that were never imported (122 of them still valid for the tests' current files:
  imported), runs that were never made or were made on test files changed since (60 runs, CONFIG=reference; fmt1
  CONFIG=modular); save_quick_load's whole-function run now completes (5 of 5, a 4.V6 line in its block); the rerun of
  interact_click_sprites left +0x1ac jne alive (the driver's B900 guard changed what lies behind the text): case
  sprites.floor3x, the seven inter2 records rerun.  Left: the 13 entries of functions lane 4.G3 changes (missile_play_sound,
  mon_think, game_menu, res_load_game_data, spell_conjure_hand_item, spell_cast, thrown_item_launch, member_hand_can_attack,
  member_hand_usable, dialogue_speak_answer, door_play_sound, automap_draw_cell_objects, game_main_loop): they need their
  runs once 4.G3's test files are final.  Then `--strict` can be the gate's mode (gates.py phase4-check row): it is
  cheap to keep once clean, as every new entry comes with its record.
- *Tools.*  `make goldens CONFIG=modular T=...` writes modular-only goldens from the modular build; `make mutate` mutates
  the declared functions made in phase 3 / 4 in a modular configuration and says why a test has no mutant; a source file
  of OBJECTS.TXT that the tree no longer has is skipped with a note (mutate-branches, prepare); phase4-check's "no pass"
  messages name the tests and the command and say that a review-line edit needs a new run.
- *Rules calling presentation.*  strike.c: the damage spells' rules return each monster struck (`struct spell_hit`;
  step functions spell_ray_fan_begin / _next, spell_death_spell_begin / _next; spell_flame_strike_hit returns its damage)
  and the cast.c side deals it through combat_damage_monster before the next call - the order of the logged calls
  (rays' random numbers, door tests, records, damage) is that of before.  restrule.c: rest_step_time / rest_step_wander
  with party_expire_effects between them on the UI side; REST_DAMAGE for the poison / disease damage, dealt by rest_party
  (combat_damage_member).  combrule.c: combat_monster_hit_roll is the roll (MHIT_STONESKIN), MSTRIKE_STONESKIN lets
  combat_monster_attack use the Stoneskin up before the miss; combat_monster_attack_roll keeps its behaviour (roll +
  expire) for comb2's direct cases - no game caller is left (a later lane may drop it).  List 4.V6.txt (6 entries, 4 under
  rule 2a); tests first: comb2 / spl2 / rest1 review parts, rest1 gained prompt.* (the dialogue's texts: the first run of
  rest_party left the prompt ?: of 4.U1's code alive).  Not changed: combat_damage_monster and party_attack (4.G3's);
  combat_damage_member and party_expire_effects themselves (mixed functions of their own: the rules no longer call them).
- *lev1 natively (exit -11).*  Three causes: (1) the driver's file-write fake copies from the source pointer, and the
  "enter 6 -> 0xa / 0xc" cases leave the level without trigger scripts, so level_save_work writes 1300 bytes from address
  0 - harmless under DOS/4GW, a fault natively (test); (2) the in-memory file keeps the buffer's old bytes in the gap a seek
  past the end leaves - byte 0 of a work file, which level_save_work never writes, is the DOS heap's 0x28 and 0 natively:
  the five `save level=` CRCs (test); (3) level_enter reads g_level_env_table[level * 3] through three one-table symbols
  (load_data.c: env_table[1], env_light[1], env_param3[98]) - natively gcc reorders / aligns them (`palset`, the log CRCs of
  enter-dat).  (1) and (2) have a driver fix (zero-filled gaps, zeros for a null source; five `save` lines change, from the
  reference) and (3) passes with `-fno-toplevel-reorder -malign-data=abi` for the data files, but those flags turn vfix and
  chgen1 natively DIFF; so lev1 stays off tests/host.txt and the driver as it was.  The table belongs merged into one
  object (4.A1: a data retype with level_enter, rule 2a), after which the driver fix (kept as a patch in the lane report)
  makes lev1 pass natively.
- *Original defects*: none new (B1020-B1039 unused).

**Status: 4.R1 (branch `refactor-4r1`): renames - the platform wrappers to pf_*, the clock under clock_, the twins'
types.**  No code changed by a rename: gate b4 equivalent for every function at every commit, no list entry.
- *Rename table* (link/modular/renames.txt, 39 lines; 38 rows of names/CODE1.csv, 37 of CODE2.csv; both programs
  unless named):
  irq (6): irq_install -> pf_irq_install, irq_restore -> pf_irq_uninstall (pf_irq_restore is the interrupt flag's,
  4.V2), irq_installed -> pf_irq_installed, irq_keyboard_handler / irq_timer_handler / irq_divide_handler ->
  pf_irq_keyboard_handler / pf_irq_timer_handler / pf_irq_divide_handler.
  keyboard (7): kbd_held_remove / kbd_held_add / kbd_empty_stub / kbd_take_space / kbd_clear_held -> pf_key_held_remove /
  pf_key_held_add / pf_key_empty_stub / pf_key_take_space / pf_key_clear_held, kbd_restore_last_key ->
  pf_key_restore_last; pf_key_get -> pf_key_wait (the reader behind PF_INPUT_WAIT of the key events; pf_key_peek is
  PF_INPUT_PEEK's).
  mouse driver (11): mouse_event_callback, mouse_callback_stub, mouse_present, mouse_is_swift, mouse_button_count,
  mouse_query_swift, mouse_reset, mouse_set_pos, mouse_read_status, mouse_set_range_x, mouse_set_range_y -> pf_mouse_*.
  heap (4): mem_alloc / mem_free / mem_fatal_error -> pf_mem_alloc / pf_mem_free / pf_mem_fatal_error, mem_max_block ->
  pf_mem_largest (the names of 4.3).
  video (7): CODE.1 vga_restore_text_mode -> pf_video_set_text_mode (its CODE.2 twin's name), CODE.1 vga_pixel_address
  -> pf_video_pixel_address; gfx_sprite_data_size / gfx_sprite_store_chunky / gfx_mirror_sprite / gfx_flip_sprite /
  gfx_remap_sprite -> pf_video_sprite_data_size / _store_chunky / _mirror / _flip / _remap.
  DOS error (1): sys_critical_error_handler -> pf_critical_error_handler.
  clock (2): sys_frame_mark -> clock_frame_mark, sys_wait_ticks -> clock_wait_ticks (engine clock clock_*, game clock
  clock_game_ticks / clock_set / clock_state_push / _pop / clock_tick_hook / clock_advance_time, raw tick pf_ticks /
  pf_ticks_set / pf_boot_ticks).
  frame (1): CODE.2 view_render_frame -> world_step_and_render (it shared view_render_* with the renderer, which only
  draws: view_render_scene, view_render_finish).
- *Not renamed, and why.*  The engine's mouse_* (mouse_install_handler, mouse_on_event, mouse_wait_release, the cursor
  functions) and kbd_on_key / kbd_hot_key / kbd_post_move (engine input, src/engine): not platform code.
  pf_key_peek, pf_key_pending, pf_key_is_down, pf_shift_state: already pf_key_* / pf_*; pf_key_pending as an event is
  a change of code (4.V4's note), not a name.  The static helpers of the DOS backend (vga_modex.c, mouse.c: set_page,
  ms_reset, ...): file-local.  The platform's data (g_irq_*, g_kbd_*, g_mouse_*): the row is about functions; the data
  layout is 4.A1's.  app_tick_hook (CODE.1's empty tick hook): the application's hook, not a clock function.  Switching
  world_step_and_render's render-without-step sites: a change of code.  Left as history (names.RENAME_KEEP): this
  document's Status paragraphs, the phase 1 proposals, perfile notes, the phase 2 / 3 records, the generated
  inventories (phase4-work.csv, standins.csv, layout.csv, ...: regenerated by the integrator), the fakes' log strings
  (expected files unchanged).
- *Twins' types* (type only, b4 equivalent, no entry): CODE.1 pf_file_open_read / _open_rw / _create / _delete / _size
  const char *, pf_file_seek long (long, int, int), pf_drive_get unsigned (cast gone), pf_drive_count returns the count,
  pf_dir_make / pf_dosmem_free_seg return their library result, pf_dpmi_free_bytes / pf_mem_largest unsigned; CODE.2
  pf_find_first const char *, pf_find_attr unsigned char, pf_dir_make const char *, pf_selector_base char *(unsigned
  short); the local declarations of pf_file_open_read (five files) and res's of pf_file_create / _open_rw / _delete /
  _seek (fmtfile.c, initread.c) follow (make warn: 0 worse, 7 better; phase4-status multitype 34 -> 31, ptr-int 27 ->
  28: CODE.2 pf_selector_base's DPMI base cast, the one CODE.1's twin has).  c1pf.h and c2pf.h now
  declare every common wrapper alike.  For 4.A1: CODE.2 pf_dos_print keeps signed char * (as char * its '$' scan reads
  with movzx: b4 different); pf_chdir's signed char * (both: toupper of the drive letter) and the drive / find casts of
  pf_drive_set are the same in both twins and code-bearing.
- *Tools* (commit 31f25ad; phase4-rules section 7 "Renames", names/README.md): `tools/names.py rename [STEP]` applies
  renames.txt to the database and every tracked text file token-exact (sources: code, comments, pragma strings, no
  other literal); `tools/refactor/mutrec.py rekey REV` moves a record to the renamed test files' key only when they are
  exactly REV's with the renames applied (file by file, manifest options too) and to the new function name;
  phase4check follows an entry across a rename (aliases: list line, review header, function text; same_text compares
  texts with the renames applied) and checks the list itself (rename_check).  540 record rewrites over the seven
  families (the fake backend and the drivers carry the names), 3 records of rest2 were stale before and are left as they
  were; the 4.V2 entry of sys_wait_ticks (now clock_wait_ticks) is found at its original review and entry commits.
- *Integrator's items.*  Removed: the four entries gate b4 called NOT NEEDED (4.S6 item_count_in_container, 4.S1
  party_wears_body_armour, item_armour_ac_value, item_container_weight) and 4.G3's automap_draw_cell_objects line (the
  4.S8 entry still allows it; b, b4, phase4-check accept it).  Still NOT NEEDED, not this lane's: CODE.1
  chargen_build_member_cards (4.S14), CODE.2 inventory_draw_item_icon (4.T3b), mon_grid_step_vector (4.S7).
  t_spl2.c's covers line already names spell_mark_undead (since 094b702); two section comments of the driver and
  t_spl3.c's note still cite spell_mark_undead_visible - an edit there stales spl2's 13 and spl3's records (heavy
  seeded runs), so they are left for a lane that reruns them.  combat_monster_attack_roll: no caller in src/ any more,
  kept (comment at the function; deleting it is a change of the program).
- *Gates* at the last commit: make gates J=6 (lane report).  The slow interrupt tests (irqhw, irqauto) went DIFF / time
  out at J=6 under gates-quick three times and passed every time alone (`make test-slow` J=1).  Original defects: none.

**Status: 4.A1 (branch `refactor-4a1`): the data layout set free - partly: the fillers, the alignment headers, xib.asm
and three object groups are done; the mouse / cursor records, the panel flags and the piece-wise named tables are
measured and left.**
- *Fillers (commit 1).*  52 objects that were alignment filler (WCC386's buffer contents between two objects) or that
  nothing refers to are no longer defined: CODE.1 19, CODE.2 33, listed in link/modular/fillers.txt.  Gates b and b4
  read the list (lediff.py `--fillers`; a gate change of this lane, docs/refactor/phase4-rules.md section 8 "The filler
  rule", **for the owner's review**): a listed object the build no longer has is not missing when no relocation of side
  A points into it, and a data object whose extent in B runs 1 to 3 bytes on over the compiler's alignment gap is
  compared at its size in A.  Before listing, every relocated instruction of the reference that addresses the object
  ahead of a filler was disassembled for an operand running past its end (build/a1/padread.py, not committed): only
  B330's.  `farproc.h` / `bssalign.h` and their 83 include lines, `xib.asm` (also out of link/CODE?/order.txt and
  link/exact: the fragments check covers that list), `lib rand` of the modular links and 73 `org $` lines of the
  assembler files are deleted; the 31 block comments of the uninitialised data no longer claim an order.  No function
  changes (b4 CODE1 409 / CODE2 726 equivalent, as before).
- *What the suite found (the reason the rule alone is not enough).*  (1) g_automap_pad_0d is data: the low byte of
  entry 8 of the automap's wall tile table, which the code indexes past its eight named entries (amap1, amap3 DIFF
  without it): defined again, with a comment.  (2) Region CRCs: item, inv and snd take the CRC of a module's data
  region, fillers included (the reference's garbage bytes, now unwritten gaps): the runner writes the reference's
  filler bytes into the unit test's copy of the module object (testrun.fill_gaps); CODE.1 g_snd_sfx_unused, the end of
  t_snd's region, stays defined.  (3) xib.asm was the first object to name XIB; without it fake/script/cover.asm opens
  XI ahead of the library's start-up objects and the relinked CODE.1 does not start (chars1): relink.py generates an
  object that declares XIB, XI, XIE.  (4) Cross-module pairs depend on the alignment of `_BSS`: B098 (g_lzss_sprite_mode
  ahead of g_kbd_held_keys) needs text_data.c's uninitialised data to be a multiple of four bytes - the one unreferenced
  short there stays (both programs), with a comment naming the defect.
- *Defect pins kept explicit.*  g_pad_0005cf51 (B330: the dword test of the door count), g_pad_0005cf5e (B202: the
  fifth portrait flag; a new adjacent.txt pair g_portrait_dirty_3 / g_pad_0005cf5e), the B098 short above.  The three
  B400 pairs of the last clip rectangle left adjacent.txt: one member now (below).  adjacent.txt: 26 -> 24 pairs.
- *The dexterity table and the slot lists (commit 2).*  g_dex_adj_and_slot_store is `struct dex_adj_and_slots
  { signed char dex_adjust[20]; short slots[438]; }` (c2items.h), g_container_types points at SLOT_LIST(n): the same
  symbol, bytes and relocations (CODE.2 byte-identical to the build before), cross-object 62 -> 0.
- *CODE.2's video state (commit 3).*  The 24 objects of draw_data.c's graphics block (byte arrays at odd addresses
  read through `(*(short *)g_gfx_rows)` views, unnamed pieces as fillers) are `struct video_state g_vmode`
  (include/c2state.h, `vid->rows`, src/engine/gfx/vstate.c; CODE.1's struct video_mode), a state object: gate b4
  through the state map finds every function equivalent (0 different), so no list entry and no review.
  tools/refactor/statemap.py: a member line may name several originals (`/* g_a, g_b: ... */`: `struct clip_rect
  last_clip` over the four g_last_clip_* names).  Test side: T_STATEDEF4 at the two fixtures that define the globals
  (t_sys2.c, t_cast.c; ok on the reference, the phase 3 build and modular), sys2's two ui_msgbox records rerun (21 of
  21); the game headers keep the old declarations for the drivers under `#ifdef TEST_CODE2`.
- *Marks* (`make phase4-status PROBE=0`, before -> after): standin-align 75 -> 1 (ui_msgbox's local order: an
  expression stand-in, not layout), cross-object 62 -> 0, name-view 35 -> 18, standin-view 20 -> 19, multitype 31,
  standin-tie 3, standin-cast 1, standin-other 6, packing 1 unchanged; total 660 -> 506.
- *Left, with what was measured.*  (a) **The mouse and cursor records** (g_cursor / g_held_item / g_held_item_flag,
  g_cursor_save_rects .. _4, g_mouse / g_mouse_col / g_mouse_buttons / g_cursor_shown_count / g_cursor_page: all 31
  multi-type marks, the g_cursor name view, CURSOR_REC / MOUSE_REC, five B400 pairs): converted for measurement as one
  state object with stateconv (worktree build/a1/mouse-measure.patch, -b4.log): 3 functions differ - ui_click_dispatch
  (a register; review block of 4.S7 in t_inter2.c), save_image_collect (a register; test save4, no block),
  mouse_init_cursor (a relocation: an address computed from g_cursor_shapes resolves into g_cursor_item_image once the
  records leave mouse_data.c - to be read before the move) - and 3 listed functions become the phase 3 build's code
  again (FUN_00024ca4, FUN_00029464, FUN_000212ec).  stateconv converts the CODE.1 regions of the shared files as well
  (CODE.1 has its own g_cursor): restore them by region.  Two globals.csv rows are missing (0x59e29, 0x59e37).  (b) **The
  panel flags** (g_portrait_dirty .. _3 with B202's fifth byte, g_spellpanel_member / _busy_until / _open pairs,
  g_member_sheet_mode .. _3: 10 name views, 8 view marks): 13 test-side files define these globals as fixtures
  (cdmcase.c, t_comb.c, t_comb2.c, t_crule.c, hndcase.c, pbfcase.c, t_mfix.c, t_move2.c, t_rest2.c, t_script.c,
  t_story.c, trigcase.c, t_spanel.c, fix/adj_pf.asm); T_STATEDEF4 there stales the 68 mutation records of 19 tests
  (cdm1/2, comb, comb2, crule1, hnd1/2, mfix, move2, pbf1/2, rest2, script, spanel, spl2, spl3, story, trig1/2) - a
  day of mutation runs; the code effect is not measured.  (c) **Tables the original names piece by piece**, none of
  them a counted mark but each a mis-cut object: g_level_env_table / _light / _param3 (lev1 natively, wt-4v6's
  lev1-fix.patch), g_automap_wall_tiles + g_automap_pad_0d + g_automap_print_glyphs_low (16 ints), g_automap_buttons /
  _rest, g_thac0_table / _rest, g_save_death_table / g_save_spell_table / _rest, g_switch_hit_table / g_switch_sound_table
  / _rest, g_dialogue_text_remap / _hi / _tail, g_spell_list / _tail, CODE.1 g_chargen_buttons + g_con_hp_adjust,
  g_text_colour_map / _hi, g_chargen_made / _1, g_rle_run / _tail, g_card_sprites over g_member_card_0 / _1: no test
  defines any of them, so they can go the way of g_vmode (a state object per owner, multi-original members; each
  needs its definitions file, since a relinked game replaces a state object's defining object).  (d) **B098 / B163**
  (g_lzss_sprite_mode | g_kbd_held_keys | g_frame_mark_tick resp. g_dos_find_buf): three layers' objects; kept as
  adjacent.txt pairs held by the link order - an explicit read / store in pf_key_held_remove / _add is interrupt-level
  code (rules section 5).  (e) **The initialised CODE.2 scalars** of build/lane/a1-scalars.txt (g_level,
  g_party_facing, g_time_of_day, ...): not moved; the video state's five byte scalars turned out code-neutral as
  members in the engine's files, the game's short scalars did not (save_image_collect, ui_click_dispatch above), so
  each group has to be measured.  (f) **Assembler**: 1557 `db` lines (instruction encodings) and 54 `org` lines with an
  address stay - mnemonics would change the encodings of routines that have no review; pf_video_set_plane_mask and
  view_draw_scaled_sprite are not moved.  (g) tools/bssfit.py, bssxref.py, docs/BSS.md describe the reproduction up to
  tag phase3 (BSS.md says so now); the names database keeps the fitted names as the objects' original names (their
  identity for gates b / b4).  (h) pf_dos_print's byte-coded pragma (4.R1's item), the fakes' own definitions of four
  deleted fillers (test files; left so that no mutation record goes stale).
- *Gates* at the last commit: see the lane report (make gates J=6).  Original defects: none new (B1040-B1079 unused);
  B202's pair added to adjacent.txt.

**Status: 4.A1b (branch `refactor-4a1b`; the second pass of 4.A1): the cursor / mouse records and the panel flags are
state objects; the sheet modes, the fakes' fillers and the remaining views are left.**
- *g_pointer (group 1).*  The data of m29c80 from 0x585fc to 0x59e3a in the original order is `struct pointer_state
  g_pointer` (include/c2state.h, `pnt->`, src/engine/input/pstate.c): `struct cursor_state cursor` (g_cursor,
  g_held_item, g_held_item_flag), `item_image`, `shapes`, `struct clip_rect save_rects[2]` (g_cursor_save_rects .. _4),
  `struct mouse_state mouse` (g_mouse, g_mouse_col, g_mouse_buttons, g_cursor_shown_count, g_cursor_page).  The two
  picture buffers are members because they lie between the records: mouse_init_cursor's loop address two bytes ahead of
  the save rectangles (the relocation the first pass saw resolve into another object) then stays inside the same
  member on both sides.  CURSOR_REC / MOUSE_REC, inventory.c's g_cursor view and the per-file declarations are gone,
  with the six B400 pairs of adjacent.txt (24 -> 18); globals.csv has the rows of 0x59e29 and 0x59e37.  Against the
  build before 17 CODE.2 functions differ: mouse_init_cursor (the rectangles set through their members; new block,
  mou3), save_image_collect (new block, svgame4), ui_click_dispatch (lane 4.S7's block, its first entry), eleven of
  earlier lists (rule 2a: script_run_trigger, dialogue_speak_answer, automap_delete_note_mode,
  inventory_close_container_anim, inventory_click_doll, party_swap_members, ui_confirm_dialogue, game_menu,
  hud_click_member, hud_click_hand, ui_show_picture), and three are the phase 3 build's code again (their lines left
  lists 4.S6, 4.S12, 4.S2: dialogue_choose_member_to_drop, front_title_menu, inventory_enter).  The first pass counted
  only the unlisted ones: a listed function whose code changes again shows in no b4 line, only in a comparison with
  the build before (worktree build/a1b/cmp.py).  CODE.1's cursor records are structs already (MCUR, CSAVE, MSAVE):
  nothing to do.  The objects of docs/refactor/isr_shared.csv keep their accesses and order (mouse_on_event's text is
  unchanged but for the member names); `make test-slow` ok (irqauto CODE.2 timed out once under load, ok alone).
- *g_panels (group 2).*  `struct panel_state g_panels` (`pnl->`, src/game/ui/panstate.c): spellpanel_member[2],
  spellpanel_busy_until[2], spellpanel_open[2], portrait_dirty[4] and, directly behind it, portrait_dirty_spill[2]
  (g_pad_0005cf5e: B202's fifth flag keeps its target; the adjacent.txt pair stays; globals.csv row 0x5cf5e).  7
  functions differ, all listed or made in phase 4: res_load_game_data (two declarations leave c2world.h ahead of it),
  save_read, spell_cast, spellpanel_click, party_swap_members and hud_click_member (a second time), rest_begin (4.V6's,
  on no list).  Gate b4 CODE2 726 equivalent throughout.  **Not moved: g_member_sheet_mode .. _3** - test `item` takes
  the CRC of inventory_data.c's data region (t_region), which the four ints leave as members (every region line
  differs); they need either a region definition that follows a member, or the piece-wise route of 4.A1c inside the
  module's own file.
- *Test side.*  T_STATEDEF4 in t_dlg2.c (mouse record) and in 13 fixture files of the panel flags; t_comb.c,
  t_comb2.c, t_spanel.c, t_items3.c named eight flag bytes / four panels and now name six / two (the bytes behind kept
  as the driver's own where its CRC stream has them); no expected line changed, the tests are ok on the reference,
  the phase 3 build and modular.  tests/fix/adj_pf.asm (spl2, spl3) defines its block only for the reference and the
  phase 3 build; **a runner change for that, for the owner's review**: testrun.py puts `TEST_PHASE3 equ 1` in front of
  a test-side assembler file in CONFIG=phase3, as rule 2b does for C files (WASM gets -dTEST_MODULAR in both modular
  configurations and could not tell them apart).  Mutation: 13 runs before the changes, 6 + 69 records rerun after
  them.  Found by the reruns, not caused by the lane (the same on the tree before it): the records on file of
  item_use_hand (items3: 90 of 90) and of spell_death_spell / spell_flame_strike / spell_ray_fan (spl2: 0 of 0, 0 of 0,
  3 of 3) were of code older than today's - today 74 of 75 (survivor +0x888: item 0x7c's arm, story_use_golden_dust
  does nothing in items3's world; a case with a type 0x3b monster would kill it), 1 of 1, 1 of 1, 4 of 4; the blocks
  say so.  A record keyed by the test's files does not go stale when the function's code changes.
- *Marks* (`make phase4-status PROBE=0`, before -> after): multitype 31 -> 0, name-view 18 -> 7, standin-view 19 -> 11,
  standin-other 6 -> 5, total 506 -> 455; list 4.A1.txt 18 lines.
- *Left.*  g_member_sheet_mode (above; 1 name view, 1 view mark in inventory.c); the remaining standin-view / name-view
  marks of the lane's files; the fakes of src/platform/fake that still define four deleted fillers (irq_c1.c,
  mouse_c1.c; changing them stales the records keyed by them); a test case for item_use_hand's
  survivor (lane 4.S5 / 4.U2's function).  Original defects: none new (B1040-B1059 unused); B400 and B202 carry a
  note.

**Status: 4.A1c (branch `refactor-4a1c`): the data layout, second pass - the piece-wise named tables, the time of day,
the g_view split and pf_dos_print are done; the THAC0 table, three saved scalars and the two assembler moves are
measured and left.**
- *The piece-wise tables (group 1).*  Nine objects that the original image names piece by piece are one object each
  with their real parts as members, state objects with a definitions file each, so that gates b / b4 compare every
  piece by its original name + offset.  CODE.2: g_level_env (`struct level_env level[33]`; levelenv.c), g_automap_tables
  (the 13 button rectangles over g_automap_buttons, the eight g_automap_note_btn_* / _del_btn_* words and `_rest`; the 16
  wall tiles over g_automap_wall_tiles, g_automap_pad_0d and g_automap_print_glyphs_low - the index past eight entries is
  inside the table now; the printer characters, `[tile - 0x20]`; amtables.c), g_combat_tables (`save_death[6][23]`,
  `save_spell[6][23]`; cmbtable.c), g_switch_tables (`struct switch_hit hit[18]`, `struct wall_sound sound[17]`, with
  g_door_sound_table and g_lock_wall_types between them in the original order; swtables.c), g_dialogue (`text_remap[256]`;
  dlgstate.c), g_spell_lists (`struct spellpanel_line line[2][90]`; splists.c).  CODE.1: g_chargen gains card_sprites[4],
  flyer_frames / flyer_flip, text_colour_map[256] and made[2]; g_chargen_rules (`buttons`, `con_hp_adjust[2][19]`, the
  THAC0 bytes; cgrules.c); g_rle (`run[132]`; rlebuf.c).  tools/refactor/statemap.py reads `/* +: ... */` member lines:
  further members of the group of the member ahead, for originals whose names cut the parts otherwise than they are
  (phase4-rules section 8; a tool change, **for the owner's review**); tools/port/hosttest.py gives a state member the
  reference image's non-zero content as testrun.state_asm does (the host stubs of the tables were zero).
- *What the names hid.*  A table indexed from 1 has its label one element ahead of it (the address the compiler
  computes): g_chargen_buttons is the int ahead of CODE.1's constitution table (kept as the member ahead of it, so that
  the address is the object's), g_automap_print_glyphs_low lies 0x20 bytes ahead of the printer characters, inside the
  wall tiles.  CODE.2's combat block is cut one byte early throughout: its real parts are item_charges[15],
  con_hp_bonus[2][19], class_hit_die[6], thac0[6] (points, levels per step), str_hit_adj[25], str_dmg_adj[25] and a
  third 25-entry constitution table without a user - so B149 (save_write copies "15 bytes of the 14-byte charge
  table") is probably the mis-cut, not a defect (not re-registered here).
- *What the suite found* (each kept inside the object, with the defect at the member).  B139: the switch hit table's
  scan runs on into the door sound table (inter2 sw.overrun) - the four tables stay in the original order.  B1060
  (new): the card drawing indexes the four card sprites by the card's number; chgen4 / chgen5 read cards 4 .. 8 from
  the flyer tables - they are the members behind card_sprites.  res_load_game_data's code follows the declarations
  ahead of it (one store moves; listed).  comb2 reads the data region of m1c704 object by object once the saving throw
  tables leave that file, and its own 32-byte g_str_dmg_adj fixture is then the object read: sized 51, the region CRC
  taken behind the fixture's writes (no expected line changes).
- *lev1 natively.*  The driver's file buffers start defined: zero, byte 0 of a work file (which level_save_work never
  writes) 0x28 as the DOS heap had it; a write from a null source writes zeros.  The expected file is unchanged and the
  reference gives every line with it, so no golden was regenerated; lev1 is in tests/host.txt (90 ok).
- *The saved scalars (group 2), measured* as members of an initialised state object, functions whose code changes
  besides relocations: g_time_of_day none; g_missile_count 2 (world_step, save_image_collect); g_level 4 (rest_blocked,
  save_image_collect, game_menu, story_check_seed_puzzle); g_party_facing 5 (save_image_collect, spell_cast,
  floor_item_drop, story_gather_relics_scene, main).  Done: `struct game_vars g_vars` with time_of_day
  (src/game/gvars.c); the other three wait for save_image_collect's test (save4, the parallel pass 4.A1b's).
- *The g_view split (group 3).*  g_head {msg_text, monsters} | g_view {scale_table, columns} | g_game {floor_items,
  tiles, level_map, party, quest_flags}, three files linked one behind the other (ghead.c, engine/view/viewst.c,
  state.c): B201 and B203 are adjacent.txt pairs across the objects (22 pairs KEPT), no test changes; 26 C files
  (gh->monsters, gh->msg_text, gv->columns).  One function changes: sintab_load (two objects in one loop).
- *pf_dos_print (group 4).*  Both programs: the string goes to the DOS call as the pragma's argument in edx - the
  byte-coded load from the frame slot and CODE.2's `modify [esp]` are gone; CODE.2's parameter is `char *` as CODE.1's.
- *Functions on list 4.A1c.txt* (7, each tested first, review and mutation record in the commit before the change):
  automap_note_mode, automap_delete_note_mode, res_load_game_data, sintab_load (rule 2a parts), chargen_keep_or_delete
  (lane 4.G1's block, first entry), pf_dos_print x 2 (new blocks, with a device line).  Mutation: all killed.  Records
  rerun because their tests' files changed: comb2 (6), lev1 (4), shade (2), numbers as in the blocks (level_enter's
  record is now of today's code, 16 jumps).
- *Left, with the reason.*  (a) **The THAC0 table** (g_thac0_table / _div0 / _rest): its real extent ends with the first
  byte of g_str_hit_adj, whose 25th entry is the first byte of g_str_dmg_adj; advance_thac0 with class code -1 (class
  slot 1 empty, slot 2 used: comb2's seeded members) reads thac0[-1], the last bytes of g_class_hit_die, and the hit die
  of class -1 is the last byte of g_con_hp_bonus - so the object is the whole run from g_item_charges to the end of
  g_str_dmg_adj (the part from g_class_hit_die on was built: every function equivalent), and t_crule.c / t_comb2.c define g_str_dmg_adj
  themselves (T_STATEDEF4, zeroed at the start, 15 records) while svgame1 / svgame4 span g_item_charges:g_con_hp_bonus
  (save4: pass 4.A1b's).  (b) g_level, g_party_facing, g_missile_count (above).  (c) The assembler moves:
  pf_video_set_plane_mask and view_draw_scaled_sprite are not relocation-only (lane 4.M1's finding stands: the helpers
  behind / beside them are reached by relative calls without a fixup).  (d) CODE.1's g_age_base / _dice_count /
  _dice_sides and g_race_ability_min_max / _max are cut the same way (seen, not on this pass's list).
- *Marks* (`make phase4-status`, before -> after): standin-view 19 -> 17, standin-tie 3 -> 2,
  standin-other 6 -> 4, name-view 18 -> 16; standin-cast 1, standin-align 1, multitype 31, packing 1, ptr-int 28 unchanged;
  total 506 -> 499.  Gate b4 equivalent: CODE1 409 -> 407, CODE2 726 -> 725 (the seven listed functions less the four
  already on earlier lists).
- *Gates* at the last commit: see the lane report (make gates J=4).  Original defects: B1060 (B1061-B1079 unused).

**Status: 4.A1d (branch `refactor-4a1c`): the two second passes merged; of the lane's leftovers the facing and the
missile count, the rule tables of both programs, the fakes' fillers and the items3 case are done - g_level and the
sheet modes are measured and left.**
- *The merge of 4.A1b (refactor-int 1b8571a) into 4.A1c.*  19 conflicts: both Status paragraphs; both passes' state
  structs at the tail of include/c2state.h (c2stchk.h and statemap.txt regenerated); c2world.h's two guards;
  adjacent.txt (the mouse record's B400 pairs gone, 4.A1c's notes kept: 18 pairs); save_image_collect,
  automap_note_mode, automap_delete_note_mode and spellpanel_draw with the members of both passes (the g_spell_list
  view line gone); the review lines of both passes in t_amap3.c and t_ldr1.c; the eight conflicting records run again
  on the merged tree with the numbers of the blocks.  Compared with builds of both parents through the state maps
  (worktree build/a1d/cmp.py): against 4.A1c's build the functions of 4.A1b differ, against 4.A1b's those of 4.A1c;
  one function differs from both, automap_note_mode (pointer members and button record together give a third
  register allocation: amap3 ok on the reference, the phase 3 build and modular, 12 of 12 mutants killed on the merged
  code).  automap_delete_note_mode is the code of both parents and res_load_game_data that of 4.A1b: two entries of
  one function on parallel lines of history fail rule 2a point 3, so their lines left 4.A1c.txt and those of 4.A1.txt
  stand (the blocks keep both passes' lines and say so).  make gates green on the merge commit (474 entries).
- *g_vars (group a).*  g_party_facing and g_missile_count are gvr->party_facing, gvr->missile_count.  Eight CODE.2
  functions differ from the build before: world_step, spell_cast, floor_item_drop, story_gather_relics_scene,
  game_main_loop (rule 2a), main (first entry, world1), combat_monster_strike (made in phase 4, on no list) and
  save_image_collect, which is the phase 3 build's code again - its line left 4.A1.txt.  **g_level is not moved**: it
  lies directly behind the plane mask tables g_sintab_block_a_part, which the wall drawing (assembler, no bound on
  the run length) reads past into g_level and the SINTAB parameters behind it (B161, an adjacent.txt pair); a member
  of g_vars elsewhere would change what that read reaches, and g_vars cannot lie there (a state object has its own
  definitions file, and the bytes behind g_level must stay the parameters).
- *The rule tables (group b).*  CODE.2's data from g_item_charges to the end of g_str_dmg_adj is the head of
  struct combat_tables in the original order (item_charges[15], con_hp_bonus[2][19], class_hit_die[6], thac0[6],
  str_hit_adj[25], str_dmg_adj[25], a third 25-entry table without a user), the users read the members; the same code
  but for res_load_game_data (the declarations ahead of it).  **B149 is withdrawn**: the charge table has 15 entries
  (15 bytes of 12; the constitution table behind it is two rows of 19 from the score 1, its label one byte ahead), so
  the save file's 15 bytes are the table - the Total line of original-bugs.md counts it out.  New: B1061
  (advance_thac0: thac0[-1] for an empty class slot) and B1062 (party_award_xp / advance_gain_level_hp: the hit die
  class_hit_die[-1]), both reached by comb2's seeded members and shown by answering the read otherwise (comb2 DIFF);
  the three tables stay in the original order with the defect at the member.  Test side: a state member carries the
  image's content where the reference's run of seven tests had a zero data stub (the charges; svgame1 / svgame4's span) -
  their drivers zero those bytes at the start in the working tree's configuration (no expected line changes);
  T_STATEDEF4 at the two fixtures of g_str_dmg_adj.  35 records rerun; three were of code older than today's
  (party_armour_class 14 of 18, member_hand_can_attack 7 of 7, member_hand_usable 62 of 62: today's line in the blocks).
- *CODE.1 (group d).*  g_chargen_rules gains race_ability[6][6] (g_race_ability_min_max / _max), age[6] (g_age_base /
  _dice_count / _dice_sides and the first byte of g_dex_ac_adjust) and dex_ac_adjust[19] (the label one byte ahead, as
  the constitution table's); one function changes, chargen_roll_age (rule 2a); no test file changes.
- *The fakes (group e).*  irq_c1.c, mouse_c1.c, irq_c2.c, mouse_c2.c no longer define the five deleted fillers; one
  record was keyed by them (world1 main, rerun).
- *items3 (group f).*  The survivor +0x888 of item_use_hand is the node of item 0x7c (checked in the object); a case with
  a monster of type 0x3b on a cell in view, two expected lines added from the reference, the record 75 of 75.
- *Left, with what was measured.*  (a) **g_member_sheet_mode .. _3** as pnl->member_sheet_mode[4] (worktree
  build/a1d/c-measure.patch): one function changes (save_read, listed), but item and inv2 DIFF (1049 and 29 lines) - both
  drivers take the module's data region as memory (memcpy between the bounds of t_region, a save / restore of the
  region, offsets of the differing bytes in a CRC), which a region read through a view (the runner's answer to a member
  that left the file) cannot give; neither route named for it fits: a state object defined inside
  inventory_data.c is not supported (the runner and relink.py replace a state object's defining object, which must
  hold nothing else), and testrun.fill_gaps writes fillers into gaps that are there (the objects behind the four ints
  move up).  It needs the two drivers written against the view (a region copy / restore service of tests/t.c; 13 + 8
  records) or the runner taught a state object inside a module's data file.  (b) g_level (above).  (c) What the earlier
  passes left: the assembler moves, B098 / B163, the remaining view marks of the lane's files.
- *Numbers.*  List 4.A1d.txt: 8 functions (CODE.2 7, CODE.1 1), each tested first with its part and record in the
  commit before the change; 4.A1.txt 17, 4.A1c.txt 5 lines.  Gate b4 equivalent: CODE1 407, CODE2 725 (as after the
  merge: main left the set, save_image_collect came back).  adjacent.txt 18 -> 17 pairs.  Marks (`make phase4-status`)
  after the merge and now: standin-view 9, standin-tie 2, standin-cast 1, standin-align 1, standin-other 3, name-view 5,
  total 448 - no counted mark was in the groups done (the sheet modes hold one view and one name view).  Original
  defects: B1061, B1062 added, B149 withdrawn (192 entries); B1063-B1079 unused.  docs/refactor/phase4-work.csv and
  standins.csv regenerated.
- *Gates* at the last commit: see the lane report (make gates J=6).


**Status: 4.X1 / Phase 4 exit (branch `refactor-4x1`; 2026-12-01).  The tag `phase4` is not set: this paragraph is
the exit statement for the owner's decision.**
- *Checker (T1).*  A mutation record carries the key of the code it mutated (`code`: SHA-1 of the function's object
  bytes in the record's configuration, relocated fields zeroed, relocations normalised as gate b4 does;
  testrun.code_key) and `make phase4-check` drops a record whose key is not that of today's build - strict, the
  gates' mode: the entry fails (phase4-rules section 2 step 4 and 2a; self-check with two negative cases in every
  run).  The 211 records of CONFIG=reference were keyed from the reference build (it does not change); the 170
  modular ones were run again on today's build (about two hours).  Seven numbers differed from the blocks because
  the functions had been changed after their runs (story_event_dispatch 135 -> 3, container_put_item 23 -> 1,
  item_armour_ac_value 4 -> 1 - a record without an entry -, automap_edit_note 18 -> 13, automap_load_level 7 -> 8, options_drag_distancing 5 -> 4,
  rest_party 20 -> 21: all killed) and three functions had their survivors at other offsets (checked in the object):
  today's lines are added to the nine blocks.  No new survivor.  A weakness that remains, by design of the
  procedure: a record of CONFIG=reference is of the code before the first change, so a function with only such a
  record can change again unseen by b4 (it is listed) and by the key - every change of this lane was therefore also
  compared function by function with the build before (code keys of every object; worktree build/x1/keysnap.py, not
  committed: a candidate for a gate).  The function extents are the object's symbols: save_read's body lies in the
  extent of save_update_fixture_flag (the original compiler put the entry elsewhere), as its block says.
- *Marks (T2)* - `make phase4-status`, before -> after: standin-view 9 -> 0, standin-align 1 -> 0, standin-other
  3 -> 0, name-view 5 -> 0, incomplete-array 2 -> 0, packing 1 -> 0, libc-decl 12 -> 0, ptr-int 28 -> 19,
  standin-tie 2, standin-cast 1 unchanged; `grep STANDIN` over src/ and include/: 24 -> 3 lines (mouse.c), plus the
  word UNDERSTANDING in a text table and one README row.  Done with every function's code unchanged (views and stand-ins
  that were members already: the draw entry's members, struct click_box, the party record's members, struct cell_object in move.c
  with script_leave named, the shared monster / fixture records in move.c, records.h's MTYPE_WORD_31 for cast.c's
  own copy, CODE.1's g_draw_page as an int and gfx_draw_image's picture as a pointer, the item icon base as a
  scalar member, the compass cache word by name in the C reference; the state checks through offsetof; the own
  library declarations replaced by headers; the DOS-typed declarations of c1pf.h / c2pf.h in backend-only headers
  c1pfdos.h / c2pfdos.h).  Done under the procedure (list 4.X1.txt, 4 entries, all rule 2a, tests first): ui_msgbox
  (locals by kind), main (the start position as 16.16 values; the view through the level header's neighbours is
  gone), party_teleport (the empty if deleted), save_read with **g_member_sheet_mode .. _3 as
  pnl->member_sheet_mode[4]** - item and inv2 now read their module's data region through a region service of the
  test side (tests/tregio.c: size, get, put, offset, base; a file of its own because tests/t.c is in every test's
  key), expected files unchanged, their 21 records run again with the numbers they had.  Reworded, not removed
  (**for the owner's review**): B009 (res_init_read_entry reads over its file parameter) and B154 (the wall
  drawing's slot in the C reference) are registered defect pins that carried the word STANDIN; struct
  inventory_messages is the original's one object of two pointers.
- *The inventory's scope rule (T2; for the owner's review).*  `make phase4-status` now gives every mark a scope
  (phase4-rules section 8 "Platform code by design"; phase4work.scope_of, self-checked): **open 44** - the exit
  number, from 448 marks counted without the rule (108 of them open by the rule at the start) -, **dos 341**
  (inline-pragma 32, absolute-address 7, ptr-int 8, dos-construct 294: the DOS backend src/platform/dos, AIL's
  loader, the backend-only headers) and **cref 20** (port access and video addresses in the C references of
  assembler routines: engine/gfx/misc.c, scaleblt.c, engine/view/raycast.c, sprscale.c - phase 5, decision 6).
- *What is open (44), and where it belongs.*  (1) **mouse.c, 3 stand-ins** (CODE.1 / CODE.2 pf_mouse_reset,
  pf_mouse_read_status, CODE.1 pf_mouse_set_pos / _set_range_x / _set_range_y): the int 33h pragmas move the driver's
  registers to frame slots by byte-coded instructions, so the locals' order and the short casts are part of the
  code.  Removable inside phase 4 (pragmas with `parm` / `value` registers; seven device functions without a list
  entry: review blocks with a device line, reference mutation on mouse3 / mlib2, test-slow) but not done by this
  lane (lane 4.D left them "until phase 5 replaces the pragma"); 11 of the 13 remaining -wx warnings of the original
  compilers are theirs.  **Owner: do it in a lane 4.X1b before the tag, or accept it as phase 5's DOS backend work.**
  (2) **dos-construct 30 above the interface**: the fake backend's handler definitions (irq_c1.c 6, irq_c2.c 14:
  `__interrupt __far`, called by the test side's interrupt frames - the fake is a DOS program until phase 5's host
  build); c1ail.h / c2ail.h 4 (`__far` buffers of AIL's API, included by engine, res and core files: pf_audio.h,
  phase 5); sys_init of both programs calls `_harderr(pf_critical_error_handler)` itself (<dos.h> in
  engine/core/sys.c 2, the handler's `__far` prototype in c1pf.h / c2pf.h 4, the two gcc32 warnings): a
  pf_critical_error_install is a procedure-sized change, but no test sees the handler installed - it needs that test
  first.  (3) **ptr-int 11**: engine/view/raycast.c 6 and engine/gfx/misc.c 1 (video and SINTAB addresses as
  integers in C references), res/sprite.c 4 (the sprite set handed to the LZSS unpacker as int; the unpacker is
  assembler with a C reference): the 64-bit step of phase 5 (64-bit last).
- *Not counted by any class, stated so that "natural C" is not overclaimed.*  120 casts of an object's address to
  another pointer type remain above the platform (game 104, engine 15, res 1; `(T *)&object` outside comments): the
  map's words as struct map_cell, 16.16 positions by halves, the flag words and overlapping fields of file-format
  records (records.h MTYPE_WORD_31, MTYPE_GROWL, MONSTER_FLAG_WORD), per-function record views of files no lane
  rewrote completely.  The exit criterion "no cast view" is met for the classes the inventory counts (marked views,
  name views, cross-object arithmetic: 0), not for these.
- *Packing.*  No struct depends on -zp1 without saying so (packing 1 -> 0: struct spell_fx_anim).  The packed state
  structs of 4.A1 - 4.A1d (video_state, combat_tables, pointer_state; CODE.1's chargen state and rules) are packed
  because their members stand at the original's addresses (odd offsets), which gates b / b4 compare through the
  state map (members must cover the object without a gap); B1061 and B1062 read across members of combat_tables.
  They do not hurt the 32-bit host build (gcc honours the pragma; the 90 host units pass).  For 64-bit they are
  no obstacle of their own (a state object with pointer members - CODE.1's chargen state has some - changes its
  layout there anyway), but they are in-memory state, not file formats: once gates b / b4 are retired (phase 5), drop the pragma there and keep it for records.h / world.h.
- *Warnings (T3).*  `make warn`, baseline -> now: **wcc-orig 105 -> 13 warnings** (CODE.1 mouse.c 11: the pragma
  stand-ins above; music.c 2: `i` never assigned - the registered defects B022 / B088), **ow2-dos 3 errors -> 0**
  (the selector of _dos_allocmem as void *, the own creat declaration gone), **gcc32-rec 69 -> 2** (_harderr in
  sys.c).  Baseline rewritten (771 rows, counts only lowered).  **Not met: "no warning under Open Watcom 2 -wx".**
  The gate compiles OW2 at -w1 and counts only the probe's portability classes, so it reports 0; the diagnostics
  file lists 96 OW2 warnings at -w1 and 109 at -wx (one-off run): 93 "sign specifier mismatch" of pointer arguments
  (char * / unsigned char * / signed char *: inventory.c 28, chargen.c 17, menu.c 15, book.c 8, msgbox.c 4, eleven
  files with 3 or fewer), 3 constant comparisons, and at -wx the 13 above.  Code-neutral to fix (prototypes and
  casts), mechanical, phase 5's first step (OW2); counting class `other` in the gate would raise the baseline, so
  it is the owner's call.
- *Leftovers (T4).*  **g_level** stays a global: B161's read has no bound on the run length and reaches g_level,
  the SINTAB parameters, the movement intents, the scratch block and the head of g_sintab_table_400 - 16 objects
  of three layers; adjacent.txt names them all now (17 -> 32 pairs, gate b), with the defect at the definition.
  One object for them would be a struct across layers and changes four functions (4.A1c's measurement).  **B098 /
  B163** stay pairs: an explicit form puts a res object and a platform object into the keyboard handler's list
  (interrupt-level code).  **CODE.1 g_class_hit_die[9]** is six hit dice and three alignment bytes ahead of
  g_step_table (0x30853 + 6 = 0x30859, the pointers at 0x3085c; CODE.2's twin is [6]); **CODE.2 g_xp_table_head**
  is the element ahead of a table indexed from 1.  Both left: the first needs its names row cut in two, the second
  a state object of its own in inventory_data.c's region (possible now that item / inv2 read the region through
  the service).  **CODE.1 g_rle_left + 1**: verified - the first of the three alignment bytes g_pad_00032879
  (fillers.txt) between the byte and g_rle_ptr; the object holds the compiler's buffer there (today "  /", in the
  phase 3 build "our": source text), no relocation points at it.  **combat_monster_attack_roll** is not deleted:
  the approved rule covers pass-throughs of tag phase3's call map only (phase4check.deleted_check), and it is a rule
  function made in phase 4 with comb2's direct cases.  The two **assembler moves** stay as 4.A1c found them (not
  relocation-only).
- *Coverage (T5).*  The gate: every function that differs from the phase 3 build is on a list with a passing
  strict check (485 entries of 40 lists, 0 failing; 381 mutation records, 3878 of 3969 inverted jumps killed, every
  survivor named in its block).  Gate b4: CODE.1 407 functions and objects equivalent to the phase 3 build, 59
  different (listed); CODE.2 725 equivalent, 266 different.  Made in phase 4 (code symbols of the modular build that
  the phase 3 build has not): CODE.1 16 (5 declared by a test of their own, 11 reached through their callers'
  tests), CODE.2 112 (70 / 42); gone since tag phase3: 16 / 26 (pass-throughs).  Tests: 204 manifest lines (the gate
  table of the lane report gives the units per configuration), 79 host tests (90 units).  Defects: 192 entries,
  none added or withdrawn by this lane (B1063-B1079 unused; Total line untouched).  adjacent.txt: 32 pairs
  (CODE.1 2: B098, B163; CODE.2 30: B161 16, B200 4, B162 2, B098, B163, B201, B202, B203, B204, B210, B260, B330) -
  each a read or store of the original past an object that natural C cannot keep without the neighbour.
  Assembler: 14,420 lines in 9 files; 1,200 db / dw / dd lines inside code segments (instruction encodings:
  vga_modex.asm 492, floor.asm 309, ail.asm 149, scale.asm 101, raycast.asm 71, lzss.asm 39, misc.asm 36,
  mouse_cb.asm 3), 234 in data segments, 54 org lines with an address.
- *Exit criteria of 6.5.*  **Met:** `make test` green in every configuration (lane report); coverage - no
  untested function among those changed (strict check); no multi-type symbol, no marked view, no name view, no
  cross-object arithmetic, no alignment stand-in, no own library declaration, no incomplete array, no implicit
  packing; no error under Open Watcom 2.  **Not met:** (a) 3 STANDIN marks (mouse.c); (b) -wx of the original
  compilers: 13 warnings (11 of (a), 2 registered defects); (c) OW2 -wx: 109 warnings, uncounted by the gate; (d)
  what the header of 6.5 calls natural C beyond the counted classes: the 120 address casts above.  (a) and (b) are
  one lane of an afternoon; (c) is phase 5's first step by its nature; (d) is the size of several stand-in lanes
  and changes code function by function - the owner may tag without it (the tests are the certificate from here)
  or schedule it.
- *What phase 5 gets from tag phase4 (6.6).*  The modular build with its tests and goldens; the strict check with
  code keys; an inventory that separates the DOS backend (341) from open work; OW2 compiling every unit; the host
  suite (90 units, gcc -m32); the C references (82 routines) with their 20 device accesses listed.
- *Gates* at the last commit: see the lane report (make gates J=6).  The slow interrupt tests went DIFF three
  times under gates-quick at J=6 (irqhw CODE.1, irqhw CODE.2, irqauto CODE.2; one per run) and passed every time alone.

**Status: 4.X5 (branch `refactor-4x5`; 2026-12-01): the follow-up of the exit lane.**  What 4.X1 left under "not
met" (a), (b), (c) is done, (d) is counted and partly done; the tag `phase4` is still not set.
- *Stand-ins (T1).*  **`grep STANDIN` over src/ and include/: 3 marks -> 0** (one line left: the word UNDERSTANDING
  in a text table).  The int 33h pragmas of src/platform/dos/mouse.c take and return values in registers: ms_reset
  returns ax and stores bx through a pointer in esi, ms_status stores bx, cx, dx through esi into a struct of three
  shorts, CODE.1's set calls take their arguments in edx / ecx (CODE.2's form).  No byte-coded frame moves, no
  volatile locals, no declaration order to keep, no short casts.  Seven device functions under the procedure (CODE.1
  and CODE.2 pf_mouse_reset, pf_mouse_read_status; CODE.1 pf_mouse_set_pos, _set_range_x, _set_range_y): review blocks
  with a device line, tests first.  New test **mouse4** (both programs): the four calls against a real-mode int 33h
  handler of the test that records ax, cx, dx and the number of calls and answers function 3 with words the case
  sets - mlib2 could record nothing of them.  Mutation: reference runs before, modular runs on the changed code
  (pf_mouse_reset 7 of 7 in both programs, the others 1 of 1).  In CODE.2 pf_mouse_reset the compiler now stores
  g_mouse_swift ahead of g_mouse_button_count (two plain stores of objects no handler reads; said in the block).
  The host shim of the pragmas (tools/port/host/dosshim.c) has the new signatures and answers as a machine without
  a mouse (not installed, no buttons, 0 0) - the zeros the frame slots held there; host test mlib2 is unchanged.
- *Warnings (T2).*  The warn gate has a fourth compiler row, **ow2-wx**: Open Watcom 2 at -wx with every diagnostic
  counted (tools/port/probe.py configuration ow2-wx; the three existing rows unchanged).  Its 259 baseline rows
  started at the counts of that day - 98 warnings in 19 units (109 before the mouse change) - a check added, no
  row raised.  Then **98 -> 5**: the text functions took `signed char *` and nearly every caller hands a `char *`
  (87 "sign specifier mismatch"); they take `char *` now and read the characters as `(signed char)`, the
  original's sign extension said in the code; chargen_swap_bytes takes the `signed char *` its calls pass (6).
  Every function's code key unchanged except CODE.1 text_width, text_width_n, text_draw_string,
  text_draw_string_n (the font pointer is loaded after the character: two loads swapped) - these four went through
  the procedure (blocks in t_text1.c, two null-string cases added, reference and modular runs).  The 5 left are
  registered defects, named at the line: music.c `i` never assigned (B022, B088), combat.c two constant
  comparisons (B055), interact.c one (B139).  Rows, 4.X1 -> now: **wcc-orig 13 -> 2** (music.c, B022 / B088),
  **ow2-dos 0 -> 0**, **gcc32-rec 2 -> 0**, **ow2-wx (109 uncounted) -> 5**; baseline 771 -> 1030 rows, lowered only.
- *Critical-error install (T3).*  sys_init of both programs calls **pf_critical_error_install()**
  (src/platform/dos/criterr.c: `_harderr(pf_critical_error_handler)`); `<dos.h>` left engine/core/sys.c and the
  handler's `__far` prototype moved to the backend-only headers: the 6 dos-construct marks above the interface are
  gone.  New test **herr** (both programs) runs sys_init with the library's real _harderr and sees the handler
  installed: the protected-mode vector of interrupt 24h changes, and an `int 24h` raised by the test with five
  error codes comes back through the library's stub with each code stored and al = 0.  With an empty service herr
  ends without PASSED and sys2 still passes (checked by hand): sys2 alone never saw the install.  sys2 got review
  blocks for sys_init and three cases (mixer.0 .. 2) - CODE.2's jump for device code 0x79 survived on the reference
  because no case saw the mixer's two port writes; the cases lay the index / data pair over the VGA palette ports
  and read the colour back.  sys2's fake follows rule 2b.  The gcc shim of `<dos.h>` (tools/port/include/dos.h)
  declares _harderr, which only a backend file calls now: gcc32-rec sys.c 2 -> 0 without a row raised
  (**for the owner's review**: the alternative keeps two warnings in criterr.c and needs its two rows raised from 0).
- *The code of every listed function (T4).*  `make phase4-check` closes the hole 4.X1 named: for an entry whose
  accepted record is of CONFIG=reference, the function's code key in today's modular build must be the key of
  its line in **link/modular/codekeys.txt** (165 functions; the keys of the build of this day), else the strict
  check fails until a modular mutation run on today's code is on record.  The list is closed against the commit
  that added it (git; nothing outside the repository); self-check with six negative cases in every run.  Shown on
  a real change: a volatile probe put into pf_dos_print passes gate b4 (it is listed) and fails the check.  From
  here every function changed in phase 4 needs a modular run after its change (phase4-rules section 2 step 4).
- *Address casts (T5).*  New inventory class **addr-cast** (`(T *)&object`; a macro holding one counts per use;
  open wherever it lies; self-checked): **144** at the start (game 123, engine 10, res 2, platform/dos 9; 4.X1's
  one-off 120 above the platform was by a rule it did not record - this rule gives 135 there).  **144 -> 85**: 56
  removed with every function's code key unchanged (the party record by its members in damage.c, advance.c,
  use.c - 35, and CHAR_REC of chars.h with its last user; casts to the type the object already has - 18;
  pf_drive_set 2; ui_msgbox CODE.1 1) and 3 under rule 2a (chargen_write_chars, party_init_new: the cleared
  record tail as sizeof - offsetof).  **What remains (85), by reason:** 16.16 positions read or written by halves,
  26 (move.c 20, combat.c 2, rest.c 2, save.c 2: gw->party_x / party_y are long members of the state object; the
  natural form is a 16.16 union member, a type change of the member with every user's text); the flag words laid
  over fields of file-format records, 20 (records.h MONSTER_FLAG_WORD / MTYPE_WORD_31 in cast.c 13, strike.c 3,
  combat.c 3, combrule.c 1); the map's words as struct map_cell, 14 (rest.c 5, automap.c 9); the sound queue's
  five objects as an array of struct SND, 5, and a volatile local handed to a read, 1 (sfx.c); a monster record's
  flag block as struct monster_ai, 1 (combat.c); a forced re-read through a volatile cast, 1 (automap.c: a code
  tie in all but name); byte 0xb of a monster record 2 and an unaligned int in a byte table 1 (load.c); registered
  defect pins, 4 (use.c B210 x 2, gamedata.c B700, initread.c B009 - B009 is with the owner); C references of
  assembler routines, 3 (floor.c 1, raycast.c 2); the DOS backend, 7 (mouse.c 2: the unsigned segment word handed
  to pf_dosmem_alloc's int *, its shift is unsigned; mem.c 2: an unsigned for _dos_allocmem's unsigned short *;
  irq.c 2: memmove of a volatile array; file.c 1: a volatile local).  None of these goes without a change of code or
  of a shared type; they were not forced.
- *Numbers, 4.X1 -> 4.X5* (`make phase4-status`).  Marks: standin-tie 2 -> 0, standin-cast 1 -> 0, addr-cast (not
  counted; 144 by today's rule) -> 85, inline-pragma 32, absolute-address 12, ptr-int 19 unchanged, dos-construct
  339 -> 337.  Scope: **open 44 -> 120** (addr-cast 85, ptr-int 11, dos-construct 24: the fake backend's handlers
  20, c1ail.h / c2ail.h 4) - without the new class it is 44 -> 35; dos 341 -> 345 (dos-construct 294 -> 298: the
  handler prototype in the backend headers, criterr.c); cref 20.  Strict check: 485 -> **500 entries** of 41
  lists (4.X5.txt: 12 lines, 15 entries), 0 failing; mutation records 381 -> 397, 3923 of 4014 inverted jumps
  killed, every survivor named.  Gate b4: CODE.1 407 -> 397 equivalent, 59 -> 69 listed and different; CODE.2
  725 -> 722 / 266 -> 269.  Tests: two more (mouse4, herr: 4 units; units per configuration in the lane report's
  gate table), cases added to sys2 and text1; host tests 79 (90 units) unchanged.  Defects: none registered
  (B1063-B1079 unused).  adjacent.txt: 32 pairs, unchanged.
- *Exit criteria of 6.5 after this lane.*  **Met now:** no STANDIN mark; -wx of the original compilers and of Open
  Watcom 2 clean but for registered defects (2 and 5 warnings), held by the gate; no DOS construct above the
  interface outside the fake backend's handlers and AIL's `__far` buffers (both phase 5, with the owner).
  **Not met:** the 85 address casts above, counted now.  Not acted on (owner's decisions pending): the scope rule
  itself, the three rewordings, the fake backend's handler definitions, c?ail.h, ptr-int, g_level / B161, assembler.
- *Gates* at the last commit: see the lane report (make gates J=6).  gates-quick runs the slow interrupt tests
  beside the others at J=6: irqauto or irqhw went DIFF in four of five runs of this lane and passed every time
  alone (`make test-slow J=1`).

**Phase 4 exit accepted by the owner on 2026-12-01.**  Approved: the scope rule open / dos / cref of
phase4-rules section 8 (exit number 44 at 4.X1; 120 at 4.X5 after the class `addr-cast` was added to the count, 35
without it); the three rewordings without the word STANDIN (B009, B154, `struct inventory_messages`); the tag
`phase4` on the merged state of lane 4.X5.  The open marks listed in "Status: 4.X5" go on into phase 5.


### 6.6 Phase 5 - portability (gate e)

Entry: `phase4`. Steps in the order of 5.10: Open Watcom 2 (DOS; the suite still runs under DOSBox-X); a host build
of everything above the platform interface with the fake backend (the suite runs natively, in seconds, and the
goldens captured under DOSBox-X must match - the first time the tests check the *compiler* rather than a change);
a real modern backend (video surface, input, audio through `pf_audio.h` with an XMIDI player and a VOC mixer
replacing AIL; files; the launcher's role taken over by `app/`); 64-bit. Exit / tag per step: `make test` green on
that configuration. New tests written from here take their goldens from the build of tag `phase4`.
Risks: AIL replacement (sound is tested as a list of requests, not as samples - what the player hears is outside
every gate here), `SINTAB` code blobs, the launcher contract, and everything the fake does not model: a real backend is exercised only by the handler tests of 5.8 (on DOS), the smoke run (5.9) and by play.

**Status: 5.A (branch `refactor-5a` from tag `phase4`; 2026-12-06): Open Watcom 2 for DOS, the first step of 5.10.**
- *The configuration.*  `make OW2=1` builds both programs with Open Watcom 2's native Linux tools (tools/ow2.py;
  build.cfg `WATCOM2`, default /opt/watcom): the 241 C units of link/modular/<PROG>/order.txt (CODE.1 73, CODE.2 168)
  with their own options plus `-bt=dos -zp1` (the original compilers' target and packing, which OW2 does not default
  to), the 12 assembler objects with OW2's wasm, linked by OW2's wlink with OW2's `clib3s.lib` searched in place of the
  174 original library modules the modular link lists, bound with the DOS/4GW Professional loader as before: build/ow2/.
  The whole build takes about a second.  `make test OW2=1` / `make test-slow OW2=1` run the same manifest against the
  same expected files: every test program (drivers, fakes, stubs, fixtures, the relinked game of the integration runs)
  is compiled, assembled and linked by OW2 on the host (the runner's DOS batch lines run through tools/ow2.py session)
  and run under DOSBox-X (work directories build/test-ow2/).  `make gates` has three rows more (build OW2, test OW2,
  test-slow OW2), `make gates-quick` the OW2 build.  Gates a / a' / b / b4 do not apply (5.10); no existing gate or
  configuration changed, `make` without arguments is as before.
- *What OW2 needed.*  Compiling: nothing (phase 4 had removed the probe's 43 errors).  Assembling: `repne movsb` refused
  (ail.asm: the same bytes as `db`), and a `CS:` prefix on every store to a code label under `assume ds:DGROUP` - the
  self-modifying blitters of vga_modex.asm, scale.asm, floor.asm, raycast.asm, ... (a write through CS faults; the first
  integration runs hung): the eight files with that `assume` add `assume ds:FLAT` under `ifdef OW2_WASM`, which only
  tools/ow2.py defines; then OW2's objects equal 10.0a's byte for byte but for 24 register moves of ail.asm encoded with
  the other opcode direction.  Linking: OW2's wlink puts the LE header at the stub's size rounded to 16; ow2.le_at moves
  it behind the stub as the original's wlink does (the loader binds by that distance).  The original compilers' objects
  are unchanged by all of it (gate b PASS, gate b4 0 different, names-check OK).
- *Tests: 234 test runs (unit 211, integration 19, slow 4): 228 pass, 6 listed in tests/ow2-skip.txt.*  What differed
  first (unit 200 of 211 ok, integration 15 of 19 ok after the assembler fix), by class: **(a) the source** - comb2:
  advance_gain_level_hp adds an unassigned `gain` for a class outside 0..5 (B1062's empty slot); the original's
  register holds the caller's new level: **B1063**, made explicit as `default: gain = new_level` (a listed function:
  rule 2a, list link/modular/phase4/5.A.txt; review part and modular run before, today's code 9 of 9 after).  **(b)
  the tests** - cursor, mou3, prn1, mem1 (both programs) did not compile: their fakes of int386 / int386x /
  _dos_allocmem / _dos_freemem use the parameter types of the original headers (tests/include/tlib.h gives each compiler
  its own; mou3's three mutation records run again, same numbers); mem1's malloc fake answered OW2's start-up, which
  allocates before main (the fake now answers from main on); inv1, inv2 read a module's region 16 bytes past its last
  object (the original's padding; OW2 packs the next object's data there): the runner puts 16 zero bytes behind the
  game items of a unit test in this configuration (testrun TPAD); ring1 named an address by OW2's linker marker
  `_End_YI` (relink.layout_free ignores the markers).  **(c) left, in tests/ow2-skip.txt** (a DIFF there is SKIP-OW2
  with its reason, a FAIL stays one, a pass fails as a stale line): strm (both programs: the driver prints the distance
  between two of its own static arrays), spbk1 (a CRC of 8 bytes behind each label pointer, also behind "A"), step1 (the
  script logs the "return value" of the void rest_party: the original's eax), res1 and evict1 (the fakes read block
  lengths from the C library's heap header; OW2's heap rounds otherwise).  Each needs an expected-file or test change
  that is the owner's call (the fakes and drivers concerned are also the evidence of phase-4 entries).
- *Defects:* B1063 registered (193 entries).  Not done here: the host build, SDL3, 64-bit (the next steps of 6.6).

**Status: 5.C (branch `refactor-5c` from 74d6f12; 2026-12-07): the host build with the fake backend, the second step of
5.10.**
- *The configuration.*  `make HOST=1` builds both programs natively for the host, 32-bit (gcc -m32; `HOSTCC=clang`:
  clang -m32), as the integration runs link them: every C object of the IMPL=c build (the C references in place of the
  assembler: the plan's "C on new targets" - only AIL and the assembler mouse callback stubs are left, as stubs that
  end a run if called; with no sound device and the fake mouse the game calls none), the fake backend, the host backend src/platform/host, the test harness's fakes
  (tools/port/hosttest.py --build, tools/port/hostprog.py).  `make test HOST=1 [HOSTCC=clang]` runs every test of the
  manifest that is not slow - 211 unit-test runs and the 19 integration runs - natively against the same expected
  files; tests/host-skip.txt lists what cannot pass, with its verdict (a listed test that passes fails, as
  tests/ow2-skip.txt).  Gate rows `build HOST`, `test HOST`; `build HOST` in gates-quick.  The suite
  takes about 9 minutes (the integration runs most of it: a copy of the game directory per run); no existing
  configuration or gate changed.
- *Compiling.*  All 259 units of src/ compile with gcc -m32 and clang -m32 with the one prefix header
  tools/port/compat.h (port-probe.md section 9: what is shim, what is backend).  The Watcom dialect stays out of the
  sources: the only source change for the host is include/vram.h, the accesses to the VGA window and the BIOS data area
  by the C that draws into the planes and by pf_boot_ticks, which expand to the plain accesses under the original
  compilers (IMPL=c objects `same` by objdiff, gate b / b4 equivalent for file.c).
- *Tests: 230 test runs (unit 211, integration 19): 177 pass natively (unit 162, integration 15), 53 are listed in
  tests/host-skip.txt with their verdict* - DOS 23 (tests of the DOS backend's dealings with DOS, the BIOS, DPMI or the
  hardware: real-mode handlers, interrupt vectors, machine code in the driver, the keyboard controller, the printer
  BIOS), MEM 3 (the expected file holds what lies at address 0), HEAP 2 (res1, evict1: the original library's heap
  headers), REG 2 (step1, time1: a void function's eax), LAY 7 (distances and bytes between objects of the original link;
  fixtures behind an assembler object's data), OPEN 16 (cause not found yet; the first difference is noted).  Before
  the lane the probe built and passed 108 of the 211 unit runs (hosttest.py --all) and no integration run.
  `make test HOST=1 HOSTCC=clang`: 166 pass; 14 runs differ beyond the list (combat1, view1, view2, ac, amap1, items2,
  pal2 x2, invr, amnr, crule1, res2 x2 as FAIL) and step1 passes - clang's own differences are open, no gate row.
- *What the host had to model* (backend services, src/platform/host): the VGA (planes, latches, the four write modes,
  map mask, bit mask, read map, CRTC write protect, DAC, retrace bit, BIOS mode set and query, the BIOS data byte and
  tick), DOS's file services (drives C: D: E:, `\` and case-insensitive names, upper-case creation, text-mode handles,
  read-only attribute, sorted directory search, FCB delete, console print, handle numbering from 5), the mouse driver's
  callback without its machine code; and in the link: the original compilers' data layout (every game object's data in
  the order of the DOS build's map, alignment 1 - the sources' views across objects and the overruns of g_text_buf
  depend on it) and writable literals (B1081).  Test scaffolding (tools/port/host): the DOS run-time as counted no-ops,
  the interrupt flag, the launcher, the fixtures in GNU assembler.
- *What differed first and why* (integration runs): world1 - SAVE.DAT's detect-magic counter overwritten by the
  decoded string 660, an overrun of g_text_buf (B120 family) that lands elsewhere in gcc's data order; view1 - the walk
  turned 2 degrees for 69: `(&g_move_limit)[axis]` read g_monster_dir_rank in gcc's order (Watcom lays the uninitialised
  g_move_limit .. _5 out in the order opposite to their definitions) - both by the map-order layout; view1 also - a
  script line cut at the fake's 160-byte buffer two characters earlier because the host's addresses were longer (the
  map's offsets are now section offsets); step1 - the save slot's stale LEV022.DAT, the FCB delete was a no-op; dlg2 -
  the text wrapper writing into a literal (B1081); svgame3 - handle numbers 4 for 5.  Test side: four drivers / fakes
  read address 0 or carried Watcom-only C (commit 6d059db1).
- *After the merge of lanes 5.B / 5.D:* step1, time1, spbk1 (5.B: the tests no longer print implementation values)
  and res1 pass natively; res1 also needed its fake's `struct fk_rec` to name all 16 bits of the bit-field word (gcc
  packs `loaded` into the word's second byte when only 5 bits are named, Watcom puts it behind the word; the game's
  struct res_entry names all 16) - tests/fake/script/prog_c2.c, evict_c2.c, the DOS output unchanged.  The host process
  gets the DOS runs' 32 MB as its data limit and one brk heap (tools/port/host/launch.c), and the test side is compiled
  with -fno-builtin-malloc (gcc folded evict_c2.c's `while (malloc(n) != 0)` into an endless loop); evict1 still differs
  (HEAP: the game's allocation after `res limit` fails with glibc's heap).  strm is MEM now (a null set pointer of the
  driver's allocator).  tests/host-skip.txt: 49 lines (DOS 23, MEM 5, HEAP 1, LAY 4, OPEN 16); make test HOST=1:
  181 ok, 49 SKIP-HOST.
- *Defects:* B1080 (a null slot list written to the save file from address 0), B1081 (the text wrapper writes into
  string literals); 196 entries with 5.B's B1064.  Not done here: the OPEN lines of tests/host-skip.txt (their cause), SDL3, the audio
  replacement, 64-bit.
**Status: 5.B (branch `refactor-5b` from 5.A; 2026-12-06): the Open Watcom 2 skips gone, the key chain tested end to end.**
- *tests/ow2-skip.txt is empty* (the mechanism stays).  Each of the six runs printed a value the C implementation decides;
  the tests now print what they are about, expected files regenerated from the reference, every changed line the
  removed value: strm (both programs) the destination of gfx_get_block as its offset inside the driver's buffer, not
  the distance between two of the driver's statics (12621 / 12622 -> 8 / 9); spbk1 the CRC of each label's own
  characters, not of 8 bytes from its pointer (the six text-crc values are now the CRC-32 of the labels the line
  prints); the script fake's `call` logs no result for a function named by a script line `void SYM` (read with the
  script, no event): the "returned" line of every void game function the scripts call is gone - step1's rest_party
  (16389: the original's eax) and, the same value class, res1 2, combat1 4, curs2 6, levels1 33, levels2 65, rstep1 1,
  ring1 1, time1 4, view1 6 lines (they passed under OW2 by chance); res1 / evict1 take a resource block's length from
  the resource file as its loader computes it, not from the C library's heap header (each `(Z)` grows by the 5..16
  bytes the header reading cut off, the CRC covers the whole block; a side-by-side run of the reference gave the old
  6739 lines from the old reading and the new ones from the new); evict1's resident map after the memory limit
  states the relation - the unlocked resident entries are the newest of the group, loaded = resident, the locked
  entries with their index CRC - without the number of blocks that fit, which is the library's heap (OW2 keeps 971
  of group 3 where 10.0a keeps 999); evicting only on a failed allocation, one LRU entry at a time, stays the unit
  tests' (mem1, res2).  Mutation records of strm, spbk1, world1, script run again: the same counts.
- *keych* (slow, both programs): the real keyboard handler with IRQ1 unmasked, each scan code put into the controller
  with command D2h, so that IRQ1 runs the handler; the keys read through eng_next_event -> pf_input_poll ->
  pf_key_peek / pf_key_wait -> g_kbd_code_table, PEEK and WAIT logged: letters, digits, Backspace, Enter, a shifted
  key, keypad and grey cursor keys held (repeated peeks, typematic repeat), keys released before they are taken
  (lost; a held cursor key comes back), a WAIT that blocks until the key arrives, every index 0..88 of the table
  (89 of 89 agree).  On the reference (no eng_next_event) the driver makes the event from pf_key_peek / pf_key_wait
  (rule 2b).  kbd_on_key's mutation run with it: 17 of 17 / 18 of 18.
- *Defects:* B1064 registered (194 entries): a press code 0x59..0x80 (0x80 counts as a press) indexes the key code
  table behind its 89 entries - the Windows and menu keys arrive as 5B..5D; what the reference images hold there is
  listed.  Pinned, not probed.
- *Inventories:* phase4-work.csv (keych added to the irq rows), standins.csv (no marker left: unchanged) and
  port-probe.csv regenerated (last written by the phase 5 probe before phase 4: now 259 units ok for gcc32 / clang32 /
  ow2-dos, gcc64 5 errors and 7 warnings; port-probe.md keeps the probe's account of its day).

**Accepted by the owner on 2026-12-06 (lane 5.B):** the count of blocks left loaded in evict1 is no longer
checked (a joint value of the program and the C library's heap), and the "returned" lines of void functions are
gone from the integration scripts (step1 and nine more tests).

**Status: 5.D (branch `refactor-5d` from tag `phase5a`; 2026-12-07): the portable audio engine, without SDL.**
- *What.*  host/platform/audio (C99, prefix `pfa_`; one C++ file, the ymfm wrapper): what the game's AIL/32 drivers do,
  as a library with all state in one context and a pull renderer (`pfa_render`: signed 16-bit stereo at the rate of
  the configuration).  The XMIDI driver shell (pfa_seq.c: 8 sequence handles, the 120 Hz service, the tempo DDA, the
  32-entry note queue with durations, FOR / NEXT, branches, channel lock / protect, callbacks, volume / tempo ramps in
  ms, the logged controllers released on stop / end and re-sent on resume, beat / bar counts), the Ad Lib-class FM
  driver model (pfa_fm.c: 16 / 20 voice slots on 9 / 18 voices, circular voice assignment, stealing by priority,
  the 3584-byte LRU timbre cache, the level / pitch / vibrato / pan register arithmetic, the rhythm channel, sustain),
  the OPL2 (ymfm::ym3812) or OPL3 (ymfm::ymf262) chip, the VOC player of the digital drivers (pfa_voc.c: blocks 1, 2,
  3, 4, 6 / 7, 8; status STOPPED / PLAYING / DONE as AIL's) and the parsers (XMIDI, the timbre library SAMPLE.AD,
  VOC).  The calls are AIL's driver functions (start / stop / resume / status / volume / tempo of a sequence, timbre
  request / install, play / start / stop / status of a VOC), so a backend maps the game's `ail_*` calls one to one.
  ymfm is vendored unchanged under src/thirdparty/ymfm (BSD-3-Clause, commit recorded in VENDOR.txt).
- *Why host/ and not src/.*  Every `.c` under src/ is a fragment of CODE.1 or CODE.2 for tools/fragments.py (and the
  build, the probe, phase4work ... through it): an unmarked file stops `make`.  The engine belongs to neither DOS
  program; moving it into src/ needs a rule there (an owner / integrator decision, see the lane report).
- *Sources of the behaviour.*  The AIL 2.14 release of John Miles (public domain since 26 May 2000; read from a mirror,
  nothing copied): XMIDI.ASM, YAMAHA.INC, DMASOUND.ASM; the code is written from what they do, procedure by procedure.
  Checked against the game's drivers on the local copy: the frequency, octave, velocity, operator / voice, 4-op and
  controller-default tables of YAMAHA.INC / XMIDI.ASM are byte for byte in A32ADLIB / A32SBFM / A32SP1FM / A32SP2FM /
  A32PASFM / A32PASOP / A32ALGFM.DLL (also the copyright string and DEF_TC_SIZE 3584); the VOC block dispatch of
  A32SBDG / A32SBPDG / A32PASDG / A32ALGDG.DLL is AIL's (types 1..8, everything else skipped).  The control flow of
  the 32-bit drivers was not disassembled: that they port XMIDI.ASM / YAMAHA.INC 1:1 is inferred from the tables.
- *Found on the way.*  The game's effect 64 (RES6) is a VOC 1.20 file whose only block is type 9: every digital driver
  of the game skips it, the original plays silence (`voc_block9` plays it; default off).  `ail_register_sound_buffer`
  of src/thirdparty/ail/ail.asm is driver function 0x7b = AIL's play_VOC_file (name only; not changed here).  AIL
  leaves the notes still queued at a sequence's end sounding: no file of the game has such notes (counted: 0).
- *Tests: `make audio-test` (row `audio-test` of `make gates`).*  Four native builds (gcc / clang, -m32 / -m64; C99
  `-Wall -Wextra -pedantic -Werror`, the wrapper -Werror, ymfm -Werror minus its two warning kinds); their outputs must
  be identical.  t_audio (85 checks, inputs made in the test, expectations written by hand with their derivation in
  comments): parsers (XMIDI, GTL, VOC), the sequencer's message log (S1: notes with durations, a FOR / NEXT loop, the
  end; tempo 50 %; release while playing; a volume ramp step by step; stop / resume; a branch; lock / release of a
  channel), the timbre cache (requests, LRU, protection), the FM model's register writes (reset, a note of a known
  timbre: 13 writes, note off, a second note on the next voice with the pitch wheel, a volume change; OPL3 pan bits),
  voice stealing, the mixer sample by sample (rates, repeat loop, silence, markers, stop / restart, the stereo law),
  PCM determinism (hash, 120 services per second at 22050 / 44100 / 48000 Hz, comparable energy).  t_audio_replay:
  the 239 cases of AIL call lists in tests/expected/code2/snd.txt (843 audio requests) replayed into the engine with
  a hand-made song group and sample: requests -> answers + PCM hash, pinned in tests/audio/expected/.  t_audio_data
  (with GAMEDIR; the speech RES10 read in place from GAMEISO): 248 sequences of RES5 (124 FM, 124 MT-32 / GM) and
  485 samples (RES6 266, RES10 219) parse, have no unsupported event, reach their end (110) or endless loop (138)
  within 30 minutes, find their timbres (SAMPLE.AD: 233), render 6 s on OPL2 and OPL3 without a saturated sample,
  play to DONE in the frames their blocks give; the report (counts, lengths, hashes) is compared with the local
  golden tests/expected-local/audio/gamedata.txt (never committed; `make audio-test UPDATE=1` writes it).
- *Inventory of the game's files.*  Music events: 250844 notes, 55122 controllers, 2183 programs, 1687 pitch wheel,
  52581 channel pressure, 0 sysex, 3551 meta; controllers 1, 7, 10, 11, 64, 116, 117, 121 interpreted, 65, 91, 93,
  94 ignored (as by AIL's FM drivers); meta 2f, 51, 58 interpreted, 01, 21, 59 ignored; unsupported: none (the only
  construct not modelled, the indirect controller prefix 115, does not occur).  The FM songs: notes on channels 2..10
  only; ignored there 13643 events (11448 channel pressure, 1115 controllers, 1080 meta).  Samples: block types 0, 1,
  2 and the one type 9; 8-bit unpacked, 11111 Hz (478), 10989 Hz (6), 11025 Hz (the type 9 file).
- *Not done:* SDL3, the wiring into the programs, MT-32 / General MIDI (the alternative songs; A32MT32, the Gravis
  GUSMID32, the Aria A32ARXM), the dual-OPL2 stereo of A32SP1FM / A32PASFM (played as OPL2 mono), TVFX timbres
  (none in the game).

**Status: 5.F (branch `refactor-5f` from bcb828e5; 2026-12-07): the SDL3 backend, CODE.1 and CODE.2 as one program.**
- *What.*  `make SDL=1` builds build/sdl/ravenloft, one native 32-bit program (gcc -m32, SDL 3.4 with its 32-bit
  library) that plays the game from the user's game directory (`--game DIR --cd DIR`, or RAVENLOFT_GAME /
  RAVENLOFT_CD; docs/RUNNING.md): window with integer scaling (square pixels, or `--aspect 4:3`), keyboard, mouse,
  the timer, music (XMIDI on ymfm's OPL3, `--opl2`) and digital effects through the portable audio engine.  Nothing
  of the game's sources changed; the DOS, OW2 and host configurations build and test as before.
- *The shape: a machine below the DOS backend, not a second backend.*  The game keeps its DOS backend
  (src/platform/dos: the interrupt handlers, the key readers, the int 33h calls, the C references of the VGA code) and
  the host backend's models (src/platform/host: VGA, DOS files); src/platform/sdl/machine.c answers what that code
  asks of the hardware, BIOS, DOS extender and mouse driver - a software interrupt flag (the `_disable` / `_enable` /
  flag pragmas), the vector table of `_dos_setvect`, interrupts serviced on the game's thread whenever IF is set (real
  time: a signal to the game's thread interrupts it wherever it is, as the hardware does; deferred to the next sti
  while IF is clear), the PIT at the BIOS divisor 65536 (1193182 / 65536 = 18.2065 Hz: the rate the game's
  pf_irq_timer_handler sees - the game installs its handler before AIL, and AIL's ISR hands the old INT 8 handler the
  BIOS rate through its system timer slot, src/thirdparty/ail/ail.asm), ports 60h / 61h / 20h, the BIOS tick 40:6Ch,
  the int 33h driver (functions 0, 3, 4, 7, 8, 0Bh, 0Ch; 53C1h answered "no SWIFT"), DPMI 0100h / 0101h / 0006h /
  0300h with a real conventional-memory arena mapped at 10000h..9FFFFh (segment << 4 is the block's address, as under
  DOS/4GW), the retrace bit at 70 Hz of wall time.  So keys reach kbd_on_key through the game's own IRQ 1 handler
  (port 60h: scan code set 1 with E0 / E1 prefixes, make and break; SDL's key repeat as typematic repeat), the mouse
  reaches mouse_on_event through the driver's callback (the game's callback stub: glue.c -> mousecb.c), the tick
  reaches clock_on_tick through pf_irq_timer_handler.  The SDL front end (sdl.c, audio.c) runs on the main thread and
  feeds the machine; the game runs on its own thread.  The mouse: the pointer's place in the picture is mapped onto
  the range the program set (0..27Eh x 0..C7h at the start, x 0..18Fh for the 400-line cursor), its motion counted
  as mickeys (8 / 8, 16 / 8).
- *The merge.*  tools/port/sdlprog.py builds each program as the host integration runs do (IMPL=c objects, names
  translated back, data in the DOS map's order, assembler data and state objects from the reference image), links
  its objects into one relocatable object (ld -r; all data in one section .pfprogN between __pfprogN_data_start /
  _end), renames in it main -> pfprogN_main, exit -> pfm_prog_exit, the AIL entries -> the adapter's, and makes every
  other symbol local (objcopy -G); before that, the calls of pf_ticks, pf_input_poll, pf_key_pending / _peek / _wait,
  pf_key_take_space outside the DOS backend go to the glue (src/platform/sdl/glue.c, compiled per program with its
  names).  src/app/sdl/main.c is R.EXE's contract, read from the launcher of the release: a zero 256-byte block whose
  address is the argument, WORK and AUTOMAPS made, CODE.2 first, its exit 10 runs CODE.1, whose 10 runs CODE.2 again,
  CODE.2's 12 deletes CHARS and runs CODE.2, any other code ends (CHARS deleted).  A run (prog.c) restores the
  program's data block as it was before its first run, resets the machine (vectors, mouse driver, DOS memory) and
  traps exit (also inside a handler); a program's heap is not given back, a file it leaves open stays open.  The block
  gets this program's sound configuration (FM music A32SP2FM / A32SBFM, digital A32SBDG, music kind 2, the "read"
  flags) unless --sound-cfg.
- *Interface extension: none in pf_*.h.*  The AIL calls stay the game's; ail.c defines them (pfsdl_ail_*, linked in
  place of each program's AIL entries) one to one on pfa_*; register_driver: digital first when the block has a
  digital driver, then music; XMIDI and VOC extents from the IFF chunks / the DOS block; every call under the audio
  lock with IF clear; SDL's audio thread renders under the same lock.  What a pf_audio.h at the AIL level would need
  (if the owner wants the game to call it instead of ail_*): startup / shutdown, register / release / describe /
  detect / init driver, state table size, default timbre cache size, define timbre cache, register / release
  sequence, timbre request / install, start / stop / resume sequence, sequence status / volume, set sequence volume /
  tempo, format VOC, play VOC (register_sound_buffer), start / stop / status of digital playback, and CODE.2's driver
  loader - 27 calls, each a thin wrapper of the AIL entry on DOS.
- *Tool change.*  tools/fragments.py: a file whose first line is `/* @host */` belongs to neither DOS program (no
  region, not a source of either build; selftest in `check`); names check skips it.  The audio engine moved from
  host/platform/audio to src/platform/audio with that marker (make audio-test unchanged).
  src/platform/host/vga.c: weak hooks pf_machine_in / _out / _bios_tick and pf_vga_scanout (start address, offset,
  max scan line, line compare, DAC); dosfs.c: pf_dosfs_mount.  The host tests see no difference.
- *Tests: `make sdl-test` (rows `build SDL`, `sdl-test` of `make gates`; gates-quick: build SDL and the unit tests).*
  tests/sdl/t_sdl.c, 298 checks, no SDL library, every expected value by hand: the key table (every key the game
  reads and its grey twin, E0 / E1 sequences, break = make | 80h for every key, no two keys alike), the mouse
  mapping (every driver position of both ranges through the window and back for 7 window sizes), the PIT period,
  the VGA picture with exact pixels (mode X, double scan, start address, split screen, DAC scaling, ARGB, the screen
  CRCs), the machine (IF deferral, vectors, int 33h functions, DPMI 0300h / 0100h / 0101h / 0006h, program reset),
  DOS names on a mounted drive, the adapter's call log on the engine (sequence to DONE, VOC to DONE).
  End to end (with the game data; headless, SDL_VIDEODRIVER / SDL_AUDIODRIVER dummy, lock step: every read of the
  tick counter one timer interrupt, as the fake's virtual clock; the input as SDL events at the service points;
  the script made from the fake runs' FAKE.LOG with the virtual clock of every event, set at its delivery):
  `chars` CODE.1 alone with chars1's input: exit 0a, CHARS 2336 bytes crc beb74de6 = the fake run = chars1's
  expected file; `sdl1` the merged program through R.EXE's sequence: CODE.2 without CHARS (title menu, "create
  characters", 0a), CODE.1 (chars1's input; CHARS as above, 0a), CODE.2 with that CHARS (start-up messages, the shown
  page at the main loop: its four plane CRCs equal the fake's `screen`, exit 61 at the script's end); exit codes,
  CHARS and the screen compared with the fake runs of the same script (made natively, tools/port/hostprog.py; each
  with the launcher block the previous one left).  Audio: no request in these runs (no sound device, as in the
  integration runs); a real-time run with the default configuration plays (RAVENLOFT_AIL_TRACE: drivers registered,
  a sequence with its timbres started, effects started).
- *Open.*  (1) After the start screen, a step forward differs from the fake: by the keypad the fake keyboard has no
  held-key list and no move intent (pf_key_is_down answers 0; the real handler drives both); by the movement pad
  (click 305 158) the fake reaches the click after 1539 reads of the clock, the SDL program after 3587, and the
  page differs - cause not found; not compared (tests/sdl/game1.txt).  (2) Interrupt delivery uses POSIX signals
  (Linux); another host needs its own way of interrupting the game's thread.  (3) The build needs the reference
  image (`make reference`) for the assembler modules' data and the state objects, as the host build does.  (4) The
  heap of each program run is not freed.  (5) MT-32 / General MIDI configurations play their songs on FM
  (`--sound-cfg` only).  (6) clang (`--cc=clang`) not tried.  64-bit: not here (last, by decision).

**Status: 5.E (branch `refactor-5e` from bcb828e5; 2026-12-07): the host skips explained, clang a configuration.**
- *The shared cause: the order of evaluation in the drivers.*  The C language leaves the order of the operands of `|`, `*`,
  `&`, ... and of a call's arguments open; the drivers drew their random inputs (t_rand, t_rand_n) inside such
  expressions, and every compiler draws them in its own order.  The original compiler evaluates a call's arguments right
  to left and of two operands the heavier one first (the operand with the call or the ?: on the right: `x | t_rand_n(3) <<
  1` draws the shift first); gcc -m32 agrees on most arguments, not on many operands; clang evaluates left to right.  Each
  such expression now draws into locals, one declaration after the other, in the original compiler's order - the DOS
  output is unchanged (reference and modular runs of every changed driver) and the order no longer depends on the
  compiler: res2 (both programs), comb, mon1, spells, items, spb1 / spb2 (spbcase.c), spl2, vdraw, and for clang amap1,
  amnr, comb, comb2, crule1, invr, items2, mon1, pal2, strm, view2 (pal2 / strm / comb also read a variable that a call
  among the arguments changes: the read is now before or after the call, as the original evaluates it).  Located with
  a scratch tool comparing, per source line, the calls of OW2's wcc386 (the 10.0a order: the OW2 configuration passes
  with the same drivers) and of gcc / clang.
- *The other causes, by class.*  (a) the source: B1082 g_spell_slots declared with 2 elements and used with 8 (spells:
  gcc bounded the clearing loop by the declaration), B1083 g_text_buf declared with 177 bytes and filled with 256 (gcc's
  loop warnings; no test differed) - both declared without a size, the original compilers' objects unchanged (gate b PASS,
  gate b4 0 different); B1084 the unassigned panel row of spell_play_fx (spl2: stays, UNINIT).  (b) the tests: rest1 -
  the stack fill below rest_party (B035) was a static function gcc inlined into main (now `noinline` for gcc / clang);
  comb2 - the driver's g_xp_table_head / g_xp_table (row -1 of B1062) laid out by gcc in the other order (one block in
  GNU assembler for gcc / clang, the declaration as before for the original compiler); amap4 - the work file image of
  400 bytes read 0x7fe bytes into the driver's statics (2400 bytes now); trig1 - the last script's operation read two
  bytes behind the scripts (B180: two defined bytes now); text1 - the font block's bytes ahead of it read by characters
  from 0x80 on (B160: 128 zero bytes in front now); strm - the frame buffer case let the set allocation fail first, and
  res_sprite_load wrote the set header to address 0 (now the second allocation fails, the line is the same); snd - the
  load_song cases left the timbre bank pointer 0 and the directory scan read address 0 (an empty directory now).  (c) the
  host: the program is linked below 16 MB as DOS/4GW loads it (text1: the high byte of a pointer read as a width), the
  unit tests take the publics of an assembler fixture as testrun.py does (spl2, spl3: the stub region), clang does not
  inline the game's functions (a test's fake of a function of a linked object must be called: res2).
- *Expected files* regenerated from the reference only where the driver's input changed, every changed line the value
  the old read of foreign memory gave: amap4 (7 lines: the notes CRC after load.7), trig1 (ui.trig.crc), snd (both
  programs, 9 lines each: bank=0 -> bank=1).  Mutation records of every changed driver run again (124 records, the same
  counts).
- *tests/host-skip.txt*: 49 lines before (DOS 23, MEM 5, HEAP 1, LAY 4, OPEN 16), 30 after (DOS 23, MEM 1: svgame4 B1080, HEAP 1: evict1, LAY 4, UNINIT 1: spl2 B1084) and one line for clang only (ac, OPEN); `make test HOST=1`: 200 ok, 30 SKIP-HOST; clang: 199 ok, 31 SKIP-HOST.
- *clang*: `make all HOST=1 HOSTCC=clang` and `make test HOST=1 HOSTCC=clang` are gate rows (build HOST clang, test HOST
  clang): of the 14 runs that differed under clang beyond the list, 13 now pass (the argument order above; res2 needed the game's
  functions not inlined); ac is open (clang only: the carried weight of ac.4 differs, then a container type -27 is read).
- *Defects:* B1082-B1084 registered (199 entries).
- *Left:* the four LAY runs (an assembler object's whole data segment as one block with the fixture behind it was tried:
  strips then faulted - not done), evict1 (HEAP: natively the run ends right after `res limit`, before its output line;
  not examined further), svgame4 (B1080), spl2 (B1084), ac under clang.

**Status: 5.G (branch `refactor-5g` from 5e29bad4; 2026-12-07): the SDL program beyond the start screen, in real time,
without asynchronous signals, under clang and the sanitizers.**
- *5.F's open point 1 (a step after the start screen differed): two causes, both fixed.*  (a) The lock-step harness
  delivered a CODE.2 click over 8 int 33h status calls; the fake counts 8 calls of the program's pf_mouse_read_status
  *and* of its key peeks (src/platform/fake/irq_c2.c key_peek polls the mouse: the loops that wait on the click ring and
  the keyboard get clicks there), so the movement pad was held 7 main-loop iterations instead of the fake's 3 (3587 /
  1539 reads of the clock: 2048 = 4 iterations of 512 reads).  Now the program's calls of pf_mouse_read_status go to the
  glue (tools/port/sdlprog.py HOOKED, src/platform/sdl/glue.c) and a key peek counts as a poll (script.c PT_POLL /
  PT_PEEK); traced call by call (the callers of every clock read, fake and SDL), the reads then agree.  (b) A phase-4
  regression of the DOS backend: lane 4.A1 took the "unreferenced" filler g_mouse_unused / g_pad_00038a62 out of
  src/platform/dos/mouse_data.c, but mouse_init_cursor / cursor_init read the status record as short[4] ([2] column,
  [3] row): since then every modular build (DOS, OW2, host, SDL) started with the cursor's position read from the row
  and from the object behind, until the first mouse event; the fake mouse has its own record, so no test saw it.  In
  the SDL program the title's first click (before any motion) hovered "intro" and played the film (5.F's title1 passed
  by that detour, after 52280 clock reads; the fake reaches the menu after 11).  The two words are back under their
  phase-3 names (Watcom orders these objects by the names' hash chain; any other name lands elsewhere): the maps have
  the original's offsets again (CODE.2 B0007b7a8 / aa / ac / ae, CODE.1 B00038a60 / 62 / 64 / 66); gate b / b4 PASS,
  the 192 affected tests 236 ok.  Not an original defect: not registered.
- *End-to-end coverage (make sdl-test, e2e 6 scenarios, ~3 min).*  Each new scenario runs R.EXE's sequence (title ->
  character creation (chars1's input) -> the game) in one process and compares with the fake runs of the same input:
  exit codes, CHARS, the shown page's four plane CRCs at every `screen`, and the files the last run names.
  walk1: the movement pad - forward twice, turn left, turn right, strafe left / right, back (8 pages).  inv1: the
  inventory (portrait), the character sheet, back, out by a right click (5 pages, three of them inside the inventory's
  own loop).  save1: a step, quick save (S), a turn, quick load (Shift+R) (5 pages; SAVE00\SAVE.DAT and WORK\SAVE.DAT
  byte for byte).  menu1: the game menu (pointer at the top edge), the mage's spell screen, the load screen, "Load
  Game 1" (3 pages; exit code 01 in both: "Unable to open palette file" after loading the release's quick-start save -
  seen under the fake and on SDL alike, not checked under DOS: open question).  The script learnt what these need:
  `frameto` (the fake's `frames N`, as the absolute iteration count its log gives), shift keys with a key, `auto`
  (the fake mouse's idle count: after 1000 idle polls the script's `screen` runs inside a loop of the game's own, as
  the fake's commands do), one `program` line per run, `end`; the files of the last run (manifest `files=`).
  Not compared, with the reason: the keypad (the fake keyboard has no held-key list and no movement intent: the real
  handler gives Up the intent "kind 3" on the press, the main loop's switch "kind 0" while it is held - the fake
  cannot model it; the DOS build under DOSBox-X with the real handler would be the reference, as keych does for the
  key chain: not built here); the automap (its loop, automap_screen, polls neither the mouse nor the keys: clicks reach
  it only through the driver's callback, which the fake fires only at polls - the fake run and the SDL run both wait for
  ever; the menu's "automap" entry is therefore not in menu1); a fight (no monster near the start; combat1 calls the
  game's functions directly, which a script of input cannot); LEV022.DAT of save1 (open: one byte, +0x12 of the level's
  only monster, the type-9 walker of row 7: 16 on SDL, 15 under the fake; a per-frame trace of the record shows the
  walker one step apart and its hit points one apart from the first main-loop iteration on; not found).
- *Real time (make sdl-test T=--rt; gates row `sdl-rt`, ~4 min; tools/port/sdltest.py rt()).*  The real program
  headless (dummy video and audio drivers - the dummy audio driver pulls samples in real time), measured by the machine
  (machine.h struct pfm_stats, written at the end with RAVENLOFT_STATS; the inputs by RAVENLOFT_QUIT_AFTER /
  _CLOSE_AGAIN / _TYPE*, sdl.c), in both delivery modes:  the intro with its music, 60 keys at 30 per second, the window
  closed twice: timer 128 ticks posted in 7.00 s = 18.28 Hz counted from the tick at second 0 (18.2065 Hz; within
  3 %), all dispatched; 124 key bytes posted (60 keys + Alt+Q), 124 dispatched, none dropped, latency max 91 us
  (signal) / 248 us (sync); no handler re-entered (machine.c counts and reports a dispatch while one runs; t_sdl drives
  a handler that sets IF and reaches service points with events pending); the audio thread waited for the lock at most
  0-1 us, a game AIL call held it at most 1 us; exit 0.  CODE.1 alone closed twice: exit 0.  Shutdown during the intro,
  in CODE.1 and (by the e2e runs' exits) in the game: clean.  20 cycles of R.EXE's sequence in one process (60 program
  runs, RAVENLOFT_CYCLES with the e2e sdl1 script and a fresh launcher block per cycle): resident memory 11680 kB at run
  10 and at run 60.  *The heap leak (5.F open point 4) is fixed*: the programs' malloc / free / realloc / calloc are
  renamed to the run's own (src/platform/sdl/prog.c pfm_malloc: a list per run, freed at the run's end after the audio
  engine let go of the run's sounds, pfsdl_ail_program_end); a run left 22 kB (CODE.1) and 30..686 kB (CODE.2) behind.
- *Interrupts without asynchronous signals (5.F open point 2): implemented, the default.*  `--irq sync` (RAVENLOFT_IRQ;
  machine.c pfm_set_delivery): an event the SDL thread posts is serviced on the game's thread at its next entry into the
  machine while IF is set - an sti (also every flags restore), a read of the tick counter (the glue), int 33h, int386,
  port I/O (the VGA model's hooks, the retrace poll), the glue's key, peek, poll and frame points; `--irq signal` keeps
  5.F's POSIX signal.  The wait loops of the game (a static inventory of src/game, src/engine, src/app, src/core,
  src/platform/dos: about 75 loops in both programs) all reach one of these on every pass: tick and deadline waits read
  the counter (clock_wait_ticks, the intro cards, the title animation, the film player), every mouse wait polls int 33h
  and calls sys_poll_quit (mouse_poll_buttons, cursor_poll_buttons, wait.c), every key wait reaches sys_poll_quit ->
  input_drain -> pf_irq_restore (an sti: pf_key_wait's `while (!g_kbd_key) pf_host_poll()` through the host table, set
  before the handlers are installed), the loops on the click ring or the screen state (automap_screen, inventory_loop,
  ui_click_dispatch, ui_magnifier_run) only through sys_poll_quit's input_drain, the retrace wait by port 3DAh; the four
  AIL waits of src/engine/audio/music.c (`while (ail_sequence_status(...) != 2)`, `while (ail_sequence_volume(...))`)
  reach nothing on DOS (the driver's memory, changed by AIL's own timer interrupt) but on SDL each call is the adapter's,
  which takes the audio lock with IF clear and restores the flags (an sti).  No game or engine source changed for it.
  What sync cannot cover are long stretches of computation or library calls without an entry point (loading, the
  film's decoding): the safety net (pfm_safety_net, from the SDL thread) sends the signal for an event 20 ms old on
  POSIX.  Measured over the intro (sync): 0 to 98 net deliveries in three runs, timer latency max 0.3 to 90 ms (signal:
  max 0.1 ms); RAVENLOFT_NET_TRACE=1 prints where the net found the game's thread (seen: inside a C library call).  On a
  host without signals the net is absent and a tick can come up to the length of such a stretch late (it is counted,
  not lost).  Both modes run in sdl-rt (the e2e's lock step uses neither: no signal, every read of the counter one tick); t_sdl checks each
  entry point, the IF deferral, the net and the signal mode (16 checks).
- *clang and the sanitizers.*  `make SDL=1 HOSTCC=clang` builds (sdlprog.py needed the host build's directory made
  first) and passes the 6 e2e scenarios against the gcc fake runs.  `tools/port/sdlprog.py --sanitize` (build/sdl-san;
  gcc -m32 with the 32-bit ASan / UBSan runtimes present here; recoverable; the game's objects without ASan's global
  redzones, so that their data keeps the DOS map's layout the sources read across) passes e2e 6 of 6 and the rt checks
  but the memory growth of the cycles (ASan's quarantine keeps freed blocks: 83 MB over 50 runs, expected); findings,
  all in game code (no finding in the backend): B1100 (the scaled blit reads one byte behind the character cards'
  sprites), B1101 (the cursor table's copy at the title menu starts behind a 5677-byte block), B134 again (registered);
  UBSan none.  RAVENLOFT_EXE runs sdltest.py on such a build.  clang with the sanitizers not run (gcc's were).
- *Defects:* B1100, B1101 registered (198 entries).  The phase-4 regression of the mouse status record fixed (above).
- *Open.*  (1) save1's LEV022.DAT byte (above).  (2) menu1's "Unable to open palette file" after loading the quick-start
  save: the same under the fake; not checked under DOS.  (3) The keypad, the automap and a fight are not compared (the
  fake cannot drive them); a lock-step reference for them would be the DOS build under DOSBox-X with the real handlers
  (the slow tests' way).  (4) A file a program leaves open stays open across runs.  (5) 5.F's (3), (5) unchanged.

**Status: 5.H (branch `refactor-5h` from 1a15bacf; 2026-12-07): the layout audit - every place the modular data layout
differs from the original image, checked against the original code; a unit test of the cursor's start position on the
real mouse status record.**
- *The tool (T1).*  tools/refactor/layoutaudit.py, `make layout-audit`, a gate row (`layout-audit`, also in gates-quick).
  From the REFERENCE image (not the sources' types): the window of every data object (CONST / CONST2 constants matched
  by content) - the bytes around it that the modular build has at the same distance (state members by their original
  names, as gates b / b4 map them; a removed filler or gap counts as the same only with the same bytes) - and every
  relocation into data classified by its instruction (capstone): `fixed` (no register: a FINDING when it leaves the
  window - none), `index`, `addr` (the address taken: lea, mov / push imm32, a pointer in data), `block` (an addr whose
  call pushes a constant, or a `mov ecx, imm; rep`, that reaches past the window).  index / addr are candidates when the
  window's edge lies within 16 bytes of the object's end, or the address lies ahead of the window (`tbl[k - 1]`); a string
  constant is read to its zero (no index / addr candidate; block still).  Candidates are cleared by
  link/modular/layoutaudit.txt (`PROG KIND SRC -> TARGET  # reason`, or `*N -> OBJECT` for all N sites of a kind; a change
  of N or a candidate that disappeared fails the line); a reason starting OPEN is a divergence accepted and printed with
  every run.  Self-check with every run: the 4.A1 regression re-created on the modular build's symbol table (the status
  record's second word removed, the objects behind it moved up) must give an unreviewed candidate at
  g_mouse_status_buttons (pf_mouse_read_status's `mov eax, offset`), and B330's three bytes removed must make the door
  count's dword test a FINDING.  Negative check on a real build: the two words removed from mouse_data.c and the modular
  build linked - the gate fails with exactly that candidate in both programs (CODE.1 FUN_0001d0b4+0x4b, CODE.2
  FUN_00043cb0+0x5e), mstart1 / mstart2 DIFF; reverted.
- *Numbers.*  Layout differences (window edges): CODE.1 123 (60 constants and alignment bytes - the literals of a module
  are in another order, the gaps hold zeros, not WCC386's buffer contents -, 29 removed fillers, 27 state-object members,
  7 objects moved), CODE.2 347 (230, 57, 32, 28).  Relocations into data 2492 / 9013, fixed findings 0; candidates (N = 16)
  CODE.1 512, CODE.2 361 on 111 objects (N = 0: 519 / 347 before the review's fixes; N = 64: 640 / 1676), all reviewed:
  per object from the code by four reviewer passes (source and reference disassembly), the lane checking the findings and
  the left-overs.  The edges each fall in one class: no access reaches them (no candidate), or the candidates' lines.
- *Findings.*  (1) **Regression, fixed: lib rand.**  Lane 4.A1 removed the "dead" lib rand object from the modular links;
  in CODE.2 its seed `next` is the dword behind g_kbd_code_table that pf_key_peek / pf_key_wait read for the press code
  0x59 (B1064's index 89), and without it g_dos_error_code and __iob moved up 4 bytes.  The line is back in both programs
  at its phase-3 place (gate b, b4 PASS).  Not an original defect.  (2) **The mouse status record** (5.G's fix) is
  confirmed by the self-check; no other filler is read across.  (3) **Original defects whose target the layout changed,
  registered and not restored** (OPEN lines): B1102 (a returning dagger / axe thrown from the cursor has owner 7:
  portrait_dirty[7], party[7], member_give_item(.., 7) - +7 is g_hand_glyph_mask's byte in the original, g_panels'
  member_sheet_mode[0] here), B1103 (party_break_invisibility(-1) of a monster missile writes portrait_dirty[-1]:
  g_msg_pending there, spellpanel_open[1] here, when a map word has bit 9), B1104 (strength drained below 0 wraps to 255:
  str_dmg_adj[255] reads the saving throw tables 10 bytes further on, g_monster_target_by_dir no longer lies between),
  B1105 (quest flags from dialogue scripts are not bounded by code; not decoded).  Restoring them needs members in
  g_panels / g_combat_tables at the original places and the fixtures of crule1 / comb2 / the panel tests redone
  (T_STATEDEF4, their mutation records): left.
- *The fake's own copies* (the backend objects a test of the fake cannot see): src/platform/fake/mouse_c1.c, mouse_c2.c
  define g_mouse_status_buttons / _col / _row (the record, as short[4]), g_mouse_swift, g_mouse_button_count,
  g_mouse_present, g_mouse_rm_buf / _seg / _sel, g_dpmi_rm_regs; irq_c1.c, irq_c2.c define g_ticks, g_irq_installed,
  g_kbd_key, g_kbd_shift, g_kbd_held_keys, g_kbd_held_count, g_kbd_last_move_key, g_kbd_space_flag, g_kbd_port61.  Real
  object covered by: the status record and its layout - mstart1 / mstart2 (new), mouse4 (the words the wrapper writes),
  mouse3 / mlib2 (driver calls); the key state and held keys - keych, irqauto, irqhw (slow, hardware-fired), kbd2, swift2;
  g_ticks - irqhw / irqauto; the DPMI / real-mode buffer objects - mouse3; g_mouse_present / button count -
  mlib2.  Not covered on the real backend end to end: the movement intent from held keys, the automap loop (5.G's open
  point 3).
- *T2: the real-backend lock-step reference - not built; delivered: the unit-level test.*  mstart1 / mstart2
  (tests/engine/input/t_mstart.c): cursor_init / mouse_init_cursor with the real pf_mouse_read_status and the record's map
  range laid out as in the program, int 33h answered by the test's real-mode handler; goldens from the reference; ok on
  the reference, the phase 3 build and modular; DIFF with the regression re-created.  Why not the whole game: (a) input -
  the game installs its own int 9 / int 33h callback; scripted input needs a resident real-mode driver (int 33h answers by
  call count, key bytes injected through the controller's D2h from it) loaded before the program, a launcher the suite
  does not have; (b) time - the real backend's clock is the PIT under DOSBox-X: the reference and the modular build run
  different instruction counts per frame, so ticks fall at other points and every tick-seeded step (the sky reseeds the
  generator from pf_ticks() each frame, sky.c) differs between the two builds - a lock step against the reference needs
  the timer virtualised (IRQ0 masked, ticks delivered by the driver per poll), and the game's tick waits then deadlock
  unless the driver also ticks on reads it cannot see (memory reads of g_ticks); (c) the 9.5 extender ends CODE.1 at a
  software `int 8` (section 9).  Estimate: a lane of its own.
- *T3 (save1's LEV022.DAT byte), bounded, not run.*  The byte is the monster's hit points; the walker is one step apart
  from the first main-loop iteration.  Both come from the generator: the level loader rolls hit points while expanding
  the records, and the view reseeds the generator from the tick counter on every sky draw (src/engine/view/sky.c:41,
  :260 `rng_seed(pf_ticks())`), so one clock read more or less before the first frame on SDL than under the fake changes
  every later draw.  Candidate check (not made): log pf_ticks() at those two calls in both runs.
- *Defects:* B1102-B1105 registered (205 entries).  Regressions (not registered): lib rand (fixed here), the mouse status
  record (5.G).  *Gates* at the last commit: see the lane report (make gates J=3).

**Status: 5.J (branch `refactor-5h`, continued from f01a44ff; 2026-12-07): the mouse driver record one object; the layout
audit on the Open Watcom 2 build; rng.c at the library seed's place; the SDL harness's clock across runs.**
- *T1: the mouse record.*  Seven words of the DOS backend's mouse module are read through two addresses: pf_mouse_reset
  returns &present (kept as g_mouse_state, read as short[3] by src/platform/dos/mousedrv.c: present, button count, swift),
  pf_mouse_read_status returns &buttons (short[4]: cursor_init / mouse_init_cursor take the start position from [2] / [3]).
  As seven globals their order was the compilers' name-hash order; Open Watcom 2 orders them otherwise in CODE.1 (column,
  second word, row, buttons, swift, present, count): mstart1 DIFFed there, and pf_mouse_is_swift read [2] behind the button
  count.  Now struct mouse_record g_mouse_driver (include/c1state.h / c2state.h; members by the original names in
  link/modular/statemap.txt; docs/refactor/globals.csv got the rows of the two second words, CODE.1's row sized 2), defined
  in src/platform/dos/mouse_data.c, where the compiler puts it directly behind g_dpmi_rm_regs as in the original (a
  definitions file of its own was tried: the linker's segment alignment leaves two bytes and moves all data behind).
  No function differs (gate b4: relocations to members); the drivers of mouse3 / mouse4 / mlib2 / mwait name the members in
  the working tree's configuration; records rerun with unchanged counts.  mstart1 / mstart2 ok on reference, phase 3,
  modular, PERTURB=1, IMPL=c (also PERTURB=1) and OW2.
- *The same hazard elsewhere: `make layout-audit OW2=1`, gate row `layout-audit OW2`.*  tools/refactor/layoutaudit.py
  --ow2 runs the window comparison against build/ow2 (C library accesses left out: OW2 links its own library); its own
  reviewed list link/modular/layoutaudit-ow2.txt (37 lines, 195 candidates read from the reference code by a reviewer
  pass, checked) besides the default list.  Result: no access reaches other bytes in the OW2 layout beyond the OPEN lines
  of the default list (B1102-B1105, whose OW2 targets were not traced).  Groups read across separately defined objects
  and their state: the mouse record (one object now: all builds); g_lzss_sprite_mode ahead of g_kbd_held_keys (B098) -
  kept by OW2; g_cursor_drawn_x / _y / _buttons - OW2 orders them otherwise, harmless (one word stored through each
  pointer, never read as a block); the remaining adjacent.txt pairs (CODE.2's state objects and the B161 / B162 / B200 /
  B210 / B260 / B330 pairs) - no OW2 candidate.  Host / SDL: `layoutaudit.py --host build/sdl/ravenloft` (`make
  layout-audit SDL=1`, not a gate row) checks that every adjacent.txt pair has its DOS map distance in the executable:
  25 pairs checked, 7 not single symbols there (state members; skipped), and ONE FINDING - CODE.2 g_encumbrance_limits ->
  g_drop_member_prompt (B162) is 0x128 in the DOS map but 0x122 in the SDL program: the host link forces the map's order
  with alignment 1, so the alignment gaps the DOS compiler leaves behind 1-byte objects (DAT_00057f80, _f88, _f8c of
  m231dc) are gone and B162's rows past the table read other bytes.  The fix belongs to tools/port/hostprog.py data_layout
  (keep each object's map distance, not only its order) - outside this lane's files (lane 5.I's area): open.
- *T3: CODE.2 links src/core/rng.c at lib rand's place* (order.txt; lib rand out of the CODE.2 link).  rng.c is the
  library's generator (rng1 on the reference library and rng2 on rng.c share one expected file), its one data dword the
  state, so B1064's index 89 behind g_kbd_code_table is the generator's state with the reference seed's value at every
  point; g_dos_error_code and __iob behind it at their reference distances.  Three reviewed audit lines (the static has
  no symbol).  CODE.1 keeps lib rand (its index 89 is g_mouse_state).
- *T4 (bounded): save1's LEV022.DAT byte.*  Traced (a temporary trace of pf_ticks() at sky.c's two rng_seed calls, both
  runs): the hypothesis holds in part - the first two sky draws of the game run reseed from different clocks, later ones
  agree.  Cause 1, fixed: the SDL run's clock at those draws was 10273 / 10786 against the fake's 53 / 566 - a tick request
  of the script (CODE.1's last event, @10221) that CODE.1 never took was taken by CODE.2's first read; pfm_program_start
  now drops it (src/platform/sdl/machine.c).  Cause 2, open: then 52 / 565 against 53 / 566 - one read fewer before the
  first frame in the SDL run (a read before the timer is hooked advancing the count was tried: no change; reverted).
  LEV022.DAT still differs in the byte (monster hit points 16 / 15); not added to save1's files (tools/port/sdltest.py is
  outside this lane's files anyway).
- *T2: not done* (B1102 - B1105 layout restoration, their tests, B1105's decoding): left; the analysis for B1102 / B1103:
  g_panels needs g_msg_pending ahead of portrait_dirty and g_hand_glyph_mask (initialised {0x88000, 0x80100}) behind the
  spill bytes (members of struct panel_state; users src/app/code2/main_data.c, frame.c, hud.c, party.c; tests hud2,
  kbdev2, story1, misc2c, main1 name them); B1102's party[7] lies 0xff8 into a 4-member array, behind g_game in the
  modular build: restoring it means the m2c0c0 objects behind g_quest_flags in the reference order behind g_game.
- *Defects:* none registered (205).  *Gates:* see the lane report.

**Status: 5.I (branch `refactor-5i` from 1a15bacf; 2026-12-07): the host skips of class OPEN, HEAP and LAY gone.**
- *ac under clang (OPEN, clang only): the driver read behind its own item table.*  Traced call by call (gcc and clang
  builds of the test, the inputs dumped before the call: identical, the container slot lists included): the first
  value that differs is party_carried_weight's item 511 in slot 12 - the driver masks the ring slots to 0x1ff, the
  function reads item rows up to 511, the driver's table had 340 rows.  Rows behind it were the driver's statics: zero
  under gcc and in the original link, the snapshot buffers under clang (weight 228, band 4 for 3; the container type
  -27 later came from the same foreign row).  Test side: the table has 512 rows, 340..511 never written; the output is
  unchanged on reference, modular, phase3, OW2 (mutation record run again: 14 of 18, as before).
- *evict1 (HEAP): glibc's heap, not the program.*  Natively the run ended with exit 0Ah in `res keep 0` (the earlier note
  "before `res limit`'s line" was read from a stale run directory: the first of the two runs is removed when it
  fails).  Two causes: (a) blocks freed into glibc's per-thread cache and fast bins are not merged with their
  neighbours, so after the eviction stages had released every unlocked resource the 64008-byte sprite sets of group 0
  found no room (with the cache and fast bins off - GLIBC_TUNABLES - the run ends with 4d); (b) glibc's fopen takes its
  FILE from the same full heap, so the harness lost result lines whenever no 472 bytes were left - Watcom's fopen takes
  a slot of the static __iob table or a closed stream's node again and runs unbuffered when the buffer's malloc fails
  (clib3s allocfp / ioalloc, disassembled).  Fix: tools/port/host/heap.c, Watcom 10.0a's near-heap policy as clib3s
  __MemAllocator / __MemFree do it (4-byte header with the in-use bit, (n + 7) & ~3 with minimum 12, address-ordered
  first fit - the rover gives the same block -, the low part taken, the rest free from 12 bytes, merge on free,
  _nexpand in realloc) in one 32 MB block; tools/port/hostprog.py renames malloc / free / calloc / realloc / strdup in
  the game's objects, the fakes and the library stand-ins to it (objcopy), the host backend, the launcher and the C
  library keep the host's allocator; the launcher's RLIMIT_DATA / mallopt went (the block is the limit).  Not modelled:
  the miniheap chain and its growth (one block), _heapmin; no test reads a block header (5.B).  The SDL program keeps
  its per-run allocator (5.G; a list over the host's malloc, which needs no limit).  All 19 integration runs pass.
- *The four LAY runs: the fixture behind an assembler object's data.*  The unit-test layout put a tests/fix fixture
  behind the C object ahead of it in the link line; for lzss.asm / scale.asm that is the C reference (IMPL=c) that
  follows the assembler object, which has no data, so the fixture went to the front of the data and the drivers'
  `&fix_after_mod - 8212` / `&fix_after_map - 256` pointed elsewhere (5.E's crash of strips: a memset of 8212 bytes there).
  tools/port/hosttest.py now skips a C reference when it looks for the fixture's predecessor; an assembler object
  followed by a fixture gets its data block in a section of its own that the layout puts directly ahead of the
  fixture, cut to the object's _DATA segment as its OMF records give it (the label's offset and the segment's length:
  CODE.1's block had run on to the next public symbol, 8708 bytes for 8212 of ring), its bytes from the reference image
  or, for a label the reference's map does not name (scale.asm's colour map), from the object's LEDATA (the identity
  map).  remap, strips, strips1 pass.  item: the region CRCs cleared every aligned dword between 0x10000 and the
  region's own address as a "pointer"; that also cleared pairs of item numbers in the slot arrays and tables
  (0x000a005d, 0x001a003c under DOS/4GW, where the region lies at 0x1afbbc; natively, linked at 0x400000, pairs up to
  0x0042xxxx), and the byte behind g_desc_msg_active is Watcom's alignment byte (0x2c in the image, a zero filler
  natively).  The driver now clears the module's pointers by name (the four string pointers, g_desc_bar_save, the 62
  slot pointers as before) and the alignment byte; expected file regenerated from the reference: 554 lines, every one
  only the region CRC (f274/f290 set1 / set0: 154, f40c before: 400); reference, modular, phase3, OW2, IMPL=c,
  PERTURB=1 and host gcc / clang agree; its 13 mutation records run again (the same counts).
- *Left (T4: pins not possible).*  svgame4 (MEM, B1080): the two bytes written are what lies at linear address 0 under
  DOS/4GW - the real-mode interrupt table, DOS's memory, not the program's.  spl2 (UNINIT, B1084): the row is what
  earlier frames left in the stack slot; the program determines it only through the original compiler's frame layout
  of every earlier callee, and it changes with the caller - a constant would not be the original's behaviour; pinning
  it would mean changing spell_play_fx's code for a value no code of it computes.  Both stay listed.
- *tests/host-skip.txt*: 30 lines + 1 clang-only before (DOS 23, MEM 1, HEAP 1, LAY 4, UNINIT 1; OPEN 1 clang), 25 after
  (DOS 23, MEM 1, UNINIT 1).  No defect registered (201 entries): the causes were the test side and the host.

**Status: 5.L (branch `refactor-5h`, continued from 9e825f84 with refactor-int merged; 2026-12-07): the host data layout at
the DOS map's distances; B1102 - B1104 restored, B1105 decoded; no OPEN line left in the layout audit.**
- *T0: merge of refactor-int* (lane 5.I).  The Status paragraphs of 5.H / 5.J and 5.I kept; tests/host-skip.txt merged
  without conflict (5.I's removals, mstart1 / mstart2 kept); no record stale.  make gates J=3: PASS (test reference DIFFed
  once in cast under load, ok alone twice with CACHE=0; resumed from that gate).
- *T1: the host / SDL layout.*  tools/port/hostprog.py data_layout (whole programs: hostprog.build, tools/port/sdlprog.py)
  puts behind each placed object the bytes the modular DOS map has up to the next placed one (alignment gaps, statics,
  objects the host does not place), as BYTE() lines with the modular image's values (testrun.image_bytes exe=), on the
  object's own script line; layout.txt per program names an object larger than its map distance (none).
  tools/refactor/layoutaudit.py --host / --host-build: every data object of the map that is one symbol of the program's
  data block (SDL: __pfprog<k>_data_start/_end; a relink: .gamedata) at its distance from the next one, besides the
  adjacent.txt pairs and the mouse record; negative self-check per program (B162's g_drop_member_prompt moved 6 bytes
  nearer must be found).  Gate rows `layout-audit HOST`, `layout-audit SDL` (gates-quick too, with `build IMPL=c` ahead of
  `build HOST`: the host builds follow its map).  Before: HOST CODE.2 73 differences, SDL B162's pair +0x122 for +0x128;
  after: 152 + 559 (HOST, gcc and clang), 742 (SDL) objects at their distances.
- *T2: the OPEN lines.*  B1104: g_monster_target_by_dir is g_combat_tables.monster_target_by_dir between con_hp_adj_25 and
  save_death (crule1's fixture set in main).  B1103 / B1102's portrait byte: struct panel_state (packed) holds msg_pending
  directly ahead of portrait_dirty and hand_glyph_mask behind the spill bytes, its last member (hud2's eight-int write from
  the mask, which reached g_active_hand / g_view_spin / g_status_tint_0_2 in the original, writes those by name).  B1102's
  party[7]: ghead, viewst, state2 linked directly ahead of wstate (link/modular/CODE2/order.txt) - g_pause_requested,
  g_head, g_view, g_game, g_world in the original BSS order; 33 audit lines went stale (windows exact) and were removed.
  link/modular/adjacent.txt: the four pairs (gate b failed on g_quest_flags -> g_ray_max_depth with the old order).  New
  test oob2 (tests/game/combat/t_oob2.c): the three defect paths, expected values from the reference, DIFF on the modular
  build before each change (B1104: 0 / 0 / 11 for 14 / 0 / 0; B1103: spellpanel_open[1] set), ok after it on reference,
  phase 3, modular, PERTURB=1, IMPL=c (also PERTURB=1), OW2 and HOST; a unit test lays g_game and g_world one behind the
  other in every configuration, so party[7]'s product order is certified by gate b's pair and the audit.  Records rerun:
  crule1 (9), hud2 (5), main1, rest2, and the modular runs of story1 party_poison_disease_tick / hud2 game_pause (lines
  `5.L: today's code` added).  Gate b4 unchanged (CODE2 722 equivalent).  B1105: tools/refactor/questflags.py decodes the
  dialogue scripts at run time (INIT, RES9 from the CD image; nothing kept): 38 scripts, 51 flag numbers 4..87, no unknown
  opcode - not reachable with the game's data (and since the party[7] change a flag >= 256 would reach the same bytes in
  both builds).  original-bugs.md B1102 - B1105 updated; no entry added (205).
- *T3 (bounded): save1's LEV022.DAT byte - not found.*  A temporary trace of every pf_ticks read in the SDL program (the
  glue's pfsdl_ticks with a backtrace; reverted) shows the last CODE.2 run's reads before the first sky reseed: the
  resource cache's LRU stamp of every res_get (res_load -> res_host_ticks: one read per glyph of drawn text, per picture),
  ten clock_wait_ticks of story_party_remark, hud_msg_expire, clock_frame_mark, then 32 res_get stamps of the first
  frame.  So any one-glyph difference in a text drawn before the first frame (or one resource drawn more) moves the
  clock by one; the fake run's side was not traced (the DOS fake has no caller of a read).  LEV022.DAT stays out of save1's
  compared files.
- *The host layout's tail (found by the final gates).*  With the original BSS order g_view_cast_cells (castcell.asm) is the
  map's last data symbol; the host block of it took the map's size of a last symbol (4 bytes) and view_cast's bit marks
  ran into glibc's stdout behind .gamedata (16 CODE.2 integration runs of `make test HOST=1` ended by signal 11 at exit).
  data_layout now puts the rest of DGROUP (the stack segment included, zero) behind the last object, as under DOS (0c6d6f93).
- *Gates* at 0c6d6f93: make gates J=3 PASS (every row; test-slow: irqhw CODE.1 flaky under load, 1 of 3).

**Status: 5.K (branch `refactor-5k` from 0afcbe0e; 2026-12-07): the platform interface written directly on the host,
no DOS backend and no PC model in the SDL program.**
- *What.*  `make SDL=1 BACKEND=direct` builds build/sdl-direct/ravenloft: the same one-process program as 5.F / 5.G, in
  which no object of src/platform/dos is linked but the mode-X primitives (vga_modex.c, the C reference, on the VGA
  model: decision 6 open) and src/platform/sdl/machine.c is not linked at all.  The direct backend src/platform/native:
  native.c (compiled per program with its names, as the glue) defines every pf_ function and the five variables the
  engine, res and game layers take from the DOS backend; events.c (once) queues what the SDL front end and the test
  script post and delivers it on the program's thread at the backend's entry points (the tick reads, the key and
  mouse calls, the end of a held section - pf_irq_restore, pf_irq_enable, pf_ticks_set -, the AIL adapter's calls), and
  answers the front end's half of machine.h, so sdl.c, script.c, prog.c, map.c, audio.c, ail.c and main.c serve both
  configurations.  No interrupt vector, port (but the VGA code's), int 33h, DPMI, real-mode memory or signal; the
  build checks it per object (sdlprog.py direct_check: `direct backend CODE.n: ... no DOS / BIOS / DPMI / mouse driver /
  interrupt service referenced`).  The machine build stays the default, unchanged.
- *Inventory (docs/refactor/native-inventory.md):* 91 symbols the other layers take from the DOS backend (CODE.1 73,
  CODE.2 88): 80 interface functions, 5 variables (g_kbd_key, g_kbd_shift, g_kbd_last_move_key, g_kbd_space_flag:
  the key state the engine's kbd_on_key and input queue share with the readers; g_ticks), 6 mode-X functions declared
  in the gfx headers; 26 of them video (kept), 3 shared, 62 defined by native.c.  The 142 wait loops whose end depends
  on an event all reach an entry point on every pass (table by chain in section 4; the 4 AIL waits through the
  adapter's lock and release); vga_modex.c's two retrace polls end by the VGA model's display timing.
- *Shared vs written again.*  pfhost.c (the host table) and keyev.c (pf_input_poll) moved to src/platform/common and
  are linked by both backends (objects unchanged: gate b4 397 / 722 equivalent, 0 different).  The key readers of
  irq.c, the checked heap of mem.c, the file wrappers of file.c and the mouse calls are written again in native.c:
  they are fragments of original modules mixed with DOS code, and their data lie in the DOS map (B1064 reads behind
  the code table; CODE.2 pf_key_is_down shares its return with the stub behind it) - moving them is a phase-4-rules
  step (inventory section 7).  Proof: tests/sdl/t_contract.c, the same calls against the DOS backend on the machine and
  against the direct backend, per program, in the DOS map's data order (145 / 147 lines identical, 21 checked by
  hand); the press of 59h..80h is not probed (B1064, layout-dependent).
- *Tests (rows `build SDL direct`, `sdl-test direct`, `sdl-rt direct` of `make gates`; gates-quick: build SDL direct and
  its unit tests).*  t_sdl.c on events.c (299 checks: the key table, the mouse mapping, the VGA scan-out, the DOS names,
  the audio adapter as for the machine; the direct delivery - hold / release, a handler never entered twice, lock-step
  ticks, the pointer, the blocks, program start, the signal refused - in place of the machine's IF, vectors, int 33h and
  DPMI checks); the contract (both programs, also in `make sdl-test`); the 6 lock-step scenarios against the fake runs
  pass unchanged (chars, sdl1, walk1, inv1, save1, menu1); the real-time tests in sync delivery (timer 18.29 Hz posted,
  124 key bytes, no re-entry, the audio lock, exits, 20 cycles 0 kB growth).  Timer latency over the intro: mean 2.7 ms,
  max 127 ms (2 of 127 ticks later than 50 ms: loading stretches without an entry point, where the machine's signal net
  delivered; counted, not lost).
- *Changes outside src/platform/native.*  ail.c takes the section through pfm_hold / pfm_release (machine.c:
  flags_save_cli / flags_load as before); glue.c without the mouse driver's callback stub under PF_NATIVE; sdlprog.py
  `--backend=direct`; sdltest.py `--backend=direct` and the contract; gates.py three rows; Makefile BACKEND=; paths of
  the two moved files (order.txt, manifest, the fake's replaces line, isrshared.py, comments).  No game, engine or res
  source changed but comments naming the moved files.
- *Left* (inventory section 7): the key state machine split between the engine and the backend (move the readers and
  the variables into src/engine/input under the rules), the checked heap and the file wrappers (shared file once cut
  out of their modules), the VGA programming above the interface (misc.c, scaleblt.c, raycast.c outpw; vga_modex.c in
  the DOS directory; mousecb.c reading vga_modex's state), the ail_* calls (a pf_audio.h is the owner's choice), the
  interface's mouse units (the DOS driver's).  No defect registered.

**Status: 5.M (branch `refactor-5m` from 142ec7c2; 2026-12-07): the duplicates of the direct backend shared, the direct
backend the default of `make SDL=1`, clang and the sanitizers on it.**
- *The key state machine (docs/refactor/native-inventory.md section 7 item 1).*  The readers (pf_key_held_add /
  _remove, is_down, shift_state, take_space, pending, wait, clear_held, restore_last, peek) moved from
  src/platform/dos/irq.c into src/engine/input/keyread.c, the key state (held list and count, g_kbd_key, g_kbd_shift,
  g_kbd_last_move_key, g_kbd_space_flag, g_kbd_code_table) from irq_data.c into src/engine/input/keystate_data.c, and
  keyev.c (pf_input_poll over the readers) from src/platform/common into src/engine/input (an upward call from the
  platform otherwise).  As fragments of m17f50 / m40700, unchanged: the exact build's module texts are identical (two
  fragments split - CODE.2's pf_key_empty_stub went with pf_key_is_down, whose return it shares - and the numbers
  behind shifted); gate b4 397 / 722 equivalent, 0 different, no phase-4 list entry, no mutation record of a changed
  function.  The data keep the module's extent (388 bytes) at its place: the DOS part (vectors, port 61h's byte, the
  installed flag, g_ticks; ordered so that WCC386's far-pointer placement leaves no gap) ahead of the key state, the
  code table at its address with d184d0 / d40d80 behind it (B1064), the held list where it was (B098, B163:
  adjacent.txt KEPT).  Names kept (pf_key_*: a rename would touch the fake backend, the glue's hooks and every
  covers: line for no change of code).  The DOS backend keeps the shells, pf_ticks / pf_ticks_set and the vectors.
- *The heap and the file wrappers (items 2, 3).*  pf_mem_alloc / pf_mem_free / pf_mem_fatal_error into
  src/platform/common/heap.c (over malloc / free), the handle wrappers pf_file_open_read / _open_rw / create / close /
  read / write / seek / seek_entry / delete / exists into src/platform/common/fileio.c (over the C library's handle I/O
  of <io.h>, which the host's DOS-name layer serves); the lower services written down in pf_mem.h / pf_file.h.  The
  searches, drives and directories stay per backend (the C library's DOS calls would be open DOS constructs in a
  shared file).  b4 unchanged (397 / 722, 0 different); the <io.h> include counts as one open dos-construct per
  program (OPEN 160 -> 162).
- *Tools.*  tools/refactor/testrun.py MOVED_OUT: a test (or the fake backend's `replaces`) naming irq.c, mem.c or
  file.c links (takes out) the moved file with it, as the reference's module object holds that code - no manifest
  line changed but keych's path of keyev.c (its 6 mutation records and world1's, keyed by the fake backend's files,
  run again: same jumps killed).  sdlprog.py: the key state machine's own calls are not hooked by the glue.
- *native.c* 295 -> 184 lines; the inventory: CODE.1 25, CODE.2 36 symbols defined by the direct backend (5.K: 45 /
  60), shared in src/platform/common 13 / 14 (5.K: 3).  The contract (tests/sdl/t_contract.c) links the shared files in
  both builds and now presses 59h..80h (a block of known words behind the code table in both, sdltest.py
  behind_table): CODE.1 185, CODE.2 187 lines identical, 23 hand checks.
- *Default and compilers.*  `make SDL=1` builds the direct backend (build/sdl-direct/ravenloft); BACKEND=machine the
  machine build, whose rows (build SDL, sdl-test, sdl-rt) now name it; HOSTCC=clang builds beside gcc's
  (build/sdl-direct-clang), SAN=1 the sanitizer builds; docs/RUNNING.md.  New rows `build SDL direct clang`, `sdl-test
  direct clang` (unit 299, contract, e2e 6 of 6; rt passes too).  ASan / UBSan with gcc and clang: unit, contract, e2e
  pass, rt all but the cycles' memory (ASan's quarantine, as in 5.G).  Backend findings fixed: mousecb.c read the
  video state block through a one-byte declaration, t_sdl.c read behind its XMIDI array; prog.c's call of the game's
  `void main` as int main kept (the DOS start-up's exit with main's register; clang's function check left out there).
  Game code: B1120 (new: the empty hand's -1 asked of the item table), B1100, B1101, B800, B134 again; the layout views
  and the packed records' misaligned accesses are the DOS layout; the store hook's cast in sprops.c is open (cast class).
- *Left* (inventory section 7): the searches / drives / directories (DOS calls), the key state's declarations in
  c1pf.h / c2pf.h, vga_modex.c in src/platform/dos (a move turns its port accesses into open marks: the inventory's
  scope rule names the file - a decision), misc.c's page address through pf_video_page_base (a phase-4-rules change of
  an engine function: not done), the VGA programming above the interface, the ail_* calls, the mouse units.

**Status: 5.N (branch `refactor-5n` from 935445ce; 2026-12-07): the game's sound behind the platform interface
(include/pf_audio.h at the AIL call level).**
- *What.*  Owner's decision of 2026-12-07: pf_audio.h models the AIL/32 calls music.c / sfx.c make, one to one onto the
  DOS AIL entries and onto pfa_*.  27 calls (5.F's list): pf_audio_startup / _shutdown, _load_driver, _register_driver /
  _release_driver / _describe_driver / _detect_device / _init_driver, _state_table_size, _timbre_cache_size,
  _define_timbre_cache, _register_sequence / _release_sequence, _timbre_request / _install_timbre, _start_sequence /
  _stop_sequence / _resume_sequence, _sequence_status / _sequence_volume, _set_sequence_volume / _set_sequence_tempo,
  _format_voc_file, _play_voc_file, _start_digital / _stop_digital / _digital_status.  The header holds the contract
  (what each returns, handles and their lifetime, units, PF_AUDIO_SEQ_STOPPED / PLAYING / DONE, PF_AUDIO_DAC_*, driver
  types, PF_AUDIO_TIMBRE_NONE, struct pf_audio_driver_info, the context: the program's thread only, the busy waits a
  backend must let end); the calls are declared per program in c1ail.h / c2ail.h (which include it), as the video
  primitives are in c1pf.h / c2pf.h: a header both programs include may only hold names with one original (names.py).
  No object above the platform layer references an `ail_` symbol.
- *DOS: the run-time's entries renamed, not wrapped.*  link/modular/renames.txt step 5.N (31 lines; tools/names.py
  rename; CODE.1's C loader lx_load and CODE.2's ail_lx_load both pf_audio_load_driver, CODE.2's _decl rows the plain
  names): no object changes - gate b4 CODE1 397 / CODE2 722 equivalent, 0 different, before and after; no phase-4 list
  entry, no review block.  Wrappers in src/platform/dos would have changed the relocation target of every caller (a new
  name to gate b4): the 43 functions that call the run-time (CODE.1 21, CODE.2 22: music.c, sfx.c, sys.c's
  sys_shutdown_devices, the DOS pf_mouse_reset) on the phase-4 lists with tests, reviews and mutation runs, and 27 jump-on functions in each DOS image.  Driver function 0x7b, misnamed
  ail_register_sound_buffer, is pf_audio_play_voc_file (AIL's play_VOC_file; lane 5.D found it).  Mutation records
  rekeyed (mutrec rekey); every record of a test whose files the rename touched run again with the same numbers.
- *SDL (machine and direct).*  src/platform/sdl/ail.c became pfaudio.c (the interface on pfa_*, compiled once per
  program with the program's names, as glue.c and native.c, and checked against c1ail.h / c2ail.h) and pfaudio_core.c
  (the shared state: engine, lock, registered drivers, trace; once).  sdlprog.py's objcopy renaming of the AIL entries
  is gone; src/thirdparty/ail is not linked any more (CODE.1's lx.c: its pf_audio_load_driver is pfaudio.c's stand-in,
  as CODE.2's was - the image is only handed to register_driver, which ignores it).
- *Checks.*  `make layers`: no reference from core / res / engine / game / app to an ail_ symbol or to a symbol of
  src/thirdparty/ail but the pf_audio.h names (CODE.2's a45680 also holds engine code, allowed by its names-database
  area), with a self-check (two used names taken out of the interface must be found).  The direct build's per-object
  check (sdlprog.py direct_check): no object of src/thirdparty/ail, no ail_ symbol, no symbol of the run-time (area
  lib:ail) but pf_audio_* names, each defined by the program's pfaudio.c - self-check: an interface object that
  defines nothing must be refused.  The four AIL waits of music.c reach an entry point on every pass (pfaudio.c's
  lock with the delivery held, released at the end of each call); sdl-rt passes.
- *Tests.*  Unchanged expected files (the fakes keep their log text under the new names: snd.txt's request logs are
  the same requests in the same order).  tests/sdl/t_sdl.c calls through the interface (all 27 calls; the call log by
  hand).  make audio-test unchanged.
**Status: 5.O (branch `refactor-5o` from ad8f90c0; 2026-12-07): video a linear back buffer on the SDL direct build,
Mode X on DOS (owner's decision of 2026-12-07).**
- *Design* (docs/refactor/native-inventory.md section 9): (c) - a chunky expansion of the VGA model as the correctness
  baseline, then drawing routines lifted one by one to a pixel-level interface, each proven against the baseline over
  the existing tests.  The machine and host builds keep the planar model (they model the PC).
- *(a)*  src/platform/host/vga.c `PF_VGA_LINEAR`: one byte per pixel (offset o of plane p is pixel 4o + p, a display
  row 320 consecutive pixels), the latches the four pixels of an offset, scan-out a row copy, the planes gathered for
  the harness (`screen` CRCs).  Used by the direct program, its unit tests and contract, and a new configuration
  `make test HOST=1 VIDEO=linear` (hosttest.py --linear; gate row `test HOST linear`): 205 ok, 25 SKIP-HOST, the same
  expected files.  tests/sdl/t_vgalin.c: both storages against each other, 1000000 random operations, 0 differences
  (three mutants found).  e2e on the direct program: 6 of 6, 22 shown pages equal.
- *Step 2*  include/vram.h VMAPMASK / VREADMAP / VGCMODE / VPAGE: the engine's 13 outpw and 5 page addresses (two not
  in the 5.K inventory: raycast.c draw_run, sprscale.c draw_columns) go through them; same outpw text under the original
  compilers.  These files are C references (IMPL=c only): objects the same but three page computations (equal on the
  pages used), cref tests ok, `make cref` 82 of 82; gate b4 untouched (CODE1 397 / CODE2 722 equivalent, 0 different),
  no phase-4 list entry.  The guard's copy of g_vga_state as a video-module service was tried and taken back (host
  unit tests link the guard without the module).
- *Step 3*  sdlprog.py direct_check: port I/O only in vga_modex.c and mousecb.c; no VGA address / port in the source
  of the drawing code above the platform (self-checked); planar names only in PLANAR_LEFT (shrinks only).
- *Step (b)*  include/pf_video.h pf_video_page_pixels / pf_video_draw_pixel; linear: misc.c gfx_put_linear_row,
  cine_copy_planar_picture, cine_apply_column_delta (CODE.2), scaleblt.c the four scaled blits (CODE.1); proven on the
  linear host configuration (misc, scale, the whole suite; five mutants found).
- *Left* (native-inventory.md section 9 "Result"): above the platform the direct build still has planar code in
  misc.c (compass shading), raycast.c, floor.c, sprscale.c / colscale.h, frame.c (g_view_page_base), and the register
  writes at the end of the lifted routines; the platform's own pf_video_* still run Mode X on the linear storage.
  For the owner: moving vga_modex.c out of src/platform/dos would need a change of phase4-rules.md section 8's scope
  rule (not made).

**Status: 5.P (branch `refactor-5h`, continued from 98ed8c6e with refactor-int (5.K, 5.M) merged; 2026-12-07): the
integration of the layout lanes and the direct backend; the direct program in the layout audit; save1's LEV022.DAT.**
- *T1: merge (4bd1d052).*  Conflicts: link/modular/CODE2/order.txt (irq_data.c, 5.M's keystate_data.c, then rng.c at
  lib rand's place; ghead / viewst / state2 ahead of wstate kept) - checked in the map: the dword at g_kbd_code_table
  + 0x164 (B1064's index 89) is rng.c's state, g_dos_error_code at + 0x168 and __iob at + 0x16c as in the reference;
  CODE.1's index 89 is still g_mouse_state.  tools/refactor/gates.py (all rows of both; `layout-audit SDL` on the
  machine build), docs/refactor/original-bugs.md (B1102 - B1105 and B1120; recounted from the table: 207 entries,
  likely 108, certain 95, guess 4 - B1060 of lane 4.A1c had never been counted, so "205 + 1" is 207), this file (both
  Status paragraphs).  Merged without conflict but not without a semantic one: (a) src/platform/native/native.c
  defined the mouse records as two static arrays; it now defines the one object struct mouse_record g_mouse_driver
  (5.J) at the DOS map's place, and tests/sdl/t_contract.c prints the distance of the status words from the reset
  words (6 in both builds; -8 with 5.K's arrays: the contract fails, checked); (b) sdltest.py behind_table put the
  contract's known block behind 5.L's map-distance padding instead of directly behind the key code table (presses
  59h / 80h failed): now ahead of it; (c) the direct backend lacked 5.J's drop of the last run's clock request (T3).
  The layout audit: candidates and reviewed lines unchanged (512 / 325, no stale line); 6 / 5 more window edges, all in
  m17f50 / m40700's key state that 5.M split into irq_data.c and keystate_data.c, none reached by an access.  No
  mutation record stale (`mutrec.py stale`: 0 of 403); world1 run on the reference again (its fake's files changed
  with 5.M's move: phase4-check).  make gates J=3 on the merge: PASS, every row (test-slow: irqhw CODE.2 flaky under
  load, 1 of 3); `make test-slow J=1` alone afterwards: irqauto CODE.2 lost 4 of 7 keys once (another lane's builds
  ran), ok in the two runs after.
- *T2: the direct program in the layout audit (d8fcf577).*  `make layout-audit SDL=1` follows BACKEND= / HOSTCC= as
  `make SDL=1` (default direct).  layoutaudit.py --native: the objects of the DOS map that src/platform/native
  defines itself (per program the tick count DAT_00032934 / DAT_0005f58c and g_mouse_driver) must each be one symbol
  of the program's data block - so the distance check holds them at their map places - and the mouse record must be
  among them; self-check per program: each moved 6 bytes nearer is found, the record left out is found.  Negative
  check on a real build: 5.K's native.c built and audited - FAIL in both programs.  Rows `layout-audit SDL` (machine),
  `layout-audit SDL direct` (also in gates-quick), `layout-audit SDL direct clang`: 742 / 713 / 713 objects at their
  distances.
- *T3: save1's LEV022.DAT (82c267ca) - found and fixed on the harness side.*  Temporary traces (not committed) of the
  caller of every clock read in the fake run (the host build of the fake backend, as sdltest.py makes its fake runs)
  and in the SDL program, then of every rng_seed / rng_next.  (1) The direct backend took CODE.1's last @T (10221) as
  CODE.2's first clock (5.J's fix was on the machine only): events.c drops it.  (2) CODE.2's fake sets its clock to 1
  at pf_irq_install, before any read; the SDL run started at 0 - this was the "one read fewer" (52 / 565 against
  53 / 566): in lock step a CODE.2 run starts with the tick request 1; the 20335 clock reads of the last CODE.2 run then
  have the same callers and values in both.  (3) The byte: src/platform/fake/mouse_c2.c re-seeds the generator with 1
  at the first pf_mouse_reset of a run (after rng_seed_from_ticks's BIOS tick); the SDL program did not, so the level
  loader's rolls started from state 0 (the walker's hit points 16 against 15).  glue.c pfsdl_mouse_reset does the same
  for CODE.2 in lock step (pf_mouse_reset hooked; once per run, pfm_program_starts).  No drawing difference was
  involved.  WORK\LEV022.DAT is one of save1's compared files; e2e 6 of 6 on the machine, direct and direct clang
  builds; without (3) the file differs.
- *T1b: refactor-int merged again (8bee12ed: lanes 5.N, the sound behind pf_audio.h, and 5.O, the linear VGA storage of
  the direct build).*  Conflicts: tools/port/sdlprog.py (5.O's PORT_IO_FILES / PLANAR / VGA_LITERAL kept, HOOKED with this
  lane's pf_mouse_reset), docs/REFACTOR.md (5.N / 5.O ahead of this paragraph), the two mutation records mouse3
  pf_mouse_reset (both sides had run them: taken from refactor-int, then stale by code - the mouse record of 5.J against
  5.N's renamed tree - and run again: 7 of 7 killed in both programs, as before).  No other record stale; snd, lx1, sys2,
  mouse3 run on the reference again (their files changed with 5.N's renames: phase4-check).  Layout audit unchanged
  (129 / 352 edges, 512 / 325 candidates reviewed; direct: 713 objects, the native objects checked).
- *Scope (coordinator, 2026-12-07):* the missing first monster of the owner's direct build and any further LEV022 / clock
  work are lane 5.Q's; T3 above was done and gated before that change.
- *Gates.*  After the first merge and T2 / T3 (d50ac219): make gates J=3 PASS, every row.  After the second merge: a first
  run failed once in `test` (cast CODE.2, one line; ok twice alone with CACHE=0 - the same flake under load as in 5.L);
  the full run after it PASS, every row (`test HOST linear` and the three `layout-audit SDL` rows included).
- *Defects:* none registered (207).

**Status: 5.Q (branch `refactor-5q` from 8bee12ed, refactor-int 2297ce3c (5.P) merged; 2026-12-07): the first level's missing monster (owner's play-test), save1's
level file.**
- *The owner's bug: reproducible, on every SDL build; the cause is the launcher, not a backend.*  The play copy's
  WORK held WORK\LEV022.DAT (and LEV019 / LEV023, SAVE.DAT) from an earlier session in which the level's only monster,
  the type-9 walker, had been killed (hit points 0, absent bit set).  A new game enters level 22 through level_open,
  which reads the work file when there is one (LEVELS.DAT otherwise): the monster stays dead.  The release's launcher
  R.EXE empties WORK (its function at 0x2558: chdir WORK, the FCB delete of drive 0 and "???????????", chdir ..;
  "Cannot find WORK subdirectory" when it cannot enter) at its start, after every run of CODE.2 and at the end -
  src/app/sdl/main.c, which takes R.EXE's place, made WORK but never emptied it.  Under DOSBox-X the owner starts the game
  through R.EXE, so DOS showed the monster; the machine build "showed it" only because WORK was still empty then (the
  files are dated after that session).  Headless, lock step, save1's input on a copy of the game directory with the
  play copy's WORK\LEV022.DAT: the owner's direct and machine binaries and this branch's builds before the fix all keep
  the monster dead (SAVE00\LEV022.DAT: flags 12000000, hp 0) and every shown page differs; with a clean WORK all four
  have it.  The game's own code behaves so on DOS too (level_open reads WORK first): not a game defect.
- *Fix (launcher only):* main.c work_clear, R.EXE's three calls, on the DOS-name layer (dosfs port_chdir / fcb_delete,
  drive D:); in lock step the files are logged first (`file after CODE.2:`), as `file after CODE.1:` does for CHARS.  No
  game, engine or backend change.  docs/RUNNING.md says it.
- *Real time (the owner's way of playing), CODE.2 with chars1's CHARS, the start-up messages clicked away, the quick save
  at 5.0 .. 8.2 s:* direct, clean WORK: monster present in 41 of 41 runs (hit points 15, at cell 227 or nearby); with
  the stale WORK\LEV022.DAT: absent in every run of the builds before the fix (direct and machine), present in every run
  after it (both backends; the sdl-rt checks below).  Neither the tick delivery (late ticks while loading), the heap,
  the file wrappers nor the resource cache was involved: with a clean WORK the monster is never missing.
- *save1's LEV022.DAT byte (5.G open point 1; 5.J / 5.L): found here independently of lane 5.P and merged with 5.P's
  version (above), which is the one kept.*  A probe of every rng_seed / rng_next with its caller (temporary, not
  committed) showed the same start-up seed 0 on both sides, then the fake mouse's re-seed with 1 at CODE.2's first reset,
  which the SDL lock step lacked (hit points 16 / 15); and the "one clock read fewer" is the fake's virtual clock set to
  1 at pf_irq_install.  5.P's glue.c pfsdl_mouse_reset and its CODE.2 start clock (machine.c / events.c) do both; this
  lane's equivalent changes (the clock taken at the install of the timer handler) were dropped in the merge.
- *Gates (only additions).*  New scenario work1: save1's steps with a WORK\LEV022.DAT
  planted whose monsters are dead (made at test time from the game directory's SAVE01\LEV022.DAT: hit points 0, absent
  bit), compared with the fake runs (no such file): exits, CHARS, 5 pages, the 4 files, and WORK empty at the end (fails
  before the fix: every page and the level differ); save1 also compares SAVE00\LEV022.DAT; the WORK files of the last CODE.2 run are read from the program's
  log (sdltest.py).  sdl-rt (both backends): newgame-0..4, real time with the same planted file, quick save at 5.0, 5.4,
  5.8, 6.2, 6.6 s (RAVENLOFT_INPUT, sdl.c: mouse button and letter keys at given seconds): SAVE00\LEV022.DAT must hold
  every monster present (fails before the fix).  t_contract (CODE.2): a directory emptied by the FCB delete between
  chdir in and chdir .. , a file beside it kept - identical on both backends, 3 hand checks.  e2e 7 of 7 on both
  backends.
- *Reported to lane 5.R (not changed here):* menu1's "Unable to open palette file" is the name "COLORS." (src/game/ui/
  frontend.c, src/game/spells/book.c) - DOS reads a trailing '.' as an empty extension, src/platform/host/dosfs.c looks
  for a file named "COLORS." (seen with an LD_PRELOAD trace of the opens).  This lane's main.c change touches the file
  lane 5.R names.
- *Defects:* none registered (the causes were the launcher and the harness).

**Status: 5.R (branch `refactor-5r` from 8bee12ed; 2026-12-07): loading a saved game on the SDL program.**
- *The report.*  Play test of the SDL direct build: loading the release's quick-start save (SAVE01) from the title
  menu went back to the title menu; the same save loads under DOS.  Reproduced headless on both SDL backends with a copy
  of the owner's game directory; not with the tests' copies - they all rewrite INFO.DAT's CD letter to E:.
- *Cause 1 (the report): the CD's letter is the game directory's.*  The owner's INFO.DAT names the CD `D:\RLOFT` (the
  PC it was installed on had its CD at D:).  The host DOS-name layer (src/platform/host/dosfs.c: both SDL backends and
  the fake runs) gives the start directory the letter D:; pf_dosfs_mount (lane 5.F) then put the CD's root at D: and
  every change of directory failed its "below the drive's root" check: res_slot_clear's chdir "WORK" (src/res/slotdir.c)
  returned RES_SLOT_MISSING, nothing was copied into WORK, save_screen_load returned 1 - the title menu again (in the
  game: "restore failed").  The game never names its own drive (only the CD's, from INFO.DAT), so when the CD takes D:
  the game directory now becomes C:, as on the PC it was installed on.  File trace (PORT_FILE_TRACE=FILE, new): before
  `chdir WORK -> .../WORK = -1 (not below D: <cd>)`, after `chdir WORK = 0 (cwd C:\WORK)`, the FCB delete of WORK, the
  copy of SAVE01's two files, `open WORK\SAVE.DAT`, `open work\lev022.dat`.
- *Cause 2: "COLORS." (5.G's open question).*  DOS ends a name at trailing dots; the layer looked for a file named
  "COLORS." - the priest's and the mage's spell screens (book.c) and the intro's cards after the films (frontend.c)
  load their palette by that name: exit 01 "Unable to open palette file".  5.G's menu1 never reached the load screen:
  its clicks opened the priest's spell screen (the game menu's entries are columns; "Load Game 1" at row 34 column 55
  was PRAY there); fake and SDL failed alike, so the failure was pinned.
- *Cause 3 (found on the way): searches not run to their end.*  pf_file_size reads one entry of a _dos_findfirst; the
  layer kept each such search in its table until its last entry was taken, and after 63 of them every search failed
  (no file size: the sound loads, the slot copy).  DOS keeps a search in its record: a new search with the same record
  now ends the old one, a full table ends its oldest.
- *The original (T2).*  The same scripts as DOS integration runs under DOSBox-X (real file system, the fake input):
  manifest ldtitle (title load, a step), ldmenu (game-menu load), xqsave / xqload (quick save, a new start of the
  program, quick load); their expected files from the reference build: the original loads in each, and its screens
  and work files are the SDL program's and the fake runs', CRC for CRC (sdltest.py dos_golden).
- *Gates (additions only).*  t_sdl t_files_game: 13 checks (CD at D:, chdir WORK / FCB delete / chdir .., "COLORS.",
  "colors.", "SAVE01.\SAVE.DAT", 100 unfinished searches; 11 fail on the old layer).  e2e (both backends): menu1
  corrected (the game menu's LOAD, "Load Game 1", the loaded party's priest screen, QUIT / Yes: exit ff; WORK's files);
  load1 (title load, a step); load1d (the same with INFO.DAT's D:; on the old layer WORK stays empty and the run waits
  until its limit); xqsave1 -> xqload1 (two starts of the program on one game directory: scenario(after=)); each
  against the fake runs and the DOS run.  Not scripted: a save to a numbered slot - its click starts the name editor,
  which reads only keys while the click is still held for the fake mouse's 8 polls (fake and SDL alike: the click
  never ends, the name's keys are never given).
- *Defects:* none in the game (the DOS build of the same code loads); none registered.

**Status: 5.S (branch `refactor-5s` from refactor-int 8852ff04; 2026-12-07): the mode-X C code in src/platform/video;
the planar renderers of the view on the linear interface.**
- *T1: the move (owner's approval of 2026-12-07).*  src/platform/dos/vga_modex.c (the C twin of vga_modex.asm, linked by
  the DOS build's IMPL=c configuration and by both SDL builds on the VGA model) is src/platform/video/vga_modex.c; the
  assembler stays in src/platform/dos.  docs/refactor/phase4-rules.md section 8, "The platform's VGA code": the
  directory counts as platform code (scope `dos` for the DOS construct classes, every other class open), and it may
  hold only C code of the pf_video_* services on the VGA register interface - port I/O to the VGA, the video window,
  BIOS int 10h, cli / sti around the CRTC writes; no interrupt handler, int386 / intdos / _dos_*, REGS, DOS headers of
  the backend, DOS / DPMI / mouse interrupts (phase4work.py VIDEO_FORBIDDEN, checked by scope_check with self-check
  texts; four new scope cases).  Updated: order.txt cref lines, sdlprog.py (NATIVE_KEEP, VGA_ALLOWED, PORT_IO_FILES;
  BACKEND_DIRS gains the directory so the module's own calls stay unhooked), layers.py (draw files), probe.py (layer
  platform/video), cref.csv, the path column of warn-baseline / phase4-work / port-probe (a path edit, no
  regeneration), comments, native-inventory.md.  Gate b4 unchanged (CODE1 397 / CODE2 722 equivalent, 0 different);
  scope OPEN 173 / dos 344 as before; cref 82 of 82; mutation records stale 0 of 403.
- *T2: the view's planar renderers lifted (native-inventory.md section 9, "Result (lane 5.S)").*  compass_shade
  (misc.c), view_fill_floor / view_fill_ceiling / view_draw_decal_quad / view_draw_textured_plane (floor.c),
  view_draw_walls' column drawing (raycast.c draw_run, scale_direct; colscale.h's scaler stores into pixels),
  view_draw_scaled_sprite's columns (sprscale.c draw_columns): linear text under PF_VIDEO_LINEAR beside the unchanged
  planar text (IMPL=c objects identical apart from the dependency record; quad_span one text through macros).  New
  linear service pf_video_address_pixels for the page handed over as g_view_page_base.  sdlprog.py planar_check matches
  planar names under their original names too (it missed sprscale.c's pf_video_set_plane_mask = FUN_0004395c).  Exit
  number unchanged (OPEN 173).  Proof: misc, floor, cast, vsprite and the
  whole suite on `test HOST linear` (210 ok, 27 SKIP-HOST) against the assembler's expected files; 16 of 17 mutants
  killed, the survivor
  (a sprite run's third byte column) is a path no test reaches in either storage (the planar mutant survives too).
  Left: the register mirrors, g_view_page_base, the plane-major sprite format of the platform (section 9).
- *Defects:* none registered.

**Status: 5.T (branch `refactor-5t` from refactor-int 413fc473; 2026-12-08): the direct build without the VGA.**
- *Item 1, the register selections.*  No service of the mode-X code depends on the map mask, read map or graphics mode
  left behind (each selects its own; the mode is 40h between calls), shown by tests/sdl/t_vidnat.c, which scrambles
  map mask and read map before every mode-X call and requires the plain graphics controller after it.  The direct
  build's game objects get PF_VIDEO_NATIVE (tools/port/hosttest.py, sdlprog.py): include/vram.h's VMAPMASK / VREADMAP /
  VGCMODE are no-ops there, the linear texts of raycast.c / floor.c / sprscale.c select planes through VPLANES
  (pf_video_set_plane_mask on the linear host configuration, whose tests log the selections: same expected files), and
  pf_video_set_plane_mask is not compiled.  Planar texts unchanged after preprocessing.
- *Item 2, g_view_page_base.*  On the direct build a handle of the video interface (pf_video_page_base: page << 16;
  pf_video_address_pixels turns handle + byte column offset into pixels); the Mode X backends keep the window address
  (vpage.c).  The unit tests misc / floor keep setting the Mode X value themselves: linking vpage.c into them would make
  floor unlinkable against tag phase3 (phase4-check) and stale their records (native-inventory.md section 9).
- *Item 3, the platform's drawing.*  src/platform/native/video.c (per program) and display.c (per process): every
  pf_video_* service on linear pixels, no port, register, plane or window; front-end API machine.h pfm_scanout /
  pfm_shown_address (sdl.c, script.c; machine.c on the VGA model); native.c's own mouse guard; events.c's
  pfn_wait_retrace.  The direct program links no vga_modex.c, vga.c or mousecb.c; direct_check requires no port I/O, no
  cli / sti, no VGA model service (VGA_MODEL), no planar name above the platform (PLANAR_LEFT empty) and no code stub.
  Proof: t_vidnat (in `make sdl-test`, both backends; 60000 random calls of every service per program, all pixels,
  picture, palette, shown page, held sections compared after each: 0 differences; 8 of 10 video.c mutants killed, the
  survivors unreachable / equivalent), t_sdl's display checks, the six lock-step e2e scenarios and the real-time rows
  of the direct program against the same expected files.
- *Item 4.*  Mouse units kept (interface units = DOS driver's; one conversion per direction).  Searches / drives /
  directories still per backend over the C library's DOS calls served by dosfs.c (native-inventory.md section 9).
- *Item 5 (note).*  The engine code in CODE.2's ail.asm would move by splitting the assembler file at the boundary
  with the image kept byte-identical (native-inventory.md section 9, "Result (lane 5.T)").
- Gate b4 unchanged (the DOS build compiles none of the changed engine texts differently); *Defects:* none registered.

**Status: 5.U (branch `refactor-5u` from refactor-int 413fc473; 2026-12-08): the 64-bit build of the SDL direct program,
the last step of 5.10 (owner's decision of 2026-11-29).**
- *Inventory* (docs/refactor/bits64-inventory.md sections 1 - 3, measured by compiling every unit of the direct program
  `-m32` and `-m64`): `long` 290 lines in 31 files (all 32-bit quantities); pointer / integer casts of different size 13
  (248 with a 32-bit `long`); implicit pointer / int conversions 0 (phase 4 typed them); data objects holding pointers
  168 (148 of the original, 20 of the refactor); 25 struct types with 80 pointer members (the state objects game_state,
  world_state, world_data, chargen_state among them); the record checks container_type, res_header, sintab_masks and
  the state checks fail under `-m64`; RES_ENTRY_SIZE allocates the 9-byte cache entry by number; heap header, launcher
  block, machine code as data, assembler: 0 in the direct program; adjacent.txt pairs that read pointer storage (B162,
  the world_state pairs, B1102 through the state objects); addresses above 4 GB the game would see (heap, stack, argv).
- *Design* (section 4): the game keeps its 32-bit data model, its code is LP64.  Stored pointers are 4-byte slots
  holding an address below 2 GB (include/p32.h: P32T(T) / P32S / P32SP / P32_FN declare, P32_GET / P32_SET / P32_ADD /
  P32_POSTINC / P32_INIT / P32_IDX access - the plain C for the original compilers, Open Watcom 2 and the 32-bit host
  builds); `long` is 32 bits in the game's objects; the program's memory (heap arena, the game thread's stack, the
  direct backend's DOS blocks) lies below 2 GB (MAP_32BIT); initialised slots come from the 32-bit compile of the same
  source; the refactor's own native objects lie behind the ordered data.  So the layout, the bytes the out-of-bounds
  defects read and the saved files are those of the 32-bit builds, and the layout audit applies unchanged.  Widening
  (native pointers, 64-bit layouts) was measured and not chosen: it moves the bytes behind 168 objects and 25 types,
  gives 157 new audit candidates to review, and breaks B162 / B1102's targets for good.
- *Implementation* (section 5): about 1300 lines in 117 files converted mechanically; the DOS objects unchanged (gate
  b / b4: CODE1 397 / CODE2 722 equivalent, 0 different); sdlprog.py --bits=64 with a storage check (every data object
  of the original the same size in both compiles: 0 / 0 not converted); layoutaudit.py --bits64.  Found by running:
  three pointer objects defined by assembler data (g_quad_texture, s_sprite_scaler_table, s_sprite_column_ptr), and
  B1120's index -1 in an unsigned (item_is_weapon: the 32-bit wrap; P32_IDX).
- *Tests* (gcc and clang, 64-bit): the e2e lock-step scenarios 10 of 10 and chars against the same fake runs and
  expected files (CHARS, the save slots, WORK, SAVE.DAT byte for byte), the real-time tests, the layout audit (703
  objects at their DOS map distances, 35 adjacent pairs).  New gate rows `build SDL direct 64`, `layout-audit SDL direct
  64`, `sdl-test direct 64`, `sdl-rt direct 64` and the clang four; gates-quick builds and audits the gcc one.
- *Merge of 5.V:* the 64-bit rows pass its 11 scenarios (every program run compared with the DOS runs of the
  original, slsave1 / slload1 included), gcc and clang.
- *Merge of 5.T:* video.c per program with the game's widths; t_vidnat runs at 64 bits too (`sdl-test direct 64` =
  unit + e2e) and found struct pfn_display's `start` read as 4 bytes by video.c and 8 by display.c (now `unsigned`).
- *Left:* t_sdl.c and the backend contract (t_contract.c) run 32-bit only; no 64-bit sanitizer build;
  wraps and assembler-defined pointers no test reaches would show only at run time (p32_fault or a crash).  No defect
  registered (B1120 found again).

**Status: 5.V (branch `refactor-5v` from refactor-int e0b9fd6f; 2026-12-08): the original under DOSBox-X as the
reference of every SDL lock-step scenario; a save to a numbered slot; the engine code out of ail.asm.**
- *Every program run of every scenario against the DOS run (tools/port/sdltest.py dos_steps).*  5.R compared the screens
  and files of the last run of four scenarios with DOS integration runs.  Now each program run of each e2e scenario has
  a DOS integration run of the same script with the same launcher block under DOSBox-X, its expected file made by
  `make goldens` from the reference build (tests/expected-local, game-derived: not committed), and is compared on the
  exit code, the shown pages and the files of the SDL program's run, and on the fake run's event log (FAKE.LOG: every
  event with the virtual clock of its delivery - the SDL script is made from it, so the DOS run's clocks are the
  script's).  New manifest rows: sdtitle (title1: the title menu's "create characters", exit 0a), sdchars (chars1's
  input with the block CODE.2 leaves, 64:1,08:71,72:1 - chars1 itself has the zero block of the scenario chars),
  sdgame, sdwalk, sdinv, sdsave (game1, walk1, inv1, save1 with chars1's CHARS), slsave / slload (below).  Steps:
  chars [chars1]; sdl1 [sdtitle, sdchars, sdgame]; walk1, inv1, save1, menu1 [sdtitle, sdchars, sdwalk / sdinv /
  sdsave / ldmenu]; work1 [sdtitle, sdchars, sdsave]; load1, load1d [ldtitle]; xqsave1 [sdtitle, sdchars, xqsave],
  xqload1 [xqload]; slsave1 [sdtitle, sdchars, slsave], slload1 [slload].  work1 is compared with save1's DOS run: its
  planted WORK\LEV022.DAT is what an earlier session leaves, and the integration runs, like the original launcher
  (which empties WORK), start without it - the same outcome is what the scenario requires.  load1d (INFO.DAT's CD at
  D:) against ldtitle (E:): the letter is the host layer's concern, the original's behaviour is the same.  No scenario
  was left out: none of them depends on real time (the real-time checks are sdl-rt's, not scenarios).
- *A save to a numbered slot (5.R's open point).*  The click on a slot of the save screen starts the name editor while
  the button is still down; the editor reads keys only, so the fake mouse (which ends a click at its 8th status poll)
  never let it go and the name's keys behind it were never given.  The real driver reports the release by its
  interrupt whenever the button comes up, whatever the program does: now the fake mouse of CODE.2 lets a held click go
  when the program waits for a key (src/platform/fake/mouse_c2.c fk_mouse_release_held, called by irq_c2.c key_wait),
  through the game's callback as at the 8th poll; the SDL script does the same at the glue's new wait point
  (glue.c pfm_wait_point before a key wait; script.c), and a CODE.2 key taken by a wait ends there with its break, as
  the fake's key wait consumes it.  No existing expected file changed.  New scenario slsave1 -> slload1: R.EXE's
  sequence, a step, the game menu's SAVE, the second slot, the name SLOTB typed and Enter (SAVE02 written), QUIT /
  Yes; the next start of the program on the same directory loads slot 2 from the title menu and steps: on all backends
  and against the DOS runs slsave / slload.  The fake backend's files are part of every integration test's key:
  world1's mutation record was run again (1 of 1 killed).
- *Results.*  Every comparison equal on both SDL backends (machine and direct): 13 scenarios (xqsave1 / xqload1 and
  slsave1 / slload1 counted as one result each: 11), 29 program runs compared with DOS runs - no difference between the
  original, the fake runs and the SDL program.
- *The engine code out of ail.asm: tried, reverted.*  The module's code is engine - AIL - engine, so it takes three
  objects, not two; with three (sprscale.asm's code segment byte-aligned) WLINK reproduces every address and every
  loaded byte, but gates b / b4 report 5 functions and 1 data object of CODE.2 different, all of them the comparator's
  attribution of unnamed bytes to the public symbol in front of them inside one object (view_project_point's extent
  over the AIL's unnamed helpers, the AIL's constant named through it, the drawer's data segment).  Passing would need a
  change of lediff's rule (owner) - not done; details in docs/refactor/native-inventory.md section 9 item 5.
- *Defects:* none registered.

**Status: 5.W (branch `refactor-5w` from refactor-int 18b08cb8; 2026-12-08): the engine code out of ail.asm, under the
owner's module-split rule.**
- *The rule (approved by the owner on 2026-12-08; docs/refactor/phase4-rules.md section 8, "The module-split rule").*  A
  module split is accepted when every loaded page byte and every symbol address is identical and the fixup records are
  the same set - nothing weaker.  Implemented as a list, link/modular/splits.txt (`[CODE1:|CODE2:]OLD STEP NEW1 NEW2
  ...`), read by gates b and b4 (lediff.py `--splits`, phase3ref.py b4), the coverage gate and the layout audit.  For a
  listed split the build links, lediff.verify_split checks over the old module's range, every segment: the new parts
  follow one another and lie where the unsplit module would (its alignment, its length), every symbol of the module at
  the same offset and no other, the fixup records the same set (inside targets by offset, outside ones by symbol +
  offset), every loaded byte the same but those fields and the rel32 of a call out of the range to the same symbol + offset;
  any difference fails the gate (`splits: BROKEN`).  Then the objects are attributed as the old module.  Unlisted modules
  are compared as before.  Self-check: tools/refactor/splitrule.py, 22 cases run by every gate b / b4 that reads the list
  (a byte changed in code, unnamed bytes or data, a symbol moved / missing / added, a fixup retargeted inside or outside,
  missing or of another type, a call out of or inside the module changed, a wrong placement, another object between, one
  byte longer, an incomplete split: each reported; the split as linked and the module moved as a whole: verified).
- *The split.*  5.V's three files, unchanged: src/engine/view/x86/vmath.asm, src/thirdparty/ail/ail.asm,
  src/engine/view/x86/sprscale.asm, linked in that order where a45680 was (link/modular/CODE2/order.txt; the exact text of
  the module, link/exact/CODE2/a45680.lst, the same).  CODE.2 with and without it: same objects, page bytes and fixup
  set, same map but the module names.  Gate b CODE1 288 / CODE2 500, gate b4 CODE1 397 / CODE2 722 equivalent, 0 different,
  `splits: VERIFIED`; IMPL=c and PERTURB=1 gate b pass too.  The layout audit is unchanged (CODE2: 352 window edges,
  325 candidates, all reviewed).
- *The layer rule, literal.*  layers.py: the AIL rule's area exception is gone (any symbol of src/thirdparty/ail other
  than the pf_audio.h names counts), and ail_contents: every public symbol of the AIL objects must be the run-time's
  (names database area lib:*), with a self-check (an AIL entry given to the engine must be found).  `make layers`: 0
  upward calls, 0 references, 0 foreign symbols in both programs.  The local routines of a split object are named from
  its first public routine's address (name_local_routines; the object names vmath / sprscale carry none).
- *Tests.*  vmath, vsprite, cast, move2, view and view2 linked ail.asm for engine code; they link the routines by name
  now (fixed_mul_trig / math_abs / view_draw_scaled_sprite: the modular build takes vmath.asm / sprscale.asm, the
  reference the module), no symbol of the module or of the AIL stubbed, expected files unchanged, green in the modular,
  reference, phase3, IMPL=c and PERTURB=1 configurations.  `mutrec.py stale` named the 9 records keyed by those manifest
  lines (move2 party_motion_update; view rest_area_enclosed, rest_blocked, save_update_fixture_flag; view2
  move_cell_has_exit_gate, move_hits_monster, move_point_in_hostile, move_step_vector, view_pick_sprite_frame): all run
  again, each with the counts it had (11/14, 5/5, 16/16, 4/23, 4/4, 7/7, 8/8, 8/8, 24/24); 0 stale after.
- *Defects:* none registered.

**Status: 5.X (branch `refactor-5x` from refactor-int 10017b3a; 2026-12-08): the leftovers of phase 5 (owner's instruction
of 2026-12-08).**  All lossless: every DOS object the same but its line records (tools/refactor/objdiff.py against the
build of 10017b3a), gate b4 CODE1 397 / CODE2 722 equivalent, 0 different, splits VERIFIED; no expected file changed.
- *1. 64-bit coverage (done).*  t_sdl (with t_vgalin, t_vidnat) and the backend contract build and pass at 64 bits, gcc
  and clang (`sdl-test direct 64` rows: the direct variant 64-bit against the 32-bit machine variant; the low arena's
  blocks below 2 GB a new t_sdl check).  New: `make SDL=1 BITS=64 SAN=1` (build/sdl-san-direct-64) with gate rows `build
  SDL direct 64 san`, `sdl-test direct 64 san` (unit, contract, 11 scenarios; sdltest.py san_report lists every sanitizer
  report by site and fails the 64-bit row on a misaligned pointer access - a native pointer in the DOS layout - or an
  AddressSanitizer error).  Its first run found two real 64-bit defects of the conversion (docs/refactor/bits64-inventory.md
  class 18): the font block's sprite set and the sky sets' elements, stored as 8-byte pointers in 4-byte places (the
  first four glyph widths overwritten; a block's slack).  Fixed at the cause (slots: rescodes.h FONT_SPRITE_SET, p32.h
  P32SP elements), 29 accesses in font.c, text.c, automap.c, inventory.c, gamedata.c, sky.c.
- *2. The untested paths (done).*  New unit test vsprwide (tests/engine/view/x86/t_vsprw.c: one synthetic tile with
  columns 5 to 7 screen columns wide, so that runs reach a third byte column at every phase; 25 cases; expected file from
  the reference, the original assembler; vsprite untouched): 5.S's survivor killed in both texts (planar `dst + 2` ->
  `dst + 1`: IMPL=c under DOSBox-X and the planar host, 24 lines differ; linear `dst + 8` -> `dst + 4`: linear host, 24
  of 28), vsprite passes both mutants.  t_vidnat calls both clipped blits with 0x10003 rows after its random sequence:
  5.T's video.c survivor (the shaded blit's `r & 0xffff` dropped) killed in both programs (2 differences each).
- *3. Mouse units (done).*  The interface's one call in driver units, the column range, is pf_mouse_set_cols in pixels
  (include/pf_input.h); for the DOS build a macro of c1pf.h / c2pf.h gives the original's call with the same constants;
  the direct backend implements it (PF_MOUSE_PIXELS) and no longer has pf_mouse_set_range_x (direct_check).
- *4. Searches, drives, directories (left, with the reason).*  docs/refactor/native-inventory.md section 9, "Result
  (lane 5.X)": DOS constructs in src/platform/common are `open` marks, the direct program links nothing of
  src/platform/dos, and a neutral layer below changes the original's functions; the logic behind the calls is shared
  already (dosfs.c).
- *5. Key-state declarations (done).*  c1pf.h / c2pf.h -> c1eng.h / c2eng.h (the seven key-state objects; their area
  in names/CODE1.csv / CODE2.csv is engine:input, so that decls.py gen puts them there too); the readers' pf_key_*
  declarations stay with the interface (the fake backend defines them in the engine's place).
- *6. misc / floor page address (left, with the reason).*  A test through the interface would hand the routines the
  same value on every configuration the unit harness has; the handle path is the direct program's (t_vidnat, the
  scenarios).
- *Gates.*  `make gates-quick` on each commit (252 tests ok, gate b4 as above, the SDL builds at 32 and 64 bits); the
  rows of the 64-bit build: `sdl-test direct 64` (gcc, clang) unit 338 checks, t_vgalin / t_vidnat 0 differences,
  contract 186 / 191 lines identical, 11 scenarios; `sdl-test direct 64 san` the same with 0 reports of the two 64-bit
  classes (797 others at 65 sites, listed).  No expected file changed; mutation records stale 0 of 403; exit number
  OPEN 173 as before.
- *Defects:* none of the game registered (the two found are the 64-bit conversion's, fixed).

### 6.7 Phase 6 - improvements (not lossless, by definition)

Policy: one switch per change (`FIX_xxx` in one header, default off), a note in `docs/fixes.md` (what the original
does, evidence, what the fix does, which tests change), and the default configuration keeps passing the whole
suite. A fix comes with its own tests, whose expected values are written by hand and reviewed (they cannot come
from the original, which has the bug); with the switch on, the characterisation tests that pin the old behaviour
are listed as expected failures. Candidates seen in this investigation: frame-rate-bound simulation (section 3.3),
reseeding of `rand` in render code (section 3.5), the 15-byte write (section 3.6), the flag test returning -1 for bit 31
(experiment 15), the latch copy in horizontal scrolling and the off-by-one patches of the scaled blits (4.7),
`NPCS.DAT` / `OBJECTS.DAT` handles left open when the count is zero, the early prototypes that contradict
definitions (experiment 9).

#### Status: 6.A (fix switches, the shortlist, the first batch)

The owner has not decided yet which defects get fixes, nor frame-rate decoupling or save compatibility: every default
build stays what phase 5 left (gate b4 CODE1 397 / CODE2 722 equivalent, 0 different; every existing test unchanged).
Fixes exist only behind switches that are off by default.

The mechanism (tools/fixes.py, `make fix-check`; docs/fixes.md describes each switch):
- `include/fixes.h`: one macro per register entry, `FIX_<id>` (`FIX_B144`), `#define`d 0.  A fixed source file includes
  it and keeps the original text in the `#else` branch of `#if FIX_<id>`, so the default build's preprocessed text is
  the original's (gate b4 and the object comparison show it: the default objects do not change).
- `make FIX=B144,B200` or `FIX=all`: the named switches turned on in the copy of include/fixes.h the build gives its
  compiler (no command-line define: the DOS command line has 127 characters) - for the DOS build (`make FIX=...`:
  build/modular-fix, no gate b / b4; `OW2=1`: build/ow2-fix), the host build (`HOST=1`: build/port/host/<arch>-fix)
  and the SDL program (`SDL=1`: build/sdl-direct-fix); every C file of the game and of the tests sees the same set.
  `make test FIX=...` (DOSBox-X), `make test HOST=1 FIX=...`, `make sdl-test FIX=...` test those builds; a build
  records its set (FIX.TXT) and a test run on it refuses another one.
- Tests: tests/fixes.txt (the manifest's format plus `fix=ID`) holds the tests of the fixed behaviour, run when the set
  holds their switches, with expected files written by hand in tests/expected-fix/; tests/fix-expect.txt lists the
  tests of the manifest that pin an original behaviour a switch changes - with the switch on they must DIFF (verdict
  FIX-DIFF), a pass fails.  The register docs/refactor/original-bugs.md has the column `fix`.
- `make fix-check` (a gate, also in gates-quick): the header's switches, the register's column, the FIX_ names in
  src/, include/ and tests/ (each a switch, each file that tests one includes the header, no dead switch), a test and a
  docs/fixes.md section per switch, no FIX_ define in the build's inputs, FIX empty by default.  Gate rows `build FIX`,
  `test FIX`, `build OW2 FIX`, `build HOST FIX`, `test HOST FIX`, `build SDL direct FIX`, `sdl-test direct FIX` build and
  test FIX=all.

The shortlist for the owner: every entry of the register (208 with B1121, which lane 6.B found; B149 withdrawn) in one group.

(a) memory safety, crash or undefined behaviour a player or a modern platform can hit - 53:

| id | what the player sees | sure | fix |
|---|---|---|---|
| B015 | CODE.1 twin of B099: pf_mem_free(0) faults instead of warning | guess | local; in FIX_B099 |
| B016 | CODE.1 twin of B099 (the same null test) | likely | local; in FIX_B099 |
| B017 | CODE.1 font load: an uninitialised flag may re-enable the quit key while it is off | certain | switch `FIX_B017`, off |
| B022 | CODE.1 music start-up out of DOS memory: one selector freed eight times, seven leaked | certain | local (next batch: its test needs the AIL fakes of t_snd) |
| B028 | floor shading reads one entry behind a 128-entry table (a wrong shade at one distance) | likely | asm + C reference, local |
| B034 | every options screen leaks one saved screen strip (heap use grows over a long session) | likely | local |
| B035 | resting with nobody to heal reads an uninitialised "heal" answer (the healing-cell tests of the same entry are rules, (e)) | certain | switch `FIX_B035`, off |
| B040 | leaving the load screen with the right button leaks ten screen strips | likely | local |
| B041 | the same for the save screen | likely | local |
| B043 | a missile spell of a caster without a mage class slot multiplies by an uninitialised value | certain | local, but the value is an owner decision (balance) |
| B050 | the "pick a monster" prompt appears with no monster visible (the scan reads one entry past the list) | certain | switch `FIX_B050`, off |
| B051 | damage spell fan: see B200 / B201 / B204; an early return leaves effect records and skips the redraw | certain | FIX for B200/B201/B204; the early return is local |
| B058 | experience awarded while no member can act divides by zero (a divide fault) | certain | switch `FIX_B058`, off |
| B061 | inventory: clicking the off-hand slot with an empty hand reads item record -1 | likely | local |
| B068 | the dissolving fixture of the story leaves a garbage fixture in the level (two records read past the list) | certain | switch `FIX_B068`, off |
| B080 | a random able member is searched for ever when nobody can act (hang) | certain | moderate (callers must take "nobody") |
| B088 | CODE.2 twin of B022 | certain | local (next batch, as B022) |
| B097 | CODE.2 twin of B017 | certain | switch `FIX_B097`, off |
| B099 | pf_mem_free(0) faults instead of warning | certain | switch `FIX_B099`, off |
| B100 | a sound effect whose resource is missing dereferences null | likely | local |
| B106 | the first step after entering a level reads / writes the map at a negative index | likely | local |
| B120 | a cinematic run past 320 pixels writes past g_text_buf | certain | asm + C reference; layout |
| B134 | the sprite remap reads one byte behind the block (AddressSanitizer) | certain | asm + C reference, local |
| B139 | clicking a switch wall whose texture is no switch scans past the switch table (B900: through memory) | certain | switch `FIX_B139`, off |
| B140 | a hand click with flags 8 and nothing held reads item record -1 | likely | local |
| B143 | a far wall click that finds no texture row uses an uninitialised row | likely | local |
| B144 | with 300 floor items the next drop writes past the floor item table | certain | switch `FIX_B144`, off |
| B151 | a damaged save or level file with large counts overruns the tables | certain | moderate (several counts) |
| B160 | characters 0x80..0xff advance the text cursor by a heap byte | likely | local (text.c, both programs) |
| B161 | a run of more than eight equal wall columns reads past the plane mask table | likely | asm + C reference |
| B162 | a strength above 23 reads past the encumbrance table | likely | local |
| B163 | a 13th held key is written behind the held-key list (CODE.2: into g_dos_find_buf) | likely | local |
| B200 | a large damage spell fan writes effect records over the party position | certain | switch `FIX_B200`, off |
| B201 | the fan's monster loop reads (and may damage) the record behind the last monster | certain | switch `FIX_B201`, off |
| B202 | Strahd's possession with no member to possess writes a fifth party record | certain | switch `FIX_B202`, off |
| B203 | sprites in view columns 256..299 read wall heights behind the 256-entry column table | certain | layout (the table and its writer) |
| B204 | a fan ray leaving the map to the top or left reads (and may open) map words ahead of the map | certain | switch `FIX_B204`, off |
| B221 | pin of B043 | certain | with B043 |
| B261 | the automap fills 256 bytes into the 177-byte g_text_buf (no visible effect) | certain | layout (the object's size) |
| B500 | a spell panel click above the first line casts through the entry before the list | certain | switch `FIX_B500`, off |
| B550 | the title cursor remap fills 256 bytes into g_text_buf (as B261) | certain | layout |
| B740 | a truncated work file seeks to an uninitialised offset | certain | local |
| B900 | B139 run through the address space | certain | in FIX_B139 |
| B1064 | Windows / menu keys, F13+, 0x80: the key code is read behind the 89-entry table | certain | switch `FIX_B1064`, off |
| B1081 | the dialogue writes into string literals (faults where literals are read-only) | certain | moderate (a copy of the text) |
| B1084 | an all-members effect with no living member copies the panel at an uninitialised row | certain | switch `FIX_B1084`, off |
| B1100 | the scaled card blits read one byte behind the sprite (AddressSanitizer) | likely | asm + C reference, local |
| B1101 | the cursor shape table is copied from behind its block (AddressSanitizer; cause not read) | guess | unknown until read |
| B1102 | a returning dagger / axe dropped into the view comes back to member 7 (writes behind the party) | certain | local (owner of a dropped item) |
| B1103 | a monster missile tests and may write the panels of member -1 | likely | local |
| B1104 | strength drained below 0 wraps to 255 and reads the saving throw tables as damage bonus | likely | local, but the floor is a rule (e) |
| B1120 | an empty hand asks the item table about item -1 (heap bookkeeping bytes) | likely | local |
| B1121 | started without the CD, the fatal clean-up releases resource groups from an unwritten group table (a crash where the heap block was reused) | certain | local (set the count as the files open, or clear the table); registered for lane 6.B |

(b) wrong game rules or behaviour visible to the player - 22:

| id | what the player sees | sure | fix |
|---|---|---|---|
| B012 | CODE.1: a drive letter counted from 0 where DOS counts from 1 (start from another drive) | likely | local; DOS only |
| B013 | the same in pf_dos_print's drive check | likely | local; DOS only |
| B031 | the automap shows fixture icons of the live level for a saved one and floor items at monster positions | likely | local |
| B036 | a wandering monster during rest is placed by the party's row instead of its column | likely | local |
| B038 | after a failed quick load the save path stays cut (SAVE00) | likely | local |
| B039 | after a failed quick save the save path stays cut: later saves go to the wrong path | certain | local |
| B048 | Knock opens the wrong cell (row computed as pos % height) | likely | local |
| B049 | Lock Door locks the wrong cell (the same) | likely | local |
| B060 | a container's weight check subtracts the weight of another item | likely | local |
| B064 | the character sheet's "Max:" ignores strength spells and items | likely | local |
| B065 | a click beside the dialogue answers still picks an answer (column test never true) | certain | local |
| B101 | targeting at the cursor skips only near hostile monsters (one-sided window) | likely | local |
| B104 | monsters "cannot see" a party with no living member; hit dice compared unsigned | likely | local |
| B105 | secret doors are spotted for the cell the party left, not the one it enters | likely | local |
| B107 | strafing overwrites the forward speed and walks at +-90 degrees the other way | likely | local |
| B108 | a turn of more than 360 degrees in one frame leaves the facing outside 0..359 | likely | local |
| B109 | a mirror wall touched with the quest flag clear moves the party to stale coordinates | likely | local |
| B110 | door cells without a marker never block | likely | local |
| B141 | sprites starting left of column 0 cannot be clicked; a click without the main button falls through | likely | local |
| B142 | a bystander type outside the greeting switch makes the party walk instead | likely | local |
| B210 | a game-menu request made during the magnifier is lost | certain | local |
| B520 | clicking a hand that is cooling down stops the game clock one more level each time | likely | local |

(c) cosmetic (picture, sound, text) - 19: B030, B037, B046, B082, B085, B087, B094, B112, B119, B124, B133, B145, B154, B156, B157, B180, B450, B630, B761.

(d) harmless or unreachable (dead code, inputs the callers or the game's data never give, values nobody reads, layout pins, only a damaged file) - 90: B001, B002, B003, B004, B005, B006, B009, B010, B011, B014, B018, B019, B020, B021, B023, B024, B025, B026, B027, B029, B053, B059, B062, B063, B067, B069, B070, B071, B072, B073, B074, B075, B076, B084, B089, B090, B091, B092, B093, B095, B096, B098, B102, B103, B111, B113, B114, B115, B116, B117, B118, B121, B122, B123, B125, B126, B127, B128, B129, B130, B131, B132, B135, B136, B137, B138, B146, B147, B148, B153, B155, B158, B159, B220, B330, B400, B631, B650, B700, B741, B760, B800, B1060, B1061, B1062, B1063, B1080, B1082, B1083, B1105.

(e) the fix would change save files or game balance - owner decision - 24: B007, B008, B032, B033, B042, B044, B045, B047, B052, B054, B055, B056, B057, B066, B077, B078, B079, B081, B083, B086, B150, B152, B260, B510.  Among them the rules the original plainly gets wrong (B054 every class levels as a fighter, B055 enchanted-weapon immunities, B057 the item 0x4a specials, B042 priest slots by the mage table, B044 Cure Serious / resurrection, B045 Armour, B052 Turn Undead, B083 the ointment, B086 the tome of evil, B510 the monsters of type 0x2a never revived) and the save file bytes (B032, B033, B150, B152, B260).

The first batch (switches, all off by default; group (a), `certain`, a local fix, no save format change): 16 switches - `FIX_B017`, `FIX_B035`, `FIX_B050`, `FIX_B058`, `FIX_B068`, `FIX_B097`, `FIX_B099`, `FIX_B139`, `FIX_B144`, `FIX_B200`, `FIX_B201`, `FIX_B202`, `FIX_B204`, `FIX_B500`, `FIX_B1064`, `FIX_B1084` (B099 also covers its CODE.1 twins B015 / B016, B139 covers B900, B200 / B201 / B204 are the parts of B051); each with its test in tests/fixes.txt (fx_<id>) and a section in docs/fixes.md.
With every switch on (FIX=all) exactly the functions with a switch differ from the default build (lediff of
build/modular and build/modular-fix: CODE.1 4, CODE.2 14 functions, the twins counted in both), and the tests that pin
an original behaviour a switch changes are, as tests/fix-expect.txt lists them: mem1 (B099), script (B202), tgt1 and
spl2 (B050, B200, B204, B1084), inter2 (B139, B144), dlg1 and dlg2 (B068), rest1 (B035).  Note on B035: in rest1's
cases the uninitialised answer is non-zero (DOS and native alike), so the original's effective behaviour is that the
healers heal without being asked; FIX_B035 makes it "no", the alternative (ask) is the owner's choice.
Left for later batches: the other (a) entries - local fixes first: B022 / B088 (the test needs the AIL fakes of t_snd), B034, B040, B041, B061, B100, B106, B140, B143, B160, B162, B163, B740, B1102, B1103, B1120; then those that need more than a local change: B080 (the callers must take "nobody"), B151 (several counts), B1081 (a copy of the text), the assembler ones with their C references (B028, B134, B161, B1100), the layout ones (B120, B203, B261, B550: an object's size), B043 / B1104 (the value or floor is a rule), B1101 (cause not read).  Group (b) is local throughout and waits for the owner's word, as do (c) and (e)..

**Status: 6.B (branch `refactor-6b` from refactor-int 10017b3a; 2026-12-08): the drop-in program and GitHub CI (owner's
instruction of 2026-12-08: "make the non-DOS build a drop-in replacement for the exe in the game folder, and GitHub CI
to build on tag").**  Not a fix of the game: no `FIX_` switch, the game's sources unchanged.
- *Drop-in.*  The program copied into the installed game's folder and started with no arguments plays (docs/RUNNING.md
  "Drop-in").  The game directory (src/app/sdl/locate.c): `--game`, else the program's own directory (SDL_GetBasePath),
  else the current directory, else RAVENLOFT_GAME - the first that holds INFO.DAT, LEVELS.DAT, RES0 and every RESn
  INFO.DAT keeps there (names in any case); none: exit 2 with the files and the places looked at.  The explicit
  `--game` comes first (the owner's order with the command line on top).  The CD: `--cd` / RAVENLOFT_CD as given; a
  sub-directory of the game directory holding INFO.DAT's directory and the RES files it puts on the CD; a CD image in
  the game directory (.iso, a cue sheet .cue / GOG's .ins with its .bin / .gog, a raw image without one); the drive
  INFO.DAT names and the CD-ROM drives (Windows), the mount points /media /run/media /mnt /cdrom /Volumes two levels
  deep (elsewhere); none: stderr names the places and the game runs as the DOS program with an empty drive (its own
  "Unable to open resource file").  `--no-cd`, RAVENLOFT.INI (the options without dashes, one per line, behind the
  command line's), Alt+Enter (window / full screen; the Enter does not reach the game - the DOS program had no use for
  it; F11 / F12 are game keys, map.c).  The launcher's WORK / AUTOMAPS / CHARS calls go through the DOS names
  (port_mkdir / port_unlink: a copied folder's `automaps` is AUTOMAPS, no second directory).
- *CD images* (src/platform/host/isofs.c, ~300 lines, no library): ISO 9660 level 1/2 (no Joliet / Rock Ridge), plain
  2048-byte or raw 2352-byte sectors (MODE1, MODE2 form 1), cue sheets.  Mounted on the DOS file model as a drive of
  another kind (dosfs.c pf_dosfs_mount_ops, additive: host_path resolves the drive's names through the image, read-only;
  _dos_findfirst lists its directories from the image; the readdir loop's entry step a function of its own, unchanged in
  effect): a file the game opens is copied out of the image once into a private mirror directory (TMPDIR), removed at
  exit; a search or size query copies nothing.
- *Build without the DOS toolchain* (tools/port/sdlfacts.py, link/sdl/CODE1.json, CODE2.json): what sdlprog.py takes from
  the DOS build - the IMPL=c object list, the OMF publics it uses, the two maps' data order / offsets / sizes and code
  names, the STACK segment, the image bytes (assembler objects' data, state initialisers from the reference image; the
  gap bytes between placed objects from the IMPL=c image) - recorded by every normal build (build/<b>/facts), merged from
  the gcc 32 / 64 direct builds and committed (`make sdl-facts`); `make SDL=1 BITS=64 STANDALONE=1` replays them
  (testrun's _objects_txt / names / mapinfo / image_bytes / config, hostprog.map_stack - a function of its own now) and
  builds build/sdl-direct-64-standalone/ravenloft from the repository alone.  The Watcom C library's bytes (not in the
  repository) are masked: CODE1 16 ranges, 105 non-zero bytes; CODE2 18 ranges, 112 (_iob, _fmode, __atexit,
  __nheapblk, __init_mode, _start_TI ...).  Compiles take -ffile-prefix-map (no checkout path in the program) and the link
  -rpath $ORIGIN (a libSDL3.so.0 beside the program first).
- *Equivalence.*  `make sdl-compare`: a clean clone's standalone build (no build/, environment without GAMEDIR / GAMEISO
  and the Watcom paths) against this tree's normal 64-bit build: every loaded section identical (.text, .rodata, .data,
  .eh_frame ...) but .pfprog1 105 / .pfprog2 112 bytes - exactly the masked ones.  The standalone program passes the
  64-bit row's tests: `make sdl-test BACKEND=direct BITS=64 STANDALONE=1 T='--unit --e2e'` 12 of 12 e2e scenarios with
  every DOS-run comparison of 5.V, t_vidnat, t_locate.
- *Tests.*  tests/sdl/t_locate.c (60 checks, no game data: discovery order and messages, INFO.DAT's flags, images plain /
  cue+raw / raw MODE2 made by the test, reads across sector bounds, the image drive on dosfs - reads, seeks, read-only,
  searches, chdir - and mixed-case names on a directory drive), 32 and 64 bits in `sdl-test` unit rows; e2e `dropin`
  (every e2e row): a copy of the game folder with lower-case names, the CD image linked in, the program copied in and
  started with no arguments (RES9, RES10 and the intro film CINE00.ANM opened from the image on E:, 8 s of real time,
  exit 0, one WORK / AUTOMAPS, no mirror left), the
  build's program started inside the folder, --no-cd; `smoke`: no game found (exit 2, the message).  Saves: the e2e
  scenarios of 5.V compare the SDL program's SAVE00 / SAVE02 / WORK files byte for byte with the DOS runs (save1,
  xqsave, slsave): the folder stays the DOS game's.  New gate rows `sdl-facts` (also gates-quick), `build SDL
  standalone 64`, `sdl-compare standalone 64`, `ci-test`.
- *Found by the tests: the program's fatal path without the CD.*  res_open_files sets the group count before the files
  are open; when RES9 cannot be opened, the fatal error's clean-up releases groups 9 and 10 with counts and entry tables
  read from the new, unwritten group table.  The 64-bit arena's fresh blocks are zero (the message, exit 1); the 32-bit
  builds' glibc chunks were reused memory (the machine build crashed before the message).  prog.c now takes the 32-bit
  blocks zeroed (calloc), as the DOS program's fresh heap at its start; the game's code unchanged.  An original defect
  that depends on uninitialised memory: registered as B1121 in docs/refactor/original-bugs.md (lane 6.A, group (a)).
- *Merge of 5.X:* link/sdl/CODE2.json rewritten (the font / sky slots moved two gap byte ranges); ci-test runs the unit
  tests at the build's width (5.X: t_sdl, t_vgalin, t_vidnat at 64 bits) and t_locate at both.
- *GitHub* (.github/workflows): ci.yml on every push / pull request, release.yml on tags `v*` and by hand: Ubuntu 24.04,
  SDL 3 (3.4.18) built from its release tag and cached (tools/ci/sdl3.sh, the video / audio development packages first:
  tools/ci/packages.sh), `make SDL=1 BITS=64 STANDALONE=1`, `make ci-test BITS=64 STANDALONE=1` (t_sdl, t_vgalin,
  t_vidnat 32 / 64, t_locate 32 / 64, smoke, the audio tests); release.yml packages (tools/ci/package.sh: the program
  without debug information, libSDL3.so.0, README.txt from this file's "Drop-in", LICENSE, LICENSE-ymfm, LICENSE-SDL3)
  and attaches the archive to the tag's release (gh, the default token, contents: write only in that job).  Verified here:
  the workflows' shell steps in a clean clone with GAMEDIR / GAMEISO unset and the Watcom paths pointing nowhere (but
  the package installation and SDL's build: the system's SDL 3.4.18 in their place): build, ci-test (unit, smoke,
  audio: PASS), package; the archive's program in a game-folder copy took the bundled libSDL3.so.0 ($ORIGIN) and ran;
  the YAML parsed (no actionlint here).  Not run on GitHub: the action versions, the SDL tag release-3.4.18, the
  packages' names on Ubuntu 24.04, the cache, `gh release`.
- *Windows: not built (no MinGW on this machine, no toolchain downloaded); what a port needs, measured in the tree.*
  The C of the platform is mostly portable (pthreads exist in MinGW-w64's winpthreads; locate.c and isofs.c have their
  `_WIN32` branches: drive letters, GetDriveType, _fullpath, _mkdir - uncompiled).  Linux-specific: prog.c's low arena
  (mmap MAP_32BIT -> VirtualAlloc with address hints below 2 GB), main.c's SIGUSR1 mask and alarm() (lock step only) and
  the `__LP64__` tests of compat.h / prog.c / events.c / main.c (Win64 is LLP64: `|| defined(_WIN64)`), dosfs.c's
  /dev/null handles 3 / 4, two-argument mkdir, strtok_r; dosshim.c's sys/wait.h.  The large part is the build:
  sdlprog.py's merge is ELF - `ld -r` with a SECTIONS script, readelf's `.data.NAME` sections (MinGW's -fdata-sections
  names them `.data$NAME` / `.rdata$NAME`), `.note.GNU-stack`, `-no-pie`, elf_x86_64, objcopy -G - and bits64_twin's
  32-bit twin compile (gcc -m32 -S; a MinGW x86-64 gcc has no -m32, i686-w64-mingw32's assembly has `_` names and COFF
  directives); the image must load below 2 GB (`--image-base`, no dynamic base / high-entropy VA: the slots' R_X86_64_32
  initialisers).  A port is a lane of its own with MinGW-w64 at hand (CI: Ubuntu's gcc-mingw-w64 or MSYS2), each step
  checked against the Linux program's data blocks as sdl-compare does.  *macOS:* no MAP_32BIT and, on 64-bit macOS,
  __PAGEZERO covers the low 4 GB - the 64-bit design (4-byte slots below 2 GB, 5.U) cannot run there; it would need the
  widened layout 5.U measured and did not choose.

#### Planned by the owner on 2026-12-11: 6.C, 6.D, 6.E (in this order)

All three follow the policy at the head of 6.7: a switch in `include/fixes.h` (default off), a register entry, a note
in `docs/fixes.md`, own tests with hand-written expectations, per-configuration verdicts in `tests/fix-expect.txt`, and
every default build and gate unchanged. One lane at a time; each is merged only with the full gates green.

**6.C - the dice no longer depend on drawing or on the clock (section 3.5).** Two generators behind `core/rng`: the
game's (every die of the rules) and a drawing one (sky, sprite pass, item description, the random border tiles of
dialogs and of the automap frame). With the switch on: the drawing sites seed and consume the drawing generator only;
the reseeds of the game generator from the BIOS tick / the tick counter inside the monster decision and the monster
attack are dropped; the game generator is seeded where the original seeds it for the player's sake (start-up, CODE.1's
roll screen) and nowhere else. The picture stays what it was (the drawing generator gets the seeds the sites pass
today). Tests: (1) a drawn frame, an item description, a dialog leave the game generator's next values unchanged;
(2) N monster decisions with a frozen and with a running tick give the same dice; (3) the drawing output for a pinned
seed equals the default build's (page CRC); (4) every test that pins a dice sequence listed with its verdict. Exit:
two runs of the same input script give the same game state on DOS, host and SDL without pinning the tick.

**Status: 6.C (branch `refactor-6c` from 14fb4bb6; 2026-12-11).**  One switch, `FIX_B1122` (register entry B1122,
`certain`; docs/fixes.md has the section and the table of every call site).  Default builds unchanged: gate b4 CODE1
397 / CODE2 722 equivalent, 0 different; every `#else` branch is the original text.
- *Generators.*  src/core/rng.c keeps the game's generator (rng_seed / rng_next, its 4 bytes of data where the library's
  seed stood); with the switch only, a second state and rng_draw_seed / rng_draw_next (the same algorithm), and in
  src/engine/gfx/draw.c the twin rng_draw_seed_from_ticks of rng_seed_from_ticks.  The test runners link rng.o for an
  object that calls only the drawing generator (testrun.py / hosttest.py uses_rng: names added, nothing else).
- *Sites* (docs/fixes.md, B1122): seeding sites 18 (CODE.1 2, CODE.2 16) - 3 kept on the game's generator (sys_init of
  both programs, CODE.1's chargen_step_review), 4 dropped (mon_think's two BIOS tick seeds, combat_monster_strike's and
  mon_respawn_random_cell's tick counter seeds - the last one not named in 3.5, found by the classification), 11 moved to
  the drawing generator with the seeds they pass (sprite pass, sky, the hourly sky reseed, item description, automap,
  manual check); functions that draw: CODE.1 1 (dice), CODE.2 33 - 18 game, 15 drawing (sprite collectors, sky, title
  bar, automap twice, manual check, stone frame, options background, confirm dialog, save screen, wipe, the music's
  choice twice, the dialogue's random picture).  Choices for the owner (listed there): the music choice and the manual
  question on the drawing generator; the effect frames of the ray fan, story remarks, the dialogue's speaker, the
  possessed member's line and the growl chance kept on the game's.
- *Tests* (tests/fixes.txt, expected files tests/expected-fix/code2/fx1122*.txt): fx1122m (test 2: 300 decisions, 300
  attacks, 40 respawns, frozen and moving clock: the same outcomes and no clock read; a mutant that keeps mon_think's
  reseed fails it), fx1122v / fx1122i / fx1122d / fx1122a (tests 1 and 3: the cases of vcol, inv1, hud2 and amap3 with
  the case's seed given to the drawing generator as well - the drawing logs and draw lists are those tests' expected
  lines from the reference, only the game generator's next value written by hand: the first value after the case's
  seed, i.e. untouched; the sky's clouds against the original's code on the game generator; whole frames with a sky and
  dying monsters).  All five pass on DOS and on the host (gcc -m32); with
  FIX=all as the gate rows run them (after the fmw follow-up): DOS 33 FIX-DIFF, 236 ok; host 31 FIX-DIFF, 2 FIX-FAIL (6.A's), 24 SKIP-HOST, 212
  ok; sdl-test direct FIX unit + e2e 12 of 12.
- *Verdicts* (tests/fix-expect.txt, from the runs with FIX=B1122 alone and FIX=all, DOS and host alike): DIFF - vcol, shade,
  hud2, inv1, amap3, amap4, ui1, opts1, svgame1, story1, misc2c, comb, comb2, crule1, mon1, the game runs levels1, levels2,
  combat1, cine1, ldmenu, view1, rstep1, curs2, fmw, and rest1 / dlg2 (already listed for B035 / B068: B1122 added).
  fmw first failed (its fakes had no drawing twin of the tick seeding, whose generated stub failed the test); its fakes
  have the twin under the switch since the merge follow-up: the same log and CRC, only the game generator's next value
  differs (DIFF).
- *Tools* (minimal, for FIX builds only): testrun.py / hosttest.py link rng.o for objects that call only the drawing
  generator; hosttest.py gives a generated stub to a function only the DOS FIX build's map names (the default objects'
  imports were its only source: amap1-4, front1-2 and fmw did not link natively); sdltest.py compares an e2e step whose
  DOS test tests/fix-expect.txt lists for the set with the DOS run of the same FIX build (ldmenu: the load screen's
  stones) instead of the reference's expected file - the SDL program with the fix equals the DOS program with the fix.
- *Exit criterion.*  Shown on DOS (one-off runs, not in the suite: build/6c): rstep1 and combat1 with `freeze` removed (the
  BIOS tick running under DOSBox-X, IRQ0 unmasked) and runs=2.  Default build: rstep1's two runs differ (mainloop.monsters
  848ab1d3 in the frozen run, d6506b68 in one unfrozen run: mon_think's BIOS tick seeds), combat1's agree.  FIX=all: both
  agree, and their output equals the frozen runs' line for line.  The host build cannot show it (its BIOS tick is always
  0).  What still ties game state to the clock with the switch on: the start-up seed (sys_init's BIOS tick - by design,
  the player's seed; the test platforms replace it by 1) and the frame-rate-bound world (3.3): a world step per drawn
  frame with clock_wait_ticks(2) between, the game clock (clock_advance_time, clock_game_ticks: spell effects, hand
  cooldowns, timed scripts, message expiry), so that on the SDL program in real time (not lock step) the number of steps
  between two inputs follows the machine - 6.D / 6.E's subject.  In the integration harness the fake's virtual clock
  advances per read, so removing the four clock reads moves later events (curs2's clock, combat1's frames): the reason
  those tests DIFF.

**6.D - interrupt-level events through a queue (section 3.1, 5.8's checklist).** With the switch on, the timer and
keyboard handlers and the click part of the mouse callback only record events (tick, key down / up, button, position)
into one ring written with interrupts off; main code drains it at the points where it polls today and applies the
logic there (movement intent, pause flag, quit request, held-key list, current key and space latch, click queue,
double-click state, game clock). The cursor stays drawn inside the callback (drawing it per frame would make it lag);
its video-state save / restore stays. Main-side index updates of the ring are masked. The SDL and host backends
already deliver between frames and use the same drain. Tests: the queue alone (order, overflow, wrap); the existing
handler tests (software-fired, callback thunk, hardware-fired) with the switch on, verdicts recorded; a test per
hazard of 5.8's table that fires the handler between the two halves of the main-side access through the fake backend
(key between read and clear, push during pop) - lost today, kept with the switch. `isr_shared.csv` regenerated for
the switched build: the multi-step objects left must be the ring, the cursor / video record and the saved vectors.
No test makes a real interrupt land at a chosen instruction; that part stays a review, recorded in the status.

**Status: 6.D (branch `refactor-6d` from 14fb4bb6; 2026-12-11): interrupt-level events through one ring, switch
`FIX_B1123`** (register B1123, `certain`: the multi-step state of 5.8's hazard table, shared unmasked; docs/fixes.md
"B1123").  Off by default: every default build is the one before (gate b4 CODE1 397 / CODE2 722 equivalent, 0
different, splits VERIFIED; `sdl-facts` current without regenerating); the ring and every new function exist only with
the switch on (src/engine/input/queue.c, hostreg.c, engclock.c, keyread.c, mouse.c, interact.c ui_click_flush, the fake
backend's clock src/platform/fake/irq_c2.c: each `#else` the original text).  No assembler changes (the callback stub
is the same in both).
- *What the handlers do with the switch on.*  The DOS shells are unchanged (port 60h / 61h, EOI, chaining, the stub's
  stack switch and video-state save); the host table's entries they call are the ring's recorders
  (sys_register_hooks): the timer records a tick (input_rec_tick), the keyboard the byte (input_rec_key), CODE.2's
  callback (mouse_on_driver) records the button part - mask, buttons, row / column, the SWIFT axis words - and draws
  the cursor.  Each record runs with interrupts off (pf_irq_save / restore).  What the callback still touches (the
  cursor part, mouse_follow; CODE.1's callback unchanged): the cursor drawn at the new position with the clip
  rectangle saved and restored around it (g_cb_saved_clip_*, the video module's last-clip record, gfx_get_clip /
  gfx_set_clip, the save-under buffers, cursor_hide / cursor_show), cursor_show's reads of the pointer (pnt->mouse,
  mouse_get_clamped: the clamp to a held movement panel / view zone with pf_mouse_set_pos, and on another screen the
  end of the held click through the game's hook), the cursor shape (view_target_at_cursor reads the draw list), the
  callback's button word and position g_mouse_cb_row / _col / _buttons and the game-menu request at row 0, all inside
  the stub's save / restore of the 0x55 state bytes.
- *The drain* (input_drain, the host table's sync): copies the pending entries and moves the tail with interrupts off
  (the main side's only ring update; on DOS pushfd / cli / popfd through pf_irq_save), applies them in order with the
  appliers sys_register_hooks hands input_set_appliers - clock_on_tick (raw count; CODE.2's tick hook: deferred click,
  game clock), kbd_on_key (shift bits, held list, current key, the 3.2b requests: quit, Esc, pause, movement intent,
  Space latch), CODE.2's mouse_on_click (end of a held click, deferred right click and double click, click ring,
  SWIFT axes) - repeats until empty, then the 3.2b requests.  Not re-entered (input_draining); events recorded meanwhile
  are taken by the same call.  The host and SDL builds use the same drain: their platforms deliver the same three
  entries at their entry points.
- *Drain points*, so that no wait loop waits for ever: (1) the key readers before they read (pf_key_is_down,
  pf_shift_state, pf_key_clear_held, pf_key_restore_last; pf_key_pending and pf_key_peek after their poll) and after
  (3.2b); (2) pf_key_wait's loop `while no key: poll, drain` (a key already current is taken first: a key that came after
  the main side saw it stays for the next read); (3) sys_poll_quit (both programs; the poll of clock_wait_ticks, of
  mouse_poll_buttons, of the click dispatch and of every reader); (4) clock_ticks / clock_ticks_set: every loop on the
  raw tick drains - the five `while (deadline > clock_ticks())` waits of frontend.c, clock_wait_ticks, the cine player,
  the res layer's use stamps (res host ticks = clock_ticks); a read that delivers a tick (SDL lock step) has it applied
  before the value is returned; inside the drain the clock is read as it stands; (5) ui_click_flush (the recorded
  clicks queued, then discarded); (6) the main loop's and game_pause's own drains (3.2b).  The wait loops listed:
  pf_key_wait (both; also every msgbox / chargen / rest / pause wait through eng_next_event), clock_wait_ticks (both),
  frontend.c's five tick waits, game_pause's two peek loops, ui_click_dispatch's loop, sys_poll_quit's prompt (its
  msgbox waits through pf_key_wait).  Not draining, by design: the loops on the mouse driver's status
  (src/engine/core/wait.c, clock_wait_ticks's release wait: they read the driver, not the ring).  Read as of the last
  drain (no wait depends on them): the game clock (clock_game_ticks; at most one main-loop iteration), the drawing
  seeds of sky.c / sprites.c (pf_ticks directly: lane 6.C's sites), and the held-click clamp of cursor_show in the
  callback (a recorded release ends it at the next drain).  A first draft also drained in mouse_get_clamped:
  the switched isr_shared analysis showed the callback reaching input_drain through cursor_show -> mouse_get_clamped
  (the whole drain in interrupt context): removed.
- *Ring and overflow* (fx_1123q): 64 entries of 18 bytes (g_input_ring, about 1.2 KB; 63 pending at most).  An entry is
  one event and the ticks after it: a tick adds to the newest entry not taken (an entry of its own only in an empty
  ring), so ticks keep their order with the events and need no slot while anything is pending; a move alone with no
  button down (it only ends a held click) is merged into such a newest entry; a move with a button down is not
  recorded (it does nothing in the button part).  Full: a key or mouse event is dropped and counted (dropped); ticks are
  lost only past 65535 on one entry.  A dropped release leaves its key held until the next press / release or a clear.
- *isr_shared for the switched build* (`tools/refactor/isrshared.py --fix=B1123` -> docs/refactor/isr_shared-B1123.csv;
  the tool extended, nothing taken out: (a) the sources are read as the configuration compiles them - a conditional
  on a switch keeps its branch; before, both branches of 6.A's conditionals were read, which cut functions of interact.c
  into wrong pieces: the click ring had fallen out of the default list and main-side counts were low; (b) the data of
  the phase-3 files without an original name is listed under its own name - static data of a file (q_flags, q_move,
  the host table, the tick hook pointer) and new objects (g_input_ring, g_pointer_game_ops); a public one also where an
  original function names it; (c) the appliers handed to input_set_appliers count as calls of input_drain; (d)
  `--path=NAME` prints a call path from each handler to NAME).  Default build, regenerated with the same tool
  (docs/refactor/isr_shared.csv; it was stale since phase 4): CODE1 21, CODE2 47 objects.  Switched build: CODE1 15,
  CODE2 25 objects; no handler reaches input_drain, clock_ticks, kbd_on_key, clock_on_tick, mouse_on_click, the held-key
  functions or the click push (`--path` prints nothing for them).  Timer and keyboard (both programs): only the ring,
  the host table and (timer) the saved old vector.  Multi-step objects left: g_input_ring; the saved vectors
  (g_irq_old_timer); the cursor / video / clip records (CODE.1 g_cursor, g_cursor_save, g_clip_rec_stack, g_vga_state,
  g_vmode; CODE.2 g_cursor_save_under, g_clip_rec_stack, g_vga_state) and the stub's own data block (busy flag, saved
  VGA bytes, private stack, saved SS:ESP - local labels the map lumps with the public symbol ahead of them: CODE.1
  g_start_equipment's span, CODE.2 a373e7's block at g_compass_last_angle_page1; the main-side users named there use
  the other object of the span); explained, not fixed: the host table (struct pf_host_ops, written by pf_set_host_ops in
  sys_register_hooks, the first statement of both programs, before any vector or the callback is installed; read-only
  afterwards), g_pointer_game_ops (12 bytes, set once by pointer_register in game_init before mouse_init_cursor
  installs the callback), g_view_draw_list (17600 bytes, read by the callback for the cursor shape through
  view_target_at_cursor while the main side may rebuild it - a cursor shape of a half-built list, cosmetic, as in the
  original).
- *Review, object by object (what no test shows: an interrupt at a chosen instruction).*  g_input_ring: the handlers
  write an entry and then head (or add to the newest entry's tick count) inside pf_irq_save / restore; the main side
  copies the entries and writes tail in one section with interrupts off; input_pending reads head and tail without the
  section - two loads, a hint only (clock_ticks drains again when it says pending; a stale answer applies the tick at
  the next drain); draining / the hold are main-only.  The host table: see above (written before install).  Saved
  vectors: written by pf_irq_install before _dos_setvect points at the handler, read by the shell, restored by
  pf_irq_uninstall after the vector is set back - unchanged from the original.  The cursor / video / clip records:
  written by the callback's cursor drawing inside the stub's save / restore of the 0x55 state bytes, as in the original
  (the mechanism); the main side's cursor calls run with the cursor busy flag as before.  Single-step objects left
  (CODE.2 mouse): g_mouse_cb_row / _col / _buttons, g_cursor_busy, g_view_zone_active / g_move_panel_active (the
  callback's cursor_show clears them on another screen; the drain's mouse_on_click on a release - both store 0),
  g_cursor_shapes_enabled, g_menu_request, g_draw_page, g_mouse_pointer_mode, g_ui_screen, g_clip_rec_depth,
  g_view_draw_count, g_mouse_state, and g_cine_buf / g_cine_pos (an attribution of the stub by address, read only);
  CODE.1: g_cursor_drawn_x / _y / _buttons, g_cursor_draw_depth, g_clip_rec_depth, g_mouse_state: one store or one
  read each, no group read across them by the other side but mouse_get_clamped's clamp of g_mouse_cb_row / _col (the
  callback and the main side both run it through cursor_show; as in the original).  Gone from the list with the switch
  (now main-side only): the current key, the held list and count, the last move key, the shift bits, the Space latch
  and the requests of 3.2b, the click ring, the double-click group, the game clock, the raw tick count, the tick hook
  pointer, q_flags / q_move.
- *Tests, per configuration* (the switch alone, FIX=B1123; FIX=all in the gates).  DOS (`make test FIX=B1123`, game
  data set): every test of the manifest ok but hooks3 (both programs), FIX-DIFF as listed; the new fx_1123q (both), fx_1123k (both), fx_1123m
  (CODE.2) ok against hand-written expectations; isrhk (both) and isrhm (CODE.2) FIX-DIFF as listed (today's loss
  pinned in tests/expected, the fixed values in tests/expected-fix).  The existing handler tests run the switched path
  (the recorders registered and the appliers set as sys_register_hooks does with the switch, reads after a drain) and
  pass unchanged: irq, irqint (software-fired through the vector and with int 8 / int 9), mcb (the callback thunk;
  the stub is the same), kbdev, kbdev2, swift2, mhand2, onkey, onmse1 / onmse2, clock1, kbd2, queue, mou3; `make
  test-slow FIX=B1123` (alone, J=1): irqhw (hardware-fired timer: 91-ish ticks / 5 s, hook calls = ticks, BIOS ticks =
  handler ticks, PIT reloads), irqauto (AUTOTYPE keys through the real IRQ1) and keych, both programs: 6 ok.  The
  integration suite (fake backend) unchanged: its virtual clock still runs the tick hook at a clock read
  (input_drain_hold keeps a read inside it from draining), its clicks go through the callback and the ring.  Host
  (`make test HOST=1 FIX=B1123`, gcc -m32): every test as without the switch (SKIP-HOST lines unchanged), fx_1123* ok,
  isrhk / isrhm / hooks3 FIX-DIFF; this needed tools/port/hosttest.py to take the names of the switched objects from the
  DOS FIX build (build/modular-fix: its imports and map; the default objects do not import the ring's functions) -
  before, 38 tests failed to link.  SDL direct (`make sdl-test BACKEND=direct FIX=B1123`): unit ok, e2e 12 of 12 with
  every DOS-run comparison; this needed the glue's tick read to apply the tick it delivers (before, menu1 / xqsave1 /
  slsave1 drew another sky: the drawing seeds of sky.c / sprites.c read pf_ticks directly, one tick behind) and the
  glue compiled with the build's include directory (tools/port/sdlprog.py: -I for include/fixes.h).
- *FIX=all on the tree merged with 6.C (refactor-int c7fca41c; the gate rows):* DOS `test FIX` 38 FIX-DIFF, 239 ok; host
  `test HOST FIX` 36 FIX-DIFF, 2 FIX-FAIL, 24 SKIP-HOST, 215 ok; `sdl-test direct FIX` unit ok, e2e 12 of 12; `build OW2 FIX` ok;
  `make test-slow FIX=all` (alone) 6 ok.
- *Not done / open for the owner:* (1) whether a release turns FIX_B1123 on (it changes timing only where the original
  raced; on DOS hardware what remains is the review above); (2) the ring's size and overflow policy (drop the newest
  key / mouse event; 64 entries) - an alternative is to keep releases at the cost of presses; (3) the game clock and
  the drawing seeds read as of the last drain rather than at their read; (4) a recorded release ends the held-click
  clamp of cursor_show at the next drain, not in the callback (at most one frame of the pointer kept in the panel);
  (5) tests/expected/code2/hooks3.txt and the default isr_shared.csv: the latter was stale since phase 4 and is
  regenerated here with the extended tool.
- *No test makes a real interrupt land at a chosen instruction*: the hazard tests fire the handler at calls between
  the two halves; what lies between two instructions is the review and the switched analysis above.

**6.E - the world step separated from drawing (sections 3.3, 3.4).** In stages, each with its own switch:
(E1, lossless preparation, no switch) `world_step` and `view_render_frame` callable separately with the order of today
kept by the caller; the state the renderer writes (cell bits 6 and 10, wall animation members) and the renderer output
the rules read (draw list for target selection, per-column records) given named interfaces, so that a step can run
without a frame being drawn - certified by the existing suite and gate b4. (E2, switch) the step runs on a fixed
clock at the original rate (one step per 2 ticks), drawing whenever there is time; on a machine that keeps the
original frame rate nothing changes. (E3, switch, the owner's balance decision) a redraw asked by rule code (14
callers) no longer advances the world. (E4, SDL only, after E2) drawing at the display's rate; whether movement is
interpolated between steps is open. Tests: a step without a frame gives the level bytes of a step with one (E1);
N ticks give N/2 steps at any drawing rate (E2); a spell effect's redraws leave the monster records unchanged (E3).

**Status: 6.E (branch `refactor-6e` from refactor-int ec04a929; 2026-12-11): the world step and drawing - E1 lossless, the
switches `FIX_B1124` (E2, the fixed clock) and `FIX_B1125` (E3, the rules' redraws without the step), E4 a design.**
Default builds unchanged: gate b4 CODE1 397 / CODE2 722 equivalent, 0 different, splits VERIFIED; every switched text
keeps the original in its `#else`.
- *E1 (lossless, no switch; commit "6.E (E1)").*  What phase 3 had already separated: the world step `world_step` is a
  function of its own, the ray cast leaves the crossed cells in g_view_cast_cells and the game applies bits 6 and 10
  (level_apply_view_cells, step 3.7), the wall animation is the game's level_animate_wall_textures (step 3.12), and
  world_step_and_render is a caller that runs the parts in the original order.  E1 adds, without touching a default
  caller: `world_step_unrendered` (a step without a frame: the wall animation, the visibility pass - view_cast, which only
  computes, and level_apply_view_cells - and world_step, in the frame's order) and `world_render_unstepped` (the frame
  without its step) in src/game/world/frame.c; the renderer output the rules read by name in include/c2view.h:
  `SHOWN_PAGE` / `SHOWN_DRAW_COUNT` / `SHOWN_DRAW_LIST` (the draw list of the page on screen: target selection
  combat_find_target_on_side, spell_monster_at_point, spell_view_has_monster, the cursor's view_target_at_cursor, the
  sprite clicks interact_click_sprites, the thrown weapon's target in item_use_hand) and `CAST_COLUMN(c)` (the per-column
  records: interact_wall_hit_far, the wall click of ui_click_dispatch, spell_lock_door, spell_knock) - macros that expand to
  the original expressions, so the code is the same (the names VIEW_* are reserved for generated names by tools/names.py).
  Test wstep1 (integration, modular-only, data; tests/fake/view/wstep_fk.c): ten positions on levels 0, 1, 19 (three with an
  ambient sleeper that the step wakes by bit 6): from the same saved state and seed, a step without a frame gives the map
  words, header, monsters, fixtures, missiles, floor items, party, column records and crossed cells of a step inside a
  frame and leaves the draw lists; a frame without the step leaves monsters, fixtures, missiles, items.  Found by it: the
  column records after a frame differ from the cast's in their shade member where a light source is in view (the sprite
  pass adds the sources' light to it, view_add_light_source: drawing's, read by no rule) - compared apart.  Not done
  losslessly, so not in E1: making world_step_and_render itself a caller of the two halves (its code would change), and
  function accessors for the draw list / columns (other code at every reader); neither is needed by E2 / E3.  sdl-facts:
  link/sdl/CODE2.json regenerated (make SDL=1, make SDL=1 BITS=64, make sdl-facts): the two new functions in the DOS
  map's code names, nothing else.
- *E2 - FIX_B1124 (register B1124, `certain`: the world's speed bound to the frame rate, 3.3).*  The clock
  (src/game/world/frame.c world_clock_begin / world_clock_end; game_main_loop; world_step counts g_world_steps): one world
  step per 2 ticks; the due time moves by 2 with every world step made anywhere; at the start of an iteration (its own
  frame mark - no clock read added) a step that is 2 ticks or more behind runs without a frame (world_step_unrendered: no
  page drawn, shown or flipped, no panels), at most 4 in a row (a frame at least every fifth step: a machine drawing a
  frame in up to 10 ticks keeps the original rate); a lag of more than 10 ticks (or a clock 10 ahead) is dropped, so time
  in menus, dialogues, the pause, scenes, a load is not caught up and a machine slower still runs the world slower, as the
  original; before the wait the frame mark is set to the due time - 2, so clock_wait_ticks(2, 0) ends when the next step
  is due.  Faster than the original: one frame per step, the rest waited (an extra frame would show the same picture).
  At the original rate every decision is "frame" and every mark the loop's own: the same calls and waits.  The data the
  rules read when no frame was drawn: bits 6 / 10 and the column records from each step's visibility pass (wstep1 shows
  it equals the frame's), the draw lists from the last frame drawn (the picture on screen: read only for input); the one
  mismatch, between a step without a frame and the next frame, is a wall click reading columns up to 4 steps newer than
  the picture.  Without FIX_B1122 a step's dice depend on whether it had a frame (the sky reseeds before the step, the
  sprite pass after it): E2 is meant with B1122.
- *E3 - FIX_B1125 (register B1125, `certain`, group (e): balance).*  world_step_and_render (the 13 callers of the rules:
  view_redraw_screen, combat_damage_monster's revival, game_over_sequence, story_mirror_touch, story_mirror_flight,
  item_use_hand's ending item, story_end_game, story_strahd_returns, missile_launch, spell_flame_strike, spell_ray_fan,
  spell_wizard_eye, story_gather_relics_scene) draws without the step (world_render_unstepped: the wall textures still
  animate and the cast's cells are applied - the picture's); the main loop's frame is world_step_frame (the original
  body).  Choices for the owner: view_redraw_screen without its step (here: yes); the wall animation with the drawn frame
  (here) or with the step.
- *Tests, per configuration* (expected values of the fix tests written by hand; verdicts from the runs):
DOS default (gates-quick after E1: 256 ok; wstep1 ok, its CRC lines in tests/expected-local as every
  integration test's).  `make test FIX=B1124` (switches B1122 / B1123 off): fx1124c ok - the hand-written lines: the
  drawing costs 0, 1, 2 give the default build's calls, waits and marks (wclock1's lines), 3 .. 10 give 59 .. 56 steps in
  120 ticks (60 less the frame in flight), 12 the lag dropped after each frame (30), 20 the original's 6, the scene 60
  steps where the default makes 74, the pause not caught up; wclock1 FIX-DIFF; every other test ok, every integration
  run included (the fake's virtual clock is a slow machine: the lag is dropped at every iteration and every step has its
  frame - the runs are the default build's), main1 ok.  `make test FIX=B1125`: fx1125r ok (main loop 1 step; redraw
  screen, flame strike, ray fan, wizard eye twice, mirror 0 steps; timers unchanged where no spell damages); FIX-DIFF
  rstep1, hud2, main1, kbdev2, levels1, levels2, cine1, view1, curs2, ring1; 242 ok.  `make test FIX=all` (B1122 and
  B1123 on as well): 238 ok, 43 FIX-DIFF (wstep1 for B1122: other monster dice, its property holds in every case),
  fx1124c / fx1125r ok.  `make test HOST=1 FIX=all`: 215 ok, 40 FIX-DIFF, 3 FIX-FAIL (mem1 twice as before; kbdev2: its
  native link with the switched main loop needs the assembler cell set, listed host:FAIL), 23 SKIP-HOST; fx1124c and
  fx1125r ok natively.  `make sdl-test BACKEND=direct FIX=all`: unit ok, e2e 12 of 12 (the lock step is a slow machine:
  the clock drops the lag, every step has its frame; the redraws without steps are compared with the DOS runs of the
  same FIX build).  Mutation records: fmw (stale since 6.C) and keych (6, stale since 6.D) run again; `mutrec.py stale` 0.
- *E4 - design only (drawing at the display's rate on SDL).*  With FIX_B1124 the world steps at 9.1 Hz whatever is drawn; a display runs at 60 Hz or more.  Options:
  (a) more frames of the same step (no interpolation): the main loop draws again while it waits for the next step.  The
      3D view would show the same picture (nothing moved), only the cursor and the HUD would refresh more often - which
      the SDL program already does outside the game (the cursor is drawn by the callback, the window presented by the
      platform).  Cost low (a loop in the SDL build's wait), gain none for the view; it also needs FIX_B1122, because
      without it every extra sprite pass reseeds the game's generator.  Not recommended.
  (b) the camera interpolated between the last two steps (the party's position and facing), monsters, missiles and items
      drawn at their step positions: walking and turning - the bulk of what looks choppy at 9 Hz (a turn of 15 degrees
      a step) - become smooth; the world still moves at 9 Hz.  Cost: a view pose object the renderer reads instead of the
      game's g_party_x / g_party_y / g_party_facing (the ray caster raycast.asm and its C reference read the party's
      position and facing by address; the sprite collectors and the floor / sky code the same through g_view_scene), so
      the renderer's inputs become a camera the game sets per step and the SDL loop per display frame; the presentation
      cast at an interpolated pose must not apply its crossed cells to the map (bits 6 / 10 stay the step's visibility
      pass - E1 already separates them) and must not leave its column records and camera for the rules (a wall click
      reads them: the step's cast must be the one the rules see, e.g. cast again at the step pose or keep two sets);
      facing interpolated in whole degrees (the sine table has one entry per degree), position in 16.16.  One step of
      latency (the picture runs between the previous and the current step) unless extrapolated.  DOS keeps today's path
      (the pose is the party's).  Medium cost, one lane; needs FIX_B1122 and FIX_B1124.
  (c) also the monsters, missiles and thrown items interpolated: their previous positions kept per step (records of
      22 bytes in four tables), the sprite collectors drawing at interpolated positions; a sprite whose interpolated
      position lies in another cell than its record's (the visibility test uses the cell's bit 6) and the animation
      frames (stepped, not interpolated) need rules of their own; the draw list built from interpolated boxes is what a
      click hits.  High cost, touches the sprite pass and its tests; worth it only after (b).
  (d) a faster world (sub-steps with scaled speeds and timers) - a change of the game's rules and of every timer
      (balance, save files): not a presentation change; not recommended.
  Recommendation: E2 with FIX_B1122 first (released as the owner decides), then (b) as an SDL-only lane - the camera pose
  object with the visibility pass at the step pose and the drawing cast at the display frame's pose; (c) only if the
  owner finds the monsters' 9 Hz movement disturbing once the camera is smooth.
- *Open for the owner:* (1) whether a release turns FIX_B1124 on, and only together with FIX_B1122 (recommended: a step's dice then do
  not depend on whether it was drawn); (2) MAX_UNDRAWN 4 and the lag bound of 10 ticks (5 steps): a larger bound catches
  up slower machines but makes a jump after a short dialogue; an explicit "do not catch up" after the blocking screens
  is the alternative to the bound; (3) the columns of a step without a frame (current pose) against the picture's
  (keep the last frame's columns and camera: a copy of 7 KB and of the cast's globals); (4) FIX_B1125 at all (balance), with
  view_redraw_screen included, and the wall animation per drawn frame or per step; (5) E4: option (b).  Not done: a
  native link of kbdev2 with the switched main loop (the host runner does not build castcell.asm); sdl-test with a
  single new switch (only FIX=all, the gate row, was run).

**Status: 6.F (branch `refactor-6f` from refactor d6dea0b9; 2026-12-11): three test gaps of 6.C - 6.E closed.**  No game
source changed; default builds unchanged (gate b4 CODE1 397 / CODE2 722 equivalent, 0 different).
- *kbdev2 with FIX_B1125.*  The native FIX-FAIL was not the assembler cell set (castcell.asm's data is a zero block in the
  host link, as every unbuilt assembler object's): the switched main loop calls world_step_frame, which the driver did
  not fake, so the real frame ran view_render_scene on the driver's empty view state - natively a read through
  g_view_scene's null pointers (SIGSEGV), on DOS a read of address 0 and no key delivered at the driver's site R (the
  DIFF).  A test artefact, not the fix's: the driver fakes world_step_frame with the switch as wstep1 / wclock1 do; DOS
  now passes with FIX_B1125 (its tests/fix-expect.txt line removed) and the native run gives the verdict
  tests/host-skip.txt has for kbdev2 in every configuration (DIFF, class DOS: the keyboard controller): SKIP-HOST.  It
  cannot pass natively.  main1's DIFF with FIX_B1125 is the same kind (its fakes lack world_step_frame); left as recorded.
- *SDL end-to-end per set.*  `make sdl-test BACKEND=direct` with FIX=B1122, B1123, B1122,B1124, B1125, B1122,B1124,B1125:
  unit, contract and e2e 12 of 12 each (about 7.5 minutes a set), nothing to fix; the release set's whole DOS suite 30
  FIX-DIFF, 228 ok.  New gate rows `build FIX release`, `test FIX release`, `build SDL direct FIX release`, `sdl-test
  direct FIX release` (FIX=B1122,B1124,B1125; docs/fixes.md).
- *Hardened build.*  `HARDEN=1` (make SDL=1 / sdl-test / ci-test; tools/port/hosttest.py harden()): every compile of the
  SDL program, its unit tests and the audio tests with -O2 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3 -fstack-protector-strong
  (C++ also -D_GLIBCXX_ASSERTIONS), outputs in build/sdl-direct-64-standalone-hardened, build/port/host/<arch>-hardened,
  build/audio-hardened.  Gate rows `build SDL standalone 64 hardened`, `ci-test hardened`; ci.yml has the same two steps
  (not run on GitHub).  Today's tree passes (the program and the unit tests link the _chk functions); with 0f058cd1
  reverted the row fails as Ubuntu's first CI run did (t_locate: "buffer overflow detected", 32 and 64 bits).
- *Found by the gates: irqint with FIX_B1123* (one DIFF of CODE.2 in `test FIX`, "set ticks" 1001): a real IRQ0
  recorded in the ring between the install and the masking was applied after the test's pf_ticks_set.  The test now
  sets the count as the program does (clock_ticks_set drains first); a forced pending tick reproduces the DIFF without
  the change and passes with it.  A test artefact: the game's clock_ticks_set already drains.
- *After the merge of 6.G:* FIX_B1130 did not build at 64 bits (`long long` under the 64-bit build's `#define long int`,
  tools/port/compat.h PORT_LONG32): int64_t / uint64_t in scene.c, world/frame.c, native/video.c.  Then the hardened
  standalone 64-bit program with FIX=all: unit, contract, e2e 14 of 14 (walk1p / save1p presenting 321 frames); the
  release set's rows hold no B1130 (NEEDS: B1122 and B1124 - a release set with B1130 would add walk1p / save1p).

**Decided by the owner on 2026-12-11: the release set.**  The released binaries are built with FIX_B1122 (dice apart from
drawing), FIX_B1124 (the world on a fixed clock), FIX_B1125 (the rules' redraws without a world step) and FIX_B1130 (the
view at the display's rate, the camera interpolated) - no other switch.  The default build stays the faithful program
(every switch off).  One definition: the Makefile's `RELEASE_FIX`, named by `FIX=release`.  Lane 6.F's four rows `build
FIX release`, `test FIX release`, `build SDL direct FIX release`, `sdl-test direct FIX release` take it (until then
B1122,B1124,B1125; FIX_B1130 is native-only - the DOS rows build and test its sites' original text, the SDL rows add
walk1p / save1p); two rows build and ci-test what the release ships, `build SDL standalone 64 hardened release` and
`ci-test hardened release`; every faithful row stays.  .github/workflows/release.yml builds the archive with
`FIX=release` (64-bit standalone; the archive carries FIX.TXT and README.txt names the switches, one line each, and that
v0.1.1 is the build with none); ci.yml builds and ci-tests the release set next to the faithful build.  docs/fixes.md "The
release set", docs/RUNNING.md "The release and the faithful program"; the interpolation is turned off at run time with
`RAVENLOFT_PRESENT=0`.

**Status: 6.G (branch `refactor-6g` from refactor-6e d6dea0b9; 2026-12-11): E4 option (b) - the view at the display's rate
on SDL, the camera interpolated between the last two world steps; switch `FIX_B1130`** (register B1130, `certain`, an
enhancement registered as a switch: docs/fixes.md "B1130" says why it uses the FIX mechanism).  Default builds unchanged:
every site is `#if FIX_B1130 && !defined(__WATCOMC__)` with the original text in its `#else`.  Needs FIX_B1122 and
FIX_B1124 (include/fixes.h `#error`, tools/fixes.py NEEDS refuses the set).
- *Where it is built.*  The native builds only (host, SDL; their ray caster is the C reference): the DOS programs of a set
  with FIX_B1130 are those of the set without it (make FIX=B1122,B1124 and FIX=B1122,B1124,B1130: CODE.1 and CODE.2
  byte-identical).  Only the SDL direct backend shows frames between the steps
  (src/platform/native/video.c sets include/pf_video.h's hook pf_video_present_next, which the engine takes with the scene -
  g_view_presenter, so that the game includes no platform header (gate layers); vga_modex.c - the host backend of the
  tests, the SDL machine build - leaves it 0: one frame per step as before).
- *The camera.*  struct view_pose { x, y (16.16), facing (whole degrees) } and the engine's g_view_camera
  (include/viewscn.h, src/engine/view/scene.c), 0 always but while a presentation frame is drawn; every read of the
  party's pose in the renderer (raycast.c: the cast's origin, vectors, cache; frame.c: the sub-cell fractions, the plane
  table's facing; floor.c, sky.c, sprites.c, decal.c, gfx/misc.c's compass) is `CAMERA_OR(member, original expression)`,
  so every frame the game draws (the steps', the rules' redraws, every test's) reads what it read.  The game keeps the
  steps' poses (src/game/world/frame.c: before the walk in world_clock_begin, after the step in world_clock_end) and the
  presentation sets the camera per display frame (view_pose_lerp of the last two poses at the platform's fraction).
- *A presentation frame* (world_present_frame): view_present_begin keeps what the renderer leaves for the rules and for
  the next cast - column records (shade too), the cast's camera, scratch and cache, crossed cells, the shown draw list and
  count - sets the camera and holds the engine clock (clock_ticks returns the last count: no platform read, no input
  drained); the scene, the sprites (at their step positions), the view's frame and the compass are drawn, the page shown
  and flipped; view_present_end puts everything back (the list into the slot of the page now on screen).  The sky and the
  sprite pass do not reseed the drawing generator from the clock in such a frame.  Not run: the wall animation, the
  map's bits 6 / 10, the world step, the quit poll; the game's generator is not drawn from.
- *The main loop* (src/app/code2/main.c; world_clock_begin answers 2 when the platform presents): the step's frame is
  drawn as before (visibility pass and the draw list the rules read are the step's) but not shown; world_clock_end copies
  its list into the slot of the page on screen and draws the frames until the next step is due.  A step without a frame
  (FIX_B1124's catch-up) gets no presentation frames.
- *Cuts* (no interpolation, the picture jumps): the first step; a pose at the start of a step that is not the last
  step's (something moved the party between the steps: load, click, menu, story scene, the view spin); another level;
  level_enter or party_teleport ran (g_view_pose_cuts: teleports, pits, the mirror, the fixtures that take the party
  away); a move of more than one cell along an axis; a turn of more than 90 degrees (the spin marker's half turn).  A
  blocked walk keeps the pose.  Turns interpolate the short way round in whole degrees.
- *Tests* (test first; both `native`: tools/refactor/testrun.py skips them on DOS with a SKIPPED line, the host runner
  runs them; tools/port/hosttest.py gives the switch's native-only names - tools/fixes.py NATIVE_ONLY - a stub where a
  test links a file referencing one without its definition): fx1130p (unit: view_pose_lerp - ends, midpoints, the facing's
  wrap at 0 / 359 both ways, rounding, clamp; world_pose_is_motion at its bounds; the step record and its cuts) and
  fx1130w (integration, game data: six positions on levels 0, 1, 19, six main-loop steps with walk / turn / strafe / back
  along five paths - no presenter, a presenter showing no frame, 1, 3, 5 frames per interval (the five at 0, 1/7, 1,
  0.99998, 1/2: the last frame of an interval half-way, so that what the rules read after it is read after a frame from
  another camera): the same world, the same column records / camera / crossed cells / shown draw list, the same click results
  (view_target_at_cursor on a grid, view_pick_wall_point / interact_wall_hit_far per column) and the same next value of the
  game's generator on every path; no clock read and no input poll inside the presentation; every frame drawn from the
  interpolated camera (the scene's sub-cell fractions read back), some away from the step's pose).  SDL
  (tools/port/sdltest.py, when the set holds B1130): walk1p and save1p - walk1 / save1 in lock step with
  RAVENLOFT_PRESENT=3: exit codes, files and every screen as the fake and the DOS runs (the last frame of an interval is
  at the step's pose; 3 flips a step keep the shown page's parity), and the program reports the frames it showed.
- *Results* (logs build/6g/ of the worktree).  Host (`make test HOST=1 FIX=B1122,B1124,B1130`): fx1130p and fx1130w ok;
  three hand mutants of the implementation, each killed by fx1130w: the column records not put back (path 5: "OTHER
  STATE"; before the last frame of path 5 was made half-way, this mutant survived - every path ended at the step's pose),
  the clock not held (1128 / 3325 clock reads inside the presentation), the scene's sub-cell fractions from the party
  instead of the camera (frames "wrong").  SDL direct FIX=all: unit ok, e2e 14 of 14 (walk1p: 8 screens, 321 frames
  shown; save1p: 5 screens and 5 files, 126 frames).  A one-off real-time run (headless, not in the suite): CODE.2 from
  chars1's CHARS, the start-up clicks, the quick save after 6 s, closed at 7.5 s - exit 0, "presented 383 frames", the
  save's level with its monster; with RAVENLOFT_PRESENT=0 exit 0 and no frames.  `make gates J=3`: every row PASS (the
  first run stopped at gate layers - the game included include/pf_video.h: the presenter is now the engine's
  g_view_presenter -, the second at test HOST FIX - evict1 DIFF: a static named keep was read by the integration
  harness as the word of `res keep G`, renamed; resumed from build FIX: all PASS): gate b4 CODE1 397 / CODE2 722
  equivalent, 0 different; test FIX 43 FIX-DIFF, 2 SKIPPED native, 238 ok; test HOST FIX 40 FIX-DIFF, 3 FIX-FAIL (6.E's),
  23 SKIP-HOST, 217 ok; sdl-test direct FIX unit ok, e2e 14 of 14.  `mutrec.py stale`: 0 of 403.  No line of
  tests/fix-expect.txt for B1130: no test of the manifest changes.
- *Not done / limits.*  Nobody has looked at the moving picture: every check is of state, CRCs and counts, and the only
  pictures compared are those at the step's pose; whether the interpolated frames look right (and how the 70 Hz frames,
  not synchronised with the monitor, look) is unverified.  One step of latency; sprites at their step positions (option
  (c) not done); a sprite in a cell the interpolated camera sees but the step's cast did not mark is not drawn until the
  step; the rules (target selection, cursor shape, sprite and wall clicks) see the step's view, up to one step's camera
  motion away from the picture; everything that changes the pose between two steps is a jump.

**Status: 6.H (branch `refactor-6h` from refactor-6g 739cb315, merged with refactor cdfc524e and enhancements 5dd321a0;
2026-12-11): the game pad, first slice (docs/gamepad.md sections 2 - 4, slice 1) - switch `FIX_B1131`**
(register B1131, `certain`, an enhancement registered as a switch like B1130; docs/fixes.md "B1131", docs/RUNNING.md
"Controls").  The owner's design: the party controlled from an XInput-style pad without a cursor; this slice: the left
stick walks / sidesteps, the right stick turns (both proportional), one Attack button (X, the west face button - the
owner's choice of 2026-12-11, first planned as the right trigger; held, it repeats as hands become ready) makes the
whole party attack.  No other button has a meaning yet (planned: Y use, the D-pad hand panels, the shoulders / triggers
cycling items).  Not in the release set (docs/fixes.md "The release set").  Default builds unchanged: every game site is
`#if FIX_B1131 && !defined(__WATCOMC__)`, the platform's under `#if FIX_B1131`; it does not need FIX_B1124 or FIX_B1122.
- *Layers.*  Platform: include/pf_pad.h (struct pf_pad - presence, six axes -1024 .. 1024 after the dead zone, the buttons
  as bits with room for all of a pad's, the user's settings; the reader `pf_pad_read`, 0 where there is no pad; the pure
  `pf_pad_shape` / `pf_pad_from_raw`); src/platform/sdl/sdl.c (SDL_INIT_GAMEPAD, the first connected pad, hot-plug, the
  raw state posted every pass of the SDL loop; in lock step only a virtual pad), events.c (the state for the program,
  under a lock), native.c (the reader), machine.c and the natively compiled DOS backend (irq.c: no pad); src/app/sdl/main.c
  (--pad-deadzone / -forward / -turn / -strafe / -attack, also in RAVENLOFT.INI; and, with FIX_B1130, --present N /
  "present N": RAVENLOFT_PRESENT unless the environment sets it - the e2e scenario present1).  App: the main loop (src/app/code2/main.c)
  reads the pad once per world step right after the mouse look and hands numbers to the game - the game includes no
  platform header.  Game: src/game/ui/movepanel.c pad_move_map (pure) / pad_move_input; src/game/items/use.c
  party_attack_all with its pure tests party_attack_hand_kind, party_attack_reaches, party_target_ahead,
  party_attack_has_ammo.
- *Movement* (docs/fixes.md): forward = ly * 120, turn = rx * 160, strafe = lx * 160 (per 1024) in the mouse look's
  units, merged with the real mouse look, replacing the keypad's velocities only while a stick is out of its dead zone;
  the left stick's dominant axis with hysteresis (a sidestep replaces the forward speed: the original rule, kept); in step
  movement a stick acts at its edge.
- *Attack*: per member who can act, per hand without cooldown that member_hand_usable allows, by what item_use_hand would
  do with it: melee only with a monster in reach (combat_pick_target and the rear rank's rule of party_attack_resolve - no
  swing at air); ranged (every throwable item: the owner's decision during the lane - loose stones, arrows and oil too;
  the bow with an arrow; both slings with a stone; a stone beside a sling is the sling's) only with a hostile visible ahead
  (the line of a thrown item from the party along its facing enters the hit box of a present hostile monster of the draw
  list on screen before a solid wall or a door); everything else never.  Through hud_click_hand: the original rules,
  cooldowns, sounds, messages; a hand in cooldown is never clicked (B520 unreachable).
- *Tests* (test first; all `native`: the DOS runner skips them, the host runner runs them; logs build/6h/).  fx1131p
  (unit, hand-written expectations: pf_pad_shape / pf_pad_from_raw - dead zone, scaling, saturation, the trigger buttons;
  pad_move_map - scales, the dominant axis and its hysteresis, saturation, step movement's edges; pad_move_input's
  merge).  fx1131m (integration, game data: the real main loop from saved states at two places of level 0, ten steps
  per path: the pad's sticks against the same values given as mouse look - the same pose at every step; a pad present
  and idle against no pad support - the same world after the path, the clock put back with the state; step movement's
  edges against one value per edge).  fx1131a (integration: 34 cases of party_attack_all - melee in / out of reach, fists,
  the rear rank with a one- / two-handed weapon and with the front dead / gone, a hand in cooldown (the clock's stopped
  depth unchanged: B520 not reached), bow with / without an arrow / beside, sling and stone both ways round, the second
  sling ahead / beside, spear ahead / beside / behind a wall (in the draw list on screen, a solid wall between) / no monster, a loose stone, a loose arrow, oil at two cells and at one, potion / wand / document / the ending
  item / a scroll in a fighter's and in a mage's hand, dead / paralysed members, dead with fists, two weapons, a two-
  handed weapon, a spell item in / out of reach, two members, a monster ahead that is no hostile; and Attack held over
  400 game ticks: a swing at once, the next only when the cooldown ended, none while it lasted).  SDL (`make sdl-test
  BACKEND=direct FIX=...` with FIX_B1131): the scenario pad1 - lock step, SDL's virtual joystick attached by the script,
  the left stick (the party walks ahead), the right stick (nine steps: 90 degrees right), the level's monster put one
  cell ahead and X held: both front members' hands get their cooldowns, the monster loses hit points.  Results:
  FIX=B1131 and FIX=all, host: fx1131p, fx1131m, fx1131a ok (runs=2 identical); SDL direct FIX=B1131, FIX=all (32 and 64
  bits): pad1 ok; 64-bit standalone and HARDEN=1 with FIX=all built.
- *Mutants* (hand mutants of the implementation, each run against the three tests; build/6h/mutants*.log): killed - the
  reach test always true (fx1131a), the rear rank's rule dropped (after the cases rear.front.gone / rear.fists.dead were
  added), member_hand_usable dropped (after two.weapons), the line ahead ignored, the sling's stone thrown by hand (after
  sling.stone.first), the bow without its arrow test, the status test dropped (after dead.fists), the cooldown test and
  member_hand_usable both dropped (B520: the clock left pushed), spell items never, the cooldown test inverted (held
  repeat), oil / loose ammunition never (the rule before the owner's decision), a scroll as melee (after scroll.mage), an
  empty hand never, a non-hostile accepted (after bystander.ahead); the turn's sign, the hysteresis dropped, step
  movement's edge ignored, the forward clamp dropped, the forward scale doubled (fx1131p, and fx1131m where the path
  shows it), the main loop not handing the sticks over (fx1131m), a wall cell not ending the line ahead (after
  thrown.behind.wall): 22 of 22 killed.  The DOS mutation tool (make mutate-branches) does not apply: the code exists in
  native builds only.
- *Found* (not changed): the game's ARROW (0x39) has no damage dice, so a plain arrow - from the bow or thrown - hurts
  nobody (missile_hit_monsters); oil of fiery burning: its fire (missile 8) stays 20 .. 29 world steps where the flask
  stopped and burns whoever is within 0x8fa0 (about 0.56 cell) on both axes at each animation cycle - at the throw the
  flask is at least 0.75 cell ahead (its first step), so the Attack itself cannot burn the party (no wounds in the cases
  at one and two cells), but walking into the flames afterwards can, as with a flask thrown by mouse in the original.
- *Open for the owner:* (1) the sidestep that replaces the forward speed (a diagonal is one axis); (2) no repeat in step
  movement while a stick is held; (3) the line ahead ignores a thrown weapon's range and ends at any door cell, open or
  not; (4) whether a later release turns FIX_B1131 on (it is not in the release set); (5) the dead zone default 8000 and the
  speeds - nobody has held a real pad: every check is SDL's virtual pad or the game's own code, so the feel (dead zone,
  speeds, the 9.1 Hz step rate of the stick) is unverified.
- *Gates* (the merged tree: enhancements 5dd321a0 with the release set, lane 6.I's lean gate 3c17e3ee; `make gates J=4`,
  the lean set, after `make fix-goldens FIX=release` and `FIX=all`; log build/6h/gates-final2.log): every row PASS, wall
  time 44 minutes - gate b4 CODE1 397 / CODE2 722 equivalent, 0 different; test HOST 224 ok, 27 SKIP-HOST; test HOST FIX
  219 ok, 41 FIX-DIFF, 2 FIX-FAIL (mem1, listed), 24 SKIP-HOST, fx1131p / m / a ok; sdl-test direct 64 FIX (all switches,
  the 64-bit program) unit, contract and e2e with pad1 and present1; sdl-test direct 64 FIX release with present1;
  the sanitizer rows, the standalone / hardened builds and their ci-tests, both release rows.  `mutrec.py stale` 0 of
  403.  The lean gate found two things, fixed here: the SDL contract test compiled events.c without the build's switches
  (native.c's reader needs pfn_pad_get) and the runner's test init measures one more data stub natively with FIX_B1131
  (tests/fix-expect.txt host:DIFF).  The full matrix (FULL=1, the DOS runs) was not run on the merged tree; on the tree
  before the merges its DOS rows passed (b4, the five DOS suites 251 ok, test-slow 6 ok).


**Status: 6.I (branch `refactor-6i` from refactor-rel 5dd321a0, merged with enhancements ccab7612; 2026-12-11): the game's
suite at 64 bits and the lean gate (the owner's decisions of 2026-12-11).**  Default DOS programs unchanged (gate b4 CODE1
397 / CODE2 722 equivalent, 0 different).
- *The lean gate* (6.8 "The routine gate since lane 6.I"): `make gates` runs tools/refactor/gates.py LEAN - gcc, 64 bits, the
  SDL direct backend, no DOS test run, stages one after the other and the lanes of a stage side by side (directories apart:
  hosttest.ROOT_TAG for sdltest.py's and the sanitizer build's hosts); the complete matrix is `make gates FULL=1`, unchanged;
  `ONLY=` names rows of either list.  The e2e steps tests/fix-expect.txt lists for a FIX set (ldmenu with B1122) compare in
  the lean rows with a saved DOS run of that FIX build (`make fix-goldens FIX=...`, tests/expected-local-fix/, local as the
  goldens; `sdltest.py --fix-dos=saved`).  gates-quick follows it (static checks, the 64-bit SDL build, its layout audit and
  unit tests, the facts, the tests affected run natively at 64 bits).  `make test HOST=1 J=N` runs N tests at once (forked
  workers, waves for setup= producers; the same verdicts as the serial run).
- *The suite at 64 bits* (`make [test] HOST=1 BITS=64`, hosttest.py --m64): the game's objects and the test-side files with
  the 32-bit data model of the 64-bit SDL program (PORT_LONG32, PF_P32_SLOTS, initialised slots from the 32-bit compile -
  sdlprog.bits64_twin -, the refactor's native objects behind the ordered data), memory below 2 GB (tools/port/host/low64.c:
  main on a low stack, argv copied, malloc from the break; the maps at 1.75 GB because the kernel randomises the break up to
  1 GB), heap.c's links 4-byte addresses, Watcom's formatted I/O for `long`-as-int units and its strcmp (compat.h / dosshim.c).
- *First 64-bit run* (build/6i/m64-first-measure.log): 96 ok, 100 BUILD-FAIL, 27 DIFF, 12 FAIL, 16 SKIP-HOST.  Classes and
  what was done:
  | class | tests | done |
  |---|---|---|
  | program code the 64-bit SDL program does not link, not converted (DOS backend: mouse, mousedrv, irq vectors, g_mouse_rm_buf) | ~60 build failures (every integration run, the mouse / irq unit tests) | slots (P32_IRQ added), DOS text unchanged (b4) |
  | test-side files: stored pointers declared or written as native pointers (header-declared: compile errors; driver-local declarations and mirror records: silent 8-byte accesses) | ~40 build failures, ~25 DIFF / FAIL (sintab, lev1, shade, cast, floor, fmw, cred1, chgen4-6, dlg1, mres, opts1, strm, snd, inv1, ldr1, mapq, view, mon1, text1, ...) | 96 test-side files on the slot macros (same 32-bit code: mutation records re-keyed by `mutrec.py rekey-equiv`) |
  | test machinery: `%ld` of `long`-as-int, x86-64 strcmp's magnitude, STUBS.c tables unpacked against tests/t.c's packed reads, the low maps above the randomised break | pfile, hooks2, misc2c, spanel, 12 stub-region CRCs, intermittent "no memory for the heap model" | compat.h / dosshim.c wrappers, STUBS.c -fpack-struct=1, low64.c at 1.75 GB |
  | layout only | fmt1 (the two native buffer pointers at the end of struct save_image made `fill(&a, sizeof a)` draw 8 more generator bytes: every later random byte shifted) | the fill over the 32-bit size; one expected file |
  | real 64-bit defect of the program | items2, items3 | ui_magnifier_run's 400 column sprite pointers: a heap block of 3200 bytes for the original's 1600 (the heap layout then gave items3 other pictures) - slots |
  | cannot run at 64 bits | mlib1 (ints that are no addresses stored into a pointer slot: p32_fault), lx1 (the AIL LX loader's native pointer fixups; not linked by the 64-bit program) | tests/host-skip.txt class P64, prefix `64:` |
  After the merge of 6.H: the pad fake on slots, and the native-only data stubs at least 8 bytes at 64 bits (pf_pad_read, a
  function pointer, read its high half from the next object: 17 integration runs ended by SIGSEGV with FIX=all).
- *Results* (logs build/6i/ of the worktree): 64-bit suite 221 ok, 30 SKIP-HOST (27 DOS, 3 P64); with FIX=all (B1131 included)
  216 ok, 41 FIX-DIFF, 2 FIX-FAIL (mem1, as at 32 bits), 27 SKIP-HOST; the 32-bit suite unchanged (224 ok, 27 SKIP-HOST).
  `make gates` (lean, J=3, the 64-bit suite): every row PASS, wall time 2193 s (rows 3929 s); the three e2e rows (`sdl-test
  direct 64` default / release / all, 8 - 10 minutes each, the scenarios one after the other) set each stage's length; the
  native suite (J=3: 467 / 518 s) and the sanitizer build's tests run beside them.  `mutrec.py stale` 0 of 403.
- *Not run*: `make gates FULL=1` (the owner's decision: the lean gate alone).  The FULL-only rows that this lane's tool
  changes could affect: test HOST, test HOST clang, test HOST linear, test HOST FIX (32-bit; hosttest.py -j, the STUBS.c
  packing, the skip-line format, heap.c's links - the 32-bit suite was run here by hand, unchanged), host-test (hosttest.py),
  build HOST / layout-audit HOST and the clang / 32-bit SDL rows (hostprog.py, compat.h's strcmp / formatted I/O renames
  hold on 64-bit hosts only), sdl-test / sdl-rt of the machine backend and the 32-bit direct rows (sdltest.py's ROOT_TAG),
  the clang 64-bit rows (compat.h, dosshim.c), every DOS test row, test-slow and phase4-check (the 95 test-side files now
  use the P32 macros: their DOS compiles are untested here; phase4-check RUN=1 would rerun the entries' tests on DOS),
  build OW2 (built here by hand, the DOS backend's P32 text) and test OW2.
- *Interrupt level at 64 bits*: natively (the logic functions, ring and hooks, called by the tests): onkey, onmse1, onmse2,
  isrhk, isrhm, hooks3, kbd2, swift2, ring1; DOS only (host-skip class DOS or slow, FULL=1 only): irq, irqint, mcb, kbdev,
  kbdev2, mwait, mouse3, mouse4, mstart1, mstart2, herr and the hardware-timed irqauto, irqhw, keych.

**Status: 6.J (branch `refactor-6j` from enhancements ccab7612, merged with enhancements 9d99bc4e - lane 6.I; 2026-12-12): the game pad, second slice (docs/gamepad.md
section 6, slice 2 of section 11) and three follow-ups of slice 1 - switch `FIX_B1131`** (register B1131; docs/fixes.md
"B1131", second-slice paragraph; docs/RUNNING.md "Controls").  The owner had played slice 1 on a real pad ("works
perfectly") and decided: A - the mouse cursor hidden at pad input and shown at mouse input; B - no diagonal movement
(unchanged); C - step movement repeats a held stick, and the question whether the monsters move in steps there; D -
slice 2.  Default builds unchanged: every game and app site `#if FIX_B1131 && !defined(__WATCOMC__)`, the platform's
under `#if FIX_B1131`; the one engine site (src/engine/gfx/cursor.c cursor_show's draw condition) keeps the original text
in its `#else`.
- *A, the cursor.*  src/game/ui/movepanel.c pad_cursor_next (pure: mouse input shows, else pad input hides, else no
  change) and pad_cursor_update (once per world step where the pad is read, before the sticks are merged: mouse input
  is a change of the mouse callback's position or buttons since the last step, or motion of the captured mouse look);
  the engine's cursor_set_suppressed (src/engine/gfx/cursor.c): a suppressed cursor is a shown one in every respect but
  the drawing of its shape and of a carried item's icon (position, clamp, saved background, shape test, show count), and
  the switch redraws it as the mouse callback does.  What the game does with the mouse position is unchanged: no click,
  and the menu bar opens only on a mouse event at row 0 (src/engine/input/mouse.c mouse_follow), which a hidden cursor at
  rest never makes - fx1131i cursor.hide leaves it at row 0 under pad input: no menu request, no click queued.  A carried
  item is hidden with the cursor and stays carried; A puts it away (below).  The SDL program's own pointer was hidden
  already (SDL_HideCursor).
- *B.*  No change.
- *C.1, step movement's repeat.*  pad_step_due: a stick held acts at its edge, again after `pad-step-delay` world steps
  (5) and every `pad-step-repeat` steps (1).  Measured on the game's keyboard path (fx1131i step 1 / 2, 3 / 4): one move
  request per world step - a held key's typematic repeat is faster than the 9.1 steps a second - gives one cell (one
  quarter turn) per step, and the held stick gives the same poses as requests at the steps it acts; 5 steps is the
  keyboard's 0.5 s typematic delay.  Found: the keypad's forward velocity builds up while the key is held (acceleration
  0x14 per request, deceleration 0x14 per step), so after the release the party walks on for as many cells as requests
  came (at most 8); the stick stops at once.  Turning does not overshoot (deceleration 0x50 > acceleration 0xf).
- *C.2, the monsters in step movement.*  The original already moves them in steps, so no rule and no switch were added
  (B1132 not taken).  Evidence: src/game/monster/monster.c mon_move takes its displacement from move_step_vector
  (`move_step_vector(&step_col, &step_row, speed, angle)`), and src/game/party/move.c move_step_vector returns, with
  g_opt_step_movement, whole-cell unit vectors per 45-degree sector (its `else` branch) instead of the type's step length
  (0x5000: 5/16 of a cell, STEP_LENGTH); mon_move moves only on even animation frames in step movement (`if
  (!g_opt_step_movement || !(monster->frame & 1))`); interact_toggle_step_mode and level_enter centre every present
  hostile monster first (mon_snap_to_grid, src/game/world/interact.c).  So a hunting monster goes from cell centre to
  cell centre every other action; mon_move_ambient a whole cell every action (the same function).  Not in steps, left
  as they are: the stalker (type 8) jumps to random points of its area with random fractions (mon_wander_next_target);
  erratic monsters and the random heading of a fourth retry (mon_pick_heading choice 4) may face diagonally and then
  step one cell diagonally; monsters that are not hostile are not centred.  Missiles and thrown items are no creatures.
  Pinned by fx1131i "monsters in step movement" (level 0's hostile monsters, three of them put four cells from the party,
  60 main-loop steps: 357 moves, every one whole cells along the axes with the fractions 0x8000, none diagonal).
- *D, slice 2 as built* (src/game/world/interact.c, the block at its end; the main loop src/app/code2/main.c).  The focus
  rule, the candidate order, the pick-up and lock sequences: docs/fixes.md "B1131" (second slice).  In short: candidates
  are what the game's click in the 3D view acts on from where the party stands (the click path's tests - floor items,
  monsters to talk to and bystanders, clickable fixtures, doors that react, enabled switches at their hit rectangle,
  locked locks at their keyhole, pictures; never a hostile monster, nor a point a hostile monster in front would take),
  made from each frame before it is shown; the focus is the one nearest the view's centre (a column counted twice) or
  the one LB / RB chose (order column, row, index, wrap); its marker the cursor's shape 1, while the cursor is hidden.
  A tap acts at the release through pad_click (interact_click as ui_click_dispatch calls it, the original's walk to an
  untaken click undone); a floor item goes to the first member with room by the put-away rule (pad_room =
  hud_click_member flag 8's tests) starting with the member chosen last, via hud_click_member itself, "NAME takes ITEM"
  on the message line; hold A on an item opens the chooser (the portraits framed with their D-pad marks by the platform
  overlay), a direction chooses, A or B released without one cancels; a lock gets the party's fitting key (or key ring),
  else the thief's tools, else any key, carried from its slot to the keyhole and put back with its identified flag.
- *The overlay interface* (include/pf_overlay.h): `struct pf_overlay_item { kind (frame, fill, glyph), glyph (the four
  D-pad arrows, digits), colour (highlight, white, dim), col, row, w, h }` in the game's 320 x 400 picture; the setter
  `pf_overlay_set(items, n)` (0 on a platform without overlays); pure `pf_overlay_clip` (cut to the picture and the bottom
  band, rows 0x104 ..: never over the 3D view; a glyph whole or not at all) and `pf_overlay_to_window`.  The game
  describes (include/padui.h: PADOVL_INTS ints per item, a member mark instead of a glyph), the main loop maps a mark
  to the glyph of the button bound to that member and hands the items over; src/platform/native/events.c keeps them,
  src/platform/sdl/sdl.c draws them after the picture at the window's resolution (machine.h pfm_overlay_get; the script
  command `overlay LABEL` logs them).  Abstract buttons (include/padui.h PADUI_*): the main loop maps the user's
  bindings; the game knows no physical button and includes no platform header.
- *Settings* (src/app/sdl/main.c, RAVENLOFT.INI): pad-interact (a), pad-prev / pad-next (lb, rb), pad-member1 .. 4 (left,
  up, down, right), pad-step-delay (5), pad-step-repeat (1), pad-hold (4); B is the chooser's cancel (fixed).  Y, the
  triggers, Start and Back have no meaning.  machine.h's pfm_pad_settings now takes the PFM_PAD_SETTINGS (15) ints.
- *Tests* (test first; all `native`; logs build/6j/ of the worktree).  fx1131u (unit, hand-written expectations: the
  repeat counter and its use in pad_move_map, the cursor rule's eight cases, the focus rule - none, one, the nearest with
  the column weight, left / right with wrap -, the buttons' state machine step by step, the overlay's cut and window
  mapping).  fx1131i (integration, game data, levels 0 and 1, the real main loop with the fake's pad, at 64 bits: 42
  cases - focus none / one / several with LB, RB and the wrap; a hostile monster no candidate and blocking the item behind
  it (A attacks nothing); items 3 and 4 cells ahead too small to click, one cell ahead below the view; picking up into the
  pack, the quiver, a pouch in hand, the next member, not the dead member, nobody (the game's message, the item stays);
  the chooser with a member, cancelled by A and by B (the overlay four items, then none), the member chosen last; a
  carried item put away; a talk target a candidate; a door (level 1), a door that does not react, a door a monster blocks
  (no walk); a switch straight on, at 25 and 42 degrees, two cells away (too small); locks with the fitting key behind a
  wrong one, a key ring, the thief's tools, a wrong key (event 0x3e), nothing ("You have no key."), an unpickable lock
  (0x3f), seen at angles and from two cells; the cursor hidden and shown (rec of hidden / drawn per step, no menu request,
  no click); hold on a switch; then step movement's repeat against the keyboard's requests and the monsters in step
  movement).  SDL (`make sdl-test BACKEND=direct FIX=...` with FIX_B1131): pad2 - tests/sdl/pad2.txt (the chooser's
  overlay through the platform, its cancel, a potion picked up: the pack, the floor, the cursor, "AB takes POTION OF
  HEALING") and tests/sdl/pad2door.txt (level 1 through the developer start-up: A moves a door, the party stays).
- *Mutants* (hand mutants of the implementation against fx1131u / fx1131i / fx1131p / fx1131m / fx1131a; build/6j/mutants.py,
  mutants.log): 26, 25 killed - the repeat dropped, the pad winning over the mouse, the suppressed cursor drawn, the column
  weight dropped, the wrap dropped, the tap at the press, the chooser on anything, B not cancelling, a hostile not
  blocking, the reach ignored, the switch rectangle skipped (killed after the angle cases were added), every door a
  candidate (killed after the non-reacting level-1 door), a full pack counted as room, the dead taking, the last member
  ignored, the key not put back, the fitting key not searched, the walk kept, no focus list, no overlay, the carried item
  not put away, the members' buttons swapped, the repeat settings not handed over, mouse input ignored, the cursor never
  suppressed.  Survived: the keyhole test skipped in the candidate search - on every lock of the levels used, from every
  place tried, the first point the search tries is inside the keyhole, so the test does not decide there (the click's own
  test, interact_click_lock, still does; a miss with a carried key would throw it).  The first 23 ran on the 32-bit host
  build before the merge with lane 6.I, the last three and the final suite at 64 bits.
- *Gates* (the merged tree; `make gates J=3`, the lean set; log build/6j/gates.log): every row PASS, rc 0, wall time 39
  minutes (2333 s of rows side by side) - gate b4 CODE1 397 / CODE2 722 equivalent, 0 different (the DOS programs
  unchanged); test HOST 64 221 ok, 30 SKIP-HOST; test HOST 64 FIX 218 ok, 41 FIX-DIFF, 2 FIX-FAIL (listed), 27 SKIP-HOST,
  fx1131p / u / m / i / a ok; sdl-test direct 64 FIX (pad1, pad2), the sanitizer row, both release rows.  `mutrec.py
  stale` 0 of 403 (the game code changed only in native-only blocks; cursor.c's DOS text is the original's).  The first
  run stopped at fix-check (include/padui.h named the switch in a comment without including fixes.h); fixed, run again
  from the start.
- *tools/ edits*: tools/fixes.py NATIVE_ONLY (the new native-only functions and data of B1131), tools/port/sdltest.py
  (pad2_e2e, called after pad_e2e).  Nothing else of tools/ (gates.py and the host runner untouched).
- *Found*: the keypad's step-movement overshoot (above); items right in front of the party (within about 1.5 cells)
  cannot be clicked - they lie below the 3D view - nor items three cells away (too small), with the mouse as with the pad;
  wall objects two cells away are too small for a click (the 0x2d column height); hud_click_member's pack slot does not
  take the carried item's identified flag (the put-away rule as in the original: the slot keeps its old flag) - not
  changed; the original's view click on a picture starts a walk towards it after the picture screen (the pad does not).
- *Not done / limits.*  Talk and pictures are reached by A but not tested end to end: a dialogue and the picture screen
  wait for the mouse or a key (slice 6 gives them pad controls), so a pad-only player is stuck there for now.  The
  marker is drawn at the step's point on FIX_B1130's frames between the steps (up to a step's motion off).  The focus
  list costs a scan of the view per drawn frame (a few hundred thousand texture picks at worst for a big lock wall);
  not measured on a slow machine.  The member chosen last is not saved.  Nobody has held a real pad against slice 2:
  every check is the fake's pad or SDL's virtual pad, the marker and the overlay were never looked at (the overlay's
  drawing is not checked at all - only what the platform was handed), and the hold time, the repeat delay and the focus
  rule's feel are unverified.
- *Open for the owner:* (1) the focus rule wider than the cursor test (items, doors, switches, locks included -
  docs/gamepad.md section 6 corrected); (2) A with a carried item puts it away instead of acting; (3) the defaults
  pad-step-delay 5 / pad-step-repeat 1 (9 moves a second once repeating, as the keyboard - perhaps too fast for turning)
  and pad-hold 4; (4) "You have no key." is a new string; (5) whether the keypad's overshoot in step movement should get
  a fix of its own; (6) B as the chooser's cancel (fixed, not a setting); (7) the stalker's off-grid jumps and the
  diagonal steps of erratic monsters in step movement (left as the original has them).

**Status: 6.K (branch `refactor-6k` from enhancements 3c99b3f4; 2026-12-12): the game pad, third slice (docs/gamepad.md
sections 5 and 8, slice 3 of section 11) - switch `FIX_B1131`** (register B1131; docs/fixes.md "B1131", third-slice
paragraph; docs/RUNNING.md "Controls").  The Weapons and Items wheels, Use (Y), the favourites file, the overlay's
pictures and text, the pause option.  Default builds unchanged: every game and app site `#if FIX_B1131 &&
!defined(__WATCOMC__)`, the platform's under `#if FIX_B1131`.
- *Item identity (the open question of docs/gamepad.md 8).*  There is none in the save: a slot of struct party_member
  inv[] holds an item number, the identified flag is the slot's (party_slot_identified), charges are per kind of charged
  item (cmbt->item_charges by the item type's sub), container contents per container kind (g_container_types[t].slots),
  a floor item is a number and a flag.  So a favourite is an item number for the whole party: it follows the item
  between slots, members and the floor, and holds for every item of that number (two potions of healing are both
  favourites).  The file: WORK\PADFAV.TXT beside SAVE.DAT (save_write writes it after SAVE.DAT, save_read reads it; the
  slot copy res_slot_copy takes every file of WORK into SAVEnn and back, the DOS programs copy it along and read nothing
  of it); text - "RAVENLOFT PAD FAVOURITES 1", then "item N NAME" per favourite (NAME for a reader; other lines skipped:
  slice 4's spells).  Until slice 5 marks favourites the wheels show everything of their kind (the design's own rule for
  a member with no favourites); the developer's way is the file (the tests: pad_fav_set, a poke).
- *Built* (src/game/items/use.c, the rules: pad_item_use, pad_wheel_kind, pad_wheel_build, pad_use_hand,
  pad_wheel_equip, pad_wheel_use, pad_scroll_spell, pad_spell_target, the favourites; src/game/world/interact.c, the
  pad's side: pad_wheel_act, pad_use_map, pad_wheel_point, pad_wheel_step, pad_wheel_dpad, the overlay; the main loop
  src/app/code2/main.c; spell_pick_direction's "straight ahead" while the pad uses an item, src/game/spells/cast.c; the
  options screen's eleventh line, src/game/ui/menu.c).  The D-pad opens a member's wheels on Weapons, LB / RB page round
  the wheels, the right stick points (the segment stays pointed: A is under the same thumb), LT / RT equip (the game's
  swap - hud_click_hand with a carried item -, the replaced item into the slot the new one came from; "empty hand"), A
  uses (the hand borrowed - empty, then no weapon, then a weapon, the ready hands with which the button would use it -,
  hud_click_hand's click, everything put back; no such hand: dimmed, "NOT READY"), the ending item asks; Y tapped uses
  the one usable item held in the party, held opens the Items wheel of the last user and uses the pointed item at its
  release (centred: cancelled).  Contents and the details: docs/fixes.md.
- *The overlay interface* (include/pf_overlay.h): PF_OVL_IMAGE (an image slot: pf_overlay_image(slot, w, h, key,
  palette indices), up to 16 slots of at most 64 x 64; drawn in the picture's palette, darkened for PF_OVL_DIM) and
  PF_OVL_TEXT (struct pf_overlay_item gained `text[40]`; the platform's 5 x 7 letters); both whole or not at all in
  pf_overlay_clip; pure pf_overlay_text_fit, pf_overlay_font (unit-tested).  The game describes a picture by the item's
  number (padui.h PADOVL_ICON) and the line by PADOVL_TEXT; the main loop asks pad_icon_get (the item type's icon, frame
  0, de-planarised by the pure pad_sprite_pixels) and pad_overlay_label and hands both over; the direct backend keeps
  the pictures (events.c pfn_overlay_image_put, machine.h pfm_overlay_image_get), src/platform/sdl/sdl.c draws them.
  The wheel: a ring of up to eight 16 x 32 pictures (the hand buttons' size) of radius 22 columns / 44 rows round the
  member's portrait, the pointed one framed, the line at row 0x105, page dots at row 0x18b - the bottom band only.
- *The pause option* (g_pad_pause, setting pad-pause, default 1): while a wheel or the chooser is open the main loop
  holds the world as game_pause does (g_world_active 0, clock_state_push(0)) and per step only reads the pad, acts,
  hands the overlay over, redraws the party panels and the message line, keeps the pace and the Space latch.  The
  options screen shows "Pad Wheels Pause" as an eleventh line while a pad is connected (g_pad_present; without a pad the
  screen is the original's, so no options test changes); its choice holds for the session, RAVENLOFT.INI / the command
  line hold the default (the game writes no INI).
- *Settings*: pad-use (y), pad-left-hand (lt), pad-right-hand (rt), pad-pause (1); PFM_PAD_SETTINGS 19.
- *Tests* (test first for the pure parts - fx1131v's expectations were written by hand before its first run and held
  at once; the integration fixture was written against the drafted code; all `native`; logs build/6k/ of the worktree).
  fx1131v (unit: the pointer, pages and their round, Use's button, the D-pad rule, the ring's geometry, the sprite's
  pixels, the scrolls' spells against item_use_hand's table, the spells' targets against spell_cast's pickers, the
  favourites file's text both ways, the overlay's new kinds, the text's layout, the letters).  fx1131w (integration, game
  data, level 0, the real main loop with tests/fake/pad/pad3_fk.c's pad, at 64 bits, the P32 slots: 24 cases - the
  wheel opened and closed with the world held (game clock, no walk), a weapon into the right / left hand by the swap and
  with a full pack, the empty hand and its full pack, a spell item that stays; a potion and a wand from the pack and a
  potion through a borrowed weapon hand, each against its twin that does the mouse's original operations at the same
  step (the item put into the hand, the hand button, the items put back): the same hit points, hands, slot, charges,
  cooldowns and missile record, the wand's direction the bearing of a click on the view's middle column (the fake's
  answer to waits off: asking would hang); Use's tap with one and with two items held, Use held (opened for the last
  user, used at the release, cancelled centred), no ready hand (dimmed, "NOT READY", A does nothing), the ending item
  asking and cancelled, the ending item without the relics (story event 0x35), the pages round both wheels, the
  favourites, their fallback and the mark following the dagger to another member, the world running with pad-pause 0
  (the left stick walks, the right stick does not turn), the chooser holding the world, the A of a use kept from the
  pick-up; then the favourites file through save_write / save_read, an emptied set replacing it, a slot without it).
  SDL: pad3 (tests/sdl/pad3.txt through `make sdl-test BACKEND=direct FIX=...` with FIX_B1131: the Weapons wheel's
  overlay - six items, two pictures handed over as 16 x 32 -, the game clock standing, the sword into the right hand by
  the right stick and trigger, RB, A: the potion used from the pack, the overlay gone).  fx1131i: the fixture resets the
  pad's state at each case (its cursor case's D-pad now opens a wheel); fx1131u: its "bad kind" is now one past the
  text kind (4 and 5 became valid).
- *Mutants* (hand mutants against fx1131v / w / u / i; build/6k/mutants.py, mutants.log): 29, 28 killed - the pointer's
  ties, the sticky pointer, the round of the pages, Use's tap at the press, the D-pad never closing, the favourites
  filter, the item number once, the weapon hand borrowed first, the replaced item left on the cursor, no put-back, no
  straight-ahead answer (killed after the fake's waits were turned off for the wand), the ending item's question, the
  pause ignored, turning while a wheel is open, the buttons not kept from the interact machine, the favourites' number
  range, an emptied set not written, the sprite's planes, the image slot's range, "NOT READY", a centred release using,
  the wheel acting under the chooser, the identified flag lost, the favourites not loaded, a tap with several items, the
  full pack ignored for "empty hand", the Weapons wheel closing after a swap, the hands swapped.  Survived (equivalent):
  pad_use_hand's own cooldown test dropped - member_hand_usable, which it calls next, tests the cooldown itself.
- *Found*: the cleric's and the paladin's holy symbols do nothing from a hand (item_use_hand has no case: they are the
  spell panels' focus), the Holy Symbol of Ravenkind is the fan of rays (0x73, a direction); the original empties no hand
  for a two-handed weapon (docs/gamepad.md 5.1 corrected); item_relics_complete queues story event 0x35 as a side effect
  of its test, so the wheel tests the relics with party_has_item itself; a unit test that links save.c without use.c
  ended at a call of a native-only stub (svgame3 with FIX=all) - save.c reaches the favourites through a pointer
  (pad_fav_io) that the runner's data stub leaves 0.
- *tools/ edits*: tools/fixes.py NATIVE_ONLY (the new native-only functions and data), tools/port/sdltest.py (pad3_e2e).
  gates.py and the host runner untouched.
- *Gates* (`make gates J=3`, the lean set, after the FIX goldens of earlier lanes that the worktree held; log
  build/6k/gates.log): every row PASS, rc 0, wall time 2259 s (38 minutes; 4021 s of rows side by side) - gate b4 CODE1
  397 / CODE2 722 equivalent, 0 different (the DOS programs unchanged); test HOST 64 221 ok, 30 SKIP-HOST; test HOST 64
  FIX 220 ok, 41 FIX-DIFF, 2 FIX-FAIL (mem1, listed), 27 SKIP-HOST (fx1131p / u / v / m / i / a / w ok); sdl-test direct
  64 FIX with pad1, pad2, pad3; the sanitizer row, both release rows.  `mutrec.py stale` 0 of 403 (the game code changed
  only in native-only blocks).  A FIX=all host run before the gate found svgame3 (the stub that ends the run, above),
  fixed before the gate.
- *Not done / limits.*  Nobody has looked at the wheel on a screen or held a real pad against it: the drawing in sdl.c
  (the pictures' palette and key, the letters, the ring's place over the portraits) is unchecked - the tests see only
  what the platform is handed (items, text, picture sizes).  The party panels redrawn while the world is held go to
  the draw page as the main loop's own call does; whether a change made while held (a hand's new item) shows before the
  world runs again was not looked at.  The options screen's eleventh line was not exercised by a test (its drawing and
  click are four lines; the options screen waits for the mouse).  Hold Y and the right stick are under the same thumb
  on most pads (see the owner's decisions).  Items that need a monster or member picked and the screen items are not on
  the Items wheel; the Spells wheel (slice 4) has its place (the wheel order, PADW_KINDS).
- *Open for the owner:* (1) favourites by item number (the save has no item identity): every item of a kind is marked;
  (2) the fallback (no favourite of a wheel: everything of it) as the design's rule - kept, also as the content until
  slice 5; (3) the default pad-pause 1 (the world stands while a wheel or chooser is open - it also stands now for the
  slice-2 chooser, which ran on before); (4) the options screen's toggle lasts the session only (the game writes no
  RAVENLOFT.INI); (5) hold Y + the right stick need a claw grip on most pads - a release with the stick centred cancels
  as designed; alternative: the wheel stays open on a centred release (as a D-pad wheel); (6) the pointed segment stays
  pointed after the stick is let go (A shares the thumb); (7) the Weapons wheel stays open after LT / RT, the Items wheel
  closes after a use; (8) Y's hold time is pad-hold, A's (one setting); (9) the pick-up's first choice is also the
  member of the last wheel action; (10) items with a monster / member target and the screen items wait for slices 4 / 6
  (not dimmed but absent); (11) the line's words ("NOT READY", "CANNOT USE", "END THE GAME? A: YES", "Pad Wheels Pause")
  are new strings.

**Status: 6.L (branch `refactor-6l` from enhancements 4e3b2888; 2026-12-12): the game pad, fourth slice (docs/gamepad.md
5.3, 5.4, 8, slice 4 of section 11) - switch `FIX_B1131`** (register B1131; docs/fixes.md "B1131", fourth-slice paragraph;
docs/RUNNING.md "Controls").  The Spells wheel, Cast (B), the targets of spells and items, the spell favourites.  Default
builds unchanged: every game and app site `#if FIX_B1131 && !defined(__WATCOMC__)`, the platform's under `#if FIX_B1131`.
- *How the game holds it (checked in the code).*  Spells: struct party_member mage_spell / priest_spell [level][index],
  a cell = memorised (SPELL_NOT_KNOWN 0xf: not in the book) and copies left; spell number = (level - 1) * 10 + index
  (+ 0x50 priest).  Mage spells only without body armour (or an elf in elven chain), spellpanel_build_list's rule.  Cast
  readiness: the panel's tests - caster bits (struct party_member caster), status below MEMBER_DEAD (a paralysed member
  casts, as with the mouse), and pnl->spellpanel_busy_until[member / 2] - one panel per pair, 0x40 game-clock ticks
  after each cast (measured: over within the next world step while the world runs; it lasts while the world is held).
  Targets: spell_cast's pickers - spell_pick_direction, spell_pick_monster, spell_cast_on_member (with
  spell_member_targetable) - all waiting for the mouse.
- *Built.*  src/game/ui/spellpanel.c (the spell panel's pad side): pad_spell_left / pad_caster_ready / pad_spell_ready,
  pad_spell_build (the wheel: spells with copies left, level by level, the panel's order; favourites or all),
  pad_spell_cast (the mouse's clicks on the panel - the caster's icon, the level tab, the strip, the line - through
  spellpanel_toggle / spellpanel_click, then the panel as it was), pad_spell_member_ok, pad_spell_name; spellpanel_click
  records the last cast (mouse or pad).  src/game/spells/cast.c: spell_pick_monster and spell_cast_on_member answer the
  pad's pick (g_pad_pick_monster / g_pad_pick_member, index + 1; 0: the mouse as before).  src/game/items/use.c:
  PADW_SPELLS, pad_item_target / pad_item_spell, the target items on the Items wheel (scrolls whose spell needs a member
  or a monster - the class rule of member_can_use_item applies -, the staff), the spell favourites (g_pad_fav_spell,
  "spell N NAME" lines, header unchanged), Wizard Eye asks for nothing.  src/game/world/interact.c: the third wheel, Cast
  (pad_button_map: tap = the last cast again when it can be cast; hold = the Spells wheel of the last caster, its
  release casts the pointed spell, centred cancels), the member pick (reachable members lit with their D-pad marks; a
  direction picks, A or B cancels) and the monster pick (the hostile monsters the mouse's click could pick, framed in
  the view; the one Attack's "ahead" finds first, else the nearest the centre; D-pad left / right or LB / RB step, B
  confirms, A cancels; none: the game's message, nothing cast), pad-pause holding the world during a pick, B pressed in
  a wheel / the chooser / a pick used up there; the overlay (spells as short names, the picks' frames and marks, the
  lines).  Every named spell has a class (docs/fixes.md: 10 direction, 7 monster, 20 member, the rest nothing); no named
  spell lacks a case in spell_cast.  Conjured weapons: Attack swings the spell item under section 4's rules (tested, nothing new).
- *Differences from docs/gamepad.md and the lane's brief.*  The member pick also cancels with B (the brief) besides A
  (the design); the monster pick is the design's (marked, stepped, B confirms) - the brief's "auto-target" is its first
  mark, not a cast without confirmation; with no monster in view the pad casts nothing where the mouse's Flame Strike /
  Ice Storm spend the copy; busy is per pair panel; spell segments are short names (no spell pictures); a monster spell
  with none in view and a spell that cannot be cast leave the D-pad wheel open.  docs/gamepad.md got slice-4 state and
  "as built" notes.
- *The overlay interface* (include/pf_overlay.h): PF_OVL_MARK - a frame cut to the 3D view (rows 4 .. 0x103, columns
  0x20 .. 0x11f), the one kind allowed over the view; PADOVL_TEXT with a mark (spell + 1) is a spell's short name the main
  loop asks pad_overlay_text for; PADOVL_MARK.  sdl.c draws the mark as a frame.
- *Settings*: pad-cast (b); pad-hold and pad-pause also govern B's hold and the picks; PFM_PAD_SETTINGS 20.
- *Tests.*  fx1131x (unit, hand-written, held at the first run: Cast's button, the short names, every spell's target,
  the scrolls' and the staff's, the favourites' spell lines read and written, the mark's cut), fx1131y (integration,
  game data, level 0, the real main loop, tests/fake/pad/pad4_fk.c, at 64 bits: 32 cases - the four target classes each
  against a twin doing the mouse's clicks on the panel through interact_click with the fake's auto click answering the
  picker: equal copies, hit points, effects, monster flags, missile, busy, panel, message; the rest listed in docs/fixes.md
  - and the spell favourites through save_write / save_read and a lane-6.K file), SDL pad4 (B held, the Spells wheel's
  short names through the platform, Cure Light Wounds by B's release, its member pick holding the world, the D-pad
  picks).  fx1131v's Wizard Eye expectation (4 -> 0) and fx1131u's bad overlay kind (one past the mark) follow the code.
- *Mutants* (build/6l/mutants.py, mutants.log; against fx1131x / y / v / w): 33, 29 killed (two of them - B of the chooser
  casting, spell numbers out of range - only after the tests were sharpened).  Survived: the monster ahead not marked
  first (in the cases the monster ahead is also the one nearest the view's centre), the monster step reversed (two
  monsters: both directions reach the other with the wrap), the strip not scrolled (equivalent: spellpanel_click takes a
  row below its six shown lines as that line).
- *tools/ edits*: tools/fixes.py NATIVE_ONLY (the new native-only functions and data), tools/port/sdltest.py (pad4_e2e).
  gates.py and the host runner untouched.
- *Gates* (`make gates J=3`, the lean set; log build/6l/gates.log): every row PASS, rc 0, wall time 2336 s (39 minutes;
  4103 s of rows) - gate b4 CODE1 397 / CODE2 722 equivalent, 0 different; test HOST 64 221 ok, 30 SKIP-HOST; test HOST
  64 FIX 222 ok, 41 FIX-DIFF, 2 FIX-FAIL (listed), 27 SKIP-HOST; sdl-test direct 64 FIX with pad1 .. pad4.  `mutrec.py
  stale` 0 of 403.
- *Not done / limits.*  Nobody has seen the Spells wheel or the picks on a screen or held a real pad: the tests see what
  the platform is handed.  Marking spell favourites waits for the spellbook (slice 6).  The monster pick's list is made
  per step with the mouse's click test over a 6 x 6 grid per monster (cost not measured on a slow machine).  Paralysed
  casters cast (the panel's rule).  Items opening a screen stay off the wheel (slice 6).
- *Open for the owner:* (1) monster target: marked-and-confirm (as designed) or cast at once at the monster ahead (the
  brief); (2) the member pick cancelling with B as well as A; (3) no cast and no copy spent when no monster is in view
  (the mouse spends Flame Strike's / Ice Storm's); (4) busy per pair panel (the game's), hardly visible while the world
  runs; (5) spell segments as initials; (6) the last cast includes the mouse's casts; (7) a paralysed caster may cast (the
  panel's rule); (8) Wizard Eye counted as "nothing" (its scroll now on the Items wheel); (9) the wheel stays open when
  a spell cannot be cast or has no monster; (10) Use's tap counting target items (a scroll beside a potion: no tap use);
  (11) the target mark is the only overlay over the 3D view; (12) new strings: "BUSY", "CANNOT CAST", "NO SPELLS",
  "SPELLS", "WHO? A: NO", "B: CAST A: NO", "B: USE A: NO".

**Status: 6.M (branch `refactor-6m` from enhancements 70096e06; 2026-12-12): the game pad's cast with no monster in view -
switch `FIX_B1131`** (the owner's decision on 6.L's open point 3: "Cast should be possible also with no monsters in view,
like with mouse.  Just the attack makes no sense.").  Default builds unchanged (every site native-only, as 6.L's).
- *What the original does with no monster in view (checked in the code).*  spell_pick_monster: the draw list on screen has
  no monster entry (spell_view_has_monster) - "no visible creatures upon which to cast this spell.", -1 at once, no wait.
  Then spell_cast per spell: Slow (0x18), Hold Person (0x19, and the priest's 0x5c), Hold Undead (0x1a), Hold Monster
  (0x29) return -1 - spellpanel_click: "THE SPELL IS ABORTED", no copy spent, the panel busy, not recorded as the last
  cast; Ice Storm (0x1f) and Flame Strike (0x7a) return 0 - "THE INCANTATION FAILS", the copy spent, the panel busy,
  recorded.  A scroll (spell_cast_from_scroll): -1 aborted and the scroll back in the hand, 0 failed and the scroll used
  up.  The staff (0x4f): no charge spent, the hand's cooldown set, only the "no visible creatures" message.
- *Built.*  src/game/world/interact.c pad_action_begin: a spell or an item that asks for a monster with no monster in view
  is done at once as the mouse does it - pad_action_do with no target, so spell_pick_monster takes its own branch and the
  game's path decides (message, copy, scroll, charge, cooldown, busy).  That is the one place of the four routes (A on the
  Spells wheel, B held and released, B tapped, the Items wheel and Use's tap).  It counts as done: a D-pad wheel closes as
  after a successful cast (a held wheel closes on its release anyway).  Monsters drawn but none the pick can offer (none
  hostile - spell_view_has_monster counts every monster entry): unchanged, the game's message, nothing cast, the wheel
  open - the mouse's picker would post its prompt and wait for a click there, which the pad cannot answer.  Attack (X)
  unchanged.
- *Other places the pad is stricter than the mouse (checked, not changed).*  Direction spells: never refused (straight
  ahead, as the mouse in step mode; with step mode off the mouse may aim anywhere in the view).  A member spell nobody can
  receive: the member pick opens with every portrait dim; only a cancel - which spends nothing - where the mouse's right
  button cancel returns 0 and spends the copy ("a cancelled pick spends nothing", the design).  The monster pick cancelled
  (A): nothing spent, where the mouse's Escape / right button makes Flame Strike and Ice Storm spend theirs (the same
  rule).  A monster leaving the view while a pick is open with the world running: the message and the pick closed, no cast
  (the mouse cannot meet this: spell_cast holds the world during its picker).  Busy, dead and armour tests are the panel's.
- *Tests.*  fx1131y: 14 new cases (46): no monster in view - Slow and Flame Strike from the D-pad wheel against their
  twins doing the mouse's clicks on the panel (equal copies, hit points, effects, monster flags, missile, busy, panel,
  message, and now also Flame Strike's copies, the caster's hands, their cooldown at a step, the staff's charges), Cast
  held and released (Slow) and tapped (Flame Strike) against those twins' outcomes, a scroll of Ice Storm and the staff by
  Use's tap against twins clicking the caster's hand button, a scroll of Hold Undead from the Items wheel (aborted, back
  in its pack slot); case 13 (no.monster) now expects the game's path and the wheel closed; a non-hostile monster drawn
  (nothing done, the wheel open); three monsters placed by the new placef (not moving: ai 0) - monster.three: the one
  ahead marked first while another is nearer the view's centre (the case asserts the distances), D-pad left twice reaches
  the next to its left and then the one left of that; monster.three.right: the middle one ahead, right reaches the one on
  its right.  Without the change the no-monster cases fail (the run of the old code before the commit).
- *Mutants* (by hand, build/6m/mutants.log; fx1131y): 4, all killed - the monster ahead not marked first (6.L's survivor:
  monster.three), the monster step reversed (6.L's survivor: monster.three and monster.three.right), the no-monster cast
  refused as in 6.L (the no-monster cases), the game's path taken also with a non-hostile monster drawn (the run stalls
  in the mouse's wait: timeout).
- *tools/ edits*: none.
- *Gates* (`make gates J=3`, the lean set; log build/6m/gates.log): every row PASS, rc 0, wall time 2404 s (40
  minutes; 4215 s of rows) - gate b4 CODE1 397 / CODE2 722 equivalent, 0 different; test HOST 64 221 ok, 30 SKIP-HOST;
  test HOST 64 FIX 222 ok, 41 FIX-DIFF, 2 FIX-FAIL, 27 SKIP-HOST (as 6.L); sdl-test direct 64 FIX with pad1 .. pad4.
  `mutrec.py stale` 0 of 403.
- *Open for the owner:* (1) monsters drawn but none hostile (or none the click test can reach): refused with the game's
  message - the mouse would show its prompt and wait (a right click then aborts, Flame Strike / Ice Storm spending the
  copy); (2) a member spell that nobody can receive opens the pick with every portrait dim (only a cancel, nothing spent)
  where the mouse can only cancel and spend the copy; (3) cancels of either pick spend nothing (the design) where the
  mouse's cancel spends Flame Strike's / Ice Storm's / a member spell's copy.

**Status: 6.N (branch `refactor-6n` from enhancements 70096e06; 2026-12-12): the game pad, fifth slice (docs/gamepad.md 7,
8, slice 5 of section 11) - switch `FIX_B1131`** (register B1131; docs/fixes.md "B1131", fifth-slice paragraph;
docs/RUNNING.md "Controls").  The inventory screen on the pad.  Default builds unchanged: every game and app site
`#if FIX_B1131 && !defined(__WATCOMC__)`, the platform's under `#if FIX_B1131`.
- *How the game holds it (checked in the code).*  inventory_loop is a loop of its own (clock_state_push(0): the world
  stands; the main loop is suspended inside the click that opened it) until g_ui_screen is not 1; every mouse action is
  a click that ui_click_dispatch hands to inventory_panel_click (row, column of the 320 x 400 picture; the members' panels
  are columns of 0x50): the name bar (party_swap_members, which then waits for the mouse's second click), the portrait
  box and its status icons (their screens wait for a click: mouse_poll_buttons loops), the sheet button (left: this
  member, right: all), the paper doll (inventory_click_doll: a carried item's slot by its class -
  member_doll_slot_for_item, the panel's left half ring 0 / hand 0 -, nothing carried: the first of the ten hot spots of
  g_doll_hotspots_medium / _small that holds the point and an item), the off hand's open container window
  (inventory_click_container: kind and weight rules), the pack (inventory_click_pack_grid, inventory_swap_hand_slot: a
  carried item on a container in the pack goes inside, scribing, quest pieces, the fixed spell items).  A right click no
  handler takes leaves (the carried item stays on the cursor); the D key drops the carried item 1.5 cells ahead
  (floor_item_drop column 0x80, thrown: the facing + 10 degrees, at the feet when blocked); the 3D view's click with a
  carried item where nothing takes it throws it (thrown_item_throw; the flight is made at once, the item lies where it
  fell).  No cursed-item rule exists in the code.
- *Built.*  src/game/ui/inventory.c (the block at its end; inventory_loop calls g_pad_screen_step once per pass, starts
  the highlight - pad_inv_begin - and uses up the buttons held when it ends - pad_ui_after_screen, whoever opened it):
  the targets (pad_inv_layout, pure: name bars, the hot spots at points the click gives them - none in an earlier box
  of the table, none in the open window -, the window's slots, the pack; the sheet: the name bar), the move (pad_inv_nav,
  pure: the nearest target in the direction within a cone; pad-doll-order: the paper doll's fixed order), the actions by
  the screen's own clicks (A lift / place / swap, the party order without the mouse's waits - party_swap_members' second
  half copied -, hold A give, X quick equip / unequip, Y favourite, LT the D key's drop, RT leave and the view's throw,
  R3 / L3 the sheet button, LB / RB members, B / Back put back or leave), the overlay (pad_inv_describe, pad_inv_label).
  src/game/world/interact.c: Back opens the screen (inventory_loop, as a portrait click) when no wheel, pick or chooser
  is open; the view's machinery reads PADUI_VIEW_BUTTONS only (the new bits change nothing of slices 1 - 4);
  pad_ui_after_screen; pad_overlay_screen; pad_overlay_describe / pad_overlay_label hand over to the screen's.
  src/app/code2/main.c: pad_screen_step (the read, the cursor, the buttons, the direction - the D-pad else the left
  stick out half way -, the action, the overlay, the step paced as a world step).
- *Differences from docs/gamepad.md and the brief.*  The status icons are not reached (their screens wait for a mouse
  click: slice 6), as the design's "status icons: A does what the click does"; the info line lies over the game's
  description bar (no free row on the screen); hold A does not lift the item until a member is chosen (nothing to undo
  on a cancel); X puts the item on the free hand / ring first, else the left one; LT is the screen's own drop (1.5 cells
  ahead); with no room anywhere B says so and B again leaves with the item carried (the original's rule); Back leaves
  as B does; the left stick moves the highlight only beyond half way.  docs/gamepad.md got slice-5 state and an "as built"
  note in sections 7 and 8.
- *The overlay interface* (include/pf_overlay.h): struct pf_overlay_item gained `screen` (1: a screen without a 3D view
  - pf_overlay_clip cuts to the picture alone, a mark is none there), PF_OVL_STAR (a glyph), PF_OVERLAY_MAX 96; the game
  says which screen (pad_overlay_screen), the main loop sets the flag; sdl.c draws the star; the lock step script logs
  " screen".  Where items may lie: on the inventory screen anywhere; in the 3D view's screen as before.
- *Settings*: pad-inventory (back), pad-sheet (rs), pad-sheet-all (ls), pad-doll-order (0); X / Y / LT / RT are the attack,
  use, left-hand, right-hand buttons there; PFM_PAD_SETTINGS 24 (opts.set[] 48).  The lock step: a service point at each
  pad read (native.c pfn_pad_point), the script's padto, and its pad / peek / poke / overlay lines run there too (the
  screen's loop makes no main-loop iteration).
- *Tests.*  fx1131q (unit, hand-written, held at the first run: the targets of a column for both races, with a window,
  on the sheet; the moves, the cone, the fixed order; screen items and the star), fx1131r (integration, game data, level 0,
  the real main loop and the screen's own loop, tests/fake/pad/pad5_fk.c, 64 bits: 35 cases, ten of them against a twin
  doing the mouse's clicks on the screen - the party records, carried item, floor items, missiles, container windows,
  sheet modes and container contents equal when the screen is left; the rest listed in docs/fixes.md), SDL pad5 (Back,
  the overlay on the screen, lift with the picture at the highlight, move, place, the star, B; the game clock standing).
- *Mutants* (hand mutants against fx1131q / fx1131r / fx1131y; build/6n/mutants.py, mutants.log): 34, 30 killed (four of
  them - the carried picture, the unequip, X leaving nothing carried, the D-pad
  while A is held - only after the tests were sharpened).  Survived: a column counted as one row in horizontal moves (the
  screen's targets give the same choice either way); the earlier hot spots ignored in the click point search (no hot
  spot's centre lies in an earlier box of the game's tables: equivalent there); the replaced item put back by the
  fallback (it clicks the same slot: equivalent); the view's machinery seeing the new bits (nothing of slices 1 - 4 reads
  them in the tests).  One mutant first failed to build and was run again in a valid form.
- *tools/ edits*: tools/fixes.py NATIVE_ONLY (the new native-only functions and g_pad_screen_step), tools/port/sdltest.py
  (pad5_e2e).  gates.py and the host runner untouched.
- *Gates* (the tree merged with enhancements 1e8c6d9a - lane 6.M; `make gates J=3`, the lean set; log build/6n/gates.log):
  every row PASS, wall time 2112 s (35 minutes; 3905 s of rows) - gate b4 CODE1 397 / CODE2 722 equivalent, 0 different;
  test HOST 64 221 ok, 30 SKIP-HOST; test HOST 64 FIX 224 ok, 41 FIX-DIFF, 2 FIX-FAIL (listed), 27 SKIP-HOST; sdl-test
  direct 64 FIX with pad1 .. pad5.  `mutrec.py stale` 0 of 403.  The first run (build/6n/gates1.log) failed one row: inv2
  with FIX=all - a unit test linking inventory.c without interact.c reached the native-only stub of pad_ui_get; the pad's
  begin and end in inventory_loop now run only when the main loop's module set its step; run again from the start.
- *Not done / limits.*  Nobody has seen the frame, the line, the stars or the carried picture on a screen or held a real
  pad: the tests see what the platform is handed.  The status icons (load, ailments, effects) wait for a mouse click
  (slice 6).  The info line covers the game's description bar.  The click points of the paper doll are searched per
  build of the list (a few thousand points per hot spot, several builds per step; not measured on a slow machine).
  Item descriptions are the game's bar only (no screen opens from this one); the character sheet is reached (R3 / L3)
  but not navigated (it has no places).
- *Open for the owner:* (1) Back leaves as B does; (2) no room anywhere: B says so, B again leaves with the item carried
  (the original's rule); (3) X fills the free hand / ring first, else the left one; (4) hold A gives without lifting
  first, into the member's first free pack slot (the quiver / pouch rule of the 3D view's pick-up is not used: the
  mouse's give is a click on a pack slot); (5) LT is the screen's own drop, 1.5 cells ahead; (6) the info line over the
  description bar, "CARRIED > PLACE"; (7) the highlight starts on the pack of the member of the last wheel action; (8)
  the move's cone (no jump across the screen's edge) and pad-doll-order's order and its ends; (9) the status icons left
  for slice 6; (10) new strings: "NO ROOM", "NO ROOM IN THE PACK", "NO ROOM: LT DROPS, B LEAVES", "CANNOT EQUIP", "NOT
  HERE", "EMPTY ...", "GIVE ... TO?", "MOVE ... HERE? A: YES B: NO", ": ORDER", the slot names.

**Status: 6.O (branch `refactor-6o` from enhancements 4970fba4; 2026-12-12): the game pad, sixth and last slice (docs/gamepad.md
9, 2, 8, slice 6 of section 11) - switch `FIX_B1131`** (register B1131; docs/fixes.md "B1131", sixth-slice paragraph;
docs/RUNNING.md "Controls").  Every other screen on the pad.  Default builds unchanged: every site `#if FIX_B1131 &&
!defined(__WATCOMC__)` (gate b4 of the default DOS build: CODE1 397 / CODE2 722 equivalent, 0 different).
- *Inventory of the screens and waits (from the code; how the pad handles each).*  CODE.2 in play - waits for a click
  (mouse_poll_buttons) with no place: hud_party_say (remarks), dialogue_say_line (pages of speech), the trigger scripts'
  text, ui_show_picture, item_read_document / item_read_with_glass's pictures, the status icons' screens
  (inventory_show_load / _ailments / _effects), ui_msg_box_wait, game_over_sequence, credits_run: A or B goes on.  Places:
  game_menu (the menu bar), options_screen (with its three slider drags), ui_confirm_dialogue, save_screen_save /
  _load, dialogue_answer_menu, dialogue_choose_member_to_drop, spellbook_menu, automap_screen (the click ring) with
  automap_note_mode / automap_delete_note_mode, ui_magnifier_run (a free point), party_swap_members (lane 6.N's own
  order, unchanged), the spell pickers (spell_pick_direction / _monster / spell_cast_on_member: the pad never enters them -
  lane 6.L's own picks; with the mouse they stay the mouse's).  Keys: rest_party (Esc), cine_play_frames (Esc), the
  intro's cards (Esc), the engine's ui_msgbox (Y / N, space).  Text: save_edit_slot_name, automap_edit_note,
  front_manual_word_check (first start only).  Before play: front_title_menu (places), front_intro_and_title (Esc);
  CODE.1: chargen_wait_choice, chargen_step_portrait's own loop (the cards), chargen_edit_name (text),
  chargen_edit_attributes (the stat card's lines).  The end: story_end_game's film (Esc), the credits (A / B).  Inside the
  3D view: Start opens the menu bar, LT the automap, RT the time of day (the T key, held).  Not reached by the pad (no
  pad-only player needs them): the developer's debug_pick_item, the keyboard's own keys (pause P, quick save S, quick
  load Shift-R).
- *Built* (include/engpad.h; src/engine/input/events.c - the machinery, both programs; src/engine/input/mouse.c - the
  per-program pointer, click and button helpers; the hooks in mouse_poll_buttons, cursor_poll_buttons, sys_poll_quit; the
  screens' descriptions in their own files: menu.c, save.c, dialogue.c, book.c, automap.c, rest.c, frontend.c, use.c,
  chargen.c, player.c, msgbox.c; interact.c - Start, LT, RT; inventory.c - the status icons; main.c - after a wait).  How
  it works: docs/fixes.md "B1131", sixth slice.
- *Differences from docs/gamepad.md and the brief.*  Step mode is not a menu bar entry: the options screen's own tenth
  row is a toggle already (the design asked for a toggle "here"; the brief allowed the options).  Text entry is always
  the built-in letter grid (the platform keyboard is not used: decision 4).  B on the confirmation is its "no" button;
  the highlight starts on "yes" (A = yes, the design).  The answer menu's B is its right click (the original's way out:
  the script then runs to its end).  In the spellbook B is "done".  Start closes the menu bar and is Enter on the grid
  besides skipping films and the rest.  CODE.1's cursor is not hidden (it moves with the frame).  Lane 6.N's inventory
  fakes and the other integration fakes turn the waits' pad off (g_epad_off).  docs/gamepad.md got the as-built notes
  of section 9 and the slice-6 states in sections 2, 5, 7, 8, 11.
- *The overlay / platform interface.*  No change to include/pf_overlay.h; the engine sets `screen` overlay items itself
  (the highlight's frame, the screen's stars, the letter grid's fill, help line and cells - 47 items) and tells the main
  loop (g_epad_overlay_reset).  include/pf_pad.h: `menu` (pad-menu, default Start), PFM_PAD_SETTINGS 25.  The engine
  presses keys through include/pf_host.h's pf_host_key (the keyboard's own entry).
- *Settings*: pad-menu (start).  pad-step-delay / pad-step-repeat also govern a held direction on the screens.
- *Tests* (logs build/6o/ of the worktree).  fx1131s (unit, hand-written, held at the first run: epad_nav, the letter
  grid), fx1131q (lane 6.N's, with the three icons: its moves' cases unchanged), SDL pad6 (`make sdl-test ... FIX=all`;
  tests/sdl/pad6.txt, pad6s, pad6m, pad6b, pad6bm, pad6d, pad6p, pad6c - all with the pad alone): a whole dialogue, a save
  named on the letter grid and its load through the menus, the options' step movement, the automap, the time of day, a
  status icon's screen, the spellbook against its twin by the mouse's clicks plus a spell favourite, a document from the
  Items wheel, A on a picture (level 1), a party made in character creation (CHARS written, exit 0a).  The script got
  `padby` (pad reads from here), `shot`, and pad / overlay lines in CODE.1.
- *Mutants* (by hand, build/6o/mutants.py, mutants.log; against fx1131s, the SDL pad6 scenarios, fx1131y): 15, 10 killed -
  the nav's cone dropped, the grid's scan search from 2, the grid's wide row misplaced (fx1131s); B's right button lost, the
  pointer not put on the highlight, the highlight's id not kept while a screen changes its cards, polling screens stepped
  by sys_poll_quit, the screen items off the Items wheel, Start opening no menu (pad6); the waits ignoring g_epad_off
  (fx1131y times out).  Survived: both axes kept in epad_nav (equivalent: the horizontal axis is taken first anyway); the
  buttons held at a push not used up (equivalent where it was tried: a screen's click starts at a press's edge, and the
  game's waits wait for the release first; the spellbook's case was sharpened to start at a count of 1 - still equal); a
  key never let go (no test runs a film skip or the rest's end twice: a stuck Esc would show there); the list moves
  ignored on the other axis (no test moves sideways in a list); the main loop not using up a wait's buttons (no test
  holds a button across a screen's end into the 3D view).  The first run of the e2e mutants was stopped (their hung
  scenarios took the full time limit) and rerun with 45 s limits.
- *tools/ edits*: tools/fixes.py NATIVE_ONLY (the new native-only functions and data), tools/port/sdltest.py (pad6_e2e).
  gates.py and the host runner untouched.  Test edits of earlier lanes: tests/fake/pad/pad_fk.c sets g_epad_off,
  tests/fixes/t_fxpad5.c leaves the icons out of its moves (fx1131q's expected file has the icons), tests/sdl/pad5.txt padby.
- *Gates* (`make gates J=3`, the lean set; log build/6o/gates.log): every row PASS, wall time 2163 s (36 minutes; 3981 s of
  rows) - gate b4 CODE1 397 / CODE2 722 equivalent, 0 different (the DOS programs unchanged); test HOST 64 221 ok, 30
  SKIP-HOST; test HOST 64 FIX 225 ok, 41 FIX-DIFF, 2 FIX-FAIL (mem1, listed), 27 SKIP-HOST (fx1131s new); sdl-test direct 64
  FIX with pad1 .. pad6.  `mutrec.py stale` 0 of 403.  The first run (build/6o/gates1.log) failed one row: sdl-test direct 64
  FIX - lane 6.N's pad5 counted its pad reads from the run's start (padto), which now include the start-up messages'
  waits; pad5 counts from its own lines (padby); run again from the start.
- *Pad-only play, title to end.*  Yes, as far as the code shows: every screen and wait of both programs reachable in
  play and before it answers the pad (the inventory above).  Not verified end to end: no run played the whole game; the
  quit prompt (only on closing the window or Alt-Q), the manual's word check (only before the first intro), the
  game-over and the end sequence (their waits are the plain click-to-continue, not run in a test), the add / delete note
  modes and the magnifying glass were not run by a test.
- *Not done / limits.*  Nobody has held a real pad against slice 6 or looked at the frames and the grid on a screen.  A
  press made while a screen that takes the click ring (the automap) draws after its own click is read by it and lost
  (the tests wait for the main loop there).  A held direction repeats by the clock and the count of the wait's polls.
  CODE.1's cursor stays visible.  The letter grid offers only the unshifted punctuation of the game's key table.
- *Open for the owner:* (1) the screens' engine-level design (the pad as the mouse and keys of the waits; the game only
  describes its targets); (2) the confirmation's highlight on "yes", B "no"; (3) step mode stays the options' own row (no
  menu bar entry); (4) the built-in letter grid always, no platform keyboard; (5) the answer menu's B is its right click
  (the dialogue then runs to its end, as with the mouse); (6) Start also closes the menu bar, skips films and the rest and
  is Enter on the grid; (7) RT shows the time while held (the T key), LT opens the automap - only with no wheel open;
  (8) the grid's keys (X Backspace, Y space, Start Enter, B Esc; Backspace in character creation); (9) the items that open
  a screen on the Items wheel but not on Use's tap; (10) CODE.1's visible cursor; (11) the quit prompt A yes / B no;
  (12) new strings: the grid's help line "A TYPE X DEL Y SPACE START OK B ESC" and cells "SPACE", "DEL", "OK", "ESC", the
  inventory line's "LOAD", "AILMENTS", "EFFECTS".

**Status: 6.Q (branch `refactor-6q` from enhancements 5c4c2072; 2026-12-13): the game pad's focus marker off by default -
switch `FIX_B1131`** (docs/gamepad.md 6 "Marker", docs/fixes.md B1131 lane 6.Q paragraph, docs/RUNNING.md "Controls").  The
owner after playing: the marker on things to interact with gave away secret buttons.  Default builds unchanged (every site
native-only; gate b4 below).
- *Change.*  Setting `pad-marker` (RAVENLOFT.INI / `--pad-marker 0|1`, default 0): include/pf_pad.h PF_PAD_MARKER and
  `marker`, PFM_PAD_SETTINGS / PFN_PAD_SETTINGS 26, src/app/sdl/main.c's option, src/platform/native's reader; the main loop
  hands it to the game at every pad read (pad_marker_setting -> g_pad_marker); pad_focus_draw draws nothing without it
  (both callers: the main loop's pad_focus_mark and FIX_B1130's frames between the steps).  g_pad_marks_drawn counts the
  markers drawn (for the tests).  Unchanged: the candidate list, the focus rule, A, LB / RB, hold A's chooser; the spell
  target marks (6.L) and the inventory highlight (6.N).
- *What else tells the focus with the marker off (read from the code; not changed).*  (1) A acts on whatever is in
  focus, an enabled switch whether the wall's picture shows it or not (pad_object_kind: every MAP_OBJECT_SWITCH with
  `enabled`; pad_wall_cand searches its hit rectangle for a point) - tapping A while walking along walls presses secret
  buttons that the mouse player has to find by clicking the right spot (the original's cursor never changes over a
  switch).  The focus nearest the centre may also be a hidden switch where the player sees a visible thing to act on.
  (2) Hold A opens the chooser only when a floor item is in focus (pad_ui_map's `item`) - items are no secret (accepted).
  (3) "You have no key." (pad_lock) appears only when A acts on a lock in focus; locks are visible.  (4) Nothing else: no
  message line, no overlay item (pad_overlay_describe is empty unless the chooser, a wheel or a pick is open), no cursor
  shape change (the cursor is suppressed while the pad is used, cursor_set_suppressed; with the mouse it is the
  original's), no sound; the candidate scan only reads (pad_collect's callees are lookups).  Without the marker LB / RB
  still step the focus, unseen.
- *Tests.*  fx1131i: per step the reader records whether the marker is on the page on screen at the focus point
  (marker_shown: drawn there once more it changes nothing; measured 0 pixels changed with the marker, about 280 without);
  every default case checks it never is and g_pad_marks_drawn stays; new cases marker.on (pad-marker 1: on screen, A
  takes the potion), marker.off (default: not on screen, A takes the same potion), marker.off.switch (not on screen, A
  flips the switch).  SDL pad2 (tools/port/sdltest.py pad2_e2e, tests/sdl/pad2.txt): the script runs twice, the default
  (0 markers counted) and RAVENLOFT.INI `pad-marker 1` (markers counted, the `screen focus` picture not the default
  run's); both pass lane 6.J's chooser / cancel / pick-up checks.  tools/ edits: tools/port/sdltest.py pad2_e2e;
  tools/fixes.py B1131's stub list (pad_marker_setting, g_pad_marker, g_pad_marks_drawn - without them the first gate run's
  test HOST 64 FIX had 12 BUILD-FAIL: unit tests that link the main loop without interact.c).
- *Mutants* (build/6q/mutants.sh, mutants.log): 7, 7 killed - drawn despite 0 (fx1131i and SDL pad2), the setting
  ignored, A dead without the marker, the focus made only with the marker, RAVENLOFT.INI's value not handed to the game,
  the default 1.
- *Gates* (`make gates J=3`, the lean set, on the tree merged with enhancements 5c4c2072 - unchanged since the branch;
  log build/6q/gates.log): every row PASS, rc 0, wall time 37 minutes (2204 s; 4041 s of rows side by side) - gate b4
  CODE1 397 / CODE2 722 equivalent, 0 different; test HOST 64 221 ok, 30 SKIP-HOST; test HOST 64 FIX 225 ok, 41 FIX-DIFF,
  2 FIX-FAIL (as before), 27 SKIP-HOST, fx1131p / u / m / i / a / q / s ok; sdl-test direct 64 FIX (pad2 both runs), the
  sanitizer row, both release rows.  The first run (build/6q/gates1.log) failed only test HOST 64 FIX (the stubs above).
  `mutrec.py stale` 0 of 403.
- *Open for the owner:* (1) whether A should skip switches that are secret (no field of the switch object tells a hidden
  one from a visible one - include/world.h struct cell_object; the difference is in the wall's picture) or skip switches altogether unless the marker is
  on; (2) whether LB / RB should do anything with the marker off.

**Status: 6.P (branch `refactor-6p` from enhancements 5c4c2072, merged with enhancements 47195127 - lane 6.Q; 2026-12-13): the
sixth slice's test gaps closed (a testing lane: no new feature; five defects of the slice fixed) - switch `FIX_B1131`** (docs/fixes.md "B1131", lane 6.P
paragraph).  Default builds unchanged (gate b4 of the default DOS build: CODE1 397 / CODE2 722 equivalent, 0 different).
- *Gaps of lane 6.O's surviving mutants, decided.*  (a) a key the pad presses for a screen of keys never let go: fx1131s
  section keys (the Esc made at B's press, let go at its release, made again at a second press, Start as B, A's key, let go
  at a pop; the message box's Y / N / space) and SDL pad7r (a rest ended by B, a second one by Start) - mutants a1 (no
  release in a step) and a2 (no release at all) killed.  (b) list moves on the other axis: the intent (engpad.h `list`) is
  that the other axis does nothing; fx1131s section list (a vertical list ignores left / right, a horizontal one up / down,
  where the nearest-target rule would move) and SDL pad7l (the options screen: right and left keep the frame on the check
  box row) - mutant b1 killed; on the menu bar (all its targets in one row) the nearest-target rule finds nothing up or
  down either: the mutant is equivalent there.  (c) the main loop not using up a wait's buttons: SDL pad7c - B that closed
  the automap held over twelve steps opens no Spells wheel (a caster in the party), Start held from the automap opens no
  menu bar, LT held from the menu bar opens no automap, RT held from it shows no time - the mutant (main.c without
  pad_ui_after_screen) killed by the first three (the wheel's six items, the menu bar, the automap).  A held when a screen
  ends was not reached: every wait that A ends in the screens tried waits for its release first (the picture, the
  messages, the menu bar's rest), and the dialogue tested loops on its answers; the same call (pad_ui_after_screen: A's
  state -1) is decided by B / Start / LT here and by fx1131r's "B after the screen".
- *Screens no test had run with the pad* (SDL pad7*, lock step, the virtual pad; log build/6p/ of the worktree): the quit
  prompt (Alt+Q: B no - the game goes on, A yes - exit 1), the game over (a poisoned last member dies: the wait reads the
  pad, A - exit 0c, as pad7gm's click), the ending (the ending item used from the Items wheel - its question, A -, the film:
  X held changes nothing, B held skips it, the credits wait, A - exit 0), the intro (no CHARS, the first start: B held -
  pad7i - or Start held - pad7is - skips it to the title menu; its quit by A - exit 0 -, character creation - exit 0a), the
  rest (B against the Esc key of pad7rk: the time rested and the party's records equal; Start ends a second rest), the
  magnifying glass (the D-pad moves the lens 8 rows / 4 columns a step, A ends it), the automap's note modes (pad7a: a
  note typed on the letter grid at the add mode's free point, saved through the menus, deleted in the delete mode, found
  again after the load; its bytes as pad7am makes it with the mouse's click and the keys; pad7an: a note one narrow letter
  wide deleted), the options list (pad7l), the mouse next to an idle pad (pad7x).  Not reachable: the manual's word check
  (front_manual_word_check has no caller - names/CODE2.csv: dead code in the original; nearest test: fx1131s's letter grid,
  the keys that check reads).  A delete twin by the mouse was dropped: in lock step the script's mouse acts only where the
  game polls it, the automap's own loop never does (its clicks come from the click ring), and the mixed run ended the
  delete mode early (not investigated further); the add twin works inside the add mode, which polls.
- *Fake-backend integration test* fx1131t (tests/fake/pad/pad6_fk.c, tests/integ/padscr1.txt; 64 bits): 18 cases, 9 pad
  cases each against a twin driven by the mouse's input (the waits' poll hook: the pointer and the buttons a mouse gives,
  at the same polls) - a click to continue (A / left, B / right: the polls until it returned), the menu bar's Options (the
  D-pad to the entry, A; Floors' check box by A; Distancing's slider by A held and right three times against the mouse's
  drag: the options, the depth-shading limit, the screen and the menu request), the confirmation (A yes, B no, left and A
  no), a dialogue's answer menu (A on answers 0 and 1 against the clicks on them, the pages by A against the clicks, B
  against the right click: the party, the quest flags, the dialogue's state, the screens seen).  Its fixtures store no
  pointer into the game's records (strings passed as arguments only), so the P32 slot rule has nothing to hold; the
  dialogue's local flags are not compared (the speaker's timer script cycles a bit through them at every poll).
- *Defects found and fixed* (each test first, then the fix; docs/fixes.md lane 6.P): (1) an idle pad took the pointer from
  the mouse on every screen with targets (each poll put it back on the highlight, the cursor stayed hidden): a mouse click
  on the menu bar, the options, the answers ... acted on the pad's highlight - fx1131s section mouse, SDL pad7x; now the
  pointer is the pad's at a screen's first step and at pad input only, and the cursor is drawn again when the mouse moved
  it (mouse_pad_idle).  (2) the magnifying glass ignored the pad (use.c included fixes.h below its lens code: FIX_B1131
  read as 0, the lens's pad code was compiled out - a pad-only player could neither move nor leave the lens) - SDL pad7m;
  tools/fixes.py check now fails such an order.  (3) RT held when a screen ended showed the time in the 3D view - pad7c c4.
  (4) the delete mode could not delete a note one narrow letter wide with the pad (its click two columns in, the note's
  text 2 pixels) - pad7an.  (5) a free point's release put the pointer on the screen's first target for a moment (the add
  mode's cancel button) - fx1131s.
- *Mutants* (by hand, build/6p/mutants.py, mutlist.py, mutants.log): 46, 45 killed, 1 equivalent.  The machinery
  (src/engine/input/events.c, 34, against fx1131s): every one killed - three only after the test was sharpened (the start
  id when the highlighted one is missing, the buttons used up at a pop with no screen below, the menu bar's way out with B
  still held: since fix 1 the away flag matters only while the pad is used).  The screens' descriptions (12): the
  confirmation's start and way out, the slider's step, the options' check box column, the answers' click row and way out
  (fx1131t); the menu bar's way-out point (fx1131t does not reach it - the bar closes after Options -, SDL pad7l / pad7r
  do); the lens's step, the rest's key, the main loop without pad_ui_after_screen, the pointer placed at every step (SDL
  pad7) - killed; the menu bar as a nearest-target screen instead of a list survives: equivalent (its eight targets lie in
  one row in order).
- *The overlay's drawing* (src/platform/sdl/sdl.c draw_overlay; by reading, no pixel test - see below): a frame is t nested
  outlines from the rectangle's corner inward (t = the window's columns per picture column, at least 2), a fill the
  rectangle exactly (alpha 96), a star 5 x 5 and a digit 3 x 5 cells of the rectangle's width / 5 (/ 3) and height / 5
  from its corner, an arrow a triangle in the centred square, an image the slot's picture scaled to the rectangle (DIM
  halves its colours, the key transparent), a text the 5 x 7 letters of px = height / 8 centred, n letters chosen so that
  n * 6 * px fits the width - with its shadow ((px + 1) / 2 down and right) the last letter ends inside, 7 px + the shadow
  <= 8 px <= the height: inside.  Colours: ovl_rgb[colour], the colour checked by pf_overlay_clip (an item of a bad kind,
  glyph or colour is dropped), the blend mode back to none after a fill.  The letter grid (a fill, the help line, 44 cell
  texts, the frame) lies inside the picture at both of its places (rows 254 .. 352 and 286 .. 384; the unit test checks
  its rectangles).  A headless pixel check was not cheap: the `shot` pictures are taken from the frame before
  draw_overlay (they never show the overlay) and the dummy renderer is not read back by any tool; nobody has seen the
  overlay on a screen yet.
- *tools/ edits*: tools/port/sdltest.py (pad7_e2e and pad7_lines - the scenarios' `tap` macro -, lockstep_run's chars_file
  and block), tools/fixes.py (NATIVE_ONLY mouse_pad_idle; the check of a switch tested before #include "fixes.h").  gates.py
  and the host runner untouched.
- *Gates*: the tree merged with enhancements 47195127 (lane 6.Q); `make gates J=3`, the lean set; log build/6p/gates.log: every row
  PASS, wall time 2552 s (43 minutes; 4363 s of rows) - gate b4 CODE1 397 / CODE2 722 equivalent, 0 different; test HOST 64
  221 ok, 30 SKIP-HOST; test HOST 64 FIX 226 ok (fx1131t new), 41 FIX-DIFF, 2 FIX-FAIL (mem1, listed), 27 SKIP-HOST; sdl-test
  direct 64 FIX with pad1 .. pad7 (804 s).  `mutrec.py stale` 0 of 403.  First run.
- *Not verified / limits.*  A held when a screen ends (see above); the manual's word check (dead code); the delete mode by
  the mouse in lock step; the overlay's pixels; a real pad.  A short B / Start tap during a film is lost when it falls
  between two frame ends (as a short Esc is: the film peeks the key once a frame).
- *Open for the owner:* (1) the pointer the pad's only at its input (fix 1; the screens' own hover then follows the mouse
  while the pad is idle, the overlay's frame stays on the pad's highlight); (2) a film's skip needs B / Start held until a
  frame ends - latch a press instead (not the keyboard's behaviour)?; (3) fixes 3 and 4 as made.

**Status: 6.R (branch `refactor-6r` from enhancements a5af2d79; 2026-12-13): the game pad's A on switches and doors only
when aimed, LB / RB stepping only with the marker - switch `FIX_B1131`** (docs/gamepad.md 6 "Aim", "LB / RB", docs/fixes.md
B1131 lane 6.R paragraph, docs/RUNNING.md "Controls").  The owner's decision on 6.Q's open points: "only when aimed, and
drop LB / RB stepping".  Default builds unchanged (every site native-only; gate b4 below).  Unverified: nobody has
  played it with a real pad; the measurements come from the cast, not from looking at the screen.
- *The rule as built.*  A switch or a door is a focus candidate only when a point of its hit area - the switch's hit
  rectangle (pad_switch_hit, interact_click_switch's test) or any point of the door's leaf - lies in a view column (0 ..
  0xff) within the setting pad-aim of the view's two middle columns 0x7f, 0x80 (pad_aim_cut: the columns the object is
  seen in, cut to the band [0x7f - aim, 0x80 + aim]; pad_wall_cand searches its point from the band's column nearest the
  middle outwards, all rows as before, a point no sprite takes).  Horizontal only, as the owner put it ("the centre of the
  view lies on it"); the rectangle's rows are searched as before.  Marker on or off; for every switch and door (no data
  tells a hidden one).  Ordering: an aimed switch or door competes with the other candidates by lane 6.J's nearest-to-centre
  rule (its point lies within aim columns of the middle by construction); an item nearer the middle still wins, as a click
  at the middle would take the item first.  Setting pad-aim (RAVENLOFT.INI / --pad-aim N, 0 .. 128, default 28): include/
  pf_pad.h PF_PAD_AIM and `aim`, PFM_PAD_SETTINGS / PFN_PAD_SETTINGS 27, src/app/sdl/main.c, src/platform/native; the main
  loop hands it over at every pad read (pad_aim_setting -> g_pad_aim).
- *Measured on the game's data* (a probe, not committed: the cast of each pose, the columns where the hit test of each
  enabled switch succeeds; build/6r/probe-*.txt and probe.patch of the worktree; 174 switches, 32 levels).  The facing wall
  one cell ahead, at the cell's centre: 115 .. 154 for the switch textures whose rectangle is u 28 .. 39 (also 118 .. 154,
  115 .. 147, 115 .. 151 for the slightly narrower ones; 312 of 325 poses) - aimed with any tolerance; with 28 while turned
  up to about 22 degrees one way and 27 the other, or standing up to about a quarter cell aside (13 columns per 1 / 16
  cell).  The exceptions sit at the side of their texture: level 6's four switches (texture 0x17e) 40 .. 75, level 29's one
  (0x155) 36 .. 78, level 10's one (0xd1) 76 .. 110.  Two cells ahead: 122 .. 139 (0x17e 87 .. 103, 0x155 86 .. 104, 0xd1
  104 .. 119).  Side walls while walking past along the corridor's middle (every switch, from two cells before to beside
  it, in quarter cells): never nearer than 45 columns to the middle (174 .. 255 or 0 .. 82); a door's leaf the same (45);
  a door ahead fills the band.  Two cells away the old candidate rule already reached a switch when the wall is at least
  0x2d high (lane 6.J's switch.far is a different wall).
- *The default 28, why.*  Tight: a side wall's switch or door seen while walking past stays 17 columns (about 9 degrees
  of turn) outside the band, so walking along a wall tapping A presses nothing there.  Loose: every measured switch is
  aimed facing its wall in step movement (90-degree turns, cell centres): the usual ones from one cell, level 10's (76 ..
  110: 17 columns short) from one cell, level 6's and level 29's from two cells ahead (24 and 23 columns short) - 24
  would be the least for those, 28 leaves 4 columns of margin; from one cell they need a turn of about 25 degrees (free
  movement only).
- *Other hidden kinds (read from the data).*  Doors: yes - level 12 (25, 17), (25, 35), (36, 26), level 13 (25, 35),
  level 14 (25, 35) are reacting doors whose wall type draws the leaf with plain walls' textures (0xd / 0xf / 0x11, the
  type shared with 21 - 304 plain wall cells; not in the door sound table), and doors on floor-type cells of levels 12 -
  14 (texture 0) - so the rule holds for doors too.  Wall pictures (9, own textures 0x128, 0x1e9 ... 0x232, 0x3e), locks
  (the keyhole textures; a lock on another texture is never hit), floor items, talk targets and clickable fixtures (drawn
  sprites; the latter two change the original's cursor): visible, unchanged.  Pressure plates and illusory walls are no
  click targets (not candidates).
- *LB / RB.*  pad_ui_act steps the focus only with g_pad_marker; pad_focus_refresh drops a stepped focus without it.  The
  wheels' pages, the inventory's members, the automap's levels and the spell target pick keep LB / RB.
- *Tests.*  fx1131u: pad_aim_cut, 18 lines of hand-written spans.  fx1131i (64 bits, the P32 slots; the expectations from
  the measurements above): switch.side kept (aimed at 66 .. 106, its point now the band's column 106 - screen 138),
  switch.side2 / edge / edge2 moved 3 / 16, 4 / 16, 4 / 16 of a cell along the wall so the switch is aimed at the same
  angle (their checks kept); new 45 - 47 the switch turned away from (115, 48, 132 degrees at the centre: no switch
  candidate from step 1, nothing flipped), 48 / 49 pad-aim 34 / 33 (162 .. 205: flipped / not), 50 / 51 pad-aim 21 / 20 (66
  .. 106), 52 / 53 beside the side wall in column 9 (191 .. 200, 226 .. 250), 54 walking along column 9 with the stick at
  -300 and A tapped 15 times (6 steps in the rows where the switch is seen: never a candidate, never flipped), 55 LB / RB
  without the marker (the focus stays on the middle item, A takes the sword), 56 a potion two cells ahead beside the
  side wall's switch (A takes the potion; the switch, a candidate by 6.J's rule, is none), 57 / 58 level 1's door turned
  away from (135 / 225 degrees; run before case door, which opens it); focus.several now runs with pad-marker 1.  The
  default cases' marker check and the new per-step candidate checks start at step 1 (the reader's step 0 sees the frame
  the case before left; focus.several's last frame shows the marker).  SDL pad2: the game's g_pad_aim read back, 28 by
  default and 40 from RAVENLOFT.INI `pad-aim 40` in the second run.  tools/ edits: tools/fixes.py (B1131 stubs
  pad_aim_setting, pad_aim_cut, g_pad_aim), tools/port/sdltest.py pad2_e2e.
- *Mutants* (by hand, build/6r/mutants.py, mutants.log; fx1131u + fx1131i): 13, 11 killed, 2 equivalent.  Killed: the
  rule removed (9 cases), switches only (the two door cases - after the door cases were moved ahead of case door: run
  after it they found the door open and caught nothing), doors only, the band's left / right edge exclusive, one middle
  column 0x80, LB / RB stepping without the marker, LB / RB never stepping, the setting ignored, the main loop not handing
  it over, a negative tolerance kept (fx1131u).  Equivalent: a stepped focus kept without the marker (LB / RB never step
  then, and pad-marker cannot change within a session), the search from the cut span's middle (the seen span covers the
  band in every pose, so its middle is the band's).
- *Found, not changed:* fx1131i's door.blocked (case 29) runs after case door has opened level 1's door - the door's
  open state is not in fk_pd_save's state - so it holds trivially (0 candidates); worth a closed door of its own.
- *Gates* (`make gates J=3`, the lean set; log build/6r/gates.log of the worktree): every row PASS, rc 0, wall time 42
  minutes (2533 s; 4395 s of rows side by side) - gate b4 CODE1 397 / CODE2 722 equivalent, 0 different; test HOST 64 221
  ok, 30 SKIP-HOST; test HOST 64 FIX 226 ok, 41 FIX-DIFF, 2 FIX-FAIL (as before), 27 SKIP-HOST; sdl-test direct 64 FIX
  (pad2's aim 28 / 40 ok), the sanitizer row, both release rows.  The first run (build/6r/gates1.log) failed only the row
  layers: interact.c included include/pf_pad.h for the default (the game includes no platform header) - the value written
  out.  `mutrec.py stale` 0 of 403.
- *Open for the owner:* (1) step movement on level 6 / 29: those five switches are pressed by A only from two cells
  ahead (or by turning in free movement); pad-aim 53 would reach them from one cell but would sweep side walls (45);
  (2) whether doors should keep the rule (the evidence for secret doors is the textures, not a look at the screen);
  (3) the default 28 is chosen from the measurements, nobody has tried it with a pad.
**Status: 6.S (branch `refactor-6s` from enhancements a5af2d79, merged with enhancements a153e8e7 - lane 6.R; 2026-12-13): the overlay's highlights measured and fitted -
switch `FIX_B1131`** (docs/gamepad.md 9, "As built (lane 6.S)").  Default builds unchanged (gate b4: see Gates).
- *Pictures headless.*  src/platform/sdl/sdl.c draws the picture and the overlay by one function (render_frame) for the
  window and for a window shot: a texture of the window's size as the render target, the view pfm_view_for_window gives
  that size, the same drawing, SDL_RenderReadPixels (SDL 3.2+), BMP.  The script's `wshot NAME [WxH[a] ...]` (lock step:
  the game's thread waits while the SDL thread draws) writes the shots, the picture alone and the overlay's items;
  RAVENLOFT_WSHOT_DIR / RAVENLOFT_WSHOT_SIZES.  The old `shot` (the picture before the overlay) is unchanged.
  tools/port/ovlshot.py: `shoot` runs the pad scenarios (and tests/sdl/ovl1..3: the confirmation, the monster pick, the
  small paper doll; pad2 with pad-marker 1) with a shot after every `overlay` line or every pad step, at 640x400, 1280x800
  (the default window), 1280x960 (--aspect 4:3) and 1366x768 (a size that is no multiple: scale 1 centred), as PNG under
  build/6s/shots (game graphics: never committed); `measure` writes build/6s/measure.txt - every highlight against the
  screen's click box (the code's) and the entry's drawn extent (the picture without the overlay: the pixels that are not
  the red stone, the pixels a lit entry changes, or read off a dump of the picture by hand), the margins on four sides,
  and the frame found in each window picture against pf_overlay_to_window's rectangle.
- *Found* (before): the title menu's frames 256 columns wide (the menu sits at the left; Quit Game's 83 rows tall, to the
  screen's foot - the hover zone); the save / load slots to the screen's edge (298 columns round a 72-column button and
  its name); the options sliders framed round the handle's way, cutting through the track at both ends (-18 / -17
  columns); the answers to the panel's edge (19 columns loose on a short answer); the leave-party pick a third of the
  portrait; the inventory's weapon hot spot a 26 x 184 column of the doll round a sword 6 columns wide; every screen frame
  one column but one row out - the band (a column thick: two rows) covered the entry's first and last row; the menu bar's
  frame on both neighbours' outlines, its top band drawn inside the picture (cut by the clip) over the button; the letter
  grid's frame a whole cell round a letter four columns wide; the Spells wheel's frame 28 columns round a 9-column name; a
  text item's letters at the top of their rectangle (not centred in height).  Every frame was drawn exactly where
  pf_overlay_to_window puts it at all four sizes (no pixel off after scaling).
- *The rule* (include/padui.h PADOVL_ROUND): a frame lies one column left and right, two rows above and below the
  entry's visible extent - the frame's own width (sdl.c: a picture column thick), the same on four sides.  The targets'
  frame (include/engpad.h) is now the visible extent (from the game's data: pad_sprite_extent / pad_res_extent, the
  visible part of a sprite's frame; text widths; the wrapped answer's lines); the click points are unchanged (inside the
  screens' click boxes) and the navigation reads the click points only.  A slider's drag keeps its way (the screen's
  `drag`).  A short text in a larger cell is framed round its letters by the platform (PF_OVL_TEXT_FRAMED).  A frame cut
  by the picture's edge loses its band beyond the edge (the render clip) instead of drawing it inside.
- *After*: build/6s/measure.txt - every measured frame at 1 / 2 / 1 / 2 but the check box's drop shadow (the measure
  does not see its dark red as the box), the answers (a row either way: the font's blank rows), the automap's buttons
  (unchanged: framed round their click boxes - the pictures are the map's background; a flourish reaches past by a column
  or two), and the frames cut by the top edge (the menu bar, the name bar: the band beyond the edge not drawn).  Not
  changed, for the owner: the monster pick's mark (the monster's drawn rectangle with its transparent margins), the
  wheel's dim field (64 columns: over the next member's portrait, the ring needs it), the empty hand's picture drawn
  opaque (key none: a black box on the portrait), the letters at scale 1 (one pixel: the help line hard to read), the
  highlight colour on the lit (yellow) menu button (little contrast), character creation's cursor drawn under the frame.
- *Not rendered*: character creation's stat lines while the abilities are edited, the open container window's slots
  (no scenario reaches them cheaply); the leave-party pick (its geometry checked on the dialogue's party panel).
- *Tests*: fx1131v (the text layout centred in height and its drawn extent, PADOVL_ROUND, pad_sprite_extent - written by
  hand); fx1131s (the frames a row higher and two taller, the grid's framed cell - checked by hand); SDL pad3, pad5, pad6s
  read the window shots at 1280x800 and 640x400 (the Items wheel's picture, the first pack slot, the menu bar's REST): the
  frame where pf_overlay_to_window puts it, a column thick, its inside meeting the entry within a pixel, nothing inside a
  frame cut at the top (wshot_frame); log checks of the slots', the answers', the title's and the options' frames.
- *Mutants* (by hand, build/6s/mutants.py, mutants.log): 16 on the rectangle computations, 15 killed, 1 equivalent - the
  margin's rows and columns (PADOVL_ROUND), pad_sprite_extent's right edge and key, the text layout's height centring and
  drawn width, the screens' highlight as before (one row), the menu bar's outline, the inventory's margin, a frame cut at
  the top drawn inside, the slot without its name, the answer to the panel's edge, the title's lit picture (first
  survived: pad7i checked the frame's corner only, the size added), the slider's frame, the wheel's frame; equivalent:
  the menu bar without its sprite's extent (the button's visible part is its whole cell, 40 x 64).
- *tools/ edits*: tools/port/ovlshot.py (new), tools/port/sdltest.py (wshot_frame, the checks), tools/fixes.py (NATIVE_ONLY
  pad_sprite_extent, pad_res_extent).  gates.py and the host runner untouched.
- *Gates*: the tree merged with enhancements a153e8e7 (lane 6.R); `make gates J=3`, the lean set; log build/6s/gates.log of
  the worktree: every row PASS, wall time 2567 s (43 minutes; 4398 s of rows) - gate b4 CODE1 397 / CODE2 722 equivalent,
  0 different; test HOST 64 221 ok, 30 SKIP-HOST; test HOST 64 FIX 226 ok, 41 FIX-DIFF, 2 FIX-FAIL (mem1, listed), 27
  SKIP-HOST; sdl-test direct 64 FIX (pad1 .. pad7 with the window shots' checks) 810 s.  `mutrec.py stale` 0 of 403.
  First run.  Not changed: fx1131i's door.blocked case (lane 6.R's note: it passes because an earlier case leaves level 1's
  door open) - left to its lane.

**Status: 6.T (branch `refactor-6t` from enhancements dc11026a, merged with origin/refactor f245bef5; 2026-12-23): the
empty hand on the Weapons wheel, and pull request 1, switch `FIX_B1131`** for the first.  Default builds unchanged
(gate b4: see Gates).

- *The empty hand's picture* (hud resource 0x2d) is stored without a key: the game draws it on the hand button's
  black, the wheel drew it as a black box on the portrait.  `pad_sprite_backdrop` (src/game/world/interact.c, pure on
  the rows of palette indices; include/padui.h) recolours the backdrop - the top left pixel's colour where joined to
  the border through 4 neighbours - to a colour the picture does not use and returns it as the key; pixels of the
  backdrop's colour enclosed by the picture stay.  `pad_icon_get` calls it for the empty hand only.  Test fx1131v (a
  6x5 picture with an enclosed pixel; 256 colours used: no key).  Seen in a 1280x800 render (tools/port/ovlshot.py).
- *Pull request 1* (merged by the owner into `refactor`, f245bef5): `find_form` of src/platform/audio/pfa_parse.c - a
  chunk length that does not fit the buffer is "not found" (0xfffffff8 + 8 wrapped to 0 and the walk never ended);
  t_audio 86 checks.  Merged here without conflicts.
- *Gates:* the lean gate (`make gates J=8`, on the owner's new machine: gcc 15.3, SDL3 3.4.14), 64 rows PASS; b4 CODE1
  397 / CODE2 722 equivalent, 0 different; test HOST 64 221 ok, 30 SKIP-HOST; test HOST 64 FIX 226 ok, 41 FIX-DIFF, 2
  FIX-FAIL (as before), 27 SKIP-HOST; ci-test with t_audio 86 checks.  `mutrec.py stale` 0 of 403.

**Status: 6.V (branch `refactor-6v` from 4912435b, the integrator's work in progress; 2026-12-23): the game pad after
the owner played it, and the overlay's backdrop, switch `FIX_B1131`** (native builds only; default builds unchanged).

- *What changed and why.*  The owner: "Y and the right stick cannot be used with the same thumb" - Use is back on Y,
  the inventory's sheet on R3, and the wheels are pointed with the left stick (or the right one, whichever is pushed
  further: a left stick resting just out of its dead zone no longer takes the right one's pointing).  With a wheel open
  the sticks neither walk nor turn, also with `pad-pause 0`; after it closed they move the party again only once both
  are back in the middle (a release that used the pointed item left the stick out, and the party stepped); a screen
  that such a use opens (the magnifying glass, a document) likewise ignores a left stick held when it began until it
  comes back to the middle (src/engine/input/events.c, as the buttons held then already were).  "I don't
  see the memorised spells": the Spells wheel's ring of initials ("CLW") was not readable - it is a list of the full
  names with their copies (" xN" for more than one), eight to a page under the wheel's line, stepped with the stick
  (pad_list_step, pure: down from none to the first line, up from the first back to none, held again after 4 world
  steps then every 2, waiting for the middle when the list opens or shows another member, page or wheel); letting B go
  casts the highlighted line wherever the stick is.  "The overlay is hard to look at or read": every dim fill is now a
  dark backdrop (src/platform/sdl/sdl.c: black at 170 of 255, the white and highlight fills as before), and the line
  above a wheel or a pick (pad_text_backdrop: as wide as its letters can be drawn at any window) and the D-pad marks of
  the chooser and the member pick on the portraits get one; the inventory's line and the letter grid already lay on a
  dim fill.  The busiest overlays stay far below PF_OVERLAY_MAX (96): the letter grid 46 items (unchanged), a Spells
  page at most 1 + 8 + 2 + the page dots.
- *Defects found in the integrator's commit and fixed:* the highlighted list line was drawn in the highlight colour
  (a spell that cannot be cast lost its dimming on the highlighted line: now its own colour and framed, the ring's rule);
  the list's stick state was not reset when the member, page or wheel changed (a stick held through LB / RB went on
  repeating on the new page); a line index below -1 was not clamped and the held count grew without bound (now it
  cycles); the main loop's overlay comparison assumed a text is a function of its mark (a list line is not: whose list,
  the copies) - the texts are compared now; the left stick took the pointing from the right one whenever it was out of
  its dead zone at all; after the Items wheel's release the stick still out walked the party one step;
  the lens screen opened from the Items wheel moved its pointer with the stick that had pointed at the glass (the e2e
  pad7 lens check failed with the integrator's scenario on the left stick); pad_spell_short and the short-name marks
  had no user any more (removed, with tools/fixes.py's entry).
- *Tests:* fx1131x (hand-written: pad_list_step - the first push, both directions, the ends, the repeat, the wait after
  opening, sideways and short pushes, an empty list, a line beyond the list - and pad_text_backdrop); fx1131y (the fake
  pad's programs reach a spell's line with the left stick, a token `nJ` that is 2 J + 1 pad steps, the checks read at
  the step where the program's step begins; every case keeps its meaning and its twin: the same copies, targets, hit
  points, messages; new checks: the list's five lines, the framed line, the line stepped back to none and released, the
  left stick in an open wheel walking nothing with `pad-pause 0`); fx1131w (run.mode: no walk, no turn with the wheel
  open, no step after its close until the stick came back, then a walk); fx1131i (the chooser's six items); the SDL
  scenarios pad4 (the list through the platform with the left stick: the names, the framed line, the backdrops),
  ovl2 (the monster pick reached through the list), pad2's check (the chooser's backdrops), the Items scenarios' notes.
- *Results* (this worktree; the DOS build outputs taken as they were, no DOS build or DOS test run): `make test HOST=1
  BITS=64 FIX=all J=16` 226 ok, 41 FIX-DIFF, 2 FIX-FAIL (mem1, listed), 27 SKIP-HOST - as before; `make test HOST=1
  BITS=64 J=16` 221 ok, 30 SKIP-HOST; `make sdl-test T="--unit --e2e --fix-dos=saved" BACKEND=direct BITS=64 FIX=all`
  unit ok, e2e 22 of 22 scenarios (797 s); `make fix-check`, `make layers`, `make names-check` OK.  Seen in 1280x800
  renders (tools/port/ovlshot.py: pad4's list and member pick, pad3's Weapons wheel, pad5's inventory line, pad6s's
  letter grid): the names and lines readable on the dark backdrops over the portraits and the wooden panel, the
  highlighted line framed, nothing drawn over the 3D view.
- *Gates:* not run here (`make gates` belongs to lane 6.U, which is rebuilding the gate without the DOS build); the full
  gate is run by lane 6.U after merging this branch.

**Status: 6.U (branch `refactor-6u` from b2d40b32, merged with `refactor-6v` 0446f8dd - lane 6.V; 2026-12-23): no DOS
build in the routine gate** (the owner's decision of 2026-12-23: "remove it from any gate").  Default builds unchanged.

- *Why the native tests read the DOS build.*  The host suite (tools/port/hosttest.py) and the SDL program take "what
  is where" from it: the object list (OBJECTS.TXT), the objects' public and external names, the WLINK maps' data
  order, the linked images' bytes (the assembler modules' data, the gaps between objects), IMPL.TXT, the Watcom
  libraries' publics, the reference build's objects (CONFIG=reference), the FIX=all build's objects and map; the SDL
  tests' contract and fake runs read the same through the host code, the SDL layout audit the DOS maps; the pad
  scenarios took the CHARS file of the DOS integration run; the lean gate also ran a DOSBox-X calibration and `make
  phase4-status` (gate b4's files), and names-check's `names.py verify` reads gate b4's b4.json.
- *What changed.*  tools/port/dosfacts.py records every answer these functions give (RAVENLOFT_DOSFACTS_RECORD, one
  file per process, the pool workers included) and `--standalone` (Makefile STANDALONE=1, for HOST=1 build and test,
  sdl-test, layout-audit) replays them from link/facts/ (CODE1.json 220 KB, CODE2.json 1.05 MB, fix/all/ 205 KB for
  the FIX=all answers, which depend on the set; the image ranges with the Watcom library's bytes masked by
  sdlfacts.library_symbols as link/sdl does); a fact not recorded stops the run ("stale: make dos-facts"), and an
  audit hook refuses any open of a DOS build output (build/modular*, build/ref*, build/test*, build/ow2*, build/dos,
  build/cache, build/gates/b4.json) or a start of dosbox-x / wcc386 / wlink.  `make dos-facts` (the DOS toolchain: make
  IMPL=c, make FIX=all, make SDL=1, then the native runs recorded - host suites plain and FIX=all, the SDL program,
  its layout audit and tests plain, FIX=release and FIX=all, about 45 minutes) writes link/facts and link/sdl;
  `make dos-facts-check` (gate row `dos-facts`, FULL=1 only) records again and fails when they differ.  The lean gate
  never regenerates.  The pad scenarios take the CHARS of the SDL e2e scenario `chars` (CRC-equal to the DOS run's and
  the fake's).  hosttest's FIX build map is the FIX build of the set (Host.fixdir), not any set's in build/modular-fix.
  `make names-db-check` (fragments.py check, names.py check) is names-check without the b4 verify.  testrun.py's
  object reads go through three helpers (obj_syms, obj_ext_addends, obj_bss_only) so they can be recorded.
- *Rows* (tools/refactor/gates.py LEAN).  Removed from the lean gate: `build` (gates b / b4), `build IMPL=c`, `build
  FIX release`, `build FIX`, the calibration, the phase4-status lines; `layers`, `names-check` (its verify), `sdl-facts`
  and `sdl-compare standalone 64` (they compare against the normal, DOS-fed builds the gate no longer has) are FULL=1
  only.  Changed: every SDL and host row is the standalone build (build SDL standalone 64 [hardened, san, FIX release,
  FIX], layout-audit, sdl-test, sdl-rt, build / test HOST 64 [FIX] standalone; the sanitizer build as
  build/sdl-san-direct-64-standalone); `names-db-check` in place of names-check; fix-check and ci-test as before.  The
  e2e steps against the saved DOS runs of the FIX sets (`--fix-dos=saved`) as before.
- *What the lean gate no longer proves:* that the DOS programs build and match (gates b, b4: `make` or `make gates
  FULL=1`), that the committed facts describe today's DOS build (`make dos-facts-check`, FULL=1), the layering of the
  DOS objects (layers) and the names' back-translation against b4 (names-check).  A change of the game's sources that
  changes the DOS objects needs `make dos-facts` before the lean gate means anything for it.
- *Found on the way:* b2d40b32 called pfm_overlay_clear in every SDL build while src/platform/native/events.c defines
  it with FIX_B1131 only: the default SDL program did not link (fixed, called with FIX_B1131 only); with b2d40b32 alone
  fx1131s (FIX=all) failed - it presses Y expecting Use - which refactor-6v's Use back on Y set right.
- *Gates:* the lean gate (`make gates J=8`, after the merge of refactor-6v) with build/modular, modular-c, modular-fix,
  ref, ref3, test, test-fix, ow2*, dos, cache and gates/b4.json moved away and a dosbox-x that refuses first in PATH
  (it was not started): 23 rows PASS in 2337 s wall; test HOST 64 standalone 221 ok, 30 SKIP-HOST; test HOST 64 FIX
  standalone 226 ok, 41 FIX-DIFF, 2 FIX-FAIL (mem1), 27 SKIP-HOST; sdl-test standalone 64 (and san) unit ok, e2e 12 of
  12; FIX release and FIX e2e 22 of 22 with pad1 .. pad7; layout audit 703 objects - the verdicts per test equal to the
  runs on the DOS build.  `mutrec.py stale` 0 of 403 (it needs the DOS build: run with it present).

### 6.8 Summary of gates per step

| phase / step | a | a' | b | c' unit | d' integration | e |
|---|---|---|---|---|---|---|
| 0 infrastructure | x | | | first tests green on exact | save round trip green twice | |
| 1.1-1.3, 1.7-1.9 names, comments, fragments | x | | | | | |
| 1.4-1.6 constants, headers, types | x | | | | | |
| 1.10-1.12 writing tests | (sources untouched) | | | green on exact | green on exact | |
| 2 tree, exact configuration | x | | | green | green | |
| 2 tree, modular configuration | | | x | green | green | |
| 3.1 platform names, fake backend | | | x | x | x | |
| 3.2a handler split | | | x (untouched functions) | x (handler tests unchanged + direct calls) | | |
| 3.2b, 3.3, 3.6, 3.7, 3.12 structure | | | x (untouched functions) | x (helpers) | x | |
| 3.4, 3.5, 3.8, 3.9 function-local | | | x (untouched) | x | x | |
| 3.10, 3.11 state struct, UI out of rules | | | shrinking | x | x | |
| 4 stand-ins | | | | x | x | |
| 5 compilers, backends | | | | x | x | x |
| 6 improvements | | | | x (default off) | x (default off) | |

**The routine gate since lane 6.I** (the owner's decisions of 2026-12-11: enhancements for the SDL program only; one
compiler, 64 bits, one video backend, no DOS test runs; the all-switches run stays; the sanitizer build stays, beside the
plain rows; only the direct backend).  `make gates` runs the lean set of tools/refactor/gates.py (LEAN), stages one after
the other, the lanes of a stage side by side in directories of their own:
1. the static checks - `build` (the default DOS build with gate b and b4: the faithful DOS programs unchanged, about 5 s),
   names-check, fix-check, layers, `build IMPL=c` (the objects the native builds follow);
2. the 64-bit SDL direct program (build, layout audit, `sdl-test` - unit, contract, e2e -, `sdl-rt`, facts, standalone build,
   sdl-compare, ci-test, hardened standalone build and ci-test) | the 64-bit sanitizer build and its `sdl-test` | the native
   game suite (`build HOST`, `test HOST`; 64-bit, `BITS=64`, since the end of lane 6.I);
3. the DOS FIX build of the release set (a compile); 4. the release set's 64-bit SDL direct program (build, `sdl-test`, `sdl-rt`)
   | its hardened standalone build and ci-test;
5. the DOS FIX build of FIX=all; 6. FIX=all's 64-bit SDL direct program (build, `sdl-test`, `sdl-rt`) | the native suite with
   FIX=all.
`make gates FULL=1` is the complete matrix as before (every row of GATES, unchanged); `ONLY=` names rows of either list.
What the lean set compares: the SDL program's e2e scenarios against the fake runs of the same input (exit codes, files,
screens) and every program run against the DOS integration run's expected file (the reference build's, made by `make
goldens` under DOSBox-X - the original's behaviour); a FIX set's steps that tests/fix-expect.txt lists against the saved DOS
run of that FIX build (`make fix-goldens`).  What only FULL=1 runs: every DOS test run (the suite on the modular, reference,
PERTURB and IMPL=c builds, test-slow - the hardware-timed interrupt tests -, Open Watcom 2's build and suite, the FIX sets'
DOS suites), coverage-gate, phase4-check, cref, warn, host-test, the layout audits of the DOS, OW2 and 32-bit host builds,
the 32-bit host builds and suites (gcc, clang, the linear video), the audio-test row (ci-test runs the audio tests), the SDL
machine backend's rows, the 32-bit SDL direct rows (gcc, clang, FIX), the 64-bit clang rows, and the comparison of a FIX
set's e2e steps with a fresh DOS run.  `make gates-quick` follows the lean set: the static checks, the 64-bit SDL build with
its layout audit and unit tests, the facts, and the tests the changes reach run natively (`make test HOST=1`), no DOS run.

## 7. Decisions for the owner

Taken: **certification by unit and integration tests, not by emulated differential execution and session replay**
(appendix C records what that choice gives up). The remaining decisions, each with a recommendation:

1. **Two programs or one?** CODE.1 and CODE.2 share a library but nothing above it; CODE.1 is 54 game functions.
   *Recommendation:* keep two programs and the launcher contract through phase 4 (it is part of the observable
   behaviour: `CHARS`, exit codes); share the library as one source from phase 2; merge into one executable as a
   phase 5 backend decision, when the launcher is replaced anyway.
2. **How long does the byte-exact build live?** It is now also the source of every expected value. *Recommendation:*
   a live build configuration to the end of phase 2; from phase 3 built from the tag `phase2` by `make goldens`; no
   longer needed after phase 4. The cost is keeping the original compilers and the DOSBox-X build working until then.
3. **How far to rename before splitting?** *Recommendation:* completely (phase 1 exit), because renames cost
   nothing while gate a holds, and a split made with wrong names puts code in the wrong directory.
4. **Name mechanism.** Back-translation in the build (experiment 3) against same-length names (experiment 1)
   against accepting gate a' for CODE.2 (experiment 2). *Recommendation:* back-translation: free names, exact
   bytes, and the uninitialised names stay fitted without appearing in the sources.
5. **Are the assembler routines rewritten in C?** *Recommendation:* yes, a C reference for everything except AIL and
   the driver callback stub; the assembler stays as the DOS fast path and as the second implementation under the
   same unit tests (4.7).
6. **Video interface shape.** Planar primitives behind the platform interface (i) or a linear back buffer copied on
   flip (ii) (4.3). *Recommendation:* (i) in phase 3, (ii) as an option in phase 5. Note for the tests: under (i)
   the fake backend needs a model of the planes, or the engine's C reference blits; page CRCs are defined on the
   8-bit pixels read back, so they do not depend on the choice.
7. **Target compilers and platforms.** *Recommendation:* Open Watcom 2 / DOS first (smallest step, same dialect),
   then a 32-bit host build with the fake backend (makes the suite fast), then a modern backend, 64-bit last.
   Which modern platform layer (for example SDL) is open.
8. **Save compatibility.** Must saves of the original load for ever, and must new saves stay loadable by the
   original? *Recommendation:* read and write the original format bit-exactly as format version 0 (the round-trip
   tests depend on it); any new field goes into a versioned extension that the original ignores or a separate file.
9. **Bug policy.** *Recommendation:* 6.7 - default off, one switch each, own tests with hand-written expectations,
   never inside a lossless step.
10. **Fixture policy: which expected values go into the repository.** The game's data cannot be redistributed.
    *Recommendation:*
    - committed (`tests/golden/`): goldens of tests whose inputs are made in the test - synthetic vectors (LZSS, RLE,
      sprite sets, palettes), state fixtures built field by field, tables typed into the test, generator sequences;
    - local only (`tests/golden-local/`, ignored by git; `make goldens` creates them from the owner's game files and
      the exact build): everything whose input is a game file - resources, `LEVELS.DAT`, `OBJECTS.DAT`, `NPCS.DAT`,
      `INIT`, `COLORS`, sample saves - including CRC-only outputs. A CRC does not disclose the data, so committing
      CRC-only goldens keyed by the data file's SHA-1 would be possible and would let a fresh checkout verify itself
      against a matching game release; this is the open part of the decision. The conservative default is local.
    - never committed: copies or excerpts of game files, page dumps, level or save files.
    Consequence of "local": a contributor without the game files can run only the committed part of the suite, and
    CI needs the game files provided privately.
11. **How strict is the coverage gate?** *Recommendation:* strict for classes 1, 2 and 4-with-fake ("declared
    target of a passing test before the change"); for class 3 UI glue "reached by an integration test" with a note.
    Line or branch coverage is not measured by a tool in phases 0-4 (no such tool for the original compilers); the
    branch review of phase 4 is by hand. From phase 5 a host compiler's coverage tool can measure it.
12. **Interrupt-level code: tested, then split.** (Replaces the earlier "accept as untested, move only".) The
    handlers and the mouse callback get tests on unmodified code in phase 1 (5.8: software-fired, callback thunk,
    hardware-fired properties) and are split in step 3.2a into a hardware shell and a logic function, certified by
    those tests. Open points for the owner: (a) *how much of the shell may change later* - recommendation: nothing
    after 3.2a on the DOS backend; (b) *the preemption checklist* (93 shared objects) is a review, not a test -
    recommendation: accept, annotate it once in phase 1, re-review in 3.2a, and treat every multi-step entry as a
    candidate improvement for phase 6 (masking or an event queue), not as something to fix during lossless steps;
    (c) *slow tests* - the hardware-fired runs take 6 to 17 s each and assert ranges; recommendation: run them before
    tags, keep them out of the default `make test`; (d) *the sound library's timer* stays untested third-party code -
    recommendation: accept, with the smoke run as its only check.
13. **Dead and debug code** (unreferenced screenshot writer in `a373e7.asm`, the environment-variable start, the
    "LZW not active" path, 17 unreferenced variables). *Recommendation:* keep through phase 2 (they are bytes of the
    image), remove in phase 4 with a note; keep the debug start, it makes short test set-ups possible.
14. **Legal.** The repository is reverse-engineered source of a commercial game under an MIT licence file, without
    original binaries. The refactored source remains a derivative of the original program; nothing in this plan
    changes that. The test suite adds no game data under decision 10. AIL stays third-party code that is present
    only as transcribed assembler. This is a statement of fact for the owner's attention, not legal advice.

Taken by the owner on 2026-11-29 (phase 5): modern platform layer **SDL3**; music through an own XMIDI sequencer
with the **ymfm** OPL core (BSD), samples through an own VOC mixer, replacing AIL (decision 7 and the AIL risk of
6.6); **64-bit last** (decision 7); CODE.1 and CODE.2 **merged into one program** on the modern backend (decision
1); **DOS stays a supported target** (Open Watcom 2 under DOSBox-X in the gates). Not yet decided: C or assembler
as the default per target (decision 5; until decided the recommendation holds: C on new targets, assembler the DOS
fast path), the video shape on the modern backend (decision 6), the phase 6 fix list, save compatibility
(decision 8), pushing, CRC-only goldens (decision 10).

## 8. Pilot: LZSS unpacker + packed-blob loader + file access, test first

The smallest vertical cut that exists in both programs, crosses three layers, and takes one function from "tested
as found" to "rewritten and still green".

Code: `a1db80.asm` `FUN_0001db80` / `a476f0.asm` `FUN_00047700` (LZSS: 4096-byte ring pre-filled with 0xFE, start
0xFEE, flag bits LSB first, 1 = literal, match = 12-bit position + 4-bit length + 3); its byte source
`FUN_00017360` / `FUN_0003f9e4` (1 KB buffered reader on the current file) and sink `FUN_0001738c` /
`FUN_0003fa30`; the start function `FUN_0001746c` / `FUN_0003fb04`; the type 6 / 7 resource loader `m1e190.c` /
`m47590.c` (u16 unpacked size + LZSS stream); the file wrappers `m161c0.c` / `m411e0.c` it reads through. About 12
functions per program. Game data to test with: `RES3` and `RES4` hold only such resources.

| step | what | gate | expected turnaround |
|---|---|---|---|
| 1 | Framework: `tests/t.h`, `tests/t.c`; `make test` / `make goldens` from `testexe.py`; move `tests/proto/t_lzss.c` onto it; move its compressor to the host (a Python generator writes the vectors as a C table) so the DOS run only unpacks | a (`make` unchanged) | DOSBox-X run about 2 s instead of 14.6 s (estimate) |
| 2 | Unit tests on the **unmodified** objects, both programs. (a) unpacker `A476F0.OBJ` / `A1DB80.OBJ` with fake source and sink: the 21 vectors of experiment 17 plus: every match length 3..18 at every ring alignment that wraps position 0xFFF, matches that read the 0xFE fill, a match overlapping its own output by 1..17, input ending inside a flag group / inside a match pair, sink raising "done" in the middle of a match, output sizes 0, 1, 4095, 4096, 4097; golden = output CRC, source calls, sink calls per case. (b) stream reader `FUN_0003f96c`.. of `M3F960.OBJ` with a fake `read` (class 3 -> testable with one fake): buffer refills at 1 KB boundaries, short reads, end of file. (c) strip merge `FUN_0001dc90` on synthetic one-row frames | goldens captured from the exact build; committed (synthetic) | 1.5 s per test executable; `make goldens` once |
| 3 | Local-data unit test: unpack every type 6 / 7 entry of `RES3` and `RES4` through loader + stream + unpacker objects with the real file wrappers; golden = per entry: unpacked size, CRC, number of `read` calls | local golden, keyed by the SHA-1 of `RES3` / `RES4` | a few seconds (5.2 MB + 2.0 MB read under emulation; not measured) |
| 4 | Integration test (needs the fakes of 0.9): the game's own start-up with the configuration block, `FUN_0003f29c` (resource get) for every entry of `RES3` / `RES4` through the cache, with a memory limit that forces eviction; golden = CRC per entry and the order of evictions | local golden; printed twice identical before acceptance | start-up + run: tens of seconds (not measured) |
| 5 | Names and comments for the 12 + 12 functions, their locals, the stream state variables (symbol database + back-translation); `docs/formats/res-packed.md`; `covers:` lines in the tests | a; tests green | `make` 70 s |
| 6 | Fragments and tree: `src/res/lzss.asm` (from the two assembler twins: check that their text is equal after naming, else keep two), `src/res/stream.c`, `src/res/packed.c`, `src/platform/dos/file.c`; exact configuration from fragment lists; modular configuration with these as separate objects | a (`make exact`); b (`lediff.py`: all functions equivalent, the moved ones "at another address"); tests green on both configurations | 70 s + tests |
| 7 | C reference `src/res/lzss.c` with the interface of 4.4, compiled with the original compiler into the modular build in place of the assembler | c': the unit tests of step 2 (a) and 3 with unchanged goldens; b for every other function | 1.5 s per iteration while writing it |
| 8 | The loader calls the unpacker through a function pointer pair instead of the fixed globals; loader and stream reader call `pf_file_read` / `pf_file_seek` | c' (steps 2 b, 3), d' (step 4); b for the wrappers (renamed only) | as above |
| 9 | Host build: compile `lzss.c`, `stream.c`, `packed.c`, the tests and a small file backend with gcc or clang; run the committed and the local goldens natively | e, for this slice | under a second |
| 10 | Write down what each step cost and what broke; adjust sections 5 and 6 | - | - |

Exit: tag `pilot`; both programs load packed resources through `res/` and `platform/` code in the modular build;
the exact build still gives both SHA-1 values; the suite has about 8 test executables, all green on exact, modular
and (for the slice) the host; the coverage report shows the 24 functions "tested".

What the pilot will tell: the real cost of writing fakes for a start-up (step 4); whether goldens survive the move
from DOSBox-X to the host (step 9: integer widths, `char` signedness, struct packing in the test code itself);
how many vectors it takes before a deliberate fault in the C unpacker is caught (step 7, break-it-once).

## 9. Not verified

- **Pre-refactor integration tests** (5.6): built and run (0.9) - both programs start, run and exit with the timer /
  keyboard and mouse modules replaced and no interrupt hooked; the emulated VGA is read back headless; two runs
  give identical results. Phase 1 (1.12): scripted play beyond the start - all levels, all resources, movement,
  inventory, rest, save and load menus, a monster moved onto the party with melee and a spell, the cinematics -
  each run twice with identical results, and the functions that ran measured. Not tried: a world step count instead
  of main-loop iterations; the automap and other loops that wait only on the interrupt-filled click ring (the
  polling fakes cannot reach them); a real encounter (the moved monster does not hit back within 120 iterations:
  not read why); dialogue `FUN_00026524` (argument range unknown); CODE.1 creation paths other than chars1's;
  the request log of the sound entry points; the sample level file's automap difference (5.6) is not explained.
  The `res` CRCs included the heap pointer of the font blocks (valid while the code was byte-identical); since the
  3.9a merge a font block is hashed without it, through the sprite set it points to.
- **Unit test mechanism**: in `make test` (0.7): 18 test runs in two sessions per program, 22 s, all bound; a class 2
  test in CODE.2 with other modules' state as data stubs (`t_drop.c`). Not tried: a test linking several large
  modules. `init=` is exercised by test `init` (phase 1).
- **Twin table** (`docs/refactor/twins.csv`): function pairs come from an alignment of sizes, data pairs from
  position; 5 module pairs were exercised by a test, and only the symbols those tests name are confirmed (about
  70 of 401 rows; after 0.11, 85 of the 361 paired rows are named by a twin test, `make coverage`). 13 functions have no partner in the table (in `m184d0`, `m1be70`, `a19ca0`, `a1db80`, `m1e190`
  and their twins); whether each is really program-specific was not read. Data rows of pairs whose object lists
  differ in length (`m164b0` / `m390d0`: 17 more objects in CODE.2) are unreliable beyond the first mismatch.
- **Why the 9.5 extender ends a program at `int 8`** was not investigated (the vector-fired form works there; the
  instruction works under the 10.0a extender and under the game's loader). Tests avoid it by running bound.
- **CODE.1 whole-program test**: the relinked program creates `CHARS` byte-identically on every run (0.9, `chars1`);
  the title is not skipped but ends on time, which the virtual clock makes fast. Mouse input from outside the
  emulator was not searched further - the fakes make it unnecessary. The start-up seed is pinned by the launcher;
  nothing reads `rand` before the roll screen reseeds (read in the source, not shown by a test).
- **Testability classes** (5.7) come from the textual call graph: calls through function pointers are missing
  (state tables, hooks), so some class 1 / 2 functions may reach hardware after all; conversely a function is class
  3 if *any* path reaches hardware, even one a test would never take. The assembler classification is weak. The
  counts are an estimate of effort, not a guarantee per function.
- **What tests do not cover**, by construction: behaviour nobody wrote a test for; a handler preempting other code
  (replaced by the review checklist of 5.8); the sound library's own timer handler; the real mouse driver's timing;
  sound as heard. Appendix C.
- **Interrupt-level tests** (5.8): run for both programs, the divide-error handler and the two C mouse handlers
  included (0.11). Not run: the mouse install call checked against the emulator's driver. The CODE.1 `auto` run typed eight keys and saw seven inside its 4 s window.
  The sound-quiet check used zero arguments only. The controller command D2h and `AUTOTYPE` were verified on
  DOSBox-X 2026.10.01; another emulator or version may differ. The write / read columns of `isr_shared.csv` are a
  text heuristic, and its handler context comes from the textual call graph (the mouse callback's tree is cut at
  the resource manager).
- **Running the game headless** (CD image mounted, no display) was not tried; the smoke run of 5.9 is a proposal.
- **Build side of phase 0** (5.2): the alignment rule finds padding behind items that a relocation points to; a
  constant nobody references (none is known) or padding behind a non-string item would not be listed. The 680-name
  trial and the fragment trial were one run each; `m26810.c` was in the rename trial (its names translated back,
  so its text was the original) but was not cut into fragments. `lediff.py`'s LPUBDEF extents were exercised on
  CODE.2's one LPUBDEF record only; static functions without one stay inside the extent of the public symbol ahead
  of them.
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

(The table with the words not to use is in `names/README.md`.)

member (one of the four party records, `struct PC`, 0x248 bytes) · monster (`MONR`, 22 bytes, 100) · fixture / door
(`OBJR`, 450) · floor item (`OBJR`, 300) · missile (`OBJR`, 150) · cell (map word; bit 6 in view, bit 10 seen) ·
column record (`struct COL`, 28 bytes, one per screen column) · draw list (sorted sprites of one page) · quest flag
(256 bits) · raw tick (18.2 Hz counter) · game clock (ticks while the game runs; 0x438 per game hour, `CLOCK_TICKS_PER_HOUR`; a rest minute advances it by a whole hour) · page (one of two
VGA pages) · resource (entry of a `RESn` file) · trigger script (26 bytes, 5-byte operations) · dialogue script
(interpreter of `m23f70.c`) · item type (`OBJECTS.DAT` record) · monster type (`NPCS.DAT` record).

### B.2 Names

The names are in the symbol database `names/CODE1.csv`, `names/CODE2.csv` (`new`, with `confidence`, `area`,
`evidence` and a one-line `summary` per symbol); the scheme, the area words and the vocabulary of B.1 in full are in
`names/README.md`; the decisions of the consolidation (tasks 1.1, 1.2) in `docs/refactor/naming-review.md`. The
selection that stood here seeded the database in 0.2 and is in the git history (tag `phase0`).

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

## Appendix C. Considered and not chosen

The first version of this plan certified phases 3 and later with two mechanisms that the owner decided against in
favour of unit and integration tests. They are recorded here with what they would have covered, so that the
difference is known.

**C.1 Differential execution of one function under an emulator.** Load the exact image and the candidate image in
two emulator instances (Unicorn), put the same memory snapshot of a running game under both (data layout kept
identical; snapshots taken from DOSBox-X), call the old and the new function with the same arguments, intercept
port I/O, interrupts and outgoing calls, and compare return value, every written byte per symbol, and the trace of
calls and port writes. Inputs: arguments recorded in play sessions, generated arguments for pure functions.

**C.2 Record / replay of whole sessions.** A reference build with a virtual clock and recorded input (only the
platform-facing functions replaced, the rest byte-equivalent to the original), replayed against each refactored
build; per frame the CRC of page and palette, the audio commands, the files written, and periodically the CRC of
the game state objects; equal logs = equivalent on that session.

**Reason not chosen:** owner preference for a conventional test suite - tests are readable, live in the repository,
name what they check, run in seconds per function, and remain the regression suite for later development, whereas
the harness and the replay corpus are special-purpose infrastructure that would be discarded after the refactoring.

**What they would have covered that tests do not:**
- *Behaviour nobody wrote a test for.* Differential execution compares everything a function writes on real game
  states without anyone deciding what to look at; replay exercises every function a play session reaches,
  including paths the author of a test would not think of. A characterisation test covers the inputs its author
  chose and compares the outputs its author printed.
- *Realistic state.* Snapshots and sessions bring states that occur in play (a party mid-dungeon with effects
  running); fixtures are constructed and tend to be simpler than reality.
- *Sequencing across the whole program*: the order of generator use, of drawing and of state changes over
  thousands of frames. Integration tests cover the sequences they script (tens of frames).
- Neither mechanism would have covered preemption by interrupt handlers either; that gap is the same in both
  approaches and is handled by the checklist of 5.8.

**What the chosen approach covers better:** boundary cases that never occur in a recorded session; a precise
statement of what each function is supposed to do, which survives the refactoring; fast turnaround while rewriting
a function; independence from emulator determinism.

**Mitigations kept in the plan:** gate b's allow-list (everything not deliberately changed is proven byte-equal,
so tests only carry the changed functions) through phase 3; goldens taken from the original code rather than
written by hand; local-data tests over *all* game files of a kind (every level, every resource, every item id),
which approximate "realistic state" for the format and table code; whole-frame integration tests with a pinned
generator for the sequencing steps (3.6, 3.7); the break-it-once check; the smoke run. If a class of faults slips
through in the pilot or in phase 3, C.1 for single functions is the cheaper of the two to add later: it needs no
session corpus, only the exact image and a memory dump.
