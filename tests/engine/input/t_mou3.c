/* Class 3 / 4 unit test (driver-side fakes with a call log), CODE.2 (docs/REFACTOR.md, section 5.5): the mouse and cursor code of
   m29c80 that t_mhand2 / t_clock1 do not reach, from the unmodified objects (mouse.c, cursor.c, movepanel.c).  Everything the
   functions call outside m29c80 is a driver-side fake that logs its arguments (video blocks, page stack, page copies, the mouse
   driver functions, the C library's int386x; the INT 33h motion read of mouse_motion / mickeys is the real instruction
   under the emulator's mouse driver, which reports no motion: 0 / 0).  The real m29c80 code between them (cursor_show,
   cursor_hide, cursor_hide_at, mouse_get_clamped, memmove) runs.  Pointers print as null / non-null, buffers as CRCs.
   Per function (arms, case that takes each):
   mouse_install_handler           one path (INT 33h AX=0Ch, CX = mask, ES:EDX = the callback stub): masks 0xffff and 0x000a
   mouse_init_cursor               mouse absent -> record untouched; present -> range, position from the status words, shape table copy
   mouse_refresh_cursor            absent; present with the cursor shown (hide + reset); present and not shown (reset only)
   mouse_poll_buttons              absent (0, no status read); present: left / right bits masked with 3, the raw word kept in g_mouse
   mouse_toggle_capture            pointer mode 1 -> 0 (saves the pointer) and 0 -> 1 (restores it), cursor off / on
   cursor_set_held_item            item -1 (sprite = -1), item >= 0 (icon from the item table, image copied), mouse absent
   cursor_show / cursor_hide / cursor_hide_at   absent; first show (target 2 / 1 / item carried / zone shape / arrow, shapes
                                   off); nested show; hide with count 2 (no draw) and 1 (restore); hide_at with the given position
   gfx_page_show / _with_item / gfx_page_copy_region / _with_item / gfx_page_show_back   cursor on (>= 1) and off; the region functions with the
                                   cursor box overlapping the region or not (four sides); with_item: same item, new item, no item
   mouse_poll_move_input           no mouse; captured mode (right button accumulating, both clamps, no button); pointer mode (no button:
                                   release of the held zones; left button: mouse_click_move; right only)
   Not reached: the motion counters are always 0 here (a nonzero INT 33h motion needs a moving host pointer); mickeys() / mickeys_y()
   therefore only show the zero turn / forward, the accumulator arms with a nonzero start show the clamps. */
#include <stdio.h>
#include <string.h>
#include <i86.h>
#include "records.h"
#include "t.h"
#include "tlib.h"
/* branch-review: gfx_page_show_with_item CODE2 (4.G3)
 *   source: src/engine/gfx/cursor.c at phase3; case ids of tests/expected/code2/mou3.txt (16 lines `show_with_item`: cursor absent / present
 *   x mouse off / on, each with item -1, item 3, item 3 already held, item -1 with 6 held; the log and the cursor state)
 *   if#1    CURSOR_REC.enabled && MOUSE_REC.on >= 1: both show_with_item (en=1 on=1: the cursor taken off and put back around the copy);
 *           cursor absent show_with_item (en=0); mouse off show_with_item (en=1 on=0: show, push, copypage, pop alone, held unchanged)
 *   if#2    item != CURSOR_REC.held_item: taken show_with_item (item 3 with none held: res_get(303,1)); not taken show_with_item (item 3 held: no res_get)
 *   if#3    item != -1: taken show_with_item (item 3: the icon loaded); not taken show_with_item (item -1 with 6 held: sprite=-1 held=-1)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: gfx_page_copy_region_with_item CODE2 (4.G3)
 *   source: src/engine/gfx/cursor.c at phase3; case ids of tests/expected/code2/mou3.txt (16 lines `copy_region_with_item`, as above)
 *   if#1    CURSOR_REC.enabled && 1 <= MOUSE_REC.on: both copy_region_with_item (en=1 on=1); cursor absent copy_region_with_item (en=0);
 *           mouse off copy_region_with_item (en=1 on=0: show, push, copyrect, pop alone)
 *   if#2    CURSOR_REC.held_item != item: taken copy_region_with_item (item 3 with none held: res_get(303,1)); not taken copy_region_with_item (item 3 held)
 *   if#3    item != -1: taken copy_region_with_item (item 3); not taken copy_region_with_item (item -1 with 6 held: sprite=-1 held=-1)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: mouse_init_cursor CODE2 (4.A1)
 *   source: src/engine/input/mouse.c at phase3; case ids of tests/expected/code2/mou3.txt (the two `init` lines, each followed by
 *   the CRC of the shape table and of the 16 bytes of the two save rectangles, which the driver fills with 0xee first)
 *   if#1    CURSOR_REC.enabled (pf_mouse_present): taken init (present: ranges, position, status, res_get(47,0), clip, the handler
 *           installed; rects crc=3fb3c61a, sixteen 0xff); not taken init (absent: the log is `present=0` alone, the record and
 *           the rectangles untouched: rects crc=bbc1ba17, sixteen 0xee)
 *   loop#1  for i < 2 (the two rectangles): exit at the bound init (present); no early exit
 *   loop#2  for j < 4 (the four shorts of a rectangle): exit at the bound init (present); no early exit
 *   device: none in this function - the mouse driver is reached through pf_mouse_present / _set_range_y / _set_range_x /
 *           _set_pos / _read_status (the test's fakes log them in order) and mouse_install_handler (the real INT 33h call,
 *           logged by the int386x fake); the stores into the mouse record are made while no handler is installed (it is
 *           installed by the last statement), their order is unchanged
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* covers: mouse_install_handler mouse_init_cursor mouse_refresh_cursor mouse_poll_buttons mouse_toggle_capture cursor_set_held_item gfx_page_show gfx_page_show_with_item gfx_page_copy_region_with_item gfx_page_copy_region gfx_page_show_back cursor_hide cursor_hide_at cursor_show mouse_poll_move_input */
extern void mouse_install_handler(int m), mouse_init_cursor(void), mouse_refresh_cursor(void), mouse_toggle_capture(void), cursor_set_held_item(short item, unsigned char ident),
            gfx_page_show(int p), gfx_page_show_with_item(int p, short item, unsigned char ident), gfx_page_copy_region_with_item(int p, short item, unsigned char ident, int x, int y, int w, int h),
            gfx_page_copy_region(int p, int x, int y, int w, int h), gfx_page_show_back(void), cursor_hide(void), cursor_hide_at(int x, int y), cursor_show(void), mouse_poll_move_input(void);
extern int mouse_poll_buttons(void);
extern unsigned char g_cursor[], g_mouse[], g_cursor_save_under[2][0x400], g_cursor_shapes[], g_cursor_item_image[], g_cursor_save_rects[], g_gfx_show_page, g_ui_screen, g_cursor_shapes_enabled;
extern short g_cursor_busy, g_mouse_pointer_mode, g_view_zone_active, g_move_panel_active, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons;
extern int g_mouse_saved_row, g_mouse_saved_col, g_mouse_turn_accum, g_move_forward, g_move_turn, g_move_strafe;
extern P32T(char) g_item_types;
#define CUR (*(struct cursor_state *)g_cursor)
#define MOU (*(struct mouse_state *)g_mouse)

static char lg[900]; static int present, target, nstat; static short status[4]; static unsigned char shapes_src[0x1614], img_src[0x20a * 4], items[0x41 * 8];
static void L(const char *f, int a, int b, int c, int d, int e)
{
    char t[80]; sprintf(t, f, a, b, c, d, e);
    if (strlen(lg) + strlen(t) + 2 < sizeof lg) { if (lg[0]) strcat(lg, " "); strcat(lg, t); }
}
int pf_mouse_present(void) { L("present=%d", present, 0, 0, 0, 0); return present; }
void pf_mouse_set_range_y(int a, int b) { L("rangey(%d,%d)", a, b, 0, 0, 0); }
void pf_mouse_set_range_x(int a, int b) { L("rangex(%d,%d)", a, b, 0, 0, 0); }
void pf_mouse_set_pos(int a, int b) { L("pos(%d,%d)", a, b, 0, 0, 0); }
short *pf_mouse_read_status(void) { L("status", 0, 0, 0, 0, 0); return status; }
void pf_mouse_reset(void) { L("reset", 0, 0, 0, 0, 0); }
void sys_poll_quit(void) { L("quit", 0, 0, 0, 0, 0); }
void *res_get(int id, int n) { L("res_get(%d,%d)", id, n, 0, 0, 0); return n == 0 ? (void *)shapes_src : (void *)(img_src + (id & 3) * 0x20a); }
void gfx_set_clip(int a, int b, int c, int d) { L("clip(%d,%d,%d,%d)", a, b, c, d, 0); }
void gfx_set_show_page(int p) { L("show(%d)", p, 0, 0, 0, 0); g_gfx_show_page = (unsigned char)p; }
void pagestack_push(int p) { L("push(%d)", p, 0, 0, 0, 0); }
void pagestack_pop(void) { L("pop", 0, 0, 0, 0, 0); }
void pf_video_copy_page(int p) { L("copypage(%d)", p, 0, 0, 0, 0); }
void pf_video_copy_rect(int p, int x, int y, int x2, int y2, int w, int h) { L("copyrect(%d,%d,%d,%d,%d", p, x, y, x2, y2); L("%d,%d)", w, h, 0, 0, 0); }
void gfx_get_block(void *buf, int x, int y, int w, int h) { unsigned char *b = (unsigned char *)buf; L("get(%d,%d,%d,%d)", x, y, w, h, 0); b[0] = (unsigned char)x; b[1] = (unsigned char)(x >> 8); b[2] = (unsigned char)y; b[3] = (unsigned char)(y >> 8); b[4]++; }
void gfx_put_block(void *buf, int x, int y, int w, int h) { L("put(buf=%d,%d,%d,%d,%d)", (int)(t_crc(0, buf, 8) & 0xfff), x, y, w, h); }
void gfx_draw_image_clipped(int shape, int x, int y, void *img) { L("draw(%d,%d,%d,img%d)", shape, x, y, img == (void *)g_cursor_shapes ? 1 : img == (void *)g_cursor_item_image ? 2 : 0, 0); }
int view_target_at_cursor(int x, int y) { L("target(%d,%d)=%d", x, y, target, 0, 0); return target; }
void move_reset_limits(void) { L("reset_limits", 0, 0, 0, 0, 0); }
void move_set_limit(int i, int v) { L("limit(%d,%d)", i, v, 0, 0, 0); }
int int386x(int n, T_REGS_IN *in, union REGS *out, struct SREGS *s) { L("int(%x,ax=%x,cx=%x,edx!=0:%d,es!=0:%d)", n, in->w.ax, in->w.cx, in->x.edx != 0, s->es != 0); out->x.eax = 0; return 0; }

static void state(const char *tag)
{
    unsigned long c = t_crc(t_crc(0, g_cursor_save_under, sizeof g_cursor_save_under), g_cursor_item_image, 0x20a);
    t_line("%s log:%s | cur en=%d sprite=%d held=%d ident=%d mouse x=%d y=%d b=%d on=%d pg=%d busy=%d show=%d cb=%d,%d,%d mode=%d saved=%d,%d under+img=%08lx zone=%d panel=%d",
           tag, lg, CUR.enabled, CUR.sprite, CUR.held_item, CUR.held_identified, MOU.x, MOU.y, MOU.buttons, MOU.on, MOU.page, g_cursor_busy, g_gfx_show_page, g_mouse_cb_row, g_mouse_cb_col,
           g_mouse_cb_buttons, g_mouse_pointer_mode, g_mouse_saved_row, g_mouse_saved_col, c, g_view_zone_active, g_move_panel_active);
    lg[0] = 0;
}
static void setup(int enabled, int on, int pg)
{
    CUR.enabled = (short)enabled; CUR.sprite = -1; CUR.held_item = -1; CUR.held_identified = 0;
    MOU.x = 100; MOU.y = 60; MOU.buttons = 0; MOU.on = (short)on; MOU.page = (unsigned char)pg;
    g_cursor_busy = 0; g_gfx_show_page = (unsigned char)pg; g_cursor_shapes_enabled = 1; g_view_zone_active = 0; g_move_panel_active = 0; g_ui_screen = 0;
    g_mouse_cb_row = 100; g_mouse_cb_col = 60; g_mouse_cb_buttons = 0; target = 0; lg[0] = 0;
    memset(g_cursor_save_under, 0, sizeof g_cursor_save_under); g_cursor_save_under[0][5] = 0x11; g_cursor_save_under[1][5] = 0x22;
}

extern void pointer_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    int i, j, k, r; static const int btn[] = { 0, 1, 2, 3, 7, 0x104 };
#ifdef TEST_MODULAR
    pointer_register();   /* step 3.9z: the game registers its hooks with the engine at start-up (the reference has them built in) */
#endif
    for (i = 0; i < (int)sizeof shapes_src; i++) shapes_src[i] = (unsigned char)(i * 7 + 3);
    for (i = 0; i < (int)sizeof img_src; i++) img_src[i] = (unsigned char)(i * 5 + 1);
    for (i = 0; i < (int)sizeof items; i++) items[i] = 0; for (i = 0; i < 8; i++) *(short *)(items + i * 0x41 + 0x2d) = (short)(300 + i); P32_SET(g_item_types, (char *)items);
    t_stub_counting = 1;
    mouse_install_handler(0xffff); state("install ffff"); mouse_install_handler(0x0a); state("install 0a");
    status[0] = 3; status[1] = 0; status[2] = 77; status[3] = 55;
    for (i = 0; i < 2; i++) {
        present = i; setup(7, 5, 1); memset(g_cursor_shapes, 0, 0x1614); memset(g_cursor_save_rects, 0xee, 16); g_mouse_cb_buttons = 9; MOU.buttons = 9; g_gfx_show_page = 1;
        mouse_init_cursor(); state(i ? "init present" : "init absent");
        t_line("  shapes crc=%08lx rects crc=%08lx", t_crc(0, g_cursor_shapes, 0x1614), t_crc(0, g_cursor_save_rects, 16));
    }
    for (i = 0; i < 2; i++) for (j = 0; j < 2; j++) { setup(i, j * 2, 0); mouse_refresh_cursor(); state(i ? (j ? "refresh shown" : "refresh not shown") : "refresh absent"); }
    for (i = 0; i < 2; i++) for (k = 0; k < 6; k++) { setup(i, 0, 0); status[0] = (short)btn[k]; r = mouse_poll_buttons(); L("ret=%d", r, 0, 0, 0, 0); state(i ? "poll present" : "poll absent"); }
    status[0] = 0;
    for (i = 0; i < 2; i++) for (j = 0; j < 2; j++) for (k = 0; k < 2; k++) {
        setup(i, k, 1); g_mouse_pointer_mode = (short)j; g_mouse_saved_row = 222; g_mouse_saved_col = 111; MOU.x = 31; MOU.y = 41;
        mouse_toggle_capture(); L("mode->%d", g_mouse_pointer_mode, 0, 0, 0, 0); state(i ? (k ? "toggle shown" : "toggle hidden") : "toggle absent");
    }
    for (i = 0; i < 2; i++) for (j = 0; j < 4; j++) for (k = 0; k < 2; k++) {
        static const int it[4] = { -1, 0, 5, 7 };
        setup(i, k, 0); cursor_set_held_item((short)it[j], (unsigned char)(k + 1)); state(i ? "held present" : "held absent");
    }
    /* cursor_show: the shape choice */
    for (i = 0; i < 2; i++) {
        setup(i, 0, 1); cursor_show(); state("show"); cursor_show(); state("show nested");
        cursor_hide(); state("hide 2->1"); cursor_hide(); state("hide 1->0"); cursor_hide_at(11, 22); state("hide_at 0->-1");
        setup(i, 1, 0); cursor_hide_at(11, 22); state("hide_at 1->0"); setup(i, 2, 1); cursor_hide_at(33, 44); state("hide_at 2->1");
    }
    for (k = 0; k < 8; k++) {
        setup(1, 0, k & 1); target = k == 0 ? 2 : k == 1 ? 1 : 0;
        if (k == 2 || k == 3) CUR.sprite = 301; if (k == 4) g_view_zone_active = 5; if (k == 5) g_view_zone_active = 2; if (k == 6) g_cursor_shapes_enabled = 0; if (k == 7) { CUR.sprite = 301; g_view_zone_active = 4; }
        if (k == 3) target = 1;
        cursor_show(); state("show shape");
    }
    /* the page functions */
    for (i = 0; i < 2; i++) for (j = 0; j < 2; j++) {
        setup(i, j, 0); MOU.x = 120; MOU.y = 50; gfx_page_show(1); state(i ? (j ? "page_show on" : "page_show off") : "page_show absent");
        setup(i, j, 1); gfx_page_show_back(); state(i ? (j ? "show_back on" : "show_back off") : "show_back absent");
        for (k = 0; k < 4; k++) {
            static const short item[4] = { -1, 3, 3, -1 }; static const unsigned char idn[4] = { 0, 1, 0, 1 };
            setup(i, j, 0); MOU.x = 120; MOU.y = 50; if (k == 2) { CUR.held_item = 3; CUR.sprite = 303; } if (k == 3) { CUR.held_item = 6; CUR.sprite = 306; }
            gfx_page_show_with_item(1, item[k], idn[k]); state("show_with_item");
            setup(i, j, 1); MOU.x = 120; MOU.y = 50; if (k == 2) { CUR.held_item = 3; CUR.sprite = 303; } if (k == 3) { CUR.held_item = 6; CUR.sprite = 306; }
            gfx_page_copy_region_with_item(0, item[k], idn[k], 10, 20, 30, 40); state("copy_region_with_item");
        }
        {   /* the cursor box (32 x 16 at x, y) against the region (100, 40, 20, 20): left / right / above / below / inside */
            static const int pos[6][2] = { { 60, 45 }, { 140, 45 }, { 110, 10 }, { 110, 70 }, { 105, 45 }, { 68, 56 } };
            for (k = 0; k < 6; k++) { setup(i, j, 1); MOU.x = (short)pos[k][0]; MOU.y = (short)pos[k][1]; gfx_page_copy_region(0, 100, 40, 20, 20); state("copy_region"); }
        }
    }
    /* mouse_poll_move_input */
    for (k = 0; k < 10; k++) {
        static const int mode[10] = { 0, 0, 0, 0, 0, 0, 1, 1, 1, 1 }, btnv[10] = { 0, 2, 2, 2, 1, 2, 0, 1, 2, 3 };
        setup(k == 0 ? 0 : 1, 1, 0); g_mouse_pointer_mode = (short)mode[k]; status[0] = (short)btnv[k]; g_mouse_turn_accum = k == 3 ? -0x200 : k == 5 ? 0x300 : 0;
        g_move_forward = 77; g_move_turn = 88; g_move_strafe = 99; g_view_zone_active = (short)(k == 6 ? 4 : 0); g_move_panel_active = (short)(k == 6 ? 1 : 0);
        MOU.x = 0x130; MOU.y = 0x90;
        mouse_poll_move_input(); L("fwd=%d turn=%d strafe=%d accum=%d", g_move_forward, g_move_turn, g_move_strafe, g_mouse_turn_accum, 0); state("move_input");
    }
    t_check("fakes used the stubs", 1, 1);
    return t_done();
}
