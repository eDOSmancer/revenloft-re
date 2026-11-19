/* @modular CODE1 */
extern int g_text_row;
extern int g_text_col;
extern unsigned char *g_text_font;
#include "c1chgen.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1text.h"
#include "vmode.h"
#include "rescodes.h"
#pragma pack(1)
#pragma pack()
#pragma pack()
#include "records.h"
/* @fragment CODE1:m172d0:27 */

#include <i86.h>
/* Adds k to every character of the string s in place (string obfuscation); returns s (0 stays 0). */
char *str_shift_chars(char *s, char k) { char *start; start = s; if (s) while (*s) { *s += k; s++; } return start; }
/* @modular CODE2 */
extern int g_text_row;
extern int g_text_col;
extern unsigned char *g_text_font;
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2text.h"
#include "rescodes.h"
#include <string.h>
#pragma pack(1)
#pragma pack()
#pragma pack()
#include <string.h>
#pragma pack(1)
#pragma pack()
#pragma pack()
/* @fragment CODE2:m3f960:26 */

/* Adds k to every character of the string s in place (string obfuscation); returns s (0 stays 0). */
char *str_shift_chars(char *str, char k)
{
    char *start = str;
    if (str) while (*str) { *str += k; str++; }
    return start;
}
/* @fragment CODE1:m172d0:28 */

/* Returns the width in pixels of the string s in font number font (sum of the glyph widths; 0 for a null string).
   Also makes that font current (g_text_font). */
extern unsigned char *res_get(int, int); extern unsigned char *g_text_font;
int text_width(signed char *s, int font) { int width; g_text_font = res_get(font, 0); width = 0; if (s) while (*s) { width += (g_text_font + FONT_WIDTHS_OFFSET)[*s]; s++; } return width; }
/* @fragment CODE2:m3f960:27 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
/* Returns the width in pixels of the string s in font number font (sum of the glyph widths; 0 for a null string).
   Also makes that font current (g_text_font).  Expanded inline into the centre and right-align routines. */
int text_width(signed char *s, int font)
{
    int width;
    g_text_font = res_get(font, 0);
    width = 0;
    if (s) while (*s) { width += g_text_font[*s + FONT_WIDTHS_OFFSET]; s++; }
    return width;
}
/* @fragment CODE1:m172d0:29 */

/* Like text_width, but only the first n characters count. */
int text_width_n(signed char *s, int font, int n) { int width; g_text_font = res_get(font, 0); width = 0; if (s) while (*s && n) { width += (g_text_font + FONT_WIDTHS_OFFSET)[*s]; s++; n--; } return width; }
/* @fragment CODE2:m3f960:28 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Like text_width, but only the first n characters count. */
int text_width_n(signed char *s, int font, int n)
{
    int width;
    g_text_font = res_get(font, 0);
    width = 0;
    if (s) while (*s && n) { width += g_text_font[*s++ + FONT_WIDTHS_OFFSET]; n--; }
    return width;
}
/* @fragment CODE1:m172d0:30 */

/* Returns the width in pixels of character c in font number font (also makes that font current). */
int text_char_width(signed char c, int font) { unsigned char *font_data = res_get(font, 0); g_text_font = font_data; return font_data[c + FONT_WIDTHS_OFFSET]; }
/* @fragment CODE2:m3f960:29 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Returns the width in pixels of character c in font number font. */
int text_char_width(int c, int font)
{
    g_text_font = res_get(font, 0);
    return g_text_font[(signed char)c + FONT_WIDTHS_OFFSET];
}
/* @fragment CODE1:m172d0:31 */

/* Selects font number font and returns its glyph height (the 16-bit value at offset 4 of its sprite set). */
int text_font_height(int font) { g_text_font = res_get(font, 0); return (*(unsigned short **)g_text_font)[2]; }
/* @fragment CODE2:m3f960:30 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Returns the glyph height of the font (the 16-bit value at offset 4 of its sprite set). */
int text_font_height(int font)
{
    g_text_font = res_get(font, 0);
    return *(unsigned short *)(*(char **)g_text_font + 4);
}
/* @fragment CODE1:m172d0:32 */

/* Draws character c at the text position (g_text_row, g_text_col) in font number font, remapped to the text colour
   (g_text_colour) when that is nonzero, and advances the column by the glyph width. */
extern void gfx_draw_image_remap(int, int, int, int, int), gfx_draw_image(int, int, int, int);
void text_draw_char(int c, int font) { g_text_font = res_get(font, 0); if (g_text_colour) gfx_draw_image_remap((signed char)c, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour); else gfx_draw_image((signed char)c, g_text_row, g_text_col, *(int *)g_text_font); g_text_col += *(g_text_font + FONT_WIDTHS_OFFSET + (signed char)c); }
/* @fragment CODE2:m3f960:31 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Draws character c at the text position (g_text_row, g_text_col) in font number font, remapped to colour
   g_text_colour when that is nonzero, and advances the column by the glyph width. */
void text_draw_char(int c, int font)
{
    g_text_font = res_get(font, 0);
    if (g_text_colour) gfx_draw_image_remap((signed char)c, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour);
    else gfx_draw_image((signed char)c, g_text_row, g_text_col, *(int *)g_text_font);
    g_text_col += g_text_font[(signed char)c + FONT_WIDTHS_OFFSET];
}
/* @fragment CODE1:m172d0:33 */

/* Draws the string s at the text position in font number font in the current text colour; the position advances
   along the string. */
void text_draw_string(signed char *s, int font) { g_text_font = res_get(font, 0); if (s) while (*s) { if (g_text_colour) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour); else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font); g_text_col += (g_text_font + FONT_WIDTHS_OFFSET)[*s]; s++; } }
/* @fragment CODE2:m3f960:32 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Draws the string s at the text position (g_text_row, g_text_col) in the current text colour; the position advances along the string. */
void text_draw_string(signed char *s, int font)
{
    g_text_font = res_get(font, 0);
    if (s) while (*s) {
        if (g_text_colour) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour);
        else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font);
        g_text_col += g_text_font[*s + FONT_WIDTHS_OFFSET];
        s++;
    }
}
/* @fragment CODE1:m172d0:34 */

/* Draws at most max_chars characters of the string s (like text_draw_string). */
void text_draw_string_n(signed char *s, int font, int max_chars)
{
    g_text_font = res_get(font, 0);
    if (s) while (*s && max_chars) {
        if (g_text_colour) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour);
        else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font);
        g_text_col += *(g_text_font + FONT_WIDTHS_OFFSET + *s);
        s++;
        max_chars--;
    }
}
/* @fragment CODE2:m3f960:33 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Draws at most n characters of the string s (like text_draw_string). */
void text_draw_string_n(signed char *s, int font, int max_chars)
{
    g_text_font = res_get(font, 0);
    if (s) while (*s && max_chars) {
        if (g_text_colour) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour);
        else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font);
        g_text_col += g_text_font[*s + FONT_WIDTHS_OFFSET];
        s++;
        max_chars--;
    }
}

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
/* @fragment CODE1:m172d0:35 CODE2:m3f960:34 */

/* Sets the text position (row, column in pixels). */
void text_set_pos(int row, int col) { g_text_row = row; g_text_col = col; }
/* @fragment CODE1:m172d0:36 */

/* Draws the string s in font number font on `row`, centred in the span of span_width pixels that starts at column
   `left`. */
extern int text_width(char *, int); extern void text_draw_string(char *, int);
void text_draw_centred(int row, int left, int span_width, char *s, int font) { if (s) { g_text_font = res_get(font, 0); g_text_row = row; g_text_col = left + ((span_width - text_width(s, font)) >> 1); text_draw_string(s, font); } }
/* @fragment CODE2:m3f960:35 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Draws the string s in font number font on row, centred in the span of width pixels that starts at column left. */
void text_draw_centred(int row, int left, int span_width, signed char *s, int font)
{
    int text_w;
    if (s) {
        g_text_font = res_get(font, 0);
        g_text_row = row;
        text_w = text_width(s, font);
        g_text_col = left + ((span_width - text_w) >> 1);
        text_draw_string(s, font);
    }
}

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
/* @fragment CODE1:m172d0:37 CODE2:m3f960:36 */

/* Returns the text row. */
int text_get_row(void) { return g_text_row; }
/* @fragment CODE2:m3f960:37 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
/* @fragment CODE1:m172d0:38 CODE2:m3f960:38 */

/* Returns the text column (where the next glyph goes). */
int text_get_col(void) { return g_text_col; }
/* @fragment CODE2:m3f960:39 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
/* @fragment CODE1:m172d0:39 CODE2:m3f960:40 */

/* Sets the text colour (0 = draw the glyphs unchanged, else remap them to this colour). */
void text_set_colour(int colour) { g_text_colour = colour; }
/* @fragment CODE1:m172d0:40 */

/* Draws the string s so that it ends at column right_col (right-aligned) on `row`; nothing for a null string. */
void text_draw_right(int row, int right_col, int s, int font) { if (s) { text_set_pos(row, right_col - text_width(s, font)); text_draw_string(s, font); } }
/* @fragment CODE2:m3f960:41 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Draws the string s so that it ends at column right_col (right-aligned) on row. */
void text_draw_right(int row, int right_col, signed char *s, int font)
{
    int text_w;
    if (s) { text_w = text_width(s, font); text_draw_at(row, right_col - text_w, s, font); }
}
/* @fragment CODE1:m172d0:41 */

/* Draws the string s at (row, col). */
void text_draw_at(int row, int col, int s, int font) { text_set_pos(row, col); text_draw_string(s, font); }
/* @fragment CODE2:m3f960:42 */

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Draws the string s at (row, col). */
void text_draw_at(int row, int col, signed char *s, int font)
{
    g_text_row = row; g_text_col = col;
    text_draw_string(s, font);
}
/* @fragment CODE1:m172d0:42 */

/* Draws the string s at (row, col) in font number font, stopping before the first glyph that would not fit in the
   remaining `room` pixels. */
void text_draw_clipped(int row, int col, unsigned char *s, int font, int room)
{
    text_set_pos(row, col);
    g_text_font = res_get(font, 0);
    if (s) {
        room -= g_text_font[*s + FONT_WIDTHS_OFFSET];
        while (*s && room > 0) {
            if (g_text_colour) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour);
            else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font);
            g_text_col += (g_text_font + FONT_WIDTHS_OFFSET)[*s];
            s++;
            room -= g_text_font[*s + FONT_WIDTHS_OFFSET];
        }
    }
}
/* @fragment CODE2:m3f960:43 */

extern unsigned char *res_get(int, int); extern void gfx_draw_image_remap(int, int, int, int, int), gfx_draw_image(int, int, int, int);
extern int g_text_row, g_text_col, g_text_colour; extern unsigned char *g_text_font;
/* Draws the string s at row y, column x in font f, stopping before the first glyph that would not fit in the
   remaining width w pixels. */
void text_draw_clipped(int y, int x, unsigned char *s, int font, int room)
{
    g_text_row = y;
    g_text_col = x;
    g_text_font = res_get(font, 0);
    if (s == 0) return;
    room -= g_text_font[*s + FONT_WIDTHS_OFFSET];
    while (*s && room > 0) {
        if (g_text_colour) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour);
        else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font);
        g_text_col += g_text_font[*s + FONT_WIDTHS_OFFSET];
        room -= g_text_font[s[1] + FONT_WIDTHS_OFFSET];
        s++;
    }
}
