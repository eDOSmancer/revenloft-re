/* Class 2 unit test: the armour class of a party member, FUN_0001efa0 of m1eee0 (CODE.2), from the unmodified objects
   M1EEE0.OBJ and M33DF0.OBJ.  The function calls the module-internal bonus helpers and, in the other module, the real
   "can this member use the item in hand" rule FUN_00034478 (with its own callee tree, all of it class 1 / 2 code of m33df0);
   everything else m33df0 imports stays a generated stub that must not be called.  State set by name: the party records
   B000718e0_iO, the item table behind B000755d8_aw (synthetic, seeded: no game data), the level header's solo byte.
   Per case: the class, the equipment slots, the dexterity byte, condition bits; result: the armour class.  Property
   "nothing else changed": the CRC of the party records, of the item table and of the data of both modules is the same
   before and after (the function only reads).  Seeded random fixtures, 1500 cases, with the armour-relevant slots
   biased towards the item numbers the function compares (0x51 in slot 20, 0x46 in the ring slots). */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* covers: FUN_0001efa0 */
extern int FUN_0001efa0(int);
extern struct PC B000718e0_iO[4];
extern unsigned char *B000755d8_aw;
extern unsigned char B00075618_b1[0x2a4];
extern struct CONT DAT_00057330[];

static const unsigned char lvl[10] = { 0, 1, 0x32, 0x33, 0x4b, 0x4c, 0x5a, 0x5b, 0x63, 0x64 };
#define NITEMS 340
static unsigned char itemtab[NITEMS * 0x41];

/* snapshot of everything the function could touch: the party records, the level header, both modules' data */
static unsigned char snapbuf[0x6000 + 0x6000], snapbuf2[0x6000 + 0x6000]; static unsigned snaplen;
static unsigned char *regs[4];
static void take(unsigned char *dst)
{
    unsigned n = 0;
    memcpy(dst + n, B000718e0_iO, sizeof B000718e0_iO); n += sizeof B000718e0_iO;
    memcpy(dst + n, B00075618_b1, sizeof B00075618_b1); n += sizeof B00075618_b1;
    memcpy(dst + n, itemtab, sizeof itemtab); n += sizeof itemtab;
    memcpy(dst + n, regs[0], (unsigned)(regs[1] - regs[0])); n += (unsigned)(regs[1] - regs[0]);
    memcpy(dst + n, regs[2], (unsigned)(regs[3] - regs[2])); n += (unsigned)(regs[3] - regs[2]);
    snaplen = n;
}

/* the slot arrays of the container-type table hold the module's initial contents (not empty): refill them so that a container of
   type t holds only containers of a higher type (no cycle: the weight recursion of FUN_0001fd84 -> FUN_0001f5f8 must end) */
static void mk_slots(unsigned dens)
{
    int t, k, n, tries;
    for (t = 0; t < 62; t++) {
        short *p = DAT_00057330[t].slots;
        for (k = 0; k < DAT_00057330[t].n; k++) {
            p[k] = -1;
            if (t_rand_n(100) >= dens) continue;
            for (tries = 0; tries < 20; tries++) {
                n = (int)t_rand_n(NITEMS);
                if (itemtab[n * 0x41 + 0x2f] == 1 && itemtab[n * 0x41 + 0x31] <= t) continue;
                p[k] = (short)n; break;
            }
        }
    }
}

int main(void)
{
    unsigned char *a1, *a2, *b1, *b2; int cases, i, k, changed = 0, hist[40]; unsigned diffs, first;
    t_check("region m1eee0.data known", t_region("m1eee0.data", &a1, &a2), 1);
    t_check("region m33df0.data known", t_region("m33df0.data", &b1, &b2), 1);
    regs[0] = a1; regs[1] = a2; regs[2] = b1; regs[3] = b2;
    memset(hist, 0, sizeof hist);
    for (cases = 0; cases < 1500; cases++) {
        int who; unsigned j; int ac; static const short pick[] = { 0x51, 0x46, -1, 0x7e, 0x80, 0x86, 0x2b, 0x59, 0xa7, 0xca };
        t_seed(100 + cases);
        for (k = 0; k < NITEMS; k++) {
            unsigned char *p = itemtab + k * 0x41;
            for (j = 0; j < 0x41; j++) p[j] = (unsigned char)t_rand_n(256);
            p[0x2f] = (unsigned char)(t_rand_n(3) == 0 ? t_rand_n(16) : (t_rand_n(2) ? 4 : 10)); p[0x30] = (unsigned char)t_rand_n(12); p[0x31] = (unsigned char)(p[0x2f] == 1 ? t_rand_n(62) : p[0x31]);
            p[0x34] = (unsigned char)(t_rand_n(4) ? t_rand_n(9) : 0xfe); p[0x37] = (unsigned char)t_rand_n(5); p[0x35] = (unsigned char)((p[0x35] & 0xfc) | t_rand_n(3));
        }
        B000755d8_aw = itemtab;
        mk_slots(cases % 3 == 0 ? 0 : 45);
        for (j = 0; j < sizeof B000718e0_iO; j++) ((unsigned char *)B000718e0_iO)[j] = (unsigned char)t_rand_n(256);
        B00075618_b1[0x290] = (unsigned char)(t_rand_n(3) ? 0xff : t_rand_n(256));
        who = (int)t_rand_n(4);
        for (i = 0; i < 4; i++) {
            struct PC *c = &B000718e0_iO[i];
            for (k = 0; k < 21; k++) c->inv[k] = (short)(t_rand_n(5) == 0 ? -1 : (t_rand_n(3) == 0 ? pick[t_rand_n(10)] : (int)t_rand_n(NITEMS)));
            c->inv[20] = (short)(t_rand_n(2) ? 0x51 : (short)t_rand_n(NITEMS));
            c->inv[12] = (short)(t_rand_n(4) == 0 ? 0x46 : c->inv[12] & 0x1ff); c->inv[13] = (short)(t_rand_n(4) == 0 ? 0x46 : c->inv[13] & 0x1ff);
            c->cls[0] = (signed char)t_rand_n(8); c->cls[1] = (signed char)(t_rand_n(3) ? -1 : t_rand_n(8)); c->cls[2] = (signed char)(t_rand_n(3) ? -1 : t_rand_n(8));
            c->ab[0] = (unsigned char)(2 + t_rand_n(22)); c->f3f = (unsigned char)(c->ab[0] == 0x12 ? lvl[t_rand_n(10)] : t_rand_n(256));
            c->fl = (unsigned short)(t_rand_n(3) == 0 ? 0x8000 | t_rand_n(0x8000) : t_rand_n(0x8000));
            c->f132 = (int)(t_rand_n(2) ? 1 : 0) | (int)(t_rand_n(2) ? 0x80 : 0) | (int)(t_rand_n(2) ? t_rand_n(0x7f) << 1 : 0);
            c->f1b = (signed char)(t_rand_n(3) ? (int)t_rand_n(12) - 3 : (int)t_rand_n(256));
        }
        take(snapbuf);
        ac = FUN_0001efa0(who);
        take(snapbuf2);
        for (diffs = 0, first = 0, j = 0; j < snaplen; j++) if (snapbuf[j] != snapbuf2[j]) { if (!diffs) first = j; diffs++; }
        if (diffs) changed++;
        t_line("ac.%d who=%d cls=%d,%d,%d type=%d solo=%02x ring=%d,%d f132=%x slot20=%x dex=%d -> %d%s", cases, who, B000718e0_iO[who].cls[0], B000718e0_iO[who].cls[1], B000718e0_iO[who].cls[2],
               B000718e0_iO[who].ab[0], B00075618_b1[0x290], B000718e0_iO[who].inv[12], B000718e0_iO[who].inv[13], B000718e0_iO[who].f132, B000718e0_iO[who].inv[20], B000718e0_iO[who].ab[2], ac, diffs ? " CHANGED" : "");
        if (diffs) { unsigned q, m = 0; for (q = 0; q < snaplen && m < 12; q++) if (snapbuf[q] != snapbuf2[q]) { t_line("   @%u %02x->%02x", q, snapbuf[q], snapbuf2[q]); m++; } }
        if (diffs) t_line("   changed bytes=%u first at %u of %u (seg bounds %u %u %u %u)", diffs, first, snaplen, (unsigned)sizeof B000718e0_iO, (unsigned)(sizeof B000718e0_iO + sizeof B00075618_b1), (unsigned)(sizeof B000718e0_iO + sizeof B00075618_b1 + sizeof itemtab), (unsigned)(regs[1]-regs[0]));
        hist[(ac + 40) / 5 < 40 && (ac + 40) / 5 >= 0 ? (ac + 40) / 5 : 0]++;
    }
    for (i = 0; i < 40; i++) if (hist[i]) t_line("ac.hist %d..%d: %d", i * 5 - 40, i * 5 - 36, hist[i]);
    t_check("cases that changed state", changed, 0);
    return t_done();
}
