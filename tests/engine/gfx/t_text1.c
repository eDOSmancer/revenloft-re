/* Class 3 unit test, CODE.1 (Watcom 9.5b): the text and sprite-grab glue of the engine module m172d0: string widths,
   character drawing with and without the colour map, centred / right / clipped / counted drawing, the sprite grab and
   the handle release, from the unmodified object build/CODE1/cc/M172D0.OBJ.  The resource lookup, the two draw calls,
   the allocator, the block copy and the fatal error are driver-side fakes that log their arguments; the font is a
   buffer with a width table (width of character c = 1 + (c * 7 + 3) % 13) and a header array whose third entry is the
   height.  Every other import is a counted stub.  The output of a case: result, text cursor, and the ordered log. */
/* branch-review: text_width CODE1 (4.X5)
 *   source: src/engine/gfx/text.c at phase3; case ids of tests/expected/code1/text1.txt
 *   if#1    s: taken width.s0.f0 .. width.s5.f2; not taken width.null (-> 0, res_get still called: line null)
 *   loop#1  while (*s): exit at the end of the string width.s1.f0 .. width.s5.f2 (the sum of the widths); not entered width.s0.f0
 *           (the empty string, 0)
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 *   4.X5: today's code: mutate-branches: 2 of 2 killed (CONFIG=modular) - the parameter is char *, the character read as (signed char): the font pointer is loaded after the character (two loads swapped; both read nothing the other writes)
 */
/* branch-review: text_width_n CODE1 (4.X5)
 *   source: src/engine/gfx/text.c at phase3; case ids of tests/expected/code1/text1.txt
 *   if#1    s: taken widthn.s0.f0.n-1 .. widthn.s5.f2.n11; not taken width.null (its second number, 0)
 *   loop#1  while (*s && n): exit at the end of the string widthn.s2.f0.n-1 (65, the whole string) and widthn.s1.f0.n5;
 *           exit at n == 0 widthn.s2.f0.n2 (7) widthn.s2.f0.n5 (24); not entered widthn.s0.f0.n2 (the empty string)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 *   4.X5: today's code: mutate-branches: 3 of 3 killed (CONFIG=modular) - the parameter is char *, the character read as (signed char): the font pointer is loaded after the character (two loads swapped; both read nothing the other writes)
 */
/* branch-review: text_draw_string CODE1 (4.X5)
 *   source: src/engine/gfx/text.c at phase3; case ids of tests/expected/code1/text1.txt
 *   if#1    s: taken string.map0.s0 .. string.map1.s5; not taken nullstr.string (res_get alone, the cursor stays)
 *   loop#1  while (*s): exit at the end of the string string.map0.s1 .. string.map1.s5; not entered string.map0.s0
 *   if#2    g_text_colour: taken string.map1.s1 .. string.map1.s5 (remap(...) with the colour map); not taken string.map0.s1 ..
 *           string.map0.s5 (image(...))
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 *   cases added: nullstr.string (4.X5)
 *   4.X5: today's code: mutate-branches: 3 of 3 killed (CONFIG=modular) - the parameter is char *, the character read as (signed char): the font pointer is loaded after the character (two loads swapped; both read nothing the other writes)
 */
/* branch-review: text_draw_string_n CODE1 (4.X5)
 *   source: src/engine/gfx/text.c at phase3; case ids of tests/expected/code1/text1.txt
 *   if#1    s: taken stringn.map0.s0.n0 .. stringn.map1.s5.n8; not taken nullstr.stringn (res_get alone, the cursor stays)
 *   loop#1  while (*s && max_chars): exit at the count stringn.map0.s3.n4 (four characters drawn) and at once
 *           stringn.map0.s3.n0; exit at the end of the string stringn.map0.s1.n8; not entered stringn.map0.s0.n4
 *   if#2    g_text_colour: taken stringn.map1.s3.n4 (remap); not taken stringn.map0.s3.n4 (image)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   cases added: nullstr.stringn (4.X5)
 *   4.X5: today's code: mutate-branches: 4 of 4 killed (CONFIG=modular) - the parameter is char *, the character read as (signed char): the font pointer is loaded after the character (two loads swapped; both read nothing the other writes)
 */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* covers: text_width text_width_n text_char_width text_font_height text_draw_char text_draw_string text_draw_string_n text_draw_centred text_draw_right text_draw_at text_draw_clipped gfx_grab_sprite res_sprite_free */
extern int text_width(signed char *s, int font), text_width_n(signed char *s, int font, int n), text_char_width(signed char c, int id), text_font_height(int n);
extern void text_draw_char(int c, int font), text_draw_string(signed char *s, int font), text_draw_string_n(signed char *s, int font, int n);
extern void text_draw_centred(int x, int y, int w, char *s, int font), text_draw_right(int a, int b, char *c, int d), text_draw_at(int a, int b, char *c, int d);
extern void text_draw_clipped(int x, int y, unsigned char *s, int font, int w);
extern void *gfx_grab_sprite(int pg, int x, int y, int w, int key);
extern void res_sprite_free(int a);
extern void text_set_pos(int a, int b); extern void text_set_colour(int v); extern int text_get_row(void), text_get_col(void);
static char lg[2000]; static unsigned ll; static int ln; static unsigned long lcrc;
static void put(const char *s) { unsigned l = (unsigned)strlen(s); lcrc = t_crc(lcrc, s, l + 1); ln++; if (ll + l + 2 < sizeof lg) { if (ll) lg[ll++] = ' '; memcpy(lg + ll, s, l + 1); ll += l; } }
static void lreset(void) { ll = 0; lg[0] = 0; ln = 0; lcrc = 0; }
static void lprint(const char *label) { char t[260]; strncpy(t, lg, 250); t[250] = 0; t_line("%s n=%d crc=%08lx | %s%s", label, ln, lcrc, t, ll > 250 ? " ..." : ""); }
/* the font block, with 128 zero bytes in front of it: a character from 0x80 on is read as signed and indexes the width table
   up to 128 bytes ahead of its start (B160) - lane 5.E: those bytes were the driver's statics in front of the block, in
   the compiler's order (zero under the original compiler and gcc, not under clang) */
static unsigned char fontmem[128 + 4 + 256];
#define fontbuf (fontmem + 128)
static unsigned short fonthdr[4] = { 0x1111, 0x2222, 0x0c, 0x3333 };
static unsigned char pool[600]; static unsigned pooln;
void *res_get(int a, int b) { char t[40]; sprintf(t, "res_get(%d,%d)", a, b); put(t); return fontbuf; }
void gfx_draw_image(int c, int x, int y, int h) { char t[60]; sprintf(t, "image(%d,%d,%d,%s)", c, x, y, h ? "H" : "0"); put(t); }
void gfx_draw_image_remap(int c, int x, int y, int h, int m) { char t[60]; sprintf(t, "remap(%d,%d,%d,%s,%d)", c, x, y, h ? "H" : "0", m); put(t); }
void *pf_mem_alloc(int n) { char t[40]; void *p = pool + pooln; sprintf(t, "alloc(%d)", n); put(t); pooln += (n + 7) & ~7; return p; }
void pf_mem_free(void *p) { char t[40]; sprintf(t, "free(@%d)", (int)((unsigned char *)p - pool)); put(t); }
void sys_fatal(char *m) { char t[80]; sprintf(t, "fatal(%s)", m); put(t); }
int pf_video_sprite_data_size(int a, int b, int c, int d, int e) { char t[60]; sprintf(t, "size(%d,%d,%d,%d,%d)", a, b, c, d, e); put(t); return b * c + a; }
void gfx_get_block(unsigned char *dst, int pg, int x, int y, int w) { char t[60]; sprintf(t, "getblock(%d,%d,%d,%d,%s)", pg, x, y, w, dst ? "D" : "0"); put(t); if (dst) dst[0] ^= 0; }
#ifdef TEST_MODULAR
#include "pf_host.h"                       /* step 3.13: the engine's services registered with the platform and res (as */
#include "res_host.h"                      /* sys_register_hooks does) */
static void register_host(void)
{
    struct pf_host_ops h;
    memset(&h, 0, sizeof h); h.fatal = sys_fatal; pf_set_host_ops(&h);
}
#endif
int main(void)
{
    static const char *strs[] = { "", "A", "HELLO WORLD", "ZZZ 123", "\x80\xc3\xff x", "THE QUICK BROWN FOX JUMPS" };
    int i, k, f, r, n, bad = 0; char nm[48]; extern int g_text_colour; unsigned char *p;
    t_stub_counting = 1;
#ifdef TEST_MODULAR
    register_host();
#endif
    for (i = 0; i < 256; i++) fontbuf[4 + i] = (unsigned char)(1 + (i * 7 + 3) % 13);
    P32_SET(*(P32T(ushort) *)fontbuf, fonthdr);
    for (k = 0; k < 6; k++) for (f = 0; f < 3; f++) {
        lreset(); r = text_width((signed char *)strs[k], f); sprintf(nm, "width.s%d.f%d -> %d", k, f, r); lprint(nm);
        lreset(); r = text_width((signed char *)strs[k], 7); (void)r;
        for (n = -1; n <= 12; n += 3) { lreset(); r = text_width_n((signed char *)strs[k], f + 1, n); t_line("widthn.s%d.f%d.n%d -> %d (%d calls)", k, f, n, r, ln); }
    }
    lreset(); t_line("width.null -> %d %d", text_width(0, 1), text_width_n(0, 1, 5)); lprint("null");
    for (i = 0; i < 256; i += 17) { lreset(); r = text_char_width((signed char)i, 3); t_line("charw.%d -> %d", i, r); }
    lreset(); t_line("height -> %d", text_font_height(5)); lprint("height");
    /* character drawing, colour map off and on, negative characters, the cursor advances by the width */
    for (k = 0; k < 2; k++) for (i = -3; i < 300; i += 61) {
        g_text_colour = k ? 77 : 0; text_set_pos(10 + i, 20); lreset(); text_draw_char(i, 2); sprintf(nm, "char.map%d.c%d", k, i); lprint(nm);
        if (i < 0)      /* a negative character reads its width in front of the table: here byte 4 + i of the font block, a byte of the */
            t_line("  cursor %d,20+font[%d]%s", text_get_row(), 4 + i, text_get_col() == 20 + fontbuf[4 + i] ? "" : " (NOT)");   /* pointer at its start (B160) */
        else t_line("  cursor %d,%d", text_get_row(), text_get_col());
    }
    for (k = 0; k < 2; k++) for (i = 0; i < 6; i++) {
        g_text_colour = k ? 5 : 0; text_set_pos(3, 4); lreset(); text_draw_string((signed char *)strs[i], 1); sprintf(nm, "string.map%d.s%d", k, i); lprint(nm); t_line("  cursor %d,%d", text_get_row(), text_get_col());
        for (n = 0; n <= 8; n += 4) { text_set_pos(3, 4); lreset(); text_draw_string_n((signed char *)strs[i], 1, n); sprintf(nm, "stringn.map%d.s%d.n%d", k, i, n); lprint(nm); t_line("  cursor %d,%d", text_get_row(), text_get_col()); }
    }
    g_text_colour = 0;
    for (i = 0; i < 6; i++) for (n = 0; n < 3; n++) {
        static const int ww[] = { 0, 40, 200 };
        text_set_pos(0, 0); lreset(); text_draw_centred(11, 22, ww[n], (char *)strs[i], 2); sprintf(nm, "centred.s%d.w%d", i, ww[n]); lprint(nm); t_line("  cursor %d,%d", text_get_row(), text_get_col());
        text_set_pos(0, 0); lreset(); text_draw_right(31, 100, (char *)strs[i], 2); sprintf(nm, "right.s%d", i); lprint(nm); t_line("  cursor %d,%d", text_get_row(), text_get_col());
        text_set_pos(0, 0); lreset(); text_draw_at(5, 6, (char *)strs[i], 2); sprintf(nm, "at.s%d", i); lprint(nm); t_line("  cursor %d,%d", text_get_row(), text_get_col());
        g_text_colour = n ? 9 : 0; text_set_pos(0, 0); lreset(); text_draw_clipped(8, 9, (unsigned char *)strs[i], 2, ww[n]); sprintf(nm, "clipped.s%d.w%d", i, ww[n]); lprint(nm); t_line("  cursor %d,%d", text_get_row(), text_get_col());
        g_text_colour = 0;
    }
    lreset(); text_draw_centred(1, 2, 3, 0, 1); text_draw_right(1, 2, 0, 1); text_draw_clipped(1, 2, 0, 1, 50); lprint("null strings");
    /* lane 4.X5: a null string handed to the two string drawers themselves (the callers above return before them) */
    text_set_pos(3, 4); lreset(); text_draw_string(0, 1); lprint("nullstr.string"); t_line("  cursor %d,%d", text_get_row(), text_get_col());
    text_set_pos(3, 4); lreset(); text_draw_string_n(0, 1, 3); lprint("nullstr.stringn"); t_line("  cursor %d,%d", text_get_row(), text_get_col());
    /* the sprite grab: valid and invalid alignment, with / without a key colour */
    for (i = 0; i < 8; i++) {
        static const int x[] = { 0, 4, 8, 3, 0, 12, 16, 0 }, y[] = { 0, 10, 20, 5, 7, 9, 0, 1 }, w[] = { 8, 16, 24, 8, 12, 32, 8, 40 }, key[] = { 0xff, 0, 7, 0xff, 3, 0xff, 255, 1 };
        lreset(); pooln = 0; p = (unsigned char *)gfx_grab_sprite(1, x[i], y[i], w[i], key[i]); sprintf(nm, "grab.s%d", i); lprint(nm);
        t_line("  header %02x%02x %02x%02x %02x%02x %02x %02x", p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7]);
        lreset(); res_sprite_free((int)p); lprint("  free");
    }
    t_line("stubs reached:"); t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
