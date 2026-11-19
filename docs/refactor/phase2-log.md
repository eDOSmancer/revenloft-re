# Phase 2 log (docs/REFACTOR.md 6.3): layout only, two build configurations

Working notes of the phase, in the order the work was done; the result is summarised in docs/REFACTOR.md 6.3
("Status").  Branch `refactor-p2` from tag `phase1`.

## Mechanism

- Markers (tools/fragments.py): whole comment lines `/* @fragment PROG:module:n [PROG:module:n] */`,
  `/* @modular PROG [PROG] */`, in assembler `; @fragment ...` / `; @modular ...`.  Every line belongs to the region of
  the marker above it, the first line of a file is a marker; a marker-like line that is not well-formed stops the
  build.  `fragments.py check` (every build, `make names-check`): each module of `link/<PROG>/order.txt` has fragments
  1..n exactly once, all in files of its language, and `link/exact/<PROG>/<module>.lst` (generated, `path n` per line)
  is up to date.  The exact text of a module = its fragments' lines without the markers, concatenated.
- tools/build.py `--config exact|modular`; `make exact` (= `make`), `make modular` (build/modular + gate b against
  build/, `--require-layout`, allow-list `link/modular/allow.txt` if it exists - it does not).  Every link writes
  `link/OBJECTS.TXT` (object, kind, source files), which lediff.py and the test runner read.
- tools/refactor/relayout.py applies docs/refactor/layout-plan.txt (module -> default file, name globs -> other
  files, definitions file).  It reads each planned module's exact text (so it can run again on its own output),
  cuts it into top-level items (tools/refactor/citems.py), assigns each item a file (function: plan; object
  definition and the `/* BSS */` block: the definitions file `<target>_data.c`; anything else: the file of the next
  function / object), merges the two programs' items of a twin file (pairs by function name, equal texts become one
  shared fragment), writes the `@modular` context and `link/modular/<PROG>/order.txt`, and checks that every module's
  text comes back unchanged.
- Modular link order: the data spine first (definitions objects of cut modules, uncut modules, assembler, C library,
  xib, in the original order), then the code objects by layer.  The first attempt (code first) moved `_BSS`: a code
  object whose module has a 16-aligned `_BSS` (a far pointer or double somewhere in it) realigns the whole segment
  when it comes first, and a module's empty 16-aligned `_BSS` pads between its neighbours.

## lediff.py changes (gate b)

- the game's objects come from `OBJECTS.TXT` (module names of the modular build are file names);
- a rel32 displacement at the end of a function was cut as `00` filler (false "different");
- data in the code that belongs to no function: switch tables ahead of their function and the initialisers of
  local arrays that WCC386 puts ahead of an object's first function; a symbol's extent ends at the next object and
  at such data; a reference to it compares as "the data ahead of this function" or by content (tables as the
  symbols they point to).

## Areas (a commit each; `make exact` both SHA-1 OK, `make names-check` OK, `make modular` gate b PASS)

1. mechanism + CODE.1 m16f10 / CODE.2 m40d80 -> platform/dos/mem.c
2. platform: file.c, irq.c, mouse.c, mouse_cb.asm, vga_modex.asm, xib.asm
3. res, engine, thirdparty, core (shared library)
4. game, app (src/CODE1, src/CODE2 gone)
5. tests (2.7), tools, docs

## Findings that changed the plan of 4.6 (each recorded in layout-plan.txt)

- inline expansion (-oe, CODE.2): the stream reader stays with the sprite loader (res/sprite.c); m3ac80's type
  predicates stay with the view functions after them (engine/view/sprites.c, not cut); m1eee0's party / item /
  inventory functions expand each other (not cut); quest flags stay with story_event_dispatch (game/story/events.c).
- a string literal used in two files of one module becomes two constants (CONST grows, `_DATA` moves): the users of
  "COLORS" of m13a78 and m2c0c0 stay in one file each; m23f70 not cut ("IRMGARDE" in a data initialiser and two
  functions).  relayout.py warns about such literals.
- cross-function tail jumps (`jz` into the epilogue of the function ahead): options_* of m13a78 stay in
  game/ui/menu.c, view_set_palette_set stays behind script_run_timed_triggers in app/code2/main.c.
- m13810: sintab_pool_alloc has an initialised function-local static (its `_DATA` must stay with the module):
  not cut.  m26810: one fragment by rule (compiler heap state).
- the inventory missed one function: CODE.1 `cursor_flip_page` (FUN_000153e4, a K&R definition) - 1019 C functions.

## Tests (2.7)

- manifest items `link=` / `replace=` name source files `src/...` (the runner also accepts a function or object
  name); `make test CONFIG=modular`.  Exact links the same module objects as before.
- drivers moved to tests/<layer>/<area>/ (by the files their `covers:` functions are in), fakes to
  tests/fake/{irq,mouse,script}/.
- 5 expected files regenerated from the exact build (item, ui1, spbk1, rest1, opts1): their tests observed absolute
  addresses of constants (a fake logged pal_load's file-name pointer as an int; t_item's region CRC included string
  and function pointers), which the modular link places elsewhere.  Both now observe layout-independent values.

## Exit results (tag `phase2`)

- clean clone: `make exact` both SHA-1 OK; `make modular` gate b PASS for both programs (CODE.2: 790 functions, 531
  data objects, 301 constants equivalent; data layout identical; empty allow-list); `make names-check` OK.
- `make test` with game data: exact 98 ok (445 s), `CONFIG=modular` 98 ok (456 s).
- mutation (sample: lzss, dice, strm, item, both programs): 64 of 64 mutants killed; the full run was done at
  `phase1` on the same objects.
- `tools/refactor/isrshared.py` reads modules through the fragment reader and reproduces `isr_shared.csv` byte for
  byte.
