/* eng_out.h - the engine's text output for the game (phase 4, lane 4.V5; src/engine/core/textout.c; CODE.2): one
   stream interface for what the game prints or saves as text - the printer (the platform's pf_printer_put /
   pf_printer_flush: the DOS device PRN stays in the platform) or a file the game had res create (the platform's
   pf_file_write on its handle).  The automap printout and the automap text file (automap_print,
   automap_print_note_list) write through it.  Made in phase 4: no original. */
#ifndef ENG_OUT_H
#define ENG_OUT_H

#define ENG_OUT_PRINTER 0                   /* kind: the printer, byte by byte */
#define ENG_OUT_FILE    1                   /* kind: a file handle (res_automap_create), a block per write */
struct eng_out { int kind; int fd; };

extern void eng_out_printer(struct eng_out *out);           /* out: the printer */
extern void eng_out_file(struct eng_out *out, int fd);      /* out: the open file fd */
extern void eng_out_write(struct eng_out *out, const void *buf, int n);   /* n bytes of buf (none for n <= 0 on the printer) */
extern void eng_out_put(struct eng_out *out, int c);        /* one byte */
extern void eng_out_flush(struct eng_out *out);             /* the printer's buffered bytes printed; nothing for a file */

#endif
