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

#include "fixes.h"
#if FIX_B1130 && !defined(__WATCOMC__)
/* FIX_B1130 (lane 6.G; docs/fixes.md "B1130"; native builds only - the DOS builds' ray caster is the assembler, which
   reads the party's position by address): the camera the renderer draws from.  g_view_camera 0 - always but during a
   presentation frame - is the party's pose, read as the original reads it (g_world.party_x / party_y, g_vars.party_facing,
   through the scene description where the original does); a presentation frame between two world steps points it at the
   pose it shows (view_present_begin).  Position 16.16 (the cell in the high half), facing in whole degrees 0 .. 359. */
struct view_pose { int x, y, facing; };
extern struct view_pose *g_view_camera;
/* the camera's member m where the renderer read the party's pose as `original` (the same expression while no
   presentation frame is drawn) */
#define CAMERA_OR(m, original)  (g_view_camera ? g_view_camera->m : (original))
/* the pose frac / 0x10000 of the way from a to b (frac 0 .. 0x10000): the position in 16.16, the facing in whole degrees
   the short way round (a half turn goes the way the facing grows) */
extern void view_pose_lerp(struct view_pose *out, const struct view_pose *a, const struct view_pose *b, unsigned frac);
/* a presentation frame: view_present_begin keeps what the renderer leaves for the game's rules - the per-column records,
   the cast's camera, scratch and cache, the crossed cells, the draw list of the page on screen - points the camera at
   pose and holds the engine clock (clock_ticks returns the last count read: no clock read, no input drained while the
   frame is drawn); view_present_end, after the frame is drawn and its page shown and flipped, releases the clock, takes
   the camera back and puts all of it back, the draw list into the slot of the page now on screen. */
extern void view_present_begin(struct view_pose *pose);
/* the platform's presenter of the frames between the steps (include/pf_video.h pf_video_present_next), taken by
   view_set_scene: the game asks the engine, not the platform (src/game/world/frame.c); 0 without one */
extern int (*g_view_presenter)(unsigned from_tick, unsigned to_tick, unsigned *frac);
extern void view_present_end(void);
#endif

#endif
