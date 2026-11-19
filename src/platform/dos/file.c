/* @modular CODE1 */
extern char g_cwd[89];
extern struct find_t g_find_record;
/* @fragment CODE1:m161c0:2 */
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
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
extern unsigned char g_irq_installed, g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
extern void FUN_0001da6c(int);
/* Returns the BIOS timer tick count (doubleword at 0040:006C, 18.2 ticks per second). */
int pf_boot_ticks(void) { return *(int *)0x46c; }
/* @fragment CODE2:m411e0:1 */
#include "farproc.h"
#include "c2pf.h"
/* Platform layer: DOS file, directory and drive services (thin wrappers over the C library), the BIOS tick counter
   and the DOS console print.  Entry points: pf_file_open_read / pf_file_open_rw / pf_file_create / pf_file_read /
   pf_file_write / pf_file_seek / pf_file_close, pf_find_first / pf_find_next, pf_chdir and the drive functions.
   The argument order of pf_file_read / write / seek differs from the C library (the handle comes last). */

/* open() mode words of the Watcom library: 0x200 = binary mode, 0x2 = read/write */
#include "pfcodes.h"
/* creat() permission word: owner read and write */

/* Returns the BIOS timer tick count (18.2 Hz, doubleword at 0040:006C) read directly from low memory. */
int pf_boot_ticks(void) { return *(volatile int *)0x46c; }
/* @fragment CODE1:m161c0:3 */

/* Prints the string `str` through DOS (INT 21h fn 9). Any '$' inside it is changed to '*' (permanently,
   in the caller's string); the string is terminated with '$' for the call and with 0 again afterwards.
   STANDIN: the load of the string address is coded as raw bytes in the pragma (the original has the 32-bit
   displacement form, which the pragma assembler does not produce from "mov edx, [ebp+8]"). */
void dos_print(void);
#pragma aux dos_print = 0x8b 0x95 0x08 0x00 0x00 0x00 "mov ah, 9" "int 21h" modify [eax edx];
void pf_dos_print(char *str)
{
    char *end;
    end = str;
    while (*end) { if (*end == '$') *end = '*'; end++; }
    *end = '$';
    dos_print();
    *end = 0;
}
/* @fragment CODE2:m411e0:2 */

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
/* @fragment CODE1:m161c0:4 */

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Returns 1 if the file `path` (a string address) can be accessed with `mode` (C library access()), else 0. */
int pf_file_exists(int path, unsigned short mode) { return access((char *)path, mode) == 0; }
/* @fragment CODE2:m411e0:3 */

/* Returns 1 if the file path can be accessed with the access() mode word, else 0. */
int access(const char *, int);
int pf_file_exists(const char *path, unsigned short mode) { return access(path, mode) == 0; }
/* @fragment CODE1:m161c0:5 */

struct SB { short size; unsigned short n; };
extern unsigned char g_kbd_held_count, g_kbd_last_move_key, g_kbd_key, g_kbd_space_flag; extern struct find_t g_find_record;
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_blit_shaded(int, int, int, int, int);
/* Starts a directory search for the pattern `pattern` (a string address) with the DOS attribute mask
   `attrib` (_dos_findfirst). Returns the name of the first match (in g_find_record), or 0 if none. */
char *pf_find_first(int pattern, unsigned short attrib) { if (_dos_findfirst((char *)pattern, attrib, &g_find_record)) return 0; return g_find_record.name; }
/* @fragment CODE2:m411e0:4 */

#include <dos.h>
extern struct find_t g_dos_find_buf;
/* Starts a directory search for path (wildcards allowed) with the DOS attribute mask attr; returns the name of the
   first match (kept in the shared find buffer) or 0 when there is none. */
char *pf_find_first(char *path, unsigned short attr)
{
    if (_dos_findfirst(path, attr, &g_dos_find_buf)) return 0;
    return g_dos_find_buf.name;
}
/* @fragment CODE1:m161c0:6 */

extern short *g_mouse_state; extern unsigned short **g_text_font;
extern void gfx_draw_picture_part_clip(int, int, int, int, int), gfx_draw_picture_part(int, int, int, int, int), pf_video_set_palette(int, int, int);
extern unsigned short **res_get(int, int);
struct SR { short size, n, w; unsigned char h, f; };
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

extern unsigned char g_irq_installed, g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
extern void FUN_0001da6c(int);
/* Returns the DOS attribute byte of the file found last. */
#define g_dos_find_attrib (g_find_record.attrib) /* STANDIN: the attribute byte of the find record carries a name of its own in the original image */
unsigned char pf_find_attr(void) { return g_dos_find_attrib; }
/* @fragment CODE2:m411e0:6 */

/* Returns the DOS attribute byte of the file found last. */
char pf_find_attr(void)
{
    return g_dos_find_buf.attrib;
}
/* @fragment CODE1:m161c0:8 */

/* Returns the size in bytes of the file `path`, or -1 if it does not exist. */
long pf_file_size(char *path) { if (!_dos_findfirst(path, 0, &g_find_record)) return g_find_record.size; return -1; }
/* @fragment CODE2:m411e0:7 */

/* Returns the size in bytes of the file path, or -1 if it does not exist (uses, and so overwrites, the find buffer). */
long pf_file_size(const char *path)
{
    if (_dos_findfirst(path, 0, &g_dos_find_buf) == 0) return g_dos_find_buf.size;
    return -1;
}
/* @fragment CODE1:m161c0:9 */

/* Opens the file `name` for binary reading. Returns the handle, or -1 on failure. */
int open(const char *, int, ...);
int pf_file_open_read(char *name) { return open(name, OPEN_READ_BINARY); }
/* @fragment CODE2:m411e0:8 */

/* Opens an existing file for reading in binary mode; returns the handle or -1. */
int open(const char *, int, ...);
int pf_file_open_read(const char *name) { return open(name, OPEN_READ_BINARY); }
/* @fragment CODE1:m161c0:10 */

/* Opens the file `name` for binary reading and writing. Returns the handle, or -1 on failure. */
int open(const char *, int, ...);
int pf_file_open_rw(char *name) { return open(name, OPEN_RDWR_BINARY); }
/* @fragment CODE2:m411e0:9 */

/* Opens an existing file for reading and writing in binary mode; returns the handle or -1. */
int open(const char *, int, ...);
int pf_file_open_rw(const char *name) { return open(name, OPEN_RDWR_BINARY); }
/* @fragment CODE1:m161c0:11 */

/* Creates (or truncates) the file `name` with read / write permission. Returns the handle, or -1. */
int creat(const char *, int);
int pf_file_create(char *name) { return creat(name, CREATE_PERMISSIONS); }
/* @fragment CODE2:m411e0:10 */

/* Creates (or truncates) a file with owner read/write permission; returns the handle or -1. */
int creat(const char *, int);
int pf_file_create(const char *name) { return creat(name, CREATE_PERMISSIONS); }
/* @fragment CODE1:m161c0:12 */

/* Closes the file handle `fd`. */
int close(int);
/* @fragment CODE2:m411e0:11 */

/* Closes a file handle. */
int close(int);
/* @fragment CODE1:m161c0:13 CODE2:m411e0:12 */
void pf_file_close(int fd) { close(fd); }
/* @fragment CODE1:m161c0:14 */

/* Reads `count` bytes from the file `fd` into `buf`. Returns the number of bytes read (-1 on error). */
int read(int, void *, unsigned);
int pf_file_read(void *buf, unsigned count, int fd) { return read(fd, buf, count); }
/* @fragment CODE2:m411e0:13 */

/* File I/O wrappers: the arguments are in the order (buffer, length, handle) instead of the library's
   (handle, buffer, length).  pf_file_read and pf_file_write return the byte count transferred. */
int read(int, void *, unsigned); int write(int, const void *, unsigned); long lseek(int, long, int);
int pf_file_read(void *buf, unsigned len, int fd) { return read(fd, buf, len); }
/* @fragment CODE1:m161c0:15 */

/* Writes `count` bytes from `buf` to the file `fd`. Returns the number of bytes written (-1 on error). */
extern int FUN_0001d686(int, void *, unsigned);
int pf_file_write(void *buf, unsigned count, int fd) { return write(fd, buf, count); }
/* @fragment CODE2:m411e0:14 */

int pf_file_write(const void *buf, unsigned len, int fd) { return write(fd, buf, len); }
/* @fragment CODE1:m161c0:16 */

/* Moves the file position of `fd` to `pos`, relative to `whence` (0 start, 1 current, 2 end).
   Returns the new position. */
extern int FUN_0001d85f(int, int, int);
int pf_file_seek(int pos, int whence, int fd) { return lseek(fd, pos, whence); }
/* @fragment CODE2:m411e0:15 */

/* Moves the file position of fd by offset relative to whence (0 = start, 1 = current, 2 = end); returns the new
   position.  Argument order (offset, whence, handle). */
long pf_file_seek(long offset, int whence, int fd) { return lseek(fd, offset, whence); }
/* @fragment CODE1:m161c0:17 */

/* Positions the file `fd` at entry `index` of an offset table: the file starts with a count word, followed
   by one 4-byte offset per entry; the offset at 4 + index * 4 is read and the file is moved to it. */
extern void pf_file_seek(int, int, int), pf_file_read(void *, int, int);
void pf_file_seek_entry(int index, int fd) { volatile int offset; pf_file_seek(index * 4 + 4, 0, fd); pf_file_read((void *)&offset, 4, fd); pf_file_seek(offset, 0, fd); }
/* @fragment CODE2:m411e0:16 */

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
/* @fragment CODE1:m161c0:18 */

/* Deletes the file `path`. */
int unlink(const char *);
void pf_file_delete(char *path) { unlink(path); }
/* @fragment CODE2:m411e0:17 */

/* Deletes a file. */
int unlink(const char *);
void pf_file_delete(const char *name) { unlink(name); }
/* @fragment CODE1:m161c0:19 */

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Selects the current drive `drive` (1 = A:) through DOS and returns the number of drives (as reported
   by _dos_setdrive). */
int pf_drive_set(int drive) { int drives; _dos_setdrive(drive, (unsigned *)&drives); return drives; }
/* @fragment CODE2:m411e0:18 */

/* Selects drive (0 = A:) and returns the number of drives that DOS reports in the same call. */
int pf_drive_set(int drive) { int drive_count; _dos_setdrive(drive, (unsigned *)&drive_count); return drive_count; }
/* @fragment CODE1:m161c0:20 */

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Returns the current drive (1 = A:). */
int pf_drive_get(void) { int drive; _dos_getdrive((unsigned *)&drive); return drive; }
/* @fragment CODE2:m411e0:19 */

#include <dos.h>
#include <direct.h>
#include <ctype.h>
extern char g_cwd_saved[];
/* Returns the current drive (1 = A:). */
unsigned pf_drive_get(void) { unsigned drive; _dos_getdrive(&drive); return drive; }
/* @fragment CODE1:m161c0:21 */

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Re-selects the current drive; the DOS call has the side effect of establishing the number of drives
   (the result is dropped; no caller uses it). */
void pf_drive_count(void) { pf_drive_set(pf_drive_get()); }
/* @fragment CODE2:m411e0:20 */

/* Returns the number of logical drives (re-selects the current drive to obtain the count from DOS). */
unsigned pf_drive_count(void) { unsigned drive_count, drive; _dos_getdrive(&drive); _dos_setdrive(drive, &drive_count); return drive_count; }
/* @fragment CODE1:m161c0:22 */

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Saves the current directory of the current drive in g_cwd (at most 0x50 characters). */
void pf_cwd_save(void) { getcwd(g_cwd, 0x50); }
/* @fragment CODE2:m411e0:21 */

/* Remembers the current directory (up to 0x50 characters) in g_cwd_saved. */
void pf_cwd_save(void) { getcwd(g_cwd_saved, 0x50); }
/* @fragment CODE1:m161c0:23 */

struct gfx_row_rec { char b[0x18]; };
extern struct gfx_row_rec g_clip_rec_stack[]; extern int g_clip_rec_depth;
extern void FUN_0001da18(void), FUN_0001da1a(void), pf_drive_set(int);
extern int gfx_draw_image_mono_clip(int, int, int, unsigned char *, int, struct gfx_row_rec *), FUN_0001da48(int, unsigned *), FUN_0001d991(int), FUN_0001d9a6(signed char *);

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
/* @fragment CODE1:m161c0:24 */

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Creates the directory `path` (a string address). */
void pf_dir_make(int path) { mkdir((char *)path); }
/* @fragment CODE2:m411e0:23 */

/* Creates a directory; returns 0 on success. */
int pf_dir_make(char *path) { return mkdir(path); }
/* @fragment CODE1:m161c0:25 */

