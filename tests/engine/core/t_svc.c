/* Unit test, CODE.1 and CODE.2, modular-only (docs/REFACTOR.md 6.4 step 3.14): the pass-throughs the game calls
   instead of the platform (src/res/filesvc.c, slotsvc.c, src/engine/input/inputsvc.c, mousesvc.c, src/engine/gfx/gfxsvc.c,
   src/engine/core/syssvc.c, and the engine clock's clock_ticks, src/engine/core/engclock.c).  Each platform function
   is faked here: it records its arguments and returns a value of its own; each pass-through must reach its function
   once, with the caller's arguments unchanged (all 32 bits of every argument word, char and short ones included),
   and return the function's result (all 32 bits).  Also: struct res_find (include/res_svc.h) has the layout of
   struct pf_find (include/pf_file.h), which the platform fills.  The game functions that call them are certified
   by gate b (link/modular/callmap.txt) and the tests that ran them before.  Hand-written expectations: properties. */
/* covers: res_file_open_read res_file_open_rw res_file_create res_file_delete res_file_close res_file_read res_file_seek res_file_write res_file_size res_file_seek_entry res_dir_make res_dir_change res_find_open res_find_more res_file_delete_fcb eng_key_peek eng_key_get eng_mouse_read_status eng_mouse_get_motion gfx_fill_rect gfx_copy_page gfx_copy_rect gfx_draw_line gfx_sprite_mirror gfx_blit gfx_sprite_remap eng_mem_alloc eng_mem_free clock_boot_ticks eng_printer_ready clock_ticks */
#include <stdio.h>
#include <string.h>
#include "t.h"
extern void svc_layout(int *out);   /* svcchk.c: the record sizes and offsets, from both headers */

static char lg[400], b[80]; static int calls;
static int rec(int id, int n, int *a)
{
    int k; sprintf(b, " f%d(", id); strcat(lg, b);
    for (k = 0; k < n; k++) { sprintf(b, "%s%x", k ? "," : "", a[k]); strcat(lg, b); }
    strcat(lg, ")"); calls++; return 0x5a000000 + calls;
}
/* the platform functions, faked (each with a number of its own): arguments as the stack holds them */
int pf_file_open_read(int a) { int v[8]; v[0] = a; return rec(1, 1, v); }
int pf_file_open_rw(int a) { int v[8]; v[0] = a; return rec(2, 1, v); }
int pf_file_create(int a) { int v[8]; v[0] = a; return rec(3, 1, v); }
int pf_file_delete(int a) { int v[8]; v[0] = a; return rec(4, 1, v); }
int pf_file_close(int a) { int v[8]; v[0] = a; return rec(5, 1, v); }
int pf_file_read(int a, int b2, int c) { int v[8]; v[0] = a; v[1] = b2; v[2] = c; return rec(6, 3, v); }
int pf_file_seek(int a, int b2, int c) { int v[8]; v[0] = a; v[1] = b2; v[2] = c; return rec(7, 3, v); }
int pf_key_peek(void) { int v[8];  return rec(8, 0, v); }
int pf_key_get(void) { int v[8];  return rec(9, 0, v); }
int pf_video_fill_rect(int a, int b2, int c, int d, int e) { int v[8]; v[0] = a; v[1] = b2; v[2] = c; v[3] = d; v[4] = e; return rec(10, 5, v); }
int pf_video_copy_page(int a) { int v[8]; v[0] = a; return rec(11, 1, v); }
int pf_video_copy_rect(int a, int b2, int c, int d, int e, int f, int g) { int v[8]; v[0] = a; v[1] = b2; v[2] = c; v[3] = d; v[4] = e; v[5] = f; v[6] = g; return rec(12, 7, v); }
int pf_video_draw_line(int a, int b2, int c, int d, int e) { int v[8]; v[0] = a; v[1] = b2; v[2] = c; v[3] = d; v[4] = e; return rec(13, 5, v); }
int gfx_mirror_sprite(int a, int b2) { int v[8]; v[0] = a; v[1] = b2; return rec(14, 2, v); }
int mem_alloc(int a) { int v[8]; v[0] = a; return rec(15, 1, v); }
int mem_free(int a) { int v[8]; v[0] = a; return rec(16, 1, v); }
int pf_ticks(void) { int v[8];  return rec(17, 0, v); }
int pf_ticks_set(int a) { int v[8]; v[0] = a; return rec(18, 1, v); }
#ifdef TEST_CODE2
int pf_file_write(int a, int b2, int c) { int v[8]; v[0] = a; v[1] = b2; v[2] = c; return rec(19, 3, v); }
int pf_file_size(int a) { int v[8]; v[0] = a; return rec(20, 1, v); }
int pf_file_seek_entry(int a, int b2) { int v[8]; v[0] = a; v[1] = b2; return rec(21, 2, v); }
int pf_dir_make(int a) { int v[8]; v[0] = a; return rec(22, 1, v); }
int pf_dir_change(int a) { int v[8]; v[0] = a; return rec(23, 1, v); }
int pf_find_open(int a, int b2) { int v[8]; v[0] = a; v[1] = b2; return rec(24, 2, v); }
int pf_find_more(int a) { int v[8]; v[0] = a; return rec(25, 1, v); }
int pf_file_delete_fcb(int a) { int v[8]; v[0] = a; return rec(26, 1, v); }
int mouse_read_status(void) { int v[8];  return rec(27, 0, v); }
int pf_mouse_get_motion(int a, int b2) { int v[8]; v[0] = a; v[1] = b2; return rec(28, 2, v); }
int pf_video_blit(int a, int b2, int c, int d) { int v[8]; v[0] = a; v[1] = b2; v[2] = c; v[3] = d; return rec(29, 4, v); }
int gfx_remap_sprite(int a, int b2, int c) { int v[8]; v[0] = a; v[1] = b2; v[2] = c; return rec(30, 3, v); }
int pf_boot_ticks(void) { int v[8];  return rec(31, 0, v); }
int pf_printer_ready(void) { int v[8];  return rec(32, 0, v); }
/* lane 4.V3: syssvc.c also holds eng_printer_stream (no pass-through of the call map; t_vsvc checks it); its callee, unused here */
void *pf_printer_stream(void) { return 0; }
#endif
/* the pass-throughs, as the stack sees them */
extern int res_file_open_read(int), res_file_open_rw(int), res_file_create(int), res_file_delete(int), res_file_close(int);
extern int res_file_read(int, int, int), res_file_seek(int, int, int), eng_key_peek(void), eng_key_get(void);
extern int gfx_fill_rect(int, int, int, int, int), gfx_copy_page(int), gfx_copy_rect(int, int, int, int, int, int, int);
extern int gfx_draw_line(int, int, int, int, int), gfx_sprite_mirror(int, int), eng_mem_alloc(int), eng_mem_free(int);
extern int clock_ticks(void);
#ifdef TEST_CODE2
extern int res_file_write(int, int, int), res_file_size(int), res_file_seek_entry(int, int), res_dir_make(int);
extern int res_dir_change(int), res_find_open(int, int), res_find_more(int), res_file_delete_fcb(int);
extern int eng_mouse_read_status(void), eng_mouse_get_motion(int, int), gfx_blit(int, int, int, int);
extern int gfx_sprite_remap(int, int, int), clock_boot_ticks(void), eng_printer_ready(void);
#endif

#define W(k) ((int)(0x81828380u + (k)))   /* argument words with every byte set: a narrowing would show */
static void one(const char *what, int got, const char *want_log)
{
    t_line("%s: result %x calls%s", what, got, lg);
    t_check(what, strcmp(lg, want_log) == 0 && got == 0x5a000000 + calls, 1);
    lg[0] = 0;
}
int main(void)
{
    char want[200]; int z[6];
    svc_layout(z);
    t_check("struct res_find: size of struct pf_find", z[0], z[1]);
    t_check("struct res_find: name at the offset of pf_find's", z[2], z[3]);
    t_check("struct res_find: name size", z[4], z[5]);
#define ONE(call, id, args) sprintf(want, " f%d(%s)", id, args); one(#call, call, want)
    ONE(res_file_open_read(W(1)), 1, "81828381");
    ONE(res_file_open_rw(W(2)), 2, "81828382");
    ONE(res_file_create(W(3)), 3, "81828383");
    ONE(res_file_delete(W(4)), 4, "81828384");
    ONE(res_file_close(W(5)), 5, "81828385");
    ONE(res_file_read(W(1), W(2), W(3)), 6, "81828381,81828382,81828383");
    ONE(res_file_seek(W(4), W(5), W(6)), 7, "81828384,81828385,81828386");
    ONE(eng_key_peek(), 8, "");
    ONE(eng_key_get(), 9, "");
    ONE(gfx_fill_rect(W(1), W(2), W(3), W(4), W(5)), 10, "81828381,81828382,81828383,81828384,81828385");
    ONE(gfx_copy_page(W(6)), 11, "81828386");
    ONE(gfx_copy_rect(W(1), W(2), W(3), W(4), W(5), W(6), W(7)), 12, "81828381,81828382,81828383,81828384,81828385,81828386,81828387");
    ONE(gfx_draw_line(W(7), W(6), W(5), W(4), W(3)), 13, "81828387,81828386,81828385,81828384,81828383");
    ONE(gfx_sprite_mirror(W(8), W(9)), 14, "81828388,81828389");
    ONE(eng_mem_alloc(W(10)), 15, "8182838a");
    ONE(eng_mem_free(W(11)), 16, "8182838b");
    ONE(clock_ticks(), 17, "");
#ifdef TEST_CODE2
    ONE(res_file_write(W(1), W(2), W(3)), 19, "81828381,81828382,81828383");
    ONE(res_file_size(W(4)), 20, "81828384");
    ONE(res_file_seek_entry(W(5), W(6)), 21, "81828385,81828386");
    ONE(res_dir_make(W(7)), 22, "81828387");
    ONE(res_dir_change(W(8)), 23, "81828388");
    ONE(res_find_open(W(9), W(10)), 24, "81828389,8182838a");
    ONE(res_find_more(W(11)), 25, "8182838b");
    ONE(res_file_delete_fcb(W(12)), 26, "8182838c");
    ONE(eng_mouse_read_status(), 27, "");
    ONE(eng_mouse_get_motion(W(13), W(14)), 28, "8182838d,8182838e");
    ONE(gfx_blit(W(1), W(2), W(3), W(4)), 29, "81828381,81828382,81828383,81828384");
    ONE(gfx_sprite_remap(W(5), W(6), W(7)), 30, "81828385,81828386,81828387");
    ONE(clock_boot_ticks(), 31, "");
    ONE(eng_printer_ready(), 32, "");
#endif
    return t_done();
}
