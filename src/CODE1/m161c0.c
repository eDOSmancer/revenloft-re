/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
char g_cwd[89];
struct find_t g_find_record;
/* BSS end */
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "c1res.h"
/* Platform layer of the title / character creation program: thin wrappers over DOS and the C library
   for printing, file access (open / read / write / seek / find / delete), drives and directories, and the
   BIOS tick counter. Main entry points: pf_file_open_read, pf_file_read, pf_file_seek_entry,
   pf_file_size, pf_dos_print, pf_chdir. */
#define OPEN_BINARY 0x200 /* open() mode: binary, read only */
#define OPEN_BINARY_RDWR 0x202 /* open() mode: binary, read and write */
#define CREATE_MODE_RW 0x180 /* creat() permissions: read and write */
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

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Returns 1 if the file `path` (a string address) can be accessed with `mode` (C library access()), else 0. */
int pf_file_exists(int path, unsigned short mode) { return access((char *)path, mode) == 0; }

struct SB { short size; unsigned short n; };
extern unsigned char g_kbd_held_count, g_kbd_last_move_key, g_kbd_key, g_kbd_space_flag; extern struct find_t g_find_record;
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_blit_shaded(int, int, int, int, int);
/* Starts a directory search for the pattern `pattern` (a string address) with the DOS attribute mask
   `attrib` (_dos_findfirst). Returns the name of the first match (in g_find_record), or 0 if none. */
char *pf_find_first(int pattern, unsigned short attrib) { if (_dos_findfirst((char *)pattern, attrib, &g_find_record)) return 0; return g_find_record.name; }

extern short *g_mouse_state; extern unsigned short **g_text_font;
extern void gfx_draw_picture_part_clip(int, int, int, int, int), gfx_draw_picture_part(int, int, int, int, int), pf_video_set_palette(int, int, int);
extern unsigned short **res_get(int, int);
struct SR { short size, n, w; unsigned char h, f; };
/* Continues the directory search started by pf_find_first. Returns the next name, or 0 at the end. */
char *pf_find_next(void) { if (_dos_findnext(&g_find_record)) return 0; return g_find_record.name; }

extern unsigned char g_irq_installed, g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
extern void FUN_0001da6c(int);
/* Returns the DOS attribute byte of the file found last. */
#define g_dos_find_attrib (g_find_record.attrib) /* STANDIN: the attribute byte of the find record carries a name of its own in the original image */
unsigned char pf_find_attr(void) { return g_dos_find_attrib; }

/* Returns the size in bytes of the file `path`, or -1 if it does not exist. */
long pf_file_size(char *path) { if (!_dos_findfirst(path, 0, &g_find_record)) return g_find_record.size; return -1; }

/* Opens the file `name` for binary reading. Returns the handle, or -1 on failure. */
int open(const char *, int, ...);
int pf_file_open_read(char *name) { return open(name, OPEN_BINARY); }

/* Opens the file `name` for binary reading and writing. Returns the handle, or -1 on failure. */
int open(const char *, int, ...);
int pf_file_open_rw(char *name) { return open(name, OPEN_BINARY_RDWR); }

/* Creates (or truncates) the file `name` with read / write permission. Returns the handle, or -1. */
int creat(const char *, int);
int pf_file_create(char *name) { return creat(name, CREATE_MODE_RW); }

/* Closes the file handle `fd`. */
int close(int);
void pf_file_close(int fd) { close(fd); }

/* Reads `count` bytes from the file `fd` into `buf`. Returns the number of bytes read (-1 on error). */
int read(int, void *, unsigned);
int pf_file_read(void *buf, unsigned count, int fd) { return read(fd, buf, count); }

/* Writes `count` bytes from `buf` to the file `fd`. Returns the number of bytes written (-1 on error). */
extern int FUN_0001d686(int, void *, unsigned);
int pf_file_write(void *buf, unsigned count, int fd) { return write(fd, buf, count); }

/* Moves the file position of `fd` to `pos`, relative to `whence` (0 start, 1 current, 2 end).
   Returns the new position. */
extern int FUN_0001d85f(int, int, int);
int pf_file_seek(int pos, int whence, int fd) { return lseek(fd, pos, whence); }

/* Positions the file `fd` at entry `index` of an offset table: the file starts with a count word, followed
   by one 4-byte offset per entry; the offset at 4 + index * 4 is read and the file is moved to it. */
extern void pf_file_seek(int, int, int), pf_file_read(void *, int, int);
void pf_file_seek_entry(int index, int fd) { volatile int offset; pf_file_seek(index * 4 + 4, 0, fd); pf_file_read((void *)&offset, 4, fd); pf_file_seek(offset, 0, fd); }

/* Deletes the file `path`. */
int unlink(const char *);
void pf_file_delete(char *path) { unlink(path); }

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Selects the current drive `drive` (1 = A:) through DOS and returns the number of drives (as reported
   by _dos_setdrive). */
int pf_drive_set(int drive) { int drives; _dos_setdrive(drive, (unsigned *)&drives); return drives; }

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Returns the current drive (1 = A:). */
int pf_drive_get(void) { int drive; _dos_getdrive((unsigned *)&drive); return drive; }

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Re-selects the current drive; the DOS call has the side effect of establishing the number of drives
   (the result is dropped; no caller uses it). */
void pf_drive_count(void) { pf_drive_set(pf_drive_get()); }

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Saves the current directory of the current drive in g_cwd (at most 0x50 characters). */
void pf_cwd_save(void) { getcwd(g_cwd, 0x50); }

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

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Creates the directory `path` (a string address). */
void pf_dir_make(int path) { mkdir((char *)path); }

