/* @fragment CODE2:m3ac80:1 */
#include "farproc.h"
#include "records.h"
struct DE { short column; unsigned short dist; unsigned short image; short idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
short g_view_group_fixture[10];
short g_view_group_dir[10];
struct draw_entry g_view_draw_list[2][400];
short g_cell_ring2[16];
short g_cell_ring1[16];
short g_view_sprite_base[4];
/* BSS end */
/* @modular CODE2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2level.h"
#include "c2mon.h"
#include "c2res.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
#include "world.h"
#include "codes.h"
extern short g_detect_undead_count, g_detect_enemies_count;
/* @fragment CODE2:m3ac80:3 */

unsigned short g_view_draw_count[2] = { 0 };
short g_detect_undead_count = 0;
short g_detect_enemies_count = 0;
