/* tlib.h - the C library's prototypes as the test-side fakes define them, for the compiler that builds the test (gate e,
   docs/REFACTOR.md 5.10; tools/ow2.py).  A driver that replaces a library function (int386, int386x, _dos_allocmem,
   _dos_freemem) must define it with the parameter types its compiler's headers declare: Watcom 9.5b / 10.0a declare
   the input registers `union REGS *` and the DOS segment `unsigned short`, Open Watcom 2 `const union REGS *` and
   `unsigned` (an error there, a warning under the originals); the host build's shims (tools/port/include) declare them
   as Open Watcom 2 does.  The fakes behave as the original library: a segment is
   stored as 16 bits (T_DOSSEG_STORE), whatever the pointer's type. */
#ifndef TLIB_H
#define TLIB_H
#if defined(__WATCOMC__) && __WATCOMC__ >= 1200 || !defined(__WATCOMC__)     /* OW2; the host build (tools/port/include/i86.h) */
#define T_REGS_IN const union REGS
#define T_DOSSEG unsigned
#else
#define T_REGS_IN union REGS
#define T_DOSSEG unsigned short
#endif
#define T_DOSSEG_STORE(p, v) (*(unsigned short *)(p) = (unsigned short)(v))
#endif
