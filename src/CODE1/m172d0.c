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
#include "c1chgen.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1text.h"
/* Stream and sprite loading and the text drawing of the title / character creation program (the CODE.1 copy of
   the engine module that CODE.2 has too): the buffered byte reader over the open resource file (stream_*), the
   run-length decoder, the callback side of the LZSS unpacker (lzss_put_byte, lzss_unpack_start), the loaders for
   sprite sets and fonts, screen-to-sprite grabbing and the string drawing functions (text_*).
   A font block is: the sprite set pointer (int) followed by a table of glyph widths indexed by character + 4
   (g_text_font[c + FONT_WIDTHS_OFFSET]).
   NOTE on the database names of this module: g_text_colour is the file handle of the byte stream (stream_set_file)
   and g_text_colour_map_ptr is the text colour (0 = draw unchanged); the LZSS state objects are named after the
   twin's roles in a permuted way: here g_lzss_sprite_set holds the row buffer (sprite mode), g_lzss_row_len the
   destination (plain mode), g_lzss_sprite_hdr the fill index in the row, g_lzss_row_buf the row length,
   g_lzss_dst the index of the next sprite, g_lzss_row_fill the sprite set and g_lzss_sprite_index the sprite file
   header. g_rle_run and g_stream_fd form one 132 byte run buffer. */
#include "vmode.h"
#define g_vmode_cols (g_vmode.cols)
#define STREAM_BUFFER_SIZE 0x400   /* the stream reads the file in 1 KB blocks */
#define FONT_WIDTHS_OFFSET 4       /* glyph width table of a font block starts after the sprite set pointer */
#define SPRITE_SET_HEADER_SIZE 8   /* size, count, width, height / 8, flags of a sprite set in memory */
#define SPRITE_FILE_HEADER_SIZE 8  /* header of a sprite file (and of the trailer of a packed font) */
#define SPRITE_KEY_NONE 0xff       /* key colour value: the sprite has no transparent colour */
#define SPRITE_FLAG_KEY 0x80       /* flags bit 7: a key colour byte precedes the pixels */
#define COMPRESSION_RAW 0
#define COMPRESSION_RLE 1
#define COMPRESSION_LZW 2          /* not supported */
#define COMPRESSION_LZSS 3
#define RES_ENTRY_LEN_OFFSET 3     /* resource entry: +3 data length (16 bit), +5 data pointer; 9 bytes */
#define RES_ENTRY_DATA_OFFSET 5
#define RES_ENTRY_SIZE 9

/* Selects file handle `fd` as the source of the byte stream (stream_begin starts reading from it). */
void stream_set_file(int fd) { g_text_colour = fd; }

/* Starts reading the selected file at its current position: fills the 1 KB buffer so that later reads end on
   1 KB file-block boundaries (the first read is shortened to the next boundary). */
extern int pf_file_seek(int, int, int), pf_file_read(void *, int, int); extern int g_text_colour, g_stream_left; extern unsigned char g_stream_buf[], *g_stream_ptr;
void stream_begin(void) { int to_boundary = STREAM_BUFFER_SIZE - (pf_file_seek(0, 1, g_text_colour) & (STREAM_BUFFER_SIZE - 1)); g_stream_left = pf_file_read(g_stream_buf, to_boundary, g_text_colour); g_stream_ptr = g_stream_buf; }

/* Refills the stream buffer with the next 1 KB when it is empty. */
void stream_refill(void) { if (!g_stream_left) { g_stream_left = pf_file_read(g_stream_buf, STREAM_BUFFER_SIZE, g_text_colour); g_stream_ptr = g_stream_buf; } }

/* Returns the next byte of the stream (refilling the buffer when empty). */
unsigned short stream_get_byte(void) { unsigned char *ptr; unsigned short byte; if (!g_stream_left) stream_refill(); ptr = g_stream_ptr; g_stream_left--; byte = *ptr; g_stream_ptr = ptr + 1; return byte; }

/* Output callback of the LZSS unpacker: appends byte `value` to the current row buffer. In sprite mode a full row
   (g_lzss_row_buf bytes) is converted and stored as the next sprite of the set (gfx_sprite_store_chunky) and the
   unpacking is done when all sprites of the header's count are stored; in plain mode the unpacking is done when
   one row length of bytes has been written to the destination. Calls sys_poll_quit once per completed row. */
extern void sys_poll_quit(void), gfx_sprite_store_chunky(int, int, unsigned char *, void *, int); extern volatile unsigned char g_lzss_sprite_mode; extern unsigned char g_lzss_done; extern char *g_lzss_sprite_set, *g_lzss_row_len; extern int g_lzss_sprite_hdr, g_lzss_row_buf, g_lzss_dst, g_lzss_row_fill; extern unsigned char *g_lzss_sprite_index;
void lzss_put_byte(char value) { if (g_lzss_sprite_mode) { if (!g_lzss_done) { g_lzss_sprite_set[g_lzss_sprite_hdr] = value; g_lzss_sprite_hdr++; if (g_lzss_sprite_hdr >= g_lzss_row_buf) { sys_poll_quit(); gfx_sprite_store_chunky(g_lzss_dst, g_lzss_row_buf, (unsigned char *)g_lzss_sprite_set, (void *)g_lzss_row_fill, g_lzss_sprite_index[5]); g_lzss_sprite_hdr = 0; g_lzss_dst++; } if (*(short *)g_lzss_sprite_index <= g_lzss_dst) g_lzss_done = 1; } } else if (!g_lzss_done) { g_lzss_row_len[g_lzss_sprite_hdr] = value; g_lzss_sprite_hdr++; if (g_lzss_sprite_hdr >= g_lzss_row_buf) { sys_poll_quit(); g_lzss_sprite_hdr = 0; g_lzss_done = 1; } } }

/* Starts unpacking an LZSS stream from the byte stream. Sprite mode (sprite_mode != 0): sprite_set receives the
   sprites, header is the sprite file header (its count and key colour decide where it ends), buffer is the row
   buffer and row_len the bytes per sprite; plain mode: buffer is the destination and row_len the number of bytes
   to unpack. Runs the unpacker (lzss_unpack) to completion. */
void lzss_unpack_start(int sprite_set, int header, int buffer, int row_len, unsigned char sprite_mode) { g_lzss_sprite_mode = sprite_mode; g_lzss_done = 0; g_lzss_sprite_index = (unsigned char *)header; g_lzss_sprite_hdr = 0; g_lzss_dst = 0; g_lzss_row_buf = row_len; g_lzss_row_fill = sprite_set; if (g_lzss_sprite_mode) g_lzss_sprite_set = (char *)buffer; else g_lzss_row_len = (char *)buffer; lzss_unpack(); }

/* Reads `count` bytes from the stream into dst, using the 1 KB buffer (refilled when empty, and once more when the
   request spans the end of the buffer). */
void *memcpy(void *, const void *, unsigned);
void stream_read(int count, unsigned char *dst) { int first_part; stream_refill(); if (g_stream_left >= count) { memcpy(dst, g_stream_ptr, count); g_stream_ptr += count; } else { first_part = g_stream_left; memcpy(dst, g_stream_ptr, first_part); count -= first_part; g_stream_left = pf_file_read(g_stream_buf, STREAM_BUFFER_SIZE, g_text_colour); memcpy(first_part + dst, g_stream_buf, count); g_stream_ptr = g_stream_buf + count; } g_stream_left -= count; }

/* Returns the next byte of a run-length encoded stream (the packing used by sprite compression type 1). A control
   byte below 0x80 is followed by control + 1 literal bytes; a control byte of 0x80 or more repeats the single byte
   that follows (257 - control) times. The current run is kept in g_rle_run (its tail is the object g_stream_fd). */
void *memset(void *, int, unsigned); extern unsigned char g_rle_left, g_rle_run[], g_stream_fd[], *g_rle_ptr;
unsigned char stream_get_rle_byte(void) { signed char control; unsigned char value, *ptr; if (!g_rle_left) { g_rle_ptr = g_rle_run; control = stream_get_byte(); if (control >= 0) { g_rle_left = control + 1; stream_read(g_rle_left, g_rle_run); } else { g_rle_left = -control + 1; value = stream_get_byte(); g_rle_run[0] = value; memset(g_stream_fd, value, g_rle_left - 1); } } ptr = g_rle_ptr; g_rle_left--; value = *ptr; g_rle_ptr = ptr + 1; return value; }

/* Decodes w * h * 8 bytes of the run-length encoded stream into dst (one sprite of w x 8h pixels). */
void stream_read_rle(unsigned char *dst, int w, int h) { int k, byte_count = w * h * 8; for (k = 0; k < byte_count; k++, dst++) *dst = stream_get_rle_byte(); }

/* Copies w * h * 8 raw bytes from the byte stream into dst (one sprite of w x 8h pixels). */
void stream_read_raw(unsigned char *dst, int w, int h) { int k, byte_count = w * h * 8; for (k = 0; k < byte_count; k++, dst++) *dst = stream_get_byte(); }

#pragma pack(1)
struct sprite_file_header { short count, width; unsigned char height_div8, key_colour, compression, merge_strips; };
struct sprite_set { short size, count, width; unsigned char height_div8, flags; };
#pragma pack()


/* Loads the sprites of resource `res` from file `fd` and returns the sprite set (in memory: header of 8 bytes, then
   count sprites of size bytes each; flags bit 7 = a key colour is present). The sprite file header (count, width,
   height / 8, key colour (0xff = none), compression type, strip-merge flag) is found through the resource entry
   (+5). Compression 0 = raw, 1 = run-length, 2 = LZW (not supported: fatal), 3 = LZSS; each sprite is unpacked
   into a temporary buffer and stored in the planar form of the screen (gfx_sprite_store_chunky). Afterwards a set
   with the strip-merge flag is merged (res_sprite_merge_strips). */
extern void mem_free(void *), res_sprite_merge_strips(struct sprite_set *);
extern int gfx_sprite_data_size(int, int, int, int, int); extern void *mem_alloc(int);
struct sprite_set *res_sprite_load(char *res, int fd)
{
    int data_size; unsigned char *sprite_buf; struct sprite_file_header *header; struct sprite_set *set; int i; int k; int sprite_bytes;
    g_text_colour = fd;
    header = *(struct sprite_file_header **)(res + RES_ENTRY_DATA_OFFSET);
    if (header->count == 0) sys_fatal("Sprite file has no sprites in it");
    data_size = gfx_sprite_data_size(header->count, header->width, header->height_div8, 8, header->key_colour);
    set = mem_alloc(data_size + SPRITE_SET_HEADER_SIZE);
    set->size = data_size / header->count;
    set->width = header->width;
    set->height_div8 = header->height_div8;
    set->count = header->count;
    set->flags = (header->key_colour != SPRITE_KEY_NONE) << 7;
    sprite_bytes = header->width * header->height_div8 * 8;
    sprite_buf = mem_alloc(sprite_bytes);
    if (!sprite_buf) sys_fatal("Sprites in file too large to load");
    stream_begin();
    switch (header->compression) {
    case COMPRESSION_RAW:
        for (i = 0; i < header->count; i++) {
            sys_poll_quit();
            stream_read_raw(sprite_buf, header->width, header->height_div8);
            gfx_sprite_store_chunky(i, sprite_bytes, sprite_buf, set, header->key_colour);
        }
        break;
    case COMPRESSION_RLE:
        for (k = 0; k < header->count; k++) {
            sys_poll_quit();
            stream_read_rle(sprite_buf, header->width, header->height_div8);
            gfx_sprite_store_chunky(k, sprite_bytes, sprite_buf, set, header->key_colour);
        }
        break;
    case COMPRESSION_LZW:
        sys_fatal("Can't read LZW, not active");
        break;
    case COMPRESSION_LZSS:
        lzss_unpack_start((int)set, (int)header, (int)sprite_buf, sprite_bytes, 1);
        break;
    default:
        sys_fatal("Unknown compression in sprite file");
        break;
    }
    mem_free(sprite_buf);
    if (header->merge_strips) res_sprite_merge_strips(set);
    return set;
}

#pragma pack()
/* Frees a sprite set. */
void res_sprite_free(int set) { mem_free((void *)set); }

/* Returns the total byte size of a sprite set in memory: size (per sprite) times count plus the 8 header bytes, plus
   one when the key-colour flag (bit 7 of byte 7) is set. */
struct sprite_set_view { short size, count; char unk_04[3]; unsigned char flags; };
short sprite_set_size(struct sprite_set_view *set) { short bytes = set->size * set->count + SPRITE_SET_HEADER_SIZE; if (set->flags & SPRITE_FLAG_KEY) bytes++; return bytes; }

/* Grabs the w x h pixel rectangle at (x, y) of the screen (y must be a multiple of 4 and h a multiple of 8, else a
   fatal error) into a new sprite buffer and returns it. The header is size, count (always
   1), width, height / 8, key flag (bit 7 of flags); the pixels follow, preceded by the key colour byte when key !=
   0xff. */
struct sprite_header { unsigned short size, count, width; unsigned char height_div8, flags; };
extern void sys_fatal(char *), gfx_get_block(unsigned char *, int, int, int, int); extern void *mem_alloc(int);
struct sprite_header *gfx_grab_sprite(int x, int y, int w, int h, int key) { unsigned short data_size; struct sprite_header *image; if ((y & 3) || (h & 7)) sys_fatal("Invalid params passed into GrabSprite"); data_size = gfx_sprite_data_size(1, w, h / 8, 8, key); image = mem_alloc(data_size + SPRITE_SET_HEADER_SIZE); image->size = data_size; image->width = w; image->height_div8 = h / 8; image->count = 1; image->flags = (key != SPRITE_KEY_NONE) << 7; gfx_get_block((unsigned char *)(image + 1) + (key != SPRITE_KEY_NONE), x, y, w, h); if (key != SPRITE_KEY_NONE) *(unsigned char *)(image + 1) = key; return image; }

#include "records.h"
/* Like gfx_grab_sprite, but into the caller's buffer `dest` (`size` is stored as the image size; the caller has computed
   it) and with the screen rectangle given as (x, y, width, height). Returns `dest`. */
struct sprite_image { short size, count, width; unsigned char height_div8, flags; unsigned char data[1]; };
struct sprite_image *gfx_grab_sprite_into(struct sprite_image *dest, int size, int x, int y, int width, int height, int key) { struct sprite_image *image = dest; image->size = size; image->width = width; image->height_div8 = height / 8; image->count = 1; image->flags = (key != SPRITE_KEY_NONE) << 7; gfx_get_block(image->data + (key != SPRITE_KEY_NONE), x, y, width, height); if (key != SPRITE_KEY_NONE) image->data[0] = key; return image; }

/* Resource loader for fonts: the packed resource `hdr` holds the glyph width table followed by an 8-byte sprite
   file header (the "trailer" at data + len - 8, whose first word is the width table size). Builds a new block: 4
   bytes for the sprite set pointer, then the width table; the glyph sprites are loaded from file handle `fd`
   through res_sprite_load, using a copy of the resource entry that points at the trailer. The quit key is disabled
   while loading when it was enabled.
   NOTE (original behaviour): quit_was_enabled is only set when the quit key was enabled; it is read uninitialised
   otherwise.
   STANDIN: the resource entry copy is a raw 12 byte buffer written through casts, and quit_was_enabled is volatile,
   only to reproduce the original code generation. */
extern int sys_quit_enabled(void); extern void sys_quit_disable(void), sys_quit_enable(void);
unsigned char *res_font_load(char *hdr, int fd)
{
    char trailer_res[12]; volatile char quit_was_enabled; short *trailer; unsigned char *block; char *src; int i;
    if (sys_quit_enabled()) {
        quit_was_enabled = 1;
        sys_quit_disable();
    }
    trailer = (short *)(*(char **)(hdr + RES_ENTRY_DATA_OFFSET) + *(short *)(hdr + RES_ENTRY_LEN_OFFSET) - SPRITE_FILE_HEADER_SIZE);
    block = mem_alloc(*trailer + FONT_WIDTHS_OFFSET);
    for (i = 0, src = *(char **)(hdr + RES_ENTRY_DATA_OFFSET); i < *trailer; i++, src++) block[i + FONT_WIDTHS_OFFSET] = *src;
    memcpy(trailer_res, hdr, RES_ENTRY_SIZE);
    *(short *)(trailer_res + RES_ENTRY_LEN_OFFSET) = SPRITE_FILE_HEADER_SIZE;
    *(short **)(trailer_res + RES_ENTRY_DATA_OFFSET) = trailer;
    *(int *)block = res_sprite_load(trailer_res, fd);
    if (quit_was_enabled) sys_quit_enable();
    return block;
}

/* Frees a font block: the glyph sprite set it points to, then the block itself.
   STANDIN: the block pointer is copied to a second local before it is read, to reproduce the original code generation. */
void res_font_free(int *font) { int *copy = font; res_sprite_free(*copy); mem_free(font); }

#include <i86.h>
/* Adds k to every character of the string s in place (string obfuscation); returns s (0 stays 0). */
char *str_shift_chars(char *s, char k) { char *start; start = s; if (s) while (*s) { *s += k; s++; } return start; }

/* Returns the width in pixels of the string s in font number font (sum of the glyph widths; 0 for a null string).
   Also makes that font current (g_text_font). */
extern unsigned char *res_get(int, int); extern unsigned char *g_text_font;
int text_width(signed char *s, int font) { int width; g_text_font = res_get(font, 0); width = 0; if (s) while (*s) { width += (g_text_font + FONT_WIDTHS_OFFSET)[*s]; s++; } return width; }

/* Like text_width, but only the first n characters count. */
int text_width_n(signed char *s, int font, int n) { int width; g_text_font = res_get(font, 0); width = 0; if (s) while (*s && n) { width += (g_text_font + FONT_WIDTHS_OFFSET)[*s]; s++; n--; } return width; }

/* Returns the width in pixels of character c in font number font (also makes that font current). */
int text_char_width(signed char c, int font) { unsigned char *font_data = res_get(font, 0); g_text_font = font_data; return font_data[c + FONT_WIDTHS_OFFSET]; }

/* Selects font number font and returns its glyph height (the 16-bit value at offset 4 of its sprite set). */
int text_font_height(int font) { g_text_font = res_get(font, 0); return (*(unsigned short **)g_text_font)[2]; }

/* Draws character c at the text position (g_text_row, g_text_col) in font number font, remapped to the text colour
   (g_text_colour_map_ptr) when that is nonzero, and advances the column by the glyph width. */
extern void gfx_draw_image_remap(int, int, int, int, int), gfx_draw_image(int, int, int, int);
void text_draw_char(int c, int font) { g_text_font = res_get(font, 0); if (g_text_colour_map_ptr) gfx_draw_image_remap((signed char)c, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour_map_ptr); else gfx_draw_image((signed char)c, g_text_row, g_text_col, *(int *)g_text_font); g_text_col += *(g_text_font + FONT_WIDTHS_OFFSET + (signed char)c); }

/* Draws the string s at the text position in font number font in the current text colour; the position advances
   along the string. */
void text_draw_string(signed char *s, int font) { g_text_font = res_get(font, 0); if (s) while (*s) { if (g_text_colour_map_ptr) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour_map_ptr); else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font); g_text_col += (g_text_font + FONT_WIDTHS_OFFSET)[*s]; s++; } }

/* Draws at most max_chars characters of the string s (like text_draw_string). */
void text_draw_string_n(signed char *s, int font, int max_chars)
{
    g_text_font = res_get(font, 0);
    if (s) while (*s && max_chars) {
        if (g_text_colour_map_ptr) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour_map_ptr);
        else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font);
        g_text_col += *(g_text_font + FONT_WIDTHS_OFFSET + *s);
        s++;
        max_chars--;
    }
}

/* Sets the text position (row, column in pixels). */
void text_set_pos(int row, int col) { g_text_row = row; g_text_col = col; }

/* Draws the string s in font number font on `row`, centred in the span of span_width pixels that starts at column
   `left`. */
extern int text_width(char *, int); extern void text_draw_string(char *, int);
void text_draw_centred(int row, int left, int span_width, char *s, int font) { if (s) { g_text_font = res_get(font, 0); g_text_row = row; g_text_col = left + ((span_width - text_width(s, font)) >> 1); text_draw_string(s, font); } }

/* Returns the text row. */
int text_get_row(void) { return g_text_row; }

/* Returns the text column (where the next glyph goes). */
int text_get_col(void) { return g_text_col; }

/* Sets the text colour (0 = draw the glyphs unchanged, else remap them to this colour). */
void text_set_colour(int colour) { g_text_colour_map_ptr = colour; }

/* Draws the string s so that it ends at column right_col (right-aligned) on `row`; nothing for a null string. */
void text_draw_right(int row, int right_col, int s, int font) { if (s) { text_set_pos(row, right_col - text_width(s, font)); text_draw_string(s, font); } }

/* Draws the string s at (row, col). */
void text_draw_at(int row, int col, int s, int font) { text_set_pos(row, col); text_draw_string(s, font); }

/* Draws the string s at (row, col) in font number font, stopping before the first glyph that would not fit in the
   remaining `room` pixels. */
void text_draw_clipped(int row, int col, unsigned char *s, int font, int room)
{
    text_set_pos(row, col);
    g_text_font = res_get(font, 0);
    if (s) {
        room -= g_text_font[*s + FONT_WIDTHS_OFFSET];
        while (*s && room > 0) {
            if (g_text_colour_map_ptr) gfx_draw_image_remap(*s, g_text_row, g_text_col, *(int *)g_text_font, g_text_colour_map_ptr);
            else gfx_draw_image(*s, g_text_row, g_text_col, *(int *)g_text_font);
            g_text_col += (g_text_font + FONT_WIDTHS_OFFSET)[*s];
            s++;
            room -= g_text_font[*s + FONT_WIDTHS_OFFSET];
        }
    }
}

/* Module data: the stream buffer and its state, the run-length run buffer, the stream file handle and the text colour. */
unsigned char g_stream_buf[1024] = { 0 };
unsigned char *g_stream_ptr = 0;
int g_stream_left = 0;
unsigned char g_rle_left = 0;
unsigned char g_pad_00032879[3] = { 0x6f, 0x75, 0x72 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
unsigned char *g_rle_ptr = 0;
unsigned char g_rle_run[1] = { 0 };
unsigned char g_stream_fd[131] = { 0 };
int g_text_colour = 0;
int g_text_colour_map_ptr = 0;
unsigned char g_pad_0003290c[12] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
