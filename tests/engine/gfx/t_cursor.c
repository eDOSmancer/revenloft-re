/* Class 3 unit test, CODE.1 (Watcom 9.5b): the mouse cursor of m150c0 beyond the event callback (t_mhand1) and the record
   reader (chgen1): cursor_init, cursor_shutdown, cursor_poll_buttons, cursor_flip_page, cursor_flip_page_copy,
   cursor_flip_page_copy_rect, cursor_copy_rect, cursor_sync_pages, mouse_install_handler.  Unmodified object
   build/CODE1/cc/M150C0.OBJ (cursor_show / cursor_hide / cursor_get_state are real, same object), generated stubs for the
   rest, with these callees as driver-side fakes that LOG their arguments: pf_mouse_present, pf_mouse_set_range_y / _x,
   pf_mouse_set_pos, pf_mouse_read_status, res_get, gfx_set_clip, pf_mouse_reset, sys_poll_quit, gfx_set_show_page, pagestack_push /
   pop, pf_video_copy_page / copy_rect, gfx_get_block (stamps the save-under buffer), gfx_put_block (logs the CRC of the
   buffer it gets), and the C library's int386x (logs the registers of the int 33h call; the stub address itself is not printed).
   Per case: the ordered call log, the cursor state, a CRC of both save-under buffers, and "nothing else changed" (the
   module's data and bss outside the cursor objects).
   Note: cursor_flip_page (old-style definition, FUN_000153e4) is missing from docs/refactor/functions.csv, so it can not be
   declared in covers: it is exercised here all the same. */
#include <stdio.h>
#include <string.h>
#include <i86.h>
#include "t.h"
#include "tlib.h"
/* covers: cursor_init cursor_shutdown cursor_poll_buttons cursor_flip_page_copy cursor_flip_page_copy_rect cursor_copy_rect cursor_sync_pages mouse_install_handler */
extern void cursor_init(void), cursor_shutdown(void), cursor_flip_page(), cursor_flip_page_copy(int pg),
            cursor_flip_page_copy_rect(int pg, int x, int y, int w, int h), cursor_copy_rect(int pg, int x, int y, int w, int h),
            cursor_sync_pages(void), mouse_install_handler(int m);
extern int cursor_poll_buttons(void);
extern short g_cursor_draw_depth, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;
extern int g_cursor_busy, g_cursor_res_base;
struct MCUR { short shape, y, x, on; char img[522]; };
struct MSAVE { unsigned char pg; unsigned char buf[2][0x400]; };
extern struct MCUR g_cursor;
extern struct MSAVE g_cursor_save;
extern union REGS g_mouse_regs_in, g_mouse_regs_out; extern struct SREGS g_mouse_sregs;
#pragma pack(1)
struct VM { unsigned char mode, a, b; short cols, rows, c, d, e; unsigned char f[4]; unsigned char draw_page, show_page; };
#pragma pack()
extern struct VM g_vmode;

static char log_[1200]; static int present, stamp, intcalls; static short status[4]; static unsigned char cursor_img[0x20a];
#define LOG1(s) (log_[0] && strlen(log_) < 1000 ? strcat(log_, " ") : 0, strcat(log_, s))
static void lg(const char *fmt, int a, int b, int c, int d, int e, int f, int g)
{
    char t[100]; sprintf(t, fmt, a, b, c, d, e, f, g); if (strlen(log_) < 1000) { if (log_[0]) strcat(log_, " "); strcat(log_, t); }
}
short pf_mouse_present(void) { lg("present=%d", present, 0, 0, 0, 0, 0, 0); return (short)present; }
void pf_mouse_set_range_y(int a, int b) { lg("rangey(%d,%d)", a, b, 0, 0, 0, 0, 0); }
void pf_mouse_set_range_x(int a, int b) { lg("rangex(%d,%d)", a, b, 0, 0, 0, 0, 0); }
void pf_mouse_set_pos(int a, int b) { lg("pos(%d,%d)", a, b, 0, 0, 0, 0, 0); }
short *pf_mouse_read_status(void) { lg("status", 0, 0, 0, 0, 0, 0, 0); return (short *)status; }
void *res_get(int a, int b) { lg("res_get(%x,%d)", a, b, 0, 0, 0, 0, 0); return cursor_img; }
void gfx_set_clip(int a, int b, int c, int d) { lg("clip(%d,%d,%d,%d)", a, b, c, d, 0, 0, 0); }
void pf_mouse_reset(void) { lg("mouse_reset", 0, 0, 0, 0, 0, 0, 0); }
void sys_poll_quit(void) { lg("poll_quit", 0, 0, 0, 0, 0, 0, 0); }
void gfx_set_show_page(int pg) { lg("show_page(%d)", pg, 0, 0, 0, 0, 0, 0); }
void pagestack_push(int pg) { lg("push(%d)", pg, 0, 0, 0, 0, 0, 0); }
void pagestack_pop(void) { lg("pop", 0, 0, 0, 0, 0, 0, 0); }
void pf_video_copy_page(int pg) { lg("copy_page(%d)", pg, 0, 0, 0, 0, 0, 0); }
void pf_video_copy_rect(int a, int b, int c, int d, int e, int f, int g) { lg("copy_rect(%d,%d,%d,%d,%d,%d,%d)", a, b, c, d, e, f, g); }
void gfx_get_block(unsigned char *buf, int x, int y, int w, int h)
{
    lg("get_block(pg%d,%d,%d,%d,%d)", (int)(buf - &g_cursor_save.buf[0][0]) / 0x400, x, y, w, h, 0, 0); memset(buf, 0xa0 + ++stamp, 0x200);
}
void gfx_put_block(unsigned char *buf, int x, int y, int w, int h)
{
    lg("put_block(pg%d,%d,%d,%d,%d) crc=", (int)(buf - &g_cursor_save.buf[0][0]) / 0x400, x, y, w, h, 0, 0);
    { char t[24]; sprintf(t, "%08lx", t_crc(0, buf, 0x200)); strcat(log_, t); }
}
void gfx_draw_image_clipped(int k, int x, int y, void *img) { lg("draw_image(%d,%d,%d,img=%d)", k, x, y, (int)(t_crc(0, img, 0x20a) & 0xffff), 0, 0, 0); }
int int386x(int n, T_REGS_IN *in, union REGS *out, struct SREGS *sr)
{
    intcalls++; lg("int386x(%x) ax=%x cx=%x es_set=%d", n, in->w.ax, in->w.cx, in->x.edx != 0 && sr->es != 0, 0, 0, 0); return 0;
}

static unsigned char *blo, *bhi;
static unsigned long snap(void)
{
    t_span ex[10]; int n = 0;
    ex[n].p = &g_cursor; ex[n++].n = sizeof g_cursor; ex[n].p = &g_cursor_save; ex[n++].n = sizeof g_cursor_save;
    ex[n].p = &g_cursor_draw_depth; ex[n++].n = 2; ex[n].p = &g_cursor_drawn_x; ex[n++].n = 2; ex[n].p = &g_cursor_drawn_y; ex[n++].n = 2;
    ex[n].p = &g_cursor_drawn_buttons; ex[n++].n = 2; ex[n].p = &g_mouse_regs_in; ex[n++].n = sizeof g_mouse_regs_in; ex[n].p = &g_mouse_regs_out; ex[n++].n = sizeof g_mouse_regs_out; ex[n].p = &g_mouse_sregs; ex[n++].n = sizeof g_mouse_sregs;
    return t_crc_except(blo, bhi, ex, n);
}
static void setup(int on, int depth, int pg, int busy, int x, int y)
{
    int i;
    t_fill(blo, bhi, 0x5a);
    g_cursor.on = (short)on; g_cursor.x = (short)x; g_cursor.y = (short)y; g_cursor.shape = 3; memset(g_cursor.img, 0x33, sizeof g_cursor.img);
    g_cursor_draw_depth = (short)depth; g_cursor_drawn_x = 11; g_cursor_drawn_y = 22; g_cursor_drawn_buttons = 5;
    g_cursor_save.pg = (unsigned char)pg; for (i = 0; i < 0x800; i++) ((unsigned char *)g_cursor_save.buf)[i] = (unsigned char)(i * 7 + 1 + (i >> 10) * 0x55);
    g_cursor_busy = busy; log_[0] = 0; stamp = 0;
}
static int bad;
static void report(const char *name, unsigned long before, int ret)
{
    unsigned long after = snap(); if (after != before) bad++;
    t_line("%s ret=%d on=%d depth=%d busy=%d pg=%d drawn=%d,%d,%d cur=%d,%d,%d img=%08lx save=%08lx,%08lx elsewhere=%s | %s", name, ret, g_cursor.on, g_cursor_draw_depth,
           g_cursor_busy, g_cursor_save.pg, g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons, g_cursor.x, g_cursor.y, g_cursor.shape,
           t_crc(0, g_cursor.img, sizeof g_cursor.img), t_crc(0, g_cursor_save.buf[0], 0x400), t_crc(0, g_cursor_save.buf[1], 0x400),
           after == before ? "same" : "CHANGED", log_);
}

int main(void)
{
    int on, depth, pg, i, j, x, y; unsigned long before; char nm[60];
    t_check("region m150c0.bss known", t_region("m150c0.bss", &blo, &bhi), 1);
    for (i = 0; i < (int)sizeof cursor_img; i++) cursor_img[i] = (unsigned char)(i ^ 0x6d);
    g_cursor_res_base = 0x100;

    /* cursor_init: no mouse / mouse; status words 2 (y) and 3 (x); both show pages; the busy flag is not touched */
    for (on = 0; on < 3; on++) for (pg = 0; pg < 2; pg++) {
        static const int pres[] = { 0, 1, 5 };
        present = pres[on]; status[2] = 77 + pg; status[3] = 123 - pg; g_vmode.show_page = (unsigned char)pg; intcalls = 0;
        setup(7, 4, 0, 1, 1, 2); before = snap(); cursor_init();
        sprintf(nm, "init.mouse%d.page%d", pres[on], pg); report(nm, before, intcalls);
    }
    /* mouse_install_handler: register arguments of the int 33h call */
    { static const int ms[] = { 0, 0xffff, 0x1f, -1 };
      for (i = 0; i < 4; i++) { setup(1, 0, 0, 0, 0, 0); g_mouse_sregs.es = 0; g_mouse_regs_in.x.edx = 0; before = snap(); mouse_install_handler(ms[i]);
        sprintf(nm, "install.%d", ms[i]); report(nm, before, g_mouse_regs_in.w.ax); } }
    /* cursor_shutdown: cursor present or not, drawn depth 0 / 1 / 2 */
    for (on = 0; on < 2; on++) for (depth = 0; depth < 3; depth++) {
        setup(on, depth, 1, 0, 40, 50); before = snap(); cursor_shutdown(); sprintf(nm, "shutdown.on%d.depth%d", on, depth); report(nm, before, 0);
    }
    /* cursor_poll_buttons */
    { static const int sv[] = { 0, 1, 2, 3, -1 };
      for (on = 0; on < 2; on++) for (i = 0; i < 5; i++) {
        setup(on, 1, 0, 0, 0, 0); status[0] = sv[i]; before = snap(); j = cursor_poll_buttons(); sprintf(nm, "poll.on%d.btn%d", on, sv[i]); report(nm, before, j); } }
    /* the page flips and the sync: cursor off / on, shown or not, both pages, busy */
    for (on = 0; on < 2; on++) for (pg = 0; pg < 2; pg++) for (depth = 0; depth < 3; depth += 2) {
        g_vmode.show_page = (unsigned char)(pg ^ 1);
        setup(on, depth, pg ^ 1, 0, 30 + pg, 40); before = snap(); cursor_flip_page(pg); sprintf(nm, "flip.on%d.pg%d.depth%d", on, pg, depth); report(nm, before, 0);
        setup(on, depth, pg ^ 1, 0, 30 + pg, 40); before = snap(); cursor_flip_page_copy(pg); sprintf(nm, "flipcopy.on%d.pg%d.depth%d", on, pg, depth); report(nm, before, 0);
        setup(on, depth, pg ^ 1, 0, 30 + pg, 40); before = snap(); cursor_flip_page_copy_rect(pg, 5 + pg, 6, 70, 80); sprintf(nm, "fliprect.on%d.pg%d.depth%d", on, pg, depth); report(nm, before, 0);
        g_vmode.show_page = (unsigned char)pg;
        setup(on, depth, pg ^ 1, 0, 30, 40); before = snap(); cursor_sync_pages(); sprintf(nm, "sync.on%d.show%d.depth%d", on, pg, depth); report(nm, before, 0);
    }
    /* cursor_copy_rect: the cursor image (32 x 16 at the drawn position 11,22) against the rectangle: every side of the
       overlap test at its boundary, both pages */
    { static const int rx[] = { 100, 43, 44, -30, -29, -28 }, ry[] = { 100, 38, 39, -10, -9, -8 };
      for (pg = 0; pg < 2; pg++) for (i = 0; i < 6; i++) for (j = 0; j < 6; j++) {
        x = rx[i]; y = ry[j];
        setup(1, 1, pg ^ 1, 0, 11, 22); before = snap(); cursor_copy_rect(pg, x, y, 30, 10); sprintf(nm, "copyrect.pg%d.x%d.y%d", pg, x, y); report(nm, before, 0); }
      setup(0, 1, 0, 0, 11, 22); before = snap(); cursor_copy_rect(1, 5, 5, 10, 10); report("copyrect.off", before, 0);
      setup(1, 2, 0, 1, 11, 22); before = snap(); cursor_copy_rect(0, 12, 23, 10, 10); report("copyrect.busyin.depth2", before, 0); }
    t_check("property failures", bad, 0);
    return t_done();
}
