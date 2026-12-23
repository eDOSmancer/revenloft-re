/* @host */
/* machine.c - the machine below the DOS backend on a modern host (lane 5.F): the CPU's interrupt flag, interrupt
   delivery, the vector table, the PIT, the keyboard controller ports, the BIOS tick, the int 33h mouse driver and the
   DPMI services the game's DOS backend uses.  See machine.h.  No SDL here: the SDL front end posts events
   (pfm_post_*), the unit tests drive it directly.

   Interrupts.  Events go into a queue (one producer: the SDL thread or the script; one consumer: the game's thread).
   They are serviced on the game's thread only, one after the other, while the software interrupt flag is set: in real
   time a signal (SIGUSR1) sent to the game's thread interrupts it wherever it is, as the hardware interrupt does; an
   event that arrives while IF is clear (inside _disable .. _enable, inside a handler) is serviced at the next sti.
   A handler runs with IF clear (an interrupt gate) and IF set again after it (iret).  In lock step no signal is sent:
   the service points (every sti, every read of the tick counter, every mouse status call) service the queue. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
#include <i86.h>
#include "machine.h"
#include "fixes.h"

/* ------------------------------------------------------------------ time mode, the game's thread */
static int mode = PFM_REALTIME, delivery = PFM_DELIVER_SIGNAL;
static pthread_t game_thread; static int bound;
static struct timespec t0;
void (*pfm_point_hook)(int kind);
int pfm_mode(void) { return mode; }
static unsigned long long now_ns(void)
{
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned long long)(t.tv_sec - t0.tv_sec) * 1000000000ULL + (unsigned long long)(t.tv_nsec - t0.tv_nsec);
}

/* ------------------------------------------------------------------ the interrupt flag and the queue */
static volatile sig_atomic_t vif = 1, in_isr, want;
enum { EV_TIMER = 1, EV_KEY, EV_MOUSE };
struct ev { int kind, a, b, c, d, e; unsigned long long t; };
#define QN 4096
static struct ev q[QN];
static volatile unsigned qhead, qtail;      /* qhead: written by the producer, qtail by the consumer */
static pthread_mutex_t qlock = PTHREAD_MUTEX_INITIALIZER;   /* producers only (the SDL thread and the script) */

static void dispatch(const struct ev *e);
struct pfm_stats pfm_stats;                 /* lane 5.G: what the real-time tests measure (machine.h) */
static volatile int dispatching;            /* a handler runs: a second dispatch now would be a re-entry */
static int pending(void) { return __atomic_load_n(&qhead, __ATOMIC_ACQUIRE) != qtail; }

static void service_queue(void)
{
    struct ev e;
    if (!vif || in_isr) { want = 1; return; }
    for (;;) {
        want = 0; in_isr = 1;
        while (pending()) {
            e = q[qtail % QN];
            __atomic_store_n(&qtail, qtail + 1, __ATOMIC_RELEASE);
            vif = 0;                        /* the interrupt gate */
            {   unsigned long long lat = now_ns() - e.t; int k = e.kind - 1;
                if (k >= 0 && k < 3) {
                    pfm_stats.dispatched[k]++;
                    if (lat > pfm_stats.latency_max_ns[k]) pfm_stats.latency_max_ns[k] = lat;
                    pfm_stats.latency_sum_ns[k] += lat;
                    if (lat > 50000000ULL) pfm_stats.late[k]++;
                }
            }
            if (dispatching) { pfm_stats.reentries++; fprintf(stderr, "machine: a handler re-entered (event %d)\n", e.kind); }
            dispatching = 1;
            dispatch(&e);
            dispatching = 0;
            vif = 1;                        /* iret */
        }
        in_isr = 0;
        if (!pending()) break;              /* an event posted while the last one was dispatched */
    }
}

#include <ucontext.h>
/* RAVENLOFT_NET_TRACE=1 (lane 5.G): where the safety net's signal found the game's thread (the stretches without an
   entry point into the machine), on stderr */
static int net_trace;
static void on_signal(int sig, siginfo_t *si, void *uc)
{
    (void)sig; (void)si;
#if defined(__i386__) && defined(REG_EIP)
    if (net_trace && delivery == PFM_DELIVER_SYNC) {   /* async-signal-safe: write(2) of a hand-made line */
        char b[18] = "net eip 00000000\n"; unsigned long a = (unsigned long)((ucontext_t *)uc)->uc_mcontext.gregs[REG_EIP]; int k;
        for (k = 15; k >= 8; k--, a >>= 4) b[k] = "0123456789abcdef"[a & 15];
        if (write(2, b, 17) < 0) { }
    }
#else
    (void)uc;
#endif
    service_queue();
}

static void post(const struct ev *e0)
{
    struct ev e = *e0; int k = e.kind - 1;
    e.t = now_ns();
    pthread_mutex_lock(&qlock);
    if (qhead - __atomic_load_n(&qtail, __ATOMIC_ACQUIRE) < QN) {
        q[qhead % QN] = e;
        __atomic_store_n(&qhead, qhead + 1, __ATOMIC_RELEASE);
        if (k >= 0 && k < 3) pfm_stats.posted[k]++;
    } else if (k >= 0 && k < 3) pfm_stats.dropped[k]++;
    pthread_mutex_unlock(&qlock);
    if (mode == PFM_REALTIME && bound && delivery == PFM_DELIVER_SIGNAL) pthread_kill(game_thread, SIGUSR1);
}

/* synchronous delivery (lane 5.G): no signal; the game's thread services the queue at its entry points into the
   machine (sti, a read of the tick counter, int 33h, int386, port I/O, the glue's key and frame points).  The safety
   net, called by the SDL thread: an event that has waited longer than `after_ns` while the game had IF set means
   the game runs a stretch without an entry point; on POSIX it is delivered by the signal then (counted). */
void pfm_set_delivery(int d) { delivery = d; }
int pfm_delivery(void) { return delivery; }
void pfm_safety_net(unsigned long long after_ns)
{
    unsigned t;
    if (mode != PFM_REALTIME || delivery != PFM_DELIVER_SYNC || !bound) return;
    t = __atomic_load_n(&qtail, __ATOMIC_ACQUIRE);
    if (t == __atomic_load_n(&qhead, __ATOMIC_ACQUIRE)) return;
    if (now_ns() - q[t % QN].t < after_ns) return;
    pfm_stats.safety_net++;
    pthread_kill(game_thread, SIGUSR1);
}
static void sync_point(void) { if (delivery == PFM_DELIVER_SYNC && vif && pending()) service_queue(); }

void pfm_post_timer(void) { struct ev e = { EV_TIMER, 0, 0, 0, 0, 0, 0 }; post(&e); }
void pfm_post_key(unsigned char byte) { struct ev e = { EV_KEY, byte, 0, 0, 0, 0, 0 }; post(&e); }
void pfm_post_mouse(int x, int y, int buttons, int mx, int my) { struct ev e = { EV_MOUSE, x, y, buttons, mx, my, 0 }; post(&e); }

void pfm_service(void) { if (vif) service_queue(); }
#if FIX_B1131
/* lane 6.H (FIX_B1131): the machine model has no game pad - the PC's programs know none */
void pfm_pad_post(int present, const int axis[6], unsigned buttons) { (void)present; (void)axis; (void)buttons; }
void pfm_pad_settings(const int s[PFM_PAD_SETTINGS]) { (void)s; }
void pfm_overlay_clear(void) { }
int pfm_overlay_get(struct pf_overlay_item *items, int max) { (void)items; (void)max; return 0; }     /* lane 6.J: no overlay */
unsigned pfm_overlay_image_get(int slot, int *w, int *h, int *key, unsigned char *pixels) { (void)slot; (void)pixels; *w = *h = 0; *key = -1; return 0; }   /* lane 6.K */
#endif

static void point(int kind)
{
    if (mode == PFM_LOCKSTEP && pfm_point_hook && !in_isr) pfm_point_hook(kind);
    if (vif) service_queue();
}

void pfm_init(int m)
{
    struct sigaction sa;
    mode = m;
    net_trace = getenv("RAVENLOFT_NET_TRACE") != 0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    memset(&sa, 0, sizeof sa);
    sa.sa_sigaction = on_signal; sa.sa_flags = SA_RESTART | SA_SIGINFO;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGUSR1, &sa, 0);
}

void pfm_bind_game_thread(void)
{
    sigset_t s;
    game_thread = pthread_self(); bound = 1;
    sigemptyset(&s); sigaddset(&s, SIGUSR1);
    pthread_sigmask(SIG_UNBLOCK, &s, 0);
}

/* the CPU's interrupt flag as Watcom's library and the DOS backend's inline pragmas handle it (tools/port/host/dosshim.c
   has the same names as counted no-ops; the SDL program links this file first) */
static unsigned eflags(void) { return vif ? 0x202u : 0x002u; }
static void set_if(int on)
{
    if (!on) { vif = 0; return; }
    if (in_isr) return;                     /* a handler's sti: the iret ends it */
    vif = 1;
    point(PFM_POINT_STI);
}
void _disable(void) { set_if(0); }
void _enable(void) { set_if(1); }
unsigned input_irq_off(void) { unsigned f = eflags(); set_if(0); return f; }
void input_irq_restore(unsigned flags) { set_if((flags >> 9) & 1); }
unsigned flags_save_cli(void) { unsigned f = eflags(); set_if(0); return f; }
void flags_load(unsigned flags) { set_if((flags >> 9) & 1); }
unsigned t_flags(void) { return eflags(); }
unsigned pfm_hold(void) { return flags_save_cli(); }        /* the AIL adapter's section (machine.h) */
void pfm_release(unsigned state) { flags_load(state); }

/* ------------------------------------------------------------------ vectors, the BIOS */
typedef void (*vecfn)(void);
static vecfn vec[256];
static int program;
static unsigned long bios_tick;             /* 40:6Ch */
static void bios_int8(void) { if (mode == PFM_REALTIME) bios_tick++; }   /* lock step: the tick the tests pin */
static void iret_stub(void) { }
void (*_dos_getvect(unsigned n))() { vecfn v = vec[n & 0xff]; return v ? v : (n & 0xff) == 8 ? bios_int8 : iret_stub; }
void _dos_setvect(unsigned n, void (*h)()) { vec[n & 0xff] = (vecfn)h; }
unsigned long pfm_bios_ticks(void) { return bios_tick; }
unsigned long pf_machine_bios_tick(void) { return bios_tick; }
int pfm_program(void) { return program; }
static unsigned long starts;
unsigned long pfm_program_starts(void) { return starts; }   /* lane 5.P */

/* ------------------------------------------------------------------ the keyboard controller, the retrace */
static unsigned char port60, port61;
int pf_machine_in(unsigned port, unsigned *value)
{
    sync_point();
    if (port == 0x60) { *value = port60; return 1; }
    if (port == 0x61) { *value = port61; return 1; }
    if (port == 0x3da && mode == PFM_REALTIME) {
        /* 70.086 Hz frames (449 lines of 31.469 kHz); vertical retrace (bit 3) 2 lines, blanking (bit 0) the 49 lines
           outside the 400 shown and every other read inside them (the horizontal blanking a poll loop sees) */
        static unsigned reads; unsigned long long ns = now_ns() % 14268000ULL; unsigned line = (unsigned)(ns / 31777ULL);
        *value = (line >= 412 && line < 414 ? 8u : 0u) | (line >= 400 || (++reads & 1) ? 1u : 0u);
        return 1;
    }
    return 0;
}
int pf_machine_out(unsigned port, unsigned value)
{
    sync_point();
    if (port == 0x61) { port61 = (unsigned char)(value & 0x7f); return 1; }   /* the strobe bit reads back clear */
    if (port == 0x20 || port == 0x21 || port == 0x60 || port == 0x64) return 1;
    return 0;
}

/* ------------------------------------------------------------------ the mouse driver */
static struct {
    int x, y, buttons, minx, maxx, miny, maxy, mick_x, mick_y, mask, inited;
    vecfn handler;
} ms;
int pfm_cb_ax, pfm_cb_bx, pfm_cb_cx, pfm_cb_dx, pfm_cb_si;
int (*pfm_cursor_at)(int x, int y);
unsigned pfm_mouse_callback_mask(void) { return (unsigned)ms.mask; }
static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static void ms_reset_state(void)
{
    ms.minx = 0; ms.maxx = 639; ms.miny = 0; ms.maxy = 199;
    ms.x = 320; ms.y = 100; ms.mick_x = ms.mick_y = 0; ms.mask = 0; ms.handler = 0; ms.inited = 1;
}
void pfm_mouse_range(int r[4]) { if (!ms.inited) ms_reset_state(); r[0] = ms.minx; r[1] = ms.maxx; r[2] = ms.miny; r[3] = ms.maxy; }
static void ms_event(int u, int w, int buttons, int mx, int my)
{
    int ev = 0, ox = ms.x, oy = ms.y, ob = ms.buttons;
    if (!ms.inited) ms_reset_state();
    ms.x = pfm_unit_to_range(u, ms.minx, ms.maxx); ms.y = pfm_unit_to_range(w, ms.miny, ms.maxy);
    ms.mick_x += mx; ms.mick_y += my;
    if (ms.x != ox || ms.y != oy || mx || my || (buttons & PFM_MOUSE_MOVED)) ev |= 1;
    if ((buttons & 1) && !(ob & 1)) ev |= 2;
    if (!(buttons & 1) && (ob & 1)) ev |= 4;
    if ((buttons & 2) && !(ob & 2)) ev |= 8;
    if (!(buttons & 2) && (ob & 2)) ev |= 16;
    buttons &= 3;
    ms.buttons = buttons;
    if ((ev & ms.mask) && ms.handler) {
        pfm_cb_ax = ev & ms.mask; pfm_cb_bx = ms.buttons; pfm_cb_cx = ms.x; pfm_cb_dx = ms.y; pfm_cb_si = 0;
        ms.handler();
    }
}
/* int 33h with the registers in and out (16-bit values) */
static void int33(unsigned *ax, unsigned *bx, unsigned *cx, unsigned *dx, unsigned long edx_full)
{
    if (!ms.inited) ms_reset_state();
    switch (*ax & 0xffff) {
    case 0: ms_reset_state(); ms.buttons = 0; *ax = 0xffff; *bx = 2; break;
    case 3: point(PFM_POINT_MOUSE); *bx = (unsigned)ms.buttons; *cx = (unsigned)ms.x; *dx = (unsigned)ms.y; break;
    case 4: ms.x = clamp((short)*cx, ms.minx, ms.maxx); ms.y = clamp((short)*dx, ms.miny, ms.maxy); break;
    case 7: ms.minx = (short)*cx; ms.maxx = (short)*dx; if (ms.minx > ms.maxx) { int t = ms.minx; ms.minx = ms.maxx; ms.maxx = t; } ms.x = clamp(ms.x, ms.minx, ms.maxx); break;
    case 8: ms.miny = (short)*cx; ms.maxy = (short)*dx; if (ms.miny > ms.maxy) { int t = ms.miny; ms.miny = ms.maxy; ms.maxy = t; } ms.y = clamp(ms.y, ms.miny, ms.maxy); break;
    case 0x0b: *cx = (unsigned)(ms.mick_x & 0xffff); *dx = (unsigned)(ms.mick_y & 0xffff); ms.mick_x = ms.mick_y = 0; break;
    case 0x0c: ms.mask = (int)(*cx & 0xffff); ms.handler = (vecfn)(unsigned long)edx_full; break;
    default: *ax = 0; break;                /* 53C1h (the SWIFT query) and others: no such extension */
    }
}
/* the int 33h calls of the DOS backend's inline pragmas (src/platform/dos/mouse.c, services.c) */
int ms_reset(int *buttons) { unsigned ax = 0, bx = 0, cx = 0, dx = 0; int33(&ax, &bx, &cx, &dx, 0); *buttons = (int)bx; return (int)ax; }
void ms_setpos(int row, int col) { unsigned ax = 4, bx = 0, cx = (unsigned)(col * 2), dx = (unsigned)row; int33(&ax, &bx, &cx, &dx, 0); }
void mouse_setpos(int row, int col) { ms_setpos(row, col); }
void ms_status(short *st) { unsigned ax = 3, bx = 0, cx = 0, dx = 0; int33(&ax, &bx, &cx, &dx, 0); st[0] = (short)bx; st[1] = (short)cx; st[2] = (short)dx; }
void ms_xrange(int lo, int hi) { unsigned ax = 7, bx = 0, cx = (unsigned)lo, dx = (unsigned)hi; int33(&ax, &bx, &cx, &dx, 0); }
void ms_yrange(int lo, int hi) { unsigned ax = 8, bx = 0, cx = (unsigned)lo, dx = (unsigned)hi; int33(&ax, &bx, &cx, &dx, 0); }
void mouse_xrange(int lo, int hi) { ms_xrange(lo, hi); }
void mouse_yrange(int lo, int hi) { ms_yrange(lo, hi); }
unsigned motion_read(void) { unsigned ax = 0x0b, bx = 0, cx = 0, dx = 0; int33(&ax, &bx, &cx, &dx, 0); return cx << 16 | (dx & 0xffff); }

/* ------------------------------------------------------------------ conventional memory (DPMI 0100h / 0101h / 0006h) */
#define DOS_LO 0x10000UL
#define DOS_HI 0xa0000UL
#define NSEL 64
static unsigned char *dosmem; static int dosmem_tried;
static struct { unsigned seg, paras; int used; } sel_tab[NSEL];
static int dos_map(void)
{
    void *p;
    if (dosmem_tried) return dosmem != 0;
    dosmem_tried = 1;
    p = mmap((void *)DOS_LO, DOS_HI - DOS_LO, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p == MAP_FAILED || p != (void *)DOS_LO) { if (p != MAP_FAILED) munmap(p, DOS_HI - DOS_LO); return 0; }
    dosmem = p;
    return 1;
}
void *pfm_dos_alloc(unsigned bytes, unsigned *seg, unsigned *sel)
{
    unsigned paras = (bytes + 15) / 16, at = (unsigned)(DOS_LO >> 4), k, j, best = 0, found = 0;
    if (!dos_map() || !paras) return 0;
    /* first fit over the free gaps between the blocks in address order */
    for (;;) {
        unsigned next = (unsigned)(DOS_HI >> 4);
        for (j = 0; j < NSEL; j++) if (sel_tab[j].used && sel_tab[j].seg >= at && sel_tab[j].seg < next) next = sel_tab[j].seg;
        if (next - at >= paras) { best = at; found = 1; break; }
        if (next >= (unsigned)(DOS_HI >> 4)) break;
        for (j = 0; j < NSEL; j++) if (sel_tab[j].used && sel_tab[j].seg == next) { at = next + sel_tab[j].paras; break; }
    }
    if (!found) return 0;
    for (k = 0; k < NSEL && sel_tab[k].used; k++) ;
    if (k == NSEL) return 0;
    sel_tab[k].seg = best; sel_tab[k].paras = paras; sel_tab[k].used = 1;
    *seg = best; *sel = 0x400 + 8 * k;
    memset((void *)((unsigned long)best << 4), 0, (size_t)paras * 16);
    return (void *)((unsigned long)best << 4);
}
int pfm_dos_free(unsigned sel)
{
    unsigned k = (sel - 0x400) / 8;
    if (sel < 0x400 || (sel - 0x400) % 8 || k >= NSEL || !sel_tab[k].used) return -1;
    sel_tab[k].used = 0;
    return 0;
}
unsigned long pfm_dos_block_size(const void *p)
{
    unsigned long a = (unsigned long)p; int k;
    for (k = 0; k < NSEL; k++)
        if (sel_tab[k].used && a >= (unsigned long)sel_tab[k].seg << 4 && a < (unsigned long)(sel_tab[k].seg + sel_tab[k].paras) << 4)
            return ((unsigned long)(sel_tab[k].seg + sel_tab[k].paras) << 4) - a;
    return 0;
}

/* ------------------------------------------------------------------ int386 / int386x */
extern unsigned long bios_video(unsigned long ax);          /* src/platform/host/vga.c */
struct dpmi_rm { int edi, esi, ebp, reserved, ebx, edx, ecx, eax; short flags, es, ds, fs, gs, ip, cs, sp, ss; } __attribute__((packed));
int int386(int intno, const union REGS *in, union REGS *out)
{
    union REGS r = *in;
    sync_point();
    r.x.cflag = 0;
    if (intno == 0x10) r.x.eax = (unsigned)bios_video(in->x.eax);
    else if (intno == 0x33) {
        unsigned ax = in->w.ax, bx = in->w.bx, cx = in->w.cx, dx = in->w.dx;
        int33(&ax, &bx, &cx, &dx, in->x.edx);
        r.w.ax = (unsigned short)ax; r.w.bx = (unsigned short)bx; r.w.cx = (unsigned short)cx; r.w.dx = (unsigned short)dx;
    } else if (intno == 0x31) {
        switch (in->w.ax) {
        case 0x100: { unsigned seg, sel; if (pfm_dos_alloc((unsigned)in->w.bx * 16u, &seg, &sel)) { r.x.eax = seg; r.x.edx = sel; } else { r.x.cflag = 1; r.x.eax = 8; r.x.ebx = 0; } break; }
        case 0x101: if (pfm_dos_free(in->w.dx)) r.x.cflag = 1; break;
        case 0x006: {
            unsigned k = (unsigned)(in->w.bx - 0x400) / 8;
            if (in->w.bx >= 0x400 && k < NSEL && sel_tab[k].used) { unsigned long b = (unsigned long)sel_tab[k].seg << 4; r.w.cx = (unsigned short)(b >> 16); r.w.dx = (unsigned short)b; }
            else r.x.cflag = 1;
            break;
        }
        case 0x300:
            if (in->w.bx == 0x33) {
                struct dpmi_rm *rm = (struct dpmi_rm *)(unsigned long)in->x.edi;
                unsigned ax = (unsigned)rm->eax & 0xffff, bx = (unsigned)rm->ebx & 0xffff, cx = (unsigned)rm->ecx & 0xffff, dx = (unsigned)rm->edx & 0xffff;
                int33(&ax, &bx, &cx, &dx, 0);
                rm->eax = (int)ax; rm->ebx = (int)bx; rm->ecx = (int)cx; rm->edx = (int)dx;
            } else r.x.cflag = 1;
            break;
        default: r.x.cflag = 1; break;      /* 0500h / 0501h / 0502h ...: not offered (the callers fall back) */
        }
    } else r.x.cflag = 1;
    if (out) *out = r;
    return (int)r.x.eax;
}
int int386x(int intno, const union REGS *in, union REGS *out, struct SREGS *seg) { (void)seg; return int386(intno, in, out); }

/* ------------------------------------------------------------------ dispatch, the program's start */
static void dispatch(const struct ev *e)
{
    vecfn v;
    switch (e->kind) {
    case EV_TIMER: v = (vecfn)_dos_getvect(8); v(); break;
    case EV_KEY: port60 = (unsigned char)e->a; v = (vecfn)_dos_getvect(9); v(); break;
    case EV_MOUSE: ms_event(e->a, e->b, e->c, e->d, e->e); break;
    }
}

static volatile int tick_set_req, tick_set_val;   /* the script's `@T` clock for the next read (pfm_set_tick_request) */
void pfm_program_start(int prog)
{
    memset(vec, 0, sizeof vec);
    memset(&ms, 0, sizeof ms);
    vif = 1; in_isr = 0; want = 0; port60 = 0; port61 = 0;
    __atomic_store_n(&qtail, __atomic_load_n(&qhead, __ATOMIC_ACQUIRE), __ATOMIC_RELEASE);   /* events of the last run dropped */
    memset(sel_tab, 0, sizeof sel_tab);    /* DOS frees a program's memory at its exit */
    tick_set_req = 0;                       /* lane 5.J: a clock the script set for the last run (its last event's @T, taken at
                                               the program's next read of the counter) is not the new run's: the new run's
                                               counter starts at its own (the fake runs start each program at clock 0) */
    if (mode == PFM_LOCKSTEP && prog == 2) { tick_set_val = 1; tick_set_req = 1; }   /* lane 5.P: CODE.2's fake (irq_c2.c
                                               pf_irq_install) sets its clock to 1 before the first read: the same count */
    program = prog; starts++;
    if (mode == PFM_REALTIME && !bios_tick) {
        time_t t = time(0); struct tm lt; localtime_r(&t, &lt);
        bios_tick = (unsigned long)((lt.tm_hour * 3600 + lt.tm_min * 60 + lt.tm_sec) * 1193182ULL / 65536ULL);
    }
}

/* ------------------------------------------------------------------ the glue's calls */
static unsigned spin;
static unsigned long tick_reads;
unsigned long pfm_tick_reads(void) { return tick_reads; }
int pfm_tick_read(void)
{
    tick_reads++;
    if (mode == PFM_LOCKSTEP) {
        /* every read of the counter is one tick, as the fake backend's virtual clock (src/platform/fake/irq_c2.c): one
           timer interrupt before the read; a read inside a handler (the tick hook reads the clock) advances the count
           without a hook, which the glue does (return 1) */
        if (in_isr) return 1;
        if (pfm_point_hook) pfm_point_hook(PFM_POINT_TICK);
        pfm_post_timer();
        if (vif) service_queue();
        return 0;
    }
    /* real time: a loop that reads the counter again and again gives the CPU away now and then (the timer's signal
       ends the sleep) */
    if (++spin >= 2000) { struct timespec ts = { 0, 200000 }; spin = 0; nanosleep(&ts, 0); }
    if (vif && (want || (delivery == PFM_DELIVER_SYNC && pending()))) service_queue();
    return 0;
}
void pfm_set_tick_request(int ticks) { tick_set_val = ticks; tick_set_req = 1; }
int pfm_take_tick_set(int *ticks) { if (!tick_set_req) return 0; tick_set_req = 0; *ticks = tick_set_val; return 1; }

/* ------------------------------------------------------------------ CRC, screen */
unsigned long pfm_crc32(unsigned long c, const unsigned char *p, unsigned long n)
{
    int k;
    c = ~c & 0xffffffffUL;
    while (n--) { c ^= *p++; for (k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xedb88320UL : c >> 1; }
    return ~c & 0xffffffffUL;
}
int pfm_scanout(unsigned char *pix, int maxrows, unsigned char *rgb) { return pf_vga_scanout(pix, maxrows, rgb); }   /* lane 5.T */
unsigned pfm_shown_address(void) { return pf_vga_start_address(); }
void pfm_screen_crcs(unsigned long crc[4])
{
    unsigned start = pf_vga_start_address(); int p;
    unsigned char buf[32000];
    for (p = 0; p < 4; p++) {
        const unsigned char *pl = pf_vga_plane(p); unsigned k;
        for (k = 0; k < 32000; k++) buf[k] = pl[(start + k) & 0xffff];
        crc[p] = pfm_crc32(0, buf, 32000);
    }
}
