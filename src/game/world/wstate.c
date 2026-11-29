/* @modular CODE2 */
/* The state object g_world (include/c2state.h, struct world_state; lane 4.G3): the head of the BSS of the original
   module m307e8 (0x72220 - 0x755e0) - the doors and fixtures, the missiles, the party position, the type table
   pointers and the few scalars between them, members in the original order.  Uninitialised data, defined here and
   nowhere else (one object per file: WCC386 orders a file's BSS itself).  Linked directly behind
   src/game/world/interact_data.c (the module's initialised data) and directly ahead of src/engine/view/camera.c and
   src/game/world/world_data.c (link/modular/CODE2/order.txt), so the three objects lie as the original's one block
   did: the original reads across them (B200, the party position views of the level header). */
#include "c2state.h"

struct world_state g_world;
