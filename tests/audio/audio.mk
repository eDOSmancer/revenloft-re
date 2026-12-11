# tests/audio/audio.mk - the tests of the portable audio engine src/platform/audio (phase 5, lane 5.D; docs/REFACTOR.md
# 6.6 "Status: 5.D").  `make audio-test` runs it from the top Makefile.
#
# Four native builds of the engine and its test programs, each with its own warnings as errors:
#   gcc32 gcc64 clang32 clang64   (-m32 / -m64; C99 -Wall -Wextra -pedantic; the C++ wrapper -Wall -Wextra;
#                                   ymfm with -Wall -Wextra minus unused-parameter / sign-compare, its only kinds)
# Programs per build (build/audio/<build>/):
#   t_audio        unit and integration tests with hand-made inputs and hand-written expectations
#   t_audio_replay the request lists of the suite's sound test (tests/expected/code2/snd.txt) replayed into the engine
#   t_audio_data   every music sequence and sample of the game (only with GAMEDIR; run from gcc64)
# tests/audio/run.py runs them, compares the four builds' outputs with each other and with tests/audio/expected/,
# the game-data report with the local golden tests/expected-local/audio/gamedata.txt (git-ignored).
#   make audio-test UPDATE=1   rewrites tests/audio/expected/*.txt and the local golden from this run (review the diff)
ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/../..)
# lane 6.F: HARDEN=1 (make ci-test HARDEN=1) - a distribution's hardening flags on every compile, build/audio-hardened
HARDEN ?=
OUT := $(ROOT)/build/audio$(if $(HARDEN),-hardened)
HARDEN_C := $(if $(HARDEN),-O2 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3 -fstack-protector-strong)
HARDEN_CXX := $(if $(HARDEN),$(HARDEN_C) -D_GLIBCXX_ASSERTIONS)
SRC := $(ROOT)/src/platform/audio
YM := $(ROOT)/src/thirdparty/ymfm
T := $(ROOT)/tests/audio
PYTHON ?= python3
BUILDS := gcc32 gcc64 clang32 clang64

ENGINE_C := pfa.c pfa_seq.c pfa_fm.c pfa_voc.c pfa_parse.c
YMFM_CPP := ymfm_opl.cpp ymfm_adpcm.cpp ymfm_pcm.cpp
PROGS := t_audio t_audio_replay t_audio_data

CFLAGS_ALL := -std=c99 -O2 -Wall -Wextra -pedantic -Werror -I$(SRC) $(HARDEN_C)
CXXFLAGS_ALL := -std=c++14 -O2 -Wall -Wextra -Werror -I$(SRC) -isystem $(YM) $(HARDEN_CXX)
YMFLAGS := -std=c++14 -O2 -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -Werror $(HARDEN_CXX)

cc_gcc32 := gcc -m32
cc_gcc64 := gcc -m64
cc_clang32 := clang -m32
cc_clang64 := clang -m64
cxx_gcc32 := g++ -m32
cxx_gcc64 := g++ -m64
cxx_clang32 := clang++ -m32
cxx_clang64 := clang++ -m64

all: $(foreach b,$(BUILDS),$(foreach p,$(PROGS),$(OUT)/$(b)/$(p)))

define build_rules
$(OUT)/$(1)/%.o: $(SRC)/%.c $(wildcard $(SRC)/*.h) | $(OUT)/$(1)
	$$(cc_$(1)) $(CFLAGS_ALL) -c $$< -o $$@
$(OUT)/$(1)/pfa_opl.o: $(SRC)/pfa_opl.cpp $(SRC)/pfa_opl.h | $(OUT)/$(1)
	$$(cxx_$(1)) $(CXXFLAGS_ALL) -c $$< -o $$@
$(OUT)/$(1)/%.o: $(YM)/%.cpp $(wildcard $(YM)/*.h) | $(OUT)/$(1)
	$$(cxx_$(1)) $(YMFLAGS) -c $$< -o $$@
$(OUT)/$(1)/t_%.o: $(T)/t_%.c $(wildcard $(SRC)/*.h) | $(OUT)/$(1)
	$$(cc_$(1)) $(CFLAGS_ALL) -c $$< -o $$@
$(OUT)/$(1)/t_%: $(OUT)/$(1)/t_%.o $(addprefix $(OUT)/$(1)/,$(ENGINE_C:.c=.o) pfa_opl.o $(YMFM_CPP:.cpp=.o))
	$$(cxx_$(1)) $$^ -o $$@ -lm
$(OUT)/$(1):
	mkdir -p $$@
endef
$(foreach b,$(BUILDS),$(eval $(call build_rules,$(b))))

run: all
	$(PYTHON) $(T)/run.py $(OUT) $(if $(UPDATE),--update)

.PHONY: all run
.SECONDARY:
