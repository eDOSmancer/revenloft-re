#!/usr/bin/env python3
"""All gates in one run (`make gates`, `make gates-quick`; docs/refactor/phase3-rules.md section 4).

usage: tools/refactor/gates.py [-j N] [--from ROW] [--list]         lane 6.I (the owner's decisions of 2026-12-11): the lean
                                                                   gate (LEAN: gcc, 64 bits, the SDL direct backend; `make
                                                                   gates`), its stages one after the other, the lanes of a
                                                                   stage side by side (lean() below); lane 6.U (2026-12-23):
                                                                   no DOS build and no DOS run - the native rows take the DOS
                                                                   build's facts from link/sdl and link/facts (STANDALONE=1)
       tools/refactor/gates.py --full [-j N] [--from GATE | --only GATE[,GATE...]] [--list]
                                                                   the complete matrix (GATES), in order, stopping at the
                                                                   first failure (`make gates FULL=1 [FROM=GATE | ONLY=GATE,GATE]`;
                                                                   ONLY= without FULL=1 runs the named rows of either list in
                                                                   GATES order, then LEAN_ROWS order); on a failure it prints
                                                                   the command that resumes at that gate
       tools/refactor/gates.py --quick [SINCE] [-j N]              the per-commit subset (lane 6.U: no DOS build): names-db-check,
                                                                   fix-check, the 64-bit standalone SDL program with its layout audit and unit
                                                                   tests and, natively at 64 bits on the committed facts (make test HOST=1 BITS=64
                                                                   STANDALONE=1), the tests affected by the files changed since
                                                                   commit SINCE (default: the merge-base of HEAD with the branch's
                                                                   upstream, else with refactor-int - every change of the lane, committed
                                                                   or not, also after a merge; `make gates-quick SINCE=HEAD`: the
                                                                   uncommitted changes only); it prints the range it used
Every gate is the `make` target that section 4 names, run as a separate process (make -j1 ..., with J=N for the
targets that take it); its output goes to the terminal and to build/gates/<gate>.log.  At the end one table: gate,
result, the counts the gate printed, seconds.  The test gates need the game data (GAMEDIR and GAMEISO, build.cfg
[tests] or the environment): without them nothing is run.  --from GATE starts at that gate (after a fix), --only
GATE,... runs these gates only (in list order).
Machine load: the load average at the start is reported under the table when it exceeds the number of cores; (FULL=1,
ONLY=; lane 6.U: not the lean gate, which runs no DOS test) before the first test gate a calibration run of a fixed tiny unit test (testrun.py --calibrate: rng1, twice) measures the
slowdown k against the shortest time this worktree measured, and the unit-test session limits of the test gates are
multiplied by min(k, 4) (TEST_SLOWDOWN; a factor below 1.25 is not applied); a real hang is still caught, at most four
times later.
The gates run one after the other, so test-slow (irqauto, irqhw: real timer and keyboard) never runs beside another
job of this worktree; its DOSBox-X gets the best scheduling an unprivileged process may have (tools/dos.py _boost), and
on a DIFF / FAIL each failing slow test is run twice more alone (slow_rerun): DIFF in 3 of 3 is a failure, a pass in a
rerun is reported "flaky under load (n of 3)" and the gate passes.  After the table (FULL=1, ONLY=; not the lean gate:
gate b4's files are a DOS build's): the summary lines of `make phase4-status` (remaining marks per class, the lists and
b4 counts, branch reviews), so that reports compare.

The tests affected (--quick): a test is run when one of its own files changed (driver, test-side link files, fakes,
script, fixtures, its expected file, its manifest line), when a file it links changed (link= / newlink= items: the
source files of the objects tools/refactor/testrun.py links for it, in both programs for a twin test), when a
`covers:` line names a function defined in a changed file, or when a header changed that one of these files may
include (#include lines, transitively through include/ and tests/).  An integration test links the whole relinked
game: it is run when its own files changed (script, fakes, launcher, the fake backend) or any source file of its
program (a change of src/core/dice.c alters world1, levels1, combat1, ... although no `covers:` line names it).  A change of the runner, the framework (tests/t.c, t.h), the names database, the
link order or anything under tools/ runs all tests.  The quick subset is a check while working: the gates of
section 4 (make gates) decide."""
import sys, os, re, subprocess, time, json
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, os.path.join(ROOT, 'tools'))
LOGS = os.path.join(ROOT, 'build', 'gates')

# (name, make arguments, needs game data, the line(s) that carry its counts)
GATES = [
    ('build',           ['all'],                                     False, r'^gate b4?: |^(?:[0-9a-f]{40})  CODE\.\d .*'),
    ('build PERTURB=1', ['all', 'PERTURB=1'],                        False, r'^gate b: '),
    ('build IMPL=c',    ['all', 'IMPL=c'],                           False, r'^gate b: '),
    ('build IMPL=c PERTURB=1', ['all', 'IMPL=c', 'PERTURB=1'],       False, r'^gate b: '),
    ('names-check',     ['names-check'],                             False, r'^(fragments check|names verify): '),
    ('fix-check',       ['fix-check'],                               False, r'^fix check: '),   # phase 6 lane 6.A: the fix switches, all off by default (tools/fixes.py)
    ('layout-audit',    ['layout-audit'],                            False, r'^CODE\d: |^layout audit: '),   # lane 5.H: no access of the reference reaches bytes the modular layout moved, unless reviewed
    ('layers',          ['layers'],                                  False, r'^layers: '),
    ('test',            ['test'],                                    True,  r'^tests \('),
    ('test reference',  ['test', 'CONFIG=reference'],                True,  r'^tests \('),
    ('coverage-gate',   ['coverage-gate'],                           False, r'^coverage gate '),
    ('phase4-check',    ['phase4-check', 'RUN=1', 'STRICT=1'],       True,  r'^phase 4 check: '),      # phase 4 (docs/refactor/phase4-rules.md); strict: an entry without a mutation record fails
    ('test PERTURB=1',  ['test', 'PERTURB=1'],                       True,  r'^tests \('),
    ('test IMPL=c',     ['test', 'IMPL=c'],                          True,  r'^tests \('),
    ('cref',            ['cref'],                                    False, r'^C references: '),
    ('test IMPL=c PERTURB=1', ['test', 'IMPL=c', 'PERTURB=1'],       True,  r'^tests \('),
    ('test-slow',       ['test-slow'],                               True,  r'^tests \('),
    ('warn',            ['warn'],                                    False, r'^warn: '),               # phase 4: no file gets more warnings
    ('host-test',       ['host-test'],                               False, r'^host tests '),  # phase 4: not worse than tests/host.txt
    # phase 5, gate e step 1 (docs/REFACTOR.md 5.10): the same tree built with Open Watcom 2 (build/ow2), the same tests
    # and expected files, the test programs built by it too; gates a / b / b4 compare with the original compilers' output
    # and do not apply to this configuration
    ('build OW2',       ['all', 'OW2=1'],                            False, r'^(?:[0-9a-f]{40})  CODE\.\d .*'),
    ('layout-audit OW2', ['layout-audit', 'OW2=1'],                  False, r'^CODE\d: |^layout audit \(OW2\): '),   # lane 5.J: the same window comparison on the OW2 build's layout (link/modular/layoutaudit-ow2.txt)
    ('test OW2',        ['test', 'OW2=1'],                           True,  r'^tests \('),
    ('test-slow OW2',   ['test-slow', 'OW2=1'],                      True,  r'^tests \('),
    # phase 5, gate e step 2 (docs/REFACTOR.md 5.10, 6.6 "Status: 5.C"): both programs built natively for the host with the
    # fake and host backends, and the suite (unit tests and integration runs) run natively against the same expected
    # files; tests/host-skip.txt lists, with its verdict, what cannot pass there (a listed test that passes fails); clang
    # (make test HOST=1 HOSTCC=clang) has its rows since lane 5.E
    ('build HOST',      ['all', 'HOST=1'],                           False, r'^host program CODE\.\d'),
    ('layout-audit HOST', ['layout-audit', 'HOST=1'],                False, r'^host layout'),   # lane 5.L: every data object of both host programs at its DOS map distance (tools/port/hostprog.py data_layout)
    ('test HOST',       ['test', 'HOST=1'],                          True,  r'^tests \('),
    # lane 5.E (6.6 "Status: 5.E"): the same with clang -m32 (tests/host-skip.txt: its lines prefixed clang: hold for it only)
    ('build HOST clang', ['all', 'HOST=1', 'HOSTCC=clang'],          False, r'^host program CODE\.\d'),
    ('test HOST clang', ['test', 'HOST=1', 'HOSTCC=clang'],          True,  r'^tests \('),
    # lane 5.O (docs/refactor/native-inventory.md section 9): the same suite on the video of the SDL direct build - the
    # VGA model's linear storage (one byte per pixel) and the game's linear drawing routines (PF_VIDEO_LINEAR)
    ('test HOST linear', ['test', 'HOST=1', 'VIDEO=linear'],         True,  r'^tests \('),
    ('audio-test',      ['audio-test'],                              False, r'^audio tests '),  # phase 5 lane 5.D: src/platform/audio, 4 native builds; game data when present
    # phase 5 lane 5.F (docs/REFACTOR.md 6.6 "Status: 5.F"): the SDL3 program (both programs in one process on the modern
    # backend) and its tests: the backend's unit tests, the merged program headless in lock step against the fake runs
    # (lane 5.M: the direct backend is the default of SDL=1; these rows name the machine build)
    ('build SDL',       ['all', 'SDL=1', 'BACKEND=machine'],         False, r'^SDL program'),
    ('layout-audit SDL', ['layout-audit', 'SDL=1', 'BACKEND=machine'], False, r'^host layout'),   # lane 5.L: the same for the SDL program (both programs' data blocks)
    ('sdl-test',        ['sdl-test', 'BACKEND=machine'],             False, r'^(?:unit|e2e|sdl tests):'),
    # phase 5 lane 5.G (docs/REFACTOR.md 6.6 "Status: 5.G"): the SDL program in real time (timer rate, keys, no
    # re-entry, the audio lock, shutdown by closing the window, 20 cycles of R.EXE's sequence without memory growth)
    ('sdl-rt',          ['sdl-test', 'T=--rt', 'BACKEND=machine'],   False, r'^(?:rt|sdl tests):'),
    # phase 5 lane 5.K (docs/REFACTOR.md 6.6 "Status: 5.K"): the same program on the direct backend (src/platform/native:
    # no DOS backend object but the mode-X primitives, no machine model; the build checks that no object references a
    # DOS / BIOS / DPMI / mouse driver / interrupt service); the same unit tests where they apply, the backend contract,
    # the 6 lock-step scenarios against the fake runs and the real-time tests
    ('build SDL direct', ['all', 'SDL=1', 'BACKEND=direct'],          False, r'^SDL program|^direct backend'),
    # lane 5.P: the layout audit of the direct program (its own definitions in src/platform/native of what the DOS
    # backend defined - the tick count, the mouse record - at the DOS map's places; negative self-check)
    ('layout-audit SDL direct', ['layout-audit', 'SDL=1', 'BACKEND=direct'], False, r'^host layout|^native backend'),
    ('sdl-test direct', ['sdl-test', 'BACKEND=direct'],              False, r'^(?:unit|e2e|contract|sdl tests):?'),
    ('sdl-rt direct',   ['sdl-test', 'T=--rt', 'BACKEND=direct'],    False, r'^(?:rt|sdl tests):'),
    # lane 5.M: the direct build with clang (build/sdl-direct-clang): its unit tests and contract compiled with clang, the
    # 6 lock-step scenarios against the (gcc) fake runs
    ('build SDL direct clang', ['all', 'SDL=1', 'BACKEND=direct', 'HOSTCC=clang'], False, r'^SDL program|^direct backend'),
    ('layout-audit SDL direct clang', ['layout-audit', 'SDL=1', 'BACKEND=direct', 'HOSTCC=clang'], False, r'^host layout|^native backend'),   # lane 5.P
    ('sdl-test direct clang', ['sdl-test', 'BACKEND=direct', 'HOSTCC=clang'], False, r'^(?:unit|e2e|contract|sdl tests):?'),
    # lane 5.U: the 64-bit build of the direct program (build/sdl-direct-64[-clang]; docs/refactor/bits64-inventory.md):
    # every stored pointer a 4-byte slot (the build fails on one not converted), the layout at the DOS map's distances,
    # t_vidnat at 64 bits (the direct video against the mode-X model), the lock-step scenarios against the fake runs and the
    # real-time tests (lane 5.X: t_sdl with t_vgalin / t_vidnat, and the backend contract - the direct variant 64-bit against
    # the 32-bit machine variant - at 64 bits too); lane 5.X: the 64-bit sanitizer build (ASan / UBSan) and its tests
    ('build SDL direct 64', ['all', 'SDL=1', 'BACKEND=direct', 'BITS=64'], False, r'^SDL program|^direct backend|^64-bit CODE'),
    ('layout-audit SDL direct 64', ['layout-audit', 'SDL=1', 'BACKEND=direct', 'BITS=64'], False, r'^host layout|^native backend'),
    ('sdl-test direct 64', ['sdl-test', 'T=--unit --e2e', 'BACKEND=direct', 'BITS=64'], False, r'^(?:unit|e2e|contract|sdl tests):?'),
    ('sdl-rt direct 64', ['sdl-test', 'T=--rt', 'BACKEND=direct', 'BITS=64'], False, r'^(?:rt|sdl tests):'),
    ('build SDL direct 64 clang', ['all', 'SDL=1', 'BACKEND=direct', 'BITS=64', 'HOSTCC=clang'], False, r'^SDL program|^direct backend|^64-bit CODE'),
    ('layout-audit SDL direct 64 clang', ['layout-audit', 'SDL=1', 'BACKEND=direct', 'BITS=64', 'HOSTCC=clang'], False, r'^host layout|^native backend'),
    ('sdl-test direct 64 clang', ['sdl-test', 'T=--unit --e2e', 'BACKEND=direct', 'BITS=64', 'HOSTCC=clang'], False, r'^(?:unit|e2e|contract|sdl tests):?'),
    ('sdl-rt direct 64 clang', ['sdl-test', 'T=--rt', 'BACKEND=direct', 'BITS=64', 'HOSTCC=clang'], False, r'^(?:rt|sdl tests):'),
    # lane 5.X: the 64-bit build with AddressSanitizer / UBSan (build/sdl-san-direct-64; recoverable, every report listed by
    # site): its unit tests, contract and lock-step scenarios; no native pointer in the DOS layout and no AddressSanitizer
    # error in the scenarios (sdltest.py san_report)
    ('build SDL direct 64 san', ['all', 'SDL=1', 'BACKEND=direct', 'BITS=64', 'SAN=1'], False, r'^SDL program|^direct backend|^64-bit CODE'),
    ('sdl-test direct 64 san', ['sdl-test', 'T=--unit --e2e', 'BACKEND=direct', 'BITS=64', 'SAN=1'], False, r'^(?:unit|e2e|contract|sanitizers|sdl tests):?'),
    # lane 6.B (docs/REFACTOR.md 6.7 "Status: 6.B"): the build without the DOS toolchain - the facts of the DOS build the gcc
    # direct builds used are the committed ones (link/sdl, tools/port/sdlfacts.py), the 64-bit program built from them alone
    # is the normal one but the masked library bytes, and the tests that need neither game data nor the DOS build (the
    # GitHub workflows' `make ci-test`) pass on it
    ('sdl-facts',       ['sdl-facts-check'],                          False, r'^sdl facts'),
    # lane 6.U (the owner's decision of 2026-12-23: no DOS build in `make gates`): the facts of the DOS build the lean gate's
    # native rows replay (link/facts, tools/port/dosfacts.py; link/sdl as the row above) - the record runs against the DOS
    # build (make IMPL=c, make FIX=all), every fact they record the committed one
    ('dos-facts',       ['dos-facts-check'],                          True,  r'^dos facts|^sdl facts:'),
    ('build SDL standalone 64', ['all', 'SDL=1', 'BACKEND=direct', 'BITS=64', 'STANDALONE=1'], False, r'^SDL program'),
    ('sdl-compare standalone 64', ['sdl-compare'],                    False, r'^sdl compare'),
    ('ci-test',         ['ci-test', 'BITS=64', 'STANDALONE=1'],      False, r'^(?:smoke|sdl tests|audio tests)'),
    # lane 6.F: the same build and ci-test with a distribution's hardening flags on every compile (HARDEN=1: -O2
    # -D_FORTIFY_SOURCE=3 -fstack-protector-strong, C++ -D_GLIBCXX_ASSERTIONS; build/sdl-direct-64-standalone-hardened,
    # build/audio-hardened) - Ubuntu's gcc fortifies by default, which no row above saw (t_locate, 0f058cd1)
    ('build SDL standalone 64 hardened', ['all', 'SDL=1', 'BACKEND=direct', 'BITS=64', 'STANDALONE=1', 'HARDEN=1'], False, r'^SDL program'),
    ('ci-test hardened', ['ci-test', 'BITS=64', 'STANDALONE=1', 'HARDEN=1'], False, r'^(?:smoke|sdl tests|audio tests)'),
    # phase 6 lane 6.A (docs/REFACTOR.md 6.7 "Status: 6.A", docs/fixes.md): every row above is the default build, every fix
    # switch of include/fixes.h off; these build and test the configuration with all of them on (FIX=all): the DOS build
    # (Watcom, its tests under DOSBox-X; Open Watcom 2 built), the host build and suite, the SDL direct program and its
    # tests.  tests/fixes.txt adds the tests of the fixed behaviour (expected files written by hand), tests/fix-expect.txt
    # holds the tests that pin an original behaviour a switch changes to their DIFF (a pass there fails)
    ('build FIX',       ['all', 'FIX=all'],                          False, r'^(?:[0-9a-f]{40})  CODE\.\d .*'),
    ('test FIX',        ['test', 'FIX=all'],                         True,  r'^tests \('),
    ('build OW2 FIX',   ['all', 'OW2=1', 'FIX=all'],                 False, r'^(?:[0-9a-f]{40})  CODE\.\d .*'),
    ('build HOST FIX',  ['all', 'HOST=1', 'FIX=all'],                False, r'^host program CODE\.\d'),
    ('test HOST FIX',   ['test', 'HOST=1', 'FIX=all'],               True,  r'^tests \('),
    ('build SDL direct FIX', ['all', 'SDL=1', 'BACKEND=direct', 'FIX=all'], False, r'^SDL program|^direct backend'),
    ('sdl-test direct FIX', ['sdl-test', 'BACKEND=direct', 'FIX=all'], False, r'^(?:unit|e2e|contract|sdl tests):?'),
    # lane 6.F (docs/fixes.md "Gate rows"): the release set alone (the owner's set of 2026-12-11, FIX=release -
    # the Makefile's RELEASE_FIX, its one definition: B1122, B1124, B1125, B1130 and, from 2026-12-23, B1131) - built and tested on DOS (the whole suite,
    # tests/fix-expect.txt's verdicts for this set; B1130 and B1131 are native-only: the DOS programs compile their sites' original text,
    # its tests are skipped there) and as the SDL direct program (unit, contract, e2e against the DOS runs of this set,
    # with B1130's walk1p / save1p); these rows leave build/modular-fix and build/sdl-direct-fix holding this set
    ('build FIX release', ['all', 'FIX=release'],                   False, r'^(?:[0-9a-f]{40})  CODE\.\d .*'),
    ('test FIX release', ['test', 'FIX=release'],                   True,  r'^tests \('),
    ('build SDL direct FIX release', ['all', 'SDL=1', 'BACKEND=direct', 'FIX=release'], False, r'^SDL program|^direct backend'),
    ('sdl-test direct FIX release', ['sdl-test', 'BACKEND=direct', 'FIX=release'], True, r'^(?:unit|e2e|contract|sdl tests):?'),
    # the release set (2026-12-11): what the release ships - the hardened 64-bit standalone program with the release set, and its ci-test
    ('build SDL standalone 64 hardened release', ['all', 'SDL=1', 'BACKEND=direct', 'BITS=64', 'STANDALONE=1', 'HARDEN=1', 'FIX=release'], False, r'^SDL program'),
    ('ci-test hardened release', ['ci-test', 'BITS=64', 'STANDALONE=1', 'HARDEN=1', 'FIX=release'], False, r'^(?:smoke|sdl tests|audio tests)'),
]

# lane 6.I (the owner's decisions of 2026-12-11): the lean gate, `make gates` - one compiler (gcc), 64 bits, one video backend
# (the SDL direct one), no DOS test run; the complete matrix above is `make gates FULL=1`.  Lane 6.U (the owner's decision of
# 2026-12-23): no DOS build either - no row starts the Watcom tools or DOSBox-X, none reads what a DOS build or DOS run wrote
# (build/modular*, build/ref, build/test*, build/gates/b4.json): every native row takes the DOS build's facts from the
# committed files (STANDALONE=1: link/sdl for the SDL program, tools/port/sdlfacts.py; link/facts for the host suite, the SDL
# tests' contract and fake runs and the layout audit, tools/port/dosfacts.py - an audit hook refuses any open of a DOS
# output there).  Left to FULL=1: the DOS builds with gates b / b4 (`make`, the proof that the default DOS programs stay
# equivalent to the original), IMPL=c, the FIX builds; names verify (gate b4's verdicts), layers (the DOS objects' calls);
# sdl-facts / dos-facts (are the committed facts current?), sdl-compare (the standalone program against the normal one).
# Rows of the lean set that are not in GATES (same tuple form):
SA = ['BACKEND=direct', 'BITS=64', 'STANDALONE=1']
LEAN_ROWS = [
    # the first two parts of names-check (fragment markers and lists, the symbol database); names verify needs gate b4
    ('names-db-check',  ['names-db-check'],                          False, r'^(fragments check|names check): '),
    ('layout-audit SDL standalone 64', ['layout-audit', 'SDL=1'] + SA, False, r'^host layout|^native backend'),
    ('sdl-test standalone 64', ['sdl-test', 'T=--unit --e2e'] + SA,  True,  r'^(?:unit|e2e|contract|sdl tests):?'),
    ('sdl-rt standalone 64', ['sdl-test', 'T=--rt'] + SA,            False, r'^(?:rt|sdl tests):'),
    ('build SDL standalone 64 san', ['all', 'SDL=1', 'SAN=1'] + SA,  False, r'^SDL program|^direct backend|^64-bit CODE'),
    ('sdl-test standalone 64 san', ['sdl-test', 'T=--unit --e2e', 'SAN=1'] + SA, True, r'^(?:unit|e2e|contract|sanitizers|sdl tests):?'),
    # the release set: the e2e steps tests/fix-expect.txt lists for the set (ldmenu with B1122) against the saved DOS run of
    # the FIX build (make fix-goldens FIX=release; FULL=1's `sdl-test direct FIX release` against a fresh DOS run)
    ('build SDL standalone 64 FIX release', ['all', 'SDL=1', 'FIX=release'] + SA, False, r'^SDL program|^direct backend|^64-bit CODE'),
    ('sdl-test standalone 64 FIX release', ['sdl-test', 'T=--unit --e2e --fix-dos=saved', 'FIX=release'] + SA, True, r'^(?:unit|e2e|contract|sdl tests):?'),
    ('sdl-rt standalone 64 FIX release', ['sdl-test', 'T=--rt', 'FIX=release'] + SA, False, r'^(?:rt|sdl tests):'),
    ('build SDL standalone 64 FIX', ['all', 'SDL=1', 'FIX=all'] + SA, False, r'^SDL program|^direct backend|^64-bit CODE'),
    ('sdl-test standalone 64 FIX', ['sdl-test', 'T=--unit --e2e --fix-dos=saved', 'FIX=all'] + SA, True, r'^(?:unit|e2e|contract|sdl tests):?'),
    ('sdl-rt standalone 64 FIX', ['sdl-test', 'T=--rt', 'FIX=all'] + SA, False, r'^(?:rt|sdl tests):'),
    # lane 6.I: the game's suite as 64-bit programs (make test HOST=1 BITS=64; the game's 32-bit data model as the 64-bit SDL
    # program has it; tests/host-skip.txt's 64: lines); lane 6.U: on the committed facts
    ('build HOST 64 standalone', ['all', 'HOST=1', 'BITS=64', 'STANDALONE=1'], False, r'^host program CODE\.\d'),
    ('test HOST 64 standalone', ['test', 'HOST=1', 'BITS=64', 'STANDALONE=1'], True, r'^tests \('),
    ('build HOST 64 FIX standalone', ['all', 'HOST=1', 'BITS=64', 'FIX=all', 'STANDALONE=1'], False, r'^host program CODE\.\d'),
    ('test HOST 64 FIX standalone', ['test', 'HOST=1', 'BITS=64', 'FIX=all', 'STANDALONE=1'], True, r'^tests \('),
    # lane 6.I's rows on the DOS build's own outputs (before lane 6.U the lean set; now only by ONLY=)
    ('build SDL direct 64 FIX release', ['all', 'SDL=1', 'BACKEND=direct', 'BITS=64', 'FIX=release'], False, r'^SDL program|^direct backend|^64-bit CODE'),
    ('sdl-test direct 64 FIX release', ['sdl-test', 'T=--unit --e2e --fix-dos=saved', 'BACKEND=direct', 'BITS=64', 'FIX=release'], True, r'^(?:unit|e2e|contract|sdl tests):?'),
    ('sdl-rt direct 64 FIX release', ['sdl-test', 'T=--rt', 'BACKEND=direct', 'BITS=64', 'FIX=release'], False, r'^(?:rt|sdl tests):'),
    ('build SDL direct 64 FIX', ['all', 'SDL=1', 'BACKEND=direct', 'BITS=64', 'FIX=all'], False, r'^SDL program|^direct backend|^64-bit CODE'),
    ('build HOST 64',   ['all', 'HOST=1', 'BITS=64'],                False, r'^host program CODE\.\d'),
    ('test HOST 64',    ['test', 'HOST=1', 'BITS=64'],               True,  r'^tests \('),
    ('build HOST 64 FIX', ['all', 'HOST=1', 'BITS=64', 'FIX=all'],   False, r'^host program CODE\.\d'),
    ('test HOST 64 FIX', ['test', 'HOST=1', 'BITS=64', 'FIX=all'],   True,  r'^tests \('),
    ('sdl-test direct 64 FIX', ['sdl-test', 'T=--unit --e2e --fix-dos=saved', 'BACKEND=direct', 'BITS=64', 'FIX=all'], True, r'^(?:unit|e2e|contract|sdl tests):?'),
    ('sdl-rt direct 64 FIX', ['sdl-test', 'T=--rt', 'BACKEND=direct', 'BITS=64', 'FIX=all'], False, r'^(?:rt|sdl tests):'),
]
# The lean set: stages one after the other; a stage is lanes run side by side (each lane its rows in order, stopping at its
# first failure; the stage ends when every lane has); lanes of a stage share no output or work directory (the SDL builds:
# build/sdl-direct-64-standalone[-fix][-hardened], build/sdl-san-direct-64-standalone; their Hosts' directories under
# build/port/host apart by hosttest.ROOT_TAG; the native suite build/port/host/x86_64[-fix]).  The two FIX sets share
# build/sdl-direct-64-standalone-fix: their stages follow one another (lane 6.U: no DOS FIX build stage between them)
LEAN = [
    [['names-db-check', 'fix-check']],
    [['build SDL standalone 64', 'layout-audit SDL standalone 64', 'sdl-test standalone 64', 'sdl-rt standalone 64', 'ci-test',
      'build SDL standalone 64 hardened', 'ci-test hardened'],
     ['build SDL standalone 64 san', 'sdl-test standalone 64 san'],
     ['build HOST 64 standalone', 'test HOST 64 standalone']],
    [['build SDL standalone 64 FIX release', 'sdl-test standalone 64 FIX release', 'sdl-rt standalone 64 FIX release'],
     ['build SDL standalone 64 hardened release', 'ci-test hardened release'],
     ['build HOST 64 FIX standalone', 'test HOST 64 FIX standalone']],
    [['build SDL standalone 64 FIX', 'sdl-test standalone 64 FIX', 'sdl-rt standalone 64 FIX']],
]
QUICK_SUITE = ['test', 'HOST=1', 'BITS=64', 'STANDALONE=1']  # gates-quick's run of the tests affected: the native suite, 64-bit (lane 6.I), on the committed facts (6.U)
JOBS_TARGETS = {'all', 'test', 'test-slow', 'goldens', 'warn', 'phase4-check', 'audio-test', 'ci-test', 'dos-facts-check'}

def game_data():
    import testrun
    cfg = testrun.config()
    return bool(cfg['GAMEDIR'] and cfg['GAMEISO'] and os.path.isdir(cfg['GAMEDIR']) and os.path.isfile(cfg['GAMEISO']))

def run(name, margs, jobs, rx, extra=(), quiet=False):
    os.makedirs(LOGS, exist_ok=True)
    log = os.path.join(LOGS, re.sub(r'[^A-Za-z0-9=._-]+', '_', name) + '.log')
    env = {k: v for k, v in os.environ.items() if k not in ('MAKEFLAGS', 'MAKELEVEL', 'MFLAGS')}
    cmd = ['make', '-j1', '--no-print-directory'] + margs + (['J=%d' % jobs] if margs[0] in JOBS_TARGETS else []) + list(extra)
    print('==== %s: %s%s' % (name, ' '.join(cmd), ('  (side by side; log %s)' % os.path.relpath(log, ROOT)) if quiet else ''), flush=True)
    t0 = time.time(); keep = []
    with open(log, 'w') as f:
        p = subprocess.Popen(cmd, cwd=ROOT, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace')
        for line in p.stdout:
            if not quiet: sys.stdout.write(line)
            f.write(line)
            if re.search(rx, line.rstrip()): keep.append(line.strip())
        rc = p.wait()
    dt = time.time() - t0
    counts = summarize(name, keep)
    return rc, counts, dt, os.path.relpath(log, ROOT)

def summarize(name, lines):
    if name.startswith('build HOST'): return '; '.join(' '.join(l.split()[2:5]) for l in lines)
    if name.startswith('build SDL'): return '; '.join(l for l in lines if 'bytes' in l)
    if name.startswith(('sdl-test', 'sdl-rt')): return '; '.join(lines[-1:])
    if name.startswith(('sdl-test (unit)', 'sdl-test direct (unit)')): return '; '.join(lines[-1:])
    if name.startswith('build'):
        g = [l for l in lines if l.startswith('gate b:')]; g4 = [l for l in lines if l.startswith('gate b4:')]
        if not g and not g4: return '; '.join(' '.join(l.split()[1:4]) for l in lines if re.match(r'[0-9a-f]{40} ', l))   # OW2: no gate b
        return ('gate b: ' + ' '.join(x.split(':', 1)[1].strip() for x in g) if g else '') + (' | ' + g4[-1] if g4 else '')
    if name.startswith('test'):
        return '; '.join(re.sub(r'^tests \(([^)]*)\) in \d+ s: ', '', l) for l in lines[-1:])
    if name == 'layers': return ', '.join(re.sub(r'^layers: ', '', l) for l in lines)
    return '; '.join(re.sub(r' \(.*', '', l) if name == 'names-check' else l for l in lines[-3:])

def table(rows):
    w = max([len(r[0]) for r in rows] + [4])
    print('\n%-*s  %-6s  %7s  %s' % (w, 'gate', 'result', 'seconds', 'counts'))
    for n, r, c, dt in rows: print('%-*s  %-6s  %7.0f  %s' % (w, n, r, dt, c))
    print('%-*s  %-6s  %7.0f' % (w, 'total', 'PASS' if all(r[1] in ('PASS', 'skip') for r in rows) else 'FAIL', sum(r[3] for r in rows)))

# ------------------------------------------------------------------ --quick: the tests the changes reach
def default_since():
    """(commit, description) of the default SINCE of --quick: the merge-base of HEAD with the branch's upstream, else
    with enhancements, else with refactor-int, else HEAD"""
    def git(*a):
        r = subprocess.run(['git'] + list(a), cwd=ROOT, capture_output=True, text=True)
        return r.stdout.strip() if r.returncode == 0 else None
    for ref in (git('rev-parse', '--abbrev-ref', '--symbolic-full-name', '@{upstream}'), 'enhancements', 'refactor-int'):   # lane 6.I: `enhancements`, the integration branch after v0.1.1
        if not ref or not git('rev-parse', '-q', '--verify', ref + '^{commit}'): continue
        mb = git('merge-base', 'HEAD', ref)
        if mb: return mb, 'merge-base of HEAD and %s, %s' % (ref, mb[:10])
    return 'HEAD', 'HEAD (no upstream, no refactor-int)'

def changed_files(since):
    r = subprocess.run(['git', 'diff', '--name-only', since, '--'], cwd=ROOT, capture_output=True, text=True)
    if r.returncode: raise SystemExit('git diff %s failed: %s' % (since, r.stderr.strip()))
    u = subprocess.run(['git', 'ls-files', '--others', '--exclude-standard'], cwd=ROOT, capture_output=True, text=True)
    return sorted(set(r.stdout.split()) | set(u.stdout.split()))

def header_users(changed_h, files):
    """the files of `files` (repository-relative) that may include a changed header (transitively; by file name)"""
    inc = {}
    def incs(f):
        if f not in inc:
            try: t = open(os.path.join(ROOT, f), errors='replace').read()
            except OSError: t = ''
            inc[f] = {os.path.basename(m).lower() for m in re.findall(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', t, re.M)}
        return inc[f]
    hdrs = {}
    for d in ('include', 'tests', 'src'):
        for dp, dn, fn in os.walk(os.path.join(ROOT, d)):
            for x in fn:
                if x.lower().endswith('.h'): hdrs.setdefault(x.lower(), []).append(os.path.relpath(os.path.join(dp, x), ROOT))
    bad = {os.path.basename(h).lower() for h in changed_h}
    reach = {}
    def hits(f, depth=0):
        if f in reach: return reach[f]
        reach[f] = False
        r = False
        for n in incs(f):
            if n in bad or (depth < 30 and any(hits(h, depth + 1) for h in hdrs.get(n, []))): r = True; break
        reach[f] = r
        return r
    return {f for f in files if hits(f)}

_nm = {}
def nm(prog, o):
    import testrun
    if (prog, o) not in _nm: _nm[prog, o] = testrun.names(os.path.join(testrun.bdir(prog), 'cc', o.upper() + '.OBJ'))
    return _nm[prog, o]

def affected(since):
    import testrun, relink, coverage, names
    ch = changed_files(since); tests = testrun.manifest()
    if not ch: return [], ch, 'no files changed since %s' % since
    everything = [f for f in ch if f.startswith(('tools/', 'names/', 'link/')) or f in ('tests/t.c', 'tests/t.h', 'tests/tstub.c', 'Makefile', 'build.cfg')
                  or f.startswith('tests/include/') or f.startswith('tests/launch/')]
    if everything: return [t.name for t in tests], ch, 'all tests: %s changed' % ', '.join(everything[:4])
    old = subprocess.run(['git', 'show', '%s:tests/manifest.txt' % since], cwd=ROOT, capture_output=True, text=True).stdout
    oldl = {l.split()[0]: ' '.join(l.split()) for l in old.splitlines() if l.split() and not l.startswith('#')}
    newl = {l.split()[0]: ' '.join(l.split()) for l in open(os.path.join(ROOT, 'tests', 'manifest.txt')).read().splitlines() if l.split() and not l.startswith('#')}
    chs = set(ch); headers = [f for f in ch if f.endswith('.h')]
    srcs = {f for f in ch if f.startswith('src/')}
    if headers:                                          # a changed header changes the objects of the sources that include it
        allsrc = [os.path.relpath(os.path.join(dp, x), ROOT) for dp, dn, fn in os.walk(os.path.join(ROOT, 'src')) for x in fn if x.endswith(('.c', '.asm', '.h'))]
        srcs |= header_users(headers, allsrc)
    testrun.CONFIG = 'modular'
    defs = {}                                            # function / object name -> defining file, per program
    out = []
    for t in tests:
        why = None
        if newl.get(t.name) != oldl.get(t.name): why = 'manifest line'
        own = [] if t.program else ['tests/' + t.source]
        for k in ('link', 'newlink', 'fakes', 'script'):
            v = t.opt.get(k)
            if v not in (None, True): own += ['tests/' + x for x in str(v).split(',') if x and not x.startswith('src/') and x.endswith(('.c', '.asm', '.h', '.txt'))]
        own += [os.path.relpath(testrun.expected_path(t, p), ROOT) for p in t.progs]
        if not why and chs & set(own): why = 'own files'
        linked = set()
        if t.program:
            import fragments                             # the relinked game: every source file of the program
            linked |= {f for f in srcs if f.startswith('src/platform/fake/') or any(testrun.PDIR[p] in fragments.file_progs(f) for p in t.progs if os.path.exists(os.path.join(ROOT, f)))}
            linked |= {x for x in relink.lst(t, 'fakes') if x.startswith('src/')}
        else:
            for prog in t.progs:
                objs = testrun._objects_txt(prog); src = {o: s for o, k, s in objs}; mine = set()
                for item in t.link + t.newlink:
                    if item.startswith('src/') or not item.endswith(('.c', '.asm')):
                        try: mine |= {o for o, m in testrun.link_objects(item, prog)}
                        except SystemExit: linked |= {item} if item.startswith('src/') else set()
                # as testrun.prepare: a phase 3 object that defines what the linked objects import comes along; the generator
                p3 = {o: nm(prog, o)[0] for o, f in testrun.phase3_objects(prog)}
                while True:
                    pub = set().union(*[nm(prog, o)[0] for o in mine]) if mine else set(); ext = set().union(*[set(nm(prog, o)[1]) for o in mine]) if mine else set()
                    add = {o for o, p in p3.items() if o not in mine and p & (ext - pub)}
                    if not add: break
                    mine |= add
                linked |= {f for o in mine for f in src.get(o, [])} | {'src/core/rng.c'}
        if not why and srcs & linked: why = 'links ' + sorted(srcs & linked)[0]
        if not why and srcs:
            for prog in t.progs:
                P = testrun.PDIR[prog]
                if P not in defs: defs[P] = {}
                for n in coverage.targets(t, P, {r['original'] for r in names.load(P)}):
                    if n not in defs[P]: defs[P][n] = testrun._defining_file(prog, n)
                    if defs[P][n] in srcs: why = 'covers %s (%s)' % (n, defs[P][n]); break
                if why: break
        if not why and headers and header_users(headers, [f for f in own + sorted(linked) if f.endswith(('.c', '.asm', '.h'))]): why = 'includes a changed header'
        if why: out.append((t.name, why))
    return out, ch, None

def main():
    a = sys.argv[1:]; jobs = None
    if '-j' in a: i = a.index('-j'); jobs = int(a[i + 1]); del a[i:i + 2]
    import testrun
    jobs = jobs or testrun.JOBS
    if '--list' in a:
        if '--full' in a:
            for n, m, d, rx in GATES: print('%-24s make %s' % (n, ' '.join(m)))
        else:
            rows_by = {g[0]: g for g in GATES + LEAN_ROWS}
            for k, st in enumerate(LEAN):
                for j, ln in enumerate(st):
                    for n in ln: print('stage %d lane %d  %-40s make %s' % (k + 1, j + 1, n, ' '.join(rows_by[n][1])))
        return 0
    rows = []; t0 = time.time()
    if '--quick' in a:
        i = a.index('--quick'); since = a[i + 1] if i + 1 < len(a) and not a[i + 1].startswith('-') else ''
        if since: srange = '%s (SINCE)' % since
        else: since, srange = default_since()
        print('gates-quick: changes since %s, uncommitted ones included' % srange, flush=True)
        load_note()
        # lane 6.I: consistent with the lean set (LEAN) - the static checks, the IMPL=c build the native builds follow, the 64-bit
        # SDL direct program with its layout audit and unit tests, the committed facts; the tests affected run natively (the
        # game's suite on the host, make test HOST=1; QUICK_SUITE), no DOS test run
        rows_by = {g[0]: g for g in GATES + LEAN_ROWS}; rc = 0
        # lane 6.U: no DOS build - the static checks, the 64-bit standalone program, its layout audit and unit tests; the
        # affected tests are found with the committed facts (tools/port/dosfacts.py replay: no file of the DOS build read)
        sys.path.insert(0, os.path.join(ROOT, 'tools', 'port')); import dosfacts; dosfacts.install('replay')
        for gname in ('names-db-check', 'fix-check', 'build SDL standalone 64', 'layout-audit SDL standalone 64', 'sdl-test standalone 64'):
            g = rows_by[gname]; unit = gname.startswith('sdl-test')
            rc, c, dt, log = run(g[0], [x for x in g[1] if not x.startswith('T=')] + (['T=--unit'] if unit else []), jobs, g[3]); rows.append((g[0] + (' (unit)' if unit else ''), 'PASS' if rc == 0 else 'FAIL', c, dt))
            if rc: break
        if rc == 0:
            t1 = time.time(); ts, ch, note = affected(since)
            print('changed since %s: %d files; tests affected: %d%s' % (srange, len(ch), len(ts), (' (%s)' % note) if note else ''))
            for x in ts:
                if isinstance(x, tuple): print('  %-8s %s' % x)
            names_ = [x[0] if isinstance(x, tuple) else x for x in ts]
            if names_:
                if not game_data(): print('the test gates need GAMEDIR and GAMEISO (build.cfg [tests] or the environment)'); rows.append(('test (affected)', 'FAIL', 'no game data', 0.0))
                else:
                    slow = {t.name for t in __import__('testrun').manifest() if t.slow}     # the hardware-timed tests: DOS only
                    names_ = [n for n in names_ if n not in slow]
                    if not names_: rows.append(('test (affected)', 'skip', 'only DOS-timed tests affected', time.time() - t1))
                    else:
                        rc, c, dt, log = run('test (affected)', QUICK_SUITE, jobs, r'^tests \(', ['T=' + ' '.join(names_)])
                        rows.append(('test (%d affected)' % len(names_), 'PASS' if rc == 0 else 'FAIL', c, time.time() - t1))
            else: rows.append(('test (affected)', 'skip', 'none affected', time.time() - t1))
        table(rows); print('range: changes since %s' % srange); machine_lines(); return 0 if all(r[1] in ('PASS', 'skip') for r in rows) else 1
    full = '--full' in a
    if not full and '--only' not in a: return lean(a, jobs)
    start = None; only = None; ALL = GATES + LEAN_ROWS if not full else GATES; names_ = [g[0] for g in ALL]
    if '--from' in a:
        i = a.index('--from'); start = a[i + 1] if i + 1 < len(a) else ''
        if start not in names_: raise SystemExit('--from: one of %s' % ', '.join(repr(g) for g in names_))
    if '--only' in a:
        i = a.index('--only'); only = [x.strip() for x in (a[i + 1] if i + 1 < len(a) else '').split(',') if x.strip()]
        bad = [x for x in only if x not in names_]
        if bad or not only: raise SystemExit('--only: gate names, comma-separated, of %s (unknown: %s)' % (', '.join(repr(g) for g in names_), ', '.join(bad) or 'none named'))
        if start: raise SystemExit('--from and --only: one of them')
    sel = [g for g in ALL if (only is None or g[0] in only)]
    if start: sel = sel[names_.index(start):]
    if any(d for n, m, d, rx in sel) and not game_data():
        raise SystemExit('make gates: the test gates need the game data - set GAMEDIR and GAMEISO (build.cfg [tests] or the environment)')
    load_note(); failed = False
    for k, (n, margs, data, rx) in enumerate(sel):
        if margs[0] in ('test', 'test-slow') or n == 'phase4-check': calibrate(jobs)
        rc, c, dt, log = run(n, margs, jobs, rx)
        if rc and margs[0] == 'test-slow':               # hardware-timed: a DIFF that does not repeat is load, not a defect
            rc, c, dt = slow_rerun(log, jobs, rx, rc, c, dt, margs[1:])
        rows.append((n, 'PASS' if rc == 0 else 'FAIL', c, dt))
        if rc:
            print('\n%s FAILED (exit %d); log: %s' % (n, rc, log)); failed = True
            rest = [g[0] for g in sel[k:]]
            resume = ('make gates FULL=1 J=%d FROM=\'%s\'' % (jobs, n)) if only is None else ('make gates J=%d ONLY=\'%s\'' % (jobs, ','.join(rest)))
            print('resume at this gate after the fix:  %s' % resume)
            break
    table(rows)
    if failed: print('resume: %s' % resume)
    machine_lines()
    status_lines()
    return 1 if failed else 0

# ------------------------------------------------------------------ lane 6.I: the lean gate (LEAN)
def lean(a, jobs):
    """`make gates` (no FULL=1, no ONLY=): the stages of LEAN, the lanes of a stage side by side (threads, each row a make
    process with its output in its log only; a line when a row starts and ends), stopping after the first stage with a
    failure.  --from ROW starts at that row (the rows ahead of it in stage order are left out).  One table at the end, the
    rows in stage order, and the wall time beside the sum of the rows' times."""
    import threading
    rows_by = {g[0]: g for g in GATES + LEAN_ROWS}
    order = [n for st in LEAN for ln in st for n in ln]
    missing = [n for n in order if n not in rows_by]
    if missing: raise SystemExit('LEAN names unknown rows: %s' % ', '.join(missing))
    skip = set()
    if '--from' in a:
        i = a.index('--from'); start = a[i + 1] if i + 1 < len(a) else ''
        if start not in order: raise SystemExit('--from: one of the lean rows %s' % ', '.join(repr(n) for n in order))
        skip = set(order[:order.index(start)])
    if any(rows_by[n][2] for n in order if n not in skip) and not game_data():
        raise SystemExit('make gates: the test gates need the game data - set GAMEDIR and GAMEISO (build.cfg [tests] or the environment)')
    load_note(); t0 = time.time(); results = {}; failed = None; lock = threading.Lock()
    def lane_run(names, quiet):
        for n in names:
            if n in skip: continue
            g = rows_by[n]
            rc, c, dt, log = run(n, g[1], jobs, g[3], quiet=quiet)
            with lock:
                results[n] = ('PASS' if rc == 0 else 'FAIL', c, dt, log)
                if quiet: print('==== %s: %s in %.0f s%s' % (n, 'PASS' if rc == 0 else 'FAIL (exit %d; log %s)' % (rc, log), dt, ('  ' + c) if c else ''), flush=True)
            if rc: return
    for k, st in enumerate(LEAN):
        lanes = [[n for n in ln if n not in skip] for ln in st]; lanes = [ln for ln in lanes if ln]
        if not lanes: continue
        ts = time.time()
        if len(lanes) == 1: lane_run(lanes[0], False)
        else:
            print('==== stage %d: %d lanes side by side: %s' % (k + 1, len(lanes), ' | '.join(' > '.join(ln) for ln in lanes)), flush=True)
            th = [threading.Thread(target=lane_run, args=(ln, True)) for ln in lanes]
            for x in th: x.start()
            for x in th: x.join()
            print('==== stage %d: %.0f s wall' % (k + 1, time.time() - ts), flush=True)
        bad = [n for ln in lanes for n in ln if results.get(n, ('PASS',))[0] == 'FAIL']
        if bad: failed = bad[0]; break
    rows = [(n, results[n][0], results[n][1], results[n][2]) for n in order if n in results]
    table(rows)
    print('lean gate: wall time %.0f s (the rows\' times add up to %.0f s; rows of a stage ran side by side)' % (time.time() - t0, sum(r[3] for r in rows)))
    if failed:
        print('\n%s FAILED; log: %s\nresume at this row after the fix:  make gates J=%d FROM=\'%s\'' % (failed, results[failed][3], jobs, failed))
    # (lane 6.U: no calibration - a DOS unit test under DOSBox-X - and no phase4-status - gate b4's files: FULL=1 has both)
    machine_lines()
    return 1 if failed else 0

# ------------------------------------------------------------------ machine load (docs/refactor/phase4-rules.md 8)
MACHINE = {}
def load_note():
    """the load average at the start; noted under the table when it exceeds the number of cores"""
    if 'load' in MACHINE: return
    try: la = os.getloadavg()[0]
    except OSError: la = None
    MACHINE['load'] = la; MACHINE['cores'] = os.cpu_count() or 1

def calibrate(jobs):
    """once, before the first test gate: testrun.py --calibrate; TEST_SLOWDOWN = min(k, 4) for the following gates
    when k is at least 1.25 (below that the limits stay as they are)"""
    if 'k' in MACHINE: return
    MACHINE['k'] = None
    env = {k: v for k, v in os.environ.items() if k not in ('MAKEFLAGS', 'MAKELEVEL', 'MFLAGS', 'TEST_SLOWDOWN')}
    r = subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'refactor', 'testrun.py'), '--calibrate'], cwd=ROOT, env=env,
                       capture_output=True, text=True, errors='replace')
    m = re.search(r'^calibration: .*slowdown ([0-9.]+)$', r.stdout, re.M)
    if not m: print('calibration: not measured (%s)' % ((r.stdout + r.stderr).strip().splitlines() or ['no output'])[-1]); return
    k = float(m.group(1)); MACHINE['k'] = k; MACHINE['line'] = m.group(0)
    print(m.group(0), flush=True)
    if k >= 1.25: os.environ['TEST_SLOWDOWN'] = '%.2f' % min(k, 4.0)

def machine_lines():
    la, n = MACHINE.get('load'), MACHINE.get('cores', 1)
    if la is not None and la > n:
        print('machine: load average %.1f at the start, above the %d cores: timing-sensitive tests (spl2, irqauto, irqhw) may '
              'be slow or flaky - rerun a red one alone before believing it' % (la, n))
    if MACHINE.get('k') is not None:
        f = os.environ.get('TEST_SLOWDOWN')
        print('machine: %s; unit-test session limits %s' % (MACHINE['line'], ('x %s (TEST_SLOWDOWN)' % f) if f else 'unchanged'))

RESULT = re.compile(r'^(ok|DIFF|FAIL|NO-EXPECTED)\s+(\S+)\s+(CODE\.\d)\b', re.M)

def slow_rerun(log, jobs, rx, rc, counts, dt, more=()):
    """the test-slow gate failed: every slow test with a DIFF or FAIL is run twice more, alone (make test-slow T=NAME:
    nothing else of this worktree runs meanwhile, gates run one after the other).  A (test, program) that fails all
    three runs is a stable failure and the gate fails; one that passes in a rerun is "flaky under load (n of 3)", n the
    runs that failed, and the gate passes with that note.  Any other failure (build, NO-EXPECTED, no result line) is
    not rerun."""
    first = RESULT.findall(open(os.path.join(ROOT, log), errors='replace').read())
    bad = [(t, p) for st, t, p in first if st in ('DIFF', 'FAIL')]
    if not bad or any(st == 'NO-EXPECTED' for st, t, p in first): return rc, counts, dt
    fails = {k: 1 for k in bad}
    for k in range(2):
        for name in dict.fromkeys(t for t, p in bad):
            r, c, d, lg = run('test-slow%s rerun %d %s' % (''.join(' ' + x for x in more), k + 1, name), ['test-slow'] + list(more), jobs, rx, ['T=' + name]); dt += d
            got = {(t, p): st for st, t, p in RESULT.findall(open(os.path.join(ROOT, lg), errors='replace').read())}
            for tp in bad:
                if tp[0] == name and got.get(tp) != 'ok': fails[tp] += 1
    stable = [tp for tp in bad if fails[tp] == 3]
    note = '; '.join('%s %s %s' % (t, p, 'DIFF in 3 of 3 (stable)' if fails[t, p] == 3 else 'flaky under load (%d of 3)' % fails[t, p]) for t, p in bad)
    print('test-slow reruns: ' + note, flush=True)
    return (rc if stable else 0), (counts + ' | ' + note), dt

def status_lines():
    """the summary of `make phase4-status` (remaining marks per class, the lists and b4 counts, branch reviews) under the
    table: every lane report carries the same numbers"""
    r = subprocess.run(['make', '-j1', '--no-print-directory', 'phase4-status'], cwd=ROOT, capture_output=True, text=True, errors='replace',
                       env={k: v for k, v in os.environ.items() if k not in ('MAKEFLAGS', 'MAKELEVEL', 'MFLAGS')})
    ls = r.stdout.splitlines(); keep = []
    for k, l in enumerate(ls):
        if l.startswith('remaining marks per class') and k + 1 < len(ls): keep.append('phase4-status: ' + ls[k + 1].strip())
        elif l.startswith(('outside the byte-equivalence set', '  build/gates/b4.json', '  phase-4 entries per lane', 'branch reviews recorded')):
            keep.append('phase4-status: ' + l.strip())
    print('\n' + '\n'.join(keep or ['phase4-status: exit %d, no summary (%s)' % (r.returncode, (r.stderr.strip().splitlines() or [''])[-1])]))

if __name__ == '__main__': sys.exit(main())
