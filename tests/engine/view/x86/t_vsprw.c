/* Unit test (class 3 with a device: the emulated VGA of DOSBox-X), CODE.2: the scaled sprite drawer
   view_draw_scaled_sprite with runs WIDER than five screen columns (lane 5.X; docs/refactor/native-inventory.md section 9,
   "Result (lane 5.S)": the run's third byte column - the run_mask_last path, the scaler called at dst + 2 (planar) /
   pixel dst + 8 (linear) - was reached by no test: the synthetic tiles of the test vsprite give runs of at most 5
   columns, and a third byte column needs (run column & 3) + run length > 8).  A test of its own beside vsprite (whose
   driver, expected file and records stay as they are), with the same harness: SYNTHETIC scaler code in the layout the
   routine relies on (see tests/engine/view/x86/t_vsprite.c: word B[k] the offset from B of the code of line k, word
   B[0x81 + k] the scale table - screen columns of source column k and screen rows of source line k - code from
   B + 0x204; line k = mov al, [esi + k] / sub al, cl / one mov [edi + 80 r], al per screen row / xchg cl, ch; line
   128 = ret), but ONE tile, whose scale table gives the source columns 0 .. 19 widths of 5, 6 and 7 screen columns
   (the lines beyond 19 are 0 rows high: their code stores nothing; 124 rows from row 66, where the routine's arithmetic
   centres tile 31, size 280), every tile number pointing at it.  The picture
   (20 columns, centre 10) then gives runs starting at every column phase, of lengths 5 .. 7: the mask tables'
   entries (col & 3) * 8 + len with a third byte (g_sintab_block_a_part, initialised from the exact image, manifest
   init=), each run drawn by up to three scaler calls.
   Cases: the run starts (centre columns 100 .. 103), both halves; dither on (column by column: runs of 1); the screen
   edges (column 0, the view width); occlusion (wide runs shortened from either end, the left half's stop); the top
   cut (cut != 0: lines skipped with jmp short) and page 1.
   Fakes: res_get (returns the synthetic picture; logged), pf_video_set_plane_mask (logged, programs the map mask).
   Output per case as vsprite: VGA diff (changed bytes, CRC of the changed triples, first / last offset), res_get, the
   plane masks (count, CRC, first 16); the tile is byte-identical after every call (property). */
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
T_STATEDEF unsigned char g_view_columns[300 * 0x1c];   /* as in vsprite: the routine reads past the 256 records (B203) */

static unsigned char tile[8192], pic[8192];
static unsigned short shadebuf[256], *shade = shadebuf + 128;
static unsigned long seed = 5, tilecrc; static unsigned tilelen; static int bad;

static char lg[400]; static int ll, nmask; static unsigned long maskcrc;
void pf_video_set_plane_mask(int m) { nmask++; maskcrc = t_crc_long(maskcrc, m & 0xff); if (nmask <= 16) ll += sprintf(lg + ll, "%x", m & 0xf); outpw(0x3c4, (unsigned short)(((m & 0xff) << 8) | 2)); }
static char rlog[60];
void *res_get(int id, int sub) { sprintf(rlog, "res_get(%x,%d)", id, sub); return pic; }

/* the widths of the source columns 0 .. 19 (and the rows of the lines 0 .. 19): 5, 6 and 7, so that the runs start at
   every column phase and reach a third byte column; lines 20 .. 127: 0 rows */
static const unsigned char wid[20] = { 6, 7, 5, 7, 6, 6, 7, 5, 7, 7, 6, 7, 5, 6, 7, 7, 6, 5, 7, 6 };
static void mktile(void)
{
    int k; unsigned r, j, off = 0x204; long row = 66;     /* 124 rows from row 66: centred in the 0x100-row window as the routine places tile 31 */
    memset(tile, 0, sizeof tile);
    for (k = 0; k <= 128; k++) {
        tile[2 * k] = (unsigned char)off; tile[2 * k + 1] = (unsigned char)(off >> 8);
        r = k < 20 ? wid[k] : 0;
        tile[0x102 + 2 * k] = (unsigned char)r; tile[0x103 + 2 * k] = 0;
        if (k == 128) { tile[off++] = 0xc3; break; }
        tile[off++] = 0x8a; tile[off++] = 0x46; tile[off++] = (unsigned char)k;        /* mov al, [esi + k] */
        tile[off++] = 0x2a; tile[off++] = 0xc1;                                     /* sub al, cl */
        for (j = 0; j < r; j++) { unsigned long d = (unsigned long)(80L * (row + (long)j));
            tile[off++] = 0x88; tile[off++] = 0x87; tile[off++] = (unsigned char)d; tile[off++] = (unsigned char)(d >> 8); tile[off++] = (unsigned char)(d >> 16); tile[off++] = (unsigned char)(d >> 24); }
        tile[off++] = 0x86; tile[off++] = 0xe9;                                     /* xchg cl, ch */
        row += (long)r;
    }
    tilelen = off;
    for (k = 0; k < 256; k++) P32_SET(g_tile_data_ptr[k], tile + 0x204);
    tilecrc = t_crc(0, tile, tilelen);
}
/* the picture as in vsprite (+0 width W, +2 first, +4 last column, +10 the column offsets; a column: runs (end line * 2,
   source offset, start line * 2) ended by a 0 word; 128 source bytes each), its runs inside the lines 0 .. 19 */
static void mkpic(unsigned W, unsigned first, unsigned last, unsigned long sd)
{
    unsigned char *p = pic + 2; unsigned j, o, data = 2000; int k;
    t_seed(sd); memset(pic, 0, sizeof pic);
    p[0] = (unsigned char)W; p[1] = (unsigned char)(W >> 8); p[2] = (unsigned char)first; p[4] = (unsigned char)last;
    o = 10 + 2 * (last - first + 1);
    for (j = first; j <= last; j++) {
        unsigned s0 = j % 3, e0 = 8 + (j * 5) % 9, nr = (j & 1) ? 2 : 1, r;
        p[10 + 2 * (j - first)] = (unsigned char)o; p[11 + 2 * (j - first)] = (unsigned char)(o >> 8);
        for (r = 0; r < nr; r++) {
            unsigned s = r ? e0 + 1 : s0, e = r ? 19 : e0;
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
        case 1: h = (c >= 103 && c < 108) ? depth : 0; break;   /* inside the first right runs: shortened */
        case 2: h = (c >= 92 && c < 97) ? depth : 0; break;     /* inside the left runs */
        case 3: h = c < 95 ? depth : 0; break;                  /* left part hidden: the left half stops */
        default: h = (c % 9) < 2 ? depth : 0;                   /* narrow gaps */
        }
        memcpy(g_view_columns + 0x1c * c, &h, 4);
    }
}
static void defaults(void)
{
    int k;
    g_sintab_tile_count = 140; g_sintab_shade_max = 60; g_sintab_param1 = 300; g_sintab_param5 = 80 * 20;
    g_gfx_draw_page = 0; g_opt_sprite_dither = 0;
    for (k = 0; k < 256; k++) shadebuf[k] = (unsigned short)((k * 5 & 7) | (k * 3 & 7) << 8);   /* below 0x808 */
    P32_SET(g_shade_table, shade); setcols(0, 100); mkpic(20, 0, 19, 17);
}
static void run(const char *id, int col, int pc, int size, int sadd, int cut, int depth)
{
    vt_diff d; unsigned base = g_gfx_draw_page ? 0x8000u : 0;
    vt_modex(); vt_fill(seed);
    ll = 0; lg[0] = 0; nmask = 0; maskcrc = 0; strcpy(rlog, "-");
    view_draw_scaled_sprite(col, pc, size, sadd, cut, depth);
    vt_compare(seed, &d, 0, 0, 0, 0, base);
    if (t_crc(0, tile, tilelen) != tilecrc) { bad++; t_line("%s: TILE NOT RESTORED", id); mktile(); }
    t_line("%s changed=%ld crc=%08lx first=%ld last=%ld %s masks=%d/%08lx:%s", id, d.changed, d.crc, d.first < 0 ? -1L : d.first - (long)base,
           d.last < 0 ? -1L : d.last - (long)base, rlog, nmask, maskcrc, lg);
}

int main(void)
{
    int k; char id[60];
    t_stub_counting = 1;
    mktile(); defaults();
    /* the run starts at every column phase (centre 100 .. 103), tile sizes 160 / 400 (row offsets 5 / 12) */
    for (k = 0; k < 8; k++) { sprintf(id, "wide.c%d.s%d", 100 + (k & 3), k < 4 ? 160 : 400); run(id, 100 + (k & 3), 0x100, k < 4 ? 160 : 400, 0, 0, 100); }
    /* the lower pictures (row offset 2s + s / 4) */
    run("wide.pic120", 101, 0x120, 160, 0, 0, 100);
    /* dither: column by column (runs of 1, the shade bytes swapped on odd columns) */
    g_opt_sprite_dither = 1; run("wide.dither.c101", 101, 0x100, 160, -50, 0, 100); g_opt_sprite_dither = 0;
    /* the screen edges: column 0 (left half ends there), the view width (runs cut at param1) */
    for (k = 0; k < 6; k++) { static const int c[] = { 3, 9, 14, 285, 294, 297 }; sprintf(id, "wide.edge.c%d", c[k]); run(id, c[k], 0x100, 160, 0, 0, 100); }
    g_sintab_param1 = 107; run("wide.width107", 100, 0x100, 160, 0, 0, 100); defaults();
    /* occlusion of the wide runs */
    for (k = 1; k < 5; k++) { setcols(k, 100); sprintf(id, "wide.occl.%d", k); run(id, 100, 0x100, 160, 0, 0, 100); }
    defaults();
    /* the top cut (cut != 0): lines skipped with jmp short */
    for (k = 0; k < 3; k++) { static const int ct[] = { 30, 100, 120 }; sprintf(id, "wide.cut.%d", ct[k]); run(id, 102, 0x100, 280, 0, ct[k], 100); }
    /* page 1 */
    g_gfx_draw_page = 1; run("wide.p1.c103", 103, 0x100, 160, 0, 0, 100); defaults();
    vt_text();
    t_line("stubs hit total=%d", t_stub_report());
    t_check("property failures", bad, 0);
    return t_done();
}
