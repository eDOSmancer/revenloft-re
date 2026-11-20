/* pf_open.h - the open() / creat() mode names of the DOS file backend (src/platform/dos/file.c) and of the AIL driver
   loader (src/thirdparty/ail/lx.c), lane 4.T0: they call open(name, O_RDONLY | O_BINARY), open(name, O_RDWR | O_BINARY)
   and creat(name, S_IRUSR | S_IWUSR).
   Watcom for DOS (9.5b, 10.0a, Open Watcom 2): the values of its fcntl.h and sys/stat.h, written here with the same
   tokens (a later #include of those headers redefines them identically) instead of including them - the files declare
   open() / creat() themselves, as the original did, and Open Watcom 2's headers declare creat() with a mode_t.  So the
   calls get 0x200, 0x202 and 0x180, ints: the code they always had.
   Any other compiler (a host): the C library's own values; one without O_BINARY (POSIX: no text mode) gets 0 for it -
   the number 0x200 would be O_TRUNC on Linux (docs/refactor/port-probe.md).  fcntl.h and sys/stat.h are platform
   headers (tools/refactor/layers.py): only the platform and the sound library include this one. */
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
#ifndef S_IRUSR
#define S_IRUSR 	0000400
#endif
#ifndef S_IWUSR
#define S_IWUSR 	0000200
#endif
#else
#include <fcntl.h>
#include <sys/stat.h>
#ifndef O_BINARY
#define O_BINARY 0
#endif
#endif
#endif
