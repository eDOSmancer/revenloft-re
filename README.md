# Ravenloft: Strahd's Possession - CODE.1 and CODE.2 from source

This repository holds reverse-engineered source code of the two 32-bit DOS programs of *Ravenloft: Strahd's
Possession* (1994), `CODE.1` and `CODE.2`, and a build that compiles, assembles and links it with the original
Watcom tools into files that are byte-identical to the originals:

| file   | bytes  | SHA-1                                      | compiler          | linker      |
|--------|--------|--------------------------------------------|-------------------|-------------|
| CODE.1 | 277787 | `ba6b19b88c6b787ffb0ba88700b3930bdb6af35d` | Watcom C32 9.5b   | WLINK 9.5   |
| CODE.2 | 558689 | `2487bd117223ba2865447fd8545ee9755227f10a` | Watcom C32 10.0a  | WLINK 10.0a |

`make` builds both and compares the SHA-1 values with `expected.sha1`; its exit status is 0 only if both match.
The original executables are not part of the repository and the build does not read them.

## Playing on a modern system, and the game pad

The same source also builds a native SDL3 program (Linux, 64-bit) that plays the game from the original data files
without DOS: `docs/RUNNING.md`. Keyboard and mouse work as in the DOS game.

A program built with the switch `FIX=B1131` can also be played with a game pad alone. The release builds from v2.0.0
on include it (`make SDL=1 BITS=64 STANDALONE=1 FIX=release`); the default build, with every switch off, does not.
Button names are the Xbox ones;
every button and speed can be changed in `RAVENLOFT.INI` or on the command line.

In the 3D view:

| pad | does |
|---|---|
| left stick | walk ahead / back, sidestep |
| right stick | turn |
| X | attack: every member whose hand is ready and who has a monster in reach (or, for missiles, straight ahead) |
| A | interact with what is in the middle of the view: pick up, open, pull, talk, look, unlock. Switches and doors must be aimed at |
| A held on an item | choose with the D-pad which member takes it |
| Y | use the one usable item held; held: the Items wheel |
| B | cast the last spell again; held: the Spells list (the spells' full names) |
| D-pad | the wheels of member 1 / 2 / 3 / 4, starting with Weapons (LT / RT put the pointed weapon into the left / right hand) |
| Back | the inventory screen |
| Start | the menu bar (rest, spellbooks, automap, load, save, quit, options) |
| LT | the automap |
| RT held | the time of day |

In a wheel, the left stick points at an entry (or the right one, whichever is pushed further), LB / RB change page
and wheel, A uses it and B closes; while a wheel is open the sticks do not move the party. In the Spells list the
stick pushed down / up steps the highlighted spell, and letting B go (or A) casts it. A spell or item that needs a
target opens a pick: the D-pad chooses a party member, or steps between the monsters in view. The wheels, the list
and their lines are drawn on a dark translucent backdrop.

On the inventory screen:

| pad | does |
|---|---|
| left stick, D-pad | move the frame between slots; LB / RB change member |
| A | lift, place or swap; held: give to another member |
| X | quick equip / unequip |
| Y | mark the item's kind as a favourite (the wheels then show only favourites) |
| LT / RT | drop / throw |
| R3 / L3 | the character sheet of this member / of all |
| B, Back | put a lifted item back, else close |

On every other screen (menus, saving and loading, dialogues, spellbook, automap, character creation) the stick or
D-pad moves a frame, A clicks, B goes back and Start closes or skips. Text is typed on a letter grid: A types, X
deletes, Y is a space, Start ends the entry, B is Esc.

The full description, the settings table and the rules behind each button are in `docs/RUNNING.md` ("Controls");
the design is in `docs/gamepad.md`.

## What is linked

Every byte of the two LE images comes out of the Watcom linker, from ordinary object files:

- the original modules: 20 C modules of CODE.1 and 35 of CODE.2, compiled by `WCC386`, and 5 + 6 modules that were
  written in assembler, assembled by `WASM`.  Their text lives as *fragments* in the layered tree `src/` (section
  "Two build configurations"); the build puts each module together from its fragments in the original order.
- `xib` (`src/platform/dos/xib.asm`): a stand-in, see "Stand-ins".
- the modules of the Watcom C library named in `link/<PROG>/order.txt`, copied unchanged out of the installation's
  `.LIB` files (`tools/omflib.py`; the same bytes `wlib lib *module` extracts).

`WLINK` gets all of them as `FILE` objects in the order of `link/<PROG>/order.txt`. Two steps follow the link:

1. **bind**: the placeholder stub ahead of the LE header is replaced by the DOS/4GW Professional loader ("The loader").
2. **alignment bytes**: the bytes listed in `link/<PROG>/alignfix.csv` are patched into the data object.

There is no other post-processing: code, data, uninitialised data, the stack, the LE header, the page map and the
relocation (fixup) tables including the order of their records are WLINK's output.

## Building

You need Linux (or another system with the programs below), your own copies of the original Watcom tools, and a
copy of the game for one 160 KB third-party loader. Nothing third-party of the game or its toolchain is in this repository; the only vendored code is the ymfm
OPL core (BSD-3-Clause, `src/thirdparty/ymfm`, with its licence), used by the portable audio engine.

### 1. Host programs

- **DOSBox-X** (`dosbox-x` in `PATH`, or `DOSBOX=/path/to/dosbox-x`): runs the DOS tools headless. Developed with
  2026.10.01.
- **Python 3** (standard library only), `make`, and `timeout` (coreutils).

### 2. Setting up the tools

Put the tools into the `tools/` subfolder of the checkout, in this layout (`tools/README.md` has the full list
with checksums; `tools/watcom/` and `tools/dos4gw/` are ignored by git):

    tools/watcom/w10a/          Watcom C/C++32 10.0a:  BIN/  H/  LIB386/DOS/CLIB3S.LIB
    tools/watcom/w95b/          Watcom C/C++32 9.5b:   BIN/  H/  LIB386/DOS/CLIB3S.LIB
    tools/watcom/w95b-patch/    3CSDL.A  3CSDL.B
    tools/dos4gw/4gwpro.bin     the DOS/4GW Professional loader

- **Watcom C/C++32 10.0a** (September 1994) compiles and links `CODE.2` and assembles the assembler files of both
  programs. Files the build opens: `BIN/WCC386.EXE`, `BIN/W32RUN.EXE`, `BIN/WASM.EXE`, `BIN/WLINK.EXE`, the headers
  in `H/`, and `LIB386/DOS/CLIB3S.LIB`.
- **Watcom C/C++32 9.5 with patch levels A and B** ("9.5b") compiles and links `CODE.1`. Files the build opens:
  `BIN/WCC386.EXE` (the patched compiler, 628178 bytes), `BIN/WLINK.EXE`, the headers in `H/`, and
  `LIB386/DOS/CLIB3S.LIB`.
- **The 9.5 C library patches.** The C library of `CODE.1` is the 9.5 library with the modules of patches A and B.
  The build takes the unpatched `LIB386/DOS/CLIB3S.LIB` and the two patch files `3CSDL.A` and `3CSDL.B` from the
  patch distributions (OMF libraries holding the replacement modules); `link/CODE1/order.txt` says for each module
  which of the three it comes from (72 / 9 / 4 modules). If your `CLIB3S.LIB` already has both patches applied,
  point `3CSDL.A` and `3CSDL.B` in `build.cfg` at it.
- **The loader.** With a copy of the game at hand:

      python3 tools/getloader.py /path/to/game/CODE.2

  writes `tools/dos4gw/4gwpro.bin` and checks its SHA-1 (see "The loader" below). This is the only time an
  original executable is read; the build itself never does.

Keep the upper-case file and directory names of the original media (`BIN`, `H`, `LIB386/DOS`, `WCC386.EXE`).
To keep the tools somewhere else, edit `build.cfg` or set an environment variable of the same name:

| name        | default                              | what                                                    |
|-------------|--------------------------------------|---------------------------------------------------------|
| `WATCOM10A` | `tools/watcom/w10a`                  | root of the 10.0a installation (`BIN`, `H`, `LIB386`)   |
| `WATCOM95`  | `tools/watcom/w95b`                  | root of the 9.5b installation                           |
| `3CSDL.A`   | `tools/watcom/w95b-patch/3CSDL.A`    | DOS C library patch file of 9.5 patch level A           |
| `3CSDL.B`   | `tools/watcom/w95b-patch/3CSDL.B`    | DOS C library patch file of 9.5 patch level B           |
| `LOADER`    | `tools/dos4gw/4gwpro.bin`            | the DOS/4GW Professional loader                         |

Relative paths are relative to the repository root. The build writes only below `build/`.

### 3. Build and verify

    make reference  # the byte-exact programs: tag phase2 exported to build/ref/src and built there (about 3 minutes)
    make exact      # the same from the working tree (identical while no function body has changed; see below)
    make            # the product: the modular build of the working tree and gate b against the reference
    make clean

`make reference` ends with

    ba6b19b88c6b787ffb0ba88700b3930bdb6af35d  CODE.1  ... OK
    2487bd117223ba2865447fd8545ee9755227f10a  CODE.2  ... OK

and exit status 0 only if both SHA-1 values match `expected.sha1`. Output: `build/ref/src/build/CODE.1`, `CODE.2`;
work files in `build/ref/src/build/CODE1`, `CODE2` (objects, `link/LINK.LNK`, the WLINK map `link/CODE.MAP`). `make
exact` writes the same to `build/`. To run the result, copy the two files over those of an installed copy of the
game (they are identical to the originals, so nothing changes).

**Status: 3.0 (phase 3 infrastructure).** From phase 3 on the function bodies change (docs/REFACTOR.md 6.4); the
procedure is `docs/refactor/phase3-rules.md`. `make` builds the modular configuration (`build/modular/`) and runs
gate b against the reference, the exact build of tag `phase2`: every function, data object and constant must be
equivalent and the data layout identical, except the symbols of the allow-list `link/modular/allow.txt` (each with
its step and its tests). Expected test values come only from the reference (`make goldens`); `make test` runs the
suite on the modular build, `make test CONFIG=reference` on the reference, and `make coverage-gate` checks that
every function that differs from the reference is the declared target of a test that passed there. The working
tree's exact configuration stays buildable as a diagnostic: its SHA-1 mismatch no longer fails once the allow-list
has an entry.

<!-- tests: section maintained with tests/ and tools/refactor/testrun.py -->
## Tests

Characterisation tests of the code as it is (docs/REFACTOR.md, sections 5.5 - 5.9). They run against the objects of
a build under headless DOSBox-X, with each program's own compiler, linker and C library, bound with the game's
loader. `CONFIG=modular` (the default; `make` first), `CONFIG=reference` (the build of tag phase2; `make
reference` first) or `CONFIG=exact` (`make exact` first); `T="name ..."` selects tests.

    make test        the tests of tests/manifest.txt: compare with tests/expected/, summary, exit status 1 on any difference
    make test-slow   the hardware-timed ones (real timer and keyboard: about a minute)
    make goldens     rewrite the expected files from the reference (the only source of expected values); a test
                     marked `modular-only` (its target exists only after a phase 3 step) is skipped there
    make coverage-gate  every function that differs from the reference or is on the allow-list is the `covers:`
                     target of a test whose last run on the reference passed (build/test/results-reference.json)
    make coverage    which functions the tests certify (tested / reached / executed / untested per module and class)
    make coverage-run  the integration runs once more with every C function instrumented (INT 3 on its first byte,
                     one trap each), recording which functions ran; then the coverage report
    make mutate      break it once: every function a unit test declares (`covers:`) is made RET in turn and the
                     test rerun - it must fail; plus a check that every expected file's comparison is not vacuous
                     (J=N: N mutants at once, the verdicts of J=1; also `make mutate-branches`)
    make gates       the routine gate (lanes 6.I, 6.U): the native programs and tests only - gcc, 64 bits, the SDL
                     direct backend, no DOS build and no DOS run (the DOS build's facts from link/sdl, link/facts);
                     one summary table; needs GAMEDIR / GAMEISO (tools/refactor/gates.py)
    make gates FULL=1  every gate of docs/refactor/phase3-rules.md section 4 in order (builds with gate b / b4,
                     names-check, layers, the tests in all configurations, coverage gate, cref, test-slow, the
                     committed facts current), stopping at the first failure
    make gates-quick [SINCE=commit]  the static checks, the standalone 64-bit program and only the native tests the
                     files changed since SINCE reach: their own files, the sources they link, the functions of their
                     `covers:` lines, the headers these include

Phase 4 (docs/refactor/phase4-rules.md; lanes docs/refactor/phase4-lanes.md):

    make phase3ref   the second reference: tag phase3's modular build (build/ref3/src); `make` then also runs gate b4
                     (everything not on a phase 4 list link/modular/phase4/*.txt equivalent to it)
    make test CONFIG=phase3 T=...   tests against the phase 3 build (functions made in phase 3); make goldens CONFIG=phase3
    make mutate-branches F=FUNC T=...   every conditional jump of FUNC inverted in turn: the branch review evidence
    make phase4-check  every phase 4 list entry: tests passed before, branch review complete and committed first
    make warn        warnings of every C file (original compilers -wx, OW2, gcc) not above docs/refactor/warn-baseline.csv
    make phase4-work / phase4-status   the work list docs/refactor/phase4-work.csv and what remains

Speed: `J=N` (default 6) runs up to N DOSBox-X processes at once (`make test`, `make`, `make goldens`, `make gates`;
`testrun.py -j N`, `tools/build.py -j N`). The unit tests of a program are split into groups, each built and run in
its own DOSBox-X with its own work directory (`build/test/<PROG>/jobs/<k>/`; the tests' directories are moved there
and back), the integration tests run side by side and their repeated runs (`runs=2`) too, each in its own run
directory; a test that reads another's run directory (`setup=build/test/...`) waits for it; a test marked `serial`
(and every `slow` one) runs alone. Verdicts, results json and expected files are those of `J=1`, the run one after
the other. A compile, assembly or link whose inputs (source, every header it may include, options, the tool's own
files) are those of an earlier run is taken from the content-addressed cache `build/cache/` (`tools/cache.py`;
`CACHE=0` bypasses it); a build session with nothing left to run is not started. The runs themselves are never
cached. DOSBox-X runs without a window (SDL dummy drivers) and without its quit dialog (`quit warning = false`; the
time limit is its own `-time-limit`), see `tools/dos.py`.

- `tests/t.h`, `tests/t.c`: the framework (C89): one line per case, last line PASSED / FAILED, CRC-32, a seeded
  generator, state dumps, `V(code1, code2)` for twin tests, `covers:` lines.
- `tests/<layer>/<area>/` (mirroring `src/`): drivers that link the game's objects for named source files of `src/`
  (`link=src/...` or a function name: in the reference and exact configurations the original module objects holding
  the file's fragments - for the reference, in its own tree - in the modular one the file's own object and its
  modules' definitions objects) with fakes and generated stubs;
  `tests/fix/`: assembler fixtures. A test written with CODE.2's names runs on CODE.1 too (twin test, names
  translated through `docs/refactor/twins.csv`).
- `tests/fake/<topic>/` (irq, mouse, script), `tests/integ/`, `tests/launch/`: integration runs of the relinked game (all objects of the build,
  the timer / keyboard and mouse modules replaced by scripted fakes, started by a test launcher). They read the
  game's files and therefore need a copy of the installed game and the CD image: set `GAMEDIR` and `GAMEISO` in
  `build.cfg` (section `[tests]`) or in the environment. Without them these tests are reported as SKIPPED. Their
  expected files are derived from the game's data and are kept in `tests/expected-local/` (not tracked).
- Integration scripts (`tests/integ/*.txt`, language in `tests/fake/script/script.h`): clicks, keys, the virtual clock,
  waits on a game variable, and commands that call game functions, write and hash named state, hash the shown
  page, reseed the generator. Tests: `chars1` (CODE.1 character creation), `world1` (new game, 200 iterations),
  `save1` / `save2` (save and level round trips), `levels1` (all 32 levels of LEVELS.DAT loaded, level files
  written), `res1` (every entry of RES0..RES10, NPCS.DAT, OBJECTS.DAT), `step1` (movement, view click, inventory,
  rest, save and load menus), `combat1`, `cine1` (the 13 cinematics). Each is run twice and must give identical
  results.
- Names: tests may use the original or the new names of `names/*.csv`; the runner translates them back as the
  build does, and `tools/names.py apply` rewrites the test sources too.
- Measured values (real time) are printed with `t_measure()`: the compared output says only "within lo..hi", the
  value goes to `MEASURE.LOG`.
- `tools/refactor/testexe.py` builds and runs one ad-hoc test while you write it.

With `J=1`: about 15 minutes per configuration (unit tests about 400 s, integration runs the rest, `cine1` alone
110 s); with `J=6` about 2 minutes (the longest chain is `chars1` - the characters - then `cine1`).
<!-- end of tests section -->

## The loader

Both originals are bound with the DOS/4GW Professional 1.9x run-time: the first 162780 bytes of each file (up to the LE
header) are that loader, SHA-1 `859e06e4d799b8f92e5ce2b412d12d621466a85b`, identical in both. It is a third-party
binary that is not in a Watcom installation (the `DOS4GW.EXE` of 9.5 and 10.0a is a different program) and it is not
in this repository. Provide it as the file `LOADER` points to; `tools/getloader.py <bound executable> [output]`
cuts it out of any program bound with it (the game's own `CODE.1` / `CODE.2` are such programs) and checks the SHA-1.

The LE headers of the originals show how they were made: the page offset in the header is 0x1EB8 more than the
distance of the pages from the header, i.e. WLINK wrote the image behind a 7864-byte stub and the binder (4GWBIND)
later replaced that stub with the loader without touching the header. The build does the same: it links with
`option stub=` naming a generated 7864-byte MZ program (only its size reaches the image) and then replaces it by the
loader.

## Inputs that are not source

| file | bytes | what it is and why it cannot be derived |
|------|-------|------------------------------------------|
| `link/CODE1/order.txt`, `link/CODE2/order.txt` | 3554, 4445 | The objects in link order with their compiler / assembler options and, for library modules, the library. The order is the order of the code in the image; the original was linked from object files and libraries whose division is not recoverable, so the order is listed instead of being the result of a library search. Module options are what each original module was compiled with (found by matching). |
| `link/CODE1/options.lnk`, `link/CODE2/options.lnk` | 206, 206 | The WLINK directives: output format, `nodefaultlibs`, module name `code`, stack size (4096 / 8192). |
| `link/CODE1/alignfix.csv`, `link/CODE2/alignfix.csv` | 1242, 10459 | 53 and 453 bytes (address, value) in the constants of 5 and 20 C modules: every alignment byte behind a string literal (51, 434) and every data byte of a C module that no object record covers (2, 19). WCC386 aligns the next string literal by advancing its output position, so the bytes in between are whatever its buffer held - in the originals, fragments of the game's own header and source text, which no longer exists. Which of them a build from today's sources happens to reproduce depends on the compiler's memory, so all of them are pinned; `tools/alignpin.py generate` derives the list from a verified build, `check` compares. |
| stub size 0x1EB8 (`tools/build.py`) | - | see "The loader". |
| `expected.sha1` | 147 | the three SHA-1 values the build checks. |
| `build.cfg` | - | locations of the external tools. |

Nothing else is stored: there is no table of addresses, no fixup order table and no copy of original bytes.

## Stand-ins

Constructs that exist only because they reproduce the original bytes, not because the original source looked so:

- **`STANDIN` lines in the C files and headers** (570 marks in 47 files): expressions, temporaries or declarations written so
  that the compiler makes the original's register choices or data layout. Each is marked with a comment. By kind:
  389 expression forms and temporaries in function bodies (register ties, operand order, copy chains), 168 views
  (below), 12 dead reads, 1 inferred typedef (`include/farproc.h`).
- **Names of the uninitialised variables** (`B<address>_xx`, 311 names) and the `/* BSS: ... */` block at the top
  of 32 C files. WCC386 writes a module's `_BSS` by size class and symbol-table order, not in definition order; the
  names are fitted so that every one lies in the same hash chain of the compiler's symbol table, and the block defines
  the module's objects from the highest address down, which then yields the original layout. Variables no code
  references are defined there as well (17, commented). The objects have their types: the tables are arrays of the
  record types of `include/records.h` / `include/world.h` (`docs/TYPES.md`). Names of the original image that lie
  inside a larger object (members of record 0 of a table, the high word of an int) are macros (views,
  `container + offset`) in the files that still address them so; 140 such accesses to the character records were
  turned into member accesses. Rule, scheme and tool (`tools/bssfit.py`): `docs/BSS.md`.
- **No data-only files.** Inside one object file the size classes of `_BSS` only descend, so a rise at a dword
  boundary is either another object file or a label inside an object. Every rise turned out to be the second: in both
  programs each C module defines exactly one run (`docs/FILES.md` has the evidence per module boundary).
- **Dead reads** (12 places, 11 of them from the naming of the uninitialised data; marked): `{ int d; d = G; }` of a scalar the function does not use. Under `-oa` a scalar
  global is an entry in the register allocator's list; where a name of the original image turned out to lie inside
  another object (an element of a table, the high word of an int) the function lost that entry and came out with other
  registers, and the dead read puts an entry back (`docs/BSS.md`).
- **`include/farproc.h`**: a typedef of a far function pointer that no code uses, included by every C module of CODE.2
  except m3f960, m40700 and m26810. In the original every module's `_BSS` except those of m3f960 and m40700 starts on a
  paragraph boundary wherever the image can show it; WCC386 aligns `_BSS` so when the file declares a far pointer or
  `double` object or typedef, so the game's modules shared such a declaration. Which one is not known (`docs/BSS.md`).
- **`xib.asm`**: an empty paragraph-aligned `XIB` segment. In both originals the C library's initialiser table starts
  on a paragraph boundary although every library object declares it word-aligned; some object of the original link
  aligned it, the image does not say which.
- **Assembler files.** `a*.asm` are transcriptions of modules that were written in assembler (video, drawing, timer
  and unpacking routines). Three things in them serve the byte-exact build:
  - instructions written as `db` with the instruction in a comment: the original assembler chose the other of two
    equivalent encodings (for example `03 /r` instead of `01 /r` for a register-to-register `add`), which WASM cannot
    be told to emit;
  - `org` lines: WLINK writes the relocation records of a page in the order in which it meets the object records,
    and takes the relocations of one record from the highest address down. The original objects were cut into
    records by another assembler; `org $` starts a new record at the same place, `org NNNh` continues at another
    address where the original's records are not in address order. The code is therefore laid out in the original's
    record order (5 of the 11 files have out-of-order parts); labels and jumps are unaffected;
  - a few data references of the form `NAME + NNh`: the address lies inside an object that a C module defines.
  The files are assembled with `-c` (no data-in-code records, which would cut a record at every `db`).
- Symbol names carry the original address (`FUN_0001c7a0`, `DAT_00032b28`). They are names only: the linker places
  everything, and no tool reads an address from a name.

## Caveats

- **Comments in the C files refer to things that are not here.** The files were matched function by function in a
  separate analysis project, and many comments name its tools, notes and working directories (`tools/realcc.py`,
  `docs/MODULES.md`, `build/var/...`, round numbers). They are history, not instructions; nothing in this repository
  depends on them. They are left in place because the source text is part of what the byte-exact build was verified
  with (see the next point).

- **One compile is sensitive to the compiler's run-time environment.** `FUN_00026d04` in CODE.2 module `m26810`
  (`src/res/gamedata.c`, kept as one fragment)
  contains two stand-in copy chains whose length was fitted to the behaviour of WCC386 10.0a under DOSBox-X: the
  compiler reads a field it never initialised when it splits an oversized block, so the result depends on memory
  contents. The build runs every C compile in its own fresh DOSBox-X (32 MB, see `tools/dos.py`) and the module
  matches there; under a different DOS environment or emulator this one function may come out different, and the
  SHA-1 check will say so.
- The alignment bytes (above) are a patch, not source.
- The build is tied to the exact tool versions listed; other patch levels of compiler or library give other bytes.
- Run one build at a time (each tool run starts a DOSBox-X process). DOSBox-X also reads the user's own
  configuration file (`~/.config/dosbox-x/`); the build passes its settings with `-conf` on top of it.

## Layout

    src/core, platform/dos, res, engine/*, thirdparty/ail, game/*, app/code1, app/code2
                             the sources, by layer (docs/REFACTOR.md 4.1, 4.2): C files and assembler files (x86/),
                             each a sequence of fragments of the original modules; *_data.c: a module's definitions
    docs/refactor/layout-plan.txt, layout.csv   where each module / function / object went in phase 2 (a record; no tool
                             reads it - current places: the fragment markers, tools/fragments.py, names/*.csv `area`)
    include/                 shared headers of the C modules
    link/CODE1, link/CODE2   order.txt, options.lnk, alignfix.csv
    tools/README.md          where the third-party tools go (tools/watcom, tools/dos4gw: not tracked)
    tools/build.py           the build driver          tools/dos.py        DOSBox-X runner
    tools/omflib.py          OMF library reader        tools/getloader.py  loader extraction helper
    tools/bssfit.py          uninitialised data: fitted names, definitions block, checks (docs/BSS.md)
    tools/bssxref.py         which functions reference which uninitialised object (docs/BSS.md)
    docs/BSS.md              how WCC386 orders a module's _BSS and how the sources reproduce it
    docs/FILES.md            the evidence for one object file per module
    docs/TYPES.md            the typed data objects and the evidence for each type
    tests/                   the tests (section "Tests"); tools/refactor/testrun.py, relink.py, coverage.py run them
    expected.sha1, build.cfg, Makefile

<!-- ==== build side of the refactoring (docs/REFACTOR.md 6.1, tasks 0.1-0.5, 0.12) ==== -->
## Names, fragments and the byte gates

The sources are being turned into maintainable code (`docs/REFACTOR.md`). Three mechanisms let the source tree change
while the build keeps producing the original bytes:

- **The symbol database** `names/CODE1.csv`, `names/CODE2.csv` (`tools/names.py`): one row per symbol of the sources
  (703 + 1683: functions, assembler routines and labels, initialised and uninitialised data, views, aliases,
  file-local names, unused declarations). Columns: `original` (the name the byte-exact build needs), `new` (the
  name the sources use), `kind`, `module`, `addr`, `type`, `area`, `state`, `confidence`, `proposed` (names
  proposed by the read-through, appendix B of the plan), `evidence`, `twin` / `twin_status` (the symbol of the other
  program it corresponds to), `testability`. For now `new` = `original` everywhere. Renaming is: edit `new`, then
  `tools/names.py apply new` rewrites the tree token-exact (code, `#pragma` strings, comments; never other string
  literals); `apply original` goes back. `tools/names.py check` (also `make names-check`) proves the database
  consistent (unique, valid, unreserved new names; twins point at each other) and complete (every generated-shape
  name in the code is a database name, no renamed original is left); `tools/names.py verify` compares the
  back-translated code with tag `phase0-base`.
- **Name translation in the build**: `tools/build.py` translates every database name back to its original when it
  puts a module together in the work directory, so the compiler sees the original identifiers whatever the sources
  call them - in particular the fitted `B<address>_xx` names that decide the layout of `_BSS` (`docs/BSS.md`), and
  12-character names wherever the 10.0a object writer's record cuts depend on name length. An unknown generated
  name or a renamed original left in the code stops the build. Headers shared by both programs are translated
  through both databases.
- **Exact build from fragments**: `link/exact/<PROG>/<module>.lst` lists, in order, the fragments (file and number)
  whose concatenated text is the module's translation unit; the lists are generated from the markers in the sources
  (`tools/fragments.py lists`, `make fragments`) and checked by every build. The texts are joined as they are - no
  `#include`, no `#line` - so a module cut into pieces anywhere in the tree gives the compiler exactly the module's text.

Gates (`docs/REFACTOR.md` 5.2-5.4; from phase 3 `docs/refactor/phase3-rules.md`):

    make reference       gate a on the reference (tag phase2): both SHA-1 values
    make names-check     the symbol database and the back-translation (above); with the allow-list, modules that
                         hold an allowed symbol are not compared and changed headers are reported
    make                 the modular build and gate b against the reference (ALLOW=file, default
                         link/modular/allow.txt): every function, data object and constant equivalent modulo
                         addresses, data layout identical, except the allowed symbols (tools/refactor/lediff.py)
    make check-b         gate b again, without building

`tools/refactor/lediff.py A B --prog PROG` compares two builds: file (a), loaded image (a'), and per symbol of the
game's objects (b): code and data bytes with relocations compared by target (symbol+offset in original names; a
string constant by its content), the unnamed constants as a multiset, the data layout as a separate verdict;
`--names-a` / `--names-b` read a map's names through a database, `--allow` lists the symbols that may differ
(`NAME STEP TESTS` per line, the format is in the header of `link/modular/allow.txt`).

    make exact / make modular   the two configurations (section "Two build configurations")
    tools/fragments.py   the markers and the fragment lists        tools/refactor/relayout.py  the phase 2 layout tool
    tools/alignpin.py    the alignment bytes of alignfix.csv, derived from a verified build
    tools/names.py       the symbol database: check, apply, verify, stats, seed
    tools/refactor/lediff.py   gates a, a', b
    names/               the symbol database        link/exact/   the fragment lists of the exact build
    link/modular/        the link order of the modular configuration
## Two build configurations

Since phase 2 (`docs/REFACTOR.md` 6.3) the sources are a layered tree (`src/core`, `src/platform/dos`, `src/res`,
`src/engine/*`, `src/thirdparty/ail`, `src/game/*`, `src/app/code1`, `src/app/code2`: 111 files) and every original
module is a sequence of **fragments**, regions of those files marked by comment lines:

    /* @fragment CODE2:m2c0c0:7 */                     fragment 7 of module m2c0c0 of CODE.2 (to the next marker)
    /* @fragment CODE1:m161c0:2 CODE2:m411e0:3 */      one text, a fragment of a module of each program (twins)
    /* @modular CODE2 */                               lines only the modular build compiles (see below)
    ; @fragment CODE2:a45680:1                         the same in an assembler file

Every line of a file belongs to the region of the marker above it; the first line is a marker. `tools/fragments.py
check` (run by every build and by `make names-check`) proves that every module of `link/<PROG>/order.txt` is
covered by its fragments 1..n exactly once and that the lists are up to date.

- **`make exact`**: each original module put together from its fragments in order (that is its original
  text), names translated back, compiled with the module's flags, linked in the original order: both SHA-1 values.
  Until tag `phase2` this was `make`; from phase 3 it is a diagnostic (the reference is the same configuration
  built from the tag, `make reference`), and its SHA-1 mismatch is reported, not a failure, once
  `link/modular/allow.txt` has an entry. The markers, the fragment lists and their check stay: they give each
  program its view of a shared file (the modular build compiles a file with the other program's regions blanked),
  `names.py` finds a file's program through them, and the check is about markers, not bodies, so a changed body
  never fails it. Code new in phase 3 goes into `@modular` regions.
- **`make modular`** (= `make` from phase 3): every source file is its own object, compiled per program with the flags of the module its
  fragments come from (a file holds fragments of at most one module per program; a file both programs use is
  compiled once for each, with the other program's regions blanked), into `build/modular/`; the link order is
  `link/modular/<PROG>/order.txt`: first the *data spine* - every object that holds data (each cut module's
  definitions file `*_data.c` with its `/* BSS */` block and initialised objects, the uncut modules, the assembler
  files, the C library, `xib`) in the original order, which keeps the data layout identical - then the code objects
  by layer (core, platform, res, engine, thirdparty, game, app). Then gate b against the reference
  (`build/ref/src/build`): every function, data object and constant equivalent, data layout identical
  (`--require-layout`), except the symbols of `link/modular/allow.txt`.
- `@modular` regions hold what a file needs to compile on its own: copies of the module's preprocessor lines and
  declarations ahead of its fragments that mention a name the file uses, prototypes of the module's functions
  defined ahead of a use in another file, extern declarations of the module's objects. They were generated by
  `tools/refactor/relayout.py`, which applied `docs/refactor/layout-plan.txt` to the tree.
- `make test` (`CONFIG=modular`) runs the suite against the modular objects with the same expected files.

<!-- ==== end of build side ==== -->

## Ownership

This is reverse-engineered source of a commercial game, reconstructed for study and preservation of how the
program works. It contains no original binary: neither the game's executables nor its data, the Watcom tools and
libraries, or the DOS/4GW loader. All of those remain the property of their respective owners, and you need your own
copies to build.
