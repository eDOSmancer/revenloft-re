/* @modular CODE2 */
#include "bssalign.h"
#include "c2amap.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2hud.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
#include "world.h"
#include "codes.h"
#include "story.h"
#ifndef MEMBER_POSSESSED
#define MEMBER_POSSESSED 0x0100          /* status bit: possessed by Strahd (as codes.h) */
#endif
#include "world.h"
extern char g_level_work_path[];
extern unsigned short g_level_map[];
extern char g_monsters[], g_fixtures[2], g_floor_items[], *g_level_trigger_scripts;
extern char g_level_work_path[];
extern unsigned short g_level_map[];
extern char g_monsters[], g_fixtures[2], g_floor_items[], *g_level_trigger_scripts;
 extern int g_level;
#include "world.h"
#define monster_table ((struct monster_view *)g_monsters)
struct monster_view { int row; int col; int flags; unsigned short cell, type; short timer, hp; unsigned short state; };
  extern unsigned g_time_of_day; extern int g_level; extern unsigned char *g_monster_types;
#undef monster_table
#include <string.h>
#include "world.h"
#define g_level_trigger_scripts (*(unsigned char **)&g_level_trigger_scripts)
#define monster_table ((struct level_entity *)g_monsters)
#define floor_item_table ((struct level_entity *)g_floor_items)
#define level_map_words ((short *)g_level_map)
#define g_monster_types (*(char **)&g_monster_types)
#define fixture_table ((struct level_entity *)g_fixtures)
#pragma pack(1)
#pragma pack()
struct level_entity { short row_frac, row_cell, col_frac, col_cell; int flags; short cell, type, timer, hp; unsigned short unused_bit0 : 1, state : 2, facing : 3, frame : 3, unused_5 : 5, mode : 2; };
extern int g_level, g_pending_story_event, g_sky_last_hour, g_missile_count, g_palette_set, g_timed_script_phase, g_timed_script_mark; extern char g_level_work_path[], *g_msg_no_levels_dat;
extern unsigned char g_level_env_table[], g_level_env_light[], g_level_env_param3[];
/* @fragment CODE2:m270ac:2 */

#undef g_level_trigger_scripts
#undef monster_table
#undef floor_item_table
#undef level_map_words
#undef g_monster_types
#undef fixture_table
#pragma pack()

/* Module data: messages, the work file name and the per-level environment table */
char *g_msg_no_work_space = "No Space Available For Temporary Work Area";
char *g_msg_work_open_error = "Error trying to open level temp file.";
char *g_msg_no_levels_dat = "Cannot find file levels.dat";
char g_level_work_path[16] = "work\\lev???.dat";   /* the level number is written into the ??? */
/* three bytes per level (indexed level * 3 through the three symbols, which overlay one table): palette set,
   ambient shade, shade boost */
unsigned char g_level_env_table[1] = { 4 };
unsigned char g_level_env_light[1] = { 10 };
unsigned char g_level_env_param3[98] = {
    3, 4, 10, 3, 4, 10, 3, 2, 10, 3, 2, 10, 3, 3, 10, 3,
    3, 10, 3, 2, 10, 3, 4, 0, 0, 2, 10, 3, 3, 10, 3, 3,
    0, 0, 2, 10, 3, 2, 10, 3, 2, 10, 3, 4, 10, 3, 4, 0,
    0, 4, 0, 0, 3, 0, 0, 4, 10, 3, 3, 10, 3, 3, 10, 3,
    4, 0, 0, 3, 0, 0, 3, 0, 0, 4, 0, 0, 4, 0, 0, 3,
    10, 3, 2, 10, 3, 0, 10, 3, 3, 10, 3, 4, 0, 0, 4, 10,
    3
};
