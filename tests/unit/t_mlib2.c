/* TWIN TEST (one executable, several parts: the CODE.1 test session of the runner has room for about twelve
   tests, so related parts share a program).  Pixel blocks of a39922 and the mouse wrappers of m43aa0.
   --   [spr]  pixel-block routines of the assembler module a39922 (CODE.1: a19ca0) that work on plain memory:
   FUN_0003a1e8 (size arithmetic), FUN_0003a20c (spread one row of w bytes into 4 interleaved planes of an image
   block), FUN_0003a258 and FUN_0003a308 (in-place re-ordering of block i of an image, called per block by
   FUN_0003e538 / FUN_0003e564).  Image header as used by the callers: word 0 = bytes per block, word 1 = block count,
   word 2 = width, byte 6 = height / 8, byte 7 bit 7 = a key byte precedes the pixels; the pixels start at +8.
   The module's other functions drive the VGA ports (class 4) and are not called; its data imports are stubs.
   Each case: image filled from a seeded generator, the function applied, CRC of the whole buffer; the bytes
   after the three blocks must be unchanged (property, column beyond=).
   --   [mmouse]  the mouse driver wrappers of m43aa0 (CODE.1: m1cef0), unmodified objects: set position
   FUN_00043c90, read status FUN_00043cb0, x / y range FUN_00043d18 / FUN_00043d38, wait for release FUN_00043d58,
   wait for click or key FUN_00043d78.  The presence flag is the callee FUN_0003e340 (faked: returns a variable);
   the other callees are faked and counted (idle hook FUN_0003e758, key helpers FUN_00040ad8 / 40aec / 40b1c / 40b2c).
   With "no mouse" the interrupt 33h is never issued.  With a mouse the calls go to DOSBox-X's own mouse driver:
   only the data the wrappers store is recorded, never a position that depends on the host.
*/
#include <stdio.h>
#include <string.h>
#include "t.h"

/* covers: FUN_0003a1e8 FUN_0003a20c FUN_0003a258 FUN_0003a308 */
extern unsigned FUN_0003a1e8(unsigned, unsigned, unsigned, unsigned, unsigned);
extern void FUN_0003a20c(unsigned row, unsigned w, unsigned char *src, unsigned char *img, unsigned key);
extern void FUN_0003a258(unsigned blk, unsigned char *img);
extern void FUN_0003a308(unsigned blk, unsigned char *img);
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
    /* FUN_0003a1e8 */
    for (a = 0; a < 5; a++) for (b = 0; b < 4; b++) for (c = 0; c < 4; c++) {
        static const unsigned va[] = { 0, 1, 7, 320, 65535 };
        crc = 0;
        for (d = 0; d < 3; d++) { static const unsigned k5[] = { 0, 0xfe, 0xff }; crc = t_crc_long(crc, (long)FUN_0003a1e8(va[a], b * 3 + 1, c * 5, 9, k5[d])); }
        t_line("size.%u.%u.%u crc=%08lx first=%lu", a, b, c, crc, (unsigned long)FUN_0003a1e8(va[a], b * 3 + 1, c * 5, 9, 0));
    }
    /* FUN_0003a20c: row spreading */
    for (iw = 0; iw < 5; iw++) for (key = 0; key < 2; key++) for (blk = 0; blk < 3; blk++) {
        unsigned w = ws[iw] * 4;
        mk(ws[iw], 1, key, 3, 1000 + iw * 10 + key, &stride);
        buf[0] = (unsigned char)(w + 1); buf[1] = 0;                  /* block = one row of w bytes (+ key) */
        for (k = 0; k < 64; k++) src[k] = (unsigned char)(0x10 + k);
        memcpy(save, buf, sizeof buf);
        FUN_0003a20c(blk, w, src, buf, key ? 0x55 : 0xff);
        for (k = 0, a = 0; k < sizeof buf; k++) if (buf[k] != save[k]) a++;
        t_line("spread.w%u.k%u.r%u changed=%u crc=%08lx", w, key, blk, a, t_crc(0, buf, sizeof buf));
    }
    for (ih = 0; ih < 3; ih++) for (iw = 0; iw < 5; iw++) for (key = 0; key < 2; key++) for (blk = 0; blk < 3; blk++) {
        mk(ws[iw], hbs[ih], key, 3, 5000 + ih * 100 + iw * 10 + key, &stride);
        memcpy(save, buf, sizeof buf);
        FUN_0003a258(blk, buf);
        for (k = 0, a = 0, d = 0; k < sizeof buf; k++) if (buf[k] != save[k]) { a++; if (k >= 8 + 3 * stride) d++; }
        bad += d; t_line("flip1.w%u.hb%u.k%u.b%u stride=%u changed=%u beyond=%u crc=%08lx", ws[iw], hbs[ih], key, blk, stride, a, d, t_crc(0, buf, sizeof buf));
        memcpy(buf, save, sizeof buf);
        FUN_0003a308(blk, buf);
        for (k = 0, a = 0, d = 0; k < sizeof buf; k++) if (buf[k] != save[k]) { a++; if (k >= 8 + 3 * stride) d++; }
        bad += d; t_line("flip2.w%u.hb%u.k%u.b%u stride=%u changed=%u beyond=%u crc=%08lx", ws[iw], hbs[ih], key, blk, stride, a, d, t_crc(0, buf, sizeof buf));
    }
    t_check("bytes written beyond the 3 blocks", bad, 0);
    return;
}


/* covers: FUN_00043c90 FUN_00043cb0 FUN_00043d18 FUN_00043d38 FUN_00043d58 FUN_00043d78 */
extern void FUN_00043c90(int, int), FUN_00043d18(int, int), FUN_00043d38(int, int), FUN_00043d58(void), FUN_00043d78(void);
extern short *FUN_00043cb0(void);
extern short B0007b7a8_b6, B0007b7ac_kp, B0007b7ae_hb;
static int present, idle, k_ad8, k_aec, k_b1c, k_b2c, ad8_ret;
int FUN_0003e340(void) { return present; }
void FUN_0003e758(void) { idle++; }
int FUN_00040ad8(void) { k_ad8++; return ad8_ret; }
int FUN_00040aec(void) { k_aec++; return 0; }
void FUN_00040b1c(void) { k_b1c++; }
void FUN_00040b2c(void) { k_b2c++; }

static void part_mmouse(void)
{
    short *p;
    t_stub_counting = 1;
    t_line("== mmouse");
    B0007b7a8_b6 = 11; B0007b7ac_kp = 22; B0007b7ae_hb = 33;
    present = 0;
    FUN_00043c90(10, 20); FUN_00043d18(0, 639); FUN_00043d38(0, 399);
    p = FUN_00043cb0();
    t_line("nomouse: ret=%s data=%d,%d,%d", p == &B0007b7a8_b6 ? "&buttons" : "OTHER", p[0], B0007b7ac_kp, B0007b7ae_hb);
    FUN_00043d58(); t_line("nomouse release: idle=%d", idle);
    FUN_00043d78(); t_line("nomouse click-or-key: idle=%d key-wait=%d b1c=%d b2c=%d ad8=%d", idle, k_aec, k_b1c, k_b2c, k_ad8);
    present = 1; idle = 0;
    FUN_00043c90(100, 50); FUN_00043d18(0, 639); FUN_00043d38(0, 399);
    p = FUN_00043cb0();
    t_line("mouse: ret=%s buttons=%d", p == &B0007b7a8_b6 ? "&buttons" : "OTHER", p[0]);
    FUN_00043d58(); t_line("mouse release: idle=%d", idle);
    ad8_ret = 1; k_b1c = k_b2c = 0; FUN_00043d78(); t_line("mouse + key: b1c=%d b2c=%d", k_b1c, k_b2c);
    t_line("stubs hit total=%d", t_stub_report());
    return;
}

int main(void)
{
    part_spr();
    part_mmouse();
    return t_done();
}
