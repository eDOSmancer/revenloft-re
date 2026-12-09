/* @modular CODE1 */
#include "c1chgen.h"
#include "fixes.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1text.h"
#include "vmode.h"
#include "rescodes.h"
#define SPRITE_FILE_HEADER_SIZE 8  /* header of a sprite file (and of the trailer of a packed font) */
#include <string.h>
#pragma pack()
extern void sys_fatal(char *);
#include "records.h"
/* @fragment CODE1:m172d0:25 */

/* Resource loader for fonts: the packed resource `res` holds the glyph width table followed by an 8-byte sprite
   file header (the "trailer" at data + len - 8, whose first word is the width table size). Builds a new block: 4
   bytes for the sprite set pointer, then the width table; the glyph sprites are loaded from file handle `fd`
   through res_sprite_load, using a copy of the resource entry that points at the trailer. The quit key is disabled
   while loading when it was enabled (through the host table of include/res_host.h, step 3.13: the engine's switch).
   NOTE (original behaviour, B017): quit_was_enabled is only set when the quit key was enabled; it is read
   uninitialised otherwise. */
extern int res_host_quit_enabled(void); extern void res_host_quit_disable(void), res_host_quit_enable(void);   /* step 3.13: include/res_host.h */
void *res_font_load(struct res_header *res, int fd)
{
#if FIX_B017
    struct res_header trailer_res; char quit_was_enabled = 0; short *trailer; unsigned char *block; char *src; int i;   /* FIX_B017 (docs/fixes.md) */
#else
    struct res_header trailer_res; char quit_was_enabled; short *trailer; unsigned char *block; char *src; int i;
#endif
    if (res_host_quit_enabled()) {
        quit_was_enabled = 1;
        res_host_quit_disable();
    }
    trailer = (short *)(P32_GET(res->data) + res->len - SPRITE_FILE_HEADER_SIZE);
    block = pf_mem_alloc(*trailer + FONT_WIDTHS_OFFSET);
    for (i = 0, src = P32_GET(res->data); i < *trailer; i++, src++) block[i + FONT_WIDTHS_OFFSET] = *src;
    trailer_res = *res;
    trailer_res.len = SPRITE_FILE_HEADER_SIZE;
    P32_SET(trailer_res.data, (char *)trailer);
    FONT_SET_SPRITE_SET(block, res_sprite_load(&trailer_res, fd));
    if (quit_was_enabled) res_host_quit_enable();
    return block;
}
/* @modular CODE2 */
#include "c2eng.h"
#include "fixes.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2text.h"
#include "rescodes.h"
#include <string.h>

#pragma pack()
#include "records.h"
#pragma pack(1)
struct sprite_image { unsigned short size, count, width; unsigned char height_div8, flags; unsigned char data[1]; };
#pragma pack()

/* @fragment CODE2:m3f960:24 */

extern int res_host_quit_enabled(void); extern void res_host_quit_disable(void), res_host_quit_enable(void);   /* step 3.13: include/res_host.h */
/* Resource loader for fonts (resource type 2).  The packed resource res holds the glyph width table followed by an 8-byte
   sprite file header (the "trailer" at data + len - 8, whose first word is the width table size).  Builds a new block:
   4 bytes for the sprite set pointer, then the width table; the glyph sprites are loaded from file handle fd through
   res_sprite_load, using a copy of res that points at the trailer.  The quit key is disabled while loading when it was enabled.
   NOTE (original behaviour, B097): quit_was_enabled is only set when the quit key was enabled; it is read
   uninitialised otherwise. */
void *res_font_load(struct res_header *res, int fd)
{
#if FIX_B097
    char *block; char *src; char quit_was_enabled = 0; int i; short *trailer; struct res_header trailer_res;   /* FIX_B097 (docs/fixes.md) */
#else
    char *block; char *src; char quit_was_enabled; int i; short *trailer; struct res_header trailer_res;
#endif
    if (res_host_quit_enabled()) {
        res_host_quit_disable();
        quit_was_enabled = 1;
    }
    trailer = (short *)(res->len + P32_GET(res->data) - 8);
    block = pf_mem_alloc(*trailer + 4);
    src = P32_GET(res->data); for (i = 0; i < *trailer; i++, src++) block[i + 4] = *src;
    trailer_res = *res;
    trailer_res.len = 8;
    P32_SET(trailer_res.data, (char *)trailer);
    FONT_SET_SPRITE_SET(block, res_sprite_load(&trailer_res, fd));
    if (quit_was_enabled) res_host_quit_enable();
    return block;
}
/* @fragment CODE1:m172d0:26 */

/* Frees a font block: the glyph sprite set it points to, then the block itself. */
void res_font_free(void **font) { res_sprite_free(FONT_SPRITE_SET(font)); pf_mem_free(font); }
/* @fragment CODE2:m3f960:25 */

#pragma pack()

/* Frees a font block: the glyph sprite set it points to, then the block itself. */
void res_font_free(void **font) { void *sprite_set = FONT_SPRITE_SET(font); pf_mem_free(sprite_set); pf_mem_free(font); }
