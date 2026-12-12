/* @modular CODE1 CODE2 */
/* The files of the codecs (lane 4.V1: save / level files and CHARS wholly behind the codecs of step 3.5): the codecs
   (res/save_fmt.c, level_fmt.c, record_fmt.c) convert the contents block by block on an open file; the functions here
   open, replace and close those files and read the parts other code needs (a save slot's name, the automap of a level
   work file), with the platform calls the game made before (include/save_fmt.h, lev_fmt.h, resfiles.h).  A file of its
   own, so that the codecs' tests (fmt1, fmt2) link the codecs without the file functions.  Made in phase 4: no
   original, no row in the symbol database. */
#include "resfiles.h"
#include "res_fmt.h"
/* @modular CODE1 */

/* the file CHARS replaced (delete, create and close, open for writing) and written; NOTE (original behaviour): a file
   that cannot be opened is written with the handle -1 */
extern void pf_file_delete(const char *name), pf_file_close(int fd);
extern int pf_file_create(const char *name), pf_file_open_rw(const char *name);
void chars_fmt_save(const char *name, const struct party_member *party)
{
    int fd;
    pf_file_delete((char *)name);
    pf_file_close(pf_file_create((char *)name));
    fd = pf_file_open_rw((char *)name);
    chars_fmt_write(fd, party);
    pf_file_close(fd);
}
/* @modular CODE2 */
#include "save_fmt.h"
#include "lev_fmt.h"
#include "c2pf.h"
extern void pf_file_delete(const char *name);
extern int pf_file_create(const char *name), pf_file_open_rw(const char *name);

/* the file CHARS opened, read over the present records and closed; returns the bytes read.  NOTE (original
   behaviour): a missing file is read with the handle -1 */
int chars_fmt_load(const char *name, struct party_member *party)
{
    int fd = pf_file_open_read(name), got;
    got = chars_fmt_read(fd, party);
    pf_file_close(fd);
    return got;
}

/* The file itself (lane 4.V1: the game calls no file function for SAVE.DAT).  Replacing it: delete, create and
   close, open for reading and writing - the handle or -1; reading: open - the handle or -1; close. */
int save_fmt_create(const char *path)
{
    pf_file_delete(path);
    pf_file_close(pf_file_create(path));
    return pf_file_open_rw(path);
}
int save_fmt_open(const char *path) { return pf_file_open_read(path); }
void save_fmt_close(int fd) { pf_file_close(fd); }

/* The slot name of the file `path` (its first SAVE_NAME_BYTES bytes) into `name`; -1 (nothing read) when the file
   does not exist. */
int save_fmt_read_name(const char *path, unsigned char *name)
{
    int fd = pf_file_open_read(path);
    if (fd == -1) return -1;
    pf_file_read(name, SAVE_NAME_BYTES, fd);
    pf_file_close(fd);
    return 0;
}

/* ---- the level files */

/* a work file replaced for writing (delete, create and close, open): the handle, or -1 */
int level_fmt_create(const char *path)
{
    pf_file_delete(path);
    pf_file_close(pf_file_create(path));
    return pf_file_open_rw(path);
}
int level_fmt_open(const char *path) { return pf_file_open_read(path); }     /* the handle, or -1 */
void level_fmt_close(int fd) { pf_file_close(fd); }
int level_fmt_write(void *data, int length, int fd) { return pf_file_write(data, length, fd); }   /* the bytes written */

/* The automap of a work file (automap_load_level): the fixture table, at the offset of section LEVEL_SEC_FIXTURES
   (its count into *count; the records into a block allocated for them, *fixtures, when the count is not
   0), and the automap section, at the offset of LEVEL_SEC_AUTOMAP: width, height, the width * height class bytes
   and, when their length is below LEVEL_NOTES_LIMIT, the notes.  NOTE (original behaviour, B740): a section offset is
   read into a variable that a short read leaves unassigned (the original's stack word); not probed. */
extern void *pf_mem_alloc(int size);
void level_fmt_get_work_fixtures(int fd, short *count, P32S(placed_object) *fixtures)
{
    int offset;
    pf_file_seek(1 + LEVEL_SEC_FIXTURES * 4, 0, fd);
    pf_file_read(&offset, 4, fd);
    pf_file_seek(offset, 0, fd);
    pf_file_read(count, 2, fd);
    if (*count) {
        P32_SET(*fixtures, pf_mem_alloc(*count * FMT_OBJECT_SIZE));
        level_fmt_get_objects(fd, P32_GET(*fixtures), *count);
    }
}
void level_fmt_get_work_automap(int fd, short *width, short *height, unsigned char *cells, unsigned char *notes)
{
    int length;
    pf_file_seek(1 + LEVEL_SEC_AUTOMAP * 4, 0, fd);
    pf_file_read(&length, 4, fd);
    pf_file_seek(length, 0, fd);
    pf_file_read(width, 2, fd);
    pf_file_read(height, 2, fd);
    pf_file_read(cells, *width * *height, fd);
    pf_file_read(&length, 4, fd);
    if (length < LEVEL_NOTES_LIMIT) pf_file_read(notes, length, fd);
}

#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131 (lane 6.K; docs/fixes.md "B1131", docs/gamepad.md 8; native builds only): the game pad's favourites file
   (src/game/items/use.c pad_fav_save / pad_fav_load: its text) - replaced and written whole (0, or 1 when it cannot be
   created or a write comes up short), read whole (the bytes read, at most max; -1 when there is none). */
int padfav_fmt_write(const char *path, const char *text, int length)
{
    int fd = level_fmt_create(path), ok;
    if (fd == -1) return 1;
    ok = length <= 0 || pf_file_write((void *)text, (unsigned)length, fd) == length;
    pf_file_close(fd);
    return !ok;
}
int padfav_fmt_read(const char *path, char *text, int max)
{
    int fd = pf_file_open_read(path), n;
    if (fd == -1) return -1;
    n = max > 0 ? pf_file_read(text, (unsigned)max, fd) : 0;
    pf_file_close(fd);
    return n < 0 ? -1 : n;
}
#endif
