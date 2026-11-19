/* @modular CODE2 */
/* What the 3D view asks of the game while it draws the scene (docs/REFACTOR.md 6.4 step 3.12): the engine's renderer
   reads the level through g_view_scene_ops where it called the game by name before:
     cell_object        decal_draw_all (src/engine/view/decal.c), for each cell of the window around the party: the
                        cell's wall-object record (level_find_cell_object; its decal bit, kind, face and texture decide
                        whether and how a decal is drawn), 0 for none
     fixture_has_box    view_collect_fixtures (src/engine/view/sprites.c), for each fixture in view: whether the sprite
                        pass computes its screen box for the cursor and the clicks (fixture_type_is_clickable)
   Registered by this definition (a static initialiser; the unit tests run the renderer without start-up code).
   STANDIN: in the code segment, as the hooks of step 3.8, so that the data layout does not move.  Made in phase 3. */
extern unsigned char *level_find_cell_object(int col, int row);
extern int fixture_type_is_clickable(int type);
struct view_scene_ops { unsigned char *(*cell_object)(int col, int row); int (*fixture_has_box)(int type); };
struct view_scene_ops __based(__segname("_CODE")) g_view_scene_ops = { level_find_cell_object, fixture_type_is_clickable };
