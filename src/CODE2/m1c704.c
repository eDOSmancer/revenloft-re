#include "farproc.h"
/* Module: party_select_next_hand, party_strength_hit_bonus, combat_member_attack_roll, combat_apply_resistance, combat_monster_attack_roll, party_drop_pack_inline, gfx_wipe_random_rows,
   game_over_sequence, party_check_all_down, combat_damage_member, combat_saving_throw, combat_saving_throw_spell, advance_max_hp, advance_drain_level_hp,
   advance_drain_level, combat_member_untargetable, combat_monster_attack, combat_find_target_on_side, combat_pick_target, advance_thac0, advance_gain_level_hp,
   party_award_xp, level_open_wall_by_monster, mon_type18_has_company, mon_respawn_random_cell, combat_damage_monster, party_break_invisibility, party_attack
   Verified module (2026-11-17; was a module file from tools/modfile.py, round 23). */
/* ---- from src/CODE2/f1c704.c */
#include "chars.h"
#define M000718e0_iO ((struct CHR *)&g_party)
/* party_select_next_hand @ 0001c704: advance the active hand (0..7) to the next one holding a usable weapon. Round 20: natural form
   (character record as a struct, declarations in order) matches under the module's -oa; the earlier -oa-less fit needed
   s declared before h and cast views of the record */
struct CHR { char p0[0x10]; unsigned short st; char p12[0x4a]; short hand[2]; char rest[0x248 - 0x60]; };

extern int member_hand_usable(int, int), item_is_weapon(unsigned), item_is_throwable(int);
extern unsigned char g_active_hand, g_portrait_dirty[];
void party_select_next_hand(void)
{
    int start = g_active_hand, k, h, s, item;
    do {
        g_active_hand = (g_active_hand + 1) & 7;
        k = g_active_hand;
        h = k / 2;
        s = k % 2;
        if (M000718e0_iO[h].st < 0x2000) {
            if (member_hand_usable(h, s)) {
                item = M000718e0_iO[h].hand[s];
                if (item == -1) break;
                if (item_is_weapon(item)) break;
                if (item_is_throwable(item)) break;
            }
        }
    } while (g_active_hand != start);
    g_portrait_dirty[g_active_hand / 2] = 1;
    g_portrait_dirty[start / 2] = 1;
}

#undef M000718e0_iO
/* ---- from src/CODE2/wip/f1c7c4.c */
/* NEAR MISS (round 22): 16 lines under the module set -oa (module 0x1c704), same shape as without -oa. First difference: the original loads t first into edx and lv into eax (lv reuses the i*0x248 base register); ours loads lv first; with t assigned first (18 lines) t takes eax: instrument: the return-value temp t3 (sav 12) hints eax to t (sav 12) ahead of lv (sav 8). Tried under -oa: both declaration orders x both assignment orders (only the assignment order changes code), lv as the return variable, no lv variable (50), no t variable (worse). 9 real compiles. Open: what lowers t below lv (a use of t the original lacks?). */
#include "chars.h"
extern signed char g_str_hit_adj[];
/* Round 35: MATCH in module: lv declared first (it outranks t in the tie of the cross-block nodes) and t loaded first, the second compare written t == 0x12 (recipe 91): `int lv, t; t = CH_TYPE(i); lv = CH_LEVEL(i);`; 96 real compiles over declaration form x second compare x zero test x tail form (all 12 forms with lv declared first and assigned second match except the < 0x33 tail). Round 31 (20 real): the original's `cmp edx,edx` is the second `t == 0x12` compare on the path where t == 0x12 holds (MODULES.md recipe 91); `t == 0x12` lowers t's savings 12 -> 10 but lv stays 8: 6 lines; named/unnamed t and lv, both declaration orders, both compare forms: 6-27. Round 29 (real 10.0a in this module, 60 compiles): party_strength_hit_bonus 6 lines. The original loads CH_TYPE first (into edx) and CH_LEVEL second (eax, sharing the i*0x248 register); with t declared first the load order is right (9 lines) but t (savings 12) sorts before lv (8) and takes EAX: class C, the original needs lv to outrank t. Types of t/lv (5x5 x 2 orders), CH_TYPE written out, != 0 / ! forms, else-if chain, inverted test: none (6-23). */
int party_strength_hit_bonus(int i) { int lv, t; t = CH_TYPE(i); lv = CH_LEVEL(i); if (t != 0x12 || (t == 0x12 && lv == 0)) return g_str_hit_adj[t]; if (lv <= 0x32) return 1; if (lv <= 0x63) return 2; return 3; }

/* ---- from src/CODE2/f1c80c.c */
extern int party_strength_hit_bonus(int i); /* module prototype */
/* MATCH (round 22): alone under the module's -oa set and in module 0x1c704. First difference under -oa was the shape (i loaded after obj, item*0x41 built the other way, the need operands): the `int i = i_p` copy was a stand-in for the flag set; with the parameter used directly under -oa the shape matches and only i/r swapped edi/ebp, a declaration tie: `int bonus, n, need, r, off` (r after need). 7 real compiles. */
/* combat_member_attack_roll @ 0001c80c: to-hit roll of a monster against party member i */
#include "chars.h"
#include "dice.h"
#include "world.h"
extern int party_encumbrance_level(int);
#define g_member0_effects (*(int *)((char *)&g_party + 306)) /* STANDIN: view, g_party + 0x132 */
#define g_member0_thac0 (*(unsigned char *)((char *)&g_party + 266)) /* STANDIN: view, g_party + 0x10a */
   
int combat_member_attack_roll(int i, char *obj, char *tgt, int item, int flag)
{
    int bonus, n, need, r, off;
    if (*(int *)(obj + 8) & 8) return 1;
    bonus = 0;
    n = 0;
    if (item != -1) { off = item * 0x41; bonus = (unsigned char)((char *)g_item_types)[off + 0x37]; }
    if (flag) bonus -= party_strength_hit_bonus(i);
    r = party_encumbrance_level(i);
    if (r == 2) bonus++;
    if (r == 3) bonus += 2;
    if (r == 4) bonus += 4;
    need = g_party[i].thac0 - (signed char)tgt[0x21] + bonus;
    if (*(int *)(obj + 8) & 0x80) need -= 4;
    if (g_party[i].effects & 0x100) n++;
    if (g_party[i].effects & 0x800) n++;
    if (g_party[i].inv[20] == 0x54) n += 3;
    r = FUN_0002c328(1, 20, n, 0);
    if (r >= 20) return 1;
    if (r == 1) return 0;
    return r >= need;
}

/* ---- from src/CODE2/f1c910.c */
/* combat_apply_resistance @ 0001c910: damage adjustment against an object's resistances */
/* In module 0x1c6e0 (-ox -oe -ot, 2026-11-10): matches only under -oa. Without it item * 0x41 is formed as
   item += item << 6 (ebx) and the table pointer loaded into edx; the original adds item into the shifted copy (edx)
   and loads the pointer into ebx (2 lines). Q1 no clobber; Q2 item is dead after the product in both; Q3 the order of
   the shifted copy and the item (under -oa ((unsigned char *)g_item_types) joins the conflict list and flips it, recipe 28); Q4 -.
   Same pattern as item_is_weapon (0x33df0, an -oa module). Tried: item * 0x41 + ((unsigned char *)g_item_types), &((unsigned char *)g_item_types)[item * 0x41],
   declaration climb of kind/m (best 2 bytes). Blocked. */

#include "world.h"
int combat_apply_resistance(int d, char *obj, int item)
{
    int dmg = d;
    unsigned fl = *(unsigned *)(obj + 0x31);
    unsigned kind; unsigned char *m;
    if (item != -1) {
        m = ((unsigned char *)g_item_types) + item * 0x41;
        kind = m[0x2f];
        if (m[0x37]) kind = 0xb;
    } else kind = 9;
    switch (kind) {
    case 9:  if (fl & 0x8000) dmg = 0; break;
    case 10: if (fl & 0x4000) dmg = 0; break;
    case 11:
        if ((fl & 0x20000) && m[0x37] >= -2) dmg = 0;
        if ((fl & 0x40000) && m[0x37] < -2) dmg = 0;
        break;
    }
    if (dmg < 1) dmg = 1;
    return dmg;
}

/* ---- from src/CODE2/f1c9a0.c */
/* combat_monster_attack_roll @ 0001c9a0: to-hit roll of party member i against a monster */
#include "chars.h"
#include "dice.h"
extern int party_armour_class(int); extern void spell_effect_expire(int, unsigned);

int combat_monster_attack_roll(int i, unsigned char *obj, char *tgt)
{
    int r, need, ac, x, fl;
    r = FUN_0002c328(1, 20, 0, 0);
    need = r;
    if (r == 20) return 1;
    if (r == 1) return 0;
    ac = party_armour_class(i);
    fl = g_party[i].effects;
    if (fl & 0x40) { spell_effect_expire(i, 6); return 0; }
    if (fl & 0x20) need = r - 2;
    if (fl & 0x100) need--;
    if (fl & 8) need -= 2;
    x = obj[0x22] - ac;
    if (*(int *)(tgt + 8) & 0x80) x += 4;
    return need >= x;
}

/* ---- from src/CODE2/f1ca38.c */
/* party_drop_pack_inline @ 0001ca38: drop the inventory of party member who at the party position (front of the floor-object list) */
 
#include "world.h"
#define M000718e0_iO ((struct party_member *)&g_party)
void *memmove(void *, const void *, unsigned);
struct FB { unsigned short lo : 3, d3 : 3, mid : 3, rest : 7; };
extern int g_party_x;
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
extern int g_party_y;
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */
#define g_floor_item0_col_frac (*(int *)((char *)&g_floor_items + 4)) /* STANDIN: view, g_floor_items + 0x4 */
extern int g_floor_items;
#define g_floor_item0_type (*(short *)((char *)&g_floor_items + 14)) /* STANDIN: view, g_floor_items + 0xe */
#define g_floor_item0_cell (*(short *)((char *)&g_floor_items + 12)) /* STANDIN: view, g_floor_items + 0xc */
 extern int g_party_y, g_party_x, g_floor_items;
#define g_floor_item1 ((char *)((char *)&g_floor_items + 22)) /* STANDIN: view, g_floor_items + 0x16 */
#define g_floor_item0_state (*(struct FB *)((char *)&g_floor_items + 20)) /* STANDIN: view, g_floor_items + 0x14 */
  /* struct party_member: include/records.h */
void party_drop_pack_inline(int who)
{
    int k; short c;
    for (k = 0; k < 21; k++) {
        if (M000718e0_iO[who].inv[k] == -1) continue;
        memmove(g_floor_item1, &g_floor_items, B00075618_b1.n_floor_items * 0x16);
        c = (short)(g_party_row * B00075618_b1.width);
        g_floor_item0_type = M000718e0_iO[who].inv[k];
        g_floor_items = g_party_y;
        g_floor_item0_state.d3 = 0;
        g_floor_item0_state.mid = 0;
        g_floor_item0_col_frac = g_party_x;
        g_floor_item0_cell = c + g_party_col;
        if (B00075618_b1.n_floor_items < 100) B00075618_b1.n_floor_items++;
    }
}

#undef M000718e0_iO
/* ---- from src/CODE2/f1cadc.c */
/* gfx_wipe_random_rows @ 0001cadc: the 400 falling raindrops/stars animation */
int rand(void);
extern void *mem_alloc(int); extern void gfx_set_draw_page(unsigned char), pf_video_copy_rect(int, int, int, int, int, int, int), mem_free(void *);
extern int g_draw_page;
void gfx_wipe_random_rows(void)
{
    char *p, *q; int k, done;
    p = mem_alloc(3600);
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 400; k++) {
        *(int *)(p + k * 9) = 0;
        *(int *)(p + k * 9 + 4) = ((unsigned)(rand() * 15) >> 15) + 10;
        p[k * 9 + 8] = 0;
    }
    done = 0;
    do {
        k = 0; q = p;
        do {
            if (q[8] == 0) {
                if (*(int *)(q + 4) == 0) {
                    *(int *)(q + 4) = (unsigned)(rand() * 5) >> 15;
                    gfx_set_draw_page(g_draw_page);
                    pf_video_copy_rect(g_draw_page ^ 1, k, *(int *)q, k, *(int *)q, 1, 4);
                    gfx_set_draw_page(g_draw_page ^ 1);
                    *(int *)q += 4;
                    if (*(int *)q >= 0x140) { done++; q[8] = 1; }
                } else (*(int *)(q + 4))--;
            }
            k++; q += 9;
        } while (k < 400);
    } while (done != 400);
    mem_free(p);
}

/* ---- from src/CODE2/f1cbc8.c */
extern void gfx_wipe_random_rows(void); /* module prototype */
/* game_over_sequence @ 0001cbc8: play the nine-frame animation (frames from the table, a sound on the first, the extra frame and level step at frame 6), then wait for a key press and continue with screen 0xc */
extern int g_draw_page, g_res_base_hud, g_snd_base_ui;
extern void view_render_frame(void), gfx_present_page(void), hud_draw_party_panels(int), snd_sfx_flush_queue(void), gfx_page_show_back(void), gfx_set_draw_page(unsigned char);
extern void sys_frame_mark(void), gfx_draw_resource_picture(int, int, int, int), hud_draw_view_frame(void), snd_music_play(int, int), cursor_hide(void), snd_sfx_play(int);
extern void cursor_show(void), sys_wait_ticks(unsigned, int), game_exit(int); extern int mouse_poll_buttons(void);
void game_over_sequence(void)
{
    int fr[9] = { 0, 1, 0, 1, 0, 2, 3, 4, 5 };
    int i;
    view_render_frame();
    gfx_present_page();
    hud_draw_party_panels(1);
    snd_sfx_flush_queue();
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
    hud_draw_party_panels(0);
    for (i = 0; i < 9; i++) {
        sys_frame_mark();
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(4, 0x20, g_res_base_hud + 0x5d + fr[i], 0);
        hud_draw_view_frame();
        if (!i) snd_music_play(0x11, 1);
        gfx_present_page();
        if (i == 6) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_resource_picture(4, 0x20, fr[i + 1] + (g_res_base_hud + 0x5d), 0);
            hud_draw_view_frame();
            cursor_hide();
            snd_sfx_play(g_snd_base_ui + 1);
            i++;
            gfx_wipe_random_rows();
            cursor_show();
        } else sys_wait_ticks(0x12, 0);
    }
    while (mouse_poll_buttons()) ;
    while (!mouse_poll_buttons()) ;
    game_exit(0xc);
}

/* ---- from src/CODE2/f1ccf4.c */
extern void game_over_sequence(void); /* module prototype */
/* party_check_all_down @ 0001ccf4: game over when no party member can act */
#define g_member0_flags (g_party[0].status)
#define g_member1_flags (g_party[1].status)
#define g_member2_flags (g_party[2].status)
#define g_member3_flags (g_party[3].status)
 
void party_check_all_down(void)
{
    if ((g_party[0].status & 0xd040) && (g_party[1].status & 0xd040) && (g_party[2].status & 0xd040) && (g_party[3].status & 0xd040)) game_over_sequence();
}

/* ---- from src/CODE2/wip/f1cd44.c */
extern void game_over_sequence(void); /* module prototype */
#define M000718e0_iO ((char *)&g_party)
/* Round 18 (module 0x1c704, 2 lines): the load of the dmg copy is scheduled after imul ebx,edi,0x248 (scheduler order of two independent instructions that feed the first store). Tried: int j = 0 / declared first (recipe 50), dmg assigned instead of initialised, `= dmg = dm`, the first store from dm: no change. */
/* MATCH in module (round 27): no copy of dmg; the all-dead test reads the four flag words through the record array (not four -oa scalar nodes; with one memory node the i/dmg tie goes the original way, tiemodel and instrument, then 10.0a). Earlier: NEAR MISS 416/416, 1 instr placement: a local copy of dmg gives the original registers and one char base for the character record keeps the death-block store order. Left: the copy load mov esi,[esp+0x14] is scheduled after imul ebx,edi,0x248 (original before). Copies of i, both copies and unsigned dmg do not move it */
/* combat_damage_member @ 0001cd44: party member i takes dmg points of damage (absorbed by shields first); handles death and the all-dead check */

extern int clock_game_ticks(void), party_find_npc(char *), quest_flag_test(int); extern void spell_dispel_magic(int);
#define g_member0_hp (*(short *)((char *)&g_party + 28)) /* STANDIN: view, g_party + 0x1c */
#define g_member0_temp_hp (*(int *)((char *)&g_party + 275)) /* STANDIN: view, g_party + 0x113 */
extern int g_party0_last_dmg_taken, g_party0_hurt_until, g_party0_armour_hp, g_pending_story_event, g_spellpanel_member[];   extern unsigned char g_spellpanel_open; extern char g_irmgarde[];
#define CH(sym, i) (*(int *)((char *)&sym + (i) * 0x248))
#define CH16(sym, i) (*(short *)((char *)&sym + (i) * 0x248))
#define CHU16(sym, i) (*(unsigned short *)((char *)&sym + (i) * 0x248))
void combat_damage_member(int i, int dmg)
{
    int j;
    (*(int *)(M000718e0_iO + (i) * 0x248 + 0x1b2)) = dmg;
    (*(int *)(M000718e0_iO + (i) * 0x248 + 0x1a6)) = clock_game_ticks() + 0x36;
    if ((*(int *)(M000718e0_iO + (i) * 0x248 + 0x117)) != 0) {
        (*(int *)(M000718e0_iO + (i) * 0x248 + 0x117)) -= dmg;
        if ((*(int *)(M000718e0_iO + (i) * 0x248 + 0x117)) <= 0) {
            (*(int *)(M000718e0_iO + (i) * 0x248 + 0x117)) = 0;
            (*(int *)(M000718e0_iO + (i) * 0x248 + 0x132)) &= ~1;
        }
    }
    if ((*(int *)(M000718e0_iO + (i) * 0x248 + 0x1ea)) != 0) {
        if (dmg >= (*(int *)(M000718e0_iO + (i) * 0x248 + 0x1ea))) {
            dmg -= (*(int *)(M000718e0_iO + (i) * 0x248 + 0x1ea));
            (*(int *)(M000718e0_iO + (i) * 0x248 + 0x1ea)) = 0;
        } else {
            (*(int *)(M000718e0_iO + (i) * 0x248 + 0x1ea)) -= dmg;
            dmg = 0;
        }
    }
    if ((*(int *)(M000718e0_iO + (i) * 0x248 + 0x113)) != 0) {
        if (dmg >= (*(int *)(M000718e0_iO + (i) * 0x248 + 0x113))) {
            dmg -= (*(int *)(M000718e0_iO + (i) * 0x248 + 0x113));
            (*(int *)(M000718e0_iO + (i) * 0x248 + 0x113)) = 0;
        } else {
            (*(int *)(M000718e0_iO + (i) * 0x248 + 0x113)) -= dmg;
            dmg = 0;
        }
    }
    (*(short *)(M000718e0_iO + (i) * 0x248 + 0x1c)) -= dmg;
    g_portrait_dirty[i] = 1;
    if ((*(short *)(M000718e0_iO + (i) * 0x248 + 0x1c)) <= 0) {
        (*(short *)(M000718e0_iO + (i) * 0x248 + 0x1c)) = 0;
        (*(unsigned short *)(M000718e0_iO + (i) * 0x248 + 0x10)) |= 0x4000;
        (*(unsigned short *)(M000718e0_iO + (i) * 0x248 + 0x10)) &= 0xe3ff;
        spell_dispel_magic(i);
        j = i / 2;
        if ((&g_spellpanel_open)[j] && i == g_spellpanel_member[j]) {
            g_portrait_dirty[j * 2] = 1;
            (&g_spellpanel_open)[j] = 0;
            g_portrait_dirty[j * 2 + 1] = 1;
        }
        if (i == party_find_npc("IRMGARDE") && quest_flag_test(0x46) == 0) g_pending_story_event = 0x6a;
    }
    if (((*(unsigned short *)(M000718e0_iO + 0 * 0x248 + 0x10)) & 0xd040) && ((*(unsigned short *)(M000718e0_iO + 1 * 0x248 + 0x10)) & 0xd040) && ((*(unsigned short *)(M000718e0_iO + 2 * 0x248 + 0x10)) & 0xd040) && ((*(unsigned short *)(M000718e0_iO + 3 * 0x248 + 0x10)) & 0xd040)) game_over_sequence();
}

#undef M000718e0_iO
#undef CH
#undef CH16
#undef CHU16
/* ---- from src/CODE2/m1cee4.c */
/* combat_saving_throw: saving throw against the class/level table */
#include "chars.h"
#include "dice.h"
extern int g_save_death_table, g_save_spell_table;
int combat_saving_throw(int i)
{
    int v = *(int *)((char *)&g_save_death_table + CH_CLASS_S(i) * 0x5c + CH_LVLIDX(i) * 4);
    return FUN_0002c328(1, 0x14, 0, 0) >= v;
}

/* ---- from src/CODE2/f1cf2c.c */
/* combat_saving_throw_spell @ 0001cf2c: skill check: roll 1d20 against the class/level table entry plus bonus; the bonus is added before the roll */
#include "chars.h"
#include "dice.h"
extern int g_save_spell_table;
int combat_saving_throw_spell(int i, int bonus)
{
    int v = *(int *)((char *)&g_save_spell_table + CH_CLASS_S(i) * 0x5c + CH_LVLIDX(i) * 4);
    v += bonus;
    return FUN_0002c328(1, 0x14, 0, 0) >= v;
}

/* ---- from src/CODE2/f1cf88.c */
#define M000718f5_h2 ((signed char *)&g_member0_class0)
#define M00071900_bm ((short *)&g_member0_level)
/* advance_max_hp @ 0001cf88: average hit points per level over the character's classes (switch on the slot k, an original bug); declaration order and the level load ahead of the end test from tools/sweep/permute.py */
extern signed char g_class_hit_die[], g_con_hp_bonus[];
#define g_member0_con ((unsigned char *)((char *)&g_party + 55)) /* STANDIN: view, g_party + 0x37 */
 
int advance_max_hp(int c)
{
    int l, tot, hd, lvl, b, h, k, cl;
    tot = 0;
    for (k = 0; k != 3; k++) {
        cl = M000718f5_h2[c * 0x248 + k];
        lvl = *(short *)((char *)M00071900_bm + c * 0x248 + k * 2);
        if (cl == -1) break;
        hd = g_class_hit_die[cl];
        b = g_con_hp_bonus[cl / 3 * 0x13 + g_member0_con[c * 0x248]];
        for (l = 1; l <= lvl; l++) {
            switch (k) {
            case 0: case 1: case 2: if (l < 10) h = hd + b; else h = b + 3; break;
            case 4: if (l < 11) h = hd + b; else h = b + 1; break;
            case 3: if (l < 10) h = hd + b; else h = b + 2; break;
            case 5: if (l < 11) h = hd + b; else h = b + 2; break;
            }
            tot += h;
        }
    }
    return tot / k;
}

#undef M000718f5_h2
#undef M00071900_bm
/* ---- from src/CODE2/f1d0b0.c */
extern int advance_max_hp(int c); /* module prototype */
#define M000718fc_i0 ((short *)&g_member0_hp)
/* advance_drain_level_hp @ 0001d0b0: character c loses the hit points of a level l of class k (level drain): max hit points drop, current ones are clamped */
extern int FUN_0002c328(int, int, int, int);
#pragma aux FUN_0002c328 modify [ebx ecx edx];
extern signed char g_class_hit_die[], g_con_hp_bonus[];
#define g_member0_maxhp ((short *)((char *)&g_party + 30)) /* STANDIN: view, g_party + 0x1e */
 
void advance_drain_level_hp(int c, int k, int l)
{
    int h, s, b, mx;
    mx = advance_max_hp(c);
    h = FUN_0002c328(1, g_class_hit_die[k], 0, 0);
    b = g_con_hp_bonus[k / 3 * 0x13 + g_member0_con[c * 0x248]];
    s = 0;
    switch (k) {
    case 0: case 1: case 2: if (l < 10) s = h + b; else s = b + 3; break;
    case 4: if (l < 11) s = h + b; else s = b + 1; break;
    case 3: if (l < 10) s = h + b; else s = b + 2; break;
    case 5: if (l < 11) s = h + b; else s = b + 2; break;
    }
    if (s < 1) s = 1;
    *(short *)((char *)g_member0_maxhp + c * 0x248) -= s;
    if (*(short *)((char *)g_member0_maxhp + c * 0x248) < 1) *(short *)((char *)g_member0_maxhp + c * 0x248) = 1;
    if (*(short *)((char *)g_member0_maxhp + c * 0x248) > mx) *(short *)((char *)g_member0_maxhp + c * 0x248) = mx;
    if (*(short *)((char *)M000718fc_i0 + c * 0x248) > *(short *)((char *)g_member0_maxhp + c * 0x248)) *(short *)((char *)M000718fc_i0 + c * 0x248) = *(short *)((char *)g_member0_maxhp + c * 0x248);
}

#undef M000718fc_i0
/* ---- from src/CODE2/f1d1e0.c */
extern void advance_drain_level_hp(int c, int k, int l); /* module prototype */
#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open)
#define M000718e0_iO ((char *)&g_party)
#define M000718f0_hO ((char *)&g_member0_flags)
#define M000718fc_i0 ((char *)&g_member0_hp)
#define M00071900_bm ((char *)&g_member0_level)
/* advance_drain_level @ 0001d1e0: drain one level from party member p: pick the class (highest level, ties at random), lower it and reset its XP to the middle of the new level, update spell/turning tables and announce it; at level 1 the character dies */
int rand(void);
int sprintf(char *, const char *, ...);
struct ST { unsigned char lo : 2, s3 : 3, b5 : 1, dead : 1, b7 : 1; };
extern struct ST g_party0_state_hi[];
#define CB(o, i) ((signed char)M000718e0_iO[(i) + (o)])
extern char g_text_buf[], *g_fmt_loses_level;
#define g_member0_xp ((int *)((char *)&g_party + 38)) /* STANDIN: view, g_party + 0x26 */
extern int g_spellpanel_member[];
extern unsigned short g_xp_table_head[][20], g_xp_table[][20];
extern unsigned char g_portrait_dirty[];
extern void spellbook_fit_priest_slots(int, int), spellbook_fit_mage_slots(int, int), hud_msg_post(char *);
#define LV(p, c) (*(short *)(M000718e0_iO + 0x20 + (c) * 2 + (p) * 0x248))
#define L0 (*(short *)(M000718e0_iO + 0x20 + p * 0x248))
#define L1 (*(short *)(M000718e0_iO + 0x22 + p * 0x248))
#define L2 (*(short *)(M000718e0_iO + 0x24 + p * 0x248))
void advance_drain_level(int p)
{
    int c, lv;
    if (CB(0x16, p * 0x248) == -1) c = 0;
    else if (CB(0x17, p * 0x248) == -1) {
        c = (unsigned)rand() * 2 >> 15;
        if (L1 > L0) c = 1;
        if (L0 > L1) c = 0;
    } else {
        c = (unsigned)rand() * 3 >> 15;
        if (L2 > L0 && L2 > L1) c = 2;
        if (L1 > L0 && L1 > L2) c = 1;
        if (L0 > L1 && L0 > L2) c = 0;
    }
    lv = LV(p, c);
    if (lv > 1) {
        LV(p, c)--;
        *(int *)(M000718e0_iO + 0x26 + p * 0x248 + c * 4) = g_xp_table_head[CB(0x15, p * 0x248 + c)][LV(p, c)] * 1000 + (g_xp_table[CB(0x15, p * 0x248 + c)][LV(p, c)] - g_xp_table_head[CB(0x15, p * 0x248 + c)][LV(p, c)]) * 1000 / 2;
        if (CB(0x15, p * 0x248) == 1) spellbook_fit_priest_slots(p, L0);
        if (CB(0x15, p * 0x248) == 4) spellbook_fit_mage_slots(p, L0);
        if (CB(0x16, p * 0x248) == 4) spellbook_fit_mage_slots(p, L1);
        if (CB(0x17, p * 0x248) == 4) spellbook_fit_mage_slots(p, L2);
        if (CB(0x15, p * 0x248) == 3) spellbook_fit_priest_slots(p, L0);
        if (CB(0x16, p * 0x248) == 3) spellbook_fit_priest_slots(p, L1);
        if (CB(0x17, p * 0x248) == 3) spellbook_fit_priest_slots(p, L2);
        g_portrait_dirty[p] = 1;
        if (g_spellpanel_open[p / 2] && g_spellpanel_member[p / 2] == p) g_spellpanel_open[p / 2] = 2;
        sprintf(g_text_buf, g_fmt_loses_level, M000718e0_iO + p * 0x248);
        hud_msg_post(g_text_buf);
        advance_drain_level_hp(p, CB(0x15, c + p * 0x248), lv);
        return;
    }
    if (lv == 1) {
        *(short *)(M000718e0_iO + 0x1c + p * 0x248) = 0;
        LV(p, c) = 0;
        ((struct ST *)(M000718e0_iO + 0x11 + p * 0x248))->dead = 1;
        ((struct ST *)(M000718e0_iO + 0x11 + p * 0x248))->s3 = 0;
        if (g_spellpanel_open[p / 2] && g_spellpanel_member[p / 2] == p) {
            g_portrait_dirty[p / 2 * 2] = 1;
            g_spellpanel_open[p / 2] = 0;
            g_portrait_dirty[p / 2 * 2 + 1] = 1;
        }
    }
}

#undef g_spellpanel_open
#undef M000718e0_iO
#undef M000718f0_hO
#undef M000718fc_i0
#undef M00071900_bm
#undef CB
#undef LV
#undef L0
#undef L1
#undef L2
/* ---- from src/CODE2/f1d4e8.c */
/* combat_member_untargetable @ 0001d4e8 */
 
#define CH_FLAGS(k) (g_party[k].effects)
int combat_member_untargetable(int i, unsigned char *m)
{
    int st = *(unsigned short *)((char *)&g_member0_flags + i * 0x248);
    if (st >= 0x4000) return 1;
    if (CH_FLAGS(i) & 0x20) return 1;
    if ((CH_FLAGS(i) & 0x200) && m[0x1d] <= 4 && (*(int *)(m + 0x3a) & 0x20)) return 1;
    return 0;
}

#undef CH_FLAGS
/* ---- from src/CODE2/wip/f1d550.c */
extern void combat_damage_monster(struct M *m, unsigned char *def, int ctx, int dmg, int mode);
#include <stdlib.h>
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open)
#define M T63_M
struct M { int row, col; short w8; unsigned short lo : 9, done : 1, m10 : 2, ai : 2, hi : 2; short wc; unsigned short type; short timer; short hp; unsigned short unk_bit0 : 1, fl : 2, dir : 3, mid : 8, st : 2; };
extern unsigned pf_ticks(void);
extern int party_wears_ring(int, int);
extern void missile_launch(int, int, int, int, int), member_add_strength(int, int), snd_sfx_queue(int, int, int, int);
extern char *g_monster_types, *g_fmt_monster_misses;
extern int g_snd_base_world, g_snd_base_monster, g_party_facing;
extern unsigned char g_monster_target_by_dir[];
void combat_monster_attack(struct M *m, unsigned char *def, int ctx)
{
    int ang, dmg, k, first, who, h, dy, dx, fl, vlad;
    { extern int g_view_param_a, g_ray_column_base, g_ray_x, g_ray_origin_y; int d; d = g_view_param_a; d = g_ray_column_base; d = g_ray_x; d = g_ray_origin_y; } /* STANDIN: dead reads of scalars this function does not use - four zero-savings -oa memory nodes in the pass-1 conflict list, where the original has the four flag words of the expanded party_check_all_down (members of the record table are no nodes; docs/BSS.md) */
    if (m->type == 0xf) {
        for (k = 0; k < 4; k++)
            if (M000718e0_iO[k].status < 0x4000 && !combat_saving_throw(k))
                combat_damage_member(k, M000718e0_iO[k].hp + M000718e0_iO[k].absorb_extra + M000718e0_iO[k].temp_hp);
        snd_sfx_queue(*(unsigned short *)(def + 0x3f) + g_snd_base_monster, 0xff, 0, 1);
        return;
    }
    if (m->type == 8 && m->st == 2) {
        ang = (8 - m->dir) * 45;
        { int cq; cq = ang; ang = cq; } /* STANDIN: copy out and back, +savings on ang (rough-sort order) so the frame slots come out vlad [esp+8] / fl [esp+4] as in the original */
        if (ang >= 360) ang -= 360;
        missile_launch(0, ang, -1, m->row, m->col);
        return;
    }
    dx = g_party_x - m->col;
    dy = g_party_y - m->row;
    if (abs(dx) > 0x15000) return;
    if (abs(dy) > 0x15000) return;
    k = g_party_facing / 45 + m->dir; /* STANDIN: index built in k */
    who = g_monster_target_by_dir[k & 7];
    srand(pf_ticks());
    switch (who) {
    case 5: case 7: who = (unsigned)rand() * 2 >> 15; break;
    case 4: case 6: who = ((unsigned)rand() * 2 >> 15) + 1; break;
    }
    first = who;
    if (B00075618_b1.sky_set != 0xff) {
        while (combat_member_untargetable(who, def)) {
            who = (who + 3) % 4;
            if (who == first) {
                snd_sfx_queue(g_snd_base_world + 9, 0xff, 0, 1);
                return;
            }
        }
    } else {
        if (g_member0_flags >= 0x4000 && g_member1_flags >= 0x4000 && who < 2) who += 2;
        if (combat_member_untargetable(who, def)) {
            k = who ^ 1;
            if (combat_member_untargetable(k, def)) {
                snd_sfx_queue(g_snd_base_world + 9, 0xff, 0, 1);
                return;
            }
            who = k;
        }
    }
    vlad = party_find_npc("VLADISLAV") == who;
    if (combat_monster_attack_roll(who, def, m)) {
        dmg = FUN_0002c328(def[0x1e], def[0x1f], def[0x20], 0);
        fl = 0;
        if ((*(int *)(def + 0x3a) & 0x20) && (M000718e0_iO[who].effects & 0x4000)) fl = 1;
        if (!vlad) {
            if (*(int *)(def + 0x3a) & 2) {
                if (M000718e0_iO[who].effects & 0x4000) fl = 1;
                else if (!combat_saving_throw(who)) advance_drain_level(who);
            }
            if (*(int *)(def + 0x3a) & 4) {
                if (m->type == 8) {
                    if (m->st == 1) {
                        if (M000718e0_iO[who].effects & 0x4000) fl = 1;
                        else if (!combat_saving_throw(who)) {
                            member_add_strength(who, -1);
                            M000718e0_iO[who].str_drain_tick = clock_game_ticks() + FUN_0002c328(2, 4, 0, 0) * 0x2a30;
                        }
                    }
                } else if (M000718e0_iO[who].effects & 0x4000) fl = 1;
                else if (!combat_saving_throw(who)) {
                    member_add_strength(who, -1);
                    M000718e0_iO[who].str_drain_tick = clock_game_ticks() + FUN_0002c328(2, 4, 0, 0) * 0x2a30;
                }
            }
            if ((*(int *)(def + 0x39) & 0x20) && (m->type != 0x11 || M000718e0_iO[who].race != 5)
                && M000718e0_iO[who].inv[14] != 0x86 && M000718e0_iO[who].inv[15] != 0x86
                && !party_wears_ring(who, 0x45) && !combat_saving_throw(who)) {
                M000718e0_iO[who].status |= 0x1000;
                h = who / 2;
                if (g_spellpanel_open[h] && who == g_spellpanel_member[h]) {
                    g_portrait_dirty[h * 2] = 1;
                    g_spellpanel_open[h] = 0;
                    g_portrait_dirty[h * 2 + 1] = 1;
                }
            }
            if ((*(int *)(def + 0x39) & 1) && !combat_saving_throw(who)) M000718e0_iO[who].status |= 0x800;
            if ((*(int *)(def + 0x3a) & 0x10) && M000718e0_iO[who].cls[0] != 1 && !combat_saving_throw(who)) M000718e0_iO[who].status |= 0x400;
        }
        if (!vlad || M000718e0_iO[who].hp - dmg > 10) combat_damage_member(who, dmg);
        if (fl) {
            combat_damage_monster((struct M *)m, def, ctx, FUN_0002c328(2, 6, 0, 0), 0);
            M000718e0_iO[who].effect_timer[14] = 0;
            M000718e0_iO[who].effects &= ~0x4000;
        }
        g_portrait_dirty[who] = 1;
        snd_sfx_queue(*(unsigned short *)(def + 0x3f) + g_snd_base_monster, 0xff, 0, 1);
        party_check_all_down();
        return;
    }
    sprintf(g_text_buf, g_fmt_monster_misses, m->type * 0x45 + g_monster_types);
    hud_msg_post(g_text_buf);
    snd_sfx_queue(g_snd_base_world + 9, 0xff, 0, 1);
}

#undef M000718e0_iO
#undef g_spellpanel_open
#undef M

/* ---- from src/CODE2/f1dacc.c */
/* combat_find_target_on_side @ 0001dacc: entity id of the farthest visible monster on the given side (0 left, 1 right) of the view, or -1 */
struct SP { unsigned short x, z, a, id, hidden, key; char pad[10]; };
extern char g_view_draw_list[];
#define g_draw_list0_order (*(unsigned short *)((char *)&g_view_draw_list + 10)) /* STANDIN: a name of its own in the original image, 10 bytes into g_view_draw_list */
extern struct MON g_monsters[];
#define g_monster_flags (*(int *)((char *)&g_monsters + 11)) /* STANDIN: view, g_monsters + 0xb */
extern int g_draw_page; extern unsigned short g_view_draw_count[]; extern char g_view_draw_list[];   
#define ENT_FL(i) (*(int *)((char *)&g_monster_flags + (i) * 0x16))
int combat_find_target_on_side(int side)
{
    int j, k, off; char *rec;
    for (j = g_view_draw_count[g_draw_page ^ 1] - 1; j >= 0; j--) {
        for (k = 0, off = 0; k < g_view_draw_count[g_draw_page ^ 1]; off += 0x16, k++) {
            if (*(unsigned short *)((char *)&g_draw_list0_order + (g_draw_page ^ 1) * 0x2260 + off) == j) break;
        }
        rec = g_view_draw_list + (g_draw_page ^ 1) * 0x2260 + k * 0x16;
        if (*(short *)(rec + 8)) continue;
        if (ENT_FL(*(unsigned short *)(rec + 6)) & 2) continue;
        if (side == 0 && *(unsigned short *)rec > 0x80) continue;
        if (side == 1 && *(unsigned short *)rec <= 0x80) continue;
        if ((*(unsigned short *)(rec + 2) - 0x7d00) >> 3 < 0x3b) continue;
        if (ENT_FL(*(unsigned short *)(rec + 6)) & 0x10) return *(unsigned short *)(rec + 6);
    }
    return -1;
}

#undef ENT_FL
/* ---- from src/CODE2/f1db94.c */
extern int combat_find_target_on_side(int side); /* module prototype */
/* combat_pick_target @ 0001db94: select mode bit 0 of flags through combat_find_target_on_side, falling back to the other mode; returns the last result (the result variable keeps eax busy, so the bit goes to edx) */

int combat_pick_target(unsigned flags)
{
    int r;
    if (!(flags & 1)) {
        r = combat_find_target_on_side(0); if (r == -1) r = combat_find_target_on_side(1);
    } else if ((flags & 1) == 1) {
        r = combat_find_target_on_side(flags & 1); if (r == -1) r = combat_find_target_on_side(0);
    }
    return r;
}

/* ---- from src/CODE2/f1dbd4.c */
/* advance_thac0 @ 0001dbd4: training cost of the highest class level */
#include "chars.h"
extern unsigned char g_thac0_table, g_thac0_table_div0;
#define CB(i, o) (*(signed char *)(CHAR_REC(i) + (o)))
#define CW(i, o) (*(short *)(CHAR_REC(i) + (o)))
int advance_thac0(int i)
{
    int n, k, best, bi;
    n = 1;
    if (CB(i, 0x16) != -1) n = 2;
    if (CB(i, 0x17) != -1) n++;
    best = 0;
    for (k = 0; k < n; k++) {
        if (CW(i, 0x20 + k * 2) > best) { best = CW(i, 0x20 + k * 2); bi = k; }
    }
    return 0x14 - best / *((unsigned char *)&g_thac0_table_div0 + CB(i, 0x15 + bi) * 2) * *((unsigned char *)&g_thac0_table + CB(i, 0x15 + bi) * 2);
}

#undef CB
#undef CW
/* ---- from src/CODE2/f1dc7c.c */
#define M000718f5_h2 ((signed char *)&g_member0_class0)
#define M000718fc_i0 ((short *)&g_member0_hp)
/* advance_gain_level_hp @ 0001dc7c: character c gains the hit points of a new level l in class slot k (hit die, constitution bonus, fixed gain at high levels, split for multiclass) */
extern int FUN_0002c328(int, int, int, int);
#pragma aux FUN_0002c328 modify [ebx ecx edx];
#define g_member0_class1 ((signed char *)((char *)&g_party + 22)) /* STANDIN: view, g_party + 0x16 */
#define g_member0_class2 ((signed char *)((char *)&g_party + 23)) /* STANDIN: view, g_party + 0x17 */
extern signed char g_class_hit_die[], g_con_hp_bonus[];
 
void advance_gain_level_hp(int c, int k, int l)
{
    int r, h, b, s;
    r = FUN_0002c328(1, g_class_hit_die[M000718f5_h2[c * 0x248 + k]], 0, 0);
    h = r;
    b = g_con_hp_bonus[M000718f5_h2[c * 0x248 + k] / 3 * 0x13 + g_member0_con[c * 0x248]];
    if (r < 1) h = 1;
    switch ((unsigned char)M000718f5_h2[c * 0x248 + k]) {
    case 0: case 1: case 2: if (l < 10) s = h + b; else s = b + 3; break;
    case 4: if (l < 11) s = h + b; else s = b + 1; break;
    case 3: if (l < 10) s = h + b; else s = b + 2; break;
    case 5: if (l < 11) s = h + b; else s = b + 2; break;
    }
    if (s < 1) s = 1;
    if (g_member0_class1[c * 0x248] != -1) {
        if (g_member0_class2[c * 0x248] != -1) s /= 3;
        else s /= 2;
    }
    *(short *)((char *)g_member0_maxhp + c * 0x248) += s;
    *(short *)((char *)M000718fc_i0 + c * 0x248) += s;
}

#undef M000718f5_h2
#undef M000718fc_i0
/* ---- from src/CODE2/wip/f1dda4.c */
/* NEAR MISS (round 23, in module 0x1c704 -oa, 31 worklist lines) a. first difference: nm = name is stored before the c-loop guard (cmp nc,0) here, after it (in the preheader) in the original; decision: the copy is a statement inside the loop that loop-invariant motion hoists to the preheader, not a statement ahead of the loop. c. nm = name moved into the loop body (hoisted to the preheader like the original): 31 -> 29 lines (2 real); left: the preheader order (the copy after the share division here, before it there) and the n/per slots. Earlier: 612/612, 18 lines (-oa): the per-class share reuses n (merge sweep); left: the nm = name copy is stored before the who*0x248 setup here, after it in the original */
extern int advance_thac0(int i); /* module prototype */
extern void advance_gain_level_hp(int c, int k, int l); /* module prototype */
#define M000718e0_iO ((char *)&g_party)
#define M000718f0_hO ((char *)&g_member0_flags)
#define M000718f5_h2 ((char *)&g_member0_class0)
#define M000718f6_h5 ((char *)g_member0_class1)
#define M000718f7_h4 ((char *)g_member0_class2)
#define M00071900_bm ((char *)&g_member0_level)
#define M00071906_aG ((char *)g_member0_xp)
#define M000719ea_cm ((unsigned char *)&g_member0_thac0)
/* party_award_xp @ 0001dda4: share xp among the active party members and their classes; announce and apply level gains */
int sprintf(char *, const char *, ...);
extern int spell_caster_slot(int, int);  extern void spellbook_init_paladin(int, int), spellbook_init_cleric(int, int), hud_msg_post(char *);
extern char g_text_buf[], *g_fmt_gains_level; extern unsigned short g_xp_table[][20];
 
#define U16(a, o) (*(unsigned short *)((a) + (o)))
#define S16(a, o) (*(short *)((a) + (o)))
#define U32(a, o) (*(unsigned *)((a) + (o)))
#define S8(a, o) (*(signed char *)((a) + (o)))
/* Round 42: matched. The member name passed to sprintf is the expression g_party + who * 0x248 (recipe 126: the stepped `name` and its copy `nm` were the compiler's - reduced induction of the who loop, hoisted invariant of the class loop), then declaration order `nc, best, k, share, per, c, n, who` (a pair swap c / best, tools found after declclimb stopped at 17). */
void party_award_xp(int xp)
{
    int nc; int best; int k; int share; int per; int c; int n; int who;
    n = 0;
    for (k = 0; k < 4; k++) if (!(U16(M000718f0_hO, k * 0x248) & 0xf240)) n++;
    share = ((n >> 1) + xp) / n;
    if (!share) share = 1;
    best = 0;
    for (who = 0; who < 4; who++) {
        if (U16(M000718f0_hO, who * 0x248) & 0xf240) continue;
        nc = 1;
        if (S8(M000718f6_h5, who * 0x248) != -1) nc = 2;
        if (S8(M000718f7_h4, who * 0x248) != -1) nc++;
        for (c = 0; c < nc; c++) { int lvl;
            per = ((nc >> 1) + share) / nc;
            n = per;
            if (!n) n = 1;
            U32(M00071906_aG, who * 0x248 + c * 4) += n;
            for (lvl = 0; lvl < 20; lvl++)
                if (g_xp_table[S8(M000718f5_h2, who * 0x248 + c)][lvl] > U32(M00071906_aG, who * 0x248 + c * 4) / 1000) break;
            if (S16(M00071900_bm, who * 0x248 + c * 2) != lvl) {
                S16(M00071900_bm, who * 0x248 + c * 2) = lvl;
                if (spell_caster_slot(0, who) >= 0) {
                    if (S8(M000718f5_h2, who * 0x248) == 1) spellbook_init_paladin(who, lvl);
                    else spellbook_init_cleric(who, lvl);
                }
                sprintf(g_text_buf, g_fmt_gains_level, M000718e0_iO + who * 0x248);
                hud_msg_post(g_text_buf);
                advance_gain_level_hp(who, c, lvl);
            }
            if (S16(M00071900_bm, who * 0x248 + c * 2) > S16(M00071900_bm, best * 2 + who * 0x248)) best = c;
        }
        M000719ea_cm[who * 0x248] = advance_thac0(who);
    }
}

#undef M000718e0_iO
#undef M000718f0_hO
#undef M000718f5_h2
#undef M000718f6_h5
#undef M000718f7_h4
#undef M00071900_bm
#undef M00071906_aG
#undef M000719ea_cm
#undef U16
#undef S16
#undef U32
#undef S8
/* ---- from src/CODE2/f1e028.c */
/* level_open_wall_by_monster @ 0001e028: monster m breaks the wall decoration of the cell it faces (play sound 0xb0, clear the decoration bits) */
#include "world.h"
struct O { short al, ah, bl, bh; int dir; short s; unsigned short type; short pad; short timer; unsigned short lo : 3, face : 3, mid : 3, busy : 1, side : 1, owner : 3, st : 2; };
extern void quest_flag_set(int);   extern unsigned short g_level_map[];
void level_open_wall_by_monster(struct O *m)
{
    int f, c, d, r;
    r = m->ah;
    c = m->bh;
    f = m->face;
    d = 8 - f;
    d = (d + 4) % 8;
    quest_flag_set(0xb0);
    switch (d) {
    case 0: r++; break;
    case 1: r++; c--; break;
    case 2: c--; break;
    case 3: c--; r--; break;
    case 4: r--; break;
    case 5: r--; c++; break;
    case 6: c++; break;
    case 7: r++; c++; break;
    }
    *(unsigned char *)&g_level_map[B00075618_b1.width * r + c] &= 0xc0;
}

/* ---- from src/CODE2/f1e0bc.c */
/* mon_type18_has_company @ 0001e0bc: count map objects of type 0x18 that are not flagged with 2 */
 
#include "world.h"

#define MO_FLAGS(i) (*(int *)((char *)&g_monster_flags + (i) * 0x16))
#define MO_TYPE(i)  (*(unsigned short *)((char *)&g_monster_flags + (i) * 0x16 + 3))
int mon_type18_has_company(void)
{
    int i = 0, n = 0;
    for (; i < B00075618_b1.n_monsters; i++)
        if (!(MO_FLAGS(i) & 2) && MO_TYPE(i) == 0x18) n++;
    return n != 1;
}

#undef MO_FLAGS
#undef MO_TYPE
/* ---- from src/CODE2/f1e0f8.c (round 61 blind rewrite) */
/* mon_respawn_random_cell @ 0001e0f8: place monster i on a random free cell (not seen, no wall, 15 cells or more from the party, no live monster there); 0 after three failed tries */
#include "world.h"
#include "dice.h"
#pragma intrinsic(abs)
union FX { int v; struct { unsigned short f; short i; } s; };
struct CELL { unsigned short wall : 6, seen : 1, door : 1, rest : 8; };
struct AI { unsigned char f8, f9, fa; unsigned char fb0 : 1, dead : 1, fb2 : 6; };
struct MON { union FX y, x; struct AI ai; unsigned short cell, type; short timer, hp; unsigned short b0 : 1, b1 : 2, b3 : 3, b6 : 3, rest : 7; };
extern struct MON g_monsters[];
#define MAPC ((struct CELL *)g_level_map)
extern int g_party_x, g_party_y;

extern unsigned pf_ticks(void);
extern unsigned short rng_seed_from_ticks(unsigned short);

int mon_respawn_random_cell(int i)
{
    int k, c, y, x, tries;

    rng_seed_from_ticks(pf_ticks());
    for (tries = 0; tries < 3; tries++) {
        x = ((unsigned)(rand() * (B00075618_b1.width - 2)) >> 15) + 1;
        y = ((unsigned)(rand() * (B00075618_b1.height - 2)) >> 15) + 1;
        c = x + B00075618_b1.width * y;
        if (MAPC[c].seen) continue;
        if (MAPC[c].wall) continue;
        if (abs(x - ((short *)&g_party_x)[1]) < 15) continue;
        if (abs(y - ((short *)&g_party_y)[1]) < 15) continue;
        for (k = 0; k < B00075618_b1.n_monsters; k++)
            if (!g_monsters[k].ai.dead && g_monsters[k].cell == c) break;
        if (k >= B00075618_b1.n_monsters) break;
    }
    if (tries != 3) {
        g_monsters[i].x.s.i = x;
        g_monsters[i].y.s.f = 0x8000;
        g_monsters[i].x.s.f = 0x8000;
        g_monsters[i].y.s.i = y;
        g_monsters[i].cell = c;
        g_monsters[i].hp = FUN_0002c328(((unsigned char *)g_monster_types)[g_monsters[i].type * 0x45 + 0x1d], 6, 0, 0);
        g_monsters[i].b1 = 0;
        g_monsters[i].b6 = 0;
        g_monsters[i].ai = *(struct AI *)(g_monster_types + g_monsters[i].type * 0x45 + 0x35);
        g_monsters[i].timer = 0;
        return 1;
    }
    return 0;
}

#undef MAPC

/* ---- from src/CODE2/wip/f1e284.c */
/* NEAR MISS (round 22): MATCHES IN MODULE 0x1c704 (module set -oa); alone 72 lines (the m/k register swap of the old note below; something of the module context, a callee's declaration or expansion, decides it). First difference in module was the kind pointer: the original loads g_monster_types into eax and adds the product into it (one byte shorter, `mov eax,[mem]`): `p = g_monster_types; p += m->type * 0x45;` (recipe 30: the compound add evaluates the term first and adds into p); `p = G + t * 0x45` in either operand order adds into the product. 3 real compiles. */
extern void party_award_xp(int xp); /* module prototype */
extern void level_open_wall_by_monster(struct O *m); /* module prototype */
extern int mon_type18_has_company(void); /* module prototype */
extern int mon_respawn_random_cell(int i); /* module prototype */
#include "world.h"
struct M { int row, col; short w8; unsigned short lo : 9, done : 1, m10 : 2, ai : 2, hi : 2; short wc; unsigned short type; short timer; short hp; unsigned short unk_bit0 : 1, fl : 2, mid : 11, st : 2; };
extern int mon_type_is_hostile(int), quest_flag_test(int);

extern void quest_flag_set(int), view_render_frame(void), gfx_present_page(void), dialogue_start_encounter(int), floor_item_drop(int, int, int, int, int, int, int), script_run_trigger(int), snd_music_fade_out(int), snd_music_wait_fade(void), snd_music_play_fade(int, int, int), snd_sfx_queue(int, int, int, int);
extern int g_level, g_pending_story_event, g_snd_base_world, g_snd_base_monster;
extern unsigned char g_world_active;
extern char *g_monster_types;

void combat_damage_monster(struct M *m, unsigned char *def, int ctx, int dmg, int mode)
{
    int k;
    char *p;
    if (!mode) {
        if (def[0x1c]) m->fl = 3;
        m->timer = 2;
    } else {
        if (def[0x1c]) m->fl = 3;
        m->timer = 1;
    }
    if (m->type != 0xf) {
        if (m->type == 8) {
            if (m->st != 3 && m->hp > 10) {
                m->hp -= dmg;
                if (m->hp <= 0) m->hp = 10;
            }
        } else m->hp -= dmg;
    }
    if (mon_type_is_hostile(m->type)) m->ai = 1;
    if (m->hp > 0) goto alive;
    if (m->type == 0x18) {
        if (!quest_flag_test(0x3b) && g_level == 0x19 && !mon_type18_has_company()) {
            m->hp = FUN_0002c328(1, 3, 0, 0);
            quest_flag_set(0x3b);
            g_world_active = 0;
            view_render_frame();
            gfx_present_page();
            g_world_active = 1;
            dialogue_start_encounter(1);
            return;
        }
    } else if (m->type == 0x21) level_open_wall_by_monster(m);
    else if (m->type == 0x12) quest_flag_set(0x20);
    else if (m->type == 9) {
        floor_item_drop(0x6e, 0x88, 0, m->col, m->row, 1, 0);
        floor_item_drop(0x78, 0x87, 0, m->col, m->row, 1, 0);
        floor_item_drop(0x82, 0xe9, 0, m->col, m->row, 1, 0);
        floor_item_drop(0x8c, 0x74, 0, m->col, m->row, 1, 0);
        g_pending_story_event = 1;
    } else if (m->type == 0x50) quest_flag_set(0x43);
    else if (m->type == 8) {
        quest_flag_set(0x51);
        floor_item_drop(0x80, 0x74, 0, m->col, m->row, 1, 0);
        script_run_trigger(0x1f);
        script_run_trigger(0x20);
        script_run_trigger(0x21);
        snd_music_fade_out(0x9c4);
        snd_music_wait_fade();
        snd_music_play_fade(B00075618_b1.music, 1, 0x9c4);
    }
    p = g_monster_types; p += m->type * 0x45;
    if (*(short *)(p + 0x43)) snd_sfx_queue(*(unsigned short *)(p + 0x43) + g_snd_base_world, 0xff, 0, 1);
    else snd_sfx_queue(g_snd_base_world, 0xff, 0, 1);
    for (k = 0; k < 3; k++)
        if (m->type == B00075618_b1.unk_292[k] && mon_respawn_random_cell(ctx)) break;
    if (k == 3) m->done = 1;
    party_award_xp(*(unsigned short *)(def + 0x23));
    return;
alive:
    snd_sfx_queue(*(unsigned short *)(def + 0x41) + g_snd_base_monster, 0xff, 0, 1);
}

/* ---- from src/CODE2/f1e578.c */
/* party_break_invisibility @ 0001e578 (character flag words are ints tested with masks) */
 extern unsigned char g_portrait_dirty[];
#define CH_FLAGS(k) (g_party[k].effects)
void party_break_invisibility(int i)
{
    int k;
    for (k = 0; k < 4; k++) {
        if (CH_FLAGS(k) & 0x20) { g_portrait_dirty[k] = 1; CH_FLAGS(k) &= ~0x20; }
    }
    if (CH_FLAGS(i) & 0x200) {
        g_party[i].effect_timer[9] = 0;
        CH_FLAGS(i) &= ~0x200;
        g_portrait_dirty[i] = 1;
    }
}

#undef CH_FLAGS
/* ---- from src/CODE2/wip/f1e5f0.c */
/* Round 49 (2 compiles, 2 traces + replays, one climb + pair-swap pass): the item-address pairs are named: at each of the five sites the product (wpn * 0x41) and the table-base load are two small temps of equal savings (site 1: t25 / t26, savings 4); the original order (product first at the kind test and the second charge test, base first at the dice call) is reachable from this form only by an inserted node (replay: insert savings 0..1 at pre-sort 58 for sites 1 + 2 together; no single edit for all three wrong sites). `bonus += item.add;` as its own statement before the dice call (one node fewer) puts sites 1 and 4 right but moves the dice-call address before `push n` and flips wpn / e (EDI / EBP): 8 -> 52 lines, the climb cannot repair it (wpn is a parameter); not kept. */
/* Round 43 (region work from the original listing, 79 -> 8 instruction lines, 1170/1170): (1) the strength byte and the damage bonus are two variables (str / bonus): one name split into two webs and left the byte in a slot; (2) the dice call takes `bonus + item.add` as a plain argument - an assignment in the argument doubled bonus's savings, so it was allocated ahead of the item temps and took edx; with 4 it comes after them and takes ebx like the original (xor ebx,ebx / push ebx in every case); (3) combat_apply_resistance's second argument is m ([esp+4] in the original), not r - a source error behind a cast macro of the prototype, removed; (4) the timer stores are *(int *)((char *)g_member0_ready_time + hand * 4 + who * 0x248) (hand first); (5) declaration order re-climbed (climb 35 -> 11, pair swap -> 8). Left (tietrace class S, no forced group changes it): the item address wpn * 0x41 + g_item_types at three sites takes the other of two forms each time (original `mov edx,[base]; add eax,ebp` at the kind test and the second charge test, `lea edx,[eax+ebp]; mov eax,[base]` at the dice call; here the reverse), and the bonus sum is add edx,ebx / push edx for add ebx,edx / push ebx. Spellings of the item access (index first, char pointer sum), `add + bonus`, sprintf's operand order: no change. Not kept: x merged into n (1169), the test as ?: without x (1173), `!`(1179 / 1162). */
/* NEAR MISS (round 23, in module 0x1c704 -oa, 102 worklist lines: a. first difference: a value kept in ebx in the original (compared with 0x4b, 0x5a, 0x63) is read from [esp+4] here, then lea/add pairs of the item address with ebp/edi swapped (recipe 42); allocation, no compile spent) 1160/1170 under the module flags -3s -ox -oe -ot (module 0x1c6e0, plain; flags.csv now has them), SHAPE 35, 148 byte lines (was 1161/1170, SHAPE 43, 157 lines; under -oimert -s 1169/1170, but there the two fixes below flip the register/slot ties: SHAPE 14 -> 25). Structural round 2026-11-10, from the original: (1) the sound number is g_snd_base_combat + snd (global loaded first) - fixed; (2) the two per-hand stores index the character record in bytes, [who*0x248 + hand*4 + base] (imul 0x248, scale 4), not (who*0x92 + hand)*4 - fixed. Left (allocation): t and r swap frame slots ([esp+0x10]/[esp+8]; declaring t first fixes the slots but rotates the registers: 173 lines), the register rotation ebx/ebp/esi of who/wpn/e, one lea/add for the item address (recipe 42). */
extern int combat_member_attack_roll(int i, char *obj, char *tgt, int item, int flag); /* module prototype */
extern int combat_apply_resistance(int d, char *obj, int item); /* module prototype */
extern int combat_pick_target(unsigned flags); /* module prototype */
extern void combat_damage_monster(struct M *m, unsigned char *def, int ctx, int dmg, int mode); /* module prototype */
extern void party_break_invisibility(int i); /* module prototype */
#define ENT T27_ENT
/* earlier note: SHAPE/38/175 (classify): the weapon cases are written in the original layout order 0x81, 0x82, 0x83, 0x7e, 0x85, 0x80, 0x84, 0x86, 0x7f (read off the jump table), which fixed the call order; left: register assignment (ebp/edi, ebx/edx) and 10 bytes */
/* party_attack @ 0001e5f0: party member who attacks with the weapon in hand (item wpn, -1 bare-handed) the target tgt (-1: pick one): roll to hit, roll damage by weapon, apply it, set the hand's recovery time; returns the hit result */
#include <stdio.h>
#include "world.h"
#define M00064d80_ay ((struct ENT *)g_monsters)
#define M000718e0_iO ((char *)&g_party)
#define M00071913_a2 ((unsigned char *)&g_member0_abilities)
#define M0007191f_dW ((unsigned char *)&g_member0_byte3f)
#define M000719f3_iO ((int *)&g_member0_temp_hp)
#define M00071a12_dx ((int *)&g_member0_effects)
struct IT { unsigned char b[0x31]; signed char sub; unsigned char p[3]; unsigned short kind : 2, speed : 4, rest : 10; unsigned char ac, nd, ds, add, y[6]; };
struct ENT { char a[0xe]; unsigned short kind; short x, hp; char z[2]; };
  extern char *g_monster_types, g_text_buf[], *g_fmt_member_misses;
extern unsigned char g_item_charges[]; extern signed char g_str_dmg_adj[];
#define g_member0_ready_time ((int *)((char *)&g_party + 414)) /* STANDIN: view, g_party + 0x19e */
#define g_member0_last_damage ((int *)((char *)&g_party + 426)) /* STANDIN: view, g_party + 0x1aa */
extern int g_snd_base_combat, g_snd_base_world;
extern int member_has_class(int, int), party_class_level(int, int), clock_game_ticks(void);
extern void snd_sfx_queue(int, int, int, int), hud_msg_post(char *), hud_set_hand_cooldown(int, int, int, int);
/* Round 54 (4 compiles + trace): a block pointer `it` at the dice call (41) or function-wide (65), `.add + bonus` (8), braces on the solo test (8). The trace shows the -oa memory nodes at the end of the pre-sort list (75-79), so the 0..1-savings insert at 58 of round 49 is not a memory node. */
int party_attack(int who, int hand, unsigned wpn, int tgt)
{
    int r; int bonus; int q; int x; int n; int str; int t; int snd; struct ENT *e; int cls; int dmg; char *m; int delay; int tt; /* STANDIN: declaration order (rough-sort ids) */
    { int cq; cq = hand; hand = cq; } /* STANDIN: copy out and back, +savings on hand */
    if (tgt == -1) t = combat_pick_target(who);
    else t = tgt;
    party_break_invisibility(who);
    { int cq; cq = t; t = cq; } /* STANDIN: copy out and back, +savings on t */
    if (B00075618_b1.sky_set == 0xff && t != -1 && (who & 2) && (wpn == -1 || ((struct IT *)g_item_types)[wpn].kind != 2)) t = -1;
    r = 0;
    if (t != -1) {
        e = &M00064d80_ay[t];
        snd = -1;
        m = g_monster_types + e->kind * 0x45;
        r = combat_member_attack_roll(who, e, m, wpn, 1);
        if (r) {
            cls = M00071913_a2[who * 0x248];
            str = M0007191f_dW[who * 0x248];
            if (0x12 == cls && (member_has_class(who, 1) || member_has_class(who, 5) || member_has_class(who, 0) || member_has_class(who, 2))) x = 0;
            else x = 1;
            if (x) n = g_str_dmg_adj[cls];
            else if (0x4b >= str) n = 3;
            else if (str <= 0x5a) n = 4;
            else if (str <= 0x63) n = 5;
            else n = 6;
            { int cq; cq = n; n = cq; } /* STANDIN: copy out and back, +savings on n */
            bonus = 0;
            if (wpn == -1) dmg = FUN_0002c328(1, 2, 0, 0);
            else if (wpn >= 0x7e && wpn <= 0x86) {
                switch (wpn) {
                case 0x81: dmg = FUN_0002c328(1, 8, 0, 0); break;
                case 0x82: dmg = FUN_0002c328(2, 8, 1, 0); snd = 9; break;
                case 0x83: dmg = FUN_0002c328(3, 8, 3, 0); snd = 9; break;
                case 0x7e: dmg = FUN_0002c328(1, 4, 0, 0); break;
                case 0x85: dmg = FUN_0002c328(1, 4, 4, 2); break;
                case 0x80: snd = 0xc; dmg = FUN_0002c328(2, 6, 0, 0); break;
                case 0x84:
                    dmg = FUN_0002c328(1, 4, 0, 0);
                    snd = 0x24;
                    if (e->hp > dmg) e->hp = dmg;
                    dmg = 0;
                    break;
                case 0x86: dmg = FUN_0002c328(1, 10, 0, 0); break;
                case 0x7f: dmg = FUN_0002c328(party_class_level(4, who) / 2 + 1, 6, 0, 0); break;
                }
            } else dmg = FUN_0002c328(((struct IT *)g_item_types)[wpn].nd, ((struct IT *)g_item_types)[wpn].ds, bonus + ((struct IT *)g_item_types)[wpn].add, n);
            if (snd != -1) {
                q = g_snd_base_combat; /* STANDIN: sound base through a named local (rough-sort entry moved) */
                snd_sfx_queue(q + snd, 0xff, 0, 0);
            }
            if (wpn == 0x4a) {
                if (e->kind == 0x17 || e->kind == 0x1f) {
                    if (r == 0x14) {
                        if (g_item_charges[((struct IT *)g_item_types)[wpn].sub]) {
                            tt = e->hp; /* STANDIN: copy through a named temp (+1 in-block node) */
                            dmg = tt;
                            g_item_charges[((struct IT *)g_item_types)[wpn].sub]--;
                        }
                    } else dmg = FUN_0002c328(2, 8, 6, 0);
                } else if (0x14 == r && g_item_charges[((struct IT *)g_item_types)[wpn].sub]) {
                    g_item_charges[((struct IT *)g_item_types)[wpn].sub]--;
                    dmg *= 3;
                }
            } else dmg = combat_apply_resistance(dmg, m, wpn);
            combat_damage_monster(e, m, t, dmg, 0);
            if (0x7f == wpn) M000719f3_iO[who * 0x92] = dmg;
            goto timing;
        }
        sprintf(g_text_buf, g_fmt_member_misses, M000718e0_iO + who * 0x248, e->kind * 0x45 + g_monster_types);
        hud_msg_post(g_text_buf);
    }
    snd_sfx_queue(g_snd_base_world + 9, 0xff, 1, 1);
timing:
    if (wpn == -1 || (0x7e <= wpn && wpn <= 0x86)) delay = 0x12;
    else delay = ((struct IT *)g_item_types)[wpn].speed * 9;
    if (0x1000010 & M00071a12_dx[who * 0x92]) delay /= 2;
    if (r) {
        *(int *)((char *)g_member0_ready_time + hand * 4 + who * 0x248) = clock_game_ticks() + delay / 2;
        *(int *)((char *)g_member0_last_damage + hand * 4 + who * 0x248) = dmg;
    }
    hud_set_hand_cooldown(who, hand, 0, delay);
    return r;
}

#undef M00064d80_ay
#undef M000718e0_iO
#undef M00071913_a2
#undef M0007191f_dW
#undef M000719f3_iO
#undef M00071a12_dx
#undef ENT

/* ---- module data _DATA 000567dc-00056cd8 (docs/data/dataown.CODE2.csv: inferred (ref; some shared)), generated by tools/data2c.py */
char *g_fmt_loses_level = "%s loses a level.";
char *g_fmt_monster_misses = "%s swings and misses.";
char *g_fmt_gains_level = "%s gains a level.";
char *g_fmt_member_misses = "%s swings at %s and misses.";
unsigned char g_item_charges[14] = { 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc };
signed char g_con_hp_bonus[39] = {
    0xc, -3, -2, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    2, 3, 4, 5, -3, -2, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 2, 2, 2, 2
};
signed char g_class_hit_die[6] = { 10, 10, 10, 8, 4, 6 };
unsigned char g_thac0_table = 1;
unsigned char g_thac0_table_div0 = 1;
unsigned char g_thac0_table_rest[9] = { 1, 1, 1, 1, 2, 3, 1, 3, 1 };   /* no name in the sources */
signed char g_str_hit_adj[25] = { 2, -5, -3, -3, -2, -2, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 3, 3, 4, 4, 5, 6 };
signed char g_str_dmg_adj[51] = {
    7, -4, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 2, 7, 8, 9, 10, 0xb, 0xc, 0xe, -3, -2, -2, -1, -1, -1,
    0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 5, 6, 6,
    6, 7, 7
};
unsigned char g_monster_target_by_dir[10] = { 5, 0, 5, 0, 5, 1, 5, 1 };
int g_save_death_table = 0x10;
unsigned char g_save_death_table_rest[548] = { 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
int g_save_spell_table = 0x13;
unsigned char g_save_spell_table_rest[548] = { 0x11, 0, 0, 0, 0x11, 0, 0, 0, 0x10, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 0x13, 0, 0, 0, 0x11, 0, 0, 0, 0x11, 0, 0, 0, 0x10, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 0x13, 0, 0, 0, 0x11, 0, 0, 0, 0x11, 0, 0, 0, 0x10, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0 };   /* no name in the sources */
/* ---- end of module data _DATA */
