/* The switches of the fixes of original defects (phase 6: docs/REFACTOR.md 6.7, docs/fixes.md; tools/fixes.py).
   One switch per entry of the register docs/refactor/original-bugs.md (its column `fix`), FIX_<id>, 0 here: the
   default build is the original's behaviour.  A source file with a fix includes this header and keeps the original
   text in the #else branch of `#if FIX_<id>`.  A FIX build (`make FIX=B144,...`, `FIX=all`) turns switches on in the
   copy of this header that it gives the compiler; nothing defines them on a command line (`make fix-check`). */
#ifndef FIXES_H
#define FIXES_H
/* B099 pf_mem_free (both programs; CODE.1's twin is B015): the null test on the pointer, not on the header address */
#ifndef FIX_B099
#define FIX_B099 0
#endif

#endif
