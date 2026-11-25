/* eng_prn.h - the engine's printer service for the game (lane 4.V3; src/engine/core/syssvc.c): whether the printer
   can print, and the C stream that prints on it (the platform's, src/platform/dos/printer.c: the DOS device PRN).
   The game writes the printout with the C library's stream functions, as it writes a text file. */
#ifndef ENG_PRN_H
#define ENG_PRN_H
#include <stdio.h>
extern int eng_printer_ready(void);           /* 1 when the printer is ready to print */
extern FILE *eng_printer_stream(void);        /* the printer's stream */
#endif
