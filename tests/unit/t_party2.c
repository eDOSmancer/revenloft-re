/* Class 1 / 2 unit test with state fixtures, CODE.2 (docs/REFACTOR.md, section 5.5): the party-record functions of m2c0c0,
   from the unmodified object build/CODE2/cc/M2C0C0.OBJ.  The party records B000718e0_iO and the module's own data are
   defined by the object itself; the data it imports (the two timer-expiry words DAT_0005d8b8 / DAT_0005d8bc and the portrait
   marks DAT_0005d681 / DAT_0005d682 of m33df0) are data stubs set by name.  The game clock FUN_00029cc4 is a fake that
   returns the value the driver sets.
   FUN_0002c924  pick a random living member (rand() pinned by srand): every combination of six state words in four slots
   FUN_0002ca2c  first able member that meets condition n (0..34, and the values outside): seeded random parties
   FUN_0002f3fc  status icon of member i: every combination of the five state bits it looks at
   FUN_0002e4a0  expire the five per-member timers against the clock, mark the portrait (DAT_0005cf5a[k]) for redraw
   FUN_0002e534  the same for the two party-wide expiry words
   Per case the property "nothing else changed" is a CRC of the module's data and bss and of all data stubs
   without the objects the function may write. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* covers: FUN_0002c924 FUN_0002ca2c FUN_0002f3fc FUN_0002e4a0 FUN_0002e534 */
extern int FUN_0002c924(void), FUN_0002ca2c(int n), FUN_0002f3fc(int i);
extern void FUN_0002e4a0(void), FUN_0002e534(void);
extern struct PC B000718e0_iO[4];
extern unsigned char DAT_0005cf5a[];
extern unsigned DAT_0005d8b8, DAT_0005d8bc;
extern unsigned char DAT_0005d681, DAT_0005d682;
extern unsigned char DAT_00056dae, B000758fe_j6;        /* first and last data stub (the stubs are one contiguous block) */

static unsigned clock_;
unsigned FUN_00029cc4(void) { return clock_; }

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{
    return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(&DAT_00056dae, &B000758fe_j6 + 2, ex, n);
}

static const unsigned short flv[] = { 0, 0x80, 0x40, 0x4000, 0x2000, 0x0001, 0x8000, 0x1000, 0x800, 0x400, 0xf240, 0x0200, 0x8240 };

int main(void)
{
    int a, b, c, d, n, k, j, i, r, bad = 0, v; unsigned long crc, h; int cnt[5]; unsigned seed;
    t_check("region m2c0c0.data known", t_region("m2c0c0.data", &dlo, &dhi), 1);
    t_check("region m2c0c0.bss known", t_region("m2c0c0.bss", &blo, &bhi), 1);

    /* FUN_0002c924: member flag words from six values (one of them leaves a slot usable); four calls per combination
       with a pinned rand(); every result must be a member without the dead / gone / paralysed bits (0xf240) */
    { static const unsigned short pick[] = { 0, 0x80, 0x40, 0x4000, 0x1000, 0x2000, 0x200 };
      for (seed = 1; seed <= 3; seed++) {
        crc = 0; cnt[0] = cnt[1] = cnt[2] = cnt[3] = 0; srand(seed * 7);
        for (a = 0; a < 7; a++) for (b = 0; b < 7; b++) for (c = 0; c < 7; c++) for (d = 0; d < 7; d++) {
            B000718e0_iO[0].fl = pick[a]; B000718e0_iO[1].fl = pick[b]; B000718e0_iO[2].fl = pick[c]; B000718e0_iO[3].fl = pick[d];
            for (k = 0; k < 4; k++) if (!(B000718e0_iO[k].fl & 0xf240)) break;
            if (k == 4) continue;                    /* nobody able: the function would not return (second loop has no exit) */
            for (j = 0; j < 4; j++) {
                r = FUN_0002c924(); crc = t_crc_long(crc, r);
                if (r < 0 || r > 3 || (B000718e0_iO[r].fl & 0xf240)) bad++; else cnt[r]++;
            }
        }
        t_line("pick.s%u crc=%08lx picks=%d,%d,%d,%d", seed, crc, cnt[0], cnt[1], cnt[2], cnt[3]);
      } }
    /* a single able member, others unable and 0x80 variants: always that member */
    for (k = 0; k < 4; k++) { for (j = 0; j < 4; j++) B000718e0_iO[j].fl = 0x4000; B000718e0_iO[k].fl = 0; for (j = 0; j < 8; j++) if (FUN_0002c924() != k) bad++; }
    for (j = 0; j < 4; j++) B000718e0_iO[j].fl = 0x80; B000718e0_iO[2].fl = 0x0080;       /* all with 0x80 but none unable: any one */
    t_line("pick.all80 first=%d", FUN_0002c924());

    /* FUN_0002ca2c: seeded random parties, every condition number from -2 to 36 */
    for (n = -2; n <= 36; n++) {
        crc = 0; cnt[0] = cnt[1] = cnt[2] = cnt[3] = cnt[4] = 0;
        for (seed = 0; seed < 60; seed++) {
            unsigned char *rec = (unsigned char *)B000718e0_iO;
            t_seed(1000 + seed * 3 + (seed >> 2));
            for (k = 0; k < 4; k++) {
                struct PC *p = &B000718e0_iO[k];
                memset(p, 0, sizeof *p);
                p->fl = flv[t_rand_n(13)] | (t_rand_n(3) == 0 ? 0x80 : 0);
                p->sex = (unsigned char)t_rand_n(2); p->race = (unsigned char)t_rand_n(6);
                for (j = 0; j < 3; j++) p->cls[j] = (signed char)((int)t_rand_n(7) - 1);
                p->align = (unsigned char)t_rand_n(6);
                for (j = 0; j < 12; j++) p->ab[j] = (unsigned char)(t_rand_n(3) ? 9 + t_rand_n(9) : t_rand_n(19));   /* 9..17 bracket the tests at 10 and 16 */
            }
            h = t_crc(0, rec, sizeof B000718e0_iO);
            r = FUN_0002ca2c(n); crc = t_crc_long(crc, r); cnt[r + 1]++;
            if (h != t_crc(0, rec, sizeof B000718e0_iO)) bad++;                   /* reads only */
            if (r != -1 && (r < 0 || r > 3 || (B000718e0_iO[r].fl & 0xf240))) bad++;
        }
        t_line("cond.%d crc=%08lx none=%d m0=%d m1=%d m2=%d m3=%d", n, crc, cnt[0], cnt[1], cnt[2], cnt[3], cnt[4]);
    }

    /* FUN_0002f3fc: the five bits it looks at in every combination, other bits 0 and set; the four members alike */
    { char s[80]; static const unsigned short bits[5] = { 0x4000, 0x1000, 0x40, 0x800, 0x400 };
      for (v = 0; v < 2; v++) {
        for (n = 0; n < 32; n++) {
            unsigned short w = (unsigned short)(v ? 0xa3bf & ~0x5c40 : 0);
            for (k = 0; k < 5; k++) if (n & (1 << k)) w |= bits[k];
            for (i = 0; i < 4; i++) { memset(B000718e0_iO, 0, sizeof B000718e0_iO); B000718e0_iO[i].fl = w; s[i] = (char)('0' + FUN_0002f3fc(i)); if (FUN_0002f3fc((i + 1) % 4) != 2) bad++; }   /* only member i has the bits: the others show 2 */
            s[4] = 0; t_line("icon.%d.%02x bits=%04x -> %s", v, n, w, s);
        }
      } }

    /* FUN_0002e4a0: timers (2 at +0x10b, 3 at +0x19e per member): zero, expired (<= clock), pending, members gone (0x8000) */
    for (seed = 0; seed < 8; seed++) {
        t_span ex[4 + 8 + 1]; unsigned long before, after, c; int x = 0, changed = 0;
        t_seed(9000 + seed); clock_ = 100 + seed * 10;
        memset(B000718e0_iO, 0x3c, sizeof B000718e0_iO); memset(DAT_0005cf5a, 0, 4);
        for (k = 0; k < 4; k++) {
            B000718e0_iO[k].fl = (unsigned short)(t_rand_n(4) == 0 ? 0x8000 : 0x0040 * t_rand_n(2));
            for (j = 0; j < 2; j++) { static const int off[] = { -1, 0, 1 }; v = (int)clock_ + off[t_rand_n(3)] * (int)t_rand_n(3); if (t_rand_n(4) == 0) v = 0; memcpy((char *)&B000718e0_iO[k] + 0x10b + j * 4, &v, 4); }
            for (j = 0; j < 3; j++) { static const int off[] = { -1, 0, 1 }; v = (int)clock_ + off[t_rand_n(3)] * (int)t_rand_n(3); if (t_rand_n(4) == 0) v = 0; memcpy((char *)&B000718e0_iO[k] + 0x19e + j * 4, &v, 4); }
            ex[x].p = (char *)&B000718e0_iO[k] + 0x10b; ex[x++].n = 8; ex[x].p = (char *)&B000718e0_iO[k] + 0x19e; ex[x++].n = 12;
        }
        ex[x].p = DAT_0005cf5a; ex[x++].n = 4;
        before = snap(ex, x);
        c = t_crc(0, (char *)B000718e0_iO, sizeof B000718e0_iO);
        FUN_0002e4a0();
        after = snap(ex, x); changed = before != after; if (changed) bad++;
        t_line("expire.s%u clock=%u marks=%d%d%d%d crc=%08lx before=%08lx other=%s", seed, clock_, DAT_0005cf5a[0], DAT_0005cf5a[1], DAT_0005cf5a[2], DAT_0005cf5a[3],
               t_crc(0, (char *)B000718e0_iO, sizeof B000718e0_iO), c, changed ? "CHANGED" : "same");
    }

    /* FUN_0002e534: the two party-wide expiry words and the marks 1 -> 2 */
    { static const unsigned wv[] = { 0, 49, 50, 51 }; static const unsigned char mk[] = { 0, 1, 2, 5 };
      for (a = 0; a < 4; a++) for (b = 0; b < 4; b++) for (c = 0; c < 4; c++) for (d = 0; d < 4; d++) {
          t_span ex[4]; unsigned long before, after;
          clock_ = 50; DAT_0005d8b8 = wv[a]; DAT_0005d8bc = wv[b]; DAT_0005d681 = mk[c]; DAT_0005d682 = mk[d];
          ex[0].p = &DAT_0005d8b8; ex[0].n = 4; ex[1].p = &DAT_0005d8bc; ex[1].n = 4; ex[2].p = &DAT_0005d681; ex[2].n = 1; ex[3].p = &DAT_0005d682; ex[3].n = 1;
          before = snap(ex, 4); FUN_0002e534(); after = snap(ex, 4); if (before != after) bad++;
          t_line("guard %u,%u marks %d,%d -> %u,%u marks %d,%d", wv[a], wv[b], mk[c], mk[d], DAT_0005d8b8, DAT_0005d8bc, DAT_0005d681, DAT_0005d682);
      } }
    t_check("property failures", bad, 0);
    return t_done();
}
