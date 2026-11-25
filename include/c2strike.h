/* c2strike.h: the rules of the damage spells (src/game/spells/strike.c; lane 4.U1, docs/REFACTOR.md 6.5).
   spell_ray_fan, spell_flame_strike and spell_death_spell (src/game/spells/cast.c) are the UI side: they play the sounds
   and the redrawn frames between these steps in the original order.  Made in phase 4: no original, no row in the symbol
   database. */
#ifndef C2STRIKE_H
#define C2STRIKE_H

/* the rays: records of type `kind` in g_missiles, damage to the monsters they reach; 0: a ray started off the map */
int spell_ray_fan_fire(int angle_first, int angle_last, int range, int damage, int immunity_mask, int mark_cells, int kind, int origin_x, int origin_y);
void spell_missiles_remove_kind(int kind);      /* every record of type `kind` out of g_missiles */
void spell_flame_strike_hit(int monster);       /* the explosion record and the 6d8 damage */
void spell_death_spell_strike(int kills_left);  /* up to `kills_left` monsters around the party slain */

#endif
