/* Class 2 unit test: the armour class of a party member, party_armour_class of m1eee0 (CODE.2), from the unmodified objects
   M1EEE0.OBJ and M33DF0.OBJ.  The function calls the module-internal bonus helpers and, in the other module, the real
   "can this member use the item in hand" rule member_hand_usable (with its own callee tree, all of it class 1 / 2 code of m33df0);
   everything else m33df0 imports stays a generated stub that must not be called.  State set by name: the party records
   g_party, the item table behind g_item_types (synthetic, seeded: no game data), the level header's solo byte.
   Per case: the class, the equipment slots, the dexterity byte, condition bits; result: the armour class.  Property
   "nothing else changed": the CRC of the party records, of the item table and of the data of both modules is the same
   before and after (the function only reads).  Seeded random fixtures, 1500 cases, with the armour-relevant slots
   biased towards the item numbers the function compares (0x51 in slot 20, 0x46 in the ring slots). */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* branch-review: party_armour_class CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/ac.txt (1500 seeded cases ac.0 .. ac.1499, slot 20 biased
 *           to the bracers 0x51, the ring slots to 0x46) and tests/expected/code2/inv1.txt (ac_badge.*: the fake member_hand_usable says 1)
 *   if#1    bracers && !party_wears_body_armour: taken ac.1 (slot20=51); not a bracer ac.2 (slot20=53); body armour worn ac.* (+0x64 killed)
 *   if#2    ac > 5: taken ac.* (+0x69 killed); not taken ac.*
 *   if#3    hand 0 != -1 && member_hand_usable(member, 0): taken ac_badge.0.1 (inv1); empty hand ac.*; unusable ac.*
 *   if#4    hand 1 != -1 && member_hand_usable(member, 1): taken ac_badge.0.0 (inv1); empty hand ac.*; unusable ac.*
 *   if#5    band == 3: taken ac.* (+0x16d killed); not taken ac.0
 *   if#6    band == 4: taken ac.* (+0x173 killed); not taken ac.0
 *   if#7    armour effect && ac > 6 && !body armour: taken ac.6 (f132=81); no effect ac.0 (f132=30); ac <= 6 / body armour ac.* (+0x190, +0x19d killed)
 *   if#8    dragon scales (effect bit 7): taken ac.3 (f132=80); not taken ac.0
 *   if#9    ring of protection worn: taken ac.0 (ring 70 = 0x46); not taken ac.2
 *   mutate-branches: 14 of 18 killed (CONFIG=reference); survivors: +0xdd je (hand 0 != -1), +0xf1 jne (the inlined item == -1 of
 *           item_armour_ac_value for hand 0), +0x126 je, +0x13a jne (the same for hand 1): ac's real member_hand_usable never says 1 on its
 *           fixtures (unreached here); all four killed by inv1 (`make mutate-branches F=party_armour_class T=inv1`: 16 of 18, its
 *           survivors +0x64 / +0x69 killed here)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 17 of 21 killed (CONFIG=modular); survivors: +0xea je (the hand tests named above, at their
 *           modular offsets: ac's member_hand_usable never says 1 on its fixtures; killed by inv1), +0xfe jne (the
 *           hand tests named above, at their modular offsets: ac's member_hand_usable never says 1 on its fixtures;
 *           killed by inv1), +0x134 je (the hand tests named above, at their modular offsets: ac's
 *           member_hand_usable never says 1 on its fixtures; killed by inv1), +0x148 jne (the hand tests named
 *           above, at their modular offsets: ac's member_hand_usable never says 1 on its fixtures; killed by inv1)
 *   mutate-branches: 14 of 18 killed (CONFIG=modular; run again in lane 4.A1d, when the driver changed: the record on
 *           file was of code older than today's, three jumps more); survivors: +0xb6 je, +0xca jne, +0xfe je, +0x112
 *           jne (the hand tests named above, at today's offsets: ac's member_hand_usable never says 1 on its
 *           fixtures; killed by inv1)
 */
/* covers: party_armour_class */
extern int party_armour_class(int);
extern struct party_member g_party[4];
extern P32T(uchar) g_item_types;
extern unsigned char g_level_header[0x2a4];
extern struct container_type g_container_types[];

static const unsigned char lvl[10] = { 0, 1, 0x32, 0x33, 0x4b, 0x4c, 0x5a, 0x5b, 0x63, 0x64 };
#define NITEMS 340
/* lane 5.I: the ring slots are masked to 0x1ff, so the function reads item rows up to 511; rows NITEMS..511 are never
   written and stay zero (the old table of NITEMS rows let them read the driver's statics behind it, which a host
   compiler lays out otherwise: clang put the snapshot buffers there - ac.4 then weighed item 511 as 228) */
static unsigned char itemtab[512 * 0x41];

/* snapshot of everything the function could touch: the party records, the level header, both modules' data */
static unsigned char snapbuf[0x6000 + 0x6000], snapbuf2[0x6000 + 0x6000]; static unsigned snaplen;
static unsigned char *regs[4];
static void take(unsigned char *dst)
{
    unsigned n = 0;
    memcpy(dst + n, g_party, sizeof g_party); n += sizeof g_party;
    memcpy(dst + n, g_level_header, sizeof g_level_header); n += sizeof g_level_header;
    memcpy(dst + n, itemtab, NITEMS * 0x41); n += NITEMS * 0x41;
    memcpy(dst + n, regs[0], (unsigned)(regs[1] - regs[0])); n += (unsigned)(regs[1] - regs[0]);
    memcpy(dst + n, regs[2], (unsigned)(regs[3] - regs[2])); n += (unsigned)(regs[3] - regs[2]);
    snaplen = n;
}

/* the slot arrays of the container-type table hold the module's initial contents (not empty): refill them so that a container of
   type t holds only containers of a higher type (no cycle: the weight recursion of party_carried_weight -> item_container_weight must end) */
static void mk_slots(unsigned dens)
{
    int t, k, n, tries;
    for (t = 0; t < 62; t++) {
        short *p = P32_GET(g_container_types[t].slots);
        for (k = 0; k < g_container_types[t].capacity; k++) {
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
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)   /* lane 4.A1d: the charge table is a member of g_combat_tables in the product, with its
       content; a zero data stub in the reference's and the phase 3 build's run of this test - the same start here */
    { extern unsigned char g_item_charges[]; memset(g_item_charges, 0, 14); }
#endif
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
        P32_SET(g_item_types, itemtab);
        mk_slots(cases % 3 == 0 ? 0 : 45);
        for (j = 0; j < sizeof g_party; j++) ((unsigned char *)g_party)[j] = (unsigned char)t_rand_n(256);
        g_level_header[0x290] = (unsigned char)(t_rand_n(3) ? 0xff : t_rand_n(256));
        who = (int)t_rand_n(4);
        for (i = 0; i < 4; i++) {
            struct party_member *c = &g_party[i];
            for (k = 0; k < 21; k++) c->inv[k] = (short)(t_rand_n(5) == 0 ? -1 : (t_rand_n(3) == 0 ? pick[t_rand_n(10)] : (int)t_rand_n(NITEMS)));
            c->inv[20] = (short)(t_rand_n(2) ? 0x51 : (short)t_rand_n(NITEMS));
            c->inv[12] = (short)(t_rand_n(4) == 0 ? 0x46 : c->inv[12] & 0x1ff); c->inv[13] = (short)(t_rand_n(4) == 0 ? 0x46 : c->inv[13] & 0x1ff);
            c->cls[0] = (signed char)t_rand_n(8); c->cls[1] = (signed char)(t_rand_n(3) ? -1 : t_rand_n(8)); c->cls[2] = (signed char)(t_rand_n(3) ? -1 : t_rand_n(8));
            c->ability[0][1] = (unsigned char)(2 + t_rand_n(22)); c->ability[6][1] = (unsigned char)(c->ability[0][1] == 0x12 ? lvl[t_rand_n(10)] : t_rand_n(256));
            c->status = (unsigned short)(t_rand_n(3) == 0 ? 0x8000 | t_rand_n(0x8000) : t_rand_n(0x8000));
            c->effects = (int)(t_rand_n(2) ? 1 : 0) | (int)(t_rand_n(2) ? 0x80 : 0) | (int)(t_rand_n(2) ? t_rand_n(0x7f) << 1 : 0);
            c->ac_base = (signed char)(t_rand_n(3) ? (int)t_rand_n(12) - 3 : (int)t_rand_n(256));
        }
        take(snapbuf);
        ac = party_armour_class(who);
        take(snapbuf2);
        for (diffs = 0, first = 0, j = 0; j < snaplen; j++) if (snapbuf[j] != snapbuf2[j]) { if (!diffs) first = j; diffs++; }
        if (diffs) changed++;
        t_line("ac.%d who=%d cls=%d,%d,%d type=%d solo=%02x ring=%d,%d f132=%x slot20=%x dex=%d -> %d%s", cases, who, g_party[who].cls[0], g_party[who].cls[1], g_party[who].cls[2],
               g_party[who].ability[0][1], g_level_header[0x290], g_party[who].inv[12], g_party[who].inv[13], g_party[who].effects, g_party[who].inv[20], g_party[who].ability[1][1], ac, diffs ? " CHANGED" : "");
        if (diffs) { unsigned q, m = 0; for (q = 0; q < snaplen && m < 12; q++) if (snapbuf[q] != snapbuf2[q]) { t_line("   @%u %02x->%02x", q, snapbuf[q], snapbuf2[q]); m++; } }
        if (diffs) t_line("   changed bytes=%u first at %u of %u (seg bounds %u %u %u %u)", diffs, first, snaplen, (unsigned)sizeof g_party, (unsigned)(sizeof g_party + sizeof g_level_header), (unsigned)(sizeof g_party + sizeof g_level_header + sizeof itemtab), (unsigned)(regs[1]-regs[0]));
        hist[(ac + 40) / 5 < 40 && (ac + 40) / 5 >= 0 ? (ac + 40) / 5 : 0]++;
    }
    for (i = 0; i < 40; i++) if (hist[i]) t_line("ac.hist %d..%d: %d", i * 5 - 40, i * 5 - 36, hist[i]);
    t_check("cases that changed state", changed, 0);
    return t_done();
}
