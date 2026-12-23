/* @host */
/* events.c - the direct backend's events (lane 5.K; native.h): what the front end posts, queued and delivered to the
   running program on its own thread at the backend's entry points, and the front end's API of
   src/platform/sdl/machine.h for this configuration (`make SDL=1 BACKEND=direct`: tools/port/sdlprog.py links this
   file in place of machine.c).

   Delivery.  The front end (the SDL thread; the test script) posts the timer's ticks, the keyboard's bytes and the
   mouse's changes into a queue (one consumer: the program's thread).  The program gets them only when it calls the
   backend: at every entry point (native.c: the tick counter's reads through the glue, the key and mouse calls, the
   release of a held section - pf_irq_restore, pf_irq_enable -, the AIL adapter's calls) the queue is delivered, one
   event after the other, unless the program holds the delivery (pfn_hold: the sections the interrupt flag protected
   on DOS) or a handler runs (a handler is never entered twice; an event posted meanwhile waits for the next entry
   point).  No signal, no interrupt flag, no vector table: the handlers are the program's functions that native.c
   attaches (pfn_attach, pfn_mouse_attach).  Every wait loop of the game reaches an entry point on every pass
   (docs/refactor/native-inventory.md section 4); what has none - a long load, a C library call - delays the events
   it overlaps (they are counted as late in pfm_stats, not lost).

   Two time modes as the machine's: real time (the front end posts the timer at 18.2065 Hz of wall time) and lock
   step (the tests: every read of the tick counter is one timer tick, delivered before the read; the script's input
   is posted at the service points - src/platform/sdl/script.c - and delivered at once). */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include "machine.h"
#include "native.h"
#include "fixes.h"

/* ------------------------------------------------------------------ time mode, the program's thread */
static int mode = PFM_REALTIME;
static struct timespec t0;
void (*pfm_point_hook)(int kind);
int (*pfm_cursor_at)(int x, int y);
struct pfm_stats pfm_stats;
int pfm_mode(void) { return mode; }
static unsigned long long now_ns(void)
{
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned long long)(t.tv_sec - t0.tv_sec) * 1000000000ULL + (unsigned long long)(t.tv_nsec - t0.tv_nsec);
}
void pfm_init(int m) { mode = m; clock_gettime(CLOCK_MONOTONIC, &t0); }
void pfm_bind_game_thread(void) { }
/* one way of delivery only: at the entry points (the machine's PFM_DELIVER_SYNC without its signal); a request for the
   signal is refused with a note */
void pfm_set_delivery(int d)
{
    if (d != PFM_DELIVER_SYNC) fprintf(stderr, "ravenloft: the direct backend delivers events at its entry points only (--irq sync)\n");
}
int pfm_delivery(void) { return PFM_DELIVER_SYNC; }
void pfm_safety_net(unsigned long long after_ns) { (void)after_ns; }   /* no signal: nothing to send */

/* ------------------------------------------------------------------ the queue */
enum { EV_TIMER = 1, EV_KEY, EV_MOUSE };
struct ev { int kind, a, b, c, d, e; unsigned long long t; };
#define QN 4096
static struct ev q[QN];
static volatile unsigned qhead, qtail;      /* qhead: written by the producers (under qlock), qtail by the consumer */
static pthread_mutex_t qlock = PTHREAD_MUTEX_INITIALIZER;
static int held, in_handler;
static int pending(void) { return __atomic_load_n(&qhead, __ATOMIC_ACQUIRE) != qtail; }

static void post(const struct ev *e0)
{
    struct ev e = *e0; int k = e.kind - 1;
    e.t = now_ns();
    pthread_mutex_lock(&qlock);
    if (qhead - __atomic_load_n(&qtail, __ATOMIC_ACQUIRE) < QN) {
        q[qhead % QN] = e;
        __atomic_store_n(&qhead, qhead + 1, __ATOMIC_RELEASE);
        pfm_stats.posted[k]++;
    } else pfm_stats.dropped[k]++;
    pthread_mutex_unlock(&qlock);
}
void pfm_post_timer(void) { struct ev e = { EV_TIMER, 0, 0, 0, 0, 0, 0 }; post(&e); }
void pfm_post_key(unsigned char byte) { struct ev e = { EV_KEY, byte, 0, 0, 0, 0, 0 }; post(&e); }
void pfm_post_mouse(int x, int y, int buttons, int mx, int my) { struct ev e = { EV_MOUSE, x, y, buttons, mx, my, 0 }; post(&e); }
#if FIX_B1131
/* lane 6.H (FIX_B1131): the game pad - a state, not events: the front end's last post is what the program reads at its
   next look (once per world step); the settings with it */
#include "pf_pad.h"
#include "pf_overlay.h"
static pthread_mutex_t padlock = PTHREAD_MUTEX_INITIALIZER;
static int pad_present, pad_axis[6], pad_settings[PFM_PAD_SETTINGS] = { PF_PAD_DEADZONE, PF_PAD_FORWARD, PF_PAD_TURN, PF_PAD_STRAFE,
    PF_PAD_ATTACK, PF_PAD_INTERACT, PF_PAD_PREV, PF_PAD_NEXT, PF_PAD_MEMBER1, PF_PAD_MEMBER2, PF_PAD_MEMBER3, PF_PAD_MEMBER4,
    PF_PAD_STEP_DELAY, PF_PAD_STEP_REPEAT, PF_PAD_HOLD, PF_PAD_USE, PF_PAD_LHAND, PF_PAD_RHAND, PF_PAD_PAUSE,
    PF_PAD_CAST, PF_PAD_INVENTORY, PF_PAD_SHEET, PF_PAD_SHEET_ALL, PF_PAD_DOLL_ORDER, PF_PAD_MENU, PF_PAD_MARKER,
    PF_PAD_AIM };   /* include/pf_pad.h's defaults */
static unsigned pad_buttons;
void pfm_pad_post(int present, const int axis[6], unsigned buttons)
{
    pthread_mutex_lock(&padlock);
    pad_present = present; memcpy(pad_axis, axis, sizeof pad_axis); pad_buttons = buttons;
    pthread_mutex_unlock(&padlock);
}
void pfm_pad_settings(const int s[PFM_PAD_SETTINGS])
{
    pthread_mutex_lock(&padlock);
    memcpy(pad_settings, s, sizeof pad_settings);
    pthread_mutex_unlock(&padlock);
}
/* lane 6.N: the program reads the pad (native.c) - in lock step a service point (src/platform/sdl/script.c: the script's
   pad commands may run there, also inside the game's own loops, the inventory's) */
void pfn_pad_point(void) { if (mode == PFM_LOCKSTEP && pfm_point_hook) pfm_point_hook(PFM_POINT_PAD); }
int pfn_pad_get(int axis[6], unsigned *buttons, int settings[PFM_PAD_SETTINGS])
{
    int p;
    pthread_mutex_lock(&padlock);
    p = pad_present; memcpy(axis, pad_axis, sizeof pad_axis); *buttons = pad_buttons; memcpy(settings, pad_settings, sizeof pad_settings);
    pthread_mutex_unlock(&padlock);
    return p;
}
/* lane 6.J: the overlay (include/pf_overlay.h) - set by the program (native.c), drawn by the front end (pfm_overlay_get) */
static struct pf_overlay_item ovl[PF_OVERLAY_MAX]; static int novl;
void pfn_overlay_put(const struct pf_overlay_item *items, int n)
{
    if (n < 0) n = 0;
    if (n > PF_OVERLAY_MAX) n = PF_OVERLAY_MAX;
    pthread_mutex_lock(&padlock);
    memcpy(ovl, items, sizeof ovl[0] * (size_t)n); novl = n;
    pthread_mutex_unlock(&padlock);
}
/* a program ended (src/app/sdl/main.c): what it left set is gone - the title menu leaves for character creation with
   game_exit, its highlight still set (the owner's report of 2026-12-23) */
void pfm_overlay_clear(void)
{
    pthread_mutex_lock(&padlock);
    novl = 0;
    pthread_mutex_unlock(&padlock);
}
int pfm_overlay_get(struct pf_overlay_item *items, int max)
{
    int n;
    pthread_mutex_lock(&padlock);
    n = novl < max ? novl : max;
    memcpy(items, ovl, sizeof ovl[0] * (size_t)n);
    pthread_mutex_unlock(&padlock);
    return n;
}
/* lane 6.K: the overlay's pictures (include/pf_overlay.h pf_overlay_image) - set by the program, read by the front end
   with a count of the changes, so that it converts a picture only when it changed */
static struct { int w, h, key; unsigned version; unsigned char pix[PF_OVL_IMAGE_MAX * PF_OVL_IMAGE_MAX]; } img[PF_OVERLAY_IMAGES];
void pfn_overlay_image_put(int slot, int w, int h, int key, const unsigned char *pixels)
{
    if (slot < 0 || slot >= PF_OVERLAY_IMAGES) return;
    pthread_mutex_lock(&padlock);
    if (w < 1 || h < 1 || w > PF_OVL_IMAGE_MAX || h > PF_OVL_IMAGE_MAX || !pixels) w = h = 0;
    img[slot].w = w; img[slot].h = h; img[slot].key = key;
    if (w) memcpy(img[slot].pix, pixels, (size_t)(w * h));
    img[slot].version++;
    pthread_mutex_unlock(&padlock);
}
unsigned pfm_overlay_image_get(int slot, int *w, int *h, int *key, unsigned char *pixels)
{
    unsigned v;
    *w = *h = 0; *key = -1;
    if (slot < 0 || slot >= PF_OVERLAY_IMAGES) return 0;
    pthread_mutex_lock(&padlock);
    *w = img[slot].w; *h = img[slot].h; *key = img[slot].key; v = img[slot].version;
    if (pixels && *w) memcpy(pixels, img[slot].pix, (size_t)(*w * *h));
    pthread_mutex_unlock(&padlock);
    return v;
}
#endif

static void dispatch(const struct ev *e);
static void deliver(void)
{
    struct ev e;
    if (held || in_handler) return;
    while (pending()) {
        unsigned long long lat; int k;
        e = q[qtail % QN];
        __atomic_store_n(&qtail, qtail + 1, __ATOMIC_RELEASE);
        lat = now_ns() - e.t; k = e.kind - 1;
        pfm_stats.dispatched[k]++;
        if (lat > pfm_stats.latency_max_ns[k]) pfm_stats.latency_max_ns[k] = lat;
        pfm_stats.latency_sum_ns[k] += lat;
        if (lat > 50000000ULL) pfm_stats.late[k]++;
        in_handler = 1;
        dispatch(&e);
        in_handler = 0; held = 0;          /* a handler's section ends with it (the iret of the DOS handler) */
    }
}
void pfm_service(void) { deliver(); }
void pfn_point(void) { deliver(); }
int pfn_in_handler(void) { return in_handler; }
int pfn_hold(void) { int s = held || in_handler; held = 1; return s; }   /* inside a handler: held already */
void pfn_release(int s)
{
    held = s;
    if (held || in_handler) return;
    if (mode == PFM_LOCKSTEP && pfm_point_hook) pfm_point_hook(PFM_POINT_STI);
    deliver();
}
/* the sound interface's section (src/platform/sdl/pfaudio_core.c): delivery held while a sound call holds the audio lock */
unsigned pfm_hold(void) { return (unsigned)pfn_hold(); }
void pfm_release(unsigned s) { pfn_release((int)s); }

/* ------------------------------------------------------------------ the program's handlers, the time of day */
static const struct pfn_handlers *handlers;
static unsigned long day_ticks;             /* real time: ticks since midnight at the program's start, then counted */
static int program;
void pfn_attach(const struct pfn_handlers *h) { handlers = h; }
unsigned long pfn_day_ticks(void) { return day_ticks; }
unsigned long pfm_bios_ticks(void) { return day_ticks; }
int pfm_program(void) { return program; }
static unsigned long starts;
unsigned long pfm_program_starts(void) { return starts; }   /* lane 5.P */

/* ------------------------------------------------------------------ the pointer */
static struct {
    int x, y, buttons, minx, maxx, miny, maxy, mick_x, mick_y, mask, inited;
    void (*fn)(int, int, int, int);
} ms;
static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static void ms_start(void)
{
    ms.minx = 0; ms.maxx = 639; ms.miny = 0; ms.maxy = 199;
    ms.x = 320; ms.y = 100; ms.mick_x = ms.mick_y = 0; ms.mask = 0; ms.fn = 0; ms.inited = 1;
}
static void ms_need(void) { if (!ms.inited) ms_start(); }
unsigned pfm_mouse_callback_mask(void) { return (unsigned)ms.mask; }
void pfm_mouse_range(int r[4]) { ms_need(); r[0] = ms.minx; r[1] = ms.maxx; r[2] = ms.miny; r[3] = ms.maxy; }
int pfn_mouse_reset(int *buttons) { ms_start(); ms.buttons = 0; *buttons = 2; return 0xffff; }
void pfn_mouse_status(int *buttons, int *x, int *y)
{
    ms_need();
    if (mode == PFM_LOCKSTEP && pfm_point_hook && !in_handler) pfm_point_hook(PFM_POINT_MOUSE);
    deliver();
    *buttons = ms.buttons; *x = ms.x; *y = ms.y;
}
void pfn_mouse_set(int x, int y) { ms_need(); ms.x = clamp((short)x, ms.minx, ms.maxx); ms.y = clamp((short)y, ms.miny, ms.maxy); }
void pfn_mouse_range_x(int lo, int hi)
{
    ms_need(); ms.minx = (short)lo; ms.maxx = (short)hi;
    if (ms.minx > ms.maxx) { int t = ms.minx; ms.minx = ms.maxx; ms.maxx = t; }
    ms.x = clamp(ms.x, ms.minx, ms.maxx);
}
void pfn_mouse_range_y(int lo, int hi)
{
    ms_need(); ms.miny = (short)lo; ms.maxy = (short)hi;
    if (ms.miny > ms.maxy) { int t = ms.miny; ms.miny = ms.maxy; ms.maxy = t; }
    ms.y = clamp(ms.y, ms.miny, ms.maxy);
}
void pfn_mouse_motion(int *mx, int *my) { ms_need(); *mx = ms.mick_x; *my = ms.mick_y; ms.mick_x = ms.mick_y = 0; }
void pfn_mouse_attach(int mask, void (*fn)(int, int, int, int)) { ms_need(); ms.mask = mask & 0xffff; ms.fn = fn; }
/* a change of the mouse: u, w the pointer's place in the picture (0..65535), mapped onto the range the program set */
static void ms_event(int u, int w, int buttons, int mx, int my)
{
    int ev = 0, ox = ms.x, oy = ms.y, ob = ms.buttons;
    ms_need();
    ms.x = pfm_unit_to_range(u, ms.minx, ms.maxx); ms.y = pfm_unit_to_range(w, ms.miny, ms.maxy);
    ms.mick_x += mx; ms.mick_y += my;
    if (ms.x != ox || ms.y != oy || mx || my || (buttons & PFM_MOUSE_MOVED)) ev |= 1;
    if ((buttons & 1) && !(ob & 1)) ev |= 2;
    if (!(buttons & 1) && (ob & 1)) ev |= 4;
    if ((buttons & 2) && !(ob & 2)) ev |= 8;
    if (!(buttons & 2) && (ob & 2)) ev |= 16;
    ms.buttons = buttons & 3;
    if ((ev & ms.mask) && ms.fn) ms.fn(ev & ms.mask, ms.buttons, ms.x, ms.y);
}

static void dispatch(const struct ev *e)
{
    switch (e->kind) {
    case EV_TIMER:
        if (handlers) handlers->tick();
        if (mode == PFM_REALTIME) day_ticks++;  /* the time of day goes on (lock step: the tick the tests pin) */
        break;
    case EV_KEY: if (handlers) handlers->key(e->a); break;   /* before pf_irq_install: no reader, the byte is lost */
    case EV_MOUSE: ms_event(e->a, e->b, e->c, e->d, e->e); break;
    }
}

/* ------------------------------------------------------------------ memory blocks (pf_dosmem_alloc) */
#define NBLK 64
static struct { unsigned char *p; unsigned long n; } blk[NBLK];
#if defined(__LP64__)                       /* lane 5.U: the game's memory below 2 GB (src/platform/sdl/prog.c) */
extern void *pfm_low_malloc(size_t n);
extern void pfm_low_free(void *p);
static void *blk_calloc(size_t n) { void *p = pfm_low_malloc(n); if (p) memset(p, 0, n); return p; }
#define calloc(k, n) blk_calloc((k) * (n))
#define free(p) pfm_low_free(p)
#endif
void *pfn_block_alloc(unsigned bytes, unsigned *handle)
{
    unsigned k; unsigned long n = ((unsigned long)bytes + 15) / 16 * 16;
    if (!n) return 0;
    for (k = 0; k < NBLK && blk[k].p; k++) ;
    if (k == NBLK || !(blk[k].p = calloc(1, n))) return 0;
    blk[k].n = n; *handle = k + 1;
    return blk[k].p;
}
int pfn_block_free(unsigned h)
{
    if (h < 1 || h > NBLK || !blk[h - 1].p) return -1;
    free(blk[h - 1].p); blk[h - 1].p = 0;
    return 0;
}
/* the bytes from p to the end of its block (the AIL adapter: a file's extent in its buffer); 0: not in one */
unsigned long pfm_dos_block_size(const void *p)
{
    const unsigned char *a = p; int k;
    for (k = 0; k < NBLK; k++) if (blk[k].p && a >= blk[k].p && a < blk[k].p + blk[k].n) return (unsigned long)(blk[k].p + blk[k].n - a);
    return 0;
}

/* ------------------------------------------------------------------ a program's start (src/platform/sdl/prog.c) */
static volatile int tick_set_req, tick_set_val;   /* the script's `@T` clock for the next read (pfm_set_tick_request) */
void pfm_program_start(int prog)
{
    int k;
    handlers = 0; memset(&ms, 0, sizeof ms);
    held = 0; in_handler = 0;
    __atomic_store_n(&qtail, __atomic_load_n(&qhead, __ATOMIC_ACQUIRE), __ATOMIC_RELEASE);   /* events of the last run dropped */
    for (k = 0; k < NBLK; k++) if (blk[k].p) { free(blk[k].p); blk[k].p = 0; }
    tick_set_req = 0;                       /* lane 5.J (machine.c; lane 5.P here): a clock the script set for the last run
                                               (its last event's @T, taken at the program's next read) is not the new run's */
    if (mode == PFM_LOCKSTEP && prog == 2) { tick_set_val = 1; tick_set_req = 1; }   /* lane 5.P: CODE.2's fake (irq_c2.c
                                               pf_irq_install) sets its clock to 1 before the first read: the same count */
    program = prog; starts++;
    if (mode == PFM_REALTIME && !day_ticks) {
        time_t t = time(0); struct tm lt; localtime_r(&t, &lt);
        day_ticks = (unsigned long)((lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec) * 1193182ULL / 65536ULL);
    }
}

/* ------------------------------------------------------------------ the tick counter's reads (the glue, glue.c) */
static unsigned spin;
static unsigned long tick_reads;
unsigned long pfm_tick_reads(void) { return tick_reads; }
int pfm_tick_read(void)
{
    tick_reads++;
    if (mode == PFM_LOCKSTEP) {
        /* every read is one tick, as the fake backend's virtual clock: one timer event before the read; a read inside a
           handler counts the tick without the handler (the glue does it: return 1) */
        if (in_handler) return 1;
        if (pfm_point_hook) pfm_point_hook(PFM_POINT_TICK);
        pfm_post_timer();
        deliver();
        return 0;
    }
    /* real time: a loop that reads the counter again and again gives the CPU away now and then */
    if (++spin >= 2000) { struct timespec ts = { 0, 200000 }; spin = 0; nanosleep(&ts, 0); }
    deliver();
    return 0;
}
void pfm_set_tick_request(int ticks) { tick_set_val = ticks; tick_set_req = 1; }
int pfm_take_tick_set(int *ticks) { if (!tick_set_req) return 0; tick_set_req = 0; *ticks = tick_set_val; return 1; }

/* ------------------------------------------------------------------ the display's timing */
/* the vertical retrace in real time at 70 Hz of wall time, as the machine's (70.086 Hz frames of 449 lines; retrace 2
   lines, blanking the 49 lines outside the 400 shown and every other read inside them): bit 3 retrace, bit 0 blanking */
static unsigned retrace_status(void)
{
    static unsigned reads; unsigned long long ns = now_ns() % 14268000ULL; unsigned line = (unsigned)(ns / 31777ULL);
    return (line >= 412 && line < 414 ? 8u : 0u) | (line >= 400 || (++reads & 1) ? 1u : 0u);
}
/* lane 5.T: the wait of the direct backend's video (video.c: the shown page, the split row, the palette's blocks) for
   the start of the next retrace - timing only, not an entry point; lock step: none (the VGA model's alternating status
   ends the same wait at once there, with nothing to see) */
void pfn_wait_retrace(void)
{
    if (mode != PFM_REALTIME) return;
    while (retrace_status() & 8) ;
    while (!(retrace_status() & 8)) ;
}
/* the input status register (3DAh) of the VGA model (src/platform/host/vga.c asks through this weak hook): the timing
   above in real time; lock step: the model's own alternation.  The direct program links no VGA model (lane 5.T); the
   unit and contract tests that link it beside this file get the same timing. */
int pf_machine_in(unsigned port, unsigned *value)
{
    if (port == 0x3da && mode == PFM_REALTIME) { *value = retrace_status(); return 1; }
    return 0;
}

/* ------------------------------------------------------------------ CRC (the tests) */
unsigned long pfm_crc32(unsigned long c, const unsigned char *p, unsigned long n)
{
    int k;
    c = ~c & 0xffffffffUL;
    while (n--) { c ^= *p++; for (k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xedb88320UL : c >> 1; }
    return ~c & 0xffffffffUL;
}
/* pfm_screen_crcs, pfm_scanout, pfm_shown_address: the display's (display.c, lane 5.T) */
