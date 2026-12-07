/* TWIN TEST: the driver calls of the mouse module m43aa0 (CODE.1: m1cef0) that go to interrupt 33h by an inline `int 33h`:
   pf_mouse_set_pos (function 4), pf_mouse_read_status (function 3), pf_mouse_set_range_x (function 7), pf_mouse_set_range_y
   (function 8).  mlib2 calls them against DOSBox-X's own driver and can record nothing that depends on the host; here the
   driver is the test's own real-mode interrupt 33h handler (as in mouse3: 8086 code in a DOS memory block, vector set through
   DPMI 0201h, restored at the end), which stores the registers it is called with (ax, cx, dx; a call counter) and answers
   function 3 with three words the case sets (bx = buttons, cx = x, dx = y).  So the test sees which function was asked, with
   which values in which registers, how often - and what the wrapper makes of the answer.
   bx is not recorded: the original CODE.1 calls leave it as the caller had it.  cx / dx are recorded only where the function
   loads them (4, 7, 8).  The presence flag is the callee pf_mouse_present (faked: a variable).
   Cases: nomouse.* - no call reaches the driver, the status words keep their values; pos.* - row in dx, column * 2 in cx (the
   low words of the arguments: pos.wide, pos.neg); xr.* / yr.* - lo in cx, hi in dx; st.* - buttons, row = y, column = x / 2 as a
   signed 16-bit shift (st.neg: x = 8003h -> -16383; st.odd: x = 639 -> 319; st.zero), result = address of the button word.
   covers: pf_mouse_set_pos pf_mouse_read_status pf_mouse_set_range_x pf_mouse_set_range_y */
/* branch-review: pf_mouse_set_pos (4.X5)
 *   source: src/platform/dos/mouse.c at phase3 (CODE.1 and CODE.2); case ids of tests/expected/code1/mouse4.txt and code2/mouse4.txt
 *   if#1    pf_mouse_present(): taken pos.plain pos.zero pos.wide pos.neg pos.max pos.flag5 (calls=1); not taken pos.nomouse (calls=0)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 *   device: one driver call, int 33h function 4 with dx = row, cx = column * 2 (the low words: pos.wide, pos.neg).  CODE.1
 *           reads the two arguments from the frame by byte-coded instructions inside the pragma; the change may pass them in
 *           the registers instead (as CODE.2's pragma does already): the same call, the same values in ax, cx, dx (the lines'
 *           ax= cx= dx=).  bx is not loaded by the original CODE.1 call and not looked at by function 4
 *   4.X5: today's code: mutate-branches: 1 of 1 killed (CONFIG=modular) - CODE.1 only: ms_setpos(row, col) with parm [edx] [ecx]
 *   5.J: today's code: mutate-branches: 1 of 1 killed (CONFIG=modular) - the mouse words are members of one object, g_mouse_driver: the same bytes, relocations to the members
 */
/* branch-review: pf_mouse_read_status (4.X5)
 *   source: src/platform/dos/mouse.c at phase3 (CODE.1 and CODE.2); case ids of tests/expected/code1/mouse4.txt and code2/mouse4.txt
 *   if#1    pf_mouse_present(): taken st.plain st.odd st.neg st.zero st.one st.flag5 (calls=1 ax=0003); not taken st.nomouse
 *           st.nomouse2 (calls=0, the three status words keep 11, 22, 33)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 *   device: one driver call, int 33h function 3; its results bx (buttons), cx (x), dx (y) are 16-bit values.  The original
 *           moves them to three frame slots by byte-coded instructions and reads the slots back as shorts (the upper halves
 *           of the slots are never used: st.neg); the change may store them through a pointer handed to the pragma in a
 *           register the driver call does not touch.  The same one call, nothing before it; the stores to
 *           g_mouse_status_buttons / _row / _col follow it (buttons= row= col=; the column an arithmetic shift of the signed
 *           16-bit x: st.neg, st.odd)
 *   4.X5: today's code: mutate-branches: 1 of 1 killed (CONFIG=modular) - ms_status(&status): the three words stored through
 *           esi into a struct of three shorts; the stores to the status objects in the order buttons, row, column as before
 *   5.J: today's code: mutate-branches: 1 of 1 killed (CONFIG=modular) - the mouse words are members of one object, g_mouse_driver: the same bytes, relocations to the members
 */
/* branch-review: pf_mouse_set_range_x (4.X5)
 *   source: src/platform/dos/mouse.c at phase3 (CODE.1 and CODE.2); case ids of tests/expected/code1/mouse4.txt and code2/mouse4.txt
 *   if#1    pf_mouse_present(): taken xr.full xr.part xr.wide xr.flag5 (calls=1 ax=0007); not taken xr.nomouse (calls=0)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 *   device: one driver call, int 33h function 7 with cx = lo, dx = hi (cx= dx=); CODE.1 reads them from the frame inside the
 *           pragma, the change may pass them in the registers (CODE.2's form): the same call with the same values
 *   4.X5: today's code: mutate-branches: 1 of 1 killed (CONFIG=modular) - CODE.1 only: ms_xrange(lo, hi) with parm [ecx] [edx]
 *   5.J: today's code: mutate-branches: 1 of 1 killed (CONFIG=modular) - the mouse words are members of one object, g_mouse_driver: the same bytes, relocations to the members
 */
/* branch-review: pf_mouse_set_range_y (4.X5)
 *   source: src/platform/dos/mouse.c at phase3 (CODE.1 and CODE.2); case ids of tests/expected/code1/mouse4.txt and code2/mouse4.txt
 *   if#1    pf_mouse_present(): taken yr.full yr.part yr.wide yr.flag5 (calls=1 ax=0008); not taken yr.nomouse (calls=0)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 *   device: one driver call, int 33h function 8 with cx = lo, dx = hi (cx= dx=); as pf_mouse_set_range_x
 *   4.X5: today's code: mutate-branches: 1 of 1 killed (CONFIG=modular) - CODE.1 only: ms_yrange(lo, hi) with parm [ecx] [edx]
 *   5.J: today's code: mutate-branches: 1 of 1 killed (CONFIG=modular) - the mouse words are members of one object, g_mouse_driver: the same bytes, relocations to the members
 */
#include <stdio.h>
#include <string.h>
#include <i86.h>
#include "t.h"

extern void pf_mouse_set_pos(int, int), pf_mouse_set_range_x(int, int), pf_mouse_set_range_y(int, int);
extern short *pf_mouse_read_status(void);
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)
/* lane 5.J: the seven words of the mouse driver record are one object, struct mouse_record g_mouse_driver
   (include/c1state.h / c2state.h, defined in src/platform/dos/mouse_data.c, whose object this test links) */
struct mouse_record { short present, button_count, swift, buttons, unused, col, row; };
extern struct mouse_record g_mouse_driver;
#define g_mouse_status_buttons g_mouse_driver.buttons
#define g_mouse_status_col g_mouse_driver.col
#define g_mouse_status_row g_mouse_driver.row
#else
extern short g_mouse_status_buttons, g_mouse_status_col, g_mouse_status_row;
#endif
static int present;
int pf_mouse_present(void) { return present; }

/* real-mode handler: data words at +0 ax, +2 (unused), +4 cx, +6 dx as called, +8 call count, +0ah / +0ch / +0eh the answer of
   function 3 (bx, cx, dx); code at +0x10 */
static const unsigned char code[] = {
    0x2e, 0xa3, 0x00, 0x00,           /* mov cs:[0],ax */
    0x2e, 0x89, 0x0e, 0x04, 0x00,     /* mov cs:[4],cx */
    0x2e, 0x89, 0x16, 0x06, 0x00,     /* mov cs:[6],dx */
    0x2e, 0xff, 0x06, 0x08, 0x00,     /* inc word ptr cs:[8] */
    0x3d, 0x03, 0x00,                 /* cmp ax,3 */
    0x75, 0x0f,                       /* jne L1 */
    0x2e, 0x8b, 0x1e, 0x0a, 0x00,     /* mov bx,cs:[0ah] */
    0x2e, 0x8b, 0x0e, 0x0c, 0x00,     /* mov cx,cs:[0ch] */
    0x2e, 0x8b, 0x16, 0x0e, 0x00,     /* mov dx,cs:[0eh] */
    0xcf                              /* L1: iret */
};
static unsigned char *blk; static int blk_seg, blk_sel; static unsigned old_seg, old_off;
#define W(k) (*(unsigned short *)(blk + (k)))

static int dpmi_alloc(int paras, int *seg, int *sel)
{ union REGS in, out; in.x.eax = 0x100; in.x.ebx = paras; int386(0x31, &in, &out); if (out.x.cflag & 1) return 0; *seg = out.w.ax; *sel = out.w.dx; return 1; }
static void dpmi_free(int sel) { union REGS in, out; in.x.eax = 0x101; in.x.edx = sel; int386(0x31, &in, &out); }
static void set_vector(unsigned seg, unsigned off) { union REGS in, out; in.x.eax = 0x201; in.x.ebx = 0x33; in.x.ecx = seg; in.x.edx = off; int386(0x31, &in, &out); }
static void clear(void) { W(0) = 0xeeee; W(4) = 0xeeee; W(6) = 0xeeee; W(8) = 0; }
static void answer(unsigned buttons, unsigned x, unsigned y) { W(0xa) = (unsigned short)buttons; W(0xc) = (unsigned short)x; W(0xe) = (unsigned short)y; }

static void pos(const char *id, int row, int col)
{ clear(); pf_mouse_set_pos(row, col); t_line("pos.%s: calls=%u ax=%04x cx=%04x dx=%04x", id, W(8), W(0), W(4), W(6)); }
static void xr(const char *id, int lo, int hi)
{ clear(); pf_mouse_set_range_x(lo, hi); t_line("xr.%s: calls=%u ax=%04x cx=%04x dx=%04x", id, W(8), W(0), W(4), W(6)); }
static void yr(const char *id, int lo, int hi)
{ clear(); pf_mouse_set_range_y(lo, hi); t_line("yr.%s: calls=%u ax=%04x cx=%04x dx=%04x", id, W(8), W(0), W(4), W(6)); }
static void st(const char *id, unsigned buttons, unsigned x, unsigned y)
{
    short *p;
    clear(); answer(buttons, x, y); g_mouse_status_buttons = 11; g_mouse_status_col = 22; g_mouse_status_row = 33;
    p = pf_mouse_read_status();
    t_line("st.%s: calls=%u ax=%04x ret=%s buttons=%d col=%d row=%d", id, W(8), W(0), p == &g_mouse_status_buttons ? "&buttons" : "OTHER",
           g_mouse_status_buttons, g_mouse_status_col, g_mouse_status_row);
}

int main(void)
{
    union REGS in, out;
    t_stub_counting = 1;
    if (!dpmi_alloc(16, &blk_seg, &blk_sel)) { t_line("no DOS memory"); return t_done(); }
    blk = (unsigned char *)(blk_seg << 4);
    memset(blk, 0, 256); memcpy(blk + 0x10, code, sizeof code);
    in.x.eax = 0x200; in.x.ebx = 0x33; int386(0x31, &in, &out); old_seg = out.w.cx; old_off = out.w.dx;
    set_vector(blk_seg, 0x10);

    present = 0;
    pos("nomouse", 10, 20); xr("nomouse", 0, 639); yr("nomouse", 0, 399); st("nomouse", 7, 100, 50);
    present = 1;
    pos("plain", 100, 50); pos("zero", 0, 0); pos("wide", 0x12345, 0x4321); pos("neg", -2, -3); pos("max", 399, 319);
    xr("full", 0, 639); xr("part", 17, 300); xr("wide", 0x10005, 0x2ffff);
    yr("full", 0, 399); yr("part", 9, 120); yr("wide", 0x10007, 0x2fffe);
    st("plain", 1, 200, 77); st("odd", 2, 639, 399); st("neg", 0xffff, 0x8003, 0x8001); st("zero", 0, 0, 0); st("one", 4, 1, 1);
    present = 0;
    st("nomouse2", 7, 100, 50);
    present = 5;
    st("flag5", 3, 10, 20); pos("flag5", 1, 2); xr("flag5", 3, 4); yr("flag5", 5, 6);
    t_line("stubs hit total=%d", t_stub_report());
    set_vector(old_seg, old_off); dpmi_free(blk_sel);
    return t_done();
}
