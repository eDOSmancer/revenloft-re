/* @modular CODE1 */
extern struct find_t g_find_record;
/* @fragment CODE1:m161c0:2 */
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "c1pfdos.h"
#include "c1res.h"
/* Platform layer of the title / character creation program: thin wrappers over DOS and the C library
   for printing, file access (open / read / write / seek / find / delete), drives and directories, and the
   BIOS tick counter. Main entry points: pf_file_open_read, pf_file_read, pf_file_seek_entry,
   pf_file_size, pf_dos_print, pf_chdir. */
#include "pfcodes.h"
#include "vmode.h"
#define g_vmode_rows (g_vmode.rows)
#include <dos.h>
#include <io.h>
#include <direct.h>
#include <ctype.h>
#include "pf_open.h"
#include "vram.h"
/* Returns the BIOS timer tick count (doubleword at 0040:006C, 18.2 ticks per second). */
int pf_boot_ticks(void) { return BIOS_INT(0x6c); }
/* @fragment CODE2:m411e0:1 */
#include "c2pf.h"
#include "c2pfdos.h"
/* Platform layer: DOS file, directory and drive services (thin wrappers over the C library), the BIOS tick counter
   and the DOS console print.  Entry points: pf_file_open_read / pf_file_open_rw / pf_file_create / pf_file_read /
   pf_file_write / pf_file_seek / pf_file_close, pf_find_first / pf_find_next, pf_chdir and the drive functions.
   The argument order of pf_file_read / write / seek differs from the C library (the handle comes last). */

#include "pfcodes.h"
#include <io.h>          /* access, open, creat, close, read, write, lseek, unlink (lane 4.X1: no own declarations) */
#include "pf_open.h"     /* the open() / creat() modes */
#include "vram.h"        /* the BIOS data area (the host build: its model) */

/* Returns the BIOS timer tick count (18.2 Hz, doubleword at 0040:006C) read directly from low memory. */
int pf_boot_ticks(void) { return BIOS_VINT(0x6c); }
/* @fragment CODE1:m161c0:3 */

/* Prints the string `str` through DOS (INT 21h fn 9). Any '$' inside it is changed to '*' (permanently,
   in the caller's string); the string is terminated with '$' for the call and with 0 again afterwards. */
/* inline-pragma: mov ah, 9; int 21h (the string in edx) */
void dos_print(char *str);
#pragma aux dos_print = "mov ah, 9" "int 21h" parm [edx] modify [eax];
void pf_dos_print(char *str)
{
    char *end;
    end = str;
    while (*end) { if (*end == '$') *end = '*'; end++; }
    *end = '$';
    dos_print(str);
    *end = 0;
}
/* @fragment CODE2:m411e0:2 */

/* inline-pragma: mov ah, 9; int 21h (the string in edx) */
void dos_print(char *str);
#pragma aux dos_print = "mov ah, 9" "int 21h" parm [edx] modify [eax];
/* Prints the zero-terminated string s on the console through DOS function 09h (which needs a '$' terminator): a '$'
   inside the string is changed to '*' (in place, permanently), the terminator is written over the final zero for the
   call and the zero is restored afterwards. */
void pf_dos_print(char *str)
{
    char *end;
    end = str;
    while (*end) { if (*end == '$') *end = '*'; end++; }
    *end = '$';
    dos_print(str);
    *end = 0;
}
/* @fragment CODE1:m161c0:5 */

/* Starts a directory search for the pattern `pattern` (a string address) with the DOS attribute mask
   `attrib` (_dos_findfirst). Returns the name of the first match (in g_find_record), or 0 if none. */
char *pf_find_first(const char *pattern, unsigned short attrib) { if (_dos_findfirst(pattern, attrib, &g_find_record)) return 0; return g_find_record.name; }
/* @fragment CODE2:m411e0:4 */

#include <dos.h>
/* Starts a directory search for path (wildcards allowed) with the DOS attribute mask attr; returns the name of the
   first match (kept in the shared find buffer) or 0 when there is none. */
char *pf_find_first(const char *path, unsigned short attr)
{
    if (_dos_findfirst(path, attr, &g_dos_find_buf)) return 0;
    return g_dos_find_buf.name;
}
/* @fragment CODE1:m161c0:6 */

/* Continues the directory search started by pf_find_first. Returns the next name, or 0 at the end. */
char *pf_find_next(void) { if (_dos_findnext(&g_find_record)) return 0; return g_find_record.name; }
/* @fragment CODE2:m411e0:5 */

/* Continues the search started by pf_find_first; returns the next name or 0. */
char *pf_find_next(void)
{
    if (_dos_findnext(&g_dos_find_buf)) return 0;
    return g_dos_find_buf.name;
}
/* @fragment CODE1:m161c0:7 */

/* Returns the DOS attribute byte of the file found last. */
unsigned char pf_find_attr(void) { return g_find_record.attrib; }
/* @fragment CODE2:m411e0:6 */

/* Returns the DOS attribute byte of the file found last. */
unsigned char pf_find_attr(void)
{
    return g_dos_find_buf.attrib;
}
/* @fragment CODE1:m161c0:8 */

/* Returns the size in bytes of the file `path`, or -1 if it does not exist. */
long pf_file_size(const char *path) { if (!_dos_findfirst(path, 0, &g_find_record)) return g_find_record.size; return -1; }
/* @fragment CODE2:m411e0:7 */

/* Returns the size in bytes of the file path, or -1 if it does not exist (uses, and so overwrites, the find buffer). */
long pf_file_size(const char *path)
{
    if (_dos_findfirst(path, 0, &g_dos_find_buf) == 0) return g_dos_find_buf.size;
    return -1;
}
/* @fragment CODE1:m161c0:19 */

/* Selects the current drive `drive` (1 = A:) through DOS and returns the number of drives (as reported
   by _dos_setdrive). */
int pf_drive_set(int drive) { unsigned drives; _dos_setdrive(drive, &drives); return drives; }
/* @fragment CODE2:m411e0:18 */

/* Selects drive (0 = A:) and returns the number of drives that DOS reports in the same call. */
int pf_drive_set(int drive) { unsigned drive_count; _dos_setdrive(drive, &drive_count); return drive_count; }
/* @fragment CODE1:m161c0:20 */

/* Returns the current drive (1 = A:). */
unsigned pf_drive_get(void) { unsigned drive; _dos_getdrive(&drive); return drive; }
/* @fragment CODE2:m411e0:19 */

#include <dos.h>
#include <direct.h>
#include <ctype.h>
/* Returns the current drive (1 = A:). */
unsigned pf_drive_get(void) { unsigned drive; _dos_getdrive(&drive); return drive; }
/* @fragment CODE1:m161c0:21 */

/* Re-selects the current drive and returns the number of drives DOS reports in that call (no caller uses it). */
unsigned pf_drive_count(void) { return pf_drive_set(pf_drive_get()); }
/* @fragment CODE2:m411e0:20 */

/* Returns the number of logical drives (re-selects the current drive to obtain the count from DOS). */
unsigned pf_drive_count(void) { unsigned drive_count, drive; _dos_getdrive(&drive); _dos_setdrive(drive, &drive_count); return drive_count; }
/* @fragment CODE1:m161c0:22 */

/* Saves the current directory of the current drive in g_cwd (at most 0x50 characters). */
void pf_cwd_save(void) { getcwd(g_cwd, 0x50); }
/* @fragment CODE2:m411e0:21 */

/* Remembers the current directory (up to 0x50 characters) in g_cwd_saved. */
void pf_cwd_save(void) { getcwd(g_cwd_saved, 0x50); }
/* @fragment CODE1:m161c0:23 */

/* Changes to the drive and directory `path` ("X:dir" or just "dir"). If a drive letter is given and
   cannot be selected returns -1; if the directory change fails the previous drive is selected again.
   Returns 0 on success, -1 on failure.
   NOTE (original behaviour): the drive letter is converted to 0 = A: but _dos_setdrive / _dos_getdrive
   count from 1 = A:, so the drive check looks suspicious (a drive change to X: selects the next drive). */
int pf_chdir(signed char *path) { int drive, cur, result; cur = pf_drive_get(); if (path[1] == ':') { drive = toupper(path[0]) - 'A'; pf_drive_set(drive); if (pf_drive_get() != drive) return -1; path += 2; } result = chdir((char *)path); if (result == -1) pf_drive_set(cur); return result; }
/* @fragment CODE2:m411e0:22 */

/* Changes to the drive and directory in path ("X:dir"; the drive part is optional).  If the drive cannot be selected
   returns -1 and changes nothing; if the chdir fails the original drive is selected again.  Returns the chdir result
   (0 = success). */
int pf_chdir(signed char *path)
{
    unsigned count_restore, now_drive, count_select, start_drive;
    unsigned new_drive;
    int result;
    _dos_getdrive(&start_drive);
    if (path[1] == ':') {
        new_drive = toupper(path[0]) - 'A';
        _dos_setdrive(new_drive, &count_select);
        _dos_getdrive(&now_drive);
        if (now_drive != new_drive) return -1;
        path += 2;
    }
    result = chdir((char *)path);
    if (result == -1) _dos_setdrive(start_drive, &count_restore);
    return result;
}
/* @fragment CODE1:m161c0:24 */

/* Creates the directory `path`. */
int pf_dir_make(const char *path) { return mkdir(path); }
/* @fragment CODE2:m411e0:23 */

/* Creates a directory; returns 0 on success. */
int pf_dir_make(const char *path) { return mkdir(path); }
/* @fragment CODE1:m161c0:25 */

