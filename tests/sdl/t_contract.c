/* t_contract.c - the backend contract (phase 5, lane 5.K; tools/port/sdltest.py contract(), `make sdl-test`): the SAME
   calls of the platform interface against the DOS backend on the machine model (src/platform/dos irq.c, irq_data.c,
   mouse.c, mouse_data.c, mousedrv.c, services.c, intflag.c, mem.c, file.c on src/platform/sdl/machine.c) and against the
   direct backend (src/platform/native/native.c on events.c), per program; the test prints every result and sdltest.py
   requires the two outputs to be identical line for line (and a few lines to be what the DOS backend's source says).
   Both builds share src/platform/common (the host table) and the engine's kbd_on_key (src/engine/input/hwevent.c, the
   logic half of the keyboard handler), so the keyboard's bytes are judged by what the engine makes of them; since lane
   5.M also the key state machine (src/engine/input/keyread.c, keyev.c, keystate_data.c), so that the key lines are the
   same by construction and what is compared there is the delivery of the bytes (the machine's IRQ 1 against events.c).
   The file is compiled with the program's names (tools/port/sdltest.py translates it). */
#include <stdio.h>
#include <string.h>
#include "pf_host.h"
#include "pf_input.h"
#if !defined(PF_MOUSE_PIXELS)     /* lane 5.X: the DOS backend's form of the column range, as c1pf.h / c2pf.h define it */
#define pf_mouse_set_cols(lo, hi) pf_mouse_set_range_x((lo) * 2, (hi) * 2)
#endif

#ifdef CONTRACT_DIRECT
#define BACKEND "direct"
#else
#define BACKEND "machine"
#endif

/* the front end's calls (src/platform/sdl/machine.h; events.c answers the same) */
extern void pfm_init(int mode), pfm_program_start(int prog), pfm_post_timer(void), pfm_post_key(unsigned char b);
extern void pfm_post_mouse(int x, int y, int buttons, int mx, int my), pfm_service(void);
extern unsigned long pfm_dos_block_size(const void *p);
extern void pf_mouse_callback_host(int ax, int bx, int cx, int dx, int si);
extern int pfm_cb_ax, pfm_cb_bx, pfm_cb_cx, pfm_cb_dx, pfm_cb_si;

/* the platform interface (c1pf.h / c2pf.h declare these per program; the test declares what it calls) */
extern unsigned pf_ticks(void);
extern void pf_ticks_set(int);
extern void pf_irq_install(void), pf_irq_uninstall(void);
extern int pf_key_pending(void), pf_key_peek(void), pf_key_wait(void), pf_key_is_down(int), pf_shift_state(int);
extern int pf_key_take_space(void);
extern void pf_key_clear_held(void), pf_key_restore_last(void);
extern short *pf_mouse_reset(void), *pf_mouse_read_status(void);
extern int pf_mouse_present(void), pf_mouse_button_count(void), pf_mouse_is_swift(void);
extern void pf_mouse_set_pos(int, int), pf_mouse_set_range_x(int, int), pf_mouse_set_range_y(int, int);
extern void pf_mouse_install_callback(int);
extern void *pf_mem_alloc(int); extern void pf_mem_free(void *);
extern void *pf_dosmem_alloc(int, int *, unsigned short *); extern int pf_dosmem_free(int);
extern void pf_dos_print(char *);
extern int pf_boot_ticks(void);
extern int pf_file_open_read(const char *), pf_file_create(const char *), pf_file_read(void *, unsigned, int);
extern int pf_file_write(void *, unsigned, int); extern long pf_file_seek(long, int, int), pf_file_size(const char *);
extern void pf_file_close(int), pf_file_delete(const char *), pf_file_seek_entry(int, int);
#if PF_PROG == 2
extern int pf_dir_make(const char *), pf_dir_change(const char *); extern void pf_file_delete_fcb(const char *);   /* lane 5.Q */
#endif
extern void kbd_on_key(int scan);                       /* src/engine/input/hwevent.c */
extern volatile int g_ticks;
extern volatile unsigned char g_kbd_key;
extern unsigned char g_kbd_shift;
extern short *g_mouse_state;

/* what the engine's key logic posts (src/engine/input/queue.c: here only counted) */
int posted_quit, posted_space, posted_esc, posted_pause, posted_move;
void input_post_quit(void) { posted_quit++; }
void input_post_space(void) { posted_space++; }
void input_post_esc(void) { posted_esc++; }
void input_post_pause(void) { posted_pause++; }
void input_post_move(int key) { posted_move = key; }
/* the program's other variables the backends name (the no-mouse exit of mouse.c, the reclaim hook of mem.c, the mouse
   guard's copy of the video state) */
void *g_cfg; int g_snd_music_ready, g_snd_sfx_ready; int (*g_mem_reclaim)(int); short *g_mouse_state;
unsigned char g_vga_state[0x55];
void pf_audio_shutdown(int x) { (void)x; }
#ifndef CONTRACT_DIRECT
/* the mouse driver's far callback (the machine calls it with the driver's registers; glue.c in the SDL program) */
void pf_mouse_callback_stub(void) { pf_mouse_callback_host(pfm_cb_ax, pfm_cb_bx, pfm_cb_cx, pfm_cb_dx, pfm_cb_si); }
#endif

/* lane 5.M: what lies behind the key code table (tools/port/sdltest.py puts this block there in both builds, as the
   program's data lie behind it in the DOS map): the presses 59h..80h are looked up in it (B1064) */
int contract_behind[40] __attribute__((section(".data.contract_behind"))) = {
    0x7059, 0x705a, 0x705b, 0x705c, 0x705d, 0x705e, 0x705f, 0x7060, 0x7061, 0x7062, 0x7063, 0x7064, 0x7065, 0x7066,
    0x7067, 0x7068, 0x7069, 0x706a, 0x706b, 0x706c, 0x706d, 0x706e, 0x706f, 0x7070, 0x7071, 0x7072, 0x7073, 0x7074,
    0x7075, 0x7076, 0x7077, 0x7078, 0x7079, 0x707a, 0x707b, 0x707c, 0x707d, 0x707e, 0x707f, 0x7080 };

static int ticks_seen, polls, syncs, mouse_n;
static void on_tick(void) { ticks_seen++; g_ticks++; }
/* the readers' poll and sync: as the engine's (sys_poll_quit -> input_drain) they open a section and close it again
   (pf_irq_save / pf_irq_restore), where pending events are delivered */
static void on_poll(void) { polls++; pf_irq_restore(pf_irq_save()); }
static void on_sync(void) { syncs++; pf_irq_restore(pf_irq_save()); }
static void on_mouse(int event, int buttons, int row, int col, short *extra)
{
    mouse_n++;
    printf("  mouse event %d buttons %d row %d col %d extra %s\n", event, buttons, row, col, extra ? "set" : "0");
}

static void keys(const char *what, const unsigned char *b, int n)
{
    int k, pending, key, shift, peek, d48, d4b;
    for (k = 0; k < n; k++) pfm_post_key(b[k]);
    /* one call per statement: the order of the calls is the program's, not the compiler's argument order */
    pending = pf_key_pending(); key = g_kbd_key; shift = pf_shift_state(0xf);
    peek = pf_key_peek(); d48 = pf_key_is_down(0x48); d4b = pf_key_is_down(0x4b);
    printf("%s: pending %d key %02x shift %x peek %03x down48 %d down4b %d", what, pending, key, shift, peek, d48, d4b);
    printf(" quit %d space %d esc %d pause %d move %02x\n", posted_quit, posted_space, posted_esc, posted_pause, posted_move);
}

int main(int argc, char **argv)
{
    struct pf_host_ops ops; struct pf_event ev; int k, prog = argc > 1 ? argv[1][0] - '0' : 2;
    unsigned f1, f2; short *st; char text[16]; int seg, fd, n; unsigned short sel; unsigned char *p; char buf[16];
    static const unsigned char a_dn_up[] = { 0x1e, 0x9e }, shift_a[] = { 0x2a, 0x1e }, shift_up[] = { 0x9e, 0xaa },
        alt_q[] = { 0x38, 0x10 }, alt_up[] = { 0x90, 0xb8 }, space[] = { 0x39 }, space_up[] = { 0xb9 },
        pad_up_left[] = { 0x48, 0x4b }, pad_up_rel[] = { 0xc8 }, pad_left_rel[] = { 0xcb },
        grey_up[] = { 0xe0, 0x48 }, grey_up_rel[] = { 0xe0, 0xc8 }, f9[] = { 0x43, 0xc3 }, p_key[] = { 0x19, 0x99 },
        esc[] = { 0x01, 0x81 }, ctrl[] = { 0x1d, 0x36 }, ctrl_rel[] = { 0x9d, 0xb6 };
    setvbuf(stdout, 0, _IOLBF, 0);
    printf("contract CODE.%d (%s backend)\n", prog, BACKEND);
    memset(&ops, 0, sizeof ops);
    ops.on_tick = on_tick; ops.on_key = kbd_on_key; ops.on_mouse = on_mouse; ops.poll = on_poll; ops.sync = on_sync;
    pf_set_host_ops(&ops);
    pfm_init(1); pfm_program_start(prog);

    /* time */
    pf_irq_install();
    pfm_post_timer(); pfm_post_timer(); pfm_service();
    printf("ticks: seen %d count %u\n", ticks_seen, pf_ticks());
    pf_ticks_set(100); printf("ticks set 100: %u\n", pf_ticks());
    f1 = pf_irq_save(); pfm_post_timer(); pfm_service();
    printf("section: flags %03x, a tick posted inside: seen %d\n", f1, ticks_seen);
    f2 = pf_irq_save(); printf("nested section: flags %03x\n", f2);
    pf_irq_restore(f2); pfm_service(); printf("inner restore: seen %d\n", ticks_seen);
    pf_irq_restore(f1); printf("outer restore: seen %d count %u\n", ticks_seen, pf_ticks());
    printf("boot ticks (lock step): %d\n", pf_boot_ticks());

    /* the keyboard: bytes as the keyboard sends them, the readers' answers */
    keys("A down up", a_dn_up, 2);
    keys("Shift+A", shift_a, 2);
    printf("  wait %03x\n", pf_key_wait());
    keys("A up, Shift up", shift_up, 2);
    keys("Alt+Q", alt_q, 2);
    keys("Q up, Alt up", alt_up, 2);
    keys("Space", space, 1);
    n = pf_key_take_space(); printf("  take space %d", n); n = pf_key_take_space(); printf(", again %d\n", n);
    keys("Space up", space_up, 1);
    keys("keypad Up, Left held", pad_up_left, 2);
    keys("keypad Up released", pad_up_rel, 1);
    pf_key_restore_last(); printf("  restore last: key %02x\n", g_kbd_key);
    keys("keypad Left released", pad_left_rel, 1);
    keys("keypad Up, Left held again", pad_up_left, 2);
    pf_key_clear_held(); keys("held cleared", 0, 0);
    printf("  wait %03x\n", pf_key_wait());
    keys("grey Up (E0 48)", grey_up, 2);
    keys("grey Up released (E0 C8)", grey_up_rel, 2);
    keys("F9", f9, 2);
    keys("P", p_key, 2);
    keys("Esc", esc, 2);
    keys("Ctrl, right Shift", ctrl, 2);
    keys("Ctrl, right Shift released", ctrl_rel, 2);
    n = pf_input_poll(&ev, PF_INPUT_PEEK); printf("  input poll peek %d code %03x\n", n, ev.code);
    /* every scan code's key code (the code table): make, wait, break */
    for (k = 1; k < 0x59; k++) {
        unsigned char mk = (unsigned char)k, br = (unsigned char)(k | 0x80);
        pf_key_clear_held();
        pfm_post_key(mk);
        if (pf_key_pending()) { n = pf_key_wait(); printf("scan %02x: code %03x", k, n); }
        else printf("scan %02x: none", k);
        pfm_post_key(br); pfm_service(); n = pf_input_poll(&ev, PF_INPUT_PEEK);
        printf(" after break: peek %d %03x shift %x\n", n, ev.code, pf_shift_state(0xf));
    }
    /* lane 5.M: the presses 59h..80h - the readers look the key up behind the 89-entry code table (B1064, pinned: what
       lies there is the link's; here contract_behind in both builds); 80h has no break (its break is 80h, a press) */
    for (k = 0x59; k <= 0x80; k++) {
        pf_key_clear_held();
        pfm_post_key((unsigned char)k);
        if (pf_key_pending()) { n = pf_key_wait(); printf("scan %02x: code %03x", k, n); }
        else printf("scan %02x: none", k);
        if (k < 0x80) { pfm_post_key((unsigned char)(k | 0x80)); pfm_service(); }
        n = pf_input_poll(&ev, PF_INPUT_PEEK);
        printf(" after break: peek %d %03x shift %x\n", n, ev.code, pf_shift_state(0xf));
    }
    pfm_post_key(0x38); pfm_post_key(0xb8); pfm_post_key(0x2a); pfm_post_key(0xaa); pfm_post_key(0x36); pfm_post_key(0xb6);
    pfm_post_key(0x1d); pfm_post_key(0x9d); pfm_service(); pf_key_clear_held();
    printf("polls and syncs: %s\n", polls > 0 && syncs > 0 ? "both run" : "missing");

    /* the mouse */
    g_mouse_state = pf_mouse_reset();
    k = pf_mouse_present() != 0; n = pf_mouse_button_count(); printf("mouse: present %d buttons %d", k, n);
    n = pf_mouse_is_swift(); printf(" swift %d\n", n);
    st = pf_mouse_read_status(); printf("status at reset: buttons %d col %d row %d\n", st[0], st[2], st[3]);
    /* lane 5.P: one record (struct mouse_record g_mouse_driver): the status words lie 3 words behind the reset words */
    printf("mouse record: status words %d bytes behind the reset words\n", (int)((char *)st - (char *)g_mouse_state));
    /* lane 5.X: the column range in pixels (include/pf_input.h: the DOS backend's pf_mouse_set_range_x with both ends
       doubled, the direct backend's own pf_mouse_set_cols) */
    pf_mouse_set_range_y(0, 0xc7); pf_mouse_set_cols(0, 0x13f); pf_mouse_set_pos(0xc8, 0xa0);
    st = pf_mouse_read_status(); printf("status after set pos 200, 160: buttons %d col %d row %d\n", st[0], st[2], st[3]);
    pf_mouse_set_cols(0x13f, 8); pf_mouse_set_pos(5, 2);
    st = pf_mouse_read_status(); printf("range swapped, pos 5, 2: col %d row %d\n", st[2], st[3]);
    pf_mouse_set_cols(0, 0x13f);
    pf_mouse_install_callback(0x1f);
    pfm_post_mouse(100 * 65536 / 639 + 1, 50 * 65536 / 200 + 1, 1, 4, -6); pfm_service();
    st = pf_mouse_read_status(); printf("after a left press: buttons %d col %d row %d events %d\n", st[0], st[2], st[3], mouse_n);
    pfm_post_mouse(100 * 65536 / 639 + 1, 50 * 65536 / 200 + 1, 2, 0, 0); pfm_service();
    pfm_post_mouse(65535, 65535, 0, 2, 2); pfm_service();
#if PF_PROG == 2
    { extern void pf_mouse_get_motion(int *, int *); int dr, dc;
      pf_mouse_get_motion(&dr, &dc); printf("motion: rows %d cols %d\n", dr, dc);
      pf_mouse_get_motion(&dr, &dc); printf("motion again: rows %d cols %d\n", dr, dc); }
#endif
    pf_mouse_install_callback(4);
    pfm_post_mouse(0, 0, 1, 0, 0); pfm_service(); pfm_post_mouse(0, 0, 0, 0, 0); pfm_service();
    printf("mask 4 (left up only): events %d\n", mouse_n);
    pf_mouse_install_callback(0x1f);
    f1 = pf_irq_save(); pfm_post_mouse(30000, 30000, 0, 0, 0); pfm_service(); printf("mouse inside a section: events %d\n", mouse_n);
    pf_irq_restore(f1); printf("after the section: events %d\n", mouse_n);

    /* memory */
    p = pf_mem_alloc(100); printf("mem alloc: magic %08x\n", *(unsigned *)(p - 4));
    pf_mem_free(p);
    p = pf_dosmem_alloc(1000, &seg, &sel);
    printf("dos memory: %s, zero %d, extent %lu\n", p ? "block" : "none", p ? p[999] == 0 && p[0] == 0 : -1, p ? pfm_dos_block_size(p) : 0);
    n = pf_dosmem_free(sel); printf("dos memory free: %d", n); n = pf_dosmem_free(sel); printf(", again %d\n", n);

    /* files and the console */
    strcpy(text, "a$b"); pf_dos_print(text); printf("\nprint: the string after: %s\n", text);
    printf("open missing: %d\n", pf_file_open_read("NOSUCH.DAT"));
    fd = pf_file_create("CONTRACT.TMP");
    { int tab[4] = { 3, 16, 20, 24 }; char d[12] = "ABCDEFGHIJKL"; pf_file_write(tab, 16, fd); pf_file_write(d, 12, fd); }
    pf_file_close(fd);
    printf("size %ld\n", pf_file_size("contract.tmp"));
    fd = pf_file_open_read("CONTRACT.TMP"); pf_file_seek_entry(1, fd); n = pf_file_read(buf, 4, fd); buf[4] = 0;
    printf("entry 1: %d bytes %s", n, buf); printf(", at %ld\n", pf_file_seek(0, 1, fd));
    pf_file_close(fd); pf_file_delete("CONTRACT.TMP"); printf("deleted: size %ld\n", pf_file_size("CONTRACT.TMP"));
    /* lane 5.Q: a directory emptied as the launcher R.EXE empties WORK and the game's save slots empty theirs
       (src/res/slotdir.c res_slot_clear: into the directory, the FCB delete of drive 0 and eleven '?', back by "..");
       a file beside the directory stays (CODE.2: CODE.1 has no directory calls) */
#if PF_PROG == 2
    { static const char request[12] = { 0, '?', '?', '?', '?', '?', '?', '?', '?', '?', '?', '?' }; int k;
      static const char *const names[3] = { "CWORK\\LEV022.DAT", "CWORK\\SAVE.DAT", "CWORK\\X" };
      pf_dir_make("CWORK");                       /* (made by an earlier run of the test: kept) */
      for (k = 0; k < 3; k++) { fd = pf_file_create(names[k]); pf_file_write(text, 3, fd); pf_file_close(fd); }
      fd = pf_file_create("CKEEP.DAT"); pf_file_write(text, 2, fd); pf_file_close(fd);
      printf("dir files: %ld %ld %ld\n", pf_file_size(names[0]), pf_file_size(names[1]), pf_file_size(names[2]));
      printf("dir change in: %d", pf_dir_change("CWORK")); pf_file_delete_fcb(request); printf(", back: %d\n", pf_dir_change(".."));
      printf("dir emptied: %ld %ld %ld, beside it: %ld\n", pf_file_size(names[0]), pf_file_size(names[1]), pf_file_size(names[2]), pf_file_size("CKEEP.DAT"));
      pf_file_delete("CKEEP.DAT"); }
#endif
    pf_irq_uninstall();
    pfm_post_timer(); pfm_service(); printf("uninstalled: seen %d\n", ticks_seen);
    printf("contract done\n");
    return 0;
}
