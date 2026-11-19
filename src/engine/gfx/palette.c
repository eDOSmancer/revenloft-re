/* @fragment CODE1:m1be70:1 */
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
/* Palette routines of the title / character creation program: brightness adjustment, fades to and
   from a colour, copy / fill / blend / rotate of palette ranges and loading of palette blocks from a file.
   Palettes are 256 entries of 3 bytes (R, G, B, 6 bits each, values 0..63).
   Main entry points: pal_fade_out, pal_fade_in, pal_load_colours, pal_blackout. */

/* Brightens the palette `pal` (256 entries) by the configured brightness level (config byte 0x6c, clamped
   to 0..63; 0 leaves the palette alone). Each colour is first raised towards full intensity by
   (0x3f - peak) * level / 0x3f, then its components are rescaled so that its hue is kept. */
extern unsigned char *g_cfg;
void pal_apply_brightness(unsigned char *pal) { int peak; unsigned char *comp; int entry; int val; int c; int level; unsigned char *row; int j; level = g_cfg[0x6c]; if (level > 0x3f) level = 0x3f; if (level < 0) level = 0; if (level) for (entry = 0; entry <= 0xff; entry++) { peak = 0; row = pal + entry * 3; for (j = 0; j < 3; j++) { val = row[j]; if (val > peak) peak = val; } val = 0x3f - peak; j = (val * level + 0x1f) / 0x3f + peak; for (c = 0; c < 3; c++) if (j && *(comp = row + c)) *comp = (*comp * j + (peak >> 1)) / peak; } }
/* @fragment CODE2:m42150:1 */
#include "farproc.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2pf.h"
/* Palette routines of the engine: brightness adjustment, fades to and from a colour, colour cycling, loading a
   palette from the COLORS file.  Palettes are 256 entries of three bytes (red, green, blue; VGA 6-bit values 0..63).
   Entry points: pal_load, pal_fade_out, pal_fade_in, pal_blackout, pal_rotate.  Owns the working palette g_pal_work. */

/* Brightens the 256-colour palette pal in place by the configured brightness level (byte 0x6c of the configuration
   block, clamped to 0..63; 0 leaves the palette alone).  For every entry the brightest component max is raised
   towards 63 by level/63 of the gap and the other components are scaled by the same factor, which keeps the hue. */
extern char *g_cfg;
void pal_apply_brightness(unsigned char *pal)
{
    int level, entry, comp, brightest, new_brightest, half; unsigned char *rgb;
    level = *(unsigned char *)(g_cfg + 0x6c);
    if (level > 0x3f) level = 0x3f;
    if (level < 0) level = 0;
    if (level == 0) return;
    for (entry = 0; entry <= 0xff; entry++) {
        rgb = pal + entry * 3;
        brightest = 0;
        for (comp = 0; comp < 3; comp++) if (rgb[comp] > brightest) brightest = rgb[comp];
        new_brightest = 0x3f - brightest;
        new_brightest = (level * new_brightest + 0x1f) / 0x3f + brightest;
        half = brightest >> 1;
        for (comp = 0; comp < 3; comp++) if (new_brightest && rgb[comp]) rgb[comp] = (rgb[comp] * new_brightest + half) / brightest;
    }
}
/* @fragment CODE1:m1be70:2 */

/* Fades palette entries first..last of `pal` from their real colours to the colour (r, g, b) in eight
   steps, displaying each step through the working palette (reverse of pal_fade_in). `pal` itself stays
   untouched. Calls sys_quit_disable() afterwards. */
extern void pal_copy(unsigned char *, int, unsigned char *, int, int), pal_blend_toward(unsigned char *, int, int, int, int, unsigned char *), gfx_set_palette(unsigned char *), sys_quit_disable(void); extern unsigned char g_pal_work[];
void pal_fade_out(unsigned char *pal, int first, int last, unsigned char r, unsigned char g, unsigned char b) { int step; unsigned char target[3]; target[0] = r; target[1] = g; target[2] = b; last = last - first + 1; pal_copy(g_pal_work, 0, pal, 0, 0x100); for (step = 7; step >= 0; step--) { pal_blend_toward(g_pal_work, first, last, step, 3, target); gfx_set_palette(g_pal_work); pal_copy(g_pal_work, first, pal, first, last); } sys_quit_disable(); }
/* @fragment CODE2:m42150:2 */

#include <string.h>
extern unsigned char g_pal_work[];
extern void gfx_set_palette(unsigned char *);
/* Fades palette entries from..last (inclusive) of pal towards the colour (r, g, b) in eight steps, showing each step
   on screen (g_pal_work is the displayed copy: blend multiplier 7/8 down to 0/8 of the original, the entries being
   restored from pal after every step), then disables the quit key (sys_quit_disable) - the caller re-enables it
   with pal_fade_in.  The entry pal itself is not modified.  The parameter last_entry is reused as the entry count.
   STANDIN: the counter is initialised before the length and offset temporaries and the temporaries are declared in
   this order so that the counter gets ebx and the temporaries ebp; the (int) cast on g is as in the original. */
void pal_fade_out(unsigned char *pal, int from, int last_entry, unsigned char r, unsigned char g, unsigned char b)
{
    int byte_count; int step; unsigned char *src; unsigned char target[3]; unsigned char *dst;
    target[0] = r;
    target[1] = (int)g;
    target[2] = b;
    last_entry = last_entry - from + 1;
    memcpy(g_pal_work, pal, 0x300);
    step = 7;
    byte_count =3 *  last_entry;
    dst = g_pal_work + from * 3;
    src = pal + from * 3;
    for (;0 <=  step; step--) {
        pal_blend_toward(g_pal_work, from, last_entry, step, 3, target);
        gfx_set_palette(g_pal_work);
        memcpy(dst, src, byte_count);
    }
    sys_quit_disable();
}
/* @fragment CODE1:m1be70:3 */

/* Fades palette entries first..last of `pal` from the colour (r, g, b) up to their real colours in eight
   steps, displaying each step through the working palette. `pal` itself stays untouched.
   Calls sys_quit_enable() afterwards. */
extern void pal_copy(unsigned char *, int, unsigned char *, int, int), pal_blend_toward(unsigned char *, int, int, int, int, unsigned char *), gfx_set_palette(unsigned char *), sys_quit_enable(void); extern unsigned char g_pal_work[];
void pal_fade_in(unsigned char *pal, int first, int last, unsigned char r, unsigned char g, unsigned char b) { int step; unsigned char target[3]; target[0] = r; target[1] = g; target[2] = b; last = last - first + 1; pal_copy(g_pal_work, 0, pal, 0, 0x100); for (step = 1; step <= 8; step++) { pal_blend_toward(g_pal_work, first, last, step, 3, target); gfx_set_palette(g_pal_work); pal_copy(g_pal_work, first, pal, first, last); } sys_quit_enable(); }
/* @fragment CODE2:m42150:3 */

/* Fades palette entries first..last_entry (inclusive) of pal from the colour (r, g, b) up to their real values in
   eight steps (blend multiplier 1/8 .. 8/8), showing each step; then re-enables the quit key (sys_quit_enable).
   last_entry is reused as the entry count.
   STANDIN: step counter initialised ahead of the length/offset temporaries as in pal_fade_out; the (int) casts on
   g, b and g_pal_work exist only to reproduce the original code generation. */
void pal_fade_in(unsigned char *pal, int first, int last_entry, unsigned char r, unsigned char g, unsigned char b)
{
    unsigned char target[3]; int step; unsigned char *src; int byte_count; unsigned char *dst;
    target[0] = r;
    target[1] = (int)g;
    target[2] = (int)b;
    last_entry = last_entry - first + 1;
    memcpy((int)g_pal_work, pal, 0x300);
    step = 1;
    byte_count = last_entry * 3;
    dst = g_pal_work + first * 3;
    src = pal + first * 3;
    for (;step <= 8; step =step + 1) {
        pal_blend_toward(g_pal_work, first, last_entry, step, 3, target);
        gfx_set_palette(g_pal_work);
        memcpy(dst, src, byte_count);
    }
    sys_quit_enable();
}
/* @fragment CODE1:m1be70:4 */

/* Copies `count` palette entries from src[src_first] to dst[dst_first]. */
void *memcpy(void *, const void *, unsigned);
void pal_copy(unsigned char *dst, int dst_first, unsigned char *src, int src_first, int count) { memcpy(dst + dst_first * 3, src + src_first * 3, count * 3); }
/* @fragment CODE2:m42150:4 */

/* Copies count palette entries from src[src_index ..] to dst[dst_index ..]. */
void pal_copy(char *dst, int dst_index, char *src, int src_index, int count)
{
    memcpy(dst + dst_index * 3, src + src_index * 3, count * 3);
}
/* @fragment CODE1:m1be70:5 */

/* Sets `count` palette entries starting at index `first` to the colour (r, g, b). */
void *memcpy(void *, const void *, unsigned);
extern void gfx_set_palette(unsigned char *), sys_quit_disable(void); extern unsigned char g_pal_work[];
void pal_fill(unsigned char *pal, int first, unsigned char r, unsigned char g, unsigned char b, int count)
{
    unsigned char colour[3]; int k;
    colour[0] = r; colour[1] = g; colour[2] = b;
    pal += first * 3;
    for (k = 0; k < count; k++, pal += 3) memcpy(pal, colour, 3);
}
/* @fragment CODE2:m42150:5 */

/* Sets count palette entries of pal, starting at index start, to the colour (r, g, b). */
void pal_fill(char *pal, int start, char r, char g, char b, int count)
{
    char colour[3]; int i;
    colour[0] = r;
    colour[1] = g;
    colour[2] = b;
    pal += start * 3;
    for (i = 0; i < count; i++) {
        memcpy(pal, colour, 3);
        pal += 3;
    }
}
/* @fragment CODE1:m1be70:6 */

/* Moves `count` palette entries starting at index `first` of `pal` a fraction of the way towards the
   colour `target` (3 bytes): v = target + ((v - target) * mul >> shift). With mul = 2^shift nothing
   changes, with mul = 0 the entries become the target colour. The fades use shift = 3. */
void pal_blend_toward(unsigned char *pal, int first, int count, int mul, int shift, unsigned char *target) { int j, c; int val; pal += first * 3; for (j = 0; j < count; j++) for (c = 0; c < 3; c++, pal++) { val = target[c] + (((*pal - target[c]) * mul) >> shift); *pal = val; } }
/* @fragment CODE2:m42150:6 */

/* Moves count palette entries of pal, starting at index first, towards the colour target (three bytes):
   v = target + (((v - target) * mul) >> shift) per component, so mul / 2^shift is the share of the old colour that
   remains (the fades use shift 3).  STANDIN: pal itself is advanced and mul used directly, no local copies. */
void pal_blend_toward(unsigned char *pal, int first, int count, int mul, int shift, unsigned char *target)
{
    int entry, comp;
    pal += first * 3;
    for (entry = 0; entry < count; entry++)
        for (comp = 0; comp < 3; comp++, pal++) *pal = target[comp] + (((*pal - target[comp]) * mul) >> shift);
}
/* @fragment CODE1:m1be70:7 */

/* Fills the working palette with black, shows it and calls sys_quit_disable(). */
void pal_blackout(void)
{
    pal_fill(g_pal_work, 0, 0, 0, 0, 0x100);
    gfx_set_palette(g_pal_work);
    sys_quit_disable();
}
/* @fragment CODE2:m42150:7 */

/* Blacks out the whole working palette, shows it, and disables the quit key (see pal_fade_out). */
void pal_blackout(void)
{
    pal_fill(g_pal_work, 0, 0, 0, 0, 0x100);
    gfx_set_palette(g_pal_work);
    sys_quit_disable();
}
/* @fragment CODE1:m1be70:8 */

/* Colour cycling: rotates `count` palette entries starting at pal[first + offset] down by one
   (entry 1 moves to 0, ..., the first entry moves to the end). Nothing happens for count <= 1. */
void pal_rotate(unsigned char *pal, int first, int offset, int count)
{
    unsigned char saved[3]; unsigned char *start;
    if (count > 1) {
        start = pal + first * 3 + offset * 3;
        count = count * 3 - 3;
        memcpy(saved, start, 3);
        memcpy(start, start + 3, count);
        memcpy(start + count, saved, 3);
    }
}
/* @fragment CODE2:m42150:8 */

/* Colour cycling: rotates the count entries starting at pal[a + b] down by one place (the first entry moves to the
   end).  Does nothing for fewer than two entries. */
void pal_rotate(unsigned char *pal, int a, int b, int count)
{
    unsigned char first_colour[3]; unsigned char *entries;
    if (count > 1) {
        entries = pal + a * 3 + b * 3;
        count = count * 3 - 3;
        memcpy(first_colour, entries, 3);
        memcpy(entries, entries + 3, count);
        memcpy(entries + count, first_colour, 3);
    }
}
/* @fragment CODE1:m1be70:9 */

/* Opens the palette file `file_name` for reading and returns its handle; fatal error
   "Unable to open palette file" if that fails. */
extern int pf_file_open_read(char *); extern void sys_fatal(char *);
int pal_open_file(char *file_name) { int fd = pf_file_open_read(file_name); if (fd == -1) sys_fatal("Unable to open palette file"); return fd; }
/* @fragment CODE2:m42150:9 */

/* Opens the palette file name for reading and returns the handle; a failure is a fatal error. */
extern int pf_file_open_read(const char *); extern void sys_fatal(const char *);

int pal_open_file(const char *name)
{
    int handle = pf_file_open_read(name);
    if (handle == -1) sys_fatal("Unable to open palette file");
    return handle;
}
/* @fragment CODE1:m1be70:10 */

/* Loads `count` palette entries of block `block` of the palette file `file_name` (blocks of 0x300 bytes
   after one leading byte) to dst[first], applies the configured brightness to dst and closes the file. */
extern int pal_open_file(char *); extern void pf_file_seek(int, int, int), pf_file_read(void *, int, int), pal_apply_brightness(unsigned char *), pf_file_close(int);
void pal_load_colours(unsigned char *dst, int first, int block, char *file_name, int count) { int fd = pal_open_file(file_name); pf_file_seek(block * 0x300 + 1, 1, fd); pf_file_read(dst + first * 3, count * 3, fd); pal_apply_brightness(dst); pf_file_close(fd); }
/* @fragment CODE2:m42150:10 */

/* STANDIN: pal_load takes the file name as an int; the macro casts pal_open_file to a function taking an int so the
   call passes the argument without a conversion, as the original code does. */
#define pal_open_file ((int (*)(int))pal_open_file)
/* Reads count palette entries of palette number palette_index from the palette file name (the COLORS file: a 1-byte
   header, then 768 bytes per palette) into buf starting at entry buf_index, applies the brightness setting to the
   buffer (pal_apply_brightness(buf): the whole palette from the start of buf) and closes the file. */
 extern void pf_file_seek(int, int, int); extern int pf_file_read(void *, unsigned, int);  extern void pf_file_close(int);
void pal_load(char *buf, int buf_index, int palette_index, int name, int count)
{
    int handle = pal_open_file(name);
    pf_file_seek(palette_index * 768 + 1, 1, handle);
    pf_file_read(buf + buf_index * 3, count * 3, handle);
    pal_apply_brightness(buf);
    pf_file_close(handle);
}
