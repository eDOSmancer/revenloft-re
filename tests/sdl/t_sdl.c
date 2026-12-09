/* t_sdl.c - unit tests of the SDL3 backend's machine and mappings (phase 5, lane 5.F; tools/port/sdltest.py, `make
   sdl-test`).  No SDL library: the machine (src/platform/sdl/machine.c), the pure mappings (map.c), the AIL adapter
   (pf_audio.h: pfaudio.c) on the audio engine, the VGA and DOS file models of the host backend (src/platform/host).  Every expected
   value is written by hand with its source in the comment: scan code set 1 as the PC keyboard / 8042 send it, the int 33h
   and DPMI functions as documented, the VGA's CRT controller registers. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/stat.h>
#include <SDL3/SDL_scancode.h>
#include <i86.h>
#include "machine.h"
#include "pfa.h"

#if defined(__LP64__)
/* lane 5.X: the 64-bit unit test links src/platform/sdl/prog.c for the low arena of the direct backend's blocks; the C
   start-up globals it sets for a program run, which the program defines (tools/port/host/dosshim.c) */
int _argc; char **_argv;
#endif
static int checks, failed;
static void check(int ok, const char *what) { checks++; if (!ok) { failed++; printf("FAIL %s\n", what); } }
static void checkl(long got, long want, const char *what)
{
    checks++;
    if (got != want) { failed++; printf("FAIL %s: got %ld (0x%lx), expected %ld (0x%lx)\n", what, got, got, want, want); }
}

/* ------------------------------------------------------------------ keys */
static void key(int sc, int down, const char *want, const char *name)
{
    unsigned char b[6]; char got[32] = ""; int n = pfm_scancode_bytes(sc, down, b), k;
    for (k = 0; k < n; k++) sprintf(got + strlen(got), "%s%02x", k ? " " : "", b[k]);
    checks++;
    if (strcmp(got, want)) { failed++; printf("FAIL key %s %s: got \"%s\", expected \"%s\"\n", name, down ? "down" : "up", got, want); }
}
static void t_keys(void)
{
    int sc, sc2, n; unsigned char a[6], b[6];
    /* the keys the game reads (include/keys.h, the key code table g_kbd_code_table: letters, digits, Enter, Backspace,
       Esc, Space, the shift keys, F1..F10, the cursor pad 47h..51h) and their grey twins */
    key(SDL_SCANCODE_A, 1, "1e", "A"); key(SDL_SCANCODE_A, 0, "9e", "A");
    key(SDL_SCANCODE_Q, 1, "10", "Q (Alt+Q quits)"); key(SDL_SCANCODE_P, 1, "19", "P (pause)");
    key(SDL_SCANCODE_Z, 1, "2c", "Z"); key(SDL_SCANCODE_M, 1, "32", "M");
    key(SDL_SCANCODE_1, 1, "02", "1"); key(SDL_SCANCODE_9, 1, "0a", "9"); key(SDL_SCANCODE_0, 1, "0b", "0");
    key(SDL_SCANCODE_RETURN, 1, "1c", "Enter"); key(SDL_SCANCODE_ESCAPE, 1, "01", "Esc");
    key(SDL_SCANCODE_BACKSPACE, 1, "0e", "Backspace"); key(SDL_SCANCODE_SPACE, 1, "39", "Space"); key(SDL_SCANCODE_SPACE, 0, "b9", "Space");
    key(SDL_SCANCODE_TAB, 1, "0f", "Tab"); key(SDL_SCANCODE_MINUS, 1, "0c", "-"); key(SDL_SCANCODE_EQUALS, 1, "0d", "=");
    key(SDL_SCANCODE_LSHIFT, 1, "2a", "left Shift"); key(SDL_SCANCODE_LSHIFT, 0, "aa", "left Shift");
    key(SDL_SCANCODE_RSHIFT, 1, "36", "right Shift"); key(SDL_SCANCODE_LCTRL, 1, "1d", "left Ctrl");
    key(SDL_SCANCODE_LALT, 1, "38", "left Alt"); key(SDL_SCANCODE_LALT, 0, "b8", "left Alt");
    key(SDL_SCANCODE_RCTRL, 1, "e0 1d", "right Ctrl"); key(SDL_SCANCODE_RALT, 1, "e0 38", "right Alt (AltGr)");
    key(SDL_SCANCODE_RALT, 0, "e0 b8", "right Alt");
    key(SDL_SCANCODE_F1, 1, "3b", "F1"); key(SDL_SCANCODE_F9, 1, "43", "F9"); key(SDL_SCANCODE_F10, 1, "44", "F10");
    key(SDL_SCANCODE_F11, 1, "57", "F11"); key(SDL_SCANCODE_F12, 1, "58", "F12");
    key(SDL_SCANCODE_KP_7, 1, "47", "keypad 7 (Home)"); key(SDL_SCANCODE_KP_8, 1, "48", "keypad 8 (Up)");
    key(SDL_SCANCODE_KP_9, 1, "49", "keypad 9"); key(SDL_SCANCODE_KP_4, 1, "4b", "keypad 4"); key(SDL_SCANCODE_KP_5, 1, "4c", "keypad 5");
    key(SDL_SCANCODE_KP_6, 1, "4d", "keypad 6"); key(SDL_SCANCODE_KP_1, 1, "4f", "keypad 1"); key(SDL_SCANCODE_KP_2, 1, "50", "keypad 2");
    key(SDL_SCANCODE_KP_3, 1, "51", "keypad 3"); key(SDL_SCANCODE_KP_3, 0, "d1", "keypad 3");
    key(SDL_SCANCODE_KP_0, 1, "52", "keypad 0"); key(SDL_SCANCODE_KP_PERIOD, 1, "53", "keypad .");
    key(SDL_SCANCODE_KP_MINUS, 1, "4a", "keypad -"); key(SDL_SCANCODE_KP_PLUS, 1, "4e", "keypad +"); key(SDL_SCANCODE_KP_MULTIPLY, 1, "37", "keypad *");
    key(SDL_SCANCODE_KP_ENTER, 1, "e0 1c", "keypad Enter"); key(SDL_SCANCODE_KP_DIVIDE, 1, "e0 35", "keypad /");
    key(SDL_SCANCODE_UP, 1, "e0 48", "grey Up"); key(SDL_SCANCODE_UP, 0, "e0 c8", "grey Up");
    key(SDL_SCANCODE_DOWN, 1, "e0 50", "grey Down"); key(SDL_SCANCODE_LEFT, 1, "e0 4b", "grey Left"); key(SDL_SCANCODE_RIGHT, 1, "e0 4d", "grey Right");
    key(SDL_SCANCODE_HOME, 1, "e0 47", "grey Home"); key(SDL_SCANCODE_END, 1, "e0 4f", "grey End");
    key(SDL_SCANCODE_PAGEUP, 1, "e0 49", "grey PgUp"); key(SDL_SCANCODE_PAGEDOWN, 1, "e0 51", "grey PgDn"); key(SDL_SCANCODE_PAGEDOWN, 0, "e0 d1", "grey PgDn");
    key(SDL_SCANCODE_INSERT, 1, "e0 52", "Insert"); key(SDL_SCANCODE_DELETE, 1, "e0 53", "Delete");
    key(SDL_SCANCODE_LGUI, 1, "e0 5b", "left Windows key (B1064)"); key(SDL_SCANCODE_APPLICATION, 1, "e0 5d", "menu key");
    key(SDL_SCANCODE_PAUSE, 1, "e1 1d 45 e1 9d c5", "Pause"); key(SDL_SCANCODE_PAUSE, 0, "", "Pause");
    key(SDL_SCANCODE_PRINTSCREEN, 1, "e0 2a e0 37", "PrintScreen"); key(SDL_SCANCODE_PRINTSCREEN, 0, "e0 b7 e0 aa", "PrintScreen");
    key(SDL_SCANCODE_F13, 1, "", "F13 (no PC key)"); key(SDL_SCANCODE_UNKNOWN, 1, "", "unknown");
    key(SDL_SCANCODE_GRAVE, 1, "29", "`"); key(SDL_SCANCODE_SEMICOLON, 1, "27", ";"); key(SDL_SCANCODE_APOSTROPHE, 1, "28", "'");
    key(SDL_SCANCODE_COMMA, 1, "33", ","); key(SDL_SCANCODE_PERIOD, 1, "34", "."); key(SDL_SCANCODE_SLASH, 1, "35", "/");
    key(SDL_SCANCODE_LEFTBRACKET, 1, "1a", "["); key(SDL_SCANCODE_RIGHTBRACKET, 1, "1b", "]"); key(SDL_SCANCODE_BACKSLASH, 1, "2b", "\\");
    key(SDL_SCANCODE_NONUSBACKSLASH, 1, "56", "102nd key"); key(SDL_SCANCODE_CAPSLOCK, 1, "3a", "Caps Lock");
    key(SDL_SCANCODE_NUMLOCKCLEAR, 1, "45", "Num Lock"); key(SDL_SCANCODE_SCROLLLOCK, 1, "46", "Scroll Lock");
    /* every key: the break is the make with bit 7 set behind the same prefix; no two keys send the same make (but the
       ISO '#' key, which is the US backslash's position) */
    for (sc = 0; sc < SDL_SCANCODE_COUNT; sc++) {
        int m = pfm_scancode_bytes(sc, 1, a), k;
        if (m == 0 || sc == SDL_SCANCODE_PAUSE || sc == SDL_SCANCODE_PRINTSCREEN) continue;
        n = pfm_scancode_bytes(sc, 0, b);
        for (k = 0; k < m - 1; k++) if (a[k] != b[k]) break;
        check(n == m && k == m - 1 && b[m - 1] == (a[m - 1] | 0x80) && !(a[m - 1] & 0x80), "every key: break = make | 80h");
        for (sc2 = sc + 1; sc2 < SDL_SCANCODE_COUNT; sc2++) {
            unsigned char c[6]; int m2 = pfm_scancode_bytes(sc2, 1, c);
            if (m2 == m && !memcmp(a, c, (size_t)m) && !(sc == SDL_SCANCODE_BACKSLASH && sc2 == SDL_SCANCODE_NONUSHASH)) { checks++; failed++; printf("FAIL keys %d and %d send the same make\n", sc, sc2); }
        }
    }
}

/* ------------------------------------------------------------------ mouse coordinates, the view */
static void t_view(void)
{
    struct pfm_view v; int dx, dy, x, y, bad = 0; float wx, wy;
    static const int sizes[][3] = { { 1280, 800, 0 }, { 1920, 1080, 0 }, { 1920, 1080, 1 }, { 640, 400, 0 }, { 800, 600, 1 }, { 333, 211, 0 }, { 2560, 1440, 1 } };
    unsigned k;
    pfm_view_for_window(1280, 800, 0, &v);
    checkl(v.vx, 0, "view 1280x800: x"); checkl(v.vw, 1280, "view 1280x800: width (2 x 640)"); checkl(v.vh, 800, "view 1280x800: height (2 x 400)");
    pfm_view_for_window(1920, 1080, 0, &v);       /* b = min(3, 2) = 2: 1280 x 800 centred */
    checkl(v.vw, 1280, "view 1920x1080: width"); checkl(v.vh, 800, "view 1920x1080: height"); checkl(v.vx, 320, "view 1920x1080: x"); checkl(v.vy, 140, "view 1920x1080: y");
    pfm_view_for_window(1920, 1080, 1, &v);       /* 4:3: b = min(3, 2) = 2: 1280 x 960 */
    checkl(v.vw, 1280, "view 4:3 1920x1080: width"); checkl(v.vh, 960, "view 4:3 1920x1080: height"); checkl(v.vy, 60, "view 4:3 1920x1080: y");
    pfm_view_for_window(333, 211, 0, &v);         /* below one unit: fitted, 16:10 */
    checkl(v.vw, 333, "view 333x211: width"); checkl(v.vh, 208, "view 333x211: height");
    /* every driver position of the game's two ranges (0..27Eh x 0..C7h at the start, x 0..18Fh with the 400-line cursor)
       through the window and back, for each window size */
    for (k = 0; k < sizeof sizes / sizeof sizes[0]; k++) {
        static const int ranges[2][4] = { { 0, 0x27e, 0, 0xc7 }, { 0, 0x27e, 0, 0x18f } }; int r, u, w;
        pfm_view_for_window(sizes[k][0], sizes[k][1], sizes[k][2], &v);
        for (r = 0; r < 2; r++) for (y = ranges[r][2]; y <= ranges[r][3]; y++) for (x = ranges[r][0]; x <= ranges[r][1]; x++) {
            pfm_driver_to_window(&v, ranges[r], x, y, &wx, &wy); pfm_window_to_unit(&v, wx, wy, &u, &w);
            dx = pfm_unit_to_range(u, ranges[r][0], ranges[r][1]); dy = pfm_unit_to_range(w, ranges[r][2], ranges[r][3]);
            if (dx != x || dy != y) bad++;
        }
    }
    checkl(bad, 0, "mouse: every driver position -> window -> driver, 2 ranges, 7 window sizes");
    {   int u, w;
        pfm_view_for_window(1280, 800, 0, &v);
        pfm_window_to_unit(&v, 0, 0, &u, &w); checkl(u, 0, "window 0,0: u 0"); checkl(w, 0, "window 0,0: v 0");
        pfm_window_to_unit(&v, 640, 400, &u, &w); checkl(u, 32768, "the picture's middle: u 8000h"); checkl(w, 32768, "v 8000h");
        checkl(pfm_unit_to_range(32768, 0, 0x27e), 0x13f, "the middle of 0..27Eh: 13Fh (639 * 1/2)");
        checkl(pfm_unit_to_range(32768, 0, 0x18f), 200, "the middle of 0..18Fh: 200");
        pfm_window_to_unit(&v, 1279.99f, 799.99f, &u, &w); checkl(pfm_unit_to_range(u, 0, 0x27e), 0x27e, "the corner: x 27Eh"); checkl(pfm_unit_to_range(w, 0, 0xc7), 0xc7, "y C7h");
        pfm_window_to_unit(&v, -50, 900, &u, &w); checkl(u, 0, "outside the picture: clamped u"); checkl(w, 65535, "clamped v"); }
}

/* ------------------------------------------------------------------ the VGA's picture */
extern unsigned inp(unsigned port);
extern unsigned outp(unsigned port, unsigned value);
extern unsigned long bios_video(unsigned long ax);
extern void pf_vram_write(unsigned long addr, unsigned long value, int width);
static void crtc(int r, int v) { outp(0x3d4, (unsigned)r); outp(0x3d5, (unsigned)v); }
static void put(int plane, unsigned long off, int v) { outp(0x3c4, 2); outp(0x3c5, 1u << plane); pf_vram_write(0xa0000UL + off, (unsigned long)v, 1); }
static void t_vga(void)
{
    static unsigned char pix[320 * 400], rgb[768]; static unsigned argb[320 * 400]; int rows;
    bios_video(0x13);
    /* mode X 320 x 400, as the game's mode set: chain 4 off; CRTC underline 0, mode control E3h (byte mode); max scan 40h */
    outp(0x3c4, 4); outp(0x3c5, 0x06);
    crtc(0x11, 0x0e); crtc(0x14, 0); crtc(0x17, 0xe3); crtc(9, 0x40);
    put(1, 1, 7);                       /* pixel 5 of row 0: plane 1 (5 & 3), offset 1 (5 >> 2) */
    put(2, 399 * 80 + 79, 9);           /* pixel 318 of row 399: plane 2, offset 399 * 80 + 79 */
    put(0, 0x8000, 3);                  /* page 1 (8000h), pixel 0 */
    put(3, 80 + 2, 11);                 /* row 1, pixel 11: plane 3, offset 80 + 2 */
    outp(0x3c8, 7); outp(0x3c9, 63); outp(0x3c9, 0); outp(0x3c9, 32);   /* DAC 7 = 63, 0, 32 */
    rows = pf_vga_scanout(pix, 400, rgb);
    checkl(rows, 400, "scanout: 400 scan lines (vertical display end 18Fh + 1)");
    checkl(pix[5], 7, "scanout: row 0 pixel 5"); checkl(pix[4], 0, "scanout: row 0 pixel 4");
    checkl(pix[320 + 11], 11, "scanout: row 1 pixel 11");
    checkl(pix[399 * 320 + 318], 9, "scanout: row 399 pixel 318");
    checkl(rgb[21], 255, "DAC 7 red: 63 -> 255"); checkl(rgb[22], 0, "DAC 7 green"); checkl(rgb[23], 130, "DAC 7 blue: 32 -> 128 | 2");
    pfm_frame_argb(pix, rows, rgb, argb);
    checkl((long)argb[5], (long)0xffff0082UL, "ARGB of pixel 5"); checkl((long)argb[0], (long)0xff000000UL, "ARGB of pixel 0 (DAC 0 black)");
    crtc(9, 0x41);                      /* each memory row twice (mode 13h's max scan line 1): 200 rows */
    pf_vga_scanout(pix, 400, rgb);
    checkl(pix[320 + 5], 7, "double scan: row 1 repeats row 0"); checkl(pix[2 * 320 + 11], 11, "double scan: row 2 shows memory row 1");
    crtc(9, 0x40); crtc(0x0c, 0x80); crtc(0x0d, 0x00);   /* start address 8000h: page 1 */
    crtc(0x18, 200); crtc(7, 0x1f & ~0x10);               /* line compare 200 (bit 8 in 07h bit 4 clear, bit 9 in 09h bit 6 clear) */
    crtc(9, 0x00);
    pf_vga_scanout(pix, 400, rgb);
    checkl(pix[0], 3, "start address 8000h: row 0 is page 1's");
    checkl(pix[5], 0, "page 1: pixel 5 empty");
    checkl(pix[200 * 320 + 5], 7, "split screen: at line compare 200 the address restarts at 0 (page 0's row 0)");
    checkl(pix[201 * 320 + 11], 11, "split screen: row 201 is page 0's row 1");
    checkl(pf_vga_start_address(), 0x8000, "start address read back");
#ifndef PF_NATIVE
    checkl(pfm_shown_address(), 0x8000, "shown address (lane 5.T: the front end's, machine.c)");
    {   unsigned long c[4]; static unsigned char z[32000]; unsigned long zc = pfm_crc32(0, z, 32000);
        pfm_screen_crcs(c);
        check(c[1] == zc && c[2] == zc && c[3] == zc && c[0] != zc, "screen CRCs: the shown page's planes (only plane 0 has a byte)");
        checkl((long)pfm_crc32(0, (const unsigned char *)"123456789", 9), (long)0xcbf43926UL, "CRC-32 check value"); }
#endif
    crtc(0x0c, 0); crtc(0x18, 0xff); crtc(7, 0x1f); crtc(9, 0x40);
}

#ifdef PF_NATIVE
/* ------------------------------------------------------------------ the direct backend's display (lane 5.T) */
/* the same picture as t_vga on src/platform/native/display.c, which the direct program shows instead of the VGA model:
   the pixels row-major (pixel x of row r of page p at p * 0x20000 + r * 320 + x), rows once or twice, the shown page,
   the split row, the palette, text mode */
#include "native.h"
static void t_display(void)
{
    static unsigned char pix[320 * 400], rgb[768]; static unsigned argb[320 * 400]; int rows;
    pfn_disp.graphics = 1; pfn_disp.rep = 1; pfn_disp.line_cmp = 0x3ff; pfn_disp.start = 0;
    pfn_disp.px[5] = 7;                               /* row 0 pixel 5 */
    pfn_disp.px[399 * 320 + 318] = 9;                 /* row 399 pixel 318 */
    pfn_disp.px[0x20000] = 3;                         /* page 1, pixel 0 */
    pfn_disp.px[320 + 11] = 11;                       /* row 1 pixel 11 */
    pfn_disp.dac[7][0] = 63; pfn_disp.dac[7][1] = 0; pfn_disp.dac[7][2] = 32;
    rows = pfm_scanout(pix, 400, rgb);
    checkl(rows, 400, "display: 400 scan lines");
    checkl(pix[5], 7, "display: row 0 pixel 5"); checkl(pix[4], 0, "display: row 0 pixel 4");
    checkl(pix[320 + 11], 11, "display: row 1 pixel 11");
    checkl(pix[399 * 320 + 318], 9, "display: row 399 pixel 318");
    checkl(rgb[21], 255, "display: palette 7 red: 63 -> 255"); checkl(rgb[22], 0, "display: green"); checkl(rgb[23], 130, "display: blue: 32 -> 128 | 2");
    pfm_frame_argb(pix, rows, rgb, argb);
    checkl((long)argb[5], (long)0xffff0082UL, "display: ARGB of pixel 5");
    pfn_disp.rep = 2;                                 /* each row twice: 200 rows */
    pfm_scanout(pix, 400, rgb);
    checkl(pix[320 + 5], 7, "display: rows twice - row 1 repeats row 0"); checkl(pix[2 * 320 + 11], 11, "display: row 2 shows pixel row 1");
    pfn_disp.rep = 1; pfn_disp.start = 0x20000; pfn_disp.line_cmp = 200;   /* page 1 shown, split at line 200 */
    pfm_scanout(pix, 400, rgb);
    checkl(pix[0], 3, "display: page 1 shown: row 0 is page 1's");
    checkl(pix[5], 0, "display: page 1: pixel 5 empty");
    checkl(pix[200 * 320 + 5], 7, "display: split: at line 200 pixel 0 on (page 0's row 0)");
    checkl(pix[201 * 320 + 11], 11, "display: split: row 201 is page 0's row 1");
    checkl(pfm_shown_address(), 0x8000, "display: shown address (byte columns: page 1 = 8000h)");
    {   unsigned long c[4]; static unsigned char z[32000]; unsigned long zc = pfm_crc32(0, z, 32000);
        pfm_screen_crcs(c);
        check(c[1] == zc && c[2] == zc && c[3] == zc && c[0] != zc, "display: screen CRCs: the shown page's planes (only pixel 0, plane 0, has a byte)");
        checkl((long)pfm_crc32(0, (const unsigned char *)"123456789", 9), (long)0xcbf43926UL, "CRC-32 check value"); }
    pfn_disp.graphics = 0;
    checkl(pfm_scanout(pix, 400, rgb), 0, "display: text mode: no rows");
    memset(&pfn_disp, 0, sizeof pfn_disp); pfn_disp.line_cmp = 0x3ff; pfn_disp.rep = 2;
}
#endif

#ifndef PF_NATIVE
/* ------------------------------------------------------------------ the machine */
static int timer_calls, kbd_n, cb_n, cb_ax, cb_bx, cb_cx, cb_dx; static unsigned char kbd_bytes[16];
static void my_timer(void) { timer_calls++; }
static void my_kbd(void)               /* as pf_irq_keyboard_handler: port 60h, the 61h strobe, cli / sti, EOI */
{
    unsigned p61;
    kbd_bytes[kbd_n++] = (unsigned char)inp(0x60);
    p61 = inp(0x61); outp(0x61, p61 | 0x80); outp(0x61, p61);
    _disable(); _enable(); outp(0x20, 0x20);
}
static void my_cb(void) { cb_n++; cb_ax = pfm_cb_ax; cb_bx = pfm_cb_bx; cb_cx = pfm_cb_cx; cb_dx = pfm_cb_dx; }
extern unsigned flags_save_cli(void);
extern void flags_load(unsigned);
extern int ms_reset(int *buttons);
extern void ms_status(short *st), ms_xrange(int, int), ms_yrange(int, int), ms_setpos(int row, int col);
extern unsigned motion_read(void);
extern void (*_dos_getvect(unsigned n))();
extern void _dos_setvect(unsigned n, void (*h)());
static void t_machine(void)
{
    int k, buttons; short st[3]; unsigned f; union REGS r; struct SREGS sr; void *p;
    pfm_init(PFM_LOCKSTEP); pfm_bind_game_thread(); pfm_program_start(2);
    /* PIT: channel 0 at the BIOS divisor: 65536 / 1193182 Hz = 54925401 ns (18.2065 Hz) */
    checkl((long)(1000000000.0 * PFM_PIT_DIVISOR / PFM_PIT_CLOCK), 54925401L, "PIT period in ns (sdl.c's tick)");
    check(_dos_getvect(8) != 0 && _dos_getvect(9) != 0, "vectors 8 / 9 at the start: the BIOS's");
    _dos_setvect(8, my_timer); _dos_setvect(9, my_kbd);
    check(_dos_getvect(8) == (void (*)())my_timer, "_dos_getvect returns what _dos_setvect put");
    /* lock step: every read of the counter delivers one timer interrupt first */
    for (k = 0; k < 5; k++) pfm_tick_read();
    checkl(timer_calls, 5, "lock step: 5 reads, 5 timer interrupts");
    checkl((long)pfm_bios_ticks(), 0, "lock step: the BIOS tick stays pinned");
    /* the interrupt flag: an event while IF is clear waits for the sti */
    _disable();
    pfm_post_key(0x1e); pfm_post_key(0x9e); pfm_service();
    checkl(kbd_n, 0, "IF clear: the keyboard interrupt waits");
    _enable();
    checkl(kbd_n, 2, "sti: both bytes delivered");
    checkl(kbd_bytes[0], 0x1e, "port 60h: the make code"); checkl(kbd_bytes[1], 0x9e, "port 60h: the break code");
    f = flags_save_cli(); checkl((long)(f & 0x200), 0x200, "flags_save_cli: IF was set");
    pfm_post_key(0xe0); pfm_service(); checkl(kbd_n, 2, "flags saved and cleared: waits");
    flags_load(f); checkl(kbd_n, 3, "flags restored with IF: delivered");
    pfm_tick_read();                    /* a handler's own _enable does not deliver inside the handler */
    checkl(timer_calls, 6, "one more tick");
    /* the mouse driver */
    checkl(ms_reset(&buttons), 0xffff, "int 33h fn 0: installed (AX FFFFh)"); checkl(buttons, 2, "fn 0: two buttons");
    ms_status(st); checkl(st[0], 0, "fn 3 after the reset: no button"); checkl(st[1], 320, "fn 3: x at the centre"); checkl(st[2], 100, "fn 3: y at the centre");
    ms_xrange(0, 0x27e); ms_yrange(0, 0xc7);
    memset(&r, 0, sizeof r); memset(&sr, 0, sizeof sr);
    r.w.ax = 0x0c; r.w.cx = 0x1f; r.x.edx = (unsigned)(unsigned long)my_cb;    /* fn 0Ch: the event handler, all events */
    int386x(0x33, &r, &r, &sr);
    checkl((long)pfm_mouse_callback_mask(), 0x1f, "fn 0Ch: the event mask");
    pfm_post_mouse(100 * 65536 / 639 + 1, 50 * 65536 / 200 + 1, 1, 4, -6); pfm_service();   /* the place of 100, 50 in 0..27Eh x 0..C7h */
    checkl(cb_n, 1, "a move with a press: one callback"); checkl(cb_ax, 3, "callback AX: moved (1) + left pressed (2)");
    checkl(cb_bx, 1, "callback BX: left button"); checkl(cb_cx, 100, "callback CX: x"); checkl(cb_dx, 50, "callback DX: y");
    ms_status(st); checkl(st[0], 1, "fn 3: left held"); checkl(st[1], 100, "fn 3: x"); checkl(st[2], 50, "fn 3: y");
    checkl((long)motion_read(), (long)(4u << 16 | 0xfffau), "fn 0Bh: mickeys CX 4 (high word), DX -6 (low word)");
    checkl((long)motion_read(), 0, "fn 0Bh: counters cleared by the read");
    pfm_post_mouse(65535, 65535, 0, 0, 0); pfm_service();
    checkl(cb_ax, 1 | 4, "callback: moved, left released"); checkl(cb_cx, 0x27e, "the picture's corner: x 27Eh, the range's end"); checkl(cb_dx, 0xc7, "y C7h");
    ms_setpos(20, 30); ms_status(st); checkl(st[1], 60, "fn 4: x = column * 2"); checkl(st[2], 20, "fn 4: y = row");
    {   /* DPMI 0300h: int 33h through the real-mode register block (the SWIFT query 53C1h: no such driver) */
        struct { int edi, esi, ebp, res, ebx, edx, ecx, eax; short flags, es, ds, fs, gs, ip, cs, sp, ss; } __attribute__((packed)) rm;
        memset(&rm, 0, sizeof rm); rm.eax = 0x53c1;
        memset(&r, 0, sizeof r); r.x.eax = 0x300; r.x.ebx = 0x33; r.x.edi = (unsigned)(unsigned long)&rm;
        int386x(0x31, &r, &r, &sr);
        checkl(r.x.cflag, 0, "DPMI 0300h: done"); checkl(rm.eax, 0, "int 33h 53C1h: AX 0 (no SWIFT device)");
        memset(&rm, 0, sizeof rm); rm.eax = 3; int386x(0x31, &r, &r, &sr);
        checkl(rm.ecx, 60, "DPMI 0300h int 33h fn 3: CX"); }
    /* DPMI 0100h / 0006h / 0101h: DOS memory at its real address */
    memset(&r, 0, sizeof r); r.x.eax = 0x100; r.x.ebx = 0x20;     /* 512 bytes */
    int386(0x31, &r, &r);
    if (r.x.cflag) printf("note: no conventional memory arena (mmap at 10000h refused); DPMI checks skipped\n");
    else {
        unsigned seg = r.x.eax, sel = r.x.edx;
        p = (void *)((unsigned long)seg << 4);
        check(seg >= 0x1000 && seg < 0xa000, "DPMI 0100h: a segment below A000h");
        memset(p, 0x5a, 512); check(((unsigned char *)p)[511] == 0x5a, "DPMI 0100h: segment << 4 is the block");
        checkl((long)pfm_dos_block_size((char *)p + 12), 500, "the block's extent from an address inside it");
        memset(&r, 0, sizeof r); r.x.eax = 6; r.x.ebx = sel; int386(0x31, &r, &r);
        checkl((long)((unsigned long)r.w.cx << 16 | r.w.dx), (long)((unsigned long)seg << 4), "DPMI 0006h: the selector's base");
        memset(&r, 0, sizeof r); r.x.eax = 0x100; r.x.ebx = 0x10; int386(0x31, &r, &r);
        checkl((long)r.x.eax, (long)(seg + 0x20), "a second block right behind the first");
        memset(&r, 0, sizeof r); r.x.eax = 0x101; r.x.edx = sel; int386(0x31, &r, &r); checkl(r.x.cflag, 0, "DPMI 0101h: freed");
        memset(&r, 0, sizeof r); r.x.eax = 0x101; r.x.edx = sel; int386(0x31, &r, &r); checkl(r.x.cflag, 1, "DPMI 0101h twice: error");
        memset(&r, 0, sizeof r); r.x.eax = 0x100; r.x.ebx = 0x8; int386(0x31, &r, &r);
        checkl((long)r.x.eax, (long)seg, "first fit: the freed gap is used again");
    }
    memset(&r, 0, sizeof r); r.x.eax = 0x501; int386(0x31, &r, &r); checkl(r.x.cflag, 1, "DPMI 0501h: not offered");
    memset(&r, 0, sizeof r); r.x.eax = 0x0f00; int386(0x10, &r, &r); checkl(r.h.al, 0x13, "int 10h fn 0Fh: the VGA model's mode");
    /* a new program: no vector, no handler of the last one */
    pfm_program_start(1);
    check(_dos_getvect(8) != (void (*)())my_timer, "program start: the vectors are the BIOS's again");
    checkl((long)pfm_mouse_callback_mask(), 0, "program start: no mouse handler");
    pfm_tick_read(); checkl(timer_calls, 6, "program start: the old timer handler is not called");
}

/* ------------------------------------------------------------------ interrupt delivery in real time (lane 5.G) */
static int nested_calls;
static void nesting_timer(void) { timer_calls++; _enable(); pfm_service(); pfm_tick_read(); }   /* a handler's sti and service points */
extern int pf_machine_in(unsigned port, unsigned *value);
static void t_delivery(void)
{
    unsigned v; union REGS r; long t0, k0; struct pfm_stats s0;
    pfm_init(PFM_REALTIME); pfm_bind_game_thread(); pfm_program_start(2);
    _dos_setvect(8, my_timer); _dos_setvect(9, my_kbd);
    /* synchronous: an event waits for the game's next entry point into the machine */
    pfm_set_delivery(PFM_DELIVER_SYNC); checkl(pfm_delivery(), PFM_DELIVER_SYNC, "delivery: sync");
    s0 = pfm_stats; t0 = timer_calls; k0 = kbd_n;
    pfm_post_timer();
    checkl(timer_calls, t0, "sync: posted, not delivered without an entry point");
    pf_machine_in(0x61, &v); checkl(timer_calls, t0 + 1, "sync: a port read delivers it");
    pfm_post_key(0x1e); memset(&r, 0, sizeof r); r.x.eax = 0x0f00; int386(0x10, &r, &r);
    checkl(kbd_n, k0 + 1, "sync: an int386 call delivers the key byte");
    _disable(); pfm_post_timer(); pf_machine_in(0x61, &v); checkl(timer_calls, t0 + 1, "sync: IF clear, the port read does not deliver");
    _enable(); checkl(timer_calls, t0 + 2, "sync: the sti delivers");
    pfm_post_timer(); pfm_tick_read(); checkl(timer_calls, t0 + 3, "sync: a read of the tick counter delivers");
    pfm_post_timer(); pfm_safety_net(0); checkl(timer_calls, t0 + 4, "sync: the safety net's signal delivers an old event");
    checkl((long)(pfm_stats.safety_net - s0.safety_net), 1, "sync: the safety net counted");
    pfm_safety_net(0); checkl((long)(pfm_stats.safety_net - s0.safety_net), 1, "safety net: nothing pending, no signal");
    /* signal: the event interrupts the game's thread at once */
    pfm_set_delivery(PFM_DELIVER_SIGNAL);
    pfm_post_timer(); checkl(timer_calls, t0 + 5, "signal: delivered without an entry point");
    /* no re-entry: a handler that sets IF and reaches service points while more events are pending */
    _dos_setvect(8, nesting_timer);
    pfm_set_delivery(PFM_DELIVER_SYNC);
    pfm_post_timer(); pfm_post_timer(); pfm_post_timer(); pfm_service();
    checkl(timer_calls, t0 + 8, "nesting handler: three ticks, one after the other");
    checkl((long)(pfm_stats.reentries - s0.reentries), 0, "no handler re-entered");
    checkl((long)(pfm_stats.posted[0] - s0.posted[0]), 8, "stats: 8 timer events posted");
    checkl((long)(pfm_stats.dispatched[0] - s0.dispatched[0]), 8, "stats: 8 dispatched");
    checkl((long)(pfm_stats.dispatched[1] - s0.dispatched[1]), 1, "stats: 1 key byte dispatched");
    (void)nested_calls;
    pfm_set_delivery(PFM_DELIVER_DEFAULT);
    pfm_init(PFM_LOCKSTEP); pfm_program_start(2);
}

#else
/* ------------------------------------------------------------------ the direct backend's events (lane 5.K; PF_NATIVE:
   tools/port/sdltest.py --backend=direct links src/platform/native/events.c in place of the machine) */
#include "native.h"
static int ticks_n, keys_n, mouse_n, m_ev, m_b, m_x, m_y; static unsigned char key_bytes[16];
static void d_tick(void) { ticks_n++; }
static void d_key(int b) { key_bytes[keys_n++ & 15] = (unsigned char)b; }
static void d_mouse(int ev, int b, int x, int y) { mouse_n++; m_ev = ev; m_b = b; m_x = x; m_y = y; }
static int nested_ticks;
static void d_nesting_tick(void) { nested_ticks++; pfn_release(pfn_hold()); pfn_point(); pfm_tick_read(); }
static const struct pfn_handlers dh = { d_tick, d_key }, dh_nest = { d_nesting_tick, d_key };
static void t_direct(void)
{
    int b, x, y, mx, my, s; void *p; unsigned h, h2; struct pfm_stats s0;
    pfm_init(PFM_LOCKSTEP); pfm_bind_game_thread(); pfm_program_start(2);
    /* before pf_irq_install: a tick reaches nobody, a key byte is lost (DOS: the BIOS's handlers) */
    pfm_post_timer(); pfm_post_key(0x1e); pfm_service();
    checkl(ticks_n + keys_n, 0, "no handlers attached: nothing delivered");
    pfn_attach(&dh);
    pfm_tick_read(); pfm_tick_read(); pfm_tick_read(); checkl(ticks_n, 3, "lock step: each tick read delivers one tick first");
    checkl((long)pfm_tick_reads(), 3, "the reads counted");
    checkl((long)pfm_bios_ticks(), 0, "lock step: the time of day stays pinned");
    /* holding: what comes meanwhile waits; the release delivers (DOS: cli ... sti) */
    s = pfn_hold(); checkl(s, 0, "pfn_hold: open before");
    pfm_post_key(0x1e); pfm_post_key(0x9e); pfm_service(); pfn_point(); checkl(keys_n, 0, "held: no delivery at an entry point");
    checkl(pfn_hold(), 1, "pfn_hold inside a held section: held before");
    pfn_release(1); checkl(keys_n, 0, "released to held: still held");
    pfn_release(s); checkl(keys_n, 2, "released: both bytes delivered");
    checkl(key_bytes[0], 0x1e, "the make code as posted"); checkl(key_bytes[1], 0x9e, "the break code as posted");
    pfm_post_key(0xe0); pfm_post_key(0x48); pfm_service(); checkl(keys_n, 4, "E0 prefix and code: two bytes, as port 60h gives them");
    checkl(key_bytes[2], 0xe0, "E0 delivered as a byte");
    /* a handler is never entered twice; its own release does not deliver inside it; a hold inside it ends with it */
    pfn_attach(&dh_nest); s0 = pfm_stats;
    pfm_post_timer(); pfm_post_timer(); pfm_post_timer(); pfm_service();
    checkl(nested_ticks, 3, "three ticks, one after the other");
    checkl((long)(pfm_stats.dispatched[0] - s0.dispatched[0]), 3, "stats: 3 dispatched");
    checkl(pfn_hold(), 0, "after a handler that held: open again (its section ended with it)"); pfn_release(0);
    pfn_attach(&dh);
    /* the pointer: reset to 320, 100 in 0..639 x 0..199, the program's ranges and position, events with the mask */
    checkl(pfn_mouse_reset(&b), 0xffff, "reset: present (0xffff, as int 33h fn 0)"); checkl(b, 2, "two buttons");
    pfn_mouse_status(&b, &x, &y); checkl(x, 320, "start x 320"); checkl(y, 100, "start y 100"); checkl(b, 0, "no button");
    pfn_mouse_range_x(0x27e, 0); pfn_mouse_range_y(0, 0xc7);
    { int r[4]; pfm_mouse_range(r); checkl(r[0], 0, "x range swapped: 0"); checkl(r[1], 0x27e, "x max 27Eh"); checkl(r[3], 0xc7, "y max C7h"); }
    pfn_mouse_set(2 * 160, 1000); pfn_mouse_status(&b, &x, &y); checkl(x, 320, "set x 320"); checkl(y, 0xc7, "set y clamped to C7h");
    pfn_mouse_attach(0x1f, d_mouse);
    checkl((long)pfm_mouse_callback_mask(), 0x1f, "the mask");
    pfm_post_mouse(100 * 65536 / 639 + 1, 50 * 65536 / 200 + 1, 1, 4, -6); pfm_service();
    checkl(mouse_n, 1, "one mouse event"); checkl(m_ev, 3, "moved + left down"); checkl(m_b, 1, "left held");
    checkl(m_x, 100, "x 100 (unit -> range 0..27Eh)"); checkl(m_y, 50, "y 50");
    pfn_mouse_motion(&mx, &my); checkl(mx, 4, "motion x 4 mickeys"); checkl(my, -6, "motion y -6");
    pfn_mouse_motion(&mx, &my); checkl(mx | my, 0, "motion read: cleared");
    pfn_mouse_attach(4, d_mouse); pfm_post_mouse(65535, 65535, 0, 0, 0); pfm_service();
    checkl(m_ev, 4, "masked to left up only"); checkl(m_x, 0x27e, "corner x"); checkl(m_y, 0xc7, "corner y");
    /* blocks: zeroed, the extent from an address inside, freed */
    p = pfn_block_alloc(500, &h); check(p != 0, "a block");
    if (p) { checkl(((unsigned char *)p)[499], 0, "zeroed"); checkl((long)pfm_dos_block_size((char *)p + 12), 500, "extent: 500 rounded to 512, less the 12 in front"); }
#if defined(__LP64__)
    /* lane 5.X: the 64-bit build keeps the blocks in the low arena (src/platform/sdl/prog.c pfm_low_malloc): the game
       stores their addresses in 4-byte slots and ints (docs/refactor/bits64-inventory.md section 4) */
    check(p && (unsigned long)p + 512 < 0x80000000UL, "64-bit: the block below 2 GB");
#endif
    p = pfn_block_alloc(8, &h2); checkl(pfn_block_free(h2), 0, "freed"); checkl(pfn_block_free(h2), -1, "freed twice: error");
    checkl((long)pfm_dos_block_size(&b), 0, "not in a block: 0");
    /* the delivery mode: sync only; the signal is refused, the safety net does nothing */
    pfm_set_delivery(PFM_DELIVER_SIGNAL); checkl(pfm_delivery(), PFM_DELIVER_SYNC, "--irq signal: refused, sync");
    pfm_safety_net(0); checkl((long)pfm_stats.safety_net, 0, "no safety net");
    /* a program's start: no handlers, no mouse entry, the blocks freed, pending events dropped */
    pfm_post_timer(); pfm_program_start(1);
    checkl((long)pfm_mouse_callback_mask(), 0, "program start: no mouse entry"); checkl(pfm_program(), 1, "program 1");
    pfm_service(); checkl(ticks_n, 3, "program start: the last run's event dropped, no handler");
    checkl(pfn_block_free(h), -1, "program start: blocks freed");
    pfm_init(PFM_REALTIME); pfm_program_start(2);
    pfn_attach(&dh); pfm_post_timer(); pfm_tick_read(); checkl(ticks_n, 4, "real time: a tick read delivers");
    pfm_init(PFM_LOCKSTEP); pfm_program_start(2);
}
static void *blocks_alloc(unsigned bytes, unsigned *seg, unsigned *sel) { *seg = 0; return pfn_block_alloc(bytes, sel); }
#define pfm_dos_alloc blocks_alloc              /* the AIL adapter's buffers: the direct backend's blocks */
#endif
/* ------------------------------------------------------------------ the DOS file names */
extern int port_open(const char *path, int flags, ...);
extern void pf_dosfs_mount(int drive, const char *dir);
static void t_files(void)
{
    char cwd[1024], dir[1100]; int fd; FILE *f;
    if (!getcwd(cwd, sizeof cwd)) return;
    snprintf(dir, sizeof dir, "%s/cd", cwd); mkdir(dir, 0777);
    snprintf(dir, sizeof dir, "%s/cd/Rloft", cwd); mkdir(dir, 0777);
    snprintf(dir, sizeof dir, "%s/cd/Rloft/Res9", cwd);
    if ((f = fopen(dir, "w")) != 0) { fputs("x", f); fclose(f); }
    snprintf(dir, sizeof dir, "%s/cd", cwd);
    pf_dosfs_mount(5, dir);                                  /* F: as INFO.DAT names it */
    fd = port_open("F:\\RLOFT\\RES9", O_RDONLY | 0x40000000); check(fd >= 0, "F:\\RLOFT\\RES9 finds cd/Rloft/Res9 (any case)"); if (fd >= 0) close(fd);
    fd = port_open("f:\\rloft\\res9", O_RDONLY); check(fd >= 0, "lower-case DOS name"); if (fd >= 0) close(fd);
    fd = port_open("G:\\RES9", O_RDONLY); check(fd < 0, "a drive not mounted");
}

/* lane 5.R: the cases of the DOS-name layer that broke loading a saved game (docs/REFACTOR.md 6.6 "Status: 5.R"): the CD
   at the start directory's own letter D: (an installation whose INFO.DAT names D:\RLOFT), the save slots' directory
   service (chdir into WORK, the FCB delete there, chdir ".."), a name with an empty extension ("COLORS."), and
   searches that are not run to their end (pf_file_size reads one entry of each) */
#pragma pack(push, 1)
struct t_find { char reserved[21]; char attrib; unsigned short wr_time, wr_date; unsigned int size; char name[13]; };
#pragma pack(pop)
extern int port_chdir(const char *path);
extern unsigned _dos_findfirst(const char *path, unsigned attr, struct t_find *f), _dos_findnext(struct t_find *f);
extern void _dos_getdrive(unsigned *drive);
extern void fcb_delete(const char *fcb);
static void t_files_game(void)
{
    char cwd[1024], dir[1100], fcb[12]; int fd, k, n; FILE *f; unsigned drive = 0; struct stat st;
    static struct t_find rec[100]; struct t_find one;
    static const char *const files[] = { "COLORS", "WORK/SAVE.DAT", "WORK/LEV022.DAT", "SAVE01/SAVE.DAT", "SAVE01/LEV022.DAT", "cd2/RLOFT/RES9" };
    if (!getcwd(cwd, sizeof cwd)) return;
    mkdir("WORK", 0777); mkdir("SAVE01", 0777); mkdir("cd2", 0777); mkdir("cd2/RLOFT", 0777);
    for (k = 0; k < 6; k++) if ((f = fopen(files[k], "w")) != 0) { fputs("x", f); fclose(f); }
    snprintf(dir, sizeof dir, "%s/cd2", cwd);
    pf_dosfs_mount(3, dir);                                  /* D: as the owner's INFO.DAT names it: the start directory's letter */
    _dos_getdrive(&drive); check(drive == 3, "the CD at D:: the game directory is C: (the current drive), as installed on the PC");
    fd = port_open("D:\\RLOFT\\RES9", O_RDONLY | 0x40000000); check(fd >= 0, "D:\\RLOFT\\RES9 is the CD's file"); if (fd >= 0) close(fd);
    fd = port_open("COLORS", O_RDONLY | 0x40000000); check(fd >= 0, "COLORS (relative) is the game directory's"); if (fd >= 0) close(fd);
    check(port_chdir("WORK") == 0, "chdir WORK on the game's drive (res_slot_clear) with the CD at D:");
    fcb[0] = 0; memset(fcb + 1, '?', 11);
    fcb_delete(fcb);
    check(stat("SAVE.DAT", &st) != 0 && stat("LEV022.DAT", &st) != 0, "the FCB delete empties WORK (the current directory)");
    check(port_chdir("..") == 0, "chdir .. back to the game directory");
    check(getcwd(dir, sizeof dir) && !strcmp(dir, cwd), "the process is in the game directory again");
    check(stat("COLORS", &st) == 0 && stat("SAVE01/SAVE.DAT", &st) == 0, "the FCB delete left the other directories alone");
    fd = port_open("COLORS.", O_RDONLY | 0x40000000); check(fd >= 0, "COLORS. (an empty extension) names COLORS, as on DOS"); if (fd >= 0) close(fd);
    fd = port_open("colors.", O_RDONLY | 0x40000000); check(fd >= 0, "colors. (lower case, empty extension)"); if (fd >= 0) close(fd);
    fd = port_open("SAVE01.\\SAVE.DAT", O_RDONLY | 0x40000000); check(fd >= 0, "a directory with an empty extension"); if (fd >= 0) close(fd);
    for (k = n = 0; k < 100; k++) n += _dos_findfirst("COLORS", 0, &rec[k]) == 0;   /* each search left after its first entry */
    check(n == 100, "100 searches not run to their end each find their entry");
    for (k = n = 0; k < 100; k++) n += _dos_findfirst("SAVE01\\SAVE.DAT", 0, &one) == 0;   /* pf_file_size: one record again and again */
    check(n == 100, "the same record searched 100 times");
    k = _dos_findfirst("SAVE01\\*.*", 0, &one);
    check(k == 0 && !strcmp(one.name, "LEV022.DAT"), "after them a search of SAVE01 still finds its first file");
    k = _dos_findnext(&one); check(k == 0 && !strcmp(one.name, "SAVE.DAT"), "and its second");
    k = _dos_findnext(&one); check(k == 18, "and ends (18)");
}

/* ------------------------------------------------------------------ the sound interface (include/pf_audio.h) on the engine */
/* lane 5.N: the calls go through the interface the game's music and sound-effect modules call (pfaudio.c, compiled here
   with the interface's names; in the program once per program with the program's names) */
#include "c1ail.h"                         /* CODE.1's declarations, all calls but describe_driver (they include pf_audio.h);
                                              pfaudio.c is built here as CODE.1's */
#include "pfaudio.h"
extern struct pf_audio_driver_info *pf_audio_describe_driver(int drv);  /* declared by its callers (music.c, sfx.c) */

static char tlog[4096];
static void trace(const char *l) { strcat(tlog, l); strcat(tlog, "\n"); }
static void t_ail(void)
{
    static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
    struct pfa_config c = { 22050, PFA_MUSIC_OPL2, 0, 0, 0 };
    struct pfa *a = pfa_create(&c); unsigned char cfg[256]; static int16_t pcm[2 * 22050]; unsigned seg, sel;
    /* XMIDI with one sequence: a note of 2 intervals, the end (FORM XDIR + CAT XMID, as the game's song groups) */
    static const unsigned char xmidi[] = {
        'F','O','R','M', 0,0,0,14, 'X','D','I','R', 'I','N','F','O', 0,0,0,2, 1,0,
        'C','A','T',' ', 0,0,0,32, 'X','M','I','D',
        'F','O','R','M', 0,0,0,20, 'X','M','I','D', 'E','V','N','T', 0,0,0,8, 0x92,0x3c,0x64,0x02, 0x03, 0xff,0x2f,0x00 };
    /* VOC 1.10: one 8-bit block of 100 samples at 11111 Hz (time constant 256 - 1000000 / 11111 = 166), the end */
    unsigned char voc[26 + 4 + 2 + 100 + 1]; unsigned char *dosx, *dosv; static char cache[3584]; static int image[4];
    memset(voc, 0, sizeof voc); memcpy(voc, "Creative Voice File\x1a", 20); voc[20] = 26; voc[22] = 0x0a; voc[23] = 1; voc[24] = 0x29; voc[25] = 0x11;
    voc[26] = 1; voc[27] = 102; voc[30] = 166; voc[31] = 0; memset(voc + 32, 0xc0, 100); voc[132] = 0;
    check(a != 0, "the engine"); if (!a) return;
    /* the file inside a larger DOS block, zero behind it (lane 5.M: the block, not the file's array - the extent is read
       up to the limit given; AddressSanitizer found the test reading behind its array) */
    { static unsigned char block[1000]; memcpy(block, xmidi, sizeof xmidi);
      checkl((long)pfsdl_iff_size(block, sizeof block), (long)sizeof xmidi, "XMIDI extent from its IFF chunks"); }
    pfsdl_audio_bind(a, &lock); pfsdl_audio_trace = trace;
    memset(cfg, 0, sizeof cfg); cfg[0x14] = 1;               /* a digital driver configured: it registers first */
    pfm_program_start(2); pfsdl_audio_program_start(cfg);
    dosx = pfm_dos_alloc(sizeof xmidi, &seg, &sel); dosv = pfm_dos_alloc(sizeof voc, &seg, &sel);
    if (!dosx || !dosv) { static unsigned char hx[sizeof xmidi], hv[sizeof voc]; dosx = hx; dosv = hv; }
    memcpy(dosx, xmidi, sizeof xmidi); memcpy(dosv, voc, sizeof voc);
    /* the start of sfx_init / snd_music_init: load, start up, register, describe, detect, init */
    check(pf_audio_load_driver((char *)image, 5, 0) != 0, "load_driver: a stand-in image, not 0 (0 is the loader's failure)");
    pf_audio_startup();
    checkl(pf_audio_register_driver(image), 0, "first driver: handle 0"); checkl(pf_audio_register_driver(image), 1, "second: handle 1");
    checkl(pf_audio_describe_driver(0)->type, PF_AUDIO_DRIVER_DIGITAL, "handle 0: digital (type 2)");
    checkl(pf_audio_describe_driver(1)->type, PF_AUDIO_DRIVER_XMIDI, "handle 1: XMIDI (type 3)");
    checkl(pf_audio_detect_device(1, 0x388, -1, -1, -1), 1, "detect: found");
    pf_audio_init_driver(1, 0x388, -1, -1, -1);
    checkl(pf_audio_state_table_size(1), 0x100, "state table size"); checkl(pf_audio_timbre_cache_size(1), 3584, "timbre cache: DEF_TC_SIZE");
    pf_audio_define_timbre_cache(1, cache, (int)sizeof cache);
    /* a song: register, the timbre loop's end, volume / tempo, start, play to the end */
    checkl(pf_audio_register_sequence(1, dosx, 0, 0, 0), 0, "register sequence 0: handle 0");
    checkl(pf_audio_timbre_request(1, 0), PF_AUDIO_TIMBRE_NONE, "no TIMB chunk: no timbre wanted");
    pf_audio_set_sequence_volume(1, 0, 90, 0);
    checkl(pf_audio_sequence_volume(1, 0), 90, "volume set: 90");
    pf_audio_set_sequence_tempo(1, 0, 100, 0);
    checkl(pf_audio_sequence_status(1, 0), PF_AUDIO_SEQ_STOPPED, "registered, not started: stopped (0)");
    pf_audio_start_sequence(1, 0);
    checkl(pf_audio_sequence_status(1, 0), PF_AUDIO_SEQ_PLAYING, "started: playing (1)");
    pf_audio_stop_sequence(1, 0);
    checkl(pf_audio_sequence_status(1, 0), PF_AUDIO_SEQ_STOPPED, "stopped: stopped (0)");
    pf_audio_resume_sequence(1, 0);
    checkl(pf_audio_sequence_status(1, 0), PF_AUDIO_SEQ_PLAYING, "resumed: playing (1)");
    pthread_mutex_lock(&lock); pfa_render(a, pcm, 22050); pthread_mutex_unlock(&lock);   /* one second: 120 services */
    checkl(pf_audio_sequence_status(1, 0), PF_AUDIO_SEQ_DONE, "after its end: done (2)");
    pf_audio_release_sequence(1, 0);
    /* an effect: format, play_VOC_file (loads, does not start), start, its end; a second start and a stop */
    pf_audio_format_voc_file(0, dosv, -1);
    pf_audio_play_voc_file(0, dosv, 0, -1);
    checkl(pf_audio_digital_status(0), PF_AUDIO_DAC_STOPPED, "VOC loaded: stopped (0)");
    pf_audio_start_digital(0);
    checkl(pf_audio_digital_status(0), PF_AUDIO_DAC_PLAYING, "VOC started: playing (2)");
    pthread_mutex_lock(&lock); pfa_render(a, pcm, 2205); pthread_mutex_unlock(&lock);  /* 0.1 s: the 100 samples are past */
    checkl(pf_audio_digital_status(0), PF_AUDIO_DAC_DONE, "VOC after its samples: done (3)");
    pf_audio_play_voc_file(0, dosv, 0, -1); pf_audio_start_digital(0); pf_audio_stop_digital(0);
    checkl(pf_audio_digital_status(0), PF_AUDIO_DAC_STOPPED, "VOC stopped: stopped (0)");
    pf_audio_release_driver(0); pf_audio_release_driver(1); pf_audio_shutdown(0);
    {   const char *want =
            "pf_audio_startup\n"
            "pf_audio_register_driver -> 0 (digital)\n"
            "pf_audio_register_driver -> 1 (music)\n"
            "pf_audio_init_driver 1\n"
            "pf_audio_register_sequence 1 0 -> pfa_seq_register = 0\n"
            "pf_audio_timbre_request 1 0 -> pfa_timbre_request = ffff\n"
            "pf_audio_set_sequence_volume 1 0 90 0 -> pfa_seq_set_volume\n"
            "pf_audio_sequence_volume 1 0 -> pfa_seq_volume = 90\n"
            "pf_audio_set_sequence_tempo 1 0 100 0 -> pfa_seq_set_tempo\n"
            "pf_audio_sequence_status 1 0 -> pfa_seq_status = 0\n"
            "pf_audio_start_sequence 1 0 -> pfa_seq_start\n"
            "pf_audio_sequence_status 1 0 -> pfa_seq_status = 1\n"
            "pf_audio_stop_sequence 1 0 -> pfa_seq_stop\n"
            "pf_audio_sequence_status 1 0 -> pfa_seq_status = 0\n"
            "pf_audio_resume_sequence 1 0 -> pfa_seq_resume\n"
            "pf_audio_sequence_status 1 0 -> pfa_seq_status = 1\n"
            "pf_audio_sequence_status 1 0 -> pfa_seq_status = 2\n"
            "pf_audio_release_sequence 1 0 -> pfa_seq_release\n"
            "pf_audio_format_voc_file 0 -1\n"
            "pf_audio_play_voc_file 0 -1 -> pfa_voc_load = 1\n"
            "pf_audio_digital_status 0 -> pfa_voc_status = 0\n"
            "pf_audio_start_digital 0 -> pfa_voc_start\n"
            "pf_audio_digital_status 0 -> pfa_voc_status = 2\n"
            "pf_audio_digital_status 0 -> pfa_voc_status = 3\n"
            "pf_audio_play_voc_file 0 -1 -> pfa_voc_load = 1\n"
            "pf_audio_start_digital 0 -> pfa_voc_start\n"
            "pf_audio_stop_digital 0 -> pfa_voc_stop\n"
            "pf_audio_digital_status 0 -> pfa_voc_status = 0\n"
            "pf_audio_release_driver 0\n"
            "pf_audio_release_driver 1\n"
            "pf_audio_shutdown 0\n";
        checks++;
        if (strcmp(tlog, want)) { failed++; printf("FAIL the interface's call log\n---- expected\n%s---- got\n%s----\n", want, tlog); } }
    pfsdl_audio_trace = 0;
}

int main(void)
{
#ifndef PF_NATIVE
    t_keys(); t_view(); t_vga(); t_machine(); t_delivery(); t_files(); t_files_game(); t_ail();
#else
    t_keys(); t_view(); t_vga(); t_display(); t_direct(); t_files(); t_files_game(); t_ail();
#endif
    printf("t_sdl: %d checks, %d failed\n", checks, failed);
    return failed != 0;
}
