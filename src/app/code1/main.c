/* @modular CODE1 */
extern void clock_set_tick_hook(void (*)(void)), app_tick_hook(void);   /* the engine clock: src/engine/core/engtick.c */
extern void chargen_register_esc(void);   /* step 3.9z: src/game/chargen/esc_hook.c */
extern void sys_register_hooks(void);   /* step 3.13: src/engine/core/hostreg.c */
#include "records.h"
extern int g_face_res_base;
extern int g_cursor_res_base;
extern void *g_title_sprite;
extern int g_sfx_base;
extern void *g_chargen_item_types;
extern int g_item_type_count;
extern unsigned char g_palette[768];
extern unsigned char g_fade_tables[1024];
extern unsigned char g_grey_tables[1280];
#include "codes.h"
#include "c1chgen.h"
#include "c1color.h"
#include "c1cursor.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1snd.h"
#include "c1text.h"
extern char *g_err_open_init;
extern char *g_err_open_text;
extern void pf_file_seek(int, int, int), pf_file_read(void *, int, int); extern int g_chargen_text_fd;
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *), mem_free(void *);
extern char *mem_alloc(int);
extern int cursor_poll_buttons(void), pf_key_peek(void); extern int g_chargen_buttons; extern short g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;
extern unsigned char g_chargen_made[], g_fade_tables[];
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
extern unsigned char g_grey_tables[], g_fade_tables[];
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
void *memset(void *, int, unsigned);
extern void gfx_set_draw_page(int), gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
extern void gfx_draw_sprite_scaled(int, int, int, int, int, void *, int, int), cursor_flip_page(int);
extern void *res_get(int, int);
extern unsigned char g_grey_tables[], g_fade_tables[];
#undef gfx_draw_image
extern void *mem_alloc(int), *res_get(int, int);
extern void gfx_set_draw_page(int), cursor_flip_page(int);
extern void gfx_put_block(void *, int, int, int, int), gfx_get_block(void *, int, int, int, int), gfx_draw_image_clipped(int, int, int, void *), gfx_mirror_sprite(int, void *), mem_free(void *);
extern void *res_get(int, int);
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void *mem_alloc(int), *res_get(int, int);
extern void gfx_set_draw_page(int), gfx_draw_image_remap(int, int, int, void *, void *), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), cursor_flip_page(int);
extern void gfx_get_block(void *, int, int, int, int), gfx_put_block(void *, int, int, int, int), mem_free(void *);
extern unsigned char g_fade_tables[], g_grey_tables[];
#undef gfx_draw_image
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void res_sprite_free(void *), gfx_set_draw_page(int);
extern unsigned char g_fade_tables[];
#undef g_chargen_made
#undef gfx_draw_image
extern void gfx_set_draw_page(int);
extern int g_chargen_slot; extern unsigned char g_chargen_made[]; 
extern void res_sprite_free(void *); 
extern int g_chargen_slot; extern unsigned char g_chargen_made[], g_chargen_made_1;  extern void *g_member_card_0, *g_member_card_1;
#define gfx_get_block ((void (*)(unsigned char *, int, int, int, int))gfx_get_block)
#undef gfx_get_block
#define gfx_draw_image_remap ((void (*)(int, int, int, int, int))gfx_draw_image_remap)
extern unsigned char *g_text_font; extern int g_text_colour, g_text_col, g_text_row, g_chargen_slot; 
extern unsigned char *res_get(int, int); extern void gfx_draw_image(int, int, int, int);
#undef gfx_draw_image_remap
void *memset(void *, int, unsigned);
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void gfx_set_draw_page(int), gfx_get_block(void *, int, int, int, int), gfx_put_block(void *, int, int, int, int), cursor_flip_page(int), mem_free(void *);
extern void *mem_alloc(int), *res_get(int, int);
#undef gfx_draw_image
extern void gfx_set_draw_page(int);
void *memset(void *, int, unsigned); extern int g_chargen_slot; 
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
extern int g_chargen_slot, g_face_res_base; extern short g_cursor_drawn_x, g_cursor_drawn_y;
extern unsigned char g_chargen_made[], g_grey_tables[];   
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
#undef gfx_set_draw_page
void *memset(void *, int, unsigned);
extern unsigned pf_ticks(void); extern void text_set_pos(int, int), gfx_set_draw_page(int), pf_video_fill_rect(int, int, int, int, int), cursor_flip_page_copy_rect(int, int, int, int, int), cursor_flip_page(int), text_draw_centred(int, int, int, char *, int);
extern void gfx_set_draw_page(int), gfx_draw_res(int, int, int, int, int), cursor_flip_page(int), res_sprite_free(void *), text_draw_centred(int, int, int, char *, int); extern void *gfx_grab_sprite(int, int, int, int, int);   extern int g_chargen_slot; 
extern int g_chargen_slot; extern unsigned char g_chargen_made[]; 
extern int g_chargen_slot;   extern unsigned short g_class_xp_table[];
 extern int g_chargen_slot; extern unsigned char g_age_base[], g_age_dice_count[], g_age_dice_sides[]; 
void *memset(void *, int, unsigned);  extern int g_chargen_slot;
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void gfx_set_draw_page(int), res_sprite_free(void *);
#undef gfx_draw_image
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern unsigned pf_ticks(void); void rng_seed(unsigned); extern void pf_video_fill_rect(int, int, int, int, int);
extern void res_sprite_free(void *);
extern void cursor_flip_page(int);
#undef gfx_set_draw_page
#undef gfx_draw_image
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void *res_get(int, int); extern void gfx_mirror_sprite(int, void *), gfx_draw_res_clip(int, int, int, int, int), gfx_draw_res(int, int, int, int, int);
extern void *res_get(int, int); extern void gfx_mirror_sprite(int, void *), gfx_draw_res_clip(int, int, int, int, int), gfx_draw_res(int, int, int, int, int);
 extern unsigned char g_palette[]; extern void *g_title_sprite; extern int g_sfx_base;
extern void sys_wait_ticks(int, int), pal_fade_in(unsigned char *, int, int, int, int, int);
extern void snd_sfx_play(int), res_sprite_free(void *), res_release(int, int); extern void *gfx_grab_sprite(int, int, int, int, int);
#undef gfx_set_draw_page
#undef gfx_draw_image
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
extern void pal_load_colours(unsigned char *, int, int, char *, int), cursor_show(void); extern int cursor_poll_buttons(void); extern void (*g_step_table[])(void); extern int g_chargen_slot; extern unsigned char g_palette[], g_cursor_save, g_chargen_made_1;
int chargen_main_loop(void);
#undef g_chargen_made
#define g_fade_tables ((unsigned char (*)[0x100])g_fade_tables)
extern void colormatch_build(unsigned char *); extern unsigned char colormatch_nearest(unsigned char, unsigned char, unsigned char, int); extern unsigned char g_palette[];
#undef g_fade_tables
extern void gfx_set_colour_map(unsigned char *); extern unsigned char g_palette[], g_grey_tables[];
extern void pf_file_seek(int, int, int); extern void pf_file_read(void *, int, int);
extern int pf_file_open_read(char *); extern void sys_fatal(char *), pf_file_close(int), snd_music_set_res_type(int), snd_sfx_set_res_type(int); extern char *g_err_open_init, *g_err_open_text; extern int g_cursor_res_base, g_face_res_base, g_sfx_base, g_chargen_text_fd;
#define pf_file_read ((int (*)(void *, int, int))pf_file_read)
extern int pf_file_open_read(char *); extern void *mem_alloc(int); extern void pf_file_close(int);  extern int g_item_type_count; extern void *g_chargen_item_types;
#undef pf_file_read
void *memset(void *, int, unsigned); extern void sys_init(void *, int), ui_set_msgbox_style(char *, int, int), gfx_set_mode(int), pal_load_colours(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), sys_quit_enable(void), gfx_set_draw_page(int), cursor_init(void);  extern unsigned char g_palette[]; 
void chargen_init(void);
void *memset(void *, int, unsigned); extern void pf_file_delete(char *), pf_file_close(int), pf_file_write(void *, int, int); extern int pf_file_create(char *), pf_file_open_rw(char *);  
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
void exit(int);
#pragma aux exit aborts;
extern int g_chargen_text_fd; extern unsigned char g_chargen_made_1;
void chargen_finish_and_exit(int exit_code);
/* @fragment CODE1:m10010:4 */

#undef g_chargen_made
#include <i86.h>
struct res_group { int fh, n, count; void *tab; };
extern int g_res_group_count; extern struct res_group *g_res_groups;
extern void lib_unused_0001df13(int), sys_wait_ticks(int, int), lib_unused_0001df73(void), pf_dos_print(char *), exit(int);
#pragma aux exit aborts;
extern int lib_int386(int, union REGS *, union REGS *);
/* Entry point.  The program is started by the launcher with exactly one argument; run on its own it prints the message
   DOS gives for an unknown command and exits with 1.  Otherwise: initialise, run character creation, leave with its result. */
void main(int argc, char **argv)
{
    if (argc != 2) {
        pf_dos_print("Bad command or file name\n");
        exit(1);
    }
    sys_register_hooks();                   /* step 3.13: the engine's services for the platform and res (src/engine/core/hostreg.c) */
    chargen_register_esc();                 /* step 3.9z: the Esc action of the engine's quit poll */
    clock_set_tick_hook(app_tick_hook);     /* before chargen_init -> sys_init installs the timer interrupt */
    chargen_init();
    chargen_finish_and_exit(chargen_main_loop());
}
