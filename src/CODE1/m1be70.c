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

/* Fades palette entries first..last of `pal` from their real colours to the colour (r, g, b) in eight
   steps, displaying each step through the working palette (reverse of pal_fade_in). `pal` itself stays
   untouched. Calls sys_quit_disable() afterwards. */
extern void pal_copy(unsigned char *, int, unsigned char *, int, int), pal_blend_toward(unsigned char *, int, int, int, int, unsigned char *), gfx_set_palette(unsigned char *), sys_quit_disable(void); extern unsigned char g_pal_work[];
void pal_fade_out(unsigned char *pal, int first, int last, unsigned char r, unsigned char g, unsigned char b) { int step; unsigned char target[3]; target[0] = r; target[1] = g; target[2] = b; last = last - first + 1; pal_copy(g_pal_work, 0, pal, 0, 0x100); for (step = 7; step >= 0; step--) { pal_blend_toward(g_pal_work, first, last, step, 3, target); gfx_set_palette(g_pal_work); pal_copy(g_pal_work, first, pal, first, last); } sys_quit_disable(); }

/* Fades palette entries first..last of `pal` from the colour (r, g, b) up to their real colours in eight
   steps, displaying each step through the working palette. `pal` itself stays untouched.
   Calls sys_quit_enable() afterwards. */
extern void pal_copy(unsigned char *, int, unsigned char *, int, int), pal_blend_toward(unsigned char *, int, int, int, int, unsigned char *), gfx_set_palette(unsigned char *), sys_quit_enable(void); extern unsigned char g_pal_work[];
void pal_fade_in(unsigned char *pal, int first, int last, unsigned char r, unsigned char g, unsigned char b) { int step; unsigned char target[3]; target[0] = r; target[1] = g; target[2] = b; last = last - first + 1; pal_copy(g_pal_work, 0, pal, 0, 0x100); for (step = 1; step <= 8; step++) { pal_blend_toward(g_pal_work, first, last, step, 3, target); gfx_set_palette(g_pal_work); pal_copy(g_pal_work, first, pal, first, last); } sys_quit_enable(); }

/* Copies `count` palette entries from src[src_first] to dst[dst_first]. */
void *memcpy(void *, const void *, unsigned);
void pal_copy(unsigned char *dst, int dst_first, unsigned char *src, int src_first, int count) { memcpy(dst + dst_first * 3, src + src_first * 3, count * 3); }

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

/* Moves `count` palette entries starting at index `first` of `pal` a fraction of the way towards the
   colour `target` (3 bytes): v = target + ((v - target) * mul >> shift). With mul = 2^shift nothing
   changes, with mul = 0 the entries become the target colour. The fades use shift = 3. */
void pal_blend_toward(unsigned char *pal, int first, int count, int mul, int shift, unsigned char *target) { int j, c; int val; pal += first * 3; for (j = 0; j < count; j++) for (c = 0; c < 3; c++, pal++) { val = target[c] + (((*pal - target[c]) * mul) >> shift); *pal = val; } }

/* Fills the working palette with black, shows it and calls sys_quit_disable(). */
void pal_blackout(void)
{
    pal_fill(g_pal_work, 0, 0, 0, 0, 0x100);
    gfx_set_palette(g_pal_work);
    sys_quit_disable();
}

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

/* Opens the palette file `file_name` for reading and returns its handle; fatal error
   "Unable to open palette file" if that fails. */
extern int pf_file_open_read(char *); extern void sys_fatal(char *);
int pal_open_file(char *file_name) { int fd = pf_file_open_read(file_name); if (fd == -1) sys_fatal("Unable to open palette file"); return fd; }

/* Loads `count` palette entries of block `block` of the palette file `file_name` (blocks of 0x300 bytes
   after one leading byte) to dst[first], applies the configured brightness to dst and closes the file. */
extern int pal_open_file(char *); extern void pf_file_seek(int, int, int), pf_file_read(void *, int, int), pal_apply_brightness(unsigned char *), pf_file_close(int);
void pal_load_colours(unsigned char *dst, int first, int block, char *file_name, int count) { int fd = pal_open_file(file_name); pf_file_seek(block * 0x300 + 1, 1, fd); pf_file_read(dst + first * 3, count * 3, fd); pal_apply_brightness(dst); pf_file_close(fd); }

/* Working copy of the palette used by the fades. */
unsigned char g_pal_work[768] = { 0 };
