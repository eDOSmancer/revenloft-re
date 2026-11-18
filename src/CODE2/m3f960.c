/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char B0007b6c3_dR;
unsigned char B0007b6c2_dS;
short B0007b6c0_dm;   /* no code references it */
int B0007b6bc_d2;
int B0007b6b8_aE;   /* no code references it */
int B0007b6b4_da;
int B0007b6a8_dE[3];   /* no code references it */
unsigned char *B0007b6a4_d1;
int B0007b6a0_dM;   /* no code references it */
int B0007b69c_b5;   /* no code references it */
unsigned char *B0007b698_aB;
unsigned char *B0007b694_aV;
int B0007b690_aJ;   /* no code references it */
int B0007b68c_a5;
int B0007b688_ar;
int B0007b684_aF;
int B0007b680_az;
unsigned char *B0007b67c_at;
/* BSS end */
/* Module: stream_set_file, stream_begin, stream_refill, stream_get_byte, lzss_put_byte, lzss_unpack_start, stream_read,
   stream_get_rle_byte, stream_read_rle, stream_read_raw, res_sprite_load, res_sprite_free, sprite_set_size, gfx_grab_sprite,
   gfx_grab_sprite_into, res_font_load, res_font_free, str_shift_chars, text_width, text_width_n, text_char_width,
   text_font_height, text_draw_char, text_draw_string, text_draw_string_n, text_set_pos, text_draw_centred, text_get_row,
   text_get_col, text_set_colour, text_draw_right, text_draw_at, text_draw_clipped */
/* ---- from build/var/mod/parts/p3f960.c */
/* stream_set_file @ 0003f960: setter */
extern int DAT_0005f568;
void stream_set_file(int v) { DAT_0005f568 = v; }

/* ---- from build/var/mod/parts/p3f96c.c */
/* Buffered byte reader over the level file: stream_begin, stream_refill, stream_get_byte, and stream_read_raw which expands stream_get_byte (one -oa module; stream_refill is expanded inline into stream_get_byte, which leaves its test duplicated). */
extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int DAT_0005f4d8, DAT_0005f568; extern unsigned char *DAT_0005f4d4; extern unsigned char DAT_0005f0d4[];
void stream_begin(void)
{
    long pos = pf_file_seek(0, 1, DAT_0005f568);
    DAT_0005f4d8 = pf_file_read(DAT_0005f0d4, 0x400 - (pos & 0x3ff), DAT_0005f568);
    DAT_0005f4d4 = DAT_0005f0d4;
}

extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int DAT_0005f4d8, DAT_0005f568; extern unsigned char *DAT_0005f4d4; extern unsigned char DAT_0005f0d4[];

void stream_refill(void)
{
    if (DAT_0005f4d8 == 0) {
        DAT_0005f4d8 = pf_file_read(DAT_0005f0d4, 0x400, DAT_0005f568);
        DAT_0005f4d4 = DAT_0005f0d4;
    }
}

extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int DAT_0005f4d8, DAT_0005f568; extern unsigned char *DAT_0005f4d4; extern unsigned char DAT_0005f0d4[];

unsigned short stream_get_byte(void)
{
    if (DAT_0005f4d8 == 0) stream_refill();
    DAT_0005f4d8--;
    return *DAT_0005f4d4++;
}

/* ---- from build/var/mod/parts/p3fa30.c */
/* lzss_put_byte @ 0003fa30: append one byte to the current picture row buffer */
extern void sys_poll_quit(void), gfx_sprite_store_chunky(int, int, unsigned char *, int, int);
extern unsigned char B0007b6c3_dR, B0007b6c2_dS, *B0007b694_aV, *B0007b698_aB, *B0007b6a4_d1; extern int B0007b68c_a5, B0007b6b4_da, B0007b688_ar, B0007b6bc_d2;
void lzss_put_byte(int c)
{
    int n = B0007b68c_a5 + 1; unsigned char *p;
    if (B0007b6c3_dR) {
        if (B0007b6c2_dS) return;
        p = B0007b694_aV + B0007b68c_a5;
        B0007b68c_a5 = n;
        *p = c;
        if (n >= B0007b6b4_da) {
            sys_poll_quit();
            gfx_sprite_store_chunky(B0007b688_ar, B0007b6b4_da, B0007b694_aV, B0007b6bc_d2, B0007b6a4_d1[5]);
            B0007b68c_a5 = 0;
            B0007b688_ar++;
        }
        if (B0007b688_ar < *(short *)B0007b6a4_d1) return;
    } else {
        if (B0007b6c2_dS) return;
        p = B0007b698_aB + B0007b68c_a5;
        B0007b68c_a5 = n;
        *p = c;
        if (n < B0007b6b4_da) return;
        sys_poll_quit();
        B0007b68c_a5 = 0;
    }
    B0007b6c2_dS = 1;
}

/* ---- from build/var/mod/parts/p3fb04.c */
/* lzss_unpack_start @ 0003fb04 */
extern void lzss_unpack(void);
extern unsigned char B0007b6c3_dR, B0007b6c2_dS, *B0007b694_aV, *B0007b698_aB, *B0007b6a4_d1; extern int B0007b68c_a5, B0007b6b4_da, B0007b688_ar, B0007b6bc_d2;
void lzss_unpack_start(int a, int b, int c, int d, unsigned char e)
{
    B0007b6c3_dR = e; B0007b6c2_dS = 0;
    B0007b6a4_d1 = (unsigned char *)b; B0007b68c_a5 = 0;
    B0007b688_ar = 0; B0007b6b4_da = d;
    B0007b6bc_d2 = a;
    if (e) B0007b694_aV = (unsigned char *)c; else B0007b698_aB = (unsigned char *)c;
    lzss_unpack();
}

/* ---- from build/var/mod/parts/p3fb68.c */
/* stream_read @ 0003fb68: read n bytes into dst from the open file DAT_0005f568 through the 1 KB buffer DAT_0005f0d4 */
#include <string.h>
extern int DAT_0005f4d8, DAT_0005f568; extern unsigned char *DAT_0005f4d4, DAT_0005f0d4[];
extern int pf_file_read(void *, unsigned, int);
void stream_read(int n, char *dst)
{
    int k;
    if (!DAT_0005f4d8) {
        DAT_0005f4d8 = pf_file_read(DAT_0005f0d4, 0x400, DAT_0005f568);
        DAT_0005f4d4 = DAT_0005f0d4;
    }
    if (n <= DAT_0005f4d8) {
        memcpy(dst, DAT_0005f4d4, n);
        DAT_0005f4d4 += n;
        DAT_0005f4d8 -= n;
        return;
    }
    k = DAT_0005f4d8;
    memcpy(dst, DAT_0005f4d4, k);
    n -= k;
    DAT_0005f4d8 = pf_file_read(DAT_0005f0d4, 0x400, DAT_0005f568);
    memcpy(dst + k, DAT_0005f0d4, n);
    DAT_0005f4d4 = DAT_0005f0d4 + n;
    DAT_0005f4d8 -= n;
}

/* ---- from build/var/mod/parts/p3fc48.c */
extern unsigned short stream_get_byte(void); /* module prototype */
extern void stream_read(int n, char *dst); /* module prototype */
/* stream_get_rle_byte matches in module 0x3e340 (round 15): c is an unsigned char, so the second read is narrowed to dl, which is stored
   into DAT_0005f4e4[0] after the pushes and pushed as movzx eax,dl (an unsigned short c was re-read from the stream). Earlier: both
   stream reads are stream_get_byte() expanded (recipe 26/38), the count decrement follows the if, the literal-run count is -c + 1,
   the first byte is stored before the memset. */
/* stream_get_rle_byte @ 0003fc48: next byte of the run-length encoded picture stream */
void *memset(void *, int, unsigned);
 
extern unsigned char DAT_0005f4dc, DAT_0005f4e4[], *DAT_0005f4e0;
unsigned char stream_get_rle_byte(void)
{
    unsigned char c;
    if (0 == DAT_0005f4dc) {
        DAT_0005f4e0 = DAT_0005f4e4;
        c = stream_get_byte();
        if (!((signed char)c < 0)) {
            DAT_0005f4dc = 1 + c;
            stream_read(DAT_0005f4dc, DAT_0005f4e4);
        } else {
            DAT_0005f4dc = -c + 1;
            c = stream_get_byte();
            DAT_0005f4e4[0] = c;
            memset(DAT_0005f4e4 + 1, c, DAT_0005f4dc - 1);
        }
    }
    DAT_0005f4dc--;
    return *DAT_0005f4e0++;
}

/* ---- from build/var/mod/parts/p3fd0c.c */
extern unsigned char stream_get_rle_byte(void); /* module prototype */
/* stream_read_rle @ 0003fd0c: decode w * h * 8 bytes of the packed stream into dst */

void stream_read_rle(unsigned char *dst, int w, int h)
{
    int k, n = w * h * 8;
    for (k = 0; k < n; k++) *dst++ = stream_get_rle_byte();
}

/* ---- from build/var/mod/parts/p3fd3c.c */
extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int DAT_0005f4d8, DAT_0005f568; extern unsigned char *DAT_0005f4d4; extern unsigned char DAT_0005f0d4[];

/* stream_read_raw @ 0003fd3c: copy w * h * 8 raw bytes from the buffered input stream into dst.
   The loop body is stream_get_byte() expanded one level, so its nested stream_refill call stays a call (recipe 26);
   written out with the test inline, the module's visible stream_refill was expanded too (kept here for that). */
void stream_read_raw(unsigned char *dst, int w, int h)
{
    int k, n = w * h * 8; unsigned short c;
    for (k = 0; k < n; k++, dst++) {
        c = stream_get_byte();
        *dst = c;
    }
}

/* ---- from build/var/mod/parts/p3fd9c.c */
extern void lzss_unpack_start(int a, int b, int c, int d, unsigned char e); /* module prototype */
extern unsigned char stream_get_rle_byte(void); /* module prototype */
#define gfx_sprite_store_chunky ((void (*)(int, int, unsigned char *, void *, int))gfx_sprite_store_chunky)
/* MATCH (2026-11-11, round 17, in module 0x3f960 -ox -oe -oa -ot): case 3 is the expanded call lzss_unpack_start(r, h, buf, len, mode) with an int mode = 1. The parameter e is unsigned char, so the expansion assigns e = (unsigned char)mode, a conversion of a variable: copy propagation (cg cse.c PropMoves) does not carry the constant through it, so e stays a value in al (mov eax,1 ... mov [c3],al ... test al,al) and the if (e) of the body is not folded. With the literal 1 the front end folds (unsigned char)1, the parameter assignment is a constant move, PropMoves puts 1 into the store and the test and ConstFold removes the branch (real 10.0a micro-tests build/var/c3: literal folded, int variable kept). The store order c2, 8c, 88, a4, b4, c3, bc needs lzss_unpack_start's statements in CODE.1's order (B0007b688_ar = 0 before B0007b6b4_da = d, as in the verified twin FUN_0001746c); both orders compile lzss_unpack_start alone the same. Earlier: was NEAR MISS 652/676 with -oa (module m3f96c: stream_begin is inlined), 74 lines (new candidate): gfx_sprite_store_chunky is (i, len, buf, r, f), separate case counters k/i, "p = buf; m = w * h * 8;" loops; everything but case 3 matches. Left: case 3 (the inlined LZW set-up, cf. lzss_unpack_start) keeps the mode 1 in al and tests it at run time, store order c2, 8c, 88, a4, b4, c3, bc; here the test is folded (a local, the inlined lzss_unpack_start and both store orders all fold it) CODE.1 evidence: its twin FUN_0001767c calls the set-up FUN_0001746c(r, h, buf, len, 1), whose matched source tests the global (if (DAT_000389cf)), so this case is the inlined lzss_unpack_start with e = 1; inlining it here (with either test) still folds the constant. Also from CODE.1: cases 0/1 there call the row helpers (FUN_0001762c raw, FUN_000175f0 packed = CODE.2 stream_read_raw / stream_read_rle), so here they are those helpers inlined; stream_read_raw is then "*dst++ = stream_get_byte()" (CODE.1 FUN_0001762c calls the reader), but in a module test our compiler does not inline stream_get_byte into it (original does, without stream_refill). 2026-11-10 (module round): case 3 written as the call lzss_unpack_start((int)r, (int)h, (int)buf, len, 1) is expanded and folds the constant too (35 lines either way); the original keeps e = 1 in eax, stores it as the last of the globals but bc and tests al, so the expanded parameter was not a known constant to its optimiser. Q1-Q4 do not apply (no register question: a missed or extra constant propagation). Not explained. */
/* Buffered byte reader over the level file: stream_begin, stream_refill, stream_get_byte (one -oa module; stream_refill is expanded inline into stream_get_byte, which leaves its test duplicated). */
extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int DAT_0005f4d8, DAT_0005f568; extern unsigned char *DAT_0005f4d4; extern unsigned char DAT_0005f0d4[];




extern void sys_fatal(const char *), sys_poll_quit(void), lzss_unpack(void), res_sprite_merge_strips(void *), mem_free(void *);

extern int gfx_sprite_data_size(int, int, int, int, int); extern void *mem_alloc(int); 

#pragma pack(1)
struct SH { short n, w; unsigned char h, f, comp, fr; };
struct SR { short size, n, w; unsigned char h, f; };
#pragma pack()
/* res_sprite_load @ 0003fd9c: load the sprites of resource res from file fd (raw, RLE or LZW), return the sprite set */
struct SR *res_sprite_load(char *res, int fd)
{
    struct SH *h; struct SR *r; int i; struct SR *rr; int len; unsigned char *buf; int k; int sz, j, m; unsigned char *p; int mode;
    h = *(struct SH **)(res + 5);
    DAT_0005f568 = fd;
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
            p = buf;
            m = h->w * h->h * 8;
            for (j = 0; j < m; j++) *p++ = stream_get_byte();
            gfx_sprite_store_chunky(i, len, buf, r, h->f);
        }
        break;
    case 1:
        for (k = 0; k < h->n; k++) {
            sys_poll_quit();
            p = buf;
            m = h->w * h->h * 8;
            for (j = 0; j < m; j++) *p++ = stream_get_rle_byte();
            gfx_sprite_store_chunky(k, len, buf, r, h->f);
        }
        break;
    case 2:
        sys_fatal("Can't read LZW, not active");
        break;
    case 3:
        mode = 1;
        lzss_unpack_start((int)r, (int)h, (int)buf, len, mode);
        break;
    default:
        sys_fatal("Unknown compression in sprite file");
        break;
    }
    mem_free(buf);
    if (h->fr) res_sprite_merge_strips(r);
    return r;
}

#undef gfx_sprite_store_chunky
#pragma pack()
/* ---- from build/var/mod/parts/p40040.c */
extern struct SR *res_sprite_load(char *res, int fd); /* module prototype */
/* Module: res_sprite_free, sprite_set_size, gfx_grab_sprite, gfx_grab_sprite_into, res_font_load, res_font_free, str_shift_chars,
   text_width, text_width_n, text_char_width, text_font_height, text_draw_char, text_draw_string, text_draw_string_n,
   text_set_pos, text_draw_centred, text_get_row, text_get_col, text_set_colour, text_draw_right, text_draw_at,
   text_draw_clipped */
/* ---- from build/var/mod/parts/p40040.c */
/* res_sprite_free @ 00040040: free wrapper */
extern void mem_free(void *);
void res_sprite_free(void *p) { mem_free(p); }

extern void mem_free(void *);


/* ---- from build/var/mod/parts/p40050.c */
/* sprite_set_size @ 00040050: byte size of image img (w * h + 8 header bytes, + 1 when flagged) */
unsigned short sprite_set_size(unsigned short *img)
{
    unsigned short n = img[0] * img[1] + 8;
    if (((unsigned char *)img)[7] & 0x80) n++;
    return n;
}

extern void mem_free(void *);


/* ---- from build/var/mod/parts/p40070.c */
/* gfx_grab_sprite @ 00040070: grab a w x h sprite from the screen at (x, y) into a new buffer (header: size, 1, width, height/8, key flag, then the packed pixels, the key colour first when key != 0xff) */
struct SPR { unsigned short size, one, w; unsigned char hb, flags; unsigned char data[1]; };
extern void gfx_get_block(void *, int, int, int, int); extern int gfx_sprite_data_size(int, int, int, int, int); extern struct SPR *mem_alloc(int);
struct SPR *gfx_grab_sprite(int x, int y, int w, int h, int key)
{
    int hb, sz;
    struct SPR *p, *q;
    if ((y & 3) || (h & 7)) sys_fatal("Invalid params passed into GrabSprite");
    hb = h / 8;
    sz = gfx_sprite_data_size(1, w, hb, 8, key);
    p = mem_alloc((unsigned short)sz + 8);
    p->size = sz;
    p->one = 1;
    p->w = w;
    p->hb = hb;
    p->flags = (key != 0xff) << 7;
    q = p;
    gfx_get_block(q->data + (key != 0xff), x, y, w, h);
    if (key != 0xff) q->data[0] = key;
    return q;
}

extern void mem_free(void *);


/* ---- from build/var/mod/parts/p4012c.c */
#define gfx_get_block ((void (*)(unsigned char *, int, int, int, int))gfx_get_block)
struct S { unsigned short n, one, w; unsigned char h, key; };

struct S *gfx_grab_sprite_into(struct S *h, int n, int pg, int x, int y, int w, int key)
{
    struct S *r = h;
    r->n = n;
    r->w = y;
    r->h = w / 8;
    r->one = 1;
    r->key = (key != 0xff) << 7;
    gfx_get_block((unsigned char *)(r + 1) + (key != 0xff), pg, x, y, w);
    if (key != 0xff) *(unsigned char *)(r + 1) = key;
    return r;
}

extern void mem_free(void *);


#undef gfx_get_block
/* ---- from build/var/mod/parts/p401a8.c */
/* MATCH (2026-11-11, tie round 4, in module 0x40040 -oa): s is stepped in the for increment after i (`i++, s++`, `*s`) instead of indexed by i. With s[i] the loop optimiser strength-reduces both addresses into new temporaries, created in reverse order of their adds in the body (the assignment evaluates its right side first, so s+i before out+i: the out induction got the lower temp id and sorted first in the 162-savings tie, taking EAX by the move from the call result). With s a named basic induction variable only out+i is reduced, s keeps its own node and the increments come in the order i, s, which also gives the original schedule (inc ecx; inc esi; mov dl,[eax]; inc eax). Earlier notes: NEAR MISS SHAPE 5, 9 byte lines, 159/161 (2026-11-10, in module 0x40040 -oa): with the source pointer as a local (s = r->data after the allocation, s[i] in the loop) r is in edi, tr in ebx, i in esi as in the original (was SHAPE 7, 21 lines with r->data[i]: r->data was reloaded in every iteration, which took edi from r). Left: the two strength-reduced pointers of the loop: the original copies the allocation into ecx for out[i+4] (mov ecx,eax; 2 bytes) and loads s into eax, ours keeps out's induction in eax and s in ecx. Q1 no clobber in the loop. Q2 no: both live over the loop only. Q3 the cause: two induction values of equal use counts (load+inc, store+inc), an allocation tie (recipe 28). Q4 no. Tried: *s++ with s set before or in the for (48 lines), (out + 4)[i], out[4 + i], s in the for initialiser, declaration order s/out, int *out with ((char *)out)[i + 4] and ((char *)(out + 1))[i], while loop, without -oa (same). Earlier: declaration orders, r->data[i]. Tie round 3 (2026-11-11, instrument gate IDENTICAL in module 0x40040): the two induction pointers tie at savings 162 (out+i t34 first takes EAX by the move from the call result, s+i t37 then ECX); tiemodel on the trace: any one more surviving node (positions 0..18), or s+i listed after out+i, flips them. 4,860 instrument variants (loop forms, d = out + 4, a kept call result, tr/alloc expression forms, char/unsigned char types, memcpy forms, struct assignment, declaration orders): none adds a node or changes the code; no 10.0a compile. */
/* res_font_load @ 000401a8: unpack resource r into a new buffer (4-byte unpacked length, then the data): copy the packed bytes after the header, point a copy of r at the 8-byte trailer and decode */
#include <string.h>
#define sys_fatal ((void (*)(char *))sys_fatal)
#define mem_alloc ((char *(*)(int))mem_alloc)
#pragma pack(1)
struct RES { unsigned char k[3]; short len; char *data; };
#pragma pack()
extern int sys_quit_enabled(void); extern void sys_quit_disable(void), sys_quit_enable(void); 
int *res_font_load(struct RES *r, int mode)
{
    char *out; char *s; char flag; int i; short *tr; struct RES t;
    if (sys_quit_enabled()) {
        sys_quit_disable();
        flag = 1;
    }
    tr = (short *)(r->len + r->data - 8);
    out = mem_alloc(*tr + 4);
    s = r->data; for (i = 0; i < *tr; i++, s++) out[i + 4] = *s;
    memcpy(&t, r, sizeof(t));
    t.len = 8;
    t.data = (char *)tr;
    *(int *)out = res_sprite_load(&t, mode);
    if (flag) sys_quit_enable();
    return (int *)out;
}

extern void mem_free(void *);


#undef mem_alloc
#pragma pack()
/* ---- from build/var/mod/parts/p4024c.c */
/* res_font_free @ 0004024c */
extern void mem_free(void *);
void res_font_free(void **p) { void *q = *p; mem_free(q); mem_free(p); }

extern void mem_free(void *);


/* ---- from build/var/mod/parts/p40268.c */
/* str_shift_chars @ 00040268: add k to every character of s (string obfuscation); returns s */
char *str_shift_chars(char *s, char k)
{
    char *r = s;
    if (s) while (*s) { *s += k; s++; }
    return r;
}

extern void mem_free(void *);


/* ---- from build/var/mod/parts/p40288.c */
/* Font/text module (compiled with -oa, see flags.csv): text_width .. text_draw_at in original order.
   text_width (string width) is expanded inline into text_draw_centred and text_draw_right by -oe.
   text_draw_right calls text_draw_at, which -oe also expands inline. */
extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;
int text_width(signed char *s, int font)
{
    int w;
    B0007b67c_at = res_get(font, 0);
    w = 0;
    if (s) while (*s) { w += B0007b67c_at[*s + 4]; s++; }
    return w;
}

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

int text_width_n(signed char *s, int font, int n)
{
    int w;
    B0007b67c_at = res_get(font, 0);
    w = 0;
    if (s) while (*s && n) { w += B0007b67c_at[*s++ + 4]; n--; }
    return w;
}

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

int text_char_width(int c, int font)
{
    B0007b67c_at = res_get(font, 0);
    return B0007b67c_at[(signed char)c + 4];
}

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

int text_font_height(int font)   /* font height; not in Ghidra's function list */
{
    B0007b67c_at = res_get(font, 0);
    return *(unsigned short *)(*(char **)B0007b67c_at + 4);
}

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

void text_draw_char(int c, int font)
{
    B0007b67c_at = res_get(font, 0);
    if (DAT_0005f56c) gfx_draw_image_remap((signed char)c, B0007b684_aF, B0007b680_az, *(int *)B0007b67c_at, DAT_0005f56c);
    else gfx_draw_image((signed char)c, B0007b684_aF, B0007b680_az, *(int *)B0007b67c_at);
    B0007b680_az += B0007b67c_at[(signed char)c + 4];
}

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

void text_draw_string(signed char *s, int font)
{
    B0007b67c_at = res_get(font, 0);
    if (s) while (*s) {
        if (DAT_0005f56c) gfx_draw_image_remap(*s, B0007b684_aF, B0007b680_az, *(int *)B0007b67c_at, DAT_0005f56c);
        else gfx_draw_image(*s, B0007b684_aF, B0007b680_az, *(int *)B0007b67c_at);
        B0007b680_az += B0007b67c_at[*s + 4];
        s++;
    }
}

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

void text_draw_string_n(signed char *s, int font, int n)   /* draw at most n characters; not in Ghidra's function list */
{
    B0007b67c_at = res_get(font, 0);
    if (s) while (*s && n) {
        if (DAT_0005f56c) gfx_draw_image_remap(*s, B0007b684_aF, B0007b680_az, *(int *)B0007b67c_at, DAT_0005f56c);
        else gfx_draw_image(*s, B0007b684_aF, B0007b680_az, *(int *)B0007b67c_at);
        B0007b680_az += B0007b67c_at[*s + 4];
        s++;
        n--;
    }
}

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

void text_set_pos(int a, int b) { B0007b684_aF = a; B0007b680_az = b; }

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

void text_draw_centred(int a, int b, int c, signed char *s, int font)
{
    int w;
    if (s) {
        B0007b67c_at = res_get(font, 0);
        B0007b684_aF = a;
        w = text_width(s, font);
        B0007b680_az = b + ((c - w) >> 1);
        text_draw_string(s, font);
    }
}

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

int text_get_row(void) { return B0007b684_aF; }

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

int text_get_col(void) { return B0007b680_az; }

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

void text_set_colour(int a) { DAT_0005f56c = a; }

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

void text_draw_right(int a, int b, signed char *s, int font)
{
    int w;
    if (s) { w = text_width(s, font); text_draw_at(a, b - w, s, font); }
}

extern void mem_free(void *);


extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *B0007b67c_at; extern int B0007b680_az, B0007b684_aF, DAT_0005f56c;

void text_draw_at(int a, int b, signed char *s, int font)
{
    B0007b684_aF = a; B0007b680_az = b;
    text_draw_string(s, font);
}

extern void mem_free(void *);


/* ---- from build/var/mod/parts/p40630.c */
/* text_draw_clipped @ 00040630: draw string s at (x, y) in font f, stopping when the next glyph would not fit in width w */
extern unsigned char *res_get(int, int); extern void gfx_draw_image_remap(int, int, int, int, int), gfx_draw_image(int, int, int, int);
extern int B0007b684_aF, B0007b680_az, DAT_0005f56c; extern unsigned char *B0007b67c_at;
void text_draw_clipped(int y, int x, unsigned char *s, int f, int w)
{
    B0007b684_aF = y;
    B0007b680_az = x;
    B0007b67c_at = res_get(f, 0);
    if (s == 0) return;
    w -= B0007b67c_at[*s + 4];
    while (*s && w > 0) {
        if (DAT_0005f56c) gfx_draw_image_remap(*s, B0007b684_aF, B0007b680_az, *(int *)B0007b67c_at, DAT_0005f56c);
        else gfx_draw_image(*s, B0007b684_aF, B0007b680_az, *(int *)B0007b67c_at);
        B0007b680_az += B0007b67c_at[*s + 4];
        w -= B0007b67c_at[s[1] + 4];
        s++;
    }
}

#undef sys_fatal
#undef gfx_get_block
#undef mem_alloc
#pragma pack()

/* ---- module data _DATA 0005f0d4-0005f570 (docs/data/dataown.CODE2.csv: certain), generated by tools/data2c.py */
unsigned char DAT_0005f0d4[1024] = { 0 };
unsigned char *DAT_0005f4d4 = 0;
int DAT_0005f4d8 = 0;
unsigned char DAT_0005f4dc = 0;
unsigned char DAT_0005f4dd[3] = { 0x69, 0x7a, 0x65 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
unsigned char *DAT_0005f4e0 = 0;
unsigned char DAT_0005f4e4[132] = { 0 };
int DAT_0005f568 = 0;
int DAT_0005f56c = 0;
/* ---- end of module data _DATA */
