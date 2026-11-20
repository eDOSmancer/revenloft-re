/* @modular CODE2 */
#include "c2state.h"
#include "bssalign.h"
#include "codes.h"
#include "keys.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spell.h"
#include "c2view.h"
#include "c2world.h"
#include "chars.h"
#include "spells.h"
#define PARTY_HIT_RADIUS        0x8fa0  /* 16.16: distance within which a missile can hurt the party */
#define g_member0_inv_hand0 (*(short *)((char *)&g->party + 92)) /* STANDIN: view, g_party + 0x5c */
#define g_member0_inv_hand1 (*(short *)((char *)&g->party + 94)) /* STANDIN: view, g_party + 0x5e */
#include <string.h>
#include <stdio.h>
#define PARTY_BASE ((struct member_effects_view *)&g->party)
#pragma pack(1)
struct member_effects_view { char name[0x35]; unsigned char dex_cur; char pad_36[0xed]; int strength_boost; unsigned char dex_boost; char pad_128[0xa]; int effects; int effect_timer[0x22]; int giant_strength_saved; char pad_1c2[0x28]; int absorb_extra; char pad_1ee[4]; int unk_1f2; char rest[0x52]; };
#pragma pack()
 extern char g_text_buf[], *g_effect_possessive_fmt, *g_effect_wears_off; extern unsigned char g_portrait_dirty; /* STANDIN: g_portrait_dirty (the four portrait-redraw flags) is declared as a scalar byte and indexed as (&g_portrait_dirty)[k]: under -oa a function that stores it only as a scalar (ui_hide_side_panels, ui_restore_side_panels, ...) gets its zero-savings memory node, one that takes its address gets none - as with the old per-file array / scalar declarations */
#undef PARTY_BASE
#pragma pack()
#include "dice.h"
#define PARTY_BASE ((char *)&g->party)
#define CH(sym, k) (*(int *)((char *)&sym + (k) * MEMBER_SIZE))
#define CHJ(sym, k, j) (*(int *)((char *)&sym + (k) * MEMBER_SIZE + (j) * 4))
/* @fragment CODE2:m186c4:3 */

#undef PARTY_BASE
#undef CH
#undef CHJ
#include <stdlib.h>
#include "world.h"
#define PARTY_BASE ((struct missile_caster_view *)&g->party)
union fixed16 { int value; struct { unsigned short frac; short whole; } parts; };
struct missile_view { int row, col, dir; unsigned short cell, type; short timer, unk_12; unsigned short unk_bit0 : 1, st : 2, face : 3, frame : 4, unk_bit10 : 1, owner : 3, unk_bit14 : 2; };
struct map_cell_view { unsigned short lo : 6, seen : 1, rest : 9; };
struct missile_caster_view { char pad_0[0x132]; unsigned short effects_lo; char pad_134[0x16]; int invis_timer; char pad_14e[0xc]; int invis_undead_timer; char rest[0xea]; };
extern struct missile_view g_missiles[];  
extern int g_missile_count, g_party_x, g_party_y, g_snd_base_combat; extern unsigned char g_world_active, g_portrait_dirty; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
extern void snd_sfx_queue(char *, int, int, int), missile_step(struct missile_view *, int);

/* Launches a missile of type `type` (0..8, see g_missile_dice) from position (row, col) (16.16 fixed point) heading `dir`
   degrees, fired by `caster` (0..3 a party member, 4 and up monsters or traps). Breaks the caster's Invisibility, fills the next free
   record of g_missiles (150 at most), plays the type's sound when the party can perceive it, and for types other than 8 steps
   the missile forward until it is clear of the caster; if it already hit something the view is redrawn once. For a party caster
   the member's casting state is cleared. */
void missile_launch(int type, int dir, int caster, union fixed16 row, union fixed16 col)
{
    int sfx_by_type[9] = { 27, 54, 43, 13, 29, 58, 56, 56, 27 }; struct missile_view *missile;
    party_break_invisibility(caster);
    if (g_missile_count < MISSILE_MAX) {
        missile = &g_missiles[g_missile_count];
        missile->row = row.value;
        missile->col = col.value;
        missile->dir = dir;
        missile->cell = row.parts.whole * g_level_header.width + col.parts.whole;
        missile->type = type;
        missile->timer = 0;
        missile->frame = 0;
        missile->owner = caster;
        if (type == 8) missile->unk_12 = ((unsigned)rng_next() * 10 >> 15) + 0x14;
        g_missile_count++;
        missile->st = 0;
        if ((caster >= 0 && caster < 4) || (*(struct map_cell_view (*)[])&g->level_map)[missile->cell].seen || (abs(missile->row - g_party_y) < 10 && abs(missile->col - g_party_x) < 10))
            snd_sfx_queue((char *)(g_snd_base_combat + sfx_by_type[type]), 0xff, 0, 1);
        dir += 0x16;
        if (dir >= DEG_360) dir -= DEG_360;
        if (dir < 0) dir += DEG_360;
        missile->face = 8 - dir / 0x2d;
        if (type != 8) {
            while (move_point_near_party(missile->row, missile->col)) {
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
            PARTY_BASE[caster].invis_timer = 0; PARTY_BASE[caster].invis_undead_timer = 0; PARTY_BASE[caster].effects_lo &= 0xfddf; (&g_portrait_dirty)[caster] = 1;
        }
    }
}

#undef PARTY_BASE
#define MISSILES_VIEW ((struct missile_record *)g_missiles)
void *memmove(void *, const void *, unsigned);
extern void sys_fatal(const char *);
extern char *g_missile_unload_error; extern int g_missile_count;
struct missile_record { char bytes[OBJECT_RECORD_SIZE]; };
/* Removes missile record `index` from g_missiles by shifting the later records down; a fatal error if the index is out of range. */
void missile_remove(int index)
{
    if (index >= g_missile_count) sys_fatal(g_missile_unload_error);
    memmove(&MISSILES_VIEW[index], &MISSILES_VIEW[index + 1], (g_missile_count - 1 - index) * OBJECT_RECORD_SIZE);
    g_missile_count--;
}

#undef MISSILES_VIEW
#include "world.h"
struct thrown_hit_view { int row, col; short unk_8, unk_a; unsigned short cell, type; short timer, unk_12; unsigned short lo : 11, owner : 3, st : 2; };
  extern unsigned char *g_monster_types, g_missile_dice[];
#include "records.h"
#define PARTY_BASE ((struct party_member *)&g->party)

extern int dice_roll(int, int, int, int), item_is_throwable(int); extern void combat_damage_monster(void *, unsigned char *, int, int, int);
#pragma aux dice_roll modify [ebx ecx edx];
/* Checks a missile or thrown object `missile` against the live monsters whose box (the radius of their type around their position)
   contains its position. With `is_spell` set it is a spell or arrow: for types 0..6 a monster whose immunity bits cover the kind of
   attack (0x21 for types 0 and 4, 3 for type 1, 9 for types 2 and 3, 1 for types 5 and 6) is not affected, the other types always
   affect. An affected monster takes damage rolled from g_missile_dice (count, sides, add), multiplied by the caster's mage level when
   the dice say so (3 for owner 4, a monster or trap).
   NOTE (original behaviour): the multiplier stays unset when the caster has no mage class slot.
   With `is_spell` clear it is a thrown item (type = item number): item 0x5a does its dice damage plus 20 points unless the monster
   is immune (immunity bits 3) and ends its flight; other throwable items with damage dice do theirs, and item 0x58 slays undead
   outright (ending the flight). Monster types 0x22 and up are skipped except 0x50.
   Returns 0 as soon as any monster box was overlapped (even when nothing was damaged), else 1. */
int missile_hit_monsters(struct thrown_hit_view *missile, int is_spell)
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
    for (i = 0; i < g_level_header.n_monsters; i += 1) {
        if (g->monsters[i].absent) continue;
        col_hi = g->monsters[i].col;
        row_hi = g->monsters[i].row;
        col_lo = col_hi;
        row_lo = row_hi;
        mon_type_id = g->monsters[i].type;
        mon_type = &((struct monster_type *)g_monster_types)[mon_type_id];
        if (mon_type_id >= 0x22 && 0x50 != mon_type_id) continue;
        amount = mon_type->radius;
        col_lo -= amount; col_hi = col_hi + amount; row_lo -= amount; row_hi = row_hi + amount;
        if ((unsigned)missile->col < (unsigned)col_lo || (unsigned)col_hi < (unsigned)missile->col || (unsigned)row_lo > (unsigned)missile->row || (unsigned)row_hi < (unsigned)missile->row) continue;
        if (is_spell) {
            affected = 1;
            switch (missile->type) {
            case 0: if (((struct monster_type *)g_monster_types)[g->monsters[i].type].immunity & 0x21) affected = 0; break;
            case 1: if (((struct monster_type *)g_monster_types)[g->monsters[i].type].immunity & 3) affected = 0; break;
            case 2: if (((struct monster_type *)g_monster_types)[g->monsters[i].type].immunity & 9) affected = 0; break;
            case 3: if (((struct monster_type *)g_monster_types)[g->monsters[i].type].immunity & 9) affected = 0; break;
            case 4: if (((struct monster_type *)g_monster_types)[g->monsters[i].type].immunity & 0x21) affected = 0; break;
            case 5: case 6: if (((struct monster_type *)g_monster_types)[g->monsters[i].type].immunity & 1) affected = 0; break;
            }
            if (affected) {
                amount = dice_roll(dice[0], dice[1], dice[2], 0);
                if (dice[3]) amount *= level_mult;
                combat_damage_monster(&g->monsters[i], (unsigned char *)mon_type, i, amount, 0);
            }
            result = 0;
        } else {
            item = &ITEMS[missile->type];
            result = 0;
            if (missile->type == 0x5a) {
                amount = dice_roll(item->dmg_dice, item->dmg_sides, item->dmg_add, 0);
                combat_damage_monster(&g->monsters[i], (unsigned char *)mon_type, i, amount, 1);
                if (!(((struct monster_type *)g_monster_types)[g->monsters[i].type].immunity & 3)) combat_damage_monster(&g->monsters[i], (unsigned char *)mon_type, i, 0x14, 0);
                missile->st = 1;
            } else if (item_is_throwable(missile->type) && item->dmg_dice) {
                amount = dice_roll(item->dmg_dice, item->dmg_sides, item->dmg_add, item->enchantment);
                { int cq; cq = amount; amount = cq; } /* STANDIN: copy out and back, +savings on the roll web damage so the missile->type reload wins the 802 tie (EAX/EDX as in the original) */
                if (missile->type == 0x58 && (((struct monster_type *)g_monster_types)[g->monsters[i].type].flags & 0x20)) {
                    missile->st = 1;
                    amount = g->monsters[i].hp;
                }
                combat_damage_monster(&g->monsters[i], (unsigned char *)mon_type, i, amount, 1);
            }
        }
    }
    return result;
}

#undef PARTY_BASE

#include "world.h"
struct missile_party_view { unsigned row, col; int dir; unsigned short cell, type; short timer, unk_12; unsigned short unk_bit0 : 1, st : 2, face : 3, frame : 3, hit : 1, unk_bit10 : 1, owner : 3, unk_bit14 : 2; };
struct missile_dice { unsigned char count, sides, add, mult; };
struct party_cast_view { char pad_0[0x10]; unsigned short st; char pad_12[3]; signed char cls[3]; char pad_18[8]; short lvl[3]; char pad_26[0x16]; short mem[0x7c]; };

#include "dice.h"
#define g_missile_dice ((struct missile_dice *)g_missile_dice)
#define PARTY_BASE ((char *)&g->party)
#define PARTY_X_UNSIGNED ((unsigned )g_party_x)
#define PARTY_Y_UNSIGNED ((unsigned )g_party_y)
extern int party_find_npc(char *), party_wears_ring(int, int), combat_saving_throw_spell(int, int); extern void combat_damage_member(int, int);
#define CH(i) ((struct party_cast_view *)(PARTY_BASE + (i) * MEMBER_SIZE))
#undef g_missile_dice
#undef PARTY_BASE
#define g_member0_effects_hi (*(int *)((char *)&g->party + 308)) /* STANDIN: view, g_party + 0x134 */
#define g_member0_flags (*(unsigned short (*)[])((char *)&g->party + 16)) /* STANDIN: view, g_party + 0x10 */

#define PARTY_BASE ((struct party_member *)&g->party)
/* Checks a missile against the party. Nothing happens unless the missile is within 0x8fa0 (16.16 units) of the party position on
   both axes. A spell missile (`is_spell` set) hurts every member who can act (no MEMBER_CANNOT_ACT bit; Vladislav is skipped): damage
   from g_missile_dice, multiplied by the caster's mage level when the dice say so (3 for owner 4, 5 for owner 7). Types 0 and 1 are
   weakened for a member who is protected against them (type 0: ring 0x44 or EFFECT_FIRE_RESIST; type 1: item 0x67 in a hand): the
   die has two sides less, the saving throw gets +2 and the multiplier is always applied. A successful saving throw
   (combat_saving_throw_spell) halves the damage. A thrown object (`is_spell` clear) hits every such member for its damage dice (1d2
   when it has none) and ends its flight; items 0x57 and 0x59 end their flight at once without hurting anybody. */
void missile_hit_party(struct missile_party_view *missile, int is_spell)
{
    unsigned char *dice; int member_off; int kind_or_owner, level_mult, member, damage, save_bonus;
    unsigned x_lo, x_hi, y_hi, y_lo;
    x_lo = x_hi = PARTY_X_UNSIGNED;
    y_lo = y_hi = PARTY_Y_UNSIGNED;
    if (is_spell) {
        kind_or_owner = missile->type;
        dice = g_missile_dice + kind_or_owner * 4;
        kind_or_owner = missile->owner;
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
    x_lo -= PARTY_HIT_RADIUS;
    y_lo -= PARTY_HIT_RADIUS;
    x_hi += PARTY_HIT_RADIUS;
    y_hi += PARTY_HIT_RADIUS;
    if (missile->col < x_lo || x_hi < missile->col || missile->row < y_lo || y_hi < missile->row) return;
    for (member = 0, member_off = 0; member < 4; member++, member_off += MEMBER_SIZE) {
        if (*(unsigned short *)((char *)&g_member0_flags + member_off) & MEMBER_CANNOT_ACT) continue;
        if (party_find_npc("VLADISLAV") == member) continue;
        if (is_spell) {
            save_bonus = 0;
            damage = dice_roll(dice[0], dice[1], dice[2], 0);
            if (dice[3]) damage = level_mult * damage;
            if (missile->type == 0) {
                if (party_wears_ring(member, 0x44) || (*(int *)((char *)&g_member0_effects_hi + member_off) & (EFFECT_FIRE_RESIST >> 16))) {
                    damage = level_mult * dice_roll(dice[0], dice[1] - 2, dice[2], 0);
                    save_bonus = 2;
                } else save_bonus = 0;
            } else if (missile->type == 1) {
                if (*(short *)((char *)&g_member0_inv_hand0 + member_off) == 0x67 || *(short *)((char *)&g_member0_inv_hand1 + member_off) == 0x67) {
                    damage = level_mult * dice_roll(dice[0], dice[1] - 2, dice[2], 0);
                    save_bonus = 2;
                } else save_bonus = 0;
            }
            if (combat_saving_throw_spell(member, save_bonus)) damage /= 2;
            if (damage) combat_damage_member(member, damage);
        } else {
            if (ITEMS[missile->type].dmg_dice) damage = dice_roll(ITEMS[missile->type].dmg_dice, ITEMS[missile->type].dmg_sides, ITEMS[missile->type].dmg_add, 0);
            else damage = dice_roll(1, 2, 0, 0);
            combat_damage_member(member, damage);
            missile->hit = 0;
        }
    }
}

#undef g_missile_dice
#undef PARTY_BASE
#undef PARTY_X_UNSIGNED
#undef PARTY_Y_UNSIGNED
#undef CH
int abs(int);
#pragma intrinsic(abs)
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */

/* Queues the sound of a missile by its type (type 0 sound 0x1c, 1 0x37, 4 0x1e, 6 0x39 above the combat sound base; the other types are
   silent), except for a missile of owner 4 or higher (a monster or trap) in a map cell the party cannot see and 10 or more cells away on
   either axis. */
void missile_play_sound(struct missile_view *missile)
{
    int dy, dx, sound, delta;
    { extern int g_view_param_a; int delta; delta = g_view_param_a; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the register allocator's conflict list; the original image has these as separate globals that overlap the party position ints */

    delta = ((short *)&missile->row)[1] - ((short *)&g_party_y)[1]; /* STANDIN: one reused difference local delta for both abs() arguments: one conflict node fewer (21 -> 20), decides the savings-6 / dx operand ties */
    dy = abs(delta);
    delta = ((short *)&missile->col)[1] - g_party_col; /* STANDIN: second use of the reused difference local delta (see above) */
    dx = abs(delta);
    sound = -1;
    switch (missile->type) {
    case 0: sound = 0x1c; break;
    case 1: sound = 0x37; break;
    case 4: sound = 0x1e; break;
    case 6: sound = 0x39; break;
    }
    if (missile->owner >= 4 && !(*(struct map_cell_view (*)[])&g->level_map)[missile->cell].seen && (dy >= 10 || dx >= 10)) return;
    if (sound != -1) snd_sfx_queue((char *)(g_snd_base_combat + sound), 0xff, 1, 1);
}
