/* viewscn.h: the scene description of the 3D view (docs/REFACTOR.md 4.1 rule 4, 4.4; lane 4.G4).  The view renderer
   of the engine does not name the game's objects: it reads the level, the map, the monsters, fixtures, floor items and
   missiles with their type tables, the party position and records and the resource bases it draws from through
   g_view_scene, which the game points into its own objects at start-up (scene_ops_register, src/game/level/scene_ops.c,
   from game_init before any view is drawn; view_set_scene copies the description).  The members are pointers to the
   game's objects, not copies, so the engine always sees their current values; a pointer to a pointer for the type
   tables and resource bases, which the game sets only after the registration (res_load_game_data).  The engine reads
   through them and writes nothing but the map's view bits (the ray caster; docs/REFACTOR.md 4.1 rule 6). */
#ifndef _VIEWSCN_H
#define _VIEWSCN_H

#include "p32.h"
struct level_header; struct monster; struct monster_type; struct placed_object; struct item_type; struct party_member;

struct view_scene {
    struct level_header *level;         /* the level header: map size, the list counts, sky, ceiling and floor */
    unsigned short *map;                /* the map, one cell word per square (struct map_cell; width 128) */
    struct monster *monsters;           /* the level's monsters (level->n_monsters of them) */
    P32S(monster_type) *monster_types;      /* the monster type table (its pointer) */
    struct placed_object *fixtures;     /* doors and wall objects (level->n_fixtures) */
    P32T(uchar) *fixture_types;          /* the fixture type records, 7 bytes each (OBJECT_TYPE_SIZE; its pointer) */
    struct placed_object *floor_items;  /* the items on the floor (level->n_floor_items) */
    P32S(item_type) *item_types;        /* the item type table (its pointer) */
    struct placed_object *missiles;     /* the missiles in flight (*missile_count of them) */
    int *missile_count;
    P32T(uchar) *missile_types;          /* the missile type records, 7 bytes each (its pointer) */
    int *party_x, *party_y;             /* the party position, 16.16 (the cell in the high half) */
    struct party_member *party;         /* the four character records */
    int *res_base_hud;                  /* the first resource of the HUD pictures (INIT) */
    int *res_base_textures;             /* the first resource of the wall and decal textures (INIT) */
    int *snd_base_ui;                   /* the first sound of the interface sounds (INIT) */
};
extern struct view_scene g_view_scene;
extern void view_set_scene(const struct view_scene *scene);

#endif
