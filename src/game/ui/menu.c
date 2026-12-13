/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#if FIX_B1122
extern void rng_draw_seed(unsigned); extern int rng_draw_next(void);   /* FIX_B1122: the drawing generator (src/core/rng.c) */
#endif
#include "c2lib.h"
extern P32T(void) g_ui_saved_strips[10];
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
#include "c2svc.h"
#include "c2save.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2text.h"
#include "c2view.h"
#include "c2world.h"
#include "c2res.h"
#include "resfiles.h"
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
#include <stdio.h>
#include <string.h>
extern int mouse_poll_buttons(void);
extern void gfx_page_show(int), gfx_page_show_back(void);
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131, lane 6.O (docs/gamepad.md 9; include/engpad.h): this module's screens on the game pad - their targets are the
   places their own click acts on, A clicks there, B is their way out (the engine's input layer moves the highlight and
   puts the pointer on it: src/engine/input/events.c). */
#include "engpad.h"
extern int g_pad_present, g_pad_pause;  /* FIX_B1131 (lane 6.K): src/game/world/interact.c */
#define PADM_PUT(o, n, max, id, r, c, h, w, cr, cc, fl) do { if ((n) < (max)) { int *e_ = (o) + EPAD_TINTS * (n); e_[0] = id; e_[1] = r; e_[2] = c; e_[3] = h; e_[4] = w; e_[5] = cr; e_[6] = cc; e_[7] = fl; (n)++; } } while (0)
#include "padui.h"
/* lane 6.S: the visible part of frame `frame` of the HUD's resource `res` drawn at row, col as a target's frame (its whole
   cell when the resource has nothing visible) */
static void padm_extent(int *e, int res, int frame, int row, int col, int h, int w)
{
    int r, c;
    if (!pad_res_extent(gd->res_base_hud + res, 0, frame, &r, &c, &e[3], &e[4])) { r = c = 0; e[3] = h; e[4] = w; }
    e[1] = row + r; e[2] = col + c;
}
/* the menu bar (game_menu): its eight entries, side by side along the top rows (the entry under the pointer is lit by the
   menu itself); B leaves the strip (the pointer below it: the menu closes as when the mouse leaves).  Lane 6.S: the frame is
   the button's picture inside its dark outline - a column left and right, a row above, two below (the outlines of two
   buttons side by side are the gap between them: the highlight lies on the button's own outline, not on its
   neighbour's); the click as before, in the column of 0x40 rows */
static int padm_bar_targets(int *out, int max)
{
    int n = 0, k;
    for (k = 0; k < 8 && n < max; k++) {
        PADM_PUT(out, n, max, k, 0, k * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT, 0x20, k * MENU_ROW_HEIGHT + MENU_ROW_HEIGHT / 2, 0);
        padm_extent(out + EPAD_TINTS * (n - 1), 0x49, 0, 0, k * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT);
        out[EPAD_TINTS * (n - 1) + 1] += 1; out[EPAD_TINTS * (n - 1) + 2] += 1; out[EPAD_TINTS * (n - 1) + 3] -= 3; out[EPAD_TINTS * (n - 1) + 4] -= 2;
    }
    return n;
}
static const struct epad_screen padm_bar = { .kind = EPAD_CLICKS, .list = 2, .back = EPAD_BACK_AWAY, .back_row = 0x80, .back_col = 0xa0, .start_back = 1, .grid_row = -1, .targets = padm_bar_targets };
/* the options screen (options_screen): one row per option (the pad's eleventh while a pad is connected), the click in its
   check box, or on a slider at the handle - dragged along the slider while A is held (the screen's own drag).  Lane 6.S: the
   frames are what is seen - the check box's picture, the slider's whole framed track and its shadow row (options_draw_background); the
   handle's way along it (the drag's columns) is padm_opt_drag's */
static int padm_opt_targets(int *out, int max)
{
    int n = 0, k, row, rows = 10 + (g_pad_present != 0);
    unsigned char box;
    for (k = 0; k < rows; k++) {
        row = 0xf + k * 30;
        switch (k) {
        case OPT_CLICK_SPEED: PADM_PUT(out, n, max, k, row, 0x78, 0x19, 0x8a, row + 12, 0x90 + g_opt_double_click_speed * 10 + 5, EPAD_T_DRAG | EPAD_T_STEP(10)); break;
        case OPT_DISTANCING: PADM_PUT(out, n, max, k, row, 0x78, 0x19, 0xb0, row + 12, 0x90 + g_opt_distancing, EPAD_T_DRAG | EPAD_T_STEP(8)); break;
        case OPT_PALETTE: PADM_PUT(out, n, max, k, row, 0x78, 0x19, 0xbb, row + 12, 0x90 + g_opt_palette_intensity * 10 + 5, EPAD_T_DRAG | EPAD_T_STEP(10)); break;
        default:
            box = k == OPT_FLOORS ? g_opt_floors : k == OPT_CEILING ? g_opt_ceiling : k == OPT_SKY ? g_opt_sky : k == OPT_SPRITE_DITHER ? g_opt_sprite_dither
                : k == OPT_SOUND ? g_opt_sound : k == OPT_MUSIC ? g_opt_music : k == OPT_STEP_MOVEMENT ? g_opt_step_movement : (unsigned char)g_pad_pause;
            PADM_PUT(out, n, max, k, row, 0x78, 25, 0x30, row + 12, 0x88, 0);
            if (n && out[EPAD_TINTS * (n - 1)] == k) padm_extent(out + EPAD_TINTS * (n - 1), 0x40, (box != 0) + 2, row, 0x78, 25, 0x30);
            break;
        }
    }
    return n;
}
/* lane 6.S: a slider's handle way (the columns its click took before: the click speed's and the palette's values * 10 from
   0x8b, the distancing's from 0x90) */
static void padm_opt_drag(int id, int *lo, int *hi)
{
    if (id == OPT_CLICK_SPEED) { *lo = 0x8b; *hi = 0x8b + 9 * 10 + 11 - 1; }
    else if (id == OPT_DISTANCING) { *lo = 0x90; *hi = 0x90 + 0x81 - 1; }
    else if (id == OPT_PALETTE) { *lo = 0x8b; *hi = 0x8b + 14 * 10 + 11 - 1; }
}
static const struct epad_screen padm_opt = { .kind = EPAD_CLICKS, .list = 1, .back = EPAD_BACK_RIGHT, .start_back = 1, .drag_step = 10, .grid_row = -1, .targets = padm_opt_targets, .drag = padm_opt_drag };
/* the two buttons of a confirmation (ui_confirm_dialogue): the lower one (1: yes) first, B the upper one (0: no); lane
   6.S: the frames are the buttons' pictures */
static int padm_yes_no_targets(int *out, int max)
{
    int n = 0;
    PADM_PUT(out, n, max, 0, 0xc8, 0x60, 0x18, 0x30, 0xd4, 0x78, 0);
    if (n == 1) padm_extent(out, 0x63, 0, 0xc8, 0x60, 0x18, 0x30);
    PADM_PUT(out, n, max, 1, 0xc8, 0xb0, 0x18, 0x30, 0xd4, 0xc8, 0);
    if (n == 2) padm_extent(out + EPAD_TINTS, 0x63, 2, 0xc8, 0xb0, 0x18, 0x30);
    return n;
}
static const struct epad_screen padm_yes_no = { .kind = EPAD_CLICKS, .back = EPAD_BACK_TARGET, .back_id = 0, .start_id = 1, .grid_row = -1, .targets = padm_yes_no_targets };
#endif
/* @fragment CODE2:m13a78:3 */

/* Shows a stone-framed message box with two centred lines and waits until the mouse button or a key is pressed
   and released; the page then shows the game screen again (with the held item). */
void ui_msg_box_wait(char *line1, char *line2)
{
    struct eng_event ev;
    gfx_set_draw_page(g_draw_page);
    ui_draw_stone_frame(g_draw_page, 0x50, 0x50, 0xf0, 0xa0);
    text_draw_centred(0xc4, 0x50, 0xa0, line1, 1);
    text_draw_centred(0xce, 0x50, 0xa0, line2, 1);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    while (mouse_poll_buttons());
    while (!mouse_poll_buttons() && !eng_next_event(&ev, ENG_EVENT_PEEK));
    while (mouse_poll_buttons() || eng_next_event(&ev, ENG_EVENT_PEEK));
    gfx_page_show_with_item(g_draw_page, pnt->cursor.held_item, pnt->cursor.held_identified);
    g_draw_page ^= 1;
}
/* @modular CODE2 */
/* @fragment CODE2:m13a78:6 */

/* Called while the mouse is at the screen edge on a spell screen: once (flag g_spellbook_palette_bright), loads the
   full-brightness palette palette_res, redraws the background picture picture_res and shows it. */
extern unsigned char g_spellbook_palette_bright;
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

/* Counterpart of spellbook_palette_peek: when the full-brightness palette is showing, reloads palette palette_res
   darkened to 6/8 for the entries 0-0xeb (the spell screen is normally shown dimmed), shows it and redraws the
   page with the held item. */
void spellbook_palette_dim(int palette_res)
{
    unsigned char black[3] = { 0, 0, 0 };
    if (g_spellbook_palette_bright) {
        g_spellbook_palette_bright = 0;
        pal_load(g_palette, 0, palette_res, "COLORS", 0x100);
        pal_blend_toward(g_palette, 0, 0xec, 6, 3, black);
        gfx_set_palette(g_palette);
        gfx_page_show_with_item(g_draw_page, pnt->cursor.held_item, pnt->cursor.held_identified);
        g_draw_page ^= 1;
    }
}
/* @modular CODE2 */
/* @fragment CODE2:m13a78:8 */

/* Writes the 14 option bytes (g_opt_double_click_speed onwards) to GAME.OPT, replacing the file (res_options_write);
   shows an error message box (g_options_save_failed) when the file cannot be reopened for writing. */
extern P32T(char) g_game_opt_name; extern P32T(char) g_options_save_failed; extern unsigned char g_opt_double_click_speed;
void options_save(void)
{
    if (res_options_write(P32_GET(g_game_opt_name), &g_opt_double_click_speed) == -1) ui_msgbox(P32_GET(g_options_save_failed), 0x36);
}

/* Reads the 14 option bytes from GAME.OPT (if the file exists; res_options_read) and applies them: the palette intensity (copied to
   g_cfg->brightness; the palette is reloaded and installed), sound effects on / off and music on / off.  Does nothing
   when the file does not exist (the defaults stay). */
extern void snd_sfx_set_enabled(unsigned char), snd_music_set_enabled(int);
extern unsigned char g_opt_sound, g_opt_music, g_opt_palette_intensity; extern int g_palette_set;
void options_load(void)
{
    if (res_options_read(P32_GET(g_game_opt_name), &g_opt_double_click_speed)) {
        P32_GET(g_cfg)->brightness = g_opt_palette_intensity;
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
        snd_sfx_set_enabled(g_opt_sound);
        snd_music_set_enabled(g_opt_music);
    }
}

/* Draws the ten option columns of the options screen (spaced 30 pixels apart; each has its label at the top and a
   control below) on the draw page: a slider handle for the double-click speed, distancing and palette intensity
   (handle offset = value * 10, value and value * 10 respectively) and an on / off check box (picture 2 or 3 of the
   resource) for the others. */
extern unsigned char g_opt_floors, g_opt_ceiling, g_opt_sky, g_opt_sprite_dither, g_opt_distancing, g_opt_step_movement;
#if FIX_B1131 && !defined(__WATCOMC__)
extern int g_pad_present, g_pad_pause;  /* FIX_B1131 (lane 6.K): src/game/world/interact.c */
#endif
void options_draw(void)
{
    int row, label_pos, handle_pos;
    gfx_set_draw_page(g_draw_page);
    row = 0; label_pos = 0x17; handle_pos = 0xf;
    do {
        text_draw_at(label_pos, 0xf, P32_GET(g_option_labels[row]), 1);
        switch (row) {
        case OPT_CLICK_SPEED: gfx_draw_res(0, handle_pos, g_opt_double_click_speed * 10 + 0x78, gd->res_base_hud + 0x40, 0); break;
        case OPT_FLOORS: gfx_draw_res(g_opt_floors + 2, handle_pos, 0x78, gd->res_base_hud + 0x40, 0); break;
        case OPT_CEILING: gfx_draw_res(g_opt_ceiling + 2, handle_pos, 0x78, gd->res_base_hud + 0x40, 0); break;
        case OPT_SKY: gfx_draw_res(g_opt_sky + 2, handle_pos, 0x78, gd->res_base_hud + 0x40, 0); break;
        case OPT_SPRITE_DITHER: gfx_draw_res(g_opt_sprite_dither + 2, handle_pos, 0x78, gd->res_base_hud + 0x40, 0); break;
        case OPT_DISTANCING: gfx_draw_res(0, handle_pos, g_opt_distancing + 0x78, gd->res_base_hud + 0x40, 0); break;
        case OPT_SOUND: gfx_draw_res(g_opt_sound + 2, handle_pos, 0x78, gd->res_base_hud + 0x40, 0); break;
        case OPT_MUSIC: gfx_draw_res(g_opt_music + 2, handle_pos, 0x78, gd->res_base_hud + 0x40, 0); break;
        case OPT_PALETTE: gfx_draw_res(0, handle_pos, g_opt_palette_intensity * 10 + 0x78, gd->res_base_hud + 0x40, 0); break;
        case OPT_STEP_MOVEMENT: gfx_draw_res(g_opt_step_movement + 2, handle_pos, 0x78, gd->res_base_hud + 0x40, 0); break;
        }
        label_pos += 30; row++; handle_pos += 30;
    } while (row < 10);
#if FIX_B1131 && !defined(__WATCOMC__)
    /* FIX_B1131 (lane 6.K; docs/gamepad.md 5, 9): with a game pad connected, an eleventh option below the ten - the world
       stops while a pad wheel or chooser is open (src/game/world/interact.c g_pad_pause; RAVENLOFT.INI pad-pause) */
    if (g_pad_present) {
        text_draw_at(label_pos, 0xf, "Pad Wheels Pause", 1);
        gfx_draw_res(g_pad_pause + 2, handle_pos, 0x78, gd->res_base_hud + 0x40, 0);
    }
#endif
}

/* Draws the options screen background: a field of random stone tiles with a random stone border and corner
   pieces, the three framed slider tracks with their MIN / MAX captions, grabs the strip behind each of the ten
   option columns (g_ui_saved_strips, restored while a handle is dragged), draws the options (options_draw) and
   shows the page.  NOTE: the tile drawing calls take (x, y) but the first loop variable named y runs over the
   400 pixel width and x over the 320 pixel height. */
#include "world.h"
extern P32T(char) g_min; extern P32T(char) g_max;
void options_draw_background(void)
{
    int x, y, row;
    gfx_set_draw_page(g_draw_page);
#if FIX_B1122
    /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator */
    for (y = 0; y < 400; y += 0x10)
        for (x = 0; x < 0x140; x += 8)
            gfx_draw_res((unsigned)rng_draw_next() * 4 >> 15, y, x, gd->res_base_hud + 0x35, 0);
    for (x = 8; x < 0x138; x += 8) {
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 9, 0, x, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 5, 0x180, x, gd->res_base_hud + 0x35, 0);
    }
    for (y = 0x10; y < 0x180; y += 0x10) {
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 0xc, y, 0, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 0xe, y, 0x138, gd->res_base_hud + 0x35, 0);
#else
    for (y = 0; y < 400; y += 0x10)
        for (x = 0; x < 0x140; x += 8)
            gfx_draw_res((unsigned)rng_next() * 4 >> 15, y, x, gd->res_base_hud + 0x35, 0);
    for (x = 8; x < 0x138; x += 8) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 9, 0, x, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 5, 0x180, x, gd->res_base_hud + 0x35, 0);
    }
    for (y = 0x10; y < 0x180; y += 0x10) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xc, y, 0, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xe, y, 0x138, gd->res_base_hud + 0x35, 0);
#endif
    }
    gfx_draw_res(8, 0, 0, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0, 0x138, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0x180, 0, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0x180, 0x138, gd->res_base_hud + 0x35, 0);
    gfx_draw_frame(0xf, 0x78, 0x18, 0x89, 0x3d);
    gfx_draw_frame(0xa5, 0x78, 0x18, 0xaf, 0x3d);
    gfx_draw_frame(0xff, 0x78, 0x18, 0xbb, 0x3d);
    text_draw_at(0x17, 0x7c, P32_GET(g_min), 1);
    text_draw_at(0xad, 0x7c, P32_GET(g_min), 1);
    text_draw_at(0x107, 0x7c, P32_GET(g_min), 1);
    text_draw_right(0x17, 0xfc, P32_GET(g_max), 1);
    text_draw_right(0xad, 0x122, P32_GET(g_max), 1);
    text_draw_right(0x107, 0x12d, P32_GET(g_max), 1);
    for (row = 0, x = 0xf; row < 10; row++, x += 0x1e)
        P32_SET(g_ui_saved_strips[row], gfx_grab_sprite(x, 0x78, 0x19, 0xc8, 0xff));
    options_draw();
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
}

/* Drags the double-click speed slider while the mouse button is held: the value 0..9 follows the mouse position
   (y - 0x90) / 10; each change is stored in g_opt_double_click_speed and the handle redrawn over the saved strip. */
void options_drag_click_speed(void)
{
    int value;
    while (mouse_poll_buttons()) {
        value = (pnt->mouse.y - 0x90) / 10;
        if (value < 0) value = 0;
        if (value > 9) value = 9;
        if (value == g_opt_double_click_speed) continue;
        g_opt_double_click_speed = value;
        value *= 10;
        gfx_set_draw_page(g_draw_page);
        gfx_image_blit(0, 0xf, 0x78, P32_GET(g_ui_saved_strips[OPT_CLICK_SPEED]));
        gfx_draw_res(1, 0xf, value + 0x78, gd->res_base_hud + 0x40, 0);
        gfx_page_copy_region(g_draw_page, 0xf, 0x78, 0x19, 0xc8);
    }
}

/* Drags the palette intensity slider (value 0..14, from (y - 0x90) / 10) while the mouse button is held: each change
   is stored in g_opt_palette_intensity and g_cfg->brightness, the handle is redrawn and the palette reloaded and installed. */
void options_drag_palette(void)
{
    int value;
    while (mouse_poll_buttons()) {
        value = (pnt->mouse.y - 0x90) / 10;
        if (value < 0) value = 0;
        if (value > 14) value = 14;
        if (value == g_opt_palette_intensity) continue;
        g_opt_palette_intensity = value;
        gfx_set_draw_page(g_draw_page);
        gfx_image_blit(0, 0xff, 0x78, P32_GET(g_ui_saved_strips[OPT_PALETTE]));
        gfx_draw_res(1, 0xff, value * 10 + 0x78, gd->res_base_hud + 0x40, 0);
        gfx_page_copy_region(g_draw_page, 0xff, 0x78, 0x19, 0xc8);
        P32_GET(g_cfg)->brightness = g_opt_palette_intensity;
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
    }
}

/* Drags the distancing slider (0..0x80) while the mouse button is held, then recomputes the depth-shading limit
   g_view_fog_limit from the level header's fog range and the chosen value:
   limit = 0x80 - ((0x80 - fog_range) * distancing + 0x40) / 128. */
#include "world.h"
#include "c2scrn.h"
extern unsigned char g_view_fog_limit;
void options_drag_distancing(void)
{
    int value;
    while (mouse_poll_buttons()) {
        value = pnt->mouse.y - 0x90;
        if (value < 0) value = 0;
        if (value > 0x80) value = 0x80;
        if (value != g_opt_distancing) {
            g_opt_distancing = value;
            gfx_set_draw_page(g_draw_page);
            gfx_image_blit(0, 0xa5, 0x78, P32_GET(g_ui_saved_strips[OPT_DISTANCING]));
            gfx_draw_res(1, 0xa5, value + 0x78, gd->res_base_hud + 0x40, 0);
            gfx_page_copy_region(g_draw_page, 0xa5, 0x78, 0x19, 0xc8);
        }
    }
    g_view_fog_limit = view_fog_limit_for(gd->level_header.fog_range, g_opt_distancing);   /* the rule (src/game/level/fog.c, lane 4.U4) */
}

/* The options screen: draws it, then repeatedly waits for a mouse click and handles the option column under the
   mouse (click speed, distancing and palette intensity are dragged sliders; the others are toggled when the
   click lies in the check box part, y < 0xa8; sound and music apply at once and switching the music on restarts
   the level music; step movement is toggled by interact_toggle_step_mode) and redraws, until the right mouse
   button is pressed.  Frees the saved handle strips on exit.
   NOTE (original behaviour): only the first nine of the ten saved strips are freed (the loop stops at 9). */
#include "world.h"
void options_screen(void)
{
    int mouse_y, mouse_x, strip;
    options_draw_background();
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_PUSH(&padm_opt);               /* lane 6.O: the options on the pad */
#endif
    for (;;) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if (pnt->mouse.buttons & 2) break;
        mouse_y = pnt->mouse.y;
        mouse_x = pnt->mouse.x;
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
                if (g_opt_music) snd_music_play_fade(gd->level_header.music, 1, 0x9c4);
            }
            break;
        case OPT_PALETTE: options_drag_palette(); break;
        case OPT_STEP_MOVEMENT: if (mouse_y < 0xa8) interact_toggle_step_mode(); break;
#if FIX_B1131 && !defined(__WATCOMC__)
        case OPT_STEP_MOVEMENT + 1: if (g_pad_present && mouse_y < 0xa8) g_pad_pause ^= 1; break;   /* FIX_B1131 (lane 6.K) */
#endif
        }
        options_draw();
        gfx_page_show(g_draw_page);
        gfx_page_show_back();
        g_draw_page ^= 1;
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    for (strip = 0; strip < 9; strip++) res_sprite_free(P32_GET(g_ui_saved_strips[strip]));
}
/* @modular CODE2 */
/* @fragment CODE2:m13a78:10 */

/* Two-button confirmation dialogue: draws a stone frame (random tiles) with the text `msg` and two buttons (button
   picture frames 0/1 and 2/3 of the resource at hud + 0x63; presumably NO above and YES below), shows it and
   waits for a click on one of them (the button is drawn pressed).  Returns 1 for the lower button, 0 for the upper
   one; clicks elsewhere are ignored. */
int ui_confirm_dialogue(char *msg)
{
    int x, y;
    gfx_set_draw_page(g_draw_page);
#if FIX_B1122
    /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator */
    for (x = 0xa0; x < 0xf0; x += 0x10)
        for (y = 0x20; y < 0x120; y += 8)
            gfx_draw_res((unsigned)rng_draw_next() * 4 >> 15, x, y, gd->res_base_hud + 0x35, 0);
    for (y = 0x20; y < 0x118; y += 8) {
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 9, 0xa0, y, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 5, 0xe0, y, gd->res_base_hud + 0x35, 0);
    }
    for (x = 0xb0; x < 0xe0; x += 0x10) {
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 0xc, x, 0x20, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 0xe, x, 0x118, gd->res_base_hud + 0x35, 0);
#else
    for (x = 0xa0; x < 0xf0; x += 0x10)
        for (y = 0x20; y < 0x120; y += 8)
            gfx_draw_res((unsigned)rng_next() * 4 >> 15, x, y, gd->res_base_hud + 0x35, 0);
    for (y = 0x20; y < 0x118; y += 8) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 9, 0xa0, y, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 5, 0xe0, y, gd->res_base_hud + 0x35, 0);
    }
    for (x = 0xb0; x < 0xe0; x += 0x10) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xc, x, 0x20, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xe, x, 0x118, gd->res_base_hud + 0x35, 0);
#endif
    }
    gfx_draw_res(8, 0xa0, 0x20, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0xa0, 0x118, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0xe0, 0x20, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0xe0, 0x118, gd->res_base_hud + 0x35, 0);
    text_draw_centred(0xaa, 0x20, 0x100, msg, 1);
    gfx_draw_res(0, 0xc8, 0x60, gd->res_base_hud + 0x63, 0);
    gfx_draw_res(2, 0xc8, 0xb0, gd->res_base_hud + 0x63, 0);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_PUSH(&padm_yes_no);            /* lane 6.O: A the highlighted button (yes first), B no */
#endif
    for (;;) {
        while (mouse_poll_buttons());
        while (!mouse_poll_buttons());
        if (pnt->mouse.x < 0xc8 || pnt->mouse.x > 0xe0) continue;
        if (pnt->mouse.y >= 0x60 && pnt->mouse.y < 0x90) {
            gfx_draw_res(1, 0xc8, 0x60, gd->res_base_hud + 0x63, 0);
            gfx_page_show(g_draw_page);
            g_draw_page ^= 1;
            gfx_set_draw_page(g_draw_page);
#if FIX_B1131 && !defined(__WATCOMC__)
            EPAD_POP();
#endif
            return 0;
        }
        if (pnt->mouse.y >= 0xb0 && pnt->mouse.y < 0xe0) {
            gfx_draw_res(3, 0xc8, 0xb0, gd->res_base_hud + 0x63, 0);
            gfx_page_show(g_draw_page);
            g_draw_page ^= 1;
            gfx_set_draw_page(g_draw_page);
#if FIX_B1131 && !defined(__WATCOMC__)
            EPAD_POP();
#endif
            return 1;
        }
    }
}

/* Shows the message text `text` in a small stone-framed panel, wrapped to the
   panel width, and flips the pages.  Used for the save / load failure messages. */
void ui_msg_panel(char *text)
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


extern short g_menu_request; extern unsigned char g_level_save_inhibit, g_frame_recapture;
extern P32T(char) g_restore_failed; extern P32T(char) g_save_no_space; extern P32T(char) g_quit_prompt;
void game_menu(void)
{
    int entry, hover_entry, highlighted, previous_entry, redraw, saved_screen, held_item_saved, held_flag_saved;
    void *menu_strip;

    if (pnt->mouse.x >= 0x40) {
        g_menu_request = 0;
        return;
    }
    g_level_save_inhibit = 1;
    clock_state_push(0);
    gfx_page_show_back();
    saved_screen = g_ui_screen;
    g_ui_screen = 3;
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_PUSH(&padm_bar);               /* lane 6.O: the menu bar on the pad (Start opened it: src/game/world/interact.c) */
#endif
    gfx_set_draw_page(g_draw_page);
    redraw = 1;
    menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
    while (pnt->mouse.x < 0x40) {
        if (redraw) {
            gfx_set_draw_page(g_draw_page);
            highlighted = pnt->mouse.y / MENU_ROW_HEIGHT;
            for (entry = 0; entry < 8; entry++) {
                gfx_draw_res(highlighted == entry, 0, entry * MENU_ROW_HEIGHT, gd->res_base_hud + 0x49, 0);
                text_draw_centred(0x1b, entry * MENU_ROW_HEIGHT, MENU_ROW_HEIGHT, P32_GET(g_menu_entries[entry]), 1);
            }
            redraw = 0;
            gfx_page_copy_region(g_draw_page, 0, 0, 0x40, 0x140);
        }
        while (!mouse_poll_buttons() && pnt->mouse.x < 0x40) {
            hover_entry = pnt->mouse.y / MENU_ROW_HEIGHT;
            if (hover_entry == highlighted) continue;
            previous_entry = highlighted;
            highlighted = hover_entry;
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(0, 0, previous_entry * MENU_ROW_HEIGHT, gd->res_base_hud + 0x49, 0);
            text_draw_centred(0x1b, previous_entry * MENU_ROW_HEIGHT, MENU_ROW_HEIGHT, P32_GET(g_menu_entries[previous_entry]), 1);
            gfx_draw_res(1, 0, hover_entry * MENU_ROW_HEIGHT, gd->res_base_hud + 0x49, 0);
            text_draw_centred(0x1b, hover_entry * MENU_ROW_HEIGHT, MENU_ROW_HEIGHT, P32_GET(g_menu_entries[hover_entry]), 1);
            gfx_page_copy_region(g_draw_page, 0, previous_entry * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT);
            gfx_page_copy_region(g_draw_page, 0, hover_entry * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT);
        }
        if (!mouse_poll_buttons()) continue;
        previous_entry = highlighted;
        highlighted = pnt->mouse.y / MENU_ROW_HEIGHT;
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(0, 0, previous_entry * MENU_ROW_HEIGHT, gd->res_base_hud + 0x49, 0);
        text_draw_centred(0x1b, previous_entry * MENU_ROW_HEIGHT, MENU_ROW_HEIGHT, P32_GET(g_menu_entries[previous_entry]), 1);
        gfx_draw_res(2, 0, highlighted * MENU_ROW_HEIGHT, gd->res_base_hud + 0x49, 0);
        text_draw_centred(0x1b, highlighted * MENU_ROW_HEIGHT, MENU_ROW_HEIGHT, P32_GET(g_menu_entries[highlighted]), 1);
        gfx_page_copy_region(g_draw_page, 0, previous_entry * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT);
        gfx_page_copy_region(g_draw_page, 0, highlighted * MENU_ROW_HEIGHT, 0x40, MENU_ROW_HEIGHT);
        switch (pnt->mouse.y / MENU_ROW_HEIGHT) {
        case MENU_REST:
            rest_party();
            while (mouse_poll_buttons()) ;
            break;
        case MENU_PRAY:
            g_spellbook_palette_bright = 0;
            held_item_saved = pnt->cursor.held_item;
            held_flag_saved = pnt->cursor.held_identified;
            cursor_set_held_item(-1, 0);
            if (spellbook_screen_priest()) {
                g_frame_recapture = 0;
                view_redraw_screen();
                gfx_set_draw_page(g_draw_page);
                res_sprite_free(menu_strip);
                menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
                pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
                redraw = 1;
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            cursor_set_held_item(held_item_saved, held_flag_saved);
            break;
        case MENU_MEMORIZE:
            g_spellbook_palette_bright = 0;
            held_item_saved = pnt->cursor.held_item;
            held_flag_saved = pnt->cursor.held_identified;
            cursor_set_held_item(-1, 0);
            if (spellbook_screen_mage()) {
                g_frame_recapture = 0;
                view_redraw_screen();
                gfx_set_draw_page(g_draw_page);
                res_sprite_free(menu_strip);
                menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
                pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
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
            if (save_screen_load() == 1) ui_msg_panel(P32_GET(g_restore_failed));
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
            if (save_screen_save() == 1) ui_msg_panel(P32_GET(g_save_no_space));
            view_redraw_screen();
            gfx_set_draw_page(g_draw_page);
            res_sprite_free(menu_strip);
            menu_strip = gfx_grab_sprite(0, 0, 0x40, 0x140, 0xff);
            redraw = 1;
            break;
        case MENU_QUIT:
            if (ui_confirm_dialogue(P32_GET(g_quit_prompt))) {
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
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    ui_click_flush();
    g_level_save_inhibit = 0;
    g_menu_request = 0;
    g_ui_screen = saved_screen;
    clock_state_pop();
    g_pause_requested = 0;
}
