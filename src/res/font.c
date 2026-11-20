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
#define SPRITE_FILE_HEADER_SIZE 8  /* header of a sprite file (and of the trailer of a packed font) */
#define RES_ENTRY_LEN_OFFSET 3     /* resource entry: +3 data length (16 bit), +5 data pointer; 9 bytes */
void *memcpy(void *, const void *, unsigned);
#pragma pack(1)
struct sprite_set { short size, count, width; unsigned char height_div8, flags; };
#pragma pack()
extern void mem_free(void *), res_sprite_merge_strips(struct sprite_set *);
extern int gfx_sprite_data_size(int, int, int, int, int); extern void *mem_alloc(int);
struct sprite_set *res_sprite_load(char *res, int fd);
#pragma pack()
void res_sprite_free(int set);
extern void sys_fatal(char *), gfx_get_block(unsigned char *, int, int, int, int); extern void *mem_alloc(int);
#include "records.h"
/* @fragment CODE1:m172d0:25 */

/* Resource loader for fonts: the packed resource `hdr` holds the glyph width table followed by an 8-byte sprite
   file header (the "trailer" at data + len - 8, whose first word is the width table size). Builds a new block: 4
   bytes for the sprite set pointer, then the width table; the glyph sprites are loaded from file handle `fd`
   through res_sprite_load, using a copy of the resource entry that points at the trailer. The quit key is disabled
   while loading when it was enabled (through the host table of include/res_host.h, step 3.13: the engine's switch).
   NOTE (original behaviour): quit_was_enabled is only set when the quit key was enabled; it is read uninitialised
   otherwise.
   STANDIN: the resource entry copy is a raw 12 byte buffer written through casts, and quit_was_enabled is volatile,
   only to reproduce the original code generation. */
extern int res_host_quit_enabled(void); extern void res_host_quit_disable(void), res_host_quit_enable(void);   /* step 3.13: include/res_host.h */
unsigned char *res_font_load(char *hdr, int fd)
{
    char trailer_res[12]; volatile char quit_was_enabled; short *trailer; unsigned char *block; char *src; int i;
    if (res_host_quit_enabled()) {
        quit_was_enabled = 1;
        res_host_quit_disable();
    }
    trailer = (short *)(*(char **)(hdr + RES_ENTRY_DATA_OFFSET) + *(short *)(hdr + RES_ENTRY_LEN_OFFSET) - SPRITE_FILE_HEADER_SIZE);
    block = mem_alloc(*trailer + FONT_WIDTHS_OFFSET);
    for (i = 0, src = *(char **)(hdr + RES_ENTRY_DATA_OFFSET); i < *trailer; i++, src++) block[i + FONT_WIDTHS_OFFSET] = *src;
    memcpy(trailer_res, hdr, RES_ENTRY_SIZE);
    *(short *)(trailer_res + RES_ENTRY_LEN_OFFSET) = SPRITE_FILE_HEADER_SIZE;
    *(short **)(trailer_res + RES_ENTRY_DATA_OFFSET) = trailer;
    *(int *)block = res_sprite_load(trailer_res, fd);
    if (quit_was_enabled) res_host_quit_enable();
    return block;
}
/* @modular CODE2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2text.h"
#include "rescodes.h"
#include <string.h>
extern void sys_fatal(const char *);
extern int gfx_sprite_data_size(int, int, int, int, int); extern void *mem_alloc(int); 
#pragma pack(1)
struct sprite_set { short size, count, width; unsigned char height_div8, flags; };
#pragma pack()
struct sprite_set *res_sprite_load(char *res, int fd);
#pragma pack()
extern struct sprite_set *res_sprite_load(char *res, int fd);
#pragma pack(1)
struct sprite_image { unsigned short size, count, width; unsigned char height_div8, flags; unsigned char data[1]; };
#pragma pack()
extern void gfx_get_block(void *, int, int, int, int); extern int gfx_sprite_data_size(int, int, int, int, int); extern struct sprite_image *mem_alloc(int);
#define gfx_get_block ((void (*)(unsigned char *, int, int, int, int))gfx_get_block)
/* @fragment CODE2:m3f960:24 */

#undef gfx_get_block
#include <string.h>
#define sys_fatal ((void (*)(char *))sys_fatal)
#define mem_alloc ((char *(*)(int))mem_alloc)
#pragma pack(1)
struct res_entry { unsigned char unk_00[3]; short len; char *data; };
#pragma pack()
extern int res_host_quit_enabled(void); extern void res_host_quit_disable(void), res_host_quit_enable(void);   /* step 3.13: include/res_host.h */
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
    if (res_host_quit_enabled()) {
        res_host_quit_disable();
        quit_was_enabled = 1;
    }
    trailer = (short *)(res->len + res->data - 8);
    block = mem_alloc(*trailer + 4);
    src = res->data; for (i = 0; i < *trailer; i++, src++) block[i + 4] = *src;
    memcpy(&trailer_res, res, sizeof(trailer_res));
    trailer_res.len = 8;
    trailer_res.data = (char *)trailer;
    *(int *)block = res_sprite_load(&trailer_res, fd);
    if (quit_was_enabled) res_host_quit_enable();
    return (int *)block;
}
/* @fragment CODE1:m172d0:26 */

/* Frees a font block: the glyph sprite set it points to, then the block itself.
   STANDIN: the block pointer is copied to a second local before it is read, to reproduce the original code generation. */
void res_font_free(int *font) { int *copy = font; res_sprite_free(*copy); mem_free(font); }
/* @fragment CODE2:m3f960:25 */

#undef mem_alloc
#pragma pack()

/* Frees a font block: the glyph sprite set it points to, then the block itself. */
void res_font_free(void **font) { void *sprite_set = *font; mem_free(sprite_set); mem_free(font); }
