/* c2strike.h: the rules of the damage spells (src/game/spells/strike.c; lane 4.U1, docs/REFACTOR.md 6.5).
   spell_ray_fan, spell_flame_strike and spell_death_spell (src/game/spells/cast.c) are the UI side: they play the sounds
   and the redrawn frames between these steps in the original order.  Made in phase 4: no original, no row in the symbol
   database. */
#ifndef C2STRIKE_H
#define C2STRIKE_H

/* a monster struck by a rule below, for the UI side to deal the damage to (combat_damage_monster; lane 4.V6) */
struct spell_hit { int monster, damage; };

/* the rays of a damage spell, as steps (spell_ray_fan_fire's loops: their place between two monsters struck) */
struct ray_fan {
    int angle, angle_last, range, damage, immunity_mask, mark_cells, kind, origin_x, origin_y;   /* the spell */
    int stage;                          /* RAYS_NEXT_RAY, RAYS_STEP, RAYS_MONSTERS */
    int face_frame, dx, dy, pos_x, pos_y, step;                     /* the ray of `angle` */
    int cell, monster;                  /* the cell just marked and the next monster to test in it */
};
#define RAYS_NEXT_RAY   0
#define RAYS_STEP       1
#define RAYS_MONSTERS   2
#define RAYS_DONE       0               /* spell_ray_fan_next: every ray fired */
#define RAYS_HIT        1               /* spell_ray_fan_next: *hit is struck, to be dealt; call again */
#define RAYS_OFF_MAP    2               /* spell_ray_fan_next: a ray started off the map, the spell ends */
/* the rays: records of type `kind` in g_missiles, the monsters they reach one at a time */
void spell_ray_fan_begin(struct ray_fan *rf, int angle_first, int angle_last, int range, int damage, int immunity_mask, int mark_cells, int kind, int origin_x, int origin_y);
int spell_ray_fan_next(struct ray_fan *rf, struct spell_hit *hit);
void spell_missiles_remove_kind(int kind);      /* every record of type `kind` out of g_missiles */
int spell_flame_strike_hit(int monster, struct spell_hit *hit); /* the explosion record and the 6d8; 1: *hit to deal */

/* Death Spell, as steps (the cells around the party, the kills left) */
struct death_spell { int kills_left, first_x, first_y, row_off, col_off, monster; };
void spell_death_spell_begin(struct death_spell *ds, int kills_left);
int spell_death_spell_next(struct death_spell *ds, struct spell_hit *hit);      /* 1: *hit slain, to be dealt */

#endif
