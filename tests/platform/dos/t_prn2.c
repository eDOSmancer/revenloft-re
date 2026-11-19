/* Class 4 unit test, CODE.2: pf_printer_ready (src/platform/dos/printer.c, unmodified object) with the real BIOS INT 17h function 2 under the test
   emulator (headless DOSBox-X: the first printer port).  The answer depends on the emulator's printer setup, which the test runner does not
   change; it is printed as 0 / 1 and must be the same twice in a row (the call has no side effect).  The rule of the status bits is tested with a
   fake in t_prn1. */
#include <stdio.h>
#include "t.h"
/* covers: pf_printer_ready */
extern int pf_printer_ready(void);
int main(void)
{
    int a = pf_printer_ready(), b = pf_printer_ready();
    t_check("same answer twice", a == b, 1);
    t_line("answer in the test emulator=%d", a);
    return t_done();
}
