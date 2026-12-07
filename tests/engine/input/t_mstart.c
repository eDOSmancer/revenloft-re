/* Class 4 unit test, CODE.1 and CODE.2 (lane 5.H): the cursor's start position read through the REAL mouse status record.
   cursor_init (CODE.1) / mouse_init_cursor (CODE.2) call pf_mouse_read_status and read the address it returns as short[4]:
   [0] buttons, [1] a word nothing writes, [2] column, [3] row - the record is the objects g_mouse_status_buttons, (the
   unnamed word), g_mouse_status_col, g_mouse_status_row as the program lays them out (src/platform/dos/mouse_data.c; the
   test links the real src/platform/dos/mouse.c and lays the record's map range out as in the program: span=).  Lane 4.A1
   removed the second word as an unreferenced filler, which moved [2] / [3] onto the row and the object behind (lane 5.G,
   docs/REFACTOR.md 6.6); the unit tests mou3 / cursor fake pf_mouse_read_status with an array of their own and could not
   see it.  The driver here is the test's own real-mode interrupt 33h handler (as tests/platform/dos/t_mouse4.c: 8086 code in
   a DOS memory block, vector through DPMI 0201h, restored at the end): function 3 answers bx = buttons, cx = x, dx = y; the
   wrapper stores buttons, row = y, column = x / 2.
   Per case: the four words the callers read (p[0..3]) and the start position the init function takes from [3] / [2]
   (CODE.1 g_cursor_drawn_x / _y, CODE.2 g_mouse_cb_row / _col) - the regression gives other values for [2] / [3] and the
   position.  Callees other than the mouse driver functions: driver-side fakes (res_get: a block of known bytes) or
   generated stubs; the event handler install (int 33h function 0Ch, where the build makes it with int386x) reaches the
   test's handler, which answers it without effect.
   covers: cursor_init mouse_init_cursor pf_mouse_read_status */
#include <stdio.h>
#include <string.h>
#include <i86.h>
#include "t.h"

extern short *pf_mouse_read_status(void);
#ifdef TEST_CODE1
extern void cursor_init(void);
extern short g_cursor_drawn_x, g_cursor_drawn_y;
#define INIT() cursor_init()
#define POS_A g_cursor_drawn_x
#define POS_B g_cursor_drawn_y
#else
extern void mouse_init_cursor(void), pointer_register(void);
extern short g_mouse_cb_row, g_mouse_cb_col;
#define INIT() mouse_init_cursor()
#define POS_A g_mouse_cb_row
#define POS_B g_mouse_cb_col
#endif
static int present = 1;
static unsigned char img[0x2000];
#ifdef TEST_CODE1
short pf_mouse_present(void) { return (short)present; }
#else
int pf_mouse_present(void) { return present; }
#endif
void *res_get(int id, int n) { (void)id; (void)n; return img; }
void gfx_set_clip(int a, int b, int c, int d) { (void)a; (void)b; (void)c; (void)d; }

/* real-mode handler (t_mouse4.c's): data words +0 ax, +4 cx, +6 dx as called, +8 call count, +0ah / +0ch / +0eh the answer of
   function 3 (bx, cx, dx); code at +0x10 */
static const unsigned char code[] = {
    0x2e, 0xa3, 0x00, 0x00, 0x2e, 0x89, 0x0e, 0x04, 0x00, 0x2e, 0x89, 0x16, 0x06, 0x00, 0x2e, 0xff, 0x06, 0x08, 0x00,
    0x3d, 0x03, 0x00, 0x75, 0x0f, 0x2e, 0x8b, 0x1e, 0x0a, 0x00, 0x2e, 0x8b, 0x0e, 0x0c, 0x00, 0x2e, 0x8b, 0x16, 0x0e, 0x00, 0xcf
};
static unsigned char *blk; static int blk_seg, blk_sel; static unsigned old_seg, old_off;
#define W(k) (*(unsigned short *)(blk + (k)))
static void set_vector(unsigned seg, unsigned off) { union REGS in, out; in.x.eax = 0x201; in.x.ebx = 0x33; in.x.ecx = seg; in.x.edx = off; int386(0x31, &in, &out); }

static void one(const char *id, unsigned buttons, unsigned x, unsigned y)
{
    short *p;
    W(0xa) = (unsigned short)buttons; W(0xc) = (unsigned short)x; W(0xe) = (unsigned short)y;
    p = pf_mouse_read_status();
    t_line("read.%s: p[0]=%d p[2]=%d p[3]=%d", id, p[0], p[2], p[3]);
    POS_A = -7; POS_B = -7;
    INIT();
    t_line("init.%s: start %d %d", id, POS_A, POS_B);
}

int main(void)
{
    union REGS in, out; int i;
    t_stub_counting = 1;
#ifndef TEST_CODE1
#ifdef TEST_MODULAR
    pointer_register();
#endif
#endif
    for (i = 0; i < (int)sizeof img; i++) img[i] = (unsigned char)(i * 3 + 1);
    in.x.eax = 0x100; in.x.ebx = 16; int386(0x31, &in, &out);
    if (out.x.cflag & 1) { t_line("no DOS memory"); return t_done(); }
    blk_seg = out.w.ax; blk_sel = out.w.dx; blk = (unsigned char *)(blk_seg << 4);
    memset(blk, 0, 256); memcpy(blk + 0x10, code, sizeof code);
    in.x.eax = 0x200; in.x.ebx = 0x33; int386(0x31, &in, &out); old_seg = out.w.cx; old_off = out.w.dx;
    set_vector(blk_seg, 0x10);
    one("centre", 0, 320, 100);
    one("corner", 1, 2 * 301, 187);
    one("origin", 2, 0, 0);
    set_vector(old_seg, old_off);
    in.x.eax = 0x101; in.x.edx = blk_sel; int386(0x31, &in, &out);
    return t_done();
}
