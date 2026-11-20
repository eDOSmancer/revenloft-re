/* @modular CODE2 */
#include "bssalign.h"
#include "records.h"
extern struct party_member g_party[4];
extern char g_msg_text[2048];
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
#define g_member0_flags (*(unsigned char (*)[568])((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */
#include <stdlib.h>
/* @fragment CODE2:m2c0c0:4 */

char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int clock_ticks(void);
extern int g_msg_expire_tick; extern unsigned char g_msg_pending; extern char g_msg_text[2048];
/* Posts a one-line message: copies it to the message buffer, sets its expiry 90 ticks ahead and marks it
   pending. */
void hud_msg_post(const char *text)
{
    g_msg_expire_tick = clock_ticks() + 0x5a;
    strcpy(g_msg_text, text);
    g_msg_pending = 1;
}

extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void text_draw_at(int, int, void *, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern unsigned char g_msg_pending; extern int g_draw_page, g_msgline_saved_rect; extern char g_msg_text[2048];
/* Draws the pending message into the message strip below the view and copies it to the other page. */
void hud_msg_draw(void)
{
    if (g_msg_pending) {
        gfx_set_draw_page(g_draw_page);
        gfx_draw_image(0, 0x106, 0x20, g_msgline_saved_rect);
        text_draw_at(0x107, 0x22, g_msg_text, 1);
        gfx_page_copy_region(g_draw_page, 0x106, 0x20, 0xc, 0x100);
        g_msg_pending = 0;
    }
}

#define clock_ticks ((unsigned (*)(void))clock_ticks)
 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;

void hud_msg_expire(void);
/* Draws a pending message, then clears an expired one. */
void hud_msg_update(void) { hud_msg_draw(); hud_msg_expire(); }

 extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_image(int, int, int, int); extern void gfx_page_copy_region(int, int, int, int, int);
extern int g_msg_expire_tick; extern int g_draw_page, g_msgline_saved_rect;


/* When the message deadline has passed, restores the message strip and marks no message. */
void hud_msg_expire(void)
{
    if (clock_ticks() > g_msg_expire_tick) {
        gfx_set_draw_page(g_draw_page);
        gfx_draw_image(0, 0x106, 0x20, g_msgline_saved_rect);
        g_msg_expire_tick = -1;
        gfx_page_copy_region(g_draw_page, 0x106, 0x20, 0xc, 0x100);
    }
}
/* @modular CODE2 */
#undef clock_ticks
int rng_next(void);
void res_string_get(unsigned char *buf, int string_no);
/* @fragment CODE2:m2c0c0:7 */

int rng_next(void);
extern void pagestack_push(int), gfx_draw_res_clip(int, int, int, int, int);
extern int g_res_base_hud;
/* Draws the ornamental stone frame (corner, edge and fill tiles with random variants) around a rectangle
   rounded to 32 x 16 units on page win. */
void ui_draw_stone_frame(int page, int x, int y, int w, int h)
{
    int i, j, k, e;
    if (w < 0x40) w = 0x40;
    if (h < 0x50) h = 0x50;
    w = w + 0x1f & ~0x1f;
    h = h + 0xf & ~0xf;
    res_load(g_res_base_hud + 0x29, 0);
    res_load(g_res_base_hud + 0x2a, 0);
    res_load(g_res_base_hud + 0x2b, 0);
    pagestack_push(page);
    gfx_draw_res_clip(8, x - 0x10, y - 8, g_res_base_hud + 0x29, 0);
    gfx_draw_res_clip(4, x + w, y - 8, g_res_base_hud + 0x29, 0);
    gfx_draw_res_clip(7, x + w, y + h, g_res_base_hud + 0x29, 0);
    gfx_draw_res_clip(0xb, x - 0x10, y + h, g_res_base_hud + 0x29, 0);
    gfx_draw_res_clip(0, x + (w - 0x40) / 2, y - 0x20, g_res_base_hud + 0x2a, 0);
    gfx_draw_res_clip(1, x + (w - 0x40) / 2, y + h, g_res_base_hud + 0x2a, 0);
    gfx_draw_res_clip(0, x + w, (h - 0x50) / 2 + y, g_res_base_hud + 0x2b, 0);
    for (j = 0; j < h; j += 8) gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 9, x - 0x10, y + j, g_res_base_hud + 0x29, 0);
    for (j = 0; j < (h - 0x50) / 2; j += 8) {
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 5, x + w, y + j, g_res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 5, x + w, y + h - 8 - j, g_res_base_hud + 0x29, 0);
    }
    for (i = 0; i < (w - 0x40) / 2; i += 0x10) {
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 0xc, x + i, y - 8, g_res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 0xc, x + w - 0x10 - i, y - 8, g_res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 0xe, x + i, y + h, g_res_base_hud + 0x29, 0);
        gfx_draw_res_clip(((unsigned)rng_next() * 2 >> 15) + 0xe, x + w - 0x10 - i, y + h, g_res_base_hud + 0x29, 0);
    }
    for (i = 0; i < w; i += 0x10)
        for (j = 0; j < h; j += 8) gfx_draw_res_clip((unsigned)rng_next() * 4 >> 15, x + i, y + j, g_res_base_hud + 0x29, 0);
    pagestack_pop();
}

extern void res_string_get(unsigned char *buf, int n);
#include "chars.h"
#define M000718e0_iO ((char *)&g_party)
void *memset(void *, int, unsigned);
extern void *mem_alloc(int); extern void gfx_page_show_back(void), gfx_set_draw_page(unsigned char), dialogue_expand_alternatives(unsigned char *, char *, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, char *, int); extern void gfx_draw_res(int, int, int, int, int), snd_play_voice(int), gfx_page_show(int), sys_wait_ticks(unsigned, int), ui_click_flush(void), snd_sfx_stop(void), mem_free(void *);

extern int g_draw_page, g_res_base_portraits, g_speech_voice, g_snd_base_dialogue; extern unsigned char g_text_buf[];  extern short g_move_panel_active, g_view_zone_active;
/* Party member i says string s: word-wrapped text in a stone bubble with the member's portrait and voice, then
   waits for a click. */
void hud_party_say(int member, int string_no)
{
    char *text; int lines, portrait;
    text = mem_alloc(0x800);
    memset(text, 0, 0x800);
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
    res_string_get(g_text_buf, string_no);
    dialogue_expand_alternatives(g_text_buf, text, 0x800);
    lines = gfx_draw_text_wrapped(1, 0x7e, 0x55, 0xc, 0x96, text, 1);
    lines++;
    portrait = *(unsigned char *)(M000718e0_iO + member * MEMBER_SIZE + 0x13) * 0x17 + g_res_base_portraits + *(signed char *)(M000718e0_iO + member * MEMBER_SIZE + 0x12);
    if (*(unsigned short *)(M000718e0_iO + member * MEMBER_SIZE + 0x10) & 0x100) portrait += 0x2e;
    ui_draw_stone_frame(g_draw_page, 0x20, 0x50, lines * 0xc + 0x5e, 0xa0);
    gfx_draw_res(0, 0x24, 0x86, portrait, 1);
    gfx_draw_text_wrapped(1, 0x7e, 0x55, 0xc, 0x96, text, 1);
    if (g_speech_voice) snd_play_voice(g_snd_base_dialogue + g_speech_voice);
    gfx_page_show(g_draw_page);
    g_move_panel_active = 0;
    g_view_zone_active = 0;
    g_draw_page ^= 1;
    sys_wait_ticks(9, 0);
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
    mem_free(text);
}
/* @modular CODE2 */
#undef M000718e0_iO
#include "chars.h"
int rng_next(void);
#define M000718f0_hO (*(unsigned short *)((char *)&g_member0_flags)) /* STANDIN: the first bytes of the object */
#define CH10(k) (*(unsigned short *)((char *)&M000718f0_hO + (k) * MEMBER_SIZE))
#undef CH10
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g_party)
#undef M000718e0_iO
#include "chars.h"
extern unsigned clock_game_ticks(void);
  extern unsigned char g_portrait_dirty[];
/* @fragment CODE2:m2c0c0:11 */

extern unsigned clock_game_ticks(void);
extern unsigned g_spellpanel_busy_until, g_spellpanel_busy_until_1; extern unsigned char g_spellpanel_open, g_spellpanel_open_1;
/* Clears the two spell panel deadlines when they pass and sets the panel state to redraw. */
void hud_expire_spell_panels(void)
{
    unsigned now = clock_game_ticks();
    if (g_spellpanel_busy_until && now >= g_spellpanel_busy_until) { g_spellpanel_busy_until = 0; if (g_spellpanel_open) g_spellpanel_open = 2; }
    if (g_spellpanel_busy_until_1 && now >= g_spellpanel_busy_until_1) { g_spellpanel_busy_until_1 = 0; if (g_spellpanel_open_1) g_spellpanel_open_1 = 2; }
}
/* @modular CODE2 */
#include <string.h>
#define g_text_buf ((char *)g_text_buf)
#define M000718e0_iO ((struct CHR *)&g_party)
#define pf_ticks ((int (*)(void))pf_ticks)
struct CHR { char name[0x10]; unsigned short st; char p12[0x122]; unsigned char slow : 1, b1 : 7; char rest[0x113]; };
 extern char g_msg_text[2048], *g_msg_poison, *g_msg_disease; extern int g_msg_expire_tick; extern unsigned char g_msg_pending;
#undef g_text_buf
#undef M000718e0_iO
#undef pf_ticks
extern int g_effect_tick_phase, g_clock_hour_mark, g_clock_effect_mark, g_game_clock; extern unsigned g_time_of_day;   extern unsigned char g_portrait_dirty[];  
#include "world.h"
#include "world.h"
#include "world.h"
/* @fragment CODE2:m2c0c0:15 */

extern void gfx_draw_image(int, int, int, int); extern int res_get(int, int);
extern int g_frame_strip_left, g_frame_strip_right, g_view_frame_piece_row[12], g_view_frame_piece_col[12], g_palette_set; extern int g_res_base_hud;
/* Redraws the frame around the 3D view: two saved side strips and twelve frame pieces for the current palette
   set. */
void hud_draw_view_frame(void)
{
    int k;
    gfx_draw_image(0, 0, 0x20, g_frame_strip_left);
    gfx_draw_image(0, 0x104, 0x20, g_frame_strip_right);
    for (k = 0; k < 12; k++)
        gfx_draw_image(k, g_view_frame_piece_row[k], g_view_frame_piece_col[k], res_get(g_res_base_hud + 3 + g_palette_set * 3, 0));
}
/* @modular CODE2 */
extern void gfx_page_show(int); extern int g_draw_page;
/* @fragment CODE2:m2c0c0:17 */

#include "world.h"
#define M000718e0_iO ((char *)&g_party)
#define clock_game_ticks ((int (*)(void))clock_game_ticks)
#define res_get ((unsigned char *(*)(int, int))res_get)
extern void gfx_mirror_sprite(int, unsigned char *), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), text_draw_centred(int, int, int, char *, int);
extern int member_hand_usable(int, int);  extern char *str_int_to_dec(int);
 extern short g_detect_magic_count; extern int g_res_base_hud, g_hand_glyph_mask[]; extern unsigned char g_status_tint_0_2[], g_active_hand;
#define CH(i, o) (M000718e0_iO + (i) * MEMBER_SIZE + (o))
/* Draws the hand button h of member i (item picture or bare-hand glyph) tinted by state, with selection frame
   and the cooldown counter. */
void hud_draw_hand_button(int i, int h, int st)
{
    int y, it, off;
    y = h * 0x21 + 4 + i % 2 * 0x35 + i / 2 * 0xd3;
    pf_video_fill_rect(0x114, y, 0x20, 0x10, 0);
    if (st == -1) {
        st = 2;
        if (*(int *)CH(i, 0x10b + h * 4) || (*(unsigned short *)CH(i, 0x10) & 0xf240)) st = 0;
        else if (*(unsigned short *)CH(i, 0x10) & 0x2000) st = 1;
    }
    if (g_detect_magic_count && *(short *)CH(i, 0x5c + h * 2) != -1) {
        if (((char *)g_item_types)[*(short *)CH(i, 0x5c + h * 2) * ITEM_TYPE_SIZE + ITEM_OFS_ENCHANT]) st = 5;
        if (*(short *)(((char *)g_item_types) + *(short *)CH(i, 0x5c + h * 2) * ITEM_TYPE_SIZE + 0x32)) st = 5;
    }
    if (!member_hand_usable(i, h)) st = 0;
    it = *(short *)CH(i, 0x5c + h * 2);
    if (it != -1) {
        if (h == 0 && (unsigned)it >= 0x7e && (unsigned)it < 0x86) gfx_mirror_sprite(h, res_get(*(short *)(((char *)g_item_types) + it * ITEM_TYPE_SIZE + ITEM_OFS_ICON), 1));
        off = it * 0x41;
        gfx_draw_res_remap(0, 0x114, y, *(short *)(((char *)g_item_types) + off + 0x2d), 1, g_status_tint_0_2 + st * 0x100);
        if (h == 0 && (unsigned)it >= 0x7e && (unsigned)it < 0x86) gfx_mirror_sprite(h, res_get(*(short *)(((char *)g_item_types) + off + 0x2d), 1));
    } else {
        off = (g_hand_glyph_mask[*(unsigned char *)CH(i, 0x13)] & 1 << *(signed char *)CH(i, 0x12)) != 0;
        if (h == 1) gfx_mirror_sprite(off, res_get(g_res_base_hud + 0x2d, 0));
        gfx_draw_res_remap(off, 0x114, y, g_res_base_hud + 0x2d, 0, g_status_tint_0_2 + st * 0x100);
        if (h == 1) gfx_mirror_sprite(off, res_get(g_res_base_hud + 0x2d, 0));
    }
    if (g_active_hand / 2 == i && g_active_hand % 2 == h) gfx_draw_frame(0x114, y, 0x20, 0x10, 0x43);
    if (*(int *)CH(i, 0x19e + h * 4)) {
        if (clock_game_ticks() > *(int *)CH(i, 0x19e + h * 4)) *(int *)CH(i, 0x19e + h * 4) = 0;
        else {
            gfx_draw_res(0, 0x114, y, g_res_base_hud + 0x5c, 0);
            text_draw_centred(0x120, y, 0x10, str_int_to_dec(*(int *)CH(i, 0x1aa + h * 4)), 0);
        }
    }
}
/* @modular CODE2 */
#undef M000718e0_iO
#undef clock_game_ticks
#undef res_get
#undef CH
#include "world.h"
int rng_next(void);
extern unsigned g_time_of_day; extern unsigned g_level;
int rng_next(void);
#include "world.h"
#define res_get ((void *(*)(int, int))res_get)
#undef res_get
#include "chars.h"
#define CH10(i) (*(unsigned short *)((char *)&M000718f0_hO + (i) * MEMBER_SIZE))
int party_status_icon(int i);
/* @fragment CODE2:m2c0c0:22 */

#undef CH10
#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open)
#define M000718e0_iO ((unsigned char *)&g_party)
#define res_get ((int *(*)(int, int))res_get)
extern void gfx_draw_picture_part(int, int, int, int, int *), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), text_draw_centred(int, int, int, char *, int);


extern char *str_int_to_dec(int);
extern int g_draw_page; extern unsigned char g_portrait_dirty[], g_spellpanel_open_1, g_status_tint_0_2[];
extern int g_res_base_hud, g_spellpanel_member[];

#define RW(o) (*(unsigned short *)(M000718e0_iO + (o) + k * MEMBER_SIZE))
#define RS(o) (*(short *)(M000718e0_iO + (o) + k * MEMBER_SIZE))
#define RI(o) (*(int *)(M000718e0_iO + (o) + k * MEMBER_SIZE))
#define RB(o) (M000718e0_iO[(o) + k * MEMBER_SIZE])
/* Redraws the dirty member panels: dead marker or portrait with tint, health bar, condition frames, class icon
   and both hand buttons, then copies each to the other page. */
void hud_draw_party_panels(int flip)
{
    int k, y, vis, p, r, face, pct, yy, x;
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 4; k++) {
        if (!g_portrait_dirty[k]) continue;
        y = k % 2 * 0x35;
        g_portrait_dirty[k] = 0;
        y += k / 2 * 0xd3;
        vis = 1;
        if (k < 2 && g_spellpanel_open[0]) vis = 0;
        if (k >= 2 && g_spellpanel_open_1) vis = 0;
        if (RW(0x10) & 0x8000) {
            p = g_res_base_hud + 0x10 + g_palette_set;
            if (vis) gfx_draw_resource_picture(0x113, y + 2, p, 0);
            else gfx_draw_picture_part(0x113, y + 2, 0, 0x23, res_get(p, vis));
        } else {
            if (vis) {
                r = party_status_icon(k);
                face = (signed char)RB(0x12) + (RB(0x13) * 0x17 + g_res_base_portraits);
                if (RW(0x10) & 0x100) face += 0x2e;
                gfx_draw_res(0, 0x136, y + 1, g_res_base_hud + 0x24 + g_palette_set, 0);
                gfx_draw_res_remap(0, 0x138, y + 4, face, 1, g_status_tint_0_2 + r * 0x100);
                if (RW(0x10) < 0x4000) {
                    pct = (party_effective_hp(k) * 0x50 + (RS(0x1e) >> 1)) / RS(0x1e);
                    yy = y + 0x30;
                    if (pct > 0x50) pf_video_fill_rect(0x138, yy, 0x50, 4, 0x1b);
                    else {
                        x = 0x50 - pct + 0x138;
                        if (pct > 0x14) pf_video_fill_rect(x, yy, pct, 4, 0x43);
                        else pf_video_fill_rect(x, yy, pct, 4, 0x57);
                    }
                }
                if (RI(0x132)) gfx_draw_frame(0x138, y + 4, 0x50, 0x30, 0x43);
                if (RW(0x10) & 0x1e00) gfx_draw_frame(0x139, y + 5, 0x4e, 0x2e, 0x53);
                if (RI(0x1a6)) {
                    gfx_draw_res(0, 0x138, y + 4, g_res_base_hud + 0x5b, 0);
                    text_draw_centred(0x15c, y + 4, 0x30, str_int_to_dec(RI(0x1b2)), 0);
                }
            }
            if (g_spellpanel_open[k / 2] && g_spellpanel_member[k / 2] == k) hud_draw_caster_icon(k, 4);
            else hud_draw_caster_icon(k, party_status_icon(k));
            hud_draw_hand_button(k, 0, -1);
            hud_draw_hand_button(k, 1, -1);
        }
        if (flip) gfx_page_copy_region(g_draw_page, 0x113, y, 0x7d, 0x35);
    }
    if (g_spellpanel_open[0] == 2) spellpanel_draw(0, flip);
    if (g_spellpanel_open_1 == 2) spellpanel_draw(1, flip);
}
