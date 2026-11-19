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
struct cine_sequence { int active, frames_left; };
extern struct cine_sequence g_cine_seq;
#define CINE_BUF_SIZE       0x1f400
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
extern unsigned char *g_cine_buf, g_palette_backup[], g_cine_palette_dirty; extern int g_cine_pos;
extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
extern unsigned char *g_cine_buf, g_palette_backup[], g_cine_palette_dirty; extern int g_cine_pos;
extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
extern unsigned char *g_cine_buf, g_text_buf[]; extern int g_cine_pos, g_draw_page;
extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
 extern int pf_file_seek(int, int, int);
extern struct cine_sequence g_cine_seq;
extern int pf_file_seek(int, int, int); extern int g_cine_handle, g_cine_pos;
extern void pf_file_read(void *, unsigned, int), gfx_set_palette(unsigned char *);
extern unsigned char g_palette_backup[], g_text_buf[];
#define g_text_buf ((char *)g_text_buf)   /* STANDIN: cast view of the scratch text buffer (char *) that reproduces the original argument types */
extern void pf_file_read(void *, unsigned, int), pf_ticks(void);
extern void pf_video_copy_page(int), gfx_set_palette(unsigned char *), sys_wait_ticks(unsigned, int);
extern int g_cine_handle, g_cine_frame_delay, g_cine_caption_on, g_cine_caption_font, g_draw_page, g_cine_timed_delay, g_cine_flag_f94; extern unsigned char g_cine_timed, g_cine_palette_dirty, g_palette_backup[]; 
#undef g_text_buf
#include <string.h>
#define g_text_buf ((char *)g_text_buf)   /* STANDIN: cast view of the scratch text buffer (char *), as above */
extern char g_res_install_path[], *g_cannot_find; extern unsigned char g_palette[];
extern int pf_file_open_read(char *); extern void pal_load(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), sys_fatal(char *), pf_file_seek(int, int, int);
#undef g_text_buf
#define pf_file_seek ((int (*)(int, int, int))pf_file_seek)   /* STANDIN: cast view of the seek function (int result) that reproduces the original call code */
extern struct cine_sequence g_cine_seq;
#undef pf_file_seek
#define g_cine_buf ((void *)g_cine_buf)   /* STANDIN: cast view of the chunk buffer pointer (void *) that reproduces the original call code of mem_free */
extern void gfx_set_palette(unsigned char *);
extern void pal_load(unsigned char *, int, int, char *, int);
extern unsigned char g_palette[];
#undef g_cine_buf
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
