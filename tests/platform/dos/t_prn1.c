/* Class 4 unit test, CODE.2: pf_printer_ready (m106c0, src/platform/dos/printer.c, unmodified object) with the C library's int386 replaced by a
   driver-side fake that records the call and returns a chosen status byte in AH.  The function asks BIOS INT 17h function 2 (AX = 0x0200, DX = 0)
   and answers 1 only when AH has bit 7 (not busy) set, bit 5 (out of paper) clear, bit 4 (selected) set and bit 3 (I/O error) clear.
   Arms: all 256 AH values (the answer is checked against that rule; the table of the 16 values with bits 7, 5, 4, 3 and the count of ready ones are printed),
   the registers of the call (interrupt number, AX, DX).  Not reached here: a real BIOS answer (t_prn2 calls the real INT 17h). */
#include <stdio.h>
#include <string.h>
#include <i86.h>
#include "t.h"
#include "tlib.h"
/* covers: pf_printer_ready */
extern int pf_printer_ready(void);
static int status, calls, last_n, last_ax, last_dx;
int int386(int n, T_REGS_IN *in, union REGS *out)
{
    calls++; last_n = n; last_ax = in->w.ax; last_dx = in->w.dx; out->w.ax = (unsigned short)(status << 8); out->x.eax = (unsigned long)(status << 8); return 0;
}
int main(void)
{
    int i, ready = 0, wrong = 0; char row[300]; row[0] = 0;
    for (i = 0; i < 256; i++) {
        int want = (i & 0x80) && !(i & 0x20) && (i & 0x10) && !(i & 8);
        status = i; if (pf_printer_ready() != want) wrong++; ready += want;
        if (i % 16 == 0) sprintf(row + strlen(row), " %02x:", i);
        sprintf(row + strlen(row), "%d", pf_printer_ready());
    }
    t_line("table by ah:%s", row);
    t_line("ready values %d calls %d int=%02x ax=%04x dx=%d", ready, calls, last_n, last_ax, last_dx);
    t_check("answer follows the status bits", wrong, 0);
    return t_done();
}
