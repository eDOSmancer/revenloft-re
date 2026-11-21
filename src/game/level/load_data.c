/* @modular CODE2 */
#include "c2state.h"
#include "bssalign.h"
#include "c2amap.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2hud.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
#include "world.h"
#include "codes.h"
#include "story.h"
/* @fragment CODE2:m270ac:2 */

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
