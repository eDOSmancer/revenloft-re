#!/usr/bin/env python3
"""Layer matrix: how the modules, taken with the layer of docs/refactor/modules.csv, call each other today.

usage: tools/refactor/layers.py [--edges]     (reads docs/refactor/{modules,calls,globals}.csv)
Prints per program the number of call edges (caller function -> callee function) from layer to layer, the edges that
go UP (a lower layer calling a higher one: platform/thirdparty < resource < engine < game/app), the modules ordered by
"instability" (calls out / (calls in + calls out)), and the data objects shared across layers."""
import csv, os, sys, collections
D = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), 'docs', 'refactor')
RANK = {'platform': 0, 'thirdparty': 0, 'resource': 1, 'engine': 2, 'game': 3, 'app': 3}; ORDER = ['platform', 'thirdparty', 'resource', 'engine', 'game', 'app']
mods = {(r['prog'], r['module']): r for r in csv.DictReader(open(os.path.join(D, 'modules.csv')))}
calls = list(csv.DictReader(open(os.path.join(D, 'calls.csv')))); globs = list(csv.DictReader(open(os.path.join(D, 'globals.csv'))))
for prog in ('CODE1', 'CODE2'):
    M = collections.Counter(); up = collections.Counter(); upf = collections.defaultdict(set); out = collections.Counter(); inn = collections.Counter()
    for c in calls:
        if c['prog'] != prog or c['callee_module'] == '?' or c['caller_module'] == c['callee_module']: continue
        a = mods[(prog, c['caller_module'])]['layer']; b = mods[(prog, c['callee_module'])]['layer']; M[(a, b)] += 1
        out[c['caller_module']] += 1; inn[c['callee_module']] += 1
        if RANK[a] < RANK[b]: up[(c['caller_module'], c['callee_module'])] += 1; upf[(c['caller_module'], c['callee_module'])].add('%s->%s' % (c['caller'], c['callee']))
    print('%s: cross-module call edges, caller layer (rows) -> callee layer (columns)' % prog)
    print('  %-11s' % '' + ''.join('%11s' % l for l in ORDER))
    for a in ORDER:
        if any(M[(a, b)] for b in ORDER): print('  %-11s' % a + ''.join('%11d' % M[(a, b)] for b in ORDER))
    tot = sum(M.values()); nu = sum(up.values())
    print('  upward edges: %d of %d (%.1f%%)' % (nu, tot, 100.0 * nu / tot))
    for (a, b), n in sorted(up.items(), key=lambda kv: -kv[1]):
        print('    %s (%s) -> %s (%s): %d%s' % (a, mods[(prog, a)]['layer'], b, mods[(prog, b)]['layer'], n, '  ' + ' '.join(sorted(upf[(a, b)])) if '--edges' in sys.argv else ''))
    G = collections.Counter(); cross = 0; n = 0
    for g in globs:
        if g['prog'] != prog: continue
        ls = {mods[(prog, u.split(':')[0])]['layer'] for u in g['users'].split()} | {mods.get((prog, g['owner']), {'layer': 'thirdparty'})['layer']}
        n += 1; ls = {('game' if l == 'app' else l) for l in ls}
        if len(ls) > 1: cross += 1; G[' + '.join(sorted(ls, key=lambda l: RANK[l]))] += 1
    print('  data objects: %d referenced, %d touched by more than one layer: %s' % (n, cross, ', '.join('%s %d' % kv for kv in G.most_common())))
    low = [g for g in globs if g['prog'] == prog and mods.get((prog, g['owner']), {}).get('layer') in ('game', 'app') and any(mods[(prog, u.split(':')[0])]['layer'] in ('platform', 'resource', 'engine', 'thirdparty') for u in g['users'].split())]
    print('  objects defined by game modules and used by lower layers: %d' % len(low))
    for g in sorted(low, key=lambda g: -int(g['nfunctions']))[:14]:
        print('    %s (%s, %s bytes): %s' % (g['object'], g['owner'], g['size'], ' '.join(u for u in g['users'].split() if mods[(prog, u.split(':')[0])]['layer'] not in ('game', 'app'))))
