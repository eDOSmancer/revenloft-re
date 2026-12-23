/* @modular CODE2 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "c2state.h"
#include "fixes.h"
#if FIX_B1122
extern void rng_draw_seed(unsigned); extern int rng_draw_next(void);   /* FIX_B1122: the drawing generator (src/core/rng.c) */
#endif
#include "c2svc.h"
#include "c2lib.h"
#include "records.h"
#include "codes.h"
#include "c2clock.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
#include "chars.h"
#include "world.h"
/* @fragment CODE2:m2c0c0:16 */

extern void gfx_page_show(int); extern int g_draw_page;
/* Shows the draw page and makes the other page the draw page (page flip). */
void gfx_present_page(void) { gfx_page_show(g_draw_page); g_draw_page ^= 1; }
/* @modular CODE2 */
/* @fragment CODE2:m2c0c0:19 */

/* Chooses a random song variant for the current level (night variants between 21:00 and 4:00) and starts it. */
void snd_start_area_music(void)
{
    int h, night, m;
    h = gvr->time_of_day >> 16;
    if (h >= 21 || h <= 4) night = 1; else night = 0;
    m = -1;
    switch (g_level) {
    case 22: m = 0; break;
    case 9: case 23: case 24: case 25: case 26: case 31:
#if FIX_B1122
        /* FIX_B1122 (docs/fixes.md): the music's choice takes the drawing generator (no game state; called by every redraw) */
        if (night) m = (unsigned)rng_draw_next() * 3 / 0x8000 + 4; else m = (unsigned)rng_draw_next() * 3 / 0x8000 + 1; break;
    case 11:
        if (night) m = (unsigned)rng_draw_next() * 4 / 0x8000 + 11; else m = (unsigned)rng_draw_next() * 4 / 0x8000 + 7; break;
    case 1: m = 15; break;
    case 2: m = (unsigned)rng_draw_next() * 2 / 0x8000 + 16; break;
    case 0: m = (unsigned)rng_draw_next() * 2 / 0x8000 + 18; break;
    case 8:
        if (night) m = (unsigned)rng_draw_next() * 2 / 0x8000 + 22; else m = (unsigned)rng_draw_next() * 2 / 0x8000 + 20; break;
    case 3: m = (unsigned)rng_draw_next() * 2 / 0x8000 + 24; break;
    case 4: m = (unsigned)rng_draw_next() * 2 / 0x8000 + 26; break;
    case 12: case 13: case 14: m = (unsigned)rng_draw_next() * 3 / 0x8000 + 28; break;
    case 28: case 29: m = (unsigned)rng_draw_next() * 3 / 0x8000 + 32; break;
    case 6: m = (unsigned)rng_draw_next() * 4 / 0x8000 + 34; break;
    case 5: m = (unsigned)rng_draw_next() * 4 / 0x8000 + 38; break;
    case 16: case 17: m = (unsigned)rng_draw_next() * 4 / 0x8000 + 42; break;
#else
        if (night) m = (unsigned)rng_next() * 3 / 0x8000 + 4; else m = (unsigned)rng_next() * 3 / 0x8000 + 1; break;
    case 11:
        if (night) m = (unsigned)rng_next() * 4 / 0x8000 + 11; else m = (unsigned)rng_next() * 4 / 0x8000 + 7; break;
    case 1: m = 15; break;
    case 2: m = (unsigned)rng_next() * 2 / 0x8000 + 16; break;
    case 0: m = (unsigned)rng_next() * 2 / 0x8000 + 18; break;
    case 8:
        if (night) m = (unsigned)rng_next() * 2 / 0x8000 + 22; else m = (unsigned)rng_next() * 2 / 0x8000 + 20; break;
    case 3: m = (unsigned)rng_next() * 2 / 0x8000 + 24; break;
    case 4: m = (unsigned)rng_next() * 2 / 0x8000 + 26; break;
    case 12: case 13: case 14: m = (unsigned)rng_next() * 3 / 0x8000 + 28; break;
    case 28: case 29: m = (unsigned)rng_next() * 3 / 0x8000 + 32; break;
    case 6: m = (unsigned)rng_next() * 4 / 0x8000 + 34; break;
    case 5: m = (unsigned)rng_next() * 4 / 0x8000 + 38; break;
    case 16: case 17: m = (unsigned)rng_next() * 4 / 0x8000 + 42; break;
#endif
    }
    if (m != -1) snd_sfx_queue(m, 0xff, 1, 6);
}

/* Every frame adjusts the ambient music mix and volume from a count of nearby things and occasionally restarts
   the area music. */
void snd_update_ambient(void)
{
    int n = mon_nearest_hostile_dist();
    if (n > 1) {
        if (snd_music_get_song() != 1) {
            if (snd_music_get_song() == 2) snd_music_switch(1, 0x9c4);
            else snd_music_start(1);
        }
        n--;
        snd_music_set_volume(100 - n);
        snd_music_set_tempo(107 - n / 2);
    } else {
        if (snd_music_get_song() != 2) {
            snd_music_start(2);
            snd_music_set_volume(100);
            snd_music_set_tempo(100);
        }
    }
#if FIX_B1122
    /* FIX_B1122: the same */
    if ((int)((unsigned)(rng_draw_next() * 1000) >> 15) > 0x3e6) snd_start_area_music();
#else
    if ((int)((unsigned)(rng_next() * 1000) >> 15) > 0x3e6) snd_start_area_music();
#endif
}
/* @modular CODE2 */
/* @fragment CODE2:m2c0c0:24 */

/* Every 180 game ticks runs trigger script 0x31 and, on a cycle of five, scripts 0x30..0x2d in turn. */
void script_run_timed_triggers(void)
{
    if (clock_game_ticks() > g_timed_script_mark + 0xb4) {
        switch (g_timed_script_phase) {
        case 4:
            script_run_trigger(0x2d);
            g_timed_script_phase = -1;
        case 3:
            script_run_trigger(0x2e);
        case 2:
            script_run_trigger(0x2f);
        case 1:
            script_run_trigger(0x30);
        case 0:
            script_run_trigger(0x31);
        }
        g_timed_script_phase++;
        g_timed_script_mark = clock_game_ticks();
    }
}

/* Marks the frame strips for recapture and, when the palette set changes, switches to it and redraws the main
   screen. */
void view_set_palette_set(int m)
{
    g_frame_recapture = 1;
    if (g_palette_set == m) return;
    g_palette_set = m;
    view_redraw_screen();
}

/* Redraws the whole main screen: frame, side strips, party panels, 3D view, ambient sound, palette, overlay
   pictures and cursor, then flips pages. */
void view_redraw_screen(void)
{
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0, 0, gd->res_base_hud + 1 + g_palette_set * 3, 0);      /* the frame halves of the palette set */
    gfx_draw_resource_picture(0xc8, 0, gd->res_base_hud + 2 + g_palette_set * 3, 0);
    res_release(gd->res_base_hud + 1 + g_palette_set * 3, 0);
    res_release(gd->res_base_hud + 2 + g_palette_set * 3, 0);
    if (g_frame_recapture) {
        if (P32_GET(g_frame_strip_left)) {
            res_sprite_free(P32_GET(g_frame_strip_left));
            res_sprite_free(P32_GET(g_frame_strip_right));
            res_sprite_free(P32_GET(gw->msgline_saved_rect));
        }
        P32_SET(g_frame_strip_left, gfx_grab_sprite(0, 0x20, 4, 0x100, 0xff));
        P32_SET(g_frame_strip_right, gfx_grab_sprite(0x104, 0x20, 4, 0x100, 0xff));
        P32_SET(gw->msgline_saved_rect, gfx_grab_sprite(0x106, 0x20, 0xb, 0x100, 0xff));
    }
    pnl->portrait_dirty[0] = 1;
    pnl->portrait_dirty[1] = 1;
    pnl->portrait_dirty[2] = 1;
    pnl->portrait_dirty[3] = 1;
    if (pnl->spellpanel_open[0]) pnl->spellpanel_open[0] = 2;
    if (pnl->spellpanel_open[1]) pnl->spellpanel_open[1] = 2;
    hud_draw_party_panels(0);
    g_compass_last_angle_page1 = -1;
    g_compass_last_angle = -1;
    world_step_and_render();
    snd_update_ambient();
    if (g_frame_recapture) {
        pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
        gfx_set_palette(g_palette);
    }
    if (g_view_overlay_mode == 1) {
        gfx_draw_resource_picture(4, 0x20, gd->res_base_hud + 0x7b, 0);
        hud_draw_view_frame();
    }
    if (g_view_overlay_mode == 2) {
        gfx_draw_resource_picture(4, 0x20, gd->res_base_view_pics + 0x14, 9);
        hud_draw_view_frame();
    }
    gfx_page_show_with_item(g_draw_page, pnt->cursor.held_item, pnt->cursor.held_identified);
    g_draw_page ^= 1;
    ui_click_flush();
    g_ui_screen = 0;
    sys_poll_quit();
    pf_key_restore_last();
    g_frame_recapture = 0;
}

/* Pauses the game (world and clock frozen, message "Game is paused...Press 'P' to continue") until P is
   pressed again. */
void game_pause(void)
{
    struct eng_event ev;
    char *s;
    g_world_active = 0;
    clock_state_push(0);
    s = P32_GET(g_msg_game_paused);
    g_msg_expire_tick = clock_ticks() + 0x5a;
    strcpy(gh->msg_text, s);
    pnl->msg_pending = 1;
    hud_msg_draw();
    while (eng_next_event(&ev, ENG_EVENT_PEEK) && ev.code == 0x50) ;
    while (!eng_next_event(&ev, ENG_EVENT_PEEK) || ev.code != 0x50) ;
    eng_next_event(&ev, ENG_EVENT_WAIT);
    g_msg_expire_tick = clock_ticks() - 1;
    hud_msg_expire();
    clock_state_pop();
    g_world_active = 1;
    input_drain();      /* step 3.2b: a P pressed meanwhile is applied before the request is cleared, as before */
    g_pause_requested = 0;
}


/* The main loop: reads movement keys and mouse, updates velocities, moves, renders, flips pages, handles story
   events, menu, messages, clock.  Step 3.2b: the requests of the keyboard handler (pause, movement intent) are
   applied by input_drain right before the loop reads or overwrites them (the key reads apply them too). */
#if FIX_B1124
extern int world_clock_begin(void);
extern void world_clock_end(void);
#endif
#if FIX_B1125
extern void world_step_frame(void);
#endif
#if FIX_B1131 && !defined(__WATCOMC__)
#include "pf_pad.h"                     /* FIX_B1131: the game pad (the app reads the platform; the game gets numbers) */
#include "pf_overlay.h"
#include "padui.h"
extern int pad_move_input(int lx, int ly, int rx, int fwd, int turn, int strafe, int delay, int repeat), party_attack_all(void);
extern int pad_cursor_update(int pad_input), pad_focus_mark(int page), pad_ui_act(void), pad_overlay_describe(int *out, int max);
extern void pad_ui_input(unsigned bits, int hold);
/* lane 6.K: the wheels (src/game/world/interact.c) */
extern int pad_wheel_open(void), pad_world_held(void), pad_overlay_label(char *out, int max), g_pad_present;
extern int pad_icon_get(int mark, unsigned char *out, int max, int *w, int *h, int *key);
extern void pad_wheel_input(int rx, int ry), pad_pause_setting(int on), pad_ui_reset(void);
extern void pad_marker_setting(int on);                     /* lane 6.Q: the focus marker drawn (pad-marker) */
extern void pad_aim_setting(int tol);                       /* lane 6.R: the aim of switches and doors (pad-aim) */
extern int pad_overlay_text(int mark, char *out, int max);   /* lane 6.L: a line of the Spells list (2026-12-23) */
extern int pad_overlay_screen(void);                        /* lane 6.N: the overlay is the inventory screen's */
#include "engpad.h"                     /* lane 6.O: the pad on the game's own screens (src/engine/input/events.c) */
extern void pad_cursor_seen(void), pad_inv_after_wait(void);
/* lane 6.J: the buttons the user bound as the game's abstract ones (include/padui.h) */
static unsigned pad_abstract(const struct pf_pad *p)
{
    unsigned b = 0; int k;
    if (p->buttons & p->interact) b |= PADUI_INTERACT;
    if (p->buttons & PF_PAD_B) b |= PADUI_CANCEL;
    if (p->buttons & p->prev) b |= PADUI_PREV;
    if (p->buttons & p->next) b |= PADUI_NEXT;
    for (k = 0; k < 4; k++) if (p->buttons & p->member[k]) b |= PADUI_MEMBER(k);
    if (p->buttons & p->use) b |= PADUI_USE;            /* lane 6.K */
    if (p->buttons & p->lhand) b |= PADUI_LEFT_HAND;
    if (p->buttons & p->rhand) b |= PADUI_RIGHT_HAND;
    if (p->buttons & p->cast) b |= PADUI_CAST;          /* lane 6.L */
    if (p->buttons & p->inventory) b |= PADUI_INVENTORY;    /* lane 6.N */
    if (p->buttons & p->attack) b |= PADUI_ATTACK;
    if (p->buttons & p->sheet) b |= PADUI_SHEET;
    if (p->buttons & p->sheet_all) b |= PADUI_SHEET_ALL;
    if (p->buttons & p->menu) b |= PADUI_MENU;          /* lane 6.O */
    return b;
}
/* lane 6.K: the image slot of an overlay picture (an item's icon, the empty hand): the slot that holds it, else one this
   overlay does not use (the oldest), filled with the game's pixels (pad_icon_get) */
static int pad_image_slot(int mark, unsigned *in_use)
{
    static int slot_mark[PF_OVERLAY_IMAGES], slot_age[PF_OVERLAY_IMAGES], init, clock;
    static unsigned char pix[PF_OVL_IMAGE_MAX * PF_OVL_IMAGE_MAX];
    int k, best = -1, w = 0, h = 0, key = -1;
    if (!init) { for (k = 0; k < PF_OVERLAY_IMAGES; k++) slot_mark[k] = -1000; init = 1; }
    clock++;
    for (k = 0; k < PF_OVERLAY_IMAGES; k++) if (slot_mark[k] == mark) { slot_age[k] = clock; *in_use |= 1u << k; return k; }
    for (k = 0; k < PF_OVERLAY_IMAGES; k++) if (!(*in_use & 1u << k) && (best < 0 || slot_age[k] < slot_age[best])) best = k;
    if (best < 0) return 0;
    slot_mark[best] = mark; slot_age[best] = clock; *in_use |= 1u << best;
    if (pf_overlay_image) {
        if (pad_icon_get(mark, pix, sizeof pix, &w, &h, &key) && w <= PF_OVL_IMAGE_MAX && h <= PF_OVL_IMAGE_MAX) pf_overlay_image(best, w, h, key, pix);
        else pf_overlay_image(best, 0, 0, -1, 0);
    }
    return best;
}
/* lane 6.J: the game's overlay description to the platform; a member's mark is the glyph of the button bound to him */
static void pad_overlay_hand_over(const struct pf_pad *p)
{
    static int last_n = -1, last[PF_OVERLAY_MAX * PADOVL_INTS], last_screen; static char last_label[PF_OVL_TEXT_MAX], last_text[PF_OVERLAY_MAX][PF_OVL_TEXT_MAX];
    int d[PF_OVERLAY_MAX * PADOVL_INTS], n, k, screen; struct pf_overlay_item it[PF_OVERLAY_MAX]; unsigned mk, in_use = 0; char label[PF_OVL_TEXT_MAX];
    static char text[PF_OVERLAY_MAX][PF_OVL_TEXT_MAX];
    if (!pf_overlay_set) return;
    if (g_epad_overlay_reset) { last_n = -1; g_epad_overlay_reset = 0; }   /* lane 6.O: a screen's overlay was set meanwhile */
    n = p ? pad_overlay_describe(d, PF_OVERLAY_MAX) : 0;     /* no pad: no overlay */
    label[0] = 0;
    if (n) pad_overlay_label(label, sizeof label);          /* lane 6.K: the line of text, if the overlay has one */
    screen = pad_overlay_screen();                          /* lane 6.N: the inventory's overlay lies anywhere on the picture */
    memset(text, 0, sizeof text[0] * n);                    /* the texts of the items: a list line's text is not a function
                                                               of its mark alone (whose list, the copies left) */
    for (k = 0; k < n; k++) {
        const int *e = d + PADOVL_INTS * k;
        if (e[0] == PADOVL_TEXT || e[0] == PADOVL_TEXT_FRAMED) { if (e[1]) pad_overlay_text(e[1], text[k], PF_OVL_TEXT_MAX); else strcpy(text[k], label); }
    }
    if (n == last_n && screen == last_screen && !memcmp(d, last, sizeof d[0] * PADOVL_INTS * n) && !strcmp(label, last_label)
        && !memcmp(text, last_text, sizeof text[0] * n)) return;
    for (k = 0; k < n; k++) {
        const int *e = d + PADOVL_INTS * k;
        it[k].kind = e[0] == PADOVL_MEMBER || e[0] == PADOVL_STAR ? PF_OVL_GLYPH : e[0] == PADOVL_ICON ? PF_OVL_IMAGE
                   : e[0] == PADOVL_TEXT || e[0] == PADOVL_TEXT_FRAMED ? PF_OVL_TEXT : e[0] == PADOVL_MARK ? PF_OVL_MARK : e[0];
        it[k].glyph = e[0] == PADOVL_STAR ? PF_OVL_STAR : e[0] == PADOVL_TEXT_FRAMED ? PF_OVL_TEXT_FRAMED : 0;   /* lane 6.S: a framed text */
        it[k].text[0] = 0; it[k].screen = screen;   /* lane 6.N: the star, the screen */
        if (e[0] == PADOVL_ICON) it[k].glyph = pad_image_slot(e[1], &in_use);
        if (e[0] == PADOVL_TEXT || e[0] == PADOVL_TEXT_FRAMED) strcpy(it[k].text, text[k]);   /* lane 6.L: the line or a list line */
        if (e[0] == PADOVL_MEMBER) {
            mk = p->member[e[1] & 3];
            it[k].glyph = mk & PF_PAD_LEFT ? PF_OVL_ARROW_LEFT : mk & PF_PAD_UP ? PF_OVL_ARROW_UP : mk & PF_PAD_DOWN ? PF_OVL_ARROW_DOWN
                        : mk & PF_PAD_RIGHT ? PF_OVL_ARROW_RIGHT : PF_OVL_DIGIT_0 + 1 + (e[1] & 3);
        }
        it[k].colour = e[2]; it[k].col = e[3]; it[k].row = e[4]; it[k].w = e[5]; it[k].h = e[6];
    }
    pf_overlay_set(it, n);
    last_n = n; memcpy(last, d, sizeof d[0] * PADOVL_INTS * n); strcpy(last_label, label); last_screen = screen; memcpy(last_text, text, sizeof text[0] * n);
}
/* lane 6.N (docs/gamepad.md 7): one step of the pad on the inventory screen - src/game/ui/inventory.c inventory_loop calls it
   once per pass of its loop (g_pad_screen_step).  As a step of the main loop: the pad read, the cursor hidden or shown,
   the buttons and the highlight's direction handed over (the D-pad, else the left stick out half way: its larger axis),
   the game's action, the overlay; the step paced as a world step (2 ticks), so that hold and repeat mean the same time
   here.  Without a pad nothing (the screen's loop as the original's).  Returns 1 when a pad was read. */
extern int pad_inv_act(void), (*g_pad_screen_step)(void);
extern void pad_inv_input(int dx, int dy, int order, int delay, int repeat);
static int pad_screen_step(void)
{
    struct pf_pad pad; int dx = 0, dy = 0, lx, ly, after;
    if (!pf_pad_read || !pf_pad_read(&pad)) {
        g_pad_present = 0; g_move_forward = g_move_turn = 0; pad_cursor_update(0);
        pad_ui_input(0, 1); pad_overlay_hand_over(0);
        return 0;
    }
    after = g_epad_waited;                  /* lane 6.O: a wait of the screen (a status screen) read the pad: its pointer is the
                                               pad's, its buttons are used up here */
    if (after) { pad_cursor_seen(); g_epad_waited = 0; }
    clock_frame_mark();
    g_move_forward = g_move_turn = 0;   /* the mouse look's motion is no mouse input here (it is read by the 3D view only) */
    pad_cursor_update(pad.buttons || pad.axis[PF_PAD_LX] || pad.axis[PF_PAD_LY] || pad.axis[PF_PAD_RX] || pad.axis[PF_PAD_RY]
                      || pad.axis[PF_PAD_LTRIG] || pad.axis[PF_PAD_RTRIG]);
    g_pad_present = 1;
    if (pad.buttons & PF_PAD_LEFT) dx = -1;
    else if (pad.buttons & PF_PAD_RIGHT) dx = 1;
    else if (pad.buttons & PF_PAD_UP) dy = -1;
    else if (pad.buttons & PF_PAD_DOWN) dy = 1;
    else {
        lx = pad.axis[PF_PAD_LX]; ly = pad.axis[PF_PAD_LY];
        if ((lx < 0 ? -lx : lx) >= PF_PAD_ONE / 2 && (lx < 0 ? -lx : lx) >= (ly < 0 ? -ly : ly)) dx = lx < 0 ? -1 : 1;
        else if ((ly < 0 ? -ly : ly) >= PF_PAD_ONE / 2) dy = ly < 0 ? -1 : 1;
    }
    pad_ui_input(pad_abstract(&pad), pad.hold);
    if (after) pad_inv_after_wait();
    pad_inv_input(dx, dy, pad.doll_order, pad.step_delay, pad.step_repeat);
    pad_inv_act();
    pad_overlay_hand_over(&pad);
    clock_wait_ticks(2, 0);
    return 1;
}
#endif
void game_main_loop(void)
{
    struct eng_event ev;
    int i;
#if FIX_B1124
    int draw;
#endif
#if FIX_B1131 && !defined(__WATCOMC__)
    struct pf_pad pad;
    int pad_attack = 0, pad_on = 0, pad_holding = 0, pad_sticks_wait = 0;
#endif

#if FIX_B1131 && !defined(__WATCOMC__)
    g_pad_screen_step = pad_screen_step;        /* lane 6.N: the pad on the inventory screen */
#endif
    input_drain();
    gd->move_intent_a = -1;
    mouse_poll_move_input();
    g_move_limit = 0xa0;
    g_move_limit_1 = 0x50;
    g_move_limit_2 = 0xa0;
    g_move_limit_3 = 0xa0;
    g_move_limit_4 = 0x50;
    g_move_limit_5 = 0x50;
    input_drain();
    g_pause_requested = 0;
    clock_ticks();
    for (;;) {
        g_move_forward = 0;
        g_move_turn = 0;
        g_move_strafe = 0;
        mouse_poll_move_input();
#if FIX_B1131 && !defined(__WATCOMC__)
        /* FIX_B1131 (docs/fixes.md): the pad, once per world step where the mouse look is read - the sticks merged into
           the movement of this step, the Attack button kept for the click dispatch below; without a pad nothing */
        pad_attack = 0;
        pad_on = pf_pad_read && pf_pad_read(&pad);
        if (pad_on) {
            int after = g_epad_waited;          /* lane 6.O: one of the game's screens read the pad since the last step (a
                                                   message, the dialogue, the menu bar ...): the pointer it put is no mouse
                                                   input, the buttons held now are used up for the 3D view */
            if (after) { pad_cursor_seen(); g_epad_waited = 0; }
            /* lane 6.J: the cursor hidden at pad input (a stick out of its dead zone, any button), shown at mouse input -
               read here, where the movement globals still hold the mouse's alone */
            pad_cursor_update(pad.buttons || pad.axis[PF_PAD_LX] || pad.axis[PF_PAD_LY] || pad.axis[PF_PAD_RX] || pad.axis[PF_PAD_RY]
                              || pad.axis[PF_PAD_LTRIG] || pad.axis[PF_PAD_RTRIG]);
            g_pad_present = 1;
            pad_pause_setting(pad.pause);               /* lane 6.K: the option (the options screen's choice holds) */
            pad_marker_setting(pad.marker);             /* lane 6.Q: the focus marker, by default not drawn */
            pad_aim_setting(pad.aim);                   /* lane 6.R: A on a switch or a door only when aimed at */
            /* the wheels are pointed with the left stick (the owner, 2026-12-23: the right thumb holds Use or Cast) or the
               right one (the Weapons wheel, opened with the D-pad by the left thumb): the one pushed further (the left one
               of equals) - a left stick that rests just out of its dead zone does not take the right one's pointing */
            if (pad.axis[PF_PAD_LX] * pad.axis[PF_PAD_LX] + pad.axis[PF_PAD_LY] * pad.axis[PF_PAD_LY]
                >= pad.axis[PF_PAD_RX] * pad.axis[PF_PAD_RX] + pad.axis[PF_PAD_RY] * pad.axis[PF_PAD_RY]) pad_wheel_input(pad.axis[PF_PAD_LX], pad.axis[PF_PAD_LY]);
            else pad_wheel_input(pad.axis[PF_PAD_RX], pad.axis[PF_PAD_RY]);
            /* while a wheel is open the sticks point and do not move the party; after it closed they move it again
               once both are back in the middle (a release that used the pointed item leaves the stick out: no step) */
            if (pad_wheel_open()) pad_sticks_wait = 1;
            else if (!pad.axis[PF_PAD_LX] && !pad.axis[PF_PAD_LY] && !pad.axis[PF_PAD_RX] && !pad.axis[PF_PAD_RY]) pad_sticks_wait = 0;
            pad_ui_input(pad_abstract(&pad), pad.hold);
            if (after) pad_ui_after_screen();
            if (pad_world_held()) {
                /* lane 6.K: a wheel or the chooser open and the option on - the world stops (as game_pause holds it: the
                   world inactive, the clock stopped) while the pad's buttons act; the picture stays, the platform draws
                   the overlay over it; the step's pace and its Space latch as the loop's */
                if (!pad_holding) { g_world_active = 0; clock_state_push(0); pad_holding = 1; }
                pad_move_input(0, 0, 0, 0, 0, 0, 0, 0);
                clock_frame_mark();
                clock_wait_ticks(2, 0);
                pad_ui_act();
                pad_overlay_hand_over(&pad);
                hud_draw_party_panels(1);
                hud_msg_draw();
                hud_msg_expire();
                if (pf_key_take_space()) g_mouse_toggle_request = 1;
                continue;
            }
            if (pad_holding) { clock_state_pop(); g_world_active = 1; pad_holding = 0; input_drain(); }
            /* lane 6.K: with a wheel open the sticks point at its segments: no walk, no turn (pad-pause 0); after it closed
               not until they were back in the middle (pad_sticks_wait) */
            pad_move_input(pad_sticks_wait ? 0 : pad.axis[PF_PAD_LX], pad_sticks_wait ? 0 : pad.axis[PF_PAD_LY], pad_sticks_wait ? 0 : pad.axis[PF_PAD_RX], pad.forward, pad.turn, pad.strafe, pad.step_delay, pad.step_repeat);
            pad_attack = (pad.buttons & pad.attack) != 0;
        } else {
            pad_move_input(0, 0, 0, 0, 0, 0, 0, 0);     /* no pad (unplugged): the sticks' memory back to the centre */
            pad_cursor_update(0);                       /* the mouse shows the cursor again */
            g_pad_present = 0;
            pad_ui_reset(); pad_sticks_wait = 0;        /* lane 6.K: no wheel, no chooser */
            if (pad_holding) { clock_state_pop(); g_world_active = 1; pad_holding = 0; }
            pad_overlay_hand_over(0);
        }
#endif
        eng_next_event(&ev, ENG_EVENT_PEEK);
        switch ((unsigned short)ev.code) {
        case 0x53:
            save_quick_save();
            break;
        case 0x149:
            if (pf_key_is_down(0x48)) { gd->move_intent_a = 4; gd->move_intent_b = 1; }
            else if (pf_key_is_down(0x50)) { gd->move_intent_a = 5; gd->move_intent_b = 1; }
            else { gd->move_intent_a = 1; gd->move_intent_b = 1; }
            break;
        case 0x147:
            if (pf_key_is_down(0x48)) { gd->move_intent_a = 4; gd->move_intent_b = -1; }
            else if (pf_key_is_down(0x50)) { gd->move_intent_a = 5; gd->move_intent_b = -1; }
            else { gd->move_intent_a = 1; gd->move_intent_b = -1; }
            break;
        case 0x148:
            if (pf_key_is_down(0x47)) { gd->move_intent_a = 4; gd->move_intent_b = -1; }
            else if (pf_key_is_down(0x49)) { gd->move_intent_a = 4; gd->move_intent_b = 1; }
            else { gd->move_intent_a = 0; gd->move_intent_b = -1; }
            break;
        case 0x150:
            if (pf_key_is_down(0x47)) { gd->move_intent_a = 5; gd->move_intent_b = -1; }
            else if (pf_key_is_down(0x49)) { gd->move_intent_a = 5; gd->move_intent_b = 1; }
            else { gd->move_intent_a = 0; gd->move_intent_b = 1; }
            break;
        case 0x14d:
        case 0x151:
            gd->move_intent_a = 2; gd->move_intent_b = 1;
            break;
        case 0x14b:
        case 0x14f:
            gd->move_intent_a = 2; gd->move_intent_b = -1;
            break;
        case 0x14c:
            memset(g_move_vel, 0, 12);
            gd->move_intent_a = -1;
            break;
        case 0x52:
            if (pf_shift_state(3)) save_quick_load();
            break;
        case 0x54:
            sprintf(g_text_buf, P32_GET(g_fmt_time_of_day), gvr->time_of_day >> 16, ((gvr->time_of_day >> 16) + 1) % 24);
            g_msg_expire_tick = clock_ticks() + 0x5a;
            strcpy(gh->msg_text, g_text_buf);
            pnl->msg_pending = 1;
            hud_msg_draw();
            break;
        }
        input_drain();
        if (g_pause_requested) game_pause();
        input_drain();
        i = 0;
        if (gd->move_intent_a > -1) {
            if (gd->move_intent_a == 4 && g_move_vel[4] == 0) g_move_vel[4] = abs(g_move_vel[0]) * gd->move_intent_b;
            if (gd->move_intent_a == 5 && g_move_vel[5] == 0) g_move_vel[5] = abs(g_move_vel[5]) * gd->move_intent_b;
            g_move_vel[gd->move_intent_a] += gd->move_intent_b * g_move_accel[gd->move_intent_a];
            move_clamp_axis(gd->move_intent_a);
            if (gd->move_intent_a == 4) {
                g_move_vel[0] = abs(g_move_vel[4]);
                g_move_vel[0] = -g_move_vel[0];
                g_move_vel[1] = g_move_vel[4];
                move_clamp_axis(0);
                i = 2;
                move_clamp_axis(1);
            }
            if (gd->move_intent_a == 5) {
                g_move_vel[0] = abs(g_move_vel[5]);
                g_move_vel[1] = g_move_vel[5];
                move_clamp_axis(0);
                i = 2;
                move_clamp_axis(1);
            }
        }
        for (; i < 5; i++) {
            if (i != gd->move_intent_a || gd->move_intent_b * g_move_vel[i] < 0) {
                if (g_move_vel[i] > 0) {
                    g_move_vel[i] -= g_move_decel[i];
                    if (g_move_vel[i] < 0) g_move_vel[i] = 0;
                } else if (g_move_vel[i] < 0) {
                    g_move_vel[i] += g_move_decel[i];
                    if (g_move_vel[i] > 0) g_move_vel[i] = 0;
                }
            }
        }
        if (g_move_forward || g_move_turn || g_move_strafe) {
            g_move_turn = (short)((unsigned)(g_move_turn * 10) >> 3);
            g_move_forward = (short)((unsigned)(g_move_forward * 20) >> 3);
        } else {
            g_move_strafe = g_move_vel[2];
            g_move_turn = (short)((unsigned)(g_move_vel[1] * 20) >> 3);
            g_move_forward = (short)((unsigned)((g_move_vel[3] + g_move_vel[0]) * 20) >> 3);
        }
        input_drain();
        gd->move_intent_a = -1;
        clock_frame_mark();
#if FIX_B1124
        draw = world_clock_begin();     /* FIX_B1124 (docs/fixes.md): a frame for this step unless the clock is behind */
#endif
        party_expire_hand_timers();
        party_expire_effects();
        hud_expire_spell_panels();
        party_motion_update();
        door_anim_step();
#if FIX_B1124
        if (draw) {
#endif
#if FIX_B1125
        world_step_frame();             /* FIX_B1125: the main loop's frame steps the world, a redraw of the rules no longer */
#else
        world_step_and_render();
#endif
#if FIX_B1131 && !defined(__WATCOMC__)
        if (pad_on) pad_focus_mark(g_draw_page);     /* lane 6.J: the interact focus of this frame, its marker */
#endif
#if FIX_B1130 && !defined(__WATCOMC__)
        if (draw != 2) {                /* FIX_B1130: 2 - the frame is not shown, the platform shows the frames between
                                           the steps (world_clock_end) */
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        }
#else
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
#endif
        hud_draw_party_panels(1);
#if FIX_B1124
        } else world_step_unrendered();   /* the step without a frame: nothing drawn, the shown page stays */
#endif
        snd_sfx_flush_queue();
        snd_update_ambient();
#if FIX_B1124
        world_clock_end();              /* the wait below ends when the next step is due */
#endif
        clock_wait_ticks(2, 0);
        if (g_pending_story_event) story_event_dispatch();
        if (g_menu_request) game_menu();
        ui_click_dispatch();
#if FIX_B1131 && !defined(__WATCOMC__)
        if (pad_attack) party_attack_all();     /* FIX_B1131: held, it repeats as the hands become ready */
        if (pad_on) { pad_ui_act(); pad_overlay_hand_over(&pad); }   /* lane 6.J: interact, pick up; the chooser's overlay */
#endif
        hud_msg_draw();
        hud_msg_expire();
        clock_advance_time();
        if (g_view_spin) {
            if (g_opt_step_movement) gvr->party_facing = (gvr->party_facing + 0x5a) % 360;
            else gvr->party_facing = (gvr->party_facing + 0xf) % 360;
        }
        script_run_timed_triggers();
        if (g_mouse_toggle_request || pf_key_take_space()) {
            mouse_toggle_capture();
            g_mouse_toggle_request = 0;
        }
    }
}

/* gfx_clear_both_pages: src/engine/gfx/clear.c (lane 4.M1) */

#include "pf_file.h"

/* At start-up checks the free disk space (pf_disk_free) and prints a warning (or exits when under 2 MB) through DOS. */
void sys_check_disk_space(void)
{
    struct eng_event ev;
    unsigned free;
    if (pf_disk_free(&free) == 0) {
        if (free < 0x200000) {
            pf_dos_print(P32_GET(g_msg_disk_low_1));
            pf_dos_print(P32_GET(g_msg_disk_low_2));
            pf_dos_print(P32_GET(g_msg_disk_low_3));
            exit(1);
        }
        if (free < 0x306000) {
            pf_dos_print(P32_GET(g_msg_disk_warn_1));
            pf_dos_print(P32_GET(g_msg_disk_warn_2));
            pf_dos_print(P32_GET(g_msg_disk_warn_3));
            pf_dos_print(P32_GET(g_msg_disk_warn_4));
            pf_dos_print(P32_GET(g_msg_disk_warn_5));
            pf_dos_print(P32_GET(g_msg_disk_warn_6));
            pf_dos_print(P32_GET(g_msg_press_any_key));
            eng_next_event(&ev, ENG_EVENT_WAIT);
        }
    } else {
        pf_dos_print(P32_GET(g_msg_disk_unknown_1));
        pf_dos_print(P32_GET(g_msg_disk_unknown_2));
        pf_dos_print(P32_GET(g_msg_disk_unknown_3));
        pf_dos_print(P32_GET(g_msg_disk_unknown_4));
        pf_dos_print(P32_GET(g_msg_disk_unknown_5));
        pf_dos_print(P32_GET(g_msg_disk_unknown_6));
        pf_dos_print(P32_GET(g_msg_disk_unknown_7));
        eng_next_event(&ev, ENG_EVENT_WAIT);
    }
}

/* Starts the game: opens resources, sets video mode, loads options, game data, party (or runs intro and
   title), palette, music and mouse, then enters the start level. */
void game_init(int arg)
{
    int r;
    sys_register_hooks();   /* step 3.13: the engine's services for the platform and res (src/engine/core/hostreg.c) */
    cine_story_register(); pointer_register(); scene_ops_register();   /* step 3.9z: the game's hooks into the engine */
    clock_set_tick_hook(clock_tick_hook);   /* before sys_init installs the timer interrupt: every tick runs the hook */
    sys_init("RES", 0xb);
    if (!P32_GET(g_cfg)->intro_done) sys_check_disk_space();
    ui_set_msgbox_style("Ravenloft", 1, 0x3c);
    gfx_set_mode(3);
    memset(g_palette, 0, 0x300);
    gfx_set_palette(g_palette);
    gfx_clear_both_pages();
    options_load();
    snd_music_set_volume(0x5a);
    r = pf_file_exists("CHARS", 0);
    gw->text_fd = pf_file_open_read("t");
    res_load_game_data();
    sintab_load();
    if (!r) front_intro_and_title();
    else {
        party_load_chars();
        gfx_clear_both_pages();
    }
    pal_load(g_palette, 0, g_palette_set, "COLORS", 0x100);
    gfx_set_palette(g_palette);
    sys_quit_enable();
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    res_load(gd->res_base_hud + 0x2c, 0);
    res_lock(gd->res_base_hud + 0x2c, 0);
    gvr->time_of_day = 0xe0000;
    if (r) {
        mouse_init_cursor();
        pnt->mouse.page = g_draw_page ^ 1;
        cursor_show();
        level_enter(arg);
    }
    g_clock_running = 1;
}

/* Shuts down: hides cursor, frees tables, shuts down sound and input and calls exit(code), restoring text mode
   unless code is 10 or 12. */
void game_exit(int code)
{
    mouse_refresh_cursor();
    pf_mem_free(P32_GET(g_sintab_block_a));
    pf_mem_free(P32_GET(g_sintab_block_b));
    sintab_free();
    sys_shutdown_devices();
    if (code != 10 && code != 12) gfx_set_mode(0xff);
    exit(code);
}

/* Program entry (CODE.2).  Clears the view and ray-caster state and the first four quest flag words, puts the party
   at the centre of cell (start_x, start_y) facing start_facing in level start_level, and starts the game.  The
   defaults are level 0x16, cell (4, 4), facing 270 degrees; four environment variables of obscured names
   (ALSIU, KHSSDKJ, CANLW, SEPVON: level, x, y, facing) override them (a developer start-up hook).  Then game_init loads
   everything, the pending story event 9999 (0x270f) runs, and the main loop runs until the game exits. */
void main(void)
{
    int start_level, start_x, start_y, start_facing;
    start_level = 0x16;
    start_x = 4;
    start_y = 4;
    start_facing = 0x10e;
    if (getenv("ALSIU")) {
        start_level = atoi(getenv("ALSIU"));
        start_x = atoi(getenv("KHSSDKJ"));
        start_y = atoi(getenv("CANLW"));
        start_facing = atoi(getenv("SEPVON"));
    }
    cam->view_param_a = 0;
    cam->view_scale = 0;
    cam->view_cos = 0;
    cam->view_sin = 0;
    cam->ray_origin_x = 0;
    cam->ray_origin_y = 0;
    cam->ray_column_base = 0;
    cam->ray_step_a = 0;
    cam->ray_step_c = 0;
    cam->ray_x = 0;
    cam->ray_y = 0;
    cam->ray_step_b = 0;
    cam->ray_aux_offset = 0;
    gw->ray_aux_y = 0;
    gw->ray_aux_x = 0;
    g->quest_flags[0] = 0;
    g->quest_flags[1] = 0;
    g->quest_flags[2] = 0;
    g->quest_flags[3] = 0;
    gw->party_x = start_x << 16 | 0x8000;        /* 16.16: the centre of the cell */
    gw->party_y = start_y << 16 | 0x8000;
    gvr->party_facing = start_facing;
    game_init(start_level);
    g_pending_story_event = 0x270f;
    game_main_loop();
    game_exit(-1);
}
