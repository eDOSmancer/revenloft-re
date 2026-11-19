/* @modular CODE2 */
#include "farproc.h"
extern struct LSP *g_spellbook_rows[6];
extern void *g_ui_saved_strips[10];
extern char g_save_path[160];
extern char g_save_name_edit[80];
#include "codes.h"
#include "c2amap.h"
#include "c2clock.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2inv.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2save.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2text.h"
#include "c2view.h"
#include "c2world.h"
#include "keys.h"
#include "spells.h"
#define OPT_CLICK_SPEED     0          /* option rows of the options screen (slider 0..9) */
#define OPT_FLOORS          1
#define OPT_CEILING         2
#define OPT_SKY             3
#define OPT_SPRITE_DITHER   4
#define OPT_DISTANCING      5          /* slider 0..0x80 */
#define OPT_SOUND           6
#define OPT_MUSIC           7
#define OPT_PALETTE         8          /* slider 0..14 */
#define OPT_STEP_MOVEMENT   9
#define MENU_ROW_HEIGHT     0x28       /* height of a game menu entry */
#define MENU_REST           0          /* game menu entries */
#define MENU_PRAY           1
#define MENU_MEMORIZE       2
#define MENU_AUTOMAP        3
#define MENU_LOAD           4
#define MENU_SAVE           5
#define MENU_QUIT           6
#define MENU_OPTIONS        7
#include "chars.h"
extern unsigned char g_mage_slots[], g_spell_slots[]; extern int g_mage_spells_per_level[]; 
#define g_member0_priest_spells ((struct spell_cell *)((char *)&g_party + 186)) /* STANDIN: view of the priest spell cells at member 0 (party + 0xba), exists only to reproduce the original code generation */
extern unsigned char g_paladin_slots[], g_cleric_slots[], g_spell_slots[]; extern int g_mage_spells_per_level[]; 
#pragma pack(1)
#pragma pack()
 extern unsigned char g_cleric_slots[]; extern int g_priest_spells_per_level[8];
#pragma pack()
#define PRIEST_CELLS ((struct spell_cell *)g_member0_priest_spells)
 extern unsigned char g_paladin_slots[]; extern int g_priest_spells_per_level[];
/* @fragment CODE2:m13a78:3 */

#undef PRIEST_CELLS
/* Shows a stone-framed message box with two centred lines and waits until the mouse button or a key is pressed
   and released; the page then shows the game screen again (with the held item). */
extern void text_draw_centred(int, int, int, char *, int), gfx_page_show(int), gfx_page_show_with_item(int, short, unsigned char);
extern int mouse_poll_buttons(void), pf_key_peek(void); extern int g_draw_page; extern short g_held_item; extern unsigned char g_held_item_flag;
void ui_msg_box_wait(char *line1, char *line2)
{
    gfx_set_draw_page(g_draw_page);
    ui_draw_stone_frame(g_draw_page, 0x50, 0x50, 0xf0, 0xa0);
    text_draw_centred(0xc4, 0x50, 0xa0, line1, 1);
    text_draw_centred(0xce, 0x50, 0xa0, line2, 1);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    while (mouse_poll_buttons());
    while (!mouse_poll_buttons() && !pf_key_peek());
    while (mouse_poll_buttons() || pf_key_peek());
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
}
/* @modular CODE2 */
#include "world.h"
extern int g_party_x, g_party_y;
extern unsigned short g_level_map;
#include "world.h"
int abs(int);
#pragma intrinsic(abs)
extern int g_rest_enclosed, g_level; extern int g_party_x, g_party_y;  extern unsigned short g_level_map; 
extern unsigned short g_level_map;
extern int g_party_x, g_party_y;
#pragma pack(1)
#pragma pack()
#pragma pack()
#define PRIEST_CELLS ((struct spell_cell *)g_member0_priest_spells)
   extern unsigned char g_portrait_dirty;
#undef PRIEST_CELLS
#include <stdio.h>
#include <string.h>
#include "records.h"
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty)
int rng_next(void);
extern void res_string_get(char *, int);
extern char g_text_buf[];
extern int g_time_of_day, g_spellpanel_member;
extern unsigned char g_spellpanel_open;
void rest_party(void);
#undef g_portrait_dirty
#include "chars.h"
#define CB(i, o) (*(signed char *)(CHAR_REC(i) + (o)))
#define CW(i, o) (*(short *)(CHAR_REC(i) + (o)))
#undef CB
#undef CW
struct LBOX { int x, y; };
struct LSP { signed char id, cnt; };
extern void text_set_colour(unsigned char *), pal_fade_out(unsigned char *, int, int, int, int, int), pal_fade_in(unsigned char *, int, int, int, int, int);
extern void pal_load(unsigned char *, int, char *, char *, int);
extern void text_draw_centred(int, int, int, char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_clipped(int, int, char *, int, int), res_string_get(char *, int), gfx_remap_sprite(int, unsigned char *, unsigned char *);
extern void gfx_page_show_with_item(int, short, unsigned char); extern char *str_int_to_dec(int);
#pragma aux gfx_remap_sprite modify [eax ebx ecx edx esi edi];
extern struct LSP *g_spellbook_rows[6];
extern struct LBOX g_spellbook_list_pos[];
extern int g_priest_spells_per_level[1][8], g_draw_page; extern char *g_res_base_hud; /* STANDIN: one char * declaration for the whole module (options_drag_palette needs a pointer-typed memory node); the int uses cast it; exists only to reproduce the original code generation */
extern unsigned char g_palette[], g_cursor_shapes[];
extern char g_text_buf[], *g_spell_level_fmt, *g_spell_max_fmt, *g_done; extern short g_held_item;
#define text_set_colour ((void (*)(int))text_set_colour) /* STANDIN: retypes text_set_colour for the calls below; exists only to reproduce the original code generation */
#define pal_fade_out ((void (*)(unsigned char *, int, int, int, int, int))pal_fade_out) /* STANDIN: retypes pal_fade_out; exists only to reproduce the original code generation */
extern void gfx_remap_sprite(int, unsigned char *, unsigned char *);
extern unsigned char g_palette[], g_cursor_shapes[];
#undef text_set_colour
#undef pal_fade_out
struct LBOX2 { int x, y; }; /* STANDIN: second spelling of struct LBOX, exists only to reproduce the original code generation */
struct LSP2 { signed char id, cnt; }; /* STANDIN: second spelling of struct LSP (id = spell index in the book, cnt = memorised count), exists only to reproduce the original code generation */
#define g_spellbook_list_pos ((struct LBOX2 *)g_spellbook_list_pos) /* STANDIN: retypes the list positions; exists only to reproduce the original code generation */
#define g_spellbook_rows ((struct LSP2 **)g_spellbook_rows) /* STANDIN: retypes the column tables; exists only to reproduce the original code generation */
#define g_priest_spells_per_level ((int (*)[8])g_priest_spells_per_level) /* STANDIN: retypes the spell counts as a 2-D array; exists only to reproduce the original code generation */
/* @fragment CODE2:m13a78:6 */


#undef g_spellbook_list_pos
#undef g_spellbook_rows
#undef g_priest_spells_per_level

#define pal_load ((void (*)(void *, int, int, char *, int))pal_load) /* STANDIN: retypes pal_load; exists only to reproduce the original code generation */
/* Called while the mouse is at the screen edge on a spell screen: once (flag g_spellbook_palette_bright), loads the
   full-brightness palette palette_res, redraws the background picture picture_res and shows it. */
extern void gfx_page_show(int), gfx_set_palette(void *);
extern unsigned char g_spellbook_palette_bright, g_palette[]; extern int g_draw_page;
void spellbook_palette_peek(int picture_res, int palette_res)
{
    if (g_spellbook_palette_bright == 0) {
        g_spellbook_palette_bright = 1;
        pal_load(g_palette, 0, palette_res, "COLORS", 0x100);
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(0, 0, picture_res, 0);
        gfx_draw_resource_picture(0xc8, 0, picture_res + 1, 0);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        gfx_set_palette(g_palette);
    }
}

#undef pal_load
#define gfx_page_show_with_item ((void (*)(int, int, int))gfx_page_show_with_item) /* STANDIN: retypes gfx_page_show_with_item; exists only to reproduce the original code generation */
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette) /* STANDIN: retypes gfx_set_palette; exists only to reproduce the original code generation */
#define pal_blend_toward ((void (*)(unsigned char *, int, int, int, int, unsigned char *))pal_blend_toward) /* STANDIN: retypes pal_blend_toward; exists only to reproduce the original code generation */
#define pal_load ((void (*)(unsigned char *, int, int, char *, int))pal_load) /* STANDIN: retypes pal_load; exists only to reproduce the original code generation */
/* Counterpart of spellbook_palette_peek: when the full-brightness palette is showing, reloads palette palette_res
   darkened to 6/8 for the entries 0-0xeb (the spell screen is normally shown dimmed), shows it and redraws the
   page with the held item. */
extern unsigned char g_spellbook_palette_bright, g_palette[], g_held_item_flag; extern short g_held_item; extern int g_draw_page;

void spellbook_palette_dim(int palette_res)
{
    unsigned char black[3] = { 0, 0, 0 };
    if (g_spellbook_palette_bright) {
        g_spellbook_palette_bright = 0;
        pal_load(g_palette, 0, palette_res, "COLORS", 0x100);
        pal_blend_toward(g_palette, 0, 0xec, 6, 3, black);
        gfx_set_palette(g_palette);
        gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
        g_draw_page ^= 1;
    }
}
/* @modular CODE2 */
#undef gfx_page_show_with_item
#undef gfx_set_palette
#undef pal_blend_toward
#undef pal_load
#define g_spellbook_rows ((void **)g_spellbook_rows) /* STANDIN: retypes the column tables; exists only to reproduce the original code generation */
extern void *mem_alloc(int); extern void mem_free(void *);
 extern short g_mouse, g_mouse_col;
#undef g_spellbook_rows
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];
#include "chars.h"
#define g_spellbook_rows ((void **)g_spellbook_rows) /* STANDIN: retypes the column tables; exists only to reproduce the original code generation */
extern void *mem_alloc(int); extern void mem_free(void *);
 extern short g_mouse, g_mouse_col;
extern unsigned char g_spell_slots[8], g_cleric_slots[], g_priest_bonus_by_wis[], g_mage_max_level_by_int[];
extern unsigned char g_paladin_slots[], g_cleric_slots[], g_spell_slots[]; extern char *g_res_base_hud;
#define CB(i, o) (*(signed char *)(CHAR_REC(i) + (o)))
#define CW(i, o) (*(short *)(CHAR_REC(i) + (o)))
int spellbook_screen_priest(void);
extern void *mem_alloc(int); extern void mem_free(void *);
 extern short g_mouse, g_mouse_col;
extern int party_wears_ring(int, int); extern unsigned char g_mage_slots[], g_spell_slots_l3;
int spellbook_screen_mage(void);
/* @fragment CODE2:m13a78:8 */

#undef g_spellbook_rows
#undef CB
#undef CW
/* Writes the 14 option bytes (g_opt_double_click_speed onwards) to GAME.OPT, replacing the file; shows an error
   message box (g_options_save_failed) when the file cannot be reopened for writing. */
extern void pf_file_delete(char *); extern int pf_file_create(char *); extern void pf_file_close(int); extern int pf_file_open_rw(char *);
extern void ui_msgbox(char *, int); extern void pf_file_write(void *, unsigned, int);
extern char *g_game_opt_name, *g_options_save_failed; extern unsigned char g_opt_double_click_speed;
void options_save(void)
{
    int file;
    pf_file_delete(g_game_opt_name);
    pf_file_close(pf_file_create(g_game_opt_name));
    file = pf_file_open_rw(g_game_opt_name);
    if (file == -1) { ui_msgbox(g_options_save_failed, 0x36); return; }
    pf_file_write(&g_opt_double_click_speed, 0xe, file);
    pf_file_close(file);
}

#define pal_load ((void (*)(void *, int, int, char *, int))pal_load) /* STANDIN: retypes pal_load; exists only to reproduce the original code generation */
/* Reads the 14 option bytes from GAME.OPT (if the file exists) and applies them: the palette intensity (copied to
   g_cfg[0x6c]; the palette is reloaded and installed), sound effects on / off and music on / off.  Does nothing
   when the file does not exist (the defaults stay). */
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void pf_file_close(int), gfx_set_palette(void *), snd_sfx_set_enabled(unsigned char), snd_music_set_enabled(int);
extern char *g_game_opt_name; extern unsigned char g_opt_double_click_speed, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_palette[]; extern int g_palette_set; extern char *g_cfg;
void options_load(void)
{
    int file = pf_file_open_read(g_game_opt_name);
    if (file != -1) {
        pf_file_read(&g_opt_double_click_speed, 0xe, file);
        pf_file_close(file);
        g_cfg[0x6c] = g_opt_palette_intensity;
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
        snd_sfx_set_enabled(g_opt_sound);
        snd_music_set_enabled(g_opt_music);
    }
}

#undef pal_load
/* Draws the ten option columns of the options screen (spaced 30 pixels apart; each has its label at the top and a
   control below) on the draw page: a slider handle for the double-click speed, distancing and palette intensity
   (handle offset = value * 10, value and value * 10 respectively) and an on / off check box (picture 2 or 3 of the
   resource) for the others. */
extern void text_draw_at(int, int, char *, int);
extern int g_draw_page; extern unsigned char g_opt_double_click_speed, g_opt_floors, g_opt_ceiling, g_opt_sky, g_opt_sprite_dither, g_opt_distancing, g_opt_sound, g_opt_music, g_opt_palette_intensity, g_opt_step_movement;
extern char *g_option_labels[]; extern char *g_res_base_hud;
void options_draw(void)
{
    int row, label_pos, handle_pos;
    gfx_set_draw_page(g_draw_page);
    row = 0; label_pos = 0x17; handle_pos = 0xf;
    do {
        text_draw_at(label_pos, 0xf, g_option_labels[row], 1);
        switch (row) {
        case OPT_CLICK_SPEED: gfx_draw_res(0, handle_pos, g_opt_double_click_speed * 10 + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_FLOORS: gfx_draw_res(g_opt_floors + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_CEILING: gfx_draw_res(g_opt_ceiling + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_SKY: gfx_draw_res(g_opt_sky + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_SPRITE_DITHER: gfx_draw_res(g_opt_sprite_dither + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_DISTANCING: gfx_draw_res(0, handle_pos, g_opt_distancing + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_SOUND: gfx_draw_res(g_opt_sound + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_MUSIC: gfx_draw_res(g_opt_music + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_PALETTE: gfx_draw_res(0, handle_pos, g_opt_palette_intensity * 10 + 0x78, (int)g_res_base_hud + 0x40, 0); break;
        case OPT_STEP_MOVEMENT: gfx_draw_res(g_opt_step_movement + 2, handle_pos, 0x78, (int)g_res_base_hud + 0x40, 0); break;
        }
        label_pos += 30; row++; handle_pos += 30;
    } while (row < 10);
}

/* Draws the options screen background: a field of random stone tiles with a random stone border and corner
   pieces, the three framed slider tracks with their MIN / MAX captions, grabs the strip behind each of the ten
   option columns (g_ui_saved_strips, restored while a handle is dragged), draws the options (options_draw) and
   shows the page.  NOTE: the tile drawing calls take (x, y) but the first loop variable named y runs over the
   400 pixel width and x over the 320 pixel height. */
#include "world.h"
#define gfx_set_palette ((void (*)(unsigned char *))gfx_set_palette) /* STANDIN: retypes gfx_set_palette; exists only to reproduce the original code generation */
#define gfx_draw_res ((void (*)(int, int, int, char *, int))gfx_draw_res) /* STANDIN: retypes gfx_draw_res; exists only to reproduce the original code generation */
#define pal_load ((void (*)(unsigned char *, int, int, char *, int))pal_load) /* STANDIN: retypes pal_load; exists only to reproduce the original code generation */
int rng_next(void);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];
void options_draw_background(void)
{
    int x, y, row;
    gfx_set_draw_page(g_draw_page);
    for (y = 0; y < 400; y += 0x10)
        for (x = 0; x < 0x140; x += 8)
            gfx_draw_res((unsigned)rng_next() * 4 >> 15, y, x, g_res_base_hud + 0x35, 0);
    for (x = 8; x < 0x138; x += 8) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 9, 0, x, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 5, 0x180, x, g_res_base_hud + 0x35, 0);
    }
    for (y = 0x10; y < 0x180; y += 0x10) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xc, y, 0, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xe, y, 0x138, g_res_base_hud + 0x35, 0);
    }
    gfx_draw_res(8, 0, 0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0, 0x138, g_res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0x180, 0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0x180, 0x138, g_res_base_hud + 0x35, 0);
    gfx_draw_frame(0xf, 0x78, 0x18, 0x89, 0x3d);
    gfx_draw_frame(0xa5, 0x78, 0x18, 0xaf, 0x3d);
    gfx_draw_frame(0xff, 0x78, 0x18, 0xbb, 0x3d);
    text_draw_at(0x17, 0x7c, g_min, 1);
    text_draw_at(0xad, 0x7c, g_min, 1);
    text_draw_at(0x107, 0x7c, g_min, 1);
    text_draw_right(0x17, 0xfc, g_max, 1);
    text_draw_right(0xad, 0x122, g_max, 1);
    text_draw_right(0x107, 0x12d, g_max, 1);
    for (row = 0, x = 0xf; row < 10; row++, x += 0x1e)
        g_ui_saved_strips[row] = gfx_grab_sprite(x, 0x78, 0x19, 0xc8, 0xff);
    options_draw();
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
}

extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];

extern int mouse_poll_buttons(void); extern void pf_video_blit(int, int, int, void *), gfx_page_copy_region(int, int, int, int, int);
extern short g_mouse_col; extern unsigned char g_opt_double_click_speed;
/* Drags the double-click speed slider while the mouse button is held: the value 0..9 follows the mouse position
   (y - 0x90) / 10; each change is stored in g_opt_double_click_speed and the handle redrawn over the saved strip. */
void options_drag_click_speed(void)
{
    int value;
    while (mouse_poll_buttons()) {
        value = (g_mouse_col - 0x90) / 10;
        if (value < 0) value = 0;
        if (value > 9) value = 9;
        if (value == g_opt_double_click_speed) continue;
        g_opt_double_click_speed = value;
        value *= 10;
        gfx_set_draw_page(g_draw_page);
        pf_video_blit(0, 0xf, 0x78, g_ui_saved_strips[OPT_CLICK_SPEED]);
        gfx_draw_res(1, 0xf, value + 0x78, g_res_base_hud + 0x40, 0);
        gfx_page_copy_region(g_draw_page, 0xf, 0x78, 0x19, 0xc8);
    }
}

extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_draw_page; extern char *g_res_base_hud; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10];


extern unsigned char g_opt_palette_intensity, g_palette[]; extern int g_palette_set; extern char *g_cfg;
/* Drags the palette intensity slider (value 0..14, from (y - 0x90) / 10) while the mouse button is held: each change
   is stored in g_opt_palette_intensity and g_cfg[0x6c], the handle is redrawn and the palette reloaded and installed. */
void options_drag_palette(void)
{
    int value;
    while (mouse_poll_buttons()) {
        value = (g_mouse_col - 0x90) / 10;
        if (value < 0) value = 0;
        if (value > 14) value = 14;
        if (value == g_opt_palette_intensity) continue;
        g_opt_palette_intensity = value;
        gfx_set_draw_page(g_draw_page);
        pf_video_blit(0, 0xff, 0x78, g_ui_saved_strips[OPT_PALETTE]);
        gfx_draw_res(1, 0xff, value * 10 + 0x78, g_res_base_hud + 0x40, 0);
        gfx_page_copy_region(g_draw_page, 0xff, 0x78, 0x19, 0xc8);
        g_cfg[0x6c] = g_opt_palette_intensity;
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
    }
}

#undef gfx_set_palette
#undef gfx_draw_res
#undef pal_load
/* Drags the distancing slider (0..0x80) while the mouse button is held, then recomputes the depth-shading limit
   g_view_fog_limit from the level header's fog range and the chosen value:
   limit = 0x80 - ((0x80 - fog_range) * distancing + 0x40) / 128. */
#include "world.h"
#define pf_video_blit ((void (*)(int, int, int, int))pf_video_blit) /* STANDIN: retypes pf_video_blit; exists only to reproduce the original code generation */
extern int mouse_poll_buttons(void); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_page_copy_region(int, int, int, int, int);
extern short g_mouse_col; extern unsigned char g_opt_distancing, g_view_fog_limit; extern int g_draw_page; extern char *g_res_base_hud;
void options_drag_distancing(void)
{
    int value;
    { int d; d = g_palette_set; } /* STANDIN: dead read of a scalar this function does not use; a zero-savings memory node that steers the register allocator; exists only to reproduce the original code generation */
    while (mouse_poll_buttons()) {
        value = g_mouse_col - 0x90;
        if (value < 0) value = 0;
        if (value > 0x80) value = 0x80;
        if (value != g_opt_distancing) {
            g_opt_distancing = value;
            gfx_set_draw_page(g_draw_page);
            pf_video_blit(0, 0xa5, 0x78, g_ui_saved_strips[OPT_DISTANCING]);
            gfx_draw_res(1, 0xa5, value + 0x78, (int)g_res_base_hud + 0x40, 0);
            gfx_page_copy_region(g_draw_page, 0xa5, 0x78, 0x19, 0xc8);
        }
    }
    value = g_level_header.fog_range;
    value = 0x80 - ((0x80 - value) * g_opt_distancing + 0x40) / 128;
    g_view_fog_limit = value;
}

#undef pf_video_blit
/* The options screen: draws it, then repeatedly waits for a mouse click and handles the option column under the
   mouse (click speed, distancing and palette intensity are dragged sliders; the others are toggled when the
   click lies in the check box part, y < 0xa8; sound and music apply at once and switching the music on restarts
   the level music; step movement is toggled by interact_toggle_step_mode) and redraws, until the right mouse
   button is pressed.  Frees the saved handle strips on exit.
   NOTE (original behaviour): only the first nine of the ten saved strips are freed (the loop stops at 9). */
#include "world.h"

extern void interact_toggle_step_mode(void), gfx_page_show(int), gfx_page_show_back(void);
extern void res_sprite_free(void *);
extern short g_mouse, g_mouse_col, g_mouse_buttons;

extern int g_draw_page; extern void *g_ui_saved_strips[10];
void options_screen(void)
{
    int mouse_y, mouse_x, strip;
    options_draw_background();
    for (;;) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if (g_mouse_buttons & 2) break;
        mouse_y = g_mouse_col;
        mouse_x = g_mouse;
        if (mouse_y < 0x78) continue;
        mouse_x -= 0xf;
        if (mouse_x % 30 >= 25) continue;
        mouse_x /= 30;
        switch (mouse_x) {
        case OPT_CLICK_SPEED: options_drag_click_speed(); break;
        case OPT_FLOORS: if (mouse_y < 0xa8) g_opt_floors ^= 1; break;
        case OPT_CEILING: if (mouse_y < 0xa8) g_opt_ceiling ^= 1; break;
        case OPT_SKY: if (mouse_y < 0xa8) g_opt_sky ^= 1; break;
        case OPT_SPRITE_DITHER: if (mouse_y < 0xa8) g_opt_sprite_dither ^= 1; break;
        case OPT_DISTANCING: options_drag_distancing(); break;
        case OPT_SOUND: if (mouse_y < 0xa8) { g_opt_sound ^= 1; snd_sfx_set_enabled(g_opt_sound); } break;
        case OPT_MUSIC:
            if (mouse_y < 0xa8) {
                g_opt_music ^= 1;
                snd_music_set_enabled(g_opt_music);
                if (g_opt_music) snd_music_play_fade(g_level_header.music, 1, 0x9c4);
            }
            break;
        case OPT_PALETTE: options_drag_palette(); break;
        case OPT_STEP_MOVEMENT: if (mouse_y < 0xa8) interact_toggle_step_mode(); break;
        }
        options_draw();
        gfx_page_show(g_draw_page);
        gfx_page_show_back();
        g_draw_page ^= 1;
    }
    for (strip = 0; strip < 9; strip++) res_sprite_free(g_ui_saved_strips[strip]);
}
/* @modular CODE2 */
#include <string.h>
#define g_spellpanel_member ((int *)&g_spellpanel_member) /* STANDIN: views the spell panel members as an int array; exists only to reproduce the original code generation */
#define pf_file_write ((int (*)(void *, int, int))pf_file_write) /* STANDIN: retypes pf_file_write; exists only to reproduce the original code generation */
#pragma pack(1)
#pragma pack()
extern char g_dir_work[], g_quest_flags[], g_save_slot_names[], g_missiles[], g_npc_member_templates[];
extern int g_level, g_party_x, g_party_y, g_time_of_day;
extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count, g_held_item; extern unsigned char g_held_item_flag, g_item_charges[], g_open_container[]; extern struct container_type g_container_types[];
extern int pf_file_create(char *), pf_file_open_rw(char *); extern void pf_file_delete(char *), pf_file_close(int); extern unsigned pf_ticks(void);
#undef g_spellpanel_member
#undef pf_file_write
#pragma pack()
#include "records.h"
extern unsigned char g_spellpanel_open, g_portrait_dirty, g_portrait_dirty_1;
extern char g_dir_work[], g_quest_flags[], g_missiles[], g_npc_member_templates[];
extern unsigned char g_item_charges[], g_open_container[]; extern int g_spellpanel_member;
extern int g_party_x, g_party_y, g_time_of_day, g_member_sheet_mode, g_level, g_pending_story_event;
extern short g_detect_magic_count;
extern int pf_file_open_read(char *); extern long pf_file_seek(long, int, int);
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define gfx_grab_sprite ((int (*)(int, int, int, int, int))gfx_grab_sprite) /* STANDIN: retypes gfx_grab_sprite; exists only to reproduce the original code generation */
#define pf_file_read ((void (*)(char *, int, int))pf_file_read) /* STANDIN: retypes pf_file_read; exists only to reproduce the original code generation */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int pf_file_open_read(char *); extern void pf_file_close(int), gfx_draw_res(int, int, int, int, int), text_draw_at(int, int, char *, int);
extern char g_save_slot_names[], g_save_dir_template[];
#undef g_ui_saved_strips
#undef gfx_grab_sprite
#undef pf_file_read
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define res_sprite_free ((void (*)(int))res_sprite_free) /* STANDIN: retypes res_sprite_free; exists only to reproduce the original code generation */
#undef g_ui_saved_strips
#undef res_sprite_free
#define gfx_grab_sprite ((void *(*)(int, int, int, int, int))gfx_grab_sprite) /* STANDIN: retypes gfx_grab_sprite; exists only to reproduce the original code generation */
int rng_next(void);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);
extern int g_draw_page; extern char *g_min, *g_max; extern void *g_ui_saved_strips[10]; extern char *g_res_base_hud;
#undef gfx_grab_sprite
#include <string.h>
#include <string.h>
#include <dos.h>
#define pf_file_read ((void (*)(void *, int, int))pf_file_read) /* STANDIN: retypes pf_file_read; exists only to reproduce the original code generation */
#define pf_file_write ((int (*)(void *, int, int))pf_file_write) /* STANDIN: retypes pf_file_write; exists only to reproduce the original code generation */
extern int pf_file_size(char *), pf_file_open_read(char *), pf_file_create(char *), pf_file_open_rw(char *);
extern void *mem_alloc(int); extern void pf_file_close(int), pf_file_delete(char *), mem_free(void *);
#undef pf_file_read
#undef pf_file_write
#include <string.h>
#include <ctype.h>
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define pf_video_blit ((void (*)(int, int, int, int))pf_video_blit) /* STANDIN: retypes pf_video_blit; exists only to reproduce the original code generation */
extern char g_save_name_edit[80]; extern int g_draw_page;
extern void text_draw_at(int, int, char *, int);
#undef g_ui_saved_strips
#undef pf_video_blit
#define ui_msg_panel ((void (*)(char *))ui_msg_panel) /* STANDIN: retypes ui_msg_panel (callers pass pointers, the function takes an int); exists only to reproduce the original code generation */
extern unsigned char g_level_save_inhibit; extern int g_level; extern char g_save_dir_template[], g_dir_work[];
#undef ui_msg_panel
#include <direct.h>
#include <string.h>
extern unsigned char g_spellpanel_open, g_spellpanel_open_1; extern int pf_file_open_read(char *); extern char g_save_path[160], g_save_dir_template[], g_dir_work[], *g_quick_restore_failed, *g_dos_dir_error, *g_restore_no_space;
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define res_sprite_free ((void (*)(int))res_sprite_free) /* STANDIN: retypes res_sprite_free; exists only to reproduce the original code generation */
extern int g_draw_page; extern short g_mouse, g_mouse_col, g_mouse_buttons; extern char g_save_slot_names[], g_save_dir_template[], g_dir_work[], *g_dos_dir_error; extern char *g_res_base_hud;
int save_screen_save(void);
#undef g_ui_saved_strips
#undef res_sprite_free
#define g_ui_saved_strips ((int *)g_ui_saved_strips) /* STANDIN: views the saved strips as ints; exists only to reproduce the original code generation */
#define res_sprite_free ((void (*)(int))res_sprite_free) /* STANDIN: retypes res_sprite_free; exists only to reproduce the original code generation */
extern int g_draw_page; extern short g_mouse, g_mouse_col, g_mouse_buttons; extern char g_save_dir_template[], g_dir_work[], *g_dos_dir_error, *g_restore_no_space; extern char *g_res_base_hud;
int save_screen_load(void);
/* @fragment CODE2:m13a78:10 */

#undef g_ui_saved_strips
#undef res_sprite_free
#define gfx_set_draw_page ((void (*)(int))gfx_set_draw_page) /* STANDIN: retypes gfx_set_draw_page; exists only to reproduce the original code generation */
/* Two-button confirmation dialogue: draws a stone frame (random tiles) with the text `msg` and two buttons (button
   picture frames 0/1 and 2/3 of the resource at hud + 0x63; presumably NO above and YES below), shows it and
   waits for a click on one of them (the button is drawn pressed).  Returns 1 for the lower button, 0 for the upper
   one; clicks elsewhere are ignored. */
int rng_next(void);
extern void text_draw_centred(int, int, int, char *, int), gfx_page_show(int), gfx_page_show_back(void);

 extern char *g_res_base_hud;
extern short g_mouse, g_mouse_col;
int ui_confirm_dialogue(char *msg)
{
    int x, y;
    gfx_set_draw_page(*(unsigned char *)&g_draw_page); /* STANDIN: byte views of the int page flag; the address taken keeps this function without a g_draw_page -oa node */
    for (x = 0xa0; x < 0xf0; x += 0x10)
        for (y = 0x20; y < 0x120; y += 8)
            gfx_draw_res((unsigned)rng_next() * 4 >> 15, x, y, (int)g_res_base_hud + 0x35, 0);
    for (y = 0x20; y < 0x118; y += 8) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 9, 0xa0, y, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 5, 0xe0, y, (int)g_res_base_hud + 0x35, 0);
    }
    for (x = 0xb0; x < 0xe0; x += 0x10) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xc, x, 0x20, (int)g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xe, x, 0x118, (int)g_res_base_hud + 0x35, 0);
    }
    gfx_draw_res(8, 0xa0, 0x20, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0xa0, 0x118, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0xe0, 0x20, (int)g_res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0xe0, 0x118, (int)g_res_base_hud + 0x35, 0);
    text_draw_centred(0xaa, 0x20, 0x100, msg, 1);
    gfx_draw_res(0, 0xc8, 0x60, (int)g_res_base_hud + 0x63, 0);
    gfx_draw_res(2, 0xc8, 0xb0, (int)g_res_base_hud + 0x63, 0);
    gfx_page_show(g_draw_page);
    *(unsigned char *)&g_draw_page ^= 1;
    gfx_page_show_back();
    gfx_set_draw_page(*(unsigned char *)&g_draw_page);
    for (;;) {
        while (mouse_poll_buttons());
        while (!mouse_poll_buttons());
        if (g_mouse < 0xc8 || g_mouse > 0xe0) continue;
        if (g_mouse_col >= 0x60 && g_mouse_col < 0x90) {
            gfx_draw_res(1, 0xc8, 0x60, (int)g_res_base_hud + 0x63, 0);
            gfx_page_show(g_draw_page);
            *(unsigned char *)&g_draw_page ^= 1;
            gfx_set_draw_page(*(unsigned char *)&g_draw_page);
            return 0;
        }
        if (g_mouse_col >= 0xb0 && g_mouse_col < 0xe0) {
            gfx_draw_res(3, 0xc8, 0xb0, (int)g_res_base_hud + 0x63, 0);
            gfx_page_show(g_draw_page);
            *(unsigned char *)&g_draw_page ^= 1;
            gfx_set_draw_page(*(unsigned char *)&g_draw_page);
            return 1;
        }
    }
}

#undef gfx_set_draw_page
/* Shows the message text `text` (a string pointer passed as int) in a small stone-framed panel, wrapped to the
   panel width, and flips the pages.  Used for the save / load failure messages. */
extern void gfx_page_show_back(void); extern void ui_draw_stone_frame(int, int, int, int, int);
extern void gfx_draw_text_wrapped(int, int, int, int, int, int, int); extern void gfx_page_show(int);

void ui_msg_panel(int text)
{
    gfx_page_show_back();
    ui_draw_stone_frame(g_draw_page, 0xf, 0x40, 0x32, 0xc0);
    gfx_draw_text_wrapped(0, 0x14, 0x46, 0x12, 0xb4, text, 1);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
}

/* The game menu: a column of eight entries at the left edge of the screen (rest, pray, memorize, automap, load,
   save, quit, options), opened when the mouse is at the left edge.  The clock is stopped and the strip under the
   menu is saved.  The entry under the mouse is highlighted; a click runs it: rest (rest_party), the priest
   (pray) and mage (memorize) spell screens, the automap, the load and save screens (a failure shows a message
   panel; saving first stores the level into the work directory), quit (after a yes / no confirmation) and the
   options screen (the options are saved afterwards).  The spell screens are entered with the held item put away.
   The view is redrawn after every screen.  The menu stays until the mouse leaves its strip (x >= 0x40); on exit
   the saved strip is restored.  Does nothing but clear g_menu_request when the mouse is not in the strip.  Marks
   the screen as ui screen 3 and inhibits level saving while it runs. */
extern void gfx_draw_image(int, int, int, void *);
extern void text_draw_centred(int, int, int, char *, int);
extern void pal_fade_in(unsigned char *, int, int, int, int, int);


extern short g_mouse, g_mouse_col, g_menu_request, g_pause_requested; extern unsigned char g_level_save_inhibit, g_ui_screen, g_frame_recapture;
extern char *g_menu_entries[], *g_restore_failed, *g_save_no_space, *g_quit_prompt;  extern char *g_res_base_hud;
void game_menu(void)
{
    int entry; int hover_entry; int highlighted; int held_flag_saved; int redraw; int held_item_saved; int saved_screen; int previous_entry; int row_height; void *menu_strip; /* STANDIN: menu_strip declared last (it fixes the frame-slot order); exists only to reproduce the original code generation */

    if (g_mouse >= 0x40) {
        g_menu_request = 0;
        return;
    }
    g_level_save_inhibit = 1;
    clock_state_push(0);
    gfx_page_show_back();
    saved_screen = g_ui_screen;
    g_ui_screen = 3;
    gfx_set_draw_page(g_draw_page);
    redraw = 1;
    menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
    while (g_mouse < 0x40) {
        if (redraw) {
            gfx_set_draw_page(g_draw_page);
            highlighted = g_mouse_col / MENU_ROW_HEIGHT;
            for (entry = 0; entry < 8; entry++) {
                gfx_draw_res(highlighted == entry, 0, entry * MENU_ROW_HEIGHT, (int)g_res_base_hud + 0x49, 0);
                text_draw_centred(0x1b, entry * MENU_ROW_HEIGHT, MENU_ROW_HEIGHT, g_menu_entries[entry], 1);
            }
            redraw = 0;
            gfx_page_copy_region(g_draw_page, 0, 0, 0x40, 0x140);
        }
        while (!mouse_poll_buttons() && g_mouse < 0x40) {
            hover_entry = g_mouse_col / MENU_ROW_HEIGHT;
            if (hover_entry == highlighted) continue;
            previous_entry = highlighted;
            highlighted = hover_entry;
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(0, 0, previous_entry * MENU_ROW_HEIGHT, (int)g_res_base_hud + 0x49, 0);
            text_draw_centred(0x1b, previous_entry * MENU_ROW_HEIGHT, MENU_ROW_HEIGHT, g_menu_entries[previous_entry], 1);
            gfx_draw_res(1, 0, hover_entry * MENU_ROW_HEIGHT, (int)g_res_base_hud + 0x49, 0);
            text_draw_centred(0x1b, hover_entry * MENU_ROW_HEIGHT, MENU_ROW_HEIGHT, g_menu_entries[hover_entry], 1);
            gfx_page_copy_region(g_draw_page, 0, previous_entry * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT);
            gfx_page_copy_region(g_draw_page, 0, hover_entry * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT);
        }
        if (!mouse_poll_buttons()) continue;
        row_height = MENU_ROW_HEIGHT; /* STANDIN: the row height as a named local, reused as the divisor, an argument and the product */
        previous_entry = highlighted;
        highlighted = g_mouse_col / row_height;
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(0, 0, previous_entry * MENU_ROW_HEIGHT, (int)g_res_base_hud + 0x49, 0);
        text_draw_centred(0x1b, previous_entry * MENU_ROW_HEIGHT, row_height, g_menu_entries[previous_entry], 1);
        row_height *= highlighted;
        gfx_draw_res(2, 0, row_height, (int)g_res_base_hud + 0x49, 0);
        text_draw_centred(0x1b, row_height, MENU_ROW_HEIGHT, g_menu_entries[highlighted], 1);
        gfx_page_copy_region(g_draw_page, 0, previous_entry * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT);
        gfx_page_copy_region(g_draw_page, 0, row_height, 0x40, MENU_ROW_HEIGHT);
        switch (g_mouse_col / MENU_ROW_HEIGHT) {
        case MENU_REST:
            rest_party();
            while (mouse_poll_buttons()) ;
            break;
        case MENU_PRAY:
            g_spellbook_palette_bright = 0;
            held_item_saved = g_held_item;
            held_flag_saved = g_held_item_flag;
            cursor_set_held_item(-1, 0);
            if (spellbook_screen_priest()) {
                g_frame_recapture = 0;
                view_redraw_screen();
                gfx_set_draw_page(g_draw_page);
                res_sprite_free(menu_strip);
                menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
                pal_load(g_palette, 0, (char *)g_palette_set, "COLORS", 0x100);
                redraw = 1;
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            cursor_set_held_item(held_item_saved, held_flag_saved);
            break;
        case MENU_MEMORIZE:
            g_spellbook_palette_bright = 0;
            held_item_saved = g_held_item;
            held_flag_saved = g_held_item_flag;
            cursor_set_held_item(-1, 0);
            if (spellbook_screen_mage()) {
                g_frame_recapture = 0;
                view_redraw_screen();
                gfx_set_draw_page(g_draw_page);
                res_sprite_free(menu_strip);
                menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
                pal_load(g_palette, 0, (char *)g_palette_set, "COLORS", 0x100);
                redraw = 1;
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            cursor_set_held_item(held_item_saved, held_flag_saved);
            break;
        case MENU_AUTOMAP:
            redraw = 1;
            automap_screen(0);
            break;
        case MENU_LOAD:
            if (save_screen_load() == 1) ui_msg_panel((int)g_restore_failed);
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(menu_strip);
            menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case MENU_SAVE:
            g_level_save_inhibit = 0;
            level_save_work(g_level);
            g_level_save_inhibit = 1;
            if (save_screen_save() == 1) ui_msg_panel((int)g_save_no_space);
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(menu_strip);
            menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case MENU_QUIT:
            if (ui_confirm_dialogue(g_quit_prompt)) {
                game_exit(-1);
                break;
            }
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(menu_strip);
            menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case MENU_OPTIONS:
            options_screen();
            options_save();
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(menu_strip);
            menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        }
    }
    gfx_set_draw_page(g_draw_page);
    gfx_draw_image(0, 0, 0, menu_strip);
    res_sprite_free(menu_strip);
    gfx_page_copy_region(g_draw_page, 0, 0, 0x40, 0x140);
    ui_click_flush();
    g_level_save_inhibit = 0;
    g_menu_request = 0;
    g_ui_screen = saved_screen;
    clock_state_pop();
    g_pause_requested = 0;
}
