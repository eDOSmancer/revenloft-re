/* @modular CODE1 CODE2 */
/* Screen grabbers (engine/gfx): a block of the video page (gfx_get_block) into a new sprite image or into the caller's
   buffer.  Moved here from src/res/sprite.c by lane 4.M1 (engine code in a resource file, docs/refactor/reclass.csv;
   no resource or file access); compiled with that file's options (link/modular/CODE<n>/order.txt). */
#include "rescodes.h"
/* @modular CODE1 */
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#define SPRITE_KEY_NONE 0xff       /* key colour value: the sprite has no transparent colour */
/* Grabs the w x h pixel rectangle at (x, y) of the screen (y must be a multiple of 4 and h a multiple of 8, else a
   fatal error) into a new sprite buffer and returns it. The header is size, count (always
   1), width, height / 8, key flag (bit 7 of flags); the pixels follow, preceded by the key colour byte when key !=
   0xff. */
struct sprite_header { unsigned short size, count, width; unsigned char height_div8, flags; };
extern void sys_fatal(char *);
/* void *: the declaration of c1gfx.h (as in CODE.2); it returned struct sprite_header * before (the same code) */
void *gfx_grab_sprite(int x, int y, int w, int h, int key) { unsigned short data_size; struct sprite_header *image; if ((y & 3) || (h & 7)) sys_fatal("Invalid params passed into GrabSprite"); data_size = pf_video_sprite_data_size(1, w, h / 8, 8, key); image = pf_mem_alloc(data_size + SPRITE_SET_HEADER_SIZE); image->size = data_size; image->width = w; image->height_div8 = h / 8; image->count = 1; image->flags = (key != SPRITE_KEY_NONE) << 7; gfx_get_block((unsigned char *)(image + 1) + (key != SPRITE_KEY_NONE), x, y, w, h); if (key != SPRITE_KEY_NONE) *(unsigned char *)(image + 1) = key; return image; }
#include "records.h"
/* Like gfx_grab_sprite, but into the caller's buffer `dest` (`size` is stored as the image size; the caller has computed
   it) and with the screen rectangle given as (x, y, width, height). Returns `dest`. */
#pragma pack(1)
struct sprite_image { short size, count, width; unsigned char height_div8, flags; unsigned char data[1]; };
#pragma pack()
struct sprite_image *gfx_grab_sprite_into(struct sprite_image *dest, int size, int x, int y, int width, int height, int key) { struct sprite_image *image = dest; image->size = size; image->width = width; image->height_div8 = height / 8; image->count = 1; image->flags = (key != SPRITE_KEY_NONE) << 7; gfx_get_block(image->data + (key != SPRITE_KEY_NONE), x, y, width, height); if (key != SPRITE_KEY_NONE) image->data[0] = key; return image; }
#undef SPRITE_KEY_NONE
/* @modular CODE2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2pf.h"
#pragma pack(1)
struct sprite_image { unsigned short size, count, width; unsigned char height_div8, flags; unsigned char data[1]; };
#pragma pack()

/* Grabs the w x h pixel rectangle at (x, y) of the screen into a new sprite buffer and returns it.  The header is
   size, count (always 1), width, height / 8, key flag (bit 7 of flags); the pixels follow, preceded by the key
   colour byte when key != 0xff.  y must be a multiple of 4 and h a multiple of 8, else a fatal error. */
void *gfx_grab_sprite(int x, int y, int w, int h, int key)
{
    int height_div8, data_size;
    struct sprite_image *image, *image_alias;
    if ((y & 3) || (h & 7)) sys_fatal("Invalid params passed into GrabSprite");
    height_div8 = h / 8;
    data_size = pf_video_sprite_data_size(1, w, height_div8, 8, key);
    image = pf_mem_alloc((unsigned short)data_size + 8);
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
