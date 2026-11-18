#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct HS *g_doll_hotspots;
/* BSS end */
/* Module: party_wears_body_armour, party_effective_hp, item_armour_enchant_bonus, item_armour_ac_value, party_armour_class, item_is_key, party_slot_identified,
   party_set_slot_identified, container_slot_identified, container_set_slot_identified, item_is_elven_chain, party_wears_ring, inventory_draw_item_icon, party_race_is_medium,
   item_container_holds, item_container_remove, party_has_item, party_remove_item, item_container_weight, inventory_draw_title_bar, inventory_describe_item,
   party_carried_weight, party_max_carry, party_encumbrance_level, inventory_draw_ac_badge, inventory_draw_portrait_box, inventory_show_item_cursor, inventory_show_item_cursor_rect,
   inventory_draw_character_sheet, inventory_draw_open_container, inventory_draw_paper_doll, inventory_open_container_anim, inventory_close_container_anim, inventory_draw_pack_grid, inventory_redraw_member,
   inventory_enter, container_accepts_kind, container_put_item, member_scribe_scroll, inventory_swap_hand_slot, inventory_toggle_sheet, inventory_mode_is_click,
   inventory_click_container, inventory_click_pack_grid, member_add_strength, member_base_strength, party_slot14_item_effects, item_is_thief_armour, inventory_click_doll,
   party_swap_members, inventory_show_effects, inventory_show_load, inventory_show_ailments, inventory_panel_click, debug_pick_item, inventory_loop */
/* names inside g_container_types (tools/dataview.py): views of the object its module defines */
#define g_container_type0_kind ((unsigned char *)((char *)g_container_types + 0x4))
#define g_container_type0_slots_v (*(short * *)((char *)g_container_types + 0x5))
#define g_container_type0_slots_p g_container_type0_slots_v
#define g_container_type0_idflags (*(unsigned char *)((char *)g_container_types + 0x9))
#pragma pack(1)
/* local G: struct container_type */   /* the container-type table at 0x57330 (62 rows) */
#pragma pack()
extern struct container_type g_container_types[];
/* names inside g_encumbrance_limits (tools/dataview.py): views of the object its module defines */
extern unsigned short g_encumbrance_limits[][5];
#define g_encumbrance_limit_max0 (*(unsigned short *)((char *)g_encumbrance_limits + 0x8))
/* names inside g_open_container (tools/dataview.py): views of the object its module defines */
#define g_open_container0_type ((unsigned char *)((char *)g_open_container + 0x1))
#define g_open_container0_st_signed ((signed char *)((char *)g_open_container + 0x2))
#define g_open_container0_st g_open_container0_st_signed
#define g_open_container0_item ((unsigned char *)((char *)g_open_container + 0x3))
/* ---- from build/var/mod/parts/p1eee0.c */
/* party_wears_body_armour and member_scribe_scroll in one file (round 62 lane Z): member_scribe_scroll's auto initialiser range[6][2] is the module's lead data at 0x1eeb0 (the compiler emits it ahead of the first function of the object), so it lands at 0x1eeb0 only when party_wears_body_armour is the first function of the file; replaces src/CODE2/f1eee0.c and src/CODE2/f21630.c, supersedes asmfb/w1eeb0.asm */
/* party_wears_body_armour @ 0001eee0 */
#include "world.h"
#include "chars.h"
 
int party_wears_body_armour(int i)
{
    int t = g_party[i].inv[16];
    if (t != -1 && ((unsigned char *)g_item_types)[t * 0x41 + 0x2f] == 4) return 1; /* STANDIN: if / return 1 / return 0 instead of the returned condition - orders the i * 0x248 / t tie as the original under -oa */
    return 0;
}

/* ---- from build/var/mod/parts/p1ef14.c */
/* party_effective_hp @ 0001ef14 */
 
int party_effective_hp(int i)
{
    int r = g_party[i].hp;
    r += g_party[i].absorb_extra;
    r += g_party[i].temp_hp;
    return r;
}

/* ---- from build/var/mod/parts/p1ef34.c */
/* round 22: written with a byte pointer (21 expression nodes, so the module calls it as the original does in all six places; with &((struct IT *)g_item_types)[i] it had 19 and item_armour_ac_value/party_armour_class expanded it, recipe 40). */
/* item_armour_enchant_bonus @ 0001ef34: magic bonus of item i (minus the enchantment byte for weapon classes 2..8) */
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

/* ---- from build/var/mod/parts/p1ef70.c */
extern int party_wears_body_armour(int i); /* module prototype */
extern int item_armour_enchant_bonus(int i); /* module prototype */
extern int party_wears_ring(int i, int v); /* module prototype */
extern int party_encumbrance_level(int i); /* module prototype */
/* (item_armour_ac_value: defined in this module) */
/* The copy of item_armour_ac_value ahead of the function is the module's own definition (src/CODE2/f1ef70.c): the original expands it in line here, which needs both in one compile; it goes away when module 0x1eee0 becomes one module file. */
/* item_armour_ac_value @ 0001ef70: armour bonus of item it (base value plus magic) */
#include "world.h"
 
int item_armour_ac_value(int it)
{
    int r;
    if (it == -1) return 0;
    r = *(signed char *)(((char *)g_item_types) + it * 0x41 + 0x34);
    r += item_armour_enchant_bonus(it);
    return r;
}

 

/* party_armour_class @ 0001efa0: armour class of party member i (base, armour, shield, dexterity, rings, level and conditions) */
#include "world.h"
#define M000718e0_iO ((char *)&g_party)
extern int member_hand_usable(int, int);
 extern signed char g_dex_adj_and_slot_store[];   /* the table is indexed from 1: 0x56faf = g_dex_adj_and_slot_store - 1 */
#define CS(i, o) (*(short *)(M000718e0_iO + (i) * 0x248 + (o)))
extern int item_armour_ac_value(int);
int party_armour_class(int i)
{
    int it, lv, ac, f;
    ac = *(signed char *)(M000718e0_iO + i * 0x248 + 0x1b);
    ac += item_armour_ac_value(CS(i, 0x60));
    if (CS(i, 0x68) == 0x51 && !party_wears_body_armour(i)) {
        if (ac > 5) ac = 5;
        ac += item_armour_enchant_bonus(CS(i, 0x60));
    }
    ac += item_armour_ac_value(CS(i, 0x62));
    ac += (g_dex_adj_and_slot_store - 1)[*(unsigned char *)(M000718e0_iO + i * 0x248 + 0x35)];
    it = CS(i, 0x5c);
    if (it != -1 && member_hand_usable(i, 0)) ac += item_armour_ac_value(it);
    it = CS(i, 0x5e);
    if (it != -1 && member_hand_usable(i, 1)) ac += item_armour_ac_value(it);
    lv = party_encumbrance_level(i);
    if (lv == 3) ac++;
    if (lv == 4) ac += 3;
    f = *(int *)(M000718e0_iO + i * 0x248 + 0x132);
    if ((f & 1) && ac > 6 && !party_wears_body_armour(i)) ac = 6;
    if (f & 0x80) ac -= 2;
    if (party_wears_ring(i, 0x46)) ac--;
    return ac;
}

#undef M000718e0_iO
#undef CS
/* ---- from build/var/mod/parts/p1f168.c */
/* item_is_key @ 0001f168: is item k a key */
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

/* ---- from build/var/mod/parts/p1f218.c */
/* (party_slot_identified, inventory_show_item_cursor: defined in this module) */
/* round 62 second blind rewrite; the copies of party_slot_identified / inventory_show_item_cursor are the module definitions, expanded in line here */
/* LAYOUT-ONLY copies of the module's expanded callees (src/CODE2/f1f218.c, f200c8.c) */

unsigned char party_slot_identified(int i, int bit) { return (g_party[i].identified & (1 << bit)) >> bit; }

/* ---- from build/var/mod/parts/p1f238.c */
/* party_set_slot_identified @ 0001f238 */
#define g_member0_inv (*(short *)((char *)&g_party + 64)) /* STANDIN: view, g_party + 0x40 */
 
void party_set_slot_identified(int i, int bit, int val)
{
    if (((short *)((char *)&g_member0_inv + i * 0x248))[bit] != -1) {
        g_party[i].identified &= ~(1 << bit);
        g_party[i].identified |= val << bit;
    }
}

/* ---- from build/var/mod/parts/p1f274.c */
/* (container_slot_identified, container_set_slot_identified, inventory_show_item_cursor, inventory_mode_is_click: defined in this module) */
/* LAYOUT-ONLY copies of the module's expanded callees (src/CODE2/f1f274.c with the unsigned char return of m23f70's
   declaration, f1f290.c, f200c8.c) */

unsigned char container_slot_identified(int i, int bit) { return (*((unsigned char *)&g_container_type0_idflags + i * 10) & (1 << bit)) >> bit; }



#define FLAGS(i) (*((unsigned char *)&g_container_type0_idflags + (i) * 10))
void container_set_slot_identified(int i, int bit, int val)
{
    FLAGS(i) &= ~(1 << bit);
    FLAGS(i) |= val << bit;
}

#undef FLAGS
/* ---- from build/var/mod/parts/p1f2b4.c */
/* item_is_elven_chain and item_is_thief_armour (same module: the first is expanded inline into the second) */
int item_is_elven_chain(int k)
{
    if (k == 0x10) return 1;
    if (k == 0x5f) return 1;
    return 0;
}

/* ---- from build/var/mod/parts/p1f2d4.c */
/* party_wears_ring @ 0001f2d4 */

int party_wears_ring(int i, int v)
{
    if (g_party[i].inv[12] == v) return 1;
    if (g_party[i].inv[13] == v) return 1;
    return 0;
}

/* ---- from build/var/mod/parts/p1f308.c */
/* inventory_draw_item_icon @ 0001f308 */
#include "world.h"
extern void gfx_draw_res_remap(int, int, int, int, int, void *); extern void gfx_draw_res(int, int, int, int, int);
extern short g_detect_magic_count[]; /* STANDIN: declared as an array - under -oa the scalar is a zero-savings memory node that flips the item-offset tie (recipe 244); the element is none, same compare */ extern unsigned char g_status_tint_5[];
void inventory_draw_item_icon(int a, int b, int c, int i)
{
    if (g_detect_magic_count[0]) { /* STANDIN: element 0 of the array view */
        unsigned char *m = ((unsigned char *)g_item_types) + i * 0x41;
        if (m[0x37] || *(short *)(m + 0x32)) { gfx_draw_res_remap(0, a, b, c, 1, g_status_tint_5); return; }
    }
    gfx_draw_res(0, a, b, c, 1);
}

/* ---- from build/var/mod/parts/p1f368.c */
/* party_race_is_medium @ 0001f368: 0 for a member of class 2, 3 or 4 (the party table byte at +0x14 of the 0x248-byte record), else 1.
   The table read is written out in each comparison (recipe 6): the code is the same as with one local, but the function then
   has more than 20 expression nodes, so -oe does not expand it, and the original calls it from inventory_draw_paper_doll and inventory_panel_click
   (round 16; with `int t = ...` it has 16 nodes and is expanded into both callers). */

int party_race_is_medium(int i)
{
    if (g_party[i].race == 4 || g_party[i].race == 3 || g_party[i].race == 2) return 0;
    return 1;
}

/* ---- from build/var/mod/parts/p1f390.c */
/* item_container_holds @ 0001f390: is item b inside container item a (recursive) */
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

/* ---- from build/var/mod/parts/p1f40c.c */
extern void container_set_slot_identified(int i, int bit, int val); /* module prototype */
/* (container_set_slot_identified: defined in this module) */
/* The copy of container_set_slot_identified ahead of the function is the module's own definition (src/CODE2/f1f290.c): the original expands it in line here (-oe), which needs both in one compile; it goes away when module 0x1eee0 becomes one module file. */
/* container_set_slot_identified @ 0001f290 */

#define FLAGS(i) (*((unsigned char *)&g_container_type0_idflags + (i) * 10))

/* item_container_remove @ 0001f40c: remove item b from inside container item a (recursive) */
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
/* ---- from build/var/mod/parts/p1f4b0.c */
extern int item_container_holds(short a, short b); /* module prototype */
/* party_has_item @ 0001f4b0: does anyone in the party carry item b (in hand or in any slot) */
#include "chars.h"
#define g_member0_flags (g_party[0].status)
 extern short g_held_item; 
int party_has_item(short b)
{
    int off, k;
    if (g_held_item != -1) {
        if (item_container_holds(g_held_item, b)) return 1;
    }
    for (off = 0; off < 0x920; off += 0x248) {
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

/* ---- from build/var/mod/parts/p1f540.c */
extern void party_set_slot_identified(int i, int bit, int val); /* module prototype */
extern int item_container_remove(short a, short b); /* module prototype */
/* party_remove_item @ 0001f540: remove item from the hand or from any party member's pack (also inside containers) */
#include "chars.h"
extern void cursor_set_held_item(short, unsigned char); 
extern short g_held_item; 
#define SLOT(off, j) (*(short *)((char *)&g_member0_inv + (off) + (j) * 2))
void party_remove_item(int item)
{
    int k, j, off;
    if (g_held_item != -1) {
        if (g_held_item == item) { cursor_set_held_item(-1, 0); return; }
        if (item_container_remove(g_held_item, item)) return;
    }
    for (k = 0, off = 0; k < 4; k++, off += 0x248) {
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
/* ---- from build/var/mod/parts/p1f5f8.c */
/* item_container_weight @ 0001f5f8: total weight of the contents of container type t (nested containers count) */
#include "world.h"
#define g_container_types ((unsigned char *)&g_container_types)
#undef g_container_type0_slots_p
#define g_container_type0_slots_p ((char *)&g_container_type0_slots_v)
  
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
/* ---- from build/var/mod/parts/p1f66c.c */
/* inventory_draw_title_bar @ 0001f66c: draw the decorated title bar with centred text s */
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

/* ---- from build/var/mod/parts/p1f790.c */
extern int item_container_weight(int t); /* module prototype */
extern void inventory_draw_title_bar(char *s); /* module prototype */
/* inventory_describe_item @ 0001f790: show the description of item (name, enchantment when identified, damage or armour class, weight, capacity or charges) */
#include <string.h>
#include <stdlib.h>
#include "world.h"
#define g_container_types ((struct container_type *)&g_container_types)
struct IT { char name[0x2f]; unsigned char cls, wt; signed char sub; unsigned char p0, p1; signed char acb; unsigned short fl; unsigned char ac, d[6], y[3]; };
  extern char g_text_buf[], *g_charges_label; extern unsigned char g_desc_msg_active, g_item_charges[]; extern void *g_desc_bar_save; /* void * as in the module's other files (was int) */
extern void gfx_put_block(int, int, int, int, int), res_string_get(char *, int); extern char *str_int_to_dec(int), *str_long_to_dec(int);
 extern unsigned pf_ticks(void);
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
/* ---- from build/var/mod/parts/p1fd84.c */
extern int item_container_weight(int t); /* module prototype */
/* party_carried_weight @ 0001fd84: half the total weight of the 21 item slots */
#include "world.h"
  
#define MON(s,o) (((char *)g_item_types)[(s) * 0x41 + (o)])
int party_carried_weight(int i)
{
    int sum = 0, k, s;
    for (k = 0; k < 21; k++) {
        s = *(short *)((char *)&g_member0_inv + i * 0x248 + k * 2);
        if (s != -1) {
            sum += (unsigned char)MON(s, 0x30);
            if ((unsigned char)MON(s, 0x2f) == 1) sum += item_container_weight((signed char)MON(s, 0x31));
        }
    }
    return sum / 2;
}

#undef MON
/* ---- from build/var/mod/parts/p1fde4.c */
/* party_max_carry @ 0001fde4: experience table lookup from class index and level */
 
int party_max_carry(int i)
{
    int n = g_party[i].ability[0][0];
    int lv = g_party[i].ability[6][0];
    if (lv >= 1 && lv <= 0x32) n += 1;
    if (lv >= 0x33 && lv <= 0x4b) n += 2;
    if (lv >= 0x4c && lv <= 0x5a) n += 3;
    if (lv >= 0x5b && lv <= 0x63) n += 4;
    if (lv == 100) n += 5;
    return *(unsigned short *)((char *)&g_encumbrance_limit_max0 + (n - 2) * 10);
}

/* ---- from build/var/mod/parts/p1fe44.c */
extern int party_carried_weight(int i); /* module prototype */
/* party_encumbrance_level @ 0001fe44: experience level band (0..4) of party member i; class 0x12 is split by its sub-value */
  extern unsigned short g_encumbrance_limits[][5];
int party_encumbrance_level(int i)
{
    int c, v, x, k;
    c = *((unsigned char *)&g_member0_abilities + i * 0x248);
    if (c == 0x12) {
        v = *((unsigned char *)&g_member0_byte3f + i * 0x248);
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

/* ---- from build/var/mod/parts/p1fed0.c */
extern int party_armour_class(int i); /* module prototype */
extern int party_encumbrance_level(int i); /* module prototype */
#define text_draw_centred ((void (*)(int, int, int, void *, int))text_draw_centred)
/* inventory_draw_ac_badge @ 0001fed0 */
 extern void gfx_draw_res(int, int, int, int, int);  extern void *str_int_to_dec(int); 
extern int g_panel_y; /* int as in the module's other files (was char *): one declaration for the module */
void inventory_draw_ac_badge(int a)
{
    gfx_draw_res(party_encumbrance_level(a), 0x10, g_panel_y + 0x44, 0x11, 2);
    gfx_draw_res(0, 0x10, g_panel_y + 0x38, 0x10, 2);
    text_draw_centred(0x16, g_panel_y + 0x38, 0xe, str_int_to_dec(party_armour_class(a)), 0);
}

#undef text_draw_centred
/* ---- from build/var/mod/parts/p1ff3c.c */
extern void inventory_draw_ac_badge(int a); /* module prototype */
#define M000718e0_iO ((char *)&g_party)
#define gfx_draw_res_remap ((void (*)(int, int, int, int, int, unsigned char *))gfx_draw_res_remap)
/* Round 53 (module 0x1eee0 plain, 6 compiles + trace): the difference is the r * 0x100 temp t24 taking r's dying ECX (original EDX): t24 and r tie at savings 4; tw.py t24<t8 accepts only an insert of a 0/1-savings node at pre-sort 4/9/21/26 or one of 0/1/4 at 31 (cross-block). y before hp (19), r * 0x100 + base (5), hp in one statement (15), mx before hp (5), hp/mx/bar/y declared in the if block (5). Most likely untested cause: one more cross-block value of one use (a 0-savings node: under -oa a memory node, which is why the function matches without -ol / with other node sets). */
/* Round 18 (module 0x1eee0, 5 lines): r * 0x100 is formed in a copy in the original (allocation order of r and its product); r declared last, r or r and pic in an inner block, the call nested in the argument list: no change. Round 27: in module 0x1eee0 it MATCHES under -oa (real 10.0a); under plain -ox (module best set, 36/56 vs 32/56) 181 lines (shift; 1 region). Instrument gate IDENTICAL (plain, truncated module): r = t9 (ECX), r*0x100 = t25 ties with r at savings 4 and follows r into ECX by the move bonus; whatif t25 before r: move r's node or insert a zero-savings node at 4/9/21/26/31 (what the -oa global nodes do); all 720 declaration orders of the six locals: one code. So the function decides for -oa unless a source gives plain -ox one cross-block node more; most likely untested cause: a kept value crossing the pic branch (none found that keeps the code). 0 real, 721 instrument. */
/* inventory_draw_portrait_box @ 0001ff3c: draw party member i's portrait box: frame, name, portrait, health bar and status icons */
/* In module 0x1eee0 (-ox -oe -ot, 2026-11-10): matches only under -oa. Without it the palette offset r * 0x100 is
   formed in r's own register (shl ecx,8) instead of a copy (mov edx,ecx; shl edx,8), and the record offset then
   takes other registers (181 lines). Q2: in the original r stays live (ecx) past that use. Not attempted further. */
extern void gfx_draw_resource_picture(int, int, int, int), text_draw_centred(int, int, int, char *, int), pf_video_fill_rect(int, int, int, int, int), gfx_draw_res(int, int, int, int, int);
extern int party_status_icon(int);
extern int g_panel_y, g_res_base_portraits;  extern unsigned char g_status_tint_0_2[];
#define CB(i, o) (*(unsigned char *)(M000718e0_iO + (i) * 0x248 + (o)))
#define CS(i, o) (*(short *)(M000718e0_iO + (i) * 0x248 + (o)))
#define CU(i, o) (*(unsigned short *)(M000718e0_iO + (i) * 0x248 + (o)))
#define CI(i, o) (*(int *)(M000718e0_iO + (i) * 0x248 + (o)))
void inventory_draw_portrait_box(int i)
{
    int r, pic, hp, mx, bar, y;
    gfx_draw_resource_picture(0, g_panel_y, 0, 2);
    text_draw_centred(2, g_panel_y, 0x50, M000718e0_iO + i * 0x248, 1);
    r = party_status_icon(i);
    pic = CB(i, 0x13) * 0x17 + g_res_base_portraits + *(signed char *)(M000718e0_iO + i * 0x248 + 0x12);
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
/* ---- from build/var/mod/parts/p200c8.c */


extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;
void inventory_show_item_cursor(unsigned spr, unsigned c)
{
    if (spr >= 0xa7 && spr <= 0xc9) g_pending_story_event = 0x3a;
    gfx_page_show_with_item(g_draw_page, spr, c);
    g_draw_page ^= 1;
}

/* ---- from build/var/mod/parts/p20108.c */
/* (inventory_show_item_cursor_rect: defined in this module) */
/* round 61 blind rewrite. The copy of inventory_show_item_cursor_rect ahead of the function is the module's own definition (src/CODE2/f20108.c): the original expands it in line here, which needs both in one compile; it goes away when module 0x1eee0 becomes one module file. */
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;
void inventory_show_item_cursor_rect(unsigned spr, unsigned c, int x, int y, int w, int h)
{
    if (spr >= 0xa7 && spr <= 0xc9) g_pending_story_event = 0x3a;
    gfx_page_copy_region_with_item(g_draw_page, spr, c, x, y, w, h);
    g_draw_page ^= 1;
}

/* ---- from build/var/mod/parts/p20158.c */
extern int party_armour_class(int i); /* module prototype */
/* inventory_draw_character_sheet @ 00020158: draw the character sheet of party member who: classes, levels, alignment, race and sex, the six ability scores (current and base), armour class, hit points and experience per class */
/* MATCH round 65 lane AP (real 10.0a, -3s -ox -oe -ot -w0, module 0x1eee0 plain). From the round-42 draft: first ability loop rewritten with t / q / o (copies) - the old pair t149 410 / t316 404 was a savings gap; o and q as copies of one product tie at 404; declaration order searched (40 random, 2 MATCH). */
#include <stdio.h>
#include <string.h>
#define M000718e0_iO ((unsigned char *)&g_party)
extern char g_text_buf[]; extern int g_panel_y; extern unsigned char g_desc_msg_active; extern unsigned short g_xp_table[][20];

extern void gfx_draw_res(int, int, int, int, int), res_string_get(char *, int), text_draw_centred(int, int, int, char *, int), text_draw_at(int, int, char *, int);
extern void gfx_remap_picture(char *, int), text_draw_right(int, int, char *, int), text_set_colour(char *), text_draw_string(char *, int);
extern char *str_int_to_dec(int), *str_long_to_dec(int); extern int *res_get(int, int), text_width(char *, int);
#define CB(w, o) (*(unsigned char *)(M000718e0_iO + (w) * 0x248 + (o)))
struct PCREC { char b[0x248]; };
#define CBS(w, o) (*(unsigned char *)(M000718e0_iO + (w) * sizeof(struct PCREC) + (o))) /* STANDIN: unsigned product (sizeof) is a different expression from the int product, so the second ability loop does not share its who * 0x248 with the HP section (round 42) */
#define CC(w, o) (*(signed char *)(M000718e0_iO + (w) * 0x248 + (o)))
#define CW(w, o) (*(short *)(M000718e0_iO + (w) * 0x248 + (o)))
#define CI(w, o) (*(int *)(M000718e0_iO + (w) * 0x248 + (o)))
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
/* ---- from build/var/mod/parts/p20a70.c */
extern void inventory_draw_item_icon(int a, int b, int c, int i); /* module prototype */
/* inventory_draw_open_container: draw character c's open container window, part st (1, 2: the frame; 3: the slots with their items) */
#include "world.h"
#include "records.h"
#define g_container_types ((struct container_type *)&g_container_types)

extern struct open_container g_open_container[];
extern int g_panel_y;
extern void gfx_draw_resource_picture(int, int, int, int), pf_video_fill_rect(int, int, int, int, int);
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
/* ---- from build/var/mod/parts/p20bbc.c */
extern int item_is_key(int k); /* module prototype */
extern void inventory_draw_item_icon(int a, int b, int c, int i); /* module prototype */
extern int party_race_is_medium(int i); /* module prototype */
extern void inventory_draw_open_container(int c, int st); /* module prototype */
/* MATCH (round 70 lane BR, module set -3s -ox -oe -oa -ot -w0, real 10.0a): 1005/1005 standalone and in the merged module 0x1eee0. The two -oa memory nodes the plain list lacks are gone: the item-table pointer g_item_types read through the level record (ITEMP, as in m307e8.c) and g_panel_y read through its neighbour g_desc_bar_save's address; with g_res_base_item_icons as an array (lane BQ) the -oa list equals the plain list and the original registers follow (the +2 bytes were the register-choice mov/add). Before: lane BQ 1007/1005, 19 masked lines. */
/* MATCH round 65 lane AV (plain -3s -ox -oe -ot -w0, real 10.0a): 1005/1005. From lane AP's 7-line draft (r65ap/best/f20bbc.c).
   The remaining pass-1 ties (class-10 record offsets before the 0x5e m*4 temp and x, the first-block sum, the 0x5c else-arm
   load/copy pair, the 0x5e tail side*0x12 product in esi) were moved by code-neutral node edits, found with a combination
   sweep (build/var/r65av/gen.py specs side1,fd1,L64,L5c,X5e,N6,L58,C5e): side in one statement again; first-block sum in
   named locals a / b; block-local ids in the 0x64, 0x58 and 0x5c-else blocks; the 0x5e else-arm sprite through s6; the 0x5e
   x argument through x5; the 0x5e compare value named c. */
#include "world.h"
#define g_open_container ((signed char *)g_open_container)
#define M000718e0_iO ((char *)&g_party)
#define res_get ((unsigned char *(*)(int, int))res_get)

extern void gfx_draw_resource_picture(int, int, int, int), gfx_mirror_sprite(int, unsigned char *), pf_video_fill_rect(int, int, int, int, int);

extern int g_panel_y, g_res_base_item_icons[];
extern void *g_desc_bar_save;
struct YV { int v; };
#define g_panel_y (((struct YV *)((char *)&g_desc_bar_save + 4))->v) /* STANDIN: g_panel_y read through its neighbour g_desc_bar_save's address (same address and bytes): a record access is no -oa memory node */ /* STANDIN: g_res_base_item_icons declared as an array - under -oa its scalar is a zero-savings memory node; read as element 0 it is none (recipe 244) */



#define RB(o) ((unsigned char)M000718e0_iO[(o) + m * 0x248])
#define RS(o) (*(short *)(M000718e0_iO + (o) + m * 0x248))
struct IP { unsigned char *p; };
#define ITEMP (((struct IP *)((char *)&B00075618_b1 - 0x40))->p) /* STANDIN: the item-table pointer g_item_types read through the level record B00075618_b1 (0x75618 - 0x40 = 0x755d8, same address and bytes): a record access is no -oa memory node */
#define SPR(i) (*(short *)((ITEMP) + (i) * 0x41 + 0x2d))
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
                spr++; /* STANDIN (round 44): add, load 6, then inc - the original order of the then-arm */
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
/* ---- from build/var/mod/parts/p20fac.c */
extern void inventory_draw_paper_doll(int m); /* module prototype */
#define g_open_container ((unsigned char *)g_open_container)
#undef g_open_container0_st
#define g_open_container0_st ((unsigned char *)g_open_container0_st_signed)
/* (inventory_show_item_cursor_rect: defined in this module) */
/* Round 69 lane BQ: the static helper is gone - its out-of-line copy shifted the module (every static is emitted, also ahead of the first function); the call goes to the module's own inventory_show_item_cursor_rect, which the compiler expands in line (defined earlier, <= 20 nodes). The copy of inventory_show_item_cursor_rect ahead of the function is the module's own definition (src/CODE2/f20108.c): it goes away when module 0x1eee0 becomes one module file. */
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

/* Round 37 (real 10.0a, module m1eee0 plain): the static show is inventory_show_item_cursor_rect expanded; in the merged module `inventory_show_item_cursor_rect(g_held_item, g_held_item_flag, 0xc4, k * 0x50, 100, 0x50);` (the following ^= 1 is the callee's) leaves every matched function unchanged and moves inventory_draw_paper_doll from 1076 to 1004/1005 bytes (show's copy sat in its extent); this function stays 336/264 (structural). */
/* inventory_open_container_anim @ 00020fac: start portrait animation of slot k (face a, b, c): preload frames, then play four frames */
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
/* ---- from build/var/mod/parts/p210b4.c */
extern void inventory_draw_paper_doll(int m); /* module prototype */
/* (inventory_show_item_cursor_rect: defined in this module) */
/* Round 71 lane FC: MATCH under the module set -3s -ox -oe -oa -ot -w0 (standalone and in the scratch merge). The call goes to the module's own inventory_show_item_cursor_rect, expanded in line (the copy below is the module's definition, src/CODE2/f20108.c; it goes away when module 0x1eee0 becomes one module file). The code was right since round 69; left was the savings-122 tie of the expansion's parameter temps (x must be allocated before w, w before y: EDX / ECX / EDI) and, once that is right, the frame order of the three temps without a register (c, spr, h). Both follow from the order in which the FIRST RoughSortTemps leaves the six parameter temps (all rough savings 40): pass 1 takes its cross-block nodes in the reverse of that order, the slot sort takes its input from it. Three dead helper locals (a, b, c below) are entries of that first sort only: their stores survive InsDead (the helper is read by a later store), are counted by RoughSortTemps, and are deleted by AxeDeadCode before pass 1, so they add no node, no slot and no code. Found with a model of both sorts and of the slot sort (build/var/r71fc/m3.py, slot.py; each reproduces the real lists), then compiled once. In that model nothing smaller works: 0-2 such entries with 0-6 -oa memory nodes, memory-node counts 0-29 alone, dead stores to k / base / idx / i alone, entry-block spellings and declaration orders give no order with both the registers and the slots right (14 memory nodes give the registers but the slots c / h / spr rotated - compiled, p14a.c). */
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

/* inventory_close_container_anim @ 000210b4: turn the portrait of party member i through its four frames */
extern void gfx_set_draw_page(unsigned char), gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int);
extern int g_draw_page, g_pending_story_event; extern short g_held_item; extern unsigned char g_held_item_flag;
#include "records.h"
#define g_open_container ((unsigned char *)g_open_container)
#undef g_open_container0_st
#define g_open_container0_st ((unsigned char *)g_open_container0_st_signed)
extern struct cursor_state g_cursor;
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
/* ---- from build/var/mod/parts/p2118c.c */
extern void inventory_draw_item_icon(int a, int b, int c, int i); /* module prototype */
extern void inventory_draw_paper_doll(int m); /* module prototype */
/* Round 69 lane BQ: matches under the module set -3s -ox -oe -oa -ot -w0 (and plain -ot) with p initialised ahead of the loop. */
/* inventory_draw_pack_grid @ 0002118c: draw the inventory panel of party member i: the 12 carried items in a 4 x 3 grid */
/* In module 0x1eee0 (-ox -oe -ot, 2026-11-10): matches only without -ot (file flags -ox -oe). Under -ot the je over the
   loop body to the increment is a near jump (6 bytes, 224/220); every other byte is equal. The loop has a known
   count of 12, and with -ot the code generator aligns labels of such loops (cg DepthAlign), so the jump is sized
   for the worst case. Q1-Q4 do not apply (no register differs). Tried: without the volatile reread (the read is
   then CSE'd: 217/220), the reread through the record address instead of p (worse). Blocked; the volatile is a
   workaround (recipe 2) and the cause of the reread is open. */
#include "world.h"
#define M000718e0_iO ((char *)&g_party)
extern void gfx_draw_res(int, int, int, int, int), gfx_draw_resource_picture(int, int, int, int);
extern int g_panel_y; 
void inventory_draw_pack_grid(int i)
{
    short *p; int k, m;
    gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
    gfx_draw_resource_picture(0x128, g_panel_y, 4, 2);
    p = (short *)(M000718e0_iO + i * 0x248 + 0x40); /* STANDIN: p set ahead of the for, not in its init - with -ot the skip jump to the increment is then sized short as in the original */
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
/* ---- from build/var/mod/parts/p21268.c */
extern void inventory_draw_portrait_box(int i); /* module prototype */
extern void inventory_draw_character_sheet(int who); /* module prototype */
extern void inventory_draw_pack_grid(int i); /* module prototype */
/* inventory_redraw_member @ 00021268: redraw a party member's portrait area */
#include "chars.h"
extern void gfx_draw_resource_picture(int, int, int, int); extern void gfx_draw_frame(int, int, int, int, unsigned char);
extern int g_member_sheet_mode[], g_panel_y, g_panel_selected;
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

/* ---- from build/var/mod/parts/p212ec.c */
extern void inventory_describe_item(int item, int ident); /* module prototype */
extern void inventory_redraw_member(int i); /* module prototype */
/* (inventory_show_item_cursor: defined in this module) */
/* Round 69 lane BQ: the static helper is gone - its out-of-line copy shifted the module (every static is emitted, also ahead of the first function); the call goes to the module's own inventory_show_item_cursor, which the compiler expands in line (defined earlier, <= 20 nodes). The copy of inventory_show_item_cursor ahead of the function is the module's own definition (src/CODE2/f200c8.c): it goes away when module 0x1eee0 becomes one module file. */
extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;

/* Round 53 (module 0x1eee0 plain, 6 compiles + trace): with the static H replaced by inventory_show_item_cursor (expanded): 8 lines, the spr / c parameter temps of the expansion exchanged (t10 / t12 at 46): tw.py accepts removing the loop's constant 4, k, t6, t11 or several 46-temps, or inserting at 5-10. k in a block / do-while loop (8), the mem_alloc result in a local p before or after the store (8 / 10), assignment inside the argument (14). */
/* Round 37 (real 10.0a, module m1eee0 plain): in the merged module the static H is a device: with H removed and the call written as inventory_show_item_cursor(g_held_item, g_held_item_flag) (expanded, recipe 26) inventory_redraw_member matches in the module as well (37 -> 38/56: H's out-of-line copy had shifted it); inventory_enter itself stays at 27 lines (class C: spr's load must take EBX, which k held in the loop; forcing the 46-group, 400 orders: 27). This file keeps H because alone it cannot see inventory_show_item_cursor's body (the module file would). */
/* inventory_enter @ 000212ec: redraw the four party portraits, rebuild the side panel and show the page */
/* In module 0x1eee0 (-ox -oe -ot, 2026-11-10): H plus the following `g_draw_page ^= 1` is inventory_show_item_cursor(g_held_item,
   g_held_item_flag) expanded (recipe 26; inventory_show_item_cursor and inventory_show_item_cursor_rect are never called in the original, only expanded).
   The static copy H is emitted in the module and shifts its neighbours. With the call to the module's inventory_show_item_cursor
   and its second parameter `unsigned c` (it still matches alone; with `unsigned char c` the byte is loaded with
   mov bl) only the registers of spr/c are swapped (original spr ebx, c eax): Q1 no clobber; Q2 equal; Q3 order of
   the two parameter temporaries of the expansion; Q4 -. Without -oa; with -oa the H form matches. Tried 3
   (real call, unsigned c, int c). Not changed: needs inventory_show_item_cursor visible, which the file cannot hold alone. */
extern void gfx_set_draw_page(unsigned char), gfx_get_block(void *, int, int, int, int), gfx_page_show_with_item(int, short, unsigned char), ui_click_flush(void);
extern void *mem_alloc(int);
extern int g_draw_page, g_panel_y, g_pending_story_event; extern void *g_desc_bar_save; extern short g_held_item; extern unsigned char g_held_item_flag, g_ui_screen[]; /* STANDIN: g_ui_screen declared as an array - under -oa its scalar is a zero-savings memory node that puts t6 ahead of t11 in their tie; the element is none (recipe 244) */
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

/* ---- from build/var/mod/parts/p213ac.c */
extern int item_container_weight(int t); /* module prototype */
/* (container_set_slot_identified, container_accepts_kind: defined in this module) */
/* LAYOUT-ONLY copies of the module's container_set_slot_identified (src/CODE2/f1f290.c, expanded in line) and container_accepts_kind (src/CODE2/f213ac.c: the original's jump table of container_put_item follows it directly) */

#define FLAGS(i) (*((unsigned char *)&g_container_type0_idflags + (i) * 10))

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


extern void gfx_set_draw_page(unsigned char);
extern int container_accepts_kind(unsigned, int);
extern int g_draw_page;
int container_put_item(int c, int s, int n, int f)
{
    int t, k, w;
    short *p;
    t = M000718e0_iO[c].inv[s];
    t = ITEMS[t].sub;
    p = g_container_types[t].slots;
    if (n != -1) {
        switch (g_container_types[t].kind) {
        case 3: if (ITEMS[n].cls != 0xd) return 0; break;
        case 4: if (ITEMS[n].cls != 0xe) return 0; break;
        case 5: if (ITEMS[n].cls != 0xc) return 0; break;
        case 6: if (ITEMS[n].cls != 0xf) return 0; break;
        }
    }
    if (g_container_types[t].kind >= 2 || n == -1 || !ITEMS[n].grip) {
        if (n != -1 && ITEMS[n].cls == 1 && n != 0x50 && !container_accepts_kind(g_container_types[t].kind, g_container_types[ITEMS[n].sub].kind)) return 0;
        if (g_container_types[t].kind == 4 && (n == 0x114 || n == 0x115 || n == 0x128)) return 0;
        for (k = 0; k < g_container_types[t].capacity; k++)
            if (p[k] == -1) break;
        if (k == g_container_types[t].capacity) return 0;
        w = item_container_weight(t);
        w -= ITEMS[t].weight;
        if (n != -1) {
            if (ITEMS[n].cls == 1) w += item_container_weight(ITEMS[n].sub);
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
/* ---- from build/var/mod/parts/p21630.c */
extern void inventory_describe_item(int item, int ident); /* module prototype */
 

/* member_scribe_scroll @ 00021630: character c reads the mage scroll item n: learn the spell into its empty cell, or say why not; 1 when learnt */
#include <stdio.h>
#include <string.h>
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)

extern void quest_flag_set(int), res_string_get(char *, int);
extern unsigned pf_ticks(void);
extern char g_text_buf[], *g_scribe_not_understood, *g_spell_scribed, *g_spell_already_known;
extern unsigned char g_mage_max_spells_by_int[], g_desc_msg_active, g_held_item_flag;
extern unsigned g_desc_msg_until;
extern short g_held_item;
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
    max = g_mage_max_spells_by_int[M000718e0_iO[c].ability[3][1]];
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
/* ---- from build/var/mod/parts/p217a0.c */
extern void party_set_slot_identified(int i, int bit, int val); /* module prototype */
extern int party_wears_ring(int i, int v); /* module prototype */
extern void inventory_draw_item_icon(int a, int b, int c, int i); /* module prototype */
extern void inventory_describe_item(int item, int ident); /* module prototype */
extern void inventory_draw_ac_badge(int a); /* module prototype */
extern void inventory_draw_paper_doll(int m); /* module prototype */
extern int container_put_item(int c, int s, int n, int f); /* module prototype */
extern int member_scribe_scroll(int c, int n); /* module prototype */


extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;

/* inventory_swap_hand_slot: exchange the item in hand with character i's inventory slot s */
#include "world.h"
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)

extern struct cursor_state g_cursor;
extern int g_panel_y;
extern void gfx_set_draw_page(unsigned char), cursor_set_held_item(short, unsigned char), quest_flag_set(int);
extern void pf_video_fill_rect(int, int, int, int, int);
extern void spellbook_fit_mage_slots(int, int);
extern int spell_caster_slot(int, int);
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
        if (h != -1 && it != -1 && ITEMS[it].cls == 1 && mode && container_put_item(i, s, h, hf)) {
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
    if (M000718e0_iO[i].inv[14] == 0x67 || M000718e0_iO[i].inv[15] == 0x67) M000718e0_iO[i].effects |= 0x400000;
    else M000718e0_iO[i].effects &= ~0x400000;
}

#undef M000718e0_iO
/* ---- from build/var/mod/parts/p21ad8.c */
extern void inventory_describe_item(int item, int ident); /* module prototype */
extern void inventory_redraw_member(int i); /* module prototype */
/* (inventory_show_item_cursor, inventory_show_item_cursor_rect: defined in this module) */
/* round 62 second blind rewrite; the copies of inventory_show_item_cursor / inventory_show_item_cursor_rect are the module definitions, expanded in line here */
/* LAYOUT-ONLY copies of the module's expanded callees (src/CODE2/f200c8.c, f20108.c) */
extern void gfx_page_show_with_item(int, short, unsigned char), gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int);
extern int g_pending_story_event, g_draw_page;


#include "records.h"
extern void gfx_set_draw_page(unsigned char);
extern int g_member_sheet_mode[], g_panel_y;
extern struct cursor_state g_cursor;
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

/* ---- from build/var/mod/parts/p21c20.c */
extern int item_container_weight(int t); /* module prototype */
extern void inventory_describe_item(int item, int ident); /* module prototype */
extern void inventory_draw_paper_doll(int m); /* module prototype */


/* inventory_click_container: click at (x, y) in character i's open container window: exchange the item in hand with the slot */
#include "world.h"
#include "records.h"
#define g_container_types ((struct container_type *)&g_container_types)

extern struct open_container g_open_container[];
extern struct cursor_state g_cursor;
extern int g_member_sheet_mode[];
extern void gfx_set_draw_page(unsigned char);

/* layout-only copy of src/CODE2/f21c20.c: the original's jump table of inventory_click_container follows it directly */
int inventory_mode_is_click(int mode) { return (mode & 2) == 0; }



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
            case 3: if (ITEMS[h].cls != 0xd) return 1; break;
            case 4: if (ITEMS[h].cls != 0xe) return 1; break;
            case 5: if (ITEMS[h].cls != 0xc) return 1; break;
            case 6: if (ITEMS[h].cls != 0xf) return 1; break;
            }
        }
        if (g_container_types[t].kind >= 2 || h == -1 || ITEMS[h].grip < 2) {
            if (h == -1 || ITEMS[h].cls != 1 || g_container_types[ITEMS[h].sub].kind != g_container_types[t].kind) {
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
                                if (ITEMS[o].cls == 1) w -= item_container_weight(ITEMS[o].sub);
                                w -= ITEMS[o].weight;
                            }
                            if (h != -1) {
                                if (ITEMS[h].cls == 1) w += item_container_weight(ITEMS[h].sub);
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
/* ---- from build/var/mod/parts/p21fb0.c */
extern void inventory_swap_hand_slot(int i, int s, int mode); /* module prototype */
/* inventory_click_pack_grid @ 00021fb0: click on the spell grid of member a at (b, c): select the cell (early return 0, the index accumulated as idx = row * 4; idx += col) */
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

/* ---- from build/var/mod/parts/p2202c.c */
/* member_add_strength @ 0002202c: add n levels/charges, capped at 20 */
#include "chars.h"
  
#define CH68(i)  (g_party[i].inv[20])
#define CH33(i)  (*((unsigned char *)&g_member0_abilities + (i) * 0x248))
#define CH1B6(i) (g_party[i].item_strength_saved[0])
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
/* ---- from build/var/mod/parts/p22098.c */
/* member_base_strength @ 00022098 */
  
int member_base_strength(int i)
{
    if (g_party[i].inv[20] == 0x54)
        return g_party[i].item_strength_saved[0];
    return *((unsigned char *)&g_member0_abilities + i * 0x248);
}

/* ---- from build/var/mod/parts/p220bc.c */
/* party_slot14_item_effects @ 000220bc: class change bookkeeping */
#include "chars.h"
 
#define CH33(i)  (*((unsigned char *)&g_member0_abilities + (i) * 0x248))
#define CH35(i)  (g_party[i].ability[1][1])
#define CH1B6(i) (g_party[i].item_strength_saved[0])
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
/* ---- from build/var/mod/parts/p22128.c */
int item_is_thief_armour(int k)
{
    if (item_is_elven_chain(k) || k == 0xc || k == 0xec || k == 0xee) return 1;
    return 0;
}

/* ---- from build/var/mod/parts/p22180.c */
extern int item_is_key(int k); /* module prototype */
extern void inventory_open_container_anim(int k, int a, int b, int c); /* module prototype */
extern void inventory_close_container_anim(int i); /* module prototype */
extern void inventory_swap_hand_slot(int i, int s, int mode); /* module prototype */
extern void party_slot14_item_effects(int i, int old, int new); /* module prototype */
extern int item_is_thief_armour(int k); /* module prototype */
/* inventory_click_doll @ 00022180: drop the item in hand on character c's paper doll at (x, y), or pick the item under (x, y) when the hand is empty; 1 when a slot was used */
/* In module 0x1eee0 (-ox -oe -ot, 2026-11-10): matches only under -oa (490 lines without, from the first item-table
   access on). Not attempted this round. */
#include "world.h"
#define M000718f5_h2 ((signed char *)&g_member0_class0)
#define M00071920_bM ((short *)&g_member0_inv)
#pragma pack(1)
struct I { char pad[0x2f]; unsigned char type, weight; signed char kind; char p2[3]; unsigned char flags; char rest[0xb]; };
#pragma pack()
struct HS { int slot, mask, x0, y0, x1, y1; };
extern struct HS *g_doll_hotspots; extern int g_member_sheet_mode[]; extern short g_held_item;
 
#define g_member0_class1 (*(signed char (*)[])((char *)&g_party + 22)) /* STANDIN: view, g_party + 0x16 */
 
extern int member_has_class(int, int);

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
            if (M000718f5_h2[c * 0x248] == 4 && g_member0_class1[c * 0x248] == -1) s = -1;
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
                && *(short *)((char *)M00071920_bM + (g_doll_hotspots[k].slot * 2 + c * 0x248)) != -1) {
                s = g_doll_hotspots[k].slot;
                break;
            }
        }
    }
    if (s == -1) return 0;
    v = *(short *)((char *)M00071920_bM + (s * 2 + c * 0x248));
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
/* ---- from build/var/mod/parts/p22470.c */
extern void inventory_redraw_member(int i); /* module prototype */
/* Round 69 lane BQ: converted to the module set -3s -ox -oe -oa -ot -w0 (two copies out and back below). Before: MATCH (round 65 lane AW) party_swap_members, module 0x1eee0 plain -3s -ox -oe -ot -w0, 691/691 (realcc). From the b1 draft (c/e byte tie): t = a * 0x50 copied through t2 (+1 in-block node, t web savings 94 -> 88), the first a * 0x50 argument as (a + a * 4) << 4 (same lea/add/shl, other multiply temps), and the declaration order pb, tmp, b, k, c, pa, u, e, t (t2 last; searched with the r64ak model). */
#include "world.h"
#define g_open_container ((unsigned char (*)[4])g_open_container)
#define M000718e0_iO ((unsigned char *)&g_party)
void *memmove(void *, const void *, unsigned);
struct OB { unsigned short lo : 11, owner : 3, hi : 2; char rest[0x14]; };
extern void gfx_page_copy_region(int, int, int, int, int), mem_free(void *), ui_click_flush(void); extern void gfx_set_draw_page(unsigned char);
extern int mouse_poll_buttons(void);
extern void *mem_alloc(int);
extern int g_draw_page; extern unsigned char g_spellpanel_open, g_spellpanel_open_1;
extern int g_panel_selected, g_panel_y, g_member_sheet_mode[], g_missile_count;
extern short g_mouse_col;
extern unsigned char g_missiles[];
#define g_missile0_state ((struct OB *)((char *)&g_missiles + 20)) /* STANDIN: view, g_missiles + 0x14 */
extern unsigned char g_floor_items[];
#define g_floor_item0_state ((struct OB *)((char *)&g_floor_items + 20)) /* STANDIN: view, g_floor_items + 0x14 */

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
        tmp = mem_alloc(0x248);
        pa = M000718e0_iO + a * 0x248;
        memmove(tmp, pa, 0x248);
        pb = M000718e0_iO + b * 0x248;
        memmove(pa, pb, 0x248);
        memmove(pb, tmp, 0x248);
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
/* ---- from build/var/mod/parts/p22724.c */
extern void inventory_describe_item(int item, int ident); /* module prototype */
extern int party_carried_weight(int i); /* module prototype */
extern int party_max_carry(int i); /* module prototype */
extern int party_encumbrance_level(int i); /* module prototype */
extern void inventory_draw_portrait_box(int i); /* module prototype */
extern void inventory_redraw_member(int i); /* module prototype */
/* (inventory_show_item_cursor_rect: defined in this module) */
/* round 62 second blind rewrite; the inventory_show_item_cursor_rect copy is the module definition (src/CODE2/f20108.c), expanded in line here as in f22c20.c */
/* inventory_show_effects: show party member i's condition list (copy of the module's inventory_show_item_cursor_rect ahead, expanded in line) */
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int);
extern void gfx_draw_res(int, int, int, int, int), res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int), ui_click_flush(void);
extern int mouse_poll_buttons(void);
extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
extern struct cursor_state g_cursor;
extern char g_text_buf[]; extern int g_res_base_hud;
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
 extern struct cursor_state g_cursor;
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
/* ---- from build/var/mod/parts/p22988.c */
extern void inventory_describe_item(int item, int ident); /* module prototype */
extern int party_carried_weight(int i); /* module prototype */
extern int party_max_carry(int i); /* module prototype */
extern int party_encumbrance_level(int i); /* module prototype */
extern void inventory_draw_portrait_box(int i); /* module prototype */
extern void inventory_redraw_member(int i); /* module prototype */
/* (inventory_show_item_cursor_rect: defined in this module) */
/* round 61 blind rewrite. The copy of inventory_show_item_cursor_rect ahead of the function is the module's own definition (src/CODE2/f20108.c): the original expands it in line here, which needs both in one compile; it goes away when module 0x1eee0 becomes one module file. */
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int);
extern void gfx_draw_res(int, int, int, int, int), res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int), ui_click_flush(void);
extern int mouse_poll_buttons(void);
extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
#include "records.h"
extern struct cursor_state g_cursor; /* struct cursor_state from records.h as in the module's other files */
extern char g_text_buf[];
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

/* ---- from build/var/mod/parts/p22c20.c */
extern void inventory_describe_item(int item, int ident); /* module prototype */
extern int party_carried_weight(int i); /* module prototype */
extern int party_max_carry(int i); /* module prototype */
extern int party_encumbrance_level(int i); /* module prototype */
extern void inventory_draw_portrait_box(int i); /* module prototype */
extern void inventory_redraw_member(int i); /* module prototype */
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int);
extern void gfx_draw_res(int, int, int, int, int), res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int), ui_click_flush(void);
extern int mouse_poll_buttons(void);
extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
extern struct cursor_state g_cursor;
extern char g_text_buf[]; extern int g_res_base_hud;
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
 extern struct cursor_state g_cursor;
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
/* ---- from build/var/mod/parts/p22e70.c */
extern int party_race_is_medium(int i); /* module prototype */
extern void inventory_toggle_sheet(int i, int mode); /* module prototype */
extern int inventory_click_container(int i, int x, int y, int mode); /* module prototype */
extern int inventory_click_pack_grid(int a, int b, int c, int d); /* module prototype */
extern int inventory_click_doll(int c, int x, int y, int mask); /* module prototype */
extern void party_swap_members(int a); /* module prototype */
extern void inventory_show_effects(int i); /* module prototype */
extern void inventory_show_load(int i); /* module prototype */
extern void inventory_show_ailments(int i); /* module prototype */
#define g_open_container ((signed char *)g_open_container)
#define M000718e0_iO ((char *)&g_party)
/* inventory_panel_click @ 00022e70: click (x, y) on the party side panel: find the member and the region, run its handler; mode bit 2: free the panel and redraw afterwards */
/* In module 0x1eee0, 2026-11-10: matches alone, not in context: the module defines party_race_is_medium (16 nodes) and
   -oe expands it here; the original calls it (also from inventory_draw_paper_doll). Every spelling of party_race_is_medium that matches
   alone has at most 20 nodes (casts 18, CHAR_REC 19, CHAR_REC + (int) 20; tools/nodecount.py); a switch gives
   other code. Open: the original's party_race_is_medium had more nodes, or lies in another module. Blocked (6 tries). */

extern void mem_free(void *), view_redraw_screen(void), mouse_poll_move_input(void);
extern int g_panel_y; extern char g_doll_hotspots_small[], g_doll_hotspots_medium[];
/* struct HS: defined above */ extern struct HS *g_doll_hotspots; /* the hot-spot table pointer typed as in inventory_click_doll (was char *): one declaration for the module */  extern void *g_desc_bar_save;
static int P(int mode)
{
    return (mode & 2) == 0;
}
void inventory_panel_click(int x, int y, int mode)
{
    int i;
    i = y / 0x50;
    g_panel_y = i * 0x50;
    y -= g_panel_y;
    if (*(unsigned short *)(M000718e0_iO + i * 0x248 + 0x10) & 0x8000) goto done;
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
/* ---- from build/var/mod/parts/p230a0.c */
extern void inventory_describe_item(int item, int ident); /* module prototype */
/* debug_pick_item @ 000230a0: drag the scroll bar with the mouse until a click; a left click jumps there */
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

/* ---- from build/var/mod/parts/p23118.c */
extern void inventory_describe_item(int item, int ident); /* module prototype */
extern void inventory_enter(void); /* module prototype */
/* inventory_loop @ 00023118: main loop of the inventory/paperdoll screen (tail-calls clock_state_pop) */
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

/* ---- module data _DATA 00056d98-00057f74 (docs/data/dataown.CODE2.csv: certain (ref; some shared)), generated by tools/data2c.py */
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
/* ---- end of module data _DATA */
