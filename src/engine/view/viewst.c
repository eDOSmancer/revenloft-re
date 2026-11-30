/* @modular CODE2 */
/* g_view, the ray caster's tables (include/c2state.h, struct view_state; lanes 4.G2, 4.A1c): the engine's object,
   uninitialised data, defined here and nowhere else.  Linked between src/game/ghead.c and src/game/state.c
   (link/modular/CODE2/order.txt): the tables lie between the monsters and the floor items as in the original
   (B201, B203, adjacent.txt; gate b checks the distances). */
#include "c2state.h"

struct view_state g_view;
