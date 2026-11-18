/* Class 1 / 2 unit test of the item rules and inventory module m1eee0 of CODE.2 (docs/REFACTOR.md, section 5.5), from the
   unmodified object build/CODE2/cc/M1EEE0.OBJ.  The module owns the container-type table DAT_00057330 (62 rows of 10 bytes
   with the slot arrays behind it), the experience-band table DAT_00057e8c, the armour-class table DAT_00056fb0 and the
   open-container flags; the state it reads lives in other modules and is set by name: the party records B000718e0_iO
   (4 x 0x248 bytes), the item table behind the pointer B000755d8_aw (0x41 bytes per item; the driver supplies a synthetic
   340-item table made by the seeded generator - no game data), the item in the hand DAT_00058600.  Callees in other
   modules (FUN_0002a344 set the hand item, FUN_000391b0 a sound / draw request) are fakes that record their arguments.
   Container recursion: the driver fills the slot arrays so that a container of type t holds only containers of a higher
   type (the original data has no cycle; a cycle would not terminate).
   Every mutating case restores the module's data afterwards and prints what changed ("nothing else changed" is a property:
   the changes lie in the slot arrays, the container flag bytes or the inventory / flag words named per function).
   Findings recorded here, not asserted:
   - FUN_0001f540 does not stop after removing an item that sits directly in a slot: it goes on and removes every further
     copy in the same member's slots and in the later members' slots (the "return" is only on the container path);
   - FUN_00021404 subtracts ITEMS[t].wt where t is the container TYPE number (an index into the item table), not the item;
   - FUN_0001f238 / FUN_0001f290 do not check the bit number (val << bit with val outside 0..1 spills into higher bits);
   - FUN_0001fe44 / FUN_0001fde4 index the experience-band table with class - 2 (+ band) without a bounds check. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* covers: FUN_0001eee0 FUN_0001ef14 FUN_0001ef34 FUN_0001ef70 FUN_0001f168 FUN_0001f218 FUN_0001f238 FUN_0001f274 FUN_0001f290 FUN_0001f2b4 FUN_0001f2d4 FUN_0001f368 FUN_0001f390 FUN_0001f40c FUN_0001f4b0 FUN_0001f540 FUN_0001f5f8 FUN_0001fd84 FUN_0001fde4 FUN_0001fe44 FUN_000213ac FUN_00021404 FUN_00021c20 FUN_0002202c FUN_00022098 FUN_000220bc FUN_00022128 */

extern int FUN_0001eee0(int), FUN_0001ef14(int), FUN_0001ef34(int), FUN_0001ef70(int), FUN_0001f168(int), FUN_0001f2b4(int);
extern int FUN_0001f2d4(int, int), FUN_0001f368(int), FUN_0001f390(short, short), FUN_0001f40c(short, short), FUN_0001f4b0(short);
extern int FUN_0001f5f8(int), FUN_0001fd84(int), FUN_0001fde4(int), FUN_0001fe44(int), FUN_000213ac(unsigned, int);
extern int FUN_00021404(int, int, int, int), FUN_00021c20(int), FUN_0002202c(int, int), FUN_00022098(int), FUN_00022128(int);
extern unsigned char FUN_0001f218(int, int), FUN_0001f274(int, int);
extern void FUN_0001f238(int, int, int), FUN_0001f290(int, int, int), FUN_0001f540(int), FUN_000220bc(int, int, int);

extern struct PC B000718e0_iO[4];
extern unsigned char *B000755d8_aw;
extern short DAT_00058600;
extern int DAT_0005c050;
extern struct CONT DAT_00057330[];

#define NITEMS 340
#define ITSZ 0x41
static unsigned char itemtab[NITEMS * ITSZ];
#define IT(n) (itemtab + (n) * ITSZ)

/* fakes of callees in other modules */
static int hand_calls, hand_arg, snd_calls, snd_arg;
void FUN_0002a344(short v, unsigned char f) { hand_calls++; hand_arg = v; DAT_00058600 = v; (void)f; }
void FUN_000391b0(unsigned char v) { snd_calls++; snd_arg = v; }

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned char dsave[0x1300], dorig[0x1300], pcsave[sizeof B000718e0_iO];

static void mk_items(unsigned long seed)
{
    int n, k;
    t_seed(seed);
    memset(itemtab, 0, sizeof itemtab);
    for (n = 0; n < NITEMS; n++) {
        unsigned char *p = IT(n);
        for (k = 0; k < ITSZ; k++) p[k] = (unsigned char)t_rand_n(256);
        p[0x2f] = (unsigned char)(t_rand_n(5) == 0 ? 1 : t_rand_n(16));               /* class; 1 = container */
        p[0x30] = (unsigned char)(t_rand_n(4) == 0 ? t_rand_n(120) : t_rand_n(7));    /* weight */
        p[0x31] = p[0x2f] == 1 ? (unsigned char)t_rand_n(62) : (unsigned char)t_rand_n(256);   /* container type / charges */
        p[0x35] = (unsigned char)((p[0x35] & 0xfc) | t_rand_n(3));                      /* kind (low two bits) */
        p[0x37] = (unsigned char)(t_rand_n(3) == 0 ? 0 : t_rand_n(8));                  /* enchantment / bonus byte */
        p[0x34] = (unsigned char)(t_rand_n(3) == 0 ? t_rand_n(256) : t_rand_n(9));      /* base armour value (signed) */
    }
    IT(0x50)[0x2f] = 1; IT(0x50)[0x31] = 20;                                             /* item 0x50: container type 0x14 */
    B000755d8_aw = itemtab;
}

/* fill the slot arrays of all 62 container types: a container of type t holds only containers of a higher type */
static void mk_slots(unsigned long seed, unsigned dens)
{
    int t, k, n, tries;
    t_seed(seed);
    for (t = 0; t < 62; t++) {
        short *p = DAT_00057330[t].slots;
        for (k = 0; k < DAT_00057330[t].n; k++) {
            p[k] = -1;
            if (t_rand_n(100) >= dens) continue;
            for (tries = 0; tries < 20; tries++) {
                n = (int)t_rand_n(NITEMS);
                if (IT(n)[0x2f] == 1 && (IT(n)[0x31] <= t || IT(n)[0x31] > 61)) continue;
                p[k] = (short)n; break;
            }
        }
    }
}

static void snap(void) { memcpy(dsave, dlo, (unsigned)(dhi - dlo)); memcpy(pcsave, B000718e0_iO, sizeof pcsave); }
static void restore(void) { memcpy(dlo, dsave, (unsigned)(dhi - dlo)); }

/* report of the differences against the snapshot: count and CRC of the offsets and new bytes, in the module data and in the party records */
static void diff(char *out, int allow_lo, int allow_hi)
{
    unsigned i, nd = 0, np = 0, bad = 0; unsigned long cd = 0, cp = 0;
    for (i = 0; i < (unsigned)(dhi - dlo); i++) if (dlo[i] != dsave[i]) { nd++; cd = t_crc_long(cd, (long)i); cd = t_crc(cd, dlo + i, 1); }
    for (i = 0; i < sizeof pcsave; i++) if (((unsigned char *)B000718e0_iO)[i] != pcsave[i]) {
        np++; cp = t_crc_long(cp, (long)i); cp = t_crc(cp, (unsigned char *)B000718e0_iO + i, 1);
        if ((int)(i % 0x248) < allow_lo || (int)(i % 0x248) >= allow_hi) bad++;
    }
    sprintf(out, "data=%u/%08lx pc=%u/%08lx", nd, cd, np, cp);
    t_prop("party record bytes changed outside the allowed range", bad == 0);
}

static void pc_fill(unsigned long seed)
{
    unsigned i;
    t_seed(seed);
    for (i = 0; i < sizeof B000718e0_iO; i++) ((unsigned char *)B000718e0_iO)[i] = (unsigned char)t_rand_n(256);
}

/* inventory with items, many empty */
static void pc_inv(int w, unsigned dens)
{
    int k;
    for (k = 0; k < 21; k++) B000718e0_iO[w].inv[k] = t_rand_n(100) < dens ? (short)t_rand_n(NITEMS) : -1;
}

int main(void)
{
    int i, j, k, n, c, s, v, f, r, w, cases;
    unsigned long crc, crc2; char dbuf[80];
    t_check("sizeof(struct PC)", sizeof(struct PC), 0x248);
    t_check("region m1eee0.data known", t_region("m1eee0.data", &dlo, &dhi), 1);
    t_check("region m1eee0.bss known", t_region("m1eee0.bss", &blo, &bhi), 1);
    t_prop("data region fits the save buffer", (unsigned)(dhi - dlo) <= sizeof dsave);
    memcpy(dorig, dlo, (unsigned)(dhi - dlo));
    mk_items(1);

    /* ---- pure table functions: exhaustive over a wide domain ---- */
    crc = 0; crc2 = 0; n = 0; w = 0; r = 0;
    { char l1[400], l2[400], l3[400]; char *p1 = l1, *p2 = l2, *p3 = l3;
      for (k = -2; k < 0x200; k++) {
          if (FUN_0001f168(k)) { p1 += sprintf(p1, " %x", k); n++; }
          if (FUN_0001f2b4(k)) { p2 += sprintf(p2, " %x", k); w++; }
          if (FUN_00022128(k)) { p3 += sprintf(p3, " %x", k); r++; }
          crc = t_crc_long(crc, FUN_0001f168(k)); crc2 = t_crc_long(crc2, FUN_00022128(k));
      }
      t_line("key.items n=%d%s", n, l1); t_line("potion.items n=%d%s", w, l2); t_line("special.items n=%d%s", r, l3);
      t_line("key.crc=%08lx special.crc=%08lx", crc, crc2);
      t_check("FUN_0001f168 at 0x7fff", FUN_0001f168(0x7fff), 0); t_check("FUN_0001f168 at -1", FUN_0001f168(-1), 0);
      t_check("FUN_0001f168 at 6", FUN_0001f168(6), 1); t_check("FUN_00022128 at 0x10 (via FUN_0001f2b4)", FUN_00022128(0x10), 1);
    }
    for (k = 0; k < 16; k++) t_line("mode.%d notbit1=%d", k, FUN_00021c20(k));
    t_line("mode.neg notbit1=%d,%d", FUN_00021c20(-1), FUN_00021c20(-2));
    for (k = 0; k < 9; k++) { char b[100]; char *p = b; for (j = -2; j <= 10; j++) p += sprintf(p, "%d", FUN_000213ac((unsigned)k, j)); t_line("compat.%d b-2..10=%s", k, b); }
    t_line("compat.big a=ffffffff,100 b=%d,%d", FUN_000213ac(0xffffffffUL, 5), FUN_000213ac(0x100, 1));

    /* ---- party member helpers ---- */
    pc_fill(77);
    for (i = 0; i < 4; i++) for (k = 0; k < 6; k++) {
        static const short tv[6] = { -1, 0, 1, 79, 80, 339 };
        short t = tv[k];
        if (k < 5) { B000718e0_iO[i].inv[16] = t; } else B000718e0_iO[i].inv[16] = (short)t_rand_n(NITEMS);
        t_line("eee0.i%d.t%d = %d", i, B000718e0_iO[i].inv[16], FUN_0001eee0(i));
    }
    { int c4 = 0, hit = 0;                                    /* every item as the item in slot 16, class 4 is the only hit */
      for (n = 0; n < NITEMS; n++) { B000718e0_iO[1].inv[16] = (short)n; if (FUN_0001eee0(1)) { hit++; if (IT(n)[0x2f] != 4) c4++; } }
      t_line("eee0.scan hits=%d notclass4=%d", hit, c4); t_check("FUN_0001eee0 hits that are not class 4", c4, 0); }
    for (cases = 0; cases < 16; cases++) {
        i = cases & 3;
        B000718e0_iO[i].hp = (short)(t_rand_n(2) ? t_rand_n(200) : -(int)t_rand_n(40)); B000718e0_iO[i].f1ea = (int)(t_rand_n(2000)) - 1000;
        B000718e0_iO[i].r10b[2] = (int)t_rand_n(70000) - 30000;
        t_line("ef14.%d hp=%d f1ea=%d r10b2=%d -> %d", cases, B000718e0_iO[i].hp, B000718e0_iO[i].f1ea, B000718e0_iO[i].r10b[2], FUN_0001ef14(i));
    }
    B000718e0_iO[2].hp = 0x7fff; B000718e0_iO[2].f1ea = 0x7fffffff; B000718e0_iO[2].r10b[2] = 1;
    t_line("ef14.overflow -> %d", FUN_0001ef14(2));
    for (i = 0; i < 4; i++) for (k = 0; k < 6; k++) {
        B000718e0_iO[i].race = (unsigned char)(k < 5 ? k : 0xff); t_line("f368.i%d.race%d = %d", i, B000718e0_iO[i].race, FUN_0001f368(i));
    }
    for (i = 0; i < 4; i++) for (k = -1; k < 5; k++) {
        B000718e0_iO[i].inv[12] = (short)k; B000718e0_iO[i].inv[13] = (short)(k == 3 ? 4 : 3 - k);
        for (v = -1; v < 5; v++) t_line("f2d4.i%d.s12=%d.s13=%d.v%d = %d", i, B000718e0_iO[i].inv[12], B000718e0_iO[i].inv[13], v, FUN_0001f2d4(i, v));
    }

    /* ---- item bonus functions, over the whole item table ---- */
    crc = crc2 = 0; n = 0;
    for (k = -1; k < NITEMS; k++) {
        r = FUN_0001ef34(k); w = FUN_0001ef70(k);
        crc = t_crc_long(crc, r); crc2 = t_crc_long(crc2, w);
        if (k >= 0 && k < 24) t_line("ef34/ef70.item%d cls=%d off37=%d base34=%d -> %d,%d", k, IT(k)[0x2f], IT(k)[0x37], (signed char)IT(k)[0x34], r, w);
    }
    t_line("ef34.all crc=%08lx ef70.all crc=%08lx", crc, crc2);
    { int seen[16], cl; memset(seen, 0, sizeof seen);
      for (cl = 0; cl < 16; cl++) { IT(300)[0x2f] = (unsigned char)cl; IT(300)[0x37] = 5; IT(300)[0x34] = 0xfd; t_line("ef34/ef70.class%d off37=5 base34=-3 -> %d,%d", cl, FUN_0001ef34(300), FUN_0001ef70(300)); }
      mk_items(1); }

    /* ---- the open-container flag bytes (module data) ---- */
    snap();
    for (i = 0; i < 4; i++) for (k = 0; k < 8; k += 1) {
        B000718e0_iO[i].r10b[8] = 0x5a5a5a5aL ^ (i << 3); v = FUN_0001f218(i, k);
        t_line("f218.i%d.bit%d = %d", i, k, v);
    }
    for (i = 0; i < 4; i++) {                                 /* bit set / clear gated on the inventory slot being occupied */
        for (k = 0; k < 22; k++) {
            for (v = 0; v < 2; v++) {
                for (f = 0; f < 2; f++) {                     /* f: slot occupied or empty */
                    pc_fill(300 + i); B000718e0_iO[i].inv[k < 21 ? k : 20] = (short)(f ? 5 : -1); B000718e0_iO[i].r10b[8] = v ? 0 : -1;
                    snap(); FUN_0001f238(i, k, v); diff(dbuf, 0x12b, 0x12f);
                    t_line("f238.i%d.bit%d.val%d.occ%d r10b8=%08lx %s", i, k, v, f, (unsigned long)B000718e0_iO[i].r10b[8], dbuf);
                    if (k >= 21) break;
                }
            }
        }
    }
    pc_fill(9); B000718e0_iO[3].inv[2] = 7; B000718e0_iO[3].r10b[8] = 0; snap();
    FUN_0001f238(3, 2, 3); diff(dbuf, 0x12b, 0x12f); t_line("f238.val3.bit2 r10b8=%08lx %s", (unsigned long)B000718e0_iO[3].r10b[8], dbuf);
    for (i = 0; i < 62; i++) for (k = 0; k < 8; k++) {
        t_seed(i * 8 + k); for (j = 0; j < 62; j++) { unsigned char *fl = (unsigned char *)&DAT_00057330[j].mask; *fl = (unsigned char)t_rand_n(256); }
        snap(); v = FUN_0001f274(i, k);
        FUN_0001f290(i, k, 1); crc = t_crc(0, dlo, (unsigned)(dhi - dlo)); r = FUN_0001f274(i, k); w = ((unsigned char *)&DAT_00057330[i].mask)[0];
        restore(); FUN_0001f290(i, k, 0); crc2 = t_crc(0, dlo, (unsigned)(dhi - dlo)); s = FUN_0001f274(i, k); c = ((unsigned char *)&DAT_00057330[i].mask)[0];
        diff(dbuf, 0, 0x248); restore();
        if (k == 0 || k == 7 || i % 13 == 0) t_line("f274/f290.t%d.bit%d get=%d set1=%d,%02x,%08lx set0=%d,%02x,%08lx %s", i, k, v, r, w, crc, s, c, crc2, dbuf);
        crc = 0;
    }
    memcpy(dlo, dorig, (unsigned)(dhi - dlo));
    { unsigned char *fl = (unsigned char *)&DAT_00057330[5].mask; *fl = 0; snap(); FUN_0001f290(5, 2, 3); t_line("f290.val3.bit2 flags=%02x", *fl);
      diff(dbuf, 0, 0x248); t_line("f290.val3.bit2 %s", dbuf); memcpy(dlo, dorig, (unsigned)(dhi - dlo)); }

    /* ---- container recursion: contents, search, removal, weights ---- */
    for (c = 0; c < 3; c++) {
        static const unsigned dens[3] = { 100, 60, 25 };
        mk_slots(500 + c, dens[c]);
        crc = 0; n = 0;
        for (i = 0; i < NITEMS; i++) {
            int hits = 0; unsigned long hc = 0;
            for (j = 0; j < NITEMS; j++) { r = FUN_0001f390((short)i, (short)j); hits += r; hc = t_crc_long(hc, r); }
            if (IT(i)[0x2f] == 1 && i < 120) t_line("f390.d%d.a%d(type %d) hits=%d crc=%08lx", c, i, IT(i)[0x31], hits, hc);
            crc = t_crc_long(crc, hits); crc = t_crc_long(crc, (long)hc);
            if (hits) n++;
        }
        t_line("f390.d%d.all items-with-hits=%d crc=%08lx", c, n, crc);
        t_check("FUN_0001f390 (a, a)", FUN_0001f390(5, 5), 1);
        crc = 0;
        for (t_seed(c), i = 0; i < 62; i++) { r = FUN_0001f5f8(i); crc = t_crc_long(crc, r); if (i < 24 || i == 61) t_line("f5f8.d%d.type%d = %d", c, i, r); }
        t_line("f5f8.d%d.all crc=%08lx", c, crc);
    }
    mk_slots(512, 100);
    { int ok = 1; for (i = 0; i < 4; i++) if (FUN_0001f5f8(0x14) != IT(0x50)[0x30]) ok = 0; t_prop("FUN_0001f5f8(0x14) is the weight byte of item 0x50", ok);
      IT(0x50)[0x30] = 200; t_line("f5f8.type20 with item 0x50 weight 200 = %d (%d)", FUN_0001f5f8(0x14), (int)FUN_0001f5f8(0x14)); mk_items(1); mk_slots(512, 100); }
    snap();
    for (cases = 0; cases < 400; cases++) {                   /* removal: item present somewhere in the tree, or not */
        int a = -1, b, found = 0, tt, tries;
        mk_slots(900 + cases, cases % 3 == 0 ? 100 : 55); snap();
        for (tries = 0; tries < 50; tries++) { a = (int)t_rand_n(NITEMS); if (IT(a)[0x2f] == 1) break; }
        if (cases % 7 == 0) a = 0x50;
        tt = IT(a)[0x2f] == 1 ? (signed char)IT(a)[0x31] : 0;
        b = -1;
        if (IT(a)[0x2f] == 1 && tt >= 0 && tt < 62 && cases % 5 != 4) {
            for (tries = 0; tries < 8; tries++) { k = (int)t_rand_n(DAT_00057330[tt].n); if (DAT_00057330[tt].slots[k] != -1) { b = DAT_00057330[tt].slots[k]; break; } }
            if (b != -1 && cases % 5 == 3) {                  /* go one level down if possible */
                if (IT(b)[0x2f] == 1) { int t2 = (signed char)IT(b)[0x31]; for (tries = 0; tries < 8; tries++) { k = (int)t_rand_n(DAT_00057330[t2].n); if (DAT_00057330[t2].slots[k] != -1) { b = DAT_00057330[t2].slots[k]; break; } } }
            }
        }
        if (b == -1) b = (int)t_rand_n(NITEMS);
        found = FUN_0001f390((short)a, (short)b);
        crc = t_crc(0, dlo, (unsigned)(dhi - dlo));
        for (k = 0; k < 62; k++) *((unsigned char *)&DAT_00057330[k].mask) = 0xff;
        snap();
        r = FUN_0001f40c((short)a, (short)b);
        diff(dbuf, 0, 0);
        t_line("f40c.%d a=%d b=%d reach=%d removed=%d before=%08lx %s still=%d", cases, a, b, found, r, crc, dbuf, FUN_0001f390((short)a, (short)b));
        restore();
    }

    /* ---- party carries / removes an item (hand and member inventories) ---- */
    for (cases = 0; cases < 300; cases++) {
        int b, seen = 0; short hand;
        pc_fill(1200 + cases); mk_slots(1300 + cases, 50);
        for (i = 0; i < 4; i++) { pc_inv(i, 40); if (t_rand_n(4) == 0) B000718e0_iO[i].fl |= 0x8000; else B000718e0_iO[i].fl &= 0x7fff; }
        hand = (short)(t_rand_n(4) == 0 ? -1 : (int)t_rand_n(NITEMS)); DAT_00058600 = hand;
        i = (int)t_rand_n(5);                                  /* what to look for: from the hand, a slot, an inner item, nothing */
        b = (int)t_rand_n(NITEMS);
        if (i == 0 && hand != -1) b = hand;
        if (i == 1) { j = (int)t_rand_n(4); k = (int)t_rand_n(21); if (B000718e0_iO[j].inv[k] != -1) b = B000718e0_iO[j].inv[k]; }
        if (i == 2) { for (j = 0; j < 4 && !seen; j++) for (k = 0; k < 21 && !seen; k++) { int h = B000718e0_iO[j].inv[k]; if (h != -1 && IT(h)[0x2f] == 1) { int t2 = (signed char)IT(h)[0x31]; if (t2 >= 0 && t2 < 62) { int q; for (q = 0; q < DAT_00057330[t2].n; q++) if (DAT_00057330[t2].slots[q] != -1) { b = DAT_00057330[t2].slots[q]; seen = 1; break; } } } } }
        r = FUN_0001f4b0((short)b);
        t_line("f4b0.%d hand=%d b=%d gone=%02x%02x%02x%02x -> %d", cases, hand, b, B000718e0_iO[0].fl >> 15, B000718e0_iO[1].fl >> 15, B000718e0_iO[2].fl >> 15, B000718e0_iO[3].fl >> 15, r);
        snap(); hand_calls = 0; hand_arg = 0;
        FUN_0001f540(b); diff(dbuf, 0x40, 0x12f);
        t_line("f540.%d b=%d hand=%d->%d fakecalls=%d,%d %s after=%d", cases, b, hand, DAT_00058600, hand_calls, hand_arg, dbuf, FUN_0001f4b0((short)b));
        restore();
    }
    DAT_00058600 = -1;

    /* ---- weights and the experience band ---- */
    for (cases = 0; cases < 40; cases++) {
        pc_fill(1700 + cases); mk_slots(1750 + cases, 60); pc_inv(cases & 3, cases % 4 == 0 ? 100 : 50);
        t_line("fd84.%d half-weight=%d", cases, FUN_0001fd84(cases & 3));
    }
    for (c = 0; c < 4; c++) for (k = 0; k < 8; k++) {         /* the hands' weights are not in the 21 slots: check the table range */
        pc_fill(1800 + c); B000718e0_iO[c].inv[k] = -1; t_line("fd84.i%d.clear%d = %d", c, k, FUN_0001fd84(c));
    }
    mk_items(1); for (k = 0; k < 62; k++) *((unsigned char *)&DAT_00057330[k].mask) = 0;
    for (n = 0; n <= 30; n++) {                               /* FUN_0001fde4: table row n-2 + band, column 4 */
        char b[130]; unsigned long hc = 0; int lv, last = -1; char *p = b; *p = 0;
        for (lv = 0; lv < 256; lv++) {
            B000718e0_iO[1].f32 = (unsigned char)n; B000718e0_iO[1].ab[11] = (unsigned char)lv; r = FUN_0001fde4(1); hc = t_crc_long(hc, r);
            if (r != last && p - b < 100) { p += sprintf(p, " %d:%d", lv, r); } last = r;
        }
        t_line("fde4.f32=%d crc=%08lx changes%s", n, hc, b);
    }
    for (c = 0; c < 24; c++) {                                /* FUN_0001fe44: class byte, sub value, load */
        static const unsigned char lvs[] = { 0, 1, 0x32, 0x33, 0x4b, 0x4c, 0x5a, 0x5b, 0x63, 0x64, 0x65, 0xff };
        int li;
        for (li = 0; li < (int)sizeof lvs; li++) {
            char b[200]; char *p = b; int lastr = -1, s2; *p = 0;
            if (c != 0x12 && li > 0) break;                   /* the level byte only matters for class 0x12 */
            if (c == 0 || c == 1) { if (li == 0) { /* classes 0 and 1 index rows -2 and -1: before the table, deterministic but not a table row */ } else break; }
            for (s2 = 0; s2 <= 300; s2++) {
                int ww = s2; B000718e0_iO[2].inv[0] = 300; B000718e0_iO[2].inv[1] = 301;
                for (k = 2; k < 21; k++) B000718e0_iO[2].inv[k] = -1;
                IT(300)[0x2f] = 0; IT(301)[0x2f] = 0; IT(300)[0x30] = (unsigned char)(ww > 255 ? 255 : ww); IT(301)[0x30] = (unsigned char)(ww > 255 ? ww - 255 : 0);
                *((unsigned char *)&B000718e0_iO[2] + 0x33) = (unsigned char)c; *((unsigned char *)&B000718e0_iO[2] + 0x3f) = lvs[li];
                r = FUN_0001fe44(2);
                if (r != lastr && p - b < 150) p += sprintf(p, " %d:%d", s2, r);
                lastr = r;
            }
            t_line("fe44.class%d.lvl%d band changes by total weight%s", c, lvs[li], b);
        }
    }
    mk_items(1);

    /* ---- put an item into a container held by a character ---- */
    { unsigned long total[3]; int res[2] = { 0, 0 }; total[0] = total[1] = total[2] = 0;
      for (cases = 0; cases < 2400; cases++) {
          int ci, bi;
          mk_slots(2000 + cases, cases % 4 == 0 ? 100 : (cases % 4 == 1 ? 0 : 50)); pc_fill(2100 + cases);
          c = (int)t_rand_n(4); s = (int)t_rand_n(21);
          for (k = 0; k < 400; k++) { ci = (int)t_rand_n(NITEMS); if (IT(ci)[0x2f] == 1) break; }
          B000718e0_iO[c].inv[s] = (short)ci;
          bi = (int)t_rand_n(NITEMS + 6);
          if (bi >= NITEMS) { static const short sp[6] = { -1, 0x50, 0x114, 0x115, 0x128, 0x2a }; bi = sp[bi - NITEMS]; }
          if (cases % 9 == 0) { int tt2 = (signed char)IT(ci)[0x31]; if (tt2 >= 0 && tt2 < 62) { int q; for (q = 0; q < 62; q++) *((unsigned char *)&DAT_00057330[q].mask) = 0; } }
          f = (int)t_rand_n(2); DAT_0005c050 = (int)t_rand_n(256); snd_calls = 0; snd_arg = -1;
          snap();
          r = FUN_00021404(c, s, bi, f);
          diff(dbuf, 0, 0);
          res[r != 0]++;
          if (cases < 200 || r) t_line("21404.%d c%d s%d cont=%d(type %d kind %d) n=%d f=%d -> %d snd=%d,%d %s", cases, c, s, ci, (signed char)IT(ci)[0x31], DAT_00057330[(signed char)IT(ci)[0x31] & 63].kind, bi, f, r, snd_calls, snd_arg, dbuf);
          restore();
      }
      t_line("21404.summary refused=%d accepted=%d", res[0], res[1]); }

    /* ---- level / charge bookkeeping ---- */
    for (cases = 0; cases < 80; cases++) {
        int iv, nn; pc_fill(2500 + cases); i = cases & 3;
        B000718e0_iO[i].inv[20] = (short)((cases & 4) ? 0x54 : (cases & 8 ? 0x53 : t_rand_n(NITEMS)));
        *((unsigned char *)&B000718e0_iO[i] + 0x33) = (unsigned char)(cases % 11 == 0 ? 0x14 : t_rand_n(0x1c));
        B000718e0_iO[i].t1b6[0] = (int)((cases & 16) ? 0x14 - (int)t_rand_n(3) : t_rand_n(0x1c));
        nn = (int)t_rand_n(12) - (cases % 13 == 0 ? 3 : 0);
        iv = FUN_00022098(i);
        snap();
        r = FUN_0002202c(i, nn); diff(dbuf, 0x33, 0x1ba);
        t_line("2202c/22098.%d i%d inv20=%d type=%d t1b6=%d n=%d: before=%d -> %d now=%d type=%d t1b6=%d %s", cases, i, B000718e0_iO[i].inv[20], *((unsigned char *)&pcsave[0] + i * 0x248 + 0x33), *(int *)(pcsave + i * 0x248 + 0x1b6), nn, iv, r, FUN_00022098(i), *((unsigned char *)&B000718e0_iO[i] + 0x33), B000718e0_iO[i].t1b6[0], dbuf);
    }
    { static const int olds[] = { 0, 0x53, 0x54, 0x55 }; int oi, ni;
      for (oi = 0; oi < 4; oi++) for (ni = 0; ni < 4; ni++) for (k = 0; k < 3; k++) {
          pc_fill(2700 + oi * 16 + ni * 4 + k); i = k + 1; snap();
          FUN_000220bc(i, olds[oi], olds[ni]); diff(dbuf, 0x33, 0x1ba);
          t_line("220bc.old%x.new%x.v%d type %d->%d dex(+35) %d->%d t1b6 %d->%d %s", olds[oi], olds[ni], k, pcsave[i * 0x248 + 0x33], *((unsigned char *)&B000718e0_iO[i] + 0x33),
                 pcsave[i * 0x248 + 0x35], B000718e0_iO[i].ab[2], *(int *)(pcsave + i * 0x248 + 0x1b6), B000718e0_iO[i].t1b6[0], dbuf);
      } }
    t_line("hooks: stray calls hand=%d snd=%d", hand_calls, snd_calls);
    return t_done();
}
