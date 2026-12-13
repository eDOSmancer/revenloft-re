/* @host */
/* native.h - the direct backend of the platform interface on a modern host (phase 5, lane 5.K; docs/REFACTOR.md 6.6
   "Status: 5.K", docs/refactor/native-inventory.md).  Two parts:
     events.c  one per process: the events the front end posts (src/platform/sdl/sdl.c, the test script script.c) -
               the timer, the keyboard's bytes, the mouse - queued and delivered to the running program on its own
               thread at the backend's entry points (the pf_ calls), the pointer's state in the coordinates of the
               interface (pf_mouse_set_range_x / _y, pf_mouse_set_pos: 0..639 x 0..199 after a reset), the tick
               count's reads in lock step, the blocks of pf_dosmem_alloc; it also answers the front end's calls of
               src/platform/sdl/machine.h, so that the SDL front end, the script, the program runs and the AIL adapter
               are the same for both SDL configurations;
     native.c  per program (compiled with the program's names, as src/platform/sdl/glue.c): every pf_ function the
               engine, res and game layers call, written on events.c, the DOS-name file layer (src/platform/host/dosfs.c)
               and the C library - no interrupt vector, port, int 33h, DPMI or real-mode memory.
   The interface between the two is this header.  Nothing here is SDL: the unit tests drive it directly. */
#ifndef PF_NATIVE_H
#define PF_NATIVE_H

/* the running program's handlers (native.c pf_irq_install / pf_mouse_install_callback): called by events.c on the
   program's thread with delivery held (a handler is never entered twice; pf_irq_save inside one returns "held") */
struct pfn_handlers {
    void (*tick)(void);                     /* the timer: one tick of 65536 / 1193182 s */
    void (*key)(int byte);                  /* one byte of the keyboard: scan code set 1, make / break, E0 / E1 prefixes */
};
void pfn_attach(const struct pfn_handlers *h);      /* 0: none (before pf_irq_install, after pf_irq_uninstall) */
/* the mouse: the program's entry for the events in mask (bit 0 moved, 1 / 2 left down / up, 3 / 4 right down / up),
   with the event bits, the buttons and the pointer's x (0..639) and y (0..199 or the range the program set) */
void pfn_mouse_attach(int mask, void (*fn)(int events, int buttons, int x, int y));

/* holding the delivery: a section of the program that a handler must not enter (pf_irq_save / pf_irq_restore,
   pf_irq_disable / pf_irq_enable); pfn_hold returns the state before (1 held), pfn_release(state) puts it back and,
   when that releases, delivers what came meanwhile */
int  pfn_hold(void);
void pfn_release(int state);
void pfn_point(void);                       /* an entry point: deliver what is pending (unless held or inside a handler) */
int  pfn_in_handler(void);

/* the pointer (the coordinates of the interface: x 0..639, y as the range) */
int  pfn_mouse_reset(int *buttons);         /* the pointer at its start (320, 100), ranges 0..639 x 0..199, no entry; -1 */
void pfn_mouse_status(int *buttons, int *x, int *y);
void pfn_mouse_set(int x, int y);
void pfn_mouse_range_x(int lo, int hi);
void pfn_mouse_range_y(int lo, int hi);
void pfn_mouse_motion(int *mx, int *my);    /* the motion counted since the last call (mickeys: 8 per 8 units in x, 16 per 8 in y) */

/* memory a program asked for with pf_dosmem_alloc (zeroed, freed at the program's end); a handle for pf_dosmem_free */
void *pfn_block_alloc(unsigned bytes, unsigned *handle);
int  pfn_block_free(unsigned handle);

/* the time of day in timer ticks since midnight, counted on by every timer tick in real time (pf_boot_ticks; lock
   step: 0, as the tests pin it) */
unsigned long pfn_day_ticks(void);

/* lane 5.T: the display (display.c, one per process) that the video services of include/pf_video.h (video.c, per
   program) draw into and the front end shows (machine.h pfm_scanout).  The memory is 256 KB of pixels, one byte each:
   four display pages of 320 x 400 (0x20000 pixels each; eight of 320 x 200).  The game's view code counts in groups
   of four pixels (80 a row: the byte column of its tables); group o is the pixels 4o .. 4o + 3. */
#define PFN_PIXELS  0x40000UL
#define PFN_ROWS    400                 /* scan lines of the picture */
struct pfn_display {
    unsigned char px[PFN_PIXELS];       /* the pixels */
    unsigned char latch[4];             /* the four pixels of the group the last read loaded: what a group copy
                                           writes when its source lies outside the memory (pf_video_scroll_cols) */
    unsigned char dac[256][3];          /* the palette: 6-bit red, green, blue */
    unsigned char dac_part[3];          /* an entry's components written so far (it changes with its third) */
    int dac_index, dac_count;           /* the entry the next component goes to, the components it has */
    unsigned start;                     /* the first pixel shown (the shown page * its size; not `long`: video.c is compiled
                                           with the game's 32-bit long in the 64-bit build, lane 5.U) */
    unsigned line_cmp;                  /* the scan line from which pixel 0 on is shown (the split row * 2) */
    int rep;                            /* scan lines a row of pixels is shown: 1 (400 rows) or 2 (200 rows) */
    int graphics;                       /* 0: text mode (nothing of the pixels shown) */
};
extern struct pfn_display pfn_disp;
/* the wait for the start of the next vertical retrace (timing only: real time, 70 Hz of wall time, as the machine's
   display; lock step: none); not an entry point (events.c) */
void pfn_wait_retrace(void);
/* the running program's video state (video.c): saved / restored around a mouse event, as the DOS callback stub saves
   the mode-X module's state block (native.c on_mouse) */
#define PFN_VIDEO_STATE 64
void pfn_video_state(void *buf, int save);  /* buf: PFN_VIDEO_STATE bytes; save 1, restore 0 */
void pfn_video_set_rop(unsigned rop);       /* the raster operation byte (tests: no code of the game sets it) */

/* lane 6.H (register entry B1131): the game pad's state as the front end last posted it (machine.h pfm_pad_post, pfm_pad_settings):
   returns present; axis[6] raw, *buttons, settings[5] = dead zone, forward, turn, strafe, attack mask */
#define PFN_PAD_SETTINGS 27                 /* src/platform/sdl/machine.h PFM_PAD_SETTINGS (lane 6.K: 19; lane 6.L: 20; lane 6.N: 24; lane 6.O: 25; lane 6.Q: 26; lane 6.R: 27) */
int pfn_pad_get(int axis[6], unsigned *buttons, int settings[PFN_PAD_SETTINGS]);
void pfn_pad_point(void);                   /* lane 6.N: a read of the pad - the lock step's service point (the script's pad commands) */
/* lane 6.J: the program's overlay (include/pf_overlay.h) kept for the front end (machine.h pfm_overlay_get) */
struct pf_overlay_item;
void pfn_overlay_put(const struct pf_overlay_item *items, int n);
void pfn_overlay_image_put(int slot, int w, int h, int key, const unsigned char *pixels);   /* lane 6.K: its pictures */

#endif
