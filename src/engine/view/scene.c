/* @modular CODE2 */
/* The scene description of the 3D view (include/viewscn.h; lane 4.G4): the engine's copy of the pointers into the
   game's objects that the renderer reads.  The game registers it at start-up (view_set_scene, from scene_ops_register
   in game_init), before any view is drawn.  Made in phase 4: no original. */
#include "viewscn.h"

struct view_scene g_view_scene;

/* Registers the game's scene description (copied). */
void view_set_scene(const struct view_scene *scene) { g_view_scene = *scene; }
