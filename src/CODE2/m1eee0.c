#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct HS *g_doll_hotspots;
/* BSS end */
#include "codes.h"
#include "c2amap.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2inv.h"
#include "c2items.h"
#include "c2lib.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2spbook.h"
#include "c2story.h"
#include "c2world.h"
/* Inventory screen: the paper doll and item grid of the four party members, the open container windows, the item
   cursor, moving items between hand, pack, equipment slots and containers, carried weight and encumbrance, armour
   class, and the item helper predicates (keys, elven chain, thief armour, rings).
   Main entry points: inventory_enter / inventory_loop (the screen), party_armour_class, party_encumbrance_level,
   party_has_item / party_remove_item, party_set_slot_identified, container_put_item, member_scribe_scroll. */

/* Views of the first record of g_container_types (record of 10 bytes: container kind +4, slot list pointer +5,
   identified bits +9), of g_encumbrance_limits and of g_open_container. */
#define g_container_type0_kind ((unsigned char *)((char *)g_container_types + 0x4))
#define g_container_type0_slots_v (*(short * *)((char *)g_container_types + 0x5))
#define g_container_type0_slots_p g_container_type0_slots_v
#define g_container_type0_idflags (*(unsigned char *)((char *)g_container_types + 0x9))
#pragma pack(1)
#pragma pack()
extern struct container_type g_container_types[];
extern unsigned short g_encumbrance_limits[][5];
#define g_encumbrance_limit_max0 (*(unsigned short *)((char *)g_encumbrance_limits + 0x8))
#define g_open_container0_type ((unsigned char *)((char *)g_open_container + 0x1))
#define g_open_container0_st_signed ((signed char *)((char *)g_open_container + 0x2))
#define g_open_container0_st g_open_container0_st_signed
#define g_open_container0_item ((unsigned char *)((char *)g_open_container + 0x3))
/* party_wears_body_armour: 1 when member i wears an item of class ITEM_CLASS_ARMOUR (4) in the body slot (inv[SLOT_BODY]), else 0. */
#include "world.h"
#include "chars.h"

int party_wears_body_armour(int i)
{
    int t = g_party[i].inv[SLOT_BODY];
    if (t != -1 && ((unsigned char *)g_item_types)[t * 0x41 + 0x2f] == 4) return 1; /* STANDIN: if / return 1 / return 0 instead of the returned condition - orders the i * MEMBER_SIZE / t tie as the original under -oa */
    return 0;
}

/* party_effective_hp: Current hit points of member i plus the two absorbing pools (+0x1ea, +0x113): the value shown by the health bars. */
 
int party_effective_hp(int i)
{
    int r = g_party[i].hp;
    r += g_party[i].absorb_extra;
    r += g_party[i].temp_hp;
    return r;
}

/* item_armour_enchant_bonus: Armour-class bonus from the enchantment of item i (-byte +0x37) for classes 2..8, 0 for -1. */
#include "world.h"

int item_armour_enchant_bonus(int i)
{
    unsigned char *p; int r, t;
    if (i == -1) return 0;
    r = 0;
    { int c; c = i; i = c; } /* STANDIN: copy out and back on i, its memory temp gets savings so the item-table load temps keep their order under -oa */
    p = (unsigned char *)g_item_types + i * 0x41;
    t = p[0x2f];
    if (t >= 2 && t <= 8) r = -p[0x37];
    { int c; c = r; r = c; } /* STANDIN: copy out and back, +4 savings for r so it sorts ahead of t and the i copy (EDX as in the original) under -oa */
    return r;
}

/* item_armour_ac_value: Total armour value of item it: base value (signed byte +0x34) plus its enchantment bonus. */
#include "world.h"
 
int item_armour_ac_value(int it)
{
    int r;
    if (it == -1) return 0;
    r = *(signed char *)(((char *)g_item_types) + it * 0x41 + 0x34);
    r += item_armour_enchant_bonus(it);
    return r;
}

 

/* party_armour_class: Armour class of member i: base, worn armour, helm, shield, dexterity, encumbrance, armor spell, ring of protection. */
#include "world.h"
#define M000718e0_iO ((char *)&g_party)

 extern signed char g_dex_adj_and_slot_store[];   /* the table is indexed from 1: 0x56faf = g_dex_adj_and_slot_store - 1 */
#define CS(i, o) (*(short *)(M000718e0_iO + (i) * MEMBER_SIZE + (o)))

/* party_armour_class: Armour class of member i: base, worn armour, helm, shield, dexterity, encumbrance, armor spell, ring of protection. */
int party_armour_class(int i)
{
    int it, lv, ac, f;
    ac = *(signed char *)(M000718e0_iO + i * MEMBER_SIZE + 0x1b);
    ac += item_armour_ac_value(CS(i, 0x60));
    if (CS(i, 0x68) == 0x51 && !party_wears_body_armour(i)) {
        if (ac > 5) ac = 5;
        ac += item_armour_enchant_bonus(CS(i, 0x60));
    }
    ac += item_armour_ac_value(CS(i, 0x62));
    ac += (g_dex_adj_and_slot_store - 1)[*(unsigned char *)(M000718e0_iO + i * MEMBER_SIZE + 0x35)];
    it = CS(i, 0x5c);
    if (it != -1 && member_hand_usable(i, 0)) ac += item_armour_ac_value(it);
    it = CS(i, 0x5e);
    if (it != -1 && member_hand_usable(i, 1)) ac += item_armour_ac_value(it);
    lv = party_encumbrance_level(i);
    if (lv == 3) ac++;
    if (lv == 4) ac += 3;
    f = *(int *)(M000718e0_iO + i * MEMBER_SIZE + 0x132);
    if ((f & 1) && ac > 6 && !party_wears_body_armour(i)) ac = 6;
    if (f & 0x80) ac -= 2;
    if (party_wears_ring(i, 0x46)) ac--;
    return ac;
}

#undef M000718e0_iO
#undef CS
/* item_is_key: 1 for the thirteen key items (6, 0x109, 0x10e, ...). */
int item_is_key(int k)
{
    if (k == 6) return 1;
    if (k == 0x109) return 1;
    if (k == 0x10e) return 1;
    if (k == 0x120) return 1;
    if (k == 0x127) return 1;
    if (k == 0x131) return 1;
    if (k == 0x134) return 1;
    if (k == 0x135) return 1;
    if (k == 0x13b) return 1;
    if (k == 0x13d) return 1;
    if (k == 0x141) return 1;
    if (k == 0x146) return 1;
    if (k == 0x147) return 1;
    return 0;
}

/* party_slot_identified: Identified flag of inventory slot bit of member i (bit in +0x12b). */
unsigned char party_slot_identified(int i, int bit) { return (g_party[i].identified & (1 << bit)) >> bit; }

/* party_set_slot_identified: Set or clear the identified flag of slot bit of member i, only when the slot holds an item. */
#define g_member0_inv (*(short *)((char *)&g_party + 64)) /* STANDIN: view, g_party + 0x40 */
 
void party_set_slot_identified(int i, int bit, int val)
{
    if (((short *)((char *)&g_member0_inv + i * MEMBER_SIZE))[bit] != -1) {
        g_party[i].identified &= ~(1 << bit);
        g_party[i].identified |= val << bit;
    }
}

/* container_slot_identified: Identified flag of slot bit inside container type i (bit of the type mask byte). */
unsigned char container_slot_identified(int i, int bit) { return (*((unsigned char *)&g_container_type0_idflags + i * 10) & (1 << bit)) >> bit; }

#define FLAGS(i) (*((unsigned char *)&g_container_type0_idflags + (i) * 10))
/* container_set_slot_identified: Set or clear the identified bit of slot bit in container type i. */
void container_set_slot_identified(int i, int bit, int val)
{
    FLAGS(i) &= ~(1 << bit);
    FLAGS(i) |= val << bit;
}

#undef FLAGS
/* item_is_elven_chain and item_is_thief_armour (same module: the first is expanded inline into the second) */
/* item_is_elven_chain: 1 for items 0x10 and 0x5f, the armour an elven mage may wear and still cast. */
int item_is_elven_chain(int k)
{
    if (k == 0x10) return 1;
    if (k == 0x5f) return 1;
    return 0;
}

/* party_wears_ring: 1 when member i carries item v in one of the two ring slots (inv[12], inv[13]). */

int party_wears_ring(int i, int v)
{
    if (g_party[i].inv[SLOT_RING0] == v) return 1;
    if (g_party[i].inv[SLOT_RING1] == v) return 1;
    return 0;
}

/* inventory_draw_item_icon: Draw the icon (sprite c) of item i at (a,b); with detect magic active and a magic item draw it in the magic palette. */
#include "world.h"
extern void gfx_draw_res_remap(int, int, int, int, int, void *); extern void gfx_draw_res(int, int, int, int, int);
extern short g_detect_magic_count[]; /* STANDIN: declared as an array - under -oa the scalar is a zero-savings memory node that flips the item-offset tie; the element is none, same compare */ extern unsigned char g_status_tint_5[];
void inventory_draw_item_icon(int a, int b, int c, int i)
{
    if (g_detect_magic_count[0]) { /* STANDIN: element 0 of the array view */
        unsigned char *m = ((unsigned char *)g_item_types) + i * 0x41;
        if (m[0x37] || *(short *)(m + 0x32)) { gfx_draw_res_remap(0, a, b, c, 1, g_status_tint_5); return; }
    }
    gfx_draw_res(0, a, b, c, 1);
}

/* party_race_is_medium: 0 for the small races (halfling 2, gnome 3, dwarf 4), 1 otherwise: selects the paper-doll variant. */
int party_race_is_medium(int i)
{
    if (g_party[i].race == RACE_DWARF || g_party[i].race == RACE_GNOME || g_party[i].race == RACE_HALFLING) return 0;
    return 1;
}

/* item_container_holds: 1 when container item a is item b or contains it (recursive through nested containers). */
#include "world.h"
  extern struct container_type g_container_types[];
int item_container_holds(short a, short b)
{
    int k, t; short *p; char *m;
    if (a == b) return 1;
    m = ((char *)g_item_types) + a * 0x41;
    if ((unsigned char)m[0x2f] == 1) {
        t = (signed char)m[0x31];
        { int c; c = t; t = c; } /* STANDIN: copy out and back, +4 savings for t so the item-offset temps keep the original order under -oa */
        p = *(short **)((char *)&g_container_type0_slots_p + t * 10);
        for (k = 0; k < *((unsigned char *)&g_container_types + t * 10); p++, k++)
            if (*p != -1 && item_container_holds(*p, b)) return 1;
    }
    return 0;
}

/* container_set_slot_identified: Set or clear the identified bit of slot bit in container type i. */

#define FLAGS(i) (*((unsigned char *)&g_container_type0_idflags + (i) * 10))

/* item_container_remove: Remove item b from inside container item a (recursive) and clear the slot flag. */
#include "world.h"
  extern struct container_type g_container_types[];

int item_container_remove(short a, short b)
{
    int off; short *p; int k; int t;
    off = a * 0x41;
    if ((unsigned char)((char *)g_item_types)[off + 0x2f] == 1) {
        t = (signed char)((char *)g_item_types)[off + 0x31];
        p = *(short **)((char *)&g_container_type0_slots_p + t * 10);
        for (k = 0; k < *((unsigned char *)&g_container_types + t * 10); p++, k++) {
            if (*p != -1) {
                if (*p == b) {
                    *p = -1;
                    container_set_slot_identified(t, k, 0);
                    return 1;
                }
                if (item_container_remove(*p, b)) return 1;
            }
        }
    }
    return 0;
}

#undef FLAGS
/* party_has_item: 1 when the hand or any slot (also inside containers) of an active member holds item b. */
#include "chars.h"
#define g_member0_flags (g_party[0].status)

int party_has_item(short b)
{
    int off, k;
    if (g_held_item != -1) {
        if (item_container_holds(g_held_item, b)) return 1;
    }
    for (off = 0; off < 0x920; off += MEMBER_SIZE) {
        if (!(*(unsigned short *)((char *)&g_member0_flags + off) & 0x8000)) {
            for (k = 0; k < 21; k++) {
                if (*(short *)((char *)&g_member0_inv + off + k * 2) != -1) {
                    if (item_container_holds(*(short *)((char *)&g_member0_inv + off + k * 2), b)) return 1;
                }
            }
        }
    }
    return 0;
}

/* party_remove_item: Remove item from the hand or from any member pack or container. */
#include "chars.h"

#define SLOT(off, j) (*(short *)((char *)&g_member0_inv + (off) + (j) * 2))
void party_remove_item(int item)
{
    int k, j, off;
    if (g_held_item != -1) {
        if (g_held_item == item) { cursor_set_held_item(-1, 0); return; }
        if (item_container_remove(g_held_item, item)) return;
    }
    for (k = 0, off = 0; k < 4; k++, off += MEMBER_SIZE) {
        if (!(*(unsigned short *)((char *)&g_member0_flags + off) & 0x8000)) {
            for (j = 0; j < 21; j++) {
                if (SLOT(off, j) != -1) {
                    if (SLOT(off, j) == item) {
                        SLOT(off, j) = -1;
                        party_set_slot_identified(k, j, 0);
                    } else if (item_container_remove(SLOT(off, j), item)) return;
                }
            }
        }
    }
}

#undef SLOT
/* item_container_weight: Total weight of the contents of container type t (nested containers included, type 0x14 special). */
#include "world.h"
#define g_container_types ((unsigned char *)&g_container_types)
#undef g_container_type0_slots_p
#define g_container_type0_slots_p ((char *)&g_container_type0_slots_v)
  
/* item_container_weight: Total weight of the contents of container type t (nested containers included, type 0x14 special). */
int item_container_weight(int t)
{
    unsigned short w = 0; int k; short *p; unsigned char *m;
    if (t != 0x14) {
        for (k = 0, p = *(short **)(g_container_type0_slots_p + t * 10); k < g_container_types[t * 10]; p++, k++) {
            if (*p != -1) {
                m = ((unsigned char *)g_item_types) + *p * 0x41;
                w += m[0x30];
                if (m[0x2f] == 1) w += item_container_weight((signed char)m[0x31]);
            }
        }
    } else {
        { unsigned short v; v = (unsigned char)((char *)g_item_types)[0x1480]; w = v; } /* STANDIN: through a named same-width temp - one more in-block node orders the item-offset tie under -oa (recipe 238) */
    }
    return w;
}

#undef g_container_types
#undef g_container_type0_slots_p
#define g_container_type0_slots_p g_container_type0_slots_v
/* inventory_draw_title_bar: Draw the decorated description bar with text s centred. */
int rand(void);
extern int text_width(char *, int); extern void gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int);
void inventory_draw_title_bar(char *s)
{
    int w, x, x4, lim, lim2;
    w = text_width(s, 1) + 16;
    w = w / 2 + 3;
    w &= 0xfffc;
    w = 0xa0 - w;
    if (w % 8 == 0) w -= 4;
    if ((w + 4) % 0x50 == 0) w -= 8;
    lim = 0x138 - w;
    lim2 = 0x140 - w;
    for (x = w, x4 = w + 4; x < lim2; x += 8, x4 += 8) {
        if (x == w) gfx_draw_res(0, 0x62, x, 3, 2);
        else if (x < lim) {
            if (x4 % 0x50 == 0) gfx_draw_res(1, 0x62, x, 3, 2);
            else gfx_draw_res(((unsigned)(rand() * 3) >> 15) + 2, 0x62, x, 3, 2);
        } else gfx_draw_res(5, 0x62, x, 3, 2);
    }
    text_draw_centred(0x65, 0, 0x140, s, 1);
}

/* inventory_describe_item: Show the description line of an item: name, enchantment when identified, damage or AC, weight, capacity or charges. */
#include <string.h>
#include <stdlib.h>
#include "world.h"
#define g_container_types ((struct container_type *)&g_container_types)
struct IT { char name[0x2f]; unsigned char cls, wt; signed char sub; unsigned char p0, p1; signed char acb; unsigned short fl; unsigned char ac, d[6], y[3]; };
  extern char g_text_buf[], *g_charges_label; extern unsigned char g_desc_msg_active, g_item_charges[]; extern void *g_desc_bar_save; /* void * as in the module's other files (was int) */
extern void gfx_put_block(int, int, int, int, int), res_string_get(char *, int); extern char *str_int_to_dec(int), *str_long_to_dec(int);
 extern unsigned pf_ticks(void);
/* inventory_describe_item: Show the description line of an item: name, enchantment when identified, damage or AC, weight, capacity or charges. */
void inventory_describe_item(int item, int ident)
{
    int hi; int lo; unsigned short w; char t[4]; unsigned char *p; /* STANDIN: hi declared before lo - the declaration order flips the item-pointer load / sum tie (t86 / t87) under -oa */
    gfx_put_block((int)g_desc_bar_save, 0x62, 0, 0x10, 0x140);
    if (g_desc_msg_active) {
        inventory_draw_title_bar(g_text_buf);
        return;
    }
    res_string_get(t, 0x3f);
    if (item == -1) return;
    strcpy(g_text_buf, ((struct IT *)g_item_types)[item].name);
    if (((struct IT *)g_item_types)[item].ac && ident) {
        strcat(g_text_buf, " +");
        strcat(g_text_buf, str_int_to_dec(((struct IT *)g_item_types)[item].ac));
    }
    strcat(g_text_buf, "; ");
    switch (((struct IT *)g_item_types)[item].cls) {
    case 9: case 10: case 11:
        p = ((struct IT *)g_item_types)[item].d;
        lo = p[0] + p[2];
        hi = p[2] + p[0] * p[1];
        res_string_get(g_text_buf + strlen(g_text_buf), 0x3e);
        strcat(g_text_buf, " ");
        strcat(g_text_buf, str_int_to_dec(lo));
        strcat(g_text_buf, "-");
        strcat(g_text_buf, str_int_to_dec(hi));
        p = ((struct IT *)g_item_types)[item].d + 3;
        lo = p[0] + p[2];
        hi = p[2] + p[0] * p[1];
        strcat(g_text_buf, "/");
        strcat(g_text_buf, str_int_to_dec(lo));
        strcat(g_text_buf, "-");
        strcat(g_text_buf, str_int_to_dec(hi));
        strcat(g_text_buf, "; ");
        break;
    case 2: case 3: case 4:
        res_string_get(g_text_buf + strlen(g_text_buf), 0x40);
        strcat(g_text_buf, " ");
        strcat(g_text_buf, str_int_to_dec(-((struct IT *)g_item_types)[item].acb));
        strcat(g_text_buf, "; ");
        break;
    }
    res_string_get(g_text_buf + strlen(g_text_buf), 0x3d);
    w = ((struct IT *)g_item_types)[item].wt;
    if (((struct IT *)g_item_types)[item].cls == 1) w += item_container_weight(((struct IT *)g_item_types)[item].sub);
    strcat(g_text_buf, str_long_to_dec(w / 2));
    if (w & 1) strcat(g_text_buf, ".5");
    if (((struct IT *)g_item_types)[item].cls == 1) {
        if (g_container_types[((struct IT *)g_item_types)[item].sub].max_weight != 0x7f) {
            strcat(g_text_buf, "; ");
            res_string_get(g_text_buf + strlen(g_text_buf), 0x41);
            strcat(g_text_buf, " ");
            strcat(g_text_buf, str_int_to_dec(g_container_types[((struct IT *)g_item_types)[item].sub].max_weight));
        }
    } else if ((((struct IT *)g_item_types)[item].sub || item == 0x4a) && ident) {
        strcat(g_text_buf, g_charges_label);
        strcat(g_text_buf, str_int_to_dec(g_item_charges[((struct IT *)g_item_types)[item].sub]));
    }
    srand(item);
    inventory_draw_title_bar(g_text_buf);
    srand(pf_ticks());
}

#undef g_container_types
#pragma pack()
/* party_carried_weight: Half the sum of the weights of the 21 item slots of member i (containers included). */
#include "world.h"
  
#define MON(s,o) (((char *)g_item_types)[(s) * 0x41 + (o)])
int party_carried_weight(int i)
{
    int sum = 0, k, s;
    for (k = 0; k < 21; k++) {
        s = *(short *)((char *)&g_member0_inv + i * MEMBER_SIZE + k * 2);
        if (s != -1) {
            sum += (unsigned char)MON(s, 0x30);
            if ((unsigned char)MON(s, 0x2f) == 1) sum += item_container_weight((signed char)MON(s, 0x31));
        }
    }
    return sum / 2;
}

#undef MON
/* party_max_carry: Maximum weight member i can carry, from the base strength (+0x32/+0x3e) via the encumbrance table. */
 
int party_max_carry(int i)
{
    int n = g_party[i].ability[ABIL_STR][AB_ROLLED];
    int lv = g_party[i].ability[ABIL_STR_PCT][AB_ROLLED];
    if (lv >= 1 && lv <= 0x32) n += 1;
    if (lv >= 0x33 && lv <= 0x4b) n += 2;
    if (lv >= 0x4c && lv <= 0x5a) n += 3;
    if (lv >= 0x5b && lv <= 0x63) n += 4;
    if (lv == 100) n += 5;
    return *(unsigned short *)((char *)&g_encumbrance_limit_max0 + (n - 2) * 10);
}

/* party_encumbrance_level: Encumbrance band 0..4 of member i (unencumbered, light, moderate, heavy, severe) from carried weight and strength. */
  extern unsigned short g_encumbrance_limits[][5];
int party_encumbrance_level(int i)
{
    int c, v, x, k;
    c = *((unsigned char *)&g_member0_abilities + i * MEMBER_SIZE);
    if (c == 0x12) {
        v = *((unsigned char *)&g_member0_byte3f + i * MEMBER_SIZE);
        if (v >= 1 && v <= 0x32) c++;
        if (v >= 0x33 && v <= 0x4b) c += 2;
        if (v >= 0x4c && v <= 0x5a) c += 3;
        if (v >= 0x5b && v <= 0x63) c += 4;
        if (v == 0x64) c += 5;
    }
    c -= 2;
    x = party_carried_weight(i);
    for (k = 0; k < 5; k++) if (x <= g_encumbrance_limits[c][k]) return k;
    return 4;
}

#define text_draw_centred ((void (*)(int, int, int, void *, int))text_draw_centred)
/* inventory_draw_ac_badge: Draw the AC badge of member a with the encumbrance icon frame and the armour class number. */
 extern void gfx_draw_res(int, int, int, int, int);  extern void *str_int_to_dec(int); 
void inventory_draw_ac_badge(int a)
{
    gfx_draw_res(party_encumbrance_level(a), 0x10, g_panel_y + 0x44, 0x11, 2);
    gfx_draw_res(0, 0x10, g_panel_y + 0x38, 0x10, 2);
    text_draw_centred(0x16, g_panel_y + 0x38, 0xe, str_int_to_dec(party_armour_class(a)), 0);
}

#undef text_draw_centred
#define M000718e0_iO ((char *)&g_party)
#define gfx_draw_res_remap ((void (*)(int, int, int, int, int, unsigned char *))gfx_draw_res_remap)
/* inventory_draw_portrait_box: Draw the portrait box of member i: frame, name, portrait (sex, face, possessed variant), health bar, AC badge, effect and ailment icons. */
extern void text_draw_centred(int, int, int, char *, int);

extern int g_panel_y, g_res_base_portraits;  extern unsigned char g_status_tint_0_2[];
#define CB(i, o) (*(unsigned char *)(M000718e0_iO + (i) * MEMBER_SIZE + (o)))
#define CS(i, o) (*(short *)(M000718e0_iO + (i) * MEMBER_SIZE + (o)))
#define CU(i, o) (*(unsigned short *)(M000718e0_iO + (i) * MEMBER_SIZE + (o)))
#define CI(i, o) (*(int *)(M000718e0_iO + (i) * MEMBER_SIZE + (o)))
/* inventory_draw_portrait_box: Draw the portrait box of member i: frame, name, portrait (sex, face, possessed variant), health bar, AC badge, effect and ailment icons. */
void inventory_draw_portrait_box(int i)
{
    int r, pic, hp, mx, bar, y;
    gfx_draw_resource_picture(0, g_panel_y, 0, 2);
    text_draw_centred(2, g_panel_y, 0x50, M000718e0_iO + i * MEMBER_SIZE, 1);
    r = party_status_icon(i);
    pic = CB(i, 0x13) * 0x17 + g_res_base_portraits + *(signed char *)(M000718e0_iO + i * MEMBER_SIZE + 0x12);
    if (CU(i, 0x10) & 0x100) pic += 0x2e;
    gfx_draw_res_remap(0, 0x10, g_panel_y + 3, pic, 1, g_status_tint_0_2 + r * 0x100);
    if (!(CU(i, 0x10) & 0x4000)) {
        hp = CS(i, 0x1c);
        hp += CI(i, 0x1ea);
        hp += CI(i, 0x113);
        mx = CS(i, 0x1e);
        bar = (hp * 0x50 + (mx >> 1)) / mx;
        y = g_panel_y + 0x2f;
        if (bar > 0x50) pf_video_fill_rect(0x10, y, 0x50, 4, 0x1b);
        else if (bar > 0x14) pf_video_fill_rect(0x50 - bar + 0x10, y, bar, 4, 0x43);
        else pf_video_fill_rect(0x50 - bar + 0x10, y, bar, 4, 0x57);
    }
    inventory_draw_ac_badge(i);
    if (CI(i, 0x132)) gfx_draw_res(0, 0x2a, g_panel_y + 0x44, 0x13, 2);
    if (CU(i, 0x10) & 0x1f00) gfx_draw_res(0, 0x2a, g_panel_y + 0x38, 0x12, 2);
}

#undef M000718e0_iO
#undef gfx_draw_res_remap
#undef CB
#undef CS
#undef CU
#undef CI

extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;
/* inventory_show_item_cursor: Set the mouse cursor to item sprite spr (flag c) on the current page and flip the page; an item 0xa7..0xc9 raises story event 0x3a. */
void inventory_show_item_cursor(unsigned spr, unsigned c)
{
    if (spr >= 0xa7 && spr <= 0xc9) g_pending_story_event = 0x3a;
    gfx_page_show_with_item(g_draw_page, spr, c);
    g_draw_page ^= 1;
}

extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;
/* inventory_show_item_cursor_rect: Like inventory_show_item_cursor but refreshes only the rectangle (x,y,w,h). */
void inventory_show_item_cursor_rect(unsigned spr, unsigned c, int x, int y, int w, int h)
{
    if (spr >= 0xa7 && spr <= 0xc9) g_pending_story_event = 0x3a;
    gfx_page_copy_region_with_item(g_draw_page, spr, c, x, y, w, h);
    g_draw_page ^= 1;
}

/* inventory_draw_character_sheet: Draw the character sheet of member who: classes, levels, alignment, race, sex, six scores (current and base), AC, hp and per-class XP. */
#include <stdio.h>
#include <string.h>
#define M000718e0_iO ((unsigned char *)&g_party)
extern char g_text_buf[]; extern int g_panel_y; extern unsigned char g_desc_msg_active; extern unsigned short g_xp_table[][20];

extern void res_string_get(char *, int), text_draw_centred(int, int, int, char *, int), text_draw_at(int, int, char *, int);
extern void gfx_remap_picture(char *, int), text_draw_right(int, int, char *, int), text_set_colour(char *), text_draw_string(char *, int);
extern char *str_int_to_dec(int), *str_long_to_dec(int); extern int *res_get(int, int), text_width(char *, int);
#define CB(w, o) (*(unsigned char *)(M000718e0_iO + (w) * MEMBER_SIZE + (o)))
struct PCREC { char b[MEMBER_SIZE]; };
#define CBS(w, o) (*(unsigned char *)(M000718e0_iO + (w) * sizeof(struct PCREC) + (o))) /* STANDIN: unsigned product (sizeof) is a different expression from the int product, so the second ability loop does not share its who * MEMBER_SIZE with the HP section (round 42) */
#define CC(w, o) (*(signed char *)(M000718e0_iO + (w) * MEMBER_SIZE + (o)))
#define CW(w, o) (*(short *)(M000718e0_iO + (w) * MEMBER_SIZE + (o)))
#define CI(w, o) (*(int *)(M000718e0_iO + (w) * MEMBER_SIZE + (o)))
/* inventory_draw_character_sheet: Draw the character sheet of member who: classes, levels, alignment, race, sex, six scores (current and base), AC, hp and per-class XP. */
void inventory_draw_character_sheet(int who)
{
    unsigned o; int n; int y; int k; unsigned t; int x; unsigned q; int pct; /* STANDIN: declaration order (searched) decides the 404-savings tie order: q before o in the first ability loop, the +4 before the +1 induction in the class loop */
    gfx_draw_res(0, 0x45, g_panel_y + 0x38, 0x24, 2);
    g_desc_msg_active = 0;
    res_string_get(g_text_buf, 0x3a);
    text_draw_centred(0x126, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, 0x3b);
    text_draw_centred(0x15b, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, CC(who, 0x15) + 0x15);
    if (CC(who, 0x16) >= 0) {
        strcat(g_text_buf, "/");
        res_string_get(g_text_buf + strlen(g_text_buf), CC(who, 0x16) + 0x15);
    }
    if (CC(who, 0x17) >= 0) {
        strcat(g_text_buf, "/");
        res_string_get(g_text_buf + strlen(g_text_buf), CC(who, 0x17) + 0x15);
    }
    text_draw_centred(0x7b, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, 0x3c);
    strcat(g_text_buf, "  ");
    strcat(g_text_buf, str_int_to_dec(CW(who, 0x20)));
    if (CW(who, 0x22) > 0) {
        strcat(g_text_buf, "/");
        strcat(g_text_buf, str_int_to_dec(CW(who, 0x22)));
    }
    if (CW(who, 0x24) > 0) {
        strcat(g_text_buf, "/");
        strcat(g_text_buf, str_int_to_dec(CW(who, 0x24)));
    }
    text_draw_centred(0x88, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, CB(who, 0x1a) + 0x1d);
    text_draw_centred(0x95, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, CB(who, 0x14) + 0xf);
    strcat(g_text_buf, " ");
    res_string_get(g_text_buf + strlen(g_text_buf), CB(who, 0x13) + 0x1b);
    text_draw_centred(0xa2, g_panel_y, 0x50, g_text_buf, 1);
    for (k = 0x2f, y = 0xb8; k != 0x35; k++, y += 0xc) {
        res_string_get(g_text_buf, k);
        text_draw_at(y, g_panel_y + 0xc, g_text_buf, 1);
    }
    for (k = 0; k < 0x100; k++) g_text_buf[k] = k;
    g_text_buf[0x1b] = 0x45;
    gfx_remap_picture(g_text_buf, *res_get(1, 0));
    t = who * sizeof(struct PCREC); q = t; o = t; /* STANDIN: o and q both copies of t (q first) give record offset and stepped offset equal savings 404, so q is allocated first (esi) and t coalesces with o (edi) as in the original */
    for (k = 0, y = 0xb8; k < 6; k++, y += 0xc) {
        if (k == 0 && M000718e0_iO[o + 0x33] == 0x12 && M000718e0_iO[o + 0x3f]) sprintf(g_text_buf, "%02d/%02d", M000718e0_iO[q + 0x33], M000718e0_iO[o + 0x3f] % 100);
        else sprintf(g_text_buf, "%02d", M000718e0_iO[q + 0x33]);
        q += 2; /* STANDIN: explicit stepped record offset q instead of [who].ab[k] (the strength-reduced induction) */
        text_draw_right(y, g_panel_y + 0x2c, g_text_buf, 1);
    }
    for (k = 0; k < 0x100; k++) g_text_buf[k] = k;
    g_text_buf[0x45] = 0x1b;
    gfx_remap_picture(g_text_buf, *res_get(1, 0));
    for (k = 0, y = 0xb8; k < 6; k++, y += 0xc) {
        if (k == 0 && CBS(who, 0x3e)) sprintf(g_text_buf, "%02d/%02d", CBS(who, 0x32 + k * 2), CBS(who, 0x3e) % 100);
        else sprintf(g_text_buf, "%02d", CBS(who, 0x32 + k * 2));
        text_draw_right(y, g_panel_y + 0x43, g_text_buf, 1);
    }
    res_string_get(g_text_buf, 0x36);
    strcat(g_text_buf, " ");
    strcat(g_text_buf, str_int_to_dec(party_armour_class(who)));
    text_draw_centred(0x104, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, 0x39);
    strcat(g_text_buf, " ");
    strcat(g_text_buf, str_int_to_dec(CW(who, 0x1c)));
    strcat(g_text_buf, "/");
    strcat(g_text_buf, str_int_to_dec(CW(who, 0x1e)));
    x = g_panel_y + 0x28 - text_width(g_text_buf, 1) / 2;
    res_string_get(g_text_buf, 0x39);
    strcat(g_text_buf, " ");
    text_draw_at(0x112, x, g_text_buf, 1);
    for (k = 0; k < 0x100; k++) g_text_buf[k] = k;
    pct = CW(who, 0x1c) + CI(who, 0x1ea) + CI(who, 0x113); pct = (pct * 80 + (CW(who, 0x1e) >> 1)) / CW(who, 0x1e);
    if (pct > 0x50) g_text_buf[0x1b] = 0x1b;
    else g_text_buf[0x1b] = 0x43;
    text_set_colour(g_text_buf);
    text_draw_string(str_int_to_dec(CW(who, 0x1c)), 1);
    text_set_colour(0);
    text_draw_string("/", 1);
    text_draw_string(str_int_to_dec(CW(who, 0x1e)), 1);
    n = 0;
    for (k = 0; k < 3; k++) if (CC(who, 0x15 + k) >= 0) n++;
    y = 0x145 - n * 0xb / 2;
    for (k = 0; k < n; k++, y += 0xb) {
        res_string_get(g_text_buf, CC(who, 0x15 + k) + 0x15);
        text_draw_right(y, g_panel_y + 0x22, g_text_buf, 1);
        text_draw_right(y + 0x35, g_panel_y + 0x22, g_text_buf, 1);
        text_draw_right(y, g_panel_y + 0x43, str_long_to_dec(CI(who, 0x26 + k * 4)), 1);
        text_draw_right(y + 0x35, g_panel_y + 0x43, str_long_to_dec(g_xp_table[CC(who, 0x15 + k)][CW(who, 0x20 + k * 2)] * 1000 - CI(who, 0x26 + k * 4)), 1);
    }
}

#undef M000718e0_iO
#undef CB
#undef CBS
#undef CC
#undef CW
#undef CI
/* inventory_draw_open_container: draw character c's open container window, part st (1, 2: the frame; 3: the slots with their items) */
#include "world.h"
#include "records.h"
#define g_container_types ((struct container_type *)&g_container_types)

extern struct open_container g_open_container[];

/* inventory_draw_open_container: Draw the open container window of member c: lid frame (st 1,2) or the slots with their items (st 3). */
void inventory_draw_open_container(int c, int st)
{
    int kind, type, k;
    short *p;
    int tt; /* STANDIN: named same-width temp for the kind copy: +1 pass-1 node (in-block) and one rough-sort entry; flips the t41/t42 tie at savings 162 */
    tt = g_open_container[c].kind; /* STANDIN: copy routed through tt (see declaration) */
    kind = tt;
    type = g_open_container[c].type;
    switch (st) {
    case 1:
    case 2:
        gfx_draw_resource_picture(0xc4, g_panel_y, kind * 2 + 0x14 + st - 1, 2);
        break;
    case 3:
        kind += 9;
        gfx_draw_resource_picture(0xce, g_panel_y, kind, 2);
        p = g_container_types[type].slots;
        for (k = 0; k < g_container_types[type].capacity; k++) {
            pf_video_fill_rect(k / g_container_types[type].cols * 0x22 + 0xdb, c * 80 + g_container_types[type].col0 + k % g_container_types[type].cols * 0x12, 0x20, 0x10, 0);
            if (p[k] != -1)
                inventory_draw_item_icon(k / g_container_types[type].cols * 0x22 + 0xdb, c * 80 + g_container_types[type].col0 + k % g_container_types[type].cols * 0x12, ITEMS[p[k]].icon, p[k]);
        }
        break;
    }
}

#undef g_container_types
#include "world.h"
#define g_open_container ((signed char *)g_open_container)
#define M000718e0_iO ((char *)&g_party)
#define res_get ((unsigned char *(*)(int, int))res_get)

extern void gfx_mirror_sprite(int, unsigned char *);

extern int g_res_base_item_icons[];

struct YV { int v; };
#define g_panel_y (((struct YV *)((char *)&g_desc_bar_save + 4))->v) /* STANDIN: g_panel_y read through its neighbour g_desc_bar_save's address (same address and bytes): a record access is no -oa memory node */ /* STANDIN: g_res_base_item_icons declared as an array - under -oa its scalar is a zero-savings memory node; read as element 0 it is none */

#define RB(o) ((unsigned char)M000718e0_iO[(o) + m * MEMBER_SIZE])
#define RS(o) (*(short *)(M000718e0_iO + (o) + m * MEMBER_SIZE))
struct IP { unsigned char *p; };
#define ITEMP (((struct IP *)((char *)&B00075618_b1 - 0x40))->p) /* STANDIN: the item-table pointer g_item_types read through the level record B00075618_b1 (0x75618 - 0x40 = 0x755d8, same address and bytes): a record access is no -oa memory node */
#define SPR(i) (*(short *)((ITEMP) + (i) * 0x41 + 0x2d))
/* inventory_draw_paper_doll: Draw the paper doll of member m: body, then the items in each equipment slot (hands, armour, rings, key, open container). */
void inventory_draw_paper_doll(int m)
{
    int side, it, spr, x;
    unsigned char *g;
    side = party_race_is_medium(m) ^ 1;
    { int a, b; a = side * 2; a += 5; b = RB(0x13); b += a; gfx_draw_resource_picture(0x72, g_panel_y, b, 2); } /* STANDIN: first-block sum built in named locals */
    if (RS(0x66) >= 0) inventory_draw_item_icon(side * 0x15 + 0x72, g_panel_y, SPR(6) + g_res_base_item_icons[0], 6);
    if (RS(0x60) >= 0) {
        it = RS(0x60);
        inventory_draw_item_icon(0x72, g_panel_y, SPR(it) + g_res_base_item_icons[0] + side, it);
    }
    if (RS(0x64) >= 0) {
        { int i8; i8 = RS(0x64); /* STANDIN: block-local id */
        inventory_draw_item_icon(side * 0x13 + 0x72, g_panel_y, SPR(i8) + g_res_base_item_icons[0], i8); }
    }
    if (RS(0x62) >= 0) {
        it = RS(0x62);
        inventory_draw_item_icon(side * 0x14 + 0x72, g_panel_y, SPR(it) + g_res_base_item_icons[0], it);
    }
    if (RS(0x68) >= 0) {
        int x3, i2; /* STANDIN: block-local copies of x / it for the 0x68 block, x3 declared first (slot order) */
        i2 = RS(0x68);
        spr = SPR(i2) + g_res_base_item_icons[0];
        g = res_get(spr, 1);
        x3 = side * 0x12 + 0x72;
        inventory_draw_item_icon(x3, g_panel_y, spr, i2);
        gfx_mirror_sprite(0, g);
        inventory_draw_item_icon(x3, 0x50 - g[6] * 8 + g_panel_y, spr, i2);
        gfx_mirror_sprite(0, g);
    }
    if (RS(0x58) >= 0) {
        pf_video_fill_rect(0xf8, g_panel_y + 3, 0x20, 0x10, 0);
        { int i8; i8 = RS(0x58); /* STANDIN: block-local id */
        inventory_draw_item_icon(0xf8, g_panel_y + 3, SPR(i8), i8); }
    }
    if (RS(0x5a) >= 0) {
        pf_video_fill_rect(0xf8, g_panel_y + 0x3d, 0x20, 0x10, 0);
        it = RS(0x5a);
        inventory_draw_item_icon(0xf8, g_panel_y + 0x3d, SPR(it), it);
    }
    if (RS(0x5c) >= 0) {
        int r;
        r = item_is_key(RS(0x5c)); /* STANDIN: result named before x so x is built after the call */
        x = side * 0x12; x += 0x72; /* STANDIN: two statements raise x's savings above the call result r */
        if (r) inventory_draw_item_icon(x, g_panel_y, SPR(6) + g_res_base_item_icons[0] + 1, 6);
        else {
            int i5; i5 = RS(0x5c); /* STANDIN: block-local id */
            inventory_draw_item_icon(x, g_panel_y, SPR(i5) + g_res_base_item_icons[0], i5);
        }
    }
    if (RS(0x5e) >= 0) {
        int c; c = g_open_container[m * 4]; /* STANDIN: named compare value */
        if (c != -1) inventory_draw_open_container(m, g_open_container0_st[m * 4]);
        else {
            if (item_is_key(RS(0x5e))) {
                spr = SPR(6) + g_res_base_item_icons[0];
                it = 6;
                spr++; /* STANDIN: add, load 6, then inc - the original order of the then-arm */
            } else {
                int s6; it = RS(0x5e);
                s6 = SPR(it) + g_res_base_item_icons[0]; spr = s6; /* STANDIN: sprite through a block-local */
            }
            g = res_get(spr, 1);
            gfx_mirror_sprite(0, g);
            { int x5; x5 = side * 0x12 + 0x72; inventory_draw_item_icon(x5, 0x4f - g[6] * 8 + g_panel_y, spr, it); } /* STANDIN: named x */
            gfx_mirror_sprite(0, g);
        }
    }
}

#undef g_open_container
#undef M000718e0_iO
#undef res_get
#undef g_panel_y
#undef RB
#undef RS
#undef ITEMP
#undef SPR
#define g_open_container ((unsigned char *)g_open_container)
#undef g_open_container0_st
#define g_open_container0_st ((unsigned char *)g_open_container0_st_signed)
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

/* inventory_open_container_anim: Start the open-container window of slot k (kind a, type b, item c): preload four frames and play them. */
extern void *res_get(int, int); extern void gfx_set_draw_page(unsigned char), gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int);
extern unsigned char g_held_item_flag; extern short g_held_item; extern int g_draw_page, g_pending_story_event;
void inventory_open_container_anim(int k, int a, int b, int c)
{
    int r, i;
    g_open_container[k * 4] = a;
    g_open_container0_type[k * 4] = b;
    g_open_container0_item[k * 4] = c;
    for (r = 0; r < 4; r++) res_get(a * 2 + 0x14 + r, 2);
    for (i = 0; i <= 3; i++) {
        gfx_set_draw_page(g_draw_page);
        g_open_container0_st[k * 4] = i;
        inventory_draw_paper_doll(k);
        inventory_show_item_cursor_rect(g_held_item, g_held_item_flag, 0xc4, k * 0x50, 100, 0x50);
    }
}

#undef g_open_container
#undef g_open_container0_st
#define g_open_container0_st g_open_container0_st_signed
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

/* inventory_close_container_anim: Play the open-container frames backwards (3..0) for member i and mark the slot closed (-1). */

extern int g_draw_page, g_pending_story_event; extern short g_held_item; extern unsigned char g_held_item_flag;
#include "records.h"
#define g_open_container ((unsigned char *)g_open_container)
#undef g_open_container0_st
#define g_open_container0_st ((unsigned char *)g_open_container0_st_signed)
extern struct cursor_state g_cursor;
/* inventory_close_container_anim: Play the open-container frames backwards (3..0) for member i and mark the slot closed (-1). */
void inventory_close_container_anim(int i)
{
    int a; /* STANDIN: dead helper declared ahead of k - a first-rough-sort entry (savings 23) between t7 and k */
    int k = 3, base = i * 80, idx = i * 4;
    int b, c; /* STANDIN: dead helpers declared after idx - two first-rough-sort entries (savings 41 each) between idx and i */
    do {
        gfx_set_draw_page(g_draw_page);
        g_open_container0_st[idx] = k;
        inventory_draw_paper_doll(i);
        a = k; b = k; c = k; /* STANDIN: dead stores, one loop reference each (rough +20); deleted by AxeDeadCode */
        inventory_show_item_cursor_rect(g_cursor.held_item, g_held_item_flag, 0xc4, base, 100, 0x50);
        b = k; c = k; /* STANDIN: second loop reference of b and c (rough 40) */
        k--;
    } while (k >= 0);
    g_open_container[idx] = 0xff;
    g_open_container0_type[idx] = 0xff;
    g_open_container0_item[idx] = 0xff;
    base = a; a = b; a = c; /* STANDIN: dead reads that keep a, b, c past InsDead (rough +1 each; base is dead here) */
}

#undef g_open_container
#undef g_open_container0_st
#define g_open_container0_st g_open_container0_st_signed
/* inventory_draw_pack_grid: Draw the pack panel of member i: the first 12 slots as a 4x3 grid of item icons (spell book icon 0xa6 special). */
#include "world.h"
#define M000718e0_iO ((char *)&g_party)

void inventory_draw_pack_grid(int i)
{
    short *p; int k, m;
    gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
    gfx_draw_resource_picture(0x128, g_panel_y, 4, 2);
    p = (short *)(M000718e0_iO + i * MEMBER_SIZE + 0x40); /* STANDIN: p set ahead of the for, not in its init - with -ot the skip jump to the increment is then sized short as in the original */
    for (k = 0; k < 0xc; k++, p++) {
        if (*p != -1) {
            m = *p * 0x41;
            if (*(volatile short *)p == 0xa6) gfx_draw_res(0, 0x127, g_panel_y, *(short *)(((char *)g_item_types) + m + 0x2d), 1);
            else inventory_draw_item_icon(k / 4 * 0x22 + 0x129, g_panel_y + 5 + k % 4 * 0x12, *(short *)(((char *)g_item_types) + m + 0x2d), *p);
        }
    }
    inventory_draw_paper_doll(i);
}

#undef M000718e0_iO
/* inventory_redraw_member: Redraw the whole panel of member i: portrait box plus either the character sheet or the pack grid (by g_member_sheet_mode); highlight if selected. */
#include "chars.h"
extern void gfx_draw_resource_picture(int, int, int, int); extern void gfx_draw_frame(int, int, int, int, unsigned char);
extern int g_member_sheet_mode[];
void inventory_redraw_member(int i)
{
    if (*(unsigned short *)(CHAR_REC(i) + 0x10) & 0x8000) gfx_draw_resource_picture(0, g_panel_y, 2, 2);
    else {
        inventory_draw_portrait_box(i);
        if (g_member_sheet_mode[i]) inventory_draw_character_sheet(i);
        else inventory_draw_pack_grid(i);
    }
    if (i == g_panel_selected) gfx_draw_frame(0, i * 80, 0x190, 0x50, 0x1a);
}

extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;

/* inventory_enter: Open the inventory screen: redraw the four member panels, allocate the description-bar backup buffer, show the held item description. */
extern void gfx_get_block(void *, int, int, int, int), gfx_page_show_with_item(int, short, unsigned char);
extern void *mem_alloc(int);
extern int g_draw_page, g_panel_y, g_pending_story_event; extern void *g_desc_bar_save; extern short g_held_item; extern unsigned char g_held_item_flag, g_ui_screen[]; /* STANDIN: g_ui_screen declared as an array - under -oa its scalar is a zero-savings memory node that puts t6 ahead of t11 in their tie; the element is none */
void inventory_enter(void)
{
    int k;
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 4; k++) {
        g_panel_y = k * 0x50;
        inventory_redraw_member(k);
    }
    g_desc_bar_save = mem_alloc(0x1400);
    gfx_get_block(g_desc_bar_save, 0x62, 0, 0x10, 0x140);
    inventory_describe_item(g_held_item, g_held_item_flag);
    inventory_show_item_cursor(g_held_item, g_held_item_flag);
    ui_click_flush();
    g_ui_screen[0] = 1; /* STANDIN: element 0 of the array view */
}

#define FLAGS(i) (*((unsigned char *)&g_container_type0_idflags + (i) * 10))

/* container_accepts_kind: Rule table: whether a container of kind a may hold a container of kind b (a 0: b 3 or 5; a 1: not 1,2,6; a 2: not 2). */
int container_accepts_kind(unsigned a, int b)
{
    int r = 0;
    switch (a) {
    case 0: if (b == 5 || b == 3) r = 1; break;
    case 1: if (b != 1 && b != 6 && b != 2) r = 1; break;
    case 2: if (b != 2) r = 1; break;
    }
    return r;
}

/* container_put_item: put item n into slot k of the container held in character c's inventory slot s */
#include "world.h"
#include "records.h"
#define g_container_types ((struct container_type *)&g_container_types)
#define M000718e0_iO ((struct party_member *)&g_party)

/* container_put_item: Put item n (flag f) into the first free slot of the container held in slot s of member c; 0 when class, kind, weight or capacity forbid it. */
int container_put_item(int c, int s, int n, int f)
{
    int t, k, w;
    short *p;
    t = M000718e0_iO[c].inv[s];
    t = ITEMS[t].sub;
    p = g_container_types[t].slots;
    if (n != -1) {
        switch (g_container_types[t].kind) {
        case 3: if (ITEMS[n].cls != ITEM_CLASS_BULLET) return 0; break;
        case 4: if (ITEMS[n].cls != ITEM_CLASS_SCROLL) return 0; break;
        case 5: if (ITEMS[n].cls != ITEM_CLASS_KEY) return 0; break;
        case 6: if (ITEMS[n].cls != ITEM_CLASS_ARROW) return 0; break;
        }
    }
    if (g_container_types[t].kind >= 2 || n == -1 || !ITEMS[n].grip) {
        if (n != -1 && ITEMS[n].cls == ITEM_CLASS_CONTAINER && n != 0x50 && !container_accepts_kind(g_container_types[t].kind, g_container_types[ITEMS[n].sub].kind)) return 0;
        if (g_container_types[t].kind == 4 && (n == 0x114 || n == 0x115 || n == 0x128)) return 0;
        for (k = 0; k < g_container_types[t].capacity; k++)
            if (p[k] == -1) break;
        if (k == g_container_types[t].capacity) return 0;
        w = item_container_weight(t);
        w -= ITEMS[t].weight;
        if (n != -1) {
            if (ITEMS[n].cls == ITEM_CLASS_CONTAINER) w += item_container_weight(ITEMS[n].sub);
            w += ITEMS[n].weight;
        }
        if (w > g_container_types[t].max_weight * 2) return 0;
        gfx_set_draw_page(g_draw_page);
        p[k] = n;
        container_set_slot_identified(t, k, f);
        return 1;
    }
    return 0;
}

#undef g_container_types
#undef M000718e0_iO
#undef FLAGS
 

/* member_scribe_scroll: Mage member c reads scroll n: scribe the spell into the empty book cell, refusing when the intelligence limit or a duplicate stops it; 1 when learned. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)

extern void res_string_get(char *, int);
extern unsigned pf_ticks(void);
extern char g_text_buf[];
extern unsigned char g_mage_max_spells_by_int[];

/* member_scribe_scroll: Mage member c reads scroll n: scribe the spell into the empty book cell, refusing when the intelligence limit or a duplicate stops it; 1 when learned. */
int member_scribe_scroll(int c, int n)
{
    int range[6][2] = { { 173, 167 }, { 179, 174 }, { 189, 180 }, { 193, 190 }, { 195, 194 }, { 201, 196 } };
    int lvl, k, cnt, idx, max, sp;
    for (lvl = 0; lvl < 6; lvl++) {
        if (n <= range[lvl][0]) {
            idx = n - range[lvl][1];
            break;
        }
    }
    quest_flag_set(0xba);
    for (cnt = k = 0; k < 10; k++)
        if (M000718e0_iO[c].mage_spell[lvl][k].memorised != 0xf) cnt++;
    max = g_mage_max_spells_by_int[M000718e0_iO[c].ability[ABIL_INT][AB_CUR]];
    if (cnt == max) {
        sprintf(g_text_buf, g_scribe_not_understood);
    } else if (M000718e0_iO[c].mage_spell[lvl][idx].memorised == 0xf) {
        sp = lvl * 10 + 0x42;
        sp += idx;
        res_string_get(g_text_buf, sp);
        strcat(g_text_buf, g_spell_scribed);
        g_desc_msg_active = 1;
        g_desc_msg_until = pf_ticks() + 0x36;
        inventory_describe_item(g_held_item, g_held_item_flag);
        M000718e0_iO[c].mage_spell[lvl][idx].memorised = 0;
        M000718e0_iO[c].mage_spell[lvl][idx].left = 0;
        return 1;
    } else {
        sprintf(g_text_buf, g_spell_already_known);
    }
    g_desc_msg_active = 1;
    { unsigned v; v = pf_ticks() + 0x36; g_desc_msg_until = v; } /* STANDIN: the time through a named temp - one more in-block node ahead of the -oa memory nodes puts the hoisted lvl * 10 ahead of idx (idx to the frame as in the original) */
    inventory_describe_item(g_held_item, g_held_item_flag);
    return 0;
}

#undef M000718e0_iO

extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;

/* inventory_swap_hand_slot: exchange the item in hand with character i's inventory slot s */
#include "world.h"
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)

extern struct cursor_state g_cursor;

/* inventory_swap_hand_slot: Exchange the item in the hand with slot s of member i (or put it into a held container when mode); handles scroll learning, key item 0x35 pieces, ring effects. */
void inventory_swap_hand_slot(int i, int s, int mode)
{
    unsigned it, h;
    int hf, f, y, x, r;
    it = M000718e0_iO[i].inv[s];
    f = party_slot_identified(i, s);
    h = g_cursor.held_item;
    hf = g_cursor.held_identified;
    if (it >= 0x7e && it <= 0x86) return;
    r = party_wears_ring(i, 0x48);
    if (it == 0xa6) {
        if (h >= 0xa7 && h <= 0xc9 && member_scribe_scroll(i, h)) {
            cursor_set_held_item(-1, 0);
            inventory_describe_item(-1, 0);
        }
        return;
    }
    if (it == 0x35 && h >= 0x61 && h <= 0x64) {
        quest_flag_set(h - 0x61);
        cursor_set_held_item(-1, 0);
        inventory_describe_item(-1, 0);
        return;
    }
    if (h != -1 || it != -1) {
        gfx_set_draw_page(g_draw_page);
        if (h != -1 && it != -1 && ITEMS[it].cls == ITEM_CLASS_CONTAINER && mode && container_put_item(i, s, h, hf)) {
            inventory_draw_ac_badge(i);
            inventory_describe_item(-1, 0);
            inventory_show_item_cursor(-1, 0);
            return;
        }
        M000718e0_iO[i].inv[s] = h;
        party_set_slot_identified(i, s, hf);
        if (s < 12) {
            y = s / 4 * 0x22 + 0x129;
            x = g_panel_y + 5 + s % 4 * 0x12;
            pf_video_fill_rect(y, x, 0x20, 0x10, 0);
            if (h != -1) inventory_draw_item_icon(y, x, ITEMS[h].icon, M000718e0_iO[i].inv[s]);
        } else inventory_draw_paper_doll(i);
        inventory_draw_ac_badge(i);
        inventory_describe_item(it, f);
        if (it != -1) inventory_show_item_cursor(it, f);
        else inventory_show_item_cursor(-1, 0);
    }
    if (!party_wears_ring(i, 0x48) && r == 1 && spell_caster_slot(1, i))
        spellbook_fit_mage_slots(i, M000718e0_iO[i].level[spell_caster_slot(1, i)]);
    if (M000718e0_iO[i].inv[SLOT_HAND0] == 0x67 || M000718e0_iO[i].inv[SLOT_HAND1] == 0x67) M000718e0_iO[i].effects |= 0x400000;
    else M000718e0_iO[i].effects &= ~0x400000;
}

#undef M000718e0_iO
extern void gfx_page_show_with_item(int, short, unsigned char);
extern int g_pending_story_event;

#include "records.h"

extern int g_member_sheet_mode[];
extern struct cursor_state g_cursor;
/* inventory_toggle_sheet: Toggle member i (all members when mode bit 2) between pack grid and character sheet. */
void inventory_toggle_sheet(int i, int mode)
{
    int k, v;
    if (mode & 2) {
        v = g_member_sheet_mode[i] ^ 1;
        gfx_set_draw_page(g_draw_page);
        for (k = 0; k < 4; k++) {
            g_panel_y = k * 0x50;
            g_member_sheet_mode[k] = v;
            inventory_redraw_member(k);
        }
    } else {
        g_member_sheet_mode[i] ^= 1;
        gfx_set_draw_page(g_draw_page);
        inventory_redraw_member(i);
    }
    inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
    if (mode & 2) inventory_show_item_cursor(g_cursor.held_item, g_cursor.held_identified);
    else inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0, g_panel_y, 400, 0x50);
}

/* inventory_click_container: click at (x, y) in character i's open container window: exchange the item in hand with the slot */
#include "world.h"
#include "records.h"
#define g_container_types ((struct container_type *)&g_container_types)

extern struct open_container g_open_container[];
extern struct cursor_state g_cursor;
extern int g_member_sheet_mode[];

/* inventory_mode_is_click: Returns (mode & 2) == 0; layout copy kept in the source, never called. */
int inventory_mode_is_click(int mode) { return (mode & 2) == 0; }

/* inventory_click_container: Click at (x,y) in member i open container window: exchange the item in hand with that slot after kind, weight and capacity checks. */
int inventory_click_container(int i, int x, int y, int mode)
{
    int h, of, row, s, t, w, hf, o;
    short *p;
    if ((mode & 2) || g_member_sheet_mode[i]) return 0;
    t = g_open_container[i].type;
    p = g_container_types[t].slots;
    if (y >= g_container_types[t].col0 && y <= g_container_types[t].col0 + g_container_types[t].cols * 0x12) {
        hf = g_cursor.held_identified;
        h = g_cursor.held_item;
        if (h != -1) {
            switch (g_container_types[t].kind) {
            case 3: if (ITEMS[h].cls != ITEM_CLASS_BULLET) return 1; break;
            case 4: if (ITEMS[h].cls != ITEM_CLASS_SCROLL) return 1; break;
            case 5: if (ITEMS[h].cls != ITEM_CLASS_KEY) return 1; break;
            case 6: if (ITEMS[h].cls != ITEM_CLASS_ARROW) return 1; break;
            }
        }
        if (g_container_types[t].kind >= 2 || h == -1 || ITEMS[h].grip < 2) {
            if (h == -1 || ITEMS[h].cls != ITEM_CLASS_CONTAINER || g_container_types[ITEMS[h].sub].kind != g_container_types[t].kind) {
                s = (x - 0xdb) / 0x22;
                s *= g_container_types[t].cols; /* STANDIN: ahead of the row division, the cols load conflicts with the idiv registers so the 0x12 divisor and y take ECX as in the original */
                row = (y - g_container_types[t].col0) / 0x12;
                if (row >= g_container_types[t].cols) return 1; /* STANDIN: an extra def of the return-value temp t9 (savings 16 -> 18, sorted ahead of the t*10 product t21), so EAX is given first and the product takes EAX */
                {
                    s += row;
                    if (s < g_container_types[t].capacity) {
                        o = p[s];
                        of = container_slot_identified(t, s);
                        if (h != -1 || o != -1) {
                            w = item_container_weight(t);
                            w -= ITEMS[g_open_container[i].item].weight;
                            if (o != -1) {
                                if (ITEMS[o].cls == ITEM_CLASS_CONTAINER) w -= item_container_weight(ITEMS[o].sub);
                                w -= ITEMS[o].weight;
                            }
                            if (h != -1) {
                                if (ITEMS[h].cls == ITEM_CLASS_CONTAINER) w += item_container_weight(ITEMS[h].sub);
                                w += ITEMS[h].weight;
                            }
                            if (w <= g_container_types[t].max_weight * 2) {
                                gfx_set_draw_page(g_draw_page);
                                p[s] = h;
                                container_set_slot_identified(t, s, hf);
                                inventory_draw_paper_doll(i);
                                inventory_describe_item(o, of);
                                if (o != -1) inventory_show_item_cursor(o, of);
                                else inventory_show_item_cursor(-1, 0);
                            }
                        }
                    }
                }
            }
        }
    }
    return 1;
}

#undef g_container_types
/* inventory_click_pack_grid: Click on the 4x3 pack grid of member a at (b,c): compute the slot and swap with the hand. */
 extern int g_member_sheet_mode[];
int inventory_click_pack_grid(int a, int b, int c, int d)
{
    int idx;
    if ((d & 2) || g_member_sheet_mode[a] != 0) return 0;
    idx = (b - 0x129) / 0x22 % 0x20 * 4;
    idx += (c - 5) / 0x12 % 0x10;
    inventory_swap_hand_slot(a, idx, 1);
    return 1;
}

/* member_add_strength: Add n to the strength of member i (capped at 20) and return the change; with item 0x54 worn the change goes to the saved real value. */
#include "chars.h"
  
#define CH68(i)  (g_party[i].inv[20])
#define CH33(i)  (*((unsigned char *)&g_member0_abilities + (i) * MEMBER_SIZE))
#define CH1B6(i) (g_party[i].item_strength_saved[0])
/* member_add_strength: Add n to the strength of member i (capped at 20) and return the change; with item 0x54 worn the change goes to the saved real value. */
int member_add_strength(int i, int n)
{
    if (CH68(i) == 0x54) {
        if (CH1B6(i) + n > 0x14) n = 0x14 - CH1B6(i);
        CH1B6(i) += n;
        return n;
    }
    if (CH33(i) + n > 0x14) n = 0x14 - CH33(i);
    CH33(i) += n;
    return n;
}

#undef CH68
#undef CH33
#undef CH1B6
/* member_base_strength: Real strength of member i: the saved value when item 0x54 (strength item) overrides it, else the current score. */
  
int member_base_strength(int i)
{
    if (g_party[i].inv[20] == 0x54)
        return g_party[i].item_strength_saved[0];
    return *((unsigned char *)&g_member0_abilities + i * MEMBER_SIZE);
}

/* party_slot14_item_effects: Apply stat effects when the item in slot 0x14 changes from old to new: item 0x54 sets strength 20 (old value saved), item 0x53 gives +1 dexterity. */
#include "chars.h"
 
#define CH33(i)  (*((unsigned char *)&g_member0_abilities + (i) * MEMBER_SIZE))
#define CH35(i)  (g_party[i].ability[ABIL_DEX][AB_CUR])
#define CH1B6(i) (g_party[i].item_strength_saved[0])
/* party_slot14_item_effects: Apply stat effects when the item in slot 0x14 changes from old to new: item 0x54 sets strength 20 (old value saved), item 0x53 gives +1 dexterity. */
void party_slot14_item_effects(int i, int old, int new)
{
    int t;
    if (old == 0x54) CH33(i) = CH1B6(i);
    if (new == 0x54) { t = CH33(i); CH33(i) = 0x14; CH1B6(i) = t; }
    if (old == 0x53) CH35(i)--;
    if (new == 0x53) CH35(i)++;
}

#undef CH33
#undef CH35
#undef CH1B6
/* item_is_thief_armour: 1 for the armour a thief may wear: elven chain 0x10/0x5f plus items 0xc, 0xec, 0xee. */
int item_is_thief_armour(int k)
{
    if (item_is_elven_chain(k) || k == 0xc || k == 0xec || k == 0xee) return 1;
    return 0;
}

/* inventory_click_doll: Click at (x,y) on the paper doll of member c: put the item in hand into its matching equipment slot, or pick up the item under the cursor; 1 when a slot was used. */
#include "world.h"
#define M000718f5_h2 ((signed char *)&g_member0_class0)
#define M00071920_bM ((short *)&g_member0_inv)
#pragma pack(1)
struct I { char pad[0x2f]; unsigned char type, weight; signed char kind; char p2[3]; unsigned char flags; char rest[0xb]; };
#pragma pack()
struct HS { int slot, mask, x0, y0, x1, y1; };
extern struct HS *g_doll_hotspots; extern int g_member_sheet_mode[]; extern short g_held_item;
 
#define g_member0_class1 (*(signed char (*)[])((char *)&g_party + 22)) /* STANDIN: view, g_party + 0x16 */
 

/* inventory_click_doll: Click at (x,y) on the paper doll of member c: put the item in hand into its matching equipment slot, or pick up the item under the cursor; 1 when a slot was used. */
int inventory_click_doll(int c, int x, int y, int mask)
{
    int s, it, k, v;
    s = -1;
    if ((mask & 2) || g_member_sheet_mode[c]) return 0;
    it = g_held_item;
    if (it != -1) {
        switch (((unsigned char *)g_item_types)[it * 0x41 + 0x2f]) {
        case 3: s = 0x11; break;
        case 4:
            s = 0x10;
            if (M000718f5_h2[c * MEMBER_SIZE] == 4 && g_member0_class1[c * MEMBER_SIZE] == -1) s = -1;
            if (member_has_class(c, 5) && !item_is_thief_armour(it)) s = -1;
            break;
        case 8: s = 0x10; break;
        case 6: s = 0x12; break;
        case 7: s = 0x14; break;
        case 5: if (y <= 0x28) s = 0xc; else s = 0xd; break;
        default:
            if (y <= 0x28) { s = 0xe; if (item_is_key(it)) s = 0x13; }
            else s = 0xf;
            break;
        }
    } else {
        for (k = 0; k < 10; k++) {
            if (x >= g_doll_hotspots[k].x0 && x <= g_doll_hotspots[k].x1 && y >= g_doll_hotspots[k].y0 && y <= g_doll_hotspots[k].y1 && (mask & g_doll_hotspots[k].mask)
                && *(short *)((char *)M00071920_bM + (g_doll_hotspots[k].slot * 2 + c * MEMBER_SIZE)) != -1) {
                s = g_doll_hotspots[k].slot;
                break;
            }
        }
    }
    if (s == -1) return 0;
    v = *(short *)((char *)M00071920_bM + (s * 2 + c * MEMBER_SIZE));
    if ((unsigned)v >= 0x7e && (unsigned)v <= 0x86) return 0;
    if (s == 0xf || s == 0xe) {
        if (s == 0xf && ((unsigned char *)g_item_types)[v * 0x41 + 0x2f] == 1) inventory_close_container_anim(c);
        inventory_swap_hand_slot(c, s, 0);
        if (s == 0xf && ((struct I *)((unsigned char *)g_item_types))[it].type == 1)
            inventory_open_container_anim(c, g_container_type0_kind[((struct I *)((unsigned char *)g_item_types))[it].kind * 10], ((struct I *)((unsigned char *)g_item_types))[it].kind, it);
    } else {
        if (s == 0x14) party_slot14_item_effects(c, v, it);
        inventory_swap_hand_slot(c, s, 1);
    }
    return 1;
}

#undef M000718f5_h2
#undef M00071920_bM
#pragma pack()
#include "world.h"
#define g_open_container ((unsigned char (*)[4])g_open_container)
#define M000718e0_iO ((unsigned char *)&g_party)
void *memmove(void *, const void *, unsigned);
struct OB { unsigned short lo : 11, owner : 3, hi : 2; char rest[0x14]; };
extern void gfx_page_copy_region(int, int, int, int, int), mem_free(void *), ui_click_flush(void); extern void gfx_set_draw_page(unsigned char);

extern void *mem_alloc(int);
extern int g_draw_page; extern unsigned char g_spellpanel_open, g_spellpanel_open_1;
extern int g_member_sheet_mode[];
extern short g_mouse_col;
extern unsigned char g_missiles[];
#define g_missile0_state ((struct OB *)((char *)&g_missiles + 20)) /* STANDIN: view, g_missiles + 0x14 */
extern unsigned char g_floor_items[];
#define g_floor_item0_state ((struct OB *)((char *)&g_floor_items + 20)) /* STANDIN: view, g_floor_items + 0x14 */

/* party_swap_members: Click on the left strip of member a: wait for the next click and swap the two member records with the one under it (panel state, open containers, item owners). */
void party_swap_members(int a)
{
    unsigned char *pb; /* STANDIN: declaration order pb, tmp, b, k, c, pa, u, e, t (pass-1 tie order) */
    unsigned char *tmp;
    int b;
    int k;
    unsigned char c;
    unsigned char *pa;
    int u;
    unsigned char e;
    int t;
    int t2; /* STANDIN: copy-through temp for t */
    gfx_set_draw_page(g_draw_page);
    g_panel_selected = a;
    inventory_redraw_member(a);
    gfx_page_copy_region(g_draw_page, 0, (a + a * 4) << 4, 0x190, 0x50); /* STANDIN: a * 0x50 spelled as its lea/add/shl expansion (other temps) */
    while (mouse_poll_buttons());
    while (!mouse_poll_buttons());
    b = g_mouse_col / 0x50;
    g_panel_selected = -1;
    if (b == a) {
        inventory_redraw_member(a);
        gfx_page_copy_region(g_draw_page, 0, a * 0x50, 0x190, 0x50);
    } else {
        g_spellpanel_open = 0;
        g_spellpanel_open_1 = 0;
        tmp = mem_alloc(MEMBER_SIZE);
        pa = M000718e0_iO + a * MEMBER_SIZE;
        memmove(tmp, pa, MEMBER_SIZE);
        pb = M000718e0_iO + b * MEMBER_SIZE;
        memmove(pa, pb, MEMBER_SIZE);
        memmove(pb, tmp, MEMBER_SIZE);
        mem_free(tmp);
        t = g_member_sheet_mode[b];
        u = g_member_sheet_mode[a];
        g_member_sheet_mode[a] = t;
        { int x; x = u; u = x; } /* STANDIN: copy out and back on u - u leaves the savings-86 tie under -oa (u EAX, t EBX as in the original) */
        g_member_sheet_mode[b] = u;
        for (k = 0; k < 4; k++) {
            c = g_open_container[a][k];
            e = g_open_container[b][k];
            { unsigned char x; x = c; c = x; } /* STANDIN: copy out and back on c (loop depth 1) - c rises past e in the savings-162 byte tie under -oa (c BL, e BH as in the original) */
            g_open_container[a][k] = e;
            g_open_container[b][k] = c;
        }
        t2 = a * 0x50; t = t2; /* STANDIN: copy through t2 (+1 in-block node) */
        g_panel_y = t;
        inventory_redraw_member(a);
        gfx_page_copy_region(g_draw_page, 0, t, 0x190, 0x50);
        t = b * 0x50;
        g_panel_y = t;
        inventory_redraw_member(b);
        gfx_page_copy_region(g_draw_page, 0, t, 0x190, 0x50);
        for (k = 0; k < g_missile_count; k++) {
            if (g_missile0_state[k].owner == (unsigned short)a) g_missile0_state[k].owner = b;
            else if (g_missile0_state[k].owner == (unsigned short)b) g_missile0_state[k].owner = a;
        }
        for (k = 0; k < B00075618_b1.n_floor_items; k++) {
            if (g_floor_item0_state[k].owner == (unsigned short)a) g_floor_item0_state[k].owner = b;
            else if (g_floor_item0_state[k].owner == (unsigned short)b) g_floor_item0_state[k].owner = a;
        }
    }
    ui_click_flush();
}

#undef g_open_container
#undef M000718e0_iO
/* inventory_show_effects: show party member i's condition list (copy of the module's inventory_show_item_cursor_rect ahead, expanded in line) */
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

extern void res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int);

extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
extern struct cursor_state g_cursor;
extern char g_text_buf[]; extern int g_res_base_hud;
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
 extern struct cursor_state g_cursor;
/* inventory_show_effects: Show the list of active effects of member i (one line per set bit of f132 with strings 0x24c+k) until a click. */
void inventory_show_effects(int i)
{
    int k, m, y, n;
    g_desc_msg_active = 0;
    if (M000718e0_iO[i].effects) {
        gfx_set_draw_page(g_draw_page);
        inventory_draw_portrait_box(i);
        gfx_draw_resource_picture(0x73, g_panel_y, 0x25, 2);
        if (!g_member_sheet_mode[i]) gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
        y = 0x88;
        for (k = 0, n = 0, m = 1; m <= 0x2000000 && n < 14; k++, m <<= 1) {
            if (M000718e0_iO[i].effects & m) {
                res_string_get(g_text_buf, 0x24c + k);
                gfx_draw_res(2 + k, y, g_panel_y + 7, g_res_base_hud + 0x4d, 0);
                text_draw_at(y + 4, g_panel_y + 0x10, g_text_buf, 1);
                n++;
                y += 0x12;
            }
        }
        inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
        inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0x73, i * 0x50, 0x11d, 0x50);
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        gfx_set_draw_page(g_draw_page);
        inventory_redraw_member(i);
        inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
        inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0, g_panel_y, 400, 0x50);
        while (mouse_poll_buttons()) ;
        ui_click_flush();
    }
}

#undef M000718e0_iO
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

extern void res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int);

extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
#include "records.h"
extern struct cursor_state g_cursor; /* struct cursor_state from records.h as in the module's other files */
extern char g_text_buf[];
/* inventory_show_load: Show the load screen of member i: "Max:" weight, "Current:" weight and the encumbrance band name until a click. */
void inventory_show_load(int i)
{
    int wt, band, xp;
    g_desc_msg_active = 0;
    gfx_set_draw_page(g_draw_page);
    inventory_draw_portrait_box(i);
    gfx_draw_resource_picture(0x73, g_panel_y, 0x25, 2);
    if (!g_member_sheet_mode[i]) gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
    wt = party_carried_weight(i);
    band = party_encumbrance_level(i);
    xp = party_max_carry(i);
    res_string_get(g_text_buf, 0x266);
    text_draw_at(0x88, g_panel_y + 7, g_text_buf, 1);
    text_draw_right(0x88, g_panel_y + 0x45, str_int_to_dec(xp), 1);
    res_string_get(g_text_buf, 0x267);
    text_draw_at(0x96, g_panel_y + 7, g_text_buf, 1);
    text_draw_right(0x96, g_panel_y + 0x45, str_int_to_dec(wt), 1);
    res_string_get(g_text_buf, 0x268 + band);
    text_draw_centred(0xa4, g_panel_y + 6, 0x3c, g_text_buf, 1);
    inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
    inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0x73, i * 0x50, 0x11d, 0x50);
    while (mouse_poll_buttons()) ;
    while (!mouse_poll_buttons()) ;
    gfx_set_draw_page(g_draw_page);
    inventory_redraw_member(i);
    inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
    inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0, g_panel_y, 400, 0x50);
    while (mouse_poll_buttons()) ;
    ui_click_flush();
}

extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

extern void res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int);

extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
extern struct cursor_state g_cursor;
extern char g_text_buf[]; extern int g_res_base_hud;
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
 extern struct cursor_state g_cursor;
/* inventory_show_ailments: Show the ailments of member i (POSSESSED, HELD, DISEASED, POISONED, PARALYZED) until a click. */
void inventory_show_ailments(int i)
{
    int k, m, y;
    g_desc_msg_active = 0;
    if (M000718e0_iO[i].status & 0x1f00) {
        gfx_set_draw_page(g_draw_page);
        inventory_draw_portrait_box(i);
        gfx_draw_resource_picture(0x73, g_panel_y, 0x25, 2);
        if (!g_member_sheet_mode[i]) gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
        y = 0x88;
        for (k = 0, m = 0x100; m <= 0x1000; k++, m <<= 1) {
            if (M000718e0_iO[i].status & m) {
                res_string_get(g_text_buf, 0x28d + k);
                gfx_draw_res(0x1c + k, y, g_panel_y + 7, g_res_base_hud + 0x4d, 0);
                text_draw_at(y + 4, g_panel_y + 0x10, g_text_buf, 1);
                y += 0x12;
            }
        }
        inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
        inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0x73, i * 0x50, 0x11d, 0x50);
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        gfx_set_draw_page(g_draw_page);
        inventory_redraw_member(i);
        inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
        inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0, g_panel_y, 400, 0x50);
        while (mouse_poll_buttons()) ;
        ui_click_flush();
    }
}

#undef M000718e0_iO
#define g_open_container ((signed char *)g_open_container)
#define M000718e0_iO ((char *)&g_party)

extern int g_panel_y; extern char g_doll_hotspots_small[], g_doll_hotspots_medium[];
/* struct HS: defined above */ extern struct HS *g_doll_hotspots; /* the hot-spot table pointer typed as in inventory_click_doll (was char *): one declaration for the module */  extern void *g_desc_bar_save;
/* P: local helper of inventory_panel_click: true when bit 1 of the click mode is clear. */
static int P(int mode)
{
    return (mode & 2) == 0;
}
/* inventory_panel_click: Dispatch a click (x,y) on the party side panel: choose the member by y/0x50, then the region (container, swap strip, sheet toggle, pack grid, doll, load, ailments, effects). */
void inventory_panel_click(int x, int y, int mode)
{
    int i;
    i = y / 0x50;
    g_panel_y = i * 0x50;
    y -= g_panel_y;
    if (*(unsigned short *)(M000718e0_iO + i * MEMBER_SIZE + 0x10) & 0x8000) goto done;
    if (!party_race_is_medium(i)) g_doll_hotspots = (struct HS *)g_doll_hotspots_small;
    else g_doll_hotspots = (struct HS *)g_doll_hotspots_medium;
    if (g_open_container[i * 4] != -1 && x >= 0xdb && x <= 0x11f && y >= 5 && y <= 0x4d) {
        if (inventory_click_container(i, x, y, mode)) return;
    }
    if (x < 0x10) {
        party_swap_members(i);
        mode = 0;
        g_panel_y = i * 0x50;
    }
    if (x >= 0x10 && x <= 0x5f && y >= 3 && y <= 0x32 && (mode & 1)) {
        if (P(mode)) return;
        goto done;
    }
    if (x >= 0x45 && x <= 0x60 && y >= 0x39 && y <= 0x4d) {
        inventory_toggle_sheet(i, mode);
        return;
    }
    if (x >= 0x129 && x <= 0x18c && y >= 5 && y <= 0x4a && (mode & 1)) {
        if (inventory_click_pack_grid(i, x, y, mode)) return;
        goto done;
    }
    if (x >= 0x6e && x <= 0x123 && y >= 2 && y <= 0x4d && (mode & 1)) {
        if (inventory_click_doll(i, x, y, mode)) return;
        goto done;
    }
    if (x >= 0x10 && x <= 0x27 && y >= 0x44 && y <= 0x4d && (mode & 1)) { inventory_show_load(i); goto done; }
    if (x >= 0x2b && x <= 0x40 && y >= 0x39 && y <= 0x42 && (mode & 1)) { inventory_show_ailments(i); goto done; }
    if (x >= 0x2b && x <= 0x40 && y >= 0x44 && y <= 0x4d && (mode & 1)) inventory_show_effects(i);
done:
    if (mode & 2) {
        mem_free(g_desc_bar_save);
        view_redraw_screen();
        mouse_poll_move_input();
    }
}

#undef g_open_container
#undef M000718e0_iO
/* debug_pick_item: Debug item picker: the mouse y selects an item id, its description is shown, a left click puts it into the hand. */
extern int mouse_poll_buttons(void); extern void gfx_set_draw_page(unsigned char), gfx_page_copy_region(int, int, int, int, int), cursor_set_held_item(short, unsigned char);
extern short g_mouse_col; extern int g_item_type_count, g_draw_page;
void debug_pick_item(void)
{
    int last, v, r;
    last = -1;
    v = 0;
    while (!(r = mouse_poll_buttons())) {
        v = g_mouse_col;
        if (v == last) continue;
        if (v > g_item_type_count) v = g_item_type_count;
        gfx_set_draw_page(g_draw_page);
        inventory_describe_item(v, 0);
        last = v;
        gfx_page_copy_region(g_draw_page, 0x62, 0, 0x10, 0x140);
    }
    if (r & 1) cursor_set_held_item(v, 0);
}

/* inventory_loop: Main loop of the inventory screen: runs until the screen mode changes; key 0x44 drops the held item, clears expired description messages. */
extern void clock_state_push(int), floor_item_drop(int, int, int, int, int, int, int), ui_click_dispatch(void), clock_state_pop(void); extern int pf_key_peek(void); extern unsigned pf_ticks(void);
extern unsigned g_desc_msg_until; extern unsigned char g_desc_msg_active, g_ui_screen[], g_held_item_flag; /* STANDIN: g_ui_screen as an array, as inventory_enter declares it (one declaration for the module) */ extern short g_held_item; extern int g_party_x, g_party_y;
void inventory_loop(void)
{
    g_desc_msg_until = 0;
    g_desc_msg_active = 0;
    clock_state_push(0);
    inventory_enter();
    while (g_ui_screen[0] == 1) {
        if (pf_key_peek() == 0x44 && g_held_item != -1)
            floor_item_drop(0x80, g_held_item, g_held_item_flag, g_party_x, g_party_y, 1, 1);
        if (g_desc_msg_active) {
            if (pf_ticks() > g_desc_msg_until) {
                g_desc_msg_until = 0;
                g_desc_msg_active = 0;
                inventory_describe_item(g_held_item, g_held_item_flag);
            }
        }
        ui_click_dispatch();
    }
    clock_state_pop();
}

/* Initialised data of the module. */
char *g_charges_label = "; CHARGES: ";
char *g_scribe_not_understood = "you do not understand this spell to scribe it.";
char *g_spell_scribed = " SPELL SCRIBED.";
char *g_spell_already_known = "that spell is already in your spell book.";
unsigned g_desc_msg_until = 0;
unsigned char g_desc_msg_active = 0;
unsigned char g_pad_00056dad[1] = { 0x2c };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
short g_detect_magic_count[1] = { 0 };
char g_doll_hotspots_medium[240] = {
    0x11, 0, 0, 0, 1, 0, 0, 0, -0x80, 0, 0, 0, 0x1e, 0, 0, 0,
    -0x67, 0, 0, 0, 0x31, 0, 0, 0, 0x12, 0, 0, 0, 1, 0, 0, 0,
    -0x66, 0, 0, 0, 0x22, 0, 0, 0, -0x56, 0, 0, 0, 0x2c, 0, 0, 0,
    0x10, 0, 0, 0, 1, 0, 0, 0, -0x66, 0, 0, 0, 0x1b, 0, 0, 0,
    0x23, 1, 0, 0, 0x34, 0, 0, 0, 0x13, 0, 0, 0, 1, 0, 0, 0,
    -0x7e, 0, 0, 0, 0x11, 0, 0, 0, -0x5d, 0, 0, 0, 0x1f, 0, 0, 0,
    0x14, 0, 0, 0, 1, 0, 0, 0, -0x4e, 0, 0, 0, 0x10, 0, 0, 0,
    -0x3d, 0, 0, 0, 0x1b, 0, 0, 0, 0x14, 0, 0, 0, 1, 0, 0, 0,
    -0x4e, 0, 0, 0, 0x34, 0, 0, 0, -0x3d, 0, 0, 0, 0x3f, 0, 0, 0,
    0xc, 0, 0, 0, 1, 0, 0, 0, -8, 0, 0, 0, 3, 0, 0, 0,
    0x17, 1, 0, 0, 0x12, 0, 0, 0, 0xd, 0, 0, 0, 1, 0, 0, 0,
    -8, 0, 0, 0, 0x3d, 0, 0, 0, 0x17, 1, 0, 0, 0x4c, 0, 0, 0,
    0xe, 0, 0, 0, 1, 0, 0, 0, 0x6e, 0, 0, 0, 3, 0, 0, 0,
    0x23, 1, 0, 0, 0x1a, 0, 0, 0, 0xf, 0, 0, 0, 1, 0, 0, 0,
    0x6e, 0, 0, 0, 0x35, 0, 0, 0, 0x23, 1, 0, 0, 0x4c
};
char g_doll_hotspots_small[240] = {
    0x11, 0, 0, 0, 1, 0, 0, 0, -0x6e, 0, 0, 0, 0x1e, 0, 0, 0,
    -0x55, 0, 0, 0, 0x31, 0, 0, 0, 0x12, 0, 0, 0, 1, 0, 0, 0,
    -0x54, 0, 0, 0, 0x22, 0, 0, 0, -0x44, 0, 0, 0, 0x2c, 0, 0, 0,
    0x10, 0, 0, 0, 1, 0, 0, 0, -0x54, 0, 0, 0, 0x1b, 0, 0, 0,
    0x23, 1, 0, 0, 0x34, 0, 0, 0, 0x13, 0, 0, 0, 1, 0, 0, 0,
    -0x6c, 0, 0, 0, 0x11, 0, 0, 0, -0x4b, 0, 0, 0, 0x1f, 0, 0, 0,
    0x14, 0, 0, 0, 1, 0, 0, 0, -0x3c, 0, 0, 0, 0x10, 0, 0, 0,
    -0x2b, 0, 0, 0, 0x1b, 0, 0, 0, 0x14, 0, 0, 0, 1, 0, 0, 0,
    -0x3c, 0, 0, 0, 0x34, 0, 0, 0, -0x2b, 0, 0, 0, 0x3f, 0, 0, 0,
    0xc, 0, 0, 0, 1, 0, 0, 0, -8, 0, 0, 0, 3, 0, 0, 0,
    0x17, 1, 0, 0, 0x12, 0, 0, 0, 0xd, 0, 0, 0, 1, 0, 0, 0,
    -8, 0, 0, 0, 0x3d, 0, 0, 0, 0x17, 1, 0, 0, 0x4c, 0, 0, 0,
    0xe, 0, 0, 0, 1, 0, 0, 0, -0x80, 0, 0, 0, 3, 0, 0, 0,
    0x23, 1, 0, 0, 0x1a, 0, 0, 0, 0xf, 0, 0, 0, 1, 0, 0, 0,
    -0x80, 0, 0, 0, 0x35, 0, 0, 0, 0x23, 1, 0, 0, 0x4c
};
int g_member_sheet_mode[1] = { 0 };
int g_member_sheet_mode_1 = 0;   /* type from another module's declaration */
int g_member_sheet_mode_2 = 0;   /* type from another module's declaration */
int g_member_sheet_mode_3 = 0;   /* type from another module's declaration */
struct open_container g_open_container[4] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
signed char g_dex_adj_and_slot_store[896] = {
    5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, -1, -2,
    -3, -4, -4, 0, 0x47, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, 0x46, 0, -1, -1, -1, -1, -1, -1, 0x45, 0, -1, -1,
    -1, -1, -1, -1, 0x46, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x5d, 0, -1, -1,
    -0x4b, 0, -0x4a, 0, -0x36, 0, -0x21, 0, -1, -1, -1, -1, 0x3c, 0, 0x3f, 0,
    0x41, 0, 0x41, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x2f, 0, 0x2f, 0,
    0x2f, 0, 0x2f, 0, 3, 0, 0x3f, 0, 0x3c, 0, 0x41, 0, 0x3f, 0, 0x3f, 0,
    0x3f, 0, 0x41, 0, -1, -1, -1, -1, -1, -1, -1, -1, 0xe, 0, 0x28, 0,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x5d, 0, 10, 0,
    0x12, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x42, 0, 0x3d, 0,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -0x2b, 0, -0x2a, 0,
    -0x29, 0, 0x5d, 0, -1, -1, -1, -1, -1, -1, -1, -1, 0x3c, 0, 0x3c, 0,
    0x1b, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x7c, 0, 0x44, 0,
    0x3e, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x5d, 0, 0x2b, 0,
    -0x24, 0, -0x3c, 0, 0x1d, 1, -1, -1, -1, -1, -1, -1, 0x1b, 0, 0x3f, 0,
    0x3f, 0, -0x24, 0, 0x3c, 0, 0x1a, 0, 0x2f, 0, 0x2f, 0, 0x42, 0, -0x27, 0,
    -0x20, 0, -0x25, 0, -1, -1, -1, -1, -1, -1, -1, -1, -0x3b, 0, 0x3f, 0,
    0x3c, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x44, 0, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x56, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -0x37, 0, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -0x2e, 0, -0x35, 0, -0x33, 0, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x58, 0, 0x58, 0, 0x58, 0, 0x58, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c
};
struct container_type g_container_types[62] = {
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 20, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 92, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 188, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 396, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 524, 0,
    6, 3, 0x7f, 0xe, 5, (char *)&g_dex_adj_and_slot_store + 620, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 656, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 536, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 672, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 204, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 28, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 688, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 220, 0,
    6, 3, 0x7f, 0xe, 5, (char *)&g_dex_adj_and_slot_store + 632, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 236, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 36, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 252, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 44, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 268, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 412, 0,
    8, 4, 0xff, 5, 1, (char *)&g_dex_adj_and_slot_store + 880, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 284, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 300, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 316, 0,
    6, 3, 0x7f, 0xe, 5, (char *)&g_dex_adj_and_slot_store + 644, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 704, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 332, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 52, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 548, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 720, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 348, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 364, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 108, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 380, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 124, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 428, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 140, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 736, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 60, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 156, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 752, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 768, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 68, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 444, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 460, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 560, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 572, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 784, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 476, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 800, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 76, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 492, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 172, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 816, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 584, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 508, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 84, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 596, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 832, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 848, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 608, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 864
};
char g_text_buf[177] = { 0 };
unsigned char g_sprite_colour_a = 0;   /* type from another module's declaration */
unsigned char g_sprite_colour_gap[3] = { 0, 0, 0 };   /* no name in the sources */
unsigned char g_sprite_colour_b = 0;   /* type from another module's declaration */
unsigned char g_sprite_colour_tail[74] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
unsigned char g_automap_text_buf[1790] = { 0 };   /* only other modules name it: bytes */
unsigned char g_xp_table_head[2] = { 0 };   /* only other modules name it: bytes */
unsigned short g_xp_table[6][20] = {
    0, 2, 4, 8, 0x10, 0x20, 0x40, 0x7d, 0xfa, 0x1f4, 0x2ee, 0x3e8, 0x4e2, 0x5dc, 0x6d6, 0x7d0,
    0x8ca, 0x9c4, 0xabe, 0xbb8, 0, 2, 4, 9, 0x12, 0x24, 0x4b, 0x96, 0x12c, 0x258, 0x384, 0x4b0,
    0x5dc, 0x708, 0x834, 0x960, 0xa8c, 0xbb8, 0xce4, 0xe10, 0, 2, 4, 9, 0x12, 0x24, 0x4b, 0x96,
    0x12c, 0x258, 0x384, 0x4b0, 0x5dc, 0x708, 0x834, 0x960, 0xa8c, 0xbb8, 0xce4, 0xe10, 0, 1, 3, 6,
    0xd, 0x1b, 0x37, 0x6e, 0xe1, 0x1c2, 0x2a3, 0x384, 0x465, 0x546, 0x627, 0x708, 0x7e9, 0x807, 0x9ab, 0xa8c,
    0, 2, 5, 10, 0x14, 0x28, 0x3c, 0x5a, 0x87, 0xfa, 0x177, 0x2ee, 0x465, 0x5dc, 0x753, 0x8ca,
    0xa41, 0xbb8, 0xd2f, 0xea6, 0, 1, 2, 5, 10, 0x14, 0x28, 0x46, 0x6e, 0xa0, 0xdc, 0x1b8,
    0x294, 0x370, 0x44c, 0x528, 0x604, 0x6e0, 0x7bc, 0x898
};
unsigned short g_encumbrance_limits[22][5] = {
    1, 2, 3, 4, 6, 5, 6, 7, 9, 10, 10, 0xd, 0x10, 0x13, 0x19, 10,
    0xd, 0x10, 0x13, 0x19, 0x14, 0x1d, 0x26, 0x2e, 0x37, 0x14, 0x1d, 0x26, 0x2e, 0x37, 0x23, 0x32,
    0x41, 0x50, 0x5a, 0x23, 0x32, 0x41, 0x50, 0x5a, 0x28, 0x3a, 0x4c, 0x60, 0x6e, 0x28, 0x3a, 0x4c,
    0x60, 0x6e, 0x2d, 0x45, 0x5d, 0x75, 0x8c, 0x2d, 0x45, 0x5d, 0x75, 0x8c, 0x37, 0x55, 0x73, 0x91,
    0xaa, 0x37, 0x55, 0x73, 0x91, 0xaa, 0x46, 0x64, 0x82, 0xa0, 0xc3, 0x55, 0x79, 0x9d, 0xc1, 0xdc,
    0x6e, 0x95, 0xbc, 0xe3, 0xff, 0x87, 0xae, 0xd5, 0xfc, 0x118, 0xa0, 0xc7, 0xee, 0x115, 0x131, 0xb9,
    0xe0, 0x107, 0x12e, 0x14a, 0xeb, 0x112, 0x139, 0x160, 0x17c, 0x14f, 0x176, 0x19d, 0x1c4, 0x1e0
};
void *g_desc_bar_save = 0;
int g_panel_y = 0;
int g_panel_selected = -1;
