/* vram.h - the accesses to the VGA's video memory window made by C code that draws into the display planes itself:
   the DOS backend's C reference src/platform/dos/vga_modex.c and the C references of drawing assembler in the engine
   (src/engine/gfx/misc.c, src/engine/gfx/scaleblt.c, src/engine/view/raycast.c, src/engine/view/floor.c, the column
   scaler of colscale.h).  Phase 5 lane 5.C (docs/REFACTOR.md 6.6, "Status: 5.C").
   Under the original compilers and Open Watcom 2 for DOS an access is the plain volatile access it always was: the
   macros below expand to the expressions the files had before (the objects are unchanged, docs/refactor/port-probe.md
   section 9).  In the host build (gcc / clang; the host compat header defines PF_VRAM_MODEL) an address in such an
   access is the DOS linear address it is in the program - the window 0xA0000..0xAFFFF, page 1 at 0xA8000 - and is
   never dereferenced: every access is handed to the VGA model of the host backend (src/platform/host/vga.c), which
   applies the sequencer map mask, the graphics controller's write mode, function, bit mask and read map and the four
   latches as the hardware does, so that the same code writes the same planes.
     VRD8(p)       the byte at p (a read: loads the latches)       VWR8(p, v)    v to the byte at p
     VSUB8(p, v)   the byte at p minus v (read, then write)        VWR16(p, v)   VWR32(p, v)   a word / dword store
     VMEMSET(p, c, n)  VMEMCPY_TO(p, s, n)   n bytes stored from p on (memset / memcpy into the window)
     VBLOCK(p, n)  p as a pointer to n bytes that may be read (memcpy from, a CRC over): on the host the bytes read
                   one by one through the model (the latches as after such reads) into a buffer of the model
     BIOS8(off)    the byte at 0040:off of the BIOS data area (the current video mode at 49h): on the host the
                   model's copy (src/platform/host/vga.c keeps the video mode there)
     BIOS_INT(off) BIOS_VINT(off)  the doubleword there, a plain or a volatile read (the timer tick at 6Ch: the DOS
                   backend's pf_boot_ticks, src/platform/dos/file.c; the model answers 0, the tick the integration
                   runs pin)
   p is a pointer (vbyte * or any pointer type of the same address) evaluated once by VRD8 / VWR* / VBLOCK, twice by
   VSUB8.  The block forms are for the tests' drivers and fakes (they fill and read back pages). */
#ifndef VRAM_H
#define VRAM_H

typedef volatile unsigned char vbyte;

#if defined(PF_VRAM_MODEL)
extern unsigned long pf_vram_read(unsigned long addr, int width);
extern void pf_vram_write(unsigned long addr, unsigned long value, int width);
#define VRD8(p)         ((unsigned char)pf_vram_read((unsigned long)(p), 1))
#define VWR8(p, v)      pf_vram_write((unsigned long)(p), (unsigned char)(v), 1)
#define VSUB8(p, v)     VWR8((p), VRD8(p) - (v))
#define VWR16(p, v)     pf_vram_write((unsigned long)(p), (unsigned short)(v), 2)
#define VWR32(p, v)     pf_vram_write((unsigned long)(p), (unsigned long)(v), 4)
extern void pf_vram_fill(unsigned long addr, int c, unsigned long n);
extern void pf_vram_copy_to(unsigned long addr, const void *src, unsigned long n);
extern unsigned char *pf_vram_block(unsigned long addr, unsigned long n);
#define VMEMSET(p, c, n)    pf_vram_fill((unsigned long)(p), (c), (n))
#define VMEMCPY_TO(p, s, n) pf_vram_copy_to((unsigned long)(p), (s), (n))
#define VBLOCK(p, n)        pf_vram_block((unsigned long)(p), (n))
extern unsigned char pf_bios_data8(unsigned off);
#define BIOS8(off)          pf_bios_data8(off)
extern int pf_bios_data32(unsigned off);
#define BIOS_INT(off)       pf_bios_data32(off)
#define BIOS_VINT(off)      pf_bios_data32(off)
#else
#define VRD8(p)         (*(p))
#define VWR8(p, v)      (*(p) = (v))
#define VSUB8(p, v)     (*(p) -= (v))
#define VWR16(p, v)     (*(p) = (v))
#define VWR32(p, v)     (*(p) = (v))
#define VMEMSET(p, c, n)    memset((p), (c), (n))
#define VMEMCPY_TO(p, s, n) memcpy((p), (s), (n))
#define VBLOCK(p, n)        (p)
#define BIOS8(off)          (*(volatile unsigned char *)(0x400 + (off)))
#define BIOS_INT(off)       (*(int *)(0x400 + (off)))
#define BIOS_VINT(off)      (*(volatile int *)(0x400 + (off)))
#endif

#endif
