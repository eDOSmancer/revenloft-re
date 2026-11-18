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
int missile_hit_monsters(struct PRJ *missile, int is_spell)
{
    int affected; int amount; int row_lo; struct monster_type *mon_type; int col_hi; struct item_type *item; int row_hi; int mon_type_id; int level_mult; int result; unsigned char *dice; int col_lo; int i; int caster;
    result = 1;
    if (is_spell) {
        dice = g_missile_dice + missile->type * 4;
        caster = missile->owner;
        if (caster == 4) level_mult = 3;
        else {
            if (CLASS_MAGE == PARTY_BASE[caster].cls[0]) level_mult = PARTY_BASE[caster].level[0];
            if (CLASS_MAGE == PARTY_BASE[caster].cls[1]) level_mult = PARTY_BASE[caster].level[1];
            if (PARTY_BASE[caster].cls[2] == CLASS_MAGE) level_mult = PARTY_BASE[caster].level[2];
        }
    }
    for (i = 0; i < B00075618_b1.n_monsters; i += 1) {
        if (g_monsters[i].dead) continue;
        col_hi = g_monsters[i].col;
        row_hi = g_monsters[i].row;
        col_lo = col_hi;
        row_lo = row_hi;
        mon_type_id = g_monsters[i].type;
        mon_type = &((struct monster_type *)g_monster_types)[mon_type_id];
        if (mon_type_id >= 0x22 && 0x50 != mon_type_id) continue;
        amount = mon_type->radius;
        col_lo -= amount; col_hi = col_hi + amount; row_lo -= amount; row_hi = row_hi + amount;
        if ((unsigned)missile->col < (unsigned)col_lo || (unsigned)col_hi < (unsigned)missile->col || (unsigned)row_lo > (unsigned)missile->row || (unsigned)row_hi < (unsigned)missile->row) continue;
        if (is_spell) {
            affected = 1;
            switch (missile->type) {
            case 0: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 0x21) affected = 0; break;
            case 1: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 3) affected = 0; break;
            case 2: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 9) affected = 0; break;
            case 3: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 9) affected = 0; break;
            case 4: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 0x21) affected = 0; break;
            case 5: case 6: if (((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 1) affected = 0; break;
            }
            if (affected) {
                amount = FUN_0002c328(dice[0], dice[1], dice[2], 0);
                if (dice[3]) amount *= level_mult;
                combat_damage_monster(&g_monsters[i], (unsigned char *)mon_type, i, amount, 0);
            }
            result = 0;
        } else {
            item = &ITEMS[missile->type];
            result = 0;
            if (missile->type == 0x5a) {
                amount = FUN_0002c328(item->dmg_dice, item->dmg_sides, item->dmg_add, 0);
                combat_damage_monster(&g_monsters[i], (unsigned char *)mon_type, i, amount, 1);
                if (!(((struct monster_type *)g_monster_types)[g_monsters[i].type].immunity & 3)) combat_damage_monster(&g_monsters[i], (unsigned char *)mon_type, i, 0x14, 0);
                missile->st = 1;
            } else if (item_is_throwable(missile->type) && item->dmg_dice) {
                amount = FUN_0002c328(item->dmg_dice, item->dmg_sides, item->dmg_add, item->enchantment);
                { int cq; cq = amount; amount = cq; } /* STANDIN: copy out and back, +savings on the roll web damage so the missile->type reload wins the 802 tie (EAX/EDX as in the original) */
                if (missile->type == 0x58 && (((struct monster_type *)g_monster_types)[g_monsters[i].type].flags & 0x20)) {
                    missile->st = 1;
                    amount = g_monsters[i].hp;
                }
                combat_damage_monster(&g_monsters[i], (unsigned char *)mon_type, i, amount, 1);
            }
        }
    }
    return result;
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
void missile_hit_party(struct MS *missile, int is_spell)
{
    unsigned char *dice; int member_off; int kind_or_owner, level_mult, member, damage, save_bonus;
    unsigned x_lo, x_hi, y_hi, y_lo;
    x_lo = x_hi = PARTY_X_UNSIGNED;
    y_lo = y_hi = PARTY_Y_UNSIGNED;
    if (is_spell) {
        kind_or_owner = missile->type;
        dice = g_missile_dice + kind_or_owner * 4;
        kind_or_owner = missile->own;
        if (kind_or_owner == 4) level_mult = 3;
        else if (kind_or_owner == 7) level_mult = 5;
        else {
            if (PARTY_BASE[kind_or_owner].cls[0] == CLASS_MAGE) level_mult = PARTY_BASE[kind_or_owner].level[0];
            if (PARTY_BASE[kind_or_owner].cls[1] == CLASS_MAGE) level_mult = PARTY_BASE[kind_or_owner].level[1];
            if (PARTY_BASE[kind_or_owner].cls[2] == CLASS_MAGE) level_mult = PARTY_BASE[kind_or_owner].level[2];
        }
    } else if (missile->type == 0x59 || missile->type == 0x57) {
        missile->hit = 0;
        return;
    }
    x_lo -= 0x8fa0;
    y_lo -= 0x8fa0;
    x_hi += 0x8fa0;
    y_hi += 0x8fa0;
    if (missile->b < x_lo || x_hi < missile->b || missile->a < y_lo || y_hi < missile->a) return;
    for (member = 0, member_off = 0; member < 4; member++, member_off += MEMBER_SIZE) {
        if (*(unsigned short *)((char *)&g_member0_flags + member_off) & 0xf240) continue;
        if (party_find_npc("VLADISLAV") == member) continue;
        if (is_spell) {
            save_bonus = 0;
            damage = FUN_0002c328(dice[0], dice[1], dice[2], 0);
            if (dice[3]) damage = level_mult * damage;
            if (missile->type == 0) {
                if (party_wears_ring(member, 0x44) || (*(int *)((char *)&g_member0_effects_hi + member_off) & 8)) {
                    damage = level_mult * FUN_0002c328(dice[0], dice[1] - 2, dice[2], 0);
                    save_bonus = 2;
                } else save_bonus = 0;
            } else if (missile->type == 1) {
                if (*(short *)((char *)&g_member0_hand0 + member_off) == 0x67 || *(short *)((char *)&g_member0_hand1 + member_off) == 0x67) {
                    damage = level_mult * FUN_0002c328(dice[0], dice[1] - 2, dice[2], 0);
                    save_bonus = 2;
                } else save_bonus = 0;
            }
            if (combat_saving_throw_spell(member, save_bonus)) damage /= 2;
            if (damage) combat_damage_member(member, damage);
        } else {
            if (ITEMS[missile->type].dmg_dice) damage = FUN_0002c328(ITEMS[missile->type].dmg_dice, ITEMS[missile->type].dmg_sides, ITEMS[missile->type].dmg_add, 0);
            else damage = FUN_0002c328(1, 2, 0, 0);
            combat_damage_member(member, damage);
            missile->hit = 0;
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
void missile_play_sound(struct MS *missile)
{
    int dy, dx, sound, delta;
    { extern int g_view_param_a; int delta; delta = g_view_param_a; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes the party cell words 0x755d2 / 0x755d6 had as globals of their own (they are views of the position ints) */

    delta = ((short *)&missile->a)[1] - ((short *)&g_party_y)[1]; /* STANDIN: one reused difference local delta for both abs() arguments: one conflict node fewer (21 -> 20), decides the savings-6 / dx operand ties */
    dy = abs(delta);
    delta = ((short *)&missile->b)[1] - g_party_col; /* STANDIN: second use of the reused difference local delta (see above) */
    dx = abs(delta);
    sound = -1;
    switch (missile->type) {
    case 0: sound = 0x1c; break;
    case 1: sound = 0x37; break;
    case 4: sound = 0x1e; break;
    case 6: sound = 0x39; break;
    }
    if (missile->own >= 4 && !g_level_map[missile->cell].seen && (dy >= 10 || dx >= 10)) return;
    if (sound != -1) snd_sfx_queue((char *)(g_snd_base_combat + sound), 0xff, 1, 1);
}

extern void hud_msg_post(char *), hud_msg_draw(void), gfx_page_show_back(void), hud_msg_expire(void), ui_click_flush(void); extern int mouse_poll_buttons(void);
extern unsigned char g_opt_step_movement; extern char *g_cast_where_prompt; extern short g_mouse, g_mouse_col; extern int g_party_facing;
/* Asks the player for a direction: with step movement off, posts the prompt and waits for a click inside the view (x 4..0x103,
   y 0x20..0x11f); mode 1 returns a bearing in degrees (the facing offset by the click column, 0..359), mode 0 the click column.
   With step movement on, returns the party facing (mode 1) or 0x80 (mode 0) without asking. */
int spell_pick_direction(int mode)
{
    int click_x, click_y, bearing;
    if (g_opt_step_movement == 0) {
        hud_msg_post(g_cast_where_prompt);
        hud_msg_draw();
        gfx_page_show_back();
        do {
            while (mouse_poll_buttons()) ;
            while (!mouse_poll_buttons()) ;
            click_x = g_mouse;
            click_y = g_mouse_col;
        } while (click_x < 4 || click_x >= 0x104 || click_y < 0x20 || click_y >= 0x120);
        if (mode) {
            bearing = g_party_facing - (click_y - 0xa0) / 3;
            if (bearing < 0) bearing += 360;
            if (bearing >= 360) bearing -= 360;
        } else bearing = click_y - 0x20;
        hud_msg_expire();
        ui_click_flush();
    } else if (mode) bearing = g_party_facing;
    else bearing = 0x80;
    return bearing;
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
    int order, entry; char *ent;
    for (order = g_view_draw_count[g_draw_page ^ 1] - 1; order >= 0; order--) {
        for (entry = 0; entry < g_view_draw_count[g_draw_page ^ 1]; entry++) {
            if (*(unsigned short *)((char *)&g_draw_list0_order + (g_draw_page ^ 1) * 0x2260 + entry * 0x16) == order) break;
        }
        ent = BTN(g_draw_page ^ 1, entry * 0x16);
        if (*(unsigned short *)(ent + 8) == 0 && mon_type_is_hostile(g_monsters[*(unsigned short *)(ent + 6)].type) && view_sprite_screen_box(ent, 0)
            && x >= *(unsigned short *)(ent + 0xe) && x < *(unsigned short *)(ent + 0x10) && y >= *(unsigned short *)(ent + 0x12) && y < *(unsigned short *)(ent + 0x14))
            return *(unsigned short *)(ent + 6);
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
    int entry, entry_off, picked, cancelled, click_x, click_y;
    for (entry = 0, entry_off = 0; entry <= g_view_draw_count[g_draw_page ^ 1]; entry_off += 0x16, entry++) {
        if (*(short *)((char *)&g_draw_list0_kind + (g_draw_page ^ 1) * 0x2260 + entry_off) == 0) break;
    }
    if (entry == g_view_draw_count[g_draw_page ^ 1]) {
        hud_msg_post(g_cast_no_monsters);
        hud_msg_draw();
        return -1;
    }
    hud_msg_post(g_cast_pick_monster);
    picked = -1;
    cancelled = 0;
    hud_msg_draw();
    gfx_page_show_back();
    do {
        while (mouse_poll_buttons()) {
            if (pf_key_peek() == 0x1b) { cancelled = 1; break; }
        }
        if (cancelled) break;
        while (!mouse_poll_buttons()) {
            if (pf_key_peek() == 0x1b) { cancelled = 1; break; }
        }
        if (cancelled) break;
        if ((*(struct MS *)&g_mouse).b & 2) break;
        click_x = (*(struct MS *)&g_mouse).x;
        click_y = (*(struct MS *)&g_mouse).y;
        if (click_x >= 4 && click_x < 0x104 && click_y >= 0x20 && click_y < 0x120) {
            picked = spell_monster_at_point(click_x, click_y - 0x20);
            if (picked != -1) break;
        }
    } while (picked == -1);
    hud_msg_expire();
    ui_click_flush();
    return picked;
}

#undef MS
#include "chars.h"

extern int g_party_x, g_party_y;
#define SLOT(i,k) (*(short *)(CHAR_REC(i) + 0x40 + (k) * 2))
/* Puts one of two items into the first free pack slot of member `i`: item `a` when flag is set (result 0), else item `b` (result 1);
   when the pack is full the chosen item is dropped on the floor at the party position (floor_item_drop with the matching parameter c or d). */
int party_give_item_or_drop(int item_a, int item_b, int ident_a, int ident_b, int take_a, int member)
{
    int slot, result;
    for (slot = 0; slot < 12; slot++) {
        if (SLOT(member, slot) == -1) {
            if (take_a) { result = 0; SLOT(member, slot) = item_a; }
            else { result = 1; SLOT(member, slot) = item_b; }
            break;
        }
    }
    if (slot == 12) {
        if (take_a) { floor_item_drop(0x80, item_a, ident_a, g_party_x, g_party_y, 1, 0); result = 0; }
        else { floor_item_drop(0x80, item_b, ident_b, g_party_x, g_party_y, 1, 0); result = 1; }
    }
    return result;
}

#undef SLOT

extern struct open_container g_open_container[];
#define PARTY_BASE ((struct party_member *)&g_party)
/* Puts item `it` into the hands of member `i` (used by spells that conjure a weapon or shield): item 0x80 takes both hands, item 0xa5
   (a shield) goes into each hand that is free or holds ammunition, any other item into one hand. What the hands held is returned
   to the pack or dropped (party_give_item_or_drop); spell items (0x7e..0x86) in a hand block the spell. Redraws both hand boxes,
   plays sound `snd` when non-negative and, when `bit` is not -1, sets that item effect bit with a timer of a * b ticks in slot k.
   Returns 0 when the hands cannot take it. */
int spell_conjure_hand_item(int item, int member, int sound, int effect_bit, int timer_slot, int dur_units, int unit_ticks)
{
    unsigned hand0, hand1; int ident0, ident1, hand1_ok, hand, hand0_ok, result, box_y0, box_y1; /* STANDIN: box_y0 / box_y1 name the two redraw x values (tail allocation order); hand1_ok declared after ident1 and ahead of hand / hand0_ok (ids: the hand1 / hand1_ok rough-sort tie at 11 goes to hand1_ok, hand0 stays first in the pass-1 tie at 22) */

    hand0 = PARTY_BASE[member].inv[SLOT_HAND0];
    hand1 = PARTY_BASE[member].inv[SLOT_HAND1];
    ident0 = party_slot_identified(member, 0xe);
    ident1 = party_slot_identified(member, 0xf);
    if (effect_bit != -1 && (PARTY_BASE[member].item_effects & effect_bit)) return 0;
    result = 1;
    hand1_ok = 1;
    hand0_ok = 1;
    hand = 0;
    if (hand0 >= 0x7e && hand0 <= 0x86) hand0_ok = 0;
    { int c; c = hand0_ok; hand0_ok = c; } /* STANDIN: copy out and back: +4 savings for hand0_ok (ties hand, sorted ahead), no code */
    if (hand1 >= 0x7e && hand1 <= 0x86) hand1_ok = 0;
    { int c; c = hand1_ok; hand1_ok = c; } /* STANDIN: copy out and back: hand1_ok rough savings 9 -> 11 (ties hand1 in the last RoughSortTemps; real 18 -> 22 ties hand0 / hand1, no code change) */
    if (!hand0_ok && !hand1_ok) return 0;
    if (item == 0xa5) {
        if (!hand0_ok || hand0 == -1) hand0_ok = 0; /* STANDIN: the test split around the block (the two hand0_ok = 0 blocks merge after allocation) */
        else {
            struct item_type *p, *c; unsigned o; /* STANDIN: block locals for the class test */
            o = hand0 * sizeof(struct item_type); /* STANDIN: offset named so the pointer load starts after item */
            p = ITEMS; c = p; p = c; /* STANDIN: copy out and back: pointer load savings 8 -> 12, allocated before the sum (EAX) */
            if (((struct item_type *)((char *)p + o))->cls != ITEM_CLASS_BULLET || hand0 == item) hand0_ok = 0; /* STANDIN: ITEMS[hand0].cls through p / o */
        }
        if (!hand1_ok || hand1 == -1 || ITEMS[hand1].cls != ITEM_CLASS_BULLET || hand1 == item) hand1_ok = 0;
    } else if (item == 0x80) {
        if (!hand0_ok || !hand1_ok) return 0;
        if (hand0_ok && hand0 != -1) party_give_item_or_drop(hand0, hand1, ident0, ident1, 1, member);
        if (hand1_ok && hand1 != -1) party_give_item_or_drop(hand0, hand1, ident0, ident1, 0, member);
        hand = 1;
    } else if (hand0 == -1) hand = 0;
    else if (hand1 == -1) hand = 1;
    else hand = party_give_item_or_drop(hand0, hand1, ident0, ident1, hand0_ok, member);
    if (hand == 1) {
        g_open_container[member].kind = -1;
        g_open_container[member].type = -1;
        g_open_container[member].state = -1;
        g_open_container[member].item = -1;
    }
    if (item == 0x80) {
        PARTY_BASE[member].inv[SLOT_HAND0] = item;
        PARTY_BASE[member].inv[SLOT_HAND1] = item;
        party_set_slot_identified(member, 0xe, 0);
        party_set_slot_identified(member, 0xf, 0);
    } else if (item == 0xa5) {
        if (!hand0_ok && !hand1_ok) result = 0;
        else {
            if (hand0_ok) {
                PARTY_BASE[member].inv[SLOT_HAND0] = item;
                party_set_slot_identified(member, 0xe, 0);
            }
            if (hand1_ok) {
                PARTY_BASE[member].inv[SLOT_HAND1] = item;
                party_set_slot_identified(member, 0xf, 0);
            }
        }
    } else {
        PARTY_BASE[member].inv[SLOT_HAND0 + hand] = item;
        party_set_slot_identified(member, hand + 0xe, 0);
        result = 1;
    }
    hud_draw_hand_button(member, hand, -1);
    hud_draw_hand_button(member, hand ^ 1, -1);
    if (sound >= 0) {
        snd_sfx_queue((char *)(g_snd_base_combat + sound), 0xff, 0, 1);
        snd_sfx_flush_queue();
    }
    box_y0 = hand * 33 + 4 + member % 2 * 0x35 + member / 2 * 0xd3;
    gfx_page_copy_region(g_draw_page, 0x114, box_y0, 0x20, 0x10);
    box_y1 = (hand ^ 1) * 33 + 4 + member % 2 * 0x35 + member / 2 * 0xd3;
    gfx_page_copy_region(g_draw_page, 0x114, box_y1, 0x20, 0x10);
    if (effect_bit != -1) {
        PARTY_BASE[member].item_effects |= effect_bit;
        PARTY_BASE[member].item_timer[timer_slot] = dur_units * unit_ticks + clock_game_ticks();
    }
    return result;
}

#undef PARTY_BASE
#define FX T13_FX
struct FX { int img, x, y; unsigned char n, fr[20]; };
extern void sys_wait_ticks(unsigned, int);
extern struct FX g_spell_fx_anims[]; extern unsigned char g_portrait_dirty;  extern int g_res_base_hud, g_draw_page; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
/* Plays the spell effect animation `fx` (g_spell_fx_anims) over the portrait of party member `who`, or over every member still
   standing when `all` is set; one frame per three ticks. */
void spell_play_fx(int who, int anim_index, int all_members)
{
    struct FX *anim; unsigned char *frame, *frame_all, *frame_ptr; int panel_y, step, step_all, member;
    anim = &g_spell_fx_anims[anim_index];
    frame = anim->fr;
    if (!all_members) {
        panel_y = who % 2 * 0x35 + who / 2 * 0xd3;
        for (step = 0; step < anim->n; step++) {
            sys_frame_mark();
            (&g_portrait_dirty)[who] = 1;
            hud_draw_party_panels(0);
            gfx_draw_res(*frame, anim->x, panel_y + anim->y, g_res_base_hud + anim->img, 0);
            if (anim_index == 5) gfx_draw_res(*frame, anim->x, panel_y + 0x21 + anim->y, g_res_base_hud + anim->img, 0);
            gfx_page_copy_region(g_draw_page, 0x113, panel_y, 0x7d, 0x35);
            snd_sfx_flush_queue();
            frame++;
            sys_wait_ticks(3, 0);
        }
    } else {
        for (step_all = 0, frame_all = frame; step_all < anim->n; frame_all++, step_all++) {
            sys_frame_mark();
            frame_ptr = frame_all;
            for (member = 0; member < 4; member++) {
                if (g_member0_flags[member * 0x124] < 0x4000) {
                    panel_y = member % 2 * 0x35 + member / 2 * 0xd3;
                    (&g_portrait_dirty)[member] = 1;
                    hud_draw_party_panels(0);
                    gfx_draw_res(*frame_ptr, anim->x, panel_y + anim->y, g_res_base_hud + anim->img, 0);
                    if (anim_index == 5) gfx_draw_res(*frame_ptr, anim->x, panel_y + 0x21 + anim->y, g_res_base_hud + anim->img, 0);
                }
            }
            gfx_page_copy_region(g_draw_page, 0x113, 0, 0x7d, 0x140);
            snd_sfx_flush_queue();
            sys_wait_ticks(3, 0);
        }
    }
    (&g_portrait_dirty)[who] = 1;
    hud_draw_party_panels(0);
    gfx_page_copy_region(g_draw_page, 0x113, panel_y, 0x7d, 0x35);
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
int spell_apply_cure(int spell, int target, int caster)
{
    int result = 1;
    int amount;
    switch (spell) {
    case -1:
        FL1(target) &= 0xf3;
        PARTY_BASE[target].hp += FUN_0002c328(result, 4, 0, 8);
        if (PARTY_BASE[target].hp > PARTY_BASE[target].hp_max) PARTY_BASE[target].hp = PARTY_BASE[target].hp_max;
        break;
    case 0x7b:
        if (!(PARTY_BASE[target].status & MEMBER_DEAD)) {
            sprintf(g_text_buf, g_member_still_alive, PARTY_BASE[target].name);
            result = 0;
            hud_msg_post(g_text_buf);
            break;
        }
        if (PARTY_BASE[target].status & MEMBER_GONE) break;
        if (PARTY_BASE[target].race != RACE_ELF) {
            if (PARTY_BASE[target].level[0] == 0 || PARTY_BASE[target].level[1] == 0 || PARTY_BASE[target].level[2] == 0) {
                sprintf(g_text_buf, g_member_not_resurrectable, PARTY_BASE[target].name);
                hud_msg_post(g_text_buf);
                result = 0;
            } else if (PARTY_BASE[target].b37 && PARTY_BASE[target].b37 - PARTY_BASE[target].b36 < 5) {
                PARTY_BASE[target].hp = 1;
                FL1(target) &= 0xbf;
                (&g_portrait_dirty)[target] = 1;
                PARTY_BASE[target].b37--;
                sprintf(g_text_buf, g_member_resurrected, PARTY_BASE[target].name);
                result = 1;
                hud_msg_post(g_text_buf);
            } else {
                sprintf(g_text_buf, g_member_not_resurrectable, PARTY_BASE[target].name);
                result = 0;
                hud_msg_post(g_text_buf);
            }
        } else {
            hud_msg_post(g_no_resurrect_elf);
            result = 0;
        }
        break;
    case 0x51:
        amount = FUN_0002c328(result, 8, 0, 0);
        if (PARTY_BASE[caster].st132 & 0x8000) {
            PARTY_BASE[caster].st132 &= 0xffff7fff;
            amount = 8;
        }
        PARTY_BASE[target].hp += amount;
        if (PARTY_BASE[target].hp > PARTY_BASE[target].hp_max) PARTY_BASE[target].hp = PARTY_BASE[target].hp_max;
        break;
    case 0x6e:
        amount = FUN_0002c328(2, 8, 0, result);
        if (PARTY_BASE[caster].st132 & 0x8000) {
            amount = 0x10;
            PARTY_BASE[caster].st132 &= 0xffff7fff;
        }
        PARTY_BASE[target].hp += amount;
        if (PARTY_BASE[target].hp > PARTY_BASE[target].hp_max) PARTY_BASE[target].hp = PARTY_BASE[target].hp_max;
        break;
    case 0x78:
        amount = FUN_0002c328(3, 8, 0, 3);
        if (PARTY_BASE[caster].st132 & 0x8000) {
            amount = 0x1b;
            PARTY_BASE[caster].st132 &= 0xffff7fff;
        }
        PARTY_BASE[target].hp += amount;
        if (PARTY_BASE[target].hp > PARTY_BASE[target].hp_max) PARTY_BASE[target].hp = PARTY_BASE[target].hp_max;
        break;
    case 0x82:
        PARTY_BASE[target].status &= 0x1c0;
        (&g_portrait_dirty)[target] = 1;
        PARTY_BASE[target].hp = PARTY_BASE[target].hp_max;
        break;
    case 0x71:
        if (PARTY_BASE[target].status & MEMBER_POISONED) FL1(target) &= 0xf7;
        break;
    case 0x64:
        if (PARTY_BASE[target].status & MEMBER_DISEASED) FL1(target) &= 0xfb;
        break;
    case 0x68:
        if (PARTY_BASE[target].status & MEMBER_PARALYSED) FL1(target) &= 0xef;
        break;
    case 0x57:
        amount = party_class_level(result, caster) * 2;
        PARTY_BASE[target].hp += amount;
        if (PARTY_BASE[target].hp > PARTY_BASE[target].hp_max) PARTY_BASE[target].hp = PARTY_BASE[target].hp_max;
        break;
    }
    return result;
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
int spell_cast_on_member(int effect_mask, int spell_or_effect, int anim, int duration, int sound, int caster, int is_cure, int tick_unit)
{
    int box, target, click_y, saved_panel0, done, saved_panel1, result, click_x;

    (&g_portrait_dirty)[0] = 1;
    (&g_portrait_dirty)[1] = 1;
    (&g_portrait_dirty)[2] = 1;
    (&g_portrait_dirty)[3] = 1;
    saved_panel0 = g_spellpanel_open;
    g_spellpanel_open = 0;
    saved_panel1 = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
    hud_msg_post(g_cast_pick_member);
    hud_msg_draw();
    done = 0;
    result = 1;
    while (!done) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if ((*(struct MS *)&g_mouse).b & 2) {
            result = 0;
            done = 1;
        } else {
            click_x = (*(struct MS *)&g_mouse).x;
            click_y = (*(struct MS *)&g_mouse).y;
            for (box = 4; box <= 16; box += 4) {
                if (click_x >= g_click_boxes[box][0] && click_x <= g_click_boxes[box][2] && click_y >= g_click_boxes[box][1] && click_y <= g_click_boxes[box][3]) {
                    target = box / 4 - 1;
                    if (spell_or_effect == 0x7b) {
                        if (PARTY_BASE[target].status & MEMBER_GONE) break;
                    } else if (spell_or_effect == 0x68) {
                        if (!(PARTY_BASE[target].status & MEMBER_PARALYSED)) break;
                    } else if (spell_or_effect == 0x71) {
                        if (!(PARTY_BASE[target].status & MEMBER_POISONED)) break;
                    } else if (spell_or_effect == 0x5d) {
                        if (!(PARTY_BASE[target].status & MEMBER_POISONED)) break;
                    } else if (spell_or_effect == 0x64) {
                        if (!(PARTY_BASE[target].status & MEMBER_DISEASED)) break;
                    } else if (PARTY_BASE[target].status >= MEMBER_DEAD) break;
                    if (sound >= 0) snd_sfx_queue(g_snd_base_combat + sound, 0xff, 0, 1);
                    if (anim >= 0) {
                        spell_play_fx(target, anim, 0);
                        if (!is_cure) {
                            PARTY_BASE[target].effects |= effect_mask;
                            if (duration) PARTY_BASE[target].effect_timer[spell_or_effect] = clock_game_ticks() + duration * tick_unit;
                            if (effect_mask == 0x40) PARTY_BASE[target].unk_1f2 += FUN_0002c328(1, 4, 0, party_class_level(4, caster) / 2);
                            if (effect_mask == 0x800) PARTY_BASE[target].absorb_extra += FUN_0002c328(1, 8, 0, 0);
                        } else result = spell_apply_cure(spell_or_effect, target, caster);
                    } else result = spell_apply_cure(spell_or_effect, target, caster);
                    if (spell_or_effect == 0) {
                        PARTY_BASE[target].effect_timer[0] = 0;
                        PARTY_BASE[target].armour_absorb = party_class_level(4, target) + 8;
                    }
                    done = 1;
                    break;
                }
            }
        }
    }
    hud_msg_expire();
    g_spellpanel_open = saved_panel0;
    g_spellpanel_open_1 = saved_panel1;
    (&g_portrait_dirty)[0] = 1;
    (&g_portrait_dirty)[1] = 1;
    (&g_portrait_dirty)[2] = 1;
    (&g_portrait_dirty)[3] = 1;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    hud_draw_party_panels(1);
    ui_click_flush();
    return result;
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
void spell_party_buff(int caster)
{
    int member, member_off, duration;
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
    spell_play_fx(caster, 2, 1);
    g_spellpanel_open = g_ui_saved_panel_left;
    g_spellpanel_open_1 = g_ui_saved_panel_right;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    hud_draw_party_panels(1);
    for (member = 0, member_off = 0; member < 4; member++, member_off += MEMBER_SIZE) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + member_off) & 0x8000)) {
            (&g_portrait_dirty)[member] = 1;
            *(int *)((char *)&g_member0_effects_hi + member_off) |= 0x20;
            duration = party_class_level(3, caster) * 0x438;
            *(int *)((char *)&g_member0_timer21 + member_off) = clock_game_ticks() + duration;
        }
    }
}

#include "chars.h"
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)

extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
/* Invisibility cast by member `i`: plays a sound and the animation over the caster and sets Invisible on the caster
   (the loop marks all members who are not gone, but the bit goes to member i). */
void spell_invisibility(int caster)
{
    int member, member_off;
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
    spell_play_fx(caster, 2, 1);
    g_spellpanel_open = g_ui_saved_panel_left;
    g_spellpanel_open_1 = g_ui_saved_panel_right;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    hud_draw_party_panels(1);
    for (member = 0, member_off = 0; member < 4; member++, member_off += MEMBER_SIZE) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + member_off) & 0x8000)) {
            (&g_portrait_dirty)[member] = 1;
            g_party[caster].effects |= EFFECT_INVISIBLE;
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
int spell_pray_boost(int member)
{
    int duration, bonus, result;
    if (CH(g_member0_effects_byte1, member) & 0x10) {
        result = 0;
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
        spell_play_fx(member, 2, 0);
        g_spellpanel_open = g_ui_saved_panel_left;
        g_spellpanel_open_1 = g_ui_saved_panel_right;
        if (g_spellpanel_open) g_spellpanel_open = 2;
        if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        hud_draw_party_panels(1);
        CH(g_member0_effects_byte1, member) |= 0x10;
        duration = party_class_level(3, member) * 0x438;
        CH(g_party[0].effect_timer[12], member) = clock_game_ticks() + duration;
        bonus = party_class_level(3, member) / 3;
        bonus++;
        if (CH8(g_party[0].race, member) == 2) {
            if (CH8(g_party[0].ability[ABIL_STR][AB_ROLLED], member) + bonus > 0x11) bonus = 0x11 - CH8(g_party[0].ability[ABIL_STR][AB_ROLLED], member);
        } else {
            if (CH8(g_party[0].ability[ABIL_STR][AB_ROLLED], member) + bonus > 0x12) bonus = 0x12 - CH8(g_party[0].ability[ABIL_STR][AB_ROLLED], member);
        }
        CH(g_party[0].strength_boost, member) = member_add_strength(member, bonus);
        result = 1;
    }
    return result;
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
int spell_study_boost(int member)
{
    int duration, bonus, result;
    if (CH(g_member0_effects_byte1, member) & 0x20) {
        result = 0;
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
        spell_play_fx(member, 2, 0);
        g_spellpanel_open = g_ui_saved_panel_left;
        g_spellpanel_open_1 = g_ui_saved_panel_right;
        if (g_spellpanel_open) g_spellpanel_open = 2;
        if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        hud_draw_party_panels(1);
        CH(g_member0_effects_byte1, member) |= 0x20;
        duration = party_class_level(3, member) * 0x438;
        CH(g_party[0].effect_timer[13], member) = clock_game_ticks() + duration;
        bonus = party_class_level(3, member) / 3 + 1;
        if (CH8(g_party[0].race, member) == 2 || CH8(g_party[0].race, member) == 5) {
            if (CH8(g_party[0].ability[ABIL_DEX][AB_CUR], member) + bonus > 0x13) bonus = 0x13 - CH8(g_party[0].ability[ABIL_DEX][AB_CUR], member);
        } else {
            if (CH8(g_party[0].ability[ABIL_DEX][AB_CUR], member) + bonus > 0x12) bonus = 0x12 - CH8(g_party[0].ability[ABIL_DEX][AB_CUR], member);
        }
        CH(g_party[0].dex_boost, member) = bonus;
        CH8(g_party[0].ability[ABIL_DEX][AB_CUR], member) += bonus;
        result = 1;
    }
    return result;
}

#undef CH
#undef CH8
#include "world.h"
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
 extern unsigned char *level_find_cell_object(int, int);
#include "records.h"

/* Wizard Lock: sound, then sets the lock bit (0x40) of the door object (type 1) in the map cell seen in view column `i`.
   NOTE (original behaviour): the cell's coordinates are computed as pos % width and pos % height; the row should be pos / width. */
void spell_lock_door(int column)
{
    int cell_index = g_view_columns[column].cell;
    int cell_x, cell_y;
    unsigned char *object;
    cell_x = cell_index % B00075618_b1.width;
    cell_y = cell_index % B00075618_b1.height;
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x49, 0xff, 0, 1);
    object = level_find_cell_object(cell_x, cell_y);
    if (object && object[0] == 1) *(int *)(object + 1) |= 0x40;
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
void spell_knock(int column)
{
    int cell_index = g_view_columns[column].cell;
    int cell_x, cell_y, saved_open; struct OBJ *object;
    cell_x = cell_index % B00075618_b1.width;
    cell_y = cell_index % B00075618_b1.height;
    snd_sfx_queue(((char *)g_snd_base_combat) + 0x32, 0xff, 0, 1);
    object = level_find_cell_object(cell_x, cell_y);
    if (object) {
        if (object->kind == 1) {
            if (*(int *)((char *)object + 1) & 0x40) *(int *)((char *)object + 1) &= ~0x40;
            else if (object->c6) {
                saved_open = object->open;
                object->open = 1;
                door_try_toggle(cell_x, cell_y, object);
                object->open = saved_open;
            }
        } else if (object->kind == 4) {
            if (interact_lock_key_pickable(object->c6)) {
                script_run_trigger(object->c2);
                *(int *)((char *)object + 1) &= ~4;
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
    int first, end, member, effect;
    if (who == -1) { first = 0; end = 4; }
    else { first = who; end = who + 1; }
    for (member = first; member < end; member++) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + member * MEMBER_SIZE) & 0x8000))
            for (effect = 0; effect < 0x1a; effect++) if (CH(member, g_party[0].effects) & (1 << effect)) spell_effect_expire(member, effect);
    }
    for (member = first; member < end; member++) {
        if (!(*(unsigned short *)((char *)&(*(unsigned short *)&g_member0_flags) + member * MEMBER_SIZE) & 0x8000))
            for (effect = 0; effect < 9; effect++) {
                if (CH(member, g_party[0].item_effects) & (1 << effect)) {
                    CH(member, g_party[0].item_effects) ^= 1 << effect;
                    (&g_portrait_dirty)[member] = 1;
                    *(int *)((char *)&g_member0_item_effects + member * MEMBER_SIZE + 4 + effect * 4) = 0;
                    spell_item_expire(member, effect);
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
    int saved_x, saved_y, step[2];
    saved_x = g_party_x;
    saved_y = g_party_y;
    snd_sfx_queue((*(char **)&g_snd_base_combat) + 0x48, 0xff, 0, 1);
    while (1) {
        move_step_vector(&step[1], &step[0], 0x5000, g_party_facing);
        g_party_x += step[1];
        g_party_y += step[0];
        if (move_can_stand_at(g_party_y, g_party_x, -2) == 0) break;
        view_render_frame();
        gfx_present_page();
    }
    g_party_x = saved_x;
    g_party_y = saved_y;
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
    int mon, row_off, col_off, cell_x, cell_y, first_x, first_y, kills_left, cell_index;
    { extern int g_view_param_a, g_ray_column_base; int d; d = g_view_param_a; d = g_ray_column_base; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes the party cell_index words 0x755d2 / 0x755d6 had as globals of their own (they are views of the position ints) */

    kills_left = FUN_0002c328(4, 20, 0, 0);
    first_x = g_party_col - 1;
    first_y = g_party_row - 1;
    snd_sfx_queue((char *)(g_snd_base_combat + 0x12), 0xff, 0, 1);
    for (row_off = 0; row_off < 2; row_off++) {
        if (first_y + row_off >= 0 && first_y + row_off < B00075618_b1.height) {
            cell_y = first_y + row_off;
            for (col_off = 0; col_off < 2; col_off++) {
                cell_x = first_x + col_off;
                if (cell_x >= 0 && cell_x < B00075618_b1.width) {
                    cell_index = B00075618_b1.width * cell_y + cell_x;
                    for (mon = 0; mon < B00075618_b1.n_monsters; mon++) {
                        if (!MONSTERS_VIEW[mon].dead && mon_type_is_hostile(MONSTERS_VIEW[mon].type) && MONSTERS_VIEW[mon].type != 8 && MONSTERS_VIEW[mon].cell == cell_index) {
                            if (kills_left <= 0) return;
                            if (!((struct MT *)(g_monster_types + MONSTERS_VIEW[mon].type * 0x45))->nokill) {
                                kills_left--;
                                combat_damage_monster(&MONSTERS_VIEW[mon], g_monster_types + MONSTERS_VIEW[mon].type * 0x45, mon, MONSTERS_VIEW[mon].hp + 1, 0);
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
void spell_ray_fan(int angle_first, int angle_last, int range, int damage, int immunity_mask, int mark_cells, int kind, int sound, int origin_x, int origin_y)
{
    union FX pos_x; int step; int angle; int cell_index; int saved_step_mode; int dx; int done; int rec; int dy; int mon; unsigned char *mon_type; int face_frame; int heading; /* STANDIN: ray step as two scalars dx = d[1], dy = d[0]; declaration order searched (frame slot order) */

    saved_step_mode = g_opt_step_movement;
    g_opt_step_movement = 0;
    for (angle = angle_first; ; angle++) { if (angle > angle_last) break; { /* STANDIN: exit test as angle break (block order: do-loop zero in EDI) */
        int blocked; union FX pos_y; /* STANDIN: block-scoped (late ids: slot order) */
        face_frame = rand(); /* STANDIN: face_frame built in two statements: the hoisted (face_frame & 7) << 6 is computed in face_frame's register */
        face_frame = (unsigned)face_frame * 3 >> 15;
        heading = g_party_facing + angle;
        while (heading < 0) heading += 360;
        while (heading >= 360) heading -= 360;
        move_step_vector(&dx, &dy, 0xa000, heading);
        pos_y.v = origin_y;
        pos_x.v = origin_x;
        while (move_point_near_party(pos_y.v, pos_x.v)) {
            pos_y.v += dy;
            pos_x.v += dx;
        }
        if (pos_y.s.i > B00075618_b1.height || pos_x.s.i > B00075618_b1.width) {
            g_opt_step_movement = saved_step_mode;
            return;
        }
        blocked = 0;
        { int c; c = saved_step_mode; saved_step_mode = c; } /* STANDIN: copy out and back (frame slot order) */
        for (step = 0; step <= range; step++) {
            { int c; c = saved_step_mode; saved_step_mode = c; } /* STANDIN: copy out and back (frame slot order) */
            { int c; c = saved_step_mode; saved_step_mode = c; } /* STANDIN: copy out and back (frame slot order) */
            { int c; c = step; step = c; } /* STANDIN: copy out and back (frame slot order) */
            pos_y.v += dy;
            pos_x.v += dx;
            if (pos_y.s.i >= B00075618_b1.height || pos_x.s.i >= B00075618_b1.width) continue;
            cell_index = pos_y.s.i * B00075618_b1.width + pos_x.s.i;
            if (MAP_CELLS_VIEW[cell_index].door) {
                if (level_door_open_state(cell_index)) blocked = 1;
            } else if (MAP_CELLS_VIEW[cell_index].lo) blocked = 1;
            if (blocked) break;
            if (mark_cells) {
                for (rec = 0; rec < g_missile_count; rec++)
                    if (MISSILES_VIEW[rec].cell == cell_index) break;
            } else rec = g_missile_count;
            if (rec == g_missile_count) {
                MISSILES_VIEW[rec].b.v = pos_x.v;
                MISSILES_VIEW[rec].a.v = pos_y.v;
                if (mark_cells) {
                    MISSILES_VIEW[rec].b.s.f = 0x8000;
                    MISSILES_VIEW[rec].a.s.f = 0x8000;
                }
                MISSILES_VIEW[rec].cell = cell_index;
                MISSILES_VIEW[rec].type = kind;
                MISSILES_VIEW[rec].fr = face_frame;
                if (kind == 8) MISSILES_VIEW[rec].fr = (unsigned)rand() * 3 >> 15;
                g_missile_count++;
                for (mon = 0; mon <= B00075618_b1.n_monsters; mon++) {
                    if (!(MONSTERS_VIEW[mon].fl & 0x2000000) && MONSTERS_VIEW[mon].cell == cell_index && (MONSTERS_VIEW[mon].fl & 0x10000000) && MONSTERS_VIEW[mon].hp != 0) {
                        if (kind == 0xb) {
                            if (MONSTERS_VIEW[mon].type == 8 && MONSTERS_VIEW[mon].hp <= 10) {
                                MONSTERS_VIEW[mon].hp -= 2;
                                combat_damage_monster(&MONSTERS_VIEW[mon], g_monster_types + MONSTERS_VIEW[mon].type * 0x45, mon, 0, 0);
                            }
                        } else {
                            mon_type = g_monster_types + MONSTERS_VIEW[mon].type * 0x45;
                            if (!(*(int *)(mon_type + 0x31) & immunity_mask)) combat_damage_monster(&MONSTERS_VIEW[mon], mon_type, mon, damage, 0);
                        }
                    }
                }
            }
        }
    }} /* STANDIN: closes the break-form angle-loop */
    if (kind == 8 || kind == 0) snd_sfx_queue((char *)(g_snd_base_world + 0x19), 0xff, 0, 1);
    else snd_sfx_queue((char *)(g_snd_base_combat + sound), 0xff, 0, 1);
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
        for (rec = 0; rec < g_missile_count; rec++) {
            if (MISSILES_VIEW[rec].type == kind) {
                missile_remove(rec);
                break;
            }
        }
        if (rec == g_missile_count) done = 1;
    } while (!done);
    g_opt_step_movement = saved_step_mode;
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
void spell_flame_strike(int monster)
{
    int damage, col; char *mon_type;
    col = *(int *)((char *)&g_monster0_col_frac + monster * 0x16);
    *(short *)CORPSE(0xe) = 10;
    *(int *)CORPSE(4) = col;
    *(int *)CORPSE(0) = *(int *)((char *)&(*(int *)&g_monsters) + monster * 0x16);
    *(unsigned short *)CORPSE(0xc) = *(unsigned short *)((char *)&g_monster0_cell + monster * 0x16);
    g_missile_count++;
    damage = FUN_0002c328(6, 8, 0, 0);
    mon_type = g_monster_types + *(unsigned short *)((char *)&g_monster0_type + monster * 0x16) * 0x45;
    if (!(*(int *)(mon_type + 0x32) & 0x21)) combat_damage_monster((char *)&(*(int *)&g_monsters) + monster * 0x16, (int)mon_type, monster, damage, 0);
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
void spell_turn_undead(int caster, int is_paladin)
{
    int remaining_by_hd[5];
    int mon, turn_level, roll, turn_budget, hit_dice, table_index, dy, dx;
    if (PARTY_BASE[caster].effects & EFFECT_INVIS_UNDEAD) return;
    memset(remaining_by_hd, 0, sizeof(remaining_by_hd));
    roll = FUN_0002c328(1, 0x14, 0, 0);
    if (is_paladin) turn_level = party_class_level(caster, 1) - 2;
    else turn_level = party_class_level(caster, 3);
    turn_budget = FUN_0002c328(2, 6, 0, 0);
    for (mon = 0; mon < B00075618_b1.n_monsters; mon++) {
        if (!g_level_map[MONSTERS_VIEW[mon].cell].seen) continue;
        if (!(g_monster_types[MONSTERS_VIEW[mon].type].flags & 0x20)) continue;
        dx = g_party_x - MONSTERS_VIEW[mon].col;
        dy = g_party_y - MONSTERS_VIEW[mon].row;
        if (abs(dy) >= 0xa0000 || abs(dx) >= 0xa0000) continue;
        hit_dice = g_monster_types[MONSTERS_VIEW[mon].type].hd;
        table_index = 12 - hit_dice + turn_level;
        if (turn_budget || (hit_dice < 6 && remaining_by_hd[hit_dice - 1])) {
            if (g_turn_undead_table[table_index] < 0) {
                turn_budget--;
                combat_damage_monster(&MONSTERS_VIEW[mon], &g_monster_types[MONSTERS_VIEW[mon].type], mon, MONSTERS_VIEW[mon].hp, 0);
                if (g_turn_undead_table[table_index] == -2) remaining_by_hd[hit_dice - 1] = FUN_0002c328(2, 4, 0, 0);
            } else {
                if (g_monster_types[MONSTERS_VIEW[mon].type].f31 & 4) roll -= 4;
                if (g_turn_undead_table[table_index] <= roll) {
                    turn_budget--;
                    MONSTERS_VIEW[mon].fl |= 0x10;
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
    int mon;
    for (mon = 0; mon < B00075618_b1.n_monsters; mon++)
        if (!(MONSTERS_VIEW[mon].fl & 0x2000000) && (((struct monster_type *)g_monster_types)[MONSTERS_VIEW[mon].type].flags & 0x20))
            MONSTERS_VIEW[mon].fl |= 0x200;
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
int spell_cast(unsigned spell, int caster)
{
    int result, value, temp, k;
    result = 1;
    clock_state_push(0);
    g_world_active = 0;
    switch (spell) {
    case 1:
        party_break_invisibility(caster);
        spell_ray_fan(-0x3c, 0x3c, 7, 2 * (value = party_class_level(4, caster)) + FUN_0002c328(1, 3, 0, 0), 0x2100, 1, 8, 7, g_party_x, g_party_y); /* STANDIN: level named in the argument (adds a conflict node in case 1: the 0x2a30 / 0x45 / MEMBER_SIZE temp ties) */
        break;
    case 10:
        value = spell_pick_direction(1);
        party_break_invisibility(caster);
        spell_ray_fan(value - g_party_facing, value - g_party_facing, 0x14, FUN_0002c328(3, 6, 0, 0), 0x2100, 0, 8, 0, g_party_x, g_party_y);
        break;
    case 0x7a:
        temp = spell_pick_monster();
        if (temp != -1) spell_flame_strike(temp);
        else result = 0;
        break;
    case 0x35:
        value = spell_pick_direction(1);
        party_break_invisibility(caster);
        spell_ray_fan(value - g_party_facing, value - g_party_facing, 0x14, FUN_0002c328(3, 6, 0, 0), 0x900, 0, 9, 0x3d, g_party_x, g_party_y);
        break;
    case 0x1f:
        temp = spell_pick_monster();
        if (temp != -1) {
            party_break_invisibility(caster);
            spell_ray_fan(-0xb4, 0xb4, 7, FUN_0002c328(3, 0xa, 0, 0), 0x900, 1, 9, 0x2c, MONSTERS_VIEW[temp].col, MONSTERS_VIEW[temp].row);
        } else result = 0;
        break;
    case 0:
        result = spell_cast_on_member(1, 0, 0, 0, 3, caster, 0, 0x438);
        break;
    case 4:
        PARTY_BASE[caster].effects |= EFFECT_LIGHT;
        temp = party_class_level(4, caster);
        temp *= 0x2a30;
        value = temp; /* STANDIN: the product copied to a local for the sum (sum in a fresh register, lea edx,[eax+edi]) */
        PARTY_BASE[caster].effect_timer[1] = clock_game_ticks() + value;
        PF[caster] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x34, 0xff, 0, 1);
        shade_set_boost(g_light_boost);
        break;
    case 0x55:
        PARTY_BASE[caster].effects |= 0x400;
        temp = party_class_level(3, caster) + 10;
        temp *= 0x2a30;
        PARTY_BASE[caster].effect_timer[10] = temp + clock_game_ticks();
        PF[caster] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x35, 0xff, 0, 1);
        shade_set_boost(g_light_boost);
        break;
    case 3:
        PARTY_BASE[caster].effects |= 0x40000;
        PARTY_BASE[caster].effect_timer[18] = clock_game_ticks() + 0x438;
        g_detect_undead_count++;
        PF[caster] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x14, 0xff, 0, 1);
        break;
    case 0x70:
        PARTY_BASE[caster].effects |= 0x8000;
        PF[caster] = 1; /* STANDIN: PF view */
        snd_sfx_queue(g_snd_base_combat + 0x22, 0xff, 0, 1);
        break;
    case 6:
        result = spell_cast_on_member(4, 2, 0, party_class_level(4, caster) * 5, 0x42, caster, 0, 0x438);
        break;
    case 0xb:
        result = spell_cast_on_member(8, 3, 1, party_class_level(4, caster) + 3, 6, caster, 0, 0x438);
        break;
    case 0x17:
        result = spell_cast_on_member(0x10, 4, 1, party_class_level(4, caster) + 3, 0x25, caster, 0, 0x438);
        break;
    case 0x37:
        result = spell_cast_on_member(0x80, 7, 0, party_class_level(4, caster) * 10, 0x18, caster, 0, 0x2a30);
        break;
    case 0x20:
        result = spell_cast_on_member(0x40, 6, 0, 0, 0x45, caster, 0, 0x438);
        break;
    case 0x50:
        result = spell_cast_on_member(0x100, 8, 2, 6, 5, caster, 0, 0x438);
        break;
    case 0x54:
        result = spell_cast_on_member(0x200, 9, 1, 6, 0x30, caster, 0, 0x438);
        break;
    case 0x1b:
        spell_invisibility(caster);
        break;
    case 0x5d:
        result = spell_cast_on_member(0x10000, 0x10, 4, party_class_level(3, caster), 0x44, caster, 0, 0x438);
        break;
    case 0x5a:
        result = spell_cast_on_member(0x800, 0xb, 3, party_class_level(3, caster) + 1, 2, caster, 0, 0x438);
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
        spell_play_fx(caster, 5, 0);
        ui_restore_side_panels();
        for (k = 0; k < 0x15; k++) party_set_slot_identified(caster, k, 1);
        PF[caster] = 1; /* STANDIN: PF view */
        result = 1;
        break;
    case 0x51:
        result = spell_cast_on_member(-1, 0x51, 3, -1, 0x10, caster, 1, 0);
        break;
    case 0x6e:
        result = spell_cast_on_member(-1, 0x6e, 3, -1, 0x11, caster, 1, 0);
        break;
    case 0x78:
        result = spell_cast_on_member(-1, 0x78, 3, -1, 0xe, caster, 1, 0);
        break;
    case 0x64:
        result = spell_cast_on_member(-1, 0x64, 4, -1, 0xf, caster, 1, 0);
        break;
    case 0x71:
        result = spell_cast_on_member(-1, 0x71, 4, -1, 0x3c, caster, 1, 0);
        break;
    case 0x68:
        result = spell_cast_on_member(-1, 0x68, 4, -1, 0x41, caster, 1, 0);
        break;
    case 0x82:
        result = spell_cast_on_member(-1, 0x82, 3, -1, 0x26, caster, 1, 0);
        break;
    case 2:
        result = spell_conjure_hand_item(0x7e, caster, 0xa, 1, 0, party_class_level(4, caster) + 3, 0x438);
        break;
    case 0x1d:
        result = spell_conjure_hand_item(0x7f, caster, 0x47, 2, 1, 1, 0x2a30);
        break;
    case 0x32:
        result = spell_conjure_hand_item(0x80, caster, 0xb, 4, 2, party_class_level(4, caster), 0x438);
        break;
    case 0x52:
        result = spell_conjure_hand_item(0x81, caster, -1, -1, -1, -1, -1);
        break;
    case 0x6f:
        result = spell_conjure_hand_item(0x82, caster, 8, -1, -1, -1, -1);
        break;
    case 0x79:
        result = spell_conjure_hand_item(0x83, caster, 8, -1, -1, -1, -1);
        break;
    case 0x83:
        result = spell_conjure_hand_item(0x84, caster, 0x23, -1, -1, -1, -1);
        break;
    case 0x5b:
        result = spell_conjure_hand_item(0x85, caster, 0x1f, 0x80, 7, party_class_level(3, caster) / 2 + 4, 0x438);
        break;
    case 0x34:
        result = spell_conjure_hand_item(0x86, caster, 0x33, 0x100, 8, party_class_level(4, caster), 0x438);
        break;
    case 0x18:
        temp = spell_pick_monster();
        if (temp != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x43, 0xff, 0, 1);
            if (!(MTF(temp, 0x32) & 1)) MONSTERS_VIEW[temp].fl |= 0x80;
        } else {
            if (temp == -1) result = -1; else result = 0; /* STANDIN: a second test of temp on the shared temp == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x1a:
        temp = spell_pick_monster();
        if (temp != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x2a, 0xff, 0, 1);
            if (!(MTF(temp, 0x31) & 0x102)) {
                MONSTERS_VIEW[temp].fl |= 8;
                MONSTERS_VIEW[temp].timer = (party_class_level(4, caster) + FUN_0002c328(1, 4, 0, 0)) * 0x438;
            }
        } else {
            if (temp == -1) result = -1; else result = 0; /* STANDIN: a second test of temp on the shared temp == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x19:
        temp = spell_pick_monster();
        if (temp != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x27, 0xff, 0, 1);
            if (!(MTF(temp, 0x31) & 0x108)) {
                MONSTERS_VIEW[temp].fl |= 8;
                MONSTERS_VIEW[temp].timer = party_class_level(4, caster) * 0x870;
            }
        } else {
            if (temp == -1) result = -1; else result = 0; /* STANDIN: a second test of temp on the shared temp == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x5c:
        temp = spell_pick_monster();
        if (temp != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x28, 0xff, 0, 1);
            if (!(MTF(temp, 0x31) & 0x108)) {
                MONSTERS_VIEW[temp].fl |= 8;
                MONSTERS_VIEW[temp].timer = party_class_level(3, caster) * 0x870;
            }
        } else {
            if (temp == -1) result = -1; else result = 0; /* STANDIN: a second test of temp on the shared temp == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x29:
        temp = spell_pick_monster();
        if (temp != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x29, 0xff, 0, 1);
            if (!(MTF(temp, 0x31) & 0x110)) {
                MONSTERS_VIEW[temp].fl |= 8;
                MONSTERS_VIEW[temp].timer = party_class_level(4, caster) * 0x438;
            }
        } else {
            if (temp == -1) result = -1; else result = 0; /* STANDIN: a second test of temp on the shared temp == -1 path - the dead cmp eax,eax / jne the original keeps there */
        }
        break;
    case 0x67:
        spell_party_buff(caster);
        PF[caster] = 1; /* STANDIN: PF view */
        break;
    case 0x1c:
        value = spell_pick_direction(1);
        missile_launch(1, value, caster, g_party_y, g_party_x);
        break;
    case 0x15:
        value = spell_pick_direction(1);
        missile_launch(0, value, caster, g_party_y, g_party_x);
        break;
    case 0xf:
        value = spell_pick_direction(1);
        missile_launch(2, value, caster, g_party_y, g_party_x);
        break;
    case 0x28:
        value = spell_pick_direction(1);
        missile_launch(3, value, caster, g_party_y, g_party_x);
        break;
    case 0x16:
        value = spell_pick_direction(1);
        missile_launch(4, value, caster, g_party_y, g_party_x);
        break;
    case 0x56:
        result = spell_conjure_hand_item(0xa5, caster, 0x38, -1, -1, -1, -1);
        break;
    case 5:
        value = spell_pick_direction(1);
        missile_launch(6, value, caster, g_party_y, g_party_x);
        break;
    case 0x66:
        snd_sfx_queue(g_snd_base_combat + 0x3b, 0xff, 0, 1);
        result = spell_cast_on_member(0x4000, 0xe, 2, 0, 0x42, caster, 0, 0);
        break;
    case 0x7b:
        snd_sfx_queue(g_snd_base_combat + 0x3f, 0xff, 0, 1);
        result = spell_cast_on_member(0x7b, 0x7b, 1, 0, 0x42, caster, 1, 0);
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
        temp = g_snd_base_combat; /* STANDIN: sound number built in a local */
        temp += 0x17; /* STANDIN: (with the line above) lifts the sum temp's savings; flips the case-0x18 type*0x45 / base tie */
        snd_sfx_queue(temp, 0xff, 0, 1);
        spell_dispel_magic(-1);
        break;
    case 0x57:
        result = spell_cast_on_member(-1, 0x57, 3, -1, 0x10, caster, 1, 0);
        break;
    case 0x36:
        if (!(PARTY_BASE[caster].effects & 0x20000)) g_see_illusions_count++;
        snd_sfx_queue(g_snd_base_combat + 0x46, 0xff, 0, 1);
        PARTY_BASE[caster].effects |= 0x20000;
        temp = party_class_level(3, caster) * 0x438;
        PARTY_BASE[caster].effect_timer[17] = clock_game_ticks() + temp;
        PF[caster] = 1; /* STANDIN: PF view */
        break;
    case 0x21:
        spell_wizard_eye();
        break;
    case 0x33:
        spell_death_spell(caster);
        break;
    case 0x1e:
        snd_sfx_queue(g_snd_base_combat + 0x15, 0xff, 0, 1);
        hud_party_say(caster, 0x31d);
        break;
    case 0x53:
        if (!(PARTY_BASE[caster].effects & EFFECT_DETECT_MAGIC)) g_detect_magic_count++;
        snd_sfx_queue(g_snd_base_combat + 0x13, 0xff, 0, 1);
        PARTY_BASE[caster].effects |= EFFECT_DETECT_MAGIC;
        PARTY_BASE[caster].effect_timer[20] = clock_game_ticks() + 0x2a30;
        PF[0] = 1; /* STANDIN: PF view */
        PF[1] = 1; /* STANDIN: PF view */
        PF[2] = 1; /* STANDIN: PF view */
        PF[3] = 1; /* STANDIN: PF view */
        break;
    case 0x58:
        if (PARTY_BASE[caster].cls[0] == CLASS_PALADIN) spell_turn_undead(caster, 1);
        else spell_turn_undead(caster, 0);
        result = -2;
        break;
    case 0x5e:
        result = spell_pray_boost(caster);
        break;
    case 0x5f:
        result = spell_study_boost(caster);
        break;
    }
    clock_state_pop();
    g_world_active = 1;
    return result;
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
