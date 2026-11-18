/* Characterisation test of the item rules of CODE.2's m33df0 (docs/REFACTOR.md, section 5.5): which items a party
   member may use / wield / swap, from the unmodified object build/CODE2/cc/M33DF0.OBJ.  Everything the module imports
   and the driver does not define is a generated stub (a call into it fails the test).
   Fixture: the party records B000718e0_iO, the level header B00075618_b1 (solo flag, door / entity counts), the item
   table (B000755d8_aw points at the driver's own table of 0x41-byte records filled by the seeded generator, with random
   records in front of it because item -1 is read as record -1), the door list B00072238_dL, the entity list
   B00064d80_ay and the cell flags B000698e0_b7 are data stubs of OTHER modules that the driver sets by name.
   Callees outside the module are fakes that log their arguments: the quest flag setter FUN_0002c124, the panel
   functions FUN_0001f218 / FUN_0001f238.
   Per group of cases: the predicates are pure - the CRC of the whole fixture (party, header, table) must be the same
   before and after the group ("nothing else changed"); the state-changing functions (FUN_000356c4, FUN_00035cac)
   print what they changed and the CRC of the rest.  Results are a CRC of the sequence plus a histogram, so a changed
   result in any single case shows.  Not asserted: what the rules should be (see the notes in the report). */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
/* covers: FUN_00033e1c FUN_00033e58 FUN_00033eac FUN_00033ee4 FUN_00033f34 FUN_00033f50 FUN_00033fc4 FUN_00034060 FUN_000340a8 FUN_000343e0 FUN_00034478 FUN_000356c4 FUN_00035cac */

extern int FUN_00033e1c(int), FUN_00033e58(unsigned), FUN_00033eac(int, int), FUN_00033ee4(int), FUN_00033f34(unsigned);
extern int FUN_00033f50(int), FUN_00033fc4(int), FUN_00034060(unsigned), FUN_000340a8(int, int, int *), FUN_000343e0(int, int), FUN_00034478(int, int);
extern void FUN_000356c4(void), FUN_00035cac(int, int, int);
extern struct PC B000718e0_iO[4];
extern unsigned char B00072238_dL[9900], B00064d80_ay[2200], DAT_0005cf5a[8];
extern unsigned short B000698e0_b7[16384];

#define NIT 0x150
#define PAD 8
static unsigned char tab_[(NIT + PAD) * 0x41];
#define TAB (tab_ + PAD * 0x41)

/* fakes */
static char flog[600];
void FUN_0002c124(int q) { sprintf(flog + strlen(flog), " q%x", q); }
unsigned char FUN_0001f218(int a, int b) { sprintf(flog + strlen(flog), " g(%d,%d)", a, b); return (unsigned char)(a * 16 + b + 1); }
void FUN_0001f238(int a, int b, int c) { sprintf(flog + strlen(flog), " p(%d,%d,%d)", a, b, c); }

static const int POOL[] = { -1, 0, 1, 0x26, 0x27, 0x28, 0x29, 0x2b, 0x2e, 0x2f, 0x30, 0x31, 0x41, 0x57, 0x59, 0x5a, 0x5b, 0x68, 0x7d, 0x7e, 0x80, 0x86, 0x87,
                            0x9f, 0xa6, 0xa7, 0xb0, 0xc9, 0xca, 0xd0, 0xe4, 0xe5, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd, 0xfe, 0xff, 0x102, 0x103, 0x12c, 0x12d, 0x12e };
#define NPOOL (sizeof POOL / sizeof POOL[0])
static const int FLS[] = { 0, 0x40, 0x200, 0x1000, 0x3fff, 0x4000, 0x7240, 0x8000, 0xd040, 0xffff };
static const int LVS[] = { 0, 1, 9, 10, 11, 20 };
static const int CVS[] = { -1, 0, 1, 2, 3, 4, 5 };

static unsigned long state_crc(void)
{
    unsigned long c = t_crc(0, B000718e0_iO, sizeof B000718e0_iO);
    c = t_crc(c, &B00075618_b1, sizeof B00075618_b1);
    return t_crc(c, tab_, sizeof tab_);
}
static struct PC sh_p[4]; static struct LEV sh_h;
static void snap(void) { memcpy(sh_p, B000718e0_iO, sizeof sh_p); memcpy(&sh_h, &B00075618_b1, sizeof sh_h); }
static int moved(void) { return memcmp(sh_p, B000718e0_iO, sizeof sh_p) || memcmp(&sh_h, &B00075618_b1, sizeof sh_h); }
static unsigned long tab0;
#define TABOK() (t_crc(0, tab_, sizeof tab_) == tab0)
static int pick(void) { return POOL[t_rand_n(NPOOL)]; }

static void fixture(unsigned long seed)
{
    int k, i; struct ITEM *it;
    t_seed(seed);
    memset(B000718e0_iO, 0, sizeof B000718e0_iO); memset(&B00075618_b1, 0, sizeof B00075618_b1);
    for (k = 0; k < (int)sizeof tab_; k++) tab_[k] = (unsigned char)t_rand();
    for (k = -PAD; k < NIT; k++) {                       /* bytes the rules read: class, weight, kind bits */
        it = (struct ITEM *)(TAB + k * 0x41);
        it->cls = (unsigned char)(t_rand_n(4) ? t_rand_n(17) : 9 + t_rand_n(7)); it->wt = (unsigned char)t_rand_n(4);
        it->kind = t_rand_n(4);
    }
    B000755d8_aw = (struct IT *)TAB; tab0 = t_crc(0, tab_, sizeof tab_);
    B00075618_b1.solo = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
    for (i = 0; i < 4; i++) {
        struct PC *p = &B000718e0_iO[i];
        p->fl = (unsigned short)FLS[t_rand_n(10)];
        for (k = 0; k < 3; k++) { p->cls[k] = (signed char)CVS[t_rand_n(7)]; p->lvl[k] = (short)LVS[t_rand_n(6)]; }
        for (k = 0; k < 21; k++) p->inv[k] = (short)pick();
        p->r10b[0] = (int)t_rand_n(3) == 0; p->r10b[1] = (int)t_rand_n(3) == 0;
    }
}

int main(void)
{
    int k, n, a, b, i, seed, cases, hist[8]; unsigned long c, s0; int kind;
    int ex = 0;
    t_stub_counting = 0;
    t_check("sizeof(struct ITEM)", sizeof(struct ITEM), 0x41);
    t_check("sizeof(struct PC)", sizeof(struct PC), 0x248);

    /* 33ee4 / 33f34: exhaustive over the item numbers */
    c = 0; n = 0; for (k = -2; k < 0x240; k++) { a = FUN_00033ee4(k); c = t_crc_long(c, a); n += a; }
    c = t_crc_long(c, FUN_00033ee4(0x10000)); c = t_crc_long(c, FUN_00033ee4(0x7fffffff));
    t_line("special.33ee4 crc=%08lx hits=%d", c, n);
    c = 0; n = 0; for (k = -2; k < 0x240; k++) { a = FUN_00033f34((unsigned)k); c = t_crc_long(c, a); n += a; }
    t_line("range.33f34 crc=%08lx hits=%d", c, n);
    t_line("range.33f34 edges %d %d %d %d", FUN_00033f34(0x7d), FUN_00033f34(0x7e), FUN_00033f34(0x86), FUN_00033f34(0x87));
    c = 0; n = 0; for (k = -2; k < 0x240; k++) { a = FUN_00034060((unsigned)k); c = t_crc_long(c, a); n += a; }
    t_line("monk.34060 crc=%08lx hits=%d", c, n);

    /* table driven: the item class byte decides; two tables */
    for (seed = 1; seed <= 2; seed++) {
        fixture(seed * 77); s0 = state_crc();
        c = 0; n = 0; for (k = -2; k < NIT; k++) { a = FUN_00033e58((unsigned)k); c = t_crc_long(c, a); n += a; }
        t_line("wield.s%d.33e58 crc=%08lx hits=%d", seed, c, n);
        c = 0; n = 0; for (k = -2; k < NIT; k++) { a = FUN_00033f50(k); c = t_crc_long(c, a); n += a; }
        t_line("thrown.s%d.33f50 crc=%08lx hits=%d", seed, c, n);
        c = 0; n = 0; for (k = -2; k < NIT; k++) { a = FUN_00033fc4(k); c = t_crc_long(c, a); n += a; }
        t_line("nothrow.s%d.33fc4 crc=%08lx hits=%d", seed, c, n);
        t_check("pure predicates changed nothing", state_crc() == s0, 1);
    }

    /* 33eac: class membership; exhaustive over the class triples and v */
    fixture(5); s0 = state_crc(); c = 0; n = 0;
    for (a = 0; a < 7; a++) for (b = 0; b < 7; b++) for (i = 0; i < 7; i++) for (k = -2; k < 8; k++) {
        B000718e0_iO[(a + b + i) & 3].cls[0] = (signed char)CVS[a]; B000718e0_iO[(a + b + i) & 3].cls[1] = (signed char)CVS[b]; B000718e0_iO[(a + b + i) & 3].cls[2] = (signed char)CVS[i];
        snap(); cases = FUN_00033eac((a + b + i) & 3, k); c = t_crc_long(c, cases); n += cases;
        if (moved()) ex++;
    }
    t_line("class.33eac crc=%08lx hits=%d", c, n);
    t_check("33eac changed nothing", ex, 0);

    /* 33e1c: solo flag x n x the first two members' state words */
    ex = 0; c = 0; n = 0; fixture(6);
    for (a = 0; a < 3; a++) for (b = 0; b < 6; b++) for (i = 0; i < 10; i++) for (k = 0; k < 10; k++) {
        B00075618_b1.solo = (unsigned char)(a == 0 ? 0xff : a == 1 ? 0 : 1); B000718e0_iO[0].fl = (unsigned short)FLS[i]; B000718e0_iO[1].fl = (unsigned short)FLS[k];
        snap(); cases = FUN_00033e1c(b - 1); c = t_crc_long(c, cases); n += cases; if (moved()) ex++;
    }
    t_line("standing.33e1c crc=%08lx ones=%d of %d", c, n, 3 * 6 * 100);
    t_check("33e1c changed nothing", ex, 0);

    /* (the item table is checked at the end of each group below) */
    /* 340a8: may member p use item it (also the kind it reports); table-driven over the pool, seeded party */
    for (seed = 1; seed <= 3; seed++) {
        fixture(seed * 1001); s0 = state_crc(); c = 0; cases = 0; memset(hist, 0, sizeof hist);
        for (n = 0; n < 1500; n++) {
            int p = t_rand_n(4), it = t_rand_n(3) ? pick() : (int)t_rand_n(NIT);
            struct PC *pc = &B000718e0_iO[p];
            for (k = 0; k < 3; k++) { pc->cls[k] = (signed char)CVS[t_rand_n(7)]; pc->lvl[k] = (short)LVS[t_rand_n(6)]; }
            pc->fl = (unsigned short)FLS[t_rand_n(10)]; B00075618_b1.solo = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
            kind = 0x5a5a; snap(); a = FUN_000340a8(p, it, &kind);
            if (moved()) ex++;
            c = t_crc_long(t_crc_long(c, a), kind); hist[(a ? 1 : 0) + 2 * (kind == 1 ? 1 : kind == 0 ? 0 : 2)]++; if (a != 0 && a != 1) hist[6]++;
        }
        if (!TABOK()) ex++;
        t_line("use.s%d.340a8 crc=%08lx ok0k0=%d ok1k0=%d ok0k1=%d ok1k1=%d other_kind=%d other_ok=%d", seed, c, hist[0], hist[1], hist[2], hist[3], hist[4] + hist[5], hist[6]);
    }
    t_check("340a8 changed nothing (except the state it is given)", ex, 0);


    /* 340a8 structured: every class triple (6 values) x the items of each rule x solo flag x the table's class / kind
       bits of the item (class 10 / 0; kind bits 2 / 0) for a member of the pair that decides the solo rule */
    {
        static const int WI[] = { 0x26, 0x2e, 0x30, 0x31, 0x5b, 0x7e, 0x86, 0xa6, 0xa7, 0xc9, 0xca, 0xe4, 0xe5, 0x12d, -1 };
        static const int CV6[] = { -1, 0, 1, 3, 4, 5 };
        int x, y, z, w, t, f, so, lv, r, kk; unsigned long cc = 0; int h0 = 0, h1 = 0;
        fixture(999); B000718e0_iO[0].fl = 0; B000718e0_iO[1].fl = 0x8000; ex = 0;
        for (x = 0; x < 6; x++) for (y = 0; y < 6; y++) for (z = 0; z < 6; z++) for (w = 0; w < (int)(sizeof WI / sizeof WI[0]); w++)
            for (t = 0; t < 2; t++) for (f = 0; f < 2; f++) for (so = 0; so < 2; so++) for (lv = 0; lv < 2; lv++) {
                struct ITEM *it = (struct ITEM *)(TAB + (WI[w] < 0 ? -1 : WI[w]) * 0x41); int pp = (so == 0) ? 0 : 2;
                it->cls = (unsigned char)(t ? 10 : 0); it->kind = f ? 2 : 0; B00075618_b1.solo = (unsigned char)(so == 0 ? 0xff : 0);
                if (so) { B000718e0_iO[0].fl = 0x8000; B000718e0_iO[1].fl = 0x8000; } else { B000718e0_iO[0].fl = 0; B000718e0_iO[1].fl = 0x8000; }
                B000718e0_iO[pp].cls[0] = (signed char)CV6[x]; B000718e0_iO[pp].cls[1] = (signed char)CV6[y]; B000718e0_iO[pp].cls[2] = (signed char)CV6[z];
                B000718e0_iO[pp].lvl[0] = (short)(lv ? 10 : 9); B000718e0_iO[pp].lvl[1] = (short)(lv ? 9 : 10); B000718e0_iO[pp].lvl[2] = (short)(lv ? 10 : 1);
                if (so == 0 && pp == 0) { B00075618_b1.solo = 0xff; pp = 2; B000718e0_iO[2] = B000718e0_iO[0]; }
                kk = 0x5a; snap(); r = FUN_000340a8(pp, WI[w], &kk); if (moved()) ex++;
                cc = t_crc_long(t_crc_long(cc, r), kk); if (r) h1++; else h0++;
            }
        t_line("usex.340a8 crc=%08lx ok0=%d ok1=%d", cc, h0, h1);
        t_check("340a8 structured changed nothing", ex, 0);
    }

    /* 343e0: may member i change the item in equipment slot k */
    for (seed = 1; seed <= 2; seed++) {
        fixture(seed * 313); c = 0; memset(hist, 0, sizeof hist);
        for (n = 0; n < 800; n++) {
            int p = t_rand_n(4), sl = t_rand_n(7);
            B000718e0_iO[0].fl = (unsigned short)FLS[t_rand_n(10)]; B000718e0_iO[1].fl = (unsigned short)FLS[t_rand_n(10)];
            B00075618_b1.solo = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
            *(short *)((char *)&B000718e0_iO[p] + 0x5c + sl * 2) = (short)pick();
            snap(); a = FUN_000343e0(p, sl); if (moved()) ex++;
            c = t_crc_long(c, a); hist[a & 7]++;
        }
        if (!TABOK()) ex++;
        t_line("slot.s%d.343e0 crc=%08lx zero=%d one=%d other=%d", seed, c, hist[0], hist[1], 800 - hist[0] - hist[1]);
    }
    t_check("343e0 changed nothing", ex, 0);

    /* 34478: may the member use the hand (0 left, 1 right); the pair of items in the hands is the interesting input */
    for (seed = 1; seed <= 6; seed++) {
        fixture(seed * 4001); c = 0; memset(hist, 0, sizeof hist);
        for (n = 0; n < 2000; n++) {
            int p = t_rand_n(4), h = t_rand_n(2);
            struct PC *pc = &B000718e0_iO[p];
            for (k = 0; k < 3; k++) { pc->cls[k] = (signed char)CVS[t_rand_n(7)]; pc->lvl[k] = (short)LVS[t_rand_n(6)]; }
            pc->fl = (unsigned short)(t_rand_n(3) ? 0 : FLS[t_rand_n(10)]); pc->r10b[0] = t_rand_n(8) == 0; pc->r10b[1] = t_rand_n(8) == 0;
            pc->inv[14] = (short)pick(); pc->inv[15] = t_rand_n(5) == 0 ? pc->inv[14] : (short)pick();
            B000718e0_iO[0].fl = (unsigned short)FLS[t_rand_n(10)]; B000718e0_iO[1].fl = (unsigned short)FLS[t_rand_n(10)];
            B00075618_b1.solo = (unsigned char)(t_rand_n(2) ? 0xff : t_rand_n(3));
            snap(); a = FUN_00034478(p, h); if (moved()) ex++;
            c = t_crc_long(c, a); hist[a & 7]++;
        }
        if (!TABOK()) ex++;
        t_line("hand.s%d.34478 crc=%08lx zero=%d one=%d other=%d", seed, c, hist[0], hist[1], 2000 - hist[0] - hist[1]);
    }
    t_check("34478 changed nothing", ex, 0);
    /* hand other than 0 / 1: the result variable is not set (kept as found: the return value is whatever the register held) */

    /* 356c4: remove the 0x9b door whose cell flag is set, update the entities */
    for (seed = 1; seed <= 24; seed++) {
        unsigned char ids[] = { 0x29, 0x2a, 0x2c, 0x2b, 0x10 }; unsigned long dcrc, ecrc, mcrc, hcrc, pcrc;
        t_seed(seed * 91); memset(B00072238_dL, 0, sizeof B00072238_dL); memset(B00064d80_ay, 0, sizeof B00064d80_ay); memset(B000698e0_b7, 0, 2 * 64);
        memset(B000718e0_iO, 0x33, sizeof B000718e0_iO); memset(&B00075618_b1, 0, sizeof B00075618_b1);
        B00075618_b1.ndoor = (short)(1 + seed % 7); B00075618_b1.nent = (short)(seed % 6 + 1); B00075618_b1.w = 8;
        for (k = 0; k < 7; k++) {
            *(unsigned short *)(B00072238_dL + k * 0x16 + 14) = (unsigned short)(t_rand_n(3) ? 0x9b : 0x9c);
            *(unsigned short *)(B00072238_dL + k * 0x16 + 12) = (unsigned short)t_rand_n(32); B00072238_dL[k * 0x16 + 3] = (unsigned char)(k + 1);
        }
        for (k = 0; k < 32; k++) *(unsigned short *)((char *)B000698e0_b7 + k * 2) = (unsigned short)(t_rand_n(3) ? (t_rand() & 0xffff) | (t_rand_n(3) ? 0x40 : 0) : 0);
        for (k = 0; k < 6; k++) { *(int *)(B00064d80_ay + k * 0x16 + 11) = (int)(t_rand() & 0xffffff); *(unsigned short *)(B00064d80_ay + k * 0x16 + 14) = ids[(k + seed) % 5]; }
        pcrc = t_crc(0, B000718e0_iO, sizeof B000718e0_iO);
        flog[0] = 0; dcrc = t_crc(0, B00072238_dL, 7 * 0x16); ecrc = t_crc(0, B00064d80_ay, 6 * 0x16); mcrc = t_crc(0, B000698e0_b7, 64);
        hcrc = t_crc(0, &B00075618_b1, sizeof B00075618_b1);
        FUN_000356c4();
        t_line("door.s%d ndoor=%d nent=%d kinds=%04x,%04x,%04x,%04x,%04x,%04x,%04x dir=%03x,%03x,%03x,%03x,%03x,%03x ent=%08x,%08x,%08x,%08x,%08x,%08x doors=%s ents=%s cells=%s hdr=%s party=%s flog=%s dcrc=%08lx ecrc=%08lx", seed, B00075618_b1.ndoor, B00075618_b1.nent,
               *(unsigned short *)(B00072238_dL + 14), *(unsigned short *)(B00072238_dL + 14 + 0x16), *(unsigned short *)(B00072238_dL + 14 + 0x2c), *(unsigned short *)(B00072238_dL + 14 + 0x42), *(unsigned short *)(B00072238_dL + 14 + 0x58), *(unsigned short *)(B00072238_dL + 14 + 0x6e), *(unsigned short *)(B00072238_dL + 14 + 0x84),
               B00072238_dL[3], B00072238_dL[3 + 0x16], B00072238_dL[3 + 0x2c], B00072238_dL[3 + 0x42], B00072238_dL[3 + 0x58], B00072238_dL[3 + 0x6e],
               *(int *)(B00064d80_ay + 11), *(int *)(B00064d80_ay + 11 + 0x16), *(int *)(B00064d80_ay + 11 + 0x2c), *(int *)(B00064d80_ay + 11 + 0x42), *(int *)(B00064d80_ay + 11 + 0x58), *(int *)(B00064d80_ay + 11 + 0x6e),
               dcrc == t_crc(0, B00072238_dL, 7 * 0x16) ? "same" : "CHANGED", ecrc == t_crc(0, B00064d80_ay, 6 * 0x16) ? "same" : "CHANGED", mcrc == t_crc(0, B000698e0_b7, 64) ? "same" : "CHANGED",
               hcrc == t_crc(0, &B00075618_b1, sizeof B00075618_b1) ? "same" : "CHANGED", pcrc == t_crc(0, B000718e0_iO, sizeof B000718e0_iO) ? "same" : "CHANGED", flog[0] ? flog : "-",
               t_crc(0, B00072238_dL, 7 * 0x16), t_crc(0, B00064d80_ay, 6 * 0x16));
    }

    /* 35cac: move an item from the pack (slots 0..11) into equipment slot */
    for (seed = 1; seed <= 10; seed++) {
        int who = seed & 3, slot = seed % 7, item = (seed & 1) ? 50 + seed : -5; unsigned long before, after; struct PC *pc = &B000718e0_iO[who]; unsigned char dirty0;
        fixture(seed * 17); for (k = 0; k < 21; k++) pc->inv[k] = (short)(100 + k);
        if (seed <= 8) pc->inv[seed % 12] = (short)item;
        if (seed == 9) { pc->inv[3] = 77; pc->inv[9] = 77; item = 77; }
        if (seed == 10) item = 120;                          /* item in the equipment area only: not found */
        memset(DAT_0005cf5a, 0, 8); flog[0] = 0; before = state_crc(); dirty0 = DAT_0005cf5a[who];
        FUN_00035cac(who, slot, item); after = state_crc();
        t_line("equip.s%d who=%d slot=%d item=%d inv=%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d eq=%d dirty=%d>%d%s state=%s", seed, who, slot, item, pc->inv[0], pc->inv[1], pc->inv[2], pc->inv[3], pc->inv[4], pc->inv[5],
               pc->inv[6], pc->inv[7], pc->inv[8], pc->inv[9], pc->inv[10], pc->inv[11], pc->inv[14 + slot], dirty0, DAT_0005cf5a[who], flog, before == after ? "same" : "CHANGED");
    }
    return t_done();
}
