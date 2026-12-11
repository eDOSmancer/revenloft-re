/* Class 1 / 2 unit test of the item rules and inventory module m1eee0 of CODE.2 (docs/REFACTOR.md, section 5.5), from the
   unmodified object build/CODE2/cc/M1EEE0.OBJ.  The module owns the container-type table g_container_types (62 rows of 10 bytes
   with the slot arrays behind it), the experience-band table g_encumbrance_limits, the armour-class table g_dex_adj_and_slot_store and the
   open-container flags; the state it reads lives in other modules and is set by name: the party records g_party
   (4 x 0x248 bytes), the item table behind the pointer g_item_types (0x41 bytes per item; the driver supplies a synthetic
   340-item table made by the seeded generator - no game data), the item in the hand g_held_item.  Callees in other
   modules (cursor_set_held_item set the hand item, gfx_set_draw_page a sound / draw request) are fakes that record their arguments.
   Container recursion: the driver fills the slot arrays so that a container of type t holds only containers of a higher
   type (the original data has no cycle; a cycle would not terminate).
   Every mutating case restores the module's data afterwards and prints what changed ("nothing else changed" is a property:
   the changes lie in the slot arrays, the container flag bytes or the inventory / flag words named per function).
   Findings recorded here, not asserted:
   - party_remove_item does not stop after removing an item that sits directly in a slot: it goes on and removes every further
     copy in the same member's slots and in the later members' slots (the "return" is only on the container path);
   - container_put_item subtracts ITEMS[t].weight where t is the container TYPE number (an index into the item table), not the item;
   - party_set_slot_identified / container_set_slot_identified do not check the bit number (val << bit with val outside 0..1 spills into higher bits);
   - party_encumbrance_level / party_max_carry index the experience-band table with class - 2 (+ band) without a bounds check. */
/* branch-review: party_wears_body_armour CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   if#1    body_item != -1 && class == ITEM_CLASS_ARMOUR: taken eee0.scan (hits=16); item -1 eee0.i0.t-1; other class eee0.i0.t0
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 2 of 2 killed (CONFIG=modular)
 */
/* branch-review: item_armour_enchant_bonus CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   if#1    item == -1: taken ef34.all (k = -1 in the CRC); not taken ef34/ef70.item0
 *   if#2    cls >= SHIELD && cls <= CLOAK: taken ef34/ef70.class2 .. class8; below ef34/ef70.class1; above ef34/ef70.class9
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: item_armour_ac_value CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   if#1    item == -1: taken ef34.all (ef70 CRC, k = -1); not taken ef34/ef70.item0
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 4 of 4 killed (CONFIG=modular)
 */
/* branch-review: party_set_slot_identified CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   if#1    slot occupied (!= -1): taken f238.i0.bit0.val0.occ1; not taken f238.i0.bit0.val0.occ0
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: container_slot_identified CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   none:   straight-line code (f274/f290.t0.bit0 .. f274/f290.t*)
 *   mutate-branches: 0 of 0 killed (CONFIG=reference; no conditional jump)
 */
/* branch-review: container_set_slot_identified CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   none:   straight-line code (f274/f290.t0.bit0, f290.val3.bit2)
 *   mutate-branches: 0 of 0 killed (CONFIG=reference; no conditional jump)
 */
/* branch-review: item_container_holds CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   if#1    container == item: taken f390.d0.all (the diagonal, FUN_0001f390); not taken f390.d0.a6(type
 *   if#2    class == ITEM_CLASS_CONTAINER: taken f390.d0.a6(type; not taken f390.d0.all (non-container items: hits 1)
 *   loop#1  slots 0..capacity: exit at the bound f390.d2.all (sparse slots, no hit); early exit (return 1) f390.d0.a6(type
 *   if#3    *slots != -1 && holds(*slots): empty slot f390.d2.all; slot without hit f390.d0.a6(type; hit f390.d0.a9(type
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 */
/* branch-review: item_container_remove CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   if#1    class == ITEM_CLASS_CONTAINER: taken f40c.0; not taken f40c.* (non-container a, removed=0)
 *   loop#1  slots 0..capacity: exit at the bound f40c.2 (removed=0); early exit f40c.0
 *   if#2    *slots != -1: taken f40c.0; not taken f40c.* (density 55)
 *   if#3    *slots == item: taken f40c.0 (one level); not taken f40c.* (cases % 5 == 3: one level down)
 *   if#4    removed in a nested container: taken f40c.* (cases % 5 == 3); not taken f40c.2
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 */
/* branch-review: party_has_item CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   if#1    g_held_item != -1: taken f4b0.1; not taken f4b0.0
 *   if#2    hand holds the item: taken f4b0.4; not taken f4b0.1
 *   loop#1  members (offset < 0x920): exit at the bound f4b0.0; early exit f4b0.2
 *   if#3    member not gone: taken f4b0.0; not taken f4b0.5 (gone=01000001)
 *   loop#2  slots 0..20: exit at the bound f4b0.0; early exit f4b0.2
 *   if#4    slot != -1: taken f4b0.0; not taken f4b0.0 (pc_inv density 40)
 *   if#5    slot item holds the item: taken f4b0.2; not taken f4b0.0
 *   mutate-branches: 7 of 7 killed (CONFIG=reference)
 */
/* branch-review: party_remove_item CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   if#1    g_held_item != -1: taken f540.1; not taken f540.0
 *   if#2    g_held_item == item: taken f540.4 (fakecalls=1,-1); not taken f540.1
 *   if#3    removed from the hand's container: taken f540.* (hand container, after=0); not taken f540.1
 *   loop#1  members 0..3: exit at the bound f540.0
 *   if#4    member not gone: taken f540.0; not taken f540.* (gone members: their slots unchanged)
 *   loop#2  slots 0..20: exit at the bound f540.0
 *   if#5    slot != -1: taken f540.2; not taken f540.0
 *   if#6    slot == item: taken f540.2 (pc=2); not taken f540.0
 *   if#7    else if removed in the slot's container: taken f540.9; not taken f540.0
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 */
/* branch-review: item_container_weight CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   if#1    type != 0x14: taken f5f8.d0.type0; not taken f5f8.d0.type20, f5f8.type20
 *   loop#1  slots 0..capacity: exit at the bound f5f8.d0.type0 (no early exit)
 *   if#2    *slots != -1: taken f5f8.d0.type0; not taken f5f8.d2.type0
 *   if#3    class == ITEM_CLASS_CONTAINER: taken f5f8.d0.type1; not taken f5f8.d0.type0
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 4 of 4 killed (CONFIG=modular)
 */
/* branch-review: party_carried_weight CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   loop#1  slots 0..20: exit at the bound fd84.0 (no early exit)
 *   if#1    item != -1: taken fd84.0; not taken fd84.i0.clear0
 *   if#2    class == ITEM_CLASS_CONTAINER: taken fd84.0; not taken fe44.class2.lvl0 (items 300 / 301 of class 0)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: party_max_carry CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt (fde4.f32=N scans percentile 0..255)
 *   if#1    1 <= percentile <= 0x32: taken fde4.f32=0 (1:2200); below fde4.f32=0 (0:1100); above fde4.f32=0 (51:6)
 *   if#2    0x33 <= percentile <= 0x4b: taken fde4.f32=0 (51:6); below / above fde4.f32=0 (1:2200, 76:10)
 *   if#3    0x4c <= percentile <= 0x5a: taken fde4.f32=0 (76:10); below / above fde4.f32=0 (51:6, 91:25)
 *   if#4    0x5b <= percentile <= 0x63: taken fde4.f32=0 (91:25); below / above fde4.f32=0 (76:10, 101:1100)
 *   if#5    percentile == 100: taken fde4.f32=1 (100:55); not taken fde4.f32=1 (101:2200)
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 */
/* branch-review: party_encumbrance_level CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt
 *   if#1    strength == 18: taken fe44.class18.lvl1; not taken fe44.class2.lvl0
 *   if#2    1 <= percentile <= 0x32: taken fe44.class18.lvl1, fe44.class18.lvl50; below fe44.class18.lvl0; above fe44.class18.lvl51
 *   if#3    0x33 <= percentile <= 0x4b: taken fe44.class18.lvl51, fe44.class18.lvl75; below fe44.class18.lvl50; above fe44.class18.lvl76
 *   if#4    0x4c <= percentile <= 0x5a: taken fe44.class18.lvl76, fe44.class18.lvl90; below fe44.class18.lvl75; above fe44.class18.lvl91
 *   if#5    0x5b <= percentile <= 0x63: taken fe44.class18.lvl91, fe44.class18.lvl99; below fe44.class18.lvl90; above fe44.class18.lvl100
 *   if#6    percentile == 0x64: taken fe44.class18.lvl100; not taken fe44.class18.lvl101
 *   loop#1  bands 0..4: exit at the bound (return 4) fe44.class2.lvl0 (10:4); early exit fe44.class2.lvl0 (0:0)
 *   if#7    weight <= limit: taken fe44.class2.lvl0 (0:0); not taken fe44.class2.lvl0 (4:1)
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 */
/* branch-review: container_put_item CODE2 (4.S2)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/item.txt (2400 seeded cases 21404.0 .. 21404.2399, the
 *           item drawn from the table or from -1, 0x50, 0x114, 0x115, 0x128, 0x2a; 21404.summary counts refused / accepted)
 *   if#1    item != -1 (kind rules): taken 21404.0; not taken 21404.30 (n=-1)
 *   case#1  CONTAINER_KIND_BULLETS: 21404.9 (kind 3)
 *   case#2  CONTAINER_KIND_SCROLLS: 21404.2 (kind 4)
 *   case#3  CONTAINER_KIND_KEYS: 21404.* (kind 5; +mutation)
 *   case#4  CONTAINER_KIND_ARROWS: 21404.3 (kind 6); no label 21404.1 (kind 2)
 *   if#2    not a bullet: taken 21404.9; not taken 21404.* (+mutation)
 *   if#3    not a scroll: taken 21404.2; not taken 21404.* (+mutation)
 *   if#4    not a key: taken 21404.* (kind 5); not taken 21404.* (+mutation)
 *   if#5    not an arrow: taken 21404.3; not taken 21404.* (+mutation)
 *   if#6    kind >= 2 || item == -1 || grip 0: kind 21404.1; item -1 21404.30; grip 21404.25 (kind 0); refused 21404.29
 *   if#7    item a container other than 0x50 the kind table refuses: taken 21404.* (+mutation); not taken 21404.1
 *   if#8    scroll case && item 0x114 / 0x115 / 0x128: taken 21404.* (+mutation); other kind 21404.1; other item 21404.2
 *   loop#1  free slot search: early exit (break) 21404.1; exit at the bound 21404.* (full container, +mutation)
 *   if#9    slot free: taken 21404.1; not taken 21404.* (density 100)
 *   if#10   no free slot: taken 21404.* (+mutation); not taken 21404.1
 *   if#11   item != -1 (weight): taken 21404.1; not taken 21404.30
 *   if#12   item a container: taken 21404.* (+mutation); not taken 21404.1
 *   if#13   over the weight limit: taken 21404.* (+mutation); not taken 21404.1
 *   mutate-branches: 23 of 23 killed (CONFIG=reference)
 *   4.U4: reviewed on the text as 4.S2 left it (the container_type pointer): if#1 .. if#13, case#1 .. case#4 and loop#1
 *           above, with the same cases; the rules (all of them) go to container_put_slot (src/game/items/invrules.c), which
 *           returns the free slot or -1; the draw page and the store stay; mutation run again on that code (rule 2a)
 *   mutate-branches: 23 of 23 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.U4 change)
 *   4.X1: today's code (the record carries its code key since lane 4.X1, phase4-rules section 2 step 4; run again on
 *          the build of 2026-12-01): mutate-branches: 1 of 1 killed (CONFIG=modular) - the function as lane 4.U4
 *          left it (the search is the rule function's); the 23 of 23 above was the run on the code before
 */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* covers: party_wears_body_armour party_effective_hp item_armour_enchant_bonus item_armour_ac_value item_is_key party_slot_identified party_set_slot_identified container_slot_identified container_set_slot_identified item_is_elven_chain party_wears_ring party_race_is_medium item_container_holds item_container_remove party_has_item party_remove_item item_container_weight party_carried_weight party_max_carry party_encumbrance_level container_accepts_kind container_put_item inventory_mode_no_right_click member_add_strength member_base_strength party_glove_item_effects item_is_thief_armour */

extern int party_wears_body_armour(int), party_effective_hp(int), item_armour_enchant_bonus(int), item_armour_ac_value(int), item_is_key(int), item_is_elven_chain(int);
extern int party_wears_ring(int, int), party_race_is_medium(int), item_container_holds(short, short), item_container_remove(short, short), party_has_item(short);
extern int item_container_weight(int), party_carried_weight(int), party_max_carry(int), party_encumbrance_level(int), container_accepts_kind(unsigned, int);
extern int container_put_item(int, int, int, int), inventory_mode_no_right_click(int), member_add_strength(int, int), member_base_strength(int), item_is_thief_armour(int);
extern unsigned char party_slot_identified(int, int), container_slot_identified(int, int);
extern void party_set_slot_identified(int, int, int), container_set_slot_identified(int, int, int), party_remove_item(int), party_glove_item_effects(int, int, int);

extern struct party_member g_party[4];
extern P32T(uchar) g_item_types;
extern short g_held_item;
extern int g_draw_page;
extern struct container_type g_container_types[];

#define NITEMS 340
#define ITSZ 0x41
static unsigned char itemtab[NITEMS * ITSZ];
#define IT(n) (itemtab + (n) * ITSZ)

/* fakes of callees in other modules */
static int hand_calls, hand_arg, snd_calls, snd_arg;
void cursor_set_held_item(short v, unsigned char f) { hand_calls++; hand_arg = v; g_held_item = v; (void)f; }
void gfx_set_draw_page(unsigned char v) { snd_calls++; snd_arg = v; }

/* the module's data region as bytes in the reference's order, wherever its objects lie now (tests/tregio.c, lane 4.X1) */
extern unsigned t_region_size(const unsigned char *lo, const unsigned char *hi);
extern unsigned t_region_get(const unsigned char *lo, const unsigned char *hi, unsigned char *buf);
extern void t_region_put(unsigned char *lo, unsigned char *hi, const unsigned char *buf);
extern long t_region_offset(const unsigned char *lo, const unsigned char *hi, const void *p);
extern const unsigned char *t_region_base(const unsigned char *lo, const unsigned char *hi);
extern P32T(char) g_charges_label; extern P32T(char) g_scribe_not_understood; extern P32T(char) g_spell_scribed; extern P32T(char) g_spell_already_known; extern P32T(void) g_desc_bar_save;
extern unsigned char g_desc_msg_active; extern short g_detect_magic_count;
static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned char dsave[0x1300], dorig[0x1300], dmask[0x1300], dnow[0x1300], pcsave[sizeof g_party];

/* CRC of the data region with the 62 `slots` pointers of the container table cleared: they hold absolute addresses of the
   test program's data, which move whenever the framework or the fakes change size */
static unsigned long region_crc(void)
{
    int j; unsigned n; long o; const unsigned char *base = t_region_base(dlo, dhi);
    n = t_region_get(dlo, dhi, dmask);
    for (j = 0; j < 62; j++) {
        o = t_region_offset(dlo, dhi, &g_container_types[j].slots);
        if (o >= 0 && o + 4 <= (long)n) memset(dmask + o, 0, 4);
    }
    /* and the module's other pointers (four string pointers, the saved description bar): they depend on the link layout
       (the exact and the modular configuration place code and constants differently).  Lane 5.I: by name; before, every
       aligned dword between 0x10000 and the region's own address was cleared, which also cleared pairs of item numbers
       in the slot arrays and the tables whose value happened to lie below that address (0x000a005d, 0x001a003c under
       DOS/4GW at 0x1afbbc; on the host, linked at 0x400000, pairs up to 0x0042xxxx as well) */
    { static void *const ptrs[] = { &g_charges_label, &g_scribe_not_understood, &g_spell_scribed, &g_spell_already_known, &g_desc_bar_save };
      for (j = 0; j < 5; j++) {
          o = t_region_offset(dlo, dhi, ptrs[j]);
          if (o >= 0 && o + 4 <= (long)n) memset(dmask + o, 0, 4);
      }
      /* the alignment byte between g_desc_msg_active and g_detect_magic_count: no object's, the compiler's (0x2c in
         the original's image, a zero filler on the host) */
      o = t_region_offset(dlo, dhi, &g_desc_msg_active) + 1;
      if (o > 0 && o < t_region_offset(dlo, dhi, &g_detect_magic_count) && o < (long)n) dmask[o] = 0; }
    (void)base;
    return t_crc(0, dmask, n);
}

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
    P32_SET(g_item_types, itemtab);
}

/* fill the slot arrays of all 62 container types: a container of type t holds only containers of a higher type */
static void mk_slots(unsigned long seed, unsigned dens)
{
    int t, k, n, tries;
    t_seed(seed);
    for (t = 0; t < 62; t++) {
        short *p = P32_GET(g_container_types[t].slots);
        for (k = 0; k < g_container_types[t].capacity; k++) {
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

static void snap(void) { t_region_get(dlo, dhi, dsave); memcpy(pcsave, g_party, sizeof pcsave); }
static void restore(void) { t_region_put(dlo, dhi, dsave); }

/* report of the differences against the snapshot: count and CRC of the offsets and new bytes, in the module data and in the party records */
static void diff(char *out, int allow_lo, int allow_hi)
{
    unsigned i, n, nd = 0, np = 0, bad = 0; unsigned long cd = 0, cp = 0;
    n = t_region_get(dlo, dhi, dnow);
    for (i = 0; i < n; i++) if (dnow[i] != dsave[i]) { nd++; cd = t_crc_long(cd, (long)i); cd = t_crc(cd, dnow + i, 1); }
    for (i = 0; i < sizeof pcsave; i++) if (((unsigned char *)g_party)[i] != pcsave[i]) {
        np++; cp = t_crc_long(cp, (long)i); cp = t_crc(cp, (unsigned char *)g_party + i, 1);
        if ((int)(i % 0x248) < allow_lo || (int)(i % 0x248) >= allow_hi) bad++;
    }
    sprintf(out, "data=%u/%08lx pc=%u/%08lx", nd, cd, np, cp);
    t_prop("party record bytes changed outside the allowed range", bad == 0);
}

static void pc_fill(unsigned long seed)
{
    unsigned i;
    t_seed(seed);
    for (i = 0; i < sizeof g_party; i++) ((unsigned char *)g_party)[i] = (unsigned char)t_rand_n(256);
}

/* inventory with items, many empty */
static void pc_inv(int w, unsigned dens)
{
    int k;
    for (k = 0; k < 21; k++) g_party[w].inv[k] = t_rand_n(100) < dens ? (short)t_rand_n(NITEMS) : -1;
}

int main(void)
{
    int i, j, k, n, c, s, v, f, r, w, cases;
    unsigned long crc, crc2; char dbuf[80];
    t_check("sizeof(struct PC)", sizeof(struct party_member), 0x248);
    t_check("region m1eee0.data known", t_region("m1eee0.data", &dlo, &dhi), 1);
    t_check("region m1eee0.bss known", t_region("m1eee0.bss", &blo, &bhi), 1);
    t_prop("data region fits the save buffer", t_region_size(dlo, dhi) <= sizeof dsave);
    t_region_get(dlo, dhi, dorig);
    mk_items(1);

    /* ---- pure table functions: exhaustive over a wide domain ---- */
    crc = 0; crc2 = 0; n = 0; w = 0; r = 0;
    { char l1[400], l2[400], l3[400]; char *p1 = l1, *p2 = l2, *p3 = l3;
      for (k = -2; k < 0x200; k++) {
          if (item_is_key(k)) { p1 += sprintf(p1, " %x", k); n++; }
          if (item_is_elven_chain(k)) { p2 += sprintf(p2, " %x", k); w++; }
          if (item_is_thief_armour(k)) { p3 += sprintf(p3, " %x", k); r++; }
          crc = t_crc_long(crc, item_is_key(k)); crc2 = t_crc_long(crc2, item_is_thief_armour(k));
      }
      t_line("key.items n=%d%s", n, l1); t_line("potion.items n=%d%s", w, l2); t_line("special.items n=%d%s", r, l3);
      t_line("key.crc=%08lx special.crc=%08lx", crc, crc2);
      t_check("FUN_0001f168 at 0x7fff", item_is_key(0x7fff), 0); t_check("FUN_0001f168 at -1", item_is_key(-1), 0);
      t_check("FUN_0001f168 at 6", item_is_key(6), 1); t_check("FUN_00022128 at 0x10 (via FUN_0001f2b4)", item_is_thief_armour(0x10), 1);
    }
    for (k = 0; k < 16; k++) t_line("mode.%d notbit1=%d", k, inventory_mode_no_right_click(k));
    t_line("mode.neg notbit1=%d,%d", inventory_mode_no_right_click(-1), inventory_mode_no_right_click(-2));
    for (k = 0; k < 9; k++) { char b[100]; char *p = b; for (j = -2; j <= 10; j++) p += sprintf(p, "%d", container_accepts_kind((unsigned)k, j)); t_line("compat.%d b-2..10=%s", k, b); }
    t_line("compat.big a=ffffffff,100 b=%d,%d", container_accepts_kind(0xffffffffUL, 5), container_accepts_kind(0x100, 1));

    /* ---- party member helpers ---- */
    pc_fill(77);
    for (i = 0; i < 4; i++) for (k = 0; k < 6; k++) {
        static const short tv[6] = { -1, 0, 1, 79, 80, 339 };
        short t = tv[k];
        if (k < 5) { g_party[i].inv[16] = t; } else g_party[i].inv[16] = (short)t_rand_n(NITEMS);
        t_line("eee0.i%d.t%d = %d", i, g_party[i].inv[16], party_wears_body_armour(i));
    }
    { int c4 = 0, hit = 0;                                    /* every item as the item in slot 16, class 4 is the only hit */
      for (n = 0; n < NITEMS; n++) { g_party[1].inv[16] = (short)n; if (party_wears_body_armour(1)) { hit++; if (IT(n)[0x2f] != 4) c4++; } }
      t_line("eee0.scan hits=%d notclass4=%d", hit, c4); t_check("FUN_0001eee0 hits that are not class 4", c4, 0); }
    for (cases = 0; cases < 16; cases++) {
        i = cases & 3;
        g_party[i].hp = (short)(t_rand_n(2) ? t_rand_n(200) : -(int)t_rand_n(40)); g_party[i].absorb_extra = (int)(t_rand_n(2000)) - 1000;
        g_party[i].temp_hp = (int)t_rand_n(70000) - 30000;
        t_line("ef14.%d hp=%d f1ea=%d r10b2=%d -> %d", cases, g_party[i].hp, g_party[i].absorb_extra, g_party[i].temp_hp, party_effective_hp(i));
    }
    g_party[2].hp = 0x7fff; g_party[2].absorb_extra = 0x7fffffff; g_party[2].temp_hp = 1;
    t_line("ef14.overflow -> %d", party_effective_hp(2));
    for (i = 0; i < 4; i++) for (k = 0; k < 6; k++) {
        g_party[i].race = (unsigned char)(k < 5 ? k : 0xff); t_line("f368.i%d.race%d = %d", i, g_party[i].race, party_race_is_medium(i));
    }
    for (i = 0; i < 4; i++) for (k = -1; k < 5; k++) {
        g_party[i].inv[12] = (short)k; g_party[i].inv[13] = (short)(k == 3 ? 4 : 3 - k);
        for (v = -1; v < 5; v++) t_line("f2d4.i%d.s12=%d.s13=%d.v%d = %d", i, g_party[i].inv[12], g_party[i].inv[13], v, party_wears_ring(i, v));
    }

    /* ---- item bonus functions, over the whole item table ---- */
    crc = crc2 = 0; n = 0;
    for (k = -1; k < NITEMS; k++) {
        r = item_armour_enchant_bonus(k); w = item_armour_ac_value(k);
        crc = t_crc_long(crc, r); crc2 = t_crc_long(crc2, w);
        if (k >= 0 && k < 24) t_line("ef34/ef70.item%d cls=%d off37=%d base34=%d -> %d,%d", k, IT(k)[0x2f], IT(k)[0x37], (signed char)IT(k)[0x34], r, w);
    }
    t_line("ef34.all crc=%08lx ef70.all crc=%08lx", crc, crc2);
    { int seen[16], cl; memset(seen, 0, sizeof seen);
      for (cl = 0; cl < 16; cl++) { IT(300)[0x2f] = (unsigned char)cl; IT(300)[0x37] = 5; IT(300)[0x34] = 0xfd; t_line("ef34/ef70.class%d off37=5 base34=-3 -> %d,%d", cl, item_armour_enchant_bonus(300), item_armour_ac_value(300)); }
      mk_items(1); }

    /* ---- the open-container flag bytes (module data) ---- */
    snap();
    for (i = 0; i < 4; i++) for (k = 0; k < 8; k += 1) {
        g_party[i].identified = 0x5a5a5a5aL ^ (i << 3); v = party_slot_identified(i, k);
        t_line("f218.i%d.bit%d = %d", i, k, v);
    }
    for (i = 0; i < 4; i++) {                                 /* bit set / clear gated on the inventory slot being occupied */
        for (k = 0; k < 22; k++) {
            for (v = 0; v < 2; v++) {
                for (f = 0; f < 2; f++) {                     /* f: slot occupied or empty */
                    pc_fill(300 + i); g_party[i].inv[k < 21 ? k : 20] = (short)(f ? 5 : -1); g_party[i].identified = v ? 0 : -1;
                    snap(); party_set_slot_identified(i, k, v); diff(dbuf, 0x12b, 0x12f);
                    t_line("f238.i%d.bit%d.val%d.occ%d r10b8=%08lx %s", i, k, v, f, (unsigned long)g_party[i].identified, dbuf);
                    if (k >= 21) break;
                }
            }
        }
    }
    pc_fill(9); g_party[3].inv[2] = 7; g_party[3].identified = 0; snap();
    party_set_slot_identified(3, 2, 3); diff(dbuf, 0x12b, 0x12f); t_line("f238.val3.bit2 r10b8=%08lx %s", (unsigned long)g_party[3].identified, dbuf);
    for (i = 0; i < 62; i++) for (k = 0; k < 8; k++) {
        t_seed(i * 8 + k); for (j = 0; j < 62; j++) { unsigned char *fl = (unsigned char *)&g_container_types[j].id_mask; *fl = (unsigned char)t_rand_n(256); }
        snap(); v = container_slot_identified(i, k);
        container_set_slot_identified(i, k, 1); crc = region_crc(); r = container_slot_identified(i, k); w = ((unsigned char *)&g_container_types[i].id_mask)[0];
        restore(); container_set_slot_identified(i, k, 0); crc2 = region_crc(); s = container_slot_identified(i, k); c = ((unsigned char *)&g_container_types[i].id_mask)[0];
        diff(dbuf, 0, 0x248); restore();
        if (k == 0 || k == 7 || i % 13 == 0) t_line("f274/f290.t%d.bit%d get=%d set1=%d,%02x,%08lx set0=%d,%02x,%08lx %s", i, k, v, r, w, crc, s, c, crc2, dbuf);
        crc = 0;
    }
    t_region_put(dlo, dhi, dorig);
    { unsigned char *fl = (unsigned char *)&g_container_types[5].id_mask; *fl = 0; snap(); container_set_slot_identified(5, 2, 3); t_line("f290.val3.bit2 flags=%02x", *fl);
      diff(dbuf, 0, 0x248); t_line("f290.val3.bit2 %s", dbuf); t_region_put(dlo, dhi, dorig); }

    /* ---- container recursion: contents, search, removal, weights ---- */
    for (c = 0; c < 3; c++) {
        static const unsigned dens[3] = { 100, 60, 25 };
        mk_slots(500 + c, dens[c]);
        crc = 0; n = 0;
        for (i = 0; i < NITEMS; i++) {
            int hits = 0; unsigned long hc = 0;
            for (j = 0; j < NITEMS; j++) { r = item_container_holds((short)i, (short)j); hits += r; hc = t_crc_long(hc, r); }
            if (IT(i)[0x2f] == 1 && i < 120) t_line("f390.d%d.a%d(type %d) hits=%d crc=%08lx", c, i, IT(i)[0x31], hits, hc);
            crc = t_crc_long(crc, hits); crc = t_crc_long(crc, (long)hc);
            if (hits) n++;
        }
        t_line("f390.d%d.all items-with-hits=%d crc=%08lx", c, n, crc);
        t_check("FUN_0001f390 (a, a)", item_container_holds(5, 5), 1);
        crc = 0;
        for (t_seed(c), i = 0; i < 62; i++) { r = item_container_weight(i); crc = t_crc_long(crc, r); if (i < 24 || i == 61) t_line("f5f8.d%d.type%d = %d", c, i, r); }
        t_line("f5f8.d%d.all crc=%08lx", c, crc);
    }
    mk_slots(512, 100);
    { int ok = 1; for (i = 0; i < 4; i++) if (item_container_weight(0x14) != IT(0x50)[0x30]) ok = 0; t_prop("FUN_0001f5f8(0x14) is the weight byte of item 0x50", ok);
      IT(0x50)[0x30] = 200; t_line("f5f8.type20 with item 0x50 weight 200 = %d (%d)", item_container_weight(0x14), (int)item_container_weight(0x14)); mk_items(1); mk_slots(512, 100); }
    snap();
    for (cases = 0; cases < 400; cases++) {                   /* removal: item present somewhere in the tree, or not */
        int a = -1, b, found = 0, tt, tries;
        mk_slots(900 + cases, cases % 3 == 0 ? 100 : 55); snap();
        for (tries = 0; tries < 50; tries++) { a = (int)t_rand_n(NITEMS); if (IT(a)[0x2f] == 1) break; }
        if (cases % 7 == 0) a = 0x50;
        tt = IT(a)[0x2f] == 1 ? (signed char)IT(a)[0x31] : 0;
        b = -1;
        if (IT(a)[0x2f] == 1 && tt >= 0 && tt < 62 && cases % 5 != 4) {
            for (tries = 0; tries < 8; tries++) { k = (int)t_rand_n(g_container_types[tt].capacity); if (P32_GET(g_container_types[tt].slots)[k] != -1) { b = P32_GET(g_container_types[tt].slots)[k]; break; } }
            if (b != -1 && cases % 5 == 3) {                  /* go one level down if possible */
                if (IT(b)[0x2f] == 1) { int t2 = (signed char)IT(b)[0x31]; for (tries = 0; tries < 8; tries++) { k = (int)t_rand_n(g_container_types[t2].capacity); if (P32_GET(g_container_types[t2].slots)[k] != -1) { b = P32_GET(g_container_types[t2].slots)[k]; break; } } }
            }
        }
        if (b == -1) b = (int)t_rand_n(NITEMS);
        found = item_container_holds((short)a, (short)b);
        crc = region_crc();
        for (k = 0; k < 62; k++) *((unsigned char *)&g_container_types[k].id_mask) = 0xff;
        snap();
        r = item_container_remove((short)a, (short)b);
        diff(dbuf, 0, 0);
        t_line("f40c.%d a=%d b=%d reach=%d removed=%d before=%08lx %s still=%d", cases, a, b, found, r, crc, dbuf, item_container_holds((short)a, (short)b));
        restore();
    }

    /* ---- party carries / removes an item (hand and member inventories) ---- */
    for (cases = 0; cases < 300; cases++) {
        int b, seen = 0; short hand;
        pc_fill(1200 + cases); mk_slots(1300 + cases, 50);
        for (i = 0; i < 4; i++) { pc_inv(i, 40); if (t_rand_n(4) == 0) g_party[i].status |= 0x8000; else g_party[i].status &= 0x7fff; }
        hand = (short)(t_rand_n(4) == 0 ? -1 : (int)t_rand_n(NITEMS)); g_held_item = hand;
        i = (int)t_rand_n(5);                                  /* what to look for: from the hand, a slot, an inner item, nothing */
        b = (int)t_rand_n(NITEMS);
        if (i == 0 && hand != -1) b = hand;
        if (i == 1) { j = (int)t_rand_n(4); k = (int)t_rand_n(21); if (g_party[j].inv[k] != -1) b = g_party[j].inv[k]; }
        if (i == 2) { for (j = 0; j < 4 && !seen; j++) for (k = 0; k < 21 && !seen; k++) { int h = g_party[j].inv[k]; if (h != -1 && IT(h)[0x2f] == 1) { int t2 = (signed char)IT(h)[0x31]; if (t2 >= 0 && t2 < 62) { int q; for (q = 0; q < g_container_types[t2].capacity; q++) if (P32_GET(g_container_types[t2].slots)[q] != -1) { b = P32_GET(g_container_types[t2].slots)[q]; seen = 1; break; } } } } }
        r = party_has_item((short)b);
        t_line("f4b0.%d hand=%d b=%d gone=%02x%02x%02x%02x -> %d", cases, hand, b, g_party[0].status >> 15, g_party[1].status >> 15, g_party[2].status >> 15, g_party[3].status >> 15, r);
        snap(); hand_calls = 0; hand_arg = 0;
        party_remove_item(b); diff(dbuf, 0x40, 0x12f);
        t_line("f540.%d b=%d hand=%d->%d fakecalls=%d,%d %s after=%d", cases, b, hand, g_held_item, hand_calls, hand_arg, dbuf, party_has_item((short)b));
        restore();
    }
    g_held_item = -1;

    /* ---- weights and the experience band ---- */
    for (cases = 0; cases < 40; cases++) {
        pc_fill(1700 + cases); mk_slots(1750 + cases, 60); pc_inv(cases & 3, cases % 4 == 0 ? 100 : 50);
        t_line("fd84.%d half-weight=%d", cases, party_carried_weight(cases & 3));
    }
    for (c = 0; c < 4; c++) for (k = 0; k < 8; k++) {         /* the hands' weights are not in the 21 slots: check the table range */
        pc_fill(1800 + c); pc_inv(c, 100); g_party[c].inv[k] = -1;   /* item numbers inside the table: random ones read memory outside it, which moves with the program's layout */
        t_line("fd84.i%d.clear%d = %d", c, k, party_carried_weight(c));
    }
    mk_items(1); for (k = 0; k < 62; k++) *((unsigned char *)&g_container_types[k].id_mask) = 0;
    for (n = 0; n <= 30; n++) {                               /* party_max_carry: table row n-2 + band, column 4 */
        char b[130]; unsigned long hc = 0; int lv, last = -1; char *p = b; *p = 0;
        for (lv = 0; lv < 256; lv++) {
            g_party[1].ability[0][0] = (unsigned char)n; g_party[1].ability[6][0] = (unsigned char)lv; r = party_max_carry(1); hc = t_crc_long(hc, r);
            if (r != last && p - b < 100) { p += sprintf(p, " %d:%d", lv, r); } last = r;
        }
        t_line("fde4.f32=%d crc=%08lx changes%s", n, hc, b);
    }
    for (c = 0; c < 24; c++) {                                /* party_encumbrance_level: class byte, sub value, load */
        static const unsigned char lvs[] = { 0, 1, 0x32, 0x33, 0x4b, 0x4c, 0x5a, 0x5b, 0x63, 0x64, 0x65, 0xff };
        int li;
        for (li = 0; li < (int)sizeof lvs; li++) {
            char b[200]; char *p = b; int lastr = -1, s2; *p = 0;
            if (c != 0x12 && li > 0) break;                   /* the level byte only matters for class 0x12 */
            if (c == 0 || c == 1) { if (li == 0) { /* classes 0 and 1 index rows -2 and -1: before the table, deterministic but not a table row */ } else break; }
            for (s2 = 0; s2 <= 300; s2++) {
                int ww = s2; g_party[2].inv[0] = 300; g_party[2].inv[1] = 301;
                for (k = 2; k < 21; k++) g_party[2].inv[k] = -1;
                IT(300)[0x2f] = 0; IT(301)[0x2f] = 0; IT(300)[0x30] = (unsigned char)(ww > 255 ? 255 : ww); IT(301)[0x30] = (unsigned char)(ww > 255 ? ww - 255 : 0);
                *((unsigned char *)&g_party[2] + 0x33) = (unsigned char)c; *((unsigned char *)&g_party[2] + 0x3f) = lvs[li];
                r = party_encumbrance_level(2);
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
          g_party[c].inv[s] = (short)ci;
          bi = (int)t_rand_n(NITEMS + 6);
          if (bi >= NITEMS) { static const short sp[6] = { -1, 0x50, 0x114, 0x115, 0x128, 0x2a }; bi = sp[bi - NITEMS]; }
          if (cases % 9 == 0) { int tt2 = (signed char)IT(ci)[0x31]; if (tt2 >= 0 && tt2 < 62) { int q; for (q = 0; q < 62; q++) *((unsigned char *)&g_container_types[q].id_mask) = 0; } }
          f = (int)t_rand_n(2); g_draw_page = (int)t_rand_n(256); snd_calls = 0; snd_arg = -1;
          snap();
          r = container_put_item(c, s, bi, f);
          diff(dbuf, 0, 0);
          res[r != 0]++;
          if (cases < 200 || r) t_line("21404.%d c%d s%d cont=%d(type %d kind %d) n=%d f=%d -> %d snd=%d,%d %s", cases, c, s, ci, (signed char)IT(ci)[0x31], g_container_types[(signed char)IT(ci)[0x31] & 63].kind, bi, f, r, snd_calls, snd_arg, dbuf);
          restore();
      }
      t_line("21404.summary refused=%d accepted=%d", res[0], res[1]); }

    /* ---- level / charge bookkeeping ---- */
    for (cases = 0; cases < 80; cases++) {
        int iv, nn; pc_fill(2500 + cases); i = cases & 3;
        g_party[i].inv[20] = (short)((cases & 4) ? 0x54 : (cases & 8 ? 0x53 : t_rand_n(NITEMS)));
        *((unsigned char *)&g_party[i] + 0x33) = (unsigned char)(cases % 11 == 0 ? 0x14 : t_rand_n(0x1c));
        g_party[i].item_strength_saved[0] = (int)((cases & 16) ? 0x14 - (int)t_rand_n(3) : t_rand_n(0x1c));
        nn = (int)t_rand_n(12) - (cases % 13 == 0 ? 3 : 0);
        iv = member_base_strength(i);
        snap();
        r = member_add_strength(i, nn); diff(dbuf, 0x33, 0x1ba);
        t_line("2202c/22098.%d i%d inv20=%d type=%d t1b6=%d n=%d: before=%d -> %d now=%d type=%d t1b6=%d %s", cases, i, g_party[i].inv[20], *((unsigned char *)&pcsave[0] + i * 0x248 + 0x33), *(int *)(pcsave + i * 0x248 + 0x1b6), nn, iv, r, member_base_strength(i), *((unsigned char *)&g_party[i] + 0x33), g_party[i].item_strength_saved[0], dbuf);
    }
    { static const int olds[] = { 0, 0x53, 0x54, 0x55 }; int oi, ni;
      for (oi = 0; oi < 4; oi++) for (ni = 0; ni < 4; ni++) for (k = 0; k < 3; k++) {
          pc_fill(2700 + oi * 16 + ni * 4 + k); i = k + 1; snap();
          party_glove_item_effects(i, olds[oi], olds[ni]); diff(dbuf, 0x33, 0x1ba);
          t_line("220bc.old%x.new%x.v%d type %d->%d dex(+35) %d->%d t1b6 %d->%d %s", olds[oi], olds[ni], k, pcsave[i * 0x248 + 0x33], *((unsigned char *)&g_party[i] + 0x33),
                 pcsave[i * 0x248 + 0x35], g_party[i].ability[1][1], *(int *)(pcsave + i * 0x248 + 0x1b6), g_party[i].item_strength_saved[0], dbuf);
      } }
    t_line("hooks: stray calls hand=%d snd=%d", hand_calls, snd_calls);
    return t_done();
}
