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
#include "c2level.h"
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
#include <string.h>
#include <stdio.h>
#include "dice.h"
/* @fragment CODE2:m186c4:3 */

#include <stdlib.h>
#include "world.h"
extern int g_missile_count, g_party_x, g_party_y; extern unsigned char g_world_active;
extern struct monster_type *g_monster_types;
extern void missile_step(struct placed_object *, int);

/* Launches a missile of type `type` (0..8, see g_missile_dice) from position (row, col) (16.16 fixed point) heading `dir`
   degrees, fired by `caster` (0..3 a party member, 4 and up monsters or traps). Breaks the caster's Invisibility, fills the next free
   record of g_missiles (150 at most), plays the type's sound when the party can perceive it, and for types other than 8 steps
   the missile forward until it is clear of the caster; if it already hit something the view is redrawn once. For a party caster
   the member's casting state is cleared.
   NOTE (original behaviour, B450): the distance test of the audibility compares the raw 16.16 positions with 10. */
void missile_launch(int type, int dir, int caster, int row, int col)
{
    int sfx_by_type[9] = { 27, 54, 43, 13, 29, 58, 56, 56, 27 }; struct placed_object *missile; unsigned char world_active;
    party_break_invisibility(caster);
    if (g_missile_count < MISSILE_MAX) {
        missile = &g_missiles[g_missile_count];
        missile->row = row;
        missile->col = col;
        *(int *)&missile->unk_8 = dir;  /* STANDIN: view, +8 is the missile's direction (struct placed_object keeps the four bytes of the level file there; 4.H) */
        missile->cell = (row >> 16) * g_level_header.width + (col >> 16);
        missile->type = type;
        missile->timer = 0;
        missile->frame = 0;
        missile->unk_bit9 = 0;
        missile->owner = caster;
        if (type == 8) missile->count = ((unsigned)rng_next() * 10 >> 15) + 0x14;
        g_missile_count++;
        missile->state = 0;
        if ((caster >= 0 && caster < 4) || ((struct map_cell *)g->level_map)[missile->cell].in_view || (abs(missile->row - g_party_y) < 10 && abs(missile->col - g_party_x) < 10))
            snd_sfx_queue(g_snd_base_combat + sfx_by_type[type], 0xff, 0, 1);
        dir += 0x16;
        if (dir >= DEG_360) dir -= DEG_360;
        if (dir < 0) dir += DEG_360;
        missile->face = 8 - dir / 0x2d;
        if (type != 8) {
            while (move_point_near_party(missile->row, missile->col)) {
                missile_step(missile, 0);
                if (missile->state) break;
            }
        }
        if (missile->state) {
            clock_state_push(0);
            world_active = g_world_active;
            g_world_active = 0;
            view_render_frame();
            hud_draw_view_frame();
            gfx_present_page();
            g_world_active = world_active;
            clock_state_pop();
        }
        if (caster >= 0 && caster < 4) {
            g->party[caster].effect_timer[5] = 0;
            g->party[caster].effect_timer[9] = 0;
            g->party[caster].effects &= ~(EFFECT_INVISIBLE | EFFECT_INVIS_UNDEAD);
            (&g_portrait_dirty)[caster] = 1;
        }
    }
}

extern char *g_missile_unload_error;
/* Removes missile record `index` from g_missiles by shifting the later records down; a fatal error if the index is out of range. */
void missile_remove(int index)
{
    if (index >= g_missile_count) sys_fatal(g_missile_unload_error);
    memmove(&g_missiles[index], &g_missiles[index + 1], (g_missile_count - 1 - index) * OBJECT_RECORD_SIZE);
    g_missile_count--;
}

#include "world.h"
#include "records.h"

extern int dice_roll(int, int, int, int), item_is_throwable(int); extern void combat_damage_monster(struct monster *, unsigned char *, int, int, int);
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
int missile_hit_monsters(struct placed_object *missile, int is_spell)
{
    int affected; int amount; int row_lo; struct monster_type *mon_type; int col_hi; struct item_type *item; int row_hi; int mon_type_id; int level_mult; int result; const struct missile_dice *dice; int col_lo; int i; int caster;
    result = 1;
    if (is_spell) {
        dice = &g_missile_dice[missile->type];
        caster = missile->owner;
        if (caster == 4) level_mult = 3;
        else {
            if (CLASS_MAGE == g->party[caster].cls[0]) level_mult = g->party[caster].level[0];
            if (CLASS_MAGE == g->party[caster].cls[1]) level_mult = g->party[caster].level[1];
            if (g->party[caster].cls[2] == CLASS_MAGE) level_mult = g->party[caster].level[2];
        }
    }
    for (i = 0; i < g_level_header.n_monsters; i += 1) {
        if (g->monsters[i].absent) continue;
        col_hi = g->monsters[i].col;
        row_hi = g->monsters[i].row;
        col_lo = col_hi;
        row_lo = row_hi;
        mon_type_id = g->monsters[i].type;
        mon_type = &g_monster_types[mon_type_id];
        if (mon_type_id >= 0x22 && 0x50 != mon_type_id) continue;
        amount = mon_type->radius;
        col_lo -= amount; col_hi = col_hi + amount; row_lo -= amount; row_hi = row_hi + amount;
        if ((unsigned)missile->col < (unsigned)col_lo || (unsigned)col_hi < (unsigned)missile->col || (unsigned)row_lo > (unsigned)missile->row || (unsigned)row_hi < (unsigned)missile->row) continue;
        if (is_spell) {
            affected = 1;
            switch (missile->type) {
            case 0: if (g_monster_types[g->monsters[i].type].immunity & 0x21) affected = 0; break;
            case 1: if (g_monster_types[g->monsters[i].type].immunity & 3) affected = 0; break;
            case 2: if (g_monster_types[g->monsters[i].type].immunity & 9) affected = 0; break;
            case 3: if (g_monster_types[g->monsters[i].type].immunity & 9) affected = 0; break;
            case 4: if (g_monster_types[g->monsters[i].type].immunity & 0x21) affected = 0; break;
            case 5: case 6: if (g_monster_types[g->monsters[i].type].immunity & 1) affected = 0; break;
            }
            if (affected) {
                amount = dice_roll(dice->count, dice->sides, dice->add, 0);
                if (dice->mult) amount *= level_mult;
                combat_damage_monster(&g->monsters[i], (unsigned char *)mon_type, i, amount, 0);
            }
            result = 0;
        } else {
            item = &ITEMS[missile->type];
            result = 0;
            if (missile->type == 0x5a) {
                amount = dice_roll(item->dmg_dice, item->dmg_sides, item->dmg_add, 0);
                combat_damage_monster(&g->monsters[i], (unsigned char *)mon_type, i, amount, 1);
                if (!(g_monster_types[g->monsters[i].type].immunity & 3)) combat_damage_monster(&g->monsters[i], (unsigned char *)mon_type, i, 0x14, 0);
                missile->top = 1;
            } else if (item_is_throwable(missile->type) && item->dmg_dice) {
                amount = dice_roll(item->dmg_dice, item->dmg_sides, item->dmg_add, item->enchantment);
                if (missile->type == 0x58 && (g_monster_types[g->monsters[i].type].flags & 0x20)) {
                    missile->top = 1;
                    amount = g->monsters[i].hp;
                }
                combat_damage_monster(&g->monsters[i], (unsigned char *)mon_type, i, amount, 1);
            }
        }
    }
    return result;
}

#include "world.h"
#include "dice.h"
extern int party_wears_ring(int, int), combat_saving_throw_spell(int, int); extern void combat_damage_member(int, int);

/* Checks a missile against the party. Nothing happens unless the missile is within 0x8fa0 (16.16 units) of the party position on
   both axes. A spell missile (`is_spell` set) hurts every member who can act (no MEMBER_CANNOT_ACT bit; Vladislav is skipped): damage
   from g_missile_dice, multiplied by the caster's mage level when the dice say so (3 for owner 4, 5 for owner 7). Types 0 and 1 are
   weakened for a member who is protected against them (type 0: ring 0x44 or EFFECT_FIRE_RESIST; type 1: item 0x67 in a hand): the
   die has two sides less, the saving throw gets +2 and the multiplier is always applied. A successful saving throw
   (combat_saving_throw_spell) halves the damage. A thrown object (`is_spell` clear) hits every such member for its damage dice (1d2
   when it has none) and ends its flight; items 0x57 and 0x59 end their flight at once without hurting anybody. */
void missile_hit_party(struct placed_object *missile, int is_spell)
{
    const struct missile_dice *dice; struct party_member *pm; int kind_or_owner, level_mult, member, damage, save_bonus;
    unsigned x_lo, x_hi, y_hi, y_lo;
    x_lo = x_hi = g_party_x;
    y_lo = y_hi = g_party_y;
    if (is_spell) {
        kind_or_owner = missile->type;
        dice = &g_missile_dice[kind_or_owner];
        kind_or_owner = missile->owner;
        if (kind_or_owner == 4) level_mult = 3;
        else if (kind_or_owner == 7) level_mult = 5;
        else {
            if (g->party[kind_or_owner].cls[0] == CLASS_MAGE) level_mult = g->party[kind_or_owner].level[0];
            if (g->party[kind_or_owner].cls[1] == CLASS_MAGE) level_mult = g->party[kind_or_owner].level[1];
            if (g->party[kind_or_owner].cls[2] == CLASS_MAGE) level_mult = g->party[kind_or_owner].level[2];
        }
    } else if (missile->type == 0x59 || missile->type == 0x57) {
        missile->unk_bit9 = 0;
        return;
    }
    x_lo -= PARTY_HIT_RADIUS;
    y_lo -= PARTY_HIT_RADIUS;
    x_hi += PARTY_HIT_RADIUS;
    y_hi += PARTY_HIT_RADIUS;
    if (missile->col < x_lo || x_hi < missile->col || missile->row < y_lo || y_hi < missile->row) return;
    for (member = 0; member < 4; member++) {
        pm = &g->party[member];
        if (pm->status & MEMBER_CANNOT_ACT) continue;
        if (party_find_npc("VLADISLAV") == member) continue;
        if (is_spell) {
            save_bonus = 0;
            damage = dice_roll(dice->count, dice->sides, dice->add, 0);
            if (dice->mult) damage = level_mult * damage;
            if (missile->type == 0) {
                if (party_wears_ring(member, 0x44) || (pm->effects & EFFECT_FIRE_RESIST)) {
                    damage = level_mult * dice_roll(dice->count, dice->sides - 2, dice->add, 0);
                    save_bonus = 2;
                } else save_bonus = 0;
            } else if (missile->type == 1) {
                if (pm->inv[SLOT_HAND0] == 0x67 || pm->inv[SLOT_HAND1] == 0x67) {
                    damage = level_mult * dice_roll(dice->count, dice->sides - 2, dice->add, 0);
                    save_bonus = 2;
                } else save_bonus = 0;
            }
            if (combat_saving_throw_spell(member, save_bonus)) damage /= 2;
            if (damage) combat_damage_member(member, damage);
        } else {
            if (ITEMS[missile->type].dmg_dice) damage = dice_roll(ITEMS[missile->type].dmg_dice, ITEMS[missile->type].dmg_sides, ITEMS[missile->type].dmg_add, 0);
            else damage = dice_roll(1, 2, 0, 0);
            combat_damage_member(member, damage);
            missile->unk_bit9 = 0;
        }
    }
}

#pragma intrinsic(abs)

/* Queues the sound of a missile by its type (type 0 sound 0x1c, 1 0x37, 4 0x1e, 6 0x39 above the combat sound base; the other types are
   silent), except for a missile of owner 4 or higher (a monster or trap) in a map cell the party cannot see and 10 or more cells away on
   either axis. */
void missile_play_sound(struct placed_object *missile)
{
    int dy, dx, sound;

    dy = abs((missile->row >> 16) - (g_party_y >> 16));       /* distance in whole cells (the high words of the 16.16 positions) */
    dx = abs((missile->col >> 16) - (g_party_x >> 16));
    sound = -1;
    switch (missile->type) {
    case 0: sound = 0x1c; break;
    case 1: sound = 0x37; break;
    case 4: sound = 0x1e; break;
    case 6: sound = 0x39; break;
    }
    if (missile->owner >= 4 && !((struct map_cell *)g->level_map)[missile->cell].in_view && (dy >= 10 || dx >= 10)) return;
    if (sound != -1) snd_sfx_queue(g_snd_base_combat + sound, 0xff, 1, 1);
}
