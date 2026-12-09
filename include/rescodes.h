/* Resource files (RESn, m184d0 / m3e340) and the sprite / font blocks they hold, both programs.  Values only. */
#ifndef _RESCODES_H
#define _RESCODES_H

/* resource groups and entries */
#define RES_GROUP_SIZE           16     /* bytes of a group record: fh, loaded count, count, entries */
#define RES_ENTRY_SIZE           9      /* bytes of an entry: type:4 locked:1, state, length (+3), data (+5) */
#define RES_ENTRY_DATA_OFFSET    5
#define RES_LOCK_BIT             0x10   /* entry byte 0: locked in memory */
#define RES_MAGIC                0x4845 /* "EH", first word of a resource file */

/* resource types (entry type nibble) */
#define RES_TYPE_SPRITE_SET      1      /* resource types, as read by res_load */
#define RES_TYPE_FONT            2
#define RES_TYPE_MUSIC           3
#define RES_TYPE_SFX             4
#define RES_TYPE_SOUND           5
#define RES_TYPE_BLOB6           6      /* packed blob */
#define RES_TYPE_BLOB7           7      /* packed blob */

/* sprite sets and fonts */
#define SPRITE_SET_HEADER_SIZE   8      /* size, count, width, height / 8, flags; data follows */
#define SPRITE_FLAG_KEY          0x80   /* header byte 7: a key colour byte follows the header */
#define FONT_WIDTHS_OFFSET       4      /* glyph width table of a font block starts after the sprite set pointer */
/* the font block's sprite set pointer, its first 4 bytes: a stored pointer (include/p32.h - the plain
   *(struct sprite_set **)block for the original compilers and the 32-bit builds, a 4-byte slot in the 64-bit build,
   where a native pointer there overwrote the first widths; lane 5.X); p32.h is included by the user */
#define FONT_SPRITE_SET(block)          P32_GET(*(P32S(sprite_set) *)(block))
#define FONT_SET_SPRITE_SET(block, set) P32_SET(*(P32S(sprite_set) *)(block), set)
#define STREAM_BUFFER_SIZE       0x400  /* the byte stream reads its file in 1 KB blocks */

/* resource numbers relative to g_res_base_hud */
#define RES_CURSOR_SHAPES        0x2f   /* the cursor shape table */

#endif
