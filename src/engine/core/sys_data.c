/* @fragment CODE2:m3e340:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct RES g_res_header;
/* @fragment CODE1:m184d0:1 */
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
char g_numstr_buf[34];
/* @fragment CODE2:m3e340:2 */
char g_numstr_buf[34];
/* @fragment CODE1:m184d0:2 CODE2:m3e340:3 */
unsigned char g_pagestack[10];
/* @fragment CODE1:m184d0:3 */
int g_frame_mark_tick;
/* @fragment CODE2:m3e340:4 */
unsigned g_frame_mark_tick;
/* @modular CODE1 */
#include "c1ail.h"
#include "c1app.h"
#include "c1chgen.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1snd.h"
#include "c1text.h"
#include "vmode.h"
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "rescodes.h"
#include <i86.h>
#include <stdlib.h>
#include "records.h"
extern void sys_fatal(char *), gfx_set_draw_page(int); extern unsigned char g_pagestack_depth, g_pagestack[];
extern unsigned pf_ticks(void); extern int g_frame_mark_tick;
#include <i86.h>
struct res_group { int fh, loaded_count, count; void *entries; };
extern int g_res_group_count; extern struct res_group *g_res_groups;
extern unsigned char g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
void sys_idle(void);
void *memset(void *, int, unsigned); extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void sys_fatal(char *), pf_file_close(int); extern unsigned char g_res_path_flags[], g_res_install_path[];
#pragma pack(1)
#pragma pack()
extern int pf_file_read(void *, unsigned, int);
extern unsigned char g_res_path_flags[];
extern char g_res_install_path[];
#pragma pack()
extern void res_unlock(int, int), res_release(int, int); extern int g_res_group_count;
void res_release_all(void);
#pragma pack(1)
#pragma pack()
#pragma pack()
extern void res_release_all(void), pf_file_close(int), mem_free(void *); extern int g_res_group_count;
void res_close_files(void);
#include <i86.h>
#include <string.h>
#pragma pack(1)
struct res_header { unsigned short magic; unsigned char type; short len; char *data; };
#pragma pack()
extern void pf_file_seek_entry(int, int), sys_fatal(char *); extern int pf_file_read(void *, unsigned, int);
void res_read_entry(struct res_header *res, int index, int fd, int group);
#pragma pack()
#include <string.h>
#pragma pack(1)
#pragma pack()
extern void res_read_entry(struct res_header *, int, int, int), mem_free(void *);
void res_load(int index, int group);
#pragma pack()
#pragma pack(1)
#pragma pack()
void res_release(int index, int group);
#pragma pack()
#pragma pack(1)
#pragma pack()
#pragma pack()
void res_lock(int index, int group);
void res_unlock(int index, int group);
extern void res_unlock(int, int); extern int g_res_group_count, g_ui_font_index;
extern void res_release_all(void), res_load(int, int), res_lock(int, int); extern int g_ui_font_index;
#include <dos.h>
void *memset(void *, int, unsigned);
extern unsigned char *g_cfg;
extern int pf_file_read(void *, unsigned, int), mouse_reset(void);
extern void res_unlock(int, int), res_load(int, int), res_lock(int, int); extern int g_ui_font_index, g_game_title; extern unsigned char g_msgbox_colour;
extern void mouse_reset(void), snd_music_shutdown(void), snd_sfx_shutdown(void), ail_shutdown(int), res_close_files(void), irq_restore(void); extern char *g_cfg; extern int g_snd_music_ready, g_snd_sfx_ready;
void sys_shutdown(int quit);
extern int ui_msgbox(char *, int); extern void pf_dos_print(char *); extern int g_ui_font_index; extern unsigned char g_sys_flags;
void sys_fatal(char *msg);
extern void gfx_set_draw_page(int), gfx_get_block(void *, int, int, int, int), text_draw_string(char *, int), gfx_put_block(void *, int, int, int, int), mem_free(void *), pf_dos_print(char *);
int ui_msgbox(char *msg, int mode);
#include <string.h>
extern void sys_idle(void), chargen_finish_and_exit(int), sys_shutdown(int); extern int ui_msgbox(char *, int);
/* @fragment CODE1:m184d0:81 */

/* Module data. g_mouse_state: the mouse state record (see mouse_present); g_cfg: the configuration block (sound
   setup, see sys_init); g_res_path_flags / g_res_install_path: contents of INFO.DAT; g_sys_flags: quit request bits;
   g_game_title: char * of the title shown in the quit prompt; g_msgbox_colour: base colour of the message box
   gradient; the two hook objects hold function addresses. */
short *g_mouse_state = 0;
/* @fragment CODE2:m3e340:5 */
/* BSS end */
/* @modular CODE2 */
#include "c2ail.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2snd.h"
#include "c2text.h"
#include "keys.h"
#include "rescodes.h"
extern unsigned pf_ticks(void); extern unsigned g_frame_mark_tick;
#define pf_ticks ((int (*)(void))pf_ticks)
#undef pf_ticks
 extern unsigned char g_res_path_flags[13], g_res_install_path[];
#include <string.h>
#define g_res_install_path ((char *)g_res_install_path)
#pragma pack(1)
struct RE { unsigned short type : 4, locked : 1, unk_bits5 : 3, unk_byte1 : 8; unsigned char state; unsigned short last_used; int data; };
#pragma pack()
struct RF { int fh, loaded_count, count; struct RE *entries; };
extern struct RF *g_res_groups; extern int g_res_group_count; extern unsigned char g_res_path_flags[]; 
#undef g_res_install_path
#pragma pack()
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#pragma pack(1)
#pragma pack()
extern int g_res_group_count; extern struct RF *g_res_groups;
#pragma pack()
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#include <string.h>
#pragma pack(1)
struct RES { unsigned short magic; unsigned char type; short len; char *data; };
#pragma pack()
#pragma pack()
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#include <string.h>
#define g_res_groups ((struct GRP *)g_res_groups)
#define pf_ticks ((unsigned (*)(void))pf_ticks)
#pragma pack(1)
struct REC { unsigned short type : 4, locked : 1; unsigned char state; unsigned short last_used; void *data; };
#pragma pack()
struct GRP { int fh, loaded_count, count; struct REC *entries; };
 extern void (*g_res_load_hook)(int, int); extern struct RES g_res_header;
#undef g_res_groups
#undef pf_ticks
#pragma pack()
#define g_res_groups ((struct S *)g_res_groups)
#pragma pack(1)
struct E { unsigned short type : 4, locked : 1, unk_bits5 : 11; unsigned char state; unsigned short last_used; int data; };
#pragma pack()
struct S { int fh, loaded_count, count; struct E *entries; };
#undef g_res_groups
#pragma pack()
#pragma pack(1)
#pragma pack()
extern int g_res_group_count; extern struct RF *g_res_groups;
#pragma pack()
#define E T35_E
#define S T35_S
#define g_res_groups ((struct S *)g_res_groups)
struct E { unsigned char flags, unk_01, state, unk_03[6]; };
struct S { int fh, loaded_count, count; struct E *entries; };
#undef g_res_groups
#undef E
#undef S
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#define g_res_groups ((struct S *)g_res_groups)
#undef g_res_groups
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#include <dos.h>
#include <conio.h>
#include <string.h>
#include <stdlib.h>
extern unsigned g_dos_error_code; extern short g_gfx_unknown_182; extern unsigned char g_gfx_msgbox_rows, g_gfx_flag68, g_gfx_mode; extern int g_ui_font_index; extern short *g_mouse_state; extern int _argc; extern char **_argv;
extern char *g_cfg;
extern unsigned g_dos_error_code; extern short g_gfx_unknown_182; extern unsigned char g_gfx_msgbox_rows, g_gfx_flag68, g_gfx_mode; extern int g_ui_font_index; extern short *g_mouse_state; extern int _argc; extern char **_argv;
extern char *g_cfg;
#pragma pack(1)
#pragma pack()
extern int g_ui_font_index; extern char *g_game_title; extern struct RF *g_res_groups; extern unsigned char g_msgbox_colour;
#pragma pack()
#include "snd.h"
extern int g_snd_music_ready, g_snd_sfx_ready; extern struct RF *g_res_groups; extern char *g_cfg;
#include <string.h>
extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;
extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;
extern int g_ui_font_index; extern unsigned char g_sys_flags;
extern unsigned char g_gfx_mode, g_gfx_draw_page, g_gfx_show_page, g_gfx_msgbox_rows, g_msgbox_colour; extern int g_ui_font_index; extern short g_gfx_split_row;
extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;
extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;
/* @fragment CODE2:m3e340:86 */

short *g_mouse_state = 0;
/* @fragment CODE1:m184d0:82 */
unsigned char *g_cfg = 0;
/* @fragment CODE2:m3e340:87 */
char *g_cfg = 0;
/* @fragment CODE1:m184d0:83 CODE2:m3e340:88 */
unsigned char g_res_path_flags[13] = { 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 1 };
unsigned char g_res_install_path[80] = { 0 };
unsigned char g_sys_flags = 0;
unsigned char g_sys_quit_prompt_busy = 0;
/* @fragment CODE1:m184d0:84 */
unsigned char g_pad_00032b03[1] = { 0 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
/* @fragment CODE2:m3e340:89 */
unsigned char g_sys_pad_f0b3[1] = { 0 };   /* bytes before the next name STANDIN: filler bytes that exist only to reproduce the data image */
/* @fragment CODE1:m184d0:85 CODE2:m3e340:90 */
int g_res_group_count = 0;
/* @fragment CODE1:m184d0:86 */
struct res_group *g_res_groups = 0;
/* @fragment CODE2:m3e340:91 */
struct RF *g_res_groups = 0;
/* @fragment CODE1:m184d0:87 */
int g_game_title = 0;
/* @fragment CODE2:m3e340:92 */
char *g_game_title = 0;
/* @fragment CODE1:m184d0:88 CODE2:m3e340:93 */
int g_ui_font_index = -1;
unsigned char g_msgbox_colour = 0;
/* @fragment CODE1:m184d0:89 */
unsigned char g_pad_00032b15[3] = { 0, 0, 0x66 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
/* @fragment CODE2:m3e340:94 */
unsigned char g_sys_pad_f0c5[3] = { 0, 0, 0x5f };   /* bytes before the next name STANDIN: filler bytes that exist only to reproduce the data image */
/* @fragment CODE1:m184d0:90 */
int g_sys_idle_hook = 0;
/* @fragment CODE2:m3e340:95 */
void (*g_sys_idle_hook)(void) = 0;
/* @fragment CODE1:m184d0:91 */
int g_res_load_hook = 0;
/* @fragment CODE2:m3e340:96 */
void (*g_res_load_hook)(int, int) = 0;
/* @fragment CODE1:m184d0:92 CODE2:m3e340:97 */
unsigned char g_pagestack_depth = 0;
/* @fragment CODE1:m184d0:93 */
unsigned char g_pad_00032b21[7] = { 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
