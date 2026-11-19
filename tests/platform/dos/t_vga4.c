/* TWIN TEST: mode X module a39922 (CODE.1 a19ca0; identical code bytes), part 4 of 5: the clipped sprite blit
   pf_video_blit_clip (n, row, col, clip record, pic).  Case engine, clip record and model: tests/include/vgaclip.h;
   observation as in t_vga1.c (tests/include/vgahw.h).

   Arms (CODE.2 addresses; CODE.1 = - 0x1fc90), from the record: head = [0] / 4 and tail = [1] / 4 bytes skipped
   per plane, left bytes = ([3] + 3) / 4, right bytes = [4] / 4, partial = [4] != 0, phase = [4] & 3;
   columns per row = ([5] + phase) / 4, when that is 0: 1 column, and without a right cut also
   planes-skipped = 4 - [5] and left bytes - 1 [*.left<w-1..w-3> with no right cut: visible width 1..3];
   the plane mask 0x11 rotated by (col + 4 - ([3] & 3)) & 3; key from the block or 0xff (patched into the compare)
   [*.k1 / *.k0: unkeyed 0xff pixels are transparent here, unlike pf_video_blit]; the skipped planes are stepped
   over in a loop; per plane: when the mask wraps (plane 3 -> 0) the destination steps one byte and either left
   bytes - 1 (and right bytes + 1 or columns + 1 by the partial flag) or, with no left bytes left, right bytes + 1
   and columns - 1 for a partial right edge, ending the blit when columns reach 0 [*.right*, *.both*, *.corner*].
   The cases: every left / right cut of sprites 8, 16 and 40 wide, every top / bottom cut, the corners, a window
   narrower than the sprite (both sides cut), sprites outside, the 16 KB pages - in the aligned window the game's
   gfx_set_clip always makes (first column a multiple of 4, last column 3 mod 4): there every case equals the
   model (the .al summary lines: differ-from-model=0).  In unaligned windows (first column 101..103, last
   220..222; the .un groups), which the game never makes, the asm places the visible part by the window's byte
   and the cut's plane, so the pixels come out shifted: recorded as they are.
   Not reached: an invisible sprite (the wrapper does not call; rows or columns <= 0 loop 2^32 times).
*/
#include "vgaclip.h"
extern int pf_video_set_mode(int mode, unsigned char *info);
extern void pf_video_set_draw_page(int page);
static unsigned char info[8];
static void clip_mode(int m) { pf_video_set_mode(m, info); }
static void clip_page(int p) { pf_video_set_draw_page(p); }
extern unsigned char g_vga_state;
/* the scratch dword and the clip variables of the state block (offsets 0x29 .. 0x54) */
static unsigned long clip_state(unsigned long crc) { return t_crc(crc, &g_vga_state + 0x29, 0x2c); }
/* covers: pf_video_blit_clip */
extern void pf_video_blit_clip(int n, int row, int col, int *clip, unsigned char *pic);
static void clip_draw(int n, int row, int col, int *clip, unsigned char *pic) { pf_video_blit_clip(n, row, col, clip, pic); }

int main(void)
{
    t_stub_counting = 1;
    clip_main(0, 0);
    t_line("stubs hit total=%d", t_stub_report());
    return t_done();
}
