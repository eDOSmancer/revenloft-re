/* @host */
/* display.c - the direct backend's display (lane 5.T; native.h, docs/refactor/native-inventory.md section 9): the video
   memory as linear pixels, the palette, what the screen shows (the shown page, the split row, rows shown once or
   twice, text or graphics), once per process - what a program leaves on the screen stays there for the next one, as on
   the PC.  The per-program services of include/pf_video.h that draw into it are src/platform/native/video.c; the front
   end (src/platform/sdl/sdl.c, the test script script.c) reads it through machine.h's pfm_scanout / pfm_shown_address /
   pfm_screen_crcs.  No port, register, plane or window address: the machine build's VGA model (src/platform/host/vga.c)
   and the mode-X code (src/platform/video/vga_modex.c) are not linked by the direct program. */
#include <string.h>
#include "machine.h"
#include "native.h"

/* the state after power-on, as the VGA model has it (the BIOS's mode 13h registers, text mode): start 0, the split off
   (line 3FFh), rows shown twice */
struct pfn_display pfn_disp = { .line_cmp = 0x3ff, .rep = 2 };

/* the picture: rows of 320 pixels from the shown pixel on, each row rep times, back to pixel 0 at scan line line_cmp
   (the split screen), the memory wrapping at its end; the palette's 6-bit components as 8-bit values (v << 2 | v >> 4).
   Text mode: no rows.  pix holds 320 * maxrows bytes, rgb 768 (or 0); returns the rows written. */
int pfm_scanout(unsigned char *pix, int maxrows, unsigned char *rgb)
{
    unsigned long row; int rows, k, sl, x, p;
    if (rgb) for (k = 0; k < 256; k++) for (p = 0; p < 3; p++) rgb[3 * k + p] = (unsigned char)(pfn_disp.dac[k][p] << 2 | pfn_disp.dac[k][p] >> 4);
    if (!pfn_disp.graphics) return 0;
    rows = maxrows < PFN_ROWS ? maxrows : PFN_ROWS;
    row = pfn_disp.start;
    for (sl = 0, k = 0; sl < rows; sl++) {
        if ((unsigned)sl == pfn_disp.line_cmp) { row = 0; k = 0; }
        if (row + 320 <= PFN_PIXELS) memcpy(pix + sl * 320, pfn_disp.px + row, 320);
        else for (x = 0; x < 320; x++) pix[sl * 320 + x] = pfn_disp.px[(row + (unsigned long)x) % PFN_PIXELS];
        if (++k == pfn_disp.rep) { k = 0; row = (row + 320) % PFN_PIXELS; }
    }
    return rows;
}

/* the first pixel shown, in the unit the tests print (the byte column of the 80-a-row mode: a page is 0x8000) */
unsigned pfm_shown_address(void) { return (unsigned)(pfn_disp.start >> 2); }

/* the CRC-32 of the shown page as the fake backend's `screen` line prints it: four planes of 32000 bytes, plane p
   holding the pixels 4k + p from the shown pixel on (the expected files of the e2e scenarios are in this form) */
void pfm_screen_crcs(unsigned long crc[4])
{
    static unsigned char buf[32000]; unsigned long s = pfn_disp.start; int p; unsigned k;
    for (p = 0; p < 4; p++) {
        for (k = 0; k < 32000; k++) buf[k] = pfn_disp.px[(s + 4UL * k + (unsigned long)p) % PFN_PIXELS];
        crc[p] = pfm_crc32(0, buf, 32000);
    }
}
