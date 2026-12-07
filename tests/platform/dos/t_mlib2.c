/* TWIN TEST (one executable, several parts: the CODE.1 test session of the runner has room for about twelve
   tests, so related parts share a program).  Pixel blocks of a39922 and the mouse wrappers of m43aa0.
   --   [spr]  pixel-block routines of the assembler module a39922 (CODE.1: a19ca0) that work on plain memory:
   pf_video_sprite_data_size (size arithmetic), pf_video_sprite_store_chunky (spread one row of w bytes into 4 interleaved planes of an image
   block), pf_video_sprite_mirror and pf_video_sprite_flip (in-place re-ordering of block i of an image, called per block by
   gfx_mirror_picture / gfx_flip_picture).  Image header as used by the callers: word 0 = bytes per block, word 1 = block count,
   word 2 = width, byte 6 = height / 8, byte 7 bit 7 = a key byte precedes the pixels; the pixels start at +8.
   The module's other functions drive the VGA ports (class 4) and are not called; its data imports are stubs.
   Each case: image filled from a seeded generator, the function applied, CRC of the whole buffer; the bytes
   after the three blocks must be unchanged (property, column beyond=).
   --   [mmouse]  the mouse driver wrappers of m43aa0 (CODE.1: m1cef0), unmodified objects: set position
   pf_mouse_set_pos, read status pf_mouse_read_status, x / y range pf_mouse_set_range_x / pf_mouse_set_range_y, wait for release mouse_wait_release,
   wait for click or key mouse_wait_click_or_key.  The presence flag is the callee pf_mouse_present (faked: returns a variable);
   the other callees are faked and counted (idle hook sys_idle, key helpers pf_key_pending / 40aec / 40b1c / 40b2c).
   With "no mouse" the interrupt 33h is never issued.  With a mouse the calls go to DOSBox-X's own mouse driver:
   only the data the wrappers store is recorded, never a position that depends on the host.
*/
#include <stdio.h>
#include <string.h>
#include "t.h"

/* covers: pf_video_sprite_data_size pf_video_sprite_store_chunky pf_video_sprite_mirror pf_video_sprite_flip */
extern unsigned pf_video_sprite_data_size(unsigned, unsigned, unsigned, unsigned, unsigned);
extern void pf_video_sprite_store_chunky(unsigned row, unsigned w, unsigned char *src, unsigned char *img, unsigned key);
extern void pf_video_sprite_mirror(unsigned blk, unsigned char *img);
extern void pf_video_sprite_flip(unsigned blk, unsigned char *img);
#define GUARD 512
static unsigned char buf[8 + 4 * 400 + GUARD + 64];

static void mk(unsigned w, unsigned hb, unsigned key, unsigned n, unsigned long seed, unsigned *stride)
{
    unsigned i, s = w * hb * 8 + (key ? 1 : 0);
    t_seed(seed); memset(buf, 0, sizeof buf);
    for (i = 0; i < sizeof buf; i++) buf[i] = (unsigned char)t_rand_n(256);
    buf[0] = (unsigned char)s; buf[1] = (unsigned char)(s >> 8); buf[2] = (unsigned char)n; buf[3] = 0;
    buf[4] = (unsigned char)w; buf[5] = 0; buf[6] = (unsigned char)hb; buf[7] = (unsigned char)(key ? 0x80 : 0x00);
    *stride = s;
}

static void part_spr(void)
{
    static const unsigned ws[] = { 2, 4, 6, 8, 12 }, hbs[] = { 1, 2, 3 };
    unsigned iw, ih, key, blk, stride, a, b, c, d; unsigned char src[64], save[sizeof buf]; unsigned k; int bad = 0; unsigned long crc;
    t_stub_counting = 1;
    t_line("== spr");
    /* pf_video_sprite_data_size */
    for (a = 0; a < 5; a++) for (b = 0; b < 4; b++) for (c = 0; c < 4; c++) {
        static const unsigned va[] = { 0, 1, 7, 320, 65535 };
        crc = 0;
        for (d = 0; d < 3; d++) { static const unsigned k5[] = { 0, 0xfe, 0xff }; crc = t_crc_long(crc, (long)pf_video_sprite_data_size(va[a], b * 3 + 1, c * 5, 9, k5[d])); }
        t_line("size.%u.%u.%u crc=%08lx first=%lu", a, b, c, crc, (unsigned long)pf_video_sprite_data_size(va[a], b * 3 + 1, c * 5, 9, 0));
    }
    /* pf_video_sprite_store_chunky: row spreading */
    for (iw = 0; iw < 5; iw++) for (key = 0; key < 2; key++) for (blk = 0; blk < 3; blk++) {
        unsigned w = ws[iw] * 4;
        mk(ws[iw], 1, key, 3, 1000 + iw * 10 + key, &stride);
        buf[0] = (unsigned char)(w + 1); buf[1] = 0;                  /* block = one row of w bytes (+ key) */
        for (k = 0; k < 64; k++) src[k] = (unsigned char)(0x10 + k);
        memcpy(save, buf, sizeof buf);
        pf_video_sprite_store_chunky(blk, w, src, buf, key ? 0x55 : 0xff);
        for (k = 0, a = 0; k < sizeof buf; k++) if (buf[k] != save[k]) a++;
        t_line("spread.w%u.k%u.r%u changed=%u crc=%08lx", w, key, blk, a, t_crc(0, buf, sizeof buf));
    }
    for (ih = 0; ih < 3; ih++) for (iw = 0; iw < 5; iw++) for (key = 0; key < 2; key++) for (blk = 0; blk < 3; blk++) {
        mk(ws[iw], hbs[ih], key, 3, 5000 + ih * 100 + iw * 10 + key, &stride);
        memcpy(save, buf, sizeof buf);
        pf_video_sprite_mirror(blk, buf);
        for (k = 0, a = 0, d = 0; k < sizeof buf; k++) if (buf[k] != save[k]) { a++; if (k >= 8 + 3 * stride) d++; }
        bad += d; t_line("flip1.w%u.hb%u.k%u.b%u stride=%u changed=%u beyond=%u crc=%08lx", ws[iw], hbs[ih], key, blk, stride, a, d, t_crc(0, buf, sizeof buf));
        memcpy(buf, save, sizeof buf);
        pf_video_sprite_flip(blk, buf);
        for (k = 0, a = 0, d = 0; k < sizeof buf; k++) if (buf[k] != save[k]) { a++; if (k >= 8 + 3 * stride) d++; }
        bad += d; t_line("flip2.w%u.hb%u.k%u.b%u stride=%u changed=%u beyond=%u crc=%08lx", ws[iw], hbs[ih], key, blk, stride, a, d, t_crc(0, buf, sizeof buf));
    }
    t_check("bytes written beyond the 3 blocks", bad, 0);
    return;
}


/* covers: pf_mouse_set_pos pf_mouse_read_status pf_mouse_set_range_x pf_mouse_set_range_y mouse_wait_release mouse_wait_click_or_key */
extern void pf_mouse_set_pos(int, int), pf_mouse_set_range_x(int, int), pf_mouse_set_range_y(int, int), mouse_wait_release(void), mouse_wait_click_or_key(void);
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
static int present, idle, k_ad8, k_aec, k_b1c, k_b2c, ad8_ret;
int pf_mouse_present(void) { return present; }
void sys_idle(void) { idle++; }
int pf_key_pending(void) { k_ad8++; return ad8_ret; }
int pf_key_wait(void) { k_aec++; return 0; }
void pf_key_clear_held(void) { k_b1c++; }
void pf_key_restore_last(void) { k_b2c++; }

static void part_mmouse(void)
{
    short *p;
    t_stub_counting = 1;
    t_line("== mmouse");
    g_mouse_status_buttons = 11; g_mouse_status_col = 22; g_mouse_status_row = 33;
    present = 0;
    pf_mouse_set_pos(10, 20); pf_mouse_set_range_x(0, 639); pf_mouse_set_range_y(0, 399);
    p = pf_mouse_read_status();
    t_line("nomouse: ret=%s data=%d,%d,%d", p == &g_mouse_status_buttons ? "&buttons" : "OTHER", p[0], g_mouse_status_col, g_mouse_status_row);
    mouse_wait_release(); t_line("nomouse release: idle=%d", idle);
    mouse_wait_click_or_key(); t_line("nomouse click-or-key: idle=%d key-wait=%d b1c=%d b2c=%d ad8=%d", idle, k_aec, k_b1c, k_b2c, k_ad8);
    present = 1; idle = 0;
    pf_mouse_set_pos(100, 50); pf_mouse_set_range_x(0, 639); pf_mouse_set_range_y(0, 399);
    p = pf_mouse_read_status();
    t_line("mouse: ret=%s buttons=%d", p == &g_mouse_status_buttons ? "&buttons" : "OTHER", p[0]);
    mouse_wait_release(); t_line("mouse release: idle=%d", idle);
    ad8_ret = 1; k_b1c = k_b2c = 0; mouse_wait_click_or_key(); t_line("mouse + key: b1c=%d b2c=%d", k_b1c, k_b2c);
    t_line("stubs hit total=%d", t_stub_report());
    return;
}

int main(void)
{
    part_spr();
    part_mmouse();
    return t_done();
}
