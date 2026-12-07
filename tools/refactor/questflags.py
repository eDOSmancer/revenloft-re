#!/usr/bin/env python3
"""B1105 (docs/refactor/original-bugs.md; lane 5.L): which quest flag numbers do the dialogue scripts use?

usage: tools/refactor/questflags.py [--max N]     (reads INIT from GAMEDIR and RES9 from the CD image, build.cfg; nothing
                                                  of the game data is written anywhere)

quest_flag_set / _clear / _toggle / _test index g_quest_flags[flag / 32] (256 flags) without a bound.  Every caller in
the code passes a constant below 256 except the dialogue interpreter (src/game/script/dialogue.c script_step /
script_dialogue_op: OP_IF_FLAG, OP_SET_FLAG, OP_CLEAR_FLAG, OP_TOGGLE_FLAG, OP_IF_NOT_FLAG take the next script word).
This decodes every dialogue script - resource group 9 (RES9), entries from INIT's base ids 15 (res_base_dialogue) + 17
(g_dialogue_script_base) on, each a word count and that many words (res_script_load) - by following the control flow
from position 0 and from every position the script names (jumps, calls, answer targets, timer scripts, the targets of
the conditional jumps), with the operand counts of script_step / script_dialogue_op / dialogue_say_line /
dialogue_add_answer.  An opcode the interpreter does not know is reported (the decoding would then be incomplete).
Prints the flag numbers found and exits 1 when one is N (default 256) or more, or when a script could not be decoded."""
import os, sys, struct, subprocess, tempfile
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

# operands per opcode (include/story.h): a number of words, or how the operation reads them
OPS = {0: 'count', 1: 'targets', 2: 'say', 3: 'target2', 4: 2, 5: 1, 6: 1, 7: 'end', 8: 'ifitem', 9: 'ifflag', 10: 'flag',
       11: 'flag', 12: 'flag', 13: 'ifflag', 14: 'menu', 15: 'timer', 16: 3, 17: 0, 18: 'call', 19: 'answer', 20: 1, 21: 0,
       22: 1, 23: 1, 24: 'jump', 25: 1, 26: 'answer', 27: 'end', 28: 1, 29: 1, 30: 1, 31: 1, 32: 1, 33: 'iflocal',
       34: 'iflocal', 35: 4, 36: 'end', 37: 3, 38: 3, 39: 1, 40: 1, 41: 1}

def decode(w):
    """(flag numbers {flag: [positions]}, [undecoded (position, opcode)]) of one script w (a tuple of words)"""
    flags, bad, seen, todo = {}, [], set(), [0]
    while todo:
        pc = todo.pop()
        while 0 <= pc < len(w) and pc not in seen:
            seen.add(pc); op = w[pc]; at = pc; pc += 1; a = OPS.get(op)
            if a is None: bad.append((at, op)); break
            if a in ('count', 'targets'):                  # a count, then that many text ids / script positions
                c = w[pc] if pc < len(w) else 0
                if a == 'targets': todo.extend(w[pc + 1:pc + 1 + c])
                pc += 1 + c
            elif a == 'say':                               # voice, then (condition, text) pairs up to condition 0x21
                pc += 1
                while pc < len(w) and w[pc] != 0x21: pc += 2
                pc += 2
            elif a == 'end': break
            elif a == 'menu': continue                     # resumes at an answer target (named where it is set)
            elif a == 'target2': todo.append(w[pc]); pc += 2
            elif a == 'ifitem':
                if pc < len(w) and w[pc] == 0xffff: pc += 1
                todo.append(w[pc + 1] if pc + 1 < len(w) else -1); pc += 2
            elif a in ('flag', 'ifflag'):
                if pc < len(w): flags.setdefault(w[pc], []).append(at)
                if a == 'ifflag': todo.append(w[pc + 1] if pc + 1 < len(w) else -1); pc += 2
                else: pc += 1
            elif a == 'iflocal': todo.append(w[pc + 1] if pc + 1 < len(w) else -1); pc += 2
            elif a == 'timer': todo.append(w[pc + 1] if pc + 1 < len(w) else -1); pc += 3
            elif a == 'call': todo.append(w[pc]); pc += 1
            elif a == 'jump': pc = w[pc]
            elif a == 'answer': todo.append(w[pc + 1] if pc + 1 < len(w) else -1); pc += 2
            else: pc += a
    return flags, bad

def main(argv):
    import testrun as T
    limit = int(argv[argv.index('--max') + 1]) if '--max' in argv else 256
    cfg = T.config()
    if not cfg.get('GAMEDIR') or not cfg.get('GAMEISO'): print('questflags: needs GAMEDIR and GAMEISO'); return 2
    init = open(os.path.join(cfg['GAMEDIR'], 'INIT'), 'rb').read()
    res9 = subprocess.run(['bsdtar', '-xOf', cfg['GAMEISO'], 'RLOFT/RES9'], capture_output=True).stdout
    first = struct.unpack_from('<H', init, 15 * 2)[0] + struct.unpack_from('<H', init, 17 * 2)[0]
    n = struct.unpack_from('<I', res9, 0)[0]
    allf, allbad = {}, []
    for e in range(first, n):
        off = struct.unpack_from('<I', res9, 4 + 4 * e)[0]; cnt = struct.unpack_from('<H', res9, off)[0]
        flags, bad = decode(struct.unpack_from('<%dH' % cnt, res9, off + 2))
        for f in flags: allf.setdefault(f, []).append(e - first)
        allbad += [(e - first, p, op) for p, op in bad]
    over = sorted(f for f in allf if f >= limit)
    print('dialogue scripts: %d (RES9 entries %d..%d); quest flag numbers used: %d, %d..%d; %d of them >= %d%s; undecoded opcodes: %d%s'
          % (n - first, first, n - 1, len(allf), min(allf), max(allf), len(over), limit, (' (%s)' % ' '.join(map(str, over))) if over else '',
             len(allbad), (' (%s)' % ' '.join('%d@%d:%d' % x for x in allbad[:8])) if allbad else ''))
    return 1 if over or allbad else 0

if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
