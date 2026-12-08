/* @fragment CODE2:m3e340:1 */
/* Uninitialised data of this module. */
struct res_header g_res_header;
/* @fragment CODE1:m184d0:1 */
/* Uninitialised data of this module. */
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
#include <stdlib.h>
#include "records.h"
extern void sys_fatal(char *); extern unsigned char g_pagestack_depth;
extern unsigned pf_ticks(void); extern int g_frame_mark_tick;
extern int g_res_group_count;
extern unsigned char g_sys_flags; extern P32_FN(g_res_load_hook, void, (int, int), void_int_int); extern P32_FN(g_sys_idle_hook, void, (void), void);
void sys_idle(void);
extern int pf_file_open_read(const char *); extern void sys_fatal(char *), pf_file_close(int);
#pragma pack(1)
#pragma pack()
#pragma pack()
extern void res_unlock(int, int), res_release(int, int); extern int g_res_group_count;
void res_release_all(void);
#pragma pack(1)
#pragma pack()
#pragma pack()
extern void res_release_all(void), pf_file_close(int); extern int g_res_group_count;
void res_close_files(void);
#include <string.h>
#pragma pack(1)
#pragma pack()
extern void pf_file_seek_entry(int, int), sys_fatal(char *);
void res_read_entry(struct res_header *res, int index, int fd, int group);
#pragma pack()
#include <string.h>
#pragma pack(1)
#pragma pack()
extern void res_read_entry(struct res_header *, int, int, int);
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
extern void res_unlock(int, int), res_load(int, int), res_lock(int, int); extern int g_ui_font_index; extern P32T(char) g_game_title; extern unsigned char g_msgbox_colour;
extern void snd_music_shutdown(void), snd_sfx_shutdown(void), pf_audio_shutdown(int), res_close_files(void), pf_irq_uninstall(void); extern int g_snd_music_ready, g_snd_sfx_ready;
void sys_shutdown(int quit);
 extern void pf_dos_print(char *); extern int g_ui_font_index; extern unsigned char g_sys_flags;
extern void pf_dos_print(char *);
#include <string.h>
extern void sys_idle(void), chargen_finish_and_exit(int), sys_shutdown(int);
/* @fragment CODE1:m184d0:81 */

/* Module data. g_mouse_state: the mouse state record (see pf_mouse_present); g_cfg: the configuration block (sound
   setup, see sys_init); g_res_path_flags / g_res_install_path: contents of INFO.DAT; g_sys_flags: quit request bits;
   g_game_title: char * of the title shown in the quit prompt; g_msgbox_colour: base colour of the message box
   gradient; the two hook objects hold function addresses. */
P32T(short) g_mouse_state = P32_INIT(0);
/* @fragment CODE2:m3e340:5 */
/* BSS end */
/* @modular CODE2 */
#include "c2state.h"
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
extern unsigned g_frame_mark_tick;
#include <string.h>
#include "records.h"
extern P32S(res_group) g_res_groups; extern int g_res_group_count; 
 extern P32_FN(g_res_load_hook, void, (int, int), void_int_int); extern struct res_header g_res_header;
#include <stdlib.h>
extern unsigned g_dos_error_code; extern int g_ui_font_index; extern P32T(short) g_mouse_state; extern int _argc; extern char **_argv;
extern unsigned g_dos_error_code; extern int g_ui_font_index; extern P32T(short) g_mouse_state; extern int _argc; extern char **_argv;
extern int g_ui_font_index; extern P32T(char) g_game_title; extern P32S(res_group) g_res_groups; extern unsigned char g_msgbox_colour;
#include "snd.h"
extern int g_snd_music_ready, g_snd_sfx_ready; extern P32S(res_group) g_res_groups;
#include <string.h>
extern P32_FN(g_sys_idle_hook, void, (void), void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern P32T(char) g_game_title;
extern P32_FN(g_sys_idle_hook, void, (void), void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern P32T(char) g_game_title;
extern int g_ui_font_index; extern unsigned char g_sys_flags;
extern unsigned char g_msgbox_colour; extern int g_ui_font_index;
extern P32_FN(g_sys_idle_hook, void, (void), void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern P32T(char) g_game_title;
extern P32_FN(g_sys_idle_hook, void, (void), void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern P32T(char) g_game_title;
/* @fragment CODE2:m3e340:86 */

P32T(short) g_mouse_state = P32_INIT(0);
/* @fragment CODE1:m184d0:82 */
P32S(game_config) g_cfg = P32_INIT(0);
/* @fragment CODE2:m3e340:87 */
P32S(game_config) g_cfg = P32_INIT(0);
/* @fragment CODE1:m184d0:83 CODE2:m3e340:88 */
unsigned char g_res_path_flags[13] = { 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 1 };
unsigned char g_res_install_path[80] = { 0 };
unsigned char g_sys_flags = 0;
unsigned char g_sys_quit_prompt_busy = 0;
/* @fragment CODE1:m184d0:84 */
/* @fragment CODE2:m3e340:89 */
/* @fragment CODE1:m184d0:85 CODE2:m3e340:90 */
int g_res_group_count = 0;
/* @fragment CODE1:m184d0:86 */
P32S(res_group) g_res_groups = P32_INIT(0);
/* @fragment CODE2:m3e340:91 */
P32S(res_group) g_res_groups = P32_INIT(0);
/* @fragment CODE1:m184d0:87 */
P32T(char) g_game_title = P32_INIT(0);
/* @fragment CODE2:m3e340:92 */
P32T(char) g_game_title = P32_INIT(0);
/* @fragment CODE1:m184d0:88 CODE2:m3e340:93 */
int g_ui_font_index = -1;
unsigned char g_msgbox_colour = 0;
/* @fragment CODE1:m184d0:89 */
/* @fragment CODE2:m3e340:94 */
/* @fragment CODE1:m184d0:90 */
P32_FN(g_sys_idle_hook, void, (void), void) = P32_INIT(0);
/* @fragment CODE2:m3e340:95 */
P32_FN(g_sys_idle_hook, void, (void), void) = P32_INIT(0);
/* @fragment CODE1:m184d0:91 */
P32_FN(g_res_load_hook, void, (int, int), void_int_int) = P32_INIT(0);
/* @fragment CODE2:m3e340:96 */
P32_FN(g_res_load_hook, void, (int, int), void_int_int) = P32_INIT(0);
/* @fragment CODE1:m184d0:92 CODE2:m3e340:97 */
unsigned char g_pagestack_depth = 0;
/* @fragment CODE1:m184d0:93 */
