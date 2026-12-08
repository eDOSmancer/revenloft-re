/* @fragment CODE2:m231dc:1 */
/* Uninitialised data of this module. */
int g_cine_timed_delay;
/* BSS end */
/* @modular CODE2 */
#include "c2cine.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2gfx.h"
#include "c2level.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2snd.h"
#include "c2story.h"
#include "c2world.h"
#include "world.h"
#include "records.h"
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "story.h"
#define CINE_BUF_SIZE       0x1f400
#include <string.h>
/* @fragment CODE2:m231dc:4 */

/* Initialised data of the module. */
P32T(char) g_cannot_find = P32_INIT("...Cannot Find");
int g_cine_scene = 0;
int g_cine_handle = 0;
unsigned char g_cine_timed = 0;
P32T(uchar) g_cine_buf = P32_INIT(0);
int g_cine_pos = CINE_BUF_SIZE;
unsigned char g_cine_palette_dirty = 0;
int g_cine_frame_delay = 0;
int g_cine_flag_f94 = 1;
struct cine_sequence g_cine_seq = { 0 };
int g_cine_seq_next = 0;
int g_cine_caption_on = 0;
int g_cine_caption_font = 0;
int g_cine_data_start = 0;
int g_cine_resume_pos = 0;
