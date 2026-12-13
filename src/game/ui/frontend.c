/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#if FIX_B1122
extern void rng_draw_seed(unsigned); extern int rng_draw_next(void); extern unsigned short rng_draw_seed_from_ticks(unsigned short);   /* FIX_B1122: the drawing generator (src/core/rng.c) */
#endif
/* @fragment CODE2:m28d90:2 */
#include "c2cine.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2menu.h"
#include "c2svc.h"
#include "c2res.h"
#include "c2save.h"
#include "c2snd.h"
#include "c2text.h"
/* Front end of the game program: the copy-protection word check from the manual, the intro sequence with its
   title cards, the animated title screen and the title menu (intro, load a game, create characters, quit).
   Entry point: front_intro_and_title (called once at start-up); front_manual_word_check is called elsewhere
   before a new game. */
/* sizes of the title screen and the palette, key codes, resource numbers (offsets from g_res_base_hud) */
#define SCREEN_WIDTH 0x190
#define SCREEN_HEIGHT 0x140
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "c2lib.h"
#include "rescodes.h"
#define RES_PANEL_TILES 0x35            /* tiles of the stone panel of the manual check */
#define RES_INTRO_CARD0 0x4f            /* the three title cards of the intro: +0, +1, +2 */
#define RES_TITLE_BACKGROUND 0x52       /* title screen background (also the last card of the intro) */
#define RES_TITLE_LOGO0 0x53            /* the four moving pieces of the title: 0x53 .. 0x56 */
#define RES_TITLE_MENU_PANEL 0x55       /* the menu panel (piece 2 of the logo) */
#define RES_TITLE_MENU_HILITE0 0x57     /* highlighted menu entry n: +n */
#define RES_TITLE_ANIMATION 0x7e        /* first of the 82 frames of the title animation */
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131, lane 6.O (docs/gamepad.md 9; include/engpad.h): the front end on the game pad - the intro's cards and films
   skipped by B or Start (their Esc), the title menu's four entries as targets (the entry under the pointer is lit by the
   menu itself; A runs it), the manual's word typed on the letter grid. */
#include "engpad.h"
#include "padui.h"
/* lane 6.S: the frame is the entry's lit picture as the menu draws it (RES_TITLE_MENU_HILITE0 + n at the entry's row and
   column: its visible part); the click as before - the entry's rows, the middle of the screen (the menu takes the row
   alone) */
static int padf_title_targets(int *out, int max)
{
    static int ext[4][4], known[4];         /* the pictures' visible parts (res_get once: they do not change) */
    int n, *e, top;
    for (n = 0; n < 4 && n < max; n++) {
        e = out + EPAD_TINTS * n; top = g_title_menu_items[n].x;
        e[0] = n; e[1] = top; e[2] = g_title_menu_items[n].y; e[3] = g_title_menu_items[n].right_edge - top + 1;
        e[4] = 0x140 - 2 * g_title_menu_items[n].y; e[5] = (top + g_title_menu_items[n].right_edge) / 2; e[6] = 0xa0; e[7] = 0;
        if (!known[n]) known[n] = 1 + pad_res_extent(gd->res_base_hud + RES_TITLE_MENU_HILITE0 + n, 0, 0, &ext[n][0], &ext[n][1], &ext[n][2], &ext[n][3]);
        if (known[n] == 2) { e[1] = top + ext[n][0]; e[2] = g_title_menu_items[n].y + ext[n][1]; e[3] = ext[n][2]; e[4] = ext[n][3]; }
    }
    return n;
}
static const struct epad_screen padf_title = { .kind = EPAD_CLICKS, .back = EPAD_BACK_NONE, .grid_row = -1, .targets = padf_title_targets };
static const struct epad_screen padf_skip = { .kind = EPAD_KEYS, .b_scan = SCAN_ESC, .start_back = 1, .grid_row = -1 };
static const struct epad_screen padf_word = { .kind = EPAD_TEXT, .grid_row = 0x100 };
#endif
/* Copy protection: the manual word check, done once per game (the config flag "asked" is set on the way in).
   Clears the screen, draws a stone panel of random tiles down the middle of the screen, then asks up to three
   times for a word from the manual: a random question of g_manual_quiz is shown as "On page N, under the
   heading H, enter the Nth word:", the first letter of the answer is already typed in, the player edits the line
   (Backspace, any printable character, at most 29 characters) and ends it with Enter.  A right answer
   returns (after fading the palette out); three wrong answers leave the game (code -1). */
#include <string.h>
#include <stdio.h>
#include <ctype.h>
/* one question of the manual check: manual page, heading, which word, and the word wanted */
/* the start of the configuration block (g_cfg): the flag at +0x72 says the check / intro has been done */
#include "records.h"

void front_manual_word_check(void)
{
    struct eng_event ev;
    char typed[30]; int attempts, quiz_index; void *panel_sprite; int x, y, palette_loaded, redraw, key;
    if (P32_GET(g_cfg)->intro_done == 1) return;
    P32_GET(g_cfg)->intro_done = 1;
#if FIX_B1122
    /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator (the panel and the manual question: no game state) */
    rng_draw_seed_from_ticks(clock_boot_ticks());
#else
    rng_seed_from_ticks(clock_boot_ticks());
#endif
    cursor_hide();
    gfx_clear_both_pages();
    cursor_show();
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    gfx_rect_fill(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
#if FIX_B1122
    for (x = 0xa0; x < 0xf0; x += 0x10)
        for (y = 0; y < SCREEN_HEIGHT; y += 8) gfx_draw_res((unsigned)rng_draw_next() * 4 >> 15, x, y, gd->res_base_hud + RES_PANEL_TILES, 0);
    for (y = 0; y < SCREEN_HEIGHT; y += 8) {
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 9, 0xa0, y, gd->res_base_hud + RES_PANEL_TILES, 0);
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 5, 0xe0, y, gd->res_base_hud + RES_PANEL_TILES, 0);
    }
    for (x = 0xb0; x < 0xe0; x += 0x10) {
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 0xc, x, 0, gd->res_base_hud + RES_PANEL_TILES, 0);
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 0xe, x, 0x138, gd->res_base_hud + RES_PANEL_TILES, 0);
    }
#else
    for (x = 0xa0; x < 0xf0; x += 0x10)
        for (y = 0; y < SCREEN_HEIGHT; y += 8) gfx_draw_res((unsigned)rng_next() * 4 >> 15, x, y, gd->res_base_hud + RES_PANEL_TILES, 0);
    for (y = 0; y < SCREEN_HEIGHT; y += 8) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 9, 0xa0, y, gd->res_base_hud + RES_PANEL_TILES, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 5, 0xe0, y, gd->res_base_hud + RES_PANEL_TILES, 0);
    }
    for (x = 0xb0; x < 0xe0; x += 0x10) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xc, x, 0, gd->res_base_hud + RES_PANEL_TILES, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xe, x, 0x138, gd->res_base_hud + RES_PANEL_TILES, 0);
    }
#endif
    gfx_draw_res(8, 0xa0, 0, gd->res_base_hud + RES_PANEL_TILES, 0);
    gfx_draw_res(0xb, 0xa0, 0x138, gd->res_base_hud + RES_PANEL_TILES, 0);
    gfx_draw_res(4, 0xe0, 0, gd->res_base_hud + RES_PANEL_TILES, 0);
    gfx_draw_res(7, 0xe0, 0x138, gd->res_base_hud + RES_PANEL_TILES, 0);
    panel_sprite = gfx_grab_sprite(0xa0, 0, 0x50, 0x140, 0xff);
    palette_loaded = 0;
    attempts = 0;
    do {
#if FIX_B1122
        quiz_index = (unsigned)rng_draw_next() * 0x33 >> 15;
#else
        quiz_index = (unsigned)rng_next() * 0x33 >> 15;
#endif
        memset(typed, 0, sizeof(typed));
        sprintf(g_text_buf, "On page %d, under the heading \"%s\", enter the %s word:", g_manual_quiz[quiz_index].page, P32_GET(g_manual_quiz[quiz_index].heading), P32_GET(g_manual_quiz[quiz_index].ordinal));
        redraw = 1;
        typed[0] = *P32_GET(g_manual_quiz[quiz_index].answer);
#if FIX_B1131 && !defined(__WATCOMC__)
        EPAD_PUSH(&padf_word);          /* lane 6.O: the word on the letter grid */
#endif
        do {
            if (redraw) {
                if (!palette_loaded) {
                    pal_load(g_palette, 0, 0, "COLORS", 0x100);
                    pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
                    palette_loaded = 1;
                }
                gfx_set_draw_page(g_draw_page);
                gfx_image_blit(0, 0xa0, 0, panel_sprite);
                text_draw_centred(0xaa, 0, 0x140, g_text_buf, 1);
                text_draw_centred(0xbe, 0, 0x140, typed, 1);
                text_draw_char(0x7c, 1);
                gfx_page_copy_region(g_draw_page, 0xa0, 0, 0x50, 0x140);
                redraw = 0;
            }
            eng_next_event(&ev, ENG_EVENT_WAIT);
            key = ev.code;
            if (key != KEY_ENTER) {
                if (key == KEY_BACKSPACE) {
                    if (strlen(typed) > 0) {
                        redraw = 1;
                        typed[strlen(typed) - 1] = 0;
                    }
                } else if (strlen(typed) < 0x1d) {
                    if (isspace(key) || isalnum(key) || ispunct(key)) {
                        redraw = 1;
                        typed[strlen(typed)] = key;
                    }
                }
            }
        } while (key != KEY_ENTER);
#if FIX_B1131 && !defined(__WATCOMC__)
        EPAD_POP();
#endif
        if (!strcmp(typed, P32_GET(g_manual_quiz[quiz_index].answer))) break;
        attempts++;
    } while (attempts < 3);
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    if (attempts == 3) game_exit(-1);
}

/* Slide the four pieces of the title logo from their start positions (g_title_logo_start, off screen) to their end
   positions in 14 steps, one page flip per step: the background is drawn, then each piece at start + dir *
   (distance * step / 14, rounded) with dir = +-1 on the axis it moves along. */
#include <stdlib.h>

void front_animate_title_logo(void)
{
    int step, logo, distance_x, distance_y, offset_x, offset_y;
    for (step = 1; step < 15; step++) {
        gfx_set_draw_page(g_draw_page);
        for (logo = 0; logo < 4; logo++) {
            distance_x = abs(g_title_logo_start[logo].x - g_title_logo_end[logo].x);
            distance_y = abs(g_title_logo_start[logo].y - g_title_logo_end[logo].y);
            offset_x = g_title_logo_dir[logo].x * ((distance_x * step + 7) / 14);
            offset_y = g_title_logo_dir[logo].y * ((distance_y * step + 7) / 14);
            g_title_logo_cur[logo].x = g_title_logo_start[logo].x + offset_x;
            g_title_logo_cur[logo].y = g_title_logo_start[logo].y + offset_y;
        }
        gfx_draw_resource_picture(0, 0, gd->res_base_hud + RES_TITLE_BACKGROUND, 0);
        for (logo = 0; logo < 4; logo++) gfx_draw_res_strips(g_title_logo_cur[logo].x, g_title_logo_cur[logo].y, gd->res_base_hud + RES_TITLE_LOGO0 + logo, 0);
        gfx_set_show_page(g_draw_page);
        g_draw_page ^= 1;
    }
}

/* Draw the finished title screen on the draw page (background, the four logo pieces at their end positions and
   the version text) and show it. */
void front_draw_title_screen(void)
{
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0, 0, gd->res_base_hud + RES_TITLE_BACKGROUND, 0);
    gfx_draw_resource_picture(7, 0x55, gd->res_base_hud + RES_TITLE_LOGO0, 0);
    gfx_draw_resource_picture(0x4f, 0, gd->res_base_hud + RES_TITLE_LOGO0 + 1, 0);
    gfx_draw_resource_picture(0xc8, 0, gd->res_base_hud + RES_TITLE_MENU_PANEL, 0);
    gfx_draw_resource_picture(0x155, 0x8f, gd->res_base_hud + RES_TITLE_LOGO0 + 3, 0);
    text_draw_at(0, 0, g_game_version_text, 1);
    gfx_present_page();
    gfx_page_show_back();
}

/* Build a 256-entry colour map in the text buffer (identity, except a few entries of the cursor's colours that are
   moved to other palette indices) and remap the cursor shapes with it, so the cursor uses the title palette.
   NOTE (original behaviour, B550): the map is 256 bytes, g_text_buf 177: the fill runs on into the objects behind it
   (as automap_screen, B261). */
void front_recolour_cursor(void)
{
    unsigned char *map = (unsigned char *)g_text_buf;   /* the map is bytes */
    int colour;
    for (colour = 0; colour < 256; colour++) map[colour] = colour;
    map[0x08] = 0xeb;
    map[0x1b] = 0xff;
    map[0x16] = 0xf9;
    map[0x09] = 0xec;
    map[0x1a] = 0xfe;
    map[0x0b] = 0xef;
    map[0x12] = 0xf5;
    map[0x10] = 0xf3;
    map[0x0c] = 0xef;
    map[0x0d] = 0xf0;
    map[0x0a] = 0xed;
    map[0x5c] = 0xac;
    map[0x58] = 0x53;
    map[0x55] = 0x44;
    map[0x53] = 10;
    map[0x56] = 0x45;
    map[0x57] = 0x45;
    map[0x54] = 0x42;
    map[0x59] = 0x53;
    gfx_image_remap(0, map, pnt->shapes);
}

/* Reload the cursor shape table (CURSOR_SHAPES_SIZE bytes) from its resource, undoing front_recolour_cursor. */
void cursor_reload_shapes(void)
{
    void *shapes = res_get(gd->res_base_hud + RES_CURSOR_SHAPES, 0);
    memmove(pnt->shapes, shapes, CURSOR_SHAPES_SIZE);
}

/* The title menu loop.  Draws the title screen with a recoloured cursor and tracks the mouse: the menu entry
   under the pointer (found by its right edge, g_title_menu_items) is highlighted; a click runs it:
   0 plays the intro cinematic again, 1 loads a saved game (leaves the loop when one was loaded, restoring the
   sound options saved by front_intro_and_title), 2 leaves for character creation (exit code 10, the launcher
   restarts the other program), 3 quits to DOS.  Returns once a game was loaded. */
void front_title_menu(void)
{
    int selected, last_y, last_x, done, hover, item; void *shapes;
    mouse_init_cursor();
    front_recolour_cursor();
    selected = -1;
    done = 0;
    pnt->mouse.page = (unsigned char)g_draw_page ^ 1;
    last_y = -1;
    last_x = -1;
    cursor_show();
    front_draw_title_screen();
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_PUSH(&padf_title);             /* lane 6.O: the title menu on the pad */
#endif
    do {
        if (mouse_poll_buttons()) {
            switch (selected) {
            case 0:
                cine_play(0);
                memset(g_palette, 0, PALETTE_BYTES);
                gfx_set_palette(g_palette);
                gfx_clear_both_pages();
                pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
                front_draw_title_screen();
                selected = -1;
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
                break;
            case 1:
                pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
                shapes = res_get(gd->res_base_hud + RES_CURSOR_SHAPES, 0);
                memmove(pnt->shapes, shapes, CURSOR_SHAPES_SIZE);
                cursor_hide();
                gfx_clear_both_pages();
                cursor_show();
                pal_load(g_palette, 0, 0, "COLORS", 0x100);
                gfx_set_palette(g_palette);
                done = save_screen_load() == 0;
                if (done) {
                    g_opt_music = g_saved_opt_music;
                    g_opt_sound = g_saved_opt_sound;
                    shapes = res_get(gd->res_base_hud + RES_CURSOR_SHAPES, 0);
                    memmove(pnt->shapes, shapes, CURSOR_SHAPES_SIZE);
                    continue;
                }
                pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
                pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
                front_recolour_cursor();
                front_draw_title_screen();
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
                break;
            case 2:
                pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
                shapes = res_get(gd->res_base_hud + RES_CURSOR_SHAPES, 0);
                memmove(pnt->shapes, shapes, CURSOR_SHAPES_SIZE);
                game_exit(10);
                break;
            case 3:
                pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
                snd_music_stop();
                game_exit(0);
                break;
            }
        }
        if (pnt->mouse.x == last_x && pnt->mouse.y == last_y) continue;
        hover = -1;
        last_x = pnt->mouse.x;
        last_y = pnt->mouse.y;
        for (item = 0; item < 4; item++) {
            if (last_x <= g_title_menu_items[item].right_edge) { hover = item; break; }
        }
        if (hover == selected) continue;
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(0xc8, 0, gd->res_base_hud + RES_TITLE_MENU_PANEL, 0);
        if (hover != -1) gfx_draw_resource_picture(g_title_menu_items[hover].x, g_title_menu_items[hover].y, gd->res_base_hud + RES_TITLE_MENU_HILITE0 + hover, 0);
        gfx_present_page();
        selected = hover;
    } while (done != 1);
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    if (selected != 1) {
        pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
        shapes = res_get(gd->res_base_hud + RES_CURSOR_SHAPES, 0);
        memmove(pnt->shapes, shapes, CURSOR_SHAPES_SIZE);
    }
}

/* Play the 82-frame title animation: each frame is a full-screen image from resources 0x7e + n, shown for
   18 ticks (1 second; the first also waits and fades the palette in), later frames only patch image byte 8 to
   0xff (the transparent colour) before blitting.  Returns 1 when Esc was pressed, else 0. */
int front_play_title_animation(void)
{
    struct eng_event ev;
    int frame, skipped; unsigned frame_end; unsigned char *image;
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    skipped = 0;
    for (frame = 0; frame < 0x52; frame++) {
        clock_frame_mark();
        frame_end = clock_ticks() + 0x12;
        image = res_get(gd->res_base_hud + RES_TITLE_ANIMATION + frame, 0);
        if (frame == 0) {
            gfx_image_blit(0, 0, 0, image);
            clock_wait_ticks(0x12, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
        } else {
            image[8] = 0xff;
            gfx_image_blit(0, 0, 0, image);
        }
        gfx_page_duplicate(g_draw_page ^ 1);
        while (frame_end > clock_ticks()) {
            if (eng_next_event(&ev, ENG_EVENT_PEEK) && ev.code == KEY_ESCAPE) {
                skipped = 1;
                break;
            }
        }
        if (skipped) break;
    }
    return skipped;
}

/* Start-up sequence: remember the sound and music options (forcing both on for the intro), then, unless the
   config flag at +0x72 is set, play the opening cinematic, the music and the three title cards with timed
   waits (Esc skips the rest of the sequence), and the title logo animation; finally run the title menu. */
void front_intro_and_title(void)
{
    struct eng_event ev;
    int skipped;
    unsigned deadline;
    sys_quit_enable();
    g_saved_opt_music = g_opt_music;
    g_saved_opt_sound = g_opt_sound;
    g_opt_music = 1;
    g_opt_sound = 1;
    if (!P32_GET(g_cfg)->intro_done) {
#if FIX_B1131 && !defined(__WATCOMC__)
        EPAD_PUSH(&padf_skip);          /* lane 6.O: B / Start skip (the intro's Esc) */
#endif
        memset(g_palette, 0, PALETTE_BYTES);
        gfx_set_palette(g_palette);
        pal_load(g_palette, 0, 0, "COLORS", 0x100);
        gfx_set_draw_page(g_draw_page ^ 1);
        gfx_set_show_page(g_draw_page ^ 1);
        gfx_clear_both_pages();
        skipped = cine_play(0);
        if (!skipped) {
            gfx_set_draw_page(g_draw_page);
            gfx_set_show_page(g_draw_page ^ 1);
            memset(g_palette, 0, PALETTE_BYTES);
            gfx_set_palette(g_palette);
            gfx_clear_both_pages();
            snd_music_stop();
            snd_music_play_fade(0x19, 1, MUSIC_FADE_TIME);
            skipped = cine_play(0xc);
            gfx_set_draw_page(g_draw_page ^ 1);
            gfx_set_show_page(g_draw_page ^ 1);
        }
        if (!skipped) {
            snd_music_play_fade(0x2c, 1, MUSIC_FADE_TIME);
            clock_wait_ticks(0x78, 0);
            gfx_clear_both_pages();
            pal_load(g_palette, 0, 0xe, "COLORS.", 0x100);
            deadline = clock_ticks() + 0x78;
            gfx_draw_resource_picture(0x8f, 0x28, gd->res_base_hud + RES_INTRO_CARD0, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            res_load(gd->res_base_hud + RES_INTRO_CARD0 + 1, 0);
            while (deadline > clock_ticks())
                if (eng_next_event(&ev, ENG_EVENT_PEEK) && ev.code == KEY_ESCAPE) {
                    skipped = 1;
                    break;
                }
        }
        if (!skipped) {
            pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
            gfx_clear_both_pages();
            deadline = clock_ticks() + 0x6a;
            gfx_draw_resource_picture(0x8a, 0x24, gd->res_base_hud + RES_INTRO_CARD0 + 1, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            res_load(gd->res_base_hud + RES_INTRO_CARD0 + 2, 0);
            while (deadline > clock_ticks())
                if (eng_next_event(&ev, ENG_EVENT_PEEK) && ev.code == KEY_ESCAPE) {
                    skipped = 1;
                    break;
                }
        }
        if (!skipped) {
            pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
            gfx_clear_both_pages();
            deadline = clock_ticks() + 0x79;
            pal_load(g_palette, 0, 9, "COLORS", 0x100);
            gfx_draw_resource_picture(0, 0, gd->res_base_hud + RES_INTRO_CARD0 + 2, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            res_load(gd->res_base_hud + RES_TITLE_BACKGROUND, 0);
            while (deadline > clock_ticks())
                if (eng_next_event(&ev, ENG_EVENT_PEEK) && ev.code == KEY_ESCAPE) {
                    skipped = 1;
                    break;
                }
        }
        pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
        gfx_clear_both_pages();
        pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
        if (!skipped) {
            deadline = clock_ticks() + 0x37;
            pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
            gfx_draw_resource_picture(0, 0, gd->res_base_hud + RES_TITLE_BACKGROUND, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            while (deadline > clock_ticks())
                if (eng_next_event(&ev, ENG_EVENT_PEEK) && ev.code == KEY_ESCAPE) {
                    skipped = 1;
                    break;
                }
        }
        if (!skipped) front_animate_title_logo();
        else snd_music_stop();
#if FIX_B1131 && !defined(__WATCOMC__)
        EPAD_POP();
#endif
    }
    pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
    gfx_set_palette(g_palette);
    front_title_menu();
}
