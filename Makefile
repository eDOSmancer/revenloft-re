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
#   make fragments  rewrite the fragment lists link/exact/<PROG>/*.lst from the markers in the sources
#   make IMPL=c     (also code1 / code2 / check-b / test IMPL=c) the configuration with the C references of assembler
#                   routines (the `cref` lines of link/modular/<PROG>/order.txt; IMPL=c:OBJ,... only these) in
#                   build/modular-c; gate b allows the replaced routines there only (docs/refactor/phase3-rules.md,
#                   "C references of assembler routines"); `make cref` lists which routines have a C reference that
#                   passed its tests (docs/refactor/cref.csv)
#   make gates     every gate of docs/refactor/phase3-rules.md section 4 in order, stopping at the first failure, one
#                  summary table (tools/refactor/gates.py; needs GAMEDIR / GAMEISO);  make gates-quick [SINCE=commit]
#                  the product build + gate b + the tests the files changed since SINCE (default HEAD) reach
#   J=N            DOSBox-X runs at once for builds and tests (default 6; J=1: one after the other as before);
#   CACHE=0        do not take compiles / links from the tool cache build/cache (tools/cache.py)
# Tool locations: build.cfg (or environment variables WATCOM10A, WATCOM95, LOADER, ...; see README.md).
PYTHON ?= python3
J ?= 6
SINCE ?= HEAD
export CACHE
ALLOW ?= link/modular/allow.txt
REFBUILD = build/ref/src/build
IMPL ?=
PERTURB ?=
MODDIR = build/modular$(if $(IMPL),-c)$(if $(PERTURB),-p$(PERTURB))
IMPLOPT = $(if $(IMPL),--impl $(IMPL)) $(if $(PERTURB),--perturb $(PERTURB))
GATE_B = $(PYTHON) tools/refactor/lediff.py $(REFBUILD) $(MODDIR) --allow $(ALLOW) --adjacent link/modular/adjacent.txt --statemap link/modular/statemap.txt --callmap link/modular/callmap.txt --prog
all: reference
	$(PYTHON) tools/build.py all --config modular $(IMPLOPT) -j $(J)
	$(GATE_B) CODE1
	$(GATE_B) CODE2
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
exact:
	$(PYTHON) tools/build.py all --config exact
clean:
	$(PYTHON) -c "import shutil; shutil.rmtree('build', ignore_errors=True)"
fragments:
	$(PYTHON) tools/fragments.py lists
.PHONY: all modular code1 code2 check-b reference exact clean fragments

# ---- names (docs/REFACTOR.md 6.1, tasks 0.2-0.3) ------------------------------------------------------------------
#   make names-check   the fragment markers and lists agree; the symbol database names/*.csv is consistent and
#                      covers the sources; the sources translated back to the original names have the code of tag
#                      phase0-base (or of the last commit that certified a change), except the modules that hold a
#                      symbol of the allow-list (tools/names.py verify --allow)
names-check:
	$(PYTHON) tools/fragments.py check
	$(PYTHON) tools/names.py check
	$(PYTHON) tools/names.py verify phase0-base --allow $(ALLOW)
.PHONY: names-check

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
#                        test program and relinked game (PERTURB=2: other sizes); verdicts in results-<config>-perturbN.json
#   make test-slow       the hardware-timed tests only (one at a time, whatever J says)
#   make test J=N        N DOSBox-X runs at once (default 6; J=1 the serial run); same verdicts and results json
#   make goldens         rewrite the expected files from the reference (CONFIG is ignored)
#   make coverage        which functions the tests certify (tools/refactor/coverage.py)
#   make coverage-gate   every function that differs from the reference or is on the allow-list is the declared
#                        target of a test that passed on the reference (coverage.py --since phase2)
CONFIG ?= modular
T ?=
test:
	$(PYTHON) tools/refactor/testrun.py -j $(J) --config=$(CONFIG) $(if $(IMPL),--impl=$(IMPL)) $(if $(PERTURB),--perturb=$(PERTURB)) $(T)
test-slow:
	$(PYTHON) tools/refactor/testrun.py -j $(J) --slow --config=$(CONFIG) $(T)
goldens:
	$(PYTHON) tools/refactor/testrun.py -j $(J) --goldens --all --config=reference $(T)
coverage:
	$(PYTHON) tools/refactor/coverage.py
coverage-gate:
	$(PYTHON) tools/refactor/coverage.py --since phase2
coverage-run:
	$(PYTHON) tools/refactor/testrun.py -j $(J) --cover --config=$(CONFIG)
	$(PYTHON) tools/refactor/coverage.py
mutate:
	$(PYTHON) tools/refactor/testrun.py --mutate --config=$(CONFIG) $(T)
cref:
	$(PYTHON) tools/refactor/cref.py
gates: ; $(PYTHON) tools/refactor/gates.py -j $(J)
gates-quick: ; $(PYTHON) tools/refactor/gates.py --quick $(SINCE) -j $(J)
host-test: ; $(PYTHON) tools/port/hosttest.py $(if $(M64),--m64) $(T)   # phase 5 probe: the unit tests of tests/host.txt built natively with gcc (docs/refactor/port-probe.md)
.PHONY: test test-slow goldens coverage coverage-gate coverage-run mutate cref gates gates-quick
# --- end of tests ---------------------------------------------------------------------------------------------
