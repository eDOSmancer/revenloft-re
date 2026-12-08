#!/usr/bin/env python3
"""tools/ci/readme.py RUNNING.md - the README.txt of a release archive (lane 6.B, tools/ci/package.sh): the part "Drop-in"
of docs/RUNNING.md as plain text, with the options table."""
import re, sys
text = open(sys.argv[1], encoding='utf-8').read()
part = re.search(r'^## Drop-in.*?(?=^## (?!#))', text, re.S | re.M)
opts = re.search(r'^Options:\n\n(\|.*?)(?=\n\n)', text, re.S | re.M)
out = ['Ravenloft: Strahd\'s Possession - the SDL3 program (the DOS game\'s own code, rebuilt from source)', '']
out.append(re.sub(r'`', '', part.group(0)).rstrip() if part else '(see docs/RUNNING.md of the source repository)')
if opts:
    out += ['', 'Options:', '']
    for l in opts.group(1).splitlines():
        c = [x.strip().replace('\\|', '|') for x in re.split(r'(?<!\\)\|', l.strip().strip('|'))]
        if len(c) >= 2 and c[0] and not set(c[0]) <= set('-') and c[0] != 'option': out.append('  %-26s %s' % (c[0].replace('`', ''), re.sub(r'`', '', c[1])))
print('\n'.join(out))
