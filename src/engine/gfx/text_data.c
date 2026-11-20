/* @fragment CODE1:m172d0:1 */
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
volatile unsigned char g_lzss_sprite_mode;
/* @fragment CODE2:m3f960:1 */
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char g_lzss_sprite_mode;
/* @fragment CODE1:m172d0:2 CODE2:m3f960:2 */
unsigned char g_lzss_done;
/* @fragment CODE1:m172d0:3 */
short g_pad_000389cc;   /* no code references it */
char *g_lzss_row_buf;
/* @fragment CODE2:m3f960:3 */
short g_unused_b6c0;   /* no code references it */
int g_lzss_sprite_set;
int g_unused_b6b8;   /* no code references it */
int g_lzss_row_len;
int g_unused_b6a8[3];   /* no code references it */
unsigned char *g_lzss_sprite_hdr;
int g_unused_b6a0;   /* no code references it */
int g_unused_b69c;   /* no code references it */
/* @fragment CODE1:m172d0:4 */
char *g_lzss_dst;
/* @fragment CODE2:m3f960:4 */
unsigned char *g_lzss_dst;
/* @fragment CODE1:m172d0:5 */
int g_pad_000389c0;   /* no code references it */
int g_pad_000389bc;   /* no code references it */
/* @fragment CODE2:m3f960:5 */
unsigned char *g_lzss_row_buf;
int g_unused_b690;   /* no code references it */
/* @fragment CODE1:m172d0:6 CODE2:m3f960:6 */
int g_lzss_row_fill;
int g_lzss_sprite_index;
/* @fragment CODE1:m172d0:7 */
int g_pad_000389a8[3];   /* no code references it */
int g_lzss_row_len;
int g_pad_000389a0;   /* no code references it */
int g_lzss_sprite_set;
int g_pad_00038998;   /* no code references it */
unsigned char *g_lzss_sprite_hdr;
/* @fragment CODE1:m172d0:8 CODE2:m3f960:7 */
int g_text_row;
int g_text_col;
unsigned char *g_text_font;
/* BSS end */
/* @modular CODE1 */
#include "c1chgen.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1text.h"
#include "vmode.h"
#include "rescodes.h"
extern int pf_file_seek(int, int, int), pf_file_read(void *, int, int); extern int g_stream_fd, g_stream_left; extern unsigned char g_stream_buf[], *g_stream_ptr;
extern void sys_poll_quit(void), gfx_sprite_store_chunky(int, int, unsigned char *, void *, int); extern volatile unsigned char g_lzss_sprite_mode; extern unsigned char g_lzss_done; extern char *g_lzss_row_buf, *g_lzss_dst; extern int g_lzss_row_fill, g_lzss_row_len, g_lzss_sprite_index, g_lzss_sprite_set; extern unsigned char *g_lzss_sprite_hdr;
void *memset(void *, int, unsigned); extern unsigned char g_rle_left, g_rle_run[], g_rle_run_tail[], *g_rle_ptr;
#pragma pack(1)
#pragma pack()
#pragma pack()
#include "records.h"
#include <i86.h>
extern unsigned char *res_get(int, int); extern unsigned char *g_text_font;
/* @fragment CODE1:m172d0:43 */

/* Module data: the stream buffer and its state, the run-length run buffer, the stream file handle and the text colour. */
unsigned char g_stream_buf[1024] = { 0 };
/* @modular CODE2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2text.h"
#include "rescodes.h"
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];
extern unsigned char g_lzss_sprite_mode, g_lzss_done, *g_lzss_row_buf, *g_lzss_dst, *g_lzss_sprite_hdr; extern int g_lzss_row_fill, g_lzss_row_len, g_lzss_sprite_index, g_lzss_sprite_set;
extern unsigned char g_lzss_sprite_mode, g_lzss_done, *g_lzss_row_buf, *g_lzss_dst, *g_lzss_sprite_hdr; extern int g_lzss_row_fill, g_lzss_row_len, g_lzss_sprite_index, g_lzss_sprite_set;
#include <string.h>
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr, g_stream_buf[];
extern unsigned char g_rle_run[];
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];
extern int g_stream_left, g_stream_fd; extern unsigned char *g_stream_ptr; extern unsigned char g_stream_buf[];
extern void sys_fatal(const char *);
extern int gfx_sprite_data_size(int, int, int, int, int); extern void *mem_alloc(int); 
#pragma pack(1)
#pragma pack()
#pragma pack()
#pragma pack(1)
struct sprite_image { unsigned short size, count, width; unsigned char height_div8, flags; unsigned char data[1]; };
#pragma pack()
extern void gfx_get_block(void *, int, int, int, int); extern int gfx_sprite_data_size(int, int, int, int, int); extern struct sprite_image *mem_alloc(int);
#define gfx_get_block ((void (*)(unsigned char *, int, int, int, int))gfx_get_block)
#undef gfx_get_block
#include <string.h>
#define sys_fatal ((void (*)(char *))sys_fatal)
#define mem_alloc ((char *(*)(int))mem_alloc)
#pragma pack(1)
#pragma pack()
#undef mem_alloc
#pragma pack()
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern unsigned char *g_text_font; extern int g_text_col, g_text_row, g_text_colour;
extern int g_text_row, g_text_col, g_text_colour; extern unsigned char *g_text_font;
/* @fragment CODE2:m3f960:44 */

#undef sys_fatal
#undef gfx_get_block
#undef mem_alloc
#pragma pack()

unsigned char g_stream_buf[1024] = { 0 };
/* @fragment CODE1:m172d0:44 CODE2:m3f960:45 */
unsigned char *g_stream_ptr = 0;
int g_stream_left = 0;
unsigned char g_rle_left = 0;
/* @fragment CODE1:m172d0:45 */
unsigned char g_pad_00032879[3] = { 0x6f, 0x75, 0x72 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
/* @fragment CODE2:m3f960:46 */
unsigned char g_rle_pad[3] = { 0x69, 0x7a, 0x65 };   /* bytes before the next name STANDIN: filler bytes that exist only to reproduce the data image */
/* @fragment CODE1:m172d0:46 CODE2:m3f960:47 */
unsigned char *g_rle_ptr = 0;
/* @fragment CODE1:m172d0:47 */
unsigned char g_rle_run[1] = { 0 };
/* @fragment CODE2:m3f960:48 */
unsigned char g_rle_run[132] = { 0 };
/* @fragment CODE1:m172d0:48 */
unsigned char g_rle_run_tail[131] = { 0 };
/* @fragment CODE1:m172d0:49 CODE2:m3f960:49 */
int g_stream_fd = 0;
int g_text_colour = 0;
/* @fragment CODE1:m172d0:50 */
unsigned char g_pad_0003290c[12] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
