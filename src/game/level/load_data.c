/* @modular CODE2 */
#include "c2state.h"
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

/* Module data: messages, the work file name (the per-level environment: g_level_env, levelenv.c) */
P32T(char) g_msg_no_work_space = P32_INIT("No Space Available For Temporary Work Area");
P32T(char) g_msg_work_open_error = P32_INIT("Error trying to open level temp file.");
P32T(char) g_msg_no_levels_dat = P32_INIT("Cannot find file levels.dat");
char g_level_work_path[16] = "work\\lev???.dat";   /* the level number is written into the ??? */
