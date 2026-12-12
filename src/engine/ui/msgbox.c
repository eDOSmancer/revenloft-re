/* @modular CODE1 */
#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
#include "engpad.h"                     /* FIX_B1131 (lane 6.O): the message box's keys on the game pad */
#endif
#include "c1ail.h"
#include "c1app.h"
#include "c1chgen.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "engevent.h"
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
#include <stdlib.h>
#include "records.h"
extern void sys_fatal(char *); extern unsigned char g_pagestack_depth;
extern void sys_poll_quit(void); extern int pf_key_pending(void); extern short *pf_mouse_read_status(void);
extern int g_res_group_count;
extern unsigned char g_sys_flags; extern P32_FN(g_res_load_hook, void, (int, int), void_int_int); extern P32_FN(g_sys_idle_hook, void, (void), void);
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
/* @fragment CODE1:m184d0:71 */

/* Selects the UI font (resource `font_index` of group 0, locked while in use; the previous one is unlocked), the game
   title shown in the quit prompt and the colour of message boxes. */
extern void res_unlock(int, int), res_load(int, int), res_lock(int, int); extern int g_ui_font_index; extern P32T(char) g_game_title; extern unsigned char g_msgbox_colour;
void ui_set_msgbox_style(char *title, int font_index, unsigned char colour) { if (g_ui_font_index != -1) res_unlock(g_ui_font_index, 0); g_ui_font_index = font_index; res_load(g_ui_font_index, 0); res_lock(g_ui_font_index, 0); P32_SET(g_game_title, title); g_msgbox_colour = colour; }
/* @modular CODE2 */
#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
#include "engpad.h"                     /* FIX_B1131 (lane 6.O): the message box's keys on the game pad */
#endif
#include "c2state.h"
#include "c2ail.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "engevent.h"
#include "c2res.h"
#include "c2snd.h"
#include "c2text.h"
#include "keys.h"
#include "rescodes.h"
extern int pf_key_pending(void); 
extern void pf_file_close(int);
#include <string.h>
#include "records.h"
extern P32S(res_group) g_res_groups; extern int g_res_group_count; 
void res_open_files(char *name, int group_count);
extern void pf_file_seek_entry(int, int);
void res_load(int idx, int grp);
#include <stdlib.h>
extern unsigned g_dos_error_code; extern int g_ui_font_index; extern P32T(short) g_mouse_state; extern int _argc; extern char **_argv;
extern void pf_irq_install(void), pf_file_close(int), snd_sfx_init(char *, int, int, int, int), snd_music_init(char *, int, int, int, int), pf_mouse_set_range_x(int, int), pf_mouse_set_range_y(int, int);
extern unsigned g_dos_error_code; extern int g_ui_font_index; extern P32T(short) g_mouse_state; extern int _argc; extern char **_argv;
extern void pf_irq_install(void), pf_file_close(int), snd_sfx_init(char *, int, int, int, int), snd_music_init(char *, int, int, int, int), pf_mouse_set_range_x(int, int), pf_mouse_set_range_y(int, int);
/* @fragment CODE2:m3e340:75 */

extern int g_ui_font_index; extern P32T(char) g_game_title; extern P32S(res_group) g_res_groups; extern unsigned char g_msgbox_colour;
/* Selects the UI font (resource font_index of group 0, locked while in use; the previous one is unlocked), the game title
   shown in the quit prompt and the colour of message boxes. */
void ui_set_msgbox_style(char *title, int font_index, char colour)
{
    if (g_ui_font_index != -1) { if (P32_GET(P32_GET(g_res_groups)->entries)[g_ui_font_index].state) P32_GET(P32_GET(g_res_groups)->entries)[g_ui_font_index].locked = 0; }
    g_ui_font_index = font_index;
    res_load(font_index, 0);
    if (P32_GET(P32_GET(g_res_groups)->entries)[g_ui_font_index].state) P32_GET(P32_GET(g_res_groups)->entries)[g_ui_font_index].locked = 1;
    P32_SET(g_game_title, title);
    g_msgbox_colour = colour;
}
/* @modular CODE1 */
extern void snd_music_shutdown(void), snd_sfx_shutdown(void), pf_audio_shutdown(int), res_close_files(void), pf_irq_uninstall(void); extern int g_snd_music_ready, g_snd_sfx_ready;
 extern void pf_dos_print(char *); extern int g_ui_font_index; extern unsigned char g_sys_flags;
/* @fragment CODE1:m184d0:76 */

/* Message box: saves the top strip of the screen (MSGBOX_ROWS rows), draws msg centred in a shaded band in the UI
   font, then waits according to mode: more than 1 = that many ticks; 1 = a Y / N answer (S counts as Y); 0 = space or
   T. Restores the strip, the draw page, the text position and the split row, and returns the key (0 for a timed
   box). Without graphics (video mode 0xff) prints msg in text mode and returns 0. */
extern void pf_dos_print(char *);

int ui_msgbox(char *msg, int mode)
{
    struct eng_event ev;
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
        saved_pixels = pf_mem_alloc(g_vmode_msgbox_rows * SCREEN_COLS);
        gfx_get_block(saved_pixels, 0, 0, g_vmode_msgbox_rows, SCREEN_COLS);
        for (k = 0; k < g_vmode_msgbox_rows; k++) pf_video_draw_line(k, 0, k, width - 1, g_msgbox_colour - k);
        if (g_ui_font_index != -1 && msg) {
            text_set_pos(0, SCREEN_COLS_HALF - text_width(msg, g_ui_font_index) / 2);
            text_draw_string(msg, g_ui_font_index);
        }
        if (g_vmode_mode == 5 && g_vmode_show_page) {
            saved_split_row = (unsigned char)g_vmode_split_row;
            if (g_vmode_split_row > SCREEN_ROWS - g_vmode_msgbox_rows) pf_video_set_split_row(SCREEN_ROWS - g_vmode_msgbox_rows);
        }
#if FIX_B1131 && !defined(__WATCOMC__)
        if (mode <= 1) epad_msgbox_push(mode);  /* FIX_B1131 (lane 6.O): A / B answer (Y / N; a note: space) */
#endif
        if (mode > 1) clock_wait_ticks(mode, 0);
        else if (mode == 1) {
            do { eng_next_event(&ev, ENG_EVENT_WAIT); key = ev.code; } while (key != 'N' && key != 'Y' && key != 'S');
            if (key == 'S') key = 'Y';
        } else {
            do { eng_next_event(&ev, ENG_EVENT_WAIT); key = ev.code; } while (key != ' ' && key != 'T');
        }
#if FIX_B1131 && !defined(__WATCOMC__)
        if (mode <= 1) epad_pop();
#endif
        gfx_put_block(saved_pixels, 0, 0, g_vmode_msgbox_rows, SCREEN_COLS);
        pf_mem_free(saved_pixels);
        gfx_set_draw_page(saved_page);
        text_set_pos(saved_row, saved_col);
        if (g_vmode_mode == 5 && saved_split_row != 0xff && g_vmode_show_page) pf_video_set_split_row(saved_split_row);
        return key;
    }
    pf_dos_print(msg);
    return 0;
}
/* @modular CODE2 */
#include "snd.h"
extern void snd_music_shutdown(void), snd_sfx_shutdown(void), pf_irq_uninstall(void);
extern int g_snd_music_ready, g_snd_sfx_ready; extern P32S(res_group) g_res_groups;
#include <string.h>
extern void app_exit_hook(void);
extern P32_FN(g_sys_idle_hook, void, (void), void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern P32T(char) g_game_title;
extern void app_exit_hook(void);
extern P32_FN(g_sys_idle_hook, void, (void), void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern P32T(char) g_game_title;
 extern void gfx_set_mode(int), app_exit_hook(void);
extern int g_ui_font_index; extern unsigned char g_sys_flags;
/* @fragment CODE2:m3e340:80 */

extern int text_get_row(void), text_get_col(void);
extern unsigned char g_msgbox_colour; extern int g_ui_font_index;
/* Message box: saves the top strip of the screen (g_gfx_msgbox_rows rows), draws msg centred in a shaded band in the UI
   font, then waits according to mode: more than 1 = that many ticks; 1 = a Y / N answer (S counts as Y); 0 = space or
   T.  Restores the strip, the draw page, the text position and the split row, and returns the key (0 for a timed box).  Without graphics
   (video mode 0xff) prints msg in text mode and returns 0. */
int ui_msgbox(char *msg, int mode)
{
    struct eng_event ev;
    int key, width, row, max_split_row, saved_row, saved_col; unsigned char saved_page, saved_split_row; void *saved_pixels;
    if (vid->mode != 0xff) {
    saved_split_row = 0xff;
    saved_page = vid->draw_page;
    saved_row = text_get_row();
    saved_col = text_get_col();
    width = 0x140;
    if (vid->mode != 5 && vid->draw_page != vid->show_page) gfx_set_draw_page(vid->show_page);
    else if (vid->mode == 5) {
        gfx_set_draw_page(0);
        width -= 8;
    }
    saved_pixels = pf_mem_alloc(vid->msgbox_rows * 0x140);
    width--;
    gfx_get_block(saved_pixels, 0, 0, vid->msgbox_rows, 0x140);
    for (row = 0; row < vid->msgbox_rows; row++) pf_video_draw_line(row, 0, row, width, g_msgbox_colour - row);
    if (g_ui_font_index != -1 && msg) {
        text_set_pos(0, 0xa0 - text_width(msg, g_ui_font_index) / 2);
        text_draw_string(msg, g_ui_font_index);
    }
    if (vid->mode == 5 && vid->show_page) {
        saved_split_row = vid->split_row;
        max_split_row = 0xc8 - vid->msgbox_rows;
        if (vid->split_row > max_split_row) pf_video_set_split_row(max_split_row);
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    if (mode <= 1) epad_msgbox_push(mode);  /* FIX_B1131 (lane 6.O): A / B answer (Y / N; a note: space) */
#endif
    if (mode > 1) clock_wait_ticks(mode, 0);
    else if (mode == 1) {
        do { eng_next_event(&ev, ENG_EVENT_WAIT); key = ev.code; } while (key != 0x4e && key != 0x59 && key != 0x53);
        if (key == 0x53) key = 0x59;
    } else {
        do { eng_next_event(&ev, ENG_EVENT_WAIT); key = ev.code; } while (key != 0x20 && key != 0x54);
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    if (mode <= 1) epad_pop();
#endif
    gfx_put_block(saved_pixels, 0, 0, vid->msgbox_rows, 0x140);
    pf_mem_free(saved_pixels);
    gfx_set_draw_page(saved_page);
    text_set_pos(saved_row, saved_col);
    if (vid->mode == 5 && saved_split_row != 0xff && vid->show_page) pf_video_set_split_row(saved_split_row);
    return key;
    }
    pf_dos_print(msg);
    return 0;
}
