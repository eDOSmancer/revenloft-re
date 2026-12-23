# Ravenloft: Strahd's Possession - CODE.1 and CODE.2 from source.  Phase 3 on (docs/refactor/phase3-rules.md):
#   make            the product: the modular build of the working tree (build/modular) and gate b against the reference
#                   (every function, data object, uninitialised object and constant equivalent - compared by symbol,
#                   not by address - except the symbols of the allow-list link/modular/allow.txt; the data layout is
#                   reported, not required); builds the reference first if needed
#   make PERTURB=N  the same with perturbation objects linked first and in the middle (build/modular-pN): gate b must
#                   pass there too (tools/build.py --perturb; with `make test PERTURB=N` the layout-independence gate)
#   make reference  the reference: tag phase2 exported to build/ref/src and built there in its exact configuration,
#                   both SHA-1 checked (tools/refactor/reference.py); nothing to do when already built
#   make code1      CODE.1 only (modular + gate b)        make code2    CODE.2 only
#   make check-b    gate b again without building          make clean    remove build/ (the reference too)
#   make exact      the working tree's exact configuration (fragments put together, original link order) and its
#                   SHA-1: a diagnostic; a mismatch fails only while the allow-list is empty (README.md)
#                   (it no longer builds since phase 3: fragments use names of @modular regions; docs/refactor/phase4-rules.md 8)
#   make fragments  rewrite the fragment lists link/exact/<PROG>/*.lst from the markers in the sources
#   make IMPL=c     (also code1 / code2 / check-b / test IMPL=c) the configuration with the C references of assembler
#                   routines (the `cref` lines of link/modular/<PROG>/order.txt; IMPL=c:OBJ,... only these) in
#                   build/modular-c; gate b allows the replaced routines there only (docs/refactor/phase3-rules.md,
#                   "C references of assembler routines"); `make cref` lists which routines have a C reference that
#                   passed its tests (docs/refactor/cref.csv)
#   make gates     every gate of docs/refactor/phase3-rules.md section 4 in order, stopping at the first failure, one
#                  summary table (tools/refactor/gates.py; needs GAMEDIR / GAMEISO); FROM='GATE' resumes at a gate (the
#                  failure prints the command), ONLY='GATE,GATE' runs these only;  make gates-quick [SINCE=commit]
#                  the product build + gate b (and b4) + names-check + the tests the files changed since SINCE reach (default:
#                  the merge-base with the branch's upstream or refactor-int, so every change of the lane; SINCE=HEAD: uncommitted only)
#   make OW2=1     phase 5, gate e step 1 (docs/REFACTOR.md 5.10): the modular configuration compiled, assembled and linked
#                  with Open Watcom 2's native tools (build.cfg WATCOM2, default /opt/watcom; tools/ow2.py), its C library,
#                  the DOS/4GW Professional loader: build/ow2/CODE.1, CODE.2.  No gate b / b4 (they compare with the original
#                  compilers' output);  make test OW2=1 / make test-slow OW2=1: the same tests and expected files, every
#                  test program built by Open Watcom 2 too, run under DOSBox-X (work directories build/test-ow2/)
#   make HOST=1    phase 5, gate e step 2 (docs/REFACTOR.md 5.10, 6.6 "Status: 5.C"): both programs built natively for the
#                  host (gcc -m32; HOSTCC=clang: clang) with the fake backend and the host backend src/platform/host, as the
#                  integration runs link them (tools/port/hosttest.py --build, tools/port/hostprog.py);  make test HOST=1
#                  [HOSTCC=clang]: every test of the manifest that is not slow (unit tests and integration runs) built and run
#                  natively against the same expected files; a test listed in tests/host-skip.txt with its verdict is
#                  SKIP-HOST, a listed test that passes fails (work directories build/port/host/);  VIDEO=linear (lane 5.O):
#                  the video of the SDL direct build - the VGA model's linear storage, the game's objects with
#                  PF_VIDEO_LINEAR (docs/refactor/native-inventory.md section 9; build/port/host/<arch>[-clang]-linear)
#   make SDL=1     phase 5 lanes 5.F / 5.K / 5.M (docs/REFACTOR.md 6.6, docs/RUNNING.md): CODE.1 and CODE.2 as one native
#                  32-bit program on the SDL3 backend (src/platform/sdl, src/app/sdl; tools/port/sdlprog.py), by default
#                  (lane 5.M) on the direct backend (src/platform/native: the pf_ functions on SDL's events, no DOS backend, no
#                  machine model): build/sdl-direct/ravenloft;  BACKEND=machine: the DOS backend on the PC model
#                  (src/platform/sdl/machine.c), build/sdl/ravenloft;  HOSTCC=clang: built with clang (build/sdl[-direct]-clang);
#                  SAN=1: with AddressSanitizer / UBSan (build/sdl-san[-direct][-clang]);  BITS=64 (lane 5.U, direct backend
#                  only): the 64-bit build, the game's 32-bit data model kept (docs/refactor/bits64-inventory.md section 4),
#                  build/sdl-direct-64[-clang].  make sdl-test [BACKEND=] [HOSTCC=] [SAN=1]:
#                  the tests of that build (tools/port/sdltest.py; T=--unit: the unit tests and the backend contract only;
#                  T=--rt: the real-time tests, lane 5.G)
#   make FIX=B144,B200 | FIX=all   phase 6 (docs/REFACTOR.md 6.7 "Status: 6.A", docs/fixes.md, tools/fixes.py): the fixes of
#                  original defects named turned on (every switch FIX_<id> of include/fixes.h is 0 by default; FIX=all: all of
#                  them): the modular configuration with them, build/modular-fix (no gate b / b4); with OW2=1 build/ow2-fix,
#                  with HOST=1 build/port/host/<arch>-fix, with SDL=1 build/sdl-direct-fix;  make test FIX=... [OW2=1 | HOST=1],
#                  make sdl-test FIX=...: the tests on those builds, with the tests of tests/fixes.txt the set selects and the
#                  verdicts of tests/fix-expect.txt;  make fix-check: switches, register, sources and tests agree
#   J=N            DOSBox-X runs at once for builds and tests (default 6; J=1: one after the other as before);
#   CACHE=0        do not take compiles / links from the tool cache build/cache (tools/cache.py)
# Tool locations: build.cfg (or environment variables WATCOM10A, WATCOM95, LOADER, ...; see README.md).
PYTHON ?= python3
J ?= 6
SINCE ?=
export CACHE
ALLOW ?= link/modular/allow.txt
REFBUILD = build/ref/src/build
IMPL ?=
PERTURB ?=
OW2 ?=
HOST ?=
HOSTCC ?=
HOSTOPT = $(if $(HOSTCC),--cc=$(HOSTCC))
VIDEO ?=
VIDEOOPT = $(if $(filter linear,$(VIDEO)),--linear,$(if $(VIDEO),$(error VIDEO=linear or nothing)))
BACKEND ?= direct
BACKENDOPT = $(if $(BACKEND),--backend=$(BACKEND))
SANOPT = $(if $(SAN),--sanitize)
BITS ?=
BITSOPT = $(if $(filter 64,$(BITS)),--bits=64,$(if $(BITS),$(error BITS=64 or nothing)))
HOSTBITSOPT = $(if $(filter 64,$(BITS)),--m64)   # lane 6.I: make [test] HOST=1 BITS=64, the game's suite as 64-bit programs
FIX ?=
# the release set (the owner's decisions of 2026-12-11 and, adding B1131 for v2.0.0, 2026-12-23; docs/fixes.md "The release set"): the switches the released
# binaries are built with - the one definition, taken by FIX=release (the gate rows "... FIX release", the GitHub
# workflows); the default build has none (FIX empty: the faithful program)
RELEASE_FIX = B1122,B1124,B1125,B1130,B1131
override FIX := $(if $(filter release,$(FIX)),$(RELEASE_FIX),$(FIX))
FIXOPT = $(if $(FIX),--fix=$(FIX))
STANDALONEOPT = $(if $(STANDALONE),--standalone)
HARDENOPT = $(if $(HARDEN),--harden)   # lane 6.F: the SDL program / its tests with a distribution's hardening flags (build/...-hardened)
MODDIR = build/modular$(if $(IMPL),-c)$(if $(PERTURB),-p$(PERTURB))
IMPLOPT = $(if $(IMPL),--impl $(IMPL)) $(if $(PERTURB),--perturb $(PERTURB))
GATE_B = $(PYTHON) tools/refactor/lediff.py $(REFBUILD) $(MODDIR) --allow $(ALLOW) --adjacent link/modular/adjacent.txt --statemap link/modular/statemap.txt --callmap link/modular/callmap.txt --fillers link/modular/fillers.txt --splits link/modular/splits.txt --prog
GATE_B4 = $(if $(IMPL)$(PERTURB),,$(PYTHON) tools/refactor/phase3ref.py b4)
ifneq ($(SDL),)
all:
	$(if $(IMPL)$(PERTURB)$(OW2)$(HOST),$(error SDL=1: not with IMPL=, PERTURB=, OW2= or HOST=))$(PYTHON) tools/port/sdlprog.py $(HOSTOPT) $(BACKENDOPT) $(SANOPT) $(BITSOPT) $(STANDALONEOPT) $(FIXOPT) $(HARDENOPT)
else ifneq ($(HOST),)
all:
	$(if $(IMPL)$(PERTURB)$(OW2),$(error HOST=1: not with IMPL=, PERTURB= or OW2=))$(PYTHON) tools/port/hosttest.py --build $(HOSTOPT) $(VIDEOOPT) $(FIXOPT) $(HOSTBITSOPT) $(STANDALONEOPT)
else ifneq ($(OW2),)
all:
	$(if $(IMPL)$(PERTURB),$(error OW2=1: not with IMPL= or PERTURB=))$(PYTHON) tools/build.py all --config modular --cc ow2 $(if $(FIX),--fix $(FIX)) -j $(J)
else ifneq ($(FIX),)
all:
	$(if $(IMPL)$(PERTURB),$(error FIX=: not with IMPL= or PERTURB=))$(PYTHON) tools/build.py all --config modular --fix $(FIX) -j $(J)
else
all: reference phase3ref
	$(PYTHON) tools/build.py all --config modular $(IMPLOPT) -j $(J)
	$(GATE_B) CODE1
	$(GATE_B) CODE2
	$(GATE_B4)
endif
modular: all
code1: reference
	$(PYTHON) tools/build.py CODE.1 --config modular $(IMPLOPT) -j $(J)
	$(GATE_B) CODE1
code2: reference
	$(PYTHON) tools/build.py CODE.2 --config modular $(IMPLOPT) -j $(J)
	$(GATE_B) CODE2
check-b:
	$(GATE_B) CODE1
	$(GATE_B) CODE2
reference:
	$(PYTHON) tools/refactor/reference.py build
#   make phase3ref  the second reference of phase 4: tag phase3 exported to build/ref3/src and built there in its modular
#                   configuration (tools/refactor/phase3ref.py); nothing to do when already built.  `make` then also runs
#                   gate b4 (default configuration only): everything not on a phase 4 list (link/modular/phase4/*.txt)
#                   equivalent to the phase 3 build;  make check-b4  gate b4 again without building
phase3ref: reference
	$(PYTHON) tools/refactor/phase3ref.py build -j $(J)
check-b4:
	$(PYTHON) tools/refactor/phase3ref.py b4
exact:
	$(PYTHON) tools/build.py all --config exact
clean:
	$(PYTHON) -c "import shutil; shutil.rmtree('build', ignore_errors=True)"
fragments:
	$(PYTHON) tools/fragments.py lists
.PHONY: all modular code1 code2 check-b reference phase3ref check-b4 exact clean fragments

# ---- names (docs/REFACTOR.md 6.1, tasks 0.2-0.3) ------------------------------------------------------------------
#   make names-check   the fragment markers and lists agree; the symbol database names/*.csv is consistent and
#                      covers the sources; the sources translated back to the original names have the code of tag
#                      phase0-base (or of the last commit that certified a change), except the modules that hold a
#                      symbol of the allow-list (tools/names.py verify --allow); phase 4: nor the modules with a symbol of
#                      a phase 4 list, and a module that gate b4 (build/gates/b4.json, newer than its files) finds equivalent
#                      may differ in tokens; #pragma pack and #include lines are not compared (docs/refactor/phase4-rules.md 8)
#   make layout-audit [OW2=1 | HOST=1 [HOSTCC=clang] | SDL=1 [BACKEND=machine|direct] [HOSTCC=clang]]   the data layout
#                      audit (tools/refactor/layoutaudit.py); SDL=1 follows BACKEND= as `make SDL=1` (default direct: with
#                      --native, the direct backend's own data objects too; lane 5.P)
layout-audit:
	$(PYTHON) tools/refactor/layoutaudit.py $(if $(OW2),--ow2) $(if $(SDL),--host build/sdl$(if $(filter direct,$(BACKEND)),-direct)$(if $(BITS),-64)$(if $(STANDALONE),-standalone)$(if $(filter clang,$(HOSTCC)),-clang)/ravenloft $(if $(filter direct,$(BACKEND)),--native) $(if $(BITS),--bits64) $(STANDALONEOPT)) $(if $(HOST),--host-build $(HOSTOPT))
names-check:
	$(PYTHON) tools/fragments.py check
	$(PYTHON) tools/names.py check
	$(PYTHON) tools/names.py verify phase0-base --allow $(ALLOW)
#   make names-db-check   lane 6.U: the first two of names-check (fragment markers and lists, the symbol database) - the
#                      lean gate's row: names verify takes gate b4's verdicts (build/gates/b4.json, written by `make`)
names-db-check:
	$(PYTHON) tools/fragments.py check
	$(PYTHON) tools/names.py check
.PHONY: names-check names-db-check

# ---- layers (docs/REFACTOR.md 4.1, the exit of phase 3; tools/refactor/layers.py) ----------------------------------
#   make layers        no upward call between the layers in the objects of the modular build (MODDIR; `make` first):
#                      layers.py --check, a gate of docs/refactor/phase3-rules.md section 4; then the other exit checks
#                      of phase 3: game includes no platform header, game calls no platform function
#                      (step 3.14), res calls no draw function (layers.py --exit-checks: gates since step 3.14), and one
#                      level down, reported only: the engine reaches the machine only through pf_ functions (--engine)
layers:
	$(PYTHON) tools/refactor/layers.py --check --build $(MODDIR)
	$(PYTHON) tools/refactor/layers.py --exit-checks --build $(MODDIR)
	$(PYTHON) tools/refactor/layers.py --exit-checks --report --engine --build $(MODDIR) | sed -n '/^engine includes/,$$p' | grep -v '^    '
.PHONY: layers

# --- tests (docs/REFACTOR.md 5.5-5.8; tests/manifest.txt; tools/refactor/testrun.py) -------------------------
#   make test            build and run the tests of tests/manifest.txt (not the slow ones) against the objects of
#                        CONFIG (modular, the default: the product; reference: the build of tag phase2 - where goldens
#                        come from and where a test must be green before its target changes; exact: the working
#                        tree's exact build), compare with tests/expected/; exit status 1 on any difference
#                        T="name ..." runs only these tests of the manifest (all targets of this block take it)
#   make test PERTURB=1  the layout-independence gate: the same tests and expected files with perturbation objects
#                        (initialised and uninitialised data, a constant, code) linked first and in the middle of every
#                        test program and relinked game (PERTURB=2: other sizes), and 16 bytes of 0xa5 between two data
#                        stubs that do not touch in the program's map (manifest `span=`, `stubpack`); verdicts in results-<config>-perturbN.json
#   make test-slow       the hardware-timed tests only (one at a time, whatever J says)
#   make test J=N        N DOSBox-X runs at once (default 6; J=1 the serial run); same verdicts and results json
#   make goldens         rewrite the expected files from the reference (CONFIG is ignored, except phase3 and an explicit
#                        CONFIG=modular: make goldens CONFIG=modular T="name ..." writes the expected files of the named
#                        modular-only tests from the working tree's modular build (the reference skips them; a test that is not
#                        modular-only is refused)
#   make coverage        which functions the tests certify (tools/refactor/coverage.py)
#   make coverage-gate   every function that differs from the reference or is on the allow-list is the declared
#                        target of a test that passed on the reference (coverage.py --since phase2)
CONFIG ?= modular
T ?=
#   make test CONFIG=phase3 [T="name ..."]   the present tests against the objects of the modular build of tag phase3
#                        (make phase3ref; testrun.py --config=phase3; phase 4: where a function made in phase 3 must be green
#                        before its change; without T= every test that can run there);  make goldens CONFIG=phase3
#                        [T="name ..."]  expected files of modular-only tests from that build (without T=: every
#                        modular-only test that can run there)
test:
	$(if $(HOST),$(PYTHON) tools/port/hosttest.py --suite -j $(J) $(HOSTOPT) $(VIDEOOPT) $(FIXOPT) $(HOSTBITSOPT) $(STANDALONEOPT) $(T),$(PYTHON) tools/refactor/testrun.py -j $(J) --config=$(CONFIG) $(if $(IMPL),--impl=$(IMPL)) $(if $(PERTURB),--perturb=$(PERTURB)) $(if $(OW2),--cc=ow2) $(FIXOPT) $(T))
test-slow:
	$(PYTHON) tools/refactor/testrun.py -j $(J) --slow --config=$(CONFIG) $(if $(OW2),--cc=ow2) $(FIXOPT) $(T)
goldens:
ifeq ($(CONFIG),phase3)
	$(PYTHON) tools/refactor/testrun.py -j $(J) --goldens --config=phase3 $(T)
else ifneq ($(and $(filter modular,$(CONFIG)),$(filter command environment,$(firstword $(origin CONFIG)))),)
	$(PYTHON) tools/refactor/testrun.py -j $(J) --goldens --config=modular $(T)
else
	$(PYTHON) tools/refactor/testrun.py -j $(J) --goldens --all --config=reference $(T)
endif
coverage:
	$(PYTHON) tools/refactor/coverage.py
coverage-gate:
	$(PYTHON) tools/refactor/coverage.py --since phase2
#   make phase4-check    phase 4 (docs/refactor/phase4-rules.md): every entry of link/modular/phase4/*.txt has tests that
#                        passed before the change and a complete branch review committed before the entry
#                        (coverage.py --since phase3 = tools/refactor/phase4check.py)
#                        STRICT=1: an entry without a mutation record of its test's present files fails (make gates runs it so)
#                        RUN=1: the tests of an entry without a current pass on its configuration in this worktree (other
#                        lanes' entries after a merge) are run first (make test CONFIG=reference|phase3 T=...), then the check
phase4-check:
	$(if $(RUN)$(STRICT),$(PYTHON) tools/refactor/phase4check.py $(if $(RUN),--run-missing -j $(J)) $(if $(STRICT),--strict),$(PYTHON) tools/refactor/coverage.py --since phase3)
coverage-run:
	$(PYTHON) tools/refactor/testrun.py -j $(J) --cover --config=$(CONFIG)
	$(PYTHON) tools/refactor/coverage.py
mutate:
	$(PYTHON) tools/refactor/testrun.py -j $(J) --mutate --config=$(CONFIG) $(T)
#   make mutate-branches F=FUNC T="name ..." [CONFIG=reference]   every conditional jump of FUNC inverted in turn in the
#                        tests' link (phase 4 branch review, docs/refactor/phase4-rules.md); survivors are listed;
#                        unit and integration tests (the relinked game with the mutated object); FUNC a public or static
#                        function, OBJ:NAME, or OBJ:A-B (a code range of OBJ); IMPL=c: also the C references (link/IMPL.TXT);
#                        J=N (also make mutate): N mutants built and run at once, the verdicts of J=1
mutate-branches:
	$(PYTHON) tools/refactor/testrun.py -j $(J) --mutate-branches=$(F) --config=$(CONFIG) $(if $(IMPL),--impl=$(IMPL)) $(T)
cref:
	$(PYTHON) tools/refactor/cref.py
sdl-test: ; $(PYTHON) tools/port/sdltest.py $(T) $(BACKENDOPT) $(HOSTOPT) $(SANOPT) $(BITSOPT) $(STANDALONEOPT) $(FIXOPT) $(HARDENOPT)   # phase 5 lane 5.F: the SDL3 program's tests (T=--unit: the unit tests only; docs/REFACTOR.md 6.6 "Status: 5.F")
audio-test: ; $(MAKE) --no-print-directory -f tests/audio/audio.mk -j $(J) run $(if $(UPDATE),UPDATE=1)   # phase 5 lane 5.D: the portable audio engine src/platform/audio, four native builds, its tests (tests/audio/audio.mk); UPDATE=1 rewrites their expected files
#   make sdl-facts-check   lane 6.B: the DOS build's facts the SDL builds used (their records, make SDL=1 / make SDL=1 BITS=64)
#                    are those committed in link/sdl (tools/port/sdlfacts.py check);  make sdl-facts: write them there
#   make SDL=1 BITS=64 STANDALONE=1   the 64-bit direct program from the committed facts, without the DOS build (no Watcom,
#                    no DOSBox-X, no reference, no game data): build/sdl-direct-64-standalone/ravenloft (docs/RUNNING.md);
#                    make sdl-compare: its loaded sections against build/sdl-direct-64's (identical but the masked library bytes)
#   make ci-test [BITS=64 STANDALONE=1]   the tests that need neither game data nor the DOS build (the GitHub workflows):
#                    t_sdl, t_vgalin, t_vidnat (32 and 64 bits), t_locate (32 and 64), the program's start without a game, the
#                    audio engine's tests (tests/audio; the game-data part skips)
#   make SDL=1 BITS=64 STANDALONE=1 HARDEN=1; make ci-test BITS=64 STANDALONE=1 HARDEN=1   lane 6.F: the same with a
#                    distribution's hardening flags on every compile (-O2 -D_FORTIFY_SOURCE=3 -fstack-protector-strong, C++
#                    -D_GLIBCXX_ASSERTIONS; tools/port/hosttest.py HARDEN_C): build/sdl-direct-64-standalone-hardened,
#                    build/audio-hardened
sdl-facts-check: ; $(PYTHON) tools/port/sdlfacts.py check
sdl-facts: ; $(PYTHON) tools/port/sdlfacts.py write
sdl-compare: ; $(PYTHON) tools/port/sdlfacts.py compare build/sdl-direct-64/ravenloft build/sdl-direct-64-standalone/ravenloft
ci-test:
	$(PYTHON) tools/port/sdltest.py --ci --backend=direct $(HOSTOPT) $(BITSOPT) $(STANDALONEOPT) $(HARDENOPT) $(FIXOPT)
	$(MAKE) --no-print-directory -f tests/audio/audio.mk -j $(J) run $(if $(HARDEN),HARDEN=1)
#   make fix-goldens FIX=...   lane 6.I: the DOS runs of the e2e steps that tests/fix-expect.txt lists for the set (ldmenu
#                    with B1122), on the DOS FIX build under DOSBox-X, saved to tests/expected-local-fix/<set>/ (local, as the
#                    goldens: CRCs of the game's data); `make sdl-test FIX=... T='--fix-dos=saved'` (the lean `make gates`)
#                    compares with them instead of a fresh DOS run
fix-goldens:
	$(if $(FIX),,$(error make fix-goldens FIX=...))$(MAKE) --no-print-directory all FIX=$(FIX) J=$(J)
	$(MAKE) --no-print-directory test FIX=$(FIX) J=$(J) T="$$($(PYTHON) tools/port/sdltest.py --fix=$(FIX) --fix-dos-steps)"
	$(PYTHON) tools/port/sdltest.py --fix=$(FIX) --save-fix-dos
#   make dos-facts       lane 6.U: the DOS build's facts the native test tools take (the host suite, the SDL tests' contract and
#                    fake runs, the SDL layout audit; tools/port/dosfacts.py), recorded from normal runs against the DOS build
#                    (make IMPL=c, make FIX=all and the reference first: they build under DOSBox-X) and written to link/facts;
#                    also the SDL program's (make sdl-facts after the two SDL builds).  With STANDALONE=1 (`make [test] HOST=1
#                    STANDALONE=1`, `make sdl-test STANDALONE=1`, `make layout-audit SDL=1 STANDALONE=1`) the tools take them
#                    from there and open no file of the DOS build - what `make gates` runs
#   make dos-facts-check   the same record runs, then the check: every fact recorded is the committed one (gate row
#                    dos-facts, FULL=1 only); link/sdl too (sdl-facts-check)
dos-facts:
	$(MAKE) --no-print-directory IMPL=c J=$(J)
	$(MAKE) --no-print-directory FIX=all J=$(J)
	$(MAKE) --no-print-directory SDL=1 J=$(J)
	$(PYTHON) tools/port/dosfacts.py record -j $(J)
	$(PYTHON) tools/port/dosfacts.py write
	$(PYTHON) tools/port/sdlfacts.py write
dos-facts-check:
	$(MAKE) --no-print-directory IMPL=c J=$(J)
	$(MAKE) --no-print-directory FIX=all J=$(J)
	$(MAKE) --no-print-directory SDL=1 J=$(J)
	$(PYTHON) tools/port/dosfacts.py record -j $(J)
	$(PYTHON) tools/port/dosfacts.py check
	$(PYTHON) tools/port/sdlfacts.py check
.PHONY: sdl-facts-check sdl-facts sdl-compare ci-test fix-goldens dos-facts dos-facts-check
#   make gates [FULL=1]   lane 6.I: the lean gate by default (gcc, 64 bits, the SDL direct backend, no DOS test run; rows run
#                    side by side where their directories are apart: tools/refactor/gates.py LEAN); FULL=1 the complete matrix
gates: ; $(PYTHON) tools/refactor/gates.py -j $(J) $(if $(FULL),--full) $(if $(FROM),--from '$(FROM)') $(if $(ONLY),--only '$(ONLY)')
gates-quick: ; $(PYTHON) tools/refactor/gates.py --quick $(SINCE) -j $(J)
host-test: ; $(PYTHON) tools/port/hosttest.py $(if $(M64),--m64) $(T)   # phase 5 probe: the unit tests of tests/host.txt built natively with gcc (docs/refactor/port-probe.md)
#   make phase4-work     the work list of phase 4: docs/refactor/phase4-work.csv (tools/refactor/phase4work.py)
#   make phase4-status   what remains, per class and layer; the equivalence lists, host tests, syntax passes, reviews
#                        (PROBE=1: tools/port/probe.py --no-write first, its fresh results)
#   make warn [WRITE=1]  the warnings gate of phase 4: every C file with the original compilers at -wx (DOSBox-X) and with
#                        OW2 / gcc -m32 (tools/port/probe.py); fails if a file has more errors or warnings than in
#                        docs/refactor/warn-baseline.csv; WRITE=1 lowers the baseline (integration branch only)
fix-check: ; $(PYTHON) tools/fixes.py check   # phase 6: the switches of include/fixes.h, the register's column fix, the sources, tests/fixes.txt, docs/fixes.md (tools/fixes.py)
warn: ; $(PYTHON) tools/refactor/warn.py -j $(J) $(if $(WRITE),--write)
phase4-work: ; $(PYTHON) tools/refactor/phase4work.py write
phase4-status: ; $(PYTHON) tools/refactor/phase4work.py status $(if $(filter 0,$(PROBE)),--no-probe,$(if $(PROBE),--probe))
.PHONY: fix-check layout-audit sdl-test test test-slow goldens coverage coverage-gate phase4-check coverage-run mutate mutate-branches cref gates gates-quick phase4-work phase4-status warn host-test
# --- end of tests ---------------------------------------------------------------------------------------------
