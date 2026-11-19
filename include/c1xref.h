/* c1xref.h: the assembler routines of CODE.1 that have a C reference implementation (docs/refactor/phase3-rules.md
   section 8; docs/refactor/cref.csv), with the calling convention of each, and what the C references use of the
   assembler modules.  Included by the C reference files only (src/res/lzss.c, src/engine/gfx/scaleblt.c), which the
   build compiles only in the IMPL=c configuration; one header per program, as the names differ (a C file shared by
   both programs includes it from a region of its program).  Every routine here is a plain -3s stack call (arguments
   on the stack, the caller pops, the result in eax, every other register kept: the compiled C keeps at least what the
   assembler keeps).  The one register call is vga_pixel_address, below.  The data labels named s_* are local labels
   of the assembler files, made public by the build in the IMPL=c configuration only. */
#ifndef _C1XREF_H
#define _C1XREF_H

/* src/res/x86/lzss.asm (CODE.1 a1db80, CODE.2 a476f0) */
extern void lzss_unpack(void);
extern void res_sprite_merge_strips(unsigned char *spr);
extern unsigned short stream_get_byte(void);
extern void lzss_put_byte(int value);
extern unsigned char g_lzss_done;
extern unsigned char s_lzss_ring[];                /* 8212 bytes: the ring (4096) and the strip merge's table */

/* src/engine/gfx/x86/scale.asm (CODE.1 a1c7a0) */
extern void gfx_blit_scaled_x_mapped_keyed(int num, int den, unsigned char *spr, int row, int col);
extern void gfx_blit_scaled_x_keyed(int num, int den, unsigned char *spr, int row, int col);
extern void gfx_blit_scaled_xy_keyed(int num_x, int den_x, int num_y, int den_y, unsigned char *spr, int row, int col);
extern void gfx_blit_scaled_xy_mapped(int num_x, int den_x, int num_y, int den_y, unsigned char *spr, int row, int col);
extern unsigned char s_blit_colour_map[];          /* 256 bytes */
/* register call of src/platform/dos/vga_modex.asm (CODE.1 a19ca0): edx = row, ecx = column; ebx = the byte address
   in the draw page, ecx = column & 3 (the plane; the C callers compute it themselves) */
extern unsigned char *vga_pixel_address(int row, int col);
#pragma aux vga_pixel_address parm [edx] [ecx] value [ebx] modify [ecx];

#endif
