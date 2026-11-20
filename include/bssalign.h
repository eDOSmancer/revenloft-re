/* bssalign.h - STANDIN (layout, inferred), the neutral form of farproc.h for the game's files (docs/REFACTOR.md 6.4
   step 3.13: game includes no platform header).  WCC386 starts the _BSS segment of a file on a paragraph boundary when
   the file declares a far pointer or a double object or typedef (farproc.h, docs/BSS.md "Paragraph alignment"); the
   files had that from farproc.h's far function pointer typedef, which no code uses (farproc.h forwards here now).  This
   double typedef gives the same objects without a DOS construct.  The name is not used either. */
#ifndef BSSALIGN_H
#define BSSALIGN_H
typedef double BSS_ALIGN_TYPE;
#endif
