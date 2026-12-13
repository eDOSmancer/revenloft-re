/* @host */
/* native.c - the platform interface written directly on the host (lane 5.K; native.h, docs/refactor/native-inventory.md):
   every pf_ function that the engine, res and game layers of a program call, and the tick count they share with the
   backend.  tools/port/sdlprog.py (BACKEND=direct) compiles this file once per program
   with that program's names (the names of the symbol database translated to its original ones, as glue.c) and links it
   in place of the DOS backend's objects (src/platform/dos: none of them is linked; lane 5.T: nor the mode-X code
   src/platform/video/vga_modex.c and the VGA model - the video services are video.c's).  Events come from events.c at the entry points; files go through the
   DOS-name layer (src/platform/host/dosfs.c: the game's names with drive letters, '\' and any case); memory is the C
   library's.  The behaviour is the DOS backend's on the machine of src/platform/sdl/machine.c, function by function -
   tests/sdl/t_contract.c runs the same calls against both.
   Shared with the DOS backend: the host table pf_set_host_ops / pf_host_* (src/platform/common/pfhost.c); the key state
   machine - the readers pf_key_*, the key events pf_input_poll, the key state (src/engine/input/keyread.c, keyev.c,
   keystate_data.c; lane 5.M).  Written here again (each one a few lines of the DOS file's C, listed in the inventory
   with the reason they are not shared yet): the mouse calls of mouse.c and mousedrv.c, the searches, drives and
   console of file.c, the services of services.c and printer.c.  Shared as well: the checked heap and the file handle
   wrappers (src/platform/common/heap.c, fileio.c).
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

/* ------------------------------------------------------------------ the keyboard and the clock (irq.c, irq_data.c) */
/* The key state and its readers are the engine's (src/engine/input/keyread.c, keystate_data.c: lane 5.M), linked by
   both backends; here what the DOS backend's interrupt shells do.  The tick count the engine's clock_on_tick counts: the
   type of the DOS backend's definition (irq_data.c). */
volatile int g_ticks = 0;
static unsigned char installed;

unsigned pf_ticks(void) { return (unsigned)g_ticks; }
/* the DOS backend sets the count with interrupts off and enables them after (an entry point): the same here */
void pf_ticks_set(int ticks) { pfn_hold(); g_ticks = ticks; pfn_release(0); }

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
/* the mouse driver record (lane 5.P): the DOS backend's one object, struct mouse_record g_mouse_driver of
   include/c1state.h / c2state.h (src/platform/dos/mouse_data.c, lane 5.J), defined here with the same type, so that
   its members lie at the same offsets and at the DOS map's place (tools/port/hostprog.py data_layout): pf_mouse_reset
   returns &present, which the engine keeps in g_mouse_state and reads as short[3] (present (-1), buttons, the SWIFT
   answer: 0, no such device here); pf_mouse_read_status returns &buttons, read as short[4] (buttons, a word no code
   writes, column, row: cursor_init / mouse_init_cursor take the start position from [2] / [3]) */
#if PF_PROG == 1
#include "c1state.h"
#else
#include "c2state.h"
#endif
struct mouse_record g_mouse_driver;
extern P32T(short) g_mouse_state;
short *pf_mouse_reset(void)
{
    int buttons;
    g_mouse_driver.present = (short)pfn_mouse_reset(&buttons);
    g_mouse_driver.button_count = (short)buttons;
    g_mouse_driver.swift = 0;                        /* no real-mode buffer, no SWIFT query: there is no such driver */
    pfn_point();
    return &g_mouse_driver.present;
}
int pf_mouse_present(void) { return *P32_GET(g_mouse_state); }
int pf_mouse_is_swift(void) { return P32_GET(g_mouse_state)[2] == 1; }
int pf_mouse_button_count(void) { if (*P32_GET(g_mouse_state)) return P32_GET(g_mouse_state)[1]; return 0; }
int pf_mouse_query_swift(void) { return 0; }
void pf_mouse_set_pos(int row, int col) { if (pf_mouse_present()) { pfn_point(); pfn_mouse_set(col * 2, row); } }
/* lane 5.X: the column range in pixels (include/pf_input.h pf_mouse_set_cols; the game's objects of this build call it in
   place of the driver-unit pf_mouse_set_range_x, which this backend does not have); events.c keeps the driver's half-pixel
   resolution, as set_pos, read_status and the event entry convert it */
void pf_mouse_set_cols(int lo, int hi) { if (pf_mouse_present()) { pfn_point(); pfn_mouse_range_x(lo * 2, hi * 2); } }
void pf_mouse_set_range_y(int lo, int hi) { if (pf_mouse_present()) { pfn_point(); pfn_mouse_range_y(lo, hi); } }
short *pf_mouse_read_status(void)
{
    int b, x, y;
    if (pf_mouse_present()) {
        pfn_mouse_status(&b, &x, &y);
        g_mouse_driver.buttons = (short)b;
        g_mouse_driver.row = (short)y;
        g_mouse_driver.col = (short)((short)x >> 1);
    }
    return &g_mouse_driver.buttons;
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
   what the DOS callback stub does: no second entry while one runs, the video module's state saved and restored (lane
   5.T: the direct backend's own video, video.c - there are no VGA registers to keep; the machine build keeps the VGA
   model's guard src/platform/host/mousecb.c) */
void pf_mouse_event_callback(int events, int buttons, int x, int y, short *extra)
{
    pf_host_mouse(events, buttons, y, x >> 1, extra);
}
static void on_mouse(int events, int buttons, int x, int y)
{
    static int busy; unsigned char state[PFN_VIDEO_STATE];
    if (busy) return;
    busy = 1;
    pfn_video_state(state, 1);
    pf_mouse_event_callback(events, buttons, x, y, 0);
    pfn_video_state(state, 0);
    busy = 0;
}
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

/* the checked heap (pf_mem_alloc / pf_mem_free / pf_mem_fatal_error) is shared: src/platform/common/heap.c (lane 5.M),
   over the C library's malloc / free (the SDL program: each run's own, src/platform/sdl/prog.c) */
unsigned pf_mem_largest(void) { return 0x1000000u; }

/* ------------------------------------------------------------------ files (file.c, services.c) */
/* the handle wrappers (open / create / read / write / seek / seek_entry / close / delete / exists) are shared:
   src/platform/common/fileio.c (lane 5.M), over the C library's names that the DOS-name layer serves here */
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
static struct find_t find_record;                 /* the search record of pf_find_first / pf_find_next / pf_file_size */
char *pf_find_first(const char *pattern, unsigned short attr) { if (_dos_findfirst(pattern, attr, &find_record)) return 0; return find_record.name; }
char *pf_find_next(void) { if (_dos_findnext(&find_record)) return 0; return find_record.name; }
unsigned char pf_find_attr(void) { return (unsigned char)find_record.attrib; }
long pf_file_size(const char *path) { if (_dos_findfirst(path, 0, &find_record) == 0) return (long)find_record.size; return -1; }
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
/* the video services (pf_video_*, include/pf_video.h and vpage.c's pf_video_page_base): video.c (lane 5.T) */

/* ------------------------------------------------------------------ the game pad (lane 6.H, FIX_B1131) */
#include "fixes.h"
#if FIX_B1131
#include "pf_pad.h"
/* include/pf_pad.h's reader: the state the front end last posted (src/platform/sdl/sdl.c: the first connected pad),
   shaped with the user's dead zone (pf_pad_from_raw), with the user's settings */
static int native_pad_read(struct pf_pad *pad)
{
    int raw[PF_PAD_AXES], s[PFN_PAD_SETTINGS], k; unsigned buttons;
    memset(pad, 0, sizeof *pad);
    pfn_pad_point();                        /* lane 6.N: the lock step's service point of a pad read */
    if (!pfn_pad_get(raw, &buttons, s)) return 0;
    pf_pad_from_raw(pad, raw, buttons, s[0]);
    pad->forward = s[1]; pad->turn = s[2]; pad->strafe = s[3]; pad->attack = (unsigned)s[4];
    pad->interact = (unsigned)s[5]; pad->prev = (unsigned)s[6]; pad->next = (unsigned)s[7];     /* lane 6.J */
    for (k = 0; k < 4; k++) pad->member[k] = (unsigned)s[8 + k];
    pad->step_delay = s[12]; pad->step_repeat = s[13]; pad->hold = s[14];
    pad->use = (unsigned)s[15]; pad->lhand = (unsigned)s[16]; pad->rhand = (unsigned)s[17]; pad->pause = s[18];   /* lane 6.K */
    pad->cast = (unsigned)s[19];            /* lane 6.L */
    pad->inventory = (unsigned)s[20]; pad->sheet = (unsigned)s[21]; pad->sheet_all = (unsigned)s[22]; pad->doll_order = s[23];   /* lane 6.N */
    pad->menu = (unsigned)s[24];            /* lane 6.O */
    pad->marker = s[25];                    /* lane 6.Q */
    pad->aim = s[26];                       /* lane 6.R */
    return 1;
}
int (*pf_pad_read)(struct pf_pad *pad) = native_pad_read;
/* lane 6.J: include/pf_overlay.h's setter - kept for the front end (src/platform/sdl/sdl.c draws it) */
#include "pf_overlay.h"
static void native_overlay_set(const struct pf_overlay_item *items, int n) { pfn_overlay_put(items, n); }
void (*pf_overlay_set)(const struct pf_overlay_item *items, int n) = native_overlay_set;
/* lane 6.K: the overlay's pictures, kept for the front end too */
void (*pf_overlay_image)(int slot, int w, int h, int key, const unsigned char *pixels) = pfn_overlay_image_put;
#endif
