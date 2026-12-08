/* @fragment CODE2:m106c0:1 */
/* Uninitialised data of this module. */
short g_automap_width;
short g_automap_height;
int g_automap_border_seed;
int g_automap_level;
int g_automap_floor_seed;
int g_automap_origin_col;
int g_automap_origin_row;
/* BSS end */
/* @modular CODE2 */
#include "c2amap.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2level.h"
#include "c2mon.h"
#include "c2svc.h"
#include "c2spell.h"
#include "c2text.h"
#include "c2world.h"
#include "codes.h"
#include "keys.h"
#include "world.h"
/* @fragment CODE2:m106c0:5 */

/* Initialised data of the module: the map class bytes, the notes buffer, the legend tiles, the file name template
   AUTOMAPS\AUTO???.MAP and the saved-level state (the button rectangles, the wall tile and printer character
   tables: g_automap_tables, amtables.c). */
unsigned char g_automap_cells[16384] = { 0 };
char g_automap_notes[2048] = { 0 };
unsigned char g_crlf[2] = { 0xd, 10 };
unsigned char g_automap_scroll_cmd = 0;
volatile unsigned char g_automap_live = 1;
unsigned char g_automap_legend_tiles[13] = { 6, 0x22, 0x2a, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38 };
unsigned char g_automap_show_notes = 1;
char g_automap_file_name[22] = {
    0x41, 0x55, 0x54, 0x4f, 0x4d, 0x41, 0x50, 0x53, 0x5c, 0x41, 0x55, 0x54, 0x4f, 0x3f, 0x3f, 0x3f,
    0x2e, 0x4d, 0x41, 0x50, 0, 0x6f
};
P32S(placed_object) g_automap_saved_fixtures = P32_INIT(0);
short g_automap_saved_fixture_count = 0;
struct automap_notes g_automap_saved_notes = { 0 };
unsigned char g_automap_title[52] = { 0 };

