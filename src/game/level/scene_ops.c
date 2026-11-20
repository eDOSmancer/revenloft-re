/* @modular CODE2 */
/* What the 3D view asks of the game while it draws the scene (docs/REFACTOR.md 6.4 steps 3.12 and 3.13): the engine's renderer
   reads the level through g_view_scene_ops where it called the game by name before:
     cell_object        decal_draw_all (src/engine/view/decal.c), for each cell of the window around the party: the
                        cell's wall-object record (level_find_cell_object; its decal bit, kind, face and texture decide
                        whether and how a decal is drawn), 0 for none
     fixture_has_box    view_collect_fixtures (src/engine/view/sprites.c), for each fixture in view: whether the sprite
                        pass computes its screen box for the cursor and the clicks (fixture_type_is_clickable)
     door_state         the ray caster's hit routines (src/engine/view/x86/raycast.asm, step 3.13): the open state of the
                        door of a map cell (level_door_open_state)
     object_facing      the same: the facing bits of a cell's wall object (level_cell_object_facing)
   The table is the engine's (src/engine/view/scenehk.c); game_init registers these hooks first thing
   (scene_ops_register; step 3.9z - in 3.12 the table was defined here, a stand-in in the code segment).  Made in
   phase 3. */
extern unsigned char *level_find_cell_object(int col, int row);
extern int fixture_type_is_clickable(int type);
extern unsigned short level_door_open_state(int pos), level_cell_object_facing(int pos);
struct view_scene_ops {
    unsigned char *(*cell_object)(int col, int row); int (*fixture_has_box)(int type);
    unsigned short (*door_state)(int cell); unsigned short (*object_facing)(int cell);
};
static const struct view_scene_ops view_scene_ops = { level_find_cell_object, fixture_type_is_clickable, level_door_open_state, level_cell_object_facing };
extern void view_set_scene_ops(const struct view_scene_ops *);
void scene_ops_register(void) { view_set_scene_ops(&view_scene_ops); }
