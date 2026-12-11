/* Unit test (class 3 with a device: the emulated VGA of DOSBox-X; docs/REFACTOR.md 4.7 and step 3.9), CODE.2: the
   scaled sprite drawer view_draw_scaled_sprite of a45680 (src/thirdparty/ail/ail.asm), unmodified object
   build/CODE2/cc/A45680.OBJ, driven in isolation with SYNTHETIC scaler code.
   The routine does not draw pixels itself: it patches and calls a precompiled column scaler of the SINTAB file
   (sintab_load keeps tile k at g_tile_data_ptr[k], 0x204 bytes into its pool entry).  The layout the routine relies on
   (read from its helpers): B = pointer - 0x204; word B[k] (k = 0 .. 128) = offset from B of the code of line k; word
   B[0x81 + k] = the scale table: screen columns of source column k and screen rows of source line k (the same table
   serves both); code from B + 0x204.  A run of a picture column is (w0, w1, w2): call line w2 / 2 with esi = picture +
   w1, edi = screen address, ecx = shade word; a ret is patched over the first byte of line w0 / 2 for the call.  This
   test builds such tiles here: line k = mov al, [esi + k] / sub al, cl / one mov [edi + 80 r], al per screen row of
   the line (rows given by the scale table, tile s: 4s rows from row (0x100 - 4s) / 2) / xchg cl, ch; line 128 = ret.  So the screen shows which lines ran, with
   which source bytes, rows, shade bytes, plane masks and addresses.  (The real SINTAB tiles are not used: their code
   comes from the game's data file; a C column scaler replacing them needs its own vectors.)
   Fakes: res_get (returns the synthetic picture; logged), pf_video_set_plane_mask (logged, and programs the map mask).
   Data stubs set here: g_sintab_tile_count, g_tile_data_ptr, g_sintab_shade_max, g_shade_table, g_sintab_param1 (view
   width in columns), g_sintab_param5 (byte offset of the view on the page), g_gfx_draw_page, g_opt_sprite_dither,
   g_view_columns (dword +0 of each 0x1c-byte record: the wall height of a screen column); g_sintab_block_a_part
   (plane mask tables at +4 / +0x24 / +0x44) is initialised from the exact image (manifest init=).
   view_draw_scaled_sprite(col, pic, size, shade_add, cut, depth); arms and the cases that take them:
     size >> 3 <= 0 -> nothing (size.0 / size.7); > tile count -> clamped (size.big; size.neg: the shift is unsigned,
       so -8 is huge); pic 0x117 .. 0x13a: row offset 2s + s / 4, else s / 4 (pic.*); s reduced by half that offset;
     shade = word shade_table[(size & 0xfff8) / 2 + shade_add] unless that index > shade_max (signed: shade 0), then
       at most 0x808 (shade.*);
     cut == 0: lines from n on cut off with ret when the bottom passes 0x100 (bottom.*, else n = 0x80: nothing patched);
     cut != 0: nothing when the top <= 0 (cut.top0); row offset - (8 s cut + 0x40) >> 8; first lines skipped with
       jmp short when that goes above the top (cut.*);
     left half (source columns centre - 1 down to first, screen columns leftwards) and right half (centre .. last):
       run length 0 (skipped), 1, > 1; clipping at screen column 0 and at the view width; occlusion against
       g_view_columns: both ends visible, only the first, only the last (the left half then STOPS: the remaining
       columns are not drawn), neither (skipped even when the middle is visible) - cases occl.*; left loop end when
       the screen column reaches 0.  Which occl case takes which arm (centre column 100; tile 20 = size 160: every
       column 0 or 1 wide, tile 50 = size 400: 1 or 2 wide, tile 100 = size 800: 3 or 4 wide): occl.0 all visible,
       occl.1 nothing visible (no plane mask set at all); occl.2 (95 .. 101 hidden) width-1 runs hidden and width-2 runs
       with both ends hidden; occl.3 (left of 98 hidden) s400: the left run 97 .. 98 has only its last column visible ->
       shortened to 98, drawn, and the left half ends there; occl.6 (98, 99 hidden) s400: the left run 97 .. 98 has
       only its first column visible -> shortened from the end; occl.7 (from 101 on hidden) s400: the right run
       100 .. 101 shortened from the end, and the next run starts at 101 (the trimmed length is what the start
       advances by); occl.4 / occl.5: right-half variants and alternating columns; occl.5.s800: runs of 3 / 4 whose
       two ends are hidden and middle visible are skipped; first column >= centre - 1 (shape.*).  Not run: a picture whose last column lies
       left of centre - 1 - the left half does not compare with the last column and takes column offsets from past the
       table (with this test's picture: a jump into garbage, general protection fault);
     dither off (one call per run, shade bytes swapped after each run) / on (column by column, shade bytes swapped on
       odd screen columns) - dither.*;
     the patches are undone at the end: property, the tiles are byte-identical after every call.
   Output per case: VGA diff (changed bytes, CRC of the changed triples, first / last offset), the logs (res_get, the
   plane masks: count, CRC, first 16). */
#include <stdio.h>
#include <string.h>
#include <conio.h>
#include "t.h"
#include "vgat.h"
#include "p32.h"
/* covers: view_draw_scaled_sprite */
extern void view_draw_scaled_sprite(int col, int pic, int size, int shade_add, int cut, int depth);
extern int g_sintab_tile_count, g_sintab_shade_max, g_sintab_param1, g_sintab_param5;
extern P32T(uchar) g_tile_data_ptr[256];
extern P32T(ushort) g_shade_table;
extern unsigned char g_gfx_draw_page, g_opt_sprite_dither;
#include "state.h"
T_STATEDEF unsigned char g_view_columns[300 * 0x1c];   /* the 300 columns of the view: the table has 256 records, the routine reads
   on into what follows it - the floor items in the original (B203); defined here (reference) / the member of g_game with
   the members behind it (modular), so that the columns past 255 are not some other data stub (step 3.10) */

#define NTILE 141                          /* tiles 0 .. 140 (g_tile_data_ptr[k > 140] -> tile 140) */
static unsigned char arena[460000L], pic[8192];
static unsigned char *tile[NTILE]; static long arena_used;
static unsigned short shadebuf[256], *shade = shadebuf + 128;   /* negative indexes stay inside */
static unsigned long seed = 3, blobcrc; static int bad;

static char lg[400]; static int ll, nmask; static unsigned long maskcrc;
void pf_video_set_plane_mask(int m) { nmask++; maskcrc = t_crc_long(maskcrc, m & 0xff); if (nmask <= 16) ll += sprintf(lg + ll, "%x", m & 0xf); outpw(0x3c4, (unsigned short)(((m & 0xff) << 8) | 2)); }
static char rlog[60];
void *res_get(int id, int sub) { sprintf(rlog, "res_get(%x,%d)", id, sub); return pic; }

/* scale table of tile s: rows of line k and columns of source column k; 4s rows over the 128 lines (the routine's own
   arithmetic treats tile s as 4s rows high and centres it in a 0x100-row window), so the lines write from row
   (0x100 - 4s) / 2 on */
static unsigned hgt(int s, int k) { return (unsigned)(((k + 1) * s) / 32 - (k * s) / 32); }
static void mkblobs(void)
{
    int b, k; unsigned r, j, off;
    arena_used = 0;
    for (b = 0; b < NTILE; b++) {
        unsigned char *B = arena + arena_used; long row = (256 - 4L * b) / 2;
        tile[b] = B; off = 0x204;
        for (k = 0; k <= 128; k++) {
            B[2 * k] = (unsigned char)off; B[2 * k + 1] = (unsigned char)(off >> 8);
            r = k < 128 ? hgt(b, k) : 0;
            B[0x102 + 2 * k] = (unsigned char)r; B[0x103 + 2 * k] = 0;
            if (k == 128) { B[off++] = 0xc3; break; }
            B[off++] = 0x8a; B[off++] = 0x46; B[off++] = (unsigned char)k;       /* mov al, [esi + k] */
            B[off++] = 0x2a; B[off++] = 0xc1;                                    /* sub al, cl */
            for (j = 0; j < r; j++) { unsigned long d = (unsigned long)(80L * (row + (long)j));
                B[off++] = 0x88; B[off++] = 0x87; B[off++] = (unsigned char)d; B[off++] = (unsigned char)(d >> 8); B[off++] = (unsigned char)(d >> 16); B[off++] = (unsigned char)(d >> 24); }
            B[off++] = 0x86; B[off++] = 0xe9;                                    /* xchg cl, ch */
            row += (long)r;
        }
        arena_used += (off + 15) & ~15u;
    }
    for (k = 0; k < 256; k++) P32_SET(g_tile_data_ptr[k], tile[k < NTILE ? k : NTILE - 1] + 0x204);
    blobcrc = t_crc(0, arena, (unsigned)arena_used);
}
/* picture at res + 2: +0 width word W (centre column W / 2), +2 first column, +4 last column, +10 offsets (from res + 2)
   of the columns first .. last; a column: runs (end line * 2, source offset, start line * 2), ended by a 0 word;
   source blocks of 128 bytes */
static void mkpic(unsigned W, unsigned first, unsigned last, unsigned long sd)
{
    unsigned char *p = pic + 2; unsigned j, o, data = 2000; int k;
    t_seed(sd); memset(pic, 0, sizeof pic);
    p[0] = (unsigned char)W; p[1] = (unsigned char)(W >> 8); p[2] = (unsigned char)first; p[4] = (unsigned char)last;
    o = 10 + 2 * (last - first + 1);
    for (j = first; j <= last; j++) {
        unsigned s0 = j % 5, e0 = 30 + (j * 7) % 50, nr = (j & 1) ? 2 : 1, r;
        p[10 + 2 * (j - first)] = (unsigned char)o; p[11 + 2 * (j - first)] = (unsigned char)(o >> 8);
        for (r = 0; r < nr; r++) {
            unsigned s = r ? e0 + 3 : s0, e = r ? 120 + j % 9 : e0;
            p[o] = (unsigned char)(2 * e); p[o + 1] = 0; p[o + 2] = (unsigned char)(data - 2); p[o + 3] = (unsigned char)((data - 2) >> 8);
            p[o + 4] = (unsigned char)(2 * s); p[o + 5] = 0; o += 6;
        }
        p[o] = p[o + 1] = 0; o += 2;
        for (k = 0; k < 128; k++) pic[data + k] = (unsigned char)t_rand();
        data += 128;
    }
}
static void setcols(int kind, int depth)
{
    int c; long h;
    for (c = 0; c < 256; c++) {
        switch (kind) {
        case 0: h = 0; break;                                   /* all visible */
        case 1: h = depth; break;                               /* all hidden (height == depth hides) */
        case 2: h = (c >= 95 && c < 102) ? depth + 5 : depth - 1; break;   /* a band in the middle */
        case 3: h = c < 98 ? depth : 0; break;                  /* left part hidden */
        case 4: h = c >= 103 ? depth : 0; break;                /* right part hidden */
        case 5: h = (c & 1) ? depth : 0; break;                 /* every other column */
        case 6: h = (c >= 98 && c < 100) ? depth : 0; break;    /* two columns left of the centre */
        default: h = c >= 101 ? depth : 0;                      /* right of the first right column */
        }
        memcpy(g_view_columns + 0x1c * c, &h, 4);
    }
}
static void defaults(void)
{
    int k;
    g_sintab_tile_count = 140; g_sintab_shade_max = 60; g_sintab_param1 = 300; g_sintab_param5 = 80 * 200;
    g_gfx_draw_page = 0; g_opt_sprite_dither = 0;
    for (k = 0; k < 256; k++) shadebuf[k] = (unsigned short)((k * 5 & 7) | (k * 3 & 7) << 8);   /* below 0x808 */
    P32_SET(g_shade_table, shade); setcols(0, 100); mkpic(20, 0, 19, 11);
}
static void run(const char *id, int col, int pc, int size, int sadd, int cut, int depth)
{
    vt_diff d; unsigned base = g_gfx_draw_page ? 0x8000u : 0;
    vt_modex(); vt_fill(seed);
    ll = 0; lg[0] = 0; nmask = 0; maskcrc = 0; strcpy(rlog, "-");
    view_draw_scaled_sprite(col, pc, size, sadd, cut, depth);
    vt_compare(seed, &d, 0, 0, 0, 0, base);
    if (t_crc(0, arena, (unsigned)arena_used) != blobcrc) { bad++; t_line("%s: TILES NOT RESTORED", id); mkblobs(); }
    t_line("%s changed=%ld crc=%08lx first=%ld last=%ld %s masks=%d/%08lx:%s", id, d.changed, d.crc, d.first < 0 ? -1L : d.first - (long)base,
           d.last < 0 ? -1L : d.last - (long)base, rlog, nmask, maskcrc, lg);
}

int main(void)
{
    static const int sizes[] = { 0, 7, 8, 15, 16, 40, 64, 100, 192, 193, 320, 600, 1121, -8 };
    static const int pics[] = { 0x100, 0x116, 0x117, 0x13a, 0x13b };
    static const int sadds[] = { 0, 3, 10, 59, 61, -2, -100 };
    static const int cuts[] = { 1, 8, 30, 64, 100, 255, 400, 1000 };
    int k, j; char id[60];
    t_stub_counting = 1;
    mkblobs(); defaults();
    for (k = 0; k < (int)(sizeof sizes / sizeof sizes[0]); k++) { sprintf(id, "size.%d", sizes[k]); run(id, 100, 0x100, sizes[k], 0, 0, 100); }
    for (k = 0; k < 5; k++) for (j = 0; j < 3; j++) { static const int sz[] = { 64, 160, 400 }; sprintf(id, "pic.%x.s%d", pics[k], sz[j]); run(id, 100, pics[k], sz[j], 0, 0, 100); }
    /* shade index (size & 0xfff8) / 2 + add against shade_max 60; values above 0x808 clamped */
    shade[8] = 0x0808; shade[9] = 0x0809; shade[10] = 0xffff; shade[11] = 0;
    for (k = 0; k < (int)(sizeof sadds / sizeof sadds[0]); k++) { sprintf(id, "shade.%d", sadds[k]); run(id, 100, 0x100, 16, sadds[k], 0, 100); }
    for (k = 8; k < 12; k++) { sprintf(id, "shade.v%04x", shade[k]); run(id, 100, 0x100, 16, k - 8, 0, 100); }
    defaults();
    /* bottom cut-off (cut == 0): the bottom passes 0x100 for big sizes, more for the 0x117 .. 0x13a pictures */
    for (k = 0; k < 6; k++) { static const int sz[] = { 320, 480, 640, 800, 1000, 1100 }; sprintf(id, "bottom.s%d", sz[k]); run(id, 100, 0x120, sz[k], 0, 0, 100); }
    /* top cut (cut != 0) */
    for (k = 0; k < 8; k++) for (j = 0; j < 3; j++) { static const int sz[] = { 64, 240, 560 }; sprintf(id, "cut.%d.s%d", cuts[k], sz[j]); run(id, 100, 0x100 + (j == 2 ? 0x20 : 0), sz[j], 0, cuts[k], 100); }
    g_sintab_tile_count = 200; run("cut.top0", 100, 0x100, 1100, 0, 5, 100); defaults();
    /* occlusion against the wall heights of the screen columns */
    for (k = 0; k < 8; k++) for (j = 0; j < 3; j++) { static const int sz[] = { 160, 400, 800 }; setcols(k, 100); sprintf(id, "occl.%d.s%d", k, sz[j]); run(id, 100, 0x100, sz[j], 0, 0, 100); }
    defaults();
    /* clipping at the screen edges (column 0 and the view width 300) */
    for (k = 0; k < 7; k++) { static const int c[] = { -5, 0, 1, 4, 290, 299, 305 }; sprintf(id, "edge.c%d", c[k]); run(id, c[k], 0x100, 400, 0, 0, 100); }
    g_sintab_param1 = 120; run("edge.width120", 110, 0x100, 400, 0, 0, 100); defaults();
    /* picture shapes: first column after the centre, last before it, a single column */
    for (k = 0; k < 6; k++) {
        static const unsigned sh[][3] = { { 20, 0, 19 }, { 20, 9, 19 }, { 20, 12, 19 }, { 20, 0, 9 }, { 7, 3, 3 }, { 40, 5, 37 } };
        mkpic(sh[k][0], sh[k][1], sh[k][2], 20 + k); sprintf(id, "shape.%u.%u.%u", sh[k][0], sh[k][1], sh[k][2]); run(id, 100, 0x100, 400, 0, 0, 100);
    }
    defaults();
    /* dither and page */
    for (k = 0; k < 4; k++) {
        g_opt_sprite_dither = (unsigned char)(k & 1); g_gfx_draw_page = (unsigned char)(k >> 1);
        if (k >> 1) g_sintab_param5 = 80 * 20;
        sprintf(id, "dither.%d.p%d", k & 1, k >> 1); run(id, 100, 0x100, 400, -150, 0, 100);   /* shade index 50: word 0x0602 */
        setcols(5, 100); sprintf(id, "dither.%d.p%d.occl", k & 1, k >> 1); run(id, 101, 0x100, 400, -150, 0, 100); setcols(0, 100);
    }
    vt_text();
    t_line("stubs hit total=%d", t_stub_report());
    t_check("property failures", bad, 0);
    return t_done();
}
