/* Fakes of the callees of m23f70 (dialogue script interpreter) for the characterisation tests t_dlg1 / t_dlg2: every call
   into drawing, sound, files, the quest flags and other modules is logged (name and arguments, one line each) and returns a
   scripted value.  No game logic.  Pointers are never printed (they move with the link layout): strings are printed as
   text, the one address that matters (the colour remap table) as "remap".
   Control variables are shared with the drivers (declared there as extern). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include "t.h"

int fk_log = 1;                              /* 0: do not print, still count */
int fk_ncalls; unsigned long fk_crc;         /* number of logged calls, CRC of their text */
                              /* 0: do not log */
unsigned char fk_flags[256];                 /* quest flags (quest_flag_*) */
unsigned char fk_file[512]; int fk_pos;      /* the "file" read by pf_file_read */
int fk_mouse_seq[48], fk_mouse_n, fk_mouse_i, fk_mouse_calls; /* mouse_poll_buttons: the scripted values, then 0,1,0,1.. */
int fk_play_seq[16], fk_play_n, fk_play_i;   /* snd_sfx_is_playing */
int fk_ticks;                                /* pf_ticks */
int fk_has_item = -2;                        /* party_has_item(b) is true for b == fk_has_item */
int fk_holds_a = -2;                         /* item_container_holds(a, b) is true for a == fk_holds_a */
int fk_slot_ident[4][21];                    /* party_slot_identified / party_set_slot_identified */
int fk_ahp[4] = { 10, 20, 30, 40 };          /* party_effective_hp */
int fk_icon[4] = { 0, 1, 2, 0 };             /* party_status_icon */
int fk_thac0 = 40;                           /* advance_thac0 */
int fk_dummy_res[4];                         /* res_get returns this */
unsigned char *fk_tint;                      /* address of g_status_tint_0_2: the tint argument is printed as its row */
unsigned char *fk_remap;                     /* the colour remap table address, printed as "remap" */
short fk_held; extern short g_held_item;

static void L(const char *f, ...)
{
    char b[200]; va_list ap;
    va_start(ap, f); vsprintf(b, f, ap); va_end(ap);
    fk_ncalls++; fk_crc = t_crc(fk_crc, b, strlen(b) + 1);
    if (fk_log) t_line("    %s", b);
}

int res_group_file(int n) { L("res_group_file(%d)", n); return 7; }
void pf_file_seek_entry(int idx, int fd) { L("pf_file_seek_entry(%d,%d)", idx, fd); fk_pos = 0; }
int pf_file_read(void *buf, unsigned len, int fd) { L("pf_file_read(len=%u,fd=%d)", len, fd); memcpy(buf, fk_file + fk_pos, len); fk_pos += len; return len; }
void text_draw_centred(int a, int b, int c, signed char *s, int font) { L("text_draw_centred(%d,%d,%d,\"%s\",%d)", a, b, c, (char *)s, font); }
void text_draw_at(int a, int b, signed char *s, int font) { L("text_draw_at(%d,%d,\"%s\",%d)", a, b, (char *)s, font); }
int text_char_width(int c, int font) { return c == ' ' ? 4 : 6 + (c & 3) + font; }
void res_string_get(unsigned char *buf, int n) { L("res_string_get(%d)", n); sprintf((char *)buf, "T%d [A%d|B%d] end", n, n, n); }
void gfx_set_draw_page(unsigned char c) { L("gfx_set_draw_page(%d)", c); }
void gfx_draw_resource_picture(int a, int b, int c, int d) { L("gfx_draw_resource_picture(%d,%d,%d,%d)", a, b, c, d); }
void text_set_colour(int a) { if (fk_remap && (unsigned char *)a == fk_remap) L("text_set_colour(remap)"); else L("text_set_colour(%d)", a); }
char *str_int_to_dec(int a) { static char b[16]; sprintf(b, "%d", a); return b; }
void text_draw_char(int c, int font) { L("text_draw_char(%d,%d)", c, font); }
void snd_sfx_set_res_type(int v) { L("snd_sfx_set_res_type(%d)", v); }
void snd_sfx_play(int a) { L("snd_sfx_play(%d)", a); }
void gfx_page_copy_region(int pg, int x, int y, int w, int h) { L("gfx_page_copy_region(%d,%d,%d,%d,%d)", pg, x, y, w, h); }
void (*fk_poll_hook)(int i);                 /* called at the start of each mouse_poll_buttons with the call index (sets g_mouse) */
int fk_mouse_end;                            /* after the scripted values: 0 = 0,1,0,1.. ; else this constant */
int mouse_poll_buttons(void)
{
    int r, i = fk_mouse_i++;
    fk_mouse_calls++;
    if (fk_mouse_calls > 3000) { printf("runaway: the function never leaves its input loop\nFAILED\n"); t_flush(); exit(1); }
    if (fk_poll_hook) fk_poll_hook(i);
    if (i < fk_mouse_n) r = fk_mouse_seq[i]; else if (fk_mouse_end) r = fk_mouse_end; else r = (i - fk_mouse_n) % 2;
    return r;
}
int snd_sfx_is_playing(void) { int r = fk_play_i < fk_play_n ? fk_play_seq[fk_play_i] : 0; fk_play_i++; return r; }
void snd_sfx_stop(void) { L("snd_sfx_stop()"); }
int advance_thac0(int i) { L("advance_thac0(%d)", i); return fk_thac0; }
void spellbook_init_paladin(int who, int n) { L("spellbook_init_paladin(%d,%d)", who, n); }
void spellbook_init_cleric(int i, int lvl) { L("spellbook_init_cleric(%d,%d)", i, lvl); }
void hud_party_say(int i, int s) { L("hud_party_say(%d,%d)", i, s); }
void quest_flag_clear(int i) { L("quest_flag_clear(%d)", i); fk_flags[i & 255] = 0; }
void quest_flag_set(int i) { L("quest_flag_set(%d)", i); fk_flags[i & 255] = 1; }
void quest_flag_toggle(int i) { L("quest_flag_toggle(%d)", i); fk_flags[i & 255] ^= 1; }
int quest_flag_test(int i) { return fk_flags[i & 255]; }
unsigned char party_slot_identified(int i, int bit) { return (unsigned char)fk_slot_ident[i & 3][bit % 21]; }
void party_set_slot_identified(int i, int bit, int val) { L("party_set_slot_identified(%d,%d,%d)", i, bit, val); fk_slot_ident[i & 3][bit % 21] = val; }
void floor_item_drop(int sx, int t, int flag, int px, int py, int thrown, int redraw) { L("floor_item_drop(%d,%d,%d,%d,%d,%d,%d)", sx, t, flag, px, py, thrown, redraw); }
void gfx_page_show_back(void) { L("gfx_page_show_back()"); }
void ui_draw_stone_frame(int win, int x, int y, int w, int h) { L("ui_draw_stone_frame(%d,%d,%d,%d,%d)", win, x, y, w, h); }
void gfx_page_show(int p) { L("gfx_page_show(%d)", p); }
void ui_click_flush(void) { L("ui_click_flush()"); }
void spell_dispel_magic(int who) { L("spell_dispel_magic(%d)", who); }
void cursor_set_held_item(short a, unsigned char b) { L("cursor_set_held_item(%d,%d)", a, b); g_held_item = a; }
void gfx_draw_res(int pg, int x, int y, int id, int sub) { L("gfx_draw_res(%d,%d,%d,%d,%d)", pg, x, y, id, sub); }
int item_container_holds(short a, short b) { return a == fk_holds_a; (void)b; }
void party_remove_item(int item) { L("party_remove_item(%d)", item); }
int party_has_item(short b) { return b == fk_has_item; }
int pf_ticks(void) { return fk_ticks; }
void gfx_set_clip(int x0, int y0, int x1, int y1) { L("gfx_set_clip(%d,%d,%d,%d)", x0, y0, x1, y1); }
void gfx_draw_res_strips(int a, int b, int c, int d) { L("gfx_draw_res_strips(%d,%d,%d,%d)", a, b, c, d); }
int *res_get(int a, int b) { L("res_get(%d,%d)", a, b); return fk_dummy_res; }
void gfx_mirror_picture(char *p) { L("gfx_mirror_picture(%s)", p == (char *)fk_dummy_res ? "res" : "?"); }
int clock_wait_ticks(unsigned t, int flags) { L("sys_wait_ticks(%u,%d)", t, flags); return 0; }
void clock_frame_mark(void) { L("sys_frame_mark()"); }
void snd_music_wait_fade(void) { L("snd_music_wait_fade()"); }
void snd_music_set_tempo(int v) { L("snd_music_set_tempo(%d)", v); }
void snd_music_set_volume(int v) { L("snd_music_set_volume(%d)", v); }
void snd_music_play_fade(int a, int b, int c) { L("snd_music_play_fade(%d,%d,%d)", a, b, c); }
int cine_play(int a) { L("cine_play(%d)", a); return 0; }
void gfx_page_show_with_item(int pg, short spr, unsigned char c) { L("gfx_page_show_with_item(%d,%d,%d)", pg, spr, c); }
void pf_video_fill_rect(int x, int y, int w, int h, int c) { L("pf_video_fill_rect(%d,%d,%d,%d,%d)", x, y, w, h, c); }
int party_status_icon(int i) { return fk_icon[i & 3]; }
void gfx_draw_res_remap(int pg, int x, int y, int id, int sub, int c) { L("gfx_draw_res_remap(%d,%d,%d,%d,%d,tint row %d)", pg, x, y, id, sub, (c - (int)fk_tint) / 256); }
int party_effective_hp(int i) { return fk_ahp[i & 3]; }
int snd_music_get_group(void) { return 11; }
int fk_song = 12;   /* the song snd_music_get_song reports (4.S6: -1, no song) */
int snd_music_get_song(void) { return fk_song; }
int snd_music_get_volume(void) { return 13; }
int snd_music_get_tempo(void) { return 14; }
void snd_music_fade_out(int a) { L("snd_music_fade_out(%d)", a); }
void clock_state_push(int v) { L("clock_state_push(%d)", v); }
void clock_state_pop(void) { L("clock_state_pop()"); }
void level_enter(int lvl) { L("level_enter(%d)", lvl); }
void view_redraw_screen(void) { L("view_redraw_screen()"); }
