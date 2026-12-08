/* c2xref.h: the assembler routines of CODE.2 that have a C reference implementation (docs/refactor/phase3-rules.md
   section 8; docs/refactor/cref.csv), with the calling convention of each, and what the C references use of the
   assembler modules.  Included by the C reference files only (src/res/lzss.c, src/platform/video/vga_modex.c,
   src/engine/view/vmath.c, src/engine/gfx/misc.c, src/engine/view/raycast.c, src/engine/view/floor.c), which the build compiles only in the IMPL=c configuration; one header per program, as the
   names differ (a C file shared by both programs includes it from a region of its program).  Every routine here is a
   plain -3s stack call (arguments on the stack, the caller pops, the result in eax, every other register kept: the
   compiled C keeps at least what the assembler keeps).  The data labels named s_* are local labels of the assembler
   files, made public by the build in the IMPL=c configuration only. */
#ifndef _C2XREF_H
#define _C2XREF_H

#include "p32.h"
/* src/res/x86/lzss.asm (CODE.1 a1db80, CODE.2 a476f0) */
extern void lzss_unpack(void);
extern unsigned short stream_get_byte(void);
extern void lzss_put_byte(int value);
extern unsigned char g_lzss_done;
extern unsigned char s_lzss_ring[];                /* 8212 bytes: the ring (4096) and the strip merge's table */

/* the fixed-point and projection helpers of src/engine/view/x86/vmath.asm (CODE.2 a45680, lane 5.W) */
extern int fixed_mul_trig(int a, int b);
extern int fixed_mul_frac(int a, int b);
extern int math_abs(int v);
extern unsigned int view_hit_column_height(void);
extern void view_project_point(int a, int b, short *col, unsigned short *size);
extern int g_sintab_param3, g_sintab_param7;

/* src/engine/gfx/x86/misc.asm (CODE.2 a373e7) */
extern void gfx_put_linear_row(unsigned char *src, int row, int col4, int count, int page);
extern void cine_copy_planar_picture(int page);
extern void cine_apply_column_delta(int page);
extern void cine_unpack_rle_frame(int page);
extern void view_draw_compass(void);
extern P32T(uchar) g_cine_buf;
extern int g_cine_pos;
extern char g_text_buf[];                          /* the type of c2eng.h */
#ifdef TEST_CODE2   /* lane 4.G3: the original global for the test drivers (a state member in the game: include/c2state.h) */
extern int g_party_facing, g_view_page_base, g_res_base_hud;   /* lane 4.A1d: g_party_facing is a member of g_vars in the product */
#else
extern int g_view_page_base;
extern unsigned char g_gfx_draw_page;
#endif
extern int g_compass_last_angle;                   /* the compass angle last drawn on page 0 ... */
extern int g_compass_last_angle_page1;             /* ... and on page 1 */
extern unsigned char s_compass_edge_shade[];       /* 40 bytes */
extern void gfx_set_clip(int row0, int col0, int row1, int col1);
extern void gfx_draw_image_clipped(int a, int row, int col, void *image);   /* the type of c2gfx.h */


/* src/platform/dos/vga_modex.asm (CODE.2 a39922; the code bytes of CODE.1 a19ca0): every public routine, and the
   state block behind g_vga_state */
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
/* pf_video_sprite_data_size, pf_video_sprite_store_chunky, pf_video_sprite_mirror, pf_video_sprite_flip, pf_video_sprite_remap: declared in
   c2gfx.h (lane 4.T2a: one declaration; the types of the C references below) */
extern void pf_video_blit(int n, int row, int col, unsigned char *pic);
extern void pf_video_blit_shaded(int n, int row, int col, unsigned char *pic, int shade);
extern void pf_video_blit_remap(int n, int row, int col, unsigned char *pic, unsigned char *table);
extern void pf_video_blit_clip(int n, int row, int col, int *clip, unsigned char *pic);
extern void pf_video_blit_shaded_clip(int n, int row, int col, int *clip, unsigned char *pic, int shade);
extern unsigned char g_vga_state;                  /* the raster op byte; the state block follows it */
extern void pf_video_set_text_mode(void);
extern void pf_video_put_pixel(int row, int col, int colour);
extern unsigned long s_vga_keep_screen, s_vga_mode, s_vga_draw_page, s_vga_row_shift_a, s_vga_row_shift_b;
extern unsigned long s_vga_split_row, s_vga_row_bytes, s_vga_rows, s_vga_draw_base, s_vga_page_size_div16;
extern unsigned long s_vga_scratch, s_clip_skip_head, s_clip_skip_tail, s_clip_rows, s_clip_left_bytes;
extern unsigned long s_clip_right_bytes, s_clip_cols, s_clip_phase, s_clip_partial_flag, s_clip_planes_skipped;
extern unsigned long s_clip_plane_count;

/* the 3D view (step 3.9c): src/engine/view/x86/raycast.asm (CODE.2 a42620; C reference src/engine/view/raycast.c:
   view_pick_wall_point, pf_video_set_plane_mask) and src/engine/view/x86/floor.asm (a43de0; src/engine/view/floor.c:
   all five routines); g_view_page_base and g_party_facing are declared above */
extern void view_pick_wall_point(int size, int row, int col, int *tex, int *pos, int *vrow, int *cx, int *cy);
extern void pf_video_set_plane_mask(int mask);
extern int g_sintab_tile_count;
extern void view_fill_floor(int colour);
extern void view_fill_ceiling(int colour);
struct screen_point;
extern void view_draw_decal_quad(struct screen_point *quad);   /* the type of c2view.h */
extern void view_build_plane_table(void);
extern void view_draw_textured_plane(void);
extern P32T(char) g_quad_texture;                       /* the types of c2view.h / c2eng.h */
extern P32T(void) g_view_side_image;
extern int g_quad_clip_row_min, g_quad_clip_row_max, g_view_subcell_row, g_view_subcell_col;
extern int g_plane_row_step, g_plane_start_offset, g_plane_direction, g_plane_row_count;
extern signed char g_view_row_shade[];             /* 128 bytes; g_view_row_shade_rev (128) lies in front of it */
extern long s_quad_col, s_quad_left_vertex, s_quad_right_vertex, s_quad_clip_col_min, s_quad_clip_col_max;
extern long s_quad_vertices[];                     /* 4 x (row, column) */
extern long s_quad_corner_v[], s_quad_corner_u[];  /* texture corner of vertex i at [2 * i] */
extern long s_quad_edge_a[], s_quad_edge_b[];      /* 9 dwords each */
extern long s_quad_span_du, s_quad_span_dv;        /* the shade of quad row r is byte r from &s_quad_span_dv */
extern unsigned long s_plane_dst, s_plane_texture;
extern unsigned char s_plane_row_table[];          /* 128 x 6 bytes */

/* the ray caster and wall drawer (raycast.asm, C reference src/engine/view/raycast.c: also view_cast, view_draw_walls)
   and the scaled sprite drawer of sprscale.asm (a45680, C reference src/engine/view/sprscale.c), step 3.9z after 3.9c: the
   globals they read and write and the local labels of the assembler modules (exported in IMPL=c) */
extern void view_cast(void);
extern void view_draw_walls(void);
extern void view_draw_scaled_sprite(int col, int pic, int size, int shade_add, int cut, int depth);
extern unsigned short view_scene_door_state(int cell), view_scene_object_facing(int cell);   /* step 3.13: src/engine/view/scenehk.c */
extern unsigned char g_doors_moving;   /* c2level.h; the cast reads it as a dword (B330) */
extern unsigned char g_pad_0005bf34[4];
#ifdef TEST_CODE2   /* lane 4.G3: the original global for the test drivers (a state member in the game: include/c2state.h) */
extern int g_party_x, g_party_y;
extern int g_ray_aux_x, g_ray_aux_y, g_ray_max_depth;
#endif
extern int g_see_illusions_count;
#ifdef TEST_CODE2   /* lane 4.G3: the original global for the test drivers (a state member in the game: include/c2state.h) */
extern P32T(ushort) g_shade_table;   /* c2world.h */
#endif
extern struct sintab_masks g_sintab_block_a_part;   /* 4.T4: records.h */
extern int g_sintab_param1, g_sintab_param5, g_sintab_shade_max;
extern unsigned long g_view_cast_cells[];
extern unsigned short g_view_far_shade;
extern unsigned char g_view_scratch_c6f4[60];
extern unsigned char g_opt_sprite_dither;
extern unsigned long s_wall_pass, s_hit_see_through, s_cast_unused_a, s_cast_cell_index, s_door_edge_lo, s_door_edge_hi;
extern unsigned long s_door_cache_cell, s_cast_unused_b, s_run_shade_val, s_cast_last_x, s_cast_last_y, s_cast_last_facing;
extern unsigned long s_map_cell_count;
extern int s_sprite_row_offset, s_sprite_run_len, s_sprite_run_col;
extern unsigned char s_scaler_saved_bytes[];        /* 128 */
extern unsigned short s_scaler_saved_words[];       /* 128 */
extern unsigned char s_run_mask_first, s_run_mask_mid, s_run_mask_last;
extern P32T(uchar) s_sprite_scaler_table; extern P32T(uchar) s_sprite_column_ptr;
extern unsigned long s_sprite_shade_word;

/* step 4.C1: the mouse driver callback of the mouse part of src/engine/gfx/x86/misc.asm (CODE.2 a373e7); its C
   reference src/platform/dos/mouse_cb.c declares pf_mouse_callback_stub itself (a far callback, every register kept); the game's
   handler it calls */
extern void pf_mouse_event_callback(int event, int buttons, int x, int y, short *swift_pos);   /* the type of c1cursor.h / c2pf.h */
extern unsigned char s_mouse_cb_busy, s_mouse_cb_saved_seq_mask, s_mouse_cb_saved_seq_index, s_mouse_cb_saved_gc_mode,
    s_mouse_cb_saved_gc_index, s_mouse_cb_saved_gc_readmap;
extern unsigned char s_mouse_cb_stack[], s_mouse_cb_stack_top[];  /* 4177 bytes and the top of the private stack */
extern unsigned short s_mouse_cb_saved_ss;
extern unsigned long s_mouse_cb_saved_esp;
extern void app_exit_hook(void);                  /* src/res/x86/lzss.asm (CODE.2 a476f0): src/res/lzss.c */

#endif
