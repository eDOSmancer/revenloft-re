# Phase 3 rules: how a step changes a function (docs/REFACTOR.md 6.4)

For the agents of steps 3.1 - 3.12. Each step works in its own worktree and branch; this file is the procedure.
What it rests on: the modular build of the working tree is the product (`make`); the exact build of tag `phase2`
is the **reference** (`make reference`, built in `build/ref/src/build` from a pristine `git archive phase2`). Every
expected test value comes from the reference, and every function that is not on the allow-list
`link/modular/allow.txt` must stay gate-b equivalent to it.

## 0. Set-up (once per worktree)

- `build.cfg` paths are relative (`tools/watcom`, `tools/dos4gw` are your symlinks or copies); the reference's
  export gets the same tools through the environment. For the tests with game data: `GAMEDIR`, `GAMEISO`
  (`build.cfg [tests]` or the environment).
- `make reference` (about 3 minutes the first time, a no-op afterwards: it checks the stamp and both SHA-1).
- `make` (modular build + gate b, both programs) and `make test CONFIG=reference` once, so that
  `build/test/results-reference.json` exists. All of it must be green before you change anything; if it is not,
  stop and report.
- Only one test run (`make test`, `make gates`, ...) or build at a time per worktree (they share `build/`); inside
  it `J=N` runs up to N DOSBox-X processes at once, each in its own directory.

## 1. Before the change: a test that names the function and is green on the reference

For every function F the step will change (its body, its signature, or its callers' view of it):

1. Find its tests: `grep -rn 'covers:.*\bF\b' tests/` (new or original name). If F is named in a `covers:` line of
   a test that is in `tests/manifest.txt`, go to 4.
2. Otherwise write or extend one (docs/REFACTOR.md 5.5 / 5.6; `tests/t.h`): a driver under `tests/<layer>/<area>/`
   with `/* covers: F ... */`, inputs chosen by the rules of 5.5 ("Choosing inputs"), and a manifest line. Link the
   game's code by **function name** or by a `src/...` file that exists at tag `phase2` (the reference resolves
   `link=` / `replace=` items in its own tree; a file made in phase 3 does not exist there). Use new names; the
   runner translates them to the original names for both configurations, so a later rename in `names/*.csv` keeps
   working. The driver must compile against the working tree's `include/` and use only declarations that hold for
   the reference as well.
3. Break it once in a scratch copy (a changed constant, a swapped branch) or with `make mutate T=name
   CONFIG=reference`, and see the test fail. Undo.
4. `make test CONFIG=reference T="name ..."` must say `ok` (or `NO-EXPECTED` for a new test, then:)
   `make goldens T="name ..."` writes its expected file from the reference only. A committed file under
   `tests/expected/` must not change except deliberately (a new test, or a changed test with the reason in the
   commit); a diff of an existing file is a finding - report it, do not commit it. Goldens from game data go to
   `tests/expected-local/` (ignored) and are never committed.
5. Rerun `make test CONFIG=reference T="name ..."`: `ok`. This records the verdict in
   `build/test/results-reference.json`, which `make coverage-gate` reads (a verdict counts only while the test's
   files and its expected file are unchanged).
6. **Commit the test first** (its own commit, before any change of F): driver, manifest line, committed expected
   files.

A test of a function that exists only after the step (made in phase 3: `on_tick`, a `pf_*` backend function)
cannot run on the reference: mark its manifest line `modular-only`. The runner skips it in the reference
configuration with a note. Its expected file is written with
`python3 tools/refactor/testrun.py --goldens --config=modular NAME` (only modular-only tests, only by name), and
its values must be derived from reference output that a reference test prints for the same inputs (the commit
says which test and which lines; 6.4 step 3.11 describes the chain). A modular-only test never certifies a change
of an existing function; that is what the reference tests are for.

## 2. The change

- Change only the functions of your step. A function body stays in its fragment region (the `@fragment` marker
  above it); never delete, renumber or reorder markers and never move a line across a marker: the markers still
  give each program its view of a file both programs share, and `tools/fragments.py check` (every build) must
  stay OK.
- New code (new functions, new declarations, new objects) goes into `@modular` regions (`/* @modular CODE2 */`,
  `/* @modular CODE1 CODE2 */`), which only the modular build compiles. A new source file starts with such a
  marker on its first line and gets a line in `link/modular/<PROG>/order.txt` (`c OBJ src/... FLAGS`, an object
  name of at most 8 characters; place it after the code objects of its layer, behind the data spine). Since
  step 3.9z the data may move: new data objects (initialised or not) are ordinary C definitions in the new file,
  and gate b compares the reference's data by symbol (section 4); no data in the code segment to keep addresses.
- Names: new names of existing symbols go through `names/*.csv` and `tools/names.py apply new` as before. A
  function made in phase 3 has no row (it has no original); its name must not be a database name.
- No stand-in is added without a `STANDIN` mark; no change outside `src/`, `include/`, `tests/`, `link/modular/`,
  `names/` and the documents your step names.

## 3. The allow-list

For every function F whose machine code now differs from the reference, or that the step removes, add one line to
`link/modular/allow.txt`, in the commit that changes F:

    F  3.N  test1,test2        # optional note

`F` is its new or original name (`CODE1:` / `CODE2:` restricts the line to one program; without a prefix a shared
new name covers both), `3.N` the step id, then the tests from 1 that declare F and passed on the reference. Keep
the file sorted by step, then name (worktrees of other steps add lines to the same file; sorted single lines
merge cleanly). Do not list functions that are new, and do not list a function "to be safe": `make` prints entries
that are still equivalent ("on the allow-list but equivalent"); remove such an entry unless the step still changes
the function. A data object that changes or moves goes on the list the same way; its certificate is the tests of
the functions that use it.

## 4. The gates (all must pass before a commit that changes code)

`make gates [J=N]` runs all of them in this order, with the game data set (GAMEDIR / GAMEISO), stops at the first
failure and prints one table (gate, result, counts, seconds; logs in build/gates/): `make`, `make PERTURB=1`,
`make IMPL=c`, `make IMPL=c PERTURB=1` (each a build with gate b), `make names-check`, `make layers`, `make test`,
`make test CONFIG=reference`, `make coverage-gate`, `make test PERTURB=1`, `make test IMPL=c`, `make cref`,
`make test IMPL=c PERTURB=1`, `make test-slow` (`tools/refactor/gates.py --list`; `make gates FROM='GATE'` resumes at a
gate - a failure prints that command - and `ONLY='GATE,GATE'` runs only those).
About 12 minutes with J=6 (one after the other, J=1: about 90). `make gates-quick [SINCE=commit]` is the
per-commit subset while working: `make` (build + gate b) and the tests the files changed since SINCE reach (default
since lane 4.X2: the merge-base of HEAD with the branch's upstream or with refactor-int - every change of the lane,
committed or not, also after a merge; `SINCE=HEAD`: the uncommitted changes only; the output names the range) (their own files, the sources they link, the functions of their `covers:` lines, the headers these include;
a change under tools/, names/, link/ or of the framework: all tests); the last commit of a step runs `make gates`.
The verdicts of `J=N` are those of J=1 (the runner gives every DOSBox-X its own directory; tests marked `serial`
in the manifest run alone); `CACHE=0` bypasses the tool cache build/cache.

    make                           modular build + gate b against the reference, both programs: PASS; every
                                   difference is on the allow-list, nothing missing; data compared by symbol, not by
                                   address: every data object of the reference not on the allow-list exists with the
                                   same size and initial content (relocated fields by the symbol + offset they point
                                   to), every uninitialised object with the same size, the constants are the same
                                   multiset; new data objects are listed; the pairs of link/modular/adjacent.txt
                                   (objects the original reads across at run time) keep their distance; the code
                                   of a game assembler object ahead of its first public symbol is compared as
                                   LAB_<object address> (allow-list and covers: name it so); the data layout is
                                   reported, not required.  The state map (step 3.10): link/modular/statemap.txt
                                   (`PROG:OLD OBJECT OFFSET SIZE`, generated by tools/refactor/statemap.py from
                                   include/c<n>state.h) says that the original global OLD is the member of the state
                                   object OBJECT at OFFSET; in the modular build OBJECT stands for its members, each
                                   compared as the global it replaces: a relocation into a member counts as OLD + the
                                   offset inside the member, the member's size and initial content are compared with
                                   OLD's, and a function whose bytes are identical and whose relocations agree after
                                   the map is equivalent (no allow-list line); a relocation computed ahead of a member
                                   (`tbl[k - 1]`, at most the member's size ahead of it) is equivalent when A and B
                                   point the same distance ahead of the same member; the members must cover the
                                   object without a gap (`state objects: MAPPED`, else gate b fails).  The call map
                                   (step 3.14): link/modular/callmap.txt (`[CODE1:|CODE2:]E P`) says that the engine /
                                   res function E is a pass-through of the platform function P.  Gate b first
                                   verifies every entry from B's linked code: E's bytes, alignment filler aside, are
                                   exactly `jmp P`, or k times `push dword [esp+4k]`, `call P`, `add esp,4k`, `ret`
                                   (k > 0 stack arguments, -3s) - E hands P the caller's argument words unchanged and
                                   returns what P returns; any other entry is `call map: BROKEN` and gate b fails.  Then
                                   a direct call or jump (rel32) to E in a function of B counts as one to P: a function
                                   whose bytes are identical and whose only change is that a call's target moved from
                                   P to its pass-through E is equivalent (no allow-list line); an address of E taken
                                   as data is still compared as E.  names verify reads an identifier E as P, and an
                                   include of the service headers c<n>svc.h / res_svc.h as one of c<n>pf.h / pf_file.h
                                   (`call map: VERIFIED`)
    make PERTURB=1                 the product linked with two perturbation objects (data, BSS, a constant, code; one
                                   ahead of the game's objects, one in the data spine; build/modular-p1) and gate b on
                                   it: PASS - the gate does not rest on where the linker put things
    make test PERTURB=1            the layout-independence gate: the whole suite with the perturbation objects linked
                                   first and behind the first game object of every unit test program, and into every
                                   relinked game: all ok with the same expected files (no test depends on the address
                                   of data or BSS, the distance between unrelated objects, the stack or the heap)
    make names-check               fragment markers / lists OK, names check OK, names verify OK (modules holding an
                                   allow-listed symbol are not compared, nor modules that include c<n>state.h - their
                                   globals became g->member by design, gate b with the state map checks their code;
                                   headers that changed are reported; verify
                                   compares identifier tokens only - a changed constant or operator is not seen
                                   there, gate b is the check of the code)
    make test                      the whole suite on the modular build: all ok (the unit and the integration
                                   tests, with GAMEDIR / GAMEISO set) - the same expected files as on the reference
    make test CONFIG=reference     all ok (it only has to be rerun when tests changed; the coverage gate reads it)
    make coverage-gate             every function that differs from the reference or is on the allow-list is the
                                   `covers:` target of a test that passed on the reference: OK
    make layers                    no upward call between the layers (tools/refactor/layers.py --check on the
                                   objects of the modular build: 0 in both programs; since step 3.13); a function
                                   whose body lies in a file of the wrong layer counts in the layer that
                                   docs/refactor/reclass.csv gives it (one line with the reason; it moves in phase
                                   4); since step 3.14 also the other exit checks (layers.py --exit-checks): no file
                                   under src/game includes a platform header, no game-layer function calls a
                                   platform-layer function, no resource-layer function calls a draw function - 0 in
                                   both programs; then reported only: the engine's DOS headers, DOS services of the C
                                   library and platform functions without a pf_ name (--engine)
    make host-test                 must not get worse: every unit test of tests/host.txt (the committed list is the
                                   reference) builds natively with gcc -m32 and is ok against the same expected files
                                   (tools/port/hosttest.py, docs/refactor/port-probe.md; needs make IMPL=c and make
                                   reference). A test that drops out is fixed, not removed from the list; a test that
                                   newly passes may be added

A test that is ok on the reference and DIFF on the modular build means the change altered behaviour: fix the change,
never the expected file. `make exact` is a diagnostic only from the first allow-list entry on (its SHA-1 cannot
match; it reports the mismatch and does not fail).

## 5. Commits

- On your step's branch only; never push. The repository signs commits. Each message ends with the line
  `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Order: (1) tests + expected files, green on the reference; (2) the change of one function or one closely related
  group, with its allow-list lines, all gates of 4 green. The message names the step, the functions changed and
  the tests that certify them, and says what the gates printed (gate b counts, tests ok counts).
- Committed files carry no personal data, no absolute home paths and no game data (no bytes of game files, saves,
  levels or screenshots); game-data goldens stay in `tests/expected-local/`. The game files are read only and are
  never copied into the repository.
- Do not rewrite committed expected files except deliberately and explained in the commit.
- No new planning documents; findings go into the step's commit message or the document your step names.

## 6. Process hygiene

- Never `pgrep -f` / `pkill -f`; stop only processes you started, by PID.
- No open-ended waits: any single wait at most 8 minutes, then look at the output.
- No deletes with globs, no `rm -rf`, no `find -delete`, no deletes after a `cd`; `make clean` removes `build/`.
- One test run (`make test` / `make gates`) or build at a time per worktree; do not touch other worktrees or the
  main checkout.
- If the permission system refuses an action, do not work around it: report it.

## 7. Times (with game data, this machine)

`make reference` from scratch about 75 s; `make` from scratch about 35 s with J=6 (160 s with J=1), the PERTURB / IMPL=c
builds then about 5 s each (their objects come from the cache), a few seconds when nothing changed apart from gate
b; `make test` about 120 s per configuration with J=6 (about 100 s with J=8, 900 s with J=1: unit tests about 400 s,
integration runs the rest; the longest chain is chars1 then cine1, about 85 s); `make goldens` about 170 s;
`make gates` about 12 minutes (90 with J=1); `T=...` for one test.  The slow tests (irqauto, irqhw) depend on the
load of the whole machine (irqauto loses keys with every core busy): they run alone, but jobs of other worktrees
can still disturb them - rerun `make test-slow` once before you look for a cause.  Since the tools lane of phase 4
(4.X0) their DOSBox-X gets the best scheduling an unprivileged process may have (tools/dos.py: a session and so a
scheduler autogroup of its own, nice down to what RLIMIT_NICE allows), and `make gates` reruns a failing slow test
twice more alone: DIFF in 3 of 3 fails the gate, a pass in a rerun is reported in the counts column as "flaky under
load (n of 3)" (n = the failed runs) and the gate passes.  The gates run one after the other, so nothing else of the
worktree runs beside test-slow.

## 8. C references of assembler routines (step 3.9 and the steps that reuse it)

Assembler and C are two implementations behind one function name (docs/REFACTOR.md 4.7, decision 7.5). The
assembler stays the DOS default and the certified original; the C reference is an alternative implementation that
the build selects, and the same tests, with the same expected files (captured from the assembler on the reference),
run against both.

- **Where.** A C reference is a new file, first line `/* @modular CODE1 CODE2 */` (or one program), next to the
  layer it belongs to (`src/res/lzss.c` for `src/res/x86/lzss.asm`). It includes `include/c1xref.h` / `c2xref.h` (one per program: a header both programs include must not name
  program-specific symbols; a shared C file includes each from a region of its program), which declare
  every routine that has a C reference with its calling convention (`#pragma aux` for register calls, e.g.
  `vga_pixel_address`) and the data of the assembler modules the references use. It defines the replaced routines
  under their names (new names; the build translates them) and nothing else public: helpers are `static`. It holds
  **no data** (no initialised or static objects, no string literals): the data stays in the assembler object, so
  the data layout of the IMPL=c build is the reference's. Compiled with the program's original compiler,
  `-3s -ox -s`, no library calls (loops instead of memcpy / memset; the compilers have no 64-bit type: products and
  divisions wider than 32 bits are written out).
- **Selection.** One line per C reference in `link/modular/<PROG>/order.txt`, kind `cref`, placed after the code
  objects of its layer: `cref  lzssc  src/res/lzss.c  -3s -ox -s`. The default build ignores `cref` lines (it stays
  gate-b equivalent to the reference with the assembler in place, and the replaced routines get **no** allow-list
  entry). `make IMPL=c` (tools/build.py `--impl c`) builds `build/modular-c/`: every `cref` object is compiled and
  linked, and each assembler object is assembled with the routines a C reference defines renamed `NAME_asm` (they
  stay in the image, public, so nothing else moves) and the local data labels a C reference uses made public.
  `IMPL=c:OBJ,OBJ` takes only these `cref` objects: the unit of selection is the C file, so a group of routines
  that must change together (they share state: the LZSS ring) is one file. `build/modular-c/<PROG>/link/IMPL.TXT`
  lists what was replaced. A routine that is still called inside its own assembler file by its public name stops
  the build (the caller would keep the assembler version): replace the caller too, or keep both in assembler.
- **Gate b in IMPL=c.** `make IMPL=c` runs gate b against the reference as well: the routines of IMPL.TXT are
  allowed to differ there (and only there; lediff reads IMPL.TXT next to B's map), the exported labels are not
  symbols of B, everything else must be equivalent (the data layout is reported, as in the default configuration:
  a data object moved as a whole - the IMPL=c code object growing past a 64 KB step, so that the linker places the
  data object 64 KB higher - is accepted, since gate b compares data and references by symbol).
- **Tests.** `make test IMPL=c` (testrun.py `--impl=c`) runs the suite on the objects of `build/modular-c`: a unit
  test that links an assembler file also links the C references of its routines, so the test's `covers:` routines
  run as C; integration tests relink the IMPL=c program. The expected files are the same (no goldens from IMPL=c);
  verdicts go to `build/test/results-modular-c.json`. The integration results must not depend on where the heap
  lies (the IMPL=c program is larger; with all C references linked its heap blocks lie 8 KB higher): the `res`
  listing of `tests/fake/script/prog_c2.c` hashes a font block (whose first dword is a heap pointer) without the
  pointer and continues over the sprite set it points to, and `relink.py` drops the CRC of the whole data segment.
- **The procedure** for a routine: (1) find its tests (`covers:`), green on the reference; extend them (reference
  first, rule 1) where a branch of the routine is not taken or where the C version could differ unseen (a state
  the routine leaves: registers callers depend on, VGA registers, static data, its own patched code); (2) write the
  reference so that it reproduces the assembler's observable behaviour on the vectors, original defects included
  (they are documented, not fixed: docs/refactor/original-bugs.md); inputs on which the assembler crashes or loops
  for ever are not vectors and need not match; registers matter only where a caller depends on them: read the
  callers (assembler callers in particular; a C caller assumes the convention, which the compiled C keeps);
  (3) `make IMPL=c`, `make test IMPL=c`: the tests ok; (4) break it once: one deliberate fault in the reference
  (scratch copy) must make a test DIFF; if none does, extend the vectors (reference first); (5) `tools/refactor/
  cref.py --write`, fill in the `break_it` column of `docs/refactor/cref.csv` (fault and the test line that caught
  it); `make cref` must say ok for every routine. A commit that adds C references runs all gates of section 4 in
  the default configuration plus `make IMPL=c`, `make test IMPL=c` and `make cref`.
