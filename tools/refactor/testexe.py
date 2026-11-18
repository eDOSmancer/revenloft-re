#!/usr/bin/env python3
"""Build and run ONE ad-hoc test executable (for writing a new test before it goes into tests/manifest.txt).

usage: tools/refactor/testexe.py PROG TEST.c [ITEM ...] [--stubs] [--twin] [--init=SYM,..] [--args=TEXT] [--pre=TEXT]
                                 [--timeout=S]
  PROG   CODE.1 or CODE.2;  TEST.c  the driver (a path; it is copied as tests/ would be);  ITEM  as `link=` of the
  manifest: module names, *.c fakes, *.asm fixtures (paths);  --twin  translate CODE.2 names for CODE.1
The test is built, bound and run exactly as `make test` does (tools/refactor/testrun.py); its output is printed."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import testrun

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]; opt = [a[2:] for a in sys.argv[1:] if a.startswith('--')]
    prog, src, items = args[0], os.path.abspath(args[1]), [os.path.abspath(a) if a.endswith(('.c', '.asm')) else a for a in args[2:]]
    line = 'adhoc %s %s %s' % ('1,2' if 'twin' in opt else prog[-1], src, ' '.join(
        (['link=' + ','.join(items)] if items else []) + [o.replace(' ', '_') for o in opt if o != 'twin']))
    t = testrun.Test(line, 0)
    if 'twin' in opt: t.progs = [prog]
    res = testrun.run_unit([t], prog, testrun.config(), True)['adhoc']
    print((res[0] or '(no output)').rstrip())
    for p in res[1]: print(p)
    return 0 if res[0] and res[0].rstrip().endswith('PASSED') and not res[1] else 1

if __name__ == '__main__': sys.exit(main())
