/* tools/port/compat.h - force-included (-include) by tools/port/probe.py and tools/port/hosttest.py when a host
   compiler (gcc, clang) compiles the game's sources.  It neutralises what can be neutralised without touching the
   sources: Watcom keywords that have no meaning in a flat host address space, and the Watcom C library names the
   sources use that a host C library does not have.  It changes no behaviour of portable code.  The DOS headers
   (<dos.h>, <i86.h>, <conio.h>, <io.h>, <direct.h>, <malloc.h>) are shims in tools/port/include/, their functions
   in tools/port/host/dosshim.c (every hardware call is a recorded no-op: a unit test that reaches one fails there). */
#ifndef PORT_COMPAT_H
#define PORT_COMPAT_H
#if !defined(__WATCOMC__)

/* Packing.  Watcom C32 9.5 / 10.0a lay out structures with byte packing by default (-zp1), and the sources rely on
   it outside their #pragma pack(1) regions too (include/sizes.h checks the record sizes).  The host compile therefore
   runs with -fpack-struct=1 (gcc, clang: #pragma pack() then returns to 1 as well).  The host C library's own
   structures must keep the host layout: their headers are included here first, with the host's natural packing. */
#pragma pack(push, 8)
#include <stddef.h>
#include <stdarg.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>
#include <setjmp.h>
#include <signal.h>
#include <fcntl.h>
#include <unistd.h>
#include <malloc.h>
#include <sys/stat.h>
#include <sys/types.h>
#pragma pack(pop)

/* 64-bit host: the sources declare C library functions themselves with Watcom's 32-bit size_t (unsigned), which
   conflicts with the host's prototypes; their declarations and calls are renamed to wrappers (host/dosshim.c) */
#if defined(__LP64__)
void *port_memset(void *, int, unsigned);
void *port_memcpy(void *, const void *, unsigned);
void *port_memmove(void *, const void *, unsigned);
unsigned port_strlen(const char *);
#define memset port_memset
#define memcpy port_memcpy
#define memmove port_memmove
#define strlen port_strlen
/* lane 6.I: Watcom's strcmp answers -1, 0 or 1 (as i386 glibc's does); x86-64 glibc's the difference of the first two
   bytes that differ - a test printing the value (t_spanel.c) saw 53 for 1 */
int port_strcmp(const char *, const char *);
#define strcmp port_strcmp
#endif
/* read / write / close of a handle: Watcom's text-mode handles (src/platform/host/dosfs.c); on a 64-bit host also the
   sources' own declarations with Watcom's 32-bit size_t */
int port_read(int, void *, unsigned);
int port_write(int, const void *, unsigned);
int port_close(int);
#define read port_read
#define write port_write
#define close port_close

/* PORT_LONG32 (tools/port/hosttest.py --m64 --long32, test-side files only): the test framework and drivers keep CRCs
   and generator states in unsigned long, which they assume to be 32 bits (tests/t.c t_crc: ~c over 64 bits) */
#ifdef PORT_LONG32
#define long int
/* lane 6.I: on a 64-bit host the formats of these units name a long ("%ld") for an int: the formatted I/O through
   wrappers that take that `l` out (host/dosshim.c l32_fmt), as the 32-bit builds convert */
#if defined(__LP64__)
int port_l32_printf(const char *, ...);
int port_l32_fprintf(FILE *, const char *, ...);
int port_l32_sprintf(char *, const char *, ...);
int port_l32_snprintf(char *, unsigned, const char *, ...);
int port_l32_vprintf(const char *, va_list);
int port_l32_vfprintf(FILE *, const char *, va_list);
int port_l32_vsprintf(char *, const char *, va_list);
int port_l32_vsnprintf(char *, unsigned, const char *, va_list);
int port_l32_sscanf(const char *, const char *, ...);
int port_l32_fscanf(FILE *, const char *, ...);
#define printf port_l32_printf
#define fprintf port_l32_fprintf
#define sprintf port_l32_sprintf
#define snprintf port_l32_snprintf
#define vprintf port_l32_vprintf
#define vfprintf port_l32_vfprintf
#define vsprintf port_l32_vsprintf
#define vsnprintf port_l32_vsnprintf
#define sscanf port_l32_sscanf
#define fscanf port_l32_fscanf
#endif
#endif

/* video memory: the accesses of include/vram.h go to the VGA model of the host backend (src/platform/host/vga.c) */
#define PF_VRAM_MODEL 1

/* Watcom memory-model and calling-convention keywords: no meaning in a flat 32/64-bit host program */
#define __far
#define __near
#define _far
#define _near
#define far
#define near
#define __huge
#define __interrupt
#define _interrupt
#define __loadds
#define __saveregs
#define __cdecl
#define __watcall
#define __syscall

/* the C library's file calls with a name: DOS names (drive letters, '\\', any case) through the host backend's DOS file
   services (src/platform/host/dosfs.c); creat also because Watcom's is creat(const char *, int) against the host's
   creat(const char *, mode_t), and the sources declare it themselves.  O_BINARY / O_TEXT: DOS's two modes, as bits the
   host's open() does not use (port_open takes them off; a handle without O_BINARY is a text handle, as under Watcom) */
#define O_BINARY 0x40000000
#define O_TEXT   0x20000000
#define open port_open
#define creat port_creat
#define fopen port_fopen
#define access port_access
#define unlink port_unlink
#define remove port_remove
#define rename port_rename
#define chdir port_chdir
#define getcwd port_getcwd
#define rmdir port_rmdir
int port_open(const char *, int, ...);
int port_creat(const char *, int);
FILE *port_fopen(const char *, const char *);
int port_access(const char *, int);
int port_unlink(const char *);
int port_remove(const char *);
int port_rename(const char *, const char *);
int port_chdir(const char *);
char *port_getcwd(char *, int);
int port_rmdir(const char *);

/* Watcom's stdio stream of the printer (LPT1) */
extern FILE *port_stdprn;
#define stdprn port_stdprn

/* the Watcom C library's start-up globals (stdlib.h there) */
extern int _argc;
extern char **_argv;

/* Watcom stdlib.h names a host C library does not have */
char *itoa(int value, char *buf, int radix);
char *ltoa(long value, char *buf, int radix);
char *utoa(unsigned value, char *buf, int radix);

#endif
#endif
