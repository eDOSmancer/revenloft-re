/* save_fmt.h - the file SAVE.DAT (docs/REFACTOR.md appendix A.1, 3.6; phase 3 step 3.5), CODE.2.
   struct save_image is the file's contents as typed data; save_fmt_write / save_fmt_read convert between it and the
   file field by field (res_fmt.h).  The game copies between the image and its state (save_write, save_read).
   The blocks are numbered in file order; a call writes or reads the blocks first .. end - 1, with the same file
   calls as the original (one call per block, the container types two each, the NPC templates one per record when
   reading), so the game can do between two ranges what it did between those blocks (sample the tick count, set the
   facing, the held item, the tick counter and the clock).  Made in phase 3: no original, no row in the symbol database. */
#ifndef SAVE_FMT_H
#define SAVE_FMT_H
#include "res_fmt.h"

#define SAVE_NAME_BYTES        0x32     /* the slot name, the first bytes of the file */
#define SAVE_QUEST_BYTES       0x20     /* 256 quest flags */
#define SAVE_MISSILES_MAX      150      /* the records of the missile table (g_missiles) */
#define SAVE_CONTAINER_TYPES   0x3e     /* container types whose contents are saved */
#define SAVE_CONTAINER_SLOTS   (SAVE_CONTAINER_TYPES * 255)     /* their slots: at most 255 each */
#define SAVE_CHARGES_BYTES     0xf      /* item charges (NOTE: one byte more than the charge table has) */
#define SAVE_TEMPLATE_COUNT    10       /* NPC member templates */
#define SAVE_OPEN_BYTES        0x10     /* the four open container records */

/* the blocks of the file, in file order (the last three may be missing: save_read keeps the game's values) */
enum save_block {
    SAVE_NAME, SAVE_QUEST_FLAGS, SAVE_LEVEL, SAVE_PARTY_X, SAVE_PARTY_Y, SAVE_FACING, SAVE_DETECT_UNDEAD,
    SAVE_DETECT_ENEMIES, SAVE_SEE_ILLUSIONS, SAVE_DETECT_MAGIC, SAVE_TICKS, SAVE_TIME_OF_DAY, SAVE_HELD_ITEM,
    SAVE_HELD_FLAG, SAVE_PARTY, SAVE_MISSILE_COUNT, SAVE_MISSILES, SAVE_SPELLPANEL, SAVE_CLOCK, SAVE_CONTAINERS,
    SAVE_AMBIENT, SAVE_LIGHT_BOOST, SAVE_CHARGES, SAVE_TEMPLATES, SAVE_OPEN_CONTAINER, SAVE_END
};

#pragma pack(1)        /* byte packing, as -zp1 (lane 4.T0) */
struct save_image {
    unsigned char name[SAVE_NAME_BYTES];        /* written; skipped on reading */
    unsigned char quest_flags[SAVE_QUEST_BYTES];
    long level, party_x, party_y, facing;       /* position 16.16, facing in degrees */
    short detect_undead, detect_enemies;        /* spell effect counters */
    long see_illusions;
    short detect_magic;
    unsigned long ticks;                        /* the raw timer tick count */
    long time_of_day;                           /* 16.16 hours */
    short held_item;                            /* the item held by the cursor and its identified flag */
    unsigned char held_flag;
    struct party_member party[4];
    long missile_count;                         /* 0 .. SAVE_MISSILES_MAX records follow */
    struct placed_object missiles[SAVE_MISSILES_MAX];
    long spellpanel_member[2];                  /* the member shown in each spell panel */
    long game_clock;
    unsigned char container_capacity[SAVE_CONTAINER_TYPES];    /* not in the file: the capacity of each container type
                                                   (the game's table), which gives the length of its slot list */
    short container_slots[SAVE_CONTAINER_SLOTS];   /* the slot lists, type 0 first, capacity entries each */
    unsigned char container_listed[SAVE_CONTAINER_TYPES];  /* not in the file: 0 = the type has no slot list (a null
                                                   pointer, which the original handed to the file call as it was) */
    unsigned char container_mask[SAVE_CONTAINER_TYPES];    /* the identified mask byte of each type */
    long ambient_level, light_boost;
    unsigned char item_charges[SAVE_CHARGES_BYTES];
    struct party_member npc_templates[SAVE_TEMPLATE_COUNT];
    struct open_container open_container[4];
    /* reading: the bytes each optional block gave (the block counts only when it is complete) and the buffers the
       game reads them through (0: the scratch buffer); the original read the charges through a path buffer and the
       templates through an allocated block, whose contents stay as they were */
    int got_charges, got_template[SAVE_TEMPLATE_COUNT], got_open;
    unsigned char *charges_buffer, *template_buffer;
};
#pragma pack()

extern struct save_image save_fmt_image;    /* the one image the game uses */

/* blocks first .. end - 1: 0 = written, 1 = a write came up short (nothing after it is written) */
extern int save_fmt_write(int fd, const struct save_image *img, int first, int end);
/* blocks first .. end - 1 over the image's present values (SAVE_NAME: skipped with a seek) */
extern void save_fmt_read(int fd, struct save_image *img, int first, int end);
/* the file (lane 4.V1): replaced for writing / opened for reading (the handle, or -1), closed; the slot name of a
   save file (0, or -1 when the file does not exist) */
extern int save_fmt_create(const char *path);
extern int save_fmt_open(const char *path);
extern void save_fmt_close(int fd);
extern int save_fmt_read_name(const char *path, unsigned char *name);

#endif
