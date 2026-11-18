#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int g_saved_opt_sound;
int g_saved_opt_music;
/* BSS end */
/* Module: front_manual_word_check, front_animate_title_logo, front_draw_title_screen, front_recolour_cursor, cursor_reload_shapes, front_title_menu, front_play_title_animation,
   front_intro_and_title */
/* ---- from build/var/mod/parts/p28d90.c */
/* Round 18: module 0x28d90 is -j (recipe 60): in module context under -ox -oe -oa -ot -j 7 lines (the round-17 tie), 21 without -j. */
/* NEAR MISS 1070/1070, 7 lines (module 0x28d90, flags -3s -ox -oe -ot -j -w0). Causes found 2026-11-10: (1) the module is compiled with -j: _IsTable is plain char and the original reads it with movsx; (2) the test is written isspace | isalnum | ispunct (left operand of the first | is isspace; that also gives the panel sprite its frame slot, the old "spill"); (3) redraw = 1 comes before buf[0] = ..., so the q*16 index cannot take ebx. Left: in the ctype test the original evaluates the isalnum term first into ebp and puts isspace in edi (`or edi, ebp`); ours loads isspace first (cl -> edi) and isalnum into ecx. Q1: ecx is free in ours; in the original isalnum is live across the `mov cl` of isspace, so it cannot be ecx - the evaluation order differs. Q2/Q3: all 12 term orders/groupings tried, plus a temporary for the first |, a char copy of key, `!= 0`: none moves isalnum ahead while keeping isspace as the left operand. Declaration order: 400 random orders, no effect  Round 17 (module flags -ox -oe -oa -ot -j): 10.0a's CTYPE.H (tools/watcom/w10a/H, same as 9.5) expands each test to _IsTable[(unsigned char)((key)+1)] & mask; the code generator evaluates the operand with more tree nodes first (cg tree.c TNBinary: left first when left->kids >= rite->kids), and the three terms have equal node counts (isspace's & 2 is demoted to char by ResultType and converted back for the |, isalnum's & 0xe0 converts first), so the left operand is always evaluated first and no spelling of the macros puts isalnum first with isspace as the left operand (instrument micro-tests build/var/ct: casts, key + 0, (char), regrouping, isalpha | isdigit). isalnum(key) | isspace(key) | ispunct(key) gives the original evaluation order and instruction shape (movsx/and 0xe0 first), but 47 lines (10.0a): isalnum's value t108 and isspace's t109 tie at 15362 savings and t108 is allocated first, taking EDI (original: t109 EDI, then isalnum EBP, which also keeps spr out of EBP and in its frame slot); tools/ow1lib.py whatif --first t109 t108 on that source: almost any one-node change of the conflict list flips the pair; 451 declaration orders (instrument, tools/ow1search.py build/var/g28.py): one code. Kept the 7-line form. */
/* front_manual_word_check @ 00028d90: the manual word check (once per game): draw the stone panel, then up to three times ask for a word from the manual ("On page %d, under the heading "%s", enter the %s word:"), first letter given; three failures end the game */
#include <string.h>
#include <stdio.h>
#include <ctype.h>
int rand(void);
struct QZ { int page; char *head, *nth, *ans; };
struct GS { char p0[0x72]; unsigned char asked; };
extern struct QZ g_manual_quiz[]; extern struct GS *g_cfg; extern int g_draw_page; extern unsigned char g_palette[];
extern int g_res_base_hud; extern char g_text_buf[];
extern unsigned short rng_seed_from_ticks(unsigned short); extern int pf_boot_ticks(void), pf_key_get(void); int strcmp(const char *, const char *); extern void *gfx_grab_sprite(int, int, int, int, int);
extern void cursor_hide(void), gfx_clear_both_pages(void), cursor_show(void), gfx_set_draw_page(unsigned char), gfx_set_show_page(unsigned char), pf_video_fill_rect(int, int, int, int, int);
extern void gfx_draw_res(int, int, int, int, int), pal_load(unsigned char *, int, int, char *, int), pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), pal_fade_out(unsigned char *, int, int, unsigned char, unsigned char, unsigned char);
extern void pf_video_blit(int, int, int, void *), text_draw_centred(int, int, int, char *, int), text_draw_char(int, int), gfx_page_copy_region(int, int, int, int, int), game_exit(int);
void front_manual_word_check(void)
{
    char buf[30]; int tries, q; void *spr; int x, y, loaded, redraw, key;
    if (g_cfg->asked == 1) return;
    g_cfg->asked = 1;
    rng_seed_from_ticks(pf_boot_ticks());
    cursor_hide();
    gfx_clear_both_pages();
    cursor_show();
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    pf_video_fill_rect(0, 0, 0x190, 0x140, 0);
    for (x = 0xa0; x < 0xf0; x += 0x10)
        for (y = 0; y < 0x140; y += 8) gfx_draw_res((unsigned)rand() * 4 >> 15, x, y, g_res_base_hud + 0x35, 0);
    for (y = 0; y < 0x140; y += 8) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 9, 0xa0, y, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 5, 0xe0, y, g_res_base_hud + 0x35, 0);
    }
    for (x = 0xb0; x < 0xe0; x += 0x10) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xc, x, 0, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xe, x, 0x138, g_res_base_hud + 0x35, 0);
    }
    gfx_draw_res(8, 0xa0, 0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0xa0, 0x138, g_res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0xe0, 0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0xe0, 0x138, g_res_base_hud + 0x35, 0);
    spr = gfx_grab_sprite(0xa0, 0, 0x50, 0x140, 0xff);
    loaded = 0;
    tries = 0;
    do {
        q = (unsigned)rand() * 0x33 >> 15;
        memset(buf, 0, sizeof(buf));
        sprintf(g_text_buf, "On page %d, under the heading \"%s\", enter the %s word:", g_manual_quiz[q].page, g_manual_quiz[q].head, g_manual_quiz[q].nth);
        redraw = 1;
        buf[0] = *g_manual_quiz[q].ans;
        do {
            if (redraw) {
                if (!loaded) {
                    pal_load(g_palette, 0, 0, "COLORS", 0x100);
                    pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
                    loaded = 1;
                }
                gfx_set_draw_page(g_draw_page);
                pf_video_blit(0, 0xa0, 0, spr);
                text_draw_centred(0xaa, 0, 0x140, g_text_buf, 1);
                text_draw_centred(0xbe, 0, 0x140, buf, 1);
                text_draw_char(0x7c, 1);
                gfx_page_copy_region(g_draw_page, 0xa0, 0, 0x50, 0x140);
                redraw = 0;
            }
            key = pf_key_get();
            if (key != 0xd) {
                if (key == 8) {
                    if (strlen(buf) > 0) {
                        redraw = 1;
                        buf[strlen(buf) - 1] = 0;
                    }
                } else if (strlen(buf) < 0x1d) {
                    if (isspace(key) | (unsigned)isalnum(key) | ispunct(key)) { /* TODO types: the cast gives isalnum one node more, so it is evaluated first (round 27) */
                        redraw = 1;
                        buf[strlen(buf)] = key;
                    }
                }
            }
        } while (key != 0xd);
        if (!strcmp(buf, g_manual_quiz[q].ans)) break;
        tries++;
    } while (tries < 3);
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    if (tries == 3) game_exit(-1);
}

/* ---- from build/var/mod/parts/p291c0.c */
/* matches with -oa only; module 0x28d90 is compiled without -oa (and with -j). Without -oa the sums g_title_logo_start[j].x + tx are formed in place (add ecx, [mem]) and ty in the quotient register; the original loads g_title_logo_start[j].x into a fresh register. Tried 2026-11-10 without -oa: operands swapped, +=, read-first locals, an output pointer, separate sum temporaries, a struct copy, pointers to the inputs (9 variants) */
/* front_animate_title_logo @ 000291c0: animate the four title logos sliding into place */
int abs(int);
#pragma intrinsic(abs)
struct PT { int x, y; };
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), gfx_draw_res_strips(int, int, int, int), gfx_set_show_page(unsigned char);
extern struct PT g_title_logo_start[4], g_title_logo_end[4], g_title_logo_dir[4], g_title_logo_cur[4]; extern int g_draw_page, g_res_base_hud;
void front_animate_title_logo(void)
{
    int k, j, dx, dy, tx, ty;
    for (k = 1; k < 15; k++) {
        gfx_set_draw_page(g_draw_page);
        for (j = 0; j < 4; j++) {
            dx = abs(g_title_logo_start[j].x - g_title_logo_end[j].x);
            dy = abs(g_title_logo_start[j].y - g_title_logo_end[j].y);
            tx = g_title_logo_dir[j].x * ((dx * k + 7) / 14);
            ty = g_title_logo_dir[j].y * ((dy * k + 7) / 14);
            g_title_logo_cur[j].x = g_title_logo_start[j].x + tx;
            g_title_logo_cur[j].y = g_title_logo_start[j].y + ty;
        }
        gfx_draw_resource_picture(0, 0, g_res_base_hud + 0x52, 0);
        for (j = 0; j < 4; j++) gfx_draw_res_strips(g_title_logo_cur[j].x, g_title_logo_cur[j].y, g_res_base_hud + 0x53 + j, 0);
        gfx_set_show_page(g_draw_page);
        g_draw_page ^= 1;
    }
}

/* ---- from build/var/mod/parts/p292cc.c */
/* front_draw_title_screen @ 000292cc: draw the title screen */
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), text_draw_at(int, int, char *, int), gfx_present_page(void), gfx_page_show_back(void);
extern int g_draw_page, g_res_base_hud; extern char g_game_version_text[];
void front_draw_title_screen(void)
{
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0, 0, g_res_base_hud + 0x52, 0);
    gfx_draw_resource_picture(7, 0x55, g_res_base_hud + 0x53, 0);
    gfx_draw_resource_picture(0x4f, 0, g_res_base_hud + 0x54, 0);
    gfx_draw_resource_picture(0xc8, 0, g_res_base_hud + 0x55, 0);
    gfx_draw_resource_picture(0x155, 0x8f, g_res_base_hud + 0x56, 0);
    text_draw_at(0, 0, g_game_version_text, 1);
    gfx_present_page();
    gfx_page_show_back();
}

/* ---- from build/var/mod/parts/p29378.c */
#define g_text_buf ((unsigned char *)g_text_buf)
/* front_recolour_cursor @ 00029378: build the identity palette map with the translucency entries and install it */
extern void gfx_remap_sprite(int, unsigned char *, void *);
#pragma aux gfx_remap_sprite modify [eax ebx ecx edx esi edi];
extern unsigned char g_cursor_shapes[];
void front_recolour_cursor(void)
{
    int k;
    for (k = 0; k < 256; k++) g_text_buf[k] = k;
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
/* ---- from build/var/mod/parts/p2942c.c */
#define g_cursor_shapes ((char *)g_cursor_shapes)
/* cursor_reload_shapes @ 0002942c: load the 0x1614-byte table from resource g_res_base_hud + 0x2f */
void *memmove(void *, const void *, unsigned); extern void *res_get(int, int); extern int g_res_base_hud; 
void cursor_reload_shapes(void)
{
    void *p = res_get(g_res_base_hud + 0x2f, 0);
    memmove(g_cursor_shapes, p, 0x1614);
}

#undef g_cursor_shapes
/* ---- from build/var/mod/parts/p29464.c */
extern void front_draw_title_screen(void); /* module prototype */
extern void front_recolour_cursor(void); /* module prototype */
/* front_title_menu @ 00029464: title menu: highlight the entry under the mouse; on click run it (new game, load, intro, quit) until a game is started */
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
struct ME { int x, y, lim; };
extern struct ME g_title_menu_items[4];
extern void mouse_init_cursor(void), cursor_show(void), gfx_clear_both_pages(void), cursor_hide(void), game_exit(int), snd_music_stop(void), gfx_present_page(void);
extern int mouse_poll_buttons(void), cine_play(int), save_screen_load(void); extern void *res_get(int, int);
extern void pal_load(unsigned char *, int, int, char *, int), pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), pal_fade_out(unsigned char *, int, int, unsigned char, unsigned char, unsigned char);
extern void gfx_set_draw_page(unsigned char), gfx_draw_resource_picture(int, int, int, int), gfx_set_palette(unsigned char *);
extern unsigned char g_palette[], g_cursor_shapes[], g_cursor_page, g_opt_music, g_opt_sound; extern int g_saved_opt_music, g_saved_opt_sound;
extern int g_draw_page, g_res_base_hud; extern short g_mouse, g_mouse_col; 
void front_title_menu(void)
{
    int sel, ly, lx, done, n, k; void *p;
    { extern int g_party_x, g_party_y; int d; d = g_party_x; d = g_party_y; } /* STANDIN: dead reads of two scalars this function does not use - two zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes of the two saved values (ints that the function reads as bytes: no node) */
    mouse_init_cursor();
    front_recolour_cursor();
    sel = -1;
    done = 0;
    g_cursor_page = (unsigned char)g_draw_page ^ 1;
    ly = -1;
    lx = -1;
    cursor_show();
    front_draw_title_screen();
    do {
        if (mouse_poll_buttons()) {
            switch (sel) {
            case 0:
                cine_play(0);
                memset(g_palette, 0, 0x300);
                gfx_set_palette(g_palette);
                gfx_clear_both_pages();
                pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
                front_draw_title_screen();
                sel = -1;
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
                break;
            case 1:
                pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
                p = res_get(g_res_base_hud + 0x2f, 0);
                memmove(g_cursor_shapes, p, 0x1614);
                cursor_hide();
                gfx_clear_both_pages();
                cursor_show();
                pal_load(g_palette, 0, 0, "COLORS", 0x100);
                gfx_set_palette(g_palette);
                done = save_screen_load() == 0;
                if (done) {
                    g_opt_music = g_saved_opt_music;
                    g_opt_sound = g_saved_opt_sound;
                    p = res_get(g_res_base_hud + 0x2f, 0);
                memmove(g_cursor_shapes, p, 0x1614);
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
                p = res_get(g_res_base_hud + 0x2f, 0);
                memmove(g_cursor_shapes, p, 0x1614);
                game_exit(10);
                break;
            case 3:
                pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
                snd_music_stop();
                game_exit(0);
                break;
            }
        }
        if (g_mouse == lx && g_mouse_col == ly) continue;
        n = -1;
        lx = g_mouse;
        ly = g_mouse_col;
        for (k = 0; k < 4; k++) {
            if (lx <= g_title_menu_items[k].lim) { n = k; break; }
        }
        if (n == sel) continue;
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(0xc8, 0, g_res_base_hud + 0x55, 0);
        if (n != -1) gfx_draw_resource_picture(g_title_menu_items[n].x, g_title_menu_items[n].y, g_res_base_hud + 0x57 + n, 0);
        gfx_present_page();
        sel = n;
    } while (done != 1);
    if (sel != 1) {
        pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
        p = res_get(g_res_base_hud + 0x2f, 0);
                memmove(g_cursor_shapes, p, 0x1614);
    }
}

/* ---- from build/var/mod/parts/p297b8.c */
#define pf_video_blit ((void (*)(int, int, int, unsigned char *))pf_video_blit)
/* front_play_title_animation @ 000297b8: play the 82-frame title animation; 1 when Esc skipped it */
extern void gfx_set_draw_page(unsigned char), gfx_set_show_page(unsigned char), sys_frame_mark(void), sys_wait_ticks(unsigned, int), pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), pf_video_copy_page(int);
extern unsigned pf_ticks(void); extern int pf_key_peek(void); extern unsigned char *res_get(int, int);
extern int g_draw_page, g_res_base_hud; extern unsigned char g_palette[];
int front_play_title_animation(void)
{
    int k, esc; unsigned t; unsigned char *img;
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    esc = 0;
    for (k = 0; k < 0x52; k++) {
        sys_frame_mark();
        t = pf_ticks() + 0x12;
        img = res_get(g_res_base_hud + 0x7e + k, 0);
        if (k == 0) {
            pf_video_blit(0, 0, 0, img);
            sys_wait_ticks(0x12, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
        } else {
            img[8] = 0xff;
            pf_video_blit(0, 0, 0, img);
        }
        pf_video_copy_page(g_draw_page ^ 1);
        while (t > pf_ticks()) {
            if (pf_key_peek() == 0x1b) {
                esc = 1;
                break;
            }
        }
        if (esc) break;
    }
    return esc;
}

#undef pf_video_blit
/* ---- from build/var/mod/parts/p29888.c */
extern void front_animate_title_logo(void); /* module prototype */
extern void front_title_menu(void); /* module prototype */
#define g_cfg ((unsigned char *)g_cfg)
#define gfx_set_draw_page ((void (*)(int))gfx_set_draw_page)
#define gfx_set_show_page ((void (*)(int))gfx_set_show_page)
/* front_intro_and_title @ 00029888: play the intro (logo, title cards with timed waits, ESC skips) unless the config disables it, then restore the palette and start the main menu */
void *memset(void *, int, unsigned);
extern void sys_quit_enable(void), gfx_set_palette(unsigned char *), pal_load(unsigned char *, int, int, char *, int), gfx_clear_both_pages(void), snd_music_stop(void), snd_music_play_fade(int, int, int), sys_wait_ticks(unsigned, int), gfx_draw_resource_picture(int, int, int, int), pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), pal_fade_out(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), res_load(int, int);
extern int cine_play(int), pf_key_peek(void);
extern unsigned pf_ticks(void);
extern unsigned char g_opt_music, g_opt_sound, g_palette[];
extern int g_res_base_hud;


void front_intro_and_title(void)
{
    int skip;
    unsigned t;
    sys_quit_enable();
    g_saved_opt_music = g_opt_music;
    g_saved_opt_sound = g_opt_sound;
    g_opt_music = 1;
    g_opt_sound = 1;
    if (!g_cfg[0x72]) {
        memset(g_palette, 0, 0x300);
        gfx_set_palette(g_palette);
        pal_load(g_palette, 0, 0, "COLORS", 0x100);
        gfx_set_draw_page(((unsigned char)g_draw_page) ^ 1);
        gfx_set_show_page(((unsigned char)g_draw_page) ^ 1);
        gfx_clear_both_pages();
        skip = cine_play(0);
        if (!skip) {
            gfx_set_draw_page(((unsigned char)g_draw_page));
            gfx_set_show_page(((unsigned char)g_draw_page) ^ 1);
            memset(g_palette, 0, 0x300);
            gfx_set_palette(g_palette);
            gfx_clear_both_pages();
            snd_music_stop();
            snd_music_play_fade(0x19, 1, 0x9c4);
            skip = cine_play(0xc);
            gfx_set_draw_page(((unsigned char)g_draw_page) ^ 1);
            gfx_set_show_page(((unsigned char)g_draw_page) ^ 1);
        }
        if (!skip) {
            snd_music_play_fade(0x2c, 1, 0x9c4);
            sys_wait_ticks(0x78, 0);
            gfx_clear_both_pages();
            pal_load(g_palette, 0, 0xe, "COLORS.", 0x100);
            t = pf_ticks() + 0x78;
            gfx_draw_resource_picture(0x8f, 0x28, g_res_base_hud + 0x4f, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            res_load(g_res_base_hud + 0x50, 0);
            while (t > pf_ticks())
                if (pf_key_peek() == 0x1b) {
                    skip = 1;
                    break;
                }
        }
        if (!skip) {
            pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
            gfx_clear_both_pages();
            t = pf_ticks() + 0x6a;
            gfx_draw_resource_picture(0x8a, 0x24, g_res_base_hud + 0x50, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            res_load(g_res_base_hud + 0x51, 0);
            while (t > pf_ticks())
                if (pf_key_peek() == 0x1b) {
                    skip = 1;
                    break;
                }
        }
        if (!skip) {
            pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
            gfx_clear_both_pages();
            t = pf_ticks() + 0x79;
            pal_load(g_palette, 0, 9, "COLORS", 0x100);
            gfx_draw_resource_picture(0, 0, g_res_base_hud + 0x51, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            res_load(g_res_base_hud + 0x52, 0);
            while (t > pf_ticks())
                if (pf_key_peek() == 0x1b) {
                    skip = 1;
                    break;
                }
        }
        pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
        gfx_clear_both_pages();
        pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
        if (!skip) {
            t = pf_ticks() + 0x37;
            pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
            gfx_draw_resource_picture(0, 0, g_res_base_hud + 0x52, 0);
            pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            while (t > pf_ticks())
                if (pf_key_peek() == 0x1b) {
                    skip = 1;
                    break;
                }
        }
        if (!skip) front_animate_title_logo();
        else snd_music_stop();
    }
    pal_load(g_palette, 0, 0xc, "COLORS", 0x100);
    gfx_set_palette(g_palette);
    front_title_menu();
}

#undef g_cfg
#undef gfx_set_draw_page
#undef gfx_set_show_page

/* ---- module data _DATA 00058210-000585fc (docs/data/dataown.CODE2.csv: inferred), generated by tools/data2c.py */
struct PT g_title_logo_start[4] = { -0x46, 0x55, 0x4f, -0xf0, 0x190, 0, 0x155, 0x140 };
struct PT g_title_logo_end[4] = { 7, 0x55, 0x4f, 0, 0xc8, 0, 0x155, 0x8f };
struct PT g_title_logo_dir[4] = { 1, 0, 0, 1, -1, 0, 0, -1 };
struct PT g_title_logo_cur[4] = { -0x46, 0x55, 0x4f, -0xf0, 0x190, 0, 0x155, 0x140 };
struct ME g_title_menu_items[4] = { 0x10e, 0x21, 0x11d, 0x11f, 0x2f, 0x12c, 0x12e, 0x27, 0x13d, 0x13f, 0x40, 0x18f };
char g_game_version_text[12] = { 0x56, 0x65, 0x72, 0x20, 0x31, 0x2e, 0x32, 0x61, 0, -1, -1, -1 };
struct QZ g_manual_quiz[51] = {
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
/* ---- end of module data _DATA */
