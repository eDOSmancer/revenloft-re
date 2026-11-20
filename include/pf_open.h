/* pf_open.h - the open() / creat() modes of the DOS file backend (src/platform/dos/file.c) and of the AIL driver loader
   (src/thirdparty/ail/lx.c), by the C library's names (lane 4.T0); pfcodes.h includes it, those two files use them:
   OPEN_READ_BINARY  O_RDONLY | O_BINARY      an existing file, binary, read only
   OPEN_RDWR_BINARY  O_RDWR | O_BINARY        an existing file, binary, read and write
   CREATE_PERMISSIONS  S_IRUSR | S_IWUSR      creat(): owner read and write
   Watcom for DOS (9.5b, 10.0a, Open Watcom 2): the names get the values of its fcntl.h and sys/stat.h, with the same
   tokens as its headers (a later #include of those headers redefines them identically), instead of including them:
   no declaration is added to the files (the users declare open() / creat() themselves, as the original did; Open Watcom
   2's headers declare creat() with a mode_t).  So the modes are 0x200, 0x202 and 0x180, ints: the code they always had.
   Any other compiler (a host): the C library's headers and values; a library without O_BINARY (POSIX: no text mode)
   gets 0 for it - the number 0x200 is O_TRUNC on Linux (docs/refactor/port-probe.md). */
#ifndef PF_OPEN_H
#define PF_OPEN_H
#if defined(__WATCOMC__) && !defined(__LINUX__)
#ifndef O_RDONLY
#define O_RDONLY	0x0000	/* open for read only */
#endif
#ifndef O_RDWR
#define O_RDWR		0x0002	/* open for read and write */
#endif
#ifndef O_BINARY
#define O_BINARY	0x0200	/* binary file */
#endif
#if __WATCOMC__ >= 1200                 /* Open Watcom: its sys/stat.h spells them with one 0 less */
#ifndef S_IRUSR
#define S_IRUSR     000400
#endif
#ifndef S_IWUSR
#define S_IWUSR     000200
#endif
#else
#ifndef S_IRUSR
#define S_IRUSR 	0000400
#endif
#ifndef S_IWUSR
#define S_IWUSR 	0000200
#endif
#endif
#else
#include <fcntl.h>
#include <sys/stat.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif
#endif
#define OPEN_READ_BINARY         (O_RDONLY | O_BINARY)
#define OPEN_RDWR_BINARY         (O_RDWR | O_BINARY)
#define CREATE_PERMISSIONS       (S_IRUSR | S_IWUSR)
#endif
