/* PART of the test chgen1 (tests/unit/t_chgen1.c calls part_chgn; the manifest links the parts as test-side files).
   Class 1 / 2 unit test, CODE.1 (Watcom 9.5b): the small functions of the character generator m10010, from the
   unmodified object build/CODE1/cc/M10010.OBJ with generated stubs (docs/REFACTOR.md, 5.5).
     chargen_hit_test  hit test of the screen cards (state g_chargen_step, the card table g_card_pos is the module's own
                   initialised data): probe points on and around every rectangle edge, for every state 0..7
     chargen_swap_bytes  swap two bytes
     chargen_order_classes  canonical order of the classes of the current character: every defined class triple
     chargen_allowed_classes  race / class permission rows, modes 0, 1, 2 (tables g_race_class_allowed, g_race_class2_allowed)
     chargen_allowed_alignments  which of the six abilities a class set leaves open: all 343 triples of {-1..5}
     chargen_bounce_step  step of a palette / fade counter pair (wraps at 0x18 and -4)
     chargen_init_text_map  identity table of 256 bytes
   State fixture: g_chargen_slot (current slot) and the record g_chargen_party; the module's whole uninitialised data is
   filled with a marker first and "nothing else changed" is checked with t_crc_except.
   Note chargen_order_classes: for class pairs outside its table (e.g. 0,1) the local k is never assigned and the result
   depends on stack garbage; those inputs are not probed (the game cannot produce them). */
/* branch-review: chargen_order_classes CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen1.txt
 *   if#1    cls[1] == -1 (one class): taken order.0,-1,-1; not taken order.0,5,-1
 *   if#2    else cls[2] == -1 (a pair): taken order.0,5,-1; not taken (three classes) order.0,3,4
 *   if#3    cls[0] fighter: taken order.0,5,-1 order.0,3,-1 order.0,4,-1; not taken order.5,0,-1
 *   if#4    cls[1] thief: taken order.0,5,-1; not taken order.0,3,-1
 *   if#5    cls[1] cleric: taken order.0,3,-1; not taken order.0,5,-1
 *   if#6    cls[1] mage: taken order.0,4,-1; not taken order.0,3,-1
 *   if#7    cls[0] thief: taken order.5,0,-1 order.5,3,-1 order.5,4,-1; not taken order.0,5,-1
 *   if#8    cls[1] fighter: taken order.5,0,-1; not taken order.5,3,-1
 *   if#9    cls[1] cleric: taken order.5,3,-1; not taken order.5,0,-1
 *   if#10   cls[1] mage: taken order.5,4,-1; not taken order.5,0,-1
 *   if#11   cls[0] ranger (any partner): taken order.2,0,-1 order.2,3,-1; not taken order.0,5,-1
 *   if#12   cls[0] cleric: taken order.3,0,-1 order.3,5,-1 order.3,4,-1 order.3,2,-1; not taken order.4,0,-1
 *   if#13   cls[1] fighter: taken order.3,0,-1; not taken order.3,5,-1
 *   if#14   cls[1] thief: taken order.3,5,-1; not taken order.3,4,-1
 *   if#15   cls[1] mage: taken order.3,4,-1; not taken order.3,2,-1
 *   if#16   cls[1] ranger: taken order.3,2,-1; not taken order.3,0,-1
 *   if#17   cls[0] mage: taken order.4,0,-1 order.4,3,-1 order.4,5,-1; not taken order.0,5,-1
 *   if#18   cls[1] fighter: taken order.4,0,-1; not taken order.4,3,-1
 *   if#19   cls[1] cleric: taken order.4,3,-1; not taken order.4,5,-1
 *   if#20   cls[1] thief: taken order.4,5,-1; not taken order.4,0,-1
 *   if#21   else a thief in cls[0] order.5,0,3 || cls[1] order.0,5,3 || cls[2] order.0,3,5: triple with thief; none order.0,3,4
 *   case#1  COMBO_FIGHTER_THIEF: order.0,5,-1 order.5,0,-1
 *   case#2  COMBO_FIGHTER_CLERIC: order.0,3,-1 order.3,0,-1
 *   case#3  COMBO_FIGHTER_MAGE: order.0,4,-1 order.4,0,-1
 *   if#22   cls[0] != fighter: swapped order.5,0,-1 (-> 0,5); kept order.0,5,-1
 *   case#4  COMBO_CLERIC_THIEF: order.3,5,-1 order.5,3,-1
 *   case#5  COMBO_RANGER_CLERIC: order.2,0,-1 order.3,2,-1
 *   case#6  COMBO_CLERIC_MAGE: order.3,4,-1 order.4,3,-1
 *   if#23   cls[0] != cleric: swapped order.5,3,-1 order.2,0,-1 (-> 0,2: the ranger rule for any partner); kept order.3,5,-1
 *   case#7  COMBO_MAGE_THIEF: order.4,5,-1 order.5,4,-1
 *   if#24   cls[0] != mage: swapped order.5,4,-1; kept order.4,5,-1
 *   case#8  COMBO_TRIPLE_THIEF: order.5,0,3 order.0,3,5 (-> 0,4,5)
 *   case#9  COMBO_TRIPLE: order.0,3,4 (-> 0,4,3); no label (one class: combo = the class 0..5) order.0,-1,-1
 *   unsupported pairs (e.g. fighter + paladin): `combo` unassigned (B011, B220) - not probed, inputs outside the domain
 *   mutate-branches: 23 of 27 killed (CONFIG=reference); survivors: +0x3c jne, +0x45 jne, +0x5a jne, +0x6f jne - the
 *     fighter-first block (if#3 .. if#6): every combo it assigns is a fighter combo, and for a fighter in cls[0] all
 *     three act alike (no swap), the same as a pair for which the later blocks assign the combo; an inverted jump only
 *     moves a fighter pair onto the unassigned path of B220 (not probed), where the reference build's leftover value
 *     selects no label either - equivalent on every supported pair
 *   4.G1: g_chargen_party, g_chargen_slot now members of the CODE.1 state object (include/c1state.h: cg->party,
 *          cg->slot); the code is the same but for the relocations (gate b with the state map), the branches are those
 *          above
 *   mutate-branches: 23 of 27 killed (CONFIG=modular, the code before 4.G1); survivors: +0x35 jne, +0x3b jne, +0x43 jne, +0x4b jne (the sites +0x3c, +0x45,
 *          +0x5a, +0x6f of the block above: the same reasons)
 */
/* branch-review: chargen_allowed_classes CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen1.txt
 *   if#1    slot == 0: taken perm.m0.r0.c0,0; not taken perm.m1.r1.c0,0
 *   loop#1  k < 6 (copy of the race row): exit at the bound perm.m0.r0.c0,0; no early exit
 *   loop#2  k < 6 (any): exit at the bound perm.m0.r1.c0,0; no early exit
 *   if#2    allowed[k]: any set perm.m0.r1.c0,0 (k 0, 2..5); not set perm.m0.r1.c0,0 (k 1, paladin)
 *   if#3    else slot == 1: taken perm.m1.r1.c0,0; not taken perm.m2.r5.c0,4
 *   loop#3  k < 6 (copy of the pair row): exit at the bound perm.m1.r1.c0,0; no early exit
 *   loop#4  k < 6 (any): exit at the bound perm.m1.r1.c0,0 (ret=1) perm.m1.r0.c0,0 (ret=0); no early exit
 *   if#4    allowed[k]: any set perm.m1.r1.c0,0; not set perm.m1.r0.c0,0
 *   if#5    else slot == 2: taken perm.m2.r5.c0,4; not taken: unreached - the callers pass slot 0..2 (chargen_step_class)
 *   if#6    race elf: taken perm.m2.r5.c0,4; not taken perm.m2.r1.c0,4
 *   if#7    cls[0] fighter: taken perm.m2.r5.c0,4 perm.m2.r5.c0,5; not taken perm.m2.r5.c4,0
 *   if#8    cls[1] mage: taken perm.m2.r5.c0,4; not taken perm.m2.r5.c0,5
 *   if#9    cls[1] thief: taken perm.m2.r5.c0,5; not taken perm.m2.r5.c0,3
 *   if#10   cls[0] mage: taken perm.m2.r5.c4,0 perm.m2.r5.c4,5; not taken perm.m2.r5.c0,4
 *   if#11   cls[1] fighter: taken perm.m2.r5.c4,0; not taken perm.m2.r5.c4,5
 *   if#12   cls[1] thief: taken perm.m2.r5.c4,5; not taken perm.m2.r5.c4,0
 *   if#13   cls[0] thief: taken perm.m2.r5.c5,4 perm.m2.r5.c5,0; not taken perm.m2.r5.c3,0
 *   if#14   cls[1] mage: taken perm.m2.r5.c5,4; not taken perm.m2.r5.c5,0
 *   if#15   cls[1] fighter: taken perm.m2.r5.c5,0; not taken perm.m2.r5.c5,4
 *   if#16   else race half-elf: taken perm.m2.r1.c0,4; not taken perm.m2.r0.c0,4
 *   if#17   cls[0] fighter: taken perm.m2.r1.c0,4 perm.m2.r1.c0,5 perm.m2.r1.c0,3; not taken perm.m2.r1.c4,0
 *   if#18   cls[1] mage: taken perm.m2.r1.c0,4 (thief and cleric); not taken perm.m2.r1.c0,5
 *   if#19   cls[1] thief: taken perm.m2.r1.c0,5; not taken perm.m2.r1.c0,4
 *   if#20   cls[1] cleric: taken perm.m2.r1.c0,3; not taken perm.m2.r1.c0,0
 *   if#21   cls[0] mage: taken perm.m2.r1.c4,0 perm.m2.r1.c4,5 perm.m2.r1.c4,3; not taken perm.m2.r1.c0,4
 *   if#22   cls[1] fighter: taken perm.m2.r1.c4,0 (thief and cleric); not taken perm.m2.r1.c4,5
 *   if#23   cls[1] thief: taken perm.m2.r1.c4,5; not taken perm.m2.r1.c4,3
 *   if#24   cls[1] cleric: taken perm.m2.r1.c4,3; not taken perm.m2.r1.c4,5
 *   if#25   cls[0] thief: taken perm.m2.r1.c5,4 perm.m2.r1.c5,0; not taken perm.m2.r1.c3,4
 *   if#26   cls[1] mage: taken perm.m2.r1.c5,4; not taken perm.m2.r1.c5,0
 *   if#27   cls[1] fighter: taken perm.m2.r1.c5,0 (mage and cleric); not taken perm.m2.r1.c5,4
 *   if#28   cls[0] cleric: taken perm.m2.r1.c3,4 perm.m2.r1.c3,0; not taken perm.m2.r1.c2,0
 *   if#29   cls[1] mage: taken perm.m2.r1.c3,4; not taken perm.m2.r1.c3,0
 *   if#30   cls[1] fighter: taken perm.m2.r1.c3,0; not taken perm.m2.r1.c3,5
 *   loop#5  k < 6 (any): exit at the bound perm.m2.r5.c0,4; no early exit
 *   if#31   allowed[k]: any set perm.m2.r5.c0,4; not set perm.m2.r5.c3,0 (ret=0)
 *   mutate-branches: 34 of 35 killed (CONFIG=reference); survivors: +0x56 jl (the back jump of loop#2, slot 0: every
 *     race row of g_race_class_allowed allows the fighter, element 0, so `any` is 1 after the first pass - an
 *     equivalent mutant on the table data; perm.m0.r0.c0,0 .. perm.m0.r5.c0,0 all have f[0] = 1)
 *   4.G1: g_chargen_party, g_chargen_slot now members of the CODE.1 state object (include/c1state.h: cg->party,
 *          cg->slot); the code is the same but for the relocations (gate b with the state map), the branches are those
 *          above
 *   mutate-branches: 34 of 35 killed (CONFIG=modular, the code before 4.G1); survivors: +0x59 jl (the site +0x56 of the block above: the same reason)
 */
/* branch-review: chargen_allowed_alignments CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen1.txt (all 343 class triples)
 *   loop#1  k < 6: exit at the bound in every case open.0,-1,-1; no early exit
 *   if#1    cls[0] paladin: lawful good only open.1,-1,-1; not taken open.0,-1,-1
 *   if#2    a thief in cls[0] open.5,-1,-1 || cls[1] open.0,5,-1 || cls[2] open.0,-1,5: lawful good removed; none open.0,-1,-1
 *   if#3    a ranger in cls[0] open.2,-1,-1 || cls[1] open.0,2,-1: neutrals removed; none open.0,-1,-1 open.0,0,2 (cls[2] is
 *           not looked at)
 *   mutate-branches: 7 of 7 killed (CONFIG=reference)
 *   4.G1: g_chargen_party, g_chargen_slot now members of the CODE.1 state object (include/c1state.h: cg->party,
 *          cg->slot); the code is the same but for the relocations (gate b with the state map), the branches are those
 *          above
 *   mutate-branches: 7 of 7 killed (CONFIG=modular, the code before 4.G1)
 */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
extern int chargen_hit_test(int x, int y);
extern void chargen_swap_bytes(char *a, char *b);
extern void chargen_order_classes(void);
extern int chargen_allowed_classes(int *f, int mode);
extern void chargen_allowed_alignments(int *f);
extern void chargen_bounce_step(int *a, int *b);
extern void chargen_init_text_map(void);
extern volatile int g_chargen_step;           /* screen state */
extern int g_chargen_slot;                    /* current character slot */
struct XY { int x, y; };
extern struct XY g_card_pos[];            /* 15 card positions */
extern struct party_member g_chargen_party[4];
extern char g_text_colour_map[8];                /* chargen_init_text_map writes 256 bytes from here */

static int xs[200], ys[200], nx, ny;
static void add(int *a, int *n, int v) { int i; for (i = 0; i < *n; i++) if (a[i] == v) return; a[(*n)++] = v; }

int part_chgn(void)
{
    int st, i, j, k, c0, c1, c2, r, mode, f[8], ret, changed = 0, a, b, ra, rb; unsigned long crc, before, after; unsigned char *lo, *hi;
    t_span ex[2]; struct party_member *p; char u, v;
    t_check("region m10010.bss known", t_region("m10010.bss", &lo, &hi), 1);

    /* chargen_hit_test ---------------------------------------------------------------- */
    for (i = 0; i < 15; i++) {
        for (j = -1; j <= 1; j++) { add(xs, &nx, g_card_pos[i].x + j); add(xs, &nx, g_card_pos[i].x + 0x7a + j);
                                    add(ys, &ny, g_card_pos[i].y + j); add(ys, &ny, g_card_pos[i].y + 0x30 + j); }
    }
    { static const int ex_[] = { 0x113, 0x114, 0x18d, 0x18e, 0, 0x7fff }, ey_[] = { 0x10b, 0x10c, 0x13b, 0x13c, 0, 0x7fff };
      for (i = 0; i < 6; i++) { add(xs, &nx, ex_[i]); add(ys, &ny, ey_[i]); add(xs, &nx, -1); add(ys, &ny, -1); } }
    t_line("hit.points x=%d y=%d", nx, ny);
    for (i = 0; i < 15; i++) t_line("hit.card%d x=%d y=%d", i, g_card_pos[i].x, g_card_pos[i].y);
    for (st = 0; st < 8; st++) {
        int hist[300]; int ncase = 0; memset(hist, 0, sizeof hist); crc = 0;
        g_chargen_step = st;
        for (i = 0; i < nx; i++) for (j = 0; j < ny; j++) {
            r = chargen_hit_test(xs[i], ys[j]); crc = t_crc_long(crc, r); ncase++;
            hist[r < 0 ? 299 : (r & 0xff)]++;
        }
        printf("hit.state%d cases=%d crc=%08lx none=%d", st, ncase, crc, hist[299]);
        for (k = 0; k < 256; k++) if (hist[k]) printf(" r%d=%d", k, hist[k]);
        t_line("");
        /* centre and corner of every card of this state's range: the result as plain lines */
        for (k = 0; k < 15; k++) {
            int cx = g_card_pos[k].x, cy = g_card_pos[k].y;
            t_line("hit.s%d.k%d tl=%d br=%d out=%d mid=%d", st, k, chargen_hit_test(cx, cy), chargen_hit_test(cx + 0x79, cy + 0x2f),
                   chargen_hit_test(cx + 0x7a, cy + 0x30), chargen_hit_test(cx + 0x3c, cy + 0x18));
        }
    }

    /* chargen_swap_bytes ---------------------------------------------------------------- */
    u = 1; v = 2; chargen_swap_bytes(&u, &v); t_line("swap.12 u=%d v=%d", u, v);
    u = 250; v = 5; chargen_swap_bytes(&u, &v); t_line("swap.250,5 u=%d v=%d", u, v);
    u = 7; v = 7; chargen_swap_bytes(&u, &v); t_line("swap.same u=%d v=%d", u, v);

    /* chargen_order_classes ---------------------------------------------------------------- */
    for (c0 = -1; c0 <= 5; c0++) for (c1 = -1; c1 <= 5; c1++) for (c2 = -1; c2 <= 5; c2++) {
        int defined;
        if (c0 < 0) continue;                                   /* a class set always has a first class */
        if (c1 == -1) defined = 1;                              /* single class (c2 is then -1 in the game; try the others too) */
        else if (c2 != -1) defined = 1;                         /* three classes */
        else defined = c0 == 2 || (c0 == 0 && (c1 == 5 || c1 == 3 || c1 == 4)) || (c0 == 5 && (c1 == 0 || c1 == 3 || c1 == 4))
                     || (c0 == 3 && (c1 == 0 || c1 == 5 || c1 == 4 || c1 == 2)) || (c0 == 4 && (c1 == 0 || c1 == 3 || c1 == 5));
        if (!defined) continue;
        i = (c0 + c1 + c2 + 3) & 3; p = &g_chargen_party[i];
        ex[0].p = p; ex[0].n = sizeof *p;
        t_fill(lo, hi, 0x5a);
        p->cls[0] = c0; p->cls[1] = c1; p->cls[2] = c2; g_chargen_slot = i;
        before = t_crc_except(lo, hi, ex, 1);
        chargen_order_classes();
        after = t_crc_except(lo, hi, ex, 1); if (before != after) changed++;
        t_line("order.%d,%d,%d slot=%d -> %d,%d,%d", c0, c1, c2, i, p->cls[0], p->cls[1], p->cls[2]);
    }
    t_check("11f24: cases that changed data outside the record", changed, 0); changed = 0;

    /* chargen_allowed_classes ---------------------------------------------------------------- */
    for (mode = 0; mode <= 2; mode++) for (r = 0; r < 6; r++) for (c0 = (mode == 2 ? -1 : 0); c0 <= 5; c0++) for (c1 = (mode == 2 ? -1 : 0); c1 <= (mode == 2 ? 5 : 0); c1++) {
        if (mode < 2 && c0 < 0) continue;
        if (mode == 0 && (c0 != 0)) continue;                   /* mode 0 does not look at the class */
        i = (r + c0 + 3) & 3; p = &g_chargen_party[i];
        t_fill(lo, hi, 0x5a); memset(p, 0, sizeof *p);
        p->race = r; p->cls[0] = c0; p->cls[1] = c1; p->cls[2] = -1; g_chargen_slot = i;
        for (k = 0; k < 8; k++) f[k] = 0x5555;
        before = t_crc_except(lo, hi, 0, 0);
        ret = chargen_allowed_classes(f, mode);
        after = t_crc_except(lo, hi, 0, 0); if (before != after) changed++;
        printf("perm.m%d.r%d.c%d,%d ret=%d f=", mode, r, c0, c1, ret); for (k = 0; k < 6; k++) printf("%d,", f[k]); t_line(" tail=%x,%x", f[6], f[7]);
    }
    t_check("12198: cases that changed module data", changed, 0); changed = 0;

    /* chargen_allowed_alignments ---------------------------------------------------------------- */
    for (c0 = -1; c0 <= 5; c0++) for (c1 = -1; c1 <= 5; c1++) for (c2 = -1; c2 <= 5; c2++) {
        i = (c0 + c1 + c2 + 3) & 3; p = &g_chargen_party[i];
        t_fill(lo, hi, 0x5a);
        p->cls[0] = c0; p->cls[1] = c1; p->cls[2] = c2; g_chargen_slot = i;
        for (k = 0; k < 8; k++) f[k] = 0x5555;
        before = t_crc_except(lo, hi, 0, 0);
        chargen_allowed_alignments(f);
        after = t_crc_except(lo, hi, 0, 0); if (before != after) changed++;
        printf("open.%d,%d,%d f=", c0, c1, c2); for (k = 0; k < 6; k++) printf("%d", f[k]); t_line(" tail=%x,%x", f[6], f[7]);
    }
    t_check("128e4: cases that changed module data", changed, 0); changed = 0;

    /* chargen_bounce_step ---------------------------------------------------------------- */
    for (a = -8; a <= 30; a++) {
        crc = 0;
        for (b = -8; b <= 30; b++) { ra = a; rb = b; chargen_bounce_step(&ra, &rb); crc = t_crc_long(t_crc_long(crc, ra), rb); }
        t_line("step.a%d crc=%08lx", a, crc);
    }
    { static const int sp[][2] = { {0x14, 4}, {0x16, 2}, {-2, -2}, {-3, -1}, {0x17, 1}, {0, 0}, {0x18, 0}, {-4, 0}, {0x10, 8} };
      for (i = 0; i < 9; i++) { ra = sp[i][0]; rb = sp[i][1]; chargen_bounce_step(&ra, &rb); t_line("step.%d,%d -> %d,%d", sp[i][0], sp[i][1], ra, rb); } }

    /* chargen_init_text_map ---------------------------------------------------------------- */
    t_fill(lo, hi, 0x5a);
    ex[0].p = g_text_colour_map; ex[0].n = 256;
    before = t_crc_except(lo, hi, ex, 1);
    chargen_init_text_map();
    after = t_crc_except(lo, hi, ex, 1);
    t_check("14b00: nothing outside the 256 bytes changed", before == after, 1);
    for (k = 0, j = 1; k < 256; k++) if ((unsigned char)g_text_colour_map[k] != k) j = 0;
    t_line("ident.table identity=%d crc=%08lx", j, t_crc(0, g_text_colour_map, 256));
    return 0;
}
