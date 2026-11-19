/* c2xref.h: the assembler routines of CODE.2 that have a C reference implementation (docs/refactor/phase3-rules.md
   section 8; docs/refactor/cref.csv), with the calling convention of each, and what the C references use of the
   assembler modules.  Included by the C reference files only (src/res/lzss.c, src/engine/view/vmath.c,
   src/engine/gfx/misc.c), which the build compiles only in the IMPL=c configuration; one header per program, as the
   names differ (a C file shared by both programs includes it from a region of its program).  Every routine here is a
   plain -3s stack call (arguments on the stack, the caller pops, the result in eax, every other register kept: the
   compiled C keeps at least what the assembler keeps).  The data labels named s_* are local labels of the assembler
   files, made public by the build in the IMPL=c configuration only. */
#ifndef _C2XREF_H
#define _C2XREF_H

/* src/res/x86/lzss.asm (CODE.1 a1db80, CODE.2 a476f0) */
extern void lzss_unpack(void);
extern void res_sprite_merge_strips(unsigned char *spr);
extern unsigned short stream_get_byte(void);
extern void lzss_put_byte(int value);
extern unsigned char g_lzss_done;
extern unsigned char s_lzss_ring[];                /* 8212 bytes: the ring (4096) and the strip merge's table */

/* the fixed-point and projection helpers of src/thirdparty/ail/ail.asm (CODE.2 a45680) */
extern int fixed_mul_trig(int a, int b);
extern int fixed_mul_frac(int a, int b);
extern int math_abs(int v);
extern unsigned int view_hit_column_height(void);
extern void view_project_point(int a, int b, short *col, unsigned short *size);
extern int g_ray_x, g_ray_y, g_ray_origin_x, g_ray_origin_y, g_view_cos, g_view_sin, g_view_param_a;
extern int g_sintab_param3, g_sintab_param7;

/* src/engine/gfx/x86/misc.asm (CODE.2 a373e7) */
extern void gfx_put_linear_row(unsigned char *src, int row, int col4, int count, int page);
extern void cine_copy_planar_picture(int page);
extern void cine_apply_column_delta(int page);
extern void cine_unpack_rle_frame(int page);
extern void view_draw_compass(void);
extern unsigned char *g_cine_buf;
extern int g_cine_pos;
extern unsigned char g_text_buf[];
extern int g_party_facing, g_view_page_base, g_res_base_hud;
extern unsigned char g_gfx_draw_page;
extern int g_compass_last_angle;                   /* and g_compass_last_angle_page1 behind it: one per page */
extern unsigned char s_compass_edge_shade[];       /* 40 bytes */
extern void gfx_set_clip(int row0, int col0, int row1, int col1);
extern int *res_get(int id, int sub);
extern void gfx_draw_image_clipped(int a, int row, int col, int *image);

#endif
