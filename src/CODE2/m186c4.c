#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int g_ui_saved_panel_right;
int g_ui_saved_panel_left;
/* BSS end */
#include "codes.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spell.h"
#include "c2view.h"
#include "c2world.h"

/* Spells and missiles: timed effect expiry for party members, projectiles (launch, flight checks against monsters and the party, sounds),
   target picking with the mouse, and the spell effect functions with their dispatcher spell_cast.
   Main entry points: spell_cast, spell_effect_expire, party_expire_effects, missile_launch, missile_hit_monsters, missile_hit_party. */
#include "chars.h"
#define g_member0_hand0 (*(short *)((char *)&g_party + 92)) /* STANDIN: view, g_party + 0x5c */
#define g_member0_hand1 (*(short *)((char *)&g_party + 94)) /* STANDIN: view, g_party + 0x5e */
extern short g_spell_item_ids[];

/* The timed spell item effect `effect` (0..8, see g_spell_item_ids) of party member `member` has run out: takes the matching item
   out of whichever hand holds it (hud_clear_hand). */
void spell_item_expire(int member, int effect)
{
    if (g_party[member].inv[SLOT_HAND0] == g_spell_item_ids[effect]) hud_clear_hand(member, 0);
    if (g_party[member].inv[SLOT_HAND1] == g_spell_item_ids[effect]) hud_clear_hand(member, 1);
}

#include <string.h>
#include <stdio.h>
#define PARTY_BASE ((struct CHR *)&g_party)
#pragma pack(1)
struct CHR { char name[0x35]; unsigned char b35; char p36[0xed]; int strength_boost; unsigned char f127; char p128[0xa]; int effects; int dur[0x22]; int giant_strength_saved; char p1c2[0x28]; int absorb_extra; char p1ee[4]; int unk_1f2; char rest[0x52]; };
#pragma pack()
 extern char g_text_buf[], *g_effect_possessive_fmt, *g_effect_wears_off; extern unsigned char g_portrait_dirty; /* STANDIN: g_portrait_dirty (the four portrait-redraw flags) is declared as a scalar byte and indexed as (&g_portrait_dirty)[k]: under -oa a function that stores it only as a scalar (ui_hide_side_panels, ui_restore_side_panels, ...) gets its zero-savings memory node, one that takes its address gets none - as with the old per-file array / scalar declarations */
extern int g_light_boost, g_see_illusions_count; extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count;
extern void res_string_get(char *, int), hud_msg_post(char *), member_add_strength(int, int);
/* Timed effect bit `effect` (EFFECT_* bit number) of party member `member` ends: toggles the bit off, posts "<name>'s <effect>
   wears off.", clears its timer and undoes what it did: Light effects (1, 10) restore the lighting boost; 6 lowers the counter at
   +0x1f2; 11 clears the second absorption pool; 12 and 13 take back the strength and dexterity boosts; 17, 18, 20 and 25 lower
   the party-wide counters for see illusions, detect undead, detect magic and detect enemies (20 also refreshes the portraits);
   21 clears the party-wide effect bit 0x200000 on all four members; 23 takes back the giant strength bonus. */
void spell_effect_expire(int member, unsigned effect)
{
    PARTY_BASE[member].effects ^= 1 << effect;
    sprintf(g_text_buf, g_effect_possessive_fmt, PARTY_BASE[member].name);
    res_string_get(g_text_buf + strlen(g_text_buf), effect + 0x24c);
    strcat(g_text_buf, g_effect_wears_off);
    hud_msg_post(g_text_buf);
    (&g_portrait_dirty)[member] = 1;
    PARTY_BASE[member].dur[effect] = 0;
    switch (effect) {
    case 1:
    case 10:
        shade_set_boost(g_light_boost);
        break;
    case 6:
        PARTY_BASE[member].unk_1f2--;
        break;
    case 11:
        PARTY_BASE[member].absorb_extra = 0;
        break;
    case 12:
        member_add_strength(member, -PARTY_BASE[member].strength_boost);
        break;
    case 13:
        PARTY_BASE[member].b35 -= PARTY_BASE[member].f127;
        break;
    case 17:
        g_see_illusions_count--;
        break;
    case 18:
        g_detect_undead_count--;
        break;
    case 20:
        (&g_portrait_dirty)[0] = 1;
        (&g_portrait_dirty)[1] = 1;
        (&g_portrait_dirty)[2] = 1;
        (&g_portrait_dirty)[3] = 1;
        g_detect_magic_count--;
        break;
    case 21:
        (&g_portrait_dirty)[0] = 1;
        (&g_portrait_dirty)[1] = 1;
        (&g_portrait_dirty)[2] = 1;
        (&g_portrait_dirty)[3] = 1;
        PARTY_BASE[0].effects &= ~0x200000;
        PARTY_BASE[1].effects &= ~0x200000;
        PARTY_BASE[2].effects &= ~0x200000;
        PARTY_BASE[3].effects &= ~0x200000;
        break;
    case 23:
        member_add_strength(member, -PARTY_BASE[member].giant_strength_saved);
        break;
    case 25:
        g_detect_enemies_count--;
        break;
    }
}

#undef PARTY_BASE
#pragma pack()
#include "dice.h"
#define PARTY_BASE ((char *)&g_party)
extern int clock_game_ticks(void), member_base_strength(int); extern void member_add_strength(int, int);
#define g_member0_item_effects (*(int *)((char *)&g_party + 450)) /* STANDIN: view, g_party + 0x1c2 */
 extern int g_member0_item_timer0, g_member0_timer_1ee, g_member0_effect_timer0; 
#define CH(sym, k) (*(int *)((char *)&sym + (k) * MEMBER_SIZE))
#define CHJ(sym, k, j) (*(int *)((char *)&sym + (k) * MEMBER_SIZE + (j) * 4))
/* Called as game time passes: for every member who is not dead or gone, ends the spell item effects whose timers have run
   out (spell_item_expire), restores one point of drained strength when the strength drain timer has passed (and schedules the
   next recovery after 2d4 hours if still below the base value), and ends every timed effect whose end tick has passed
   (spell_effect_expire). */
void party_expire_effects(void)
{
    int now, member, effect, delay;
    now = clock_game_ticks();
    for (member = 0; member < 4; member++) {
        if (*(unsigned short *)(PARTY_BASE + member * MEMBER_SIZE + 0x10) >= 0x4000) continue;
        if ((*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + 0x1c2))) {
            for (effect = 0; effect < 9; effect++) {
                if ((*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + (effect) * 4 + 0x1c6)) && (*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + (effect) * 4 + 0x1c6)) <= now) {
                    (*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + 0x1c2)) ^= 1 << effect;
                    (&g_portrait_dirty)[member] = 1;
                    (*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + (effect) * 4 + 0x1c6)) = 0;
                    spell_item_expire(member, effect);
                }
            }
        }
        if ((*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + 0x1ee)) && (*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + 0x1ee)) <= now) {
            member_add_strength(member, 1);
            (*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + 0x1ee)) = 0;
            if (member_base_strength(member) != *(unsigned char *)(PARTY_BASE + member * MEMBER_SIZE + 0x32)) {
                delay = FUN_0002c328(2, 4, 0, 0) * 0x2a30;
                (*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + 0x1ee)) = clock_game_ticks() + delay;
            }
        }
        if ((*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + 0x132))) {
            for (effect = 0; effect < 0x1a; effect++) {
                if ((*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + (effect) * 4 + 0x136)) > 0 && (*(int *)(PARTY_BASE + (member) * MEMBER_SIZE + (effect) * 4 + 0x136)) <= now) spell_effect_expire(member, effect);
            }
        }
    }
}

#undef PARTY_BASE
#undef CH
#undef CHJ
#define CHR T3_CHR
#include <stdlib.h>
#include "world.h"
#define PARTY_BASE ((struct CHR *)&g_party)
union FX { int v; struct { unsigned short f; short i; } s; };
struct MS { int a, b, dir; unsigned short cell, type; short timer, w12; unsigned short unk_bit0 : 1, st : 2, face : 3, f6 : 4, unk_bit10 : 1, own : 3, b14 : 2; };
struct CELL { unsigned short lo : 6, seen : 1, rest : 9; };
struct CHR { char p0[0x132]; unsigned short st; char p134[0x16]; int f14a; char p14e[0xc]; int f15a; char rest[0xea]; };
extern struct MS g_missiles[]; extern struct CELL g_level_map[]; 
extern int g_missile_count, g_party_x, g_party_y, g_snd_base_combat; extern unsigned char g_world_active, g_portrait_dirty; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
extern void snd_sfx_queue(char *, int, int, int), missile_step(struct MS *, int);

/* Launches a missile of type `type` (0..8, see g_missile_dice) from position (row, col) (16.16 fixed point) heading `dir`
   degrees, fired by `caster` (0..3 a party member, 4 and up monsters or traps). Breaks the caster's Invisibility, fills the next free
   record of g_missiles (150 at most), plays the type's sound when the party can perceive it, and for types other than 8 steps
   the missile forward until it is clear of the caster; if it already hit something the view is redrawn once. For a party caster
   the member's casting state is cleared. */
void missile_launch(int type, int dir, int caster, union FX row, union FX col)
{
    int sfx_by_type[9] = { 27, 54, 43, 13, 29, 58, 56, 56, 27 }; struct MS *missile;
    party_break_invisibility(caster);
    if (g_missile_count < 0x96) {
        missile = &g_missiles[g_missile_count];
        missile->a = row.v;
        missile->b = col.v;
        missile->dir = dir;
        missile->cell = row.s.i * B00075618_b1.width + col.s.i;
        missile->type = type;
        missile->timer = 0;
        missile->f6 = 0;
        missile->own = caster;
        if (type == 8) missile->w12 = ((unsigned)rand() * 10 >> 15) + 0x14;
        g_missile_count++;
        missile->st = 0;
        if ((caster >= 0 && caster < 4) || g_level_map[missile->cell].seen || (abs(missile->a - g_party_y) < 10 && abs(missile->b - g_party_x) < 10))
            snd_sfx_queue((char *)(g_snd_base_combat + sfx_by_type[type]), 0xff, 0, 1);
        dir += 0x16;
        if (dir >= 0x168) dir -= 0x168;
        if (dir < 0) dir += 0x168;
        missile->face = 8 - dir / 0x2d;
        if (type != 8) {
            while (move_point_near_party(missile->a, missile->b)) {
                missile_step(missile, 0);
                if (missile->st) break;
            }
        }
        if (missile->st) {
            clock_state_push(0);
            dir = g_world_active;
            g_world_active = 0;
            view_render_frame();
            hud_draw_view_frame();
            gfx_present_page();
            g_world_active = dir;
            clock_state_pop();
        }
        if (caster >= 0 && caster < 4) {
            PARTY_BASE[caster].f14a = 0; PARTY_BASE[caster].f15a = 0; PARTY_BASE[caster].st &= 0xfddf; (&g_portrait_dirty)[caster] = 1;
        }
    }
}

#undef CHR
#undef PARTY_BASE
#define MISSILES_VIEW ((struct SP *)g_missiles)
void *memmove(void *, const void *, unsigned);
extern void sys_fatal(const char *);
extern char *g_missile_unload_error; extern int g_missile_count;
struct SP { char b[0x16]; }; 
/* Removes missile record `index` from g_missiles by shifting the later records down; a fatal error if the index is out of range. */
void missile_remove(int index)
{
    if (index >= g_missile_count) sys_fatal(g_missile_unload_error);
    memmove(&MISSILES_VIEW[index], &MISSILES_VIEW[index + 1], (g_missile_count - 1 - index) * 0x16);
    g_missile_count--;
}

#undef MISSILES_VIEW
#include "world.h"
struct PRJ { int row, col; short c8, ca; unsigned short cell, type; short timer, w12; unsigned short lo : 11, owner : 3, st : 2; };
extern struct monster g_monsters[100];  extern unsigned char *g_monster_types, g_missile_dice[];
#include "records.h"
#define PARTY_BASE ((struct party_member *)&g_party)

extern int FUN_0002c328(int, int, int, int), item_is_throwable(int); extern void combat_damage_monster(void *, unsigned char *, int, int, int);
#pragma aux FUN_0002c328 modify [ebx ecx edx];
/* Checks a missile or thrown object `p` against the monsters it overlaps (box of the monster's radius around its position). With
   f set it is a spell or arrow: types 0..6 skip monsters whose immunity bits cover the kind of attack, the others take damage
   rolled from g_missile_dice, multiplied by the caster's mage level when the dice say so (3x for owner 4). With f clear it is a
   thrown item: item 0x5a does its dice damage plus 20 points unless the monster is immune; other throwable items with damage
   dice do theirs (item 0x58 slays undead outright, ending the flight). Returns 0 when something was hit, else 1. */
int missile_hit_monsters(struct PRJ *p, int f)
{
    int hit; int d; int xlo; struct monster_type *t; int yhi; struct item_type *it; int xhi; int type; int mult; int r; unsigned char *dice; int ylo; int i; int c;
    r = 1;
    if (f) {
        dice = g_missile_dice + p->type * 4;
        c = p->owner;
        if (c == 4) mult = 3;
        else {
            if (CLASS_MAGE == PARTY_BASE[c].cls[0]) mult = PARTY_BASE[c].level[0];
            if (CLASS_MAGE == PARTY_BASE[c].cls[1]) mult = PARTY_BASE[c].level[1];
            if (PARTY_BASE[c].cls[2] == CLASS_MAGE) mult = PARTY_BASE[c].level[2];
        }
    }
    for (i = 0; i < B00075618_b1.n_monsters; i += 1) {
        if (g_monsters[i].dead) continue;
        yhi = g_monsters[i].col;
        xhi = g_monsters[i].row;
        ylo = yhi;
        xlo = xhi;
        type = g_monsters[i].type;
        t = &((struct monster_type *)g_monster_types)[type];
        if (type >= 0x22 && 0x50 != type) continue;
        d = t->radius;
        ylo -= d; yhi = yhi + d; xlo -= d; xhi = xhi + d;
        if ((unsigned)p->col < (unsigned)ylo || (unsigned)yhi < (unsigned)p->col || (unsigned)xlo > (unsigned)p->row || (unsigned)xhi < (unsigned)p->row) continue;
        if (f) {
            hit = 1;
            switch (p->type) {
            case 0: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 0x21) hit = 0; break;
            case 1: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 3) hit = 0; break;
            case 2: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 9) hit = 0; break;
            case 3: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 9) hit = 0; break;
            case 4: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 0x21) hit = 0; break;
            case 5: case 6: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 1) hit = 0; break;
            }
            if (hit) {
                d = FUN_0002c328(dice[0], dice[1], dice[2], 0);
                if (dice[3]) d *= mult;
                combat_damage_monster(&g_monsters[i], (unsigned char *)t, i, d, 0);
            }
            r = 0;
        } else {
            it = &ITEMS[p->type];
            r = 0;
            if (p->type == 0x5a) {
                d = FUN_0002c328(it->dmg_dice, it->dmg_sides, it->dmg_add, 0);
                combat_damage_monster(&g_monsters[i], (unsigned char *)t, i, d, 1);
                if (!(((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 3)) combat_damage_monster(&g_monsters[i], (unsigned char *)t, i, 0x14, 0);
                p->st = 1;
            } else if (item_is_throwable(p->type) && it->dmg_dice) {
                d = FUN_0002c328(it->dmg_dice, it->dmg_sides, it->dmg_add, it->enchantment);
                { int cq; cq = d; d = cq; } /* STANDIN: copy out and back, +savings on the roll web d so the p->type reload wins the 802 tie (EAX/EDX as in the original) */
                if (p->type == 0x58 && (((struct monster_type *)g_monster_types)[g_monsters[i].type].flags & 0x20)) {
                    p->st = 1;
                    d = g_monsters[i].hp;
                }
                combat_damage_monster(&g_monsters[i], (unsigned char *)t, i, d, 1);
            }
        }
    }
    return r;
}

#undef PARTY_BASE

#define CHR T6_CHR
#define MS T6_MS
#include "world.h"
struct MS { unsigned a, b; int dir; unsigned short cell, type; short timer, w12; unsigned short unk_bit0 : 1, st : 2, face : 3, fr : 3, hit : 1, unk_bit10 : 1, own : 3, b14 : 2; };
struct DICE { unsigned char n, s, a, mul; };
struct CHR { char p0[0x10]; unsigned short st; char p12[3]; signed char cls[3]; char p18[8]; short lvl[3]; char p26[0x16]; short mem[0x7c]; };

#include "dice.h"
#define g_missile_dice ((struct DICE *)g_missile_dice)
#define PARTY_BASE ((char *)&g_party)
#define PARTY_X_UNSIGNED ((unsigned )g_party_x)
#define PARTY_Y_UNSIGNED ((unsigned )g_party_y)
extern int party_find_npc(char *), party_wears_ring(int, int), combat_saving_throw_spell(int, int); extern void combat_damage_member(int, int);
#define CH(i) ((struct CHR *)(PARTY_BASE + (i) * MEMBER_SIZE))
#undef g_missile_dice
#undef PARTY_BASE
#define g_member0_effects_hi (*(int *)((char *)&g_party + 308)) /* STANDIN: view, g_party + 0x134 */
#define g_member0_flags (*(unsigned short (*)[])((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */

#define PARTY_BASE ((struct party_member *)&g_party)
/* Checks a missile `p` against the party: the missile must be within 0x8fa0 (16.16 units) of the party on both axes. For every
   member who can act (except Vladislav) a spell missile (f set) rolls its dice, multiplied by the caster's mage level when the
   dice say so; fire-type missiles (0, 1) are halved by a fire ward, ring 0x44 or item 0x67 in hand (a bonus of 2 on the saving
   throw and a smaller die); a successful saving throw halves the damage. A thrown object (f clear) rolls the item's damage dice
   (1d2 without) and ends its flight. */
void missile_hit_party(struct MS *p, int f)
{
    unsigned char *dice; int off; int c, mult, k, d, w;
    unsigned xlo, xhi, yhi, ylo;
    xlo = xhi = PARTY_X_UNSIGNED;
    ylo = yhi = PARTY_Y_UNSIGNED;
    if (f) {
        c = p->type;
        dice = g_missile_dice + c * 4;
        c = p->own;
        if (c == 4) mult = 3;
        else if (c == 7) mult = 5;
        else {
            if (PARTY_BASE[c].cls[0] == CLASS_MAGE) mult = PARTY_BASE[c].level[0];
            if (PARTY_BASE[c].cls[1] == CLASS_MAGE) mult = PARTY_BASE[c].level[1];
            if (PARTY_BASE[c].cls[2] == CLASS_MAGE) mult = PARTY_BASE[c].level[2];
        }
    } else if (p->type == 0x59 || p->type == 0x57) {
        p->hit = 0;
        return;
    }
    xlo -= 0x8fa0;
    ylo -= 0x8fa0;
    xhi += 0x8fa0;
    yhi += 0x8fa0;
    if (p->b < xlo || xhi < p->b || p->a < ylo || yhi < p->a) return;
    for (k = 0, off = 0; k < 4; k++, off += MEMBER_SIZE) {
        if (*(unsigned short *)((char *)&g_member0_flags + off) & 0xf240) continue;
        if (party_find_npc("VLADISLAV") == k) continue;
        if (f) {
            w = 0;
            d = FUN_0002c328(dice[0], dice[1], dice[2], 0);
            if (dice[3]) d = mult * d;
            if (p->type == 0) {
                if (party_wears_ring(k, 0x44) || (*(int *)((char *)&g_member0_effects_hi + off) & 8)) {
                    d = mult * FUN_0002c328(dice[0], dice[1] - 2, dice[2], 0);
                    w = 2;
                } else w = 0;
            } else if (p->type == 1) {
                if (*(short *)((char *)&g_member0_hand0 + off) == 0x67 || *(short *)((char *)&g_member0_hand1 + off) == 0x67) {
                    d = mult * FUN_0002c328(dice[0], dice[1] - 2, dice[2], 0);
                    w = 2;
                } else w = 0;
            }
            if (combat_saving_throw_spell(k, w)) d /= 2;
            if (d) combat_damage_member(k, d);
        } else {
            if (ITEMS[p->type].dmg_dice) d = FUN_0002c328(ITEMS[p->type].dmg_dice, ITEMS[p->type].dmg_sides, ITEMS[p->type].dmg_add, 0);
            else d = FUN_0002c328(1, 2, 0, 0);
            combat_damage_member(k, d);
            p->hit = 0;
        }
    }
}

#undef CHR
#undef g_missile_dice
#undef PARTY_BASE
#undef PARTY_X_UNSIGNED
#undef PARTY_Y_UNSIGNED
#undef MS
#undef CH
int abs(int);
#pragma intrinsic(abs)
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */

/* Plays the sound of missile `m` by type (0 fire, 1, 4, 6 have sounds), unless it was fired by a monster at a cell the party cannot
   see and the missile is 10 or more cells away. */
void missile_play_sound(struct MS *m)
{
    int dy, dx, snd, d;
    { extern int g_view_param_a; int d; d = g_view_param_a; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes the party cell words 0x755d2 / 0x755d6 had as globals of their own (they are views of the position ints) */

    d = ((short *)&m->a)[1] - ((short *)&g_party_y)[1]; /* STANDIN: one reused difference local d for both abs() arguments: one conflict node fewer (21 -> 20), decides the savings-6 / dx operand ties */
    dy = abs(d);
    d = ((short *)&m->b)[1] - g_party_col; /* STANDIN: second use of the reused difference local d (see above) */
    dx = abs(d);
    snd = -1;
    switch (m->type) {
    case 0: snd = 0x1c; break;
    case 1: snd = 0x37; break;
    case 4: snd = 0x1e; break;
    case 6: snd = 0x39; break;
    }
    if (m->own >= 4 && !g_level_map[m->cell].seen && (dy >= 10 || dx >= 10)) return;
    if (snd != -1) snd_sfx_queue((char *)(g_snd_base_combat + snd), 0xff, 1, 1);
}

extern void hud_msg_post(char *), hud_msg_draw(void), gfx_page_show_back(void), hud_msg_expire(void), ui_click_flush(void); extern int mouse_poll_buttons(void);
extern unsigned char g_opt_step_movement; extern char *g_cast_where_prompt; extern short g_mouse, g_mouse_col; extern int g_party_facing;
/* Asks the player for a direction: with step movement off, posts the prompt and waits for a click inside the view (x 4..0x103,
   y 0x20..0x11f); mode 1 returns a bearing in degrees (the facing offset by the click column, 0..359), mode 0 the click column.
   With step movement on, returns the party facing (mode 1) or 0x80 (mode 0) without asking. */
int spell_pick_direction(int mode)
{
    int x, y, r;
    if (g_opt_step_movement == 0) {
        hud_msg_post(g_cast_where_prompt);
        hud_msg_draw();
        gfx_page_show_back();
        do {
            while (mouse_poll_buttons()) ;
            while (!mouse_poll_buttons()) ;
            x = g_mouse;
            y = g_mouse_col;
        } while (x < 4 || x >= 0x104 || y < 0x20 || y >= 0x120);
        if (mode) {
            r = g_party_facing - (y - 0xa0) / 3;
            if (r < 0) r += 360;
            if (r >= 360) r -= 360;
        } else r = y - 0x20;
        hud_msg_expire();
        ui_click_flush();
    } else if (mode) r = g_party_facing;
    else r = 0x80;
    return r;
}

extern int view_sprite_screen_box(void *, int);
extern unsigned short g_view_draw_list;
#define g_draw_list0_order (*(unsigned short *)((char *)&g_view_draw_list + 10)) /* STANDIN: a name of its own in the original image, 10 bytes into g_view_draw_list */
extern int g_draw_page; extern unsigned short g_view_draw_count[], g_view_draw_list;
extern struct monster g_monsters[100];
#define BTN(page, off) ((char *)&g_view_draw_list + (page) * 0x2260 + (off))
/* Finds the hostile monster drawn under the point (x, y) of the view: walks the previous frame's draw list from the last drawn entry
   backwards and returns the monster index of the first visible hostile whose screen box contains the point, or -1. */
int spell_monster_at_point(int x, int y)
{
    int n, k; char *b;
    for (n = g_view_draw_count[g_draw_page ^ 1] - 1; n >= 0; n--) {
        for (k = 0; k < g_view_draw_count[g_draw_page ^ 1]; k++) {
            if (*(unsigned short *)((char *)&g_draw_list0_order + (g_draw_page ^ 1) * 0x2260 + k * 0x16) == n) break;
        }
        b = BTN(g_draw_page ^ 1, k * 0x16);
        if (*(unsigned short *)(b + 8) == 0 && mon_type_is_hostile(g_monsters[*(unsigned short *)(b + 6)].type) && view_sprite_screen_box(b, 0)
            && x >= *(unsigned short *)(b + 0xe) && x < *(unsigned short *)(b + 0x10) && y >= *(unsigned short *)(b + 0x12) && y < *(unsigned short *)(b + 0x14))
            return *(unsigned short *)(b + 6);
    }
    return -1;
}

#undef BTN
#define MS T10_MS
extern void hud_msg_post(char *), gfx_page_show_back(void);

#define g_draw_list0_kind (*(short *)((char *)&g_view_draw_list + 8)) /* STANDIN: a name of its own in the original image, 8 bytes into g_view_draw_list */
extern int g_draw_page; extern unsigned short g_view_draw_count[];  struct MS { short x, y, b; };

/* Lets the player pick a visible monster with the mouse (the prompt is posted; Escape or the right button cancels). Returns the monster
   index, or -1 when none is visible or the choice was cancelled. */
int spell_pick_monster(void)
{
    int k, off, r, done, x, y;
    for (k = 0, off = 0; k <= g_view_draw_count[g_draw_page ^ 1]; off += 0x16, k++) {
        if (*(short *)((char *)&g_draw_list0_kind + (g_draw_page ^ 1) * 0x2260 + off) == 0) break;
    }
    if (k == g_view_draw_count[g_draw_page ^ 1]) {
        hud_msg_post(g_cast_no_monsters);
        hud_msg_draw();
        return -1;
    }
    hud_msg_post(g_cast_pick_monster);
    r = -1;
    done = 0;
    hud_msg_draw();
    gfx_page_show_back();
    do {
        while (mouse_poll_buttons()) {
            if (pf_key_peek() == 0x1b) { done = 1; break; }
        }
        if (done) break;
        while (!mouse_poll_buttons()) {
            if (pf_key_peek() == 0x1b) { done = 1; break; }
        }
        if (done) break;
        if ((*(struct MS *)&g_mouse).b & 2) break;
        x = (*(struct MS *)&g_mouse).x;
        y = (*(struct MS *)&g_mouse).y;
        if (x >= 4 && x < 0x104 && y >= 0x20 && y < 0x120) {
            r = spell_monster_at_point(x, y - 0x20);
            if (r != -1) break;
        }
    } while (r == -1);
    hud_msg_expire();
    ui_click_flush();
    return r;
}

#undef MS
#include "chars.h"

extern int g_party_x, g_party_y;
#define SLOT(i,k) (*(short *)(CHAR_REC(i) + 0x40 + (k) * 2))
/* Puts one of two items into the first free pack slot of member `i`: item `a` when flag is set (result 0), else item `b` (result 1);
   when the pack is full the chosen item is dropped on the floor at the party position (floor_item_drop with the matching parameter c or d). */
int party_give_item_or_drop(int a, int b, int c, int d, int flag, int i)
{
    int k, r;
    for (k = 0; k < 12; k++) {
        if (SLOT(i, k) == -1) {
            if (flag) { r = 0; SLOT(i, k) = a; }
            else { r = 1; SLOT(i, k) = b; }
            break;
        }
    }
    if (k == 12) {
        if (flag) { floor_item_drop(0x80, a, c, g_party_x, g_party_y, 1, 0); r = 0; }
        else { floor_item_drop(0x80, b, d, g_party_x, g_party_y, 1, 0); r = 1; }
    }
    return r;
}

#undef SLOT

extern struct open_container g_open_container[];
#define PARTY_BASE ((struct party_member *)&g_party)
/* Puts item `it` into the hands of member `i` (used by spells that conjure a weapon or shield): item 0x80 takes both hands, item 0xa5
   (a shield) goes into each hand that is free or holds ammunition, any other item into one hand. What the hands held is returned
   to the pack or dropped (party_give_item_or_drop); spell items (0x7e..0x86) in a hand block the spell. Redraws both hand boxes,
   plays sound `snd` when non-negative and, when `bit` is not -1, sets that item effect bit with a timer of a * b ticks in slot k.
   Returns 0 when the hands cannot take it. */
int spell_conjure_hand_item(int it, int i, int snd, int bit, int k, int a, int b)
{
    unsigned h1, h2; int c1, c2, ok2, w, ok1, ret, y, y2; /* STANDIN: y / y2 name the two redraw x values (tail allocation order); ok2 declared after c2 and ahead of w / ok1 (ids: the h2 / ok2 rough-sort tie at 11 goes to ok2, h1 stays first in the pass-1 tie at 22) */

    h1 = PARTY_BASE[i].inv[SLOT_HAND0];
    h2 = PARTY_BASE[i].inv[SLOT_HAND1];
    c1 = party_slot_identified(i, 0xe);
    c2 = party_slot_identified(i, 0xf);
    if (bit != -1 && (PARTY_BASE[i].item_effects & bit)) return 0;
    ret = 1;
    ok2 = 1;
    ok1 = 1;
    w = 0;
    if (h1 >= 0x7e && h1 <= 0x86) ok1 = 0;
    { int c; c = ok1; ok1 = c; } /* STANDIN: copy out and back: +4 savings for ok1 (ties w, sorted ahead), no code */
    if (h2 >= 0x7e && h2 <= 0x86) ok2 = 0;
    { int c; c = ok2; ok2 = c; } /* STANDIN: copy out and back: ok2 rough savings 9 -> 11 (ties h2 in the last RoughSortTemps; real 18 -> 22 ties h1 / h2, no code change) */
    if (!ok1 && !ok2) return 0;
    if (it == 0xa5) {
        if (!ok1 || h1 == -1) ok1 = 0; /* STANDIN: the test split around the block (the two ok1 = 0 blocks merge after allocation) */
        else {
            struct item_type *p, *c; unsigned o; /* STANDIN: block locals for the class test */
            o = h1 * sizeof(struct item_type); /* STANDIN: offset named so the pointer load starts after it */
            p = ITEMS; c = p; p = c; /* STANDIN: copy out and back: pointer load savings 8 -> 12, allocated before the sum (EAX) */
            if (((struct item_type *)((char *)p + o))->cls != ITEM_CLASS_BULLET || h1 == it) ok1 = 0; /* STANDIN: ITEMS[h1].cls through p / o */
        }
        if (!ok2 || h2 == -1 || ITEMS[h2].cls != ITEM_CLASS_BULLET || h2 == it) ok2 = 0;
    } else if (it == 0x80) {
        if (!ok1 || !ok2) return 0;
        if (ok1 && h1 != -1) party_give_item_or_drop(h1, h2, c1, c2, 1, i);
        if (ok2 && h2 != -1) party_give_item_or_drop(h1, h2, c1, c2, 0, i);
        w = 1;
    } else if (h1 == -1) w = 0;
    else if (h2 == -1) w = 1;
    else w = party_give_item_or_drop(h1, h2, c1, c2, ok1, i);
    if (w == 1) {
        g_open_container[i].kind = -1;
        g_open_container[i].type = -1;
        g_open_container[i].state = -1;
        g_open_container[i].item = -1;
    }
    if (it == 0x80) {
        PARTY_BASE[i].inv[SLOT_HAND0] = it;
        PARTY_BASE[i].inv[SLOT_HAND1] = it;
        party_set_slot_identified(i, 0xe, 0);
        party_set_slot_identified(i, 0xf, 0);
    } else if (it == 0xa5) {
        if (!ok1 && !ok2) ret = 0;
        else {
            if (ok1) {
                PARTY_BASE[i].inv[SLOT_HAND0] = it;
                party_set_slot_identified(i, 0xe, 0);
            }
            if (ok2) {
                PARTY_BASE[i].inv[SLOT_HAND1] = it;
                party_set_slot_identified(i, 0xf, 0);
            }
        }
    } else {
        PARTY_BASE[i].inv[SLOT_HAND0 + w] = it;
        party_set_slot_identified(i, w + 0xe, 0);
        ret = 1;
    }
    hud_draw_hand_button(i, w, -1);
    hud_draw_hand_button(i, w ^ 1, -1);
    if (snd >= 0) {
        snd_sfx_queue((char *)(g_snd_base_combat + snd), 0xff, 0, 1);
        snd_sfx_flush_queue();
    }
    y = w * 33 + 4 + i % 2 * 0x35 + i / 2 * 0xd3;
    gfx_page_copy_region(g_draw_page, 0x114, y, 0x20, 0x10);
    y2 = (w ^ 1) * 33 + 4 + i % 2 * 0x35 + i / 2 * 0xd3;
    gfx_page_copy_region(g_draw_page, 0x114, y2, 0x20, 0x10);
    if (bit != -1) {
        PARTY_BASE[i].item_effects |= bit;
        PARTY_BASE[i].item_timer[k] = a * b + clock_game_ticks();
    }
    return ret;
}

#undef PARTY_BASE
#define FX T13_FX
struct FX { int img, x, y; unsigned char n, fr[20]; };
extern void sys_wait_ticks(unsigned, int);
extern struct FX g_spell_fx_anims[]; extern unsigned char g_portrait_dirty;  extern int g_res_base_hud, g_draw_page; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
/* Plays the spell effect animation `fx` (g_spell_fx_anims) over the portrait of party member `who`, or over every member still
   standing when `all` is set; one frame per three ticks. */
void spell_play_fx(int who, int fx, int all)
{
    struct FX *e; unsigned char *f, *g, *h; int y, k, j, p;
    e = &g_spell_fx_anims[fx];
    f = e->fr;
    if (!all) {
        y = who % 2 * 0x35 + who / 2 * 0xd3;
        for (k = 0; k < e->n; k++) {
            sys_frame_mark();
            (&g_portrait_dirty)[who] = 1;
            hud_draw_party_panels(0);
            gfx_draw_res(*f, e->x, y + e->y, g_res_base_hud + e->img, 0);
            if (fx == 5) gfx_draw_res(*f, e->x, y + 0x21 + e->y, g_res_base_hud + e->img, 0);
            gfx_page_copy_region(g_draw_page, 0x113, y, 0x7d, 0x35);
            snd_sfx_flush_queue();
            f++;
            sys_wait_ticks(3, 0);
        }
    } else {
        for (j = 0, g = f; j < e->n; g++, j++) {
            sys_frame_mark();
            h = g;
            for (p = 0; p < 4; p++) {
                if (g_member0_flags[p * 0x124] < 0x4000) {
                    y = p % 2 * 0x35 + p / 2 * 0xd3;
                    (&g_portrait_dirty)[p] = 1;
                    hud_draw_party_panels(0);
                    gfx_draw_res(*h, e->x, y + e->y, g_res_base_hud + e->img, 0);
                    if (fx == 5) gfx_draw_res(*h, e->x, y + 0x21 + e->y, g_res_base_hud + e->img, 0);
                }
            }
            gfx_page_copy_region(g_draw_page, 0x113, 0, 0x7d, 0x140);
            snd_sfx_flush_queue();
            sys_wait_ticks(3, 0);
        }
    }
    (&g_portrait_dirty)[who] = 1;
    hud_draw_party_panels(0);
    gfx_page_copy_region(g_draw_page, 0x113, y, 0x7d, 0x35);
}

#undef FX
#define PC T14_PC
#define PARTY_BASE ((struct PC *)&g_party)
int sprintf(char *, const char *, ...);

extern void hud_msg_post(char *);
struct PC { char name[0x10]; unsigned short status; char p12[2]; unsigned char race; char p15[7]; short hp, hp_max, level[3]; char p26[0x10]; unsigned char b36, b37; char p38[0xfa]; unsigned int st132; char rest[MEMBER_SIZE - 0x136]; };

extern char g_text_buf[];

extern unsigned char g_portrait_dirty; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
#define FL1(p) (((unsigned char *)&PARTY_BASE[p].status)[1])
#pragma aux FUN_0002c328 modify [ebx ecx edx];
/* Heals or cures member `m` for spell number `spell` cast by member `c`: -1 a healing potion (1d4+8, clears two ailment bits); 0x7b
   resurrection (only a dead member, not an elf or one with a level 0 class, only a limited number of times: leaves 1 hit point);
   0x51, 0x6e, 0x78 cure light/serious/critical wounds (1d8, 2d8+1, 3d8+3 hit points, maximum when the caster has the 0x8000 bonus
   effect, which is then used up); 0x82 heal (all ailments cleared, full hit points); 0x71, 0x64, 0x68 cure poison, disease,
   paralysis; 0x57 heals twice the caster's level. Hit points never exceed the maximum. Returns 0 when the spell had no effect. */
int spell_apply_cure(int spell, int m, int c)
{
    int r = 1;
    int hp;
    switch (spell) {
    case -1:
        FL1(m) &= 0xf3;
        PARTY_BASE[m].hp += FUN_0002c328(r, 4, 0, 8);
        if (PARTY_BASE[m].hp > PARTY_BASE[m].hp_max) PARTY_BASE[m].hp = PARTY_BASE[m].hp_max;
        break;
    case 0x7b:
        if (!(PARTY_BASE[m].status & MEMBER_DEAD)) {
            sprintf(g_text_buf, g_member_still_alive, PARTY_BASE[m].name);
            r = 0;
            hud_msg_post(g_text_buf);
            break;
        }
        if (PARTY_BASE[m].status & MEMBER_GONE) break;
        if (PARTY_BASE[m].race != RACE_ELF) {
            if (PARTY_BASE[m].level[0] == 0 || PARTY_BASE[m].level[1] == 0 || PARTY_BASE[m].level[2] == 0) {
                sprintf(g_text_buf, g_member_not_resurrectable, PARTY_BASE[m].name);
                hud_msg_post(g_text_buf);
                r = 0;
            } else if (PARTY_BASE[m].b37 && PARTY_BASE[m].b37 - PARTY_BASE[m].b36 < 5) {
                PARTY_BASE[m].hp = 1;
                FL1(m) &= 0xbf;
                (&g_portrait_dirty)[m] = 1;
                PARTY_BASE[m].b37--;
                sprintf(g_text_buf, g_member_resurrected, PARTY_BASE[m].name);
                r = 1;
                hud_msg_post(g_text_buf);
            } else {
                sprintf(g_text_buf, g_member_not_resurrectable, PARTY_BASE[m].name);
                r = 0;
                hud_msg_post(g_text_buf);
            }
        } else {
            hud_msg_post(g_no_resurrect_elf);
            r = 0;
        }
        break;
    case 0x51:
        hp = FUN_0002c328(r, 8, 0, 0);
        if (PARTY_BASE[c].st132 & 0x8000) {
            PARTY_BASE[c].st132 &= 0xffff7fff;
            hp = 8;
        }
        PARTY_BASE[m].hp += hp;
        if (PARTY_BASE[m].hp > PARTY_BASE[m].hp_max) PARTY_BASE[m].hp = PARTY_BASE[m].hp_max;
        break;
    case 0x6e:
        hp = FUN_0002c328(2, 8, 0, r);
        if (PARTY_BASE[c].st132 & 0x8000) {
            hp = 0x10;
            PARTY_BASE[c].st132 &= 0xffff7fff;
        }
        PARTY_BASE[m].hp += hp;
        if (PARTY_BASE[m].hp > PARTY_BASE[m].hp_max) PARTY_BASE[m].hp = PARTY_BASE[m].hp_max;
        break;
    case 0x78:
        hp = FUN_0002c328(3, 8, 0, 3);
        if (PARTY_BASE[c].st132 & 0x8000) {
            hp = 0x1b;
            PARTY_BASE[c].st132 &= 0xffff7fff;
        }
        PARTY_BASE[m].hp += hp;
        if (PARTY_BASE[m].hp > PARTY_BASE[m].hp_max) PARTY_BASE[m].hp = PARTY_BASE[m].hp_max;
        break;
    case 0x82:
        PARTY_BASE[m].status &= 0x1c0;
        (&g_portrait_dirty)[m] = 1;
        PARTY_BASE[m].hp = PARTY_BASE[m].hp_max;
        break;
    case 0x71:
        if (PARTY_BASE[m].status & MEMBER_POISONED) FL1(m) &= 0xf7;
        break;
    case 0x64:
        if (PARTY_BASE[m].status & MEMBER_DISEASED) FL1(m) &= 0xfb;
        break;
    case 0x68:
        if (PARTY_BASE[m].status & MEMBER_PARALYSED) FL1(m) &= 0xef;
        break;
    case 0x57:
        hp = party_class_level(r, c) * 2;
        PARTY_BASE[m].hp += hp;
        if (PARTY_BASE[m].hp > PARTY_BASE[m].hp_max) PARTY_BASE[m].hp = PARTY_BASE[m].hp_max;
        break;
    }
    return r;
}

#undef PARTY_BASE
#undef PC
#undef FL1
extern int spell_apply_cure(int spell, int m, int c); /*-*/
#define MS T15_MS
extern void hud_msg_post(char *);
#include "dice.h"
#define PARTY_BASE ((struct party_member *)&g_party)
#define snd_sfx_queue ((void (*)(int, int, int, int))snd_sfx_queue)
extern int clock_game_ticks(void);
extern unsigned char g_portrait_dirty, g_spellpanel_open; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */

struct MS { short x, y, b; };

extern char g_click_boxes[];

#define g_click_boxes ((short (*)[4])g_click_boxes)
/* Asks which member should receive the spell (click on a portrait, right button cancels) and applies it: valid targets depend on
   the spell (resurrection needs a dead member, cures need the matching ailment, the others a living member). With `a` >= 0 the
   animation a plays; effect bit `eff` is set with a timer of dur * mul ticks (Stoneskin 0x40 adds 1d4 + half the mage level to its counter,
   0x800 adds 1d8 absorption); a cure spell goes to spell_apply_cure; spell 0 (Armour) also sets the armour absorption pool.
   Returns 0 when cancelled. */
int spell_cast_on_member(int eff, int spell, int a, int dur, int snd, int lvl, int flag, int mul)
{
    int k, i, my, s1, done, s2, r, mx;

    (&g_portrait_dirty)[0] = 1;
    (&g_portrait_dirty)[1] = 1;
    (&g_portrait_dirty)[2] = 1;
    (&g_portrait_dirty)[3] = 1;
    s1 = g_spellpanel_open;
    g_spellpanel_open = 0;
    s2 = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
    hud_msg_post(g_cast_pick_member);
    hud_msg_draw();
    done = 0;
    r = 1;
    while (!done) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if ((*(struct MS *)&g_mouse).b & 2) {
            r = 0;
            done = 1;
        } else {
            mx = (*(struct MS *)&g_mouse).x;
            my = (*(struct MS *)&g_mouse).y;
            for (k = 4; k <= 16; k += 4) {
                if (mx >= g_click_boxes[k][0] && mx <= g_click_boxes[k][2] && my >= g_click_boxes[k][1] && my <= g_click_boxes[k][3]) {
                    i = k / 4 - 1;
                    if (spell == 0x7b) {
                        if (PARTY_BASE[i].status & MEMBER_GONE) break;
                    } else if (spell == 0x68) {
                        if (!(PARTY_BASE[i].status & MEMBER_PARALYSED)) break;
                    } else if (spell == 0x71) {
                        if (!(PARTY_BASE[i].status & MEMBER_POISONED)) break;
                    } else if (spell == 0x5d) {
                        if (!(PARTY_BASE[i].status & MEMBER_POISONED)) break;
                    } else if (spell == 0x64) {
                        if (!(PARTY_BASE[i].status & MEMBER_DISEASED)) break;
                    } else if (PARTY_BASE[i].status >= MEMBER_DEAD) break;
                    if (snd >= 0) snd_sfx_queue(g_snd_base_combat + snd, 0xff, 0, 1);
                    if (a >= 0) {
                        spell_play_fx(i, a, 0);
                        if (!flag) {
                            PARTY_BASE[i].effects |= eff;
                            if (dur) PARTY_BASE[i].effect_timer[spell] = clock_game_ticks() + dur * mul;
                            if (eff == 0x40) PARTY_BASE[i].unk_1f2 += FUN_0002c328(1, 4, 0, party_class_level(4, lvl) / 2);
                            if (eff == 0x800) PARTY_BASE[i].absorb_extra += FUN_0002c328(1, 8, 0, 0);
                        } else r = spell_apply_cure(spell, i, lvl);
                    } else r = spell_apply_cure(spell, i, lvl);
                    if (spell == 0) {
                        PARTY_BASE[i].effect_timer[0] = 0;
                        PARTY_BASE[i].armour_absorb = party_class_level(4, i) + 8;
                    }
                    done = 1;
                    break;
                }
            }
        }
    }
    hud_msg_expire();
    g_spellpanel_open = s1;
    g_spellpanel_open_1 = s2;
    (&g_portrait_dirty)[0] = 1;
    (&g_portrait_dirty)[1] = 1;
    (&g_portrait_dirty)[2] = 1;
    (&g_portrait_dirty)[3] = 1;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    hud_draw_party_panels(1);
    ui_click_flush();
    return r;
}

#undef PARTY_BASE
#undef snd_sfx_queue
#undef MS
#undef g_click_boxes
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right; extern void hud_draw_party_panels(int);
/* Marks the four portraits dirty, remembers which of the two spell panels were open and closes them, then redraws the party panels. */
void ui_hide_side_panels(void)
{
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    g_ui_saved_panel_left = g_spellpanel_open;
    g_spellpanel_open = 0;
    g_ui_saved_panel_right = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
}

extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right; extern void hud_draw_party_panels(int);
/* Reopens the spell panels saved by ui_hide_side_panels (flagged for a full redraw), marks the portraits dirty and redraws. */
void ui_restore_side_panels(void)
{
    g_spellpanel_open = g_ui_saved_panel_left;
    g_spellpanel_open_1 = g_ui_saved_panel_right;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    hud_draw_party_panels(1);
}

extern void snd_sfx_queue(char *, int, int, int), hud_draw_party_panels(int); extern int party_class_level(int, int), clock_game_ticks(void);
#define g_member0_timer21 (*(int *)((char *)&g_party + 394)) /* STANDIN: view, g_party + 0x18a */
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
/* Party-wide timed buff cast by member `i` (a priest spell): plays a sound and the spell animation over the caster, then gives every
   member who is not gone the effect bit 21 (0x200000) lasting 0x438 ticks per cleric level of the caster. */
void spell_party_buff(int i)
{
    int k, off, t;
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x3e, 0xff, 0, 1);
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    g_ui_saved_panel_left = g_spellpanel_open;
    g_spellpanel_open = 0;
    g_ui_saved_panel_right = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
    spell_play_fx(i, 2, 1);
    g_spellpanel_open = g_ui_saved_panel_left;
    g_spellpanel_open_1 = g_ui_saved_panel_right;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    hud_draw_party_panels(1);
    for (k = 0, off = 0; k < 4; k++, off += MEMBER_SIZE) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + off) & 0x8000)) {
            (&g_portrait_dirty)[k] = 1;
            *(int *)((char *)&g_member0_effects_hi + off) |= 0x20;
            t = party_class_level(3, i) * 0x438;
            *(int *)((char *)&g_member0_timer21 + off) = clock_game_ticks() + t;
        }
    }
}

#include "chars.h"
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)

extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
/* Invisibility cast by member `i`: plays a sound and the animation over the caster and sets Invisible on the caster
   (the loop marks all members who are not gone, but the bit goes to member i). */
void spell_invisibility(int i)
{
    int k, off;
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x30, 0xff, 0, 1);
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    g_ui_saved_panel_left = g_spellpanel_open;
    g_spellpanel_open = 0;
    g_ui_saved_panel_right = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
    spell_play_fx(i, 2, 1);
    g_spellpanel_open = g_ui_saved_panel_left;
    g_spellpanel_open_1 = g_ui_saved_panel_right;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    hud_draw_party_panels(1);
    for (k = 0, off = 0; k < 4; k++, off += MEMBER_SIZE) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + off) & 0x8000)) {
            (&g_portrait_dirty)[k] = 1;
            g_party[i].effects |= EFFECT_INVISIBLE;
        }
    }
}

#undef snd_sfx_queue
#define member_add_strength ((int (*)(int, int))member_add_strength)
extern void snd_sfx_queue(char *, int, int, int), hud_draw_party_panels(int); extern int party_class_level(int, int), clock_game_ticks(void);
#define g_member0_effects_byte1 (*(int *)((char *)&g_party + 307)) /* STANDIN: view, g_party + 0x133 */
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
#define CH(sym, i) (*(int *)((char *)&sym + (i) * MEMBER_SIZE))
#define CH8(sym, i) (*((unsigned char *)&sym + (i) * MEMBER_SIZE))
/* Strength spell (effect bit 12) cast by member `i`: refuses (returns 0) when the member already has it; otherwise plays sound and
   animation, sets the timer to 0x438 ticks per cleric level and raises the member's strength by 1 + cleric level / 3 (at most
   18, 17 for race 2), remembering the amount in the strength boost field. Returns 1. */
int spell_pray_boost(int i)
{
    int t, n, r;
    if (CH(g_member0_effects_byte1, i) & 0x10) {
        r = 0;
    } else {
        snd_sfx_queue(((char *)g_snd_base_combat) + 0x1a, 0xff, 0, 1);
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        g_ui_saved_panel_left = g_spellpanel_open;
        g_spellpanel_open = 0;
        g_ui_saved_panel_right = g_spellpanel_open_1;
        g_spellpanel_open_1 = 0;
        hud_draw_party_panels(1);
        spell_play_fx(i, 2, 0);
        g_spellpanel_open = g_ui_saved_panel_left;
        g_spellpanel_open_1 = g_ui_saved_panel_right;
        if (g_spellpanel_open) g_spellpanel_open = 2;
        if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        hud_draw_party_panels(1);
        CH(g_member0_effects_byte1, i) |= 0x10;
        t = party_class_level(3, i) * 0x438;
        CH(g_party[0].effect_timer[12], i) = clock_game_ticks() + t;
        n = party_class_level(3, i) / 3;
        n++;
        if (CH8(g_party[0].race, i) == 2) {
            if (CH8(g_party[0].ability[ABIL_STR][AB_ROLLED], i) + n > 0x11) n = 0x11 - CH8(g_party[0].ability[ABIL_STR][AB_ROLLED], i);
        } else {
            if (CH8(g_party[0].ability[ABIL_STR][AB_ROLLED], i) + n > 0x12) n = 0x12 - CH8(g_party[0].ability[ABIL_STR][AB_ROLLED], i);
        }
        CH(g_party[0].strength_boost, i) = member_add_strength(i, n);
        r = 1;
    }
    return r;
}

#undef member_add_strength
#undef CH
#undef CH8
extern void snd_sfx_queue(char *, int, int, int), hud_draw_party_panels(int); extern int party_class_level(int, int), clock_game_ticks(void);
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
#define CH(sym, i) (*(int *)((char *)&sym + (i) * MEMBER_SIZE))
#define CH8(sym, i) (*((unsigned char *)&sym + (i) * MEMBER_SIZE))
/* Dexterity spell (effect bit 13) cast by member `i`: like spell_pray_boost for dexterity: +1 + cleric level / 3, capped at 19 for
   races 2 and 5 and 18 for the others; returns 0 when the member already has it. */
int spell_study_boost(int i)
{
    int t, n, r;
    if (CH(g_member0_effects_byte1, i) & 0x20) {
        r = 0;
    } else {
        snd_sfx_queue(((char *)g_snd_base_combat) + 0x19, 0xff, 0, 1);
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        g_ui_saved_panel_left = g_spellpanel_open;
        g_spellpanel_open = 0;
        g_ui_saved_panel_right = g_spellpanel_open_1;
        g_spellpanel_open_1 = 0;
        hud_draw_party_panels(1);
        spell_play_fx(i, 2, 0);
        g_spellpanel_open = g_ui_saved_panel_left;
        g_spellpanel_open_1 = g_ui_saved_panel_right;
        if (g_spellpanel_open) g_spellpanel_open = 2;
        if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        hud_draw_party_panels(1);
        CH(g_member0_effects_byte1, i) |= 0x20;
        t = party_class_level(3, i) * 0x438;
        CH(g_party[0].effect_timer[13], i) = clock_game_ticks() + t;
        n = party_class_level(3, i) / 3 + 1;
        if (CH8(g_party[0].race, i) == 2 || CH8(g_party[0].race, i) == 5) {
            if (CH8(g_party[0].ability[ABIL_DEX][AB_CUR], i) + n > 0x13) n = 0x13 - CH8(g_party[0].ability[ABIL_DEX][AB_CUR], i);
        } else {
            if (CH8(g_party[0].ability[ABIL_DEX][AB_CUR], i) + n > 0x12) n = 0x12 - CH8(g_party[0].ability[ABIL_DEX][AB_CUR], i);
        }
        CH(g_party[0].dex_boost, i) = n;
        CH8(g_party[0].ability[ABIL_DEX][AB_CUR], i) += n;
        r = 1;
    }
    return r;
}

#undef CH
#undef CH8
#include "world.h"
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
 extern unsigned char *level_find_cell_object(int, int);
#include "records.h"

/* Wizard Lock: sound, then sets the lock bit (0x40) of the door object (type 1) in the map cell seen in view column `i`.
   NOTE (original behaviour): the cell's coordinates are computed as pos % width and pos % height; the row should be pos / width. */
void spell_lock_door(int i)
{
    int pos = g_view_columns[i].cell;
    int x, y;
    unsigned char *p;
    x = pos % B00075618_b1.width;
    y = pos % B00075618_b1.height;
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x49, 0xff, 0, 1);
    p = level_find_cell_object(x, y);
    if (p && p[0] == 1) *(int *)(p + 1) |= 0x40;
}

#undef snd_sfx_queue
#include "world.h"
#define level_find_cell_object ((struct OBJ *(*)(int, int))level_find_cell_object)
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
struct OBJ { unsigned char kind; unsigned char f0 : 2, open : 1, f3 : 3, b6 : 1, b7 : 1; signed char c2; unsigned char p3, p4, p5, c6; };
extern void script_run_trigger(int), hud_party_say(int, int);  extern int door_try_toggle(int, int, struct OBJ *), interact_lock_key_pickable(int), party_random_able_member(void);

/* Knock on the cell seen in view column `i`: a locked door (object type 1) is unlocked (bit 0x40 cleared); an unlocked closed door that
   has a key number is opened by toggling it; a locked chest-like object (type 4) whose key is pickable runs its script trigger
   and is unlocked, otherwise a random able member comments (text 0x320).
   NOTE (original behaviour): the cell's coordinates are computed as pos % width and pos % height; the row should be pos / width. */
void spell_knock(int i)
{
    int pos = g_view_columns[i].cell;
    int x, y, saved; struct OBJ *p;
    x = pos % B00075618_b1.width;
    y = pos % B00075618_b1.height;
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x32, 0xff, 0, 1);
    p = level_find_cell_object(x, y);
    if (p) {
        if (p->kind == 1) {
            if (*(int *)((char *)p + 1) & 0x40) *(int *)((char *)p + 1) &= ~0x40;
            else if (p->c6) {
                saved = p->open;
                p->open = 1;
                door_try_toggle(x, y, p);
                p->open = saved;
            }
        } else if (p->kind == 4) {
            if (interact_lock_key_pickable(p->c6)) {
                script_run_trigger(p->c2);
                *(int *)((char *)p + 1) &= ~4;
                return;
            }
            hud_party_say(party_random_able_member(), 0x320);
        }
    }
}

#undef level_find_cell_object
#undef snd_sfx_queue

 extern unsigned char g_portrait_dirty; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
#define CH(k, a) (*(int *)((char *)&a + (k) * MEMBER_SIZE))
/* Ends the timed effects of party member `who` (-1: all four): first the 26 effect bits (spell_effect_expire), then the nine spell item effects. */
void spell_dispel_magic(int who)
{
    int lo, hi, k, j;
    if (who == -1) { lo = 0; hi = 4; }
    else { lo = who; hi = who + 1; }
    for (k = lo; k < hi; k++) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + k * MEMBER_SIZE) & 0x8000))
            for (j = 0; j < 0x1a; j++) if (CH(k, g_party[0].effects) & (1 << j)) spell_effect_expire(k, j);
    }
    for (k = lo; k < hi; k++) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + k * MEMBER_SIZE) & 0x8000))
            for (j = 0; j < 9; j++) {
                if (CH(k, g_party[0].item_effects) & (1 << j)) {
                    CH(k, g_party[0].item_effects) ^= 1 << j;
                    (&g_portrait_dirty)[k] = 1;
                    *(int *)((char *)&g_member0_item_effects + k * MEMBER_SIZE + 4 + j * 4) = 0;
                    spell_item_expire(k, j);
                }
            }
    }
    party_expire_effects();
}

#undef CH
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
extern void move_step_vector(int *, int *, int, int), view_render_frame(void), gfx_present_page(void); extern short move_can_stand_at(int, int, int);
extern int g_party_x, g_party_y;
/* Wizard Eye: moves the view forward along the party's facing in steps of 0x5000 (16.16 units) until the way is blocked, redrawing each
   frame, then restores the party position. */
void spell_wizard_eye(void)
{
    int x, y, d[2];
    x = g_party_x;
    y = g_party_y;
    snd_sfx_queue((*(char **)&g_snd_base_combat) + 0x48, 0xff, 0, 1);
    while (1) {
        move_step_vector(&d[1], &d[0], 0x5000, g_party_facing);
        g_party_x += d[1];
        g_party_y += d[0];
        if (move_can_stand_at(g_party_y, g_party_x, -2) == 0) break;
        view_render_frame();
        gfx_present_page();
    }
    g_party_x = x;
    g_party_y = y;
    view_render_frame();
    gfx_present_page();
}

#undef snd_sfx_queue
#include "world.h"
#define MONSTERS_VIEW ((struct ENT *)g_monsters)
struct ENT { int row, col; unsigned lo : 24, fb0 : 1, dead : 1, fb2 : 2, st : 2, fb6 : 2;
    unsigned short cell, type; short timer, hp; unsigned short unk_14; };
struct MT { char name[0x16]; unsigned short radius; char p18[0x16]; unsigned f2e : 31, nokill : 1; int immunity; char p36[0xf]; };
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */
  extern unsigned char *g_monster_types;
/* Death Spell cast by member `who`: rolls 4d20, the number of monsters it may kill; on the 2x2 map cells around the party every live hostile
   monster (except type 8 and types flagged unkillable) is struck with damage of its hit points + 1 until the count is used up. */
void spell_death_spell(int who)
{
    int i, j, k, x, y, x0, y0, n, cell;
    { extern int g_view_param_a, g_ray_column_base; int d; d = g_view_param_a; d = g_ray_column_base; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes the party cell words 0x755d2 / 0x755d6 had as globals of their own (they are views of the position ints) */

    n = FUN_0002c328(4, 20, 0, 0);
    x0 = g_party_col - 1;
    y0 = g_party_row - 1;
    snd_sfx_queue((char *)(g_snd_base_combat + 0x12), 0xff, 0, 1);
    for (j = 0; j < 2; j++) {
        if (y0 + j >= 0 && y0 + j < B00075618_b1.height) {
            y = y0 + j;
            for (k = 0; k < 2; k++) {
                x = x0 + k;
                if (x >= 0 && x < B00075618_b1.width) {
                    cell = B00075618_b1.width * y + x;
                    for (i = 0; i < B00075618_b1.n_monsters; i++) {
                        if (!MONSTERS_VIEW[i].dead && mon_type_is_hostile(MONSTERS_VIEW[i].type) && MONSTERS_VIEW[i].type != 8 && MONSTERS_VIEW[i].cell == cell) {
                            if (n <= 0) return;
                            if (!((struct MT *)(g_monster_types + MONSTERS_VIEW[i].type * 0x45))->nokill) {
                                n--;
                                combat_damage_monster(&MONSTERS_VIEW[i], g_monster_types + MONSTERS_VIEW[i].type * 0x45, i, MONSTERS_VIEW[i].hp + 1, 0);
                            }
                        }
                    }
                }
            }
        }
    }
}

#undef MONSTERS_VIEW
struct SPX { union FX a, b; int dir; unsigned short cell, type; short timer, w12; unsigned short b0 : 1, st : 2, face : 3, fr : 3, rest : 7; };
struct EFL { int row, col; int fl; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
struct MCELL { unsigned short lo : 6, seen : 1, door : 1, rest : 8; };
#define MISSILES_VIEW ((struct SPX *)g_missiles)
#define MONSTERS_VIEW ((struct EFL *)g_monsters)
#define MAP_CELLS_VIEW ((struct MCELL *)g_level_map)
extern int g_snd_base_world;
extern short level_door_open_state(int);
/* A fan of rays from the party: every cell a ray reaches gets an effect record of the given kind and monsters standing there are hit. */
void spell_ray_fan(int a0, int a1, int range, int dmg, int mask, int mark, int kind, int snd, int px, int py)
{
    union FX x; int r; int a; int cell; int save; int dx; int done; int i; int dy; int k; unsigned char *t; int rr; int ang; /* STANDIN: ray step as two scalars dx = d[1], dy = d[0]; declaration order searched (frame slot order) */

    save = g_opt_step_movement;
    g_opt_step_movement = 0;
    for (a = a0; ; a++) { if (a > a1) break; { /* STANDIN: exit test as a break (block order: do-loop zero in EDI) */
        int hit; union FX y; /* STANDIN: block-scoped (late ids: slot order) */
        rr = rand(); /* STANDIN: rr built in two statements: the hoisted (rr & 7) << 6 is computed in rr's register */
        rr = (unsigned)rr * 3 >> 15;
        ang = g_party_facing + a;
        while (ang < 0) ang += 360;
        while (ang >= 360) ang -= 360;
        move_step_vector(&dx, &dy, 0xa000, ang);
        y.v = py;
        x.v = px;
        while (move_point_near_party(y.v, x.v)) {
            y.v += dy;
            x.v += dx;
        }
        if (y.s.i > B00075618_b1.height || x.s.i > B00075618_b1.width) {
            g_opt_step_movement = save;
            return;
        }
        hit = 0;
        { int c; c = save; save = c; } /* STANDIN: copy out and back (frame slot order) */
        for (r = 0; r <= range; r++) {
            { int c; c = save; save = c; } /* STANDIN: copy out and back (frame slot order) */
            { int c; c = save; save = c; } /* STANDIN: copy out and back (frame slot order) */
            { int c; c = r; r = c; } /* STANDIN: copy out and back (frame slot order) */
            y.v += dy;
            x.v += dx;
            if (y.s.i >= B00075618_b1.height || x.s.i >= B00075618_b1.width) continue;
            cell = y.s.i * B00075618_b1.width + x.s.i;
            if (MAP_CELLS_VIEW[cell].door) {
                if (level_door_open_state(cell)) hit = 1;
            } else if (MAP_CELLS_VIEW[cell].lo) hit = 1;
            if (hit) break;
            if (mark) {
                for (i = 0; i < g_missile_count; i++)
                    if (MISSILES_VIEW[i].cell == cell) break;
            } else i = g_missile_count;
            if (i == g_missile_count) {
                MISSILES_VIEW[i].b.v = x.v;
                MISSILES_VIEW[i].a.v = y.v;
                if (mark) {
                    MISSILES_VIEW[i].b.s.f = 0x8000;
                    MISSILES_VIEW[i].a.s.f = 0x8000;
                }
                MISSILES_VIEW[i].cell = cell;
                MISSILES_VIEW[i].type = kind;
                MISSILES_VIEW[i].fr = rr;
                if (kind == 8) MISSILES_VIEW[i].fr = (unsigned)rand() * 3 >> 15;
                g_missile_count++;
                for (k = 0; k <= B00075618_b1.n_monsters; k++) {
                    if (!(MONSTERS_VIEW[k].fl & 0x2000000) && MONSTERS_VIEW[k].cell == cell && (MONSTERS_VIEW[k].fl & 0x10000000) && MONSTERS_VIEW[k].hp != 0) {
                        if (kind == 0xb) {
                            if (MONSTERS_VIEW[k].type == 8 && MONSTERS_VIEW[k].hp <= 10) {
                                MONSTERS_VIEW[k].hp -= 2;
                                combat_damage_monster(&MONSTERS_VIEW[k], g_monster_types + MONSTERS_VIEW[k].type * 0x45, k, 0, 0);
                            }
                        } else {
                            t = g_monster_types + MONSTERS_VIEW[k].type * 0x45;
                            if (!(*(int *)(t + 0x31) & mask)) combat_damage_monster(&MONSTERS_VIEW[k], t, k, dmg, 0);
                        }
                    }
                }
            }
        }
    }} /* STANDIN: closes the break-form a-loop */
    if (kind == 8 || kind == 0) snd_sfx_queue((char *)(g_snd_base_world + 0x19), 0xff, 0, 1);
    else snd_sfx_queue((char *)(g_snd_base_combat + snd), 0xff, 0, 1);
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    view_render_frame();
    gfx_present_page();
    view_render_frame();
    gfx_present_page();
    done = 0;
    do {
        for (i = 0; i < g_missile_count; i++) {
            if (MISSILES_VIEW[i].type == kind) {
                missile_remove(i);
                break;
            }
        }
        if (i == g_missile_count) done = 1;
    } while (!done);
    g_opt_step_movement = save;
}

#undef MISSILES_VIEW
#undef MONSTERS_VIEW
#undef MAP_CELLS_VIEW

#include "dice.h"
#define g_monster_types ((char *)g_monster_types)
#define combat_damage_monster ((void (*)(void *, int, int, int, int))combat_damage_monster)
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)

#define g_monster0_cell (*(unsigned short *)((char *)&g_monsters + 12)) /* STANDIN: view, g_monsters + 0xc */
#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view, g_monsters + 0xe */
#define g_monster0_col_frac (*(int *)((char *)&g_monsters + 4)) /* STANDIN: view, g_monsters + 0x4 */

#define CORPSE(o) ((char *)&g_missiles + g_missile_count * 0x16 + (o))
/* Flame Strike on monster `i`: puts an explosion record (type 10) at its position, deals 6d8 damage unless its immunity bits 0x21
   cover it, plays two sounds over four redrawn frames and removes the record again. */
void spell_flame_strike(int i)
{
    int r, v; char *mon;
    v = *(int *)((char *)&g_monster0_col_frac + i * 0x16);
    *(short *)CORPSE(0xe) = 10;
    *(int *)CORPSE(4) = v;
    *(int *)CORPSE(0) = *(int *)((char *)&(*(int *)&g_monsters) + i * 0x16);
    *(unsigned short *)CORPSE(0xc) = *(unsigned short *)((char *)&g_monster0_cell + i * 0x16);
    g_missile_count++;
    r = FUN_0002c328(6, 8, 0, 0);
    mon = g_monster_types + *(unsigned short *)((char *)&g_monster0_type + i * 0x16) * 0x45;
    if (!(*(int *)(mon + 0x32) & 0x21)) combat_damage_monster((char *)&(*(int *)&g_monsters) + i * 0x16, (int)mon, i, r, 0);
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x20, 0xff, 0, 1);
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x21, 0xff, 0, 1);
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    missile_remove(g_missile_count - 1);
}

#undef g_monster_types
#undef combat_damage_monster
#undef snd_sfx_queue
#undef CORPSE
#include <stdlib.h>
#include "dice.h"
#include "world.h"
#define MONSTERS_VIEW ((char *)g_monsters)
#define PARTY_BASE ((char *)&g_party)
#define g_monster_types ((char *)g_monster_types)
#define combat_damage_monster ((void (*)(char *, char *, int, int, int))combat_damage_monster)
void *memset(void *, int, unsigned);

  extern int g_party_y, g_party_x; extern signed char g_turn_undead_table[];
#define EI(k, o) (*(int *)(MONSTERS_VIEW + (k) + (o)))
#define EU(k, o) (*(unsigned short *)(MONSTERS_VIEW + (k) + (o)))
#undef MONSTERS_VIEW
#undef PARTY_BASE
#undef g_monster_types
#undef combat_damage_monster
#pragma pack(1)
struct E61 { int row, col; int fl; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
struct MT61 { char name[0x16]; unsigned short radius; char p18[5]; unsigned char hd; char p1e[0x13]; int f31; char p35[5]; int flags; char p3e[7]; };
#pragma pack()
#define MONSTERS_VIEW ((struct E61 *)g_monsters)
#define g_monster_types ((struct MT61 *)g_monster_types)
#define PARTY_BASE ((struct party_member *)&g_party)
#define combat_damage_monster ((void (*)(struct E61 *, struct MT61 *, int, int, int))combat_damage_monster)
/* Member `i` turns undead (or commands them when evil): every visible undead within 10 cells is checked against the turning table. */
void spell_turn_undead(int i, int evil)
{
    int left[5];
    int k, lvl, roll, n, t, r, dy, dx;
    if (PARTY_BASE[i].effects & EFFECT_INVIS_UNDEAD) return;
    memset(left, 0, sizeof(left));
    roll = FUN_0002c328(1, 0x14, 0, 0);
    if (evil) lvl = party_class_level(i, 1) - 2;
    else lvl = party_class_level(i, 3);
    n = FUN_0002c328(2, 6, 0, 0);
    for (k = 0; k < B00075618_b1.n_monsters; k++) {
        if (!g_level_map[MONSTERS_VIEW[k].cell].seen) continue;
        if (!(g_monster_types[MONSTERS_VIEW[k].type].flags & 0x20)) continue;
        dx = g_party_x - MONSTERS_VIEW[k].col;
        dy = g_party_y - MONSTERS_VIEW[k].row;
        if (abs(dy) >= 0xa0000 || abs(dx) >= 0xa0000) continue;
        t = g_monster_types[MONSTERS_VIEW[k].type].hd;
        r = 12 - t + lvl;
        if (n || (t < 6 && left[t - 1])) {
            if (g_turn_undead_table[r] < 0) {
                n--;
                combat_damage_monster(&MONSTERS_VIEW[k], &g_monster_types[MONSTERS_VIEW[k].type], k, MONSTERS_VIEW[k].hp, 0);
                if (g_turn_undead_table[r] == -2) left[t - 1] = FUN_0002c328(2, 4, 0, 0);
            } else {
                if (g_monster_types[MONSTERS_VIEW[k].type].f31 & 4) roll -= 4;
                if (g_turn_undead_table[r] <= roll) {
                    n--;
                    MONSTERS_VIEW[k].fl |= 0x10;
                }
            }
        }
    }
}

#undef MONSTERS_VIEW
#undef MAP_CELLS_VIEW
#undef PARTY_BASE
#undef g_monster_types
#undef combat_damage_monster
#undef EI
#undef EU
struct MF { int row, col; int fl; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
#define MONSTERS_VIEW ((struct MF *)g_monsters)
/* Marks every visible monster whose type has the undead flag (0x20) so that it shows up on the map/in view (detect undead). */
void spell_mark_undead_visible(void)
{
    int i;
    for (i = 0; i < B00075618_b1.n_monsters; i++)
        if (!(MONSTERS_VIEW[i].fl & 0x2000000) && (((struct monster_type *)g_monster_types)[MONSTERS_VIEW[i].type].flags & 0x20))
            MONSTERS_VIEW[i].fl |= 0x200;
}
#undef MONSTERS_VIEW

extern void missile_launch(int t, int dir, int who, union FX x, union FX y);
extern int g_party_x, g_party_y;
extern unsigned char g_world_active, g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern short g_detect_undead_count, g_detect_magic_count; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */

#include "dice.h"
#define g_monster_types ((char *)g_monster_types)
#define missile_launch ((void (*)(int, int, int, int, int))missile_launch)
#define snd_sfx_queue ((void (*)(int, int, int, int))snd_sfx_queue)
extern int clock_game_ticks(void);
#undef MONSTERS_VIEW
#undef PARTY_BASE
#undef g_monster_types
#undef MASK
#define PARTY_BASE ((struct party_member *)&g_party)
#define MONSTERS_VIEW ((struct MF *)g_monsters)
#define MTF(t, o) (*(int *)(g_monster_types + MONSTERS_VIEW[t].type * 0x45 + (o)))
#define PF ((unsigned char *)g_click_boxes - 0x72a) /* STANDIN: the portrait flags g_portrait_dirty[] addressed through the neighbouring array g_click_boxes, so that this function takes no address of g_portrait_dirty: the scalar store of the inlined ui_restore_side_panels keeps its -oa memory node (pass-1 list as with the old alias) */
/* Casts spell number `sp` (0..0x4f mage, from 0x50 priests) for party member `who`: checks and uses the spell slot, then switches on the spell
   to apply its effect (healing, buffs, attack spells, utility). */
int spell_cast(unsigned sp, int who)
{
    int r, d, t, k;
    r = 1;
    clock_state_push(0);
    g_world_active = 0;
    switch (sp) {
    case 1:
        party_break_invisibility(who);
        spell_ray_fan(-0x3c, 0x3c, 7, 2 * (d = party_class_level(4, who)) + FUN_0002c328(1, 3, 0, 0), 0x2100, 1, 8, 7, g_party_x, g_party_y); /* STANDIN: level named in the argument (adds a conflict node in case 1: the 0x2a30 / 0x45 / MEMBER_SIZE temp ties) */
        break;
    case 10:
        d = spell_pick_direction(1);
        party_break_invisibility(who);
        spell_ray_fan(d - g_party_facing, d - g_party_facing, 0x14, FUN_0002c328(3, 6, 0, 0), 0x2100, 0, 8, 0, g_party_x, g_party_y);
        break;
    case 0x7a:
        t = spell_pick_monster();
        if (t != -1) spell_flame_strike(t);
        else r = 0;
        break;
    case 0x35:
        d = spell_pick_direction(1);
        party_break_invisibility(who);
        spell_ray_fan(d - g_party_facing, d - g_party_facing, 0x14, FUN_0002c328(3, 6, 0, 0), 0x900, 0, 9, 0x3d, g_party_x, g_party_y);
        break;
    case 0x1f:
        t = spell_pick_monster();
        if (t != -1) {
            party_break_invisibility(who);
            spell_ray_fan(-0xb4, 0xb4, 7, FUN_0002c328(3, 0xa, 0, 0), 0x900, 1, 9, 0x2c, MONSTERS_VIEW[t].col, MONSTERS_VIEW[t].row);
        } else r = 0;
        break;
    case 0:
        r = spell_cast_on_member(1, 0, 0, 0, 3, who, 0, 0x438);
        break;
    case 4:
        PARTY_BASE[who].effects |= EFFECT_LIGHT;
        t = party_class_level(4, who);
        t *= 0x2a30;
        d = t; /* STANDIN: the product copied to a local for the sum (sum in a fresh register, lea edx,[eax+edi]) */
        PARTY_BASE[who].effect_timer[1] = clock_game_ticks() + d;
        PF[who] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x34, 0xff, 0, 1);
        shade_set_boost(g_light_boost);
        break;
    case 0x55:
        PARTY_BASE[who].effects |= 0x400;
        t = party_class_level(3, who) + 10;
        t *= 0x2a30;
        PARTY_BASE[who].effect_timer[10] = t + clock_game_ticks();
        PF[who] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x35, 0xff, 0, 1);
        shade_set_boost(g_light_boost);
        break;
    case 3:
        PARTY_BASE[who].effects |= 0x40000;
        PARTY_BASE[who].effect_timer[18] = clock_game_ticks() + 0x438;
        g_detect_undead_count++;
        PF[who] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x14, 0xff, 0, 1);
        break;
    case 0x70:
        PARTY_BASE[who].effects |= 0x8000;
        PF[who] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x22, 0xff, 0, 1);
        break;
    case 6:
        r = spell_cast_on_member(4, 2, 0, party_class_level(4, who) * 5, 0x42, who, 0, 0x438);
        break;
    case 0xb:
        r = spell_cast_on_member(8, 3, 1, party_class_level(4, who) + 3, 6, who, 0, 0x438);
        break;
    case 0x17:
        r = spell_cast_on_member(0x10, 4, 1, party_class_level(4, who) + 3, 0x25, who, 0, 0x438);
        break;
    case 0x37:
        r = spell_cast_on_member(0x80, 7, 0, party_class_level(4, who) * 10, 0x18, who, 0, 0x2a30);
        break;
    case 0x20:
        r = spell_cast_on_member(0x40, 6, 0, 0, 0x45, who, 0, 0x438);
        break;
    case 0x50:
        r = spell_cast_on_member(0x100, 8, 2, 6, 5, who, 0, 0x438);
        break;
    case 0x54:
        r = spell_cast_on_member(0x200, 9, 1, 6, 0x30, who, 0, 0x438);
        break;
    case 0x1b:
        spell_invisibility(who);
        break;
    case 0x5d:
        r = spell_cast_on_member(0x10000, 0x10, 4, party_class_level(3, who), 0x44, who, 0, 0x438);
        break;
    case 0x5a:
        r = spell_cast_on_member(0x800, 0xb, 3, party_class_level(3, who) + 1, 2, who, 0, 0x438);
        break;
    case 0xc:
        snd_sfx_queue(g_snd_base_combat + 0x2d, 0xff, 0, 1);
        PF[0] = 1; /* STANDIN: PF view */
        PF[1] = 1; /* STANDIN: PF view */
        PF[2] = 1; /* STANDIN: PF view */
        PF[3] = 1; /* STANDIN: PF view */
        g_ui_saved_panel_left = g_spellpanel_open;
        g_ui_saved_panel_right = g_spellpanel_open_1;
        g_spellpanel_open = g_spellpanel_open_1 = 0;
        hud_draw_party_panels(1);
        spell_play_fx(who, 5, 0);
        ui_restore_side_panels();
        for (k = 0; k < 0x15; k++) party_set_slot_identified(who, k, 1);
        PF[who] = 1; /* STANDIN: PF view */
        r = 1;
        break;
    case 0x51:
        r = spell_cast_on_member(-1, 0x51, 3, -1, 0x10, who, 1, 0);
        break;
    case 0x6e:
        r = spell_cast_on_member(-1, 0x6e, 3, -1, 0x11, who, 1, 0);
        break;
    case 0x78:
        r = spell_cast_on_member(-1, 0x78, 3, -1, 0xe, who, 1, 0);
        break;
    case 0x64:
        r = spell_cast_on_member(-1, 0x64, 4, -1, 0xf, who, 1, 0);
        break;
    case 0x71:
        r = spell_cast_on_member(-1, 0x71, 4, -1, 0x3c, who, 1, 0);
        break;
    case 0x68:
        r = spell_cast_on_member(-1, 0x68, 4, -1, 0x41, who, 1, 0);
        break;
    case 0x82:
        r = spell_cast_on_member(-1, 0x82, 3, -1, 0x26, who, 1, 0);
        break;
    case 2:
        r = spell_conjure_hand_item(0x7e, who, 0xa, 1, 0, party_class_level(4, who) + 3, 0x438);
        break;
    case 0x1d:
        r = spell_conjure_hand_item(0x7f, who, 0x47, 2, 1, 1, 0x2a30);
        break;
    case 0x32:
        r = spell_conjure_hand_item(0x80, who, 0xb, 4, 2, party_class_level(4, who), 0x438);
        break;
    case 0x52:
        r = spell_conjure_hand_item(0x81, who, -1, -1, -1, -1, -1);
        break;
    case 0x6f:
        r = spell_conjure_hand_item(0x82, who, 8, -1, -1, -1, -1);
        break;
    case 0x79:
        r = spell_conjure_hand_item(0x83, who, 8, -1, -1, -1, -1);
        break;
    case 0x83:
        r = spell_conjure_hand_item(0x84, who, 0x23, -1, -1, -1, -1);
        break;
    case 0x5b:
        r = spell_conjure_hand_item(0x85, who, 0x1f, 0x80, 7, party_class_level(3, who) / 2 + 4, 0x438);
        break;
    case 0x34:
        r = spell_conjure_hand_item(0x86, who, 0x33, 0x100, 8, party_class_level(4, who), 0x438);
        break;
    case 0x18:
        t = spell_pick_monster();
        if (t != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x43, 0xff, 0, 1);
            if (!(MTF(t, 0x32) & 1)) MONSTERS_VIEW[t].fl |= 0x80;
        } else {
            if (t == -1) r = -1; else r = 0; /* STANDIN: a second test of t on the shared t == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x1a:
        t = spell_pick_monster();
        if (t != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x2a, 0xff, 0, 1);
            if (!(MTF(t, 0x31) & 0x102)) {
                MONSTERS_VIEW[t].fl |= 8;
                MONSTERS_VIEW[t].timer = (party_class_level(4, who) + FUN_0002c328(1, 4, 0, 0)) * 0x438;
            }
        } else {
            if (t == -1) r = -1; else r = 0; /* STANDIN: a second test of t on the shared t == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x19:
        t = spell_pick_monster();
        if (t != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x27, 0xff, 0, 1);
            if (!(MTF(t, 0x31) & 0x108)) {
                MONSTERS_VIEW[t].fl |= 8;
                MONSTERS_VIEW[t].timer = party_class_level(4, who) * 0x870;
            }
        } else {
            if (t == -1) r = -1; else r = 0; /* STANDIN: a second test of t on the shared t == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x5c:
        t = spell_pick_monster();
        if (t != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x28, 0xff, 0, 1);
            if (!(MTF(t, 0x31) & 0x108)) {
                MONSTERS_VIEW[t].fl |= 8;
                MONSTERS_VIEW[t].timer = party_class_level(3, who) * 0x870;
            }
        } else {
            if (t == -1) r = -1; else r = 0; /* STANDIN: a second test of t on the shared t == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x29:
        t = spell_pick_monster();
        if (t != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x29, 0xff, 0, 1);
            if (!(MTF(t, 0x31) & 0x110)) {
                MONSTERS_VIEW[t].fl |= 8;
                MONSTERS_VIEW[t].timer = party_class_level(4, who) * 0x438;
            }
        } else {
            if (t == -1) r = -1; else r = 0; /* STANDIN: a second test of t on the shared t == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x67:
        spell_party_buff(who);
        PF[who] = 1; /* STANDIN: PF view */
        break;
    case 0x1c:
        d = spell_pick_direction(1);
        missile_launch(1, d, who, g_party_y, g_party_x);
        break;
    case 0x15:
        d = spell_pick_direction(1);
        missile_launch(0, d, who, g_party_y, g_party_x);
        break;
    case 0xf:
        d = spell_pick_direction(1);
        missile_launch(2, d, who, g_party_y, g_party_x);
        break;
    case 0x28:
        d = spell_pick_direction(1);
        missile_launch(3, d, who, g_party_y, g_party_x);
        break;
    case 0x16:
        d = spell_pick_direction(1);
        missile_launch(4, d, who, g_party_y, g_party_x);
        break;
    case 0x56:
        r = spell_conjure_hand_item(0xa5, who, 0x38, -1, -1, -1, -1);
        break;
    case 5:
        d = spell_pick_direction(1);
        missile_launch(6, d, who, g_party_y, g_party_x);
        break;
    case 0x66:
        snd_sfx_queue(g_snd_base_combat + 0x3b, 0xff, 0, 1);
        r = spell_cast_on_member(0x4000, 0xe, 2, 0, 0x42, who, 0, 0);
        break;
    case 0x7b:
        snd_sfx_queue(g_snd_base_combat + 0x3f, 0xff, 0, 1);
        r = spell_cast_on_member(0x7b, 0x7b, 1, 0, 0x42, who, 1, 0);
        break;
    case 0xe:
        spell_lock_door(spell_pick_direction(0));
        break;
    case 0xd:
        spell_knock(spell_pick_direction(0));
        break;
    case 0x14:
        snd_sfx_queue(g_snd_base_combat + 0x16, 0xff, 0, 1);
        spell_dispel_magic(-1);
        break;
    case 0x65:
        t = g_snd_base_combat; /* STANDIN: sound number built in a local */
        t += 0x17; /* STANDIN: (with the line above) lifts the sum temp's savings; flips the case-0x18 type*0x45 / base tie */
        snd_sfx_queue(t, 0xff, 0, 1);
        spell_dispel_magic(-1);
        break;
    case 0x57:
        r = spell_cast_on_member(-1, 0x57, 3, -1, 0x10, who, 1, 0);
        break;
    case 0x36:
        if (!(PARTY_BASE[who].effects & 0x20000)) g_see_illusions_count++;
        snd_sfx_queue(g_snd_base_combat + 0x46, 0xff, 0, 1);
        PARTY_BASE[who].effects |= 0x20000;
        t = party_class_level(3, who) * 0x438;
        PARTY_BASE[who].effect_timer[17] = clock_game_ticks() + t;
        PF[who] = 1; /* STANDIN: PF view */
        break;
    case 0x21:
        spell_wizard_eye();
        break;
    case 0x33:
        spell_death_spell(who);
        break;
    case 0x1e:
        snd_sfx_queue(g_snd_base_combat + 0x15, 0xff, 0, 1);
        hud_party_say(who, 0x31d);
        break;
    case 0x53:
        if (!(PARTY_BASE[who].effects & EFFECT_DETECT_MAGIC)) g_detect_magic_count++;
        snd_sfx_queue(g_snd_base_combat + 0x13, 0xff, 0, 1);
        PARTY_BASE[who].effects |= EFFECT_DETECT_MAGIC;
        PARTY_BASE[who].effect_timer[20] = clock_game_ticks() + 0x2a30;
        PF[0] = 1; /* STANDIN: PF view */
        PF[1] = 1; /* STANDIN: PF view */
        PF[2] = 1; /* STANDIN: PF view */
        PF[3] = 1; /* STANDIN: PF view */
        break;
    case 0x58:
        if (PARTY_BASE[who].cls[0] == CLASS_PALADIN) spell_turn_undead(who, 1);
        else spell_turn_undead(who, 0);
        r = -2;
        break;
    case 0x5e:
        r = spell_pray_boost(who);
        break;
    case 0x5f:
        r = spell_study_boost(who);
        break;
    }
    clock_state_pop();
    g_world_active = 1;
    return r;
}

#undef PF
#undef MTF
#undef MONSTERS_VIEW
#undef MONSTERS_VIEW
#undef PARTY_BASE
#undef g_monster_types
#undef missile_launch
#undef snd_sfx_queue
#undef MTF

/* Data of these modules: message formats, missile dice (count, sides, add, multiply by level), spell animations, turning table, spell item numbers. */
char *g_effect_possessive_fmt = "%s's ";
char *g_effect_wears_off = " wears off.";
char *g_missile_unload_error = "error unloading spell.";
char *g_cast_where_prompt = "where do you wish to cast the spell?";
char *g_cast_no_monsters = "no visible creatures upon which to cast this spell.";
char *g_cast_pick_monster = "upon which creature is the spell to be cast? (esc aborts)";
char *g_member_resurrected = "%s is resurrected.";
char *g_member_not_resurrectable = "%s cannot be resurrected.";
char *g_no_resurrect_elf = "you cannot resurrect an elf.";
char *g_cast_pick_member = "cast spell on which character?";
char *g_member_still_alive = "%s is still alive.";
unsigned char g_missile_dice[36] = { 1, 6, 0, 1, 1, 6, 0, 1, 2, 4, 0, 0, 1, 4, 1, 1, 4, 6, 0, 0, 1, 4, 0, 1, 1, 4, 0, 1, 1, 4, 0, 1, 1, 2 };
struct T13_FX g_spell_fx_anims[6] = {
    0x42, 0x138, 4, 0xf, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 1, 5, 0, 0, 0, 0, 0,
    0x43, 0x138, 4, 0x11, 0, 1, 2, 3, 2, 4, 2, 3, 2, 4, 2, 3, 2, 4, 2, 1, 0, 0, 0, 0,
    0x44, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x45, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x46, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x47, 0x114, 4, 8, 0, 1, 2, 3, 4, 5, 6, 7
};
signed char g_turn_undead_table[24] = {
    0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x14, 0x13, 0x10, 0xd, 10, 7, 4, 0,
    0, -1, -1, -2, -2, -2, -2, -2
};
short g_spell_item_ids[9] = { 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86 };
