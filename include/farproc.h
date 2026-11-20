/* farproc.h - the include line of the original modules' text (the fragments of every CODE.2 C module but m3f960 and
   m40700 name it).  Until step 3.13 it declared a far function pointer type, typedef void (__far *FARPROC)(): STANDIN
   (inferred) - no code of the game uses the name; its effect is that WCC386 starts the file's _BSS segment on a
   paragraph boundary (docs/BSS.md, "Paragraph alignment"), which it does for a file that declares a far pointer or a
   double object or typedef.  Since step 3.13 (game includes no platform header) it holds bssalign.h's double typedef
   (the same guard: one definition), the same effect without a DOS construct.  New code includes bssalign.h. */
#ifndef BSSALIGN_H
#define BSSALIGN_H
typedef double BSS_ALIGN_TYPE;
#endif
