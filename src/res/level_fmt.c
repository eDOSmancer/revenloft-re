/* @modular CODE2 */
/* The level files (include/lev_fmt.h; docs/REFACTOR.md appendix A.2 / A.3, phase 3 step 3.5): the level header and
   the 11-byte record of LEVELS.DAT field by field, and the sections of a level file with the file calls of the
   original (level_save_work, level_enter).  Made in phase 3: no original, no row in the symbol database. */
#include "lev_fmt.h"

extern int pf_file_read(void *, unsigned, int);
extern long pf_file_seek(long, int, int);

static void put_shorts(unsigned char *p, const short *v, int n) { while (n--) { fmt_put16(p, (unsigned short)*v++); p += 2; } }
static void get_shorts(short *v, const unsigned char *p, int n) { while (n--) { *v++ = (short)fmt_get16(p); p += 2; } }
static void copy(unsigned char *d, const unsigned char *s, int n) { while (n-- > 0) *d++ = *s++; }
/* NOTE: a block longer than the scratch buffer (a count beyond the game's tables, which the original overran) is cut */
static unsigned clip(long n) { return n < 0 ? 0 : n > (long)FMT_SCRATCH_SIZE ? FMT_SCRATCH_SIZE : (unsigned)n; }

/* the level header: map size, scenery, wall height, the four wall texture tables, 0x80 bytes not known, the list counts,
   sky set, a byte, the respawning types, ceiling and floor texture, fog range, music and 7 bytes not known */
void level_fmt_header_encode(const struct level_header *h, unsigned char *out)
{
    out[0x00] = h->unk_0;
    fmt_put16(out + 0x01, (unsigned short)h->width); fmt_put16(out + 0x03, (unsigned short)h->height);
    fmt_put16(out + 0x05, (unsigned short)h->scenery_right); fmt_put16(out + 0x07, (unsigned short)h->scenery_left);
    out[0x09] = h->wall_height;
    put_shorts(out + 0x0a, h->wall_tex0, 64); put_shorts(out + 0x8a, h->wall_tex1, 64);
    put_shorts(out + 0x10a, h->wall_tex2, 64); put_shorts(out + 0x18a, h->wall_tex3, 64);
    copy(out + 0x20a, h->unk_20a, sizeof h->unk_20a);
    fmt_put16(out + 0x28a, (unsigned short)h->n_monsters); fmt_put16(out + 0x28c, (unsigned short)h->n_floor_items);
    fmt_put16(out + 0x28e, (unsigned short)h->n_fixtures);
    out[0x290] = h->sky_set; out[0x291] = h->unk_291;
    put_shorts(out + 0x292, h->respawn_types, 3);
    out[0x298] = h->ceiling_tex; out[0x299] = h->floor_tex;
    fmt_put16(out + 0x29a, (unsigned short)h->fog_range);
    out[0x29c] = h->music;
    copy(out + 0x29d, h->unk_29d, sizeof h->unk_29d);
}

void level_fmt_header_decode(const unsigned char *in, struct level_header *h)
{
    h->unk_0 = in[0x00];
    h->width = (short)fmt_get16(in + 0x01); h->height = (short)fmt_get16(in + 0x03);
    h->scenery_right = (short)fmt_get16(in + 0x05); h->scenery_left = (short)fmt_get16(in + 0x07);
    h->wall_height = in[0x09];
    get_shorts(h->wall_tex0, in + 0x0a, 64); get_shorts(h->wall_tex1, in + 0x8a, 64);
    get_shorts(h->wall_tex2, in + 0x10a, 64); get_shorts(h->wall_tex3, in + 0x18a, 64);
    copy(h->unk_20a, in + 0x20a, sizeof h->unk_20a);
    h->n_monsters = (short)fmt_get16(in + 0x28a); h->n_floor_items = (short)fmt_get16(in + 0x28c);
    h->n_fixtures = (short)fmt_get16(in + 0x28e);
    h->sky_set = in[0x290]; h->unk_291 = in[0x291];
    get_shorts(h->respawn_types, in + 0x292, 3);
    h->ceiling_tex = in[0x298]; h->floor_tex = in[0x299];
    h->fog_range = (short)fmt_get16(in + 0x29a);
    h->music = in[0x29c];
    copy(h->unk_29d, in + 0x29d, sizeof h->unk_29d);
}

void level_fmt_record_encode(const struct level_file_record *r, unsigned char *out)
{
    fmt_put16(out + 0, (unsigned short)r->type); fmt_put16(out + 2, (unsigned short)r->col_cell); fmt_put16(out + 4, (unsigned short)r->col_frac);
    fmt_put16(out + 6, (unsigned short)r->row_cell); fmt_put16(out + 8, (unsigned short)r->row_frac); out[10] = r->facing;
}

void level_fmt_record_decode(const unsigned char *in, struct level_file_record *r)
{
    r->type = (short)fmt_get16(in + 0); r->col_cell = (short)fmt_get16(in + 2); r->col_frac = (short)fmt_get16(in + 4);
    r->row_cell = (short)fmt_get16(in + 6); r->row_frac = (short)fmt_get16(in + 8); r->facing = in[10];
}

/* ---- writing */

static void put(struct level_writer *w, void *data, int n) { w->put(data, n, w->fd); w->pos += n; }

void level_fmt_begin(struct level_writer *w, int fd, void (*sink)(void *, int, int))
{
    int k;
    w->fd = fd; w->put = sink; w->pos = LEVEL_FILE_HEADER_AT;
    for (k = 0; k < LEVEL_SECTIONS; k++) w->offset[k] = 0;
    pf_file_seek(LEVEL_FILE_HEADER_AT, 0, fd);
}

void level_fmt_put_header(struct level_writer *w, const struct level_header *h)
{
    w->offset[LEVEL_SEC_HEADER] = w->pos;
    level_fmt_header_encode(h, fmt_scratch);
    put(w, fmt_scratch, LEVEL_HEADER_BYTES);
}

void level_fmt_put_map(struct level_writer *w, const unsigned short *map, int width, int height)
{
    int row, n = clip(width * 2L) / 2;
    for (row = 0; row < height; row++) {
        put_shorts(fmt_scratch, (const short *)map + width * row, n);
        put(w, fmt_scratch, n * 2);
    }
    w->offset[LEVEL_SEC_COLUMNS] = w->pos;
}

void level_fmt_put_cell_list(struct level_writer *w, const unsigned char *list, int count)
{
    fmt_put16(fmt_scratch, (unsigned short)count);
    put(w, fmt_scratch, 2);
    if (count) put(w, (void *)list, count * LEVEL_CELL_OBJECT_BYTES);
}

void level_fmt_put_byte(struct level_writer *w, const unsigned char *v) { put(w, (void *)v, 1); }

void level_fmt_put_objects(struct level_writer *w, int section, const struct placed_object *o, int count, int counted)
{
    int k, n = clip((long)count * FMT_OBJECT_SIZE) / FMT_OBJECT_SIZE;
    w->offset[section] = w->pos;
    if (counted) { fmt_put16(fmt_scratch, (unsigned short)count); put(w, fmt_scratch, 2); }
    for (k = 0; k < n; k++) fmt_object_encode(&o[k], fmt_scratch + k * FMT_OBJECT_SIZE);
    put(w, fmt_scratch, n * FMT_OBJECT_SIZE);
}

void level_fmt_put_scripts(struct level_writer *w, const unsigned char *scripts)
{
    w->offset[LEVEL_SEC_TRIGGERS] = w->pos;
    put(w, (void *)scripts, LEVEL_SCRIPTS_BYTES);
}

void level_fmt_put_automap_size(struct level_writer *w, int width, int height)
{
    w->offset[LEVEL_SEC_AUTOMAP] = w->pos;
    fmt_put16(fmt_scratch, (unsigned short)width); put(w, fmt_scratch, 2);
    fmt_put16(fmt_scratch, (unsigned short)height); put(w, fmt_scratch, 2);
}

void level_fmt_put_automap_cells(struct level_writer *w, const unsigned char *cells, int count) { put(w, (void *)cells, count); }

void level_fmt_put_notes(struct level_writer *w, const unsigned char *notes, long length)
{
    fmt_put32(fmt_scratch, (unsigned long)length); put(w, fmt_scratch, 4);
    put(w, (void *)notes, (int)length);
}

void level_fmt_end(struct level_writer *w)
{
    int k;
    pf_file_seek(1, 0, w->fd);
    for (k = 0; k < LEVEL_SECTIONS; k++) { fmt_put32(fmt_scratch, (unsigned long)w->offset[k]); w->put(fmt_scratch, 4, w->fd); }
}

/* ---- reading */

void level_fmt_seek_work(int fd) { pf_file_seek(LEVEL_FILE_HEADER_AT, 0, fd); }

/* LEVELS.DAT: a count, then the offset of each level */
void level_fmt_seek_pristine(int fd, int level)
{
    pf_file_seek(level * 4 + 4, 0, fd);
    pf_file_read(fmt_scratch, 4, fd);
    pf_file_seek((long)fmt_get32(fmt_scratch) + LEVEL_FILE_HEADER_AT, 0, fd);
}

void level_fmt_get_header(int fd, struct level_header *h)
{
    level_fmt_header_encode(h, fmt_scratch);
    pf_file_read(fmt_scratch, LEVEL_HEADER_BYTES, fd);
    level_fmt_header_decode(fmt_scratch, h);
}

void level_fmt_get_map_row(int fd, unsigned short *row, int width)
{
    int n = clip(width * 2L) / 2;
    put_shorts(fmt_scratch, (short *)row, n);
    pf_file_read(fmt_scratch, n * 2, fd);
    get_shorts((short *)row, fmt_scratch, n);
}

void level_fmt_get_count(int fd, short *count)
{
    fmt_put16(fmt_scratch, (unsigned short)*count);
    pf_file_read(fmt_scratch, 2, fd);
    *count = (short)fmt_get16(fmt_scratch);
}

void level_fmt_get_cell_objects(int fd, unsigned char *list, int count) { pf_file_read(list, count * LEVEL_CELL_OBJECT_BYTES, fd); }
void level_fmt_get_byte(int fd, unsigned char *v) { pf_file_read(v, 1, fd); }

void level_fmt_get_objects(int fd, struct placed_object *o, int count)
{
    int k, n = clip((long)count * FMT_OBJECT_SIZE) / FMT_OBJECT_SIZE;
    for (k = 0; k < n; k++) fmt_object_encode(&o[k], fmt_scratch + k * FMT_OBJECT_SIZE);
    pf_file_read(fmt_scratch, n * FMT_OBJECT_SIZE, fd);
    for (k = 0; k < n; k++) fmt_object_decode(fmt_scratch + k * FMT_OBJECT_SIZE, &o[k]);
}

void level_fmt_get_record(int fd, struct level_file_record *r)
{
    level_fmt_record_encode(r, fmt_scratch);
    pf_file_read(fmt_scratch, LEVEL_FILE_RECORD_BYTES, fd);
    level_fmt_record_decode(fmt_scratch, r);
}

void level_fmt_get_scripts(int fd, unsigned char *scripts) { pf_file_read(scripts, LEVEL_SCRIPTS_BYTES, fd); }
void level_fmt_skip_automap_size(int fd) { pf_file_seek(4, 1, fd); }
void level_fmt_get_automap_cells(int fd, unsigned char *cells, int count) { pf_file_read(cells, count, fd); }

void level_fmt_get_notes_length(int fd, int *length)
{
    fmt_put32(fmt_scratch, (unsigned long)*length);
    pf_file_read(fmt_scratch, 4, fd);
    *length = (int)fmt_get32(fmt_scratch);
}

void level_fmt_get_notes(int fd, unsigned char *notes, int length) { pf_file_read(notes, length, fd); }
