/* Fakes of every function of other modules that m13a78 imports (test side of the unit tests of that module; docs/REFACTOR.md 5.5).
   Generated from the signatures of names/CODE2.csv (a script of the test author, not part of the tree); one fake per callee:
   it appends " name(arg,arg..)" to the call log (fk_L; pointer arguments print as 0 / 1: null or not), then returns the
   value of the variable fk_ret_<name> (zero by default) or, when the driver has set the hook fk_fn_<name>, what the hook
   returns (the hook gets the arguments as ints, zero-filled to six; it may write the buffers the callee would write).
   The log text is kept up to FK_CAP bytes; its CRC and the number of calls cover everything. */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "t.h"
#define FK_CAP 6000
char fk_lg[FK_CAP + 16]; int fk_len; unsigned long fk_crc; int fk_calls; int fk_over;
void fk_reset(void) { fk_len = 0; fk_lg[0] = 0; fk_crc = 0; fk_calls = 0; fk_over = 0; }
void fk_L(const char *fmt, ...)
{
    char b[300]; int n; va_list a;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a);
    fk_crc = t_crc(fk_crc, b, (unsigned)n); fk_calls++;
    if (fk_len + n < FK_CAP) { memcpy(fk_lg + fk_len, b, (unsigned)n + 1); fk_len += n; } else fk_over = 1;
}

/* a data address (the palette and the colour remap the module passes): as the object it points into and the offset,
   which do not depend on where the linker puts the objects (an address, or a distance between two unrelated objects,
   does; step 3.9z) */
extern unsigned char g_palette[769], g_ui_colour_map[256];
static const char *fk_ptr(int p)
{
    static char b[4][32]; static int k; k = (k + 1) & 3;
    if (p == 0) return "0";
    if (p >= (int)g_palette && p < (int)(g_palette + 769)) sprintf(b[k], "palette+%d", p - (int)g_palette);
    else if (p >= (int)g_ui_colour_map && p < (int)(g_ui_colour_map + 256)) sprintf(b[k], "colour_map+%d", p - (int)g_ui_colour_map);
    else return "data?";
    return b[k];
}

int (*fk_fn_gfx_set_draw_page)(int, int, int, int, int, int);
void gfx_set_draw_page(unsigned char a1)
{
    fk_L(" gfx_set_draw_page(%d)", (int)a1);
    if (fk_fn_gfx_set_draw_page) fk_fn_gfx_set_draw_page((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_ui_draw_stone_frame)(int, int, int, int, int, int);
void ui_draw_stone_frame(int a1, int a2, int a3, int a4, int a5)
{
    fk_L(" ui_draw_stone_frame(%d,%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (int)a4, (int)a5);
    if (fk_fn_ui_draw_stone_frame) fk_fn_ui_draw_stone_frame((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, 0);
}

int (*fk_fn_text_draw_centred)(int, int, int, int, int, int);
void text_draw_centred(int a1, int a2, int a3, void *a4, int a5)
{
    fk_L(" text_draw_centred(%d,%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (a4 != 0), (int)a5);
    if (fk_fn_text_draw_centred) fk_fn_text_draw_centred((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, 0);
}

int (*fk_fn_gfx_page_show)(int, int, int, int, int, int);
void gfx_page_show(int a1)
{
    fk_L(" gfx_page_show(%d)", (int)a1);
    if (fk_fn_gfx_page_show) fk_fn_gfx_page_show((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int);
long fk_ret_mouse_poll_buttons;
int mouse_poll_buttons(void)
{
    fk_L(" mouse_poll_buttons()");
    return (int)(fk_fn_mouse_poll_buttons ? (long)fk_fn_mouse_poll_buttons(0, 0, 0, 0, 0, 0) : fk_ret_mouse_poll_buttons);
}

int (*fk_fn_pf_key_peek)(int, int, int, int, int, int);
long fk_ret_pf_key_peek;
int pf_key_peek(void)
{
    fk_L(" pf_key_peek()");
    return (int)(fk_fn_pf_key_peek ? (long)fk_fn_pf_key_peek(0, 0, 0, 0, 0, 0) : fk_ret_pf_key_peek);
}

int (*fk_fn_gfx_page_show_with_item)(int, int, int, int, int, int);
void gfx_page_show_with_item(int a1, short a2, unsigned char a3)
{
    fk_L(" gfx_page_show_with_item(%d,%d,%d)", (int)a1, (int)a2, (int)a3);
    if (fk_fn_gfx_page_show_with_item) fk_fn_gfx_page_show_with_item((int)a1, (int)a2, (int)a3, 0, 0, 0);
}

int (*fk_fn_move_step_vector)(int, int, int, int, int, int);
void move_step_vector(void *a1, void *a2, int a3, int a4)
{
    fk_L(" move_step_vector(%d,%d,%d,%d)", (a1 != 0), (a2 != 0), (int)a3, (int)a4);
    if (fk_fn_move_step_vector) fk_fn_move_step_vector((int)a1, (int)a2, (int)a3, (int)a4, 0, 0);
}

int (*fk_fn_level_door_open_state)(int, int, int, int, int, int);
long fk_ret_level_door_open_state;
unsigned short level_door_open_state(int a1)
{
    fk_L(" level_door_open_state(%d)", (int)a1);
    return (unsigned short)(fk_fn_level_door_open_state ? (long)fk_fn_level_door_open_state((int)a1, 0, 0, 0, 0, 0) : fk_ret_level_door_open_state);
}

int (*fk_fn_move_point_in_hostile)(int, int, int, int, int, int);
long fk_ret_move_point_in_hostile;
int move_point_in_hostile(unsigned a1, unsigned a2, int a3)
{
    fk_L(" move_point_in_hostile(%d,%d,%d)", (int)a1, (int)a2, (int)a3);
    return (int)(fk_fn_move_point_in_hostile ? (long)fk_fn_move_point_in_hostile((int)a1, (int)a2, (int)a3, 0, 0, 0) : fk_ret_move_point_in_hostile);
}

int (*fk_fn_mon_type_is_hostile)(int, int, int, int, int, int);
long fk_ret_mon_type_is_hostile;
int mon_type_is_hostile(int a1)
{
    fk_L(" mon_type_is_hostile(%d)", (int)a1);
    return (int)(fk_fn_mon_type_is_hostile ? (long)fk_fn_mon_type_is_hostile((int)a1, 0, 0, 0, 0, 0) : fk_ret_mon_type_is_hostile);
}

int (*fk_fn_move_can_stand_at)(int, int, int, int, int, int);
long fk_ret_move_can_stand_at;
short move_can_stand_at(int a1, int a2, int a3)
{
    fk_L(" move_can_stand_at(%d,%d,%d)", (int)a1, (int)a2, (int)a3);
    return (short)(fk_fn_move_can_stand_at ? (long)fk_fn_move_can_stand_at((int)a1, (int)a2, (int)a3, 0, 0, 0) : fk_ret_move_can_stand_at);
}

int (*fk_fn_spell_apply_cure)(int, int, int, int, int, int);
long fk_ret_spell_apply_cure;
int spell_apply_cure(int a1, int a2, int a3)
{
    fk_L(" spell_apply_cure(%d,%d,%d)", (int)a1, (int)a2, (int)a3);
    return (int)(fk_fn_spell_apply_cure ? (long)fk_fn_spell_apply_cure((int)a1, (int)a2, (int)a3, 0, 0, 0) : fk_ret_spell_apply_cure);
}

int (*fk_fn_hud_draw_party_panels)(int, int, int, int, int, int);
void hud_draw_party_panels(int a1)
{
    fk_L(" hud_draw_party_panels(%d)", (int)a1);
    if (fk_fn_hud_draw_party_panels) fk_fn_hud_draw_party_panels((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_hud_msg_post)(int, int, int, int, int, int);
void hud_msg_post(void *a1)
{
    fk_L(" hud_msg_post(%d)", (a1 != 0));
    if (fk_fn_hud_msg_post) fk_fn_hud_msg_post((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_hud_msg_draw)(int, int, int, int, int, int);
void hud_msg_draw(void)
{
    fk_L(" hud_msg_draw()");
    if (fk_fn_hud_msg_draw) fk_fn_hud_msg_draw(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_member_has_class)(int, int, int, int, int, int);
long fk_ret_member_has_class;
int member_has_class(int a1, int a2)
{
    fk_L(" member_has_class(%d,%d)", (int)a1, (int)a2);
    return (int)(fk_fn_member_has_class ? (long)fk_fn_member_has_class((int)a1, (int)a2, 0, 0, 0, 0) : fk_ret_member_has_class);
}

int (*fk_fn_sky_hourly_update)(int, int, int, int, int, int);
void sky_hourly_update(void)
{
    fk_L(" sky_hourly_update()");
    if (fk_fn_sky_hourly_update) fk_fn_sky_hourly_update(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_party_expire_effects)(int, int, int, int, int, int);
void party_expire_effects(void)
{
    fk_L(" party_expire_effects()");
    if (fk_fn_party_expire_effects) fk_fn_party_expire_effects(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_combat_damage_member)(int, int, int, int, int, int);
void combat_damage_member(int a1, int a2)
{
    fk_L(" combat_damage_member(%d,%d)", (int)a1, (int)a2);
    if (fk_fn_combat_damage_member) fk_fn_combat_damage_member((int)a1, (int)a2, 0, 0, 0, 0);
}

int (*fk_fn_res_string_get)(int, int, int, int, int, int);
void res_string_get(void *a1, int a2)
{
    fk_L(" res_string_get(%d,%d)", (a1 != 0), (int)a2);
    if (fk_fn_res_string_get) fk_fn_res_string_get((int)a1, (int)a2, 0, 0, 0, 0);
}

int (*fk_fn_pf_key_get)(int, int, int, int, int, int);
long fk_ret_pf_key_get;
int pf_key_wait(void)
{
    fk_L(" pf_key_get()");
    return (int)(fk_fn_pf_key_get ? (long)fk_fn_pf_key_get(0, 0, 0, 0, 0, 0) : fk_ret_pf_key_get);
}

int (*fk_fn_spellpanel_build_list)(int, int, int, int, int, int);
void spellpanel_build_list(int a1, int a2)
{
    fk_L(" spellpanel_build_list(%d,%d)", (int)a1, (int)a2);
    if (fk_fn_spellpanel_build_list) fk_fn_spellpanel_build_list((int)a1, (int)a2, 0, 0, 0, 0);
}

int (*fk_fn_clock_set)(int, int, int, int, int, int);
void clock_set(int a1)
{
    fk_L(" clock_set(%d)", (int)a1);
    if (fk_fn_clock_set) fk_fn_clock_set((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_text_set_colour)(int, int, int, int, int, int);
void text_set_colour(int a1)
{
    fk_L(" text_set_colour(%s)", fk_ptr(a1));
    if (fk_fn_text_set_colour) fk_fn_text_set_colour((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_gfx_draw_resource_picture)(int, int, int, int, int, int);
void gfx_draw_resource_picture(int a1, int a2, int a3, int a4)
{
    fk_L(" gfx_draw_resource_picture(%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (int)a4);
    if (fk_fn_gfx_draw_resource_picture) fk_fn_gfx_draw_resource_picture((int)a1, (int)a2, (int)a3, (int)a4, 0, 0);
}

int (*fk_fn_gfx_draw_res)(int, int, int, int, int, int);
void gfx_draw_res(int a1, int a2, int a3, int a4, int a5)
{
    fk_L(" gfx_draw_res(%d,%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (int)a4, (int)a5);
    if (fk_fn_gfx_draw_res) fk_fn_gfx_draw_res((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, 0);
}

int (*fk_fn_text_draw_at)(int, int, int, int, int, int);
void text_draw_at(int a1, int a2, void *a3, int a4)
{
    fk_L(" text_draw_at(%d,%d,%d,%d)", (int)a1, (int)a2, (a3 != 0), (int)a4);
    if (fk_fn_text_draw_at) fk_fn_text_draw_at((int)a1, (int)a2, (int)a3, (int)a4, 0, 0);
}

int (*fk_fn_str_int_to_dec)(int, int, int, int, int, int);
long fk_ret_str_int_to_dec;
void * str_int_to_dec(int a1)
{
    fk_L(" str_int_to_dec(%d)", (int)a1);
    return (void *)(fk_fn_str_int_to_dec ? (long)fk_fn_str_int_to_dec((int)a1, 0, 0, 0, 0, 0) : fk_ret_str_int_to_dec);
}

int (*fk_fn_text_draw_clipped)(int, int, int, int, int, int);
void text_draw_clipped(int a1, int a2, void *a3, int a4, int a5)
{
    fk_L(" text_draw_clipped(%d,%d,%d,%d,%d)", (int)a1, (int)a2, (a3 != 0), (int)a4, (int)a5);
    if (fk_fn_text_draw_clipped) fk_fn_text_draw_clipped((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, 0);
}

int (*fk_fn_pal_fade_out)(int, int, int, int, int, int);
void pal_fade_out(void *a1, int a2, int a3, unsigned char a4, unsigned char a5, unsigned char a6)
{
    fk_L(" pal_fade_out(%d,%d,%d,%d,%d,%d)", (a1 != 0), (int)a2, (int)a3, (int)a4, (int)a5, (int)a6);
    if (fk_fn_pal_fade_out) fk_fn_pal_fade_out((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, (int)a6);
}

int (*fk_fn_pal_load)(int, int, int, int, int, int);
void pal_load(void *a1, int a2, int a3, int a4, int a5)
{
    fk_L(" pal_load(%d,%d,%d,\"%s\",%d)", (a1 != 0), (int)a2, (int)a3, a4 ? (char *)a4 : "", (int)a5);   /* a4: the file name (not its address) */
    if (fk_fn_pal_load) fk_fn_pal_load((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, 0);
}

int (*fk_fn_pal_blend_toward)(int, int, int, int, int, int);
void pal_blend_toward(void *a1, int a2, int a3, int a4, int a5, void *a6)
{
    fk_L(" pal_blend_toward(%d,%d,%d,%d,%d,%d)", (a1 != 0), (int)a2, (int)a3, (int)a4, (int)a5, (a6 != 0));
    if (fk_fn_pal_blend_toward) fk_fn_pal_blend_toward((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, (int)a6);
}

int (*fk_fn_gfx_remap_sprite)(int, int, int, int, int, int);
void pf_video_sprite_remap(int a1, void *a2, void *a3)
{
    fk_L(" gfx_remap_sprite(%d,%d,%d)", (int)a1, (a2 != 0), (a3 != 0));
    if (fk_fn_gfx_remap_sprite) fk_fn_gfx_remap_sprite((int)a1, (int)a2, (int)a3, 0, 0, 0);
}

int (*fk_fn_pal_fade_in)(int, int, int, int, int, int);
void pal_fade_in(void *a1, int a2, int a3, unsigned char a4, unsigned char a5, unsigned char a6)
{
    fk_L(" pal_fade_in(%d,%d,%d,%d,%d,%d)", (a1 != 0), (int)a2, (int)a3, (int)a4, (int)a5, (int)a6);
    if (fk_fn_pal_fade_in) fk_fn_pal_fade_in((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, (int)a6);
}

int (*fk_fn_gfx_set_clip)(int, int, int, int, int, int);
void gfx_set_clip(int a1, int a2, int a3, int a4)
{
    fk_L(" gfx_set_clip(%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (int)a4);
    if (fk_fn_gfx_set_clip) fk_fn_gfx_set_clip((int)a1, (int)a2, (int)a3, (int)a4, 0, 0);
}

int (*fk_fn_res_get)(int, int, int, int, int, int);
long fk_ret_res_get;
void * res_get(int a1, int a2)
{
    fk_L(" res_get(%d,%d)", (int)a1, (int)a2);
    return (void *)(fk_fn_res_get ? (long)fk_fn_res_get((int)a1, (int)a2, 0, 0, 0, 0) : fk_ret_res_get);
}

int (*fk_fn_gfx_draw_picture_part_clip)(int, int, int, int, int, int);
void gfx_draw_picture_part_clip(int a1, int a2, int a3, int a4, void *a5)
{
    fk_L(" gfx_draw_picture_part_clip(%d,%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (int)a4, (a5 != 0));
    if (fk_fn_gfx_draw_picture_part_clip) fk_fn_gfx_draw_picture_part_clip((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, 0);
}

int (*fk_fn_gfx_page_copy_region)(int, int, int, int, int, int);
void gfx_page_copy_region(int a1, int a2, int a3, int a4, int a5)
{
    fk_L(" gfx_page_copy_region(%d,%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (int)a4, (int)a5);
    if (fk_fn_gfx_page_copy_region) fk_fn_gfx_page_copy_region((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, 0);
}

int (*fk_fn_gfx_set_palette)(int, int, int, int, int, int);
void gfx_set_palette(int a1)
{
    fk_L(" gfx_set_palette(%s)", fk_ptr(a1));
    if (fk_fn_gfx_set_palette) fk_fn_gfx_set_palette((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_mem_alloc)(int, int, int, int, int, int);
long fk_ret_mem_alloc;
void * pf_mem_alloc(int a1)
{
    fk_L(" mem_alloc(%d)", (int)a1);
    return (void *)(fk_fn_mem_alloc ? (long)fk_fn_mem_alloc((int)a1, 0, 0, 0, 0, 0) : fk_ret_mem_alloc);
}

int (*fk_fn_mem_free)(int, int, int, int, int, int);
void pf_mem_free(void *a1)
{
    fk_L(" mem_free(%d)", (a1 != 0));
    if (fk_fn_mem_free) fk_fn_mem_free((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_party_wears_ring)(int, int, int, int, int, int);
long fk_ret_party_wears_ring;
int party_wears_ring(int a1, int a2)
{
    fk_L(" party_wears_ring(%d,%d)", (int)a1, (int)a2);
    return (int)(fk_fn_party_wears_ring ? (long)fk_fn_party_wears_ring((int)a1, (int)a2, 0, 0, 0, 0) : fk_ret_party_wears_ring);
}

int (*fk_fn_pf_file_delete)(int, int, int, int, int, int);
void pf_file_delete(void *a1)
{
    fk_L(" pf_file_delete(%d)", (a1 != 0));
    if (fk_fn_pf_file_delete) fk_fn_pf_file_delete((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_pf_file_create)(int, int, int, int, int, int);
long fk_ret_pf_file_create;
int pf_file_create(void *a1)
{
    fk_L(" pf_file_create(%d)", (a1 != 0));
    return (int)(fk_fn_pf_file_create ? (long)fk_fn_pf_file_create((int)a1, 0, 0, 0, 0, 0) : fk_ret_pf_file_create);
}

int (*fk_fn_pf_file_close)(int, int, int, int, int, int);
void pf_file_close(int a1)
{
    fk_L(" pf_file_close(%d)", (int)a1);
    if (fk_fn_pf_file_close) fk_fn_pf_file_close((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_pf_file_open_rw)(int, int, int, int, int, int);
long fk_ret_pf_file_open_rw;
int pf_file_open_rw(void *a1)
{
    fk_L(" pf_file_open_rw(%d)", (a1 != 0));
    return (int)(fk_fn_pf_file_open_rw ? (long)fk_fn_pf_file_open_rw((int)a1, 0, 0, 0, 0, 0) : fk_ret_pf_file_open_rw);
}

int (*fk_fn_ui_msgbox)(int, int, int, int, int, int);
long fk_ret_ui_msgbox;
int ui_msgbox(void *a1, int a2)
{
    fk_L(" ui_msgbox(%d,%d)", (a1 != 0), (int)a2);
    return (int)(fk_fn_ui_msgbox ? (long)fk_fn_ui_msgbox((int)a1, (int)a2, 0, 0, 0, 0) : fk_ret_ui_msgbox);
}

int (*fk_fn_pf_file_write)(int, int, int, int, int, int);
long fk_ret_pf_file_write;
int pf_file_write(void *a1, unsigned a2, int a3)
{
    fk_L(" pf_file_write(%d,%d,%d)", (a1 != 0), (int)a2, (int)a3);
    return (int)(fk_fn_pf_file_write ? (long)fk_fn_pf_file_write((int)a1, (int)a2, (int)a3, 0, 0, 0) : fk_ret_pf_file_write);
}

int (*fk_fn_pf_file_open_read)(int, int, int, int, int, int);
long fk_ret_pf_file_open_read;
int pf_file_open_read(void *a1)
{
    fk_L(" pf_file_open_read(%d)", (a1 != 0));
    return (int)(fk_fn_pf_file_open_read ? (long)fk_fn_pf_file_open_read((int)a1, 0, 0, 0, 0, 0) : fk_ret_pf_file_open_read);
}

int (*fk_fn_pf_file_read)(int, int, int, int, int, int);
long fk_ret_pf_file_read;
int pf_file_read(void *a1, unsigned a2, int a3)
{
    fk_L(" pf_file_read(%d,%d,%d)", (a1 != 0), (int)a2, (int)a3);
    return (int)(fk_fn_pf_file_read ? (long)fk_fn_pf_file_read((int)a1, (int)a2, (int)a3, 0, 0, 0) : fk_ret_pf_file_read);
}

int (*fk_fn_snd_sfx_set_enabled)(int, int, int, int, int, int);
void snd_sfx_set_enabled(unsigned char a1)
{
    fk_L(" snd_sfx_set_enabled(%d)", (int)a1);
    if (fk_fn_snd_sfx_set_enabled) fk_fn_snd_sfx_set_enabled((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_snd_music_set_enabled)(int, int, int, int, int, int);
void snd_music_set_enabled(int a1)
{
    fk_L(" snd_music_set_enabled(%d)", (int)a1);
    if (fk_fn_snd_music_set_enabled) fk_fn_snd_music_set_enabled((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_gfx_draw_frame)(int, int, int, int, int, int);
void gfx_draw_frame(int a1, int a2, int a3, int a4, unsigned char a5)
{
    fk_L(" gfx_draw_frame(%d,%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (int)a4, (int)a5);
    if (fk_fn_gfx_draw_frame) fk_fn_gfx_draw_frame((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, 0);
}

int (*fk_fn_text_draw_right)(int, int, int, int, int, int);
void text_draw_right(int a1, int a2, void *a3, int a4)
{
    fk_L(" text_draw_right(%d,%d,%d,%d)", (int)a1, (int)a2, (a3 != 0), (int)a4);
    if (fk_fn_text_draw_right) fk_fn_text_draw_right((int)a1, (int)a2, (int)a3, (int)a4, 0, 0);
}

int (*fk_fn_gfx_grab_sprite)(int, int, int, int, int, int);
long fk_ret_gfx_grab_sprite;
void * gfx_grab_sprite(int a1, int a2, int a3, int a4, int a5)
{
    fk_L(" gfx_grab_sprite(%d,%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (int)a4, (int)a5);
    return (void *)(fk_fn_gfx_grab_sprite ? (long)fk_fn_gfx_grab_sprite((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, 0) : fk_ret_gfx_grab_sprite);
}

int (*fk_fn_gfx_page_show_back)(int, int, int, int, int, int);
void gfx_page_show_back(void)
{
    fk_L(" gfx_page_show_back()");
    if (fk_fn_gfx_page_show_back) fk_fn_gfx_page_show_back(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_pf_video_blit)(int, int, int, int, int, int);
void pf_video_blit(int a1, int a2, int a3, void *a4)
{
    fk_L(" pf_video_blit(%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (a4 != 0));
    if (fk_fn_pf_video_blit) fk_fn_pf_video_blit((int)a1, (int)a2, (int)a3, (int)a4, 0, 0);
}

int (*fk_fn_snd_music_play_fade)(int, int, int, int, int, int);
void snd_music_play_fade(int a1, int a2, int a3)
{
    fk_L(" snd_music_play_fade(%d,%d,%d)", (int)a1, (int)a2, (int)a3);
    if (fk_fn_snd_music_play_fade) fk_fn_snd_music_play_fade((int)a1, (int)a2, (int)a3, 0, 0, 0);
}

int (*fk_fn_interact_toggle_step_mode)(int, int, int, int, int, int);
void interact_toggle_step_mode(void)
{
    fk_L(" interact_toggle_step_mode()");
    if (fk_fn_interact_toggle_step_mode) fk_fn_interact_toggle_step_mode(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_res_sprite_free)(int, int, int, int, int, int);
void res_sprite_free(void *a1)
{
    fk_L(" res_sprite_free(%d)", (a1 != 0));
    if (fk_fn_res_sprite_free) fk_fn_res_sprite_free((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_pf_ticks)(int, int, int, int, int, int);
long fk_ret_pf_ticks;
int pf_ticks(void)
{
    fk_L(" pf_ticks()");
    return (int)(fk_fn_pf_ticks ? (long)fk_fn_pf_ticks(0, 0, 0, 0, 0, 0) : fk_ret_pf_ticks);
}

int (*fk_fn_level_find_cell_object)(int, int, int, int, int, int);
long fk_ret_level_find_cell_object;
void * level_find_cell_object(int a1, int a2)
{
    fk_L(" level_find_cell_object(%d,%d)", (int)a1, (int)a2);
    return (void *)(fk_fn_level_find_cell_object ? (long)fk_fn_level_find_cell_object((int)a1, (int)a2, 0, 0, 0, 0) : fk_ret_level_find_cell_object);
}

int (*fk_fn_pf_file_seek)(int, int, int, int, int, int);
long fk_ret_pf_file_seek;
long pf_file_seek(long a1, int a2, int a3)
{
    fk_L(" pf_file_seek(%d,%d,%d)", (int)a1, (int)a2, (int)a3);
    return (long)(fk_fn_pf_file_seek ? (long)fk_fn_pf_file_seek((int)a1, (int)a2, (int)a3, 0, 0, 0) : fk_ret_pf_file_seek);
}

int (*fk_fn_view_set_facing)(int, int, int, int, int, int);
void view_set_facing(int a1)
{
    fk_L(" view_set_facing(%d)", (int)a1);
    if (fk_fn_view_set_facing) fk_fn_view_set_facing((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_pf_ticks_set)(int, int, int, int, int, int);
void pf_ticks_set(int a1)
{
    fk_L(" pf_ticks_set(%d)", (int)a1);
    if (fk_fn_pf_ticks_set) fk_fn_pf_ticks_set((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_cursor_set_held_item)(int, int, int, int, int, int);
void cursor_set_held_item(short a1, unsigned char a2)
{
    fk_L(" cursor_set_held_item(%d,%d)", (int)a1, (int)a2);
    if (fk_fn_cursor_set_held_item) fk_fn_cursor_set_held_item((int)a1, (int)a2, 0, 0, 0, 0);
}

int (*fk_fn_shade_set_ambient)(int, int, int, int, int, int);
void shade_set_ambient(int a1)
{
    fk_L(" shade_set_ambient(%d)", (int)a1);
    if (fk_fn_shade_set_ambient) fk_fn_shade_set_ambient((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_shade_set_boost)(int, int, int, int, int, int);
void shade_set_boost(int a1)
{
    fk_L(" shade_set_boost(%d)", (int)a1);
    if (fk_fn_shade_set_boost) fk_fn_shade_set_boost((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_level_enter)(int, int, int, int, int, int);
void level_enter(int a1)
{
    fk_L(" level_enter(%d)", (int)a1);
    if (fk_fn_level_enter) fk_fn_level_enter((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_pf_file_size)(int, int, int, int, int, int);
long fk_ret_pf_file_size;
long pf_file_size(void *a1)
{
    fk_L(" pf_file_size(%d)", (a1 != 0));
    return (long)(fk_fn_pf_file_size ? (long)fk_fn_pf_file_size((int)a1, 0, 0, 0, 0, 0) : fk_ret_pf_file_size);
}

int (*fk_fn_text_draw_char)(int, int, int, int, int, int);
void text_draw_char(int a1, int a2)
{
    fk_L(" text_draw_char(%d,%d)", (int)a1, (int)a2);
    if (fk_fn_text_draw_char) fk_fn_text_draw_char((int)a1, (int)a2, 0, 0, 0, 0);
}

int (*fk_fn_text_width)(int, int, int, int, int, int);
long fk_ret_text_width;
int text_width(void *a1, int a2)
{
    fk_L(" text_width(%d,%d)", (a1 != 0), (int)a2);
    return (int)(fk_fn_text_width ? (long)fk_fn_text_width((int)a1, (int)a2, 0, 0, 0, 0) : fk_ret_text_width);
}

int (*fk_fn_level_save_work)(int, int, int, int, int, int);
void level_save_work(int a1)
{
    fk_L(" level_save_work(%d)", (int)a1);
    if (fk_fn_level_save_work) fk_fn_level_save_work((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_sys_fatal)(int, int, int, int, int, int);
void sys_fatal(void *a1)
{
    fk_L(" sys_fatal(%d)", (a1 != 0));
    if (fk_fn_sys_fatal) fk_fn_sys_fatal((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_gfx_draw_text_wrapped)(int, int, int, int, int, int);
long fk_ret_gfx_draw_text_wrapped;
int gfx_draw_text_wrapped(int a1, int a2, int a3, int a4, int a5, void *a6, int a7)
{
    fk_L(" gfx_draw_text_wrapped(%d,%d,%d,%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (int)a4, (int)a5, (a6 != 0), (int)a7);
    return (int)(fk_fn_gfx_draw_text_wrapped ? (long)fk_fn_gfx_draw_text_wrapped((int)a1, (int)a2, (int)a3, (int)a4, (int)a5, (int)a6, (int)a7) : fk_ret_gfx_draw_text_wrapped);
}

int (*fk_fn_clock_state_push)(int, int, int, int, int, int);
void clock_state_push(int a1)
{
    fk_L(" clock_state_push(%d)", (int)a1);
    if (fk_fn_clock_state_push) fk_fn_clock_state_push((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_view_redraw_screen)(int, int, int, int, int, int);
void view_redraw_screen(void)
{
    fk_L(" view_redraw_screen()");
    if (fk_fn_view_redraw_screen) fk_fn_view_redraw_screen(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_automap_screen)(int, int, int, int, int, int);
void automap_screen(int a1)
{
    fk_L(" automap_screen(%d)", (int)a1);
    if (fk_fn_automap_screen) fk_fn_automap_screen((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_game_exit)(int, int, int, int, int, int);
void game_exit(int a1)
{
    fk_L(" game_exit(%d)", (int)a1);
    if (fk_fn_game_exit) fk_fn_game_exit((int)a1, 0, 0, 0, 0, 0);
}

int (*fk_fn_gfx_draw_image)(int, int, int, int, int, int);
void gfx_draw_image(int a1, int a2, int a3, int a4)
{
    fk_L(" gfx_draw_image(%d,%d,%d,%d)", (int)a1, (int)a2, (int)a3, (int)a4);
    if (fk_fn_gfx_draw_image) fk_fn_gfx_draw_image((int)a1, (int)a2, (int)a3, (int)a4, 0, 0);
}

int (*fk_fn_ui_click_flush)(int, int, int, int, int, int);
void ui_click_flush(void)
{
    fk_L(" ui_click_flush()");
    if (fk_fn_ui_click_flush) fk_fn_ui_click_flush(0, 0, 0, 0, 0, 0);
}

int (*fk_fn_clock_state_pop)(int, int, int, int, int, int);
void clock_state_pop(void)
{
    fk_L(" clock_state_pop()");
    if (fk_fn_clock_state_pop) fk_fn_clock_state_pop(0, 0, 0, 0, 0, 0);
}
/* phase 3 (step 3.1): the save directory functions of m13a78 call the platform's pf_dir_make instead of the C library's
   mkdir in the modular build; not a logged fake: it makes the directory as mkdir did (the drivers read the directories
   back).  The reference's objects do not call it. */
#include <direct.h>
int pf_dir_make(char *path) { return mkdir(path); }
