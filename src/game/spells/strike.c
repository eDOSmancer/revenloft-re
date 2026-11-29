/* @modular CODE2 */
#include "c2state.h"
/* The rules of the damage spells (lane 4.U1, docs/REFACTOR.md 6.5): what spell_ray_fan, spell_flame_strike and
   spell_death_spell (cast.c) do to the monsters and the missile table.  The spell functions are the UI side: they play
   the sounds and the redrawn frames around these steps, in the original order (include/c2strike.h).  The damage goes
   through combat_damage_monster, which shows its own messages.  Made in phase 4: no original, no row in the symbol
   database. */
#include "records.h"
#include "world.h"
#include "codes.h"
#include "dice.h"
#include "c2combat.h"
#include "c2level.h"
#include "c2lib.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2world.h"
#include "c2strike.h"
#define RAY_STEP 0xa000                 /* 16.16: step of a spell ray */
#define MAP_CELLS ((struct map_cell *)g->level_map)
extern void move_step_vector(int *, int *, int, int);

/* The rays of a damage spell: one per degree from `angle_first` to `angle_last` (relative to the party facing), each
   starting at (origin_x, origin_y) (16.16 positions, first leaving the party's own area) and marching in steps of
   RAY_STEP for up to `range` steps, stopping at a wall or a closed door.  Every cell a ray enters gets a temporary
   record of type `kind` in g_missiles (with `mark_cells` set only one per cell, shared by all rays), and every active
   monster in that cell takes `damage` unless its immunity bits match `immunity_mask` (pre-shifted by 8: tested against
   the dword at +0x31 of the monster type); kind 0xb only hurts type 8 monsters with 10 hit points or fewer (2 points).
   Returns 0 when a ray starts outside the map (the rays before it stay), else 1.
   NOTE (original behaviour): records are added without checking the 150 record limit (B200); the monster loop runs one
   monster past n_monsters. */
int spell_ray_fan_fire(int angle_first, int angle_last, int range, int damage, int immunity_mask, int mark_cells, int kind, int origin_x, int origin_y)
{
    int pos_x, pos_y, step, angle, cell_index, dx, dy, rec, mon, face_frame, heading, blocked;
    struct placed_object *ray; struct monster *m;

    for (angle = angle_first; angle <= angle_last; angle++) {
        face_frame = (unsigned)rng_next() * 3 >> 15;
        heading = g_party_facing + angle;
        while (heading < 0) heading += DEG_360;
        while (heading >= DEG_360) heading -= DEG_360;
        move_step_vector(&dx, &dy, RAY_STEP, heading);
        pos_y = origin_y;
        pos_x = origin_x;
        while (move_point_near_party(pos_y, pos_x)) {
            pos_y += dy;
            pos_x += dx;
        }
        if ((pos_y >> 16) > gd->level_header.height || (pos_x >> 16) > gd->level_header.width) return 0;
        blocked = 0;
        for (step = 0; step <= range; step++) {
            pos_y += dy;
            pos_x += dx;
            if ((pos_y >> 16) >= gd->level_header.height || (pos_x >> 16) >= gd->level_header.width) continue;
            cell_index = (pos_y >> 16) * gd->level_header.width + (pos_x >> 16);
            if (MAP_CELLS[cell_index].door) {
                if (level_door_open_state(cell_index)) blocked = 1;
            } else if (MAP_CELLS[cell_index].wall) blocked = 1;
            if (blocked) break;
            if (mark_cells) {
                for (rec = 0; rec < g_missile_count; rec++)
                    if (gw->missiles[rec].cell == cell_index) break;
            } else rec = g_missile_count;
            if (rec == g_missile_count) {
                ray = &gw->missiles[rec];
                if (mark_cells) {                       /* in the middle of the cell */
                    ray->col = (pos_x & ~0xffff) | 0x8000;
                    ray->row = (pos_y & ~0xffff) | 0x8000;
                } else {
                    ray->col = pos_x;
                    ray->row = pos_y;
                }
                ray->cell = cell_index;
                ray->type = kind;
                ray->frame = face_frame;
                if (kind == 8) ray->frame = (unsigned)rng_next() * 3 >> 15;
                g_missile_count++;
                for (mon = 0; mon <= gd->level_header.n_monsters; mon++) {
                    m = &g->monsters[mon];
                    if (!(MONSTER_FLAG_WORD(m) & MONSTER_ABSENT) && m->cell == cell_index && (MONSTER_FLAG_WORD(m) & MONSTER_HUNTING) && m->hp != 0) {
                        if (kind == 0xb) {
                            if (m->type == 8 && m->hp <= 10) {
                                m->hp -= 2;
                                combat_damage_monster(m, &gw->monster_types[m->type], mon, 0, 0);
                            }
                        } else if (!(MTYPE_WORD_31(&gw->monster_types[m->type]) & immunity_mask))
                            combat_damage_monster(m, &gw->monster_types[m->type], mon, damage, 0);
                    }
                }
            }
        }
    }
    return 1;
}

/* Removes every record of type `kind` from the missile table (the rays of spell_ray_fan_fire once they were shown),
   the first one found each time. */
void spell_missiles_remove_kind(int kind)
{
    int rec, done;
    done = 0;
    do {
        for (rec = 0; rec < g_missile_count; rec++) {
            if (gw->missiles[rec].type == kind) {
                missile_remove(rec);
                break;
            }
        }
        if (rec == g_missile_count) done = 1;
    } while (!done);
}

/* Flame Strike on monster `monster`: an explosion record (missile type 10) at its position, then 6d8 damage unless its
   immunity bits 0x21 cover it.  The record stays until spell_flame_strike has shown it (it removes the last record). */
void spell_flame_strike_hit(int monster)
{
    int damage; struct placed_object *blast; struct monster *m = &g->monsters[monster];
    blast = &gw->missiles[g_missile_count];
    blast->type = 10;
    blast->col = m->col;
    blast->row = m->row;
    blast->cell = m->cell;
    g_missile_count++;
    damage = dice_roll(6, 8, 0, 0);
    if (!(gw->monster_types[m->type].immunity & 0x21)) combat_damage_monster(m, &gw->monster_types[m->type], monster, damage, 0);
}

/* Death Spell with `kills_left` kills (4d20, rolled by spell_death_spell): on the 2x2 map cells ending at the party's
   cell every live hostile monster (except type 8) is struck with its hit points + 1 damage, unless its type is proof
   against it (bit 7 of flags_31), one kill used each, until the kills are used up. */
void spell_death_spell_strike(int kills_left)
{
    int mon, row_off, col_off, cell_x, cell_y, first_x, first_y, cell_index;
    struct monster *m;

    first_x = (gw->party_x >> 16) - 1;      /* the party's map column and row (high halves of the 16.16 positions) */
    first_y = (gw->party_y >> 16) - 1;
    for (row_off = 0; row_off < 2; row_off++) {
        if (first_y + row_off >= 0 && first_y + row_off < gd->level_header.height) {
            cell_y = first_y + row_off;
            for (col_off = 0; col_off < 2; col_off++) {
                cell_x = first_x + col_off;
                if (cell_x >= 0 && cell_x < gd->level_header.width) {
                    cell_index = gd->level_header.width * cell_y + cell_x;
                    for (mon = 0; mon < gd->level_header.n_monsters; mon++) {
                        m = &g->monsters[mon];
                        if (!m->absent && mon_type_is_hostile(m->type) && m->type != 8 && m->cell == cell_index) {
                            if (kills_left <= 0) return;
                            if (!(gw->monster_types[m->type].flags_31 & 0x80)) {      /* not proof against Death Spell */
                                kills_left--;
                                combat_damage_monster(m, &gw->monster_types[m->type], mon, m->hp + 1, 0);
                            }
                        }
                    }
                }
            }
        }
    }
}
