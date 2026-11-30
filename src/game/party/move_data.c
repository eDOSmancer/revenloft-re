/* @fragment CODE2:m3c800:1 */
#include "records.h"
/* Uninitialised data of this module. */
int g_party_cell_saved;
int g_party_prev_col;
int g_party_prev_row;
/* BSS end */
/* @modular CODE2 */
#include "codes.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2res.h"
#include "c2script.h"
#include "c2story.h"
#include "c2world.h"
#include "keys.h"
#include "world.h"
void move_step_vector(int *col_step, int *row_step, int dist, int ang);
#define FX T17_FX
union FX { int v; struct { short f, i; } s; };
/* @fragment CODE2:m3c800:3 */

#undef move_step_vector
#undef FX

int g_party_last_col = -1;
int g_party_last_row = -1;
int g_party_teleported = 0;
