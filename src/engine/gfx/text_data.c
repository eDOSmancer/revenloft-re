/* @modular CODE1 CODE2 */
#include "p32.h"   /* lane 5.U: the slot declarations below (P32) */
/* @fragment CODE1:m172d0:1 */
/* Uninitialised data of this module. */
volatile unsigned char g_lzss_sprite_mode;
short g_pad_000389cc;   /* nothing refers to it: it keeps this file's uninitialised data a multiple of four bytes long, so that g_lzss_sprite_mode, the last byte, lies directly ahead of g_kbd_held_keys of the next object - defect B098 (pf_key_held_remove reads the byte ahead of the list; link/modular/adjacent.txt, gate b checks the distance) */
/* @fragment CODE2:m3f960:1 */
/* Uninitialised data of this module. */
unsigned char g_lzss_sprite_mode;
short g_unused_b6c0;   /* nothing refers to it: it keeps this file's uninitialised data a multiple of four bytes long, so that g_lzss_sprite_mode, the last byte, lies directly ahead of g_kbd_held_keys of the next object - defect B098 (pf_key_held_remove reads the byte ahead of the list; link/modular/adjacent.txt, gate b checks the distance) */
/* @fragment CODE1:m172d0:2 CODE2:m3f960:2 */
unsigned char g_lzss_done;
/* @fragment CODE1:m172d0:3 */
P32T(char) g_lzss_row_buf;
/* @fragment CODE2:m3f960:3 */
int g_lzss_sprite_set;
int g_lzss_row_len;
P32T(uchar) g_lzss_sprite_hdr;
/* @fragment CODE1:m172d0:4 */
P32T(char) g_lzss_dst;
/* @fragment CODE2:m3f960:4 */
P32T(uchar) g_lzss_dst;
/* @fragment CODE1:m172d0:5 */
/* @fragment CODE2:m3f960:5 */
P32T(uchar) g_lzss_row_buf;
/* @fragment CODE1:m172d0:6 CODE2:m3f960:6 */
int g_lzss_row_fill;
int g_lzss_sprite_index;
/* @fragment CODE1:m172d0:7 */
int g_lzss_row_len;
int g_lzss_sprite_set;
P32T(uchar) g_lzss_sprite_hdr;
/* @fragment CODE1:m172d0:8 CODE2:m3f960:7 */
int g_text_row;
int g_text_col;
P32T(uchar) g_text_font;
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
extern int g_stream_fd, g_stream_left; extern P32T(uchar) g_stream_ptr;
extern void sys_poll_quit(void); extern unsigned char g_lzss_done; extern P32T(char) g_lzss_row_buf; extern P32T(char) g_lzss_dst; extern int g_lzss_row_fill, g_lzss_row_len, g_lzss_sprite_index, g_lzss_sprite_set; extern P32T(uchar) g_lzss_sprite_hdr;
extern unsigned char g_rle_left; extern P32T(uchar) g_rle_ptr;
#include "records.h"
extern P32T(uchar) g_text_font;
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
extern int g_stream_left, g_stream_fd; extern P32T(uchar) g_stream_ptr;
extern unsigned char g_lzss_done; extern P32T(uchar) g_lzss_row_buf; extern P32T(uchar) g_lzss_dst; extern P32T(uchar) g_lzss_sprite_hdr; extern int g_lzss_row_fill, g_lzss_row_len, g_lzss_sprite_index, g_lzss_sprite_set;

#pragma pack(1)
struct sprite_image { unsigned short size, count, width; unsigned char height_div8, flags; unsigned char data[1]; };
#pragma pack()

extern P32T(uchar) g_text_font; extern P32T(uchar) g_text_colour; extern int g_text_col, g_text_row;
/* @fragment CODE2:m3f960:44 */

unsigned char g_stream_buf[1024] = { 0 };
/* @fragment CODE1:m172d0:44 CODE2:m3f960:45 */
P32T(uchar) g_stream_ptr = P32_INIT(0);
int g_stream_left = 0;
unsigned char g_rle_left = 0;
/* @fragment CODE1:m172d0:45 */
/* @fragment CODE2:m3f960:46 */
/* @fragment CODE1:m172d0:46 CODE2:m3f960:47 */
P32T(uchar) g_rle_ptr = P32_INIT(0);
/* @fragment CODE1:m172d0:47 */
/* @fragment CODE2:m3f960:48 */
unsigned char g_rle_run[132] = { 0 };
/* @fragment CODE1:m172d0:48 */
/* @fragment CODE1:m172d0:49 CODE2:m3f960:49 */
int g_stream_fd = 0;
P32T(uchar) g_text_colour = P32_INIT(0);
/* @fragment CODE1:m172d0:50 */
