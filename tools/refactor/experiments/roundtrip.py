#!/usr/bin/env python3
"""Round trip of a rename: TREE (renamed with `xform.py TREE rename free`) is translated back with the inverse name
table and compared with the text of REFERENCE.  Identical text = identical compiler input = identical objects.
usage: roundtrip.py RENAMED_TREE REFERENCE_TREE"""
import sys, re, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import xform
X, R = sys.argv[1:3]; inv = {}
for p in xform.files(R, ('.c', '.h', '.asm')):
    for m in re.finditer(r'(?<![A-Za-z0-9])_?(FUN|DAT)_([0-9a-f]{8})\b', open(p, errors='surrogateescape').read()):
        inv[xform.newname(m.group(1), m.group(2), 'free')] = m.group(1) + '_' + m.group(2)
rx = re.compile(r'(?<![A-Za-z0-9])(_?)(' + '|'.join(sorted(inv, key=len, reverse=True)) + r')\b'); same = n = 0
for p in xform.files(X, ('.c', '.h', '.asm')):
    t = rx.sub(lambda m: m.group(1) + inv[m.group(2)], open(p, errors='surrogateescape').read()); n += 1
    same += t == open(os.path.join(R, os.path.relpath(p, X)), errors='surrogateescape').read()
print('round trip: %d of %d files identical to the reference text, %d names' % (same, n, len(inv)))
