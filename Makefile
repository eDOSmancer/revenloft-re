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

# ---- build side (docs/REFACTOR.md 6.1, tasks 0.1-0.5) -------------------------------------------------------------
#   make names-check   the symbol database names/*.csv is consistent and covers the sources, and the sources
#                      translated back to the original names have the code of tag phase0-base (tools/names.py)
names-check:
	$(PYTHON) tools/names.py check
	$(PYTHON) tools/names.py verify phase0-base
.PHONY: names-check
# ---- end of build side --------------------------------------------------------------------------------------------

# ---- test side (docs/REFACTOR.md 6.1, tasks 0.6-0.11): make test, make goldens, make coverage --------------------
# (filled in by the test-side branch)
# ---- end of test side ---------------------------------------------------------------------------------------------
