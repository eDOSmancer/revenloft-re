/* res_fmt.h - the file formats of the game's records (docs/REFACTOR.md 3.6, 4.4, appendix A; phase 3 step 3.5).
   The records the game writes to and reads from its files (party member, placed object, level header, the packed
   record of LEVELS.DAT) are converted field by field, at the byte offsets of the file, little-endian: the file
   format no longer depends on how the compiler lays out or packs the structures in memory.  Every byte of a record
   belongs to a field (the fields whose meaning is not known are byte arrays and are carried over as they are), so a
   record read and written again is the same bytes.  Made in phase 3: no original, no row in the symbol database.
   Both programs: the byte order helpers, the party member record and the file CHARS; save_fmt.h and lev_fmt.h
   (CODE.2) hold SAVE.DAT and the level files. */
#ifndef RES_FMT_H
#define RES_FMT_H
#include "records.h"

#define FMT_MEMBER_SIZE 0x248           /* struct party_member in the files (CHARS, SAVE.DAT) */
#define FMT_PARTY_SIZE  (4 * FMT_MEMBER_SIZE)   /* the four members: CHARS, SAVE.DAT */
#define FMT_OBJECT_SIZE 0x16            /* struct placed_object in the files (SAVE.DAT missiles, level files) */

/* little-endian fields of a byte buffer */
extern unsigned fmt_get16(const unsigned char *p);
extern unsigned long fmt_get32(const unsigned char *p);
extern void fmt_put16(unsigned char *p, unsigned v);
extern void fmt_put32(unsigned char *p, unsigned long v);

/* the shared scratch buffer of the readers and writers: a field is encoded into it before it is written; before a
   read the destination's present value is encoded into it, so that the bytes a short read leaves are the old ones
   (as when the original read into the object itself) */
#define FMT_SCRATCH_SIZE 0x2800         /* the largest block encoded as a whole: the fixtures of a level (450) */
extern unsigned char fmt_scratch[FMT_SCRATCH_SIZE];      /* uninitialised data only: an initialised object here would
                                                   move the uninitialised data of every program and test it is linked to */

/* records <-> file bytes */
extern void fmt_member_encode(const struct party_member *m, unsigned char *out);   /* FMT_MEMBER_SIZE bytes */
extern void fmt_member_decode(const unsigned char *in, struct party_member *m);
extern void fmt_object_encode(const struct placed_object *o, unsigned char *out);  /* FMT_OBJECT_SIZE bytes */
extern void fmt_object_decode(const unsigned char *in, struct placed_object *o);

/* the file CHARS: the four member records (written by CODE.1, read by CODE.2), one read / write call */
extern void chars_fmt_write(int fd, const struct party_member *party);
extern int chars_fmt_read(int fd, struct party_member *party);     /* returns the bytes read */

#endif
