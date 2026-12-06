# Portability probe (phase 5, early): how far the tree is from a native host build

Status 2026-11-20, tree of branch `refactor` at 6492e96 (phases 3 / 4 not finished). No file under `src/`, `include/`,
`link/`, `names/` or `tests/` (except the new `tests/host.txt`) was changed: everything below is measured on the
sources as they are, with shims on the command line. Tools: `tools/port/probe.py` (compile-only pass, writes
`docs/refactor/port-probe.csv`), `tools/port/hosttest.py` (`make host-test`: native build and run of unit tests),
`tools/port/compat.h`, `tools/port/include/*.h` (shims of the Watcom / DOS headers), `tools/port/host/dosshim.c`.

## 1. Compilers on this machine

| compiler | version | 32-bit target | used for |
|---|---|---|---|
| gcc | 16.2.1 | `-m32` works (32-bit glibc headers and libraries present): compiles, links, runs | syntax pass, host build i386 and x86-64 |
| clang | 23.1.4 | `-m32` works | syntax pass |
| Open Watcom 2 (`/opt/watcom`, `binl64/wcc386`, `owcc`, `wcl386`) | 2.0 | `-bt=dos` (own DOS headers), `-bt=linux` libraries present | syntax pass (DOS target); since lane 5.A also the build configuration `make OW2=1` (compile, assemble, link; section 8) |

Nothing was installed. The original compilers (9.5b, 10.0a) run only under DOSBox-X, as before.

## 2. Syntax pass (`tools/port/probe.py`)

Units: every C file of `src/` once per program it has a region for - the text the modular build compiles (names
translated back, headers translated): 145 files, **189 units** (core 6, platform/dos 21, platform/fake 4, res 23,
engine 71, game 57, app 6, thirdparty 1). Configurations:

| configuration | what it adds | ok | warn | error |
|---|---|---|---|---|
| `ow2-dos-default` | OW2 `wcc386 -3s -bt=dos`, its own default packing | 145 | 0 | 44 |
| `ow2-dos` | the same with `-zp1` | 146 | 0 | 43 |
| `gcc32-raw` | `gcc -m32 -std=gnu89 -fsyntax-only`, nothing else | 53 | 0 | 136 |
| `gcc32` | + `-include tools/port/compat.h`, shim headers, `-fpack-struct=1` | 92 | 3 | 94 |
| `gcc32-rec` | + `-include records.h` | 129 | 11 | 49 |
| `clang32` | as `gcc32` with clang | 92 | 3 | 94 |
| `gcc64` | as `gcc32-rec` with `-m64` (+ `-Wpointer-to-int-cast -Wint-to-pointer-cast`) | 119 | 19 | 51 |

What remains after the command-line neutralisation (`gcc32-rec`), units with an error by first error class:

| first error class | units | core | pf/dos | pf/fake | res | engine | game | app | thirdparty |
|---|---|---|---|---|---|---|---|---|---|
| multi-type (one symbol declared with two types in one translation unit) | 37 | 0 | 2 | 0 | 6 | 14 | 13 | 2 | 0 |
| incomplete-array (array of a struct type that is not defined at that point) | 12 | 0 | 0 | 0 | 0 | 6 | 6 | 0 | 0 |

All diagnostics of `gcc32-rec`: multi-type 76 errors in 39 units (27 distinct symbols), incomplete-array 14 in 12;
warnings of counted classes: int / pointer conversion 79 in 11 units, incompatible pointer types 74 in 5, implicit
declaration 12 in 11. `gcc64` adds pointer / integer size casts: 139 warnings in 30 units (menu.c 33, sprite.c 15,
save.c 13, cast.c 11, book.c 10, lx.c 6, resfile.c 6, mem.c 6, automap.c 6, ...), and 3 record size checks fail
(`container_type`, `automap_notes`: structs that hold a pointer).

`gcc32-raw` (no shims) fails first on: incomplete-array 67, `__far` / `__interrupt` 59, a DOS header 9, multi-type 1;
1098 diagnostics are `__far` / `__interrupt` alone. What the command line neutralises:

- `__far`, `__near`, `__interrupt`, `__huge`, calling-convention keywords: empty macros (compat.h);
- the DOS headers `<dos.h>`, `<i86.h>`, `<conio.h>`, `<io.h>`, `<direct.h>`, `<process.h>`, `<malloc.h>`: shims with
  Watcom's structure layouts (`union REGS`, `struct find_t` packed); `int386`, `intdos`, `_dos_*`, port I/O, `delay` /
  `sound`, `spawnl`, `itoa` / `ltoa`, `filelength`, `tell`, one-argument `mkdir`, `_memmax`, `stdprn`, `_argc` / `_argv`
  in dosshim.c (hardware calls are counted no-ops);
- `creat` and `open` with Watcom's flag values (`include/pfcodes.h`: 0x200 is O_BINARY under Watcom, O_TRUNC on
  Linux): renamed to wrappers that map the bits;
- **packing**: Watcom 9.5b / 10.0a lay out structures with byte packing by default (`-zp1`), and the sources rely on it
  outside their 96 `#pragma pack(1)` regions (OW2's default fails 7 record size checks of `include/sizes.h`; with
  `-zp1` all pass). Host: `-fpack-struct=1`, with the host C library's headers pre-included at natural packing;
- 64-bit: the sources' own declarations of `memset` / `memcpy` / `memmove` / `strlen` / `read` / `write` with a 32-bit
  size_t (128 declaration lines in 49 files) are renamed to wrappers;
- `#pragma aux` (register lists, `aborts`), `#pragma intrinsic`: ignored by gcc; the 20 inline machine-code pragmas
  (`#pragma aux NAME = bytes`, 7 files) declare functions that the host must supply: dosshim.c has stand-ins for 15
  of their 16 functions (interrupt flag pair, mouse / video / DOS calls); `scaler_call` (raycast.c, sprscale.c: calls x86 code held as
  data in `SINTAB`) has none.

OW2 (same dialect): the 43 units that fail are all multi-type (38 first errors: "Inconsistent return type",
"Type ... does not agree with previous definition" - warnings under 10.0a, errors under OW2) and pointer type
mismatches (5, `volatile union REGS *` passed to `int386` in platform/dos/mem.c among them).

## 3. First rung: native unit tests (`make host-test`)

`tools/port/hosttest.py` builds a unit test as `testrun.py` does for the modular configuration with the C references
(IMPL=c), but with gcc into a native i386 executable, and compares its output with the same expected file. Game
sources: `-m32 -std=gnu89 -fpermissive -O1 -fwrapv -fno-strict-aliasing -fpack-struct=1`, `-funsigned-char` (Watcom's
default) or `-fsigned-char` for modules compiled `-j`; assembler objects are not built (their C references are; the
assembler's data become data stubs initialised from the reference image); stubs, stub numbering and the region table
as `testrun.py` makes them. Needs `make IMPL=c` and `make reference` (object lists, map sizes, image bytes).

Every unit test of the manifest that is not `slow`, both programs (184 units):

| configuration | ok | DIFF | FAIL | BUILD-FAIL | SKIP |
|---|---|---|---|---|---|
| i386 (`gcc -m32`, no-pie) | **56** | 13 | 18 | 73 | 24 |

`tests/host.txt` lists the 56 (47 tests): dice, mhand2, init, mhand1, lzss (1,2), pal (1,2), onmse1, onmse2, mapq,
party2, misc2c, mlib2 (2), sintab, fmt1, cdm2, clock1, story1, items2, hnd1, hnd2, inter, ldrs (1,2), shade, pal2 (1,2),
story, mirr1, mirr2, mon2, tgt1, tgt2, som1, som2, pbf1, pbf2, items3, main1, lx1, scale1, ldrs1, rng1 (1,2),
rng2 (1,2), hooks1, hooks2, hooks3 / 3e / 3f (1,2), hooks4. `make host-test`: 56 ok in about 40 s, twice with the same
result. Among them the pure layers the probe aimed at: core rng, res lzss / record and save and level codecs (fmt1) /
sintab / packed loaders, the step 3.11 rule files (target.c, damage.c, mirror.c, hands.c, boost.c, memtgt.c), and the C
references lzss.c and scaleblt.c. Not among them: trigops.c (trig2: incomplete array `struct CELL` in trigger.c),
vmath.c / sprscale.c (vmath, vsprite, move2: `scaler_call`), floor.c (the driver writes to 0xa0000).

Update, tree of `refactor` at afebcbb (after steps 3.10 - 3.14): step 3.10's state objects had left `make host-test` at 0
(53 link errors `undefined: t_views`, 3 tests without `state.h`). hosttest.py now generates what testrun.py generates for
the modular configuration: the state objects with a label per member under the original name (in STUBDATA.s), the views
of tests/t.c (`t_views`, `t_viewkey`, the region and stub-region views by testrun's rules), `state.h` in the include
directory, and it leaves the state objects' definition files out of the phase 3 objects it adds. `--all`: **61 ok**,
15 DIFF, 17 FAIL, 69 BUILD-FAIL, 24 SKIP; the 56 of the list pass again, and 5 more are now in tests/host.txt: script,
trig2, mfix (CODE.2; mfix's long read now lands in the state object), svc (1,2). `make host-test`: 61 ok in about 50 s,
twice the same. `--gaps` (new): 16 filler bytes between two data stubs that do not touch in the program; on the list it
changes only init (its line that prints the stub generator's packing, by design) - and it caught items3 before its fix
(B210).

Update, tree of `refactor-int` at 3f3a06b (after the stand-in wave, lanes 4.S1 - 4.S18; lane 4.X2): `--all`: **83 ok**,
25 DIFF, 27 FAIL, 37 BUILD-FAIL, 21 SKIP (193 units; with GAMEDIR set). The 64 of the list pass, and 18 more, each ok in
seven runs, are now in tests/host.txt: dice1, chgen1, chgen3, gfx (CODE.1), kbd2 (1,2; the cross-object view of irq.c
is gone), view, view2, cdm1, ldr1, text, front1, front2, decal, fmw, cstory, cred1, vscene (CODE.2); sprdat CODE.2 is ok
too but a data test (not listed: `make host-test` runs without GAMEDIR). `make host-test`: 82 ok in about 80 s.
hosttest.py now also lays out `span=` ranges (filler between the stubs, as testrun.py) and builds the `stubcrc`
line (tests/tstub.c). What blocks the rest now (`hosttest.py --all -v`):

| verdict | units | cause |
|---|---|---|
| BUILD-FAIL | 10 | a game source does not compile: conflicting declarations - `FUN_00017868` in sprite.c (CODE.1: mlib1, strm, sprdat, text, text1), `eng_mem_alloc` in automap.c (amap1 - amap4), `res_file_seek` in load.c (lev1) |
| BUILD-FAIL | 15 | test-side C (unchanged): `t_fk13a78.c` calls a function pointer with 7 arguments, declared with 6 (opts1, spbk1, ui1, rest1, svgame1, svgame3, svgame4); `fchgen.c` `static put` after a non-static declaration (chgen2, chgen4 - 6, sted1, chfin); `t_mem1.c` defines `int386` with `const` (mem1, 2) |
| BUILD-FAIL | 12 | no host function: `_harderr` (mres, mdraw, res2: 1,2; sys1), `pixcall` (vgapx1, vgapx2), the mouse callback glue of a373e7 (misc: `__GETDS`, `cb_*`), `t_flags` (queue 1,2: a test-side object the host build does not make) |
| SKIP | 21 | an assembler fixture of tests/fix (WASM syntax), as before |
| FAIL | 14 | absolute DOS addresses, as before: vga1 - vga5 (both programs), scale, vsprite, floor (0xa0000 / scaler code); mlib2 CODE.1 (the `ms_status` pragma: the wait loop never ends) |
| FAIL | 13 | a signal, not classified one by one: drop, sndq (1,2: the zero data stub read), comb (SIGFPE), ac, mlib1 CODE.2, comb2, dlg2, inv2, strm CODE.2, sys2 (1,2), inter2 (B139: the scan past the table) |
| DIFF | 9 | DOS service stood in or the library heap, as before: mouse3 (1,2), pfile (1,2), prn1, prn2, mou3, hud2, cursor CODE.1 |
| DIFF | 3 | unspecified evaluation order in drivers (two generator calls in one expression): spb1, spb2, items |
| DIFF | 13 | not classified one by one (outputs differ in places): roll1, sted2 (CODE.1); spells, trig1 (its last CRC line), fmt2, dlg1, cine, inv1, mon1, gfx, spanel, move2, vdraw (CODE.2) |

Why the others did not pass (tree at afebcbb):

| verdict | units | cause |
|---|---|---|
| BUILD-FAIL | 66 | a game source does not compile: multi-type 39 (+13 with a test-side error as well), incomplete array 14 |
| BUILD-FAIL | 15 | test-side C: `t_fk13a78.c` calls a function pointer with 7 arguments, declared with 6 (7 tests); `fchgen.c` `static put` after a non-static declaration (6); `t_mem1.c` defines `int386` with `const` (2) |
| BUILD-FAIL | 5 | no host function: `scaler_call` (SINTAB code blobs, 3), `pixcall` (inline machine code in a driver, 2) |
| SKIP | 21 | the test links an assembler fixture of `tests/fix` (WASM syntax) |
| SKIP | 3 | data test (with GAMEDIR set: sprdat and fmt2 are BUILD-FAIL, multi-type) |
| FAIL | 13 | absolute DOS addresses: the VGA window 0xa0000 in the C reference `vram_clear` (vga_modex.c: vga1-5 both programs, scale) and in the drivers t_floor.c and tests/vgat.c (floor, misc); the BIOS tick 0x46c (draw.c, gfx) |
| FAIL | 5 | sndq: reads through a zero data stub (address 0 is readable under DOS/4GW); inter2: original defect B139 (scan runs past the table into unmapped memory); mfix: the driver's case reads 399 x 22 bytes past its 6-record array (passes without ASLR); mlib2 CODE.1: the CODE.1 `ms_status` pragma stores into its caller's frame, the host stand-in cannot, the wait loop never ends |
| DIFF | 4 | unspecified evaluation order in test drivers: two generator calls in one expression (`t_mon1.c`, `spbcase.c` for spb1 / spb2, `t_items.c`): gcc evaluates the other operand first, the inputs differ |
| DIFF | 1 | kbd2 CODE.2: cross-object view `((int *)((char *)&g_kbd_key + 0x1e))[key]` (irq.c): the table is found by the distance between two objects in the DOS layout |
| DIFF | 6 | DOS service stood in: mouse3 (DPMI DOS memory), pfile (find-first), prn1 / prn2 (printer status), mou3, hud2 (inline-asm stand-ins; hud2 not fully explained: one extra frame call for one case) |
| DIFF | 2 | cursor CODE.1, mem1 CODE.1 (heap block header contents: the library heap) |

64-bit, on the 56 of `tests/host.txt` (`--m64`):

| configuration | ok | DIFF | FAIL | BUILD-FAIL |
|---|---|---|---|---|
| x86-64, no-pie | 16 | 30 | 4 | 6 |
| x86-64, no-pie, test side with a 32-bit `long` (`--long32`) | **43** | 2 | 5 | 6 |
| x86-64, pie, `--long32` | 41 | 1 | 8 | 6 |

- The test framework itself assumes a 32-bit `long`: `t_crc` (`~c` on an `unsigned long`) and the drivers' generator
  states; without `--long32` every CRC line differs (30 DIFF). `--long32` (`#define long int` for the test-side files)
  is a measuring aid: it makes `%ld` print an `int` (hooks2's 2 DIFF lines).
- BUILD-FAIL 6: the record size check of `struct container_type` (holds a pointer) in main_data.c of CODE.2.
- FAIL / DIFF: pointers passed or stored as `int` - stack addresses (interact.c `FUN_000307e8` out parameters), a
  buffer pointer through an int parameter (fmt1), table pointers in sintab, a `%s` argument (items2 / items3); lx1:
  the LX loader writes 32-bit fixup addresses into the image. With `-no-pie` static data and the heap lie below 4 GB,
  so a pointer in an `int` survives where it is not on the stack; with PIE also pal2 fails (static table address).

## 4. Blockers, by count

What a source change must remove (phase 4 or the start of phase 5), counted on this tree:

| # | construct | count | layers (units / files) | blocks |
|---|---|---|---|---|
| 1 | multi-type symbols inside one translation unit (the fragments of the original modules declare the same function or object with other types: `FUN_000171c8`, `FUN_0004104c`, `DAT_00056420`, `FUN_0003f29c`, ... 27 symbols) | 76 errors, 39 units | engine 14, game 13, res 6, pf/dos 2, app 2 (first error) | gcc, clang, OW2; 52 of the 73 host BUILD-FAILs |
| 2 | arrays of an undefined struct type: headers declaring `extern struct view_column g_view_columns[256]` (and `party_member`, `container_type`) without including records.h; file-local structs used in an array before their definition (`KD`, `SD`, `DE`, `TM`, `CELL`, `monster_view`, `monster_rec`, `floor_item_view`) | 83 units (12 with records.h forced in) | engine, game | gcc, clang (Watcom accepts) |
| 3 | reliance on default byte packing (`-zp1`) outside `#pragma pack(1)` | 7 record checks fail under OW2's default; all structs | include/, all | every non-Watcom compiler without an extra flag |
| 4 | Watcom `open()` flag values written as numbers (`include/pfcodes.h` `OPEN_READ_BINARY 0x200`) | 2 constants | platform/dos | any host C library (O_TRUNC) |
| 5 | inline machine-code pragmas | 20 in 7 files | pf/dos 16 (mouse.c, file.c, services.c, vga_modex.c), engine 4 (queue.c, raycast.c, sprscale.c) | gcc / clang (no definition); `scaler_call` also needs the SINTAB code blobs replaced by the C column scaler |
| 6 | absolute DOS addresses (0xa0000, 0x46c) | 3 source files (vga_modex.c, draw.c, file.c), 12 test files | platform/dos, engine | any protected-memory host |
| 7 | cross-object views (address of one object + offset reaching another) | 15 `(char *)&X + 0xNN` lines in 7 files; 260 view-class STANDIN marks (tools/refactor/standins.py) | game, app, pf/dos | layout-dependent results (kbd2) |
| 8 | pointers in `int` (parameters, record fields) | 139 cast warnings in 30 units; `container_type`, `automap_notes` | game (menu.c, save.c, cast.c, book.c), res (sprite.c, resfile.c), thirdparty (lx.c) | 64-bit |
| 9 | own declarations of C library functions with Watcom's size_t | 128 declaration lines, 49 files | all layers | 64-bit (renamed by compat.h) |
| 10 | `__far` / `__interrupt` / DOS headers / `int386` / `_dos_*` / port I/O | 270 lines in 33 files | pf/dos, pf/fake, engine (DOS headers in 16 engine files) | non-DOS (neutralised by shims; must leave everything above platform for a real backend) |

Test side (not game code, but the suite must be portable too): unspecified evaluation order of generator calls (3
drivers / case files seen), `t.c` and the drivers' 32-bit `long`, 21 tests that need an assembler fixture,
`t_fk13a78.c` (argument count), `fchgen.c` (`static` redeclaration), `t_mem1.c` (`const` in `int386`), drivers and
`tests/vgat.c` writing to 0xa0000.

## 5. What phase 4 must deliver for phase 5 to proceed

1. One declaration per symbol (items 1, 9): this is already the phase 4 row "411 multi-type symbols"; the 27 that clash
   inside one file are the ones that block every other compiler and should go first.
2. Headers that are self-contained (item 2): every header that names a struct in an array includes the struct's
   header; file-local structs defined before use.
3. Explicit packing (item 3): `#pragma pack(1)` (or a `PACKED` macro) around every file-format record and nothing
   relying on `-zp1`; the record size checks stay.
4. No numeric library constants (item 4): `O_RDONLY | O_BINARY` from `<fcntl.h>` (or the platform interface).
5. Inline machine code only in `platform/dos` behind `pf_*` functions (item 5); the engine's `input_irq_off` pair and
   `scaler_call` replaced (the C column scaler of REFACTOR.md 4.7 removes the SINTAB blobs).
6. No absolute address outside `platform/dos` (item 6): the C reference of `vram_clear` and `rng_seed_from_ticks` /
   `pf_boot_ticks` read through the platform interface.
7. Views (item 7) replaced by members, as phase 4 plans.
8. Tests: evaluation order made explicit in the three drivers (one generator call per statement), a 32-bit type for
   CRCs in t.c (`unsigned int` or `uint32_t`), C versions of the asm fixtures or a way to skip them on a host.

## 6. Recommended ladder for phase 5

1. **OW2, DOS target, `-zp1`, suite under DOSBox-X** (5.10 row 1): done by lane 5.A (section 8). At this probe 146 of 189
   units compiled; phase 4 removed the 43 failures (items 1 and the `volatile` / pointer mismatches).
2. **gcc / clang `-m32` on the host with the fake backend and dosshim** (this probe's rung): 56 unit tests pass natively
   in 40 s today; items 1-2 open most of the rest, items 5-6 the drawing and VGA tests. Then the integration runs
   (`backend=fake`) natively - not tried here (they need the whole program, items 1-8).
3. **x86-64**: 43 of the 56 pass with a 32-bit test-side `long`; item 8 and the framework's `long` are what is left on
   that set; `-no-pie` hides pointer truncation of static and heap addresses, so the gate should run with PIE.
4. **A real backend** (video surface, input, audio replacing AIL with an XMIDI player and a VOC mixer, files).

## 7. Open decisions for the owner

- **Backend library**: SDL2 / SDL3 (zlib licence; video, input, audio in one dependency) or a smaller set (e.g. a
  window/input library plus a separate audio library); the XMIDI / VOC playback code to write or take (licence).
- **Host compiler of record**: gcc and/or clang as the gate e compiler; whether OW2 (DOS) stays a gate after phase 5.
- **Data model**: keep the program ILP32-clean only (i386 host as the supported native target) or require LP64
  (item 8 everywhere, saved formats serialised field by field as step 3.5 prepared).
- **Test-side portability**: may the drivers be edited for evaluation order and `long` (they are the source of the
  expected values; their output must not change on the reference), and what replaces the 21 WASM fixtures.
- **Absolute addresses in tests**: map a model of the VGA window for host tests, or drop such tests from the host set.
- **Where the shims live**: `tools/port/` (probe only, as now) or a real `src/platform/host/` backend in phase 5.

## 8. Update, lane 5.A (phase 5 step 1, tree of `refactor-5a` from tag `phase4`): the Open Watcom 2 configuration

`make OW2=1` builds both programs with Open Watcom 2's native Linux tools (tools/ow2.py; build.cfg `WATCOM2`): every C
file of link/modular/<PROG>/order.txt with its own options plus `-bt=dos -zp1` (the original compilers' target and
packing), the 12 assembler files with OW2's wasm, linked by OW2's wlink with OW2's `clib3s.lib` in place of the
original library modules, bound with the DOS/4GW Professional loader; output build/ow2/.  Native: the whole build
takes seconds.  `make test OW2=1` / `make test-slow OW2=1` build every test program the same way (the runner's DOS
batch lines are run on the host by tools/ow2.py) and run it under DOSBox-X against the committed expected files.
What the step found (details in docs/REFACTOR.md 6.6 "Status: 5.A"):

- compiling: no error in any unit (the probe's 43 were gone with phase 4); assembling: OW2's wasm refuses `repne movsb`
  (one line of ail.asm, now the same bytes as `db`) and puts a `CS:` prefix on every access to a code label under
  `assume ds:DGROUP` (the self-modifying blitters: a write through CS faults), where WASM 10.0a used DS: the eight
  assembler files with such an `assume` say `assume ds:FLAT` under `ifdef OW2_WASM` (tools/ow2.py defines it), and the
  objects are then byte-identical to 10.0a's but for 24 register-to-register moves of ail.asm that OW2 encodes with the
  other opcode direction (same instructions);
- linking: OW2's wlink puts the LE header at the stub's size rounded to 16; the build moves it back behind the stub
  (ow2.le_at) as the original's wlink lays it out, so that the loader binds as before;
- tests: 228 of 234 test runs pass (unit 211, integration 19, the slow interrupt tests 4); 6 are listed in tests/ow2-skip.txt
  with their reason (expected values that hold a layout, a register or the C library's heap rounding of the original
  build); one original defect pinned (B1063).

## 9. Update, lane 5.C (phase 5 step 2, branch `refactor-5c` from 74d6f12): the host configuration

`make HOST=1` builds both programs natively for the host (gcc -m32, ILP32; `HOSTCC=clang`: clang -m32) with the fake
backend, as the integration runs link them; `make test HOST=1` runs every test of the manifest that is not slow - the
unit tests and the integration runs - natively against the same expected files (tools/port/hosttest.py --suite,
tools/port/hostprog.py).  Rows `build HOST`, `test HOST` of `make gates`; `build HOST` in `make gates-quick`.  Numbers and the list of what cannot pass: docs/REFACTOR.md 6.6 "Status: 5.C", tests/host-skip.txt.

What is what:

| part | where | kind |
|---|---|---|
| compiler compatibility: Watcom keywords empty, the Watcom library names a host lacks, the file calls renamed to the DOS file services, packing (`-fpack-struct=1`), PF_VRAM_MODEL | tools/port/compat.h (force-included), tools/port/include/*.h (the DOS headers' declarations) | the host build's prefix header: one place, nothing in the sources |
| VGA: planes, latches, write modes 0-3, map mask, bit mask, read map, CRTC (write-protect of 0-7), DAC (an entry changes on its third component), input status, BIOS int 10h mode set / query, the BIOS data area's mode byte and tick | src/platform/host/vga.c | backend service (the hardware the DOS backend's C reference and the engine's C drawing program) |
| DOS file services: drives C: D: E:, `\` names case-insensitively, upper-case creation, text-mode handles (creat, open without O_BINARY), read-only attribute, directory search sorted by name, FCB delete (int 21h 13h), console print (int 21h 9), the handle numbering (3 and 4 taken: the first file gets 5) | src/platform/host/dosfs.c | backend service |
| the mouse driver's callback (what pf_mouse_callback_stub does without its machine code) | src/platform/host/mousecb.c | backend service |
| int386 / intdos / DPMI / vectors / speaker as counted no-ops, the interrupt flag (EFLAGS bit 9) as a variable, _harderr kept, Watcom library functions (itoa, filelength, ...) | tools/port/host/dosshim.c | scaffolding of the tests (the DOS run-time the tests' drivers and the DOS backend's files call) |
| the launcher (configuration block, exit code line), the fake driver's far call, the coverage stand-ins | tools/port/host/launch.c, fire.c | scaffolding |
| the assembler fixtures of tests/fix in GNU syntax | tools/port/wasm2gas.py | scaffolding |

The sources: `include/vram.h` (every access to the video memory window by C code that draws into the planes - the DOS
backend's vga_modex.c and the engine's C references misc.c, scaleblt.c, raycast.c, floor.c, colscale.h - and the BIOS
data area reads of file.c's pf_boot_ticks): the plain access under the original compilers and Open Watcom 2, a call of
the VGA model on the host.  The objects of the original compilers are unchanged: IMPL=c build tools/refactor/objdiff.py
`same` for every object (CODE1 86, CODE2 188), gate b / b4 equivalent for the default build (file.c), names-check OK.

What the host build models besides the hardware, and why:
- **the original compilers' data layout**: the game objects' data are linked one object per section, alignment 1, in the
  order of the DOS build's map (hostprog.data_layout; the unit tests: the same, the assembler fixtures behind the object
  ahead of them in the test's link line).  The sources read across objects in places: the STANDIN views (e.g.
  `(&g_move_limit)[axis]` of movement.c: Watcom lays the uninitialised g_move_limit .. _5 out in the order opposite to
  their definitions, gcc in theirs - view1's walk turned by 2 degrees instead of 69) and the overruns of g_text_buf
  (B120 / B261 / B550: a long string decoded into it wrote over g_detect_magic_count in gcc's order - world1's SAVE.DAT);
- **writable literals** (B1081): the game objects' .rodata linked as data;
- **the data of an assembler object that is not built** (its C references are): one block at the object's own label
  distances (vga4 / vga5 read g_vga_state + 0x29);
- **DOS's handle numbers, drive letters, the FCB delete, text-mode handles**: the integration run step1 needs the FCB
  delete of the save slot's files (without it SAVE01 got a stale LEV022.DAT and the loaded game showed another page).

Test-side changes (the output on the reference and the modular build unchanged, checked there): vgat.c, vgahw.c and the
drivers t_vga1, t_floor, t_cast and the fakes prog_c2.c, view_fk.c, curs_fk.c read the planes through vram.h; t_sndq.c and
t_sys2.c gave the functions under test an empty timbre directory / a configuration block where they read address 0;
fchgen.c, t_fk13a78.c compile under gcc; t_mlib1.c reads the BIOS tick through vram.h; tests/include/tlib.h declares int386
as Open Watcom 2 does for any non-Watcom compiler.
