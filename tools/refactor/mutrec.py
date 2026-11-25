#!/usr/bin/env python3
"""The mutation records of `make mutate-branches` (docs/refactor/phase4-rules.md section 2, step 4), committed with
the tests (lane 4.V5): one small JSON file per test, program and function key under tests/mutation/,

    tests/mutation/<test>/<CODE1|CODE2>/<key>.json      (<key>: the F= argument or the name it resolved to;
                                                          ':' written '@' in the file name, the key itself inside)

so that a lane's records travel with its branch and two lanes' records merge without conflict (a conflict means two
runs of the same test and function: keep the one whose `files` is the test's current key, or run again).  Sorted keys,
one field per line.  Fields: test, program, function (the key), config, object, files (testrun.files_key without the
review blocks), killed, total, sites, time (seconds; when it was run) and base (the commit HEAD named when it was run).

"Made after commit C" (rule 2a: the run is of the code an earlier lane left; the transition entries: of the changed
code) is decided by `base`: C is an ancestor of, or the same as, base.  A record without base (imported from a
worktree's build/test/mutate-branches.json of before lane 4.V5) is decided by its time against C's commit time, as
before.

usage: tools/refactor/mutrec.py import [FILE]     merge a build/test/mutate-branches.json (default: this worktree's)
                                                   into tests/mutation/ (a record already there with a newer time wins)
       tools/refactor/mutrec.py list [TEST ...]    one line per record"""
import json, os, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
STORE = os.path.join(ROOT, 'tests', 'mutation')
LEGACY = os.path.join(ROOT, 'build', 'test', 'mutate-branches.json')

def _fname(key): return key.replace(':', '@') + '.json'

def path(test, prog, key):
    """the record file of test, program (CODE1 / CODE2) and function key"""
    return os.path.join(STORE, test, prog, _fname(key))

def head():
    r = subprocess.run(['git', 'rev-parse', 'HEAD'], cwd=ROOT, capture_output=True, text=True)
    return r.stdout.strip() if r.returncode == 0 else None

def write(test, prog, key, rec):
    """one record (a dict as testrun.run_branch_mutation builds it); test, program and key are put into it"""
    p = path(test, prog, key); os.makedirs(os.path.dirname(p), exist_ok=True)
    r = dict(rec, test=test, program=prog, function=key)
    with open(p, 'w') as f: f.write(json.dumps(r, indent=1, sort_keys=True) + '\n')
    return p

def load():
    """every record: {test: {program: {key: record}}} (the form build/test/mutate-branches.json had)"""
    d = {}
    if not os.path.isdir(STORE): return d
    for tn in sorted(os.listdir(STORE)):
        td = os.path.join(STORE, tn)
        if not os.path.isdir(td): continue
        for P in sorted(os.listdir(td)):
            pd = os.path.join(td, P)
            if not os.path.isdir(pd): continue
            for f in sorted(os.listdir(pd)):
                if not f.endswith('.json'): continue
                try: r = json.load(open(os.path.join(pd, f)))
                except ValueError: continue
                d.setdefault(r.get('test', tn), {}).setdefault(r.get('program', P), {})[r.get('function', f[:-5].replace('@', ':'))] = r
    return d

def is_ancestor(a, b):
    return subprocess.run(['git', 'merge-base', '--is-ancestor', a, b], cwd=ROOT, capture_output=True).returncode == 0

def known(c):
    return subprocess.run(['git', 'cat-file', '-e', c + '^{commit}'], cwd=ROOT, capture_output=True).returncode == 0

def made_after(rec, commit, commit_time):
    """True if the run of rec was made on a tree that holds commit (rule 2a's "after the earlier lane's change"):
    by its base commit when it has one this repository knows, else by its time (records of before lane 4.V5)"""
    b = rec.get('base')
    if b and known(b): return is_ancestor(commit, b)
    return rec.get('time', 0) >= commit_time(commit)

def when(rec):
    import time
    s = time.strftime('%Y-%m-%d %H:%M', time.localtime(rec.get('time', 0)))
    return s + (' on %s' % rec['base'][:10] if rec.get('base') else '')

def import_json(p):
    d = json.load(open(p)); n = new = 0
    for tn, v in sorted(d.items()):
        for P, fs in sorted(v.items()):
            for key, rec in sorted(fs.items()):
                n += 1; q = path(tn, P, key)
                if os.path.exists(q):
                    try: old = json.load(open(q))
                    except ValueError: old = {}
                    if old.get('time', 0) >= rec.get('time', 0): continue
                write(tn, P, key, rec); new += 1
    print('mutrec: %d record(s) in %s, %d written to %s' % (n, os.path.relpath(p, ROOT), new, os.path.relpath(STORE, ROOT)))

def main():
    a = sys.argv[1:]
    if a[:1] == ['import']: import_json(a[1] if len(a) > 1 else LEGACY); return 0
    if a[:1] == ['list']:
        for tn, v in sorted(load().items()):
            if a[1:] and tn not in a[1:]: continue
            for P, fs in sorted(v.items()):
                for key, r in sorted(fs.items()):
                    print('%-8s %s %-34s %3d of %-3d %-18s %s' % (tn, P, key, r.get('killed', 0), r.get('total', 0), r.get('config'), when(r)))
        return 0
    print(__doc__); return 2

if __name__ == '__main__': sys.exit(main())
