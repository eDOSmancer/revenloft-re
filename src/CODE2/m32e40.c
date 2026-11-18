#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char g_spell_list_tail[6095];
char g_spell_list[33];
/* BSS end */
/* Module: party_class_level, missile_step, hud_draw_caster_icon, spellpanel_draw, spellpanel_build_list, spellpanel_toggle, spellpanel_click,
   member_give_item, thrown_item_step, thrown_item_launch, thrown_item_throw */
/* ---- from build/var/mod/parts/p32e40.c */
/* party_class_level @ 00032e40: level of a character in a given class (three class slots) */
#include "chars.h"
 
int party_class_level(int cls, int i)
{
    if (CH_CLASS_S(i) == cls) return CH_LVLIDX(i);
    if (g_party[i].cls[1] == cls) return g_party[i].level[1];
    if (g_party[i].cls[2] == cls) return g_party[i].level[2];
    return 1;
}

/* ---- from build/var/mod/parts/p32e90.c */
/* missile_step @ 00032e90: move a projectile one step */
#include "world.h"
struct PRJ { int row, col, dir; short s; short pad; int pad2; unsigned short unk_bit0 : 1, mode : 2, rest : 13; };
extern void move_step_vector(int *, int *, int, int), missile_hit_party(struct PRJ *, int), missile_play_sound(struct PRJ *); extern short move_can_stand_at(int, int, int); extern int missile_hit_monsters(struct PRJ *, int);

void missile_step(struct PRJ *p, int flag)
{
    int db, da; short t;
    move_step_vector(&da, &db, 0xc000, p->dir);
    p->row += db;
    t = ((short *)p)[1] * B00075618_b1.width;
    p->col += da;
    p->s = t + ((short *)p)[3];
    if (move_can_stand_at(p->row, p->col, 0x190) == 0) {
        if (flag) missile_hit_party(p, 1);
        p->mode = missile_hit_monsters(p, 1) == 0;
        if (flag) p->mode = 1;
        missile_play_sound(p);
    }
}

/* ---- from build/var/mod/parts/p32f40.c */
/* hud_draw_caster_icon @ 00032f40: draw the class icon of party member i on the status bar in palette row c (the x position goes through a local) */
#include "chars.h"
extern void gfx_draw_res_remap(int, int, int, int, int, void *);
#define g_member0_flags (g_party[0].status)
 extern unsigned char g_status_tint_0_2[]; extern int g_res_base_hud, g_palette_set;
#define CB(i) (g_party[i].caster)
void hud_draw_caster_icon(int i, int c)
{
    int r = -1, x;
    if (!(*(unsigned short *)((char *)&g_member0_flags + i * 0x248) & 0x8000)) {
        if (CB(i) == 1) r = 1;
        if (CB(i) == 2) r = 0;
        if (CB(i) == 3) r = 2;
        if (CB(i) == 4) r = 3;
        if (r != -1) {
            x = (i % 2) * 53 + (i / 2) * 211;
            gfx_draw_res_remap(r, 0x113, x + 0x15, g_res_base_hud + 0x1f + g_palette_set, 0, g_status_tint_0_2 + (c << 8));
        }
    }
}

#undef CB
/* ---- from build/var/mod/parts/p33024.c */
extern void hud_draw_caster_icon(int i, int c); /* module prototype */
/* spellpanel_draw @ 00033024: draw the spell list panel of side s (0 top, 1 bottom): caster portrait, class icon, six visible entries from the scroll position */
extern void gfx_draw_resource_picture(int, int, int, int), gfx_draw_res(int, int, int, int, int), text_set_colour(unsigned char *), text_draw_at(int, int, char *, int), gfx_page_copy_region(int, int, int, int, int);
extern int party_status_icon(int);
extern int g_spellpanel_member[], g_spellpanel_count[], g_spellpanel_busy_until[], g_res_base_hud, g_palette_set, g_draw_page;
#define g_member0_spell_level ((unsigned char *)((char *)&g_party + 303)) /* STANDIN: view, g_party + 0x12f */
#define g_member0_spell_top ((unsigned char *)((char *)&g_party + 304)) /* STANDIN: view, g_party + 0x130 */
extern unsigned char g_status_tint_0_2[], g_status_tint_3[], g_spell_list_tail[6095], g_spellpanel_open[]; extern char g_spell_list[33];
void spellpanel_draw(int s, int flip)
{
    int a, b, who, c, top, k;
    if (!s) {
        a = 0x136;
        b = 2;
    } else {
        a = 0x136;
        b = 0xd5;
    }
    who = g_spellpanel_member[s];
    c = g_member0_spell_level[who * 0x248];
    top = g_member0_spell_top[who * 0x248];
    hud_draw_caster_icon(who, 4);
    who ^= 1;
    hud_draw_caster_icon(who, party_status_icon(who));
    gfx_draw_resource_picture(a, b, g_res_base_hud + 0x15 + g_palette_set, 0);
    gfx_draw_res(c, a + 3, c * 16 + (b + 8), g_res_base_hud + 0x1a + g_palette_set, 0);
    a += 0x11;
    for (k = 0; k < 6; k++) {
        if (top + k == g_spellpanel_count[s]) break;
        if (g_spellpanel_busy_until[s]) text_set_colour(g_status_tint_0_2);
        else if (!g_spell_list_tail[(top + k) * 0x22 + s * 0xbf4]) text_set_colour(g_status_tint_3);
        text_draw_at(a, b + 10, g_spell_list + s * 0xbf4 + (top + k) * 0x22, 1);
        a += 0xb;
        text_set_colour(0);
    }
    if (flip) gfx_page_copy_region(g_draw_page, 0x113, b, 0x78, 0x70);
    g_spellpanel_open[s] = 1;
}

/* ---- from build/var/mod/parts/p331c0.c */
#define g_spell_list ((struct SP (*)[90])g_spell_list)
/* spellpanel_build_list: build side m/2's spell list from member m's memorised spells of level lvl (mage then priest, one entry per memorised copy) */
extern int party_wears_body_armour(int), item_is_elven_chain(int);
extern void res_string_get(char *, int);
extern int g_spellpanel_count[];
#define g_member0_race ((unsigned char *)((char *)&g_party + 20)) /* STANDIN: view, g_party + 0x14 */

/* local MEM: struct spell_cell */
#define g_member0_mage_spells ((struct spell_cell *)((char *)&g_party + 106)) /* STANDIN: view, g_party + 0x6a */
#define g_member0_priest_spells ((struct spell_cell *)((char *)&g_party + 186)) /* STANDIN: view, g_party + 0xba */

#define g_member0_armour ((short *)((char *)&g_party + 96)) /* STANDIN: view, g_party + 0x60 */

struct SP { char name[0x1e]; unsigned char lvl, k, who, prs; };

void spellpanel_build_list(int m, int lvl)
{
    int k, tt, n, sh, ok, s; /* STANDIN: declaration order (k, n first; tt / sh placed): RoughSortTemps chain and frame-slot order */
    s = m / 2;
    g_spellpanel_count[s] = 0;
    ok = 1;
    if (party_wears_body_armour(m)) {
        tt = g_member0_race[m * 0x248]; /* STANDIN: race byte through the named temp tt (a no-conflict rough-sort entry) */
        if (tt != 5 || !item_is_elven_chain(sh = *(short *)((char *)g_member0_armour + m * 0x248))) ok = 0; /* STANDIN: argument through the named temp sh (a second rough-sort entry: id inductions / pushed-id copies get the original slots) */
    }
    for (k = 0; k < 10; k++) {
        if (ok && (n = g_member0_mage_spells[m * 0x248 + lvl * 10 + k].memorised) != 0xf) {
            for (n = g_member0_mage_spells[m * 0x248 + lvl * 10 + k].left; n; n--) {
                res_string_get(g_spell_list[s][g_spellpanel_count[s]].name, lvl * 10 + 0x42 + k);
                g_spell_list[s][g_spellpanel_count[s]].prs = 0;
                g_spell_list[s][g_spellpanel_count[s]].lvl = lvl;
                g_spell_list[s][g_spellpanel_count[s]].k = k;
                g_spell_list[s][g_spellpanel_count[s]].who = m;
                g_spellpanel_count[s]++;
            }
        }
        if ((n = g_member0_priest_spells[m * 0x248 + lvl * 10 + k].memorised) != 0xf) {
            for (n = g_member0_priest_spells[m * 0x248 + lvl * 10 + k].left; n; n--) {
                res_string_get(g_spell_list[s][g_spellpanel_count[s]].name, lvl * 10 + 0x92 + k);
                g_spell_list[s][g_spellpanel_count[s]].prs = 1;
                g_spell_list[s][g_spellpanel_count[s]].lvl = lvl;
                g_spell_list[s][g_spellpanel_count[s]].k = k;
                g_spell_list[s][g_spellpanel_count[s]].who = m;
                g_spellpanel_count[s]++;
            }
        }
    }
}

#undef g_spell_list
/* ---- from build/var/mod/parts/p333a8.c */
extern void spellpanel_build_list(int m, int lvl); /* module prototype */
/* spellpanel_toggle @ 000333a8 */
#include "chars.h"

extern unsigned char g_spellpanel_open[], g_portrait_dirty[], g_portrait_dirty_1[]; extern int g_spellpanel_member[], g_spellpanel_busy_until[];
void spellpanel_toggle(int i)
{
    int h = i / 2;
    if (*(unsigned short *)(CHAR_REC(i) + 0x10) < 0x4000 && *(unsigned char *)(CHAR_REC(i) + 0x131)) {
        if (g_spellpanel_open[h] && i == g_spellpanel_member[h]) {
            g_portrait_dirty[h * 2] = 1;
            g_spellpanel_open[h] = 0;
            g_portrait_dirty_1[h * 2] = 1;
            return;
        }
        g_spellpanel_member[h] = i;
        g_spellpanel_busy_until[h] = 0;
        spellpanel_build_list(i, *(unsigned char *)(CHAR_REC(i) + 0x12f));
        g_spellpanel_open[h] = 2;
    }
}

/* ---- from build/var/mod/parts/p33438.c */
extern void spellpanel_build_list(int m, int lvl); /* module prototype */
/* MATCH round 65 lane AV (-3s -ox -oe -oa -ot -w0, real 10.0a): 939/939. All remaining differences were pass-1 sort ties, moved with
   the copy-out-and-back lever (`c = v; v = c;` adds one use + one def = savings +4, the moves vanish after allocation) on named
   values: b (x2), the index sums / idx of the four spell arms, the new y value in the x arm. Note: y must stay in memory - its
   ECX candidate is only "too greedy" while the x-arm division result is allocated ahead of it. */
#include <string.h>
#include <stdio.h>
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
#define g_spell_list ((struct spellpanel_line (*)[90])g_spell_list)


extern int g_spellpanel_member[], g_spellpanel_count[], g_spellpanel_busy_until[];
extern unsigned char g_spellpanel_open[];
extern char g_text_buf[], *g_spell_msg_casts, *g_spell_msg_fails, *g_spell_msg_aborted;
extern int spell_cast(int, int), clock_game_ticks(void);
extern void res_string_get(char *, int), hud_msg_post(char *);

void spellpanel_click(int s, int x, int y)
{
    int sp, top, b, n, r; /* STANDIN: declaration order (one of 5 of 120 that give the size: y stays in memory) */
    struct spellpanel_line *e;
    if (!s) b = 2;
    else b = 0xd5;
    { int c; c = b; b = c; c = b; b = c; } /* STANDIN: b copied out and back twice: savings 10 -> 18, b sorts ahead of the s*4 temp (EDI) and stays ahead when other ties move */
    if (M000718e0_iO[g_spellpanel_member[s]].status >= 0x4000) return;
    if (g_spellpanel_busy_until[s]) return;
    top = M000718e0_iO[g_spellpanel_member[s]].spell_first_shown;
    if (b <= y && b + 6 >= y) {
        if (x <= 0x15f) {
            if (top > 0) {
                g_spellpanel_open[s] = 2;
                M000718e0_iO[g_spellpanel_member[s]].spell_first_shown -= 6;
            }
        } else if (top + 6 < g_spellpanel_count[s]) {
            g_spellpanel_open[s] = 2;
            M000718e0_iO[g_spellpanel_member[s]].spell_first_shown += 6;
        }
        return;
    }
    if (x >= 0x136 && x <= 0x146) {
        { int c, t; t = (y - (b + 10)) / 16; c = t; t = c; y = t; } /* STANDIN: new y through t, copied out and back: the division result sorts ahead of the record offset (eax; push eax) and y stays in memory */
        M000718e0_iO[g_spellpanel_member[s]].spell_first_shown = 0;
        M000718e0_iO[g_spellpanel_member[s]].spell_level_shown = y;
        spellpanel_build_list(g_spellpanel_member[s], y);
        g_spellpanel_open[s] = 2;
        return;
    }
    n = (x - 0x147) / 11;
    n += top;
    if (n >= g_spellpanel_count[s]) return;
    e = (struct spellpanel_line *)(n * 0x22); /* STANDIN: n * 0x22 formed first in e's register (original: mov edi,eax; shl edi,4; ...); = &g_spell_list[s][n] */
    e = (struct spellpanel_line *)((char *)e + (int)g_spell_list[s]); /* STANDIN: row base added second (add eax,base; add edi,eax) */
    sp = e->level * 10; sp += e->slot; sp += e->kind * 0x50; /* STANDIN: three statements: lvl * 10 formed in sp's register (esi) */
    r = spell_cast(sp, g_spellpanel_member[s]);
    if (r == 1) {
        if (e->kind == 0) { int o, i, c; o = e->member * 0x248 + e->level * 10; i = e->slot; c = i; i = c; (&M000718e0_iO[0].mage_spell[0][0])[o + i].left--; } /* STANDIN: = mage[lvl][idx]; index sum named, idx copied out and back (r==1 mage tie) */
        else { int o, i, c; o = e->member * 0x248 + e->level * 10; c = o; o = c; c = o; o = c; c = o; o = c; i = e->slot; c = i; i = c; c = i; i = c; (&M000718e0_iO[0].priest_spell[0][0])[o + i].left--; } /* STANDIN: = priest[lvl][idx]; sum copied out and back 3x, idx 2x: raises this arm so the second s*4 (lea edx,[ebx*4] at 0x33556) sorts ahead of the 12*s row-base copy, sum eax / idx edx */
        spellpanel_build_list(e->member, e->level);
        sprintf(g_text_buf, g_spell_msg_casts, M000718e0_iO[e->member].name);
        res_string_get(g_text_buf + strlen(g_text_buf), sp + 0x42);
        hud_msg_post(g_text_buf);
    } else if (r == 0) {
        hud_msg_post(g_spell_msg_fails);
        if (e->kind == 0) { int o, c; o = e->member * 0x248 + e->level * 10; c = o; o = c; (&M000718e0_iO[0].mage_spell[0][0])[o + e->slot].left--; } /* STANDIN: = mage[lvl][idx]; index sum named, copied out and back (savings +4: r==0 mage sum in eax) */
        else { int o, i, c; o = e->member * 0x248 + e->level * 10; i = e->slot; c = i; i = c; (&M000718e0_iO[0].priest_spell[0][0])[o + i].left--; } /* STANDIN: = priest[lvl][idx]; same spelling (tail tie) */
        spellpanel_build_list(e->member, e->level);
    } else if (r == -2) {
        spellpanel_build_list(e->member, e->level);
        sprintf(g_text_buf, g_spell_msg_casts, M000718e0_iO[e->member].name);
        res_string_get(g_text_buf + strlen(g_text_buf), sp + 0x42);
        hud_msg_post(g_text_buf);
    } else {
        hud_msg_post(g_spell_msg_aborted);
    }
    g_spellpanel_busy_until[s] = clock_game_ticks() + 0x40;
    g_spellpanel_open[s] = 2;
}

#undef M000718e0_iO
#undef g_spell_list
/* ---- from build/var/mod/parts/p337e4.c */
/* member_give_item @ 000337e4: put an item into the first free pack slot (or a hand) of party member i */
#include "chars.h"
extern void party_set_slot_identified(int, int, int), floor_item_drop(int, int, int, int, int, int, int);
extern int g_party_x, g_party_y;
#define SLOT(i,k) (*(short *)(CHAR_REC(i) + 0x40 + (k) * 2))
#define EQUIP(i,k) (*(short *)(CHAR_REC(i) + 0x5c + (k) * 2))
void member_give_item(int item, int b, int i)
{
    int k, slot = -1;
    if (EQUIP(i, 0) == -1) slot = 0xe;
    else if (EQUIP(i, 1) == -1) slot = 0xf;
    else {
        for (k = 0; k < 12; k++) if (SLOT(i, k) == -1) { slot = k; break; }
    }
    if (slot != -1) {
        SLOT(i, slot) = item;
        party_set_slot_identified(i, slot, b);
    } else floor_item_drop(0x80, item, b, g_party_x, g_party_y, 1, 0);
}

#undef SLOT
#undef EQUIP
/* ---- from build/var/mod/parts/p3388c.c */
extern void member_give_item(int item, int b, int i); /* module prototype */
/* MATCH (round 27): alone and in module 0x32e40. The original reloads p->type before the 0x5a compare: the two compares convert p->type to different types (0x5aU unsigned, 0x58 int), so the cg CSE does not share the CONVERT (the 0x59/0x57 pair, both int, shares it). Earlier: 2 lines in module 0x32e40 (was 4): p->timer * g_member0_abilities[...] in this operand order gives the original load order of the multiply. Left: the reload of p->type between the 0x58 and 0x5a compares (ours CSEs it; the 0x59/0x57 test later shares the load in both). Tried this round: (type == 0x58 && hit || type == 0x5a && hit) && st == 1 (3 lines, +7 bytes), the fully written-out disjunction (7 lines). Earlier: NEAR MISS 677/681, 8 lines under the module flags -3s -ox -oe -oa -ot (2026-11-10): returns int, as the callers' code needs (thrown_item_launch compares the result with cmp eax,1, no cwde; with the short definition the module's one prototype made it sign-extend), and the st branch ends in an else instead of an inner return (the int version with the inner return added a mov edx,esi copy). Left: the original reloads p->type (movzx eax,[ebx+0xe]) between the 0x58 and 0x5a compares; here the load is shared (everything after is the 4-byte shift). Q1: no call between the two compares. Q2: the original's first load does not reach the second compare. Q3/Q4: n/a (no register differs). Tried 2026-11-10 (5): int return (16 lines, extra copy), int + else (8), short r (17), type as a 16-bit bitfield (37). Earlier: goto, split ifs, a volatile second read, a repeated condition, ((short *)p)[7] for the second compare (6 lines, movsx, other schedule), unsigned-short spellings, a copy q = p, two && groups (+19), a ?: form (+39). */
#include "world.h"
#define M00071913_a2 ((unsigned char *)&g_member0_abilities)
#define missile_hit_monsters ((int (*)(struct O *, int))missile_hit_monsters)
#define missile_hit_party ((void (*)(struct O *, int))missile_hit_party)
struct O { int row, col, dir; short s; unsigned short type; short pad; short timer; unsigned short lo : 3, face : 3, mid : 3, busy : 1, side : 1, owner : 3, st : 2; };
extern void move_step_vector(int *, int *, int, int), party_break_invisibility(int), missile_launch(int, int, int, int, int);
extern short move_can_stand_at(int, int, int);


struct T { unsigned short wall : 6, rest : 10; };
extern struct T g_level_map[];
extern unsigned char g_portrait_dirty[];
int thrown_item_step(struct O *p, int flag)
{
    int db, da, r, hit, d;
    short t;
    r = 0;
    if (p->timer) {
        move_step_vector(&da, &db, 0xc000, p->dir);
        p->row += db;
        t = ((short *)p)[1] * B00075618_b1.width;
        p->col += da;
        p->s = t + ((short *)p)[3];
        if (move_can_stand_at(p->row, p->col, 0x190) == 0) {
            hit = 0;
            if (flag && p->type != 0x59 && p->type != 0x57) missile_hit_party(p, r);
            if (p->busy) {
                hit = missile_hit_monsters(p, 0) == 0;
                if (hit) {
                    party_break_invisibility(p->owner);
                    p->busy = 0;
                }
            }
            if (g_level_map[(unsigned short)p->s].wall) {
                p->row -= db;
                t = ((short *)p)[1] * B00075618_b1.width;
                p->col -= da;
                p->busy = 0;
                p->s = t + ((short *)p)[3];
            }
            if ((flag || hit) && p->type == 0x41) {
                r = 1;
                p->busy = 0;
                missile_launch(8, 0, -1, p->row, p->col);
            }
            if ((p->type == 0x58 || p->type == 0x5aU) && hit && p->st == 1) { /* TODO types: an unsigned constant (another CONVERT than 0x58's) keeps the original's reload of p->type */
                r = 1;
                p->st = 0;
            }
        }
        p->timer--;
    } else p->busy = 0;
    if ((p->type == 0x59 || p->type == 0x57) && !p->busy) {
        if (p->st) {
            d = (p->dir + 0xb4) % 0x168;
            p->dir = d;
            p->st = 0;
            d += 0x16;
            if (d >= 0x168) d -= 0x168;
            p->face = 8 - d / 0x2d;
            p->timer = 0x1e - ((unsigned char *)g_item_types)[p->type * 0x41 + 0x30] / 10 * 10;
            p->timer /= 2;
            if (p->timer < 0) p->timer = 0;
            p->timer = (p->timer * M00071913_a2[p->owner * 0x248] + 9) / 0x12;
            p->busy = 1;
        } else {
            member_give_item(p->type, p->side, p->owner);
            r = 1;
            g_portrait_dirty[p->owner] = 1;
        }
    }
    return r;
}

#undef M00071913_a2
#undef missile_hit_monsters
#undef missile_hit_party
/* ---- from build/var/mod/parts/p33b38.c */
extern int thrown_item_step(struct O *p, int flag); /* module prototype */
/* thrown_item_launch @ 00033b38: throw item it from (x, y) (16.16) in direction ang by party member who (-1: none): add a flying object and step it until it stops */
 
#include "world.h"
#define M000718e0_iO ((char *)&g_party)
#define M00071913_a2 ((unsigned char *)&g_member0_abilities)
void *memmove(void *, const void *, unsigned);
extern int move_point_near_party(unsigned, unsigned); extern void snd_sfx_queue(int, int, int, int);
extern struct FO g_floor_items[];
#define g_floor_item1 ((char *)((char *)&g_floor_items + 22)) /* STANDIN: view, g_floor_items + 0x16 */
    extern int g_snd_base_world;
struct FB { unsigned short lo : 3, d3 : 3, mid : 3, fly : 1, flag : 1, own : 3, top : 2; };
struct FO { int x, y, dir; short cell, item, z, pw; struct FB fb; };
extern struct FO g_floor_items[];
void thrown_item_launch(int it, int flag, int ang, int who, int x, int y)
{
    struct FO *e;
    if (B00075618_b1.n_floor_items == 300) {
        memmove(g_floor_items, g_floor_item1, 0x19b2);
        B00075618_b1.n_floor_items = 299;
    }
    e = (struct FO *)(B00075618_b1.n_floor_items * 0x16 + (int)g_floor_items);
    e->x = x;
    e->y = y;
    e->cell = (short)(((short *)&x)[1] * B00075618_b1.width) + ((short *)&y)[1];
    e->z = 0;
    e->dir = ang;
    e->fb.mid = 0;
    e->fb.flag = flag;
    e->item = it;
    e->fb.own = who;
    if (it == 0x59 || it == 0x57) e->fb.top = 1;
    else e->fb.top = 0;
    e->pw = 0x1e - *(unsigned char *)(((char *)g_item_types) + it * 0x41 + 0x30) / 10 * 10;
    e->pw /= 2;
    if (e->pw < 0) e->pw = 0;
    if (who != -1) e->pw = (e->pw * M00071913_a2[who * 0x248] + 9) / 0x12;
    if (*(unsigned char *)(((char *)g_item_types) + it * 0x41 + 0x2f) == 0xf || *(unsigned char *)(((char *)g_item_types) + it * 0x41 + 0x2f) == 0xd) e->pw = 0x7fff;
    B00075618_b1.n_floor_items++;
    ang += 0x16;
    e->fb.fly = 1;
    if (ang >= 0x168) ang -= 0x168;
    e->fb.d3 = 8 - ang / 0x2d;
    if ((it >= 0x24 && it <= 0x25) || (it >= 0xf4 && it <= 0xf7) || it == 0x2a || (it >= 0x100 && it <= 0x101) || it == 0x65 || it == 0x69 || *(unsigned char *)(((char *)g_item_types) + it * 0x41 + 0x2f) == 0xf)
        e->fb.d3 = (e->fb.d3 + 4) & 7;
    do {
        if (!move_point_near_party(e->x, e->y)) break;
        if (thrown_item_step(e, 0) == 1) {
            B00075618_b1.n_floor_items--;
            break;
        }
    } while (e->fb.fly);
    snd_sfx_queue(g_snd_base_world + 1, 0xff, 1, 3);
}

#undef M000718e0_iO
#undef M00071913_a2
/* ---- from build/var/mod/parts/p33d84.c */
extern void thrown_item_launch(int it, int flag, int ang, int who, int x, int y); /* module prototype */
/* thrown_item_throw @ 00033d84 */

extern int g_party_facing, g_party_x, g_party_y;
void thrown_item_throw(int a, int b, int dir, int d4)
{
    int d = g_party_facing - (dir - 0x80) / 3;
    if (d < 0) d += 360;
    if (d >= 360) d -= 360;
    thrown_item_launch(a, b, d, d4, g_party_y, g_party_x);
}

/* ---- module data _DATA 0005d89c-0005d8c0 (docs/data/dataown.CODE2.csv: certain (ref; some shared)), generated by tools/data2c.py */
char *g_spell_msg_casts = "%s CASTS ";
char *g_spell_msg_fails = "THE INCANTATION FAILS";
char *g_spell_msg_aborted = "THE SPELL IS ABORTED";
int g_spellpanel_member[1] = { 0 };
int g_spellpanel_member_1 = 0;   /* type from another module's declaration */
int g_spellpanel_count[2] = { 0 };
int g_spellpanel_busy_until[1] = { 0 };
unsigned g_spellpanel_busy_until_1 = 0;   /* type from another module's declaration */
/* ---- end of module data _DATA */
