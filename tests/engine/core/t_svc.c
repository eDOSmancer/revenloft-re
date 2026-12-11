/* Unit test, CODE.1 and CODE.2, modular-only (docs/REFACTOR.md 6.4 step 3.14): the pass-throughs the game calls
   instead of the platform (src/engine/input/mousesvc.c, src/engine/core/syssvc.c, and the engine clock's clock_ticks,
   src/engine/core/engclock.c).  Each platform function
   is faked here: it records its arguments and returns a value of its own; each pass-through must reach its function
   once, with the caller's arguments unchanged (all 32 bits of every argument word, char and short ones included),
   and return the function's result (all 32 bits).  Also: struct res_find (include/res_svc.h) has the layout of
   struct pf_find (include/pf_file.h), which the platform fills.  The game functions that call them are certified
   by gate b (link/modular/callmap.txt) and the tests that ran them before.  Hand-written expectations: properties. */
/* covers: eng_mouse_read_status eng_mouse_get_motion eng_mem_alloc eng_mem_free clock_boot_ticks eng_printer_ready clock_ticks */
/* Lane 4.V5 (phase4-rules, "Deleting a pass-through"): the pass-throughs no function called any more were deleted with
   their call-map lines and their cases here - src/res/filesvc.c, slotsvc.c, src/engine/input/inputsvc.c and
   src/engine/gfx/gfxsvc.c (res_file_*, res_dir_*, res_find_*, eng_key_peek / eng_key_get, gfx_fill_rect, gfx_copy_page,
   gfx_copy_rect, gfx_draw_line, gfx_sprite_mirror, gfx_blit, gfx_sprite_remap) - and the fakes of the platform functions
   only they called.  The call counter skips their numbers (SKIP), so the results of the cases left are those before. */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "fixes.h"
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): clock_ticks drains the input ring before it reads the platform's count; here the ring is
   empty (no handler records into it), so the read is the pass-through's */
void input_drain(void) { }
int input_draining(void) { return 0; }
int input_pending(void) { return 0; }
volatile int g_ticks;
#endif
extern void svc_layout(int *out);   /* svcchk.c: the record sizes and offsets, from both headers */

static char lg[400], b[80]; static int calls;
static int rec(int id, int n, int *a)
{
    int k; sprintf(b, " f%d(", id); strcat(lg, b);
    for (k = 0; k < n; k++) { sprintf(b, "%s%x", k ? "," : "", a[k]); strcat(lg, b); }
    strcat(lg, ")"); calls++; return 0x5a000000 + calls;
}
/* the platform functions, faked (each with a number of its own): arguments as the stack holds them */
int pf_mem_alloc(int a) { int v[8]; v[0] = a; return rec(15, 1, v); }
int pf_mem_free(int a) { int v[8]; v[0] = a; return rec(16, 1, v); }
int pf_ticks(void) { int v[8];  return rec(17, 0, v); }
int pf_ticks_set(int a) { int v[8]; v[0] = a; return rec(18, 1, v); }
#ifdef TEST_CODE2
int pf_mouse_read_status(void) { int v[8];  return rec(27, 0, v); }
int pf_mouse_get_motion(int a, int b2) { int v[8]; v[0] = a; v[1] = b2; return rec(28, 2, v); }
int pf_boot_ticks(void) { int v[8];  return rec(31, 0, v); }
int pf_printer_ready(void) { int v[8];  return rec(32, 0, v); }
/* lane 4.V3: syssvc.c also holds eng_printer_stream (no pass-through of the call map; t_vsvc checks it); its callee, unused here */
void *pf_printer_stream(void) { return 0; }
#endif
/* the pass-throughs, as the stack sees them */
extern int eng_mem_alloc(int), eng_mem_free(int);
extern int clock_ticks(void);
#ifdef TEST_CODE2
extern int eng_mouse_read_status(void), eng_mouse_get_motion(int, int);
extern int clock_boot_ticks(void), eng_printer_ready(void);
#endif

#define SKIP(n) (calls += (n))          /* lane 4.V5: the numbers of n deleted cases */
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
    SKIP(14);                          /* res_file_open_read .. res_file_seek, eng_key_peek / eng_key_get, gfx_fill_rect .. gfx_sprite_mirror */
    ONE(eng_mem_alloc(W(10)), 15, "8182838a");
    ONE(eng_mem_free(W(11)), 16, "8182838b");
    ONE(clock_ticks(), 17, "");
#ifdef TEST_CODE2
    SKIP(8);                           /* res_file_write .. res_file_delete_fcb */
    ONE(eng_mouse_read_status(), 27, "");
    ONE(eng_mouse_get_motion(W(13), W(14)), 28, "8182838d,8182838e");
    SKIP(2);                           /* gfx_blit, gfx_sprite_remap */
    ONE(clock_boot_ticks(), 31, "");
    ONE(eng_printer_ready(), 32, "");
#endif
    return t_done();
}
