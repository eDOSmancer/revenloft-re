#include "farproc.h"
/* Module: pal_apply_brightness, pal_fade_out, pal_fade_in, pal_copy, pal_fill, pal_blend_toward, pal_blackout,
   pal_rotate, pal_open_file, pal_load */
/* ---- from build/var/mod/parts/p42150.c */
/* pal_apply_brightness @ 00042150: brighten the 256-colour palette by the light level of the current area (0..63), keeping each colour's hue */
extern char *DAT_0005f050;
void pal_apply_brightness(unsigned char *pal)
{
    int lvl, k, j, max, s, half; unsigned char *p;
    lvl = *(unsigned char *)(DAT_0005f050 + 0x6c);
    if (lvl > 0x3f) lvl = 0x3f;
    if (lvl < 0) lvl = 0;
    if (lvl == 0) return;
    for (k = 0; k <= 0xff; k++) {
        p = pal + k * 3;
        max = 0;
        for (j = 0; j < 3; j++) if (p[j] > max) max = p[j];
        s = 0x3f - max;
        s = (lvl * s + 0x1f) / 0x3f + max;
        half = max >> 1;
        for (j = 0; j < 3; j++) if (s && p[j]) p[j] = (p[j] * s + half) / max;
    }
}

/* ---- from build/var/mod/parts/p42220.c */
extern void pal_blend_toward(unsigned char *pal, int first, int n, int mul, int sh, unsigned char *target); /* module prototype */
/* pal_fade_out: matched 2026-11-10 (s = 7 before the length/offset temporaries: the counter is live there in the original, so ebx is taken and the temporaries get ebp) */
#include <string.h>
extern unsigned char DAT_0005f9d0[];
extern void gfx_set_palette(unsigned char *), sys_quit_disable(void), sys_quit_enable(void);
/* pal_fade_out @ 00042220: fade palette entries from..to of pal towards the colour (r, g, b) in eight steps */
void pal_fade_out(unsigned char *pal, int from, int to, unsigned char r, unsigned char g, unsigned char b)
{
    int n3; int s; unsigned char *src; unsigned char c[3]; unsigned char *dst;
    c[0] = r;
    c[1] = (int)g;
    c[2] = b;
    to = to - from + 1;
    memcpy(DAT_0005f9d0, pal, 0x300);
    s = 7;
    n3 =3 *  to;
    dst = DAT_0005f9d0 + from * 3;
    src = pal + from * 3;
    for (;0 <=  s; s--) {
        pal_blend_toward(DAT_0005f9d0, from, to, s, 3, c);
        gfx_set_palette(DAT_0005f9d0);
        memcpy(dst, src, n3);
    }
    sys_quit_disable();
}

/* ---- from build/var/mod/parts/p422ec.c */
extern void pal_blend_toward(unsigned char *pal, int first, int n, int mul, int sh, unsigned char *target); /* module prototype */
/* pal_fade_in: matched 2026-11-10 (k = 1 before the length/offset temporaries, as in pal_fade_out) */
/* pal_fade_in @ 000422ec: flash palette entries first..last towards colour (r, g, b) in 8 steps, restoring them after each step */
#include <string.h>
extern unsigned char DAT_0005f9d0[0x300];
extern void gfx_set_palette(unsigned char *), sys_quit_enable(void);
void pal_fade_in(unsigned char *pal, int first, int n, unsigned char r, unsigned char g, unsigned char b)
{
    unsigned char col[3]; int k; unsigned char *src; int len; unsigned char *dst;
    col[0] = r;
    col[1] = (int)g;
    col[2] = (int)b;
    n = n - first + 1;
    memcpy((int)DAT_0005f9d0, pal, 0x300);
    k = 1;
    len = n * 3;
    dst = DAT_0005f9d0 + first * 3;
    src = pal + first * 3;
    for (;k <= 8; k =k + 1) {
        pal_blend_toward(DAT_0005f9d0, first, n, k, 3, col);
        gfx_set_palette(DAT_0005f9d0);
        memcpy(dst, src, len);
    }
    sys_quit_enable();
}

/* ---- from build/var/mod/parts/p423bc.c */
/* pal_copy @ 000423bc: copy n palette entries (3 bytes each) from src[si] to dst[di] */
#include <string.h>
void pal_copy(char *dst, int di, char *src, int si, int n)
{
    memcpy(dst + di * 3, src + si * 3, n * 3);
}



/* pal_fill @ 00042404: set n palette entries from pal[start] on to the colour (r, g, b) */
void pal_fill(char *pal, int start, char r, char g, char b, int n)
{
    char c[3]; int i;
    c[0] = r;
    c[1] = g;
    c[2] = b;
    pal += start * 3;
    for (i = 0; i < n; i++) {
        memcpy(pal, c, 3);
        pal += 3;
    }
}

/* ---- from build/var/mod/parts/p42468.c */
/* Matched 2026-11-11 (tie round, found with the 2002 instrument tools/ow1cc.sh, confirmed with 10.0a): pal itself is the pointer and mul is used directly, no local copies. */
void pal_blend_toward(unsigned char *pal, int first, int n, int mul, int sh, unsigned char *target)
{
    int k, j;
    pal += first * 3;
    for (k = 0; k < n; k++)
        for (j = 0; j < 3; j++, pal++) *pal = target[j] + (((*pal - target[j]) * mul) >> sh);
}

/* ---- from build/var/mod/parts/p424cc.c */
extern void pal_fill(char *pal, int start, char r, char g, char b, int n); /* module prototype */
#include <string.h>
extern unsigned char DAT_0005f9d0[];
extern void gfx_set_palette(unsigned char *), sys_quit_disable(void);
/* pal_blackout @ 000424cc: black out the whole working palette and show it */
void pal_blackout(void)
{
    pal_fill(DAT_0005f9d0, 0, 0, 0, 0, 0x100);
    gfx_set_palette(DAT_0005f9d0);
    sys_quit_disable();
}

/* ---- from build/var/mod/parts/p424f8.c */
#include <string.h>
/* pal_rotate @ 000424f8: rotate the n palette entries starting at pal[a + b] down by one (colour cycling) */
void pal_rotate(unsigned char *pal, int a, int b, int n)
{
    unsigned char t[3]; unsigned char *p;
    if (n > 1) {
        p = pal + a * 3 + b * 3;
        n = n * 3 - 3;
        memcpy(t, p, 3);
        memcpy(p, p + 3, n);
        memcpy(p + n, t, 3);
    }
}

/* ---- from build/var/mod/parts/p42588.c */
/* pal_open_file @ 00042588 */
extern int pf_file_open_read(const char *); extern void sys_fatal(const char *);

int pal_open_file(const char *name)
{
    int h = pf_file_open_read(name);
    if (h == -1) sys_fatal("Unable to open palette file");
    return h;
}

/* ---- from build/var/mod/parts/p425b0.c */
extern void pal_apply_brightness(unsigned char *pal); /* module prototype */
extern int pal_open_file(const char *name); /* module prototype */
#define pal_open_file ((int (*)(int))pal_open_file)
/* pal_load @ 000425b0: read n palette entries at index idx from a palette file into buf+off */
 extern void pf_file_seek(int, int, int); extern int pf_file_read(void *, unsigned, int);  extern void pf_file_close(int);
void pal_load(char *buf, int off, int idx, int name, int n)
{
    int h = pal_open_file(name);
    pf_file_seek(idx * 768 + 1, 1, h);
    pf_file_read(buf + off * 3, n * 3, h);
    pal_apply_brightness(buf);
    pf_file_close(h);
}

#undef pal_open_file

/* ---- module data _DATA 0005f9d0-0005fcd0 (docs/data/dataown.CODE2.csv: inferred), generated by tools/data2c.py */
unsigned char DAT_0005f9d0[768] = { 0 };
/* ---- end of module data _DATA */
