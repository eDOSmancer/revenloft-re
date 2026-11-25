/* @modular CODE2 */
#include "farproc.h"
#include "c2pf.h"
/* @fragment CODE2:m106c0:3 */

/* True when the first printer is ready: BIOS INT 17h function 2 (printer status) reports not busy, not out of
   paper, selected and no I/O error. */
#include <i86.h>
int pf_printer_ready(void)
{
    union REGS regs;
    regs.w.ax = 0x200;
    regs.w.dx = 0;
    int386(0x17, &regs, &regs);
    if ((regs.h.ah & 0x80) && !(regs.h.ah & 0x20) && (regs.h.ah & 0x10) && !(regs.h.ah & 8)) return 1;
    return 0;
}
/* @modular CODE2 */

/* The stream that writes to the first printer (lane 4.V3): the C library's stdprn (DOS device PRN), which the
   automap printout writes with fputc / fflush.  A backend without a printer may hand out a file. */
#include "pf_sys.h"
FILE *pf_printer_stream(void)
{
    return stdprn;
}

/* The printer byte by byte (lane 4.V5; docs/REFACTOR.md 4.3 pf_printer_put): the engine's text output
   (src/engine/core/textout.c) prints through these - a byte to the printer's stream, and the stream flushed at the
   end of a printout.  The game no longer sees the stream. */
void pf_printer_put(int c)
{
    fputc(c, pf_printer_stream());
}

void pf_printer_flush(void)
{
    fflush(pf_printer_stream());
}
