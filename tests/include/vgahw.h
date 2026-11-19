/* VGA read-back helpers of the mode X tests (tests/platform/dos/t_vga*.c).  Declarations; the code is tests/platform/dos/vgahw.c
   (link=platform/dos/vgahw.c).  C89, no game symbols; Watcom 9.5b and 10.0a.  The emulated VGA (DOSBox-X) is the device under test's memory: the four planes
   of the 64 KB window at 0xA0000 (256 KB, every page of both page sizes) are filled with a seeded pattern before a
   case and read back after it.

   Observation of a case (vh_obs): CRC-32 of the whole video memory in plane-major order (plane 0 bytes 0..0xFFFF,
   then planes 1, 2, 3 - pixel (offset * 4 + plane) of the linear 256 KB), the number of pixels that differ from
   the pattern, and the first / last differing pixel (lowest / highest linear pixel index offset * 4 + plane) as
   page:row,column for pages of vh_psz bytes (the test sets it to the page size of the mode under test: 0x8000 or
   0x4000; row = byte in page / 80, column = byte in page % 80 * 4 + plane).  The CRC is over the pixels only.
   vh_restore() then writes the pattern back where it changed.

   Register state the helpers set before a case (vh_regs): sequencer map mask 0x0F, graphics controller set/reset
   0, enable set/reset 0, rotate / function 0, read map 0, mode 0x40 (write mode 0, 256-colour shift), bit mask
   0xFF - the state the BIOS mode 13h set leaves and the routines assume. */
#ifndef VGAHW_H
#define VGAHW_H
#define VH_VRAM ((volatile unsigned char *)0xa0000)
extern unsigned char vh_pat[4][0x10000];
extern unsigned char vh_cur[4][0x10000];
extern long vh_lo[4], vh_hi[4];
extern unsigned long vh_n;
extern long vh_psz;
extern void vh_seq_w(int i, int v);
extern int vh_seq(int i);
extern void vh_gc_w(int i, int v);
extern int vh_gc(int i);
extern int vh_crtc(int i);
extern void vh_crtc_w(int i, int v);
extern void vh_regs(void);
extern void vh_make(unsigned long seed);
extern void vh_write_all(void);
extern void vh_fill(unsigned long seed);
extern void vh_read(void);
extern unsigned long vh_scan(void);
extern char *vh_text(char *buf, unsigned long crc);
extern void vh_restore(void);
extern void vh_report(const char *id, const char *extra, unsigned long c);
extern unsigned long vh_case(const char *id, const char *extra);
extern int vh_px(int pg, long r, long c);
extern int vh_pat_px(int pg, long r, long c);
extern void vh_dac_read(int first, int n, unsigned char *rgb);
extern void vh_dac_write(int first, int n, const unsigned char *rgb);
#endif
