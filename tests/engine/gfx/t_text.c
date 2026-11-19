/* TWIN TEST: the text functions of m3f960 (CODE.1: m172d0): widths and drawing of strings in a font, unmodified objects.
   Fakes (logging): res_get(font, 0) returns one of two font blocks (block layout of the game: the first four bytes hold the pointer to
   the glyph sprite set, the width of glyph c is the byte at +4+c, c a signed char, so that glyphs 0x80..0xff use the bytes before the
   pointer; the driver fills all widths with seeded random values 1..12 and never uses the characters 0xfc..0xff, whose widths
   would be the pointer bytes), gfx_draw_image(c, row, col, set) and gfx_draw_image_remap(c, row, col, set, colour) (log).
   text_width / text_width_n / text_char_width / text_font_height / text_draw_char / text_draw_string / text_draw_string_n / text_draw_centred /
   text_draw_right / text_draw_at / text_draw_clipped over strings with plain and high characters, both fonts, colour 0 and non-zero,
   a null string, counts and widths around the boundaries.  The cursor words g_text_row / g_text_col are printed after each case.
   text_draw_clipped indexes the widths with the UNSIGNED character (bytes 0x80..0xff read the widths above +0x84 instead of the ones
   below the block start): recorded as found. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: text_width text_width_n text_char_width text_font_height text_draw_char text_draw_string text_draw_string_n text_draw_centred text_draw_right text_draw_at text_draw_clipped */
extern int text_width(signed char *s, int font), text_width_n(signed char *s, int font, int n), text_char_width(int c, int font), text_font_height(int font);
extern void text_draw_char(int c, int font), text_draw_string(signed char *s, int font), text_draw_string_n(signed char *s, int font, int n);
extern void text_draw_centred(int a, int b, int c, signed char *s, int font), text_draw_right(int a, int b, signed char *s, int font), text_draw_at(int a, int b, signed char *s, int font);
extern void text_draw_clipped(int y, int x, unsigned char *s, int f, int w);
extern void text_set_colour(int);
extern int g_text_row, g_text_col;

static unsigned char blk[2][512]; static unsigned char setobj[2][16];
static char lg[2000]; static int ln, nget; static int get_font, get_grp;
unsigned char *res_get(int font, int grp)
{
    unsigned char *b = blk[font & 1] + 256; nget++; get_font = font; get_grp = grp; return b;
}
static const char *which(int set) { return set == (int)setobj[0] ? "A" : set == (int)setobj[1] ? "B" : "?"; }
void gfx_draw_image(int c, int row, int col, int set) { ln += sprintf(lg + ln, "I%d,%d,%d,%s;", c, row, col, which(set)); }
void gfx_draw_image_remap(int c, int row, int col, int set, int colour) { ln += sprintf(lg + ln, "R%d,%d,%d,%s,%d;", c, row, col, which(set), colour); }

int main(void)
{
    static const char *strs[] = { "", "A", "Hello World", "The quick brown fox", "\x80\x90\xc9\xfb z\x7f", "\xe9\xe8 \x81" };
    static const int cols[] = { 0, 5 }, ns[] = { 0, 1, 2, 5, 100 }, ws[] = { -5, 0, 1, 5, 12, 13, 30, 60, 200 };
    int f, s, c, k, i, ck; unsigned long crc;
    t_stub_counting = 1;
    for (f = 0; f < 2; f++) {
        t_seed(300 + f); for (i = 0; i < 512; i++) blk[f][i] = (unsigned char)(1 + t_rand_n(12));
        { int sp = (int)setobj[f]; memcpy(blk[f] + 256, &sp, 4); }
        memset(setobj[f], 0, 16); setobj[f][4] = (unsigned char)(8 + 3 * f); setobj[f][5] = 0;
    }
    for (f = 0; f < 2; f++) {
        for (s = 0; s < 6; s++) {
            char str[40]; int w0, w1, w2, w3, w4; strcpy(str, strs[s]);
            nget = 0; w0 = text_width((signed char *)str, f); w1 = text_width_n((signed char *)str, f, 0); w2 = text_width_n((signed char *)str, f, 1);
            w3 = text_width_n((signed char *)str, f, 3); w4 = text_width_n((signed char *)str, f, 99);
            t_line("width.f%d.s%d w=%d n0=%d n1=%d n3=%d n99=%d gets=%d font=%d grp=%d", f, s, w0, w1, w2, w3, w4, nget, get_font, get_grp);
        }
        t_line("width.f%d null w=%d n=%d", f, text_width(0, f), text_width_n(0, f, 5));
        crc = 0; for (c = 0; c < 256; c++) { if (c >= 0xfc) continue; crc = t_crc_long(crc, text_char_width(c, f)); }
        t_line("charwidth.f%d crc=%08lx a=%d tilde=%d c200=%d", f, crc, text_char_width('A', f), text_char_width('~', f), text_char_width(0xc8, f));
        t_line("height.f%d %d (-1 would be a bad font)", f, text_font_height(f));
    }
    for (f = 0; f < 2; f++) for (ck = 0; ck < 2; ck++) {
        text_set_colour(cols[ck]);
        for (c = 0; c < 256; c += 17) { if (c >= 0xfc) continue; ln = 0; lg[0] = 0; g_text_row = 11; g_text_col = 7; text_draw_char(c, f); t_line("char.f%d.k%d c=%d log=%s row=%d col=%d", f, ck, c, lg, g_text_row, g_text_col); }
        for (s = 0; s < 6; s++) {
            char str[40]; strcpy(str, strs[s]);
            ln = 0; lg[0] = 0; g_text_row = 3; g_text_col = 20; text_draw_string((signed char *)str, f);
            t_line("string.f%d.k%d.s%d n=%d crc=%08lx first=%.40s row=%d col=%d", f, ck, s, (int)strlen(str), t_crc(0, lg, ln), lg, g_text_row, g_text_col);
            for (k = 0; k < 5; k++) {
                ln = 0; lg[0] = 0; g_text_row = 3; g_text_col = 20; text_draw_string_n((signed char *)str, f, ns[k]);
                t_line("stringn.f%d.k%d.s%d.n%d crc=%08lx len=%d col=%d", f, ck, s, ns[k], t_crc(0, lg, ln), ln, g_text_col);
            }
            for (k = 0; k < 9; k++) {
                ln = 0; lg[0] = 0; text_draw_clipped(30 + s, 40 + k, (unsigned char *)str, f, ws[k]);
                t_line("clipped.f%d.k%d.s%d.w%d crc=%08lx first=%.30s row=%d col=%d", f, ck, s, ws[k], t_crc(0, lg, ln), lg, g_text_row, g_text_col);
            }
            ln = 0; lg[0] = 0; text_draw_at(50 + s, 60, (signed char *)str, f); t_line("at.f%d.k%d.s%d crc=%08lx row=%d col=%d", f, ck, s, t_crc(0, lg, ln), g_text_row, g_text_col);
            ln = 0; lg[0] = 0; text_draw_centred(70 + s, 10, 100 + 5 * s, (signed char *)str, f); t_line("centred.f%d.k%d.s%d crc=%08lx row=%d col=%d w=%d", f, ck, s, t_crc(0, lg, ln), g_text_row, g_text_col, text_width((signed char *)str, f));
            ln = 0; lg[0] = 0; text_draw_centred(70 + s, 10, 5, (signed char *)str, f); t_line("centred narrow.f%d.k%d.s%d crc=%08lx col=%d", f, ck, s, t_crc(0, lg, ln), g_text_col);
            ln = 0; lg[0] = 0; text_draw_right(90 + s, 200, (signed char *)str, f); t_line("right.f%d.k%d.s%d crc=%08lx row=%d col=%d", f, ck, s, t_crc(0, lg, ln), g_text_row, g_text_col);
        }
        /* null strings: nothing drawn; the draw-at variant still moves the cursor; the clipped / centred / right ones differ */
        g_text_row = 1; g_text_col = 2; ln = 0; text_draw_string(0, f); text_draw_string_n(0, f, 3); t_line("null.f%d.k%d plain row=%d col=%d drawn=%d", f, ck, g_text_row, g_text_col, ln);
        g_text_row = 1; g_text_col = 2; text_draw_at(8, 9, 0, f); t_line("null.f%d.k%d at row=%d col=%d drawn=%d", f, ck, g_text_row, g_text_col, ln);
        g_text_row = 1; g_text_col = 2; text_draw_centred(8, 9, 50, 0, f); t_line("null.f%d.k%d centred row=%d col=%d", f, ck, g_text_row, g_text_col);
        g_text_row = 1; g_text_col = 2; text_draw_right(8, 9, 0, f); t_line("null.f%d.k%d right row=%d col=%d", f, ck, g_text_row, g_text_col);
        g_text_row = 1; g_text_col = 2; text_draw_clipped(8, 9, 0, f, 50); t_line("null.f%d.k%d clipped row=%d col=%d drawn=%d", f, ck, g_text_row, g_text_col, ln);
    }
    text_set_colour(0);
    return t_done();
}
