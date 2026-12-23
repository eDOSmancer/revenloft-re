/* @host */
/* machine.h - the machine below the DOS backend on a modern host (phase 5, lane 5.F; docs/REFACTOR.md 6.6 "Status:
   5.F").  Lane 5.K: the front end's half of this header (the events posted, the time modes, the program runs, the
   tick reads, the mouse range, the screen CRCs) is also answered by the direct backend, src/platform/native/events.c,
   which the BACKEND=direct build links in place of machine.c; the machine's own half (IF, vectors, int 33h, DPMI,
   ports) exists only here.  The game keeps its DOS backend (src/platform/dos: the interrupt handlers, the key readers, the int 33h mouse
   calls, the VGA code) and the host backend (src/platform/host: the VGA model, the DOS file services); what that code
   asks of the hardware and the BIOS / DOS / DPMI / mouse driver is answered here, and the SDL3 front end
   (src/platform/sdl/sdlmain.c, video.c, input.c, audio.c) feeds it with real time, keys, mouse and sound:

     the CPU's interrupt flag     _disable / _enable and the flag save / restore of the inline pragmas (a software IF)
     interrupt delivery           a queue of IRQ 0 (timer), IRQ 1 (keyboard byte) and mouse driver events, serviced
                                  on the game's thread when IF is set: by a signal (real time: the hardware's
                                  asynchronous interrupt) or at the service points (every sti, every read of the tick
                                  counter, every mouse status call); handlers called through the vector table that
                                  _dos_setvect fills (pf_irq_timer_handler, pf_irq_keyboard_handler)
     the PIT                      channel 0 at the BIOS divisor 65536: 1193182 / 65536 = 18.2065 Hz (the rate the game's
                                  handler sees: AIL reprograms the PIT for its own services but hands the old INT 8
                                  handler - the game's - the BIOS rate through its system timer slot)
     keyboard controller          port 60h (the byte of the interrupt), 61h (the acknowledge strobe), PIC 20h (EOI)
     BIOS                         the tick at 40:6Ch (INT 8's count), the old INT 8 chain end
     mouse driver (int 33h)       functions 0, 3, 4, 7, 8, 0Bh, 0Ch, 53C1h (none), position in its 640 x 200 space
     DPMI (int 31h)               0100h / 0101h DOS memory (a real conventional-memory arena at 10000h..9FFFFh so that
                                  segment << 4 is the block's address, as under DOS/4GW), 0006h, 0300h (int 33h)
     the input status register    3DAh: vertical retrace at 70 Hz of wall time (real time)

   Two time modes: PFM_REALTIME (the timer at 18.2 Hz of wall time, interrupts by signal) and PFM_LOCKSTEP (the tests:
   no signal; every read of the tick counter delivers one timer interrupt first, as the fake backend advances its
   virtual clock, and scripted input is delivered at the service points - src/platform/sdl/script.c). */
#ifndef PFM_MACHINE_H
#define PFM_MACHINE_H

#define PFM_PIT_CLOCK   1193182UL           /* Hz */
#define PFM_PIT_DIVISOR 65536UL             /* BIOS default: 18.2065 Hz */

enum { PFM_REALTIME = 0, PFM_LOCKSTEP = 1 };
void pfm_init(int mode);
int  pfm_mode(void);
void pfm_bind_game_thread(void);            /* on the game's thread, before a program runs: interrupts go there */

/* events into the machine (thread safe; from the SDL thread or the script) */
void pfm_post_timer(void);                  /* one PIT tick (IRQ 0) */
void pfm_post_key(unsigned char byte);      /* one byte of the keyboard (IRQ 1) */
/* the mouse: the pointer's place in the picture (u, v: 0..65535 of its width and height; the driver maps it onto the
   range the program set), the buttons (bit 0 left, bit 1 right) and the movement in mickeys since the last event */
void pfm_post_mouse(int x, int y, int buttons, int mickey_x, int mickey_y);
#define PFM_MOUSE_MOVED 0x100               /* with the buttons: a motion of the mouse (a move event even in place) */
void pfm_service(void);                     /* a service point on the game's thread */
/* lane 6.H (register entry B1131; docs/fixes.md "B1131"): the game pad.  The front end posts the state of the first connected pad
   (present 0: none; the raw axes -32768 .. 32767 in the order of include/pf_pad.h, its buttons as those bits) and the
   user's settings (RAVENLOFT.INI); the direct backend keeps them for the program (native.c pf_pad_read), the machine
   model has no pad (both ignored there).  Only in builds with the switch. */
void pfm_pad_post(int present, const int axis[6], unsigned buttons);
/* the settings, PFM_PAD_SETTINGS ints in this order (lane 6.J): dead zone, forward, turn, strafe, the attack buttons, the
   interact, focus-left and focus-right buttons, the buttons of members 1 .. 4, step movement's repeat delay and rate, the
   hold time; lane 6.K: the use, left-hand and right-hand buttons, the pause option; lane 6.L: the cast buttons; lane 6.N:
   the inventory, sheet and sheet-all buttons, the doll order; lane 6.O: the menu buttons; lane 6.Q: the focus marker; lane 6.R:
   the aim (the buttons as masks of include/pf_pad.h's bits) */
#define PFM_PAD_SETTINGS 27
void pfm_pad_settings(const int s[PFM_PAD_SETTINGS]);
/* lane 6.J: the overlay the program last set (include/pf_overlay.h), for the front end to draw: copies at most max items
   into items, returns their number (the direct backend; the machine model has none: 0) */
struct pf_overlay_item;
int pfm_overlay_get(struct pf_overlay_item *items, int max);
void pfm_overlay_clear(void);                /* a program ended: its overlay is gone */
/* lane 6.K: picture `slot` of the overlay (include/pf_overlay.h pf_overlay_image): its size, key and (pixels not 0) its
   palette indices; returns a count that changes with every new picture of that slot (the machine model: none, 0) */
unsigned pfm_overlay_image_get(int slot, int *w, int *h, int *key, unsigned char *pixels);

/* interrupt delivery in real time (lane 5.G; docs/REFACTOR.md 6.6 "Status: 5.G"): by a POSIX signal to the game's
   thread (the hardware's asynchronous interrupt), or synchronously at the game's entry points into the machine (sti,
   the tick counter, int 33h, int386, port I/O, the glue's key and frame points) with the signal only as a safety net
   for an event that waited longer than a bound (pfm_safety_net, from the SDL thread) */
enum { PFM_DELIVER_SIGNAL = 0, PFM_DELIVER_SYNC = 1 };
#define PFM_DELIVER_DEFAULT PFM_DELIVER_SYNC     /* lane 5.G: every wait loop of the game reaches an entry point (docs/REFACTOR.md 6.6 "Status: 5.G") */
void pfm_set_delivery(int d);
int  pfm_delivery(void);
void pfm_safety_net(unsigned long long after_ns);
/* what the real-time tests measure: per event kind (0 timer, 1 key byte, 2 mouse) */
struct pfm_stats {
    unsigned long posted[3], dispatched[3], dropped[3], late[3];    /* late: waited more than 50 ms */
    unsigned long long latency_max_ns[3], latency_sum_ns[3];        /* from the post to the handler's call */
    unsigned long reentries, safety_net;                           /* a handler entered while one ran; net deliveries */
    unsigned long long audio_wait_max_ns, audio_hold_max_ns;       /* the audio thread waiting for the lock; holding it */
    unsigned long audio_callbacks;
};
extern struct pfm_stats pfm_stats;

/* a section that no event may enter (the sound interface's calls, pfaudio.c / pfaudio_core.c): the machine clears the interrupt flag and puts
   the flags back (an sti delivers); the direct backend (lane 5.K) holds its delivery the same way */
unsigned pfm_hold(void);
void pfm_release(unsigned state);

/* the program run (src/platform/sdl/prog.c, src/app/sdl/main.c) */
void pfm_program_start(int prog);           /* 1 / 2: vectors, mouse driver and IF reset, as after a DOS exec */
int  pfm_program(void);
unsigned long pfm_program_starts(void);   /* lane 5.P: the number of program starts so far (a run's identity) */
unsigned long pfm_bios_ticks(void);
unsigned pfm_mouse_callback_mask(void);
/* the conventional memory arena (DPMI 0100h) */
void *pfm_dos_alloc(unsigned bytes, unsigned *seg, unsigned *sel);
int  pfm_dos_free(unsigned sel);
unsigned long pfm_dos_block_size(const void *p);   /* bytes from p to the end of its DOS block (0: not in one) */

/* the per-program glue (src/platform/sdl/glue.c, compiled into each program) */
extern int pfm_cb_ax, pfm_cb_bx, pfm_cb_cx, pfm_cb_dx, pfm_cb_si;   /* the registers of a mouse driver callback */
extern int (*pfm_cursor_at)(int x, int y);  /* the running program's: is its cursor drawn at row x, column y (tests) */
int  pfm_tick_read(void);                   /* every read of the tick counter (lock step: one timer interrupt; 1: a
                                               read inside a handler, which counts one tick without the hook) */
void pfm_set_tick_request(int ticks);
unsigned long pfm_tick_reads(void);         /* the reads of the tick counter so far (the tests' log) */       /* the script: the next read sets the counter to ticks first */
int  pfm_take_tick_set(int *ticks);         /* a tick count the script wants set (1: set it) */

/* lock step (the scripted tests): src/platform/sdl/script.c */
enum { PFM_POINT_TICK, PFM_POINT_MOUSE, PFM_POINT_STI, PFM_POINT_PAD };   /* lane 6.N: a read of the game pad */
extern void (*pfm_point_hook)(int kind);    /* called at each service point in lock step */

/* keyboard: an SDL scancode (USB HID usage, SDL_Scancode) as the bytes a PC keyboard (scan code set 1, as the
   controller translates it) sends: make or break, with the E0 / E1 prefixes; returns the count (0: no PC key) */
int pfm_scancode_bytes(int sdl_scancode, int down, unsigned char out[6]);

/* the window <-> mouse driver mapping (map.c): the picture is drawn into the rectangle vx, vy, vw, vh of the window
   (320 x 400 scan lines shown as vw x vh) */
struct pfm_view { int vx, vy, vw, vh; };
void pfm_window_to_unit(const struct pfm_view *v, float wx, float wy, int *u, int *w);
int  pfm_unit_to_range(int u, int lo, int hi);
void pfm_driver_to_window(const struct pfm_view *v, const int range[4], int x, int y, float *wx, float *wy);
void pfm_mouse_range(int range[4]);         /* the driver's ranges: min x, max x, min y, max y */
/* the view rectangle for a window of ww x wh: integer scale of 320 x 400 (aspect 0: 1:1 pixels, 320 x 400 -> x k,
   2k; aspect 1: 4:3, the 320 x 400 picture as 4:3 with integer factors where they fit) */
void pfm_view_for_window(int ww, int wh, int aspect, struct pfm_view *v);

/* the VGA (src/platform/host/vga.c) */
int pf_vga_scanout(unsigned char *pix, int maxrows, unsigned char *rgb);
unsigned pf_vga_start_address(void);
const unsigned char *pf_vga_plane(int p);
/* lane 5.T: the display as the front end and the test script see it - the machine: the VGA model's scan-out and CRTC
   start address (machine.c, through the three above); the direct backend: its own display
   (src/platform/native/display.c), no VGA */
int pfm_scanout(unsigned char *pix, int maxrows, unsigned char *rgb);   /* as pf_vga_scanout */
unsigned pfm_shown_address(void);           /* the start of the shown page in byte columns (page * 0x8000) */
/* frame -> 32-bit pixels (ARGB8888), 320 x rows */
void pfm_frame_argb(const unsigned char *pix, int rows, const unsigned char *rgb, unsigned *out);
/* the CRC-32 of the four planes of the shown page (32000 bytes each), as the fake backend's `screen` prints it */
void pfm_screen_crcs(unsigned long crc[4]);
unsigned long pfm_crc32(unsigned long c, const unsigned char *p, unsigned long n);

#endif
