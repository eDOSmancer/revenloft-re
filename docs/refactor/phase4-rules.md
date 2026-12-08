# Phase 4 rules: how a lane changes a function (docs/REFACTOR.md 6.5)

For the agents of the phase 4 lanes (docs/refactor/phase4-lanes.md). Each lane works in its own worktree and branch;
this file is the procedure, and it is binding as docs/refactor/phase3-rules.md was for phase 3 (its sections 0, 5, 6,
7 and 8 still hold where this file does not say otherwise). What changes against phase 3: a function may now leave
byte equivalence. Its certificate is its tests (gate c', with the integration runs d' as the net), and the tests must
have been shown to decide the function's branches before it was changed.

Two references:

- the **reference** = the exact build of tag `phase2` (`make reference`, build/ref/src/build): every golden of
  anything that existed at tag phase2 comes from it, as in phase 3;
- the **phase 3 build** = the modular build of tag `phase3` (`make phase3ref`, build/ref3/src/build/modular;
  tools/refactor/phase3ref.py): the goldens of functions made in phase 3 (they have no reference) come from it
  (`CONFIG=phase3`: the present tests, runner and manifest with that build's objects; without T= every test that can
  run there - lane 4.X2: all 212 ok; `make goldens CONFIG=phase3` without T= rewrites the expected files of every
  modular-only test that can run there, lane 4.X4: on an unchanged tree only their header lines change), and it is the
  base of gate **b4**.

## 0. Set-up (once per worktree)

As phase3-rules section 0, then:

- `make reference` (75 s), `make` - which now also builds the phase 3 build (`make phase3ref`, about 2 minutes the
  first time: the export's modular build; a no-op afterwards) and runs gate b4.
- `make goldens` with the game data (`. env.sh`: GAMEDIR / GAMEISO), then `git checkout -- tests/expected` (the
  header lines of some committed expected files are stale; their bodies are not), then the data goldens of the
  modular-only tests: `python3 tools/refactor/testrun.py --goldens --config=modular fmt2`.
- `make test CONFIG=reference` once (build/test/results-reference.json; `make phase4-check` reads it).
- Everything green (`make gates J=6`) before you change anything; if not, stop and report.

## 1. Unit of work

A **function** (its body, signature or its callers' view of it), or a **symbol** (a multi-type symbol made one
declaration, a data object retyped) or a **record type** (per-function views of one record replaced by one shared
type) together with **all** its users. A lane owns a file set (docs/refactor/phase4-lanes.md); a symbol or record
type lane owns the declarations of its symbols in every file, and nothing else in those files.

## 2. Before a change: tested and reviewed, committed first

For every function F the change will make differ from the phase 3 build (gate b4 tells you; `make check-b4`):

1. **Tests.** `grep -rn 'covers:.*\bF\b' tests/` (new or original name): at least one test in tests/manifest.txt
   declares F. None: write one (phase3-rules section 1, steps 2-3; docs/REFACTOR.md 5.5 "Choosing inputs").
2. **Green before.** `make test CONFIG=reference T="test ..."` says ok - for a function made in phase 3 (no row in
   names/*.csv, not in the reference) `make test CONFIG=phase3 T="test ..."` instead, its test marked `modular-only`.
3. **Branch review**, written into the test's own file (the driver, a test-side part file of its `link=`, or the
   script of an integration test), one block per function, format in section 3. Read F's text **at tag phase3**
   (build/ref3/src, the version you start from) and give every `if`, every `case` / `default` label, every loop
   (`for`, `while`, `do`) and every `?:` one line that names the case(s) of the test that take it - and, for an `if`
   and a loop exit, the case that does not. A short-circuit `&&` / `||` gets one operand per case on its `if` line.
   A branch no case takes is listed `unreached:` with the reason (inputs outside the function's domain, the caller
   never passes them - say which caller; an error exit that ends the program; a defect path pinned elsewhere).
4. **Mutation evidence.** `make mutate-branches F=F T="test" CONFIG=reference` (or `CONFIG=modular` for a phase 3
   function: the phase 3 build's objects are not linked by the runner; the modular build is the same code until your
   change): every conditional jump of F's machine code inverted in turn, the test run against each mutant (a unit
   test, or an integration test: the object is mutated before the relink and each mutant is one run of the test with
   its own runs= / timeout=; F may be a static function, `OBJ:NAME` when several linked objects have the name, or
   `OBJ:A-B`, a code range of OBJ; `IMPL=c` reaches the C references linked through link/IMPL.TXT). Record
   the result line in the block (`mutate-branches: K of N killed`). Every surviving site (`+0x2a jne ...`) is named in
   the block with its reason: an equivalent mutant (the two arms do the same, a bound that cannot be reached), or an
   unreached branch - or the test gets a case (step 5). The runner records the run in
   tests/mutation/<test>/<CODE1|CODE2>/<F>.json (one file per test, program and F; `:` of F written `@`), keyed by
   the test's files without the review blocks (writing the block afterwards keeps the record valid; any other edit of
   the test's files during or after the run stales it - do not edit them while a run goes on); `make phase4-check`
   compares.  The records are part of the repository (lane 4.V5; tools/refactor/mutrec.py): **commit the record files
   with the test** (step 6; a rerun after a change of the test files with the commit that changes them), so that they
   travel with the lane's branch and merge with other lanes' without conflict (a conflict is two runs of one test and
   function: keep the one whose `files` is the test's current key, or run again).  A record carries the commit HEAD
   named when it was run (`base`) besides its time; "made after commit C" (2a point 3, the transition of 2a point 5)
   means C is an ancestor of, or the same as, `base` - a record without `base` (imported from a worktree's
   build/test/mutate-branches.json of before 4.V5: `python3 tools/refactor/mutrec.py import FILE`) is decided by its
   time against C's commit time.  `python3 tools/refactor/mutrec.py list [TEST]` lists them.  The key (testrun.py files_key) also holds the test's manifest
   options, as they change the program built or what is compared (link=, newlink=, stubs, init=, span=, args=, pre=,
   fakes=, replace=, script=, setup=, ... - and a fake shared by two tests is a file of both), except `serial`,
   `stubpack` and `timeout=` (lane 4.X2: raising a time limit leaves the records valid; a record written before
   still counts while its timeout= is unchanged).
   **The record's code key (lane 4.X1).**  The test's files are half of what a record depends on; the other half is the
   code that was mutated.  A record therefore carries `code`: the SHA-1 of F's bytes in the object the run mutated, in
   the record's configuration, with every relocated field zeroed and each relocation as (offset, kind, target), the
   target normalised as gate b4 normalises it (a member of a state object is its original name + the offset inside the
   member, so a member that moves keeps the key; another symbol its name + addend; a target inside the file's own
   segments - a literal, a static object - the segment's name; testrun.code_key).  A record is **stale** when its
   `code` is not the key of F in today's build of that configuration, or when it has none: `make phase4-check` then
   treats it as absent (a note; `--strict`, the gates' mode: the entry fails), exactly as a record for other test
   files.  Consequences: a record of `CONFIG=reference` is of the reference's code and never goes stale by code (the
   reference does not change); a record of a modular configuration goes stale with every change of F's code -
   **after a change of a function whose record is modular, run `make mutate-branches` again on the changed code** and
   put today's result into the block by *adding* a line (`*   4.X1: today's code: mutate-branches: K of N killed
   (CONFIG=modular)`; the check compares the block's last such line with the record; earlier lines stay as the history
   of what the review saw), a new survivor named with its reason or given a case (step 5).  `python3
   tools/refactor/mutrec.py stale` lists the stale records with their commands; the check runs a self-check of the
   key with every run (phase4check.code_key_check: a record with the key of a one-jump mutant of the object, and one
   without a key, must be refused - a failing row `code key` otherwise).  Found by lanes 4.A1b / 4.A1d: seven records
   on file were of code older than the build's and nothing noticed.  At the introduction the 211 records of
   CONFIG=reference were keyed from the reference build (`mutrec.py key-reference`) and the 170 modular ones run again.
   **The code a listed function has today (lane 4.X5).**  The code key left one hole: a record of `CONFIG=reference` is of
   the code *before* the function's first change and never goes stale, so a function whose only record is such a one
   could be changed again - it is on a list, gate b4 lets it differ - and nothing noticed.  `make phase4-check` therefore
   also asks, for every entry whose accepted record is not of a modular configuration, whether the function's code in
   today's modular build is known: its key (testrun.code_key, the build of `make`) must be the key of its line in
   **link/modular/codekeys.txt**, the snapshot taken on the day the check was introduced (165 functions, `PROG ORIGINAL
   KEY  # new name, test (STEP)`; `phase4check.py --snapshot` wrote it once and refuses to write it again).  No line, or
   another key: a note, and with `--strict` (the gates) **the entry fails** - until a mutation run of a modular
   configuration on today's code is on record (`make mutate-branches F=... T=... CONFIG=modular`, its numbers added to
   the block as above), which is exactly "its records were rerun".  The snapshot is **closed**: the check compares the
   file with its lines in the commit that added it (git; nothing is stored outside the repository) and fails a line
   that was added or whose key was changed (row `code snapshot`); a line may only be removed, when the function has
   its modular run.  So for every change after lane 4.X5: **a function changed in phase 4 needs a mutation run of
   CONFIG=modular on the changed code** - also a function changed for the first time, whose review evidence before the
   change is the reference run (the reference run stays the evidence of step 3; the modular run after the change
   replaces the record, and the block gets the `today's code` line).  Self-check with every run
   (phase4check.snapshot_check, failing row `code snapshot`): the key of a one-jump mutant of a snapshot function's
   object, a missing line, a function that cannot be keyed, a line added to the closed list, a line with a new key and
   a malformed line must each be refused; today's code with its own key and a modular record without a line accepted.
   The function extents are the object's symbols (as for the record key): the last function of an object ends with the
   segment, so a function added behind it changes its key - the safe side.
5. **Missing cases first.** A branch without a case and without a valid `unreached:` reason gets a case: extend the
   test, take its golden from the reference (`make goldens T=test`) - or from the phase 3 build (`make goldens
   CONFIG=phase3 T=test`, modular-only tests only) - and check that only lines were **added** to the expected file
   (`git diff tests/expected`): a changed existing line is a finding, not a golden. Rerun step 2 and step 4.
6. **Commit the test first**: driver / part file with the review block, manifest line, expected files - its own
   commit, before any change of F. `make phase4-check` verifies this order from git (section 6).

Cases in a seeded loop are summarised in one CRC line (`mhitmon.crc=...`); such a line may be named for a branch when
the mutation of that branch is killed (step 4) and a counter of the line shows that the branch was taken (`hit=270`).

### 2a. A function changed by a second lane (lane 4.X3)

A function already on an earlier lane's list (L1) that a later lane (L2) changes again starts from L1's code, not from
tag phase3's: the review and the mutation evidence must be of that code.  The form, checked by `make phase4-check`
for every entry whose function an earlier list names as well:

1. **The review part of L2**, in the test commit (before L2's change): one or more lines `L2: ...` inside the existing
   block (`*   4.V3: the underline (if#3) through gfx_vline ...; the branches are those above`) - or, where L1
   changed the branch structure, an additional block whose header carries the step, `branch-review: NAME CODE2 (4.V3)`,
   complete as section 3 (counts, cases, its own `mutate-branches:` line).  Other lanes' lines of the block are not
   edited; L2 only adds.
2. **Mutation evidence again**: `make mutate-branches F=NAME T=TEST CONFIG=modular` on the code as L1 left it (the
   reference mutates the original code, not L1's).  When K or N change, the L2 part carries its own `mutate-branches:
   K of N killed (CONFIG=modular)` line: the check compares the last such line of the block with the record.
3. **What the check requires** (phase4check.later_lane_check): the entries of the two lanes lie on one line of history
   (L1's entry commit an ancestor of L2's; two lanes that changed the function on parallel branches fail: neither
   review saw the other's code; two entries in one commit fail); the first commit in which the block holds L2's part
   (a `L2:` line or the `(L2)` block) is a descendant of L1's entry commit and an ancestor of, not the same as, L2's
   entry commit; the function's text in that commit is its text just before L2's entry commit (the review saw the
   code the change starts from); the block's `if#` / `case#` / `loop#` / `cond#` lines are at least as many as that
   text has; and a mutation record of the test, when there is one with the test's current files, was made on a
   modular configuration and after L1's entry commit (on a tree holding it: the record's `base`, step 4).  Without a record the entry is
   noted, as any other (`--strict`: fails).
   Since lane 4.X1 the record must also be of today's code (step 4, the code key): the run made before L2's change
   is the evidence the review needs at the test commit, and it goes stale with L2's change - run it again after the
   change and add the line with today's numbers; the commit of the change (or the one after it) carries the new record.
4. The rest is as for any entry: L2's test passed on the reference (or the phase 3 build) with its current files, the
   list line in the commit of the change.
5. **Transition (integrator's; confirmed by the owner on 2026-11-25).**  Entries of lanes 4.V1 / 4.V2 merged before this rule
   existed (commit 681d2c6) are listed in link/modular/transition-2a.txt, reviewed after the fact on 2026-11-25; for
   them the check waives only the order of point 3 (L2's part committed before the change): the part must be committed
   after the change, on the text the change made, cover the branches before and after it, and a mutation record of a
   modular configuration made after the change is required (also without `--strict`).  The list is closed: a line
   whose change was committed after 681d2c6, or is not committed, is refused (a failing row of its own).

### 2b. Test configuration macros; a signature change (lane 4.X3)

Drivers and fakes (unit tests: testrun.py; the fakes of integration tests: relink.py) are compiled with
`-dTEST_CODE1` / `-dTEST_CODE2`, plus:

| configuration | TEST_MODULAR | TEST_PHASE3 | TEST_IMPL_C |
|---|---|---|---|
| reference (tag phase2), exact | - | - | - |
| phase 3 build (`CONFIG=phase3`) | defined | defined | - |
| the working tree's modular build (`make test`, PERTURB=) | defined | - | - |
| the same with `IMPL=c`, and the host build (hosttest.py) | defined | - | defined |

`TEST_PHASE3` is defined by a first line that the runner puts in front of every test-side C file it copies for the
phase 3 build (testrun.PHASE3_LINE: not a -d option - the DOS command line has 127 characters, and the tool cache keys
a compile by its text).  So `#if !defined(TEST_MODULAR) || defined(TEST_PHASE3)` selects the code of
tag phase3 and before; `#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)` the phase 4 code.

A change of a function's signature in phase 4 (a parameter type, a stream replaced by a handle, a pointer for an int)
is tested so: the driver keeps the old call for the old configurations and makes the new one for phase 4,

    #if !defined(TEST_MODULAR) || defined(TEST_PHASE3)     /* reference and tag phase3: the signature F had there */
        r = F(fp, k);
    #else                                                    /* phase 4: the new signature (lane 4.Xn) */
        r = F(handle, k);
    #endif

and the **expected file stays unchanged**: both calls must give the same lines.  Order: the test commit (section 2,
step 6) is made with the old call alone - the new one does not compile before the change; the commit of the change
puts the call in the `#if` form (the only test edit in that commit, named in its message), and then the test is run
again on the reference (or the phase 3 build: `make test CONFIG=phase3 T=...`) and in the modular configuration, and
the mutation run is repeated (the driver's files changed, so the records of the test commit are stale; phase4-check
asks for the runs).  A fake whose prototype changes is written the same way.

## 3. The branch review block

    /* branch-review: NAME [CODE1|CODE2] (STEP)
     *   source: <file> at phase3; case ids of tests/expected/<prog>/<test>.txt
     *   if#1    <condition as written>: taken CASE ...; not taken CASE ...
     *   case#1  <label>: CASE
     *   loop#1  <loop>: exit at the bound CASE; early exit CASE
     *   cond#1  <?:>: CASE / CASE
     *   none:   straight-line code                      (a function without any branch)
     *   unreached: <branch> - <reason>                  (also allowed at the end of an if / case line)
     *   mutate-branches: K of N killed (CONFIG=...); survivors: +0x.. <insn> (<reason>)
     *   cases added: <case ids> (STEP)                  (optional)
     */

A CASE is the first token of a line of the test's expected file; `prefix*` names every case with that prefix. The
block's lines are counted by kind: at least as many `if#`, `case#`, `loop#` and `cond#` lines as the function has at
tag phase3 (tools/refactor/phase4check.py counts them in its text, comments and literals masked).

## 4. The change classes and their proof

A change is behaviour-preserving if, on every input the tests give it, F produces the same **outputs** (return value,
out parameters), leaves the same **state** (every object the test hashes: its own write set and "nothing else
changed"), and makes the same **calls in the same order with the same arguments** to the services the tests log
(rng, sound, drawing, files, the clock, messages, the other game functions a test fakes). That is what an `ok` of the
same expected file means; a test that does not log a service F calls does not certify a change of the order of
those calls - log it first (step 5).

| class (inventory: tools/refactor/phase4work.py) | what the change is | proof |
|---|---|---|
| expression forms, temporaries (`standin-tie`, `standin-copy`, `standin-other`) | the copy chains, reused locals, block-local temporaries, `volatile`, `goto` written for register choices, rewritten as one would write them | the function's tests (section 2) |
| views (`standin-view`, `name-view`) | `(*(T *)((char *)&X + k))` and macros naming an original symbol inside another object become member / element access of X's declared type | the tests of every function using the view; the view macro is deleted with its last user |
| dead reads (`standin-dead`) | deleted | the tests (the read has no effect by construction; a `volatile` read of a device register is NOT a dead read: section 5) |
| casts (`standin-cast`, `ptr-int`) | retyping casts, K&R / byte-argument prototypes, pointers carried in `int` become typed pointers or handles; a record field that holds a pointer in a file format stays an integer of its size (the format, docs/REFACTOR.md 3.5) | the tests; `make warn` must not get worse |
| multi-type symbols (`multitype`) | every declaration of the symbol in the files removed except one in its area header (include/c<n><area>.h or the area's own header), with one type; the definition uses it | gate b4 for users whose code does not change (most do not: same type, same code); the tests for those that do; data: the object's bytes stay equal (gate b4 data compare) |
| record types (`standin-struct`, per-function view structs) | one `struct` in include/records.h / world.h (file formats) or the area header, members named once; every user switched in the same lane | as multi-type: b4 for unchanged code, the tests for the rest |
| moves (docs/refactor/reclass.csv) | a function body moved to the file of its layer (a new file: `@modular` marker, an order.txt line; `make layers` 0) | gate b4: a moved function that stays equivalent needs no list entry; one that changes (first-of-file effect, other declarations) is listed with its tests |
| pass-throughs -> services (link/modular/callmap.txt) | the pass-through E replaced by a real service (a res reader per file kind, the save-slot directory service, input events, the drawing primitives that clip) | the tests of every caller of E plus the integration runs that reach it; the callmap line goes with E |
| state structs and scalars | globals become members (`g->x`, CODE.1's struct, view_state); include/c<n>state.h and link/modular/statemap.txt | every user of the group on the list with its tests (as step 3.10); save / level round trips |
| rule / UI splits | as step 3.11: the rule function returns a result, the UI moves to game/ui | the integration test that reaches it, then unit tests of the rule function (phase 3 chain: golden from the integration golden, commit says which) |
| renames to pf_* | link/modular/renames.txt and tools/names.py rename (section 7, "Renames"); a function made in phase 3 gets a names row only if it never had one | gate b4 (a rename alone changes no code) |
| alignment, BSS fitting, farproc.h, xib.asm, db / org lines (`standin-align`) | deleted once the data layout no longer has to be the original's | the whole suite (make gates: PERTURB=1 and IMPL=c included); data objects may move (gate b compares by symbol) |

Not allowed in phase 4: a change of behaviour (phase 6), a new feature, a reformat of code you do not change, a
change of a test's expected file except added lines for new cases (step 5).

**A caller switched from a pass-through to the function it forwards to** (lane 4.X3; an engine function that calls
`gfx_copy_rect` where the forward calls `pf_video_copy_rect` with the same arguments).  Behaviour is the same by
construction, but the caller's code changes (its call's target), so gate b4 lists it and the procedure of section 2
applies in full: these rules have no reduced form for it - the branch review covers all the caller's branches, not
only the call, and the mutation evidence all its conditional jumps.  What it needs at the least:
- a test of the caller that reaches the call site (`covers:` the caller) and **logs the call**: the fake of the
  pass-through logs it, or the test reads back its effect; a test that neither logs nor sees the call does not
  certify the switch (section 4, first paragraph: log it first, step 5);
- the caller's review block (section 3; or, when the caller is already on an earlier list, the `L2:` lines of 2a)
  and `make mutate-branches F=CALLER T=TEST` on record, committed with the test before the change;
- where the test fakes the pass-through, a fake of the target at the new boundary that writes **the same log line**
  (as lane 4.V3's fakes of gfx_vline / gfx_hline log the platform line they draw): the expected file stays unchanged;
  the old fake stays for the configurations whose code still calls the pass-through (the phase 3 build; section 2b);
- the list entry in the commit of the change; the call map line (link/modular/callmap.txt) goes when the pass-through
  has no caller left.
Behaviour proven equal by reading the two functions is not a substitute for the test: there is no exemption from b4
for it.

## 5. Device code: timing and order

Class 4 functions (docs/refactor/testability.csv: `device`, `handler`, `callback`) and everything that touches ports,
video memory, the DPMI host, interrupt vectors or the interrupt flag: a test reads the result back from the emulated
device and shows the effect, not always the order of the accesses. For these:

- a `volatile`, a read before a write, a pair of port accesses, a `cli` / `sti` bracket or an access to an object of
  docs/refactor/isr_shared.csv is **kept** as it is unless the review says why the order cannot matter; the block gets
  a line `device:` listing each such access and what keeps it (unchanged / why it may change);
- the hardware-fired tests (`make test-slow`) run once more in the lane's last commit;
- these functions are listed in phase4-lanes.md (lane 4.D) and reviewed by hand by the integrator before merge.

## 6. Original defects

They are not fixed (docs/refactor/original-bugs.md; phase 6). A rewrite keeps the behaviour, defect included. Where
the behaviour depends on memory layout or on uninitialised memory - which natural C cannot keep (an unassigned result
is the caller's register in the original, an index past an object reads the neighbour that the link happened to put
there) - the defect is **pinned**: the rewrite keeps the same construct where that is natural C (the variable stays
unassigned on that path, the index stays unchecked), the test does not probe it (the review lists it `unreached:` with
the defect id), and original-bugs.md gets an entry (new ids from B220 on; one entry per defect, column `test` names
the test). Where the defect is observable on the tests' inputs and depends on layout (B098, B149, B161-B163,
link/modular/adjacent.txt), the layout it reads is kept explicit: the object pair stays in adjacent.txt, or the read
becomes an explicit read of the object it reaches (a member, `list[count - 1]`), with the same value, and the entry
says so.

## 7. The phase 4 lists and gate b4 (what replaces gate b)

Every function or data object that differs from the phase 3 build after your change gets **one line** in your lane's
list `link/modular/phase4/<lane>.txt` (create it with a two-line header comment; a lane edits only its own file):

    [CODE1:|CODE2:]NAME  4.<lane>  TEST[,TEST...]   # what changed

NAME as in allow.txt (new or original name), STEP the lane id (4.0, 4.T1, 4.S12, 4.T3b, or a lane letter alone: 4.D,
4.H), the tests of section 2. The
line goes into the commit that changes NAME; never into the test commit. Gate b4 (`make`, `make check-b4`) compares
build/modular with the phase 3 build: every function, data object, uninitialised object and constant not on a phase 4
list must be equivalent (gate b with the phase 3 build as A, the state map read on both sides: section 8); a listed
symbol may differ or be missing. Gate b against
the reference (phase3-rules section 4) keeps running with the union of allow.txt and the phase 4 lists. So the byte
gate keeps guarding everything no lane has touched, and its equivalent count (`make phase4-status`) goes down as
phase 4 proceeds. A function made in phase 4 (new) is not listed. An entry that is still equivalent is reported by
lediff ("on the allow-list but equivalent"): remove it.  Since gate b4's state-map rule (section 8) a data object
moved into a state object is compared as the member of its original name, and a user whose code changes only in its
relocations into the state object is equivalent: neither is listed, and a data object needs no review block (lane
4.V5 removed 4.G1's 18 equivalent functions and 17 data objects; a function that differs from the phase 3 build
because an earlier lane changed it keeps its entry).

`make phase4-check` (= `coverage.py --since phase3`, tools/refactor/phase4check.py) checks, for every entry: the tests
exist, declare NAME and passed (reference, or phase 3 build for a phase 3 function) with their current files; the
review block is complete (counts, case ids, mutation record and survivors); the block was committed before the entry
and the function's text at that commit is its text at tag phase3. Where the text differs but no phase-4 list of that commit names the function, the check passes with a note: the type lanes of wave A changed text with identical code, and gate b4, which every commit passes, held such a function byte-equivalent to the phase 3 build, so the review was still made on unchanged code (owner's decision, 2026-11-24). An entry of a function that an earlier list names as well is also checked as section 2a says (the later lane's part of the review, its commit order and text, the mutation record's configuration and time). `--strict` (`make phase4-check STRICT=1`) also fails a missing mutation record; `make gates` runs the check strict since lane 4.G3 (every entry has its record in tests/mutation/).

**Renames (lane 4.R1).**  A rename changes no code (gate b4 keeps every renamed function equivalent: the build
translates the new name back to the original one).  The renames are lines of link/modular/renames.txt,
`[CODE1:|CODE2:]OLD NEW STEP  # note`, applied by `python3 tools/names.py rename [STEP]`: the database row (`new`,
`proposed`, a note in `evidence`, the summary text) and every tracked text file token-exact - in sources the code,
comments and `#pragma` strings, never another literal (a fake's log line keeps the name it printed: no expected file
changes) - except the files of names.RENAME_KEEP (history: REFACTOR.md's Status paragraphs, the phase 1 proposals,
the phase 2 / 3 records; the inventories the integrator regenerates; tests/expected, tests/mutation).  A function
made in phase 3 has no row: it gets one first, `original` its phase 3 name.  Then `python3 tools/refactor/mutrec.py
rekey HEAD` (before the commit): a mutation record whose key is its test's key at HEAD gets the key of the renamed
files when the test's files (and manifest options) are exactly HEAD's with the renames applied, file by file - else
it is left (stale, run again); a record of an old function name moves to the new name.  phase4-check follows an
entry across a rename: the list line, the review block's header and the function's text are looked up under the
names of the line as well (phase4check.aliases; entry and review commit: the oldest commit with the line or header
under any of them), and function texts are compared with the old names replaced by the new ones
(phase4check.same_text).  Its self-check (rename_check, a failing row `link/modular/renames.txt:K` of the report):
OLD was a name of the program at tag phase3, NEW is one now, and no file of src/ or include/ has OLD as a code token
any more - a line can only follow a name that is gone, never make two live functions one.

## 8. Gates

Per commit that changes code: `make gates-quick J=6` (the build with gate b and b4, names-check, the tests the change reaches),
`make phase4-check`, `make warn`. Per lane (its last commit): `make gates J=6` - the list of phase3-rules section 4
plus `phase4-check`, `warn` and `host-test` (tools/refactor/gates.py --list).

    make warn          every C file of the modular build compiled once more for diagnostics: the original compilers at
                       -wx (-zs, under DOSBox-X) and Open Watcom 2 / gcc -m32 through tools/port/probe.py; per file,
                       program and compiler the errors and warnings must not exceed docs/refactor/warn-baseline.csv
                       (the counts of tag phase3; a new file must be clean).  Lanes do not write the baseline: WRITE=1
                       lowers it on the integration branch after a merge (a ratchet; counts are only ever lowered)
                       Since lane 4.X5 a fourth compiler row, `ow2-wx`: Open Watcom 2 at -wx with EVERY diagnostic
                       counted (the rows ow2-dos / gcc32-rec count errors and the probe's portability classes only, ow2-dos
                       at -w1; they are unchanged).  It is a check added beside the others: its baseline rows started at
                       the counts of the day it was introduced (98 warnings in 19 units; warn.py --write introduces a
                       compiler the baseline has no row of at that run's counts, once) and are only lowered since
    make host-test     not worse: every unit of tests/host.txt ok natively (gcc -m32); a test that newly passes may be
                       added to tests/host.txt (one line)
    make phase4-status the remaining work per class and layer, the lists, b4 counts, host tests, syntax passes
    make names-check   fragments check, names check, and names verify (tools/names.py verify phase0-base --allow
                       link/modular/allow.txt), which in phase 4 compares as follows (lane 4.X0).  The code tokens of
                       each module's translation unit, back-translated to the original names, are compared with tag
                       phase0-base (or the last commit certified by SHA-1), with every `#pragma pack` line and every
                       `#include` line left out on both sides.  A module that holds a symbol of allow.txt or of a phase 4
                       list (link/modular/phase4/*.txt), or whose globals are state members, is reported only.  A module
                       whose tokens differ passes, reported as "tokens differ; gate b4: every symbol equivalent", when
                       the last gate b4 run (build/gates/b4.json, written by `make` / `make check-b4`) is newer than every
                       file of the module and found every function, data object and uninitialised object of the module
                       (names/<PROG>.csv, column module) equivalent to the phase 3 build; otherwise it fails.  So a
                       code-neutral edit (a declaration moved, a pack pair, a constant by its library name) needs `make`
                       before `make names-check`: run them in that order (make gates and gates-quick do).
    make exact         is not a gate and no longer builds: since phase 3 fragments use names declared in @modular
                       regions (the exact configuration's M10010.C: app_tick_hook, declared in src/app/code1/main.c's
                       @modular part, already at tag phase3).  The exact build of record is the reference (`make
                       reference`, tag phase2); `Code-tokens: certified by SHA-1` commits (names verify) need `make
                       exact` and are therefore not available in phase 4 - gate b4 replaces them.

**Gate b4's state-map rule (lane 4.X4; gate change mirroring gate b; approved by the owner on 2026-11-25).**  Gate b4 reads the state map on both sides, as gate b reads it on side B (phase3-rules section 4):
side A (the build of tag phase3) by tag phase3's link/modular/statemap.txt, its new names translated to the original
ones through tag phase3's names/<PROG>.csv; side B (build/modular) by the working tree's statemap.txt and names table
(tools/refactor/phase3ref.py b4, lediff.py `--statemap-a`).  On each side every state object is replaced by one symbol
per member, named as the original global the member stands for (column `original` of the names database), at the
object's address + the member's offset.  So:
- a relocation that points at member M + k on side A and at M + k on side B is equal - whichever state object holds M
  on either side, at whatever offset in it, in whatever order (a member inserted or removed ahead of M, M moved to
  another state object such as g_view);
- an object that is a member on one side and a global of its own on the other (a scalar moved into a state object in
  phase 4) is the same object exactly when its original name is the same: identity is the name in the names database,
  never the address; its users are compared as above and the object itself by size (uninitialised) or bytes;
- everything else stays as gate b decides it: another member, another offset inside the member, a relocation on one
  side only, and any byte outside a relocated field differ - another instruction, operand size, or addressing form (a
  base register + disp8 in place of an absolute disp32 has other bytes and another length: different, as in gate b);
- an address computed ahead of a member (`tbl[k - 1]`) is equal when it lies the same distance ahead of the same
  member on both sides (gate b's rule of step 3.10, unchanged);
- the members must cover each state object without a gap on both sides, and a member name that is also a symbol of
  its own in the same build is an error (`state objects: BROKEN`, b4 and gate b fail).
Assembler users (`g_x equ g_game+0XXXXh ; state member`) give the same relocations as C users and are compared by the
same rule.  An object that the original image names piece by piece (a record whose fields have names of
their own, a table cut into a first element and a rest) becomes one member that names all its pieces (lane 4.A1,
statemap.py: `struct clip_rect last_clip; /* g_last_clip_row, g_last_clip_col, ... */`): the map has one line per
piece, a pair of link/modular/adjacent.txt inside such a member is dropped (one object now).  Where the original's
names cut the parts otherwise than they are (a table's label one element ahead of it, the last byte of a table counted
to the next name), the members of the real parts follow each other and all but the first carry `/* +: ... */` (lane
4.A1c: `int con_hp_adjust[2][19]; /* g_con_hp_adjust: ... */` `unsigned char thac0[6][2]; /* +: ... */`): the group
stands for the originals the first line names, checked from the first member's offset to the last one's end; the map
is unchanged (one line per original), so the gates compare as before.  The rule's own cases (tools/refactor/b4rule.py: 23 cases, the negative ones above among them) run first
in every b4 (`make`, `make check-b4`; a failing case fails b4).

**The filler rule of gates b and b4 (lane 4.A1; a gate change made by the lane that frees the data layout - approved by the owner on 2026-11-30).**
The alignment fillers of the original image (`g_pad_*`: the bytes WCC386 leaves between two objects when it aligns the
second, defined as objects of their own while the image was reproduced) and the objects nothing refers to are no longer
defined.  They are listed in link/modular/fillers.txt (`[CODE1:|CODE2:]NAME STEP  # note`), which both gates read
(lediff.py `--fillers`):
- a listed object that the build no longer has is not missing, **provided no relocation of side A points into its
  extent** (the reference for gate b, the phase 3 build for b4): "nothing refers to it" is shown from the build, as for a
  deleted pass-through; an object some code or data refers to is refused (`fillers: BROKEN`, the gate fails).  A read
  that reaches a filler *across* the object ahead of it is no relocation into it: such a pair is a defect of
  link/modular/adjacent.txt and its filler stays defined (B330: g_doors_moving and the three bytes behind it; B202: the
  fifth portrait flag behind g_portrait_dirty_3; B098: the short that keeps g_lzss_sprite_mode the last byte ahead of
  g_kbd_held_keys).  Before a filler is listed, the accesses to the object ahead of it are checked in the reference's
  code for an operand that runs past its end (lane 4.A1 did so with a disassembly of every relocated instruction: only
  B330's) - and the whole suite decides: an index that runs past an object shows in no relocation (the tests found
  g_automap_pad_0d, a byte of the automap's wall tile table that the code indexes past its eight named entries: it is
  data and stays defined);
- the compiler still aligns, so the gaps exist in B without a name and elsewhere: while B lacks a listed filler, a data
  object whose extent in B is 1 to 3 bytes longer than in A, up to a next symbol on an even address, with no relocation
  in the extra bytes, is compared at its size in A (the gap holds the compiler's buffer contents, not zeros);
- a listed object that B still has is compared as any other; nothing else changes.
The fakes of the platform (src/platform/fake) kept their own definitions of five of these names until lane 4.A1d (test-side
files: irq_c1.c, mouse_c1.c, irq_c2.c, mouse_c2.c); they are gone, and the one record keyed by those files was run again.
*Unit tests.*  A test that takes the CRC of a module's data region (t_region: the objects of docs/refactor/globals.csv
from the first to the last, the bytes between them included) covers the fillers' bytes, which in the reference are the
compiler's buffer contents and in the build now unwritten gaps (zero after the link).  The runner writes the reference
image's bytes of each listed filler into the test's copy of the module object (testrun.fill_gaps: one LEDATA record
per filler, only where the object ahead of it is a symbol of the file and the gap behind it is there), so the regions
keep the reference's values and no expected line changes; the product's objects are not touched.  An unreferenced
object that is the *end* of such a region stays defined (CODE.1 g_snd_sfx_unused: t_snd's region m37d20.data).  The
relinked games of the integration tests get a generated object that declares XIB, XI, XIE in that order ahead of the
fakes (relink.py), which xib.asm did as a side effect.

**The module-split rule of gates b and b4 (lane 5.W; a gate change - approved by the owner on 2026-12-08).**
The owner's condition, word for word: *a module split is accepted when every loaded page byte and every symbol address
is identical (and the fixup records are the same set). Nothing weaker.*  An original module may be linked as several
objects - one module's code holding the code of two layers, as CODE.2's a45680 holds the engine's fixed-point helpers,
the AIL run-time and the scaled sprite drawer - only when it is listed in link/modular/splits.txt (`[CODE1:|CODE2:]OLD
STEP NEW1 NEW2 ...  # note`: the new objects in link order, one behind the other where the module was).  Gates b and b4
(lediff.py `--splits`; also the coverage gate and the layout audit, which attribute through the same tool) first verify
each listed split that the build links, over the old module's address range - every segment it has a part of, code and
data (lediff.verify_split):
- placement: the new objects' parts of a segment follow one another (no other object's part between them), the first
  lies where the old module's part would lie (its alignment applied to what ends ahead of it) and the last ends where
  the old one ends (the same length) - so no byte or symbol outside the range moves because of the split;
- symbols: every symbol of the old module (map and local symbols) at the same offset in the range, i.e. at the address
  it has in the unsplit link, and no other symbol in the range;
- fixups: the records whose field lies in the range are the same set on both sides - same offset, type and flags, a
  target in the range at the same offset of the same segment, a target outside it the same symbol + offset;
- bytes: every loaded byte the same, except inside such a fixup's field and the rel32 displacement of a call / jmp /
  jcc out of the range to the same symbol + offset (no call map).
Gate b's side A (the reference, tag phase2) and b4's (tag phase3) have the module elsewhere than build/modular, as every
module may lie elsewhere under these gates; the offsets in the range, and the out-of-range references by symbol, are
how "identical" reads there: the conditions above hold exactly when the range is, byte for byte and fixup for fixup,
what the unsplit module gives at B's place.  (Lane 5.W also compared the two builds of the same tree directly: CODE.2
with and without the split have the same objects, the same page bytes, the same fixup set - the records of three code
pages in another order - and the same map but the module names.)  Any difference fails the gate (`splits: BROKEN`), as
does a split linked incompletely.  Then the new objects are attributed as the old module (one module, one part per
segment, one code object), so that every extent and every reference reads as unsplit and the per-symbol comparison is
the usual one.  A module that is not listed is compared exactly as before.  The rule's own cases
(tools/refactor/splitrule.py: 22 - the split as linked and the module moved as a whole pass; a byte changed in a
function, in unnamed bytes or in the data, a symbol moved, missing or added, a fixup retargeted inside or outside the
range, missing or of another type, a call out of the module to another symbol, a call inside it changed, a placement
the unsplit module would not have, another object between the new ones, a range one byte longer, and a split linked
incompletely are each reported) run in every gate b / b4 that reads the list; a failing case fails the gate.
Listed: CODE2 a45680 = src/engine/view/x86/vmath.asm + src/thirdparty/ail/ail.asm + src/engine/view/x86/sprscale.asm
(lane 5.W; docs/refactor/native-inventory.md section 9 item 5).

**Platform code by design (lane 4.X1; an inventory rule, not a gate; approved by the owner on 2026-12-01).**  The inventory
(`make phase4-status`, docs/refactor/phase4-work.csv column `scope`; tools/refactor/phase4work.py scope_of) gives every
remaining mark one of three scopes, and the exit number of phase 4 is the count of the first:
- `open`: work that is left.  Every stand-in, view, cast, packing and incomplete-array class wherever it lies; the
  sources' own declarations of C library functions wherever they lie (they concern every compiler, Open Watcom 2 on
  DOS included); and every DOS construct (`__far`, `__interrupt`, int386, port access, <dos.h> ..., inline `#pragma
  aux` code, real-mode addresses, pointer / integer casts of the 64-bit probe) in a file above the platform
  interface - game, engine, res, app, core, the fake backend and every header they include.
- `dos`: the classes dos-construct, inline-pragma, absolute-address and ptr-int in a file of the DOS backend
  (src/platform/dos/), of the DOS sound library (src/thirdparty/ail/) or of a header only the backends include
  (phase4work.DOS_HEADERS: pf_dos.h, c1pfdos.h, c2pfdos.h).  This code *is* the DOS platform (handlers, DPMI and BIOS
  calls, VGA registers, driver callbacks, arithmetic on real-mode addresses); DOS stays a target (the owner's decision
  of 2026-11-29), it is never compiled for another one, so it is not a mark to remove.
- `cref`: port access and video memory addresses in the C reference of an assembler routine outside the DOS backend
  (a `cref` line of link/modular/<PROG>/order.txt under src/engine).  The twin of a DOS fast path, compared with it
  on the emulated VGA (`make cref`); not open for phase 4, but listed with its own number: on a new target the C
  reference is the implementation and has to draw through the video interface (phase 5, decision 6).
Nothing is reclassified by moving a comment: the scope follows from the file and the class alone.  The tool checks
the rule's premises with every run (scope_check; `SCOPE RULE BROKEN` lines, exit status 1): a DOS header included by
a file outside the two backends is an error (so c1ail.h / c2ail.h, which engine, res and core files include, are not
DOS headers: their `__far` prototypes count as open), and sixteen fixed cases of the rule (a mark above the
interface is open whatever its class; a stand-in and an address cast are open inside the DOS backend too; a cref mark
is never `dos`).
**The platform's VGA code (lane 5.S; an extension of the scope rule above, approved by the owner on 2026-12-07).**
src/platform/video/ counts as platform code like the DOS backend: a mark of the classes dos-construct, inline-pragma,
absolute-address and ptr-int in a file of that directory has the scope `dos` (scope_of, PLATFORM_DIRS = DOS_DIRS +
VIDEO_DIRS); every other class there is `open`, as in the DOS backend.  What may live there: C code that implements
the pf_video_* services on the VGA register interface - port I/O to the VGA (sequencer, graphics controller, CRT
controller, DAC, input status), reads and writes of the video window at 0xA0000, the BIOS video call int 10h, cli / sti
around the CRTC writes - and that is linked by more than the DOS build (the DOS build's IMPL=c configuration and the
SDL machine / direct builds on the VGA model of src/platform/host/vga.c).  Nothing else of DOS: no interrupt handler,
no int386 / intdos / _dos_* call, no REGS / SREGS, no <dos.h> / <direct.h> / <io.h>, no DOS, DPMI or mouse interrupt
in an inline pragma (phase4work VIDEO_FORBIDDEN; scope_check lists such a text as `SCOPE RULE BROKEN`, with
self-check texts), and no DOS backend header (DOS_HEADERS) included.  Its first and only file: the mode-X C code
vga_modex.c, moved there from src/platform/dos by lane 5.S (the assembler vga_modex.asm, DOS only, stays in
src/platform/dos).  The rule's self-check cases name the new path.

**The class `addr-cast` (lane 4.X5).**  The exit lane found casts of an object's address to another pointer type that
no class counted (`(T *)&object`: a 16.16 position read by halves, the map's words as struct map_cell, a flag word
laid over record fields, a table as bytes).  The inventory counts them now: one per cast in the code, any `T`
(`void` too); a macro whose text holds such a cast - directly or through another such macro - counts at each of its
uses, not at its `#define` (in the file that defines it; in every file when a header defines it).  It is a cast
class: open wherever it lies, the DOS backend included, and so part of the exit number.  Self-check with every run
(phase4work.addr_cast_check: thirteen texts with the number of casts they hold - the forms that count and the
look-alikes that do not, `(a * b) & c`, `(int)&x`, `(T *)p`; a failing line `SCOPE RULE BROKEN`).  Not counted, because
the form is another: a cast of a pointer value (`(char *)p + k`, `(struct T *)g->table`), which is `cross-object` /
`standin-view` where it is one.

Logs: every log and output file of your runs goes under build/ of your own worktree (make gates writes build/gates/),
never into a directory other agents share (a common scratch or /tmp directory): parallel agents overwrite each
other's files there.

Machine load (lane 4.X2): `make gates` and `make gates-quick` note under the table when the load average at the start
exceeded the number of cores, and before the first test gate they time a fixed tiny unit test (`testrun.py --calibrate`:
rng1, twice, against the shortest time the worktree measured, build/test/calibrate.json); with a slowdown k of 1.25 or
more the unit-test session limits of the following test gates are multiplied by min(k, 4) (TEST_SLOWDOWN in the
environment; also usable by hand, `TEST_SLOWDOWN=2 make test`) - a real hang is still caught, at most four times later.
The slow interrupt tests (irqauto, irqhw) can fail under load: `make gates` reruns a failing one twice more alone and
reports a pass in a rerun as "flaky under load (n of 3)" (PASS), a DIFF in all three as a failure (phase3-rules
section 7); outside the gates rerun `make test-slow` alone before believing a red.  `make gates` ends with the summary
lines of `make phase4-status` (remaining marks per class, the lists, b4 counts, branch reviews): quote them in the
lane report.

`make test PERTURB=1` (and IMPL=c PERTURB=1) also puts 16 bytes of 0xa5 between two data stubs of a unit test that do
not touch in the program's map (as `hosttest.py --gaps`): a test that reads or writes past a stub into the next one of
the stub list (B202-B204, B210) differs there.  The fix is in the test, with the defect registered: define the object at the size the code uses,
pin the neighbour with a tests/fix fixture, or - when the function reads or writes across objects that lie together
in the program - `span=A:B` in the manifest, which lays the map range from A to the end of B out in the stub region as
in the program (the stubs at their distances, zero filler between; it stays inside the region t_crc_stubdata covers,
which a fixture would leave).  In a stub region of more than 64 KB (14 tests) t_crc_stubdata covers only its first (size
mod 64 KB) bytes - WASM writes 16-bit PUBDEF offsets, so t_stubdata_hi lies there; manifest `stubcrc[=X,...]` (lane
4.X2, tests/tstub.c) adds one line before PASSED, `stubdata.all crc=... size=...`, the CRC of the whole region at the
end of the run (X: objects left out, pointers the test stores into a stub: g_item_types, g_monster_types,
g_level_col_doors, g_container_types, g_spell_msg_*); the 14 tests carry it, so a write anywhere in their stub region
shows.  `stubpack` exempts a test that measures the packing itself (init).  The expected file
is then regenerated from the reference and the changed lines explained in the commit; `make mutate T=...` must kill
as many mutants as before.

## 9. Merge hygiene (many lanes at once)

- One lane per file set (phase4-lanes.md); a file of another lane is touched only for a declaration line of the
  lane's own symbol (T lanes) - say so in the report.
- Lists: only your own `link/modular/phase4/<lane>.txt`; tests/manifest.txt, tests/host.txt, names/*.csv,
  link/modular/*/order.txt, original-bugs.md: single added lines, at the end of their section (original-bugs.md: ask
  the integrator for an id range, default B220 + 10 x lane number).
- No reformatting, no reordering of anything you do not change; fragment markers stay (tools/fragments.py check).
- Headers: a T lane adds its declarations as one block per area, under a comment line naming the lane.
- docs/refactor/warn-baseline.csv, docs/refactor/phase4-work.csv, docs/refactor/standins.csv are regenerated by the
  integrator after a merge, not by lanes.
- Each lane's report: commits, functions changed per program with their tests, b4 counts, phase4-check, warn, gates.

## 10. Times (this machine, J=6)

`make mutate-branches` costs one test run per conditional jump: 2.6 s per jump for a small unit test (chgen1: 23 jumps
in 60 s), 21 - 38 s per jump for a heavy seeded test (spl2: 61 jumps of three functions in 25 minutes) - with J=N
(tools 4.X0) N mutants are built and run at once, the verdicts those of J=1 (a mutant that hung beside the others
is run once more, alone, with twice its time limit before it counts as killed by it): with J=4 chgen1's 23 jumps of
chargen_class_combo in 11 s (J=1: 71 s), spl2's 61 jumps in about 16 minutes; a hang
costs three times its limit on the longest path, so a function with few jumps and one hang gains nothing
(missile_play_sound, 6 jumps: 282 s) - start it in the background for the next function while reviewing this one; `make phase4-check` 2 s; `make warn` about 10 s;
`make phase4-status` 2 s, 6 s when it runs the probe (lane 4.X3: whenever build/port/probe/diags.txt is absent or older than the sources, so that the totals count ptr-int and are comparable; `PROBE=1` always, `PROBE=0` never - the total line then says what is not counted); `make gates` about 14 minutes (the phase 3 list plus warn and host-test).

**Deleting a pass-through (approved by the owner on 2026-11-25).**  When a pass-through that no function calls any
more is deleted together with its call-map line, its test cases may be deleted from the driver and from the expected
file in the same commit, provided no remaining function is declared (`covers:`) in those cases.  This is the only
case in which existing expected lines are removed; every other line of the file must stay unchanged.
The form (lane 4.V5): "no caller" is shown from the build, not by grep (the linked program has no call, jump or
relocation to it); in the same commit the source, its order.txt line and its declarations go, and the function gets
one list line per program, `CODE1:NAME  STEP  TEST  # deleted: ...` (prefixed: gate b4 then allows it to be missing),
which phase4-check checks instead of the review (phase4check.deleted_check: a pass-through of tag phase3's call map,
no call-map line and no definition in the modular build now, the entry in the commit that took the line out).  A
counter the deleted cases advanced is advanced by the driver in their place (t_svc.c `SKIP(n)`), so that the lines
left stay as they are.
