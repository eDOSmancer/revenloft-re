# Ravenloft: Strahd's Possession - CODE.1 and CODE.2 from source.
#   make          build both programs and compare their SHA-1 with expected.sha1 (exit status 0 only if both match)
#   make code1    CODE.1 only            make code2    CODE.2 only
#   make clean    remove build/
# Tool locations: build.cfg (or environment variables WATCOM10A, WATCOM95, LOADER, ...; see README.md).
PYTHON ?= python3
all:
	$(PYTHON) tools/build.py all
code1:
	$(PYTHON) tools/build.py CODE.1
code2:
	$(PYTHON) tools/build.py CODE.2
clean:
	$(PYTHON) -c "import shutil; shutil.rmtree('build', ignore_errors=True)"
.PHONY: all code1 code2 clean
# --- tests (docs/REFACTOR.md 5.5-5.8; tests/manifest.txt; tools/refactor/testrun.py) -------------------------
#   make test        build and run the tests of tests/manifest.txt (not the slow ones) on the current build,
#                    compare with tests/expected/; summary, exit status 1 on any difference
#   make test-slow   the hardware-timed tests only        make goldens   rewrite the expected files (exact build only)
#   make coverage    which functions the tests certify (tools/refactor/coverage.py)
test:
	$(PYTHON) tools/refactor/testrun.py
test-slow:
	$(PYTHON) tools/refactor/testrun.py --slow
goldens:
	$(PYTHON) tools/refactor/testrun.py --goldens --all
coverage:
	$(PYTHON) tools/refactor/coverage.py
.PHONY: test test-slow goldens coverage
# --- end of tests ---------------------------------------------------------------------------------------------
