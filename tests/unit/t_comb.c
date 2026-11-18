/* Characterisation test of the combat arithmetic and advancement of CODE.2's m1c704 (docs/REFACTOR.md, section 5.5),
   from the unmodified objects build/CODE2/cc/M1C704.OBJ (and M33DF0.OBJ, whose item rules the hand selection
   FUN_0001c704 calls for real, and M390D0.OBJ for FUN_000390d0, the seeding of rand).  Everything else the objects
   import is a generated stub; a call into one fails the test.
   Fixture: the party records B000718e0_iO, the level header B00075618_b1, the item table (B000755d8_aw points at the
   driver's own 0x41-byte records), the entity list B00064d80_ay, the sorted view list B00077148_eJ, the cell flags
   B000698e0_b7 and the monster type table B00072230_c4 are data stubs of OTHER modules that the driver sets by name;
   the small arrays the module indexes beyond the size of their map object (DAT_0005cf5a, DAT_0005cf68, DAT_0005d681,
   DAT_0005d8a8, DAT_0005f038, DAT_0005c050) are defined by the driver, and so are the experience limit tables
   DAT_00057d9a / 9c (synthetic, monotone: the runner's init= option did not deliver them in this three-module link, see the report).
   Callees outside these modules are fakes that log their arguments and return scripted values: the dice roll
   FUN_0002c328 (scripted: returns what the case says; its arguments are part of the result), the monster
   modifier FUN_0001fe44, the spell table functions FUN_00013c04 / 13a78 / 13ea4 / 13de4 / 150dc, the message line
   FUN_0002c21c, the quest flag setter FUN_0002c124 and the tick FUN_00040700.  rand itself is the library's, seeded.
   Per group: the CRC of the sequence of results, the logs and the written state, plus hand-picked lines; the
   property "nothing else changed" is checked on the fixture (party, header, tables) per case with the written
   fields excluded.  What the functions do is recorded, not judged: oddities are in the report. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "dice.h"
#include "t.h"
/* covers: FUN_0001c704 FUN_0001c7c4 FUN_0001c80c FUN_0001c910 FUN_0001cee4 FUN_0001cf2c FUN_0001cf88 FUN_0001d0b0 FUN_0001d1e0 FUN_0001d4e8 FUN_0001dacc FUN_0001db94 FUN_0001dbd4 FUN_0001dc7c FUN_0001dda4 FUN_0001e028 FUN_0001e0bc FUN_0001e0f8 FUN_0001e578 */

extern void FUN_0001c704(void), FUN_0001d0b0(int, int, int), FUN_0001d1e0(int), FUN_0001dc7c(int, int, int), FUN_0001dda4(int), FUN_0001e028(void *), FUN_0001e578(int);
extern int FUN_0001c7c4(int), FUN_0001c80c(int, char *, char *, int, int), FUN_0001c910(int, char *, int), FUN_0001cee4(int), FUN_0001cf2c(int, int), FUN_0001cf88(int);
extern int FUN_0001d4e8(int, unsigned char *), FUN_0001dacc(int), FUN_0001db94(unsigned), FUN_0001dbd4(int), FUN_0001e0bc(void), FUN_0001e0f8(int);
extern struct PC B000718e0_iO[4];
extern unsigned char B00064d80_ay[2200], B00077148_eJ[17600], B00072238_dL[1];
extern unsigned short B000698e0_b7[16384];
extern char *B00072230_c4;
extern int B000755d0_ao, B000755d4_ak;
extern char DAT_0005759c[177];

unsigned char DAT_0005cf5a[8], DAT_0005cf68, DAT_0005d681[4];
int DAT_0005d8a8[4], DAT_0005c050;
unsigned short DAT_0005f038[2];
unsigned short DAT_00057d9a[6][20], DAT_00057d9c[6][20];   /* experience limits per class and level: synthetic here (see main) */

/* ---- fakes */
static char flog[1000], ftmp[300];
static void lg(void) { if (strlen(flog) + strlen(ftmp) < sizeof flog - 1) strcat(flog, ftmp); else flog[sizeof flog - 2] = '+'; }   /* bounded log */ static int dval, fe_val, r150, tick = 1234;
int FUN_0002c328(int n, int sides, int add, int bonus) { sprintf(ftmp, " d(%d,%d,%d,%d)", n, sides, add, bonus), lg(); return dval; }
int FUN_0001fe44(int i) { sprintf(ftmp, " m(%d)", i), lg(); return fe_val; }
void FUN_00013c04(int a, int b) { sprintf(ftmp, " c04(%d,%d)", a, b); lg(); }
void FUN_00013a78(int a, int b) { sprintf(ftmp, " a78(%d,%d)", a, b); lg(); }
void FUN_00013ea4(int a, int b) { sprintf(ftmp, " ea4(%d,%d)", a, b); lg(); }
void FUN_00013de4(int a, int b) { sprintf(ftmp, " de4(%d,%d)", a, b); lg(); }
int FUN_000150dc(int a, int b) { sprintf(ftmp, " dc(%d,%d)", a, b), lg(); return r150; }
void FUN_0002c21c(char *s) { sprintf(ftmp, " msg[%s]", s); lg(); }
void FUN_0002c124(int q) { sprintf(ftmp, " q%x", q); lg(); }
unsigned FUN_00040700(void) { return (unsigned)tick; }

/* ---- fixture */
#define NIT 0x150
#define PAD 8
static unsigned char tab_[(NIT + PAD) * 0x41];
#define TAB (tab_ + PAD * 0x41)
static const int POOL[] = { -1, 0, 1, 0x26, 0x27, 0x28, 0x29, 0x2b, 0x2e, 0x2f, 0x30, 0x31, 0x41, 0x57, 0x59, 0x5a, 0x5b, 0x68, 0x7d, 0x7e, 0x80, 0x86, 0x87,
                            0x9f, 0xa6, 0xa7, 0xb0, 0xc9, 0xca, 0xd0, 0xe4, 0xe5, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff, 0x102, 0x103, 0x12c, 0x12d, 0x12e };
#define NPOOL (sizeof POOL / sizeof POOL[0])
static const int FLS[] = { 0, 0x40, 0x200, 0x1000, 0x3fff, 0x4000, 0x7240, 0x8000, 0xd040, 0xffff };
static const int CVS[] = { -1, 0, 1, 2, 3, 4, 5 };
static struct PC sh_p[4]; static struct LEV sh_h;
static void snap(void) { memcpy(sh_p, B000718e0_iO, sizeof sh_p); memcpy(&sh_h, &B00075618_b1, sizeof sh_h); }
/* the party and header differ from the snapshot outside the given spans of member `who` (who < 0: any difference) */
static int moved_but(int who, const t_span *ex, int nex)
{
    int i; unsigned long a, b;
    if (memcmp(&sh_h, &B00075618_b1, sizeof sh_h)) return 1;
    for (i = 0; i < 4; i++) {
        if (i != who) { if (memcmp(&sh_p[i], &B000718e0_iO[i], sizeof sh_p[i])) return 1; continue; }
        a = t_crc_except(&sh_p[i], (char *)&sh_p[i] + sizeof sh_p[i], 0, 0); (void)a;
        {   /* spans are given as absolute addresses in the live record; translate to the snapshot */
            t_span s2[8]; int k;
            for (k = 0; k < nex; k++) { s2[k].p = (char *)&sh_p[i] + ((const char *)ex[k].p - (char *)&B000718e0_iO[i]); s2[k].n = ex[k].n; }
            a = t_crc_except(&sh_p[i], (char *)&sh_p[i] + sizeof sh_p[i], s2, nex);
            b = t_crc_except(&B000718e0_iO[i], (char *)&B000718e0_iO[i] + sizeof sh_p[i], ex, nex);
            if (a != b) return 1;
        }
    }
    return 0;
}
static int moved(void) { return moved_but(-1, 0, 0); }
static unsigned long tab0;
#define TABOK() (t_crc(0, tab_, sizeof tab_) == tab0)
static int pick(void) { return POOL[t_rand_n(NPOOL)]; }

static void fixture(unsigned long seed)
{
    int k, i; struct ITEM *it;
    t_seed(seed);
    memset(B000718e0_iO, 0, sizeof B000718e0_iO); memset(&B00075618_b1, 0, sizeof B00075618_b1);
    for (k = 0; k < (int)sizeof tab_; k++) tab_[k] = (unsigned char)t_rand();
    for (k = -PAD; k < NIT; k++) {
        it = (struct ITEM *)(TAB + k * 0x41);
        it->cls = (unsigned char)(t_rand_n(4) ? t_rand_n(17) : 9 + t_rand_n(7)); it->wt = (unsigned char)t_rand_n(4); it->kind = t_rand_n(4);
    }
    B000755d8_aw = (struct IT *)TAB; tab0 = t_crc(0, tab_, sizeof tab_);
    B00075618_b1.solo = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
    for (i = 0; i < 4; i++) {
        struct PC *p = &B000718e0_iO[i];
        p->fl = (unsigned short)FLS[t_rand_n(10)];
        for (k = 0; k < 3; k++) { p->cls[k] = (signed char)CVS[t_rand_n(7)]; p->lvl[k] = (short)t_rand_n(12); }
        for (k = 0; k < 21; k++) p->inv[k] = (short)pick();
        p->r10b[0] = (int)t_rand_n(3) == 0; p->r10b[1] = (int)t_rand_n(3) == 0;
    }
}
static void tick_(void) { flog[0] = 0; }

int main(void)
{
    int k, n, a, b, i, seed, c1, c2; unsigned long c; int ex = 0;
    t_stub_counting = 0;
    { int r, l;                                         /* upper limit (thousands) of level l; the lower limit is the previous one */
      for (r = 0; r < 6; r++) for (l = 0; l < 20; l++) { DAT_00057d9c[r][l] = (unsigned short)((r + 1) * l * 3 + l * l); DAT_00057d9a[r][l] = (unsigned short)(l ? DAT_00057d9c[r][l - 1] : 0); } }
    t_check("sizeof(struct PC)", sizeof(struct PC), 0x248);
    t_check("sizeof(struct ITEM)", sizeof(struct ITEM), 0x41);
    t_check("sizeof(struct LEV)", sizeof(struct LEV), 0x2a4);

    /* ---- FUN_0001c704: advance the active hand to the next usable one (uses the real item rules of m33df0) */
    for (seed = 1; seed <= 4; seed++) {
        int hist[8], dirty; memset(hist, 0, sizeof hist); fixture(seed * 211); c = 0; ex = 0;
        for (n = 0; n < 400; n++) {
            int h, ch;
            for (h = 0; h < 4; h++) { B000718e0_iO[h].fl = (unsigned short)(t_rand_n(3) ? 0 : FLS[t_rand_n(10)]); B000718e0_iO[h].inv[14] = (short)pick(); B000718e0_iO[h].inv[15] = (short)pick(); }
            B00075618_b1.solo = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
            DAT_0005cf68 = (unsigned char)(t_rand_n(8)); memset(DAT_0005cf5a, 0, 8); snap(); tick_();
            ch = DAT_0005cf68; FUN_0001c704();
            if (moved()) ex++;
            hist[DAT_0005cf68]++; dirty = DAT_0005cf5a[0] | DAT_0005cf5a[1] << 1 | DAT_0005cf5a[2] << 2 | DAT_0005cf5a[3] << 3;
            c = t_crc_long(t_crc_long(t_crc_long(c, DAT_0005cf68), dirty), ch); c = t_crc_long(c, DAT_0005cf5a[4] | DAT_0005cf5a[5] | DAT_0005cf5a[6] | DAT_0005cf5a[7]);
        }
        if (!TABOK()) ex++;
        t_line("hand.s%d crc=%08lx landed=%d,%d,%d,%d,%d,%d,%d,%d", seed, c, hist[0], hist[1], hist[2], hist[3], hist[4], hist[5], hist[6], hist[7]);
        t_check("hand selection changed nothing but the hand and the dirty flags", ex, 0);
    }

    /* ---- FUN_0001c7c4: hit-point bonus by constitution (character type and level): exhaustive over type 0..24 x level 0..255 */
    fixture(3); c = 0;
    for (n = 0; n < 25; n++) {
        unsigned long cc = 0; int mn = 99, mx = -99, r;
        for (k = 0; k < 256; k++) {
            B000718e0_iO[1].ab[0] = (unsigned char)n; B000718e0_iO[1].f3f = (unsigned char)k; snap(); r = FUN_0001c7c4(1); if (moved()) ex++;
            cc = t_crc_long(cc, r); if (r < mn) mn = r; if (r > mx) mx = r;
        }
        t_line("typebonus.t%d crc=%08lx min=%d max=%d lv0=%d lv50=%d lv51=%d lv99=%d lv100=%d", n, cc, mn, mx,
               (B000718e0_iO[1].ab[0] = (unsigned char)n, B000718e0_iO[1].f3f = 0, FUN_0001c7c4(1)), (B000718e0_iO[1].f3f = 50, FUN_0001c7c4(1)), (B000718e0_iO[1].f3f = 51, FUN_0001c7c4(1)),
               (B000718e0_iO[1].f3f = 99, FUN_0001c7c4(1)), (B000718e0_iO[1].f3f = 100, FUN_0001c7c4(1)));
    }
    t_check("typebonus changed nothing", ex, 0);

    /* ---- FUN_0001c80c: to-hit roll of a monster against party member i (scripted dice and modifier) */
    {
        static const int OF[] = { 0, 8, 0x80, 0x88 }, DV[] = { -3, 1, 2, 10, 19, 20, 25 }, F132[] = { 0, 0x100, 0x800, 0x900 };
        unsigned char obj[16], tgt[0x30]; int hist[2] = { 0, 0 }, dcalls = 0;
        fixture(8); c = 0; ex = 0;
        for (n = 0; n < 4000; n++) {
            int i2 = t_rand_n(4), item = t_rand_n(3) ? (int)t_rand_n(NIT) : -1, flag = t_rand_n(2), r;
            struct PC *p = &B000718e0_iO[i2];
            memset(obj, 0, sizeof obj); *(int *)(obj + 8) = OF[t_rand_n(4)]; memset(tgt, 0, sizeof tgt); tgt[0x21] = (unsigned char)(t_rand_n(3) * 6 - 5);
            p->cost = (unsigned char)(t_rand_n(25)); p->f132 = F132[t_rand_n(4)]; p->inv[20] = (short)(t_rand_n(3) ? 0x54 : 0); p->ab[0] = (unsigned char)t_rand_n(25); p->f3f = (unsigned char)t_rand_n(120);
            fe_val = t_rand_n(6); dval = DV[t_rand_n(7)];
            tick_(); snap(); r = FUN_0001c80c(i2, (char *)obj, (char *)tgt, item, flag); if (moved()) ex++;
            c = t_crc(t_crc_long(c, r), flog, strlen(flog)); hist[r != 0]++; dcalls += flog[0] != 0;
        }
        if (!TABOK()) ex++;
        t_line("tohit.monster crc=%08lx hit=%d miss=%d logged=%d", c, hist[1], hist[0], dcalls);
        t_check("monster to-hit changed nothing", ex, 0);
        /* the roll is judged against: natural 20 hits, natural 1 misses, otherwise roll >= need */
        B000718e0_iO[0].cost = 10; B000718e0_iO[0].f132 = 0; B000718e0_iO[0].inv[20] = 0; fe_val = 1; memset(obj, 0, sizeof obj); memset(tgt, 0, sizeof tgt);
        for (dval = 1; dval <= 21; dval++) { tick_(); a = FUN_0001c80c(0, (char *)obj, (char *)tgt, -1, 0); t_line("tohit.roll%d r=%d%s", dval, a, flog); }
    }

    /* ---- FUN_0001c910: damage against the target's resistances */
    {
        static const int DS[] = { -3, 0, 1, 5, 100 }, KC[] = { 0, 9, 10, 11, 12 }, M37[] = { 0, 1, 0xfd, 0xfe, 0x80, 5 }, FL[] = { 0, 0x8000, 0x4000, 0x20000, 0x40000, 0x60000, 0x7c000, 0xffffffff };
        unsigned char obj[0x40]; int d, kc, m, f, cnt[3] = { 0, 0, 0 };
        fixture(9); c = 0;
        for (kc = 0; kc < 5; kc++) for (m = 0; m < 6; m++) {
            struct ITEM *it = (struct ITEM *)(TAB + 5 * 0x41); it->cls = (unsigned char)KC[kc]; it->ac = (unsigned char)M37[m];
            for (f = 0; f < 8; f++) for (d = 0; d < 5; d++) {
                int r; memset(obj, 0, sizeof obj); *(unsigned *)(obj + 0x31) = FL[f];
                r = FUN_0001c910(DS[d], (char *)obj, 5); c = t_crc_long(c, r); cnt[r > DS[d] ? 2 : r < DS[d] ? 0 : 1]++;
                r = FUN_0001c910(DS[d], (char *)obj, -1); c = t_crc_long(c, r);
            }
        }
        t_line("resist.c910 crc=%08lx lower=%d same=%d higher=%d", c, cnt[0], cnt[1], cnt[2]);
        for (f = 0; f < 8; f++) {   /* a sample: damage 5 against item class 9 / 10 / 11 (m37 = 0xfd) / no item */
            struct ITEM *it = (struct ITEM *)(TAB + 5 * 0x41); memset(obj, 0, sizeof obj); *(unsigned *)(obj + 0x31) = FL[f];
            it->ac = 0; it->cls = 9; a = FUN_0001c910(5, (char *)obj, 5); it->cls = 10; b = FUN_0001c910(5, (char *)obj, 5); it->cls = 11; it->ac = 0xfd; c1 = FUN_0001c910(5, (char *)obj, 5); it->ac = 1; c2 = FUN_0001c910(5, (char *)obj, 5);
            t_line("resist.fl%08x c9=%d c10=%d c11m253=%d c11m1=%d none=%d", FL[f], a, b, c1, c2, FUN_0001c910(5, (char *)obj, -1));
        }
    }

    /* ---- FUN_0001cee4 / FUN_0001cf2c: saving throw and skill check against the class / level tables */
    {
        int cl, lv, r, hit0 = 0, hit1 = 0; unsigned long ca = 0, cb = 0;
        fixture(10);
        for (cl = 0; cl < 6; cl++) for (lv = 0; lv < 23; lv++) for (r = 1; r <= 20; r += (r < 3 || r > 17) ? 1 : 3) {
            int bo;
            B000718e0_iO[2].cls[0] = (signed char)cl; B000718e0_iO[2].lvl[0] = (short)lv; dval = r;
            tick_(); a = FUN_0001cee4(2); ca = t_crc(t_crc_long(ca, a), flog, strlen(flog)); hit0 += a;
            for (bo = -3; bo <= 3; bo += 3) { tick_(); b = FUN_0001cf2c(2, bo); cb = t_crc(t_crc_long(cb, b), flog, strlen(flog)); hit1 += b; }
        }
        t_line("save.cee4 crc=%08lx passes=%d", ca, hit0); t_line("check.cf2c crc=%08lx passes=%d", cb, hit1);
        for (cl = 0; cl < 6; cl++) {                    /* lowest roll that passes, per level 0..22 */
            char buf[200]; buf[0] = 0; B000718e0_iO[2].cls[0] = (signed char)cl;
            for (lv = 0; lv < 23; lv++) { int th = 0; B000718e0_iO[2].lvl[0] = (short)lv; for (dval = 1; dval <= 20; dval++) { tick_(); if (FUN_0001cee4(2)) { th = dval; break; } } sprintf(buf + strlen(buf), "%d,", th); }
            t_line("save.cl%d lowest passing roll by level: %s", cl, buf);
        }
    }

    /* ---- FUN_0001cf88: average hit points per level; the switch tests the slot, not the class (original bug, recorded) */
    {
        int con, lv, cls0, cls1, cls2, cnt = 0, r; unsigned long cc = 0;
        fixture(11); c = 0; ex = 0;
        for (n = 0; n < 2500; n++) {
            struct PC *p = &B000718e0_iO[n & 3];
            cls0 = t_rand_n(6); cls1 = t_rand_n(3) ? (int)t_rand_n(6) : -1; cls2 = t_rand_n(3) ? (int)t_rand_n(6) : -1;
            p->cls[0] = (signed char)cls0; p->cls[1] = (signed char)cls1; p->cls[2] = (signed char)cls2;
            for (lv = 0; lv < 3; lv++) p->lvl[lv] = (short)(t_rand_n(4) ? t_rand_n(14) : 14 + t_rand_n(10));
            con = t_rand_n(19); p->ab[4] = (unsigned char)con;
            snap(); r = FUN_0001cf88(n & 3); if (moved()) ex++; cc = t_crc_long(cc, r); cnt += r;
        }
        t_line("avghp.cf88 crc=%08lx sum=%d", cc, cnt); t_check("cf88 changed nothing", ex, 0);
    }

    /* ---- FUN_0001d0b0: lose the hit points of a level (class k, level l); and FUN_0001dc7c: gain them */
    for (n = 0; n < 2; n++) {
        int cnt = 0; unsigned long cc = 0; ex = 0; fixture(12 + n);
        for (seed = 0; seed < 1500; seed++) {
            int who = t_rand_n(4), kk = t_rand_n(6), l = (int)(t_rand_n(4) ? 1 + t_rand_n(14) : 9 + t_rand_n(4)); struct PC *p = &B000718e0_iO[who]; t_span sp[3];
            static const int DV[] = { -2, 0, 1, 4, 6, 10 };
            p->cls[0] = (signed char)t_rand_n(6); p->cls[1] = (signed char)(t_rand_n(3) ? (int)t_rand_n(6) : -1); p->cls[2] = (signed char)(t_rand_n(3) ? (int)t_rand_n(6) : -1);
            for (k = 0; k < 3; k++) p->lvl[k] = (short)t_rand_n(14);
            p->ab[4] = (unsigned char)t_rand_n(19); p->hp = (short)(t_rand_n(60)); p->maxhp = (short)(t_rand_n(60)); dval = DV[t_rand_n(6)];
            sp[0].p = &p->hp; sp[0].n = 4; snap(); tick_();
            if (n == 0) FUN_0001d0b0(who, kk, l);
            else { int slot = t_rand_n(3); if (p->cls[slot] < 0) slot = 0; kk = slot; FUN_0001dc7c(who, slot, l); }
            if (moved_but(who, sp, 1)) ex++;
            c1 = p->hp; c2 = p->maxhp; cc = t_crc(t_crc_long(t_crc_long(cc, c1), c2), flog, strlen(flog)); cnt += c2;
            if (seed < 6) t_line("%s.s%d who=%d slot/class=%d lvl=%d con=%d dice=%d hp=%d maxhp=%d%s", n == 0 ? "drainhp" : "gainhp", seed, who, kk, l, p->ab[4], dval, c1, c2, flog);
        }
        t_line("%s crc=%08lx sum_maxhp=%d", n == 0 ? "drainhp.d0b0" : "gainhp.dc7c", cc, cnt);
        t_check("hit point change touched only hp / maxhp", ex, 0);
    }

    /* ---- FUN_0001d1e0: drain one level (rand picks the class on ties; fakes for the spell tables) */
    {
        int cnt[4] = { 0, 0, 0, 0 }; unsigned long cc = 0;
        fixture(14); ex = 0;
        for (n = 0; n < 700; n++) {
            int who = t_rand_n(4), c2n, lvs[3]; struct PC *p = &B000718e0_iO[who]; t_span sp[3]; unsigned long rest;
            p->cls[0] = (signed char)t_rand_n(6); p->cls[1] = (signed char)(t_rand_n(2) ? (int)t_rand_n(6) : -1); p->cls[2] = (signed char)(p->cls[1] >= 0 && t_rand_n(2) ? (int)t_rand_n(6) : -1);
            for (k = 0; k < 3; k++) { p->lvl[k] = (short)(t_rand_n(5) ? 1 + t_rand_n(6) : t_rand_n(2)); if (t_rand_n(3) == 0 && k) p->lvl[k] = p->lvl[0]; }
            for (k = 0; k < 3; k++) p->xp[k] = (int)t_rand_n(100000);
            p->hp = (short)t_rand_n(50); p->maxhp = (short)(10 + t_rand_n(50)); p->ab[4] = (unsigned char)t_rand_n(19); p->fl = (unsigned short)(t_rand_n(2) ? 0 : 0x10); dval = 1 + t_rand_n(8);
            DAT_0005d681[who / 2] = (unsigned char)t_rand_n(2); DAT_0005d8a8[who / 2] = t_rand_n(3) ? who : 3 - who; memset(DAT_0005cf5a, 0, 8); memset(DAT_0005759c, 0x11, sizeof DAT_0005759c);
            for (k = 0; k < 3; k++) lvs[k] = p->lvl[k];
            srand(n + 1); snap(); tick_();
            sp[0].p = &p->fl; sp[0].n = 2; sp[1].p = &p->hp; sp[1].n = 4; sp[2].p = p->lvl; sp[2].n = 6;
            { t_span sp2[4]; sp2[0] = sp[0]; sp2[1] = sp[1]; sp2[2] = sp[2]; sp2[3].p = p->xp; sp2[3].n = 12;
              FUN_0001d1e0(who); if (moved_but(who, sp2, 4)) ex++; }
            c2n = (p->lvl[0] != lvs[0]) + (p->lvl[1] != lvs[1]) + (p->lvl[2] != lvs[2]); cnt[c2n]++;
            rest = t_crc(0, p, sizeof *p);
            cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, rest), DAT_0005d681[who / 2]), DAT_0005cf5a[0] | DAT_0005cf5a[1] << 1 | DAT_0005cf5a[2] << 2 | DAT_0005cf5a[3] << 3), flog, strlen(flog));
            cc = t_crc(cc, DAT_0005759c, sizeof DAT_0005759c);
            if (n < 8) t_line("drain.s%d who=%d cls=%d,%d,%d lvl=%d,%d,%d>%d,%d,%d xp=%d,%d,%d hp=%d/%d fl=%04x d681=%d dirty=%d%d%d%d%s", n, who, p->cls[0], p->cls[1], p->cls[2], lvs[0], lvs[1], lvs[2], p->lvl[0], p->lvl[1], p->lvl[2],
                              p->xp[0], p->xp[1], p->xp[2], p->hp, p->maxhp, p->fl, DAT_0005d681[who / 2], DAT_0005cf5a[0], DAT_0005cf5a[1], DAT_0005cf5a[2], DAT_0005cf5a[3], flog);
        }
        t_line("drain.d1e0 crc=%08lx unchanged=%d one_class=%d two_classes=%d", cc, cnt[0], cnt[1], cnt[2]);
        t_check("level drain touched only the member's state, level, xp, hp", ex, 0);
    }

    /* ---- FUN_0001d4e8: is the member unable to take part (state, effect bits, monster flags) */
    {
        static const int ST[] = { 0, 0x3fff, 0x4000, 0xffff }, F132[] = { 0, 0x20, 0x200, 0x220 }, M1D[] = { 0, 4, 5, 255 }, M3A[] = { 0, 0x20, 0x1f, 0x3f };
        unsigned char m[0x50]; int s, f, a1, a2, cnt = 0; unsigned long cc = 0;
        fixture(15);
        for (s = 0; s < 4; s++) for (f = 0; f < 4; f++) for (a1 = 0; a1 < 4; a1++) for (a2 = 0; a2 < 4; a2++) {
            memset(m, 0, sizeof m); m[0x1d] = (unsigned char)M1D[a1]; *(int *)(m + 0x3a) = M3A[a2];
            B000718e0_iO[3].fl = (unsigned short)ST[s]; B000718e0_iO[3].f132 = F132[f]; r150 = FUN_0001d4e8(3, m); cc = t_crc_long(cc, r150); cnt += r150;
        }
        t_line("unable.d4e8 crc=%08lx ones=%d of 256", cc, cnt);
    }

    /* ---- FUN_0001dacc / FUN_0001db94: farthest visible monster on a side of the view */
    {
        unsigned long cc = 0, cd = 0; int found = 0, cnt = 0; ex = 0; fixture(16);
        for (n = 0; n < 1500; n++) {
            int pg = t_rand_n(2), nn = t_rand_n(10), perm[16], side = t_rand_n(2), r, r2; unsigned char *base;
            memset(B00077148_eJ, 0, sizeof B00077148_eJ); memset(B00064d80_ay, 0, 16 * 0x16);
            DAT_0005c050 = pg; DAT_0005f038[pg ^ 1] = (unsigned short)nn; base = B00077148_eJ + (pg ^ 1) * 0x2260;
            for (k = 0; k < 16; k++) perm[k] = k;
            for (k = nn - 1; k > 0; k--) { int j = t_rand_n(k + 1), t = perm[k]; perm[k] = perm[j]; perm[j] = t; }
            for (k = 0; k < nn; k++) {
                unsigned char *rec = base + k * 0x16;
                *(unsigned short *)rec = (unsigned short)(t_rand_n(2) ? 0x60 + t_rand_n(0x40) : 0x80 + t_rand_n(3));
                *(unsigned short *)(rec + 2) = (unsigned short)(t_rand_n(4) ? 0x7d00 + t_rand_n(0x300) : t_rand_n(2) ? 0x7d00 - t_rand_n(8) : 0x7d00 + 0x1d8 + t_rand_n(3));
                *(unsigned short *)(rec + 6) = (unsigned short)t_rand_n(16); *(unsigned short *)(rec + 8) = (unsigned short)(t_rand_n(5) == 0);
                *(unsigned short *)(rec + 10) = (unsigned short)perm[k];
            }
            for (k = 0; k < 16; k++) *(int *)(B00064d80_ay + k * 0x16 + 11) = (int)((t_rand_n(3) == 0 ? 2 : 0) | (t_rand_n(2) ? 0x10 : 0) | t_rand_n(2) << 5);
            snap(); r = FUN_0001dacc(side); if (moved()) ex++; cc = t_crc_long(cc, r); found += r != -1;
            r2 = FUN_0001db94((unsigned)(n & 3) | (n & 1 ? 0 : 0x100) | (unsigned)(t_rand_n(2) << 4)); cd = t_crc_long(cd, r2); cnt += r2 != -1;
            if (n < 6) t_line("view.s%d page=%d count=%d side=%d dacc=%d db94(%d)=%d", n, pg, nn, side, r, (n & 3) | (n & 1 ? 0 : 0x100), r2);
        }
        t_line("farthest.dacc crc=%08lx found=%d of 1500", cc, found); t_line("farthest.db94 crc=%08lx found=%d of 1500", cd, cnt);
        t_check("view search changed nothing", ex, 0);
        DAT_0005f038[0] = 0; DAT_0005f038[1] = 0; DAT_0005c050 = 0;
        t_line("farthest.empty dacc=%d,%d db94=%d,%d", FUN_0001dacc(0), FUN_0001dacc(1), FUN_0001db94(0), FUN_0001db94(1));
    }

    /* ---- FUN_0001dbd4: training cost of the highest class level; the class index scales the table pointer by 2 and
       reads a byte pair table that runs across DAT_00056827 / 28 / 29 / 32 (kept as found) */
    {
        int c0, c1n, c2n, lv, r; unsigned long cc = 0; int mn = 999, mx = -999; fixture(17);
        for (c0 = 0; c0 < 6; c0++) for (c1n = -1; c1n < 6; c1n++) for (c2n = -1; c2n < 6; c2n += 1) {
            if (c1n == -1 && c2n != -1) continue;
            for (lv = 0; lv < 6; lv++) {
                struct PC *p = &B000718e0_iO[1]; p->cls[0] = (signed char)c0; p->cls[1] = (signed char)c1n; p->cls[2] = (signed char)c2n;
                p->lvl[0] = (short)(1 + lv * 4); p->lvl[1] = (short)(1 + (lv * 7) % 23); p->lvl[2] = (short)(1 + (lv * 3 + c0) % 25);
                r = FUN_0001dbd4(1); cc = t_crc_long(cc, r); if (r < mn) mn = r; if (r > mx) mx = r;
            }
        }
        t_line("train.dbd4 crc=%08lx min=%d max=%d", cc, mn, mx);
        for (c0 = 0; c0 < 6; c0++) { B000718e0_iO[1].cls[0] = (signed char)c0; B000718e0_iO[1].cls[1] = -1; B000718e0_iO[1].cls[2] = -1; B000718e0_iO[1].lvl[0] = 9; t_line("train.cls%d lvl9=%d lvl1=%d", c0, FUN_0001dbd4(1), (B000718e0_iO[1].lvl[0] = 1, FUN_0001dbd4(1))); }
    }

    /* ---- FUN_0001dda4: share experience among the active members and apply level gains */
    {
        unsigned long cc = 0; int gained = 0; ex = 0; fixture(18);
        for (n = 0; n < 300; n++) {
            int xpv = (n % 4 == 0) ? (int)t_rand_n(30) : (int)t_rand_n(60000), pre[4][3], who; t_span sp[1];
            for (who = 0; who < 4; who++) {
                struct PC *p = &B000718e0_iO[who];
                p->fl = (unsigned short)(t_rand_n(4) == 0 ? FLS[t_rand_n(10)] : 0); p->cls[0] = (signed char)t_rand_n(6);
                p->cls[1] = (signed char)(t_rand_n(2) ? (int)t_rand_n(6) : -1); p->cls[2] = (signed char)(p->cls[1] >= 0 && t_rand_n(2) ? (int)t_rand_n(6) : -1);
                for (k = 0; k < 3; k++) { p->xp[k] = 1500 + (int)t_rand_n(40000); pre[who][k] = p->lvl[k] = (short)(1 + t_rand_n(9)); }
                p->ab[4] = (unsigned char)t_rand_n(19); p->hp = (short)t_rand_n(40); p->maxhp = (short)t_rand_n(40);
            }
            B000718e0_iO[(n >> 2) & 3].fl = 0;                       /* at least one active member (no division by zero) */
            dval = 1 + t_rand_n(8); r150 = (int)t_rand_n(3) - 1; srand(n); snap(); tick_(); memset(DAT_0005759c, 0x22, sizeof DAT_0005759c);
            FUN_0001dda4(xpv);
            for (who = 0; who < 4; who++) {
                struct PC *p = &B000718e0_iO[who]; unsigned long r1;
                (void)sp;
                r1 = t_crc(0, p, sizeof *p); cc = t_crc_long(cc, (long)r1);
                for (k = 0; k < 3; k++) gained += p->lvl[k] != pre[who][k];
            }
            cc = t_crc(cc, flog, strlen(flog)); cc = t_crc(cc, DAT_0005759c, sizeof DAT_0005759c);
            if (memcmp(&sh_h, &B00075618_b1, sizeof sh_h)) ex++;
            if (n < 4) t_line("share.s%d xp=%d lvl=%d,%d,%d/%d,%d,%d cost=%d,%d,%d,%d%s", n, xpv, B000718e0_iO[0].lvl[0], B000718e0_iO[0].lvl[1], B000718e0_iO[0].lvl[2],
                              B000718e0_iO[1].lvl[0], B000718e0_iO[1].lvl[1], B000718e0_iO[1].lvl[2], B000718e0_iO[0].cost, B000718e0_iO[1].cost, B000718e0_iO[2].cost, B000718e0_iO[3].cost, flog);
        }
        t_line("share.dda4 crc=%08lx level_changes=%d", cc, gained);
        t_check("experience sharing did not touch the header", ex, 0);
    }

    /* ---- FUN_0001e028: the monster breaks the wall decoration of the cell it faces */
    {
        struct { short al, ah, bl, bh; int dir; short s; unsigned short type; short pad; short timer; unsigned short bits; } mo;
        int face; unsigned long cc = 0; fixture(19); B00075618_b1.w = 9;
        for (face = 0; face < 8; face++) {
            int cell, ch = -1, nch = 0;
            for (k = 0; k < 90; k++) B000698e0_b7[k] = (unsigned short)(0xf0f0 ^ (k * 0x0107));
            memset(&mo, 0, sizeof mo); mo.ah = 4; mo.bh = 5; mo.bits = (unsigned short)(face << 3);
            { unsigned short before[90]; memcpy(before, B000698e0_b7, sizeof before); tick_(); FUN_0001e028(&mo);
              for (cell = 0; cell < 90; cell++) if (before[cell] != B000698e0_b7[cell]) { ch = cell; nch++; } t_line("breakwall.face%d changed_cells=%d cell=%d value=%04x%s", face, nch, ch, ch >= 0 ? B000698e0_b7[ch] : 0, flog); cc = t_crc_long(cc, ch); }
        }
        t_line("breakwall.e028 crc=%08lx", cc);
    }

    /* ---- FUN_0001e0bc: monsters of type 0x18 not flagged with 2: is the count anything but one */
    {
        unsigned long cc = 0; int ones = 0; fixture(20);
        for (n = 0; n < 400; n++) {
            int ne = t_rand_n(9), r; memset(B00064d80_ay, 0, 10 * 0x16); B00075618_b1.nent = (short)ne;
            for (k = 0; k < 10; k++) { *(int *)(B00064d80_ay + k * 0x16 + 11) = (int)(t_rand() & 0xffffff); *(unsigned short *)(B00064d80_ay + k * 0x16 + 14) = (unsigned short)(t_rand_n(2) ? 0x18 : t_rand_n(0x40)); }
            r = FUN_0001e0bc(); cc = t_crc_long(cc, r); ones += r;
        }
        t_line("count.e0bc crc=%08lx true=%d of 400", cc, ones);
    }

    /* ---- FUN_0001e0f8: place monster i on a random free cell (tick fake -> FUN_000390d0 -> srand) */
    {
        static unsigned char mt[0x45 * 8]; unsigned long cc = 0; int placed = 0; ex = 0; fixture(21);
        for (k = 0; k < (int)sizeof mt; k++) mt[k] = (unsigned char)t_rand();
        B00072230_c4 = (char *)mt;
        for (n = 0; n < 300; n++) {
            int mi = t_rand_n(12), r, ne = 1 + t_rand_n(12); unsigned char *mr; unsigned long outside_before, outside_after; t_span sp[1];
            B00075618_b1.w = (short)(8 + t_rand_n(40)); B00075618_b1.h = (short)(8 + t_rand_n(40)); B00075618_b1.nent = (short)ne;
            for (k = 0; k < B00075618_b1.w * B00075618_b1.h + 2; k++) B000698e0_b7[k] = (unsigned short)((t_rand_n(4) == 0 ? 0x40 : 0) | (t_rand_n(5) == 0 ? t_rand_n(7) : 0) | (t_rand() & 0xff00));
            *(short *)((char *)&B000755d0_ao + 2) = (short)(2 + t_rand_n(40)); *(short *)((char *)&B000755d4_ak + 2) = (short)(2 + t_rand_n(40));
            memset(B00064d80_ay, 0, 14 * 0x16);
            for (k = 0; k < 14; k++) { B00064d80_ay[k * 0x16 + 11] = (unsigned char)(t_rand_n(2) << 1 ? 2 : 0); *(unsigned short *)(B00064d80_ay + k * 0x16 + 12) = (unsigned short)t_rand_n(B00075618_b1.w * B00075618_b1.h);
                *(unsigned short *)(B00064d80_ay + k * 0x16 + 14) = (unsigned short)t_rand_n(8); *(short *)(B00064d80_ay + k * 0x16 + 18) = (short)(100 + k); }
            tick = (n % 7) ? 100 + n : 0x10000;             /* 0x10000 truncates to the unsigned short 0: FUN_000390d0 would read the BIOS tick: avoided */
            if (!(tick & 0xffff)) tick = 77;
            dval = 3 + t_rand_n(10); mr = B00064d80_ay + mi * 0x16; snap();
            outside_before = t_crc(0, B00064d80_ay + 14 * 0x16, 2200 - 14 * 0x16); (void)sp;
            { unsigned char keep[12 * 0x16]; unsigned long cm0, cm1; unsigned short m0[1];
              memcpy(keep, B00064d80_ay, 12 * 0x16); cm0 = t_crc(0, B000698e0_b7, 2 * (B00075618_b1.w * B00075618_b1.h + 2)); (void)m0;
              tick_(); r = FUN_0001e0f8(mi);
              cm1 = t_crc(0, B000698e0_b7, 2 * (B00075618_b1.w * B00075618_b1.h + 2)); if (cm0 != cm1) ex++;
              for (k = 0; k < 12; k++) if (k != mi && memcmp(keep + k * 0x16, B00064d80_ay + k * 0x16, 0x16)) ex++;
              if (moved()) ex++;
              outside_after = t_crc(0, B00064d80_ay + 14 * 0x16, 2200 - 14 * 0x16); if (outside_before != outside_after) ex++; }
            placed += r; cc = t_crc(t_crc_long(t_crc(t_crc_long(cc, r), mr, 0x16), rand() & 0xff), flog, strlen(flog));
            if (n < 6) t_line("place.s%d mon=%d w=%d h=%d party=%d,%d result=%d rec=%08x,%08x,%02x%02x%02x%02x cell=%d hp=%d%s", n, mi, B00075618_b1.w, B00075618_b1.h, *(short *)((char *)&B000755d0_ao + 2),
                              *(short *)((char *)&B000755d4_ak + 2), r, *(unsigned *)mr, *(unsigned *)(mr + 4), mr[8], mr[9], mr[10], mr[11], *(unsigned short *)(mr + 12), *(short *)(mr + 18), flog);
        }
        t_line("place.e0f8 crc=%08lx placed=%d of 300", cc, placed);
        t_check("monster placement changed only the monster's record", ex, 0);
    }

    /* ---- FUN_0001e578: clear the cast-effect bits */
    {
        unsigned long cc = 0; ex = 0; fixture(22);
        for (n = 0; n < 200; n++) {
            int who = t_rand_n(4), h; t_span sp[1 + 4]; int ns = 0;
            for (h = 0; h < 4; h++) { B000718e0_iO[h].f132 = (int)(t_rand() & 0xff0) ; B000718e0_iO[h].t[9] = (int)t_rand_n(5); }
            memset(DAT_0005cf5a, 0, 8); snap(); FUN_0001e578(who);
            for (h = 0; h < 4; h++) { cc = t_crc_long(t_crc_long(cc, B000718e0_iO[h].f132), B000718e0_iO[h].t[9]); cc = t_crc_long(cc, DAT_0005cf5a[h]); }
            for (h = 0; h < 4; h++) { sp[ns].p = &B000718e0_iO[h].f132; sp[ns].n = 4; ns++; if (ns == 1) { sp[ns].p = &B000718e0_iO[h].t[9]; sp[ns].n = 4; ns++; } break; }
            { int h2, bad = 0; for (h2 = 0; h2 < 4; h2++) { struct PC *q = &B000718e0_iO[h2], *o = &sh_p[h2]; t_span s2[2]; s2[0].p = &q->f132; s2[0].n = 4; s2[1].p = &q->t[9]; s2[1].n = 4;
                { t_span o2[2]; o2[0].p = &o->f132; o2[0].n = 4; o2[1].p = &o->t[9]; o2[1].n = 4;
                  if (t_crc_except(q, q + 1, s2, 2) != t_crc_except(o, o + 1, o2, 2)) bad++; } } ex += bad; }
            if (n < 4) t_line("clearfx.s%d who=%d f132=%x,%x,%x,%x dirty=%d%d%d%d t9=%d,%d,%d,%d", n, who, B000718e0_iO[0].f132, B000718e0_iO[1].f132, B000718e0_iO[2].f132, B000718e0_iO[3].f132,
                              DAT_0005cf5a[0], DAT_0005cf5a[1], DAT_0005cf5a[2], DAT_0005cf5a[3], B000718e0_iO[0].t[9], B000718e0_iO[1].t[9], B000718e0_iO[2].t[9], B000718e0_iO[3].t[9]);
        }
        t_line("clearfx.e578 crc=%08lx", cc);
        t_check("e578 touched only the effect bits, timer 9 and the dirty flags", ex, 0);
    }
    return t_done();
}
