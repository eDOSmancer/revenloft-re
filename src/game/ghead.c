/* @modular CODE2 */
/* g_head, the message line's text and the monsters of the level (include/c2state.h, struct game_head; lane 4.A1c):
   uninitialised data, defined here and nowhere else.  Linked directly ahead of src/engine/view/viewst.c
   (link/modular/CODE2/order.txt): the monsters end where the view's scale table begins (B201, adjacent.txt). */
#include "c2state.h"

struct game_head g_head;
