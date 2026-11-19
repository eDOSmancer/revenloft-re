/* @modular CODE2 */
/* SAVE.DAT (include/save_fmt.h; docs/REFACTOR.md appendix A.1, phase 3 step 3.5): the blocks of the file, field by
   field, between struct save_image and the file.  One file call per block, in the original's order and with its
   lengths (save_write wrote each block with its own write call and stopped at the first short one; save_read read
   each block with its own read call and kept going after a short one).  Made in phase 3: no original, no row in the
   symbol database. */
#include "save_fmt.h"

struct save_image save_fmt_image;       /* the game's image (save_write, save_read); here, behind the game's objects, so
                                           that it does not move their data in a test program */

extern int pf_file_read(void *, unsigned, int);
extern int pf_file_write(void *, unsigned, int);
extern long pf_file_seek(long, int, int);

/* a block as bytes: encode (writing, and before reading: the present value) or decode (after reading) */
static unsigned block_code(struct save_image *img, int block, int k, unsigned char *p, int decode)
{
    int i, n;
    switch (block) {
    case SAVE_QUEST_FLAGS:
        for (i = 0; i < SAVE_QUEST_BYTES; i++) if (decode) img->quest_flags[i] = p[i]; else p[i] = img->quest_flags[i];
        return SAVE_QUEST_BYTES;
#define LONG(f) if (decode) f = (long)fmt_get32(p); else fmt_put32(p, (unsigned long)f); return 4
#define SHORT(f) if (decode) f = (short)fmt_get16(p); else fmt_put16(p, (unsigned short)f); return 2
    case SAVE_LEVEL: LONG(img->level);
    case SAVE_PARTY_X: LONG(img->party_x);
    case SAVE_PARTY_Y: LONG(img->party_y);
    case SAVE_FACING: LONG(img->facing);
    case SAVE_DETECT_UNDEAD: SHORT(img->detect_undead);
    case SAVE_DETECT_ENEMIES: SHORT(img->detect_enemies);
    case SAVE_SEE_ILLUSIONS: LONG(img->see_illusions);
    case SAVE_DETECT_MAGIC: SHORT(img->detect_magic);
    case SAVE_TICKS: LONG(img->ticks);
    case SAVE_TIME_OF_DAY: LONG(img->time_of_day);
    case SAVE_HELD_ITEM: SHORT(img->held_item);
    case SAVE_HELD_FLAG: if (decode) img->held_flag = p[0]; else p[0] = img->held_flag; return 1;
    case SAVE_PARTY:
        for (i = 0; i < 4; i++) if (decode) fmt_member_decode(p + i * FMT_MEMBER_SIZE, &img->party[i]); else fmt_member_encode(&img->party[i], p + i * FMT_MEMBER_SIZE);
        return FMT_PARTY_SIZE;
    case SAVE_MISSILE_COUNT: LONG(img->missile_count);
    case SAVE_MISSILES:     /* NOTE: a count outside 0 .. SAVE_MISSILES_MAX (the original read past the table) is clipped */
        n = img->missile_count < 0 ? 0 : img->missile_count > SAVE_MISSILES_MAX ? SAVE_MISSILES_MAX : (int)img->missile_count;
        for (i = 0; i < n; i++) if (decode) fmt_object_decode(p + i * FMT_OBJECT_SIZE, &img->missiles[i]); else fmt_object_encode(&img->missiles[i], p + i * FMT_OBJECT_SIZE);
        return n * FMT_OBJECT_SIZE;
    case SAVE_SPELLPANEL:
        for (i = 0; i < 2; i++) if (decode) img->spellpanel_member[i] = (long)fmt_get32(p + i * 4); else fmt_put32(p + i * 4, (unsigned long)img->spellpanel_member[i]);
        return 8;
    case SAVE_CLOCK: LONG(img->game_clock);
    case SAVE_CONTAINERS:   /* k = 2 * type: its slot list; 2 * type + 1: its mask byte */
        if (k & 1) { if (decode) img->container_mask[k >> 1] = p[0]; else p[0] = img->container_mask[k >> 1]; return 1; }
        for (i = n = 0; i < k >> 1; i++) n += img->container_capacity[i];
        for (i = 0; i < img->container_capacity[k >> 1]; i++) if (decode) img->container_slots[n + i] = (short)fmt_get16(p + i * 2); else fmt_put16(p + i * 2, (unsigned short)img->container_slots[n + i]);
        return img->container_capacity[k >> 1] * 2;
    case SAVE_AMBIENT: LONG(img->ambient_level);
    case SAVE_LIGHT_BOOST: LONG(img->light_boost);
#undef LONG
#undef SHORT
    case SAVE_CHARGES:
        for (i = 0; i < SAVE_CHARGES_BYTES; i++) if (decode) img->item_charges[i] = p[i]; else p[i] = img->item_charges[i];
        return SAVE_CHARGES_BYTES;
    case SAVE_TEMPLATES:    /* k = the template */
        if (decode) fmt_member_decode(p, &img->npc_templates[k]); else fmt_member_encode(&img->npc_templates[k], p);
        return FMT_MEMBER_SIZE;
    case SAVE_OPEN_CONTAINER:
        for (i = 0; i < 4; i++) {
            if (decode) { img->open_container[i].kind = p[i * 4]; img->open_container[i].type = p[i * 4 + 1]; img->open_container[i].state = p[i * 4 + 2]; img->open_container[i].item = p[i * 4 + 3]; }
            else { p[i * 4] = img->open_container[i].kind; p[i * 4 + 1] = img->open_container[i].type; p[i * 4 + 2] = img->open_container[i].state; p[i * 4 + 3] = img->open_container[i].item; }
        }
        return SAVE_OPEN_BYTES;
    }
    return 0;
}

/* the file calls of a block: the containers make two per type; the templates are written as one block and read one
   record at a time */
static int block_calls(int block, int reading)
{
    return block == SAVE_CONTAINERS ? 2 * SAVE_CONTAINER_TYPES : block == SAVE_TEMPLATES && reading ? SAVE_TEMPLATE_COUNT : 1;
}

/* a container type without a slot list: its file call gets the null pointer, as in the original */
static int unlisted(const struct save_image *img, int block, int k) { return block == SAVE_CONTAINERS && !(k & 1) && !img->container_listed[k >> 1]; }

int save_fmt_write(int fd, const struct save_image *img, int first, int end)
{
    int block, k; unsigned n;
    for (block = first; block < end; block++) {
        for (k = 0; k < block_calls(block, 0); k++) {
            if (block == SAVE_TEMPLATES) {
                int t;
                for (t = n = 0; t < SAVE_TEMPLATE_COUNT; t++) n += block_code((struct save_image *)img, block, t, fmt_scratch + n, 0);
            } else if (block == SAVE_NAME) {
                for (n = 0; n < SAVE_NAME_BYTES; n++) fmt_scratch[n] = img->name[n];
            } else n = block_code((struct save_image *)img, block, k, fmt_scratch, 0);
            if (pf_file_write(unlisted(img, block, k) ? 0 : fmt_scratch, n, fd) != (int)n) return 1;
        }
    }
    return 0;
}

void save_fmt_read(int fd, struct save_image *img, int first, int end)
{
    int block, k, got; unsigned n; unsigned char *p;
    for (block = first; block < end; block++) {
        if (block == SAVE_NAME) { pf_file_seek(SAVE_NAME_BYTES, 0, fd); continue; }
        for (k = 0; k < block_calls(block, 1); k++) {
            p = fmt_scratch;
            if (block == SAVE_CHARGES && img->charges_buffer) p = img->charges_buffer;
            if ((block == SAVE_TEMPLATES || block == SAVE_OPEN_CONTAINER) && img->template_buffer) p = img->template_buffer;
            n = block_code(img, block, k, fmt_scratch, 0);      /* the length; in the scratch buffer the present value */
            if (unlisted(img, block, k)) { pf_file_read(0, n, fd); continue; }
            got = pf_file_read(p, n, fd);                       /* a buffer of the caller is read over as it is */
            if (block == SAVE_CHARGES) img->got_charges = got;
            if (block == SAVE_TEMPLATES) img->got_template[k] = got;
            if (block == SAVE_OPEN_CONTAINER) img->got_open = got;
            if ((block == SAVE_TEMPLATES || block == SAVE_OPEN_CONTAINER) && got != (int)n) continue;    /* incomplete: kept */
            block_code(img, block, k, p, 1);
        }
    }
}
