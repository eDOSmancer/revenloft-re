/* @modular CODE2 */
#include "c2state.h"
#include "bssalign.h"
/* @fragment CODE2:m231dc:2 */
#include "c2cine.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2gfx.h"
#include "c2level.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2snd.h"
#include "c2story.h"
#include "c2world.h"
/* Cut scenes ("cinematics"): the animated sequences of the game (intro, prologue, story scenes, endings), played from
   the files CINEnn.ANM of the install directory, and the stream readers and decoders they use.  Main entry points:
   cine_play (play scene n and apply its story effect), cine_begin / cine_play_frames / cine_end (its three phases) and
   level_remove_story_door (the one level edit that follows scene 7).

   A scene file is a list of frames; a frame is a list of commands (type, length, data); each command is read into the
   chunk buffer g_cine_buf (CINE_BUF_SIZE bytes) and decoded from there with the cursor g_cine_pos.  The cursor is set
   to CINE_BUF_SIZE ("buffer used up") whenever the file position is changed. */
#include "world.h"
#include "records.h"
#include "codes.h"
#include <string.h>

/* level_remove_story_door: story edit after scene 7: the fixture (door) of type 0x3c at row 31, column 13 is deleted
   from the fixture list (the later records move up, the count drops by one). */
#include "keys.h"
#include "pfcodes.h"
#include "story.h"
#define STORY_DOOR_TYPE     0x3c
#define STORY_DOOR_ROW      0x1f
#define STORY_DOOR_COL      0xd
void level_remove_story_door(void)
{
    int i;
    for (i = 0; i < gd->level_header.n_fixtures; i++) {
        if ((gw->fixtures[i].row >> 16) == STORY_DOOR_ROW && (gw->fixtures[i].col >> 16) == STORY_DOOR_COL && gw->fixtures[i].type == STORY_DOOR_TYPE) {
            memmove(&gw->fixtures[i], &gw->fixtures[i + 1], (gd->level_header.n_fixtures - i - 1) * sizeof gw->fixtures[0]);
            gd->level_header.n_fixtures--;
            return;
        }
    }
}
