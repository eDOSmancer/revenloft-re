#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int g_saved_opt_sound;
int g_saved_opt_music;
/* BSS end */
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2menu.h"
#include "c2pf.h"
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
#define PALETTE_BYTES 0x300
#define KEY_ENTER 0x0d
#define KEY_BACKSPACE 8
#define KEY_ESC 0x1b
#define MUSIC_FADE_TIME 0x9c4           /* time of a music fade */
#define RES_CURSOR_SHAPES 0x2f          /* the cursor shape table */
#define CURSOR_SHAPES_SIZE 0x1614
#define RES_PANEL_TILES 0x35            /* tiles of the stone panel of the manual check */
#define RES_INTRO_CARD0 0x4f            /* the three title cards of the intro: +0, +1, +2 */
#define RES_TITLE_BACKGROUND 0x52       /* title screen background (also the last card of the intro) */
#define RES_TITLE_LOGO0 0x53            /* the four moving pieces of the title: 0x53 .. 0x56 */
#define RES_TITLE_MENU_PANEL 0x55       /* the menu panel (piece 2 of the logo) */
#define RES_TITLE_MENU_HILITE0 0x57     /* highlighted menu entry n: +n */
#define RES_TITLE_ANIMATION 0x7e        /* first of the 82 frames of the title animation */
/* Copy protection: the manual word check, done once per game (the config flag "asked" is set on the way in).
   Clears the screen, draws a stone panel of random tiles down the middle of the screen, then asks up to three
   times for a word from the manual: a random question of g_manual_quiz is shown as "On page N, under the
   heading H, enter the Nth word:", the first letter of the answer is already typed in, the player edits the line
   (Backspace, any printable character, at most 29 characters) and ends it with Enter.  A right answer
   returns (after fading the palette out); three wrong answers leave the game (code -1). */
#include <string.h>
#include <stdio.h>
#include <ctype.h>
int rand(void);
/* one question of the manual check: manual page, heading, which word, and the word wanted */
struct manual_question { int page; char *heading, *ordinal, *answer; };
/* the start of the configuration block (g_cfg): the flag at +0x72 says the check / intro has been done */
struct front_config { char unknown_0[0x72]; unsigned char asked; };
extern struct manual_question g_manual_quiz[]; extern struct front_config *g_cfg; extern int g_draw_page; extern unsigned char g_palette[];
extern int g_res_base_hud; extern char g_text_buf[];
extern unsigned short rng_seed_from_ticks(unsigned short); extern int pf_boot_ticks(void), pf_key_get(void); int strcmp(const char *, const char *); extern void *gfx_grab_sprite(int, int, int, int, int);

extern void pal_load(unsigned char *, int, int, char *, int), pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), pal_fade_out(unsigned char *, int, int, unsigned char, unsigned char, unsigned char);
extern void pf_video_blit(int, int, int, void *), text_draw_centred(int, int, int, char *, int);
void front_manual_word_check(void)
{
    char typed[30]; int attempts, quiz_index; void *panel_sprite; int x, y, palette_loaded, redraw, key;
    if (g_cfg->asked == 1) return;
    g_cfg->asked = 1;
    rng_seed_from_ticks(pf_boot_ticks());
    cursor_hide();
    gfx_clear_both_pages();
    cursor_show();
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    pf_video_fill_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
    for (x = 0xa0; x < 0xf0; x += 0x10)
        for (y = 0; y < SCREEN_HEIGHT; y += 8) gfx_draw_res((unsigned)rand() * 4 >> 15, x, y, g_res_base_hud + RES_PANEL_TILES, 0);
    for (y = 0; y < SCREEN_HEIGHT; y += 8) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 9, 0xa0, y, g_res_base_hud + RES_PANEL_TILES, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 5, 0xe0, y, g_res_base_hud + RES_PANEL_TILES, 0);
    }
    for (x = 0xb0; x < 0xe0; x += 0x10) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xc, x, 0, g_res_base_hud + RES_PANEL_TILES, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xe, x, 0x138, g_res_base_hud + RES_PANEL_TILES, 0);
    }
    gfx_draw_res(8, 0xa0, 0, g_res_base_hud + RES_PANEL_TILES, 0);
    gfx_draw_res(0xb, 0xa0, 0x138, g_res_base_hud + RES_PANEL_TILES, 0);
    gfx_draw_res(4, 0xe0, 0, g_res_base_hud + RES_PANEL_TILES, 0);
    gfx_draw_res(7, 0xe0, 0x138, g_res_base_hud + RES_PANEL_TILES, 0);
    panel_sprite = gfx_grab_sprite(0xa0, 0, 0x50, 0x140, 0xff);
    palette_loaded = 0;
    attempts = 0;
    do {
        quiz_index = (unsigned)rand() * 0x33 >> 15;
        memset(typed, 0, sizeof(typed));
        sprintf(g_text_buf, "On page %d, under the heading \"%s\", enter the %s word:", g_manual_quiz[quiz_index].page, g_manual_quiz[quiz_index].heading, g_manual_quiz[quiz_index].ordinal);
        redraw = 1;
        typed[0] = *g_manual_quiz[quiz_index].answer;
        do {
            if (redraw) {
                if (!palette_loaded) {
                    pal_load(g_palette, 0, 0, "COLORS", 0x100);
                    pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
                    palette_loaded = 1;
                }
                gfx_set_draw_page(g_draw_page);
                pf_video_blit(0, 0xa0, 0, panel_sprite);
                text_draw_centred(0xaa, 0, 0x140, g_text_buf, 1);
                text_draw_centred(0xbe, 0, 0x140, typed, 1);
                text_draw_char(0x7c, 1);
                gfx_page_copy_region(g_draw_page, 0xa0, 0, 0x50, 0x140);
                redraw = 0;
            }
            key = pf_key_get();
            if (key != KEY_ENTER) {
                if (key == KEY_BACKSPACE) {
                    if (strlen(typed) > 0) {
                        redraw = 1;
                        typed[strlen(typed) - 1] = 0;
                    }
                } else if (strlen(typed) < 0x1d) {
                    if (isspace(key) | (unsigned)isalnum(key) | ispunct(key)) { /* STANDIN: the (unsigned) cast on isalnum only reproduces the original evaluation order of the three tests */
                        redraw = 1;
                        typed[strlen(typed)] = key;
                    }
                }
            }
        } while (key != KEY_ENTER);
        if (!strcmp(typed, g_manual_quiz[quiz_index].answer)) break;
        attempts++;
    } while (attempts < 3);
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    if (attempts == 3) game_exit(-1);
}

/* Slide the four pieces of the title logo from their start positions (g_title_logo_start, off screen) to their end
   positions in 14 steps, one page flip per step: the background is drawn, then each piece at start + dir *
   (distance * step / 14, rounded) with dir = +-1 on the axis it moves along. */
int abs(int);
#pragma intrinsic(abs)
struct title_point { int x, y; };

extern struct title_point g_title_logo_start[4], g_title_logo_end[4], g_title_logo_dir[4], g_title_logo_cur[4]; extern int g_draw_page, g_res_base_hud;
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
        gfx_draw_resource_picture(0, 0, g_res_base_hud + RES_TITLE_BACKGROUND, 0);
        for (logo = 0; logo < 4; logo++) gfx_draw_res_strips(g_title_logo_cur[logo].x, g_title_logo_cur[logo].y, g_res_base_hud + RES_TITLE_LOGO0 + logo, 0);
        gfx_set_show_page(g_draw_page);
        g_draw_page ^= 1;
    }
}

/* Draw the finished title screen on the draw page (background, the four logo pieces at their end positions and
   the version text) and show it. */
extern void text_draw_at(int, int, char *, int), gfx_page_show_back(void);
extern int g_draw_page, g_res_base_hud; extern char g_game_version_text[];
void front_draw_title_screen(void)
{
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0, 0, g_res_base_hud + RES_TITLE_BACKGROUND, 0);
    gfx_draw_resource_picture(7, 0x55, g_res_base_hud + RES_TITLE_LOGO0, 0);
    gfx_draw_resource_picture(0x4f, 0, g_res_base_hud + RES_TITLE_LOGO0 + 1, 0);
    gfx_draw_resource_picture(0xc8, 0, g_res_base_hud + RES_TITLE_MENU_PANEL, 0);
    gfx_draw_resource_picture(0x155, 0x8f, g_res_base_hud + RES_TITLE_LOGO0 + 3, 0);
    text_draw_at(0, 0, g_game_version_text, 1);
    gfx_present_page();
    gfx_page_show_back();
}

#define g_text_buf ((unsigned char *)g_text_buf)   /* STANDIN: byte view of the text buffer; reproduces the original access code */
/* Build a 256-entry colour map in the text buffer (identity, except a few entries of the cursor's colours that are
   moved to other palette indices) and remap the cursor shapes with it, so the cursor uses the title palette. */
extern void gfx_remap_sprite(int, unsigned char *, void *);
#pragma aux gfx_remap_sprite modify [eax ebx ecx edx esi edi];
extern unsigned char g_cursor_shapes[];
void front_recolour_cursor(void)
{
    int colour;
    for (colour = 0; colour < 256; colour++) g_text_buf[colour] = colour;
    g_text_buf[0x08] = 0xeb;
    g_text_buf[0x1b] = 0xff;
    g_text_buf[0x16] = 0xf9;
    g_text_buf[0x09] = 0xec;
    g_text_buf[0x1a] = 0xfe;
    g_text_buf[0x0b] = 0xef;
    g_text_buf[0x12] = 0xf5;
    g_text_buf[0x10] = 0xf3;
    g_text_buf[0x0c] = 0xef;
    g_text_buf[0x0d] = 0xf0;
    g_text_buf[0x0a] = 0xed;
    g_text_buf[0x5c] = 0xac;
    g_text_buf[0x58] = 0x53;
    g_text_buf[0x55] = 0x44;
    g_text_buf[0x53] = 10;
    g_text_buf[0x56] = 0x45;
    g_text_buf[0x57] = 0x45;
    g_text_buf[0x54] = 0x42;
    g_text_buf[0x59] = 0x53;
    gfx_remap_sprite(0, g_text_buf, g_cursor_shapes);
}

#undef g_text_buf
#define g_cursor_shapes ((char *)g_cursor_shapes)   /* STANDIN: char view of the shape table; reproduces the original call code */
/* Reload the cursor shape table (CURSOR_SHAPES_SIZE bytes) from its resource, undoing front_recolour_cursor. */
void *memmove(void *, const void *, unsigned); extern void *res_get(int, int); extern int g_res_base_hud; 
void cursor_reload_shapes(void)
{
    void *shapes = res_get(g_res_base_hud + RES_CURSOR_SHAPES, 0);
    memmove(g_cursor_shapes, shapes, CURSOR_SHAPES_SIZE);
}

#undef g_cursor_shapes
/* The title menu loop.  Draws the title screen with a recoloured cursor and tracks the mouse: the menu entry
   under the pointer (found by its right edge, g_title_menu_items) is highlighted; a click runs it:
   0 plays the intro cinematic again, 1 loads a saved game (leaves the loop when one was loaded, restoring the
   sound options saved by front_intro_and_title), 2 leaves for character creation (exit code 10, the launcher
   restarts the other program), 3 quits to DOS.  Returns once a game was loaded. */
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
struct title_menu_item { int x, y, right_edge; };
extern struct title_menu_item g_title_menu_items[4];

extern int mouse_poll_buttons(void), cine_play(int), save_screen_load(void); extern void *res_get(int, int);
extern void pal_load(unsigned char *, int, int, char *, int), pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), pal_fade_out(unsigned char *, int, int, unsigned char, unsigned char, unsigned char);
extern void gfx_set_palette(unsigned char *);
extern unsigned char g_palette[], g_cursor_shapes[], g_cursor_page, g_opt_music, g_opt_sound; extern int g_saved_opt_music, g_saved_opt_sound;
extern int g_draw_page, g_res_base_hud; extern short g_mouse, g_mouse_col; 
void front_title_menu(void)
{
    int selected, last_y, last_x, done, hover, item; void *shapes;
    { extern int g_party_x, g_party_y; int d; d = g_party_x; d = g_party_y; } /* STANDIN: dead reads of two scalars this function does not use - two zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes of the two saved values (ints that the function reads as bytes: no node) */
    mouse_init_cursor();
    front_recolour_cursor();
    selected = -1;
    done = 0;
    g_cursor_page = (unsigned char)g_draw_page ^ 1;
    last_y = -1;
    last_x = -1;
    cursor_show();
    front_draw_title_screen();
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
                shapes = res_get(g_res_base_hud + RES_CURSOR_SHAPES, 0);
        memmove(g_cursor_shapes, shapes, CURSOR_SHAPES_SIZE);
                cursor_hide();
                gfx_clear_both_pages();
                cursor_show();
                pal_load(g_palette, 0, 0, "COLORS", 0x100);
                gfx_set_palette(g_palette);
                done = save_screen_load() == 0;
                if (done) {
                    g_opt_music = g_saved_opt_music;
                    g_opt_sound = g_saved_opt_sound;
                    shapes = res_get(g_res_base_hud + RES_CURSOR_SHAPES, 0);
                    memmove(g_cursor_shapes, shapes, CURSOR_SHAPES_SIZE);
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
                shapes = res_get(g_res_base_hud + RES_CURSOR_SHAPES, 0);
        memmove(g_cursor_shapes, shapes, CURSOR_SHAPES_SIZE);
                game_exit(10);
                break;
            case 3:
                pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
                snd_music_stop();
                game_exit(0);
                break;
            }
        }
        if (g_mouse == last_x && g_mouse_col == last_y) continue;
        hover = -1;
        last_x = g_mouse;
        last_y = g_mouse_col;
        for (item = 0; item < 4; item++) {
            if (last_x <= g_title_menu_items[item].right_edge) { hover = item; break; }
        }
        if (hover == selected) continue;
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(0xc8, 0, g_res_base_hud + RES_TITLE_MENU_PANEL, 0);
        if (hover != -1) gfx_draw_resource_picture(g_title_menu_items[hover].x, g_title_menu_items[hover].y, g_res_base_hud + RES_TITLE_MENU_HILITE0 + hover, 0);
        gfx_present_page();
        selected = hover;
    } while (done != 1);
    if (selected != 1) {
        pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
        shapes = res_get(g_res_base_hud + RES_CURSOR_SHAPES, 0);
        memmove(g_cursor_shapes, shapes, CURSOR_SHAPES_SIZE);
    }
}

#define pf_video_blit ((void (*)(int, int, int, unsigned char *))pf_video_blit)   /* STANDIN: prototype cast, reproduces the original call code */
/* Play the 82-frame title animation: each frame is a full-screen image from resources 0x7e + n, shown for
   18 ticks (1 second; the first also waits and fades the palette in), later frames only patch image byte 8 to
   0xff (the transparent colour) before blitting.  Returns 1 when Esc was pressed, else 0. */
extern void sys_wait_ticks(unsigned, int), pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), pf_video_copy_page(int);
extern unsigned pf_ticks(void); extern int pf_key_peek(void); extern unsigned char *res_get(int, int);
extern int g_draw_page, g_res_base_hud; extern unsigned char g_palette[];
int front_play_title_animation(void)
{
    int frame, skipped; unsigned frame_end; unsigned char *image;
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    skipped = 0;
    for (frame = 0; frame < 0x52; frame++) {
        sys_frame_mark();
        frame_end = pf_ticks() + 0x12;
        image = res_get(g_res_base_hud + RES_TITLE_ANIMATION + frame, 0);
        if (frame == 0) {
            pf_video_blit(0, 0, 0, image);
            sys_wait_ticks(0x12, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
        } else {
            image[8] = 0xff;
            pf_video_blit(0, 0, 0, image);
        }
        pf_video_copy_page(g_draw_page ^ 1);
        while (frame_end > pf_ticks()) {
            if (pf_key_peek() == KEY_ESC) {
                skipped = 1;
                break;
            }
        }
        if (skipped) break;
    }
    return skipped;
}

#undef pf_video_blit
#define g_cfg ((unsigned char *)g_cfg)                          /* STANDIN: byte view of the config pointer */
#define gfx_set_draw_page ((void (*)(int))gfx_set_draw_page)   /* STANDIN: prototype cast, reproduces the original call code */
#define gfx_set_show_page ((void (*)(int))gfx_set_show_page)   /* STANDIN: prototype cast, reproduces the original call code */
/* Start-up sequence: remember the sound and music options (forcing both on for the intro), then, unless the
   config flag at +0x72 is set, play the opening cinematic, the music and the three title cards with timed
   waits (Esc skips the rest of the sequence), and the title logo animation; finally run the title menu. */
void *memset(void *, int, unsigned);
extern void gfx_set_palette(unsigned char *), pal_load(unsigned char *, int, int, char *, int), sys_wait_ticks(unsigned, int), pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), pal_fade_out(unsigned char *, int, int, unsigned char, unsigned char, unsigned char);
extern int cine_play(int);
extern unsigned pf_ticks(void);
extern unsigned char g_palette[];
extern int g_res_base_hud;


void front_intro_and_title(void)
{
    int skipped;
    unsigned deadline;
    sys_quit_enable();
    g_saved_opt_music = g_opt_music;
    g_saved_opt_sound = g_opt_sound;
    g_opt_music = 1;
    g_opt_sound = 1;
    if (!g_cfg[0x72]) {
        memset(g_palette, 0, PALETTE_BYTES);
        gfx_set_palette(g_palette);
        pal_load(g_palette, 0, 0, "COLORS", 0x100);
        gfx_set_draw_page(((unsigned char)g_draw_page) ^ 1);
        gfx_set_show_page(((unsigned char)g_draw_page) ^ 1);
        gfx_clear_both_pages();
        skipped = cine_play(0);
        if (!skipped) {
            gfx_set_draw_page(((unsigned char)g_draw_page));
            gfx_set_show_page(((unsigned char)g_draw_page) ^ 1);
            memset(g_palette, 0, PALETTE_BYTES);
            gfx_set_palette(g_palette);
            gfx_clear_both_pages();
            snd_music_stop();
            snd_music_play_fade(0x19, 1, MUSIC_FADE_TIME);
            skipped = cine_play(0xc);
            gfx_set_draw_page(((unsigned char)g_draw_page) ^ 1);
            gfx_set_show_page(((unsigned char)g_draw_page) ^ 1);
        }
        if (!skipped) {
            snd_music_play_fade(0x2c, 1, MUSIC_FADE_TIME);
            sys_wait_ticks(0x78, 0);
            gfx_clear_both_pages();
            pal_load(g_palette, 0, 0xe, "COLORS.", 0x100);
            deadline = pf_ticks() + 0x78;
            gfx_draw_resource_picture(0x8f, 0x28, g_res_base_hud + RES_INTRO_CARD0, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            res_load(g_res_base_hud + RES_INTRO_CARD0 + 1, 0);
            while (deadline > pf_ticks())
                if (pf_key_peek() == KEY_ESC) {
                    skipped = 1;
                    break;
                }
        }
        if (!skipped) {
            pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
            gfx_clear_both_pages();
            deadline = pf_ticks() + 0x6a;
            gfx_draw_resource_picture(0x8a, 0x24, g_res_base_hud + RES_INTRO_CARD0 + 1, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            res_load(g_res_base_hud + RES_INTRO_CARD0 + 2, 0);
            while (deadline > pf_ticks())
                if (pf_key_peek() == KEY_ESC) {
                    skipped = 1;
                    break;
                }
        }
        if (!skipped) {
            pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
            gfx_clear_both_pages();
            deadline = pf_ticks() + 0x79;
            pal_load(g_palette, 0, 9, "COLORS", 0x100);
            gfx_draw_resource_picture(0, 0, g_res_base_hud + RES_INTRO_CARD0 + 2, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            res_load(g_res_base_hud + RES_TITLE_BACKGROUND, 0);
            while (deadline > pf_ticks())
                if (pf_key_peek() == KEY_ESC) {
                    skipped = 1;
                    break;
                }
        }
        pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
        gfx_clear_both_pages();
        pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
        if (!skipped) {
            deadline = pf_ticks() + 0x37;
            pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
            gfx_draw_resource_picture(0, 0, g_res_base_hud + RES_TITLE_BACKGROUND, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            while (deadline > pf_ticks())
                if (pf_key_peek() == KEY_ESC) {
                    skipped = 1;
                    break;
                }
        }
        if (!skipped) front_animate_title_logo();
        else snd_music_stop();
    }
    pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
    gfx_set_palette(g_palette);
    front_title_menu();
}

#undef g_cfg
#undef gfx_set_draw_page
#undef gfx_set_show_page

/* Module data: title logo positions, menu hit boxes, version text and the manual questions */
struct title_point g_title_logo_start[4] = { -0x46, 0x55, 0x4f, -0xf0, 0x190, 0, 0x155, 0x140 };
struct title_point g_title_logo_end[4] = { 7, 0x55, 0x4f, 0, 0xc8, 0, 0x155, 0x8f };
struct title_point g_title_logo_dir[4] = { 1, 0, 0, 1, -1, 0, 0, -1 };
struct title_point g_title_logo_cur[4] = { -0x46, 0x55, 0x4f, -0xf0, 0x190, 0, 0x155, 0x140 };
struct title_menu_item g_title_menu_items[4] = { 0x10e, 0x21, 0x11d, 0x11f, 0x2f, 0x12c, 0x12e, 0x27, 0x13d, 0x13f, 0x40, 0x18f };
char g_game_version_text[12] = { 0x56, 0x65, 0x72, 0x20, 0x31, 0x2e, 0x32, 0x61, 0, -1, -1, -1 };
struct manual_question g_manual_quiz[51] = {
    4, "BASIC TRAINING", "FIRST", "WANDERING",
    4, "BASIC TRAINING", "TWELFTH", "WOLF",
    7, "APPRENTICE INSTRUCTIONS", "EIGHTH", "ENCOUNTER",
    10, "MOVEMENT", "THIRTEENTH", "SIMPLE",
    0xc, "STEP MOVEMENT", "FOURTH", "POSSIBLE",
    0xc, "NPC ENCOUNTERS", "FOURTH", "FIREBALLS",
    0xd, "NPC DIALOG", "SEVENTH", "CONVERSE",
    0x13, "SAVE", "FOURTEENTH", "ADVENTURE",
    0x14, "INVENTORY SCREEN", "NINTH", "OVER",
    0x17, "AUTOMAPPING", "NINTH", "LABYRINTHS",
    0x19, "COMBAT MECHANICS", "FIRST", "UNDERSTANDING",
    0x1a, "DAMAGE", "FOURTH", "HIT",
    0x1a, "COMBAT STRATEGIES", "FOURTH", "THROWN",
    0x1a, "MOVING AND FIGHTING", "FIFTH", "COMPASS",
    0x1b, "HINTS", "FIRST", "HERE",
    0x1e, "GENERATING CHARACTERS", "SIXTH", "PROVIDES",
    0x1e, "GENERATING CHARACTERS", "EIGHTH", "UNIQUE",
    0x21, "CHARACTER BASICS", "THIRD", "INHABIT",
    0x22, "DWARVES", "SEVENTH", "GAME",
    0x23, "ELVES", "NINTH", "CAREFREE",
    0x23, "GNOMES", "SEVENTH", "PRACTICAL",
    0x25, "CLASSES", "THIRD", "LEARN",
    0x26, "MAGES", "THIRD", "POWERFUL",
    0x27, "PALADINS", "FOURTH", "AURA",
    0x28, "ALIGNMENTS", "THIRD", "SIX",
    0x29, "ABILITY SCORES", "SEVENTH", "NATURAL",
    0x2c, "RACIAL ADVANTAGES", "THIRD", "WONDERING",
    0x2d, "SPELLS", "FOURTH", "PERILOUS",
    0x43, "STRATEGIES FOR USING SPELLS", "THIRD", "HOSTILE",
    0x46, "BAT, SKELETAL", "THIRD", "ANIMATED",
    0x46, "BRIGANDS", "EIGHTH", "COMMON",
    0x46, "BROKEN ONES", "FIFTH", "TRAGIC",
    0x48, "GARGOYLE", "THIRD", "FEROCIOUS",
    0x49, "GHOUL/GHAST", "FIRST", "ONCE",
    0x4a, "GOLEM, BONE", "FIFTH", "ARTIFICIAL",
    0x4c, "HELL HOUND", "THIRD", "MONSTROUS",
    0x4c, "LIVING WALL", "FOURTH", "APPEAR",
    0x4d, "LYCANTHROPE, WEREBAT", "THIRD", "THEMSELVES",
    0x4e, "LYCANTHROPE, WEREWOLF", "ELEVENTH", "TRANSFORM",
    0x4f, "INQUISITOR", "THIRTEENTH", "TORTURING",
    0x4f, "PYRE ELEMENTAL", "EIGHTH", "INTELLIGENT",
    0x50, "REVENANT", "SIXTH", "SPIRITS",
    0x50, "SHADOW FIEND", "TENTH", "MISTAKEN",
    0x51, "SPECTRE", "THIRD", "POWERFUL",
    0x51, "STRAHD SKELETON", "SECOND", "MAGICALLY",
    0x52, "STRAHD ZOMBIE", "FOURTH", "SKELETONS",
    0x52, "TREANT, EVIL", "SIXTH", "KNOWN",
    0x53, "VAMPIRE, FEMALE", "SIXTH", "CREATURES",
    0x53, "WIGHT", "FOURTH", "WORD",
    0x54, "WORG", "FOURTH", "CARNIVORES",
    0x54, "ZOMBIE LORD", "NINTH", "HANGS"
};
