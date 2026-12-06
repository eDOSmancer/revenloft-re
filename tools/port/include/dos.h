/* host shim of Watcom's <dos.h> (tools/port/compat.h): structures with Watcom's layout, the _dos_* calls as
   declarations (tools/port/host/dosshim.c) */
#ifndef PORT_DOS_H
#define PORT_DOS_H
#include <i86.h>
#define _A_NORMAL 0x00
#define _A_RDONLY 0x01
#define _A_HIDDEN 0x02
#define _A_SYSTEM 0x04
#define _A_VOLID  0x08
#define _A_SUBDIR 0x10
#define _A_ARCH   0x20
#pragma pack(push, 1)
struct find_t { char reserved[21]; char attrib; unsigned short wr_time, wr_date; unsigned int size; char name[13]; };
#pragma pack(pop)
struct diskfree_t { unsigned total_clusters, avail_clusters, sectors_per_cluster, bytes_per_sector; };
int intdos(union REGS *in, union REGS *out);
unsigned _dos_getfileattr(const char *path, unsigned *attr);
unsigned _dos_setfileattr(const char *path, unsigned attr);
unsigned _dos_findfirst(const char *path, unsigned attr, struct find_t *buf);
unsigned _dos_findnext(struct find_t *buf);
unsigned _dos_findclose(struct find_t *buf);
void _dos_getdrive(unsigned *drive);
void _dos_setdrive(unsigned drive, unsigned *total);
unsigned _dos_getdiskfree(unsigned drive, struct diskfree_t *df);
unsigned _dos_allocmem(unsigned paragraphs, unsigned *seg);        /* as Open Watcom 2 declares it */
unsigned _dos_freemem(unsigned seg);
void (*_dos_getvect(unsigned intno))();
void _dos_setvect(unsigned intno, void (*handler)());
/* the critical-error handler install of Watcom's <dos.h> (lane 4.X5: only the DOS backend calls it now -
   src/platform/dos/criterr.c pf_critical_error_install; __far is empty here, compat.h) */
void _harderr(int (*handler)(unsigned deverr, unsigned errcode, unsigned *devhdr));
#endif
