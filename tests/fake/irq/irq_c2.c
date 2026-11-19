/* Fake of CODE.2 m40700 (timer / keyboard) for the relinked program (docs/REFACTOR.md, section 5.6).
   No interrupt is hooked.  pf_ticks is the virtual clock of tests/fake/script/script.c: every read advances it by one
   (its low 16 bits are never 0: rng_seed_from_ticks would then seed from the BIOS tick) and calls the game's per-tick hook
   clock_tick_hook as the timer handler does (not re-entered: the hook reads the clock itself).  Keys come from the
   script; a key is held for one main-loop iteration.  The main loop calls the Space latch kbd_take_space exactly once
   per iteration: that is where iterations are counted and where the script's `call` events run (a quiet point:
   between two frames).  Defines every public symbol of m40700. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <io.h>
#include "script.h"
extern void sys_poll_quit(void), clock_tick_hook(void);
extern void save_read(void), level_save_work(int);
extern int save_write(int);
extern int g_level, g_game_clock, g_party_facing, g_party_x, g_party_y;
extern unsigned char g_gfx_show_page, g_palette[768], g_party[0x920], g_quest_flags[0x20];
extern unsigned char g_automap_cells, ___Argc;  /* first game data object, first library object behind the game's data */

unsigned char g_kbd_held_keys[12];
volatile unsigned char g_kbd_port61, g_kbd_key, g_kbd_space_flag, g_kbd_held_count;
unsigned char g_kbd_last_move_key, g_kbd_shift, g_irq_installed, g_kbd_pad[3];
void (__interrupt __far *g_irq_old_kbd)(), (__interrupt __far *g_irq_old_div)(), (__interrupt __far *g_irq_old_timer)();
volatile int g_ticks;
int g_kbd_code_table[89];

static int frozen, in_hook, auto_keys;
long fk_calls[8];                           /* calls of the fake entry points, for the progress lines of FAKE.LOG */
void fk_count(int k)
{
    if (!(++fk_calls[k] % 20000)) fk_log("calls: clock %ld b40 %ld ad8 %ld aec %ld mouse %ld abc %ld; frames %lu", fk_calls[0], fk_calls[1], fk_calls[2], fk_calls[3], fk_calls[4], fk_calls[5], fk_frames);
}
int pf_ticks(void)
{
    fk_count(0);
    if (!frozen) {
        if (!(++fk_clock & 0xffff)) ++fk_clock;
        if (!in_hook) { in_hook = 1; clock_tick_hook(); in_hook = 0; }
    }
    g_ticks = (int)fk_clock;
    return (int)fk_clock;
}
void __interrupt __far irq_timer_handler(void) { }
void pf_ticks_set(int v) { fk_clock = (unsigned long)v; }
void kbd_held_remove(int key) { key = key; }
void kbd_held_add(int key) { key = key; }
int pf_key_is_down(int key) { key = key; return 0; }
void kbd_empty_stub(void) { }
void __interrupt __far irq_keyboard_handler(void) { }
static int key_now(void) { return fk_next() == FK_KEY ? fk_arg(0) : 0; }
int pf_shift_state(int mask) { fk_count(5); return fk_next() == FK_KEY ? fk_arg(1) & mask : 0; }

#define crc fk_crc
static void screen(FILE *f)                 /* CRCs of the four planes of the shown page (unchained 320 x 400) */
{
    int plane, oldidx, oldmap; unsigned char *page = (unsigned char *)0xa0000 + g_gfx_show_page * 0x8000;
    oldidx = inp(0x3ce); outp(0x3ce, 4); oldmap = inp(0x3cf);
    fprintf(f, "shown page %d planes", g_gfx_show_page);
    for (plane = 0; plane < 4; plane++) { outp(0x3cf, plane); fprintf(f, " %08lx", crc(0, page, 32000)); }
    outp(0x3cf, oldmap); outp(0x3ce, oldidx);
    fprintf(f, "\n");
}
static void dump(void)
{
    FILE *f = fopen("DUMP.TXT", "a");
    if (!f) return;
    fprintf(f, "frame %lu clock %lu gameclock %d level %d pos %08x,%08x facing %d\n", fk_frames, fk_clock, g_game_clock, g_level, g_party_x, g_party_y, g_party_facing);
    fprintf(f, "party crc %08lx flags crc %08lx palette crc %08lx data crc %08lx (%lu bytes)\n", crc(0, g_party, 0x920), crc(0, g_quest_flags, 0x20),
            crc(0, g_palette, 768), crc(0, &g_automap_cells, (unsigned long)(&___Argc - &g_automap_cells)), (unsigned long)(&___Argc - &g_automap_cells));
    screen(f); fclose(f);
}
/* resource group g (sys_init opens RES0..RES10 as groups 0..10): every entry made resident by the game's own
   res_load(idx, g), then a line per entry: type and CRC of the block it holds (length from the C library's
   heap header behind the allocator's 10-byte header, minus 16: no padding byte counted); an entry the game had not
   loaded itself is released again by its res_release (all of a group do not fit in memory).  Entries whose blocks hold
   pointers have CRCs that depend on the heap layout: valid while the code is byte-identical (phases 1 - 2). */
struct fk_rec { unsigned short type : 4, locked : 1; unsigned char loaded; unsigned short used; unsigned char *data; };
struct fk_grp { int fh, nloaded, n; struct fk_rec *rec; };
extern struct fk_grp *g_res_groups; extern void res_load(int, int), res_release(int, int);
static void resources(int g)
{
    int k, was_loaded; unsigned long all = 0, z; struct fk_rec *r; FILE *f;
    for (k = 0; k < g_res_groups[g].n; k++) {
        was_loaded = g_res_groups[g].rec[k].loaded; auto_keys = 0;
        if (!was_loaded) {                      /* an unused slot of the offset table: the game would stop ("non-resource") */
            long off = 0; unsigned short magic = 0; int fh = g_res_groups[g].fh;
            lseek(fh, k * 4L + 4, SEEK_SET); read(fh, &off, 4); lseek(fh, off, SEEK_SET); read(fh, &magic, 2);
            if (magic != 0x4845) { fk_out("res %d.%d no resource (offset %lx)", g, k, off); continue; }
        }
        res_load(k, g); r = &g_res_groups[g].rec[k];
        z = r->data ? (*(unsigned long *)(r->data - 14) & ~1UL) : 0; z = z > 30 ? z - 30 : 0;
        f = fopen("DUMP.TXT", "a");
        if (f) { fprintf(f, "res %d.%d type %d crc %08lx (%lu)\n", g, k, r->type, r->data ? crc(0, r->data, z) : 0UL, z); fclose(f); }
        all = crc(all, (unsigned char *)&z, 4);
        if (!was_loaded) res_release(k, g);     /* released again (by the game's own function): memory stays free */
    }
    fk_out("res %d: %d entries", g, g_res_groups[g].n);
}
/* `idle on` / `idle off`: install / remove an idle hook of the game (sys_set_idle_hook).  sys_poll_quit calls the hook, so every loop of the game that polls
   nothing else but the quit key and waits on the click ring filled by the mouse driver's interrupt (the automap screen: ui_click_dispatch) reaches the mouse
   fake through it: the script's clicks are delivered there, as the driver's callback would deliver them while the loop spins (tests/integ/ring1.txt). */
extern void sys_set_idle_hook(void (*hook)(void)); extern short *mouse_read_status(void);
static void idle_hook(void) { mouse_read_status(); pf_ticks(); fk_stall(); }   /* the clock advances with every poll (waits between clicks); a script that is stuck ends the run */
int fk_program_command(const char *w, int n, char a[5][48])
{
    n = n;
    if (!strcmp(w, "idle")) sys_set_idle_hook(!strcmp(a[0], "on") ? idle_hook : 0);
    else if (!strcmp(w, "res")) resources((int)fk_value(a[0]));
    else if (!strcmp(w, "dump")) dump();
    else if (!strcmp(w, "screen")) { FILE *f = fopen("DUMP.TXT", "a"); if (f) { fprintf(f, "%s ", a[0]); screen(f); fclose(f); } }
    else return 0;
    return 1;
}
int kbd_take_space(void)                      /* Space latch: once per main-loop iteration (the quiet point) */
{
    int k, a;
    fk_frame();
    if (fk_next() == FK_KEY) fk_pop();       /* the key was held during this iteration */
    for (;;) {
        fk_cmd_ok = 1; k = fk_next(); fk_cmd_ok = 0;
        if (k != FK_CALL) break;
        k = fk_arg(0); a = fk_arg(1); fk_pop(); frozen = 1;
        if (k == FK_LOAD) save_read();
        else if (k == FK_SAVE) fk_log("save returned %d", save_write(a));
        else if (k == FK_SAVELEVEL) level_save_work(g_level);
        else if (k == FK_DUMP) dump();
        else if (k == FK_EXIT) { fk_log("exit %d", a); exit(a); }
        frozen = 0;
    }
    if (fk_next() == FK_END) fk_fail(1, "script exhausted in the main loop");
    return 0;
}
int pf_key_pending(void) { fk_count(2); sys_poll_quit(); return key_now() != 0; }
int pf_key_get(void)                      /* wait for a key */
{
    int c;
    for (;;) {
        fk_count(3); sys_poll_quit();
        if ((c = key_now()) != 0) { fk_pop(); return c; }
        if (fk_in_cmd && fk_auto_row >= 0) {
            if (++auto_keys > 200) fk_fail(5, "200 auto keys in one command: the game asks again and again");
            fk_log("auto key %d clock %lu", fk_auto_key, fk_clock); return fk_auto_key;
        }
        if (fk_next() == FK_END) fk_fail(3, "key wanted, script exhausted");
        fk_stall(); pf_ticks();
    }
}
void kbd_clear_held(void) { }
void kbd_restore_last_key(void) { }
extern short *mouse_read_status(void);
/* the key peek is also where mouse events arrive between the game's own polls: loops of the game that wait on the
   click ring and the keyboard only (the inventory, inventory_loop) get the script's clicks as the driver's interrupt
   would deliver them (tests/fake/mouse/mouse_c2.c) */
int pf_key_peek(void) { fk_count(1); sys_poll_quit(); mouse_read_status(); return key_now(); }
void __interrupt __far irq_divide_handler(void) { }
void irq_install(void) { g_irq_installed = 1; fk_clock = 1; fk_log("irq fake: install (nothing hooked)"); }
void irq_restore(void) { g_irq_installed = 0; }
int irq_installed(void) { return g_irq_installed; }
