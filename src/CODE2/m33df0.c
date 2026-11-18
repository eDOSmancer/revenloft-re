#include "farproc.h"
/* Module: story_end_game, party_member_can_act, item_is_weapon, member_has_class, item_is_dagger, item_is_hand_spell, item_is_throwable,
   item_allowed_thief, item_allowed_mage, member_can_use_item, member_hand_can_attack, member_hand_usable, hud_clear_hand, hud_set_hand_cooldown,
   ui_magnifier_save_rect, ui_magnifier_run, item_read_with_glass, item_read_document, item_shoot_bow, item_fire_sling, story_use_rod_of_rebirth,
   story_use_tome_of_evil, story_use_special_scroll, story_use_golden_dust, spell_cast_from_scroll, story_dig_with_pick, member_rearm_hand, item_potion_heal,
   item_use_hand */
/* names inside g_container_types (tools/dataview.py): views of the object its module defines */
#define g_container_type0_kind (((struct container_type *)&g_container_types)->kind)
#define g_container_type0_slots_p (((struct container_type *)&g_container_types)->slots)
/* ---- from build/var/mod/parts/p33df0.c */
/* Module: story_end_game, party_member_can_act, item_is_weapon, member_has_class, item_is_dagger, item_is_hand_spell, item_is_throwable,
   item_allowed_thief */
#include "world.h"
/* ---- from build/var/mod/parts/p33df0.c */
#include "chars.h"
#define g_member0_flags (&g_party[0].status)
#define g_member1_flags (&g_party[1].status)
extern unsigned char g_world_active; 
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);
/* story_end_game @ 00033df0: leave the current view: redraw, stop the sound, play effect 10 and switch to screen 0xc */
void story_end_game(void)
{
    g_world_active = 0;
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    cine_play(10);
    game_exit(0xc);
}

extern unsigned char g_world_active; 
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);


extern unsigned char g_world_active; 
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);

/* party_member_can_act @ 00033e1c: 0 when outdoors with n >= 2 and one of the first two members still standing, else 1 */
int party_member_can_act(int n)
{
    if (B00075618_b1.sky_set == 0xff && n >= 2 && (g_member0_flags[0] < 0x4000 || g_member1_flags[0] < 0x4000)) return 0;
    return 1;
}

extern unsigned char g_world_active; 
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);


/* ---- from build/var/mod/parts/p33e58.c */
/* item_is_weapon @ 00033e58 */
/* 2026-11-10: 0x33df0..0x373e7 is one module (record order, docs/MODULES.md "Boundary review"), and its flag set is
   plain -ox -oe -ot. There this function fails only by the item-table tie of recipe 42: the original forms k*0x41 in
   eax and loads the item-table pointer into edx ([edx+eax+0x2f]), ours k*0x41 in edx and the pointer in eax. Q1 no clobber, Q2 no
   live-range difference, Q3 an equal-savings pair whose order the conflict list decides (recipe 28), Q4 no. Tried in the
   merged module: (p + k*0x41)[0x2f], *(p + k*0x41 + 0x2f), p[0x2f + k*0x41], k * 65 + 47, (p + 0x2f)[k*0x41], a local
   pointer copy, a local offset (7; none changes it). It matches under -oa (m33df0 was promoted on that basis).
   Round 27: matches under plain -ox too with the kind read written in each compare (no variable t: the CSE'd load is
   a temp, not t's cross-block node, which orders the k*0x41 / pointer tie; instrument, then 10.0a in the module). */
int item_is_weapon(unsigned k)
{
    if (k >= 0x7e && k <= 0x86) return 1;
    if (((unsigned char *)g_item_types)[k * 0x41 + 0x2f] == 9 || ((unsigned char *)g_item_types)[k * 0x41 + 0x2f] == 10 || ((unsigned char *)g_item_types)[k * 0x41 + 0x2f] == 11) return 1;
    if (k == 0x30) return 1;
    return 0;
}

extern unsigned char g_world_active; 
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);


/* ---- from build/var/mod/parts/p33eac.c */
/* member_has_class @ 00033eac */


int member_has_class(int i, int v)
{
    if (g_party[i].cls[0] == v || g_party[i].cls[1] == v || g_party[i].cls[2] == v) return 1;
    return 0;
}

extern unsigned char g_world_active; 
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);


/* ---- from build/var/mod/parts/p33ee4.c */
/* item_is_dagger @ 00033ee4: true for the six special item numbers */
int item_is_dagger(int v)
{
    if (v == 0x2b) return 1;
    if (v == 0x59) return 1;
    if (v == 0x68) return 1;
    if (v == 0x9f) return 1;
    if (v == 0x102) return 1;
    if (v == 0x103) return 1;
    return 0;
}

extern unsigned char g_world_active; 
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);


/* ---- from build/var/mod/parts/p33f34.c */
/* item_is_hand_spell */
int item_is_hand_spell(unsigned x) { if (x >= 0x7e && x <= 0x86) return 1; return 0; }

extern unsigned char g_world_active; 
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);


/* ---- from build/var/mod/parts/p33f50.c */
/* item_is_throwable @ 00033f50: is item k a thrown / missile item */

int item_is_throwable(int k)
{
    int c;
    if (k == 0x2e) return 1;
    if (k == 0x2f) return 1;
    if (k == 0x41) return 1;
    if (k == 0x57) return 1;
    if (k == 0x59) return 1;
    if (k == 0x5a) return 1;
    c = (unsigned char)((char *)g_item_types)[k * 0x41 + 0x2f];
    if (c == 0xf) return 1;
    if (c == 0xd) return 1;
    return 0;
}

extern unsigned char g_world_active; 
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);


/* ---- from build/var/mod/parts/p33fc4.c */
extern int item_is_dagger(int v); /* module prototype */
extern int item_is_throwable(int k); /* module prototype */
/* item_allowed_thief @ 00033fc4: is item k a weapon that cannot be thrown */

int item_allowed_thief(int k)
{
    int r;
    if ((unsigned)k >= 0x7e && (unsigned)k <= 0x86) return 1;
    r = item_is_throwable(k);
    if (r) return 1;
    r = item_is_dagger(k);
    if (r) return 1;
    if (k == 0x30 || k == 0x29 || k == 0xfe || k == 0xff || k == 0x28 || k == 0xfc || k == 0xfd || k == 0x27 || k == 0xfa || k == 0xfb || k == 0x26 || k == 0xf8 || k == 0xf9) return 1;
    return r;
}

/* ---- from build/var/mod/parts/p34060.c */
extern int item_is_dagger(int v); /* module prototype */
/* item_allowed_mage: first function of the module at 0x34060. It calls item_is_dagger (small enough to be expanded if it were visible), which
   is part of the evidence that a module boundary lies at 0x34060 */

int item_allowed_mage(unsigned k)
{
    return (k >= 0x7e && k <= 0x86) || item_is_dagger(k) || k == 0x31 || k == 0x5b || k == 0x26 || k == 0xf8 || k == 0xf9;
}

/* ---- from build/var/mod/parts/p340a8.c */
extern int item_is_weapon(unsigned k); /* module prototype */
extern int member_has_class(int i, int v); /* module prototype */
extern int item_is_throwable(int k); /* module prototype */
extern int item_allowed_thief(int k); /* module prototype */
extern int item_allowed_mage(unsigned k); /* module prototype */
/* the module declaration (seen through a cast view below) */ 
/* member_can_use_item @ 000340a8: (round 20: character record, item table and the solo flag in the list-count block as structs; matches under both flag sets; under -oa two allocation ties remain) may party member p use item it (class, level and solo-character rules); the it == -1 case of the solo rule jumps with goto into the final ok = 0 block */
#include "world.h"
#define M000718e0_iO ((struct CHR *)&g_party)

struct F2 { unsigned short f : 2, rest : 14; };
struct IT { char name[0x2f]; unsigned char cls, wt; signed char sub; unsigned char p0, p1; signed char acb; unsigned short fk : 2, fr : 14; unsigned char ac, d[6], y[3]; };   
struct CHR { char p0[0x10]; unsigned short st; char p12[3]; signed char cls[3]; char p18[8]; short lvl[3]; char p26[0x222]; };

#define CL(p, n) M000718e0_iO[p].cls[n]
#define LV(p, n) M000718e0_iO[p].lvl[n]
int member_can_use_item(int p, int it, int *kind)
{
    int ok = 1, t;
    *kind = item_is_weapon(it);
    if (!*kind) *kind = item_is_throwable(it);
    if (*kind == 1) {
        if (it != -1) {
            if (member_has_class(p, 4)) {
                if (!member_has_class(p, 0) && !member_has_class(p, 5) && !member_has_class(p, 1)) ok = item_allowed_mage(it);
                if (member_has_class(p, 5)) {
                    t = !member_has_class(p, 0) && !member_has_class(p, 1);
                    if (t) {
                    ok = item_allowed_mage(it);
                    ok |= item_allowed_thief(it);
                    }
                }
            } else if (member_has_class(p, 5)) {
                t = !member_has_class(p, 0) && !member_has_class(p, 1) && !member_has_class(p, 3);
                if (t) ok = item_allowed_thief(it);
            }
            if (member_has_class(p, 3) && ((struct IT *)g_item_types)[it].cls == 10) ok = 0;
        }
        if (B00075618_b1.sky_set == 0xff && p >= 2 && (M000718e0_iO[0].st != 0x8000 || M000718e0_iO[1].st != 0x8000)) {
            if (it == -1) goto zero;
            if (((struct IT *)g_item_types)[it].fk != 2 && !item_is_throwable(it)) ok = 0;
        }
        return ok;
    }
    if (it >= 0xa7 && it <= 0xc9) {
        if (CL(p, 0) != 4 && CL(p, 1) != 4 && CL(p, 2) != 4 && (CL(p, 0) != 5 || LV(p, 0) < 10) && (CL(p, 1) != 5 || LV(p, 1) < 10) && (CL(p, 2) != 5 || LV(p, 2) < 10)) ok = 0;
    } else if (it >= 0xca && it <= 0xe4 || it == 0x12d) {
        if (CL(p, 0) != 3 && CL(p, 1) != 3 && CL(p, 2) != 3 && (CL(p, 0) != 5 || LV(p, 0) < 10) && (CL(p, 1) != 5 || LV(p, 1) < 10) && (CL(p, 2) != 5 || LV(p, 2) < 10)) {
        zero:
            ok = 0;
        }
    }
    return ok;
}

#undef M000718e0_iO
#undef CL
#undef LV
/* ---- from build/var/mod/parts/p343e0.c */
extern int item_is_weapon(unsigned k); /* module prototype */
extern int item_is_throwable(int k); /* module prototype */
/* member_hand_can_attack @ 000343e0: may party member i change the item in equipment slot k (the slot offset is
   added first: k * 2 + base + i * 0x248) */
/* member_hand_can_attack @ 000343e0: may party member i change the item in equipment slot k */
#include "chars.h"
#include "world.h"
#define M000718f0_hO (g_party[0].status)
#define M00071b38_c0 (g_party[1].status)

#define g_member0_hand0 (*(short *)((char *)&g_party + 92)) /* STANDIN: view, g_party + 0x5c */
  
int member_hand_can_attack(int i, int k)
{
    int item = *(short *)(k * 2 + (char *)&g_member0_hand0 + i * 0x248);
    int r, ok;
    r = item_is_weapon(item);
    if (!r) r = item_is_throwable(item);
    if (!r) {
        if ((unsigned)item >= 0x7e && (unsigned)item <= 0x86) r = 1;
        else r = 0;
    }
    if (!r && item == -1) {
        r = 1;
        if (B00075618_b1.sky_set == 0xff && i >= 2 && (M000718f0_hO < 0x4000 || M00071b38_c0 < 0x4000)) ok = 0;
        else ok = 1;
        if (!ok) r = 0;
    }
    return r;
}

#undef M000718f0_hO
#undef M00071b38_c0
/* ---- from build/var/mod/parts/p34478.c */
extern int member_can_use_item(int p, int it, int *kind); /* module prototype */
/* (the eight helpers this function expands in line are defined above in this module) */
/* MATCH (lane BF, round 66, unforced, real 10.0a, -3s -ox -oe -ot -w0): lane AY pq1.c plus list levers found by an offline
   ShellSort search over the pass-1 conflict list (build/var/r66bf): five party_member_can_act call sites written out as the
   -oe expansion (if/else into c, code identical) with named loads copied out and back (+4 savings each on the
   in-block load nodes of those expansions), a copy chain on q2 (+1 savings-4 node in B2), one more copy-back on to2,
   and the declaration order res first (model search; fixes the res / table-base slot tie at rough savings 3). */
#include "world.h"
/* ---- from build/var/mod/parts/p33df0.c */
extern unsigned char g_world_active; 
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);
/* story_end_game @ 00033df0: leave the current view: redraw, stop the sound, play effect 10 and switch to screen 0xc */


extern unsigned char g_world_active; 
extern void view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);

/* party_member_can_act @ 00033e1c: 0 when outdoors with n >= 2 and one of the first two members still standing, else 1 */


/* ---- from build/var/mod/parts/p33e58.c */
/* item_is_weapon @ 00033e58 */
/* 2026-11-10: 0x33df0..0x373e7 is one module (record order, docs/MODULES.md "Boundary review"), and its flag set is
   plain -ox -oe -ot. There this function fails only by the item-table tie of recipe 42: the original forms k*0x41 in
   eax and loads the item-table pointer into edx ([edx+eax+0x2f]), ours k*0x41 in edx and the pointer in eax. Q1 no clobber, Q2 no
   live-range difference, Q3 an equal-savings pair whose order the conflict list decides (recipe 28), Q4 no. Tried in the
   merged module: (p + k*0x41)[0x2f], *(p + k*0x41 + 0x2f), p[0x2f + k*0x41], k * 65 + 47, (p + 0x2f)[k*0x41], a local
   pointer copy, a local offset (7; none changes it). It matches under -oa (m33df0 was promoted on that basis).
   Round 27: matches under plain -ox too with the kind read written in each compare (no variable t: the CSE'd load is
   a temp, not t's cross-block node, which orders the k*0x41 / pointer tie; instrument, then 10.0a in the module). */


/* ---- from build/var/mod/parts/p33eac.c */
/* member_has_class @ 00033eac */



/* ---- from build/var/mod/parts/p33ee4.c */
/* item_is_dagger @ 00033ee4: true for the six special item numbers */


/* ---- from build/var/mod/parts/p33f34.c */
/* item_is_hand_spell */


/* ---- from build/var/mod/parts/p33f50.c */
/* item_is_throwable @ 00033f50: is item k a thrown / missile item */



/* ---- from build/var/mod/parts/p33fc4.c */
extern int item_is_dagger(int v); /* module prototype */
extern int item_is_throwable(int k); /* module prototype */
/* item_allowed_thief @ 00033fc4: is item k a weapon that cannot be thrown */




/* ---- lane P draft */
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)



int member_hand_usable(int who, int hand)
{
    int res, b, r, lt, a, l, rt; /* STANDIN: declaration order (searched; res first decides the res / table-base slot tie, the rest the remaining ties) */
    l = M000718e0_iO[who].inv[14];
    r = M000718e0_iO[who].inv[15];
    lt = 0;
    rt = 0;
    a = member_can_use_item(who, l, &lt);
    b = member_can_use_item(who, r, &rt);
    if (l == -1 && l == r) {
        { int c, s, cc; if ((s = B00075618_b1.sky_set, cc = s, s = cc, s) == 0xff && who >= 2 && (g_member0_flags[0] < 0x4000 || g_member1_flags[0] < 0x4000)) c = 0; else c = 1; if (!c) { a = 0; b = 0; } } /* STANDIN: party_member_can_act(who) written out as its expansion; named loads copied out and back raise their conflict savings (B5 tie order) */
    } else if (item_is_hand_spell(l) && item_is_hand_spell(r)) {
        b = a = 1;
        { int c, x, y, cc; if (B00075618_b1.sky_set == 0xff && who >= 2 && ((x = g_member0_flags[0], cc = x, x = cc, x) < 0x4000 || (y = g_member1_flags[0], cc = y, y = cc, y) < 0x4000)) c = 0; else c = 1; if (!c) { a = 0; b = 0; } } /* STANDIN: party_member_can_act(who) written out as its expansion; named loads copied out and back raise their conflict savings (B5 tie order) */
    } else {
        if (M000718e0_iO[who].status & 0x7240) { a = 0; b = 0; }
        if (l == -1) {
            { int c, s, x, y, cc; if ((s = B00075618_b1.sky_set, cc = s, s = cc, s) == 0xff && who >= 2 && ((x = g_member0_flags[0], cc = x, x = cc, x) < 0x4000 || (y = g_member1_flags[0], cc = y, y = cc, y) < 0x4000)) c = 0; else c = 1; if (!c) a = 0; } /* STANDIN: party_member_can_act(who) written out as its expansion; named loads copied out and back raise their conflict savings (B5 tie order) */
        }
        if (r == -1) {
            { int c, s, cc; if ((s = B00075618_b1.sky_set, cc = s, s = cc, s) == 0xff && who >= 2 && (g_member0_flags[0] < 0x4000 || g_member1_flags[0] < 0x4000)) c = 0; else c = 1; if (!c) b = 0; } /* STANDIN: party_member_can_act(who) written out as its expansion; named loads copied out and back raise their conflict savings (B5 tie order) */
        }
        if (item_is_hand_spell(l)) { int c, s, y, cc; if ((s = B00075618_b1.sky_set, cc = s, s = cc, s) == 0xff && who >= 2 && (g_member0_flags[0] < 0x4000 || (y = g_member1_flags[0], cc = y, y = cc, cc = y, y = cc, y) < 0x4000)) c = 0; else c = 1; a = c; } /* STANDIN: party_member_can_act(who) written out as its expansion; named loads copied out and back raise their conflict savings (B5 tie order) */
        if (item_is_hand_spell(r)) b = party_member_can_act(who);
        if (lt && rt) {
            if (ITEMS[l].grip == ITEMS[r].grip) {
                if (ITEMS[l].grip == 2) b = a = 0;
                else if (ITEMS[r].grip == 2) b = a = 0;
                else if (member_has_class(who, 0) || member_has_class(who, 2) || member_has_class(who, 5) || member_has_class(who, 1)) {
                    if (!item_is_dagger(l) || !item_is_dagger(r)) {
                        if (ITEMS[r].weight >= ITEMS[l].weight) b = 0;
                        else if (ITEMS[l].weight >= ITEMS[r].weight) a = 0;
                    }
                } else {
                    { struct item_type *q2, *c2q, *d2q; q2 = ITEMS + r; c2q = q2; d2q = c2q; q2 = d2q; /* STANDIN: named r address, copy out and back lifts it above the l copy; the chain through d2q adds one savings-4 node (B5 tie order) */ if (q2->weight >= ITEMS[l].weight) b = 0;
                    else { struct item_type *p2, *c2p; p2 = ITEMS + l; c2p = p2; p2 = c2p; /* STANDIN: named l address, copy out and back lifts it above the r copy */ if (p2->weight >= ITEMS[r].weight) a = 0; } } /* STANDIN: closes the blocks */
                }
            } else if (ITEMS[l].grip > ITEMS[r].grip) {
                if (ITEMS[l].grip == 2) { a = 0; b = 0; }
                else if (ITEMS[r].grip == 2) { a = 0; b = 0; }
                else if (member_has_class(who, 0) || member_has_class(who, 2) || member_has_class(who, 5) || member_has_class(who, 1)) {
                    if (!item_is_dagger(l) || !item_is_dagger(r)) {
                        { struct item_type *q3, *c3; q3 = ITEMS + r; c3 = q3; q3 = c3; /* STANDIN: named r address lifted by a copy out and back */ if (q3->weight >= ITEMS[l].weight) b = 0; }
                    }
                } else {
                    { struct item_type *q4, *c4; q4 = ITEMS + r; c4 = q4; q4 = c4; c4 = q4; q4 = c4; /* STANDIN: named r address, copy out and back puts it first (it takes EBP) */ if (q4->weight >= ITEMS[l].weight) b = 0;
                    else if (ITEMS[l].weight >= q4->weight) a = 0; } /* STANDIN: closes the block */
                }
            } else {
                if (ITEMS[l].grip == 2) { a = 0; b = 0; }
                else if (ITEMS[r].grip == 2) { a = 0; b = 0; }
                else if (member_has_class(who, 0) || member_has_class(who, 2) || member_has_class(who, 5) || member_has_class(who, 1)) {
                    if (!item_is_dagger(l) || !item_is_dagger(r)) {
                        { struct item_type *q5; q5 = ITEMS + l; /* STANDIN: named l address */ if (q5->weight == ITEMS[r].weight) a = 0; }
                    }
                } else {
                    { struct item_type *p6, *q6, *c6; p6 = ITEMS; q6 = p6 + r; c6 = q6; q6 = c6; p6 += l; /* STANDIN: table base and l address in one local (it takes EBP first) */ if (q6->weight >= p6->weight) b = 0;
                    else if (p6->weight >= q6->weight) a = 0; } /* STANDIN: closes the block */
                }
            }
        } else if (lt) {
            { struct item_type *tb1, *tc1; int to1; to1 = l * 0x41; tb1 = ITEMS; tc1 = tb1; tb1 = tc1; /* STANDIN: table base loaded after the product, copy out and back lifts it above the product */ if (((struct item_type *)((char *)tb1 + to1))->grip == 2) b = 0; }
        } else if (rt) {
            { int to2, c2; to2 = r * 0x41; c2 = to2; to2 = c2; c2 = to2; to2 = c2; /* STANDIN: named item offset, copy out and back lifts it above the table base (second pair: B5 tie order) */ if (((struct item_type *)((char *)ITEMS + to2))->grip == 2) a = 0; }
        }
    }
    if (M000718e0_iO[who].hand_cooldown[0]) a = 0;
    if (M000718e0_iO[who].hand_cooldown[1]) b = 0;
    if (hand == 0) res = a;
    if (hand == 1) res = b;
    return res;
}

#undef M000718e0_iO
/* ---- from build/var/mod/parts/p34a9c.c */
#define M0007193c_aB ((char *)&g_member0_hand0)
/* hud_clear_hand @ 00034a9c: empty inventory slot s of party member who and redraw it on the panel */
extern void party_set_slot_identified(int, int, int), gfx_set_draw_page(unsigned char), hud_draw_hand_button(int, int, int), gfx_page_copy_region(int, int, int, int, int);
extern int g_draw_page; 
void hud_clear_hand(int who, int s)
{
    int o, x;
    o = s * 0x21;
    x = o + 4 + who % 2 * 0x35 + who / 2 * 0xd3;
    *(short *)(M0007193c_aB + who * 0x248 + s * 2) = -1;
    party_set_slot_identified(who, s + 0xe, 0);
    gfx_set_draw_page(g_draw_page);
    hud_draw_hand_button(who, s, -1);
    gfx_page_copy_region(g_draw_page, 0x113, x, 0x7d, 0x35);
}

#undef M0007193c_aB
/* ---- from build/var/mod/parts/p34b48.c */
/* hud_set_hand_cooldown @ 00034b48: show a status icon for party member i and arm its timer */
#include "chars.h"
extern void gfx_set_draw_page(unsigned char), hud_draw_hand_button(int, int, int), gfx_page_copy_region(int, int, int, int, int); extern int clock_game_ticks(void);
#define g_member0_runtime (*(int *)((char *)&g_party + 267)) /* STANDIN: view, g_party + 0x10b */
extern int g_draw_page;
void hud_set_hand_cooldown(int i, int k, int c, int dur)
{
    int idx = k * 33 + 4 + (i % 2) * 53 + (i / 2) * 211;
    gfx_set_draw_page(g_draw_page);
    hud_draw_hand_button(i, k, c);
    gfx_page_copy_region(g_draw_page, 0x114, idx, 0x20, 0x10);
    if (dur) ((int *)((char *)&g_member0_runtime + i * 0x248))[k] = dur + clock_game_ticks();
}

/* ---- from build/var/mod/parts/p34bf4.c */
/* ui_magnifier_save_rect @ 00034bf4: compute and save the screen rectangle behind a portrait popup */
extern void gfx_set_draw_page(unsigned char); extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page;
int ui_magnifier_save_rect(int x, int y, int *px, int *py, int *pw, int *ph)
{
    int x0 = x - 7, y0 = y - 0x1d, w = 0x55, h = 0xa0, t, r;
    if (x0 < 0) { w += x0; x0 = 0; }
    if (y0 < 0) { h += y0; y0 = 0; }
    if (y0 & 3) { t = y0 & 3; y0 &= ~3; h += t; }
    if (h & 7) h = (h + 7) & ~7;
    if (x0 + w > 400) w = 400 - x0;
    if (y0 + h > 0x140) h = 0x140 - y0;
    if (h & 7) { y0 -= h & 7; h = (h + 7) & ~7; }
    gfx_set_draw_page(g_draw_page);
    r = gfx_grab_sprite(x0, y0, w, h, 0xff);
    *px = x0;
    *py = y0;
    *pw = w;
    *ph = h;
    return r;
}

/* ---- from build/var/mod/parts/p34cc8.c */
extern int ui_magnifier_save_rect(int x, int y, int *px, int *py, int *pw, int *ph); /* module prototype */
/* ui_magnifier_run: magnifying glass over the picture on screen: grab the screen in columns, then follow the mouse with a
   lens window (the background behind it saved and restored on each of the two pages) until a button is pressed */
extern void *mem_alloc(int); extern void mem_free(void *);
extern void gfx_set_draw_page(unsigned char), gfx_page_show_back(void), gfx_draw_image(int, int, int, int), res_sprite_free(int);
extern void gfx_get_clip(int *), gfx_set_clip(int, int, int, int), gfx_draw_image_clipped(int, int, int, int);
extern void gfx_draw_res_clip(int, int, int, int, int), gfx_page_show(int), sys_poll_quit(void);
extern void pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page, g_cursor_shapes_enabled, g_res_base_hud;
extern short g_mouse, g_mouse_col, g_mouse_buttons;
extern unsigned char g_palette[];
void ui_magnifier_run(void)
{
    int *col, k;
    int clip[4], save[2], sx[2], used[2], sw[2], sy[2], sh[2];
    int wait, i, my, mx, x, y;
    col = mem_alloc(400 * sizeof(int));
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 400; k++) col[k] = gfx_grab_sprite(k, 0, 1, 0x140, 0xff);
    gfx_page_show_back();
    wait = 2;
    used[1] = 0;
    used[0] = 0;
    g_cursor_shapes_enabled = 0;
    mx = g_mouse;
    my = g_mouse_col;
    while (g_mouse_buttons == 0) {
        y = my & ~3;
        gfx_set_draw_page(g_draw_page);
        x = mx;
        if (wait == 0) {
            gfx_draw_image(0, sx[g_draw_page], sy[g_draw_page], save[g_draw_page]);
            res_sprite_free(save[g_draw_page]);
        } else wait--;
        save[g_draw_page] = ui_magnifier_save_rect(x, y, &sx[g_draw_page], &sy[g_draw_page], &sw[g_draw_page], &sh[g_draw_page]);
        used[g_draw_page] = 1;
        gfx_get_clip(clip);
        gfx_set_clip(x, y, x + 0x27, y + 0x63);
        for (i = 0; i < 0x28; i++) {
            if (x + i < 400) gfx_draw_image_clipped(0, x + i, 0, col[x + i]);
        }
        gfx_set_clip(clip[0], clip[2], clip[1], clip[3]);
        gfx_draw_res_clip(0, x - 7, y - 0x1d, g_res_base_hud + 0x4c, 0);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        if (wait == 1) pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
        while (x == mx && (my & ~3) == y) {
            mx = g_mouse;
            my = g_mouse_col;
            sys_poll_quit();
            if (g_mouse_buttons) break;
        }
        sys_poll_quit();
    }
    g_cursor_shapes_enabled = 1;
    if (used[0]) res_sprite_free(save[0]);
    if (used[1]) res_sprite_free(save[1]);
    for (i = 0; i < 400; i++) res_sprite_free(col[i]);
    mem_free(col);
}

/* ---- from build/var/mod/parts/p34f60.c */
extern void ui_magnifier_run(void); /* module prototype */
/* Round 54: MATCH in module 0x33df0 (-3s -ox -oe -ot): two source errors fixed from the listing - the text box position is (c + sx, d + sy) and the decremented parameter is b (the string id: dec [esp+0x30] runs before the call's add esp, 8, so it addresses b), not d; tx / ty / ww assigned inside the gfx_draw_text_wrapped argument list (the values are pushed from registers and stored to their slots after the push); b-- as a statement before the res_get call (its scheduled place follows); declarations climbed (ww last, sy before sx). Earlier notes: d-- / ww / tx-ty differences were read as scheduling and registers (rounds 22, structural round). */
/* [2026-11-09: declaration order from an automatic sweep, 191 diff lines with -3s -oimert -oe -s -w0] */
/* item_read_with_glass @ 00034f60: show a full-screen picture with a text box (a scroll/letter): fade in, wait, fade out */
#include "snd.h"
extern int snd_music_get_group(void), snd_music_get_song(void); extern void gfx_set_draw_page(unsigned char), pf_video_fill_rect(int, int, int, int, int), gfx_draw_picture(int, int, unsigned char *), res_string_get(void *, int), gfx_draw_text_wrapped(int, int, int, int, int, unsigned char *, int), gfx_page_show(int), gfx_remap_picture(unsigned char *, unsigned char *), text_set_colour(unsigned char *), res_release(int, int), view_redraw_screen(void), ui_click_flush(void); extern void pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char); extern void pal_fade_out(unsigned char *, int, int, unsigned char, unsigned char, unsigned char);
extern unsigned char g_palette[], g_text_buf[], g_status_tint_5[]; extern int g_draw_page;
void item_read_with_glass(int a, int b, int c, int d, int e)
{
    int w8; int v; int tx; unsigned char *img; int sy; int sx; int saved; int wd; int ty; int ww;
    saved = snd_music_get_group();
    v = snd_music_get_song();
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    snd_music_play_fade(e, 1, 0x9c4);
    b--;
    img = (unsigned char *)res_get(a + 0xc, 9);
    wd = *(unsigned short *)(img + 2);
    w8 = img[6] * 8;
    sx = 0x84 - wd * *(unsigned short *)(img + 4) / 2;
    sy = 0xa0 - w8 / 2;
    if (sx < 0) sx = 0;
    if (sy < 0) sy = 0;
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    gfx_set_draw_page(g_draw_page);
    pf_video_fill_rect(0, 0, 0x190, 0x140, 0);
    gfx_draw_picture(sx, sy, img);
    res_string_get(g_text_buf, b + 0x360);
    gfx_draw_text_wrapped(0, tx = c + sx, ty = d + sy, 0x12, ww = w8 - d * 2, g_text_buf, 4);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_remap_picture(g_status_tint_5, img);
    text_set_colour(g_status_tint_5);
    gfx_set_draw_page(g_draw_page);
    pf_video_fill_rect(0, 0, 0x190, 0x140, 0);
    gfx_draw_picture(sx, sy, img);
    gfx_draw_text_wrapped(0, tx, ty, 0x12, ww, g_text_buf, 3);
    text_set_colour(0);
    ui_magnifier_run();
    res_release(a + 0xc, 9);
    snd_music_fade_out(0x9c4);
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    view_redraw_screen();
    ui_click_flush();
    pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
    snd_music_wait_fade();
    if (saved != -1) snd_music_play(saved, v);
}

/* ---- from build/var/mod/parts/p351a0.c */
#define gfx_draw_text_wrapped ((int (*)(int, int, int, int, int, unsigned char *, int))gfx_draw_text_wrapped)
#define res_string_get ((void (*)(unsigned char *, int))res_string_get)
#define res_get ((unsigned char *(*)(int, int))res_get)
/* item_read_document @ 000351a0: show picture p (with caption string s and music m), marks on the map picture (5), wait for a click, then restore the music */
extern int snd_music_get_group(void), snd_music_get_song(void), quest_flag_test(int), mouse_poll_buttons(void), pf_key_peek(void);
extern void snd_music_fade_out(int), snd_music_wait_fade(void), snd_music_play(int, int), gfx_set_draw_page(unsigned char), gfx_draw_picture(int, int, unsigned char *);
extern void gfx_draw_resource_picture(int, int, int, int), gfx_page_show(int), sys_poll_quit(void), gfx_page_show_with_item(int, short, unsigned char), ui_click_flush(void); 
extern int g_draw_page; extern unsigned char g_text_buf[], g_held_item_flag; extern short g_held_item;
void item_read_document(int p, int s, int dx, int dy, int m)
{
    int song, pos, x, y, h, lines; unsigned char *img;
    pos = snd_music_get_group();
    song = snd_music_get_song();
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    snd_music_play(m, 1);
    img = res_get(p + 0xc, 9);
    h = img[6] * 8;
    x = 0x84 - *(unsigned short *)(img + 2) * *(unsigned short *)(img + 4) / 2;
    y = 0xa0 - h / 2;
    s--;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    gfx_set_draw_page(g_draw_page);
    gfx_draw_picture(x, y, res_get(p + 0xc, 9));
    lines = 3;
    if (s == 5 || s == 2) lines = 4;
    if (s != -1) {
        res_string_get(g_text_buf, s + 0x360);
        gfx_draw_text_wrapped(0, x + dx, y + dy, 0x12, h - dy * 2, g_text_buf, lines);
    }
    if (p == 5) {
        if (quest_flag_test(0)) gfx_draw_resource_picture(3, 0x26, 0x1b, 9);
        if (quest_flag_test(1)) gfx_draw_resource_picture(4, 0x5c, 0x1c, 9);
        if (quest_flag_test(2)) gfx_draw_resource_picture(0x81, 0x1b, 0x1d, 9);
        if (quest_flag_test(3)) gfx_draw_resource_picture(0x10d, 0x37, 0x1e, 9);
    }
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    while (mouse_poll_buttons()) sys_poll_quit();
    while (!mouse_poll_buttons() && !pf_key_peek()) sys_poll_quit();
    while (mouse_poll_buttons() || pf_key_peek()) sys_poll_quit();
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
    ui_click_flush();
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    if (pos != -1) snd_music_play(pos, song);
}

#undef gfx_draw_text_wrapped
#undef res_string_get
#undef res_get
/* ---- from build/var/mod/parts/p353f8.c */
/* item_shoot_bow @ 000353f8: take one arrow out of the quiver of party member i */
/* r69bp: module 0x33df0 plain set (-3s -ox -oe -ot -w0): the quiver slot item read once into a named local q
   (cross-block named node instead of the unnamed load temp t6, which tied t46 at 48 and lost EAX). Matches under plain
   alone and in the merged module. */
#include "chars.h"
#include "world.h"
extern void hud_msg_post(char *), snd_sfx_queue(void *, int, int, int), thrown_item_throw(int, int, int, int), container_set_slot_identified(int, int, int); extern unsigned char container_slot_identified(int, int);
extern char *g_msg_no_quiver, *g_msg_no_arrows, *g_snd_base_world;
#pragma pack(1)
/* local G: struct container_type */
#pragma pack()
extern struct container_type g_container_types[];
void item_shoot_bow(int i)
{
    int t, k, q;
    q = *(short *)(CHAR_REC(i) + 0x66);
    if (q == -1) { hud_msg_post(g_msg_no_quiver); return; }
    t = *(signed char *)(q * 0x41 + ((int)g_item_types) + 0x31);
    for (k = 0; k < g_container_types[t].capacity; k++) {
        if (g_container_types[t].slots[k] != -1) {
            snd_sfx_queue(g_snd_base_world + 8, 0xff, 1, 2);
            thrown_item_throw(g_container_types[t].slots[k], container_slot_identified(t, k), 0x80, i);
            g_container_types[t].slots[k] = -1;
            container_set_slot_identified(t, k, 0);
            break;
        }
    }
    if (k == g_container_types[t].capacity) hud_msg_post(g_msg_no_arrows);
}

#pragma pack()
/* ---- from build/var/mod/parts/p354d4.c */
extern void hud_clear_hand(int who, int s); /* module prototype */
/* MATCH (round 47, module 0x33df0 plain): the mixed form. One symbol each for the character record (`g_party[i].inv[14 + slot]`), the draw list (`g_view_draw_list[page][k].ord`, `rec = &g_view_draw_list[page][k]`: hoists page base + table as the original) and the monster record; the item record is read where it is used (`ITEMS[wid].cls` twice, `ITEMS[wid].sub`) with NO local for the record address or the class (recipe 6): the named `mon` / `c` were two entries of the temp list whose length parity decides how TempAllocBefore's ShellSort leaves the three slotted temps (n / v / item); the container stays on the byte offset `t = n * 10` (struct container_type without t: 9 lines, slots again). Measured in round 47 (cast views in the merged module): draw list alone 16, + inv 13 (slots only), + no mon 2 (item-address tie), + no c 0. */
/* Round 46: the all-struct form (docs/data/r46/f354d4.struct.c: hands `g_party[i].inv[14 + slot]`, struct item_type *mon, `g_container_types[n].kind / .n / .slots[k]` without the explicit `t = n * 10`, the draw list `g_view_draw_list[page][k].ord` / `rec->f8 / ->mon / ->id` as struct draw_entry [2][400], `g_monsters[rec->mon].type`) is 496/496 with every instruction equal except frame-slot numbers (9 fdiff lines, worklist 8, all `[esp + N]`: the original has n at [esp+8] where that form has [esp]; item / v / sel permuted likewise); the structural difference of rounds 38 / 45 (table base added in the inner-loop preheader) is gone in it. Not kept as the source because the line count rises (2 -> 8) and no declaration order moves the slots (climb 36 + pair swaps 66); this per-field form stays until the slots are explained. */
/* Round 42: both scan loops index by k (recipes 125 / 127; no offset variable), declaration order re-climbed: the same 3 instruction lines (496/496) as the stepped-offset form. Left: the page base + g_view_draw_list hoisted into edi (rec = g_view_draw_list + page * 0x2260 + k * 0x16 gives it, then the n / v / item slots rotate: climb + 78 pair swaps best 9 lines, not kept). */
/* Round 39 (real 10.0a, module m33df0 plain): `slot * 2 + i * 0x248` in the wid read gives the original imul eax / [eax + edx*2] (85 -> 82 lines, 496/496). The loop part needs rec = k * 0x16 + ((g_draw_page ^ 1) * 0x2260 + g_view_draw_list) (the page base plus g_view_draw_list hoisted into edi, then add eax, edi, as the original), but then the entry temps flip (152 lines; tietrace class C: t77 3362 / t78 3322, no tie; all 5 wid groupings 149-152): not kept. */
/* Round 29 (real 10.0a, module m33df0 plain): in module 85 lines; the round-18 rec form g_view_draw_list + page * 0x2260 + k * 0x16 fixes the entry registers but gives 149 (frame slots n/item/v and a 2-byte size change); tietrace on it: first difference is not a register, no forced tie order of 8 groups helps. Not attempted further. */
/* Round 18: with combat_find_target_on_side's `rec = g_view_draw_list + (g_draw_page ^ 1) * 0x2260 + k * 0x16` only item and n exchange frame slots (orig item@0 v@4 n@8); swapping their declarations, the reversed list, `int v, item, n` / `int n, v, item` first: no change. Not kept (classify shape 9 -> 13). */
/* Structural round 2026-11-10 (module 0x33df0, plain; 17 lines under -oa, 20 plain): the original hoists g_view_draw_list + page * 0x2260 out of the target loop (add edi, base before the loop): rec = g_view_draw_list + (g_draw_page ^ 1) * 0x2260 + k * 0x16 gives that and also the original eax/edx at entry, leaving only frame-slot differences (n, item, v permuted) - but 20 -> 32 byte lines, size -1 -> -2 (the slot encodings), so by the acceptance rule it is not kept; apply it together with the slot order. */
/* NEAR MISS 494/496: declaration order from a sweep, both scan loops step offset before counter, and container_slot_identified takes n (the signed byte at mon + 0x31) as its first argument, not i; left: the spill slots of n and the other spilled locals ([esp+8] in the original) */
/* item_fire_sling @ 000354d4: fire the held sling (slot) of party member i at the monster under the cursor; needs a sling and stones */
#include "world.h"
extern unsigned char party_slot_identified(int, int), container_slot_identified(int, int); extern void thrown_item_throw(int, int, int, int), container_set_slot_identified(int, int, int), hud_msg_post(char *);
#include "records.h"
#define g_container_types (*(unsigned char *)&g_container_types)
#define M000718e0_iO ((struct party_member *)&g_party)
 extern int g_draw_page;   extern unsigned short g_view_draw_count[]; extern struct draw_entry g_view_draw_list[][400]; extern struct monster g_monsters[];
extern char *g_msg_no_stones, *g_msg_need_sling_stone;
void item_fire_sling(int i, int b, int slot)
{
    int item; int j; int v; int sel; int found; int wid; int id; int t; int n; struct draw_entry *rec; int k;
    sel = -1;
    wid = M000718e0_iO[i].inv[14 + slot];
    if (wid != -1) {
        found = 0;
        if (ITEMS[wid].cls == 0xd) {
            found = 1;
            item = wid;
            v = party_slot_identified(i, slot + 0xe);
            sel = 99;
        } else if (ITEMS[wid].cls == 1) {
            n = ITEMS[wid].sub;
            t = n * 10;
            if ((&g_container_type0_kind)[t] == 3) {
                for (k = 0; k < (&g_container_types)[t]; k++) {
                    id = (*(short **)((char *)&g_container_type0_slots_p + t))[k];
                    if (id != -1) {
                        found = 1;
                        item = id;
                        v = container_slot_identified(n, k);
                        sel = k;
                        break;
                    }
                }
            }
        }
        if (found) {
            if (b == 0x31) {
                thrown_item_throw(item, v, 0x80, i);
            } else {
                for (j = g_view_draw_count[g_draw_page ^ 1] - 1; j >= 0; j--) {
                    for (k = 0; k < g_view_draw_count[g_draw_page ^ 1]; k++) {
                        if (g_view_draw_list[g_draw_page ^ 1][k].order == j) break;
                    }
                    rec = &g_view_draw_list[g_draw_page ^ 1][k];
                    if (rec->kind == 0 && g_monsters[rec->index].type < 0x22) {
                        thrown_item_throw(item, v, rec->col, i);
                        break;
                    }
                }
                if (j == -1) sel = -1;
            }
            if (sel == 99) {
                hud_clear_hand(i, slot);
                return;
            }
            if (sel == -1) return;
            *(short *)((char *)*(short **)((char *)&g_container_type0_slots_p + n * 10) + sel * 2) = -1;
            container_set_slot_identified(n, sel, 0);
            return;
        }
        hud_msg_post(g_msg_no_stones);
        return;
    }
    hud_msg_post(g_msg_need_sling_stone);
}

#undef g_container_types
#undef M000718e0_iO
/* ---- from build/var/mod/parts/p356c4.c */
/* story_use_rod_of_rebirth @ 000356c4: remove the 0x9b door whose cell flag is set and update the 0x29/0x2a/0x2c entities */
 
#include "world.h"
void *memmove(void *, const void *, unsigned);
extern void quest_flag_set(int);
#define g_monster_flags (*(int *)((char *)&g_monsters + 11)) /* STANDIN: view, g_monsters + 0xb */
#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view, g_monsters + 0xe */
extern unsigned char g_fixtures[];
#define g_fixture0_type (*(unsigned short *)((char *)&g_fixtures + 14)) /* STANDIN: view, g_fixtures + 0xe */
#define g_fixture0_cell (*(unsigned short *)((char *)&g_fixtures + 12)) /* STANDIN: view, g_fixtures + 0xc */
 extern unsigned short g_level_map; extern unsigned char g_fixtures[]; 
#define DR_KIND(i) (*(unsigned short *)((char *)&g_fixture0_type + (i) * 0x16))
#define DR_CELL(i) (*(unsigned short *)((char *)&g_fixture0_cell + (i) * 0x16))
#define CELLF(c) (*(int *)((char *)&g_level_map + (c) * 2))
#define ENT_ID(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * 0x16))
#define ENT_FL(i) (*(int *)((char *)&g_monster_flags + (i) * 0x16))
void story_use_rod_of_rebirth(void)
{
    int i, j;
    for (i = 0; i < B00075618_b1.n_fixtures; i++) {
        if (DR_KIND(i) == 0x9b && (CELLF(DR_CELL(i)) & 0x40)) {
            memmove(g_fixtures + i * 0x16, g_fixtures + (i + 1) * 0x16, (B00075618_b1.n_fixtures - 1 - i) * 0x16);
            B00075618_b1.n_fixtures--;
            quest_flag_set(0x30);
            for (j = 0; j < B00075618_b1.n_monsters; j++) {
                if (ENT_ID(j) == 0x2c) ENT_FL(j) &= ~2;
                if (ENT_ID(j) == 0x29) ENT_FL(j) |= 2;
                if (ENT_ID(j) == 0x2a) ENT_FL(j) &= ~2;
            }
            return;
        }
    }
}

#undef DR_KIND
#undef DR_CELL
#undef CELLF
#undef ENT_ID
#undef ENT_FL
/* ---- from build/var/mod/parts/p35798.c */
extern void item_read_document(int p, int s, int dx, int dy, int m); /* module prototype */
/* story_use_tome_of_evil @ 00035798: the hidden-switch puzzle: when all switches are set, open the 0x39 doors and lock the others */
 
#include "world.h"
extern int quest_flag_test(int); extern void quest_flag_set(int), dialogue_start_encounter(int);
#define g_monster0_cell (*(unsigned short *)((char *)&g_monsters + 12)) /* STANDIN: view, g_monsters + 0xc */
 extern unsigned short g_level_map; extern int g_pending_story_event;
#define ENT_ID(o) (*(unsigned short *)((char *)&g_monster0_type + (o)))
#define ENT_CELL(o) (*(unsigned short *)((char *)&g_monster0_cell + (o)))
#define ENT_FL(o) (*(int *)((char *)&g_monster_flags + (o)))
#define CELLF(c) (*(int *)((char *)&g_level_map + (c) * 2))
void story_use_tome_of_evil(void)
{
    int k, off, j, o2;
    if (quest_flag_test(0x2c) == 0 && quest_flag_test(0) == 1 && quest_flag_test(1) == 1 && quest_flag_test(2) == 1 && quest_flag_test(2) == 1) {
        for (k = 0, off = 0; k < B00075618_b1.n_monsters; off += 0x16, k++) {
            if (ENT_ID(off) == 0x39 && (CELLF(ENT_CELL(off)) & 0x40)) {
                quest_flag_set(0x2c);
                dialogue_start_encounter(0x17);
                for (j = 0, o2 = 0; j < B00075618_b1.n_monsters; o2 += 0x16, j++) {
                    if (ENT_ID(o2) == 0x29) ENT_FL(o2) |= 2;
                    if (ENT_ID(o2) == 0x2a) ENT_FL(o2) &= ~2;
                    if (ENT_ID(o2) == 0x39) ENT_FL(o2) |= 2;
                    if (ENT_ID(o2) == 0x3a) ENT_FL(o2) &= ~2;
                }
                break;
            }
        }
        if (k == B00075618_b1.n_monsters) g_pending_story_event = 0x19;
    } else {
        k = B00075618_b1.n_monsters;
    }
    if (k == B00075618_b1.n_monsters) item_read_document(5, 4, 0x40, 0x37, 0xf);
}

#undef ENT_ID
#undef ENT_CELL
#undef ENT_FL
#undef CELLF
/* ---- from build/var/mod/parts/p358f8.c */
extern void hud_clear_hand(int who, int s); /* module prototype */
/* Round 53 (module 0x33df0 plain, 2 compiles): body under `if (quest_flag_test(0x27) != 1) { ... }` instead of the early return (3, identical) and j declared in the lever block (3, identical). The replay (remove any node at 1-22 / insert 0..209 at 0-12) stands; the function matches under -oa (module flag question). */
/* r69bp: module 0x33df0 plain set (-3s -ox -oe -ot -w0). Under plain a, b and c tie at savings 238 and c took EBP
   (under -oa the memory node g_pending_story_event flipped the sort); one copy out and back on the parameter c lowers its pass-1
   savings to 236, so b sorts first and keeps EBP as in the original. */
#include "world.h"
extern int quest_flag_test(int); extern void quest_flag_set(int), dialogue_start_encounter(int);
 extern unsigned short g_level_map; extern int g_pending_story_event;
#define ENT_ID(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * 0x16))
#define ENT_CELL(i) (*(unsigned short *)((char *)&g_monster0_cell + (i) * 0x16))
#define ENT_FL(i) (*(int *)((char *)&g_monster_flags + (i) * 0x16))
#define CELLF(c) (*(int *)((char *)&g_level_map + (c) * 2))
void story_use_special_scroll(int a, int b, int c)
{
    int k, j, found;
    if (quest_flag_test(0x27) == 1) return;
    { int t; t = c; c = t; }   /* STANDIN: copy out and back on parameter c: its pass-1 savings 238 -> 236, so b wins the a/b/c tie for EBP */
    found = 0;
    for (k = 0; k < B00075618_b1.n_monsters; k++) {
        if (ENT_ID(k) == 0x37 && (CELLF(ENT_CELL(k)) & 0x40) && quest_flag_test(0x43) == 1) {
            quest_flag_set(a);
            hud_clear_hand(b, c);
            found = 1;
            if (quest_flag_test(0x32) == 1 && quest_flag_test(0x33) == 1 && quest_flag_test(0x34) == 1) {
                quest_flag_set(0x27);
                dialogue_start_encounter(0x15);
                for (j = 0; j < B00075618_b1.n_monsters; j++) {
                    if (ENT_ID(j) == 0x37) ENT_FL(j) |= 2;
                }
                break;
            }
        }
    }
    if (k == B00075618_b1.n_monsters && found == 0) g_pending_story_event = 0x15;
}

#undef ENT_ID
#undef ENT_CELL
#undef ENT_FL
#undef CELLF
/* ---- from build/var/mod/parts/p35a10.c */
extern void hud_clear_hand(int who, int s); /* module prototype */
/* story_use_golden_dust @ 00035a10: open the two secret doors of the map when their switches are set */
 
#include "world.h"
extern int quest_flag_test(int); extern void dialogue_start_encounter(int), quest_flag_set(int);
 extern unsigned short g_level_map;
#define ENT_ID(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * 0x16))
#define ENT_CELL(i) (*(unsigned short *)((char *)&g_monster0_cell + (i) * 0x16))
#define CELLF(c) (*(int *)((char *)&g_level_map + (c) * 2))
void story_use_golden_dust(int a, int b)
{
    int k;
    for (k = 0; k < B00075618_b1.n_monsters; k++) {
        if (ENT_ID(k) == 0x3b && quest_flag_test(0x35) == 0) {
            if (CELLF(ENT_CELL(k)) & 0x40) {
                dialogue_start_encounter(0x19);
                quest_flag_set(0x35);
                hud_clear_hand(a, b);
            }
        } else if (ENT_ID(k) == 0x3c && quest_flag_test(0x36) == 0) {
            if (CELLF(ENT_CELL(k)) & 0x40) {
                dialogue_start_encounter(0x1a);
                quest_flag_set(0x36);
                hud_clear_hand(a, b);
            }
        }
    }
}

#undef ENT_ID
#undef ENT_CELL
#undef CELLF
/* ---- from build/var/mod/parts/p35acc.c */
#define CHR T17_CHR
/* MATCH (round 36): one store g_portrait_dirty[who] = 1 at the end for every path; the code generator copies the store + epilogue into the r == 0 and r == -2 paths (tail duplication after allocation), so the allocator sees who with two references fewer (savings 18 -> 14 = the &mem[slot] address temp) and the address temp takes EBX first as in the original. The three stores written out had given who 18 (savings arithmetic, recipe 104). */
/* Round 29 (real 10.0a, module m33df0 plain, 7 compiles): 15 lines; who (savings 18) takes EBX and the &mem[slot] address temp ESI; the original the reverse (who ESI, address EBX), so the address temp must outrank who. A short *p for the slot (3 placements): 128-131 lines; 0xffff store, unsigned who / slot: no change. */
/* NEAR MISS (round 22): under -oa in module 215 lines (no). Not changed. */
/* NEAR MISS 30 lines, size equal: only who and the slot offset swap esi/ebx (the original keeps who in esi, slot*2 + who*0x248 in ebx). Character record struct, hoisted name pointer, declaration orders (720 with a slot copy), parameter copies tried Module round 2026-11-10 (0x33df0, plain, 15 lines in context): Q1 no clobber, Q2 equal, Q3 tie between who (esi in the original) and the slot address temporary who*0x248 + slot*2 (ebx), recipe 28; Q4 no. Tried: a short *m to the slot (102 lines), short saved (96). */
/* spell_cast_from_scroll @ 00035acc: cast spell sp memorised by member who in slot: clear the slot, resolve the spell and report "<name> CASTS <spell>", "THE INCANTATION FAILS" or (aborted) "THE SPELL IS ABORTED" with the slot restored; marks the member as having acted */
#include <string.h>
#include <stdio.h>
#define g_text_buf ((char *)g_text_buf)
#define M000718e0_iO ((struct CHR *)&g_party)
#define res_string_get ((void (*)(char *, char *))res_string_get)
struct CHR { char name[0x5c]; short mem[0xf6]; };
 extern char *g_spell_msg_casts, *g_spell_msg_fails, *g_spell_msg_aborted; extern unsigned char g_portrait_dirty[];
extern unsigned char party_slot_identified(int, int); extern void party_set_slot_identified(int, int, int), hud_msg_post(char *); extern int spell_cast(char *, int);
void spell_cast_from_scroll(char *sp, int who, int slot)
{
    int t; char *cn; char *nm; int saved; int r;
    saved = M000718e0_iO[who].mem[slot];
    t = party_slot_identified(who, slot + 0xe);
    M000718e0_iO[who].mem[slot] = -1;
    party_set_slot_identified(who, slot + 0xe, 0);
    r = spell_cast(sp, who);
    nm = sp + 0x42;
    cn = M000718e0_iO[who].name;
    if (r == 1) {
        sprintf(g_text_buf, g_spell_msg_casts, cn);
        res_string_get(g_text_buf + strlen(g_text_buf), nm);
        hud_msg_post(g_text_buf);
    } else if (r == 0) {
        hud_msg_post(g_spell_msg_fails);
    } else if (r == -2) {
        sprintf(g_text_buf, g_spell_msg_casts, cn);
        res_string_get(g_text_buf + strlen(g_text_buf), nm);
        hud_msg_post(g_text_buf);
    } else {
        hud_msg_post(g_spell_msg_aborted);
        M000718e0_iO[who].mem[slot] = saved;
        party_set_slot_identified(who, slot + 0xe, t);
    }
    g_portrait_dirty[who] = 1;
}

#undef CHR
#undef g_text_buf
#undef M000718e0_iO
#undef res_string_get
/* ---- from build/var/mod/parts/p35c38.c */
/* story_dig_with_pick @ 00035c38 */
extern int quest_flag_test(int); extern void floor_item_drop(int, int, int, int, int, int, int); extern void quest_flag_set(int);
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */
extern int g_level, g_party_x, g_party_y; 
void story_dig_with_pick(void)
{
    if (quest_flag_test(0x40) == 0 && g_level == 0xb && g_party_col >= 2 && g_party_col <= 4 && g_party_row >= 0x77 && g_party_row <= 0x79) {
        floor_item_drop(0x80, 0x71, 0, g_party_x, g_party_y, 1, 0);
        quest_flag_set(0x40);
        quest_flag_set(0x9d);
    }
}

/* ---- from build/var/mod/parts/p35cac.c */
/* member_rearm_hand @ 00035cac: move an item from the pack into an equipment slot.  Both record fields must be
   addressed through the same base symbol, otherwise the compiler reorders the two stores. */
#include "chars.h"
extern unsigned char party_slot_identified(int, int); extern void party_set_slot_identified(int, int, int);
extern unsigned char g_portrait_dirty[];
#define SLOT(i,k) (*(short *)(CHAR_REC(i) + 0x40 + (k) * 2))
#define EQUIP(i,k) (*(short *)(CHAR_REC(i) + 0x5c + (k) * 2))
void member_rearm_hand(int i, int slot, int item)
{
    int k;
    for (k = 0; k < 12; k++) {
        if (SLOT(i, k) == item) {
            EQUIP(i, slot) = item;
            SLOT(i, k) = -1;
            party_set_slot_identified(i, slot + 0xe, party_slot_identified(i, k));
            party_set_slot_identified(i, k, 0);
            g_portrait_dirty[i] = 1;
            return;
        }
    }
}

#undef SLOT
#undef EQUIP
/* ---- from build/var/mod/parts/p35d24.c */
extern void hud_clear_hand(int who, int s); /* module prototype */
extern void hud_set_hand_cooldown(int i, int k, int c, int dur); /* module prototype */
/* item_potion_heal @ 00035d24: heal party member i by n hit points (n is a short parameter) */
#include "chars.h"
#define g_text_buf ((char *)g_text_buf)
int sprintf(char *, const char *, ...);
extern void hud_msg_post(char *), snd_sfx_queue(void *, int, int, int);
extern char *g_fmt_no_healing_needed, *g_fmt_feels_better, *g_snd_base_world; extern unsigned char g_portrait_dirty[];
#define CW(i, o) (*(short *)(CHAR_REC(i) + (o)))
void item_potion_heal(int i, int b, short n)
{
    if (CW(i, 0x1c) == CW(i, 0x1e)) {
        sprintf(g_text_buf, g_fmt_no_healing_needed, CHAR_REC(i));
        hud_msg_post(g_text_buf);
        return;
    }
    snd_sfx_queue(g_snd_base_world + 2, 0xff, 1, 1);
    sprintf(g_text_buf, g_fmt_feels_better, CHAR_REC(i));
    hud_msg_post(g_text_buf);
    CW(i, 0x1c) += n;
    if (CW(i, 0x1c) > CW(i, 0x1e)) CW(i, 0x1c) = CW(i, 0x1e);
    hud_clear_hand(i, b);
    g_portrait_dirty[i] = 1;
    hud_set_hand_cooldown(i, b, 0, 10);
}

#undef g_text_buf
#undef CW
/* ---- from build/var/mod/parts/p36018.c */
extern int item_is_throwable(int k); /* module prototype */
extern void hud_clear_hand(int who, int s); /* module prototype */
extern void hud_set_hand_cooldown(int i, int k, int c, int dur); /* module prototype */
extern void item_read_with_glass(int a, int b, int c, int d, int e); /* module prototype */
extern void item_read_document(int p, int s, int dx, int dy, int m); /* module prototype */
extern void item_shoot_bow(int i); /* module prototype */
extern void item_fire_sling(int i, int b, int slot); /* module prototype */
extern void story_use_rod_of_rebirth(void); /* module prototype */
extern void story_use_tome_of_evil(void); /* module prototype */
extern void story_use_special_scroll(int a, int b, int c); /* module prototype */
extern void story_use_golden_dust(int a, int b); /* module prototype */
extern void spell_cast_from_scroll(char *sp, int who, int slot); /* module prototype */
extern void story_dig_with_pick(void); /* module prototype */
extern void member_rearm_hand(int i, int slot, int item); /* module prototype */
extern void item_potion_heal(int i, int b, short n); /* module prototype */
/* lane AY round 65: MATCH unforced under -3s -ox -oe -ot -w0 (real 10.0a emulated). Ties turned into strict orderings: lines marked STANDIN exist only for the bytes. */
/* (story_end_game, which the original expands in line, is written out as its five calls in case 0x79, as in r62z) */
/* HISTORY (lane AN, round 65; superseded by lane AY, now MATCH): 5070/5071, 38 masked lines under the real sort; INSTRUCTION STREAM IS RIGHT:
   forcing the pass-1 tie order in build/var/r65an/final/f36018.force gives MATCH 5071/5071 with this exact text.
   Stage A fixes (this file vs r62z v6): item_potion_heal declared with its definition's (int, int, short) and called through an
   int-argument cast (no cwde); case 0x4e direction in its own local d2 (no store to dir's frame slot); case 0x4b reads the
   charge index into s before g_detect_enemies_count++ (inc after the movsx as in the original). No `id -= 0xa7` needed: the
   sub ebp,0xa7 / push eax site is a tie (switch-index temp before the copy temp).
   Tie pairs still needed (13, each necessary; names of this file's dump): ok<t293, ok<t292, ok<t291, ok<t340 (ok = t8),
   t12<t17, t12<t14 (i*0x248 after the call in EAX), t115<t116, t230<t231, t270<t272, t191<t190, t212<t213, t281<t283,
   t341<t337 (item product/base ties). Best single list edit (insert/remove/savings change) leaves 8; declaration orders
   of id,type,ok,dir: none. */
#include <stdio.h>
#include "records.h"
#include "world.h"
#include "dice.h"
#define g_text_buf ((char *)g_text_buf)
#define M000718e0_iO ((struct party_member *)&g_party)
#define g_snd_base_world (*(int *)&g_snd_base_world)
#define snd_sfx_queue ((void (*)(int, int, int, int))snd_sfx_queue)

int rand(void);
extern void clock_state_push(int), clock_state_pop(void), thrown_item_throw(int, int, int, int);
extern void party_attack(int, int, int, int);


extern void quest_flag_set(int), ui_show_picture(int), view_render_frame(void), gfx_present_page(void), snd_sfx_flush_queue(void), cine_play(int), game_exit(int);
extern void missile_launch(int, int, int, int, int), automap_screen(int), party_break_invisibility(int), hud_msg_post(char *), hud_party_say(int, int);
extern void spell_ray_fan(int a0, int a1, int range, int dmg, int mask, int mark, int kind, int snd, int px, int py);
extern int party_has_item(int), spell_pick_direction(int), spell_pick_monster(void), clock_game_ticks(void), member_add_strength(int, int), spell_apply_cure(int, int, int);
extern unsigned char party_slot_identified(int, int);
extern int g_pending_story_event, g_party_x, g_party_y, g_party_facing;
extern unsigned char g_world_active, g_portrait_dirty[];
extern signed char g_item_charges[];
extern short g_detect_enemies_count;
extern char *g_fmt_no_ointment_needed;
extern struct monster g_monsters[];
void item_use_hand(int i, int j, int tgt)
{
    struct item_type *tc3, *tb3; int o5, o2, k279, o3, id, type, dir, o4, k, ok, o, o6, to3, k272; /* STANDIN: declaration order (searched; decides the remaining switch-index and record-product ties) */
    clock_state_push(0);
    { int c; k = i * 0x248; c = k; k = c; } /* STANDIN: named i*0x248, copy out and back lifts it above the two index temps */ if (((struct party_member *)((char *)M000718e0_iO + k))->hand_cooldown[j]) return;
    id = ((struct party_member *)((char *)M000718e0_iO + k))->inv[14 + j]; /* STANDIN: uses the named offset above */
    type = ITEMS[id].cls;
    if (id == -1) type = 10;
    if (item_is_throwable(id)) {
        thrown_item_throw(id, party_slot_identified(i, j + 0xe), 0x80, i);
        hud_clear_hand(i, j);
        member_rearm_hand(i, j, id);
        hud_set_hand_cooldown(i, j, 0, 0x12);
    } else switch (type) {
    case 9: case 10: case 11:
        party_attack(i, j, id, tgt);
        break;
    case 0xe:
        switch (id) {
            case 0x114: story_use_special_scroll(0x32, i, j); break;
            case 0x115: story_use_special_scroll(0x33, i, j); break;
            case 0x128: story_use_special_scroll(0x34, i, j); break;
            case 0xa7: spell_cast_from_scroll(0, i, j); break;
            case 0xa8: spell_cast_from_scroll(0x1, i, j); break;
            case 0xa9: spell_cast_from_scroll(0x2, i, j); break;
            case 0xaa: spell_cast_from_scroll(0x3, i, j); break;
            case 0xab: spell_cast_from_scroll(0x4, i, j); break;
            case 0xac: spell_cast_from_scroll(0x5, i, j); break;
            case 0xad: spell_cast_from_scroll(0x6, i, j); break;
            case 0xae: spell_cast_from_scroll(0xa, i, j); break;
            case 0xaf: spell_cast_from_scroll(0xb, i, j); break;
            case 0xb0: spell_cast_from_scroll(0xc, i, j); break;
            case 0xb1: spell_cast_from_scroll(0xd, i, j); break;
            case 0xb2: spell_cast_from_scroll(0xe, i, j); break;
            case 0xb3: spell_cast_from_scroll(0xf, i, j); break;
            case 0xb4: spell_cast_from_scroll(0x14, i, j); break;
            case 0xb5: spell_cast_from_scroll(0x15, i, j); break;
            case 0xb6: spell_cast_from_scroll(0x16, i, j); break;
            case 0xb7: spell_cast_from_scroll(0x17, i, j); break;
            case 0xb8: spell_cast_from_scroll(0x18, i, j); break;
            case 0xb9: case 0xd3: spell_cast_from_scroll(0x19, i, j); break;
            case 0xba: spell_cast_from_scroll(0x1a, i, j); break;
            case 0xbb: spell_cast_from_scroll(0x1b, i, j); break;
            case 0xbc: spell_cast_from_scroll(0x1c, i, j); break;
            case 0xbd: spell_cast_from_scroll(0x1d, i, j); break;
            case 0xbe: spell_cast_from_scroll(0x1e, i, j); break;
            case 0xbf: spell_cast_from_scroll(0x1f, i, j); break;
            case 0xc0: spell_cast_from_scroll(0x20, i, j); break;
            case 0xc1: spell_cast_from_scroll(0x21, i, j); break;
            case 0xc2: spell_cast_from_scroll(0x28, i, j); break;
            case 0xc3: spell_cast_from_scroll(0x29, i, j); break;
            case 0xc4: spell_cast_from_scroll(0x32, i, j); break;
            case 0xc5: spell_cast_from_scroll(0x33, i, j); break;
            case 0xc6: spell_cast_from_scroll(0x34, i, j); break;
            case 0xc7: spell_cast_from_scroll(0x35, i, j); break;
            case 0xc8: spell_cast_from_scroll(0x36, i, j); break;
            case 0xc9: spell_cast_from_scroll(0x37, i, j); break;
            case 0xca: spell_cast_from_scroll(0x50, i, j); break;
            case 0xcb: spell_cast_from_scroll(0x51, i, j); break;
            case 0xcc: spell_cast_from_scroll(0x52, i, j); break;
            case 0xcd: spell_cast_from_scroll(0x53, i, j); break;
            case 0xce: spell_cast_from_scroll(0x54, i, j); break;
            case 0xcf: spell_cast_from_scroll(0x55, i, j); break;
            case 0xd0: spell_cast_from_scroll(0x56, i, j); break;
            case 0xd1: spell_cast_from_scroll(0x5a, i, j); break;
            case 0xd2: spell_cast_from_scroll(0x5b, i, j); break;
            case 0xd4: spell_cast_from_scroll(0x5d, i, j); break;
            case 0xd5: spell_cast_from_scroll(0x5e, i, j); break;
            case 0xd6: spell_cast_from_scroll(0x5f, i, j); break;
            case 0xd7: spell_cast_from_scroll(0x64, i, j); break;
            case 0xd8: spell_cast_from_scroll(0x65, i, j); break;
            case 0xd9: spell_cast_from_scroll(0x66, i, j); break;
            case 0xda: spell_cast_from_scroll(0x67, i, j); break;
            case 0xdb: spell_cast_from_scroll(0x68, i, j); break;
            case 0xdc: spell_cast_from_scroll(0x6e, i, j); break;
            case 0xdd: spell_cast_from_scroll(0x6f, i, j); break;
            case 0xde: spell_cast_from_scroll(0x70, i, j); break;
            case 0xdf: spell_cast_from_scroll(0x71, i, j); break;
            case 0xe0: spell_cast_from_scroll(0x78, i, j); break;
            case 0xe1: spell_cast_from_scroll(0x79, i, j); break;
            case 0xe2: spell_cast_from_scroll(0x7a, i, j); break;
            case 0xe3: spell_cast_from_scroll(0x82, i, j); break;
            case 0xe4: spell_cast_from_scroll(0x83, i, j); break;
            case 0x12d: spell_cast_from_scroll(0x7b, i, j); break;
        }
        break;
    default:
        switch (id) {
        case 0x7f: case 0x81: case 0x82: case 0x83: case 0x84:
            party_attack(i, j, id, tgt);
            hud_clear_hand(i, j);
            g_portrait_dirty[i] = 1;
            break;
        case 0x4c: case 0x14a: case 0x14b: case 0x14c: case 0x14d:
            if (g_item_charges[ITEMS[id].sub]) {
                dir = spell_pick_direction(1);
                missile_launch(0, dir, i, g_party_y, g_party_x);
                if (!--g_item_charges[ITEMS[id].sub]) hud_clear_hand(i, j);
            }
            hud_set_hand_cooldown(i, j, 0, 0x12);
            break;
        case 0x61: case 0x62: case 0x63: case 0x64:
            g_pending_story_event = 0x1a;
            break;
        case 0x49:
            story_use_rod_of_rebirth();
            break;
        case 0x35:
            story_use_tome_of_evil();
            break;
        case 0x30:
            item_shoot_bow(i);
            o = id << 6; o += id; /* STANDIN: item offset in two statements (product node before the table base) */
            hud_set_hand_cooldown(i, j, 0, ((struct item_type *)((char *)ITEMS + o))->speed * 9); /* STANDIN: uses the named offset above */
            break;
        case 0x31: case 0x5b:
            item_fire_sling(i, id, j ^ 1);
            { struct item_type *tb, *tc; int to; to = id * 0x41; tb = ITEMS; tc = tb; tb = tc; /* STANDIN: table base loaded after the product, in a block local */ hud_set_hand_cooldown(i, j, 0, ((struct item_type *)((char *)tb + to))->speed * 9); }
            break;
        case 0x38:
            item_read_document(2, 1, 0x20, 0x1e, 0xe);
            quest_flag_set(0x53);
            break;
        case 0x126:
            ui_show_picture(0x1f);
            break;
        case 0x78:
            item_read_document(3, 2, 0x34, 0xf, 0xe);
            break;
        case 0x79:
            if (party_has_item(0x74) && party_has_item(0x5c) && party_has_item(0x76) && party_has_item(0x8b) && party_has_item(0x77)) {
                g_world_active = 0;
                view_render_frame();
                gfx_present_page();
                snd_sfx_flush_queue();
                cine_play(0xa);
                game_exit(0xc);
            } else g_pending_story_event = 0x35;
            break;
        case 0x113:
            item_read_document(0xe, 0xf, 0x20, 0x1e, 0xe);
            quest_flag_set(0x4a);
            g_pending_story_event = 0x6b;
            break;
        case 0x8c:
            item_read_document(0xa, 0xa, 0x20, 0x1e, 0xf);
            break;
        case 0x8d:
            item_read_document(0xb, 0xb, 0x20, 0x1e, 0xf);
            break;
        case 0x8e:
            item_read_document(0xc, 0xd, 0x20, 0x1e, 0xf);
            quest_flag_set(0x49);
            break;
        case 0x8f:
            item_read_document(7, 7, 0x10, 0x1e, 0xf);
            break;
        case 0xe5:
            item_read_document(8, 8, 0x66, 0x1e, 0xe);
            break;
        case 0xe6:
            if (M000718e0_iO[i].inv[(j + 0xe) ^ 1] == 0x7a) item_read_with_glass(6, 6, 0x40, 0x1e, 0xf);
            else item_read_document(6, 6, 0x40, 0x1e, 0xe);
            break;
        case 0xe7:
            if (M000718e0_iO[i].inv[(j + 0xe) ^ 1] == 0x7a) item_read_with_glass(4, 3, 0x40, 0x1e, 0xf);
            else item_read_document(4, 3, 0x40, 0x1e, 0xe);
            break;
        case 0x7a:
            if (M000718e0_iO[i].inv[(j + 0xe) ^ 1] == 0xe6) item_read_with_glass(6, 6, 0x40, 0x1e, 0xf);
            { int x, c; x = (j + 0xe) ^ 1; c = x; x = c; /* STANDIN: named slot index, copy out and back lifts it above j + 0xe */ if (M000718e0_iO[i].inv[x] == 0xe7) {
                item_read_with_glass(4, 3, 0x40, 0x1e, 0xf);
                quest_flag_set(0x4f);
            } } /* STANDIN: closes the block of the named slot index */
            break;
        case 0xe8:
            item_read_document(0, 5, 0x20, 0x1e, 0xe);
            break;
        case 0xe9:
            item_read_document(9, 9, 0x20, 0x1e, 0xe);
            break;
        case 0xea:
            item_read_document(8, 0xc, 0x3e, 0x1e, 0xe);
            break;
        case 0xeb:
            item_read_document(0xd, 0xe, 0x34, 0x1e, 0xe);
            break;
        case 0x4b:
            to3 = id * 0x41; tb3 = ITEMS; tc3 = tb3; tb3 = tc3; /* STANDIN: table base loaded after the product, copy out and back */ if (g_item_charges[((struct item_type *)((char *)tb3 + to3))->sub]) {
                M000718e0_iO[i].effects |= 0x2000000;
                { int v, c; v = clock_game_ticks() + 0x708; c = v; v = c; /* STANDIN: copy out and back lifts the sum above i*0x248 */ M000718e0_iO[i].effect_timer[25] = v; }
                o4 = id << 6; o4 += id; /* STANDIN: item offset in two statements (product node before the table base) */
                { int s = ((struct item_type *)((char *)ITEMS + o4))->sub; g_detect_enemies_count++; /* STANDIN: the charge index is read before the counter is bumped */
                if (!--g_item_charges[s]) hud_clear_hand(i, j); }
                automap_screen(0);
            }
            hud_set_hand_cooldown(i, j, 0, 0x12);
            break;
        case 0x4e:
            o5 = id << 6; o5 += id; /* STANDIN: item offset in two statements (product node before the table base) */
            if (g_item_charges[((struct item_type *)((char *)ITEMS + o5))->sub]) { /* STANDIN: uses the named offset above */
                { int d2 = spell_pick_direction(1); /* STANDIN: own local for case 0x4e's direction (no store to dir's slot) */
                missile_launch(6, d2, i, g_party_y, g_party_x); }
                o2 = id << 6; o2 += id; /* STANDIN: item offset in two statements (product node before the table base) */
                if (!--g_item_charges[((struct item_type *)((char *)ITEMS + o2))->sub]) hud_clear_hand(i, j); /* STANDIN: uses the named offset above */
            }
            hud_set_hand_cooldown(i, j, 0, 0x12);
            break;
        case 0x4d: case 0x14e: case 0x14f:
            if (g_item_charges[ITEMS[id].sub]) {
                dir = spell_pick_direction(1);
                missile_launch(3, dir, i, g_party_y, g_party_x);
                if (!--g_item_charges[ITEMS[id].sub]) hud_clear_hand(i, j);
            }
            hud_set_hand_cooldown(i, j, 0, 0x12);
            break;
        case 0x4f:
            o3 = id << 6; o3 += id; /* STANDIN: item offset in two statements (product node before the table base) */
            if (g_item_charges[((struct item_type *)((char *)ITEMS + o3))->sub]) { /* STANDIN: uses the named offset above */
                type = spell_pick_monster();
                if (type != -1) {
                    if (g_monsters[type].type != 8) {
                        g_monsters[type].unk_8 |= 8;
                        g_monsters[type].timer = ((unsigned)(rand() * 5) >> 15) * 180;
                    }
                    o6 = id << 6; o6 += id; /* STANDIN: item offset in two statements (product node before the table base) */
                    if (!--g_item_charges[((struct item_type *)((char *)ITEMS + o6))->sub]) hud_clear_hand(i, j); /* STANDIN: uses the named offset above */
                }
            }
            hud_set_hand_cooldown(i, j, 0, 0x12);
            break;
        case 0x3d:
            snd_sfx_queue(g_snd_base_world + 2, 0xff, 1, 1);
            M000718e0_iO[i].effects |= 0x80000;
            M000718e0_iO[i].effect_timer[19] = FUN_0002c328(1, 4, 0, 4) * 0x2a30 + clock_game_ticks();
            hud_clear_hand(i, j);
            g_portrait_dirty[i] = 1;
            break;
        case 0x3e:
            snd_sfx_queue(g_snd_base_world + 2, 0xff, 1, 1);
            { int v2, c2; v2 = member_add_strength(i, 0x14); c2 = v2; v2 = c2; /* STANDIN: as above */ M000718e0_iO[i].giant_strength_saved = v2; }
            M000718e0_iO[i].effects |= 0x800000;
            k272 = FUN_0002c328(1, 4, 0, 4); k272 *= 0x2a30; /* STANDIN: product in two statements (product node before the call result) */ M000718e0_iO[i].effect_timer[23] = k272 + clock_game_ticks();
            hud_clear_hand(i, j);
            g_portrait_dirty[i] = 1;
            break;
        case 0x40:
            snd_sfx_queue(g_snd_base_world + 2, 0xff, 1, 1);
            M000718e0_iO[i].effects |= 0x1000000;
            k279 = FUN_0002c328(1, 4, 0, 4); k279 *= 0x2a30; /* STANDIN: product in two statements (product node before the call result) */ M000718e0_iO[i].effect_timer[24] = k279 + clock_game_ticks();
            hud_clear_hand(i, j);
            g_portrait_dirty[i] = 1;
            break;
        case 0x3f:
            ((void (*)(int, int, int))item_potion_heal)(i, j, FUN_0002c328(2, 4, 2, 0)); /* STANDIN: called as the int-argument callee the original pushes (no cwde); item_potion_heal keeps its short prototype */
            break;
        case 0x3c:
            ((void (*)(int, int, int))item_potion_heal)(i, j, FUN_0002c328(3, 8, 3, 0)); /* STANDIN: as above */
            break;
        case 0x42:
            ok = 0;
            if (M000718e0_iO[i].hp != M000718e0_iO[i].hp_max || !(M000718e0_iO[i].status & 0xc00)) {
                hud_clear_hand(i, j);
                spell_apply_cure(-1, i, i);
                ok = 1;
                g_portrait_dirty[i] = 1;
            }
            { int c; c = ok; ok = c; } /* STANDIN: copy out and back lifts ok above the party-record temps */
            if (ok) sprintf(g_text_buf, g_fmt_feels_better, M000718e0_iO[i].name);
            else sprintf(g_text_buf, g_fmt_no_ointment_needed, M000718e0_iO[i].name);
            hud_msg_post(g_text_buf);
            break;
        case 0x7e: case 0x80: case 0x85: case 0x86:
            party_attack(i, j, id, tgt);
            g_portrait_dirty[i] = 1;
            break;
        case 0x7c:
            story_use_golden_dust(i, j);
            break;
        case 0x7b:
            snd_sfx_queue(g_snd_base_world + 2, 0xff, 1, 1);
            hud_clear_hand(i, j);
            g_portrait_dirty[i] = 1;
            quest_flag_set(0x3e);
            hud_party_say(i, 0x31e);
            break;
        case 0x65:
            story_dig_with_pick();
            break;
        case 0x73:
            dir = spell_pick_direction(1);
            party_break_invisibility(i);
            spell_ray_fan(dir - g_party_facing, dir - g_party_facing, 0x14, FUN_0002c328(3, 6, 0, 0), 0x2100, 0, 0xb, 0, g_party_x, g_party_y);
            { struct item_type *tb2, *tc2; int to2; to2 = id * 0x41; tb2 = ITEMS; tc2 = tb2; tb2 = tc2; /* STANDIN: table base loaded after the product, in a block local */ hud_set_hand_cooldown(i, j, 0, ((struct item_type *)((char *)tb2 + to2))->speed * 9); }
            break;
        }
    }
    clock_state_pop();
}

#undef g_text_buf
#undef M000718e0_iO
#undef g_snd_base_world
#undef snd_sfx_queue

/* ---- module data _DATA 0005d8c0-0005d8e0 (docs/data/dataown.CODE2.csv: certain), generated by tools/data2c.py */
char *g_msg_no_quiver = "YOU DO NOT HAVE A QUIVER EQUIPPED";
char *g_msg_no_arrows = "YOU DO NOT HAVE ANY ARROWS IN YOUR QUIVER";
char *g_msg_no_stones = "YOU HAVE NO STONES IN YOUR POUCH";
char *g_msg_need_sling_stone = "YOU MUST HOLD A SLING STONE OR SLING POUCH IN THE OTHER HAND.";
char *g_fmt_no_healing_needed = "%s does not need healing.";
char *g_fmt_feels_better = "%s feels better.";
char *g_fmt_no_ointment_needed = "%s does not need keoghtom's ointment";
unsigned char g_pad_5d8dc[4] = { 0, 0, 0, 0 };   /* no name in the sources */
/* ---- end of module data _DATA */
