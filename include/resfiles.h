/* resfiles.h - the resource layer's readers and writers per file kind (docs/REFACTOR.md 4.1 rule 2, 4.4; phase 4
   lane 4.V1).  The game hands over the file's name (its data) and the typed contents; the open / create / read /
   write / close calls and the layout of the file are here.  Each function makes the platform's file calls the game
   made before it, in the same order and with the same arguments, so that the call logs of the tests stay as they
   were.  The codecs of SAVE.DAT, the level files and CHARS (save_fmt.h, lev_fmt.h, res_fmt.h) open and close their
   files themselves.  Made in phase 4: no original, no row in the symbol database. */
#ifndef RESFILES_H
#define RESFILES_H
#include "p32.h"
struct party_member;

/* ---- both programs: the file CHARS (src/res/record_fmt.c, beside its codec): CODE.1 replaces and writes it, CODE.2
   opens it, reads the four records over the present ones (the bytes read) and closes it */
extern void chars_fmt_save(const char *name, const struct party_member *party);
extern int chars_fmt_load(const char *name, struct party_member *party);

/* ---- CODE.2 (src/res/gamefile.c) */

/* GAME.OPT, the option bytes (g_opt_double_click_speed onwards: click speed, floors, ceiling, sky, sprite dither,
   distancing, sound, music, palette intensity, step movement and four spare bytes) */
#define RES_OPTIONS_BYTES 0xe
extern int res_options_read(const char *name, unsigned char *options);         /* 1 = read, 0 = no file */
extern int res_options_write(const char *name, const unsigned char *options);  /* 0 = written, -1 = cannot open */

/* the automap text file AUTOMAPS\AUTOnnn.MAP: replaced and opened (the handle, or -1), closed */
extern int res_automap_create(const char *name);
extern void res_automap_close(int fd);

/* a dialogue script of a resource group: the word count, then the words, into `words` */
extern void res_script_load(int group, int entry, void *words);

/* ---- CODE.2: the save-slot directories (src/res/slotdir.c): the work directory and SAVEnn as directories of
   files.  `request` is the caller's buffer of the delete request (48 bytes: drive byte, eleven name bytes; filled
   here). */
#define RES_SLOT_OK          0
#define RES_SLOT_MISSING     1          /* the directory cannot be entered */
#define RES_SLOT_NO_WAY_BACK 2          /* ".." failed after it */
extern void res_dir_delete_files(char *request);                     /* every file of the current directory */
extern int res_slot_check(const char *dir);                          /* into dir and back */
extern int res_slot_clear(const char *dir, char *request);           /* every file of dir deleted */
extern int res_slot_prepare(const char *dir, char *request);         /* dir made (if new) and cleared */
extern int res_slot_copy(const char *from, const char *to);          /* 0 = copied, 1 = a file failed */

/* ---- CODE.1 (src/res/initread.c): the resource files of character creation */
#define RES_TEXT_XOR        0xdc        /* the texts of T are stored xor-ed with this byte */
#define RES_ITEM_TYPE_BYTES 0x41        /* a record of OBJECTS.DAT */
extern int res_init_open(const char *name);           /* the table INIT: the handle, or -1 (res_init_read_entry reads it) */
extern void res_init_close(int fd);
extern int res_text_open(const char *name);           /* the text file T: the handle, or -1 */
extern void res_text_close(int fd);
extern void res_text_load(int fd, int index, char *buf);                /* text `index` as a NUL terminated string */
extern void res_item_types_load(const char *name, int *count, P32T(uchar) *types);   /* count, then the records */

#endif
