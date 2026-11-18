/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
char B000389f6_eu[34];
unsigned char B000389ec_eu[10];
int B000389e8_eu;
/* BSS end */
/* Module: mouse_present, mouse_is_swift, mouse_button_count, gfx_draw_frame, gfx_remap_picture, gfx_draw_picture_part_clip, gfx_draw_picture_clip, gfx_draw_picture_part, gfx_draw_picture, gfx_draw_resource_picture, gfx_mirror_picture, gfx_flip_picture, pagestack_push, pagestack_pop, sys_frame_mark, sys_wait_ticks, sys_beep, str_int_to_dec, str_long_to_dec, math_sign, res_set_load_hook, sys_set_idle_hook, sys_idle, res_read_info, res_open_files, res_release_all, res_stamp_loaded, res_close_files, res_loaded_count, res_read_entry, res_group_file, res_group_count, res_load, res_release, res_evict_lru, res_lock, res_unlock, res_unlock_all_but_font, res_reload_ui_font, res_get, sys_critical_error_handler, sys_init, ui_set_msgbox_style, sys_shutdown_devices, sys_exit, sys_shutdown, sys_fatal, ui_msgbox, sys_quit_disable, sys_quit_enable, sys_quit_enabled, sys_poll_quit, sys_request_quit */
#include "vmode.h"
#define DAT_000323d4 (VID_000323d4.mode)   /* the object itself is the record */
#define DAT_000323d6 (VID_000323d4.f6)
#define DAT_000323d7 (VID_000323d4.w)
#define DAT_000323df (VID_000323d4.fdf)
#define DAT_000323e5 (VID_000323d4.fe5)
#define DAT_000323e6 (VID_000323d4.fe6)
#define DAT_000323eb (VID_000323d4.feb)
#define DAT_00032400 (VID_000323d4.f400)
#include <i86.h>
#include <stdlib.h>
/* ---- from build/var/mod/parts/p184d0.c */
/* mouse_present */
extern short *DAT_00032a9c;
int mouse_present(void) { return *DAT_00032a9c; }

/* ---- from build/var/mod/parts/p184e0.c */
/* mouse_is_swift */
extern short *DAT_00032a9c;
int mouse_is_swift(void) { return DAT_00032a9c[2] == 1; }

/* ---- from build/var/mod/parts/p184f8.c */
extern short *DAT_00032a9c; extern unsigned short **B00038988_eu; extern char B00038904_eu[], DAT_00038922[];
extern void pf_video_set_palette(int, int, int), pf_video_scroll_rows(int, int);
extern int FUN_0001d2ad(char *);
struct SR { short size, n, w; unsigned char h, f; };
/* mouse_button_count @ 000184f8 */
int mouse_button_count(void) { if (*DAT_00032a9c) return DAT_00032a9c[1]; return 0; }

/* ---- from build/var/mod/parts/p18514.c */
#define SR T3_SR
struct SR { short size, n, w; unsigned char hb, flag; unsigned char data[1]; };
#include "records.h"
extern struct PC B000367f8_eu[4];
extern int DAT_000304cc, DAT_000304d0; 
extern void chargen_setup_screen(int, int, int, int, int, int, int, int, int, int, int, int, int), chargen_pick_card_anim(int, int, int, int), gfx_get_block(void *, int, int, int, int), gfx_vline(int, int, int, int), gfx_hline(int, int, int, int);
extern unsigned chargen_wait_choice(void);
/* gfx_draw_frame @ 00018514: outline of a w x h box at (x, y) in colour col */
void gfx_draw_frame(int x, int y, int w, int h, unsigned char col) { gfx_vline(x, y, h, col); if (w > 2) gfx_hline(x + 1, y, w - 2, col); if (w > 1) gfx_vline(x + w - 1, y, h, col); if (w > 2 && h > 1) gfx_hline(x + 1, y + h - 1, w - 2, col); }

#undef SR
/* ---- from build/var/mod/parts/p185a8.c */
struct SB { short size; unsigned short n; };
extern unsigned char DAT_00032930, DAT_00032919, DAT_0003291a, DAT_0003291c; extern char B00038904_eu[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_draw_line(int, int, int, int, int), pf_video_blit_shaded(int, int, int, int, int), sys_idle(void);
extern int FUN_0001d280(int, int, char *);
/* gfx_remap_picture @ 000185a8 */
void gfx_remap_picture(int a, struct SB *r) { int i; for (i = 0; i < r->n; i++) gfx_remap_sprite(i, a, r); }

/* ---- from build/var/mod/parts/p185d4.c */
/* gfx_draw_picture_part_clip @ 000185d4: draw frames first .. first+n-1 of strip img side by side from (x, y); n = -1 draws them all */
extern void gfx_draw_image_clipped(int, int, int, unsigned short *);
void gfx_draw_picture_part_clip(int x, int y, int first, int n, unsigned short *img)
{
    int k, w;
    if (n == -1) n = img[1];
    else n += first;
    k = first;
    w = img[2];
    for (; k < n; k++, x += w) gfx_draw_image_clipped(k, x, y, img);
}

/* ---- from build/var/mod/parts/p1862c.c */
#define SR T6_SR
extern short *DAT_00032a9c; extern unsigned short **B00038988_eu; extern char B00038904_eu[], DAT_00038922[];
extern void pf_video_set_palette(int, int, int), pf_video_scroll_rows(int, int);
extern int FUN_0001d2ad(char *);
struct SR { short size, n, w; unsigned char h, f; };
/* gfx_draw_picture_clip @ 0001862c */
void gfx_draw_picture_clip(int a, int b, int c) { gfx_draw_picture_part_clip(a, b, 0, -1, c); }

#undef SR
/* ---- from build/var/mod/parts/p1864c.c */
/* gfx_draw_picture_part */
extern void gfx_draw_image(int, int, int, int);
void gfx_draw_picture_part(int x, int y, int from, int to, unsigned short *img) { int k, w; if (to == -1) to = img[1]; else to += from; for (k = from, w = img[2]; k < to; k++, x += w) gfx_draw_image(k, x, y, (int)img); }

/* ---- from build/var/mod/parts/p186a4.c */
#define SR T8_SR
extern short *DAT_00032a9c; extern unsigned short **B00038988_eu; extern char B00038904_eu[], DAT_00038922[];
extern void pf_video_set_palette(int, int, int), pf_video_scroll_rows(int, int);
extern int FUN_0001d2ad(char *);
struct SR { short size, n, w; unsigned char h, f; };
/* gfx_draw_picture @ 000186a4 */
void gfx_draw_picture(int a, int b, int c) { gfx_draw_picture_part(a, b, 0, -1, c); }

#undef SR
/* ---- from build/var/mod/parts/p186c4.c */
/* gfx_draw_resource_picture */
 
void gfx_draw_resource_picture(int a, int b, int c, int d) { gfx_draw_picture_part(a, b, 0, -1, res_get(c, d)); }

/* ---- from build/var/mod/parts/p186f0.c */
#define SB T10_SB
struct SB { short size; unsigned short n; };
extern unsigned char DAT_00032930, DAT_00032919, DAT_0003291a, DAT_0003291c; extern char B00038904_eu[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_draw_line(int, int, int, int, int), pf_video_blit_shaded(int, int, int, int, int), sys_idle(void);
extern int FUN_0001d280(int, int, char *);
/* gfx_mirror_picture @ 000186f0 */
void gfx_mirror_picture(struct SB *r) { int i; for (i = 0; i < r->n; i++) gfx_mirror_sprite(i, r); }

#undef SB
/* ---- from build/var/mod/parts/p18718.c */
#define SB T11_SB
struct SB { short size; unsigned short n; };
extern unsigned char DAT_00032930, DAT_00032919, DAT_0003291a, DAT_0003291c; extern char B00038904_eu[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_draw_line(int, int, int, int, int), pf_video_blit_shaded(int, int, int, int, int), sys_idle(void);
extern int FUN_0001d280(int, int, char *);
/* gfx_flip_picture @ 00018718 */
void gfx_flip_picture(struct SB *r) { int i; for (i = 0; i < r->n; i++) gfx_flip_sprite(i, r); }

#undef SB
/* ---- from build/var/mod/parts/p18740.c */
/* pagestack_push */
extern void sys_fatal(char *), gfx_set_draw_page(int); extern unsigned char DAT_00032b20, B000389ec_eu[];
void pagestack_push(unsigned char c) { if (DAT_00032b20 == 10) sys_fatal("Page Stack Overflow"); B000389ec_eu[DAT_00032b20++] = DAT_000323e5; gfx_set_draw_page(c); }

/* ---- from build/var/mod/parts/p18788.c */
/* pagestack_pop */
extern void sys_fatal(char *), gfx_set_draw_page(int); extern unsigned char DAT_00032b20, B000389ec_eu[];
void pagestack_pop(void) { if (!DAT_00032b20) sys_fatal("Page Stack Underflow"); DAT_00032b20--; gfx_set_draw_page(B000389ec_eu[DAT_00032b20]); }

/* ---- from build/var/mod/parts/p187c4.c */
/* sys_frame_mark */
extern unsigned pf_ticks(void); extern int B000389e8_eu;
void sys_frame_mark(void) { B000389e8_eu = pf_ticks(); }

/* ---- from build/var/mod/parts/p187d8.c */
/* sys_wait_ticks: wait up to t ticks (from the pending deadline base B000389e8_eu, else now) for a mouse click (f & 1), a key (f & 2) or nothing (f & 4); returns the event code */
extern void sys_poll_quit(void); extern int pf_key_pending(void), pf_key_get(void), mouse_present(void); extern short *mouse_read_status(void);

int sys_wait_ticks(int t, int f) { unsigned end; short *p; int k; if (((unsigned)B000389e8_eu)) end = ((unsigned)B000389e8_eu) + t; else end = t + pf_ticks(); if (f & 4) f &= ~4; do { sys_poll_quit(); if ((f & 1) && pf_key_pending()) { (*(unsigned *)&B000389e8_eu) = 0; return pf_key_get(); } if ((f & 2) && mouse_present() && *(p = mouse_read_status())) { k = *p; while (*mouse_read_status()) ; (*(unsigned *)&B000389e8_eu) = 0; return k + 0x1f8; } if (f & 4) { (*(unsigned *)&B000389e8_eu) = 0; return 0x1f0; } } while (pf_ticks() < end); (*(unsigned *)&B000389e8_eu) = 0; return 0; }

/* ---- from build/var/mod/parts/p188b0.c */
#include <i86.h>
struct RF { int fh, n, count; void *tab; };
extern int DAT_00032b04; extern struct RF *DAT_00032b08;
extern void sys_wait_ticks(int, int), pf_dos_print(char *), chargen_init(void), chargen_finish_and_exit(int);
extern int chargen_main_loop(void), lib_int386(int, union REGS *, union REGS *);
/* sys_beep @ 000188b0 */
void sys_beep(void) { sound(0x416); sys_wait_ticks(6, 0); nosound(); }

/* ---- from build/var/mod/parts/p188d8.c */
/* str_int_to_dec */
extern char B000389f6_eu[];
char *str_int_to_dec(int v) { itoa(v, B000389f6_eu, 10); return B000389f6_eu; }

/* ---- from build/var/mod/parts/p188f8.c */
/* str_long_to_dec */
extern char B000389f6_eu[];
char *str_long_to_dec(int v) { ltoa(v, B000389f6_eu, 10); return B000389f6_eu; }

/* ---- from build/var/mod/parts/p18918.c */
#define SB T19_SB
struct SB { short size; unsigned short n; };
extern unsigned char DAT_00032930, DAT_00032919, DAT_0003291a, DAT_0003291c; extern char B00038904_eu[], DAT_00038922[];
extern void gfx_mirror_sprite(int, struct SB *), gfx_flip_sprite(int, struct SB *), gfx_remap_sprite(int, int, struct SB *), pf_video_draw_line(int, int, int, int, int), pf_video_blit_shaded(int, int, int, int, int), sys_idle(void);
extern int FUN_0001d280(int, int, char *);
/* math_sign @ 00018918: sign of v */
int math_sign(int v) { if (v < 0) return -1; if (v > 0) return 1; return 0; }

#undef SB
/* ---- from build/var/mod/parts/p18940.c */
extern unsigned char DAT_0003291d, DAT_00032b01; extern int DAT_00032b1c, DAT_00032b18;
extern void pf_video_scroll_cols(int), sys_poll_quit(void), FUN_0001da6c(int);
/* res_set_load_hook @ 00018940 */
void res_set_load_hook(int v) { DAT_00032b1c = v; }

/* ---- from build/var/mod/parts/p18950.c */
extern unsigned char DAT_0003291d, DAT_00032b01; extern int DAT_00032b1c, DAT_00032b18;
extern void pf_video_scroll_cols(int), sys_poll_quit(void), FUN_0001da6c(int);
/* sys_set_idle_hook @ 00018950 */
void sys_set_idle_hook(int v) { DAT_00032b18 = v; }

/* ---- from build/var/mod/parts/p18960.c */
/* sys_idle @ 00018960 */

void sys_idle(void) { if (((void (*)(void))DAT_00032b18)) (*((void (*)(void))DAT_00032b18))(); }

/* ---- from build/var/mod/parts/p18978.c */
/* res_read_info */
void *memset(void *, int, unsigned); extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void sys_fatal(char *), pf_file_close(int); extern unsigned char DAT_00032aa4[], DAT_00032ab1[];
void res_read_info(void) { int fd, k; volatile short n; fd = pf_file_open_read("INFO.DAT"); if (fd == -1) sys_fatal("Cannot Find INFO.DAT, rerun INSTALL.EXE"); pf_file_read(DAT_00032aa4, 0xd, fd); memset(DAT_00032ab1, 0, 0x50); for (k = 0; k < 0xd; k++) DAT_00032aa4[k] -= 0x30; pf_file_read((void *)&n, 2, fd); pf_file_read(DAT_00032ab1, n, fd); pf_file_close(fd); }

/* ---- from build/var/mod/parts/p18a04.c */
/* 2026-11-10: as the matched CODE.2 twin FUN_0003e7f0: the first entry byte is a 16-bit bitfield unit (lo:4, used:1, hi:3, b1:8) and lo = -1 gives the and 0xf0 / or 0xf pair */
char *strcpy(char *, const char *);
char *strcat(char *, const char *);
#pragma pack(1)
struct E { unsigned short lo:4, used:1, hi:3, b1:8; unsigned char b2; short w3; int i5; };
#pragma pack()
struct G { int fd; int x4; int count; struct E *tab; };
extern void res_read_info(void), sys_fatal(char *);
extern void *mem_alloc(int);
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int);
extern char *str_int_to_dec(int);

extern int DAT_00032b04;
extern unsigned char DAT_00032aa4[];
extern char DAT_00032ab1[];
void res_open_files(char *base, int n)
{
    char path[0x50];
    int k, j;
    res_read_info();
    DAT_00032b08 = mem_alloc(n << 4);
    DAT_00032b04 = n;
    for (k = 0; k < n; k++) {
        if (DAT_00032aa4[k]) {
            strcpy(path, DAT_00032ab1);
            strcat(path, "\\");
            strcat(path, base);
        } else strcpy(path, base);
        strcat(path, str_int_to_dec(k));
        if ((((struct G *)DAT_00032b08)[k].fd = pf_file_open_read(path)) == -1) sys_fatal("Unable to open resource file");
        pf_file_read(&((struct G *)DAT_00032b08)[k].count, 4, ((struct G *)DAT_00032b08)[k].fd);
        ((struct G *)DAT_00032b08)[k].x4 = 0;
        ((struct G *)DAT_00032b08)[k].tab = mem_alloc(((struct G *)DAT_00032b08)[k].count * 9);
        for (j = 0; j < ((struct G *)DAT_00032b08)[k].count; j++) {
            ((struct G *)DAT_00032b08)[k].tab[j].lo = -1;
            ((struct G *)DAT_00032b08)[k].tab[j].used = 0;
            ((struct G *)DAT_00032b08)[k].tab[j].b2 = 0;
            ((struct G *)DAT_00032b08)[k].tab[j].w3 = 0;
            ((struct G *)DAT_00032b08)[k].tab[j].i5 = 0;
        }
    }
}

#pragma pack()
/* ---- from build/var/mod/parts/p18b94.c */
/* [2026-11-08: -os gives the right registers but a bottom-tested outer loop; -ot (or -os -ot) gives the right loop (guard test + duplicated epilogue) with g/j in esi/ebx swapped. Guarded do-while under -os is 6 bytes short; declaration/block scope/index forms under -os -ot do not swap them] */
/* [closest 2026-11-06: -os, 17 instr] */
/* NEAR MISS (-ot, registers): the original keeps the group index in ebx and the entry index in esi; here the other way round. Declaration order and block scope do not change it */
/* res_release_all */
extern void res_unlock(int, int), res_release(int, int); extern int DAT_00032b04;
void res_release_all(void) { int j, g; for (g = 0; g < DAT_00032b04; g++) for (j = 0; j < *(int *)(((char *)DAT_00032b08) + g * 16 + 8); j++) { res_unlock(j, g); res_release(j, g); } }

/* ---- from build/var/mod/parts/p18be4.c */
#define RF T26_RF
#pragma pack(1)
struct RE { unsigned char lo, f1, f2; unsigned short f3; int f5; };
#pragma pack()
struct RF { int fh, n, count; struct RE *tab; };
extern int DAT_0003246c, DAT_00032b04;
extern void FUN_0001da18(void), FUN_0001da1a(void);
/* res_stamp_loaded @ 00018be4: stamp every loaded resource entry with time t / 32 */
void res_stamp_loaded(unsigned t) { int i, k; t >>= 5; for (i = 0; i < DAT_00032b04; i++) for (k = 0; k < ((struct RF *)DAT_00032b08)[i].count; k++) if (((struct RF *)DAT_00032b08)[i].tab[k].f2) ((struct RF *)DAT_00032b08)[i].tab[k].f3 = t; }

#undef RF
#pragma pack()
/* ---- from build/var/mod/parts/p18c40.c */
/* res_close_files */
extern void res_release_all(void), pf_file_close(int), mem_free(void *); extern int DAT_00032b04;
void res_close_files(void) { int k; res_release_all(); for (k = 0; k < DAT_00032b04; k++) { if (*(int *)(((char *)DAT_00032b08) + k * 16)) { pf_file_close(*(int *)(((char *)DAT_00032b08) + k * 16)); *(int *)(((char *)DAT_00032b08) + k * 16) = 0; *(int *)(((char *)DAT_00032b08) + k * 16 + 8) = 0; } if (*(int *)(((char *)DAT_00032b08) + k * 16 + 12)) { mem_free(*(void **)(((char *)DAT_00032b08) + k * 16 + 12)); *(int *)(((char *)DAT_00032b08) + k * 16 + 12) = 0; } } mem_free(((char *)DAT_00032b08)); DAT_00032b08 = 0; }

/* ---- from build/var/mod/parts/p18cd4.c */
#define RF T28_RF
#include <i86.h>
struct RF { int fh, n, count; void *tab; };
extern int DAT_00032b04;
extern void sys_wait_ticks(int, int), pf_dos_print(char *), chargen_init(void), chargen_finish_and_exit(int);
extern int chargen_main_loop(void), lib_int386(int, union REGS *, union REGS *);
/* res_loaded_count @ 00018cd4: total entry count of all resource files */
int res_loaded_count(void) { int i, s; for (i = 0, s = 0; i < DAT_00032b04; i++) s += ((struct RF *)DAT_00032b08)[i].n; return s; }

#undef RF
/* ---- from build/var/mod/parts/p18d0c.c */
/* res_read_entry @ 00018d0c: read the resource at offset pos of file fh into r (5-byte header, then the data in a new buffer); abort with "Attempt to load non-resource file: <file>/<n>" when the magic is not "EH" (CODE.1 copy of CODE.2 FUN_0003eb60; the raw-offset read of the data pointer is pushed straight from memory) */
#include <string.h>
#pragma pack(1)
struct RES { unsigned short magic; unsigned char k; short len; char *data; };
#pragma pack()
extern void pf_file_seek_entry(int, int), sys_fatal(char *); extern int pf_file_read(void *, unsigned, int);
extern char *mem_alloc(int), *str_int_to_dec(int), *str_long_to_dec(int);
void res_read_entry(struct RES *r, int pos, int fh, int n)
{
    char buf[80];
    pf_file_seek_entry(pos, fh);
    pf_file_read((char *)r, 5, fh);
    if (r->len) {
        r->data = mem_alloc(r->len);
        pf_file_read(*(char **)((char *)r + 5), r->len, fh);
    } else r->data = 0;
    if (r->magic != 0x4845) {
        strcpy(buf, "Attempt to load non-resource file: ");
        strcat(buf, str_int_to_dec(pos));
        strcat(buf, "/");
        strcat(buf, str_long_to_dec(n));
        sys_fatal(buf);
    }
}

#pragma pack()
/* ---- from build/var/mod/parts/p18df0.c */
extern unsigned char DAT_0003291b, DAT_0003291c; extern char B0003892f_eu[]; 
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern int pf_drive_set(int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* res_group_file @ 00018df0 */
int res_group_file(int k) { return *(int *)(((char *)DAT_00032b08) + k * 16); }

/* ---- from build/var/mod/parts/p18e08.c */
/* res_group_count: number of entries in menu group g */
struct GRP { int r0, on, n; unsigned char *e; };

int res_group_count(int g) { return ((struct GRP *)((char *)DAT_00032b08))[g].n; }

/* ---- from build/var/mod/parts/p18e3c.c */
#define GRP T32_GRP
#define RES T32_RES
/* res_load @ 00018e3c: make resource idx of group grp resident (CODE.2 FUN_0003ecb4) */
#include <string.h>
#pragma pack(1)
struct RES { unsigned short magic; unsigned char k; short len; char *data; };
struct REC { unsigned short type : 4, locked : 1; unsigned char loaded; unsigned short used; void *data; };
#pragma pack()
struct GRP { int fh, nloaded, n; struct REC *rec; };

extern void res_read_entry(struct RES *, int, int, int), sys_fatal(char *), mem_free(void *);
extern char *str_int_to_dec(int), *str_long_to_dec(int);
extern void *res_sprite_load(struct RES *, int), *res_font_load(struct RES *, int), *snd_music_read_block(struct RES *, int), *snd_sfx_read_block(struct RES *, int), *res_load_sound_block(struct RES *, int), *res_load_packed_blob(struct RES *, int), *res_load_packed_blob_t7(struct RES *, int);
void res_load(int idx, int grp)
{
    char buf[80]; struct RES h;
    if (idx < 0 || idx >= ((struct GRP *)DAT_00032b08)[grp].n) {
        strcpy(buf, "Attempt to load out-of-range: ");
        strcat(buf, str_int_to_dec(idx));
        strcat(buf, "/");
        strcat(buf, str_long_to_dec(grp));
        sys_fatal(buf);
    }
    if (!((struct GRP *)DAT_00032b08)[grp].rec[idx].loaded) {
        if (((void (*)(int, int))DAT_00032b1c)) ((void (*)(int, int))DAT_00032b1c)(idx, grp);
        res_read_entry(&h, idx, ((struct GRP *)DAT_00032b08)[grp].fh, grp);
        switch (h.k) {
        case 1: ((struct GRP *)DAT_00032b08)[grp].rec[idx].data = res_sprite_load(&h, ((struct GRP *)DAT_00032b08)[grp].fh); break;
        case 2: ((struct GRP *)DAT_00032b08)[grp].rec[idx].data = res_font_load(&h, ((struct GRP *)DAT_00032b08)[grp].fh); break;
        case 3: ((struct GRP *)DAT_00032b08)[grp].rec[idx].data = snd_music_read_block(&h, ((struct GRP *)DAT_00032b08)[grp].fh); break;
        case 4: ((struct GRP *)DAT_00032b08)[grp].rec[idx].data = snd_sfx_read_block(&h, ((struct GRP *)DAT_00032b08)[grp].fh); break;
        case 5: ((struct GRP *)DAT_00032b08)[grp].rec[idx].data = res_load_sound_block(&h, ((struct GRP *)DAT_00032b08)[grp].fh); break;
        case 6: ((struct GRP *)DAT_00032b08)[grp].rec[idx].data = res_load_packed_blob(&h, ((struct GRP *)DAT_00032b08)[grp].fh); break;
        case 7: ((struct GRP *)DAT_00032b08)[grp].rec[idx].data = res_load_packed_blob_t7(&h, ((struct GRP *)DAT_00032b08)[grp].fh); break;
        default: sys_fatal("Unknown resource type");
        }
        ((struct GRP *)DAT_00032b08)[grp].rec[idx].loaded = 1;
        ((struct GRP *)DAT_00032b08)[grp].rec[idx].type = h.k;
        ((struct GRP *)DAT_00032b08)[grp].rec[idx].locked = 0;
        if (h.data) mem_free(h.data);
        ((struct GRP *)DAT_00032b08)[grp].nloaded++;
    }
    ((struct GRP *)DAT_00032b08)[grp].rec[idx].used = pf_ticks() >> 5;
}

#undef GRP
#undef RES
#pragma pack()
/* ---- from build/var/mod/parts/p191d8.c */
#define E T33_E
/* res_release @ 0003efd0: release entry a of menu group b: free what it holds by type, then clear it and count it out of the group */
#pragma pack(1)
struct E { unsigned short type : 4, off : 1, rest : 11; unsigned char g; unsigned short pr; int data; };
#pragma pack()
struct S { int a, n, c; struct E *t; };

extern void res_sprite_free(int), res_font_free(int), snd_music_free_block(int), snd_sfx_free_block(int), res_free_sound_block(int), res_free_packed_blob_t6(int), res_free_packed_blob(int);
void res_release(int a, int b)
{
    int d;
    if (((struct S *)DAT_00032b08)[b].t[a].off || !((struct S *)DAT_00032b08)[b].t[a].g) return;
    d = ((struct S *)DAT_00032b08)[b].t[a].data;
    switch (((struct S *)DAT_00032b08)[b].t[a].type) {
    case 1: if (((struct S *)DAT_00032b08)[b].t[a].g == 1) res_sprite_free(d); break;
    case 2: res_font_free(d); break;
    case 3: snd_music_free_block(d); break;
    case 4: snd_sfx_free_block(d); break;
    case 5: res_free_sound_block(d); break;
    case 6: if (((struct S *)DAT_00032b08)[b].t[a].g == 1) res_free_packed_blob_t6(d); break;
    case 7: if (((struct S *)DAT_00032b08)[b].t[a].g == 1) res_free_packed_blob(d); break;
    }
    ((struct S *)DAT_00032b08)[b].t[a].g = 0;
    ((struct S *)DAT_00032b08)[b].t[a].pr = 0;
    ((struct S *)DAT_00032b08)[b].t[a].data = 0;
    ((struct S *)DAT_00032b08)[b].n--;
}

#undef E
#pragma pack()
/* ---- from build/var/mod/parts/p19378.c */
#define E T34_E
#define G T34_G
/* res_evict_lru: select the menu entry with hot key `key` (lowest priority value wins); same routine as CODE.2 FUN_0003f0b4 */
extern void res_release(int, int);
#pragma pack(1)
struct E { unsigned short lo:4, used:1, hi:3, b1:8; unsigned char b2; unsigned short w3; int i5; };
#pragma pack()
struct G { int fd; int on; int count; struct E *tab; };
extern int DAT_00032b04;
int res_evict_lru(int key)
{
    unsigned best = 0; int fg, found = -1, j, g;
    for (g = 0; g < DAT_00032b04; g++) {
        if (((struct G *)DAT_00032b08)[g].on) {
            for (j = 0; j < ((struct G *)DAT_00032b08)[g].count; j++) {
                if (((struct G *)DAT_00032b08)[g].tab[j].b2 == key && !((struct G *)DAT_00032b08)[g].tab[j].used && (found == -1 || ((struct G *)DAT_00032b08)[g].tab[j].w3 < best)) {
                    best = ((struct G *)DAT_00032b08)[g].tab[j].w3;
                    found = j;
                    fg = g;
                }
            }
        }
    }
    if (found == -1) return 0;
    res_release(found, fg);
    return 1;
}

#undef E
#undef G
#pragma pack()
/* ---- from build/var/mod/parts/p19440.c */
/* res_lock */

void res_lock(int a, int b) { if ((*(unsigned char **)(((char *)DAT_00032b08) + b * 16 + 12))[a * 9 + 2]) (*(unsigned char **)(((char *)DAT_00032b08) + b * 16 + 12))[a * 9] |= 0x10; }

/* ---- from build/var/mod/parts/p19488.c */
/* res_unlock */

void res_unlock(int a, int b) { if ((*(unsigned char **)(((char *)DAT_00032b08) + b * 16 + 12))[a * 9 + 2]) (*(unsigned char **)(((char *)DAT_00032b08) + b * 16 + 12))[a * 9] &= ~0x10; }

/* ---- from build/var/mod/parts/p194d0.c */
/* res_unlock_all_but_font */
extern void res_unlock(int, int); extern int DAT_00032b04, DAT_00032b10;
void res_unlock_all_but_font(void) { int g, j; for (g = 0; g < DAT_00032b04; g++) for (j = 0; j < *(int *)(((char *)DAT_00032b08) + g * 16 + 8); j++) if (j != DAT_00032b10) res_unlock(j, g); }

/* ---- from build/var/mod/parts/p19520.c */
/* res_reload_ui_font */
extern void res_release_all(void), res_load(int, int), res_lock(int, int); extern int DAT_00032b10;
void res_reload_ui_font(void) { res_release_all(); res_load(DAT_00032b10, 0); res_lock(DAT_00032b10, 0); }

/* ---- from build/var/mod/parts/p1954c.c */
/* res_get */
extern void res_load(int, int);
int res_get(int a, int b) { res_load(a, b); if ((*(unsigned char **)(((char *)DAT_00032b08) + b * 16 + 12))[a * 9 + 2] == 1) return *(int *)(*(char **)(((char *)DAT_00032b08) + b * 16 + 12) + a * 9 + 5); return 0; }

/* ---- from build/var/mod/parts/p195a8.c */
/* sys_critical_error_handler: critical-error (INT 24h) handler, records the error code and fails the call; sys_init: low-level startup (video defaults, handler, sound config from SOUND.CFG or the parent's block, mouse range) */
#include <dos.h>
void *memset(void *, int, unsigned);
int atoi(const char *);


extern int DAT_00032b10, DAT_000323d0;
extern int _argc; extern char **_argv;
extern unsigned char *DAT_00032aa0;
extern void irq_install(void), rng_seed_from_ticks(int), pf_file_close(int), snd_sfx_init(void *, int, int, int, int), snd_music_init(void *, int, int, int, int), mouse_set_range_x(int, int), mouse_set_range_y(int, int);
extern void *mem_alloc(int);
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int), mouse_reset(void);
int __far sys_critical_error_handler(unsigned deverr, unsigned errcode, unsigned __far *devhdr)
{
    DAT_000323d0 = errcode;
    return 0;
}

/* ---- from build/var/mod/parts/p195bc.c */
void sys_init(int a, int b)
{
    int fd;
    short *p;
    DAT_000323eb = 0x182;
    DAT_000323d6 = 0xc;
    DAT_00032400 = 1;
    DAT_000323d4 = 0xff;
    DAT_00032b10 = -1;
    _harderr(sys_critical_error_handler);
    irq_install();
    rng_seed_from_ticks(0);
    if (_argc != 2) {
        DAT_00032aa0 = mem_alloc(0x100);
        memset(DAT_00032aa0, 0, 0x100);
    } else DAT_00032aa0 = (unsigned char *)atoi(_argv[1]);
    if (!DAT_00032aa0[0x64]) {
        fd = pf_file_open_read("sound.cfg");
        pf_file_read(DAT_00032aa0, 0x3b, fd);
        pf_file_close(fd);
        DAT_00032aa0[0x64] = 1;
        DAT_00032aa0[0x66] = 1;
    }
    DAT_00032a9c = mouse_reset();
    p = (short *)DAT_00032aa0;
    if (p[4] != 0x71) {
        if (p[10]) snd_sfx_init(p + 0x12, p[5], p[6], p[7], p[8]);
        snd_music_init((char *)p + 0x16, p[0], p[1], p[2], p[3]);
    }
    mouse_set_range_x(0, 0x27e);
    mouse_set_range_y(0, 0xc7);
    if (a) res_open_files(a, b);
}

/* ---- from build/var/mod/parts/p19724.c */
/* ui_set_msgbox_style */
extern void res_unlock(int, int), res_load(int, int), res_lock(int, int); extern int DAT_00032b10, DAT_00032b0c; extern unsigned char DAT_00032b14;
void ui_set_msgbox_style(int a, int b, unsigned char c) { if (DAT_00032b10 != -1) res_unlock(DAT_00032b10, 0); DAT_00032b10 = b; res_load(DAT_00032b10, 0); res_lock(DAT_00032b10, 0); DAT_00032b0c = a; DAT_00032b14 = c; }

/* ---- from build/var/mod/parts/p19778.c */
/* sys_shutdown_devices @ 00019778: shut down sound and music on exit (module compiled for a 486/Pentium target, -5s) */
extern void mouse_reset(void), snd_music_shutdown(void), snd_sfx_shutdown(void), ail_shutdown(int), res_close_files(void), irq_restore(void); extern char *DAT_00032aa0; extern int DAT_00032b84, DAT_00032f48;
void sys_shutdown_devices(void) { char *p; int f; mouse_reset(); p = DAT_00032aa0; f = DAT_00032b84 | DAT_00032f48; if (*(short *)(p + 8) != 0x71) { snd_music_shutdown(); if (*(short *)(p + 0x14)) snd_sfx_shutdown(); if (f) ail_shutdown(0); } if (((int)DAT_00032b08)) res_close_files(); irq_restore(); }

/* ---- from build/var/mod/parts/p197d4.c */
/* sys_exit @ 000197d4: shut down and exit with code c */
extern void app_exit_hook(void);
void sys_exit(int c)
{
    app_exit_hook();
    exit(c);
}

/* ---- from build/var/mod/parts/p197e8.c */
/* sys_shutdown */
extern void gfx_set_mode(int), sys_shutdown_devices(void), sys_exit(int);
void sys_shutdown(int quit) { gfx_set_mode(0xff); sys_shutdown_devices(); if (quit) sys_exit(1); }

/* ---- from build/var/mod/parts/p19814.c */
/* sys_fatal */
extern int ui_msgbox(char *, int); extern void pf_dos_print(char *); extern int DAT_00032b10; extern unsigned char DAT_00032b01;
void sys_fatal(char *msg) { int r; if (DAT_00032b10 != -1 && !(DAT_00032b01 & 0x80)) { r = ui_msgbox(msg, 0); sys_shutdown(0); if (r != 0x54) goto out; } else sys_shutdown(0); pf_dos_print(msg); out: sys_exit(1); }

/* ---- from build/var/mod/parts/p19874.c */
extern int text_get_row(void), text_get_col(void), text_width(char *, int), pf_key_get(void);
extern void gfx_set_draw_page(int), gfx_get_block(void *, int, int, int, int), pf_video_draw_line(int, int, int, int, int), text_set_pos(int, int), text_draw_string(char *, int), pf_video_set_split_row(int), gfx_put_block(void *, int, int, int, int), mem_free(void *), pf_dos_print(char *);
extern void *mem_alloc(int);
extern unsigned char DAT_00032b14;
extern int DAT_00032b10;

int ui_msgbox(char *msg, int mode)
{
    unsigned char sv; int cy; int k; void *buf; int cx; int w; unsigned char pg; int key;
    if (DAT_000323d4 != 0xff) {
        sv = 0xff;
        w = 0x140;
        pg = DAT_000323e5;
        cx = text_get_row();
        cy = text_get_col();
        if (DAT_000323d4 != 5 && DAT_000323e5 != DAT_000323e6) gfx_set_draw_page(DAT_000323e6);
        else if (DAT_000323d4 == 5) {
            gfx_set_draw_page(0);
            w -= 8;
        }
        buf = mem_alloc(DAT_000323d6 * 0x140);
        gfx_get_block(buf, 0, 0, DAT_000323d6, 0x140);
        for (k = 0; k < DAT_000323d6; k++) pf_video_draw_line(k, 0, k, w - 1, DAT_00032b14 - k);
        if (DAT_00032b10 != -1 && msg) {
            text_set_pos(0, 0xa0 - text_width(msg, DAT_00032b10) / 2);
            text_draw_string(msg, DAT_00032b10);
        }
        if (DAT_000323d4 == 5 && DAT_000323e6) {
            sv = *(unsigned char *)&DAT_000323df;
            if (DAT_000323df > 0xc8 - DAT_000323d6) pf_video_set_split_row(0xc8 - DAT_000323d6);
        }
        if (mode > 1) sys_wait_ticks(mode, 0);
        else if (mode == 1) {
            do key = pf_key_get(); while (key != 'N' && key != 'Y' && key != 'S');
            if (key == 'S') key = 'Y';
        } else {
            do key = pf_key_get(); while (key != ' ' && key != 'T');
        }
        gfx_put_block(buf, 0, 0, DAT_000323d6, 0x140);
        mem_free(buf);
        gfx_set_draw_page(pg);
        text_set_pos(cx, cy);
        if (DAT_000323d4 == 5 && sv != 0xff && DAT_000323e6) pf_video_set_split_row(sv);
        return key;
    }
    pf_dos_print(msg);
    return 0;
}

/* ---- from build/var/mod/parts/p19ab4.c */
/* sys_quit_disable */
extern unsigned char DAT_00032b01;
void sys_quit_disable(void) { DAT_00032b01 |= 0x80; }

/* ---- from build/var/mod/parts/p19ac4.c */
/* sys_quit_enable */
extern unsigned char DAT_00032b01;
void sys_quit_enable(void) { DAT_00032b01 &= 0x7f; }

/* ---- from build/var/mod/parts/p19ad4.c */
/* sys_quit_enabled @ 00019ad4 */
extern unsigned char DAT_00032b01;
int sys_quit_enabled(void) { return (DAT_00032b01 & 0x80) == 0; }

/* ---- from build/var/mod/parts/p19ae8.c */
/* sys_poll_quit @ 00019ae8: poll the keyboard hooks: Ctrl-Break-style request 2 runs chargen_finish_and_exit(10); the quit request asks "Quit <name> (Y/N) ?" and exits on Y (CODE.1 copy of CODE.2 FUN_0003f868) */
#include <string.h>
extern unsigned char DAT_00032b01, DAT_00032b02;
extern void sys_idle(void), chargen_finish_and_exit(int), sys_shutdown(int); extern int ui_msgbox(char *, int);
void sys_poll_quit(void)
{
    char buf[80];
    sys_idle();
    if ((DAT_00032b01 & 2) && !(DAT_00032b01 & 0x80) && !DAT_00032b02) {
        DAT_00032b02 = 1;
        DAT_00032b01 = 0;
        chargen_finish_and_exit(10);
    }
    if (DAT_00032b01 && !(DAT_00032b01 & 0x80) && !DAT_00032b02) {
        DAT_00032b02 = 1;
        DAT_00032b01 = 0;
        strcpy(buf, "Quit ");
        if (((char *)DAT_00032b0c)) strcat(buf, ((char *)DAT_00032b0c));
        strcat(buf, " (Y/N) ?");
        if (ui_msgbox(buf, 1) == 'Y') sys_shutdown(1);
        DAT_00032b02 = 0;
        DAT_00032b01 = 0;
    }
}

/* ---- from build/var/mod/parts/p19bc4.c */
extern unsigned char DAT_0003291d, DAT_00032b01; extern int DAT_00032b1c, DAT_00032b18;
extern void pf_video_scroll_cols(int), sys_poll_quit(void), FUN_0001da6c(int);
/* sys_request_quit @ 00019bc4: request the quit prompt and poll the keyboard hooks */
void sys_request_quit(void) { DAT_00032b01 |= 1; sys_poll_quit(); }

/* ---- module data _DATA 00032a9c-00032b28 (docs/data/dataown.CODE1.csv: certain (ref; some shared)), generated by tools/data2c.py */
short *DAT_00032a9c = 0;
unsigned char *DAT_00032aa0 = 0;
unsigned char DAT_00032aa4[13] = { 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 1 };
unsigned char DAT_00032ab1[80] = { 0 };
unsigned char DAT_00032b01 = 0;
unsigned char DAT_00032b02 = 0;
unsigned char DAT_00032b03[1] = { 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int DAT_00032b04 = 0;
struct RF *DAT_00032b08 = 0;
int DAT_00032b0c = 0;
int DAT_00032b10 = -1;
unsigned char DAT_00032b14 = 0;
unsigned char DAT_00032b15[3] = { 0, 0, 0x66 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int DAT_00032b18 = 0;
int DAT_00032b1c = 0;
unsigned char DAT_00032b20 = 0;
unsigned char DAT_00032b21[7] = { 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
/* ---- end of module data _DATA */
