/* Fakes of the callees of m231dc (cut scenes) for the characterisation test t_cine: every call into drawing, sound, files,
   the clock and the other modules is logged (name and arguments, one line each, the first fk_maxlines of a case; all calls are
   counted and chained into fk_crc) and returns a scripted value.  No game logic.  The scene file is a byte array
   (fk_file) with a position; pf_mem_alloc hands out fk_alloc.  Pointers are never printed (they move with the link layout).
   g_text_buf is defined here (the data stub of the real size, 177 bytes, is too small for the 320-pixel row buffer that
   cine_decode_rle_frame builds in it: in the game the following data absorbs the excess). */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include "t.h"

char g_text_buf[1024];
int fk_log = 1, fk_maxlines = 60;            /* print the first fk_maxlines calls of a case */
int fk_ncalls; unsigned long fk_crc;         /* number of calls, CRC of their text */
unsigned char fk_file[70000]; int fk_fpos, fk_fsize = 70000;
unsigned char fk_alloc[0x1f400];             /* pf_mem_alloc result */
int fk_open_ret = 5;                         /* pf_file_open_read result */
int fk_flags_set[256];                       /* quest flags */
int fk_group = 3, fk_song = 4, fk_tempo = 5, fk_volume = 6;  /* snd_music_get_* */
int fk_keys[16], fk_nkeys, fk_ikey;          /* pf_key_peek: the scripted values, then 0 */
int fk_seek_extra;                           /* added to every pf_file_seek result (the position of an unrelated stream) */
int fk_ticks = 100;

static void L(const char *f, ...)
{
    char b[300]; va_list ap;
    va_start(ap, f); vsprintf(b, f, ap); va_end(ap);
    fk_ncalls++; fk_crc = t_crc(fk_crc, b, strlen(b) + 1);
    if (fk_log && fk_ncalls <= fk_maxlines) t_line("    %s", b);
}
#define PC(p) ((char *)(p) == (char *)fk_alloc ? "alloc" : (char *)(p) == g_text_buf ? "textbuf" : "?")

int pf_file_seek(int off, int whence, int fd)
{
    if (whence == 0) fk_fpos = off; else if (whence == 1) fk_fpos += off; else fk_fpos = fk_fsize + off;
    L("pf_file_seek(%d,%d,%d) -> %d", off, whence, fd, fk_fpos + fk_seek_extra);
    return fk_fpos + fk_seek_extra;
}
int pf_file_read(void *buf, unsigned len, int fd)
{
    unsigned n = len;
    if (fk_fpos + (int)n > fk_fsize) n = (unsigned)(fk_fsize - fk_fpos);
    memcpy(buf, fk_file + fk_fpos, n); fk_fpos += (int)n;
    L("pf_file_read(%u,%d) at %d", len, fd, fk_fpos - (int)n);
    return (int)n;
}
int pf_file_open_read(char *name) { L("pf_file_open_read(\"%s\") -> %d", name, fk_open_ret); return fk_open_ret; }
void pf_file_close(int fd) { L("pf_file_close(%d)", fd); }
void gfx_put_linear_row(unsigned char *buf, int row, int x, int w, int page)
{ L("gfx_put_linear_row(row %d,%d,%d,%d) crc=%08lx", row, x, w, page, t_crc(0, buf, 320)); }
void gfx_set_draw_page(int c) { L("gfx_set_draw_page(%d)", c); }
void gfx_set_show_page(int c) { L("gfx_set_show_page(%d)", c); }
void gfx_set_palette(unsigned char *p) { L("gfx_set_palette(crc=%08lx)", t_crc(0, p, 768)); }
void pf_video_put_pixel(int y, int x, int c) { L("pf_video_put_pixel(%d,%d,%d)", y, x, c); }
void pf_video_fill_rect(int x, int y, int w, int h, int c) { L("pf_video_fill_rect(%d,%d,%d,%d,%d)", x, y, w, h, c); }
void pf_video_copy_page(int p) { L("pf_video_copy_page(%d)", p); }
void cine_unpack_rle_frame(int page) { L("cine_unpack_rle_frame(%d)", page); }
void cine_apply_column_delta(int page) { L("cine_apply_column_delta(%d)", page); }
void cine_copy_planar_picture(int page) { L("cine_copy_planar_picture(%d)", page); }
void snd_music_fade_out(int a) { L("snd_music_fade_out(%d)", a); }
void snd_music_wait_fade(void) { L("snd_music_wait_fade()"); }
void snd_music_set_tempo(int v) { L("snd_music_set_tempo(%d)", v); }
void snd_music_set_volume(int v) { L("snd_music_set_volume(%d)", v); }
void snd_music_play_fade(int a, int b, int c) { L("snd_music_play_fade(%d,%d,%d)", a, b, c); }
void snd_music_stop(void) { L("snd_music_stop()"); }
int snd_music_get_song(void) { return fk_song; }
int snd_music_get_group(void) { return fk_group; }
int snd_music_get_tempo(void) { return fk_tempo; }
int snd_music_get_volume(void) { return fk_volume; }
void snd_sfx_queue(int id, int vol, int ch, int prio) { L("snd_sfx_queue(%d,%d,%d,%d)", id, vol, ch, prio); }
void snd_sfx_flush_queue(void) { L("snd_sfx_flush_queue()"); }
void snd_sfx_stop(void) { L("snd_sfx_stop()"); }
void snd_play_voice(int a) { L("snd_play_voice(%d)", a); }
void res_string_get(char *buf, int n) { L("res_string_get(%s,%d)", PC(buf), n); sprintf(buf, "string %d", n); }
void clock_frame_mark(void) { L("sys_frame_mark()"); }
int pf_ticks(void) { L("pf_ticks()"); return fk_ticks; }
void sys_poll_quit(void) { L("sys_poll_quit()"); }
int clock_wait_ticks(unsigned t, int flags) { L("sys_wait_ticks(%u,%d)", t, flags); return 0; }
int pf_key_peek(void) { int r = fk_ikey < fk_nkeys ? fk_keys[fk_ikey] : 0; L("pf_key_peek() -> %d", r); fk_ikey++; return r; }
int gfx_draw_text_wrapped(int center, int x, int y, int step, int maxw, char *s, int font)
{ L("gfx_draw_text_wrapped(%d,%d,%d,%d,%d,\"%s\",%d)", center, x, y, step, maxw, s, font); return 0; }
void pal_load(char *buf, int off, int idx, char *name, int n) { L("pal_load(%s,%d,%d,\"%s\",%d)", buf == 0 ? "null" : "palette", off, idx, name, n); }
void sys_fatal(char *msg) { L("sys_fatal(\"%s\")", msg); }
void clock_state_push(int v) { L("clock_state_push(%d)", v); }
void clock_state_pop(void) { L("clock_state_pop()"); }
void cursor_hide(void) { L("cursor_hide()"); }
void cursor_show(void) { L("cursor_show()"); }
void *pf_mem_alloc(int n) { L("mem_alloc(%d)", n); return fk_alloc; }
void pf_mem_free(void *p) { L("mem_free(%s)", PC(p)); }
void credits_run(void) { L("credits_run()"); }
void gfx_clear_both_pages(void) { L("gfx_clear_both_pages()"); }
void quest_flag_set(int i) { L("quest_flag_set(%d)", i); fk_flags_set[i & 255] = 1; }
int quest_flag_test(int i) { return fk_flags_set[i & 255]; }
void level_enter(int lvl) { L("level_enter(%d)", lvl); }
void party_give_item(int item) { L("party_give_item(%d)", item); }
void view_redraw_screen(void) { L("view_redraw_screen()"); }
