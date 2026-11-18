#include "farproc.h"
#include "c2pf.h"
/* Module: pf_boot_ticks, pf_dos_print, pf_file_exists, pf_find_first, pf_find_next, pf_find_attr, pf_file_size, pf_file_open_read, pf_file_open_rw, pf_file_create, pf_file_close, pf_file_read, pf_file_write, pf_file_seek, pf_file_seek_entry, pf_file_delete, pf_drive_set, pf_drive_get, pf_drive_count, pf_cwd_save, pf_chdir, pf_dir_make */
/* ---- from build/var/mod/parts/p411e0.c */
/* Module: pf_boot_ticks */
/* ---- from build/var/mod/parts/p411e0.c */
/* pf_boot_ticks @ 000411e0: BIOS tick counter at 0040:006C */
int pf_boot_ticks(void) { return *(volatile int *)0x46c; }

/* ---- from build/var/mod/parts/p411e8.c */
/* pf_dos_print @ 000411e8: print the string s through DOS (int 21h, AH=9), as CODE.1 FUN_000161d0: '$' inside it becomes '*', the
   string is terminated with '$' for the call and restored. The inline code reads s from its frame slot ([ebp+0xc], coded as
   bytes for the 32-bit displacement); "modify [esp]" makes the compiler set up the ebp frame the original has */
void dos_print(void);
#pragma aux dos_print = 0x8b 0x95 0x0c 0x00 0x00 0x00 "mov ah, 9" "int 21h" modify [eax edx esp];
void pf_dos_print(signed char *s)
{
    while (*s) { if (*s == '$') *s = '*'; s++; }
    *s = '$';
    dos_print();
    *s = 0;
}

/* ---- from build/var/mod/parts/p41218.c */
/* pf_file_exists @ 00041218 */
int access(const char *, int);
int pf_file_exists(const char *path, unsigned short mode) { return access(path, mode) == 0; }

/* ---- from build/var/mod/parts/p41234.c */
/* pf_find_first, pf_find_next: first / next file matching path and attributes; the name, or 0. pf_find_attr: attributes of the found file */
#include <dos.h>
extern struct find_t g_dos_find_buf;
char *pf_find_first(char *path, unsigned short attr)
{
    if (_dos_findfirst(path, attr, &g_dos_find_buf)) return 0;
    return g_dos_find_buf.name;
}

/* ---- from build/var/mod/parts/p41258.c */
char *pf_find_next(void)
{
    if (_dos_findnext(&g_dos_find_buf)) return 0;
    return g_dos_find_buf.name;
}

/* ---- from build/var/mod/parts/p41274.c */
char pf_find_attr(void)
{
    return g_dos_find_buf.attrib;
}

/* ---- from build/var/mod/parts/p4127c.c */
/* pf_file_size @ 0004127c */
long pf_file_size(const char *path)
{
    if (_dos_findfirst(path, 0, &g_dos_find_buf) == 0) return g_dos_find_buf.size;
    return -1;
}

/* ---- from build/var/mod/parts/p412a0.c */
/* pf_file_open_read @ 000412a0: open for reading (binary) */
int open(const char *, int, ...);
int pf_file_open_read(const char *name) { return open(name, 0x200); }

/* ---- from build/var/mod/parts/p412b4.c */
/* pf_file_open_rw @ 000412b4: open for read/write (binary) */
int open(const char *, int, ...);
int pf_file_open_rw(const char *name) { return open(name, 0x202); }

/* ---- from build/var/mod/parts/p412c8.c */
/* pf_file_create @ 000412c8: create a file */
int creat(const char *, int);
int pf_file_create(const char *name) { return creat(name, 0x180); }

/* ---- from build/var/mod/parts/p412dc.c */
/* pf_file_close @ 000412dc: close wrapper */
int close(int);
void pf_file_close(int fd) { close(fd); }

/* ---- from build/var/mod/parts/p412ec.c */
/* pf_file_read, pf_file_write, pf_file_seek: file I/O wrappers with swapped argument order */
int read(int, void *, unsigned); int write(int, const void *, unsigned); long lseek(int, long, int);
int pf_file_read(void *buf, unsigned len, int fd) { return read(fd, buf, len); }

/* ---- from build/var/mod/parts/p41304.c */
int pf_file_write(const void *buf, unsigned len, int fd) { return write(fd, buf, len); }

/* ---- from build/var/mod/parts/p4131c.c */
long pf_file_seek(long off, int whence, int fd) { return lseek(fd, off, whence); }

/* ---- from build/var/mod/parts/p41334.c */
/* pf_file_seek_entry @ 00041334: seek to the idx-th entry of a file's offset table */
long lseek(int, long, int); int read(int, void *, unsigned);
void pf_file_seek_entry(int idx, int fd)
{
    long off;
    lseek(fd, idx * 4 + 4, 0);
    read(fd, &off, 4);
    lseek(fd, off, 0);
}

/* ---- from build/var/mod/parts/p41380.c */
/* pf_file_delete @ 00041380: delete a file */
int unlink(const char *);
void pf_file_delete(const char *name) { unlink(name); }

/* ---- from build/var/mod/parts/p41390.c */
/* pf_drive_set @ 00041390: _dos_setdrive, the number of drives through an out parameter */
int pf_drive_set(int a) { int r; _dos_setdrive(a, (unsigned *)&r); return r; }

/* ---- from build/var/mod/parts/p413ac.c */
/* Module: pf_drive_get, pf_drive_count, pf_cwd_save, pf_chdir, pf_dir_make */
/* ---- from build/var/mod/parts/p413ac.c */
#include <dos.h>
#include <direct.h>
#include <ctype.h>
extern char g_cwd_saved[];
/* pf_drive_get @ 000413ac: current drive (1 = A:) */
unsigned pf_drive_get(void) { unsigned d; _dos_getdrive(&d); return d; }

/* ---- from build/var/mod/parts/p413c4.c */
/* ---- from build/var/mod/parts/p413c4.c */
/* pf_drive_count @ 000413c4: number of drives (re-selects the current drive) */
unsigned pf_drive_count(void) { unsigned n, d; _dos_getdrive(&d); _dos_setdrive(d, &n); return n; }

/* ---- from build/var/mod/parts/p413ec.c */
/* ---- from build/var/mod/parts/p413ec.c */
/* pf_cwd_save @ 000413ec: remember the current directory in g_cwd_saved */
void pf_cwd_save(void) { getcwd(g_cwd_saved, 0x50); }

/* ---- from build/var/mod/parts/p413fc.c */
/* ---- from build/var/mod/parts/p413fc.c */
/* pf_chdir @ 000413fc: change to drive and directory path ("X:dir"); restores the drive on failure (CODE.2 copy of CODE.1 FUN_00016424) */
int pf_chdir(signed char *path) { unsigned save; unsigned n2, now, n, cur; unsigned d; int r; _dos_getdrive(&cur); save = cur; if (path[1] == ':') { d = toupper(path[0]) - 'A'; _dos_setdrive(d, &n); _dos_getdrive(&now); if (now != d) return -1; path += 2; } r = chdir((char *)path); if (r == -1) _dos_setdrive(save, &n2); return r; }

/* ---- from build/var/mod/parts/p41484.c */
/* ---- from build/var/mod/parts/p41484.c */
/* pf_dir_make @ 00041484 */
int pf_dir_make(char *path) { return mkdir(path); }

