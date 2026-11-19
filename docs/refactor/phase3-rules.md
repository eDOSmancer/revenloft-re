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
- Only one DOSBox-X job at a time per worktree (builds and test runs share `build/`).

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
  name of at most 8 characters; place a code-only file after the code objects of its layer, behind the data spine,
  so that the data layout of the existing objects does not move).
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

    make                           modular build + gate b against the reference, both programs: PASS; every
                                   difference is on the allow-list, nothing missing, data layout identical
    make names-check               fragment markers / lists OK, names check OK, names verify OK (modules holding an
                                   allow-listed symbol are not compared; headers that changed are reported; verify
                                   compares identifier tokens only - a changed constant or operator is not seen
                                   there, gate b is the check of the code)
    make test                      the whole suite on the modular build: all ok (the unit and the integration
                                   tests, with GAMEDIR / GAMEISO set) - the same expected files as on the reference
    make test CONFIG=reference     all ok (it only has to be rerun when tests changed; the coverage gate reads it)
    make coverage-gate             every function that differs from the reference or is on the allow-list is the
                                   `covers:` target of a test that passed on the reference: OK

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
- One DOSBox-X job at a time per worktree; do not touch other worktrees or the main checkout.
- If the permission system refuses an action, do not work around it: report it.

## 7. Times (with game data, this machine)

`make reference` from scratch about 3 minutes; `make` from scratch about 2 minutes, a few seconds when nothing
changed apart from gate b (about 10 s per program); `make test` about 450 s per configuration (unit tests about
20 s per program, the integration runs the rest; `T=...` for one test).
