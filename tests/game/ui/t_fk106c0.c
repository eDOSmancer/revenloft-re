/* Fakes of every function of other modules that m106c0 imports (test side of the unit tests of that module; docs/REFACTOR.md 5.5).
   Generated from the signatures of names/CODE2.csv (a script of the test author, not part of the tree); one fake per callee:
   it appends " name(arg,arg..)" to the call log (fk_L; pointer arguments print as 0 / 1: null or not), then returns the
   value of the variable fk_ret_<name> (zero by default) or, when the driver has set the hook fk_fn_<name>, what the hook
   returns (the hook gets the arguments as ints, zero-filled to six; it may write the buffers the callee would write).
   The log text is kept up to FK_CAP bytes; its CRC and the number of calls cover everything. */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "t.h"
#define FK_CAP 6000
char fk_lg[FK_CAP + 16]; int fk_len; unsigned long fk_crc; int fk_calls; int fk_over;
void fk_reset(void) { fk_len = 0; fk_lg[0] = 0; fk_crc = 0; fk_calls = 0; fk_over = 0; }
void fk_L(const char *fmt, ...)
{
    char b[300]; int n; va_list a;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a);
    fk_crc = t_crc(fk_crc, b, (unsigned)n); fk_calls++;
    if (fk_len + n < FK_CAP) { memcpy(fk_lg + fk_len, b, (unsigned)n + 1); fk_len += n; } else fk_over = 1;
}

int (*fk_fn_clock_state_push)(int, int, int, int, int, int);
void clock_state_push(int v)
{
    fk_L(" clock_state_push(%d)", (int)v);
    if (fk_fn_clock_state_push) fk_fn_clock_state_push((int)v, 0, 0, 0, 0, 0);
}

int (*fk_fn_clock_state_pop)(int, int, int, int, int, int);
void clock_state_pop(void)
{
    fk_L(" clock_state_pop()");
    if (fk_fn_clock_state_pop) fk_fn_clock_state_pop(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int);
int fk_ret_mouse_poll_buttons;
int mouse_poll_buttons(void)
{
    fk_L(" mouse_poll_buttons()");
    return (int)(long)(fk_fn_mouse_poll_buttons ? fk_fn_mouse_poll_buttons(0, 0, 0, 0, 0, 0) : fk_ret_mouse_poll_buttons);
}

int (*fk_fn_cursor_show)(int, int, int, int, int, int);
void cursor_show(void)
{
    fk_L(" cursor_show()");
    if (fk_fn_cursor_show) fk_fn_cursor_show(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_gfx_page_show)(int, int, int, int, int, int);
void gfx_page_show(int p)
{
    fk_L(" gfx_page_show(%d)", (int)p);
    if (fk_fn_gfx_page_show) fk_fn_gfx_page_show((int)p, 0, 0, 0, 0, 0);
}

int (*fk_fn_gfx_page_show_with_item)(int, int, int, int, int, int);
void gfx_page_show_with_item(int pg, short spr, unsigned char c)
{
    fk_L(" gfx_page_show_with_item(%d,%d,%d)", (int)pg, (int)spr, (int)c);
    if (fk_fn_gfx_page_show_with_item) fk_fn_gfx_page_show_with_item((int)pg, (int)spr, (int)c, 0, 0, 0);
}

int (*fk_fn_gfx_page_copy_region)(int, int, int, int, int, int);
void gfx_page_copy_region(int pg, int x, int y, int w, int h)
{
    fk_L(" gfx_page_copy_region(%d,%d,%d,%d,%d)", (int)pg, (int)x, (int)y, (int)w, (int)h);
    if (fk_fn_gfx_page_copy_region) fk_fn_gfx_page_copy_region((int)pg, (int)x, (int)y, (int)w, (int)h, 0);
}

int (*fk_fn_gfx_page_show_back)(int, int, int, int, int, int);
void gfx_page_show_back(void)
{
    fk_L(" gfx_page_show_back()");
    if (fk_fn_gfx_page_show_back) fk_fn_gfx_page_show_back(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_cursor_hide)(int, int, int, int, int, int);
void cursor_hide(void)
{
    fk_L(" cursor_hide()");
    if (fk_fn_cursor_hide) fk_fn_cursor_hide(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_mouse_poll_move_input)(int, int, int, int, int, int);
void mouse_poll_move_input(void)
{
    fk_L(" mouse_poll_move_input()");
    if (fk_fn_mouse_poll_move_input) fk_fn_mouse_poll_move_input(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_res_string_get)(int, int, int, int, int, int);
void res_string_get(unsigned char * buf, int n)
{
    fk_L(" res_string_get(%d,%d)", (buf != 0), (int)n);
    if (fk_fn_res_string_get) fk_fn_res_string_get((int)buf, (int)n, 0, 0, 0, 0);
}

int (*fk_fn_level_find_cell_object)(int, int, int, int, int, int);
int fk_ret_level_find_cell_object;
unsigned char* level_find_cell_object(int x, int y)
{
    fk_L(" level_find_cell_object(%d,%d)", (int)x, (int)y);
    return (unsigned char*)(long)(fk_fn_level_find_cell_object ? fk_fn_level_find_cell_object((int)x, (int)y, 0, 0, 0, 0) : fk_ret_level_find_cell_object);
}

int (*fk_fn_level_door_open_state)(int, int, int, int, int, int);
int fk_ret_level_door_open_state;
unsigned short level_door_open_state(int pos)
{
    fk_L(" level_door_open_state(%d)", (int)pos);
    return (unsigned short)(long)(fk_fn_level_door_open_state ? fk_fn_level_door_open_state((int)pos, 0, 0, 0, 0, 0) : fk_ret_level_door_open_state);
}

int (*fk_fn_view_redraw_screen)(int, int, int, int, int, int);
void view_redraw_screen(void)
{
    fk_L(" view_redraw_screen()");
    if (fk_fn_view_redraw_screen) fk_fn_view_redraw_screen(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_ui_click_flush)(int, int, int, int, int, int);
void ui_click_flush(void)
{
    fk_L(" ui_click_flush()");
    if (fk_fn_ui_click_flush) fk_fn_ui_click_flush(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_ui_click_dispatch)(int, int, int, int, int, int);
void ui_click_dispatch(void)
{
    fk_L(" ui_click_dispatch()");
    if (fk_fn_ui_click_dispatch) fk_fn_ui_click_dispatch(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_rng_seed_from_ticks)(int, int, int, int, int, int);
int fk_ret_rng_seed_from_ticks;
unsigned short rng_seed_from_ticks(unsigned short p)
{
    fk_L(" rng_seed_from_ticks(%d)", (int)p);
    return (unsigned short)(long)(fk_fn_rng_seed_from_ticks ? fk_fn_rng_seed_from_ticks((int)p, 0, 0, 0, 0, 0) : fk_ret_rng_seed_from_ticks);
}

int (*fk_fn_gfx_set_draw_page)(int, int, int, int, int, int);
void gfx_set_draw_page(unsigned char c)
{
    fk_L(" gfx_set_draw_page(%d)", (int)c);
    if (fk_fn_gfx_set_draw_page) fk_fn_gfx_set_draw_page((int)c, 0, 0, 0, 0, 0);
}

int (*fk_fn_gfx_set_clip)(int, int, int, int, int, int);
void gfx_set_clip(int x0, int y0, int x1, int y1)
{
    fk_L(" gfx_set_clip(%d,%d,%d,%d)", (int)x0, (int)y0, (int)x1, (int)y1);
    if (fk_fn_gfx_set_clip) fk_fn_gfx_set_clip((int)x0, (int)y0, (int)x1, (int)y1, 0, 0);
}

int (*fk_fn_gfx_draw_res)(int, int, int, int, int, int);
void gfx_draw_res(int pg, int x, int y, int id, int sub)
{
    fk_L(" gfx_draw_res(%d,%d,%d,%d,%d)", (int)pg, (int)x, (int)y, (int)id, (int)sub);
    if (fk_fn_gfx_draw_res) fk_fn_gfx_draw_res((int)pg, (int)x, (int)y, (int)id, (int)sub, 0);
}

int (*fk_fn_gfx_draw_res_clip)(int, int, int, int, int, int);
int fk_ret_gfx_draw_res_clip;
int gfx_draw_res_clip(int a, int b, int c, int d, int e)
{
    fk_L(" gfx_draw_res_clip(%d,%d,%d,%d,%d)", (int)a, (int)b, (int)c, (int)d, (int)e);
    return (int)(long)(fk_fn_gfx_draw_res_clip ? fk_fn_gfx_draw_res_clip((int)a, (int)b, (int)c, (int)d, (int)e, 0) : fk_ret_gfx_draw_res_clip);
}

int (*fk_fn_gfx_draw_image_clipped)(int, int, int, int, int, int);
void gfx_draw_image_clipped(int a, int b, int c, int d)
{
    fk_L(" gfx_draw_image_clipped(%d,%d,%d,%d)", (int)a, (int)b, (int)c, (int)d);
    if (fk_fn_gfx_draw_image_clipped) fk_fn_gfx_draw_image_clipped((int)a, (int)b, (int)c, (int)d, 0, 0);
}

int (*fk_fn_gfx_draw_res_remap)(int, int, int, int, int, int);
void gfx_draw_res_remap(int pg, int x, int y, int id, int sub, int c)
{
    fk_L(" gfx_draw_res_remap(%d,%d,%d,%d,%d,%d)", (int)pg, (int)x, (int)y, (int)id, (int)sub, (c != 0));   /* the last argument is a table pointer: logged as null / non-null */
    if (fk_fn_gfx_draw_res_remap) fk_fn_gfx_draw_res_remap((int)pg, (int)x, (int)y, (int)id, (int)sub, (int)c);
}

int (*fk_fn_pf_video_draw_line)(int, int, int, int, int, int);
void pf_video_draw_line(int a, int b, int c, int d, int e)
{
    fk_L(" pf_video_draw_line(%d,%d,%d,%d,%d)", (int)a, (int)b, (int)c, (int)d, (int)e);
    if (fk_fn_pf_video_draw_line) fk_fn_pf_video_draw_line((int)a, (int)b, (int)c, (int)d, (int)e, 0);
}

int (*fk_fn_pf_video_copy_page)(int, int, int, int, int, int);
void pf_video_copy_page(int p)
{
    fk_L(" pf_video_copy_page(%d)", (int)p);
    if (fk_fn_pf_video_copy_page) fk_fn_pf_video_copy_page((int)p, 0, 0, 0, 0, 0);
}

int (*fk_fn_pf_video_blit)(int, int, int, int, int, int);
void pf_video_blit(int a, int b, int c, void * p)
{
    fk_L(" pf_video_blit(%d,%d,%d,%d)", (int)a, (int)b, (int)c, (p != 0));
    if (fk_fn_pf_video_blit) fk_fn_pf_video_blit((int)a, (int)b, (int)c, (int)p, 0, 0);
}

int (*fk_fn_mon_type_is_hostile)(int, int, int, int, int, int);
int fk_ret_mon_type_is_hostile;
int mon_type_is_hostile(int t)
{
    fk_L(" mon_type_is_hostile(%d)", (int)t);
    return (int)(long)(fk_fn_mon_type_is_hostile ? fk_fn_mon_type_is_hostile((int)t, 0, 0, 0, 0, 0) : fk_ret_mon_type_is_hostile);
}

int (*fk_fn_mon_type_is_talk_target)(int, int, int, int, int, int);
int fk_ret_mon_type_is_talk_target;
int mon_type_is_talk_target(int t)
{
    fk_L(" mon_type_is_talk_target(%d)", (int)t);
    return (int)(long)(fk_fn_mon_type_is_talk_target ? fk_fn_mon_type_is_talk_target((int)t, 0, 0, 0, 0, 0) : fk_ret_mon_type_is_talk_target);
}

int (*fk_fn_mon_type_is_bystander)(int, int, int, int, int, int);
int fk_ret_mon_type_is_bystander;
int mon_type_is_bystander(int t)
{
    fk_L(" mon_type_is_bystander(%d)", (int)t);
    return (int)(long)(fk_fn_mon_type_is_bystander ? fk_fn_mon_type_is_bystander((int)t, 0, 0, 0, 0, 0) : fk_ret_mon_type_is_bystander);
}

int (*fk_fn_move_step_vector)(int, int, int, int, int, int);
void move_step_vector(int * py, int * px, int dist, int ang)
{
    fk_L(" move_step_vector(%d,%d,%d,%d)", (py != 0), (px != 0), (int)dist, (int)ang);
    if (fk_fn_move_step_vector) fk_fn_move_step_vector((int)py, (int)px, (int)dist, (int)ang, 0, 0);
}

int (*fk_fn_pagestack_push)(int, int, int, int, int, int);
void pagestack_push(unsigned char page)
{
    fk_L(" pagestack_push(%d)", (int)page);
    if (fk_fn_pagestack_push) fk_fn_pagestack_push((int)page, 0, 0, 0, 0, 0);
}

int (*fk_fn_pagestack_pop)(int, int, int, int, int, int);
void pagestack_pop(void)
{
    fk_L(" pagestack_pop()");
    if (fk_fn_pagestack_pop) fk_fn_pagestack_pop(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_sys_beep)(int, int, int, int, int, int);
void sys_beep(void)
{
    fk_L(" sys_beep()");
    if (fk_fn_sys_beep) fk_fn_sys_beep(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_res_get)(int, int, int, int, int, int);
int fk_ret_res_get;
int* res_get(int a, int b)
{
    fk_L(" res_get(%d,%d)", (int)a, (int)b);
    return (int*)(long)(fk_fn_res_get ? fk_fn_res_get((int)a, (int)b, 0, 0, 0, 0) : fk_ret_res_get);
}

int (*fk_fn_res_sprite_free)(int, int, int, int, int, int);
void res_sprite_free(void * p)
{
    fk_L(" res_sprite_free(%d)", (p != 0));
    if (fk_fn_res_sprite_free) fk_fn_res_sprite_free((int)p, 0, 0, 0, 0, 0);
}

int (*fk_fn_gfx_grab_sprite)(int, int, int, int, int, int);
int fk_ret_gfx_grab_sprite;
void * gfx_grab_sprite(int x, int y, int w, int h, int key)
{
    fk_L(" gfx_grab_sprite(%d,%d,%d,%d,%d)", (int)x, (int)y, (int)w, (int)h, (int)key);
    return (void *)(long)(fk_fn_gfx_grab_sprite ? fk_fn_gfx_grab_sprite((int)x, (int)y, (int)w, (int)h, (int)key, 0) : fk_ret_gfx_grab_sprite);
}

int (*fk_fn_text_width_n)(int, int, int, int, int, int);
int fk_ret_text_width_n;
int text_width_n(signed char * s, int font, int n)
{
    fk_L(" text_width_n(%d,%d,%d)", (s != 0), (int)font, (int)n);
    return (int)(long)(fk_fn_text_width_n ? fk_fn_text_width_n((int)s, (int)font, (int)n, 0, 0, 0) : fk_ret_text_width_n);
}

int (*fk_fn_text_char_width)(int, int, int, int, int, int);
int fk_ret_text_char_width;
int text_char_width(int c, int font)
{
    fk_L(" text_char_width(%d,%d)", (int)c, (int)font);
    return (int)(long)(fk_fn_text_char_width ? fk_fn_text_char_width((int)c, (int)font, 0, 0, 0, 0) : fk_ret_text_char_width);
}

int (*fk_fn_text_draw_char)(int, int, int, int, int, int);
void text_draw_char(int c, int font)
{
    fk_L(" text_draw_char(%d,%d)", (int)c, (int)font);
    if (fk_fn_text_draw_char) fk_fn_text_draw_char((int)c, (int)font, 0, 0, 0, 0);
}

int (*fk_fn_text_set_pos)(int, int, int, int, int, int);
void text_set_pos(int a, int b)
{
    fk_L(" text_set_pos(%d,%d)", (int)a, (int)b);
    if (fk_fn_text_set_pos) fk_fn_text_set_pos((int)a, (int)b, 0, 0, 0, 0);
}

int (*fk_fn_text_draw_centred)(int, int, int, int, int, int);
void text_draw_centred(int a, int b, int c, signed char * s, int font)
{
    fk_L(" text_draw_centred(%d,%d,%d,%d,%d)", (int)a, (int)b, (int)c, (s != 0), (int)font);
    if (fk_fn_text_draw_centred) fk_fn_text_draw_centred((int)a, (int)b, (int)c, (int)s, (int)font, 0);
}

int (*fk_fn_text_get_row)(int, int, int, int, int, int);
int fk_ret_text_get_row;
int text_get_row(void)
{
    fk_L(" text_get_row()");
    return (int)(long)(fk_fn_text_get_row ? fk_fn_text_get_row(0, 0, 0, 0, 0, 0) : fk_ret_text_get_row);
}

int (*fk_fn_text_get_col)(int, int, int, int, int, int);
int fk_ret_text_get_col;
int text_get_col(void)
{
    fk_L(" text_get_col()");
    return (int)(long)(fk_fn_text_get_col ? fk_fn_text_get_col(0, 0, 0, 0, 0, 0) : fk_ret_text_get_col);
}

int (*fk_fn_text_draw_at)(int, int, int, int, int, int);
void text_draw_at(int a, int b, signed char * s, int font)
{
    fk_L(" text_draw_at(%d,%d,%d,%d)", (int)a, (int)b, (s != 0), (int)font);
    if (fk_fn_text_draw_at) fk_fn_text_draw_at((int)a, (int)b, (int)s, (int)font, 0, 0);
}

int (*fk_fn_pf_ticks)(int, int, int, int, int, int);
int fk_ret_pf_ticks;
int pf_ticks(void)
{
    fk_L(" pf_ticks()");
    return (int)(long)(fk_fn_pf_ticks ? fk_fn_pf_ticks(0, 0, 0, 0, 0, 0) : fk_ret_pf_ticks);
}

int (*fk_fn_pf_key_get)(int, int, int, int, int, int);
int fk_ret_pf_key_get;
int pf_key_wait(void)
{
    fk_L(" pf_key_get()");
    return (int)(long)(fk_fn_pf_key_get ? fk_fn_pf_key_get(0, 0, 0, 0, 0, 0) : fk_ret_pf_key_get);
}

int (*fk_fn_mem_alloc)(int, int, int, int, int, int);
int fk_ret_mem_alloc;
void* pf_mem_alloc(int n)
{
    fk_L(" mem_alloc(%d)", (int)n);
    return (void*)(long)(fk_fn_mem_alloc ? fk_fn_mem_alloc((int)n, 0, 0, 0, 0, 0) : fk_ret_mem_alloc);
}

int (*fk_fn_mem_free)(int, int, int, int, int, int);
void pf_mem_free(void * p)
{
    fk_L(" mem_free(%d)", (p != 0));
    if (fk_fn_mem_free) fk_fn_mem_free((int)p, 0, 0, 0, 0, 0);
}

int (*fk_fn_pf_file_open_read)(int, int, int, int, int, int);
int fk_ret_pf_file_open_read;
int pf_file_open_read(const char * name)
{
    fk_L(" pf_file_open_read(%d)", (name != 0));
    return (int)(long)(fk_fn_pf_file_open_read ? fk_fn_pf_file_open_read((int)name, 0, 0, 0, 0, 0) : fk_ret_pf_file_open_read);
}

int (*fk_fn_pf_file_open_rw)(int, int, int, int, int, int);
int fk_ret_pf_file_open_rw;
int pf_file_open_rw(const char * name)
{
    fk_L(" pf_file_open_rw(%d)", (name != 0));
    return (int)(long)(fk_fn_pf_file_open_rw ? fk_fn_pf_file_open_rw((int)name, 0, 0, 0, 0, 0) : fk_ret_pf_file_open_rw);
}

int (*fk_fn_pf_file_create)(int, int, int, int, int, int);
int fk_ret_pf_file_create;
int pf_file_create(const char * name)
{
    fk_L(" pf_file_create(%d)", (name != 0));
    return (int)(long)(fk_fn_pf_file_create ? fk_fn_pf_file_create((int)name, 0, 0, 0, 0, 0) : fk_ret_pf_file_create);
}

int (*fk_fn_pf_file_close)(int, int, int, int, int, int);
void pf_file_close(int fd)
{
    fk_L(" pf_file_close(%d)", (int)fd);
    if (fk_fn_pf_file_close) fk_fn_pf_file_close((int)fd, 0, 0, 0, 0, 0);
}

int (*fk_fn_pf_file_read)(int, int, int, int, int, int);
int fk_ret_pf_file_read;
int pf_file_read(void * buf, unsigned a1, int fd)
{
    fk_L(" pf_file_read(%d,%d,%d)", (buf != 0), (int)a1, (int)fd);
    return (int)(long)(fk_fn_pf_file_read ? fk_fn_pf_file_read((int)buf, (int)a1, (int)fd, 0, 0, 0) : fk_ret_pf_file_read);
}

int (*fk_fn_pf_file_write)(int, int, int, int, int, int);
int fk_ret_pf_file_write;
int pf_file_write(const void * buf, unsigned a1, int fd)
{
    fk_L(" pf_file_write(%d,%d,%d)", (buf != 0), (int)a1, (int)fd);
    return (int)(long)(fk_fn_pf_file_write ? fk_fn_pf_file_write((int)buf, (int)a1, (int)fd, 0, 0, 0) : fk_ret_pf_file_write);
}

int (*fk_fn_pf_file_seek)(int, int, int, int, int, int);
int fk_ret_pf_file_seek;
long pf_file_seek(long off, int whence, int fd)
{
    fk_L(" pf_file_seek(%d,%d,%d)", (int)off, (int)whence, (int)fd);
    return (long)(long)(fk_fn_pf_file_seek ? fk_fn_pf_file_seek((int)off, (int)whence, (int)fd, 0, 0, 0) : fk_ret_pf_file_seek);
}

int (*fk_fn_pf_file_delete)(int, int, int, int, int, int);
void pf_file_delete(const char * name)
{
    fk_L(" pf_file_delete(%d)", (name != 0));
    if (fk_fn_pf_file_delete) fk_fn_pf_file_delete((int)name, 0, 0, 0, 0, 0);
}
