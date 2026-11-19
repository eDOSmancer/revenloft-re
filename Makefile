# Ravenloft: Strahd's Possession - CODE.1 and CODE.2 from source.
#   make          build both programs and compare their SHA-1 with expected.sha1 (exit status 0 only if both match)
#   make code1    CODE.1 only            make code2    CODE.2 only
#   make clean    remove build/
# Tool locations: build.cfg (or environment variables WATCOM10A, WATCOM95, LOADER, ...; see README.md).
PYTHON ?= python3
all:
	$(PYTHON) tools/build.py all
exact: all
code1:
	$(PYTHON) tools/build.py CODE.1
code2:
	$(PYTHON) tools/build.py CODE.2
clean:
	$(PYTHON) -c "import shutil; shutil.rmtree('build', ignore_errors=True)"
.PHONY: all exact code1 code2 clean

# ---- two build configurations (docs/REFACTOR.md 6.3, phase 2; README.md "Two build configurations") ---------------
#   make exact       = make: every original module put together from its fragments, original link order, SHA-1
#   make modular     every source file its own object, layered link order (link/modular/<PROG>/order.txt) into
#                    build/modular; then gate b against the exact build in build/ (make exact first): every function,
#                    data object and constant equivalent, data layout identical (ALLOW=file: functions that may differ)
#   make fragments   rewrite the fragment lists link/exact/<PROG>/*.lst from the markers in the sources
MODULAR_ALLOW ?= link/modular/allow.txt
modular:
	$(PYTHON) tools/build.py all --config modular
	$(PYTHON) tools/refactor/lediff.py build build/modular --prog CODE1 --require-layout $(if $(wildcard $(MODULAR_ALLOW)),--allow $(MODULAR_ALLOW))
	$(PYTHON) tools/refactor/lediff.py build build/modular --prog CODE2 --require-layout $(if $(wildcard $(MODULAR_ALLOW)),--allow $(MODULAR_ALLOW))
fragments:
	$(PYTHON) tools/fragments.py lists
.PHONY: modular fragments

# ---- build side (docs/REFACTOR.md 6.1, tasks 0.1-0.5) -------------------------------------------------------------
#   make names-check   the symbol database names/*.csv is consistent and covers the sources, and the sources
#                      translated back to the original names have the code of tag phase0-base (tools/names.py)
#   make reference     keep the current build (both SHA-1 must be OK) in build/reference: the A side of check-b
#   make check-b       gate b: the current build against REF (default build/reference), both programs: every
#                      function, data object and constant equivalent modulo addresses (tools/refactor/lediff.py);
#                      ALLOW=file names the functions that may differ
REF ?= build/reference
ALLOW ?=
names-check:
	$(PYTHON) tools/fragments.py check
	$(PYTHON) tools/names.py check
	$(PYTHON) tools/names.py verify phase0-base
reference:
	$(PYTHON) tools/refactor/lediff.py keep build $(REF)
check-b:
	$(PYTHON) tools/refactor/lediff.py $(REF) build --prog CODE1 $(if $(ALLOW),--allow $(ALLOW))
	$(PYTHON) tools/refactor/lediff.py $(REF) build --prog CODE2 $(if $(ALLOW),--allow $(ALLOW))
.PHONY: names-check reference check-b
# ---- end of build side --------------------------------------------------------------------------------------------

# --- tests (docs/REFACTOR.md 5.5-5.8; tests/manifest.txt; tools/refactor/testrun.py) -------------------------
#   make test        build and run the tests of tests/manifest.txt (not the slow ones) on the current build
#                    (CONFIG=exact, the default, or CONFIG=modular: the objects of make modular),
#                    compare with tests/expected/; summary, exit status 1 on any difference
#   make test-slow   the hardware-timed tests only        make goldens   rewrite the expected files (exact build only)
#   make coverage    which functions the tests certify (tools/refactor/coverage.py)
CONFIG ?= exact
test:
	$(PYTHON) tools/refactor/testrun.py --config=$(CONFIG)
test-slow:
	$(PYTHON) tools/refactor/testrun.py --slow --config=$(CONFIG)
goldens:
	$(PYTHON) tools/refactor/testrun.py --goldens --all
coverage:
	$(PYTHON) tools/refactor/coverage.py
coverage-run:
	$(PYTHON) tools/refactor/testrun.py --cover
	$(PYTHON) tools/refactor/coverage.py
mutate:
	$(PYTHON) tools/refactor/testrun.py --mutate
.PHONY: test test-slow goldens coverage coverage-run mutate
# --- end of tests ---------------------------------------------------------------------------------------------
