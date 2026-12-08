/* @modular CODE2 */
#include "c2state.h"
/* sprite.c - C reference implementation of the scaled sprite drawer in the non-AIL part of
   src/thirdparty/ail/ail.asm (CODE.2 a45680): view_draw_scaled_sprite and its local helpers (L_000469c0 ..
   L_00046cbc, here static).  Compiled and linked only in the IMPL=c configuration (docs/refactor/phase3-rules.md, "C
   references of assembler routines"); the assembler stays the DOS default.  Certified by the test vsprite with the
   expected files captured from the assembler (docs/refactor/cref.csv).
   The routine does not draw pixels itself: it calls the precompiled column scalers of SINTAB (tile k at
   g_tile_data_ptr[k]; B = tile - 0x204: word B[k], k = 0 .. 128, offset from B of the code of line k; word B[0x81 + k]
   the scale table, screen rows of source line k and screen columns of source column k), patching a ret over the
   first byte of a line (cut at the bottom, end of a run) or a jmp short over its first word (skipped at the top), at
   the same moments as the assembler and with the same save areas.  Its state stays in the assembler's labels (s_*):
   the helpers share it there.  The compilers have no 64-bit integer type: the 32 x 32-bit product of the top cut is
   written out. */
#include "c2xref.h"
#include "c2res.h"

/* runs the line code at code: esi = source column, edi = screen address, ecx = shade word (two bytes subtracted
   alternately); the assembler's wrapper (L_000469c0) keeps ecx, esi and edi itself.  The C column scaler of
   colscale.h reads the SINTAB code instead of executing it (step 4.C1). */
#include "colscale.h"

#define LINE(b, k) (*(unsigned short *)((b) + 2 * (k)))             /* offset from B of the code of line k */
#define SCALE(b, k) (*(unsigned short *)((b) + 0x102 + 2 * (k)))    /* rows of line k, columns of column k */
#define HEIGHT(c) ((*(int (*)[])&gv->columns)[(c) * 7])                         /* wall height of screen column c */

/* L_00046b9c: from the last line backwards, the 16-bit sum of the line heights; the line after the first one at
   which the sum exceeds over, at most 0x7f (so the last line is cut even when it alone does not reach over) */
static int bottom_cut_line(unsigned char *code, int over)
{
    unsigned char *b = code - 0x204; unsigned short sum = 0; int k = 0x7f;
    for (;;) {
        sum += SCALE(b, k);
        if ((int)sum > over) break;
        if (--k < 0) break;
    }
    k++;
    if (k >= 0x7f) k = 0x7f;
    return k;
}

/* L_00046bd8: from the first line forwards, the first line at which the 16-bit sum exceeds over (0x80: none) */
static int top_skip_lines(unsigned char *code, int over)
{
    unsigned char *b = code - 0x204; unsigned short sum = 0; int k = 0;
    do {
        sum += SCALE(b, k);
        if ((int)sum > over) break;
        k++;
    } while (k < 0x80);
    return k;
}

/* L_00046c10: lines n .. 127 end at once (ret over their first byte, kept in s_scaler_saved_bytes) */
static void cut_lines(unsigned char *code, int n)
{
    unsigned char *b = code - 0x204, *p;
    for (; n < 0x80; n++) {
        p = b + LINE(b, n);
        s_scaler_saved_bytes[n] = *p;
        *p = 0xc3;
    }
}

/* L_00046c44: lines 0 .. n - 1 jump over their code (jmp short over their first word, kept in
   s_scaler_saved_words; the displacement is the low byte of the line length - 2) */
static void skip_lines(unsigned char *code, int n)
{
    unsigned char *b = code - 0x204, *p; int k;
    for (k = 0; k < n; k++) {
        p = b + LINE(b, k);
        s_scaler_saved_words[k] = *(unsigned short *)p;
        p[0] = 0xeb;
        p[1] = (unsigned char)(LINE(b, k + 1) - LINE(b, k) - 2);
    }
}

/* L_00046c90 (b = B): undoes cut_lines, lines 127 down to n */
static void restore_cut(unsigned char *b, int n)
{
    int k;
    for (k = 0x7f; k >= n; k--) b[LINE(b, k)] = s_scaler_saved_bytes[k];
}

/* L_00046cbc (b = B): undoes skip_lines, lines n - 1 down to 0 */
static void restore_skip(unsigned char *b, int n)
{
    int k;
    for (k = n - 1; k >= 0; k--) *(unsigned short *)(b + LINE(b, k)) = s_scaler_saved_words[k];
}

#if defined(PF_VIDEO_LINEAR)
/* lane 5.S (docs/refactor/native-inventory.md section 9, (b)): the sprite columns on linear pixels, built for the SDL
   direct build and the linear host configuration only (the original compilers and the planar configurations compile
   the planar text below).  The draw page's pixels come from the video interface (pf_video_page_pixels: rows of 320
   bytes); the run's first byte column (row offset * 80 + g_sintab_param5 + run column / 4: groups of four pixel
   columns, the unit of the game's view tables and of the SINTAB code) is pixel 4 * offset, each byte column drawn
   into the pixel columns its mask names (column_put, colscale.h).  No plane, port or window address.  The plane-mask
   selections (VPLANES, lane 5.T: pf_video_set_plane_mask on the linear host configuration, none on the direct build) stay where the planar text makes them - the test logs them, and the registers
   are left as the planar routine leaves them while planar routines remain beside this one.
   Proof: the test vsprite and the integration runs on the linear host configuration (make test HOST=1 VIDEO=linear),
   against the expected files the assembler gave. */
#include "pf_video.h"
/* L_000469d8 (see the planar text) */
static void draw_columns(unsigned char *pic, unsigned long shade)
{
    unsigned char *b = P32_GET(s_sprite_scaler_table), *rec = P32_GET(s_sprite_column_ptr), *dst, *end, *start, *src, keep; int k;
    dst = pf_video_page_pixels(vid->draw_page)
          + 4L * (long)(s_sprite_row_offset * 0x50 + g_sintab_param5 + (s_sprite_run_col >> 2));
    k = (s_sprite_run_col & 3) * 8 + s_sprite_run_len;
    s_run_mask_first = g_sintab_block_a_part.run_mask_first[k];
    s_run_mask_mid = g_sintab_block_a_part.run_mask_mid[k];
    s_run_mask_last = g_sintab_block_a_part.run_mask_last[k];
    while (*(short *)rec != 0) {
        end = b + *(unsigned short *)(b + *(short *)rec);
        keep = *end;
        *end = 0xc3;
        start = b + *(unsigned short *)(b + ((short *)rec)[2]);
        src = pic + ((short *)rec)[1];
        rec += 6;
        VPLANES(s_run_mask_first);
        column_scale(start, shade, src, dst, s_run_mask_first);
        if (s_run_mask_mid != 0) {
            VPLANES(s_run_mask_mid);
            column_scale(start, shade, src, dst + 4, s_run_mask_mid);
        }
        if (s_run_mask_last != 0) {
            VPLANES(s_run_mask_last);
            column_scale(start, shade, src, dst + 8, s_run_mask_last);
        }
        *end = keep;
    }
}
#else
/* L_000469d8: draws the run (s_sprite_run_col, s_sprite_run_len) of the picture column at s_sprite_column_ptr:
   records (end line * 2, source offset from pic, start line * 2), ended by a 0 word.  For each record the end line
   gets a ret for the duration, and the scaler runs once per byte of the run (first, middle, last plane mask of
   g_sintab_block_a_part, by run_col & 3 and run_len; a zero middle / last mask leaves that byte out). */
static void draw_columns(unsigned char *pic, unsigned long shade)
{
    unsigned char *b = P32_GET(s_sprite_scaler_table), *rec = P32_GET(s_sprite_column_ptr), *dst, *end, *start, *src, keep; int k;
    dst = (unsigned char *)(VPAGE(vid->draw_page)
                            + (unsigned long)(s_sprite_row_offset * 0x50 + g_sintab_param5 + (s_sprite_run_col >> 2)));
    k = (s_sprite_run_col & 3) * 8 + s_sprite_run_len;
    s_run_mask_first = g_sintab_block_a_part.run_mask_first[k];
    s_run_mask_mid = g_sintab_block_a_part.run_mask_mid[k];
    s_run_mask_last = g_sintab_block_a_part.run_mask_last[k];
    while (*(short *)rec != 0) {
        end = b + *(unsigned short *)(b + *(short *)rec);
        keep = *end;
        *end = 0xc3;
        start = b + *(unsigned short *)(b + ((short *)rec)[2]);
        src = pic + ((short *)rec)[1];
        rec += 6;
        pf_video_set_plane_mask(s_run_mask_first);
        column_scale(start, shade, src, dst);
        if (s_run_mask_mid != 0) {
            pf_video_set_plane_mask(s_run_mask_mid);
            column_scale(start, shade, src, dst + 1);
        }
        if (s_run_mask_last != 0) {
            pf_video_set_plane_mask(s_run_mask_last);
            column_scale(start, shade, src, dst + 2);
        }
        *end = keep;
    }
}

#endif

/* the two shade bytes exchanged (xchg al, ah) */
#define SWAP_SHADE(w) (((w) & 0xffff0000UL) | ((w) & 0xffUL) << 8 | ((w) >> 8 & 0xffUL))

/* L_00046b14: draws the current run; without dither once, and the shade bytes are exchanged for the next run; with
   dither column by column, the bytes exchanged on odd screen columns (s_sprite_run_col / _len restored after) */
static void draw_run(unsigned char *pic)
{
    unsigned long shade, n; int len, col;
    if (g_opt_sprite_dither == 0) {
        draw_columns(pic, s_sprite_shade_word);
        s_sprite_shade_word = SWAP_SHADE(s_sprite_shade_word);
    } else {
        len = s_sprite_run_len; col = s_sprite_run_col;
        shade = s_sprite_shade_word; n = (unsigned long)s_sprite_run_len;
        s_sprite_run_len = 1;
        do {
            draw_columns(pic, (s_sprite_run_col & 1) ? SWAP_SHADE(shade) : shade);
            s_sprite_run_col++;
        } while (--n != 0);
        s_sprite_run_col = col; s_sprite_run_len = len;
    }
}

/* low 32 bits of (a * b + 0x40) >> 8 with the 64-bit product of mul (add / adc / shrd) */
static unsigned long mul_round8(unsigned long a, unsigned long b)
{
    unsigned long lo, hi, m1, m2, c;
    lo = (a & 0xffffUL) * (b & 0xffffUL);
    m1 = (a >> 16) * (b & 0xffffUL); m2 = (a & 0xffffUL) * (b >> 16);
    hi = (a >> 16) * (b >> 16) + (m1 >> 16) + (m2 >> 16);
    c = lo + (m1 << 16); hi += c < lo; lo = c;
    c = lo + (m2 << 16); hi += c < lo; lo = c;
    c = lo + 0x40; hi += c < lo; lo = c;
    return lo >> 8 | hi << 24;
}

/* col: centre screen column; pic: picture id (0x117 .. 0x13a: drawn lower); size: apparent size (tile size >> 3);
   shade_add: added to the shade index; cut: 0, or the part cut off at the top (in 1/256 of 2 * tile rows); depth:
   wall columns at least this high hide the sprite */
void view_draw_scaled_sprite(int col, int pic, int size, int shade_add, int cut, int depth)
{
    unsigned long t, half, rows, shade; unsigned char *p, *b; int top, n, k, first, stop, ofs, e;
    t = (unsigned long)size >> 3;
    shade = ((unsigned long)size & 0xfff8UL) >> 1;
    if ((int)t <= 0) return;
    if ((int)t > g_sintab_tile_count) t = (unsigned long)g_sintab_tile_count;
    if (pic >= 0x117 && pic < 0x13b) {
        half = t << 1; s_sprite_row_offset = (int)half;
        half >>= 3; s_sprite_row_offset += (int)half;
    } else {
        half = t >> 2; s_sprite_row_offset = (int)half;
    }
    t -= half >> 1;
    k = (int)shade + shade_add;
    if (k > g_sintab_shade_max) s_sprite_shade_word = shade = 0;
    else s_sprite_shade_word = shade = P32_GET(gd->shade_table)[k];
    if (shade > 0x808) s_sprite_shade_word = 0x808;
    rows = t << 2;
    P32_SET(s_sprite_scaler_table, (unsigned char *)P32_GET(g->tiles.tile_data[t]));
    if (cut == 0) {
        top = s_sprite_row_offset + ((int)(0x100 - rows) >> 1) + (int)(rows >> 3);
        n = 0x80;
        top += (int)rows;
        if (top > 0x100) n = bottom_cut_line(P32_GET(s_sprite_scaler_table), top - 0x100);
        cut_lines(P32_GET(s_sprite_scaler_table), n);
    } else {
        top = s_sprite_row_offset + (int)(rows >> 3) + ((int)(0x100 - rows) >> 1);
        if (top <= 0) return;
        n = top;
        half = mul_round8(rows << 1, (unsigned long)cut);
        s_sprite_row_offset -= (int)half;
        top = n - (int)half;
        n = -1;
        if (top < 0) n = top_skip_lines(P32_GET(s_sprite_scaler_table), (int)(0UL - (unsigned long)top));
        if (n >= 0) skip_lines(P32_GET(s_sprite_scaler_table), n);
    }
    p = (unsigned char *)res_get(pic, 3) + 2;
    P32_ADD(s_sprite_scaler_table, -(0x204));
    b = P32_GET(s_sprite_scaler_table);
    P32_SET(s_sprite_column_ptr, p);
    /* picture: +0 width W (centre column W / 2), +2 first column, +4 last column, +10 offsets (from p) of the
       columns first .. last.  Left half: columns W / 2 - 1 down to first, screen columns leftwards from col. */
    k = *(unsigned short *)p >> 1;
    first = *(unsigned short *)(p + 2);
    s_sprite_run_col = col;
    ofs = ((k - 1 - first) << 1) + 0xa;
    for (;;) {
        if (--k < first || s_sprite_run_col <= 0) break;
        P32_SET(s_sprite_column_ptr, p + *(unsigned short *)(p + ofs));
        ofs -= 2;
        s_sprite_run_len = SCALE(b, k);
        if (s_sprite_run_len == 0) continue;
        if (s_sprite_run_len == 1) {
            s_sprite_run_col--;
            if (s_sprite_run_col >= g_sintab_param1 || HEIGHT(s_sprite_run_col) >= depth) continue;
            draw_run(p);
            continue;
        }
        if (s_sprite_run_col <= g_sintab_param1) {
            if (s_sprite_run_len > s_sprite_run_col) s_sprite_run_len = s_sprite_run_col;
            s_sprite_run_col -= s_sprite_run_len;
        } else {
            s_sprite_run_col -= s_sprite_run_len;
            s_sprite_run_len = g_sintab_param1 - s_sprite_run_col;
            if (s_sprite_run_len < 1) continue;
        }
        if (HEIGHT(s_sprite_run_col) < depth) {
            if (HEIGHT(s_sprite_run_col + s_sprite_run_len - 1) >= depth) {
                for (e = s_sprite_run_col + s_sprite_run_len - 1; HEIGHT(e) >= depth; e--) s_sprite_run_len--;
            }
            draw_run(p);
            continue;
        }
        if (HEIGHT(s_sprite_run_col + s_sprite_run_len - 1) >= depth) continue;
        for (e = s_sprite_run_col; HEIGHT(e) >= depth; e++) { s_sprite_run_col++; s_sprite_run_len--; }
        draw_run(p);
        break;                          /* only the last column visible: the left half ends here */
    }
    /* right half: columns W / 2 (or first) .. last, screen columns rightwards from col */
    s_sprite_run_col = col;
    stop = *(unsigned short *)(p + 4) + 1;
    first = *(unsigned short *)(p + 2);
    k = (*(unsigned short *)p >> 1) - 1;
    if (first < k) ofs = ((k + 1 - first) << 1) + 0xa;
    else { k = first - 1; ofs = 0xa; }
    s_sprite_run_len = 0;
    for (;;) {
        if (++k >= stop) break;
        s_sprite_run_col += s_sprite_run_len;
        if (s_sprite_run_col >= g_sintab_param1) break;
        P32_SET(s_sprite_column_ptr, p + *(unsigned short *)(p + ofs));
        ofs += 2;
        s_sprite_run_len = SCALE(b, k);
        if (s_sprite_run_len == 0) continue;
        if (s_sprite_run_len == 1) {
            if (s_sprite_run_col < 0 || HEIGHT(s_sprite_run_col) >= depth) continue;
            draw_run(p);
            continue;
        }
        if (s_sprite_run_col < 0) {
            if (-s_sprite_run_col >= s_sprite_run_len) continue;
            s_sprite_run_len += s_sprite_run_col;
            s_sprite_run_col = 0;
        } else if (s_sprite_run_col + s_sprite_run_len > g_sintab_param1) {
            s_sprite_run_len = g_sintab_param1 - s_sprite_run_col;
        }
        if (HEIGHT(s_sprite_run_col) < depth) {
            if (HEIGHT(s_sprite_run_col + s_sprite_run_len - 1) >= depth) {
                for (e = s_sprite_run_col + s_sprite_run_len - 1; HEIGHT(e) >= depth; e--) s_sprite_run_len--;
            }
            draw_run(p);
            continue;
        }
        if (HEIGHT(s_sprite_run_col + s_sprite_run_len - 1) >= depth) continue;
        for (e = s_sprite_run_col; HEIGHT(e) >= depth; e++) { s_sprite_run_col++; s_sprite_run_len--; }
        draw_run(p);
    }
    if (cut == 0) restore_cut(P32_GET(s_sprite_scaler_table), n);
    else if (n >= 0) restore_skip(P32_GET(s_sprite_scaler_table), n);
}
