/* TWIN TEST: mode X module a39922 (CODE.1 a19ca0; identical code bytes), part 5 of 5: the clipped shaded sprite
   blit pf_video_blit_shaded_clip (n, row, col, clip record, pic, shade).  Case engine, clip record and model:
   tests/include/vgaclip.h; observation as in t_vga1.c (tests/include/vgahw.h).  The shade is subtracted from every
   drawn pixel (sub al, imm8 patched); the key compare is on the pixel before it.

   Arms: as pf_video_blit_clip (t_vga4.c), with two differences in the code: the plane mask is 0x11 shifted (not
   rotated) by the same count - the same value for 0x11 and counts 0..3; and the skipped planes are stepped over
   ONCE instead of in a loop (no jump back): with planes-skipped 2 or 3 (a left cut leaving 1 or 2 visible
   columns and no right cut) only one plane is skipped and the plane count is decremented once, so the blit draws
   the wrong planes [*.left<w-1> / *.left<w-2>: the model= values; candidate original defect].  Measured: in the
   aligned windows exactly these two cases of every group differ from the model (the .al summary lines:
   differ-from-model=2), everything else equals it; the unaligned windows (.un) as in t_vga4.c.
   Shades 0, 5 and 0xff (the group's shade is printed in its name).
   Not reached: an invisible sprite (the wrapper does not call).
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
/* covers: pf_video_blit_shaded_clip */
extern void pf_video_blit_shaded_clip(int n, int row, int col, int *clip, unsigned char *pic, int shade);
static int shade;
static void clip_draw(int n, int row, int col, int *clip, unsigned char *pic) { pf_video_blit_shaded_clip(n, row, col, clip, pic, shade); }

int main(void)
{
    t_stub_counting = 1;
    shade = 5; t_line("== shade 5"); clip_main(1, shade);
    shade = 0; t_line("== shade 0"); setm(3); vh_fill(6100); g_kind = 1; g_shade = 0; cgroup("s0.w2.k1", 2, 3, 1, 21); cgroup("s0.w1.k0", 1, 2, 0, 22);
    shade = 0xff; t_line("== shade ff"); g_shade = 0xff; cgroup("sff.w1.k1", 1, 3, 1, 23);
    t_line("stubs hit total=%d", t_stub_report());
    return t_done();
}
