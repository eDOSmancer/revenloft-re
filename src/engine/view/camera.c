/* @modular CODE2 */
/* g_camera, the camera of the first-person view (include/c2state.h, struct view_camera; lane 4.G3): uninitialised data,
   defined here and nowhere else.  Linked directly behind src/game/world/wstate.c (g_world) and ahead of
   src/game/world/world_data.c (link/modular/CODE2/order.txt): the original's neighbours of these 52 bytes. */
#include "c2state.h"

struct view_camera g_camera;
