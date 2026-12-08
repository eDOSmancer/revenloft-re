/* lev_fmt.h - the level files (docs/REFACTOR.md appendix A.2 / A.3, 3.6; phase 3 step 3.5), CODE.2: the work file
   WORK\LEVnnn.DAT (level_save_work writes it, level_enter reads it) and the pristine levels in LEVELS.DAT (level_enter).
   The fixed records (the level header, the placed objects, the 11-byte records of LEVELS.DAT) are converted field by
   field (res_fmt.h); the map rows are 16-bit words; the cell object records (10 bytes), the trigger scripts, the
   automap cells and notes are byte data and are read and written as they are.
   The level is written and read section by section, not as one image: level_enter allocates the column lists
   between the reads of their counts and records, runs the monster presence rules between the object tables and the
   scripts, and level_save_work builds the automap cells between two writes; each call below is one file call of the
   original (the same lengths, in the same order).  The writer keeps the section offsets, which it writes at offset 1
   at the end.  Made in phase 3: no original, no row in the symbol database. */
#ifndef LEV_FMT_H
#define LEV_FMT_H
#include "p32.h"
#include "res_fmt.h"
#include "world.h"

#define LEVEL_FILE_HEADER_AT     0x1d   /* the level header in a level file (byte 0: never written; 1: the offsets) */
#define LEVEL_HEADER_BYTES       0x2a4  /* struct level_header */
#define LEVEL_CELL_OBJECT_BYTES  10     /* a wall object or door of a column list */
#define LEVEL_FILE_RECORD_BYTES  11     /* a monster, fixture or floor item in LEVELS.DAT */
#define LEVEL_SCRIPTS_BYTES      0x514  /* the 50 trigger scripts of a level */

/* the sections whose offsets the work file holds at offset 1, in that order */
enum level_section { LEVEL_SEC_HEADER, LEVEL_SEC_COLUMNS, LEVEL_SEC_MONSTERS, LEVEL_SEC_FIXTURES, LEVEL_SEC_FLOOR_ITEMS,
                     LEVEL_SEC_TRIGGERS, LEVEL_SEC_AUTOMAP, LEVEL_SECTIONS };

/* a monster, fixture or floor item of LEVELS.DAT: type, the column and row as cell and fraction, the facing */
#pragma pack(1)        /* byte packing, as -zp1 (lane 4.T0) */
struct level_file_record { short type, col_cell, col_frac, row_cell, row_frac; unsigned char facing; };
#pragma pack()

extern void level_fmt_header_encode(const struct level_header *h, unsigned char *out);    /* LEVEL_HEADER_BYTES */
extern void level_fmt_header_decode(const unsigned char *in, struct level_header *h);
extern void level_fmt_record_encode(const struct level_file_record *r, unsigned char *out);  /* LEVEL_FILE_RECORD_BYTES */
extern void level_fmt_record_decode(const unsigned char *in, struct level_file_record *r);

/* writing a work file: each piece goes to put(data, length, fd) (the game's checked write) */
struct level_writer { int fd; void (*put)(void *, int, int); long pos; long offset[LEVEL_SECTIONS]; };
extern void level_fmt_begin(struct level_writer *w, int fd, void (*put)(void *, int, int));    /* to the header */
extern void level_fmt_put_header(struct level_writer *w, const struct level_header *h);
extern void level_fmt_put_map(struct level_writer *w, const unsigned short *map, int width, int height);   /* row by row */
extern void level_fmt_put_cell_list(struct level_writer *w, const unsigned char *list, int count);   /* count, records */
extern void level_fmt_put_byte(struct level_writer *w, const unsigned char *v);
extern void level_fmt_put_objects(struct level_writer *w, int section, const struct placed_object *o, int count, int counted);
extern void level_fmt_put_scripts(struct level_writer *w, const unsigned char *scripts);
extern void level_fmt_put_automap_size(struct level_writer *w, int width, int height);
extern void level_fmt_put_automap_cells(struct level_writer *w, const unsigned char *cells, int count);
extern void level_fmt_put_notes(struct level_writer *w, const unsigned char *notes, long length);   /* length, notes */
extern void level_fmt_end(struct level_writer *w);          /* the section offsets at offset 1 */

/* reading a level: from the header of a work file or of level `level` of LEVELS.DAT; each read goes over the
   destination's present value (a short read leaves the rest as it was) */
extern void level_fmt_seek_work(int fd);
extern void level_fmt_seek_pristine(int fd, int level);
extern void level_fmt_get_header(int fd, struct level_header *h);
extern void level_fmt_get_map_row(int fd, unsigned short *row, int width);
extern void level_fmt_get_count(int fd, short *count);                     /* a list count (16 bits) */
extern void level_fmt_get_cell_objects(int fd, unsigned char *list, int count);
extern void level_fmt_get_byte(int fd, unsigned char *v);
extern void level_fmt_get_objects(int fd, struct placed_object *o, int count);
extern void level_fmt_get_record(int fd, struct level_file_record *r);
extern void level_fmt_get_scripts(int fd, unsigned char *scripts);
extern void level_fmt_skip_automap_size(int fd);
extern void level_fmt_get_automap_cells(int fd, unsigned char *cells, int count);
extern void level_fmt_get_notes_length(int fd, int *length);
extern void level_fmt_get_notes(int fd, unsigned char *notes, int length);

/* the files (lane 4.V1): a work file replaced for writing, a level file opened for reading (the handle, or -1), closed;
   level_fmt_write is the platform's write (the game's checked write calls it: the bytes written) */
#define LEVEL_NOTES_LIMIT        0x7ff  /* notes of this length or longer are not read */
extern int level_fmt_create(const char *path);
extern int level_fmt_open(const char *path);
extern void level_fmt_close(int fd);
extern int level_fmt_write(void *data, int length, int fd);
/* the automap of a work file (automap_load_level): the fixture table (its count; the records into a block allocated
   for them when the count is not 0) and the automap section (width, height, cells, notes) */
extern void level_fmt_get_work_fixtures(int fd, short *count, P32S(placed_object) *fixtures);
extern void level_fmt_get_work_automap(int fd, short *width, short *height, unsigned char *cells, unsigned char *notes);

#endif
