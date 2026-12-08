# Fixes of original defects (phase 6)

The fixes of entries of the defect register (docs/refactor/original-bugs.md), each behind its own switch `FIX_<id>` of
include/fixes.h, off by default (docs/REFACTOR.md 6.7, "Status: 6.A"; the mechanism: tools/fixes.py).  The default
build is the original's behaviour; `make FIX=<id>,...` (or `FIX=all`) builds with the named fixes on - DOS (Watcom,
`OW2=1`), the host build (`HOST=1`) and the SDL program (`SDL=1`) - and `make test FIX=...` / `make test HOST=1 FIX=...`
/ `make sdl-test FIX=...` test it.  Per switch: what the original does, the evidence, what the fix does, and which tests
change: its own test (tests/fixes.txt, expected values written by hand in tests/expected-fix/) and the tests of the
manifest that pin the original behaviour and therefore differ with the switch on (tests/fix-expect.txt).

None of these fixes changes the layout of a save or level file, the frame rate or the game's rules beyond the defect
itself; which of them a release turns on is the owner's decision.

## B099 pf_mem_free(0) - FIX_B099

- Original: `pf_mem_free` (src/platform/common/heap.c, both programs; CODE.1's twin is B015) tests the header address
  `ptr - 10` for null, so `pf_mem_free(0)` misses its own "Attempt to free NULL pointer" warning and reads the magic word
  at address 0xfffffffc (a page fault under DOS/4GW, undefined behaviour natively).  Evidence: the code (register
  `certain`); t_mem1 notes it.
- Fix: the null test is made on the pointer.  Nothing else changes.
- Tests: fx_b099 (both programs: the warning, no fatal error, a normal block freed without a warning).  No test
  of the manifest pins the original (t_mem1 calls ptr == 10, which both versions treat alike).

