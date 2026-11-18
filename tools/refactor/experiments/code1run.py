#!/usr/bin/env python3
"""Experiment 32 (docs/REFACTOR.md, 5.6): the whole unmodified CODE.1 headless, started by tests/launch/launch.asm,
with keys typed by DOSBox-X's AUTOTYPE.

usage: tools/refactor/experiments/code1run.py RUNDIR GAME.ISO "AUTOTYPE ARGUMENTS" [TIMEOUT]
  RUNDIR    a scratch copy of the installed game directory OUTSIDE the repository (never copy game files into it),
            with build/CODE.1 copied over CODE.1.  Prepared by hand once: in SOUND.CFG the word at offset 8 set to
            0x71 ("no device") and the word at offset 20 to 0; in INFO.DAT the CD path changed from D: to E:
            (the run mounts RUNDIR as D: and the CD image as E:); CHARS absent
  GAME.ISO  the CD image (RES9.. are read from it)
Prints the launcher's output ("exit=XX", the program's exit code in hex) and whether CHARS was written."""
import sys, os, time, shutil
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, os.path.join(ROOT, 'tools')); import dos, build
cfg = build.config(); w, iso, keys = sys.argv[1], os.path.abspath(sys.argv[2]), sys.argv[3]; to = int(sys.argv[4]) if len(sys.argv) > 4 else 40
shutil.copy(os.path.join(ROOT, 'tests', 'launch', 'launch.asm'), os.path.join(w, 'LAUNCH1.ASM'))
for f in ('OUT.TXT', 'CHARS'):
    if os.path.exists(os.path.join(w, f)): os.remove(os.path.join(w, f))
cmds = ['set PATH=Z:\\;Z:\\SYSTEM;Z:\\BIN;Z:\\DOS;C:\\BIN', 'imgmount e "%s" -t iso > IM.LOG' % iso,
        'wasm LAUNCH1.ASM > LA.LOG', 'wlink format dos com name LAUNCH1 file LAUNCH1 > LL.LOG']
if keys: cmds.append('AUTOTYPE ' + keys)
cmds.append('LAUNCH1.COM CODE.1 > OUT.TXT')
t = time.time(); dos.run(cfg['WATCOM10A'], w, cmds, name='C1', timeout=to); print('%.1f s' % (time.time() - t))
p = os.path.join(w, 'OUT.TXT'); print(open(p, errors='replace').read().strip() if os.path.exists(p) else '(no output)')
print('CHARS: %s' % ('%d bytes' % os.path.getsize(os.path.join(w, 'CHARS')) if os.path.exists(os.path.join(w, 'CHARS')) else 'not written'))
