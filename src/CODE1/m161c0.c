/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
char B0003892f_eu[89];
struct find_t B00038904_eu;
/* BSS end */
/* Module: pf_boot_ticks, pf_dos_print, pf_file_exists, pf_find_first, pf_find_next, pf_find_attr, pf_file_size, pf_file_open_read, pf_file_open_rw, pf_file_create, pf_file_close, pf_file_read, pf_file_write, pf_file_seek, pf_file_seek_entry, pf_file_delete, pf_drive_set, pf_drive_get, pf_drive_count, pf_cwd_save, pf_chdir, pf_dir_make */
#include "vmode.h"
#define g_vmode_cols (g_vmode.w)
#include <dos.h>
#include <io.h>
#include <direct.h>
#include <ctype.h>
/* ---- from build/var/mod/parts/p161c0.c */
extern unsigned char g_irq_installed, g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
extern void pf_video_scroll_cols(int), sys_poll_quit(void), FUN_0001da6c(int);
/* pf_boot_ticks @ 000161c0: BIOS timer tick count (0x46c) */
int pf_boot_ticks(void) { return *(int *)0x46c; }

/* ---- from build/var/mod/parts/p161d0.c */
/* pf_dos_print @ 000161d0: print the string s through DOS (int 21h, AH=9): '$' inside it becomes '*', the string is
   terminated with '$' for the call and restored afterwards. The load of s is coded as bytes in the pragma (the
   original has the 32-bit displacement form, which the pragma assembler does not produce from "mov edx, [ebp+8]") */
void dos_print(void);
#pragma aux dos_print = 0x8b 0x95 0x08 0x00 0x00 0x00 "mov ah, 9" "int 21h" modify [eax edx];
void pf_dos_print(char *s)
{
    char *p;
    p = s;
    while (*p) { if (*p == '$') *p = '*'; p++; }
    *p = '$';
    dos_print();
    *p = 0;
}

/* ---- from build/var/mod/parts/p16200.c */
extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char B0003892f_eu[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* pf_file_exists @ 00016200 */
int pf_file_exists(int a, unsigned short b) { return access((char *)a, b) == 0; }

/* ---- from build/var/mod/parts/p16220.c */
struct SB { short size; unsigned short n; };
extern unsigned char g_kbd_held_count, g_kbd_last_move_key, g_kbd_key, g_kbd_space_flag; extern struct find_t B00038904_eu;
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_draw_line(int, int, int, int, int), pf_video_blit_shaded(int, int, int, int, int), sys_idle(void);
/* pf_find_first @ 00016220 */
char *pf_find_first(int a, unsigned short b) { if (_dos_findfirst((char *)a, b, &B00038904_eu)) return 0; return B00038904_eu.name; }

/* ---- from build/var/mod/parts/p1624c.c */
extern short *g_mouse_state; extern unsigned short **B00038988_eu;
extern void gfx_draw_picture_part_clip(int, int, int, int, int), gfx_draw_picture_part(int, int, int, int, int), pf_video_set_palette(int, int, int), pf_video_scroll_rows(int, int);
extern unsigned short **res_get(int, int);
struct SR { short size, n, w; unsigned char h, f; };
/* pf_find_next @ 0001624c */
char *pf_find_next(void) { if (_dos_findnext(&B00038904_eu)) return 0; return B00038904_eu.name; }

/* ---- from build/var/mod/parts/p16270.c */
extern unsigned char g_irq_installed, g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
extern void pf_video_scroll_cols(int), sys_poll_quit(void), FUN_0001da6c(int);
/* pf_find_attr @ 00016270 */
#define g_dos_find_attrib (B00038904_eu.attrib) /* STANDIN: the attribute byte of the find record carries a name of its own (0x38919) */
unsigned char pf_find_attr(void) { return g_dos_find_attrib; }

/* ---- from build/var/mod/parts/p1627c.c */
/* pf_file_size */

long pf_file_size(char *path) { if (!_dos_findfirst(path, 0, &B00038904_eu)) return B00038904_eu.size; return -1; }

/* ---- from build/var/mod/parts/p162a8.c */
/* pf_file_open_read */
int open(const char *, int, ...);
int pf_file_open_read(char *name) { return open(name, 0x200); }

/* ---- from build/var/mod/parts/p162c0.c */
/* pf_file_open_rw */
int open(const char *, int, ...);
int pf_file_open_rw(char *name) { return open(name, 0x202); }

/* ---- from build/var/mod/parts/p162d8.c */
/* pf_file_create */
int creat(const char *, int);
int pf_file_create(char *name) { return creat(name, 0x180); }

/* ---- from build/var/mod/parts/p162f0.c */
/* pf_file_close @ 000162f0: close file fd */
int close(int);
void pf_file_close(int fd) { close(fd); }

/* ---- from build/var/mod/parts/p16304.c */
/* pf_file_read */
int read(int, void *, unsigned);
int pf_file_read(void *buf, unsigned n, int fd) { return read(fd, buf, n); }

/* ---- from build/var/mod/parts/p16320.c */
/* pf_file_write */
extern int FUN_0001d686(int, void *, unsigned);
int pf_file_write(void *buf, unsigned n, int fd) { return write(fd, buf, n); }

/* ---- from build/var/mod/parts/p1633c.c */
/* pf_file_seek */
extern int FUN_0001d85f(int, int, int);
int pf_file_seek(int pos, int how, int fd) { return lseek(fd, pos, how); }

/* ---- from build/var/mod/parts/p16358.c */
/* pf_file_seek_entry */
extern void pf_file_seek(int, int, int), pf_file_read(void *, int, int);
void pf_file_seek_entry(int k, int f) { volatile int v; pf_file_seek(k * 4 + 4, 0, f); pf_file_read((void *)&v, 4, f); pf_file_seek(v, 0, f); }

/* ---- from build/var/mod/parts/p163a4.c */
/* pf_file_delete */
int unlink(const char *);
void pf_file_delete(char *s) { unlink(s); }

/* ---- from build/var/mod/parts/p163b8.c */
extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char B0003892f_eu[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* pf_drive_set @ 000163b8 */
int pf_drive_set(int a) { int v; _dos_setdrive(a, (unsigned *)&v); return v; }

/* ---- from build/var/mod/parts/p163d8.c */
extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char B0003892f_eu[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* pf_drive_get @ 000163d8 */
int pf_drive_get(void) { int v; _dos_getdrive((unsigned *)&v); return v; }

/* ---- from build/var/mod/parts/p163f4.c */
extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char B0003892f_eu[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* pf_drive_count @ 000163f4 */
void pf_drive_count(void) { pf_drive_set(pf_drive_get()); }

/* ---- from build/var/mod/parts/p1640c.c */
extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char B0003892f_eu[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* pf_cwd_save @ 0001640c */
void pf_cwd_save(void) { getcwd(B0003892f_eu, 0x50); }

/* ---- from build/var/mod/parts/p16424.c */
struct CB { char b[0x18]; };
extern struct CB g_gfx_rows[]; extern int g_gfx_cols;
extern void FUN_0001da18(void), FUN_0001da1a(void), pf_drive_set(int);
extern int gfx_draw_image_mono_clip(int, int, int, unsigned char *, int, struct CB *), FUN_0001da48(int, unsigned *), pf_drive_get(void), FUN_0001d991(int), FUN_0001d9a6(signed char *);
 extern char *pf_selector_base(unsigned short);
/* pf_chdir @ 00016424: change to drive and directory path ("X:dir"); restores the drive on failure */
int pf_chdir(signed char *path) { int d, cur, r; cur = pf_drive_get(); if (path[1] == ':') { d = toupper(path[0]) - 'A'; pf_drive_set(d); if (pf_drive_get() != d) return -1; path += 2; } r = chdir((char *)path); if (r == -1) pf_drive_set(cur); return r; }

/* ---- from build/var/mod/parts/p16490.c */
extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char B0003892f_eu[];  extern char *g_res_groups;
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* pf_dir_make @ 00016490 */
void pf_dir_make(int a) { mkdir((char *)a); }

