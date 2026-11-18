#include "farproc.h"
#include "c2pf.h"
/* Platform layer: DOS file, directory and drive services (thin wrappers over the C library), the BIOS tick counter
   and the DOS console print.  Entry points: pf_file_open_read / pf_file_open_rw / pf_file_create / pf_file_read /
   pf_file_write / pf_file_seek / pf_file_close, pf_find_first / pf_find_next, pf_chdir and the drive functions.
   The argument order of pf_file_read / write / seek differs from the C library (the handle comes last). */

/* open() mode words of the Watcom library: 0x200 = binary mode, 0x2 = read/write */
#define OPEN_READ_BINARY   0x200
#define OPEN_RDWR_BINARY   0x202
/* creat() permission word: owner read and write */
#define CREATE_PERMISSIONS 0x180

/* Returns the BIOS timer tick count (18.2 Hz, doubleword at 0040:006C) read directly from low memory. */
int pf_boot_ticks(void) { return *(volatile int *)0x46c; }

/* STANDIN: the inline code below reads the string pointer from its frame slot ([ebp+0xc], coded as bytes for the
   32-bit displacement); "modify [esp]" makes the compiler set up the ebp frame the original has. */
void dos_print(void);
#pragma aux dos_print = 0x8b 0x95 0x0c 0x00 0x00 0x00 "mov ah, 9" "int 21h" modify [eax edx esp];
/* Prints the zero-terminated string s on the console through DOS function 09h (which needs a '$' terminator): a '$'
   inside the string is changed to '*' (in place, permanently), the terminator is written over the final zero for the
   call and the zero is restored afterwards. */
void pf_dos_print(signed char *s)
{
    while (*s) { if (*s == '$') *s = '*'; s++; }
    *s = '$';
    dos_print();
    *s = 0;
}

/* Returns 1 if the file path can be accessed with the access() mode word, else 0. */
int access(const char *, int);
int pf_file_exists(const char *path, unsigned short mode) { return access(path, mode) == 0; }

#include <dos.h>
extern struct find_t g_dos_find_buf;
/* Starts a directory search for path (wildcards allowed) with the DOS attribute mask attr; returns the name of the
   first match (kept in the shared find buffer) or 0 when there is none. */
char *pf_find_first(char *path, unsigned short attr)
{
    if (_dos_findfirst(path, attr, &g_dos_find_buf)) return 0;
    return g_dos_find_buf.name;
}

/* Continues the search started by pf_find_first; returns the next name or 0. */
char *pf_find_next(void)
{
    if (_dos_findnext(&g_dos_find_buf)) return 0;
    return g_dos_find_buf.name;
}

/* Returns the DOS attribute byte of the file found last. */
char pf_find_attr(void)
{
    return g_dos_find_buf.attrib;
}

/* Returns the size in bytes of the file path, or -1 if it does not exist (uses, and so overwrites, the find buffer). */
long pf_file_size(const char *path)
{
    if (_dos_findfirst(path, 0, &g_dos_find_buf) == 0) return g_dos_find_buf.size;
    return -1;
}

/* Opens an existing file for reading in binary mode; returns the handle or -1. */
int open(const char *, int, ...);
int pf_file_open_read(const char *name) { return open(name, OPEN_READ_BINARY); }

/* Opens an existing file for reading and writing in binary mode; returns the handle or -1. */
int open(const char *, int, ...);
int pf_file_open_rw(const char *name) { return open(name, OPEN_RDWR_BINARY); }

/* Creates (or truncates) a file with owner read/write permission; returns the handle or -1. */
int creat(const char *, int);
int pf_file_create(const char *name) { return creat(name, CREATE_PERMISSIONS); }

/* Closes a file handle. */
int close(int);
void pf_file_close(int fd) { close(fd); }

/* File I/O wrappers: the arguments are in the order (buffer, length, handle) instead of the library's
   (handle, buffer, length).  pf_file_read and pf_file_write return the byte count transferred. */
int read(int, void *, unsigned); int write(int, const void *, unsigned); long lseek(int, long, int);
int pf_file_read(void *buf, unsigned len, int fd) { return read(fd, buf, len); }

int pf_file_write(const void *buf, unsigned len, int fd) { return write(fd, buf, len); }

/* Moves the file position of fd by offset relative to whence (0 = start, 1 = current, 2 = end); returns the new
   position.  Argument order (offset, whence, handle). */
long pf_file_seek(long offset, int whence, int fd) { return lseek(fd, offset, whence); }

/* Positions fd at the data of entry entry_index of an offset-table file: the table of 32-bit absolute offsets starts
   at byte 4 (the first dword of the file is not part of it); the offset found is then seeked to. */
long lseek(int, long, int); int read(int, void *, unsigned);
void pf_file_seek_entry(int entry_index, int fd)
{
    long offset;
    lseek(fd, entry_index * 4 + 4, 0);
    read(fd, &offset, 4);
    lseek(fd, offset, 0);
}

/* Deletes a file. */
int unlink(const char *);
void pf_file_delete(const char *name) { unlink(name); }

/* Selects drive (0 = A:) and returns the number of drives that DOS reports in the same call. */
int pf_drive_set(int drive) { int drive_count; _dos_setdrive(drive, (unsigned *)&drive_count); return drive_count; }

#include <dos.h>
#include <direct.h>
#include <ctype.h>
extern char g_cwd_saved[];
/* Returns the current drive (1 = A:). */
unsigned pf_drive_get(void) { unsigned drive; _dos_getdrive(&drive); return drive; }

/* Returns the number of logical drives (re-selects the current drive to obtain the count from DOS). */
unsigned pf_drive_count(void) { unsigned drive_count, drive; _dos_getdrive(&drive); _dos_setdrive(drive, &drive_count); return drive_count; }

/* Remembers the current directory (up to 0x50 characters) in g_cwd_saved. */
void pf_cwd_save(void) { getcwd(g_cwd_saved, 0x50); }

/* Changes to the drive and directory in path ("X:dir"; the drive part is optional).  If the drive cannot be selected
   returns -1 and changes nothing; if the chdir fails the original drive is selected again.  Returns the chdir result
   (0 = success). */
int pf_chdir(signed char *path)
{
    unsigned saved_drive;
    unsigned count_restore, now_drive, count_select, start_drive;
    unsigned new_drive;
    int result;
    _dos_getdrive(&start_drive);
    saved_drive = start_drive;     /* STANDIN: copy of the start drive through a second variable */
    if (path[1] == ':') {
        new_drive = toupper(path[0]) - 'A';
        _dos_setdrive(new_drive, &count_select);
        _dos_getdrive(&now_drive);
        if (now_drive != new_drive) return -1;
        path += 2;
    }
    result = chdir((char *)path);
    if (result == -1) _dos_setdrive(saved_drive, &count_restore);
    return result;
}

/* Creates a directory; returns 0 on success. */
int pf_dir_make(char *path) { return mkdir(path); }
