/* Fakes of the callees of m1eee0 (inventory screens and item use) for the characterisation tests t_inv1 / t_inv2: every call into
   drawing, text, sound, the mouse, the clock and the other modules is logged (name and arguments, one line each; the first
   fk_maxlines of a case are printed, all are counted and chained into fk_crc) and returns a scripted value.  No game logic.
   Pointers are never printed (they move with the link layout): strings as text, buffers as a CRC or a name. */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include "t.h"

int fk_log = 1, fk_maxlines = 40;
int fk_ncalls; unsigned long fk_crc;
int fk_usable[4][2];                         /* member_hand_usable(who, hand) */
int fk_has_class[4][8];                      /* member_has_class(who, c) */
int fk_caster[2][4];                         /* spell_caster_slot(mode, who) */
int fk_icon[4] = { 0, 1, 2, 0 };             /* party_status_icon */
int fk_btn[64], fk_nbtn, fk_ibtn;            /* mouse_poll_buttons: scripted values, then 0 */
int fk_keys[16], fk_nkeys, fk_ikey;          /* pf_key_peek: scripted values, then 0 */
int fk_ticks = 1000;
void (*fk_poll_hook)(int i);                 /* called at the start of each mouse_poll_buttons with the call index */
void (*fk_dispatch_hook)(int i); int fk_ndispatch;  /* ui_click_dispatch: called with its call index */
unsigned char fk_res[4][16];                 /* res_get results */
unsigned char fk_alloc[0x1400];              /* pf_mem_alloc result */
static char sbuf[4][24]; static int isb;
extern unsigned char g_status_tint_5[], g_status_tint_0_2[];

static void L(const char *f, ...)
{
    char b[300]; va_list ap;
    va_start(ap, f); vsprintf(b, f, ap); va_end(ap);
    fk_ncalls++; fk_crc = t_crc(fk_crc, b, strlen(b) + 1);
    if (fk_log && fk_ncalls <= fk_maxlines) t_line("    %s", b);
}
#define PT(p) ((p) == 0 ? "null" : (unsigned char *)(p) == fk_alloc ? "alloc" : (unsigned char *)(p) == fk_res[0] ? "res0" : (unsigned char *)(p) == fk_res[1] ? "res1" : \
               (unsigned char *)(p) == fk_res[2] ? "res2" : (unsigned char *)(p) == fk_res[3] ? "res3" : "?")

int member_hand_usable(int who, int hand) { int r = fk_usable[who & 3][hand & 1]; L("member_hand_usable(%d,%d) -> %d", who, hand, r); return r; }
void gfx_draw_res_remap(int pg, int x, int y, int id, int sub, unsigned char *c)
{
    if (c == g_status_tint_5) L("gfx_draw_res_remap(%d,%d,%d,%d,%d,tint5)", pg, x, y, id, sub);
    else if (c >= g_status_tint_0_2 && c < g_status_tint_0_2 + 768) L("gfx_draw_res_remap(%d,%d,%d,%d,%d,tint row %d)", pg, x, y, id, sub, (int)(c - g_status_tint_0_2) / 256);
    else L("gfx_draw_res_remap(%d,%d,%d,%d,%d,tint ?)", pg, x, y, id, sub);
}
void gfx_draw_res(int pg, int x, int y, int id, int sub) { L("gfx_draw_res(%d,%d,%d,%d,%d)", pg, x, y, id, sub); }
void cursor_set_held_item(short a, unsigned char b) { L("cursor_set_held_item(%d,%d)", a, b); }
int text_width(char *s, int font) { return (int)strlen(s) * 6 + font; }
void text_draw_centred(int a, int b, int c, char *s, int font) { L("text_draw_centred(%d,%d,%d,\"%s\",%d)", a, b, c, s, font); }
void gfx_put_block(int c, int x, int y, int w, int h) { L("gfx_put_block(%s,%d,%d,%d,%d)", c == (int)fk_alloc ? "alloc" : "?", x, y, w, h); }
void res_string_get(char *buf, int n) { sprintf(buf, "<%d>", n); L("res_string_get(%d)", n); }
char *str_int_to_dec(int a) { char *r = sbuf[isb++ & 3]; sprintf(r, "%d", a); return r; }
char *str_long_to_dec(int a) { char *r = sbuf[isb++ & 3]; sprintf(r, "%ld", (long)a); return r; }
int pf_ticks(void) { L("pf_ticks()"); return fk_ticks; }
void gfx_draw_resource_picture(int a, int b, int c, int d) { L("gfx_draw_resource_picture(%d,%d,%d,%d)", a, b, c, d); }
int party_status_icon(int i) { return fk_icon[i & 3]; }
void pf_video_fill_rect(int x, int y, int w, int h, int c) { L("pf_video_fill_rect(%d,%d,%d,%d,%d)", x, y, w, h, c); }
void gfx_page_show_with_item(int pg, short spr, unsigned char c) { L("gfx_page_show_with_item(%d,%d,%d)", pg, spr, c); }
void gfx_page_copy_region_with_item(int pg, short spr, unsigned char c, int x, int y, int w, int h) { L("gfx_page_copy_region_with_item(%d,%d,%d,%d,%d,%d,%d)", pg, spr, c, x, y, w, h); }
void text_draw_at(int a, int b, char *s, int font) { L("text_draw_at(%d,%d,\"%s\",%d)", a, b, s, font); }
int *res_get(int a, int b) { unsigned char *r = fk_res[a & 3]; r[6] = (unsigned char)(2 + (a & 3)); L("res_get(%d,%d) -> %s", a, b, PT(r)); return (int *)r; }
void gfx_remap_picture(char *p, int v) { L("gfx_remap_picture(crc=%08lx,%d)", t_crc(0, p, 256), v); }
void text_draw_right(int a, int b, char *s, int font) { L("text_draw_right(%d,%d,\"%s\",%d)", a, b, s, font); }
void text_set_colour(char *p) { if (p) L("text_set_colour(crc=%08lx)", t_crc(0, p, 256)); else L("text_set_colour(null)"); }
void text_draw_string(char *s, int font) { L("text_draw_string(\"%s\",%d)", s, font); }
void pf_video_sprite_mirror(int a, unsigned char *g) { L("gfx_mirror_sprite(%d,%s)", a, PT(g)); }
void gfx_set_draw_page(int c) { L("gfx_set_draw_page(%d)", c); }
void gfx_draw_frame(int x, int y, int w, int h, int c) { L("gfx_draw_frame(%d,%d,%d,%d,%d)", x, y, w, h, c); }
void *pf_mem_alloc(int n) { L("mem_alloc(%d)", n); return fk_alloc; }
void pf_mem_free(void *p) { L("mem_free(%s)", PT(p)); }
void gfx_get_block(void *c, int x, int y, int w, int h) { L("gfx_get_block(%s,%d,%d,%d,%d)", PT(c), x, y, w, h); }
void ui_click_flush(void) { L("ui_click_flush()"); }
void quest_flag_set(int i) { L("quest_flag_set(%d)", i); }
int spell_caster_slot(int mode, int i) { int r = fk_caster[mode & 1][i & 3]; L("spell_caster_slot(%d,%d) -> %d", mode, i, r); return r; }
void spellbook_fit_mage_slots(int i, int row) { L("spellbook_fit_mage_slots(%d,%d)", i, row); }
int member_has_class(int i, int v) { int r = fk_has_class[i & 3][v & 7]; L("member_has_class(%d,%d) -> %d", i, v, r); return r; }
void gfx_page_copy_region(int pg, int x, int y, int w, int h) { L("gfx_page_copy_region(%d,%d,%d,%d,%d)", pg, x, y, w, h); }
int mouse_poll_buttons(void) { int r; if (fk_poll_hook) fk_poll_hook(fk_ibtn); r = fk_ibtn < fk_nbtn ? fk_btn[fk_ibtn] : 0; fk_ibtn++; if (fk_ibtn > 3000) { t_line("runaway: input loop\nFAILED"); exit(1); } return r; }
void view_redraw_screen(void) { L("view_redraw_screen()"); }
void mouse_poll_move_input(void) { L("mouse_poll_move_input()"); }
void clock_state_push(int v) { L("clock_state_push(%d)", v); }
void clock_state_pop(void) { L("clock_state_pop()"); }
int pf_key_peek(void) { int r = fk_ikey < fk_nkeys ? fk_keys[fk_ikey] : 0; fk_ikey++; L("pf_key_peek() -> %d", r); return r; }
void floor_item_drop(int sx, int t, int flag, int px, int py, int thrown, int redraw) { L("floor_item_drop(%d,%d,%d,%d,%d,%d,%d)", sx, t, flag, px, py, thrown, redraw); }
void ui_click_dispatch(void) { L("ui_click_dispatch()"); if (fk_dispatch_hook) fk_dispatch_hook(fk_ndispatch); fk_ndispatch++; if (fk_ndispatch > 500) { t_line("runaway: dispatch loop\nFAILED"); exit(1); } }
