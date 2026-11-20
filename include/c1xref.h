/* c1xref.h: the assembler routines of CODE.1 that have a C reference implementation (docs/refactor/phase3-rules.md
   section 8; docs/refactor/cref.csv), with the calling convention of each, and what the C references use of the
   assembler modules.  Included by the C reference files only (src/res/lzss.c, src/engine/gfx/scaleblt.c,
   src/platform/dos/vga_modex.c), which the build compiles only in the IMPL=c configuration; one header per program, as the names differ (a C file shared by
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
extern void gfx_set_colour_map(unsigned char *table);
extern unsigned char s_blit_colour_map[];          /* 256 bytes */
/* register call of src/platform/dos/vga_modex.asm (CODE.1 a19ca0): edx = row, ecx = column; ebx = the byte address
   in the draw page, ecx = column & 3 (the plane: scale.asm uses cl after the call; the C callers compute it
   themselves); every other register kept */
extern unsigned char *vga_pixel_address(int row, int col);
#pragma aux vga_pixel_address parm [edx] [ecx] value [ebx] modify [ecx];


/* src/platform/dos/vga_modex.asm (CODE.1 a19ca0; the code bytes of CODE.2 a39922): every public routine (the
   register call vga_pixel_address above), and the state block behind g_vga_state (its CODE.1 labels; the names of
   several do not say what they hold: see the V_* names of src/platform/dos/vga_modex.c) */
extern int pf_video_set_mode(int mode, unsigned char *info);
extern void pf_video_fill_rect(int row, int col, int rows, int cols, int colour);
extern void pf_video_set_palette(unsigned char *rgb, int first, int count);
extern void pf_video_draw_line(int row0, int col0, int row1, int col1, int colour);
extern void pf_video_scroll_cols(int v);
extern void pf_video_scroll_rows(int count, int off);
extern void pf_video_set_draw_page(int page);
extern void pf_video_show_page(int page);
extern void pf_video_copy_page(int dst);
extern void pf_video_copy_rect(int dst, int srow, int scol, int drow, int dcol, int rows, int cols);
extern void pf_video_set_split_row(int row);
extern void pf_video_read_rect(unsigned char *buf, int row, int col, int rows, int cols);
extern void pf_video_write_rect(unsigned char *buf, int row, int col, int rows, int cols);
extern unsigned gfx_sprite_data_size(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e);
extern void gfx_sprite_store_chunky(unsigned blk, unsigned w, unsigned char *src, unsigned char *img, unsigned key);
extern void gfx_mirror_sprite(unsigned blk, unsigned char *img);
extern void gfx_flip_sprite(unsigned blk, unsigned char *img);
extern void pf_video_blit(int n, int row, int col, unsigned char *pic);
extern void pf_video_blit_shaded(int n, int row, int col, unsigned char *pic, int shade);
extern void pf_video_blit_remap(int n, int row, int col, unsigned char *pic, unsigned char *table);
extern void pf_video_blit_clip(int n, int row, int col, int *clip, unsigned char *pic);
extern void pf_video_blit_shaded_clip(int n, int row, int col, int *clip, unsigned char *pic, int shade);
extern void gfx_remap_sprite(int n, unsigned char *table, unsigned char *pic);
extern unsigned char g_vga_state;                  /* the raster op byte; the state block follows it */
extern void vga_restore_text_mode(void);
extern unsigned long s_vga_noclear, s_vga_mode, s_vga_page, s_vga_row_shift_a, s_vga_row_shift_b, s_vga_split_line;
extern unsigned long s_vga_row_bytes, s_vga_unused_45, s_vga_page_base, s_vga_page_paragraphs, s_vga_line_x1;
extern unsigned long s_vga_line_x2, s_vga_line_dx, s_vga_line_dy, s_vga_blit_flag, s_vga_blit_a, s_vga_blit_b;
extern unsigned long s_vga_blit_c, s_vga_blit_mode, s_vga_blit_d, s_vga_blit_planes;

/* step 4.C1: the mouse driver callback of src/platform/dos/mouse_cb.asm (CODE.1 a16060); its C reference
   src/platform/dos/mouse_cb.c declares mouse_callback_stub itself (a far callback, every register kept); the game's
   handler it calls */
extern void mouse_event_callback(int event, int buttons, int x, int y, int seg_linear);
extern unsigned char s_mouse_cb_busy, s_mouse_cb_saved_map_mask, s_mouse_cb_saved_seq_index, s_mouse_cb_saved_gc_mode,
    s_mouse_cb_saved_gc_index, s_mouse_cb_saved_read_map;
extern unsigned char s_mouse_cb_stack[], s_mouse_cb_stack_top[];  /* 4177 bytes and the top of the private stack */
extern unsigned short s_mouse_cb_saved_ss;
extern unsigned long s_mouse_cb_saved_esp;

#endif
