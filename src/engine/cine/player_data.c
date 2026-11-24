/* @fragment CODE2:m231dc:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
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
char *g_cannot_find = "...Cannot Find";
int g_cine_scene = 0;
int g_cine_handle = 0;
unsigned char g_cine_timed = 0;
unsigned char g_pad_00057f81[3] = { 0x79, 0x70, 0x65 };   /* filler bytes before the next name (alignment in the original: compiler buffer contents); STANDIN: exists only to reproduce the original data layout */
unsigned char *g_cine_buf = 0;
int g_cine_pos = CINE_BUF_SIZE;
unsigned char g_cine_palette_dirty = 0;
unsigned char g_pad_00057f8d[3] = { 0x2c, 0x20, 0x69 };   /* filler bytes before the next name (alignment in the original: compiler buffer contents); STANDIN: exists only to reproduce the original data layout */
int g_cine_frame_delay = 0;
int g_cine_flag_f94 = 1;
struct cine_sequence g_cine_seq = { 0 };
int g_cine_seq_next = 0;
int g_cine_caption_on = 0;
int g_cine_caption_font = 0;
int g_cine_data_start = 0;
int g_cine_resume_pos = 0;
