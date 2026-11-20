/* @modular CODE2 */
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
void *memmove(void *, const void *, unsigned);

/* level_remove_story_door: story edit after scene 7: the fixture (door) of type 0x3c at row 31, column 13 is deleted
   from the fixture list (the later records move up, the count drops by one).  The count is a member of the level
   header; as a plain global -oa would cache it in a register, which the original does not. */
#define g_fixture0_type (*(unsigned short *)((char *)&g_fixtures + 14)) /* STANDIN: view, g_fixtures + 0xe */
#define g_fixtures (*(unsigned char (*)[])&g_fixtures) /* STANDIN: view, the module reads the table as bytes */
#define g_fixture0_row (*(short *)((char *)&g_fixtures + 2)) /* STANDIN: view, g_fixtures + 0x2 */
#define g_fixture0_col (*(short *)((char *)&g_fixtures + 6)) /* STANDIN: view, g_fixtures + 0x6 */
#include "keys.h"
#include "pfcodes.h"
#include "story.h"
#define STORY_DOOR_TYPE     0x3c
#define STORY_DOOR_ROW      0x1f
#define STORY_DOOR_COL      0xd
#define FIXTURE_TYPE(i) (*(unsigned short *)((char *)&g_fixture0_type + (i) * OBJECT_RECORD_SIZE))
#define FIXTURE_COL(i)  (*(short *)((char *)&g_fixture0_col + (i) * OBJECT_RECORD_SIZE))
#define FIXTURE_ROW(i)  (*(short *)((char *)&g_fixture0_row + (i) * OBJECT_RECORD_SIZE))
void level_remove_story_door(void)
{
    int i;
    for (i = 0; i < g_level_header.n_fixtures; i++) {
        if (FIXTURE_ROW(i) == STORY_DOOR_ROW && FIXTURE_COL(i) == STORY_DOOR_COL && FIXTURE_TYPE(i) == STORY_DOOR_TYPE) {
            memmove(g_fixtures + i * OBJECT_RECORD_SIZE, g_fixtures + (i + 1) * OBJECT_RECORD_SIZE, (g_level_header.n_fixtures - i - 1) * OBJECT_RECORD_SIZE);
            g_level_header.n_fixtures--;
            return;
        }
    }
}
