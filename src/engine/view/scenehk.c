/* @modular CODE2 */
/* The 3D view's questions to the level (docs/REFACTOR.md 6.4, steps 3.12 and 3.9z).  The renderer calls the hooks of
   g_view_scene_ops where it called the game by name in the original:
     cell_object        decal_draw_all (src/engine/view/decal.c): the wall-object record of a cell, 0 for none
     fixture_has_box    view_collect_fixtures (src/engine/view/sprites.c): whether a fixture type gets a screen box
                        for the cursor and the clicks
   The table is the engine's; the game registers its hooks at start-up (view_set_scene_ops, from game_init through
   scene_ops_register, src/game/level/scene_ops.c), before any view is drawn.  Unregistered: no cell holds a wall
   object (no decals) and no fixture is clickable.  Made in phase 3: no original. */
struct view_scene_ops { unsigned char *(*cell_object)(int col, int row); int (*fixture_has_box)(int type); };
static unsigned char *view_scene_no_object(int col, int row) { (void)col; (void)row; return 0; }
static int view_scene_no_box(int type) { (void)type; return 0; }
struct view_scene_ops g_view_scene_ops = { view_scene_no_object, view_scene_no_box };

/* Registers the game's scene hooks (copied). */
void view_set_scene_ops(const struct view_scene_ops *ops) { g_view_scene_ops = *ops; }
