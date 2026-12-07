/* @modular CODE2 */
/* g_panels, the state of the game screen's panels (include/c2state.h, struct panel_state; lane 4.A1): defined here
   and nowhere else (a state object's definitions file holds nothing else: the tests replace it by a generated object). */
#include "c2state.h"

struct panel_state g_panels = { { 0, 0 }, { 0, 0 }, { 0, 0, 0, 0 }, { 0, 0 }, 0, { 0, 0, 0, 0 }, { 0, 0 }, { 0x88000, 0x80100 } };
