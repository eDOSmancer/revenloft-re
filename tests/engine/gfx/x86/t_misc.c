/* Unit test (class 4 "device": runs on the emulated VGA of DOSBox-X, docs/REFACTOR.md 5.7 and 4.7), CODE.2: the
   compass and the cut-scene frame decoders of the assembler module a373e7 (src/engine/gfx/x86/misc.asm), unmodified
   object build/CODE2/cc/A373E7.OBJ.  The video memory is put into the unchained mode-X layout by tests/vgat.c and
   filled with a seeded pattern (every byte of every plane known); after each call the whole 4 x 64 KB is compared
   with the pattern: changed bytes, changed bytes inside the intended rectangle (a changed byte outside it is listed as
   outside=), CRC of the changed (plane, offset, value) triples, lowest / highest changed offset.  Offsets are VGA
   offsets (0 = 0xA0000), not program addresses.  Fakes: gfx_set_clip, res_get, gfx_draw_image_clipped (logged);
   g_text_buf is defined here (1024 bytes) because the module writes 320 bytes into it while the map gives it 177
   (a data stub would be overrun); everything else is a generated stub.
   gfx_put_linear_row(src, row, col4, count, page): dest = 0xA0000 + page * 0x8000 + row * 80 + col4 * 4 (col4 counts
       4-byte units); for plane p = 0..3 (map mask 0x11 rotated) count bytes src[p], src[p + 4], ... .  Cases: rows
       0 / 1 / 399, col4 0 / 1 / 5, count 1 / 3 / 80, page 0 / 1, and col4 * 4 + count > 80 (runs into the next row).
       The map mask is left at 0xff (checked).
   cine_copy_planar_picture(page): 4 x 0x5000 bytes of g_cine_buf (from its start: g_cine_pos is neither read nor
       advanced) to the page from byte 0xff0 (row 51), plane p with map mask 1 << p.  Pages 0 and 1.
   cine_apply_column_delta(page): stream at g_cine_buf + g_cine_pos: u16 groups; per group u16 column skip (added to
       the column, which is kept across groups), u16 pairs; per pair u16 row skip (added to the row, which restarts at
       0 in every group), u16 run length n, n bytes written down the column (row advances per byte).  Arms: groups 0;
       pairs 0 (column skip only); several groups / pairs; column & 3 = 0..3 (map mask 0x11 << (x & 3), not rotated);
       columns >= 320 (byte x / 4 >= 80: lands in the next row).  Not tested: n = 0 (the run loop is dec / jne: 2^32
       bytes).  g_cine_pos is advanced past what was read (checked against the stream length).
   cine_unpack_rle_frame(page): 400 rows decoded at g_cine_buf + g_cine_pos into g_text_buf, each put on the page with
       gfx_put_linear_row(g_text_buf, row, 0, 0x50, page).  Per control byte c: c < 0x80 -> c + 1 literal bytes, else the
       next byte 0x101 - c times, until the row has >= 320 pixels; a run that ends past 320 writes past 320 bytes of
       g_text_buf and the excess is dropped (next row starts at g_text_buf again).  Arms: literal / repeat, c = 0x7f
       (128 literals), 0x80 (129 repeats), 0xff (2 repeats), overshoot of the row.  Output adds the bytes of g_text_buf
       written beyond 177 (its map size) and beyond 320.
   view_draw_compass(): offset = 0x8c - (facing * 192 + 180) / 360 (unsigned 64 / 32-bit division, 16-bit result
       sign-extended); <= 0x13 -> + 0xc0; > 0xd3 -> - 0xc0; equal to the cached offset of the draw page -> nothing; else
       cache it, clip (0x114, 0x8e, 0x121, 0xb1), res_get(hud + 0x2c, 0), image at 0xa0 - offset and + 0xc0, edge
       shading of 40 columns x 14 rows at g_view_page_base + 0x5663 (pixel x 140, row 276; per column value v of the
       edge table: 0 untouched, 8: two pixels 0x0d / 0x50 at each end and 10 rows minus 8, 6: one pixel 0x50 at each end
       and 12 rows minus 6, else 14 rows minus v), clip back to (0, 0, 0x18f, 0x13f).  Arms: fold up (facing 0 .. 90
       and huge values), no fold, fold down (> 0xd3: reached only by facings outside 0 .. 359, e.g. 0x80000000), cache
       hit on the same page, miss on the other page.  The shading leaves the sequencer map mask at the last column's
       0x88 and the read map at 3 (recorded: map=, read=).
   Properties: put_linear_row and copy_planar change nothing outside their rectangle; the delta writes exactly the bytes
   of its stream (count) and nothing else. */
#include <stdio.h>
#include <string.h>
#include <conio.h>
#include "t.h"
#include "vgat.h"
#include "p32.h"
/* covers: gfx_put_linear_row cine_copy_planar_picture cine_apply_column_delta cine_unpack_rle_frame view_draw_compass */
extern void gfx_put_linear_row(unsigned char *src, int row, int col4, int count, int page);
extern void cine_copy_planar_picture(int page), cine_apply_column_delta(int page), cine_unpack_rle_frame(int page), view_draw_compass(void);
extern P32T(uchar) g_cine_buf; extern int g_cine_pos;
extern long g_party_facing, g_view_page_base, g_res_base_hud; extern unsigned char g_gfx_draw_page;
extern long g_compass_last_angle[2];
unsigned char g_text_buf[1024];

static char lg[600]; static int ll;
static void L(const char *s) { if (ll + (int)strlen(s) < (int)sizeof lg - 1) { strcpy(lg + ll, s); ll += (int)strlen(s); } }
static unsigned char img[16];
void gfx_set_clip(int a, int b, int c, int d) { char t[60]; sprintf(t, " clip(%x,%x,%x,%x)", a, b, c, d); L(t); }
void *res_get(int id, int sub) { char t[60]; sprintf(t, " res_get(hud+%x,%d)", id - (int)g_res_base_hud, sub); L(t); return img; }
void gfx_draw_image_clipped(int a, int b, int c, unsigned char *d) { char t[60]; sprintf(t, " image(%d,%x,%d,%s)", a, b, c, d == img ? "img" : "OTHER"); L(t); }

static unsigned long seed = 1; static int bad;
static int seqmask(void) { outp(0x3c4, 2); return inp(0x3c5); }
static int readsel(void) { outp(0x3ce, 4); return inp(0x3cf) & 3; }
static int map_after, read_after;
#define AFTER() (map_after = seqmask(), read_after = readsel())
static void reset(void) { vt_modex(); seed++; vt_fill(seed); }
static void report(const char *id, long r0, long r1, long c0, long c1, unsigned base, int must_inside)
{
    vt_diff d;
    vt_compare(seed, &d, r0, r1, c0, c1, base);
    if (must_inside && d.inside != d.changed) bad++;
    t_line("%s changed=%ld outside=%ld crc=%08lx first=%ld last=%ld map=%02x", id, d.changed, d.changed - d.inside, d.crc, d.first, d.last, map_after);
}

static unsigned char stream[200000L];
static void part_row(void)
{
    static const int rows[] = { 0, 1, 399 }, cols[] = { 0, 1, 5 }, counts[] = { 1, 3, 80 };
    unsigned char src[400]; int a, b, c, pg, k; char id[60];
    for (k = 0; k < 400; k++) src[k] = (unsigned char)(k * 7 + 3);
    for (pg = 0; pg < 2; pg++) for (a = 0; a < 3; a++) for (b = 0; b < 3; b++) for (c = 0; c < 3; c++) {
        reset();
        gfx_put_linear_row(src, rows[a], cols[b], counts[c], pg); AFTER();
        sprintf(id, "row.p%d.r%d.c%d.n%d", pg, rows[a], cols[b], counts[c]);
        { long first = (long)rows[a] * 80 + cols[b] * 4, last = first + counts[c];       /* may run into the next row */
          vt_diff d; vt_compare(seed, &d, 0, 0, 0, 0, 0);
          if (d.changed && (d.first < pg * 0x8000L + first || d.last >= pg * 0x8000L + last)) bad++;
          t_line("%s changed=%ld crc=%08lx first=%ld last=%ld map=%02x", id, d.changed, d.crc, d.first - pg * 0x8000L, d.last - pg * 0x8000L, map_after); }
    }
}

static void part_planar(void)
{
    int pg; long k; char id[40];
    t_seed(31);
    for (k = 0; k < (long)sizeof stream; k++) stream[k] = (unsigned char)t_rand();
    for (pg = 0; pg < 2; pg++) {
        reset(); P32_SET(g_cine_buf, stream); g_cine_pos = 1234;
        cine_copy_planar_picture(pg); AFTER();
        sprintf(id, "planar.p%d", pg);
        report(id, 51, 51 + 256, 0, 80, pg * 0x8000u, 1);
        t_line("planar.p%d pos=%d rect=%08lx", pg, g_cine_pos, vt_crc_rect(pg * 0x8000u, 51, 307, 0, 80));
    }
}

static long slen;
static void w16(unsigned v) { stream[slen++] = (unsigned char)v; stream[slen++] = (unsigned char)(v >> 8); }
static void delta(const char *id, int pg, unsigned pre, long expect_bytes)
{
    vt_diff d;
    reset(); P32_SET(g_cine_buf, stream); g_cine_pos = (int)pre;
    cine_apply_column_delta(pg); AFTER();
    vt_compare(seed, &d, 0, 0, 0, 0, 0);
    if (expect_bytes >= 0 && d.changed > expect_bytes) bad++;
    t_line("delta.%s.p%d changed=%ld crc=%08lx first=%ld last=%ld pos=%d/%ld map=%02x", id, pg, d.changed, d.crc, d.first, d.last, g_cine_pos, slen, map_after);
}
static void part_delta(void)
{
    int pg, k; unsigned g;
    for (pg = 0; pg < 2; pg++) {
        slen = 0; w16(0); delta("none", pg, 0, 0);
        slen = 0; w16(1); w16(5); w16(0); delta("nopairs", pg, 0, 0);
        slen = 0; w16(1); w16(0); w16(1); w16(0); w16(1); stream[slen++] = 0x5c; delta("one", pg, 0, 1);
        for (g = 0; g < 4; g++) {                            /* one run in each plane alignment */
            char id[20]; slen = 0; w16(1); w16(100 + g); w16(1); w16(10); w16(5); for (k = 0; k < 5; k++) stream[slen++] = (unsigned char)(0x40 + k);
            sprintf(id, "x%u", 100 + g); delta(id, pg, 0, 5);
        }
        slen = 0; w16(3);                                    /* three groups: column accumulates, row restarts */
        w16(7); w16(2); w16(3); w16(4); for (k = 0; k < 4; k++) stream[slen++] = (unsigned char)(0x10 + k); w16(6); w16(2); stream[slen++] = 0x21; stream[slen++] = 0x22;
        w16(1); w16(1); w16(0); w16(3); for (k = 0; k < 3; k++) stream[slen++] = (unsigned char)(0x30 + k);
        w16(300); w16(1); w16(395); w16(5); for (k = 0; k < 5; k++) stream[slen++] = (unsigned char)(0x50 + k);   /* x = 308, rows 395 .. 399 */
        delta("groups", pg, 0, 14);
        slen = 0; w16(1); w16(330); w16(1); w16(2); w16(3); for (k = 0; k < 3; k++) stream[slen++] = (unsigned char)(0x60 + k);   /* x = 330: byte 82 */
        delta("x330", pg, 0, 3);
        slen = 0; for (k = 0; k < 9; k++) stream[slen++] = 0xee; w16(1); w16(2); w16(1); w16(0); w16(2); stream[slen++] = 1; stream[slen++] = 2;
        delta("pos9", pg, 9, 2);                             /* the stream starts at g_cine_pos */
        slen = 0; w16(1); w16(9); w16(1); w16(0); w16(400); for (k = 0; k < 400; k++) stream[slen++] = (unsigned char)k;   /* a whole column */
        delta("column", pg, 0, 400);
    }
}

static void rle(const char *id, int pg)
{
    vt_diff d; int k, over177 = 0, over320 = 0;
    reset(); P32_SET(g_cine_buf, stream); g_cine_pos = 3;
    memset(g_text_buf, 0xcc, sizeof g_text_buf);
    cine_unpack_rle_frame(pg); AFTER();
    for (k = 177; k < (int)sizeof g_text_buf; k++) if (g_text_buf[k] != 0xcc) { over177++; if (k >= 320) over320++; }
    vt_compare(seed, &d, 0, 400, 0, 80, pg * 0x8000u);
    if (d.inside != d.changed) bad++;
    t_line("rle.%s.p%d changed=%ld outside=%ld crc=%08lx pos=%d/%ld buf=%08lx beyond177=%d beyond320=%d map=%02x rect=%08lx", id, pg, d.changed, d.changed - d.inside, d.crc,
           g_cine_pos, slen, t_crc(0, g_text_buf, sizeof g_text_buf), over177, over320, map_after, vt_crc_rect(pg * 0x8000u, 0, 400, 0, 80));
}
static void part_rle(void)
{
    int pg, r, k, n;
    for (pg = 0; pg < 2; pg++) {
        /* literal runs only: 0x7f = 128 literals, then 0x7f, then 0x3f = 64 */
        t_seed(41); slen = 3;
        for (r = 0; r < 400; r++) { stream[slen++] = 0x7f; for (k = 0; k < 128; k++) stream[slen++] = (unsigned char)t_rand();
                                    stream[slen++] = 0x7f; for (k = 0; k < 128; k++) stream[slen++] = (unsigned char)t_rand();
                                    stream[slen++] = 0x3f; for (k = 0; k < 64; k++) stream[slen++] = (unsigned char)t_rand(); }
        rle("literal", pg);
        /* repeats only: 0x80 = 129, 0x80, 0xc3 = 62 (the row is complete at 320), then three 0xff = 2 each, which
           already belong to the next row (the rows drift through the stream; the last bytes are not read) */
        slen = 3;
        for (r = 0; r < 400; r++) { stream[slen++] = 0x80; stream[slen++] = (unsigned char)r; stream[slen++] = 0x80; stream[slen++] = (unsigned char)(r + 1);
                                    stream[slen++] = 0xc3; stream[slen++] = (unsigned char)(r + 2); stream[slen++] = 0xff; stream[slen++] = (unsigned char)(r + 3);
                                    stream[slen++] = 0xff; stream[slen++] = 0x99; stream[slen++] = 0xff; stream[slen++] = 0x98; }
        rle("repeat", pg);
        /* mixed, seeded: random control bytes until each row is full (overshoot allowed by the format) */
        t_seed(43 + pg); slen = 3;
        for (r = 0; r < 400; r++) for (n = 0; n < 320; ) {
            int c = (int)t_rand_n(256);
            if (c < 0x80) { stream[slen++] = (unsigned char)c; for (k = 0; k <= c; k++) stream[slen++] = (unsigned char)t_rand(); n += c + 1; }
            else { stream[slen++] = (unsigned char)c; stream[slen++] = (unsigned char)t_rand(); n += 0x101 - c; }
        }
        rle("mixed", pg);
        /* every row overshoots: 0x80 (129) x 3 = 387 pixels */
        slen = 3;
        for (r = 0; r < 400; r++) for (k = 0; k < 3; k++) { stream[slen++] = 0x80; stream[slen++] = (unsigned char)(r * 3 + k); }
        rle("overshoot", pg);
    }
}

static void compass(const char *id, long facing, int page)
{
    unsigned base = page ? 0x8000u : 0; vt_diff d;
    g_party_facing = facing; g_gfx_draw_page = (unsigned char)page; g_view_page_base = 0xa0000L + base;
    ll = 0; lg[0] = 0; reset();
    view_draw_compass(); AFTER();
    vt_compare(seed, &d, 276, 290, 35, 45, base);
    if (d.changed != d.inside) bad++;
    t_line("compass.%s f=%ld p=%d cache=%ld,%ld changed=%ld outside=%ld crc=%08lx map=%02x read=%d log:%s", id, facing, page, g_compass_last_angle[0], g_compass_last_angle[1],
           d.changed, d.changed - d.inside, d.crc, map_after, read_after, lg);
}
static void part_compass(void)
{
    static const long fs[] = { 0, 1, 2, 45, 89, 90, 91, 92, 135, 179, 180, 181, 270, 300, 359, 360, 719, 1000, 0x7fffffffL, (long)0x80000000UL, -1L, -90L };
    unsigned k; long f; unsigned long crc = 0; char id[20];
    g_res_base_hud = 0x300;
    reset();
    for (k = 0; k < sizeof fs / sizeof fs[0]; k++) {
        g_compass_last_angle[0] = g_compass_last_angle[1] = -1;
        sprintf(id, "f%u", k); compass(id, fs[k], (int)(k & 1));
    }
    /* cache: the same facing again on the same page draws nothing; on the other page it draws; a facing with the
       same offset is a hit too */
    reset(); g_compass_last_angle[0] = g_compass_last_angle[1] = -1;
    compass("c.first", 100, 0); compass("c.again", 100, 0); compass("c.other", 100, 1); compass("c.near", 101, 0); compass("c.moved", 110, 0);
    /* the offset for every facing 0 .. 359 (from the logged image position), as one CRC */
    for (f = 0; f < 360; f++) {
        g_compass_last_angle[0] = -1; g_party_facing = f; g_gfx_draw_page = 0; g_view_page_base = 0xa0000L; ll = 0;
        view_draw_compass();
        crc = t_crc_long(crc, g_compass_last_angle[0]);
    }
    t_line("compass.sweep360 offsets crc=%08lx last=%ld", crc, g_compass_last_angle[0]);
}

int main(void)
{
    t_stub_counting = 0;
    part_row(); part_planar(); part_delta(); part_rle(); part_compass();
    vt_text();
    t_check("property failures", bad, 0);
    return t_done();
}
