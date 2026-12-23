#!/usr/bin/env python3
"""tools/ci/readme.py RUNNING.md [FIX.TXT] - the README.txt of a release archive (lane 6.B, tools/ci/package.sh): the part
"Drop-in" of docs/RUNNING.md as plain text, with the options table; with the build's FIX.TXT (the switches it was built
with: the release set, docs/fixes.md) a section naming them, one line each, and the faithful build (none on)."""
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
# the switches of the release set, one line each (docs/fixes.md has the full notes)
SWITCHES = {
    'B1122': 'the dice no longer depend on what is drawn or on the clock (drawing has a random generator of its own)',
    'B1124': 'the world steps on a fixed clock at the original rate (9.1 steps a second) whatever the frame rate',
    'B1125': 'a redraw asked by the game\'s rules (spells, scenes) does not advance the world',
    'B1130': 'the 3D view is drawn at the display\'s rate, the camera interpolated between two world steps '
             '(RAVENLOFT_PRESENT=0 in the environment turns it off)',
    'B1131': 'the whole game can be played with a game pad (below); keyboard and mouse work as before',
}
# the game pad in short (docs/RUNNING.md "Controls" has the full tables and the settings)
PAD = ['Game pad (Xbox button names; every button can be changed in RAVENLOFT.INI, e.g. the line "pad-attack y"):', '',
       '  left stick   walk and sidestep              right stick  turn',
       '  X            attack                         A            interact (hold on an item: who takes it)',
       '  Y            use an item (hold: wheel)      B            cast again (hold: the Spells list)',
       '  D-pad        the wheels of member 1-4       LB / RB      in a wheel: page, next wheel',
       '  In a wheel the left stick points at an entry (hold Y or B with the right thumb, point with the left);',
       '  in the Spells list it steps down / up the spells\' names, and letting B go casts the highlighted one.',
       '  Back         the inventory                  Start        the menu bar',
       '  LT           the automap                    RT (held)    the time of day',
       '  On the game\'s screens: stick or D-pad move a frame, A clicks, B goes back, Start closes or skips.',
       '  Inventory: A lift / place, X quick equip, Y favourite, LT drop, RT throw, LB / RB the next member.']
if len(sys.argv) > 2:
    ids = [x for x in open(sys.argv[2]).read().strip().split(',') if x]
    out += ['', 'Fixes and enhancements switched on in this build (FIX.TXT; docs/fixes.md of the source repository):', '']
    out += ['  %-6s %s' % (x, SWITCHES.get(x, 'see docs/fixes.md')) for x in ids] or ['  none']
    if 'B1131' in ids: out += [''] + PAD
    out += ['', 'Release v0.1.1 is the build with none of them: the game exactly as the DOS original plays it.']
print('\n'.join(out))
