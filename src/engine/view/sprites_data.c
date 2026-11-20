/* @fragment CODE2:m3ac80:1 */
#include "farproc.h"
#include "records.h"
struct DE { short column; unsigned short dist; unsigned short image; short idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
short g_view_group_fixture[10];
short g_view_group_dir[10];
struct DE g_view_draw_list[800];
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
#pragma pack(1)
struct MO { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, type; short timer, unk_12; unsigned short unk_bits0 : 6, frame : 3, unk_bits9 : 7; };
#pragma pack()
struct CELL { unsigned short unk_bits0 : 6, seen : 1, unk_bits7 : 9; };
extern struct DE g_view_draw_list[800]; extern void *g_monster_types;
#define g_fixtures (*(struct MO (*)[])&g_fixtures) /* STANDIN: view, the module reads the table as struct MO */
extern short g_view_sprite_base[4];
extern unsigned char g_ui_screen; extern unsigned short g_view_draw_count[];
#include "records.h"
 extern short g_cell_ring2[16];
extern short g_view_group_dir[10], g_view_group_fixture[10], g_view_sprite_base[4]; extern int g_sintab_param3, g_party_facing;
#pragma pack(1)
struct TY { unsigned char unk_00[0x14]; unsigned short image_base; unsigned char unk_16[2]; unsigned char dir_frames, unk_19, unk_1a, light, unk_1c; unsigned char unk_1d[0xa]; unsigned short unk_27; unsigned char frame_table[0x1c]; };
#pragma pack()
#define g_monster_types (*(struct TY **)&g_monster_types)
extern short g_view_sprite_base[4];
#undef g_monster_types
 extern char *g_res_base_hud; extern short g_detect_undead_count, g_detect_enemies_count;
/* @fragment CODE2:m3ac80:3 */

unsigned short g_view_draw_count[2] = { 0 };
short g_detect_undead_count = 0;
short g_detect_enemies_count = 0;
