/* @modular CODE2 */
/* The engine's text output (include/eng_out.h; phase 4, lane 4.V5): a stream that is either the printer or a file.
   The printer gets every byte through the platform's pf_printer_put (src/platform/dos/printer.c: fputc to the DOS
   device PRN) and pf_printer_flush; a file gets each write as one pf_file_write of the caller's block on its handle
   (the call the game made through the pass-through res_file_write).  So the platform sees the calls the game made
   before: the printer stream byte by byte, the file block by block.  Made in phase 4: no original. */
#include "eng_out.h"
extern void pf_printer_put(int c), pf_printer_flush(void);
extern int pf_file_write(void *buf, unsigned count, int fd);   /* the type the platform and res give it */

void eng_out_printer(struct eng_out *out) { out->kind = ENG_OUT_PRINTER; out->fd = -1; }
void eng_out_file(struct eng_out *out, int fd) { out->kind = ENG_OUT_FILE; out->fd = fd; }

void eng_out_write(struct eng_out *out, const void *buf, int n)
{
    const unsigned char *p = buf;
    int k;
    if (out->kind == ENG_OUT_FILE) { pf_file_write((void *)buf, n, out->fd); return; }
    for (k = 0; k < n; k++) pf_printer_put(p[k]);
}

void eng_out_put(struct eng_out *out, int c)
{
    unsigned char b = (unsigned char)c;
    eng_out_write(out, &b, 1);
}

void eng_out_flush(struct eng_out *out)
{
    if (out->kind == ENG_OUT_PRINTER) pf_printer_flush();
}
