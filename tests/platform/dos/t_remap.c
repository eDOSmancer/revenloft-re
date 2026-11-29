/* Class 1 unit test, CODE.1 (Watcom 9.5b): the colour remaps of sprites.  Unmodified objects of the build: the
   assembler VGA module a19ca0 (only pf_video_sprite_remap is called), the scaled blit module a1c7a0 (gfx_set_colour_map) and
   m184d0 (gfx_remap_picture); generated stubs for the rest.
   pf_video_sprite_remap(k, table, sprite)  remap frame k of a sprite strip in place through a 256-byte table; header: u16 frame
       size at +0, u16 frame count at +2, flags byte at +7 (bit 7: keyed - the first byte of the frame is the key colour,
       bytes equal to it are left alone), frames from +8.  (Keyed frames: the loop runs once more than the frame has
       bytes after the key, so the first byte of whatever follows is looked at - see the "overrun" cases.)
   gfx_remap_picture(table, sprite)  pf_video_sprite_remap for every frame 0 .. n-1
   gfx_set_colour_map(table)  copy the 256-byte table into the colour map of the scaled blits (a1c7a0's data, reached
       through the fixture label in the next data: fix/mapend.asm)
   The sprite buffer has guard bytes on both sides; nothing outside the remapped frames may change. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: pf_video_sprite_remap gfx_remap_picture gfx_set_colour_map */
extern void pf_video_sprite_remap(int k, unsigned char *tab, unsigned char *spr);
extern void gfx_remap_picture(unsigned char *tab, unsigned char *spr);
extern void gfx_set_colour_map(unsigned char *tab);
extern unsigned char fix_after_map;

static unsigned char buf[1100];
static unsigned char tab[256], orig[1100];

static void mktab(int kind, int seed)
{
    int i;
    t_seed(seed * 77 + kind);
    for (i = 0; i < 256; i++) switch (kind) {
        case 0: tab[i] = (unsigned char)i; break;
        case 1: tab[i] = (unsigned char)(255 - i); break;
        case 2: tab[i] = (unsigned char)t_rand_n(256); break;
        default: tab[i] = (unsigned char)(i ^ 0x5a);
    }
}
/* a strip at buf+16: header, n frames of size sz, keyed flag; random pixels; guards 0xee around */
static unsigned char *mkspr(int n, int sz, int keyed, int seed)
{
    unsigned char *s = buf + 16; int i, tot = 8 + n * sz;
    memset(buf, 0xee, sizeof buf); t_seed(seed);
    s[0] = (unsigned char)sz; s[1] = (unsigned char)(sz >> 8); s[2] = (unsigned char)n; s[3] = 0; s[4] = 4; s[5] = 0; s[6] = 3; s[7] = (unsigned char)(keyed ? 0x80 : 0);
    for (i = 8; i < tot; i++) s[i] = (unsigned char)t_rand_n(keyed ? 7 : 256);
    return s;
}

int main(void)
{
    int n, sz, keyed, k, kind, i, bad = 0; unsigned char *s; unsigned long c;
    static const int sizes[] = { 1, 2, 3, 5, 64, 300 };   /* size 0 is not tested: the loop is a do-while on ecx, 2^32 passes */

    /* pf_video_sprite_remap: frame k only; the rest of the buffer unchanged except (keyed) one byte read past the frame */
    for (kind = 0; kind < 4; kind++) for (keyed = 0; keyed < 2; keyed++) for (n = 0; n < 6; n++) {
        sz = sizes[n]; mktab(kind, n + keyed);
        for (k = 0; k < 3; k++) {
            s = mkspr(3, sz, keyed, 1000 + n * 10 + k); memcpy(orig, buf, sizeof buf);
            pf_video_sprite_remap(k, tab, s);
            { int lo = 16 + 8 + k * sz, hi = lo + sz, ch = 0, outside = 0, over = 0;
              for (i = 0; i < (int)sizeof buf; i++) if (buf[i] != orig[i]) { ch++; if (keyed && i == hi) over++; else if (i < lo || i >= hi) outside++; }
              if (outside) bad++;
              t_line("sprite.t%d.%s.sz%d.k%d changed=%d outside=%d overrun=%d crc=%08lx", kind, keyed ? "keyed" : "plain", sz, k, ch, outside, over, t_crc(0, buf, sizeof buf)); }
        }
    }
    /* keyed overrun: the key colour 0 of the last frame, with a following byte that is not 0 / is the key */
    for (k = 0; k < 2; k++) {
        mktab(1, 3); s = mkspr(1, 4, 1, 5); s[8] = 9; s[9] = 9; s[10] = 3; s[11] = 9; s[12] = (unsigned char)(k ? 9 : 4);
        pf_video_sprite_remap(0, tab, s);
        t_line("overrun.%d frame=%02x%02x%02x%02x next=%02x", k, s[8], s[9], s[10], s[11], s[12]);
    }
    /* gfx_remap_picture = remap_sprite over every frame: compare with the loop of calls, and with frames of different counts */
    for (kind = 0; kind < 4; kind++) for (keyed = 0; keyed < 2; keyed++) for (n = 0; n < 5; n++) {
        static unsigned char buf2[1100];
        sz = sizes[n]; mktab(kind, 9 + n);
        s = mkspr(3, sz, keyed, 200 + n); memcpy(buf2, buf, sizeof buf); memcpy(orig, buf, sizeof buf);
        for (k = 0; k < 3; k++) pf_video_sprite_remap(k, tab, buf2 + 16);
        gfx_remap_picture(tab, s);
        if (memcmp(buf, buf2, sizeof buf) != 0) bad++;
        c = t_crc(0, buf, sizeof buf);
        t_line("picture.t%d.%s.sz%d crc=%08lx", kind, keyed ? "keyed" : "plain", sz, c);
    }
    /* frame count in the header decides: 0 frames changes nothing, 1 frame only the first */
    for (n = 0; n < 3; n++) {
        mktab(1, 1); s = mkspr(3, 5, 0, 77); s[2] = (unsigned char)n; memcpy(orig, buf, sizeof buf);
        gfx_remap_picture(tab, s);
        t_line("picture.count%d crc=%08lx", n, t_crc(0, buf, sizeof buf));
    }
    /* gfx_set_colour_map: identity at the start, then seeded tables; the map is the 256 bytes in front of the fixture label */
    { unsigned char *map = &fix_after_map - 256; int ident = 1;
      for (i = 0; i < 256; i++) if (map[i] != i) ident = 0;
      t_check("colour map found (identity before the first call)", ident, 1);
      for (kind = 0; kind < 4; kind++) { mktab(kind, 3); gfx_set_colour_map(tab);
        t_line("colourmap.t%d same=%d crc=%08lx next=%08lx", kind, memcmp(map, tab, 256) == 0, t_crc(0, map, 256), *(unsigned long *)&fix_after_map);
        if (memcmp(map, tab, 256) != 0) bad++; } }
    t_check("property failures", bad, 0);
    return t_done();
}
