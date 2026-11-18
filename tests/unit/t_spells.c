/* Class 1 / 2 unit test with state fixtures, CODE.2 (docs/REFACTOR.md, section 5.5): the spell-slot functions of m13a78
   (spell tables, memorised-spell nibbles), from the unmodified object build/CODE.2/cc/M13A78.OBJ.  The game's own
   constant tables (slots per class row, priest / mage / caster rows, spells per level, ability bonuses) are the object's
   initialised data and are used as they are; the party records B000718e0_iO belong to m2c0c0 and are a data stub set
   by name (random seeded spell books, classes, abilities).
   FUN_00015bdc  build the slot-cap row DAT_00056208[8] for member i (mode 0 priest, 1 mage) from a table row
   FUN_00013a78  clamp the mage nibbles of member i to the row's slots (calls 15bdc);  FUN_00013c04  the priest twin
   FUN_00013de4  reset the priest spell book for a class level;  FUN_00013ea4  reset the book for caster class n
   FUN_000150dc  which class slot of member i casts (mode 0 priest, 1 mage), -1 if none
   FUN_000143f4  count the spells still to be memorised (priest -> *pm, mage -> *pp)
   Per case the property "nothing else changed": CRC of the module's data and bss and of the party records (the only
   data stub these functions reach), without the objects the function may write (the 8 cap bytes, the spell-book area of the member). */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* covers: FUN_00015bdc FUN_00013a78 FUN_00013c04 FUN_00013de4 FUN_00013ea4 FUN_000150dc FUN_000143f4 */
extern void FUN_00015bdc(int mode, int i, int row, unsigned char *tbl), FUN_00013a78(int i, int row), FUN_00013c04(int i, int row),
            FUN_00013de4(int i, int lvl), FUN_00013ea4(int who, int n), FUN_000143f4(int i, int *pm, int *pp);
extern int FUN_000150dc(int mode, int i);
extern struct PC B000718e0_iO[4];
extern unsigned char DAT_00056208[8], DAT_00056210[], DAT_000562b0[], DAT_00056350[];
extern int DAT_00056420[8], DAT_00056440[8];

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{
    return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(B000718e0_iO, B000718e0_iO + 4, ex, n);
}

static void randparty(unsigned seed)
{
    int k, j; struct PC *p; unsigned char *b;
    t_seed(seed); memset(B000718e0_iO, 0, sizeof B000718e0_iO);
    for (k = 0; k < 4; k++) {
        p = &B000718e0_iO[k];
        p->fl = (unsigned short)(t_rand_n(5) == 0 ? 0x4000 : 0); p->lvl[0] = (short)t_rand_n(14);
        p->cls[0] = (signed char)((int)t_rand_n(7) - 1); p->cls[1] = (signed char)((int)t_rand_n(7) - 1); p->cls[2] = (signed char)((int)t_rand_n(7) - 1);
        for (j = 0; j < 12; j++) p->ab[j] = (unsigned char)t_rand_n(20);      /* ability scores index the bonus tables: 0..19 */
        b = (unsigned char *)p->mage;
        for (j = 0; j < 160; j++) b[j] = (unsigned char)(t_rand_n(4) == 0 ? 0xff : (t_rand_n(3) ? (t_rand_n(4) | t_rand_n(4) << 4) : t_rand()));
    }
}

int main(void)
{
    int mode, i, row, tb, c0, k, j, lv, bad = 0, n, changed, pm, pp, mm, r; unsigned seed; unsigned long crc, before, after; int d[4][2]; t_span ex[3];
    unsigned char *tbls[3]; char w[120];
    tbls[0] = DAT_00056210; tbls[1] = DAT_000562b0; tbls[2] = DAT_00056350;
    t_check("region m13a78.data known", t_region("m13a78.data", &dlo, &dhi), 1);
    t_check("region m13a78.bss known", t_region("m13a78.bss", &blo, &bhi), 1);

    /* FUN_00015bdc: both modes, the three row tables, rows 0..19, first class 1 or not, ability scores 0..19 (sampled) */
    for (mode = 0; mode < 2; mode++) for (tb = 0; tb < 3; tb++) {
        crc = 0; changed = 0;
        for (c0 = -1; c0 <= 4; c0++) for (seed = 0; seed < 6; seed++) for (row = 0; row < 20; row++) {
            randparty(100 + seed + 6 * c0); B000718e0_iO[1].cls[0] = (signed char)c0;
            if (seed == 0) { B000718e0_iO[1].ab[6] = 0; B000718e0_iO[1].ab[8] = 0; }
            ex[0].p = DAT_00056208; ex[0].n = 8; before = snap(ex, 1);
            memset(DAT_00056208, 0x99, 8); FUN_00015bdc(mode, 1, row, tbls[tb]);
            after = snap(ex, 1); if (before != after) { changed++; bad++; }
            crc = t_crc(crc, DAT_00056208, 8);
        }
        t_line("slots.mode%d.tbl%d crc=%08lx first=%02x%02x%02x%02x%02x%02x%02x%02x others=%s", mode, tb, crc, DAT_00056208[0], DAT_00056208[1], DAT_00056208[2], DAT_00056208[3], DAT_00056208[4], DAT_00056208[5], DAT_00056208[6], DAT_00056208[7], changed ? "CHANGED" : "same");
    }

    /* FUN_00013a78 (mage) and FUN_00013c04 (priest): clamp the memorised / prepared nibbles; rows 1..20, member 0..3 */
    for (n = 0; n < 2; n++) {
        for (seed = 0; seed < 6; seed++) {
            crc = 0; changed = 0;
            for (i = 0; i < 4; i++) for (row = 1; row <= 20; row++) {
                randparty(300 + seed + 6 * n); B000718e0_iO[i].cls[0] = (signed char)((row + i) % 3 == 0 ? 1 : (row % 5));
                ex[0].p = DAT_00056208; ex[0].n = 8;
                ex[1].p = (char *)&B000718e0_iO[i] + 0x6a; ex[1].n = 160;             /* mage and priest nibbles of the member */
                before = snap(ex, 2);
                if (n == 0) FUN_00013a78(i, row); else FUN_00013c04(i, row);
                after = snap(ex, 2); if (before != after) { changed++; bad++; }
                crc = t_crc(crc, DAT_00056208, 8); crc = t_crc(crc, (char *)B000718e0_iO[i].mage, 160);
            }
            t_line("%s.s%u crc=%08lx others=%s", n ? "clampp" : "clampm", seed, crc, changed ? "CHANGED" : "same");
        }
    }
    /* the nibble clamps do not grow: memorised and prepared never exceed their cap sums (property over the same runs) */
    for (seed = 0; seed < 4; seed++) {
        unsigned char *b; int lo, hi, tot_ok = 1;
        randparty(700 + seed); FUN_00013a78(2, 1 + (int)seed * 6);
        b = (unsigned char *)B000718e0_iO[2].mage;
        for (lv = 0; lv < 8; lv++) { lo = hi = 0; for (k = 0; k < DAT_00056440[lv]; k++) { if ((b[lv * 10 + k] & 15) == 15) continue; lo += b[lv * 10 + k] & 15; hi += b[lv * 10 + k] >> 4; }
            if (lo > DAT_00056208[lv] || hi > DAT_00056208[lv]) tot_ok = 0; }
        t_prop("mage clamp: memorised and prepared sums within the cap", tot_ok);
    }

    /* FUN_00013de4 / FUN_00013ea4: reset the books; every class row 1..20, every member, several random books */
    for (n = 0; n < 2; n++) for (seed = 0; seed < 3; seed++) {
        crc = 0; changed = 0;
        for (i = 0; i < 4; i += 3) for (lv = 1; lv <= 20; lv++) {
            randparty(900 + seed + 3 * n);
            ex[0].p = (char *)&B000718e0_iO[i] + 0x6a; ex[0].n = 160;
            before = snap(ex, 1);
            if (n == 0) FUN_00013de4(i, lv); else FUN_00013ea4(i, lv);
            after = snap(ex, 1); if (before != after) { changed++; bad++; }
            crc = t_crc(crc, (char *)B000718e0_iO[i].mage, 160);
        }
        t_line("%s.s%u crc=%08lx others=%s", n ? "resetc" : "resetp", seed, crc, changed ? "CHANGED" : "same");
    }
    /* one reset, shown: the priest book of an all-0xff member and of an all-zero member at class level 1 and 10 */
    for (n = 0; n < 4; n++) {
        memset(B000718e0_iO, (n & 1) ? 0xff : 0, sizeof B000718e0_iO);
        FUN_00013de4(1, n < 2 ? 1 : 10); w[0] = 0; for (k = 0; k < 8; k++) sprintf(w + strlen(w), "%02x%02x ", ((unsigned char *)B000718e0_iO[1].priest)[k * 10], ((unsigned char *)B000718e0_iO[1].priest)[k * 10 + 1]);
        t_line("resetp.shown%d %s", n, w);
        memset(B000718e0_iO, (n & 1) ? 0xff : 0, sizeof B000718e0_iO);
        FUN_00013ea4(1, n < 2 ? 2 : 4); w[0] = 0; for (k = 0; k < 8; k++) sprintf(w + strlen(w), "%02x%02x ", ((unsigned char *)B000718e0_iO[1].priest)[k * 10], ((unsigned char *)B000718e0_iO[1].priest)[k * 10 + 1]);
        t_line("resetc.shown%d %s", n, w);
    }

    /* FUN_000150dc: exhaustive over the state word (bits of 0xf240 singly), the three class slots and the first level */
    for (mode = 0; mode < 2; mode++) {
        static const unsigned short fl[] = { 0, 0x80, 0x40, 0x200, 0x1000, 0x2000, 0x4000, 0x8000, 0xf240 };
        static const signed char cv[] = { -1, 0, 1, 2, 3, 4, 5 };
        static const int lv0[] = { 0, 8, 9, 10, 300 };
        crc = 0; mm = 0;
        for (n = 0; n < 9; n++) for (i = 0; i < 7; i++) for (j = 0; j < 7; j++) for (k = 0; k < 7; k++) for (lv = 0; lv < 5; lv++) {
            memset(B000718e0_iO, 0, sizeof B000718e0_iO);
            B000718e0_iO[2].fl = fl[n]; B000718e0_iO[2].cls[0] = cv[i]; B000718e0_iO[2].cls[1] = cv[j]; B000718e0_iO[2].cls[2] = cv[k]; B000718e0_iO[2].lvl[0] = (short)lv0[lv];
            r = FUN_000150dc(mode, 2); crc = t_crc_long(crc, r); if (r >= 0) mm++;
            if (r < -1 || r > 2) bad++;
        }
        t_line("caster.mode%d crc=%08lx casters=%d", mode, crc, mm);
    }

    /* FUN_000143f4: remaining spells to memorise; random books and classes, random starting counts */
    for (seed = 0; seed < 8; seed++) {
        crc = 0; changed = 0;
        for (i = 0; i < 4; i++) {
            randparty(1200 + seed); if (seed & 1) B000718e0_iO[i].fl = 0;
            pm = (int)seed * 5; pp = 100 + (int)seed;
            ex[0].p = &pm; ex[0].n = sizeof pm; ex[1].p = &pp; ex[1].n = sizeof pp;
            before = snap(ex, 0);      /* the counters are the caller's locals, not state */
            FUN_000143f4(i, &pm, &pp);
            after = snap(ex, 0); if (before != after) { changed++; bad++; }
            crc = t_crc_long(crc, pm); crc = t_crc_long(crc, pp);
            d[i][0] = pm - (int)seed * 5; d[i][1] = pp - 100 - (int)seed;
        }
        t_line("tomem.s%u crc=%08lx delta(pm,pp) %d,%d %d,%d %d,%d %d,%d", seed, crc, d[0][0], d[0][1], d[1][0], d[1][1], d[2][0], d[2][1], d[3][0], d[3][1]);
    }
    t_check("property failures", bad, 0);
    return t_done();
}
