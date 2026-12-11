/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#if FIX_B1122
extern void rng_draw_seed(unsigned); extern int rng_draw_next(void);   /* FIX_B1122: the drawing generator (src/core/rng.c) */
#endif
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
#include "c2svc.h"
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2text.h"
#include "c2view.h"
#include "c2world.h"
#include "c2lib.h"
#include <stdlib.h>
#include <string.h>
/* @fragment CODE2:m2c0c0:4 */

extern int g_msg_expire_tick;
extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_draw_page; 
/* Posts a one-line message: copies it to the message buffer, sets its expiry 90 ticks ahead and marks it
   pending. */
void hud_msg_post(const char *text)
{
    g_msg_expire_tick = clock_ticks() + 0x5a;
    strcpy(gh->msg_text, text);
    pnl->msg_pending = 1;
}

/* Draws the pending message into the message strip below the view and copies it to the other page. */
void hud_msg_draw(void)
{
    if (pnl->msg_pending) {
        gfx_set_draw_page(g_draw_page);
        gfx_draw_image(0, 0x106, 0x20, P32_GET(gw->msgline_saved_rect));
        text_draw_at(0x107, 0x22, gh->msg_text, 1);
        gfx_page_copy_region(g_draw_page, 0x106, 0x20, 0xc, 0x100);
        pnl->msg_pending = 0;
    }
}

void hud_msg_expire(void);
/* Draws a pending message, then clears an expired one. */
void hud_msg_update(void) { hud_msg_draw(); hud_msg_expire(); }

/* When the message deadline has passed, restores the message strip and marks no message. */
void hud_msg_expire(void)
{
    if (clock_ticks() > g_msg_expire_tick) {
        gfx_set_draw_page(g_draw_page);
        gfx_draw_image(0, 0x106, 0x20, P32_GET(gw->msgline_saved_rect));
        g_msg_expire_tick = -1;
        gfx_page_copy_region(g_draw_page, 0x106, 0x20, 0xc, 0x100);
    }
}
/* @modular CODE2 */
/* @fragment CODE2:m2c0c0:7 */

/* Draws the ornamental stone frame (corner, edge and fill tiles with random variants) around a rectangle
   rounded to 32 x 16 units on page win. */
void ui_draw_stone_frame(int page, int x, int y, int w, int h)
{
    int i, j;
    if (w < 0x40) w = 0x40;
    if (h < 0x50) h = 0x50;
    w = w + 0x1f & ~0x1f;
    h = h + 0xf & ~0xf;
    res_load(gd->res_base_hud + 0x29, 0);
    res_load(gd->res_base_hud + 0x2a, 0);
    res_load(gd->res_base_hud + 0x2b, 0);
    pagestack_push(page);
    gfx_draw_res_clip(8, x - 0x10, y - 8, gd->res_base_hud + 0x29, 0);
    gfx_draw_res_clip(4, x + w, y - 8, gd->res_base_hud + 0x29, 0);
    gfx_draw_res_clip(7, x + w, y + h, gd->res_base_hud + 0x29, 0);
    gfx_draw_res_clip(0xb, x - 0x10, y + h, gd->res_base_hud + 0x29, 0);
    gfx_draw_res_clip(0, x + (w - 0x40) / 2, y - 0x20, gd->res_base_hud + 0x2a, 0);
    gfx_draw_res_clip(1, x + (w - 0x40) / 2, y + h, gd->res_base_hud + 0x2a, 0);
    gfx_draw_res_clip(0, x + w, (h - 0x50) / 2 + y, gd->res_base_hud + 0x2b, 0);
#if FIX_B1122
    /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator */
    for (j = 0; j < h; j += 8) gfx_draw_res_clip(((unsigned)rng_draw_next() * 2 >> 15) + 9, x - 0x10, y + j, gd->res_base_hud + 0x29, 0);
    for (j = 0; j < (h - 0x50) / 2; j += 8) {
        gfx_draw_res_clip(((unsigned)rng_draw_next() * 2 >> 15) + 5, x + w, y + j, gd->res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_draw_next() * 2 >> 15) + 5, x + w, y + h - 8 - j, gd->res_base_hud + 0x29, 0);
    }
    for (i = 0; i < (w - 0x40) / 2; i += 0x10) {
        gfx_draw_res_clip(((unsigned)rng_draw_next() * 2 >> 15) + 0xc, x + i, y - 8, gd->res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_draw_next() * 2 >> 15) + 0xc, x + w - 0x10 - i, y - 8, gd->res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_draw_next() * 2 >> 15) + 0xe, x + i, y + h, gd->res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_draw_next() * 2 >> 15) + 0xe, x + w - 0x10 - i, y + h, gd->res_base_hud + 0x29, 0);
    }
    for (i = 0; i < w; i += 0x10)
        for (j = 0; j < h; j += 8) gfx_draw_res_clip((unsigned)rng_draw_next() * 4 >> 15, x + i, y + j, gd->res_base_hud + 0x29, 0);
#else
    for (j = 0; j < h; j += 8) gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 9, x - 0x10, y + j, gd->res_base_hud + 0x29, 0);
    for (j = 0; j < (h - 0x50) / 2; j += 8) {
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 5, x + w, y + j, gd->res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 5, x + w, y + h - 8 - j, gd->res_base_hud + 0x29, 0);
    }
    for (i = 0; i < (w - 0x40) / 2; i += 0x10) {
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 0xc, x + i, y - 8, gd->res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 0xc, x + w - 0x10 - i, y - 8, gd->res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 0xe, x + i, y + h, gd->res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 0xe, x + w - 0x10 - i, y + h, gd->res_base_hud + 0x29, 0);
    }
    for (i = 0; i < w; i += 0x10)
        for (j = 0; j < h; j += 8) gfx_draw_res_clip((unsigned)rng_next() * 4 >> 15, x + i, y + j, gd->res_base_hud + 0x29, 0);
#endif
    pagestack_pop();
}

#include "chars.h"
extern void gfx_page_show_back(void);
extern void gfx_draw_res(int, int, int, int, int), snd_play_voice(int), gfx_page_show(int), ui_click_flush(void), snd_sfx_stop(void);

extern int g_draw_page, g_speech_voice; extern short g_move_panel_active, g_view_zone_active;
/* Party member i says string s: word-wrapped text in a stone bubble with the member's portrait and voice, then
   waits for a click. */
void hud_party_say(int member, int string_no)
{
    char *text; int lines, portrait;
    text = eng_mem_alloc(0x800);
    memset(text, 0, 0x800);
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
    res_string_get(g_text_buf, string_no);
    dialogue_expand_alternatives(g_text_buf, text, 0x800);
    lines = gfx_draw_text_wrapped(1, 0x7e, 0x55, 0xc, 0x96, text, 1);
    lines++;
    portrait = g->party[member].sex * 0x17 + gd->res_base_portraits + g->party[member].face;
    if (g->party[member].status & 0x100) portrait += 0x2e;
    ui_draw_stone_frame(g_draw_page, 0x20, 0x50, lines * 0xc + 0x5e, 0xa0);
    gfx_draw_res(0, 0x24, 0x86, portrait, 1);
    gfx_draw_text_wrapped(1, 0x7e, 0x55, 0xc, 0x96, text, 1);
    if (g_speech_voice) snd_play_voice(gd->snd_base_dialogue + g_speech_voice);
    gfx_page_show(g_draw_page);
    g_move_panel_active = 0;
    g_view_zone_active = 0;
    g_draw_page ^= 1;
    clock_wait_ticks(9, 0);
    while (mouse_poll_buttons()) ;
    while (!mouse_poll_buttons()) ;
    while (mouse_poll_buttons()) ;
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_page_show_back();
    ui_click_flush();
    if (g_speech_voice) {
        snd_sfx_stop();
        g_speech_voice = 0;
    }
    eng_mem_free(text);
}
/* @modular CODE2 */
/* @fragment CODE2:m2c0c0:11 */


/* Clears the two spell panel deadlines when they pass and sets the panel state to redraw. */
void hud_expire_spell_panels(void)
{
    unsigned now = clock_game_ticks();
    if (pnl->spellpanel_busy_until[0] && now >= pnl->spellpanel_busy_until[0]) { pnl->spellpanel_busy_until[0] = 0; if (pnl->spellpanel_open[0]) pnl->spellpanel_open[0] = 2; }
    if (pnl->spellpanel_busy_until[1] && now >= pnl->spellpanel_busy_until[1]) { pnl->spellpanel_busy_until[1] = 0; if (pnl->spellpanel_open[1]) pnl->spellpanel_open[1] = 2; }
}
/* @modular CODE2 */
/* @fragment CODE2:m2c0c0:15 */


extern P32T(void) g_frame_strip_left; extern P32T(void) g_frame_strip_right; extern int g_view_frame_piece_row[12], g_view_frame_piece_col[12], g_palette_set;
/* Redraws the frame around the 3D view: two saved side strips and twelve frame pieces for the current palette
   set. */
void hud_draw_view_frame(void)
{
    int k;
    gfx_draw_image(0, 0, 0x20, P32_GET(g_frame_strip_left));
    gfx_draw_image(0, 0x104, 0x20, P32_GET(g_frame_strip_right));
    for (k = 0; k < 12; k++)
        gfx_draw_image(k, g_view_frame_piece_row[k], g_view_frame_piece_col[k], res_get(gd->res_base_hud + 3 + g_palette_set * 3, 0));
}
/* @modular CODE2 */
/* @fragment CODE2:m2c0c0:17 */

#include "world.h"
extern int member_hand_usable(int, int);
extern unsigned char g_active_hand;
/* Draws the hand button h of member i (item picture or bare-hand glyph) tinted by state, with selection frame
   and the cooldown counter. */
void hud_draw_hand_button(int i, int h, int st)
{
    int y, it, glyph;
    y = h * 0x21 + 4 + i % 2 * 0x35 + i / 2 * 0xd3;
    gfx_rect_fill(0x114, y, 0x20, 0x10, 0);
    if (st == -1) {
        st = 2;
        if (g->party[i].hand_cooldown[h] || (g->party[i].status & 0xf240)) st = 0;
        else if (g->party[i].status & 0x2000) st = 1;
    }
    if (g_detect_magic_count && g->party[i].inv[SLOT_HAND0 + h] != -1) {
        if (P32_GET(gw->item_types)[g->party[i].inv[SLOT_HAND0 + h]].enchantment) st = 5;
        if (P32_GET(gw->item_types)[g->party[i].inv[SLOT_HAND0 + h]].magic) st = 5;
    }
    if (!member_hand_usable(i, h)) st = 0;
    it = g->party[i].inv[SLOT_HAND0 + h];
    if (it != -1) {
        if (h == 0 && (unsigned)it >= 0x7e && (unsigned)it < 0x86) gfx_image_mirror(h, res_get(P32_GET(gw->item_types)[it].icon, 1));
        gfx_draw_res_remap(0, 0x114, y, P32_GET(gw->item_types)[it].icon, 1, g_status_tint_0_2 + st * 0x100);
        if (h == 0 && (unsigned)it >= 0x7e && (unsigned)it < 0x86) gfx_image_mirror(h, res_get(P32_GET(gw->item_types)[it].icon, 1));
    } else {
        glyph = (pnl->hand_glyph_mask[g->party[i].sex] & 1 << g->party[i].face) != 0;
        if (h == 1) gfx_image_mirror(glyph, res_get(gd->res_base_hud + 0x2d, 0));
        gfx_draw_res_remap(glyph, 0x114, y, gd->res_base_hud + 0x2d, 0, g_status_tint_0_2 + st * 0x100);
        if (h == 1) gfx_image_mirror(glyph, res_get(gd->res_base_hud + 0x2d, 0));
    }
    if (g_active_hand / 2 == i && g_active_hand % 2 == h) gfx_draw_frame(0x114, y, 0x20, 0x10, 0x43);
    if (g->party[i].hand_ready[h]) {
        if (clock_game_ticks() > g->party[i].hand_ready[h]) g->party[i].hand_ready[h] = 0;
        else {
            gfx_draw_res(0, 0x114, y, gd->res_base_hud + 0x5c, 0);
            text_draw_centred(0x120, y, 0x10, str_int_to_dec(g->party[i].last_damage[h]), 0);
        }
    }
}
/* @modular CODE2 */
int party_status_icon(int i);
/* @fragment CODE2:m2c0c0:22 */


/* Redraws the dirty member panels: dead marker or portrait with tint, health bar, condition frames, class icon
   and both hand buttons, then copies each to the other page. */
void hud_draw_party_panels(int flip)
{
    int k, y, vis, p, r, face, pct, yy, x;
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 4; k++) {
        if (!pnl->portrait_dirty[k]) continue;
        y = k % 2 * 0x35;
        pnl->portrait_dirty[k] = 0;
        y += k / 2 * 0xd3;
        vis = 1;
        if (k < 2 && pnl->spellpanel_open[0]) vis = 0;
        if (k >= 2 && pnl->spellpanel_open[1]) vis = 0;
        if (g->party[k].status & 0x8000) {
            p = gd->res_base_hud + 0x10 + g_palette_set;
            if (vis) gfx_draw_resource_picture(0x113, y + 2, p, 0);
            else gfx_draw_picture_part(0x113, y + 2, 0, 0x23, res_get(p, vis));
        } else {
            if (vis) {
                r = party_status_icon(k);
                face = g->party[k].face + (g->party[k].sex * 0x17 + gd->res_base_portraits);
                if (g->party[k].status & 0x100) face += 0x2e;
                gfx_draw_res(0, 0x136, y + 1, gd->res_base_hud + 0x24 + g_palette_set, 0);
                gfx_draw_res_remap(0, 0x138, y + 4, face, 1, g_status_tint_0_2 + r * 0x100);
                if (g->party[k].status < 0x4000) {
                    pct = (party_effective_hp(k) * 0x50 + (g->party[k].hp_max >> 1)) / g->party[k].hp_max;
                    yy = y + 0x30;
                    if (pct > 0x50) gfx_rect_fill(0x138, yy, 0x50, 4, 0x1b);
                    else {
                        x = 0x50 - pct + 0x138;
                        if (pct > 0x14) gfx_rect_fill(x, yy, pct, 4, 0x43);
                        else gfx_rect_fill(x, yy, pct, 4, 0x57);
                    }
                }
                if (g->party[k].effects) gfx_draw_frame(0x138, y + 4, 0x50, 0x30, 0x43);
                if (g->party[k].status & 0x1e00) gfx_draw_frame(0x139, y + 5, 0x4e, 0x2e, 0x53);
                if (g->party[k].hand_ready[2]) {
                    gfx_draw_res(0, 0x138, y + 4, gd->res_base_hud + 0x5b, 0);
                    text_draw_centred(0x15c, y + 4, 0x30, str_int_to_dec(g->party[k].last_damage[2]), 0);
                }
            }
            if (pnl->spellpanel_open[k / 2] && pnl->spellpanel_member[k / 2] == k) hud_draw_caster_icon(k, 4);
            else hud_draw_caster_icon(k, party_status_icon(k));
            hud_draw_hand_button(k, 0, -1);
            hud_draw_hand_button(k, 1, -1);
        }
        if (flip) gfx_page_copy_region(g_draw_page, 0x113, y, 0x7d, 0x35);
    }
    if (pnl->spellpanel_open[0] == 2) spellpanel_draw(0, flip);
    if (pnl->spellpanel_open[1] == 2) spellpanel_draw(1, flip);
}
