/* @modular CODE1 */
extern unsigned char g_pagestack[10];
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
#define g_vmode_mode (g_vmode.mode)
#define g_vmode_msgbox_rows (g_vmode.msgbox_rows)      /* height of the message box strip in rows (MSGBOX_ROWS) */
#define g_vmode_split_row (g_vmode.split_row)    /* split row (0xff: none) */
#define g_vmode_draw_page (g_vmode.draw_page)
#define g_vmode_show_page (g_vmode.show_page)
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "rescodes.h"
#define SCREEN_ROWS 0xc8                /* extent of the first coordinate (200) */
#define SCREEN_COLS 0x140               /* extent of the second coordinate (320) */
#define SCREEN_COLS_HALF 0xa0
#include <i86.h>
#include <stdlib.h>
int mouse_present(void);
#include "records.h"
extern void sys_fatal(char *), gfx_set_draw_page(int); extern unsigned char g_pagestack_depth, g_pagestack[];
extern void sys_poll_quit(void); extern int pf_key_pending(void), pf_key_get(void), mouse_present(void); extern short *mouse_read_status(void);
int sys_wait_ticks(int ticks, int flags);
#include <i86.h>
struct res_group { int fh, loaded_count, count; void *entries; };
extern int g_res_group_count; extern struct res_group *g_res_groups;
extern unsigned char g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
void *memset(void *, int, unsigned); extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void sys_fatal(char *), pf_file_close(int); extern unsigned char g_res_path_flags[], g_res_install_path[];
#pragma pack(1)
#pragma pack()
extern void *mem_alloc(int);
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
extern char *mem_alloc(int);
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
extern void *mem_alloc(int);
extern int pf_file_read(void *, unsigned, int), mouse_reset(void);
/* @fragment CODE1:m184d0:71 */

/* Selects the UI font (resource `font_index` of group 0, locked while in use; the previous one is unlocked), the game
   title shown in the quit prompt and the colour of message boxes. */
extern void res_unlock(int, int), res_load(int, int), res_lock(int, int); extern int g_ui_font_index, g_game_title; extern unsigned char g_msgbox_colour;
void ui_set_msgbox_style(int title, int font_index, unsigned char colour) { if (g_ui_font_index != -1) res_unlock(g_ui_font_index, 0); g_ui_font_index = font_index; res_load(g_ui_font_index, 0); res_lock(g_ui_font_index, 0); g_game_title = title; g_msgbox_colour = colour; }
/* @modular CODE2 */
#include "farproc.h"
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
extern void sys_fatal(char *msg);
extern void sys_fatal(char *msg);
extern int pf_key_pending(void), pf_key_get(void); extern short *mouse_read_status(void); 
int sys_wait_ticks(unsigned ticks, int flags);
extern int sys_wait_ticks(unsigned t, int flags);
extern void sys_fatal(char *msg);
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void pf_file_close(int);
 extern unsigned char g_res_path_flags[13], g_res_install_path[];
extern void sys_fatal(char *msg);
#include <string.h>
#define g_res_install_path ((char *)g_res_install_path)
#pragma pack(1)
struct RE { unsigned short type : 4, locked : 1, unk_bits5 : 3, unk_byte1 : 8; unsigned char state; unsigned short last_used; int data; };
#pragma pack()
struct RF { int fh, loaded_count, count; struct RE *entries; };
extern struct RF *g_res_groups; extern int g_res_group_count; extern unsigned char g_res_path_flags[]; 
 extern void *mem_alloc(int);  extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int);
void res_open_files(char *name, int group_count);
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
extern void sys_fatal(char *msg);
#include <string.h>
#pragma pack(1)
#pragma pack()
extern void pf_file_seek_entry(int, int); extern int pf_file_read(void *, unsigned, int);
extern char *mem_alloc(int);
#pragma pack()
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
#define g_res_groups ((char *)g_res_groups)
#undef g_res_groups
extern void sys_fatal(char *msg);
#include <string.h>
#define g_res_groups ((struct GRP *)g_res_groups)
#pragma pack(1)
struct REC { unsigned short type : 4, locked : 1; unsigned char state; unsigned short last_used; void *data; };
#pragma pack()
struct GRP { int fh, loaded_count, count; struct REC *entries; };
void res_load(int idx, int grp);
#undef g_res_groups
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
#define res_open_files ((void (*)(int, int))res_open_files)
#define pf_file_read ((void (*)(void *, int, int))pf_file_read)
extern unsigned g_dos_error_code; extern short g_gfx_unknown_182; extern unsigned char g_gfx_msgbox_rows, g_gfx_flag68, g_gfx_mode; extern int g_ui_font_index; extern short *g_mouse_state; extern int _argc; extern char **_argv;
extern char *g_cfg;
extern unsigned short rng_seed_from_ticks(unsigned short); extern void irq_install(void), pf_file_close(int), snd_sfx_init(char *, int, int, int, int), snd_music_init(char *, int, int, int, int), mouse_set_range_x(int, int), mouse_set_range_y(int, int);
extern void *mem_alloc(int); extern int pf_file_open_read(char *); extern short *mouse_reset(void);
#define SW(o) (*(short *)(config + (o)))
extern unsigned g_dos_error_code; extern short g_gfx_unknown_182; extern unsigned char g_gfx_msgbox_rows, g_gfx_flag68, g_gfx_mode; extern int g_ui_font_index; extern short *g_mouse_state; extern int _argc; extern char **_argv;
extern char *g_cfg;
extern unsigned short rng_seed_from_ticks(unsigned short); extern void irq_install(void), pf_file_close(int), snd_sfx_init(char *, int, int, int, int), snd_music_init(char *, int, int, int, int), mouse_set_range_x(int, int), mouse_set_range_y(int, int);
extern void *mem_alloc(int); extern int pf_file_open_read(char *); extern short *mouse_reset(void);
/* @fragment CODE2:m3e340:75 */

#undef res_open_files
#undef pf_file_read
#undef SW

#pragma pack(1)
#pragma pack()

extern int g_ui_font_index; extern char *g_game_title; extern struct RF *g_res_groups; extern unsigned char g_msgbox_colour;
/* Selects the UI font (resource font_index of group 0, locked while in use; the previous one is unlocked), the game title
   shown in the quit prompt and the colour of message boxes. */
void ui_set_msgbox_style(char *title, int font_index, char colour)
{
    if (g_ui_font_index != -1) { if (g_res_groups->entries[g_ui_font_index].state) g_res_groups->entries[g_ui_font_index].locked = 0; }
    g_ui_font_index = font_index;
    res_load(font_index, 0);
    if (g_res_groups->entries[g_ui_font_index].state) g_res_groups->entries[g_ui_font_index].locked = 1;
    g_game_title = title;
    g_msgbox_colour = colour;
}
/* @modular CODE1 */
extern void mouse_reset(void), snd_music_shutdown(void), snd_sfx_shutdown(void), ail_shutdown(int), res_close_files(void), irq_restore(void); extern char *g_cfg; extern int g_snd_music_ready, g_snd_sfx_ready;
extern int ui_msgbox(char *, int); extern void pf_dos_print(char *); extern int g_ui_font_index; extern unsigned char g_sys_flags;
/* @fragment CODE1:m184d0:76 */

/* Message box: saves the top strip of the screen (MSGBOX_ROWS rows), draws msg centred in a shaded band in the UI
   font, then waits according to mode: more than 1 = that many ticks; 1 = a Y / N answer (S counts as Y); 0 = space or
   T. Restores the strip, the draw page, the text position and the split row, and returns the key (0 for a timed
   box). Without graphics (video mode 0xff) prints msg in text mode and returns 0. */
extern int text_width(char *, int), pf_key_get(void);
extern void gfx_set_draw_page(int), gfx_get_block(void *, int, int, int, int), text_draw_string(char *, int), gfx_put_block(void *, int, int, int, int), mem_free(void *), pf_dos_print(char *);
extern void *mem_alloc(int);

int ui_msgbox(char *msg, int mode)
{
    unsigned char saved_split_row; int saved_col; int k; void *saved_pixels; int saved_row; int width; unsigned char saved_page; int key;
    if (g_vmode_mode != VMODE_TEXT) {
        saved_split_row = 0xff;
        width = SCREEN_COLS;
        saved_page = g_vmode_draw_page;
        saved_row = text_get_row();
        saved_col = text_get_col();
        if (g_vmode_mode != 5 && g_vmode_draw_page != g_vmode_show_page) gfx_set_draw_page(g_vmode_show_page);
        else if (g_vmode_mode == 5) {
            gfx_set_draw_page(0);
            width -= 8;
        }
        saved_pixels = mem_alloc(g_vmode_msgbox_rows * SCREEN_COLS);
        gfx_get_block(saved_pixels, 0, 0, g_vmode_msgbox_rows, SCREEN_COLS);
        for (k = 0; k < g_vmode_msgbox_rows; k++) pf_video_draw_line(k, 0, k, width - 1, g_msgbox_colour - k);
        if (g_ui_font_index != -1 && msg) {
            text_set_pos(0, SCREEN_COLS_HALF - text_width(msg, g_ui_font_index) / 2);
            text_draw_string(msg, g_ui_font_index);
        }
        if (g_vmode_mode == 5 && g_vmode_show_page) {
            saved_split_row = *(unsigned char *)&g_vmode_split_row;
            if (g_vmode_split_row > SCREEN_ROWS - g_vmode_msgbox_rows) pf_video_set_split_row(SCREEN_ROWS - g_vmode_msgbox_rows);
        }
        if (mode > 1) sys_wait_ticks(mode, 0);
        else if (mode == 1) {
            do key = pf_key_get(); while (key != 'N' && key != 'Y' && key != 'S');
            if (key == 'S') key = 'Y';
        } else {
            do key = pf_key_get(); while (key != ' ' && key != 'T');
        }
        gfx_put_block(saved_pixels, 0, 0, g_vmode_msgbox_rows, SCREEN_COLS);
        mem_free(saved_pixels);
        gfx_set_draw_page(saved_page);
        text_set_pos(saved_row, saved_col);
        if (g_vmode_mode == 5 && saved_split_row != 0xff && g_vmode_show_page) pf_video_set_split_row(saved_split_row);
        return key;
    }
    pf_dos_print(msg);
    return 0;
}
/* @modular CODE2 */
#pragma pack()
#include "snd.h"
extern short *mouse_reset(void); extern void snd_music_shutdown(void), snd_sfx_shutdown(void), irq_restore(void);
extern int g_snd_music_ready, g_snd_sfx_ready; extern struct RF *g_res_groups; extern char *g_cfg;
extern int ui_msgbox(char *msg, int mode);
#include <string.h>
extern void app_exit_hook(void); void exit(int);
extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;
extern void app_exit_hook(void); void exit(int);
extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;
extern int ui_msgbox(char *msg, int mode);
 extern void gfx_set_mode(int), pf_dos_print(char *), app_exit_hook(void); void exit(int);
extern int g_ui_font_index; extern unsigned char g_sys_flags;
/* @fragment CODE2:m3e340:80 */

extern int sys_wait_ticks(unsigned t, int flags);
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
extern void pf_dos_print(char *), gfx_get_block(void *, int, int, int, int), text_draw_string(char *, int), gfx_put_block(void *, int, int, int, int);
extern int text_get_row(void), text_get_col(void), text_width(char *, int), pf_key_get(void); extern void *mem_alloc(int);
extern unsigned char g_gfx_mode, g_gfx_draw_page, g_gfx_show_page, g_gfx_msgbox_rows, g_msgbox_colour; extern int g_ui_font_index; extern short g_gfx_split_row;
/* Message box: saves the top strip of the screen (g_gfx_msgbox_rows rows), draws msg centred in a shaded band in the UI
   font, then waits according to mode: more than 1 = that many ticks; 1 = a Y / N answer (S counts as Y); 0 = space or
   T.  Restores the strip, the draw page, the text position and the split row, and returns the key (0 for a timed box).  Without graphics
   (video mode 0xff) prints msg in text mode and returns 0.
   STANDIN: the declaration order of the locals was fitted to the original frame slots under -oa. */
int ui_msgbox(char *msg, int mode)
{
    int saved_col; unsigned char saved_page; int saved_row; int key, width, row, max_split_row; unsigned char saved_split_row; void *saved_pixels;
    if (g_gfx_mode != 0xff) {
    saved_split_row = 0xff;
    saved_page = g_gfx_draw_page;
    saved_row = text_get_row();
    saved_col = text_get_col();
    width = 0x140;
    if (g_gfx_mode != 5 && g_gfx_draw_page != g_gfx_show_page) gfx_set_draw_page(g_gfx_show_page);
    else if (g_gfx_mode == 5) {
        gfx_set_draw_page(0);
        width -= 8;
    }
    saved_pixels = mem_alloc(g_gfx_msgbox_rows * 0x140);
    width--;
    gfx_get_block(saved_pixels, 0, 0, g_gfx_msgbox_rows, 0x140);
    for (row = 0; row < g_gfx_msgbox_rows; row++) pf_video_draw_line(row, 0, row, width, g_msgbox_colour - row);
    if (g_ui_font_index != -1 && msg) {
        text_set_pos(0, 0xa0 - text_width(msg, g_ui_font_index) / 2);
        text_draw_string(msg, g_ui_font_index);
    }
    if (g_gfx_mode == 5 && g_gfx_show_page) {
        saved_split_row = g_gfx_split_row;
        max_split_row = 0xc8 - g_gfx_msgbox_rows;
        if (g_gfx_split_row > max_split_row) pf_video_set_split_row(max_split_row);
    }
    if (mode > 1) sys_wait_ticks(mode, 0);
    else if (mode == 1) {
        do key = pf_key_get(); while (key != 0x4e && key != 0x59 && key != 0x53);
        if (key == 0x53) key = 0x59;
    } else {
        do key = pf_key_get(); while (key != 0x20 && key != 0x54);
    }
    gfx_put_block(saved_pixels, 0, 0, g_gfx_msgbox_rows, 0x140);
    mem_free(saved_pixels);
    gfx_set_draw_page(saved_page);
    text_set_pos(saved_row, saved_col);
    if (g_gfx_mode == 5 && saved_split_row != 0xff && g_gfx_show_page) pf_video_set_split_row(saved_split_row);
    return key;
    }
    pf_dos_print(msg);
    return 0;
}
