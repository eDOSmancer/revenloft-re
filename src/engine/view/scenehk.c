/* @modular CODE2 */
/* The 3D view's questions to the level (docs/REFACTOR.md 6.4, steps 3.12, 3.9z and 3.13).  The renderer calls the
   hooks of g_view_scene_ops where it called the game by name in the original:
     cell_object        decal_draw_all (src/engine/view/decal.c): the wall-object record of a cell, 0 for none
     fixture_has_box    view_collect_fixtures (src/engine/view/sprites.c): whether a fixture type gets a screen box
                        for the cursor and the clicks
     door_state         the hit routines of view_cast (src/engine/view/x86/raycast.asm, through view_scene_door_state;
                        step 3.13): the open state of the door of a map cell, shifted left 12 bits, 0x8000 for none
     object_facing      the same, through view_scene_object_facing: the facing bits of a cell's wall object, 0 for none
   The table is the engine's; the game registers its hooks at start-up (view_set_scene_ops, from game_init through
   scene_ops_register, src/game/level/scene_ops.c), before any view is drawn.  Unregistered: no cell holds a wall
   object (no decals), no fixture is clickable, no cell holds a door or a faced wall object.  Made in phase 3: no
   original. */
struct view_scene_ops {
    unsigned char *(*cell_object)(int col, int row); int (*fixture_has_box)(int type);
    unsigned short (*door_state)(int cell); unsigned short (*object_facing)(int cell);
};
static unsigned char *view_scene_no_object(int col, int row) { (void)col; (void)row; return 0; }
static int view_scene_no_box(int type) { (void)type; return 0; }
static unsigned short view_scene_no_door(int cell) { (void)cell; return 0x8000; }
static unsigned short view_scene_no_facing(int cell) { (void)cell; return 0; }
struct view_scene_ops g_view_scene_ops = { view_scene_no_object, view_scene_no_box, view_scene_no_door, view_scene_no_facing };

/* Registers the game's scene hooks (copied). */
void view_set_scene_ops(const struct view_scene_ops *ops) { g_view_scene_ops = *ops; }

/* The ray caster's two questions (called by name from the assembler, which calls a function and keeps ebx / ecx
   itself): the door state and the wall object facing of map cell `cell` (row * width + col). */
unsigned short view_scene_door_state(int cell) { return g_view_scene_ops.door_state(cell); }
unsigned short view_scene_object_facing(int cell) { return g_view_scene_ops.object_facing(cell); }
