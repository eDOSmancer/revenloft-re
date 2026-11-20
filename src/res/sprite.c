/* @modular CODE1 */
extern volatile unsigned char g_lzss_sprite_mode;
extern unsigned char g_lzss_done;
extern char *g_lzss_row_buf;
extern char *g_lzss_dst;
extern int g_lzss_row_fill;
extern int g_lzss_sprite_index;
extern int g_lzss_row_len;
extern int g_lzss_sprite_set;
extern unsigned char *g_lzss_sprite_hdr;
/* The program's side of the sprite-set loader (defined by the engine, src/engine/gfx/sprops.c): progress() at each
   point where the loader used to poll the quit key, store() for each unpacked sprite (the planar conversion). */
struct res_sprite_ops { void (*progress)(void); void (*store)(int index, int bytes, unsigned char *chunky, void *set, int key); };
extern struct res_sprite_ops g_res_sprite_ops;
/* @fragment CODE1:m172d0:9 */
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
   The LZSS state objects lie in another order than in the twin (m3f960); g_rle_run and g_rle_run_tail form one
   132 byte run buffer. */
#include "vmode.h"
#define g_vmode_rows (g_vmode.rows)
#include "rescodes.h"
#define SPRITE_FILE_HEADER_SIZE 8  /* header of a sprite file (and of the trailer of a packed font) */
#define SPRITE_KEY_NONE 0xff       /* key colour value: the sprite has no transparent colour */
#define COMPRESSION_RAW 0
#define COMPRESSION_RLE 1
#define COMPRESSION_LZW 2          /* not supported */
#define COMPRESSION_LZSS 3
#define RES_ENTRY_LEN_OFFSET 3     /* resource entry: +3 data length (16 bit), +5 data pointer; 9 bytes */

/* Selects file handle `fd` as the source of the byte stream (stream_begin starts reading from it). */
void stream_set_file(int fd) { g_stream_fd = fd; }
/* @modular CODE2 */
extern unsigned char g_lzss_sprite_mode;
extern unsigned char g_lzss_done;
extern int g_lzss_sprite_set;
extern int g_lzss_row_len;
extern unsigned char *g_lzss_sprite_hdr;
extern unsigned char *g_lzss_dst;
extern unsigned char *g_lzss_row_buf;
extern int g_lzss_row_fill;
extern int g_lzss_sprite_index;
/* The program's side of the sprite-set loader (defined by the engine, src/engine/gfx/sprops.c): progress() at each
   point where the loader used to poll the quit key, store() for each unpacked sprite (the planar conversion). */
struct res_sprite_ops { void (*progress)(void); void (*store)(int index, int bytes, unsigned char *chunky, void *set, int key); };
extern struct res_sprite_ops g_res_sprite_ops;
/* @fragment CODE2:m3f960:8 */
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
#include "rescodes.h"

/* Selects file handle fd as the source of the byte stream (stream_begin starts reading from it). */
void stream_set_file(int fd) { g_stream_fd = fd; }
/* @fragment CODE1:m172d0:10 */

/* Starts reading the selected file at its current position: fills the 1 KB buffer so that later reads end on
   1 KB file-block boundaries (the first read is shortened to the next boundary). */
extern int pf_file_seek(int, int, int), pf_file_read(void *, int, int); extern int g_stream_fd, g_stream_left; extern unsigned char g_stream_buf[], *g_stream_ptr;
void stream_begin(void) { int to_boundary = STREAM_BUFFER_SIZE - (pf_file_seek(0, 1, g_stream_fd) & (STREAM_BUFFER_SIZE - 1)); g_stream_left = pf_file_read(g_stream_buf, to_boundary, g_stream_fd); g_stream_ptr = g_stream_buf; }
/* @fragment CODE2:m3f960:9 */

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
/* @fragment CODE1:m172d0:11 */

/* Refills the stream buffer with the next 1 KB when it is empty. */
void stream_refill(void) { if (!g_stream_left) { g_stream_left = pf_file_read(g_stream_buf, STREAM_BUFFER_SIZE, g_stream_fd); g_stream_ptr = g_stream_buf; } }
/* @fragment CODE2:m3f960:10 */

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
/* @fragment CODE1:m172d0:12 */

/* Returns the next byte of the stream (refilling the buffer when empty). */
unsigned short stream_get_byte(void) { unsigned char *ptr; unsigned short byte; if (!g_stream_left) stream_refill(); ptr = g_stream_ptr; g_stream_left--; byte = *ptr; g_stream_ptr = ptr + 1; return byte; }
/* @fragment CODE2:m3f960:11 */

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
/* @fragment CODE1:m172d0:13 */

/* Output callback of the LZSS unpacker: appends byte `value` to the current row buffer. In sprite mode a full row
   (g_lzss_row_len bytes) is handed to the store hook as the next sprite of the set and the
   unpacking is done when all sprites of the header's count are stored; in plain mode the unpacking is done when
   one row length of bytes has been written to the destination. Calls the program's progress hook once per completed
   row; the sprite store is the program's store hook (g_res_sprite_ops). */
extern volatile unsigned char g_lzss_sprite_mode; extern unsigned char g_lzss_done; extern char *g_lzss_row_buf, *g_lzss_dst; extern int g_lzss_row_fill, g_lzss_row_len, g_lzss_sprite_index, g_lzss_sprite_set; extern unsigned char *g_lzss_sprite_hdr;
void lzss_put_byte(char value) { if (g_lzss_sprite_mode) { if (!g_lzss_done) { g_lzss_row_buf[g_lzss_row_fill] = value; g_lzss_row_fill++; if (g_lzss_row_fill >= g_lzss_row_len) { g_res_sprite_ops.progress(); g_res_sprite_ops.store(g_lzss_sprite_index, g_lzss_row_len, (unsigned char *)g_lzss_row_buf, (void *)g_lzss_sprite_set, g_lzss_sprite_hdr[5]); g_lzss_row_fill = 0; g_lzss_sprite_index++; } if (*(short *)g_lzss_sprite_hdr <= g_lzss_sprite_index) g_lzss_done = 1; } } else if (!g_lzss_done) { g_lzss_dst[g_lzss_row_fill] = value; g_lzss_row_fill++; if (g_lzss_row_fill >= g_lzss_row_len) { g_res_sprite_ops.progress(); g_lzss_row_fill = 0; g_lzss_done = 1; } } }
/* @fragment CODE2:m3f960:12 */

extern unsigned char g_lzss_sprite_mode, g_lzss_done, *g_lzss_row_buf, *g_lzss_dst, *g_lzss_sprite_hdr; extern int g_lzss_row_fill, g_lzss_row_len, g_lzss_sprite_index, g_lzss_sprite_set;
/* Output callback of the LZSS unpacker: appends byte value to the current row buffer.  In sprite mode a full row (g_lzss_row_len
   bytes) is handed to the store hook as the next sprite of the set and the unpacking is
   done when all sprites of the header's count are stored; in plain mode the unpacking is done when g_lzss_row_len
   bytes have been written to the destination.  Calls the program's progress hook once per completed row; the sprite
   store is the program's store hook (g_res_sprite_ops). */
void lzss_put_byte(int value)
{
    int next_fill = g_lzss_row_fill + 1; unsigned char *target;
    if (g_lzss_sprite_mode) {
        if (g_lzss_done) return;
        target = g_lzss_row_buf + g_lzss_row_fill;
        g_lzss_row_fill = next_fill;
        *target = value;
        if (next_fill >= g_lzss_row_len) {
            g_res_sprite_ops.progress();
            g_res_sprite_ops.store(g_lzss_sprite_index, g_lzss_row_len, g_lzss_row_buf, (void *)g_lzss_sprite_set, g_lzss_sprite_hdr[5]);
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
        g_res_sprite_ops.progress();
        g_lzss_row_fill = 0;
    }
    g_lzss_done = 1;
}
/* @fragment CODE1:m172d0:14 */

/* Starts unpacking an LZSS stream from the byte stream. Sprite mode (sprite_mode != 0): sprite_set receives the
   sprites, header is the sprite file header (its count and key colour decide where it ends), buffer is the row
   buffer and row_len the bytes per sprite; plain mode: buffer is the destination and row_len the number of bytes
   to unpack. Runs the unpacker (lzss_unpack) to completion. */
void lzss_unpack_start(int sprite_set, int header, int buffer, int row_len, unsigned char sprite_mode) { g_lzss_sprite_mode = sprite_mode; g_lzss_done = 0; g_lzss_sprite_hdr = (unsigned char *)header; g_lzss_row_fill = 0; g_lzss_sprite_index = 0; g_lzss_row_len = row_len; g_lzss_sprite_set = sprite_set; if (g_lzss_sprite_mode) g_lzss_row_buf = (char *)buffer; else g_lzss_dst = (char *)buffer; lzss_unpack(); }
/* @fragment CODE2:m3f960:13 */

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
/* @fragment CODE1:m172d0:15 */

/* Reads `count` bytes from the stream into dst, using the 1 KB buffer (refilled when empty, and once more when the
   request spans the end of the buffer). */
void *memcpy(void *, const void *, unsigned);
void stream_read(int count, unsigned char *dst) { int first_part; stream_refill(); if (g_stream_left >= count) { memcpy(dst, g_stream_ptr, count); g_stream_ptr += count; } else { first_part = g_stream_left; memcpy(dst, g_stream_ptr, first_part); count -= first_part; g_stream_left = pf_file_read(g_stream_buf, STREAM_BUFFER_SIZE, g_stream_fd); memcpy(first_part + dst, g_stream_buf, count); g_stream_ptr = g_stream_buf + count; } g_stream_left -= count; }
/* @fragment CODE2:m3f960:14 */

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
/* @fragment CODE1:m172d0:16 */

/* Returns the next byte of a run-length encoded stream (the packing used by sprite compression type 1). A control
   byte below 0x80 is followed by control + 1 literal bytes; a control byte of 0x80 or more repeats the single byte
   that follows (257 - control) times. The current run is kept in g_rle_run (its tail is the object g_rle_run_tail). */
void *memset(void *, int, unsigned); extern unsigned char g_rle_left, g_rle_run[], g_rle_run_tail[], *g_rle_ptr;
unsigned char stream_get_rle_byte(void) { signed char control; unsigned char value, *ptr; if (!g_rle_left) { g_rle_ptr = g_rle_run; control = stream_get_byte(); if (control >= 0) { g_rle_left = control + 1; stream_read(g_rle_left, g_rle_run); } else { g_rle_left = -control + 1; value = stream_get_byte(); g_rle_run[0] = value; memset(g_rle_run_tail, value, g_rle_left - 1); } } ptr = g_rle_ptr; g_rle_left--; value = *ptr; g_rle_ptr = ptr + 1; return value; }
/* @fragment CODE2:m3f960:15 */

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
/* @fragment CODE1:m172d0:17 */

/* Decodes w * h * 8 bytes of the run-length encoded stream into dst (one sprite of w x 8h pixels). */
void stream_read_rle(unsigned char *dst, int w, int h) { int k, byte_count = w * h * 8; for (k = 0; k < byte_count; k++, dst++) *dst = stream_get_rle_byte(); }
/* @fragment CODE2:m3f960:16 */

/* Decodes w * h * 8 bytes of the run-length encoded stream into dst (one sprite of w x 8h pixels). */
void stream_read_rle(unsigned char *dst, int w, int h)
{
    int k, byte_count = w * h * 8;
    for (k = 0; k < byte_count; k++) *dst++ = stream_get_rle_byte();
}
/* @fragment CODE1:m172d0:18 */

/* Copies w * h * 8 raw bytes from the byte stream into dst (one sprite of w x 8h pixels). */
void stream_read_raw(unsigned char *dst, int w, int h) { int k, byte_count = w * h * 8; for (k = 0; k < byte_count; k++, dst++) *dst = stream_get_byte(); }
/* @fragment CODE2:m3f960:17 */

extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];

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

extern long pf_file_seek(long, int, int); extern int pf_file_read(void *, unsigned, int);
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];

extern void sys_fatal(const char *);

extern int gfx_sprite_data_size(int, int, int, int, int); extern void *mem_alloc(int); 
/* @modular CODE1 CODE2 */
extern void pf_host_fatal(char *);   /* step 3.13: res_sprite_load's fatal errors go to the platform (include/pf_host.h) */
/* @fragment CODE1:m172d0:19 CODE2:m3f960:18 */

#pragma pack(1)
struct sprite_file_header { short count, width; unsigned char height_div8, key_colour, compression, merge_strips; };
struct sprite_set { short size, count, width; unsigned char height_div8, flags; };
#pragma pack()
/* @fragment CODE1:m172d0:20 */


/* Loads the sprites of resource `res` from file `fd` and returns the sprite set (in memory: header of 8 bytes, then
   count sprites of size bytes each; flags bit 7 = a key colour is present). The sprite file header (count, width,
   height / 8, key colour (0xff = none), compression type, strip-merge flag) is found through the resource entry
   (+5). Compression 0 = raw, 1 = run-length, 2 = LZW (not supported: fatal), 3 = LZSS; each sprite is unpacked
   into a temporary buffer and handed to the program's store hook (g_res_sprite_ops.store: the engine converts it to
   the planar form of the screen); the progress hook runs before each raw / run-length sprite (the engine polls the
   quit key there). Afterwards a set with the strip-merge flag is merged (res_sprite_merge_strips). */
extern void mem_free(void *), res_sprite_merge_strips(struct sprite_set *);
extern int gfx_sprite_data_size(int, int, int, int, int); extern void *mem_alloc(int);
struct sprite_set *res_sprite_load(char *res, int fd)
{
    int data_size; unsigned char *sprite_buf; struct sprite_file_header *header; struct sprite_set *set; int i; int k; int sprite_bytes;
    g_stream_fd = fd;
    header = *(struct sprite_file_header **)(res + RES_ENTRY_DATA_OFFSET);
    if (header->count == 0) pf_host_fatal("Sprite file has no sprites in it");
    data_size = gfx_sprite_data_size(header->count, header->width, header->height_div8, 8, header->key_colour);
    set = mem_alloc(data_size + SPRITE_SET_HEADER_SIZE);
    set->size = data_size / header->count;
    set->width = header->width;
    set->height_div8 = header->height_div8;
    set->count = header->count;
    set->flags = (header->key_colour != SPRITE_KEY_NONE) << 7;
    sprite_bytes = header->width * header->height_div8 * 8;
    sprite_buf = mem_alloc(sprite_bytes);
    if (!sprite_buf) pf_host_fatal("Sprites in file too large to load");
    stream_begin();
    switch (header->compression) {
    case COMPRESSION_RAW:
        for (i = 0; i < header->count; i++) {
            g_res_sprite_ops.progress();
            stream_read_raw(sprite_buf, header->width, header->height_div8);
            g_res_sprite_ops.store(i, sprite_bytes, sprite_buf, set, header->key_colour);
        }
        break;
    case COMPRESSION_RLE:
        for (k = 0; k < header->count; k++) {
            g_res_sprite_ops.progress();
            stream_read_rle(sprite_buf, header->width, header->height_div8);
            g_res_sprite_ops.store(k, sprite_bytes, sprite_buf, set, header->key_colour);
        }
        break;
    case COMPRESSION_LZW:
        pf_host_fatal("Can't read LZW, not active");
        break;
    case COMPRESSION_LZSS:
        lzss_unpack_start((int)set, (int)header, (int)sprite_buf, sprite_bytes, 1);
        break;
    default:
        pf_host_fatal("Unknown compression in sprite file");
        break;
    }
    mem_free(sprite_buf);
    if (header->merge_strips) res_sprite_merge_strips(set);
    return set;
}
/* @fragment CODE2:m3f960:19 */
/* Loads the sprites of resource res from file fd and returns the sprite set (in memory: header of 8 bytes, then
   count sprites of size bytes each; flags bit 7 = a key colour is present).  The sprite file header (count, width,
   height / 8, key colour (0xff = none), compression type, strip-merge flag) is found through the resource entry (+5).
   Compression 0 = raw, 1 = run-length, 2 = LZW (not supported: fatal), 3 = LZSS; each sprite is unpacked into a
   temporary buffer and handed to the program's store hook (g_res_sprite_ops.store: the engine converts it to the
   planar form of the screen); the progress hook runs before each raw / run-length sprite (the engine polls the quit
   key there).  Afterwards a set with the strip-merge flag is merged (res_sprite_merge_strips).
   STANDIN: the int variable sprite_mode (not the literal 1) is passed to lzss_unpack_start so that the call is not
   folded by the optimiser. */
struct sprite_set *res_sprite_load(char *res, int fd)
{
    struct sprite_file_header *header; struct sprite_set *set; int i; struct sprite_set *unused_set; int sprite_bytes; unsigned char *sprite_buf; int k; int data_size, j, pixel_count; unsigned char *out; int sprite_mode;
    header = *(struct sprite_file_header **)(res + 5);
    g_stream_fd = fd;
    if (header->count == 0) pf_host_fatal("Sprite file has no sprites in it");
    data_size = gfx_sprite_data_size(header->count, header->width, header->height_div8, 8, header->key_colour);
    set = mem_alloc(data_size + 8);
    set->size = data_size / header->count;
    set->width = header->width;
    set->height_div8 = header->height_div8;
    set->count = header->count;
    set->flags = (header->key_colour != 0xff) << 7;
    sprite_bytes = header->width * header->height_div8 * 8;
    sprite_buf = mem_alloc(sprite_bytes);
    if (!sprite_buf) pf_host_fatal("Sprites in file too large to load");
    stream_begin();
    switch (header->compression) {
    case 0:
        for (i = 0; i < header->count; i++) {
            g_res_sprite_ops.progress();
            out = sprite_buf;
            pixel_count = header->width * header->height_div8 * 8;
            for (j = 0; j < pixel_count; j++) *out++ = stream_get_byte();
            g_res_sprite_ops.store(i, sprite_bytes, sprite_buf, set, header->key_colour);
        }
        break;
    case 1:
        for (k = 0; k < header->count; k++) {
            g_res_sprite_ops.progress();
            out = sprite_buf;
            pixel_count = header->width * header->height_div8 * 8;
            for (j = 0; j < pixel_count; j++) *out++ = stream_get_rle_byte();
            g_res_sprite_ops.store(k, sprite_bytes, sprite_buf, set, header->key_colour);
        }
        break;
    case 2:
        pf_host_fatal("Can't read LZW, not active");
        break;
    case 3:
        sprite_mode = 1;
        lzss_unpack_start((int)set, (int)header, (int)sprite_buf, sprite_bytes, sprite_mode);
        break;
    default:
        pf_host_fatal("Unknown compression in sprite file");
        break;
    }
    mem_free(sprite_buf);
    if (header->merge_strips) res_sprite_merge_strips(set);
    return set;
}
/* @fragment CODE1:m172d0:21 */

#pragma pack()
/* Frees a sprite set. */
void res_sprite_free(int set) { mem_free((void *)set); }
/* @fragment CODE2:m3f960:20 */

#pragma pack()
extern struct sprite_set *res_sprite_load(char *res, int fd);
/* Frees a sprite set. */
void res_sprite_free(void *p) { mem_free(p); }
/* @fragment CODE1:m172d0:22 */

/* Returns the total byte size of a sprite set in memory: size (per sprite) times count plus the 8 header bytes, plus
   one when the key-colour flag (bit 7 of byte 7) is set. */
struct sprite_set_view { short size, count; char unk_04[3]; unsigned char flags; };
short sprite_set_size(struct sprite_set_view *set) { short bytes = set->size * set->count + SPRITE_SET_HEADER_SIZE; if (set->flags & SPRITE_FLAG_KEY) bytes++; return bytes; }
/* @fragment CODE2:m3f960:21 */

/* Returns the byte size of the image img (a sprite with the 8-byte header, as made by gfx_grab_sprite): width times
   height-field plus 8 header bytes, plus one when the key-colour flag (bit 7 of byte 7) is set. */
unsigned short sprite_set_size(unsigned short *img)
{
    unsigned short bytes = img[0] * img[1] + 8;
    if (((unsigned char *)img)[7] & 0x80) bytes++;
    return bytes;
}
/* @fragment CODE1:m172d0:23 */

/* Grabs the w x h pixel rectangle at (x, y) of the screen (y must be a multiple of 4 and h a multiple of 8, else a
   fatal error) into a new sprite buffer and returns it. The header is size, count (always
   1), width, height / 8, key flag (bit 7 of flags); the pixels follow, preceded by the key colour byte when key !=
   0xff. */
struct sprite_header { unsigned short size, count, width; unsigned char height_div8, flags; };
extern void sys_fatal(char *), gfx_get_block(unsigned char *, int, int, int, int); extern void *mem_alloc(int);
struct sprite_header *gfx_grab_sprite(int x, int y, int w, int h, int key) { unsigned short data_size; struct sprite_header *image; if ((y & 3) || (h & 7)) sys_fatal("Invalid params passed into GrabSprite"); data_size = gfx_sprite_data_size(1, w, h / 8, 8, key); image = mem_alloc(data_size + SPRITE_SET_HEADER_SIZE); image->size = data_size; image->width = w; image->height_div8 = h / 8; image->count = 1; image->flags = (key != SPRITE_KEY_NONE) << 7; gfx_get_block((unsigned char *)(image + 1) + (key != SPRITE_KEY_NONE), x, y, w, h); if (key != SPRITE_KEY_NONE) *(unsigned char *)(image + 1) = key; return image; }
/* @fragment CODE2:m3f960:22 */

#pragma pack(1)
struct sprite_image { unsigned short size, count, width; unsigned char height_div8, flags; unsigned char data[1]; };
#pragma pack()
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
/* @fragment CODE1:m172d0:24 */

#include "records.h"
/* Like gfx_grab_sprite, but into the caller's buffer `dest` (`size` is stored as the image size; the caller has computed
   it) and with the screen rectangle given as (x, y, width, height). Returns `dest`. */
#pragma pack(1)
struct sprite_image { short size, count, width; unsigned char height_div8, flags; unsigned char data[1]; };
#pragma pack()
struct sprite_image *gfx_grab_sprite_into(struct sprite_image *dest, int size, int x, int y, int width, int height, int key) { struct sprite_image *image = dest; image->size = size; image->width = width; image->height_div8 = height / 8; image->count = 1; image->flags = (key != SPRITE_KEY_NONE) << 7; gfx_get_block(image->data + (key != SPRITE_KEY_NONE), x, y, width, height); if (key != SPRITE_KEY_NONE) image->data[0] = key; return image; }
/* @fragment CODE2:m3f960:23 */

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
