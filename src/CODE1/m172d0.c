/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
volatile unsigned char g_lzss_sprite_mode;
unsigned char g_lzss_done;
short g_pad_000389cc;   /* no code references it */
char *g_lzss_sprite_set;
char *g_lzss_row_len;
int g_pad_000389c0;   /* no code references it */
int g_pad_000389bc;   /* no code references it */
int g_lzss_sprite_hdr;
int g_lzss_dst;
int g_pad_000389a8[3];   /* no code references it */
int g_lzss_row_buf;
int g_pad_000389a0;   /* no code references it */
int g_lzss_row_fill;
int g_pad_00038998;   /* no code references it */
unsigned char *g_lzss_sprite_index;
int g_text_row;
int g_text_col;
unsigned char *g_text_font;
/* BSS end */
/* Module: stream_set_file, stream_begin, stream_refill, stream_get_byte, lzss_put_byte, lzss_unpack_start, stream_read, stream_get_rle_byte, stream_read_rle, stream_read_raw, res_sprite_load, res_sprite_free, sprite_set_size, gfx_grab_sprite, gfx_grab_sprite_into, res_font_load, res_font_free, str_shift_chars, text_width, text_width_n, text_char_width, text_font_height, text_draw_char, text_draw_string, text_draw_string_n, text_set_pos, text_draw_centred, text_get_row, text_get_col, text_set_colour, text_draw_right, text_draw_at, text_draw_clipped */
#include "vmode.h"
#define g_vmode_cols (g_vmode.cols)
/* ---- from build/var/mod/parts/p172d0.c */
/* stream_set_file */
extern int g_text_colour;
void stream_set_file(int v) { g_text_colour = v; }

/* ---- from build/var/mod/parts/p172e0.c */
/* stream_begin: refill the read buffer up to the next 1 KB file boundary */
extern int pf_file_seek(int, int, int), pf_file_read(void *, int, int); extern int g_text_colour, g_stream_left; extern unsigned char g_stream_buf[], *g_stream_ptr;
void stream_begin(void) { int n = 0x400 - (pf_file_seek(0, 1, g_text_colour) & 0x3ff); g_stream_left = pf_file_read(g_stream_buf, n, g_text_colour); g_stream_ptr = g_stream_buf; }

/* ---- from build/var/mod/parts/p17328.c */
/* stream_refill */
extern int pf_file_read(void *, int, int); extern int g_stream_left, g_text_colour; extern unsigned char g_stream_buf[], *g_stream_ptr;
void stream_refill(void) { if (!g_stream_left) { g_stream_left = pf_file_read(g_stream_buf, 0x400, g_text_colour); g_stream_ptr = g_stream_buf; } }

/* ---- from build/var/mod/parts/p17360.c */
/* stream_get_byte */
extern void stream_refill(void); extern int g_stream_left; extern unsigned char *g_stream_ptr;
unsigned short stream_get_byte(void) { unsigned char *p; unsigned short c; if (!g_stream_left) stream_refill(); p = g_stream_ptr; g_stream_left--; c = *p; g_stream_ptr = p + 1; return c; }

/* ---- from build/var/mod/parts/p1738c.c */
/* lzss_put_byte */
extern void sys_poll_quit(void), gfx_sprite_store_chunky(int, int, unsigned char *, void *, int); extern volatile unsigned char g_lzss_sprite_mode; extern unsigned char g_lzss_done; extern char *g_lzss_sprite_set, *g_lzss_row_len; extern int g_lzss_sprite_hdr, g_lzss_row_buf, g_lzss_dst, g_lzss_row_fill; extern unsigned char *g_lzss_sprite_index;
void lzss_put_byte(char c) { if (g_lzss_sprite_mode) { if (!g_lzss_done) { g_lzss_sprite_set[g_lzss_sprite_hdr] = c; g_lzss_sprite_hdr++; if (g_lzss_sprite_hdr >= g_lzss_row_buf) { sys_poll_quit(); gfx_sprite_store_chunky(g_lzss_dst, g_lzss_row_buf, (unsigned char *)g_lzss_sprite_set, (void *)g_lzss_row_fill, g_lzss_sprite_index[5]); g_lzss_sprite_hdr = 0; g_lzss_dst++; } if (*(short *)g_lzss_sprite_index <= g_lzss_dst) g_lzss_done = 1; } } else if (!g_lzss_done) { g_lzss_row_len[g_lzss_sprite_hdr] = c; g_lzss_sprite_hdr++; if (g_lzss_sprite_hdr >= g_lzss_row_buf) { sys_poll_quit(); g_lzss_sprite_hdr = 0; g_lzss_done = 1; } } }

/* ---- from build/var/mod/parts/p1746c.c */
/* lzss_unpack_start */
extern void lzss_unpack(void);
void lzss_unpack_start(int a, int b, int c, int d, unsigned char e) { g_lzss_sprite_mode = e; g_lzss_done = 0; g_lzss_sprite_index = (unsigned char *)b; g_lzss_sprite_hdr = 0; g_lzss_dst = 0; g_lzss_row_buf = d; g_lzss_row_fill = a; if (g_lzss_sprite_mode) g_lzss_sprite_set = (char *)c; else g_lzss_row_len = (char *)c; lzss_unpack(); }

/* ---- from build/var/mod/parts/p174d0.c */
/* stream_read */
void *memcpy(void *, const void *, unsigned); extern void stream_refill(void); extern int pf_file_read(void *, int, int); extern int g_stream_left, g_text_colour; extern unsigned char *g_stream_ptr, g_stream_buf[];
void stream_read(int n, unsigned char *dst) { int m; stream_refill(); if (g_stream_left >= n) { memcpy(dst, g_stream_ptr, n); g_stream_ptr += n; } else { m = g_stream_left; memcpy(dst, g_stream_ptr, m); n -= m; g_stream_left = pf_file_read(g_stream_buf, 0x400, g_text_colour); memcpy(m + dst, g_stream_buf, n); g_stream_ptr = g_stream_buf + n; } g_stream_left -= n; }

/* ---- from build/var/mod/parts/p1756c.c */
/* stream_get_rle_byte: next byte of the run-length coded stream */
void *memset(void *, int, unsigned); extern unsigned short stream_get_byte(void); extern void stream_read(int, unsigned char *); extern unsigned char g_rle_left, g_rle_run[], g_stream_fd[], *g_rle_ptr;
unsigned char stream_get_rle_byte(void) { signed char c; unsigned char v, *p; if (!g_rle_left) { g_rle_ptr = g_rle_run; c = stream_get_byte(); if (c >= 0) { g_rle_left = c + 1; stream_read(g_rle_left, g_rle_run); } else { g_rle_left = -c + 1; v = stream_get_byte(); g_rle_run[0] = v; memset(g_stream_fd, v, g_rle_left - 1); } } p = g_rle_ptr; g_rle_left--; v = *p; g_rle_ptr = p + 1; return v; }

/* ---- from build/var/mod/parts/p175f0.c */
/* stream_read_rle */
extern unsigned char stream_get_rle_byte(void);
void stream_read_rle(unsigned char *dst, int w, int h) { int k, n = w * h * 8; for (k = 0; k < n; k++, dst++) *dst = stream_get_rle_byte(); }

/* ---- from build/var/mod/parts/p1762c.c */
/* stream_read_raw */
extern unsigned short stream_get_byte(void);
void stream_read_raw(unsigned char *dst, int w, int h) { int k, n = w * h * 8; for (k = 0; k < n; k++, dst++) *dst = stream_get_byte(); }

/* ---- from build/var/mod/parts/p1767c.c */
/* res_sprite_load @ 0001767c: load the sprite set of resource res from file fd: allocate the sprite block and a frame buffer, then read each frame raw (comp 0), RLE (1) or LZW (3) and pack it (CODE.1 copy of CODE.2 FUN_0003fd9c) */
#pragma pack(1)
struct SH { short n, w; unsigned char h, f, comp, fr; };
struct SR { short size, n, w; unsigned char h, f; };
#pragma pack()
extern int g_text_colour;
extern void sys_fatal(char *), stream_begin(void), sys_poll_quit(void), stream_read_raw(unsigned char *, int, int), stream_read_rle(unsigned char *, int, int);
extern void mem_free(void *), res_sprite_merge_strips(struct SR *);
extern int gfx_sprite_data_size(int, int, int, int, int); extern void *mem_alloc(int);
struct SR *res_sprite_load(char *res, int fd)
{
    int sz; unsigned char *buf; struct SH *h; struct SR *r; int i; int k; int len;
    g_text_colour = fd;
    h = *(struct SH **)(res + 5);
    if (h->n == 0) sys_fatal("Sprite file has no sprites in it");
    sz = gfx_sprite_data_size(h->n, h->w, h->h, 8, h->f);
    r = mem_alloc(sz + 8);
    r->size = sz / h->n;
    r->w = h->w;
    r->h = h->h;
    r->n = h->n;
    r->f = (h->f != 0xff) << 7;
    len = h->w * h->h * 8;
    buf = mem_alloc(len);
    if (!buf) sys_fatal("Sprites in file too large to load");
    stream_begin();
    switch (h->comp) {
    case 0:
        for (i = 0; i < h->n; i++) {
            sys_poll_quit();
            stream_read_raw(buf, h->w, h->h);
            gfx_sprite_store_chunky(i, len, buf, r, h->f);
        }
        break;
    case 1:
        for (k = 0; k < h->n; k++) {
            sys_poll_quit();
            stream_read_rle(buf, h->w, h->h);
            gfx_sprite_store_chunky(k, len, buf, r, h->f);
        }
        break;
    case 2:
        sys_fatal("Can't read LZW, not active");
        break;
    case 3:
        lzss_unpack_start((int)r, (int)h, (int)buf, len, 1);
        break;
    default:
        sys_fatal("Unknown compression in sprite file");
        break;
    }
    mem_free(buf);
    if (h->fr) res_sprite_merge_strips(r);
    return r;
}

#pragma pack()
/* ---- from build/var/mod/parts/p17830.c */
/* res_sprite_free */
void res_sprite_free(int a) { mem_free((void *)a); }

/* ---- from build/var/mod/parts/p17844.c */
#define SH T12_SH
/* sprite_set_size @ 00017844: byte size of a sprite: w * h + 8 header bytes, one more when the flag bit 7 of byte 7 is set */
struct SH { short w, h; char pad[3]; unsigned char f; };
short sprite_set_size(struct SH *p) { short n = p->w * p->h + 8; if (p->f & 0x80) n++; return n; }

#undef SH
/* ---- from build/var/mod/parts/p17868.c */
struct S { unsigned short n, one, w; unsigned char h, key; };
extern void sys_fatal(char *), gfx_get_block(unsigned char *, int, int, int, int); extern void *mem_alloc(int);
struct S *gfx_grab_sprite(int pg, int x, int y, int w, int key) { unsigned short n; struct S *h; if ((x & 3) || (w & 7)) sys_fatal("Invalid params passed into GrabSprite"); n = gfx_sprite_data_size(1, y, w / 8, 8, key); h = mem_alloc(n + 8); h->n = n; h->w = y; h->h = w / 8; h->one = 1; h->key = (key != 0xff) << 7; gfx_get_block((unsigned char *)(h + 1) + (key != 0xff), pg, x, y, w); if (key != 0xff) *(unsigned char *)(h + 1) = key; return h; }

/* ---- from build/var/mod/parts/p17944.c */
#define SR T14_SR
struct SR { short size, n, w; unsigned char hb, flag; unsigned char data[1]; };
#include "records.h"
extern struct party_member g_chargen_party[4];
extern int g_chargen_slot, g_chargen_step; 
extern void chargen_setup_screen(int, int, int, int, int, int, int, int, int, int, int, int, int), chargen_pick_card_anim(int, int, int, int), gfx_get_block(unsigned char *, int, int, int, int), gfx_vline(int, int, int, int), gfx_hline(int, int, int, int);
extern unsigned chargen_wait_choice(void);
/* gfx_grab_sprite_into @ 00017944: fill in the sprite header at s (size, one frame, width, height/8, key flag) and grab the w x h image at (b, c) into it */
struct SR *gfx_grab_sprite_into(struct SR *s0, int a, int b, int c, int w, int h, int key) { struct SR *s = s0; s->size = a; s->w = w; s->hb = h / 8; s->n = 1; s->flag = (key != 0xff) << 7; gfx_get_block(s->data + (key != 0xff), b, c, w, h); if (key != 0xff) s->data[0] = key; return s; }

#undef SR
/* ---- from build/var/mod/parts/p179c8.c */
/* res_font_load: duplicate a resource: copy its data block into a fresh buffer and register a copy of the 9-byte header (the interrupt-off flag is only set on one path, as in the original) */
void *memcpy(void *, const void *, unsigned);
extern int sys_quit_enabled(void); extern void sys_quit_disable(void), sys_quit_enable(void);
unsigned char *res_font_load(char *hdr, int b)
{
    char loc[12]; volatile char flag; short *t; unsigned char *p; char *s; int k;
    if (sys_quit_enabled()) {
        flag = 1;
        sys_quit_disable();
    }
    t = (short *)(*(char **)(hdr + 5) + *(short *)(hdr + 3) - 8);
    p = mem_alloc(*t + 4);
    for (k = 0, s = *(char **)(hdr + 5); k < *t; k++, s++) p[k + 4] = *s;
    memcpy(loc, hdr, 9);
    *(short *)(loc + 3) = 8;
    *(short **)(loc + 5) = t;
    *(int *)p = res_sprite_load(loc, b);
    if (flag) sys_quit_enable();
    return p;
}

/* ---- from build/var/mod/parts/p17a64.c */
/* res_font_free: release a handle block: free its first handle, then the block */
void res_font_free(int *p) { int *q = p; res_sprite_free(*q); mem_free(p); }

/* ---- from build/var/mod/parts/p17a84.c */
#include <i86.h>
struct RF { int fh, n, count; void *tab; };
extern int g_res_group_count; extern struct RF *g_res_groups;
extern void lib_unused_0001df13(int), sys_wait_ticks(int, int), lib_unused_0001df73(void), pf_dos_print(int), FUN_0001cbf0(int), chargen_init(void), chargen_finish_and_exit(int);
#pragma aux FUN_0001cbf0 aborts;
extern int chargen_main_loop(void), lib_int386(int, union REGS *, union REGS *);
/* str_shift_chars @ 00017a84: add k to every character of s (simple text cipher); returns s */
char *str_shift_chars(char *s, char k) { char *r; r = s; if (s) while (*s) { *s += k; s++; } return r; }

/* ---- from build/var/mod/parts/p17ab4.c */
/* text_width @ 00017ab4: pixel width of string s in font font (module compiled with -os) */
extern unsigned char *res_get(int, int); extern unsigned char *g_text_font;
int text_width(signed char *s, int font) { int w; g_text_font = res_get(font, 0); w = 0; if (s) while (*s) { w += (g_text_font + 4)[*s]; s++; } return w; }

/* ---- from build/var/mod/parts/p17afc.c */
#define RF T19_RF
#pragma pack(1)
struct RE { unsigned char lo, f1, f2; unsigned short f3; int f5; };
#pragma pack()
struct RF { int fh, n, count; struct RE *tab; };
extern int g_gfx_cols, g_res_group_count;
extern unsigned char *res_get(int, int); extern void FUN_0001da18(void), FUN_0001da1a(void), gfx_draw_picture_clip(int, int, unsigned char *);
/* text_width_n @ 00017afc: pixel width of the first n characters of s in font font */
int text_width_n(signed char *s, int font, int n) { int w; g_text_font = res_get(font, 0); w = 0; if (s) while (*s && n) { w += (g_text_font + 4)[*s]; s++; n--; } return w; }

#undef RF
#pragma pack()
/* ---- from build/var/mod/parts/p17b50.c */
/* text_char_width */
extern unsigned char *res_get(int, int);
int text_char_width(signed char c, int id) { unsigned char *p = res_get(id, 0); g_text_font = p; return p[c + 4]; }

/* ---- from build/var/mod/parts/p17b74.c */
#define SR T21_SR
extern short *g_mouse_state;
extern void gfx_draw_picture_part_clip(int, int, int, int, int), gfx_draw_picture_part(int, int, int, int, int), pf_video_set_palette(int, int, int), pf_video_scroll_rows(int, int);
struct SR { short size, n, w; unsigned char h, f; };
/* text_font_height @ 00017b74: select font n and return its height */
int text_font_height(int n) { g_text_font = res_get(n, 0); return (*(unsigned short **)g_text_font)[2]; }

#undef SR
/* ---- from build/var/mod/parts/p17b94.c */
struct CHR { char b[0x248]; };
extern int g_text_colour_map_ptr, g_text_col, g_text_row, g_chargen_slot, g_chargen_step; 
extern unsigned char *res_get(int, int); extern void gfx_draw_image_remap(int, int, int, int, int), gfx_draw_image(int, int, int, int);
extern void chargen_setup_screen(int, int, int, int, int, int, int, int, int, int, int, int, int), chargen_pick_card_anim(int, int, int, int);
/* text_draw_char @ 00017b94: draw character c in font font at the text cursor and advance it (CODE.1 copy of CODE.2 FUN_00040354) */
void text_draw_char(int c, int font) { g_text_font = res_get(font, 0); if (g_text_colour_map_ptr) gfx_draw_image_remap((signed char)c, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour_map_ptr); else gfx_draw_image((signed char)c, g_text_row, g_text_col, *(int *)g_text_font); g_text_col += *(g_text_font + 4 + (signed char)c); }

/* ---- from build/var/mod/parts/p17c0c.c */
/* text_draw_string */
extern unsigned char *res_get(int, int); extern void gfx_draw_image_remap(int, int, int, int, int), gfx_draw_image(int, int, int, int); extern int g_text_colour_map_ptr, g_text_col, g_text_row;
void text_draw_string(signed char *s, int font) { g_text_font = res_get(font, 0); if (s) while (*s) { if (g_text_colour_map_ptr) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour_map_ptr); else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font); g_text_col += (g_text_font + 4)[*s]; s++; } }

/* ---- from build/var/mod/parts/p17cb0.c */
extern int g_text_colour_map_ptr, g_text_col, g_text_row;
extern unsigned char *res_get(int, int); extern void gfx_draw_image_remap(int, int, int, int, int), gfx_draw_image(int, int, int, int);
/* text_draw_string_n @ 00017cb0: draw at most n characters of s in font font at the text cursor (CODE.1 copy of CODE.2 FUN_00040458) */
void text_draw_string_n(signed char *s, int font, int n)
{
    g_text_font = res_get(font, 0);
    if (s) while (*s && n) {
        if (g_text_colour_map_ptr) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour_map_ptr);
        else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font);
        g_text_col += *(g_text_font + 4 + *s);
        s++;
        n--;
    }
}

/* ---- from build/var/mod/parts/p17d68.c */
/* text_set_pos */
extern int g_text_row, g_text_col;
void text_set_pos(int a, int b) { g_text_row = a; g_text_col = b; }

/* ---- from build/var/mod/parts/p17d80.c */
/* text_draw_centred */
extern unsigned char *res_get(int, int); extern int text_width(char *, int); extern void text_draw_string(char *, int); extern int g_text_row, g_text_col;
void text_draw_centred(int x, int y, int w, char *s, int font) { if (s) { g_text_font = res_get(font, 0); g_text_row = x; g_text_col = y + ((w - text_width(s, font)) >> 1); text_draw_string(s, font); } }

/* ---- from build/var/mod/parts/p17ddc.c */
/* text_get_row */
extern int g_text_row;
int text_get_row(void) { return g_text_row; }

/* ---- from build/var/mod/parts/p17de8.c */
/* text_get_col */
extern int g_text_col;
int text_get_col(void) { return g_text_col; }

/* ---- from build/var/mod/parts/p17df4.c */
/* text_set_colour */
extern int g_text_colour_map_ptr;
void text_set_colour(int v) { g_text_colour_map_ptr = v; }

/* ---- from build/var/mod/parts/p17e04.c */
/* text_draw_right */
 
void text_draw_right(int a, int b, int c, int d) { if (c) { text_set_pos(a, b - text_width(c, d)); text_draw_string(c, d); } }

/* ---- from build/var/mod/parts/p17e44.c */
/* text_draw_at */

void text_draw_at(int a, int b, int c, int d) { text_set_pos(a, b); text_draw_string(c, d); }

/* ---- from build/var/mod/parts/p17e6c.c */
extern int g_text_colour_map_ptr, g_text_col, g_text_row;
extern unsigned char *res_get(int, int); extern void text_set_pos(int, int), gfx_draw_image_remap(int, int, int, int, int), gfx_draw_image(int, int, int, int);
/* text_draw_clipped @ 00017e6c: draw s in font font from (x, y) while it fits in w pixels */
void text_draw_clipped(int x, int y, unsigned char *s, int font, int w)
{
    text_set_pos(x, y);
    g_text_font = res_get(font, 0);
    if (s) {
        w -= g_text_font[*s + 4];
        while (*s && w > 0) {
            if (g_text_colour_map_ptr) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour_map_ptr);
            else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font);
            g_text_col += (g_text_font + 4)[*s];
            s++;
            w -= g_text_font[*s + 4];
        }
    }
}

/* ---- module data _DATA 00032470-00032918 (docs/data/dataown.CODE1.csv: inferred), generated by tools/data2c.py */
unsigned char g_stream_buf[1024] = { 0 };
unsigned char *g_stream_ptr = 0;
int g_stream_left = 0;
unsigned char g_rle_left = 0;
unsigned char g_pad_00032879[3] = { 0x6f, 0x75, 0x72 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
unsigned char *g_rle_ptr = 0;
unsigned char g_rle_run[1] = { 0 };
unsigned char g_stream_fd[131] = { 0 };
int g_text_colour = 0;
int g_text_colour_map_ptr = 0;
unsigned char g_pad_0003290c[12] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
/* ---- end of module data _DATA */
