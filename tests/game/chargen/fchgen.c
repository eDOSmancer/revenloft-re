/* Scripted fakes for the class 3 tests of the character generator (CODE.1), declarations repeated in t_chgen2.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "t.h"
/* declarations shared with tests/unit/fchgen.c (the runner copies only t.h next to the sources: no header of its own) */
void flogv(const char *name, const char *kinds, ...);   /* append "name(args)"; kinds: i = int, p = pointer (printed P or 0) */
void flog_reset(void);
static void put(const char *s);
void flogs(const char *name, int a, int b, const char *s, int d) { char t[160]; sprintf(t, "%s(%d,%d,\"%.60s\",%d)", name, a, b, s, d); put(t); }
void flog_print(const char *label);          /* one line: label, call count, CRC of the whole log, the first 330 characters */
extern int flog_n;
extern unsigned long flog_crc;

struct fev { int ret, x, y, btn; };          /* one poll of the mouse: return value and the drawn position / buttons it leaves */
void fscript_poll(const struct fev *e, int n);   /* the scripted cursor_poll_buttons; running out of events ends the test */
void fscript_keys(const int *k, int n);          /* pf_key_peek / pf_key_wait; a 0 is one poll without a key; run out: 0 for 40 calls, then the test ends */
void fscript_file(const char *name, const unsigned char *img, unsigned n);   /* the one file pf_file_open_read finds */
extern int nearest_calls; extern unsigned char fout[4096]; extern unsigned fout_n;                     /* what pf_file_write received */
extern unsigned fticks;                                                       /* pf_ticks advances by 5 per call */
extern int ftext_w;                                                           /* width text_width returns per character */

static char logbuf[3000]; static unsigned loglen; int flog_n; unsigned long flog_crc;
void flog_reset(void) { logbuf[0] = 0; loglen = 0; flog_n = 0; flog_crc = 0; }
static void put(const char *s)
{
    flog_crc = t_crc(flog_crc, s, strlen(s) + 1); flog_n++;
    { unsigned l = strlen(s); if (loglen + l + 2 < sizeof logbuf) { if (loglen) logbuf[loglen++] = ' '; memcpy(logbuf + loglen, s, l + 1); loglen += l; } }
}
void flogv(const char *name, const char *kinds, ...)
{
    va_list ap; char t[120], u[20]; int i, v;
    va_start(ap, kinds); strcpy(t, name); strcat(t, "(");
    for (i = 0; kinds[i]; i++) { v = va_arg(ap, int); if (i) strcat(t, ","); if (kinds[i] == 'p') strcat(t, v ? "P" : "0"); else { sprintf(u, "%d", v); strcat(t, u); } }
    strcat(t, ")"); va_end(ap); put(t);
}
void flog_print(const char *label)
{
    char t[336]; strncpy(t, logbuf, 330); t[330] = 0;
    t_line("%s n=%d crc=%08lx | %s%s", label, flog_n, flog_crc, t, loglen > 330 ? " ..." : "");
}
static void say(const char *fmt, int a, int b, int c, int d) { char t[200]; sprintf(t, fmt, a, b, c, d); put(t); }
static void sayn(const char *fmt, const char *s, int a, int b, int c, int d) { char t[200]; sprintf(t, fmt, s, a, b, c, d); put(t); }
static void die(const char *why) { t_line("SCRIPT ENDED: %s", why); t_prop("script", 0); t_done(); exit(1); }

/* cursor poll script */
extern short g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;
static const struct fev *evs; static int nev, iev;
void fscript_poll(const struct fev *e, int n) { evs = e; nev = n; iev = 0; }
int cursor_poll_buttons(void)
{
    if (iev >= nev) die("cursor_poll_buttons");
    g_cursor_drawn_x = (short)evs[iev].x; g_cursor_drawn_y = (short)evs[iev].y; g_cursor_drawn_buttons = (short)evs[iev].btn;
    return evs[iev++].ret;
}
/* keys */
static const int *keys; static int nkeys, ikey, idle;
void fscript_keys(const int *k, int n) { keys = k; nkeys = n; ikey = 0; idle = 0; }
int pf_key_peek(void)
{
    if (ikey < nkeys && keys[ikey] == 0) { ikey++; say("key_peek=0", 0, 0, 0, 0); return 0; }   /* a 0 in the script: no key at this poll (4.S14) */
    if (ikey < nkeys) { say("key_peek=%d", keys[ikey], 0, 0, 0); return keys[ikey]; }
    if (++idle > 40) die("pf_key_peek");
    return 0;
}
int pf_key_wait(void) { if (ikey < nkeys) { say("key_get=%d", keys[ikey], 0, 0, 0); return keys[ikey++]; } if (++idle > 40) die("pf_key_get"); return 0; }
unsigned fticks;
unsigned pf_ticks(void) { fticks += 5; return fticks; }
/* files: up to three scripted files; a file opened for reading gets the handle 5, 6, 7 in script order; any other handle reads the first */
static const char *fname[3]; static const unsigned char *fimg[3]; static unsigned fn[3], fpos[3]; static int nfile;
int nearest_calls; unsigned char fout[4096]; unsigned fout_n;
void fscript_file(const char *name, const unsigned char *img, unsigned n) { nfile = 1; fname[0] = name; fimg[0] = img; fn[0] = n; fpos[0] = 0; fout_n = 0; }
void fscript_file2(const char *name, const unsigned char *img, unsigned n) { if (nfile < 3) { fname[nfile] = name; fimg[nfile] = img; fn[nfile] = n; fpos[nfile] = 0; nfile++; } }
static int fidx(int fd) { return (fd >= 5 && fd < 5 + nfile) ? fd - 5 : 0; }
int pf_file_open_read(char *name)
{
    int i, r = -1;
    for (i = 0; i < nfile; i++) if (strcmp(name, fname[i]) == 0) { r = 5 + i; fpos[i] = 0; }
    sayn("open_read(%s)=%d", name, r, 0, 0, 0); return r;
}
int pf_file_create(char *name) { sayn("create(%s)", name, 0, 0, 0, 0); return 6; }
int pf_file_open_rw(char *name) { sayn("open_rw(%s)", name, 0, 0, 0, 0); return 7; }
void pf_file_delete(char *name) { sayn("delete(%s)", name, 0, 0, 0, 0); }
void pf_file_close(int fd) { say("close(%d)", fd, 0, 0, 0); }
int pf_file_seek(int pos, int how, int fd) { say("seek(%d,%d,%d)", pos, how, fd, 0); if (how == 0) fpos[fidx(fd)] = pos; return pos; }
int pf_file_read(void *buf, unsigned n, int fd)
{
    unsigned i; int x = fidx(fd); say("read(%d,%d)", n, fd, 0, 0);
    for (i = 0; i < n; i++) ((unsigned char *)buf)[i] = (nfile && fimg[x] && fpos[x] + i < fn[x]) ? fimg[x][fpos[x] + i] : 0xe7;
    fpos[x] += n; return n;
}
int pf_file_write(void *buf, unsigned n, int fd)
{
    say("write(%d,%d)", n, fd, 0, 0);
    if (fout_n + n <= sizeof fout) { memcpy(fout + fout_n, buf, n); fout_n += n; }
    return n;
}
/* allocator, resources, text metrics */
static unsigned char pool[40000]; static unsigned pooln; static unsigned char resbuf[64], spritebuf[64];
void fset_res(int w, int h) { resbuf[4] = (unsigned char)w; resbuf[5] = (unsigned char)(w >> 8); resbuf[6] = (unsigned char)h; }
void fpool_reset(void) { pooln = 0; }
void *pf_mem_alloc(int n) { void *p = pool + pooln; say("mem_alloc(%d)=@%d", n, pooln, 0, 0); pooln += (n + 7) & ~7; if (pooln > sizeof pool) die("pool"); return p; }
void pf_mem_free(int p) { say("mem_free(@%d)", (int)((unsigned char *)p - pool), 0, 0, 0); if (pooln > 2000) pooln = 0; }
int res_get(int a, int b) { say("res_get(%d,%d)", a, b, 0, 0); return (int)resbuf; }
void *gfx_grab_sprite(int a, int b, int c, int d, int e) { say("grab_sprite(%d,%d,%d,%d)", a, b, c, d); (void)e; return spritebuf; }
int ftext_w = 6;
int text_width(char *s, int font) { int w = (int)strlen(s) * ftext_w; say("text_width(%d)=%d", font, w, 0, 0); return w; }
int text_char_width(int c, int font) { say("text_char_width(%d,%d)", c, font, 0, 0); return ftext_w; }
int text_get_col(void) { return 17; }
void text_draw_centred(int x, int y, int w, char *s, int font) { char t[160]; sprintf(t, "text_draw_centred(%d,%d,%d,\"%.60s\",%d)", x, y, w, s, font); put(t); }
char *str_int_to_dec(int v) { static char b[16]; sprintf(b, "%d", v); say("str_int_to_dec(%d)", v, 0, 0, 0); return b; }
void sys_fatal(char *msg) { sayn("sys_fatal(%s)", msg, 0, 0, 0, 0); }
void sys_init(char *a, int b) { sayn("sys_init(%s,%d)", a, b, 0, 0, 0); }
void ui_set_msgbox_style(char *a, int b, int c) { sayn("ui_set_msgbox_style(%s,%d,%d)", a, b, c, 0, 0); }
void pal_load_colours(unsigned char *dst, int i, int k, char *name, int n)
{
    int j; sayn("pal_load_colours(%s,%d,%d,%d)", name, i, k, n, 0);
    for (j = 0; j < 768; j++) dst[j] = (unsigned char)((j * 7 + (j / 3) * 5 + 3) & 0x3f);     /* a fixed palette */
}
void colormatch_build(unsigned char *pal) { say("colormatch_build(%d)", pal[3] + pal[100], 0, 0, 0); }
unsigned char colormatch_nearest(unsigned char r, unsigned char g, unsigned char b, int x) { nearest_calls++; return (unsigned char)(r * 3 + g * 5 + b + x); }
void gfx_set_colour_map(unsigned char *m) { say("gfx_set_colour_map(%d)", (int)(m[5] + 256 * m[77]), 0, 0, 0); }
void pf_dos_print(char *s) { sayn("dos_print(%s)", s, 0, 0, 0, 0); }
