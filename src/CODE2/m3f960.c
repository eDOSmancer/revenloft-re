/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char g_lzss_sprite_mode;
unsigned char g_lzss_done;
short g_unused_b6c0;   /* no code references it */
int g_lzss_sprite_set;
int g_unused_b6b8;   /* no code references it */
int g_lzss_row_len;
int g_unused_b6a8[3];   /* no code references it */
unsigned char *g_lzss_sprite_hdr;
int g_unused_b6a0;   /* no code references it */
int g_unused_b69c;   /* no code references it */
unsigned char *g_lzss_dst;
unsigned char *g_lzss_row_buf;
int g_unused_b690;   /* no code references it */
int g_lzss_row_fill;
int g_lzss_sprite_index;
int g_text_row;
int g_text_col;
unsigned char *g_text_font;
/* BSS end */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2text.h"
/* Stream and sprite loading and the text drawing of the engine.  Contains: the buffered byte reader over the open
   resource / level file (stream_*), the run-length decoder, the callback side of the LZSS unpacker (lzss_put_byte,
   lzss_unpack_start), the loaders for sprite sets and fonts (resource types of res_load), screen-to-sprite grabbing
   and the string drawing functions (text_*).  A font block is: the sprite set pointer (int) followed by a table of
   glyph widths indexed by character + 4 (g_text_font[c + FONT_WIDTHS_OFFSET]). */
#define STREAM_BUFFER_SIZE  0x400       /* the stream reads the file in 1 KB blocks */
#define FONT_WIDTHS_OFFSET  4           /* glyph width table of a font block starts after the sprite set pointer */

/* Selects file handle fd as the source of the byte stream (stream_begin starts reading from it). */
void stream_set_file(int fd) { g_stream_fd = fd; }

extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];
/* Starts reading the selected file at its current position: fills the 1 KB buffer so that later reads end on
   1 KB file-block boundaries (the first read is shortened to the next boundary). */
void stream_begin(void)
{
    long file_pos = pf_file_seek(0, 1, g_stream_fd);
    g_stream_left = pf_file_read(g_stream_buf, STREAM_BUFFER_SIZE - (file_pos & (STREAM_BUFFER_SIZE - 1)), g_stream_fd);
    g_stream_ptr = g_stream_buf;
}

extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];

/* Refills the stream buffer with the next 1 KB when it is empty (the caller's inline test is the same). */
void stream_refill(void)
{
    if (g_stream_left == 0) {
        g_stream_left = pf_file_read(g_stream_buf, STREAM_BUFFER_SIZE, g_stream_fd);
        g_stream_ptr = g_stream_buf;
    }
}

extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];

/* Returns the next byte of the stream (refilling the buffer when empty).
   STANDIN: stream_refill is expanded inline here, which leaves its test duplicated (one -oa module). */
unsigned short stream_get_byte(void)
{
    if (g_stream_left == 0) stream_refill();
    g_stream_left--;
    return *g_stream_ptr++;
}

extern unsigned char g_lzss_sprite_mode, g_lzss_done, *g_lzss_row_buf, *g_lzss_dst, *g_lzss_sprite_hdr; extern int g_lzss_row_fill, g_lzss_row_len, g_lzss_sprite_index, g_lzss_sprite_set;
/* Output callback of the LZSS unpacker: appends byte value to the current row buffer.  In sprite mode a full row (g_lzss_row_len
   bytes) is converted and stored as the next sprite of the set (gfx_sprite_store_chunky) and the unpacking is
   done when all sprites of the header's count are stored; in plain mode the unpacking is done when g_lzss_row_len
   bytes have been written to the destination.  Calls sys_poll_quit once per completed row. */
void lzss_put_byte(int value)
{
    int next_fill = g_lzss_row_fill + 1; unsigned char *target;
    if (g_lzss_sprite_mode) {
        if (g_lzss_done) return;
        target = g_lzss_row_buf + g_lzss_row_fill;
        g_lzss_row_fill = next_fill;
        *target = value;
        if (next_fill >= g_lzss_row_len) {
            sys_poll_quit();
            gfx_sprite_store_chunky(g_lzss_sprite_index, g_lzss_row_len, g_lzss_row_buf, g_lzss_sprite_set, g_lzss_sprite_hdr[5]);
            g_lzss_row_fill = 0;
            g_lzss_sprite_index++;
        }
        if (g_lzss_sprite_index < *(short *)g_lzss_sprite_hdr) return;
    } else {
        if (g_lzss_done) return;
        target = g_lzss_dst + g_lzss_row_fill;
        g_lzss_row_fill = next_fill;
        *target = value;
        if (next_fill < g_lzss_row_len) return;
        sys_poll_quit();
        g_lzss_row_fill = 0;
    }
    g_lzss_done = 1;
}

extern unsigned char g_lzss_sprite_mode, g_lzss_done, *g_lzss_row_buf, *g_lzss_dst, *g_lzss_sprite_hdr; extern int g_lzss_row_fill, g_lzss_row_len, g_lzss_sprite_index, g_lzss_sprite_set;
/* Starts unpacking an LZSS stream from the byte stream.  Sprite mode (sprite_mode != 0): sprite_set receives the rows,
   header is the sprite file header (its count and key colour decide where it ends) and buffer is the row buffer, row_len the
   bytes per sprite; plain mode: buffer is the destination and row_len the number of bytes to unpack.  Runs the
   unpacker (lzss_unpack) to completion. */
void lzss_unpack_start(int sprite_set, int header, int buffer, int row_len, unsigned char sprite_mode)
{
    g_lzss_sprite_mode = sprite_mode; g_lzss_done = 0;
    g_lzss_sprite_hdr = (unsigned char *)header; g_lzss_row_fill = 0;
    g_lzss_sprite_index = 0; g_lzss_row_len = row_len;
    g_lzss_sprite_set = sprite_set;
    if (sprite_mode) g_lzss_row_buf = (unsigned char *)buffer; else g_lzss_dst = (unsigned char *)buffer;
    lzss_unpack();
}

#include <string.h>
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr, g_stream_buf[];
extern int pf_file_read(void *, unsigned, int);
/* Reads n bytes from the stream into dst, using the 1 KB buffer (refilled when empty, and once more when the
   request spans the end of the buffer). */
void stream_read(int count, char *dst)
{
    int first_part;
    if (!g_stream_left) {
        g_stream_left = pf_file_read(g_stream_buf, STREAM_BUFFER_SIZE, g_stream_fd);
        g_stream_ptr = g_stream_buf;
    }
    if (count <= g_stream_left) {
        memcpy(dst, g_stream_ptr, count);
        g_stream_ptr += count;
        g_stream_left -= count;
        return;
    }
    first_part = g_stream_left;
    memcpy(dst, g_stream_ptr, first_part);
    count -= first_part;
    g_stream_left = pf_file_read(g_stream_buf, STREAM_BUFFER_SIZE, g_stream_fd);
    memcpy(dst + first_part, g_stream_buf, count);
    g_stream_ptr = g_stream_buf + count;
    g_stream_left -= count;
}

void *memset(void *, int, unsigned);
 
extern unsigned char g_rle_run[];
/* Returns the next byte of a run-length encoded stream (the packing used by sprite compression type 1).  A control
   byte below 0x80 is followed by control + 1 literal bytes; a control byte of 0x80 or more repeats the single byte
   that follows (257 - control) times.  The current run is kept in g_rle_run.
   STANDIN: c is an unsigned char so the second stream read is narrowed to a byte. */
unsigned char stream_get_rle_byte(void)
{
    unsigned char c;
    if (0 == g_rle_left) {
        g_rle_ptr = g_rle_run;
        c = stream_get_byte();
        if (!((signed char)c < 0)) {
            g_rle_left = 1 + c;
            stream_read(g_rle_left, g_rle_run);
        } else {
            g_rle_left = -c + 1;
            c = stream_get_byte();
            g_rle_run[0] = c;
            memset(g_rle_run + 1, c, g_rle_left - 1);
        }
    }
    g_rle_left--;
    return *g_rle_ptr++;
}

/* Decodes w * h * 8 bytes of the run-length encoded stream into dst (one sprite of w x 8h pixels). */
void stream_read_rle(unsigned char *dst, int w, int h)
{
    int k, byte_count = w * h * 8;
    for (k = 0; k < byte_count; k++) *dst++ = stream_get_rle_byte();
}

extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];

/* stream_read_raw @ 0003fd3c: copy w * h * 8 raw bytes from the buffered input stream into dst.
   The loop body is stream_get_byte() expanded one level, so its nested stream_refill call stays a call (recipe 26);
   written out with the test inline, the module's visible stream_refill was expanded too (kept here for that). */
/* Copies w * h * 8 raw bytes from the byte stream into dst (one sprite of w x 8h pixels).
   STANDIN: the loop body is stream_get_byte expanded one level, so its nested stream_refill call stays a call. */
void stream_read_raw(unsigned char *dst, int w, int h)
{
    int k, byte_count = w * h * 8; unsigned short byte;
    for (k = 0; k < byte_count; k++, dst++) {
        byte = stream_get_byte();
        *dst = byte;
    }
}

/* STANDIN: casts gfx_sprite_store_chunky to the prototype below so that the call passes the arguments as the original does. */
#define gfx_sprite_store_chunky ((void (*)(int, int, unsigned char *, void *, int))gfx_sprite_store_chunky)
extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];

extern void sys_fatal(const char *);

extern int gfx_sprite_data_size(int, int, int, int, int); extern void *mem_alloc(int); 

#pragma pack(1)
struct sprite_file_header { short count, width; unsigned char height_div8, key_colour, compression, merge_strips; };
struct sprite_set { short size, count, width; unsigned char height_div8, flags; };
#pragma pack()
/* Loads the sprites of resource res from file fd and returns the sprite set (in memory: header of 8 bytes, then
   count sprites of size bytes each; flags bit 7 = a key colour is present).  The sprite file header (count, width,
   height / 8, key colour (0xff = none), compression type, strip-merge flag) is found through the resource entry (+5).
   Compression 0 = raw, 1 = run-length, 2 = LZW (not supported: fatal), 3 = LZSS; each sprite is unpacked into a
   temporary buffer and stored in the planar form of the screen (gfx_sprite_store_chunky).  Afterwards a set with
   the strip-merge flag is merged (res_sprite_merge_strips).
   STANDIN: the int variable sprite_mode (not the literal 1) is passed to lzss_unpack_start so that the call is not
   folded by the optimiser. */
struct sprite_set *res_sprite_load(char *res, int fd)
{
    struct sprite_file_header *header; struct sprite_set *set; int i; struct sprite_set *unused_set; int sprite_bytes; unsigned char *sprite_buf; int k; int data_size, j, pixel_count; unsigned char *out; int sprite_mode;
    header = *(struct sprite_file_header **)(res + 5);
    g_stream_fd = fd;
    if (header->count == 0) sys_fatal("Sprite file has no sprites in it");
    data_size = gfx_sprite_data_size(header->count, header->width, header->height_div8, 8, header->key_colour);
    set = mem_alloc(data_size + 8);
    set->size = data_size / header->count;
    set->width = header->width;
    set->height_div8 = header->height_div8;
    set->count = header->count;
    set->flags = (header->key_colour != 0xff) << 7;
    sprite_bytes = header->width * header->height_div8 * 8;
    sprite_buf = mem_alloc(sprite_bytes);
    if (!sprite_buf) sys_fatal("Sprites in file too large to load");
    stream_begin();
    switch (header->compression) {
    case 0:
        for (i = 0; i < header->count; i++) {
            sys_poll_quit();
            out = sprite_buf;
            pixel_count = header->width * header->height_div8 * 8;
            for (j = 0; j < pixel_count; j++) *out++ = stream_get_byte();
            gfx_sprite_store_chunky(i, sprite_bytes, sprite_buf, set, header->key_colour);
        }
        break;
    case 1:
        for (k = 0; k < header->count; k++) {
            sys_poll_quit();
            out = sprite_buf;
            pixel_count = header->width * header->height_div8 * 8;
            for (j = 0; j < pixel_count; j++) *out++ = stream_get_rle_byte();
            gfx_sprite_store_chunky(k, sprite_bytes, sprite_buf, set, header->key_colour);
        }
        break;
    case 2:
        sys_fatal("Can't read LZW, not active");
        break;
    case 3:
        sprite_mode = 1;
        lzss_unpack_start((int)set, (int)header, (int)sprite_buf, sprite_bytes, sprite_mode);
        break;
    default:
        sys_fatal("Unknown compression in sprite file");
        break;
    }
    mem_free(sprite_buf);
    if (header->merge_strips) res_sprite_merge_strips(set);
    return set;
}

#undef gfx_sprite_store_chunky
#pragma pack()
extern struct sprite_set *res_sprite_load(char *res, int fd);
/* Frees a sprite set. */
void res_sprite_free(void *p) { mem_free(p); }

/* Returns the byte size of the image img (a sprite with the 8-byte header, as made by gfx_grab_sprite): width times
   height-field plus 8 header bytes, plus one when the key-colour flag (bit 7 of byte 7) is set. */
unsigned short sprite_set_size(unsigned short *img)
{
    unsigned short bytes = img[0] * img[1] + 8;
    if (((unsigned char *)img)[7] & 0x80) bytes++;
    return bytes;
}

struct sprite_image { unsigned short size, count, width; unsigned char height_div8, flags; unsigned char data[1]; };
extern void gfx_get_block(void *, int, int, int, int); extern int gfx_sprite_data_size(int, int, int, int, int); extern struct sprite_image *mem_alloc(int);
/* Grabs the w x h pixel rectangle at (x, y) of the screen into a new sprite buffer and returns it.  The header is
   size, count (always 1), width, height / 8, key flag (bit 7 of flags); the pixels follow, preceded by the key
   colour byte when key != 0xff.  y must be a multiple of 4 and h a multiple of 8, else a fatal error. */
struct sprite_image *gfx_grab_sprite(int x, int y, int w, int h, int key)
{
    int height_div8, data_size;
    struct sprite_image *image, *image_alias;
    if ((y & 3) || (h & 7)) sys_fatal("Invalid params passed into GrabSprite");
    height_div8 = h / 8;
    data_size = gfx_sprite_data_size(1, w, height_div8, 8, key);
    image = mem_alloc((unsigned short)data_size + 8);
    image->size = data_size;
    image->count = 1;
    image->width = w;
    image->height_div8 = height_div8;
    image->flags = (key != 0xff) << 7;
    image_alias = image;
    gfx_get_block(image_alias->data + (key != 0xff), x, y, w, h);
    if (key != 0xff) image_alias->data[0] = key;
    return image_alias;
}

#define gfx_get_block ((void (*)(unsigned char *, int, int, int, int))gfx_get_block)
struct sprite_header { unsigned short size, count, width; unsigned char height_div8, flags; };

/* Like gfx_grab_sprite, but into the caller's buffer dest (size is stored as the image size; the caller has computed
   it) and with the screen rectangle given as (x, y, width, height).  No caller exists in the program. */
struct sprite_header *gfx_grab_sprite_into(struct sprite_header *dest, int size, int x, int y, int width, int height, int key)
{
    struct sprite_header *image = dest;
    image->size = size;
    image->width = width;
    image->height_div8 = height / 8;
    image->count = 1;
    image->flags = (key != 0xff) << 7;
    gfx_get_block((unsigned char *)(image + 1) + (key != 0xff), x, y, width, height);
    if (key != 0xff) *(unsigned char *)(image + 1) = key;
    return image;
}

#undef gfx_get_block
#include <string.h>
#define sys_fatal ((void (*)(char *))sys_fatal)
#define mem_alloc ((char *(*)(int))mem_alloc)
#pragma pack(1)
struct res_entry { unsigned char unk_00[3]; short len; char *data; };
#pragma pack()
extern int sys_quit_enabled(void); extern void sys_quit_disable(void), sys_quit_enable(void); 
/* Resource loader for fonts (resource type 2).  The packed resource res holds the glyph width table followed by an 8-byte
   sprite file header (the "trailer" at data + len - 8, whose first word is the width table size).  Builds a new block:
   4 bytes for the sprite set pointer, then the width table; the glyph sprites are loaded from file handle fd through
   res_sprite_load, using a copy of res that points at the trailer.  The quit key is disabled while loading when it was enabled.
   NOTE (original behaviour): flag is only set when the quit key was enabled; it is read uninitialised otherwise.
   STANDIN: the macros cast sys_fatal and mem_alloc to prototypes with char pointer parameters/result as the original
   code does; the width table is copied by a loop that steps the source pointer. */
int *res_font_load(struct res_entry *res, int fd)
{
    char *block; char *src; char quit_was_enabled; int i; short *trailer; struct res_entry trailer_res;
    if (sys_quit_enabled()) {
        sys_quit_disable();
        quit_was_enabled = 1;
    }
    trailer = (short *)(res->len + res->data - 8);
    block = mem_alloc(*trailer + 4);
    src = res->data; for (i = 0; i < *trailer; i++, src++) block[i + 4] = *src;
    memcpy(&trailer_res, res, sizeof(trailer_res));
    trailer_res.len = 8;
    trailer_res.data = (char *)trailer;
    *(int *)block = res_sprite_load(&trailer_res, fd);
    if (quit_was_enabled) sys_quit_enable();
    return (int *)block;
}

#undef mem_alloc
#pragma pack()

/* Frees a font block: the glyph sprite set it points to, then the block itself. */
void res_font_free(void **font) { void *sprite_set = *font; mem_free(sprite_set); mem_free(font); }

/* Adds k to every character of the string s in place (string obfuscation); returns s (0 stays 0). */
char *str_shift_chars(char *str, char k)
{
    char *start = str;
    if (str) while (*str) { *str += k; str++; }
    return start;
}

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

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Returns the width in pixels of character c in font number font. */
int text_char_width(int c, int font)
{
    g_text_font = res_get(font, 0);
    return g_text_font[(signed char)c + FONT_WIDTHS_OFFSET];
}

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Returns the glyph height of the font (the 16-bit value at offset 4 of its sprite set). */
int text_font_height(int font)
{
    g_text_font = res_get(font, 0);
    return *(unsigned short *)(*(char **)g_text_font + 4);
}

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

/* Sets the text position (row, column in pixels). */
void text_set_pos(int row, int col) { g_text_row = row; g_text_col = col; }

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

/* Returns the text row. */
int text_get_row(void) { return g_text_row; }

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Returns the text column (where the next glyph goes). */
int text_get_col(void) { return g_text_col; }

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Sets the text colour (0 = draw the glyphs unchanged, else remap them to this colour). */
void text_set_colour(int colour) { g_text_colour = colour; }

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Draws the string s so that it ends at column right_col (right-aligned) on row. */
void text_draw_right(int row, int right_col, signed char *s, int font)
{
    int text_w;
    if (s) { text_w = text_width(s, font); text_draw_at(row, right_col - text_w, s, font); }
}

extern unsigned char *res_get(int, int);
extern void gfx_draw_image(int, int, int, int); extern void gfx_draw_image_remap(int, int, int, int, int);
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;

/* Draws the string s at (row, col). */
void text_draw_at(int row, int col, signed char *s, int font)
{
    g_text_row = row; g_text_col = col;
    text_draw_string(s, font);
}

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

#undef sys_fatal
#undef gfx_get_block
#undef mem_alloc
#pragma pack()

unsigned char g_stream_buf[1024] = { 0 };
unsigned char *g_stream_ptr = 0;
int g_stream_left = 0;
unsigned char g_rle_left = 0;
unsigned char g_rle_pad[3] = { 0x69, 0x7a, 0x65 };   /* bytes before the next name STANDIN: filler bytes that exist only to reproduce the data image */
unsigned char *g_rle_ptr = 0;
unsigned char g_rle_run[132] = { 0 };
int g_stream_fd = 0;
int g_text_colour = 0;
