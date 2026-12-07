/* @host */
/* native.c - the platform interface written directly on the host (lane 5.K; native.h, docs/refactor/native-inventory.md):
   every pf_ function that the engine, res and game layers of a program call, and the five variables of the keyboard and
   the clock they share with the backend.  tools/port/sdlprog.py (BACKEND=direct) compiles this file once per program
   with that program's names (the names of the symbol database translated to its original ones, as glue.c) and links it
   in place of the DOS backend's objects (src/platform/dos: none of them is linked but the mode-X primitives
   vga_modex.c on the VGA model, decision 6).  Events come from events.c at the entry points; files go through the
   DOS-name layer (src/platform/host/dosfs.c: the game's names with drive letters, '\' and any case); memory is the C
   library's.  The behaviour is the DOS backend's on the machine of src/platform/sdl/machine.c, function by function -
   tests/sdl/t_contract.c runs the same calls against both.
   Shared with the DOS backend (src/platform/common): the host table pf_set_host_ops / pf_host_* (pfhost.c) and the
   key events pf_input_poll (keyev.c).  Written here again (each one a few lines of the DOS file's C, listed in the
   inventory with the reason they are not shared yet): the key readers of irq.c, the mouse calls of mouse.c and
   mousedrv.c, the checked heap of mem.c, the file wrappers of file.c, the services of services.c and printer.c.
   PF_PROG (1 or 2): the program (sdlprog.py defines it); a name the program does not have stays unused there. */
#include <stdio.h>
#include <string.h>
#include <dos.h>
#include <io.h>
#include <direct.h>
#include "native.h"

#if PF_PROG != 1 && PF_PROG != 2
#error PF_PROG must be 1 or 2
#endif

extern void pf_host_tick(void), pf_host_key(int), pf_host_poll(void), pf_host_sync(void), pf_host_set_mode(int);
extern void pf_host_mouse(int event, int buttons, int row, int col, short *extra);
extern void pf_host_exit(int), pf_host_fatal(char *), pf_host_warn(char *, int);
extern void pf_mouse_callback_host(int ax, int bx, int cx, int dx, int si);   /* src/platform/host/mousecb.c */

/* ------------------------------------------------------------------ the keyboard and the clock (irq.c, irq_data.c) */
/* The variables the engine shares with the backend, under their names (the engine's kbd_on_key writes the current key,
   the shift bits and the last move key; its clock_on_tick counts g_ticks; its input queue takes the Space flag): the
   types of the DOS backend's definitions (irq_data.c).  The held-key list is the backend's own. */
#if PF_PROG == 1
volatile unsigned char g_kbd_key = 0, g_kbd_last_move_key = 0;
unsigned char g_kbd_shift = 0, g_kbd_space_flag = 0;
static volatile unsigned char held_keys[24], held_count;
#else
volatile unsigned char g_kbd_key = 0, g_kbd_space_flag = 0;
unsigned char g_kbd_last_move_key = 0, g_kbd_shift = 0;
static unsigned char held_keys[12]; static volatile unsigned char held_count;
#endif
volatile int g_ticks = 0;
static unsigned char installed;
/* the key code of each scan code (ASCII, 0x100 + scan code, 0 none): the DOS backend's table under its name, so that
   the program's data puts it where the DOS build's map has it - the readers index it without a bound and a press of
   59h..80h reads behind it what the link put there (B1064, pinned: docs/refactor/original-bugs.md) */
int g_kbd_code_table[89] = {
    0, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 8, 9,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49, 0x4f, 0x50, 0x5b, 0x5d, 0xd, 0x11d, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0x3b, 0x27, 0x60, 0x12a, 0x5c, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0x2c, 0x2e, 0x2f, 0x136, 0x2a, 0x138, 0x20, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e, 0x13f,
    0x140, 0x141, 0x142, 0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14a, 0x14b, 0x14c, 0x14d, 0x14e, 0x14f,
    0x150, 0x151, 0x152, 0x153, 0, 0x154, 0, 0x157, 0x158
};

unsigned pf_ticks(void) { return (unsigned)g_ticks; }
/* the DOS backend sets the count with interrupts off and enables them after (an entry point): the same here */
void pf_ticks_set(int ticks) { pfn_hold(); g_ticks = ticks; pfn_release(0); }

void pf_key_held_remove(int key)
{
    int k;
    for (k = 0; k < held_count; k++) {
        if (held_keys[k] == key) {
            memmove((void *)&held_keys[k], (void *)&held_keys[k + 1], held_count - k - 1);
            held_count--;
            break;
        }
    }
    if (held_count == 0) g_kbd_key = 0;
    else g_kbd_key = held_keys[held_count - 1];
    g_kbd_last_move_key = g_kbd_key;
}
void pf_key_held_add(int key)
{
    int k;
    for (k = 0; k < held_count; k++) if (held_keys[k] == key) { pf_key_held_remove(key); break; }
    held_keys[held_count] = (unsigned char)key;
    held_count++;
    g_kbd_key = (unsigned char)key;
    g_kbd_last_move_key = g_kbd_key;
}
int pf_key_is_down(int key)
{
    int k, down = 0;
    for (k = 0; k < held_count; k++) if (held_keys[k] == key) { down = 1; break; }
    pf_host_sync();
    return down;
}
void pf_key_empty_stub(void) { }
int pf_shift_state(int mask) { int bits = g_kbd_shift & mask; pf_host_sync(); return bits; }
int pf_key_take_space(void) { int flag; pf_host_sync(); flag = g_kbd_space_flag; g_kbd_space_flag = 0; return flag; }
int pf_key_pending(void) { int pending; pf_host_poll(); pending = g_kbd_key != 0; pf_host_sync(); return pending; }
int pf_key_wait(void)
{
    int code;
    while (g_kbd_key == 0) pf_host_poll();
    code = g_kbd_code_table[g_kbd_key];
    g_kbd_key = 0;
    pf_host_sync();
    return code;
}
void pf_key_clear_held(void) { held_count = 0; g_kbd_last_move_key = 0; pf_host_sync(); }
void pf_key_restore_last(void) { g_kbd_key = g_kbd_last_move_key; pf_host_sync(); g_kbd_space_flag = 0; }
int pf_key_peek(void) { int code; pf_host_poll(); code = g_kbd_code_table[g_kbd_key]; pf_host_sync(); return code; }

/* the handlers: what the DOS shells hand the engine (the timer: the tick, then the BIOS's own count - events.c; the
   keyboard: the byte as port 60h gave it, every byte, prefixes included) */
static void on_tick(void) { pf_host_tick(); }
static void on_key(int byte) { pf_host_key(byte); }
static const struct pfn_handlers handlers = { on_tick, on_key };
void pf_irq_install(void) { if (!installed) { pfn_attach(&handlers); installed = 1; } }
void pf_irq_uninstall(void) { if (installed) { pfn_attach(0); installed = 0; } }
int pf_irq_installed(void) { return installed; }

/* the processor flags of the DOS backend's section (intflag.c): here an opaque state of the delivery with the same
   values (bit 9 set: delivery was open), so that the contract tests compare them */
unsigned pf_irq_save(void) { return pfn_hold() ? 0x002u : 0x202u; }
void pf_irq_restore(unsigned flags) { pfn_release(!((flags >> 9) & 1)); }
void pf_irq_disable(void) { pfn_hold(); }
void pf_irq_enable(void) { pfn_release(0); }

/* the time of day in timer ticks (the BIOS count at 40:6Ch on DOS: the random seed) */
int pf_boot_ticks(void) { return (int)pfn_day_ticks(); }

/* ------------------------------------------------------------------ the mouse (mouse.c, mousedrv.c, services.c) */
/* the record pf_mouse_reset returns (the engine keeps its address in g_mouse_state): present (-1), buttons, the SWIFT
   answer (0: no such device here); the record pf_mouse_read_status returns: buttons, a word no code writes, column, row */
extern short *g_mouse_state;
static short mouse_record[3], status_record[4];
short *pf_mouse_reset(void)
{
    int buttons;
    mouse_record[0] = (short)pfn_mouse_reset(&buttons);
    mouse_record[1] = (short)buttons;
    mouse_record[2] = 0;                             /* no real-mode buffer, no SWIFT query: there is no such driver */
    pfn_point();
    return mouse_record;
}
int pf_mouse_present(void) { return *g_mouse_state; }
int pf_mouse_is_swift(void) { return g_mouse_state[2] == 1; }
int pf_mouse_button_count(void) { if (*g_mouse_state) return g_mouse_state[1]; return 0; }
int pf_mouse_query_swift(void) { return 0; }
void pf_mouse_set_pos(int row, int col) { if (pf_mouse_present()) { pfn_point(); pfn_mouse_set(col * 2, row); } }
void pf_mouse_set_range_x(int lo, int hi) { if (pf_mouse_present()) { pfn_point(); pfn_mouse_range_x(lo, hi); } }
void pf_mouse_set_range_y(int lo, int hi) { if (pf_mouse_present()) { pfn_point(); pfn_mouse_range_y(lo, hi); } }
short *pf_mouse_read_status(void)
{
    int b, x, y;
    if (pf_mouse_present()) {
        pfn_mouse_status(&b, &x, &y);
        status_record[0] = (short)b;
        status_record[3] = (short)y;
        status_record[2] = (short)((short)x >> 1);
    }
    return status_record;
}
void pf_mouse_get_motion(int *drow, int *dcol)
{
    int mx, my;
    pfn_point();
    pfn_mouse_motion(&mx, &my);
    *drow = (short)my;
    *dcol = (short)mx;
}
/* the mouse entry: the event in screen coordinates (row = y, column = x / 2) to the engine (pf_host_mouse), around it
   what the DOS callback stub does: the video module's state and the VGA registers the cursor drawing changes saved and
   restored (src/platform/host/mousecb.c, the VGA model's guard), which calls pf_mouse_event_callback */
void pf_mouse_event_callback(int events, int buttons, int x, int y, short *extra)
{
    pf_host_mouse(events, buttons, y, x >> 1, extra);
}
static void on_mouse(int events, int buttons, int x, int y) { pf_mouse_callback_host(events, buttons, x, y, 0); }
void pf_mouse_install_callback(int event_mask) { pfn_point(); pfn_mouse_attach(event_mask, on_mouse); }

/* ------------------------------------------------------------------ memory (mem.c) */
/* DOS memory: on DOS conventional memory below 1 MB for the sound drivers' buffers; here an ordinary block, the size
   rounded as DPMI 0100h rounds it (paragraphs, one spare), freed at the program's end; *seg and *sel name it */
void *pf_dosmem_alloc(int size, int *seg, unsigned short *sel)
{
    unsigned h; void *p = pfn_block_alloc((unsigned)((size + 16) / 16) * 16u, &h);
    if (!p) return 0;
    *sel = (unsigned short)h; *seg = (int)(h << 16);
    return p;
}
int pf_dosmem_free(int sel) { return pfn_block_free((unsigned)(sel & 0xffff)); }

/* the checked heap: a 10-byte header with the magic word at +6; when malloc fails the reclaim hook of the resource
   cache (g_mem_reclaim) frees step by step, stage 2 fails fatally */
extern int (*g_mem_reclaim)(int);
extern void pf_dos_print(char *);
void pf_mem_fatal_error(void)
{
    pf_host_set_mode(0xff);
    pf_dos_print("Terminal Error: Trouble in memory management.\n\r");
    pf_mouse_reset();
    pf_irq_uninstall();
    pf_host_exit(10);
}
void *pf_mem_alloc(int size)
{
    char *block; unsigned char stage = 0;
    do {
        block = malloc(size + 10);
        if (block == 0 && (g_mem_reclaim == 0 || g_mem_reclaim(stage) == 0)) {
            if (stage == 2) pf_mem_fatal_error();
            else stage++;
        }
    } while (block == 0);
    *(int *)(block + 6) = 0x12345678;
    return block + 10;
}
void pf_mem_free(void *block)
{
    char *header = (char *)block - 10;
    if (header == 0) { pf_host_warn("Memory Warning: Attempt to free NULL pointer", 0); return; }
    if (*(int *)(header + 6) == (int)0xabcdef98) { pf_host_fatal("Attempt to free dealloc ptr."); return; }
    if (*(int *)(header + 6) != 0x12345678) { pf_host_fatal("Attempt to free unalloc ptr."); return; }
    *(int *)(header + 6) = (int)0xabcdef98;
    free(header);
}
unsigned pf_mem_largest(void) { return 0x1000000u; }

/* ------------------------------------------------------------------ files (file.c, services.c) */
/* the console: DOS function 09h prints up to a '$': a '$' inside the text becomes '*' (in the caller's string, for
   good), the end is '$' for the call and 0 again after it */
void pf_dos_print(char *str)
{
    char *end = str;
    while (*end) { if (*end == '$') *end = '*'; end++; }
    *end = '$';
    fwrite(str, 1, (size_t)(end - str), stdout);
    *end = 0;
}
int pf_file_exists(const char *path, unsigned short mode) { return access(path, mode) == 0; }
static struct find_t find_record;                 /* the search record of pf_find_first / pf_find_next / pf_file_size */
char *pf_find_first(const char *pattern, unsigned short attr) { if (_dos_findfirst(pattern, attr, &find_record)) return 0; return find_record.name; }
char *pf_find_next(void) { if (_dos_findnext(&find_record)) return 0; return find_record.name; }
unsigned char pf_find_attr(void) { return (unsigned char)find_record.attrib; }
long pf_file_size(const char *path) { if (_dos_findfirst(path, 0, &find_record) == 0) return (long)find_record.size; return -1; }
int pf_file_open_read(const char *name) { return open(name, O_RDONLY | O_BINARY); }
int pf_file_open_rw(const char *name) { return open(name, O_RDWR | O_BINARY); }
int pf_file_create(const char *name) { return creat(name, S_IRUSR | S_IWUSR); }
void pf_file_close(int fd) { close(fd); }
int pf_file_read(void *buf, unsigned count, int fd) { return read(fd, buf, count); }
int pf_file_write(void *buf, unsigned count, int fd) { return write(fd, buf, count); }
long pf_file_seek(long pos, int whence, int fd) { return lseek(fd, pos, whence); }
void pf_file_seek_entry(int index, int fd)
{
    int offset = 0;
    lseek(fd, index * 4 + 4, 0);
    read(fd, &offset, 4);
    lseek(fd, offset, 0);
}
void pf_file_delete(const char *path) { unlink(path); }
int pf_dir_make(const char *path) { return mkdir(path); }
int pf_drive_set(int drive) { unsigned n; _dos_setdrive((unsigned)drive, &n); return (int)n; }
unsigned pf_drive_get(void) { unsigned d; _dos_getdrive(&d); return d; }

/* the save slots' directory functions (services.c) */
struct pf_find { char backend[30]; char name[13]; };
typedef char pf_find_fits[sizeof(struct pf_find) >= sizeof(struct find_t) && offsetof(struct pf_find, name) == offsetof(struct find_t, name) ? 1 : -1];
int pf_find_open(const char *pattern, struct pf_find *f) { return _dos_findfirst(pattern, 0, (struct find_t *)f) == 0; }
int pf_find_more(struct pf_find *f) { return _dos_findnext((struct find_t *)f) == 0; }
int pf_dir_change(const char *path) { return chdir(path); }
extern void fcb_delete(const char *fcb);     /* the DOS-name layer: the files an FCB request names */
void pf_file_delete_fcb(const char *request) { fcb_delete(request); }
int pf_disk_free(unsigned *bytes)
{
    struct diskfree_t d; unsigned n;
    if (_dos_getdiskfree(0, &d) != 0) return -1;
    n = d.bytes_per_sector; n *= d.sectors_per_cluster; n *= d.avail_clusters;
    *bytes = n;
    return 0;
}

/* ------------------------------------------------------------------ the rest (services.c, printer.c, criterr.c, vpage.c) */
void pf_critical_error_install(void) { }     /* no DOS critical errors: a failing file call returns its error */
void pf_speaker_on(unsigned hz) { (void)hz; }   /* no PC speaker (the machine's sound() is a counted no-op as well) */
void pf_speaker_off(void) { }
void pf_mixer_write(int io_base, int reg, int value) { (void)io_base; (void)reg; (void)value; }   /* no sound card */
int pf_printer_ready(void) { return 0; }     /* no printer (the machine's BIOS answers "busy") */
FILE *pf_printer_stream(void) { return stdprn; }
void pf_printer_put(int c) { fputc(c, pf_printer_stream()); }
void pf_printer_flush(void) { fflush(pf_printer_stream()); }
/* the mode-X module (src/platform/dos/vga_modex.c, kept on the VGA model) writes the CRTC start address with
   interrupts off (_disable / _enable of the C library on DOS): here a held section of the delivery, whose end is an
   entry point as the sti is on DOS; no other object of the program calls them (tools/port/sdlprog.py direct_check) */
void _disable(void) { pfn_hold(); }
void _enable(void) { pfn_release(0); }
/* the video page's address in the VGA model's window (mode X: 0xa0000 + page * 0x8000) */
unsigned long pf_video_page_base(int page) { return 0xa0000UL + ((unsigned long)page << 15); }
