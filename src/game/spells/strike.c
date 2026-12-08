/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
/* The rules of the damage spells (lane 4.U1, docs/REFACTOR.md 6.5): what spell_ray_fan, spell_flame_strike and
   spell_death_spell (cast.c) do to the monsters and the missile table.  The spell functions are the UI side: they play
   the sounds and the redrawn frames around these steps, in the original order (include/c2strike.h).  The rules take
   no damage themselves: they return each monster struck (struct spell_hit) and the UI side deals it through
   combat_damage_monster, which shows its own messages (lane 4.V6).  Made in phase 4: no original, no row in the symbol
   database. */
#include "records.h"
#include "world.h"
#include "codes.h"
#include "dice.h"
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
   the dword at +0x31 of the monster type); kind 0xb only hurts type 8 monsters with 10 hit points or fewer (2 points,
   taken here; the damage played is 0).
   A step function (lane 4.V6): spell_ray_fan_next goes on until the next monster is struck and returns RAYS_HIT with
   it in *hit - the UI side deals the damage (combat_damage_monster: its sounds, messages and experience) and calls
   again, so every call keeps its place between the rays' random numbers - then RAYS_DONE, or RAYS_OFF_MAP when a ray
   starts outside the map (the rays before it stay).
   NOTE (original behaviour): records are added without checking the 150 record limit (B200); the monster loop runs one
   monster past n_monsters. */
void spell_ray_fan_begin(struct ray_fan *rf, int angle_first, int angle_last, int range, int damage, int immunity_mask, int mark_cells, int kind, int origin_x, int origin_y)
{
    rf->angle = angle_first;
    rf->angle_last = angle_last;
    rf->range = range;
    rf->damage = damage;
    rf->immunity_mask = immunity_mask;
    rf->mark_cells = mark_cells;
    rf->kind = kind;
    rf->origin_x = origin_x;
    rf->origin_y = origin_y;
    rf->stage = RAYS_NEXT_RAY;
}

int spell_ray_fan_next(struct ray_fan *rf, struct spell_hit *hit)
{
    int heading, cell_index, rec, blocked;
    struct placed_object *ray; struct monster *m;

    for (;;) {
        switch (rf->stage) {
        case RAYS_NEXT_RAY:                     /* the ray of rf->angle leaves the party's area */
            if (rf->angle > rf->angle_last) return RAYS_DONE;
            rf->face_frame = (unsigned)rng_next() * 3 >> 15;
            heading = gvr->party_facing + rf->angle;
            while (heading < 0) heading += DEG_360;
            while (heading >= DEG_360) heading -= DEG_360;
            move_step_vector(&rf->dx, &rf->dy, RAY_STEP, heading);
            rf->pos_y = rf->origin_y;
            rf->pos_x = rf->origin_x;
            while (move_point_near_party(rf->pos_y, rf->pos_x)) {
                rf->pos_y += rf->dy;
                rf->pos_x += rf->dx;
            }
#if FIX_B204
            if (rf->pos_y < 0 || rf->pos_x < 0) return RAYS_OFF_MAP;     /* FIX_B204 (docs/fixes.md) */
#endif
            if ((rf->pos_y >> 16) > gd->level_header.height || (rf->pos_x >> 16) > gd->level_header.width) return RAYS_OFF_MAP;
            rf->step = 0;
            rf->stage = RAYS_STEP;
            break;
        case RAYS_STEP:                         /* step rf->step of the ray */
            if (rf->step > rf->range) {
                rf->angle++;
                rf->stage = RAYS_NEXT_RAY;
                break;
            }
            rf->pos_y += rf->dy;
            rf->pos_x += rf->dx;
#if FIX_B204
            if (rf->pos_y < 0 || rf->pos_x < 0 || (rf->pos_y >> 16) >= gd->level_header.height || (rf->pos_x >> 16) >= gd->level_header.width) {   /* FIX_B204 */
#else
            if ((rf->pos_y >> 16) >= gd->level_header.height || (rf->pos_x >> 16) >= gd->level_header.width) {
#endif
                rf->step++;
                break;
            }
            cell_index = (rf->pos_y >> 16) * gd->level_header.width + (rf->pos_x >> 16);
            blocked = 0;
            if (MAP_CELLS[cell_index].door) {
                if (level_door_open_state(cell_index)) blocked = 1;
            } else if (MAP_CELLS[cell_index].wall) blocked = 1;
            if (blocked) {
                rf->angle++;
                rf->stage = RAYS_NEXT_RAY;
                break;
            }
            if (rf->mark_cells) {
                for (rec = 0; rec < gvr->missile_count; rec++)
                    if (gw->missiles[rec].cell == cell_index) break;
            } else rec = gvr->missile_count;
            if (rec != gvr->missile_count) {
                rf->step++;
                break;
            }
#if FIX_B200
            if (rec >= MISSILE_MAX) {           /* FIX_B200 (docs/fixes.md): the table is full - no record, no damage here */
                rf->step++;
                break;
            }
#endif
            ray = &gw->missiles[rec];
            if (rf->mark_cells) {                   /* in the middle of the cell */
                ray->col = (rf->pos_x & ~0xffff) | 0x8000;
                ray->row = (rf->pos_y & ~0xffff) | 0x8000;
            } else {
                ray->col = rf->pos_x;
                ray->row = rf->pos_y;
            }
            ray->cell = cell_index;
            ray->type = rf->kind;
            ray->frame = rf->face_frame;
            if (rf->kind == 8) ray->frame = (unsigned)rng_next() * 3 >> 15;
            gvr->missile_count++;
            rf->cell = cell_index;
            rf->monster = 0;
            rf->stage = RAYS_MONSTERS;
            break;
        case RAYS_MONSTERS:                     /* the monsters of the cell just marked, from rf->monster on */
#if FIX_B201
            for (; rf->monster < gd->level_header.n_monsters; rf->monster++) {     /* FIX_B201 (docs/fixes.md) */
#else
            for (; rf->monster <= gd->level_header.n_monsters; rf->monster++) {
#endif
                m = &gh->monsters[rf->monster];
                if (!(MONSTER_FLAG_WORD(m) & MONSTER_ABSENT) && m->cell == rf->cell && (MONSTER_FLAG_WORD(m) & MONSTER_HUNTING) && m->hp != 0) {
                    if (rf->kind == 0xb) {
                        if (m->type == 8 && m->hp <= 10) {
                            m->hp -= 2;
                            hit->monster = rf->monster++;
                            hit->damage = 0;
                            return RAYS_HIT;
                        }
                    } else if (!(MTYPE_WORD_31(&P32_GET(gw->monster_types)[m->type]) & rf->immunity_mask)) {
                        hit->monster = rf->monster++;
                        hit->damage = rf->damage;
                        return RAYS_HIT;
                    }
                }
            }
            rf->step++;
            rf->stage = RAYS_STEP;
            break;
        }
    }
}

/* Removes every record of type `kind` from the missile table (the rays of spell_ray_fan_fire once they were shown),
   the first one found each time. */
void spell_missiles_remove_kind(int kind)
{
    int rec, done;
    done = 0;
    do {
        for (rec = 0; rec < gvr->missile_count; rec++) {
            if (gw->missiles[rec].type == kind) {
                missile_remove(rec);
                break;
            }
        }
        if (rec == gvr->missile_count) done = 1;
    } while (!done);
}

/* Flame Strike on monster `monster`: an explosion record (missile type 10) at its position, then 6d8 damage unless its
   immunity bits 0x21 cover it: 1 with the damage in *hit for the UI side to deal (combat_damage_monster), 0 when it is
   immune.  The record stays until spell_flame_strike has shown it (it removes the last record). */
int spell_flame_strike_hit(int monster, struct spell_hit *hit)
{
    int damage; struct placed_object *blast; struct monster *m = &gh->monsters[monster];
    blast = &gw->missiles[gvr->missile_count];
    blast->type = 10;
    blast->col = m->col;
    blast->row = m->row;
    blast->cell = m->cell;
    gvr->missile_count++;
    damage = dice_roll(6, 8, 0, 0);
    if (P32_GET(gw->monster_types)[m->type].immunity & 0x21) return 0;
    hit->monster = monster;
    hit->damage = damage;
    return 1;
}

/* Death Spell with `kills_left` kills (4d20, rolled by spell_death_spell): on the 2x2 map cells ending at the party's
   cell every live hostile monster (except type 8) is struck with its hit points + 1 damage, unless its type is proof
   against it (bit 7 of flags_31), one kill used each, until the kills are used up.  A step function (lane 4.V6):
   spell_death_spell_next returns 1 with the next monster struck in *hit - the UI side deals the damage
   (combat_damage_monster) and calls again - and 0 when the cells are done or the kills used up. */
void spell_death_spell_begin(struct death_spell *ds, int kills_left)
{
    ds->kills_left = kills_left;
    ds->first_x = (gw->party_x >> 16) - 1;      /* the party's map column and row (high halves of the 16.16 positions) */
    ds->first_y = (gw->party_y >> 16) - 1;
    ds->row_off = 0;
    ds->col_off = 0;
    ds->monster = 0;
}

int spell_death_spell_next(struct death_spell *ds, struct spell_hit *hit)
{
    int cell_x, cell_y, cell_index;
    struct monster *m;

    for (; ds->row_off < 2; ds->row_off++, ds->col_off = 0) {
        if (ds->first_y + ds->row_off < 0 || ds->first_y + ds->row_off >= gd->level_header.height) continue;
        cell_y = ds->first_y + ds->row_off;
        for (; ds->col_off < 2; ds->col_off++, ds->monster = 0) {
            cell_x = ds->first_x + ds->col_off;
            if (cell_x < 0 || cell_x >= gd->level_header.width) continue;
            cell_index = gd->level_header.width * cell_y + cell_x;
            for (; ds->monster < gd->level_header.n_monsters; ds->monster++) {
                m = &gh->monsters[ds->monster];
                if (!m->absent && mon_type_is_hostile(m->type) && m->type != 8 && m->cell == cell_index) {
                    if (ds->kills_left <= 0) {
                        ds->row_off = 2;                /* the kills are used up: nothing more */
                        return 0;
                    }
                    if (!(P32_GET(gw->monster_types)[m->type].flags_31 & 0x80)) {      /* not proof against Death Spell */
                        ds->kills_left--;
                        hit->monster = ds->monster++;
                        hit->damage = m->hp + 1;
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}
