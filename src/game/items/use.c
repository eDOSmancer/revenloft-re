/* @fragment CODE2:m33df0:1 */
#include "c2state.h"
#include "c2lib.h"
#include "c2amap.h"
#include "c2cine.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2res.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2text.h"
#include "c2view.h"
#include "c2world.h"
#include "codes.h"
/* Item use and equipment rules of the game (CODE.2).
   Which items a member's classes may wield (item_allowed_*, member_can_use_item), whether a hand can attack right now
   (member_hand_usable, member_hand_can_attack), the hand buttons of the party panel (hud_clear_hand,
   hud_set_hand_cooldown), the document and magnifying glass screens (item_read_document, item_read_with_glass,
   ui_magnifier_run), the special story items (story_use_*, story_dig_with_pick) and the dispatcher that runs when a hand
   button is clicked: item_use_hand. */

/* file-local item numbers and ranges */
#include "spells.h"
#define THROW_DIR_AHEAD     0x80        /* direction argument of thrown_item_throw: straight ahead */
#define HAND_COOLDOWN_CHARGED 0x12      /* game ticks a hand stays busy after a charged item was used */
#define SCREEN_WIDTH        400
#define SCREEN_HEIGHT       0x140
#define AMMO_IN_HAND        99          /* item_fire_sling: the ammunition is the loose stone held in the other hand */

#include "world.h"
#include "chars.h"


/* Ends the game (the five-item ending): redraws the view one last time, flushes the sound queue, plays cinematic 10
   and leaves to screen 0xc. */
void story_end_game(void)
{
    g_world_active = 0;
    world_step_and_render();
    gfx_present_page();
    snd_sfx_flush_queue();
    cine_play(10);
    game_exit(0xc);
}

/* Rear-rank rule: returns 0 when the level has no sky (dungeon), the member is in the rear rank (index >= 2) and one of
   the two front-rank members (0, 1) is still alive; else 1. */
int party_member_can_act(int member)
{
    if (gd->level_header.sky_set == SKY_NONE && member >= 2 && (g->party[0].status < MEMBER_DEAD || g->party[1].status < MEMBER_DEAD)) return 0;   /* (g->party[0].status, not g_member0_flags[0]: the node count of the original's (&g_party[0].status)[0], so that -oe still expands the function) */
    return 1;
}

/* Is the item a melee weapon: spell items, edged and blunt weapons, thrown weapons, and the bow. */
int item_is_weapon(unsigned item)
{
    if (item >= ITEM_SPELL_FIRST && item <= ITEM_SPELL_LAST) return 1;
    if (((unsigned char *)P32_GET(gw->item_types))[P32_IDX(item * ITEM_TYPE_SIZE + ITEM_OFS_CLASS)] == ITEM_CLASS_BLUNT || ((unsigned char *)P32_GET(gw->item_types))[P32_IDX(item * ITEM_TYPE_SIZE + ITEM_OFS_CLASS)] == ITEM_CLASS_EDGED || ((unsigned char *)P32_GET(gw->item_types))[P32_IDX(item * ITEM_TYPE_SIZE + ITEM_OFS_CLASS)] == ITEM_CLASS_THROWN) return 1;
    if (item == ITEM_BOW) return 1;
    return 0;
}

/* Does party member `member` have class `cls` (CLASS_*) in any of its three class slots? */
int member_has_class(int member, int cls)
{
    if (g->party[member].cls[0] == cls || g->party[member].cls[1] == cls || g->party[member].cls[2] == cls) return 1;
    return 0;
}

/* Is the item one of the six daggers (item numbers 0x2b, 0x59, 0x68, 0x9f, 0x102, 0x103)? */
int item_is_dagger(int item)
{
    if (item == 0x2b) return 1;
    if (item == 0x59) return 1;
    if (item == 0x68) return 1;
    if (item == 0x9f) return 1;
    if (item == 0x102) return 1;
    if (item == 0x103) return 1;
    return 0;
}

/* Is the item one of the nine spell items (0x7e .. 0x86) that work from a hand? */
int item_is_hand_spell(unsigned item) { if (item >= ITEM_SPELL_FIRST && item <= ITEM_SPELL_LAST) return 1; return 0; }

/* Is the item a thrown or missile item: six item numbers (0x2e, 0x2f, 0x41, 0x57, 0x59, 0x5a) or an item of class
   arrow / bullet. */
int item_is_throwable(int item)
{
    int cls;
    if (item == 0x2e) return 1;
    if (item == 0x2f) return 1;
    if (item == 0x41) return 1;
    if (item == 0x57) return 1;
    if (item == 0x59) return 1;
    if (item == 0x5a) return 1;
    cls = (unsigned char)((char *)P32_GET(gw->item_types))[item * ITEM_TYPE_SIZE + ITEM_OFS_CLASS];
    if (cls == ITEM_CLASS_ARROW) return 1;
    if (cls == ITEM_CLASS_BULLET) return 1;
    return 0;
}

/* The weapons a thief may wield (AD&D thief weapon list): spell items, missiles, daggers, the bow and a list of
   short weapons by item number. */
int item_thief_may_wield(int item)
{
    if ((unsigned)item >= ITEM_SPELL_FIRST && (unsigned)item <= ITEM_SPELL_LAST) return 1;
    if (item_is_throwable(item)) return 1;
    if (item_is_dagger(item)) return 1;
    if (item == ITEM_BOW || item == 0x29 || item == 0xfe || item == 0xff || item == 0x28 || item == 0xfc || item == 0xfd || item == 0x27 || item == 0xfa || item == 0xfb || item == 0x26 || item == 0xf8 || item == 0xf9) return 1;
    return 0;
}

/* The weapons a mage may wield (AD&D mage weapon list): spell items, daggers, slings (0x31, 0x5b) and the staff-like
   items 0x26, 0xf8, 0xf9. */
int item_mage_may_wield(unsigned item)
{
    return (item >= ITEM_SPELL_FIRST && item <= ITEM_SPELL_LAST) || item_is_dagger(item) || item == ITEM_SLING || item == 0x5b || item == 0x26 || item == 0xf8 || item == 0xf9;
}

#include "world.h"

#define MEMBER_CLASS(member, n) g->party[member].cls[n]
#define MEMBER_LEVEL(member, n) g->party[member].level[n]

/* May party member `member` use item `item` (AD&D class weapon rules, scroll rules, and the rear-rank rule)?
   *kind is set to 1 when the item is a weapon or a missile item (the class and rank rules apply), else 0 / the result of
   item_is_throwable.  Returns 1 = usable.  Weapons: mages and thieves are restricted to their weapon lists unless the
   member also has a fighting class (fighter, paladin; thieves also cleric), clerics may not use edged weapons, and a
   rear-rank member (no sky, index >= 2, a front member alive) may only use two-handed items or missiles.  Scrolls:
   mage scrolls need a mage (or a thief of level 10), priest scrolls a cleric (or a thief of level 10). */
int member_can_use_item(int member, int item, int *kind)
{
    int ok = 1, limited;
    *kind = item_is_weapon(item);
    if (!*kind) *kind = item_is_throwable(item);
    if (*kind == 1) {
        if (item != -1) {
            if (member_has_class(member, CLASS_MAGE)) {
                if (!member_has_class(member, CLASS_FIGHTER) && !member_has_class(member, CLASS_THIEF) && !member_has_class(member, CLASS_PALADIN)) ok = item_mage_may_wield(item);
                if (member_has_class(member, CLASS_THIEF)) {
                    limited = !member_has_class(member, CLASS_FIGHTER) && !member_has_class(member, CLASS_PALADIN);
                    if (limited) {
                    ok = item_mage_may_wield(item);
                    ok |= item_thief_may_wield(item);
                    }
                }
            } else if (member_has_class(member, CLASS_THIEF)) {
                limited = !member_has_class(member, CLASS_FIGHTER) && !member_has_class(member, CLASS_PALADIN) && !member_has_class(member, CLASS_CLERIC);
                if (limited) ok = item_thief_may_wield(item);
            }
            if (member_has_class(member, CLASS_CLERIC) && ITEMS[item].cls == ITEM_CLASS_EDGED) ok = 0;
        }
        if (gd->level_header.sky_set == SKY_NONE && member >= 2 && (g->party[0].status != MEMBER_GONE || g->party[1].status != MEMBER_GONE)) {
            if (item == -1) ok = 0;
            else if (ITEMS[item].grip != ITEM_GRIP_TWO_HANDED && !item_is_throwable(item)) ok = 0;
        }
        return ok;
    }
    if (item >= ITEM_SCROLL_MAGE_FIRST && item <= ITEM_SCROLL_MAGE_LAST) {
        if (MEMBER_CLASS(member, 0) != CLASS_MAGE && MEMBER_CLASS(member, 1) != CLASS_MAGE && MEMBER_CLASS(member, 2) != CLASS_MAGE && (MEMBER_CLASS(member, 0) != CLASS_THIEF || MEMBER_LEVEL(member, 0) < 10) && (MEMBER_CLASS(member, 1) != CLASS_THIEF || MEMBER_LEVEL(member, 1) < 10) && (MEMBER_CLASS(member, 2) != CLASS_THIEF || MEMBER_LEVEL(member, 2) < 10)) ok = 0;
    } else if (item >= ITEM_SCROLL_PRIEST_FIRST && item <= ITEM_SCROLL_PRIEST_LAST || item == ITEM_SCROLL_PRIEST_EXTRA) {
        if (MEMBER_CLASS(member, 0) != CLASS_CLERIC && MEMBER_CLASS(member, 1) != CLASS_CLERIC && MEMBER_CLASS(member, 2) != CLASS_CLERIC && (MEMBER_CLASS(member, 0) != CLASS_THIEF || MEMBER_LEVEL(member, 0) < 10) && (MEMBER_CLASS(member, 1) != CLASS_THIEF || MEMBER_LEVEL(member, 1) < 10) && (MEMBER_CLASS(member, 2) != CLASS_THIEF || MEMBER_LEVEL(member, 2) < 10)) ok = 0;
    }
    return ok;
}

#undef MEMBER_CLASS
#undef MEMBER_LEVEL
#include "chars.h"
#include "world.h"

/* May party member `member` attack with hand `hand` (0 or 1)?  Yes for a weapon, missile or spell item, and for an
   empty hand (fists) unless the rear-rank rule blocks the member (see party_member_can_act).  Returns 1 / 0. */
int member_hand_can_attack(int member, int hand)
{
    int item = g->party[member].inv[SLOT_HAND0 + hand];
    int can_attack;
    can_attack = item_is_weapon(item);
    if (!can_attack) can_attack = item_is_throwable(item);
    if (!can_attack) {
        if ((unsigned)item >= ITEM_SPELL_FIRST && (unsigned)item <= ITEM_SPELL_LAST) can_attack = 1;
        else can_attack = 0;
    }
    if (!can_attack && item == -1) {
        can_attack = 1;
        if (!party_member_can_act(member)) can_attack = 0;
    }
    return can_attack;
}

#include "records.h"

/* Which of the member's two hands can attack now?  Returns the flag of hand `hand` (0 main, 1 off hand).
   Rules per hand: the item must be usable by the member's classes (member_can_use_item), the member must not be
   dead / held / paralysed (status mask 0x7240), a spell item or an empty hand needs the rear-rank rule
   (party_member_can_act), and a hand with a cooldown is not usable.  With two weapons in hand: two-handed items
   exclude the other hand; only fighter, ranger, thief and paladin may wield two weapons, daggers excepted, and then the
   heavier weapon is blocked (the off hand on a tie); a lone one-handed-weapon check blocks the other hand for a
   two-handed one. */
int member_hand_usable(int who, int hand)
{
    struct item_type *it0, *it1;
    int item0, item1, weapon0, weapon1, usable0, usable1, result;
    item0 = g->party[who].inv[SLOT_HAND0];
    item1 = g->party[who].inv[SLOT_HAND1];
    weapon0 = 0;
    weapon1 = 0;
    usable0 = member_can_use_item(who, item0, &weapon0);
    usable1 = member_can_use_item(who, item1, &weapon1);
    if (item0 == -1 && item0 == item1) {
        if (!party_member_can_act(who)) { usable0 = 0; usable1 = 0; }
    } else if (item_is_hand_spell(item0) && item_is_hand_spell(item1)) {
        usable1 = usable0 = 1;
        if (!party_member_can_act(who)) { usable0 = 0; usable1 = 0; }
    } else {
        if (g->party[who].status & (MEMBER_DEAD | MEMBER_STATE_2000 | MEMBER_PARALYSED | MEMBER_HELD | MEMBER_STATE_0040)) { usable0 = 0; usable1 = 0; }
        if (item0 == -1) {
            if (!party_member_can_act(who)) usable0 = 0;
        }
        if (item1 == -1) {
            if (!party_member_can_act(who)) usable1 = 0;
        }
        if (item_is_hand_spell(item0)) usable0 = party_member_can_act(who);
        if (item_is_hand_spell(item1)) usable1 = party_member_can_act(who);
        if (weapon0 && weapon1) {
            it0 = &ITEMS[item0];
            it1 = &ITEMS[item1];
            if (it0->grip == it1->grip) {
                if (it0->grip == ITEM_GRIP_TWO_HANDED) usable1 = usable0 = 0;
                else if (it1->grip == ITEM_GRIP_TWO_HANDED) usable1 = usable0 = 0;
                else if (member_has_class(who, CLASS_FIGHTER) || member_has_class(who, CLASS_RANGER) || member_has_class(who, CLASS_THIEF) || member_has_class(who, CLASS_PALADIN)) {
                    if (!item_is_dagger(item0) || !item_is_dagger(item1)) {
                        if (it1->weight >= it0->weight) usable1 = 0;
                        else if (it0->weight >= it1->weight) usable0 = 0;
                    }
                } else {
                    if (it1->weight >= it0->weight) usable1 = 0;
                    else if (it0->weight >= it1->weight) usable0 = 0;
                }
            } else if (it0->grip > it1->grip) {
                if (it0->grip == ITEM_GRIP_TWO_HANDED) { usable0 = 0; usable1 = 0; }
                else if (it1->grip == ITEM_GRIP_TWO_HANDED) { usable0 = 0; usable1 = 0; }
                else if (member_has_class(who, CLASS_FIGHTER) || member_has_class(who, CLASS_RANGER) || member_has_class(who, CLASS_THIEF) || member_has_class(who, CLASS_PALADIN)) {
                    if (!item_is_dagger(item0) || !item_is_dagger(item1)) {
                        if (it1->weight >= it0->weight) usable1 = 0;
                    }
                } else {
                    if (it1->weight >= it0->weight) usable1 = 0;
                    else if (it0->weight >= it1->weight) usable0 = 0;
                }
            } else {
                if (it0->grip == ITEM_GRIP_TWO_HANDED) { usable0 = 0; usable1 = 0; }
                else if (it1->grip == ITEM_GRIP_TWO_HANDED) { usable0 = 0; usable1 = 0; }
                else if (member_has_class(who, CLASS_FIGHTER) || member_has_class(who, CLASS_RANGER) || member_has_class(who, CLASS_THIEF) || member_has_class(who, CLASS_PALADIN)) {
                    if (!item_is_dagger(item0) || !item_is_dagger(item1)) {
                        if (it0->weight == it1->weight) usable0 = 0;
                    }
                } else {
                    if (it1->weight >= it0->weight) usable1 = 0;
                    else if (it0->weight >= it1->weight) usable0 = 0;
                }
            }
        } else if (weapon0) {
            if (ITEMS[item0].grip == ITEM_GRIP_TWO_HANDED) usable1 = 0;
        } else if (weapon1) {
            if (ITEMS[item1].grip == ITEM_GRIP_TWO_HANDED) usable0 = 0;
        }
    }
    if (g->party[who].hand_cooldown[0]) usable0 = 0;
    if (g->party[who].hand_cooldown[1]) usable1 = 0;
    if (hand == 0) result = usable0;    /* B084: a hand other than 0 / 1 returns `result` unassigned (pinned, not probed) */
    if (hand == 1) result = usable1;
    return result;
}

#include "c2rules.h"
/* Empties hand slot `hand` of party member `who`: inventory entry set to -1, identified flag cleared, the hand button
   redrawn empty and copied to the screen. */
void hud_clear_hand(int who, int hand)
{
    int hand_off, button_x;
    hand_off = hand * 0x21;
    button_x = hand_off + 4 + who % 2 * 0x35 + who / 2 * 0xd3;
    member_hand_clear(who, hand);
    gfx_set_draw_page(g_draw_page);
    hud_draw_hand_button(who, hand, -1);
    gfx_page_copy_region(g_draw_page, 0x113, button_x, 0x7d, 0x35);
}

#include "chars.h"

/* Draws hand button `hand` of party member `member` in state `button_state` (tint, 0 normal, -1 empty) and, when
   `duration` is not 0, makes the hand unusable until `duration` game ticks from now (hand_cooldown). */
void hud_set_hand_cooldown(int member, int hand, int button_state, int duration)
{
    int button_x = hand * 33 + 4 + (member % 2) * 53 + (member / 2) * 211;
    gfx_set_draw_page(g_draw_page);
    hud_draw_hand_button(member, hand, button_state);
    gfx_page_copy_region(g_draw_page, 0x114, button_x, 0x20, 0x10);
    member_hand_cooldown(member, hand, duration);
}


/* Computes the screen rectangle of the magnifier lens (0x55 x 0xa0 pixels around the mouse position, clipped to the
   screen, top aligned to 4 rows and height to 8 rows), grabs the picture behind it into a sprite and returns the
   sprite handle; the rectangle is stored through out_x, out_y, out_w, out_h. */
void *ui_magnifier_save_rect(int mouse_x, int mouse_y, int *out_x, int *out_y, int *out_w, int *out_h)
{
    int left = mouse_x - 7, top = mouse_y - 0x1d, width = 0x55, height = 0xa0, adjust; void *sprite;
    if (left < 0) { width += left; left = 0; }
    if (top < 0) { height += top; top = 0; }
    if (top & 3) { adjust = top & 3; top &= ~3; height += adjust; }
    if (height & 7) height = (height + 7) & ~7;
    if (left + width > SCREEN_WIDTH) width = SCREEN_WIDTH - left;
    if (top + height > SCREEN_HEIGHT) height = SCREEN_HEIGHT - top;
    if (height & 7) { top -= height & 7; height = (height + 7) & ~7; }
    gfx_set_draw_page(g_draw_page);
    sprite = gfx_grab_sprite(left, top, width, height, 0xff);
    *out_x = left;
    *out_y = top;
    *out_w = width;
    *out_h = height;
    return sprite;
}

/* The magnifying glass screen: grabs the picture on screen as 400 one-pixel columns, then follows the mouse with a
   lens window (the background behind it saved and restored on each of the two display pages) until a mouse button is
   pressed.  Leaves with the cursor shapes enabled again and all sprites freed. */
void ui_magnifier_run(void)
{
    void **column_sprites; int k;
    int clip[4]; void *saved_sprite[2]; int saved_x[2], page_used[2], saved_w[2], saved_y[2], saved_h[2];
    int warmup, i, mouse_y, mouse_x, lens_x, lens_y;
    column_sprites = eng_mem_alloc(SCREEN_WIDTH * sizeof(void *));
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < SCREEN_WIDTH; k++) column_sprites[k] = gfx_grab_sprite(k, 0, 1, SCREEN_HEIGHT, 0xff);
    gfx_page_show_back();
    warmup = 2;
    page_used[1] = 0;
    page_used[0] = 0;
    *(int *)&g_cursor_shapes_enabled = 0;   /* B210: an int store into the short flag; it also clears g_menu_request behind it */
    mouse_x = pnt->mouse.x;
    mouse_y = pnt->mouse.y;
    while (pnt->mouse.buttons == 0) {
        lens_y = mouse_y & ~3;
        gfx_set_draw_page(g_draw_page);
        lens_x = mouse_x;
        if (warmup == 0) {
            gfx_draw_image(0, saved_x[g_draw_page], saved_y[g_draw_page], saved_sprite[g_draw_page]);
            res_sprite_free(saved_sprite[g_draw_page]);
        } else warmup--;
        saved_sprite[g_draw_page] = ui_magnifier_save_rect(lens_x, lens_y, &saved_x[g_draw_page], &saved_y[g_draw_page], &saved_w[g_draw_page], &saved_h[g_draw_page]);
        page_used[g_draw_page] = 1;
        gfx_get_clip(clip);
        gfx_set_clip(lens_x, lens_y, lens_x + 0x27, lens_y + 0x63);
        for (i = 0; i < 0x28; i++) {
            if (lens_x + i < SCREEN_WIDTH) gfx_draw_image_clipped(0, lens_x + i, 0, column_sprites[lens_x + i]);
        }
        gfx_set_clip(clip[0], clip[2], clip[1], clip[3]);
        gfx_draw_res_clip(0, lens_x - 7, lens_y - 0x1d, gd->res_base_hud + 0x4c, 0);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        if (warmup == 1) pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
        while (lens_x == mouse_x && (mouse_y & ~3) == lens_y) {
            mouse_x = pnt->mouse.x;
            mouse_y = pnt->mouse.y;
            sys_poll_quit();
            if (pnt->mouse.buttons) break;
        }
        sys_poll_quit();
    }
    *(int *)&g_cursor_shapes_enabled = 1;   /* B210 */
    if (page_used[0]) res_sprite_free(saved_sprite[0]);
    if (page_used[1]) res_sprite_free(saved_sprite[1]);
    for (i = 0; i < SCREEN_WIDTH; i++) res_sprite_free(column_sprites[i]);
    eng_mem_free(column_sprites);
}

/* Shows a picture of a magnified document (scroll / letter half) read with the magnifying glass: picture `picture`
   (resource picture + 0xc, type 9) centred on a black screen with caption string `caption` (text box offset text_dx,
   text_dy), music `music` faded in; a second page shows the picture remapped with a tint, then ui_magnifier_run lets
   the player move the lens until a click.  The previous music is restored afterwards.  Fades in and out. */
#include "snd.h"
extern int snd_music_get_group(void), snd_music_get_song(void); extern void gfx_page_show(int), res_release(int, int), view_redraw_screen(void), ui_click_flush(void);
 extern int g_draw_page;
void item_read_with_glass(int picture, int caption, int text_dx, int text_dy, int music)
{
    int pic_height; int saved_song; int text_x; unsigned char *image; int pic_y; int pic_x; int saved_group; int pic_cols; int text_y; int text_width;
    saved_group = snd_music_get_group();
    saved_song = snd_music_get_song();
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    snd_music_play_fade(music, 1, 0x9c4);
    caption--;
    image = (unsigned char *)res_get(picture + 0xc, 9);
    pic_cols = *(unsigned short *)(image + 2);
    pic_height = image[6] * 8;
    pic_x = 0x84 - pic_cols * *(unsigned short *)(image + 4) / 2;
    pic_y = 0xa0 - pic_height / 2;
    if (pic_x < 0) pic_x = 0;
    if (pic_y < 0) pic_y = 0;
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    gfx_set_draw_page(g_draw_page);
    gfx_rect_fill(0, 0, 0x190, SCREEN_HEIGHT, 0);
    gfx_draw_picture(pic_x, pic_y, image);
    res_string_get(g_text_buf, caption + 0x360);
    gfx_draw_text_wrapped(0, text_x = text_dx + pic_x, text_y = text_dy + pic_y, 0x12, text_width = pic_height - text_dy * 2, g_text_buf, 4);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_remap_picture(g_status_tint_5, image);
    text_set_colour(g_status_tint_5);
    gfx_set_draw_page(g_draw_page);
    gfx_rect_fill(0, 0, 0x190, SCREEN_HEIGHT, 0);
    gfx_draw_picture(pic_x, pic_y, image);
    gfx_draw_text_wrapped(0, text_x, text_y, 0x12, text_width, g_text_buf, 3);
    text_set_colour(0);
    ui_magnifier_run();
    res_release(picture + 0xc, 9);
    snd_music_fade_out(0x9c4);
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    view_redraw_screen();
    ui_click_flush();
    pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
    snd_music_wait_fade();
    if (saved_group != -1) snd_music_play(saved_group, saved_song);
}

/* Shows a document (letter, scroll, map) full screen: picture `picture` (resource picture + 0xc, type 9) with caption
   string `caption` (1-based, 0 = none; 6 and 3 get four text lines) inside the text box offset by text_dx, text_dy;
   `music` is played meanwhile.  Picture 5 is the map of the land: it gets a mark for each of quest flags 0 .. 3.
   Waits for a click or key, then restores the previous music. */
void item_read_document(int picture, int caption, int text_dx, int text_dy, int music)
{
    int saved_song, saved_group, pic_x, pic_y, pic_height, text_lines; unsigned char *image; struct eng_event ev;
    saved_group = snd_music_get_group();
    saved_song = snd_music_get_song();
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    snd_music_play(music, 1);
    image = res_get(picture + 0xc, 9);
    pic_height = image[6] * 8;
    pic_x = 0x84 - *(unsigned short *)(image + 2) * *(unsigned short *)(image + 4) / 2;
    pic_y = 0xa0 - pic_height / 2;
    caption--;
    if (pic_x < 0) pic_x = 0;
    if (pic_y < 0) pic_y = 0;
    gfx_set_draw_page(g_draw_page);
    gfx_draw_picture(pic_x, pic_y, res_get(picture + 0xc, 9));
    text_lines = 3;
    if (caption == 5 || caption == 2) text_lines = 4;
    if (caption != -1) {
        res_string_get(g_text_buf, caption + 0x360);
        gfx_draw_text_wrapped(0, pic_x + text_dx, pic_y + text_dy, 0x12, pic_height - text_dy * 2, g_text_buf, text_lines);
    }
    if (picture == 5) {
        if (quest_flag_test(0)) gfx_draw_resource_picture(3, 0x26, 0x1b, 9);
        if (quest_flag_test(1)) gfx_draw_resource_picture(4, 0x5c, 0x1c, 9);
        if (quest_flag_test(2)) gfx_draw_resource_picture(0x81, 0x1b, 0x1d, 9);
        if (quest_flag_test(3)) gfx_draw_resource_picture(0x10d, 0x37, 0x1e, 9);
    }
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    while (mouse_poll_buttons()) sys_poll_quit();
    while (!mouse_poll_buttons() && !eng_next_event(&ev, ENG_EVENT_PEEK)) sys_poll_quit();
    while (mouse_poll_buttons() || eng_next_event(&ev, ENG_EVENT_PEEK)) sys_poll_quit();
    gfx_page_show_with_item(g_draw_page, pnt->cursor.held_item, pnt->cursor.held_identified);
    g_draw_page ^= 1;
    ui_click_flush();
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    if (saved_group != -1) snd_music_play(saved_group, saved_song);
}

/* Shoots the bow of party member `member`: takes the first arrow out of the quiver (inv[19], a container item) and
   throws it straight ahead; messages when there is no quiver or no arrow. */
void item_shoot_bow(int member)
{
    int container_type, k, quiver;
    quiver = g->party[member].inv[SLOT_KEY];
    if (quiver == -1) { hud_msg_post(P32_GET(g_msg_no_quiver)); return; }
    container_type = ITEMS[quiver].sub;
    for (k = 0; k < g_container_types[container_type].capacity; k++) {
        if (P32_GET(g_container_types[container_type].slots)[k] != -1) {
            snd_sfx_queue(gd->snd_base_world + 8, 0xff, 1, 2);
            thrown_item_throw(P32_GET(g_container_types[container_type].slots)[k], container_slot_identified(container_type, k), THROW_DIR_AHEAD, member);
            P32_GET(g_container_types[container_type].slots)[k] = -1;
            container_set_slot_identified(container_type, k, 0);
            break;
        }
    }
    if (k == g_container_types[container_type].capacity) hud_msg_post(P32_GET(g_msg_no_arrows));
}

/* Fires the sling in hand `slot ^ 1` of party member `member` (the sling item is `sling_item`); the ammunition is
   a sling stone held in hand `slot` (slot index relative to SLOT_HAND0) or the first stone in a sling pouch (container
   of kind 3) held there.  The first sling (item 0x31) throws straight ahead; the other aims at the nearest monster
   (type < 0x22) in the view, searching the draw list front to back.  The stone is used up (hand cleared or pouch
   slot emptied); messages when the stones are missing. */
void item_fire_sling(int member, int sling_item, int slot)
{
    int ammo_item; int depth; int ammo_flag; int source; int found; int held_item; int stone_id; int container_type; struct draw_entry *entry; int k;
    source = -1;
    held_item = g->party[member].inv[SLOT_HAND0 + slot];
    if (held_item != -1) {
        found = 0;
        if (ITEMS[held_item].cls == ITEM_CLASS_BULLET) {
            found = 1;
            ammo_item = held_item;
            ammo_flag = party_slot_identified(member, slot + 0xe);
            source = AMMO_IN_HAND;
        } else if (ITEMS[held_item].cls == ITEM_CLASS_CONTAINER) {
            container_type = ITEMS[held_item].sub;
            if (g_container_types[container_type].kind == 3) {
                for (k = 0; k < g_container_types[container_type].capacity; k++) {
                    stone_id = P32_GET(g_container_types[container_type].slots)[k];
                    if (stone_id != -1) {
                        found = 1;
                        ammo_item = stone_id;
                        ammo_flag = container_slot_identified(container_type, k);
                        source = k;
                        break;
                    }
                }
            }
        }
        if (found) {
            if (sling_item == ITEM_SLING) {
                thrown_item_throw(ammo_item, ammo_flag, THROW_DIR_AHEAD, member);
            } else {
                for (depth = SHOWN_DRAW_COUNT - 1; depth >= 0; depth--) {
                    for (k = 0; k < SHOWN_DRAW_COUNT; k++) {
                        if (SHOWN_DRAW_LIST[k].order == depth) break;
                    }
                    entry = &SHOWN_DRAW_LIST[k];
                    if (entry->kind == 0 && gh->monsters[entry->index].type < 0x22) {
                        thrown_item_throw(ammo_item, ammo_flag, entry->col, member);
                        break;
                    }
                }
                if (depth == -1) source = -1;
            }
            if (source == AMMO_IN_HAND) {
                hud_clear_hand(member, slot);
                return;
            }
            if (source == -1) return;
            P32_GET(g_container_types[container_type].slots)[source] = -1;
            container_set_slot_identified(container_type, source, 0);
            return;
        }
        hud_msg_post(P32_GET(g_msg_no_stones));
        return;
    }
    hud_msg_post(P32_GET(g_msg_need_sling_stone));
}

/* Rod of rebirth: removes the first fixture of type 0x9b that stands on a map cell with flag 0x40 (compacting the
   fixture list), sets quest flag 0x30 and switches the monsters of types 0x29 / 0x2a / 0x2c (clears bit 2 of the
   flags of 0x2c and 0x2a, sets it for 0x29). */
#include "world.h"
#include <string.h>
void story_use_rod_of_rebirth(void)
{
    int i, j;
    for (i = 0; i < gd->level_header.n_fixtures; i++) {
        if (gw->fixtures[i].type == 0x9b && (g->level_map[gw->fixtures[i].cell] & CELL_IN_VIEW)) {
            memmove(&gw->fixtures[i], &gw->fixtures[i + 1], (gd->level_header.n_fixtures - 1 - i) * sizeof gw->fixtures[0]);
            gd->level_header.n_fixtures--;
            quest_flag_set(0x30);
            for (j = 0; j < gd->level_header.n_monsters; j++) {
                if (gh->monsters[j].type == 0x2c) gh->monsters[j].absent = 0;
                if (gh->monsters[j].type == 0x29) gh->monsters[j].absent = 1;
                if (gh->monsters[j].type == 0x2a) gh->monsters[j].absent = 0;
            }
            return;
        }
    }
}

/* Tome of evil (the hidden-switch puzzle): when quest flag 0x2c is not yet set and quest flags 0, 1 and 2 are set, looks
   for a monster of type 0x39 standing on a map cell with flag 0x40; if there is one, sets quest flag 0x2c, starts
   encounter 0x17 and flips bit 2 of the flags of the monsters 0x29 / 0x39 (set) and 0x2a / 0x3a (cleared).  If the
   puzzle did not complete, the tome is read as a document (picture 5, caption 4); when the quest flags are all set but no
   monster matched, story event 0x19 is also queued.
   NOTE (original behaviour): quest flag 2 is tested twice and quest flag 3 never, probably a typo for flag 3. */
void story_use_tome_of_evil(void)
{
    int mon, mon2;
    if (quest_flag_test(0x2c) == 0 && quest_flag_test(0) == 1 && quest_flag_test(1) == 1 && quest_flag_test(2) == 1 && quest_flag_test(2) == 1) {
        for (mon = 0; mon < gd->level_header.n_monsters; mon++) {
            if (gh->monsters[mon].type == 0x39 && (g->level_map[gh->monsters[mon].cell] & CELL_IN_VIEW)) {
                quest_flag_set(0x2c);
                dialogue_start_encounter(0x17);
                for (mon2 = 0; mon2 < gd->level_header.n_monsters; mon2++) {
                    if (gh->monsters[mon2].type == 0x29) gh->monsters[mon2].absent = 1;
                    if (gh->monsters[mon2].type == 0x2a) gh->monsters[mon2].absent = 0;
                    if (gh->monsters[mon2].type == 0x39) gh->monsters[mon2].absent = 1;
                    if (gh->monsters[mon2].type == 0x3a) gh->monsters[mon2].absent = 0;
                }
                break;
            }
        }
        if (mon == gd->level_header.n_monsters) g_pending_story_event = 0x19;
    } else {
        mon = gd->level_header.n_monsters;
    }
    if (mon == gd->level_header.n_monsters) item_read_document(5, 4, 0x40, 0x37, 0xf);
}

/* Special scroll (quest flags 0x32 / 0x33 / 0x34, one per scroll item): unless quest flag 0x27 is set, looks for a
   monster of type 0x37 on a map cell with flag 0x40 while quest flag 0x43 is set; then sets quest flag
   `scroll_flag` and uses the scroll up (clears hand `hand` of `member`).  When all three scroll flags are set it
   sets quest flag 0x27, starts encounter 0x15 and flips bit 2 of the flags of every type 0x37 monster.  If no monster
   matched, story event 0x15 is queued. */
void story_use_special_scroll(int scroll_flag, int member, int hand)
{
    int k, j, found;
    if (quest_flag_test(0x27) == 1) return;
    found = 0;
    for (k = 0; k < gd->level_header.n_monsters; k++) {
        if (gh->monsters[k].type == 0x37 && (g->level_map[gh->monsters[k].cell] & CELL_IN_VIEW) && quest_flag_test(0x43) == 1) {
            quest_flag_set(scroll_flag);
            hud_clear_hand(member, hand);
            found = 1;
            if (quest_flag_test(0x32) == 1 && quest_flag_test(0x33) == 1 && quest_flag_test(0x34) == 1) {
                quest_flag_set(0x27);
                dialogue_start_encounter(0x15);
                for (j = 0; j < gd->level_header.n_monsters; j++) {
                    if (gh->monsters[j].type == 0x37) gh->monsters[j].absent = 1;
                }
                break;
            }
        }
    }
    if (k == gd->level_header.n_monsters && found == 0) g_pending_story_event = 0x15;
}

/* Golden dust: for each of two marked monsters (type 0x3b while quest flag 0x35 is clear, type 0x3c while quest flag
   0x36 is clear) standing on a map cell with flag 0x40, starts encounter 0x19 / 0x1a, sets that quest flag and
   uses the dust up (clears hand `hand` of `member`). */
void story_use_golden_dust(int member, int hand)
{
    int k;
    for (k = 0; k < gd->level_header.n_monsters; k++) {
        if (gh->monsters[k].type == 0x3b && quest_flag_test(0x35) == 0) {
            if (g->level_map[gh->monsters[k].cell] & CELL_IN_VIEW) {
                dialogue_start_encounter(0x19);
                quest_flag_set(0x35);
                hud_clear_hand(member, hand);
            }
        } else if (gh->monsters[k].type == 0x3c && quest_flag_test(0x36) == 0) {
            if (g->level_map[gh->monsters[k].cell] & CELL_IN_VIEW) {
                dialogue_start_encounter(0x1a);
                quest_flag_set(0x36);
                hud_clear_hand(member, hand);
            }
        }
    }
}
/* Casts the spell of a scroll: the scroll sits in hand `hand` of party member `member` and holds the spell record
   `spell` (spell_cast).  The item is removed from the hand first (and its identified flag), then the spell is cast:
   result 1 or -2 prints "<member> CASTS <spell name>", 0 prints "THE INCANTATION FAILS" (the scroll stays used up), any
   other result prints "THE SPELL IS ABORTED" and puts the scroll back into the hand.  Marks the member's portrait for
   redraw. */
#include <string.h>
#include <stdio.h>
void spell_cast_from_scroll(int spell, int member, int hand)
{
    int saved_identified; char *member_name; int name_string; int saved_item; int result;
    saved_item = g->party[member].inv[SLOT_HAND0 + hand];
    saved_identified = party_slot_identified(member, hand + 0xe);
    g->party[member].inv[SLOT_HAND0 + hand] = -1;
    party_set_slot_identified(member, hand + 0xe, 0);
    result = spell_cast(spell, member);
    name_string = spell + 0x42;
    member_name = g->party[member].name;
    if (result == 1) {
        sprintf(g_text_buf, P32_GET(g_spell_msg_casts), member_name);
        res_string_get((unsigned char *)g_text_buf + strlen(g_text_buf), name_string);
        hud_msg_post(g_text_buf);
    } else if (result == 0) {
        hud_msg_post(P32_GET(g_spell_msg_fails));
    } else if (result == -2) {
        sprintf(g_text_buf, P32_GET(g_spell_msg_casts), member_name);
        res_string_get((unsigned char *)g_text_buf + strlen(g_text_buf), name_string);
        hud_msg_post(g_text_buf);
    } else {
        hud_msg_post(P32_GET(g_spell_msg_aborted));
        g->party[member].inv[SLOT_HAND0 + hand] = saved_item;
        party_set_slot_identified(member, hand + 0xe, saved_identified);
    }
    pnl->portrait_dirty[member] = 1;
}


/* Digging with the pick: on level 11 (0xb), standing at map column 2 .. 4 and row 0x77 .. 0x79 and while quest flag 0x40
   is clear, unearths a floor item (item 0x71) at the party position and sets quest flags 0x40 and 0x9d. */
void story_dig_with_pick(void)
{
    /* the map column and row are the integer parts of the 16.16 party position */
    if (quest_flag_test(0x40) == 0 && g_level == 0xb && (gw->party_x >> 16) >= 2 && (gw->party_x >> 16) <= 4 && (gw->party_y >> 16) >= 0x77 && (gw->party_y >> 16) <= 0x79) {
        floor_item_drop(0x80, 0x71, 0, gw->party_x, gw->party_y, 1, 0);
        quest_flag_set(0x40);
        quest_flag_set(0x9d);
    }
}

/* Moves item `item` from the pack (inv[0 .. 11]) of party member `member` into equipment slot `hand` (0 / 1 = SLOT_HAND0
   + hand): the first pack slot holding the item is emptied and its identified flag moves with it; marks the
   portrait for redraw.  Both record fields must be addressed through the same base symbol, otherwise the compiler
   reorders the two stores. */
#include "chars.h"
extern unsigned char party_slot_identified(int, int); extern void party_set_slot_identified(int, int, int);
void member_rearm_hand(int member, int hand, int item)
{
    int k;
    for (k = 0; k < 12; k++) {
        if (g->party[member].inv[k] == item) {
            g->party[member].inv[SLOT_HAND0 + hand] = item;
            g->party[member].inv[k] = -1;
            party_set_slot_identified(member, hand + 0xe, party_slot_identified(member, k));
            party_set_slot_identified(member, k, 0);
            pnl->portrait_dirty[member] = 1;
            return;
        }
    }
}


/* Healing potion: heals party member `member` by `amount` hit points (capped at the maximum) and uses the potion up
   (clears hand `hand`, then a short cooldown).  Prints "<name> does not need healing." and keeps the potion when the member is
   at full hit points; `amount` is a short parameter. */
void item_potion_heal(int member, int hand, short amount)
{
    if (!member_needs_healing(member)) {
        sprintf(g_text_buf, P32_GET(g_fmt_no_healing_needed), g->party[member].name);
        hud_msg_post(g_text_buf);
        return;
    }
    snd_sfx_queue(gd->snd_base_world + 2, 0xff, 1, 1);
    sprintf(g_text_buf, P32_GET(g_fmt_feels_better), g->party[member].name);
    hud_msg_post(g_text_buf);
    member_heal(member, amount);
    hud_clear_hand(member, hand);
    pnl->portrait_dirty[member] = 1;
    hud_set_hand_cooldown(member, hand, 0, 10);
}

/* The item in hand `hand` (0 / 1) of party member `member` is used (click on the hand button); `target` is the
   direction / target argument of an attack.  The clock is stopped meanwhile.  Nothing happens while the hand is on
   cooldown.  Dispatch: thrown / missile items are thrown (and the hand rearmed from the pack); weapons (blunt, edged,
   thrown class) attack through party_attack; scrolls (class 14) cast their spell (spell_cast_from_scroll; the three
   special scrolls 0x114, 0x115, 0x128 run story_use_special_scroll); everything else is dispatched on the item
   number: spell items, charged wands (missile_launch kinds 0, 3, 6; charges in g_item_charges, one used per
   use), potions (healing, extra healing, fire resistance, giant strength, speed, keoghtom's ointment), the bow and
   slings, documents and letters (item_read_document, with the magnifying glass 0x7a in the other hand
   item_read_with_glass), the story items (rod of rebirth, tome of evil, golden dust, pick) and the item that
   completes the game when the party holds all five relics (item 0x79).  The rules of the item uses are in itemrule.c
   (lane 4.U2: charges, potions, detect enemies, the staff, the ointment's test, the relics); here the dispatch, the
   hand buttons, sounds, messages, pickers, missiles and screens. */
#include <stdio.h>
#include "records.h"
#include "world.h"
#include "dice.h"


void item_use_hand(int member, int hand, int target)
{
    int id, cls, direction, mon, cured;
    clock_state_push(0);
    if (g->party[member].hand_cooldown[hand]) return;   /* B520: returns with the clock state still pushed */
    id = g->party[member].inv[SLOT_HAND0 + hand];
    cls = ITEMS[id].cls;
    if (id == -1) cls = ITEM_CLASS_EDGED;   /* no item: a bare-handed attack (ITEMS[-1].cls is read and dropped) */
    if (item_is_throwable(id)) {
        thrown_item_throw(id, party_slot_identified(member, hand + 0xe), THROW_DIR_AHEAD, member);
        hud_clear_hand(member, hand);
        member_rearm_hand(member, hand, id);
        hud_set_hand_cooldown(member, hand, 0, HAND_COOLDOWN_CHARGED);
    } else switch (cls) {
    case ITEM_CLASS_BLUNT: case ITEM_CLASS_EDGED: case ITEM_CLASS_THROWN:
        party_attack(member, hand, id, target);
        break;
    case ITEM_CLASS_SCROLL:
        /* scroll item number -> spell number (mage scrolls 0xa7 .. 0xc9 give spells below 0x50, priest scrolls from 0x50) */
        switch (id) {
            case 0x114: story_use_special_scroll(0x32, member, hand); break;
            case 0x115: story_use_special_scroll(0x33, member, hand); break;
            case 0x128: story_use_special_scroll(0x34, member, hand); break;
            case 0xa7: spell_cast_from_scroll(0, member, hand); break;
            case 0xa8: spell_cast_from_scroll(0x1, member, hand); break;
            case 0xa9: spell_cast_from_scroll(0x2, member, hand); break;
            case 0xaa: spell_cast_from_scroll(0x3, member, hand); break;
            case 0xab: spell_cast_from_scroll(0x4, member, hand); break;
            case 0xac: spell_cast_from_scroll(0x5, member, hand); break;
            case 0xad: spell_cast_from_scroll(0x6, member, hand); break;
            case 0xae: spell_cast_from_scroll(0xa, member, hand); break;
            case 0xaf: spell_cast_from_scroll(0xb, member, hand); break;
            case 0xb0: spell_cast_from_scroll(0xc, member, hand); break;
            case 0xb1: spell_cast_from_scroll(0xd, member, hand); break;
            case 0xb2: spell_cast_from_scroll(0xe, member, hand); break;
            case 0xb3: spell_cast_from_scroll(0xf, member, hand); break;
            case 0xb4: spell_cast_from_scroll(0x14, member, hand); break;
            case 0xb5: spell_cast_from_scroll(0x15, member, hand); break;
            case 0xb6: spell_cast_from_scroll(0x16, member, hand); break;
            case 0xb7: spell_cast_from_scroll(0x17, member, hand); break;
            case 0xb8: spell_cast_from_scroll(0x18, member, hand); break;
            case 0xb9: case 0xd3: spell_cast_from_scroll(0x19, member, hand); break;
            case 0xba: spell_cast_from_scroll(0x1a, member, hand); break;
            case 0xbb: spell_cast_from_scroll(0x1b, member, hand); break;
            case 0xbc: spell_cast_from_scroll(0x1c, member, hand); break;
            case 0xbd: spell_cast_from_scroll(0x1d, member, hand); break;
            case 0xbe: spell_cast_from_scroll(0x1e, member, hand); break;
            case 0xbf: spell_cast_from_scroll(0x1f, member, hand); break;
            case 0xc0: spell_cast_from_scroll(0x20, member, hand); break;
            case 0xc1: spell_cast_from_scroll(0x21, member, hand); break;
            case 0xc2: spell_cast_from_scroll(0x28, member, hand); break;
            case 0xc3: spell_cast_from_scroll(0x29, member, hand); break;
            case 0xc4: spell_cast_from_scroll(0x32, member, hand); break;
            case 0xc5: spell_cast_from_scroll(0x33, member, hand); break;
            case 0xc6: spell_cast_from_scroll(0x34, member, hand); break;
            case 0xc7: spell_cast_from_scroll(0x35, member, hand); break;
            case 0xc8: spell_cast_from_scroll(0x36, member, hand); break;
            case 0xc9: spell_cast_from_scroll(0x37, member, hand); break;
            case 0xca: spell_cast_from_scroll(0x50, member, hand); break;
            case 0xcb: spell_cast_from_scroll(0x51, member, hand); break;
            case 0xcc: spell_cast_from_scroll(0x52, member, hand); break;
            case 0xcd: spell_cast_from_scroll(0x53, member, hand); break;
            case 0xce: spell_cast_from_scroll(0x54, member, hand); break;
            case 0xcf: spell_cast_from_scroll(0x55, member, hand); break;
            case 0xd0: spell_cast_from_scroll(0x56, member, hand); break;
            case 0xd1: spell_cast_from_scroll(0x5a, member, hand); break;
            case 0xd2: spell_cast_from_scroll(0x5b, member, hand); break;
            case 0xd4: spell_cast_from_scroll(0x5d, member, hand); break;
            case 0xd5: spell_cast_from_scroll(0x5e, member, hand); break;
            case 0xd6: spell_cast_from_scroll(0x5f, member, hand); break;
            case 0xd7: spell_cast_from_scroll(0x64, member, hand); break;
            case 0xd8: spell_cast_from_scroll(0x65, member, hand); break;
            case 0xd9: spell_cast_from_scroll(0x66, member, hand); break;
            case 0xda: spell_cast_from_scroll(0x67, member, hand); break;
            case 0xdb: spell_cast_from_scroll(0x68, member, hand); break;
            case 0xdc: spell_cast_from_scroll(0x6e, member, hand); break;
            case 0xdd: spell_cast_from_scroll(0x6f, member, hand); break;
            case 0xde: spell_cast_from_scroll(0x70, member, hand); break;
            case 0xdf: spell_cast_from_scroll(0x71, member, hand); break;
            case 0xe0: spell_cast_from_scroll(0x78, member, hand); break;
            case 0xe1: spell_cast_from_scroll(0x79, member, hand); break;
            case 0xe2: spell_cast_from_scroll(0x7a, member, hand); break;
            case 0xe3: spell_cast_from_scroll(0x82, member, hand); break;
            case 0xe4: spell_cast_from_scroll(0x83, member, hand); break;
            case 0x12d: spell_cast_from_scroll(0x7b, member, hand); break;
        }
        break;
    default:
        switch (id) {
        case 0x7f: case 0x81: case 0x82: case 0x83: case 0x84:
            /* spell items that are used up by one attack */
            party_attack(member, hand, id, target);
            hud_clear_hand(member, hand);
            pnl->portrait_dirty[member] = 1;
            break;
        case 0x4c: case 0x14a: case 0x14b: case 0x14c: case 0x14d: case 0x4e: case 0x4d: case 0x14e: case 0x14f:
            /* charged wand: fires its missile (item_wand_missile: kind 0, 6 or 3) in a direction the player picks */
            if (item_charge_left(id)) {
                direction = spell_pick_direction(1);
                missile_launch(item_wand_missile(id), direction, member, gw->party_y, gw->party_x);
                if (item_charge_spend(id)) hud_clear_hand(member, hand);
            }
            hud_set_hand_cooldown(member, hand, 0, HAND_COOLDOWN_CHARGED);
            break;
        case 0x61: case 0x62: case 0x63: case 0x64:
            g_pending_story_event = 0x1a;
            break;
        case 0x49:
            story_use_rod_of_rebirth();
            break;
        case 0x35:
            story_use_tome_of_evil();
            break;
        case ITEM_BOW:
            item_shoot_bow(member);
            hud_set_hand_cooldown(member, hand, 0, ITEMS[id].speed * 9);
            break;
        case ITEM_SLING: case 0x5b:
            item_fire_sling(member, id, hand ^ 1);
            hud_set_hand_cooldown(member, hand, 0, ITEMS[id].speed * 9);
            break;
        case 0x38:
            item_read_document(2, 1, 0x20, 0x1e, 0xe);
            quest_flag_set(0x53);
            break;
        case 0x126:
            ui_show_picture(0x1f);
            break;
        case 0x78:
            item_read_document(3, 2, 0x34, 0xf, 0xe);
            break;
        case 0x79:
            /* the ending: needs all five relics (items 0x74, 0x5c, 0x76, 0x8b, 0x77), else story event 0x35 */
            if (item_relics_complete()) {
                g_world_active = 0;  /* story_end_game, expanded in line in the original */
                world_step_and_render();
                gfx_present_page();
                snd_sfx_flush_queue();
                cine_play(0xa);
                game_exit(0xc);
            }
            break;
        case 0x113:
            item_read_document(0xe, 0xf, 0x20, 0x1e, 0xe);
            quest_flag_set(0x4a);
            g_pending_story_event = 0x6b;
            break;
        case 0x8c:
            item_read_document(0xa, 0xa, 0x20, 0x1e, 0xf);
            break;
        case 0x8d:
            item_read_document(0xb, 0xb, 0x20, 0x1e, 0xf);
            break;
        case 0x8e:
            item_read_document(0xc, 0xd, 0x20, 0x1e, 0xf);
            quest_flag_set(0x49);
            break;
        case 0x8f:
            item_read_document(7, 7, 0x10, 0x1e, 0xf);
            break;
        case 0xe5:
            item_read_document(8, 8, 0x66, 0x1e, 0xe);
            break;
        case 0xe6:
            /* letter half: read through the magnifying glass when it is in the other hand */
            if (g->party[member].inv[(hand + SLOT_HAND0) ^ 1] == ITEM_MAGNIFYING_GLASS) item_read_with_glass(6, 6, 0x40, 0x1e, 0xf);
            else item_read_document(6, 6, 0x40, 0x1e, 0xe);
            break;
        case 0xe7:
            if (g->party[member].inv[(hand + SLOT_HAND0) ^ 1] == ITEM_MAGNIFYING_GLASS) item_read_with_glass(4, 3, 0x40, 0x1e, 0xf);
            else item_read_document(4, 3, 0x40, 0x1e, 0xe);
            break;
        case ITEM_MAGNIFYING_GLASS:
            /* the glass itself: reads the letter half (0xe6 or 0xe7) held in the other hand; the second one also sets quest flag 0x4f */
            if (g->party[member].inv[(hand + SLOT_HAND0) ^ 1] == 0xe6) item_read_with_glass(6, 6, 0x40, 0x1e, 0xf);
            if (g->party[member].inv[(hand + SLOT_HAND0) ^ 1] == 0xe7) {
                item_read_with_glass(4, 3, 0x40, 0x1e, 0xf);
                quest_flag_set(0x4f);
            }
            break;
        case 0xe8:
            item_read_document(0, 5, 0x20, 0x1e, 0xe);
            break;
        case 0xe9:
            item_read_document(9, 9, 0x20, 0x1e, 0xe);
            break;
        case 0xea:
            item_read_document(8, 0xc, 0x3e, 0x1e, 0xe);
            break;
        case 0xeb:
            item_read_document(0xd, 0xe, 0x34, 0x1e, 0xe);
            break;
        case 0x4b:
            /* charged item: detect enemies (effect lasts 0x708 ticks, shows the map) */
            if (item_charge_left(id)) {
                member_detect_enemies(member);
                if (item_charge_spend(id)) hud_clear_hand(member, hand);
                automap_screen(0);
            }
            hud_set_hand_cooldown(member, hand, 0, HAND_COOLDOWN_CHARGED);
            break;
        case 0x4f:
            /* charged item: the player picks a monster; unless it is of type 8 its flag 8 is set and its timer gets 0 .. 4 * 180 ticks */
            if (item_charge_left(id)) {
                mon = spell_pick_monster();
                if (mon != -1) {
                    item_staff_hold(mon);
                    if (item_charge_spend(id)) hud_clear_hand(member, hand);
                }
            }
            hud_set_hand_cooldown(member, hand, 0, HAND_COOLDOWN_CHARGED);
            break;
        case 0x3d: case 0x3e: case 0x40:
            /* the potions of fire resistance, giant strength and speed (item_potion_drink) */
            snd_sfx_queue(gd->snd_base_world + 2, 0xff, 1, 1);
            item_potion_drink(member, id);
            hud_clear_hand(member, hand);
            pnl->portrait_dirty[member] = 1;
            break;
        case 0x3f:
            /* potion of healing: 2d4 + 2 */
            item_potion_heal(member, hand, dice_roll(2, 4, 2, 0));
            break;
        case 0x3c:
            /* potion of extra healing: 3d8 + 3 */
            item_potion_heal(member, hand, dice_roll(3, 8, 3, 0));
            break;
        case 0x42:
            /* keoghtom's ointment: cures when the member is hurt or has no disease / poison bit (member_ointment_helps: B083) */
            cured = member_ointment_helps(member);
            if (cured) {
                hud_clear_hand(member, hand);
                spell_apply_cure(-1, member, member);
                pnl->portrait_dirty[member] = 1;
            }
            if (cured) sprintf(g_text_buf, P32_GET(g_fmt_feels_better), g->party[member].name);
            else sprintf(g_text_buf, P32_GET(g_fmt_no_ointment_needed), g->party[member].name);
            hud_msg_post(g_text_buf);
            break;
        case 0x7e: case 0x80: case 0x85: case 0x86:
            /* spell items that survive the attack */
            party_attack(member, hand, id, target);
            pnl->portrait_dirty[member] = 1;
            break;
        case 0x7c:
            story_use_golden_dust(member, hand);
            break;
        case 0x7b:
            snd_sfx_queue(gd->snd_base_world + 2, 0xff, 1, 1);
            hud_clear_hand(member, hand);
            pnl->portrait_dirty[member] = 1;
            quest_flag_set(0x3e);
            hud_party_say(member, 0x31e);
            break;
        case 0x65:
            story_dig_with_pick();
            break;
        case 0x73:
            /* fan of rays (spell_ray_fan, 3d6 damage) in a direction the player picks; breaks invisibility */
            direction = spell_pick_direction(1);
            party_break_invisibility(member);
            spell_ray_fan(direction - gvr->party_facing, direction - gvr->party_facing, 0x14, dice_roll(3, 6, 0, 0), 0x2100, 0, 0xb, 0, gw->party_x, gw->party_y);
            hud_set_hand_cooldown(member, hand, 0, ITEMS[id].speed * 9);
            break;
        }
    }
    clock_state_pop();
}

#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131 (docs/fixes.md "B1131"; lane 6.H): the game pad's Attack - every member whose hand is ready attacks where an
   attack can reach, through the hand buttons' own path (hud_click_hand -> item_use_hand), so that the rules, the
   cooldowns, the sounds and the messages are the original's. */
#include "c2mon.h"
extern void move_step_vector(int *, int *, int, int);
#define PAD_HAND_NONE   0               /* never used by Attack: potions, wands, scrolls, documents, keys, the story items */
#define PAD_HAND_MELEE  1               /* party_attack (a swing; the spell items 0x7e .. 0x86; an empty hand: fists) */
#define PAD_HAND_THROW  2               /* item_is_throwable: thrown straight ahead (thrown_item_throw) */
#define PAD_HAND_BOW    3               /* item_shoot_bow: an arrow of the quiver, straight ahead */
#define PAD_HAND_SLING  4               /* item_fire_sling: the other hand's stone (0x31 straight ahead, 0x5b aims) */
#define PAD_SLING2      0x5b            /* the second sling (aims at a visible monster itself) */
#define PAD_AHEAD_STEPS 64              /* the line ahead: at most 48 cells */

/* What item_use_hand does with hand `hand` of `member`, in its own order of tests: a throwable item is thrown; blunt,
   edged and thrown-class items and an empty hand swing (party_attack); a scroll is read; else by the item number - the
   spell items swing, the bow and the slings shoot, everything else is no attack (PAD_HAND_NONE).  A stone (class
   bullet) held beside a sling is the sling's ammunition: not thrown by hand (the sling fires it).  Pure. */
int party_attack_hand_kind(int member, int hand)
{
    int id = g->party[member].inv[SLOT_HAND0 + hand], other = g->party[member].inv[SLOT_HAND0 + (hand ^ 1)], cls;
    if (id == -1) return PAD_HAND_MELEE;
    cls = ITEMS[id].cls;
    if (item_is_throwable(id)) {
        if (cls == ITEM_CLASS_BULLET && (other == ITEM_SLING || other == PAD_SLING2)) return PAD_HAND_NONE;
        return PAD_HAND_THROW;
    }
    if (cls == ITEM_CLASS_BLUNT || cls == ITEM_CLASS_EDGED || cls == ITEM_CLASS_THROWN) return PAD_HAND_MELEE;
    if (cls == ITEM_CLASS_SCROLL) return PAD_HAND_NONE;
    if (id >= ITEM_SPELL_FIRST && id <= ITEM_SPELL_LAST) return PAD_HAND_MELEE;
    if (id == ITEM_BOW) return PAD_HAND_BOW;
    if (id == ITEM_SLING || id == PAD_SLING2) return PAD_HAND_SLING;
    return PAD_HAND_NONE;
}

/* Does a swing of `member` with `weapon` (item number, -1 fists) reach a monster?  The monster party_attack would pick
   (combat_pick_target: the shown view's monster in reach on the member's side) and the rear rank's rule of
   party_attack_resolve (no sky: a member of the rear row, index bit 1, reaches only with a two-handed weapon).  Pure. */
int party_attack_reaches(int member, int weapon)
{
    if (combat_pick_target(member) == -1) return 0;
    if (gd->level_header.sky_set == SKY_NONE && (member & 2) && (weapon == -1 || ITEMS[weapon].grip != ITEM_GRIP_TWO_HANDED)) return 0;
    return 1;
}

/* The hostile monster ahead: the monster a missile thrown straight ahead (along the party's facing, from its position)
   would meet, if it is visible.  Visible: a monster entry (kind 0) of the draw list of the page on screen
   (SHOWN_DRAW_LIST: what the player sees), present (not absent) and hostile (mon_type_is_hostile: the types a missile
   hits, missile_hit_monsters).  Ahead: the line is walked as a thrown item flies (move_step_vector, 0xc000 a step - in
   step movement a whole cell in the facing's eighth) for at most PAD_AHEAD_STEPS steps; at each point a visible hostile
   whose hit box (its type's radius around its position, missile_hit_monsters' test) holds the point is the answer; the
   line ends at the map's edge, in a wall cell that is no passage (wall set, neither mark nor pass) and in a door cell.
   Returns the monster index, or -1.  Pure (reads the shown draw list, the monsters and the map). */
int party_target_ahead(void)
{
    int k, s, row, col, d_col, d_row, r, c, n = 0, mon, rad; int cand[64];
    struct map_cell *cell;
    for (k = 0; k < SHOWN_DRAW_COUNT && n < 64; k++) {
        if (SHOWN_DRAW_LIST[k].kind != 0) continue;
        mon = SHOWN_DRAW_LIST[k].index;
        if (gh->monsters[mon].absent || !mon_type_is_hostile(gh->monsters[mon].type)) continue;
        cand[n++] = mon;
    }
    if (!n) return -1;
    row = gw->party_y; col = gw->party_x;
    move_step_vector(&d_col, &d_row, 0xc000, gvr->party_facing);
    for (s = 0; s < PAD_AHEAD_STEPS; s++) {
        row += d_row; col += d_col;
        r = row >> 16; c = col >> 16;
        if (row < 0 || col < 0 || r >= gd->level_header.height || c >= gd->level_header.width) return -1;
        for (k = 0; k < n; k++) {
            mon = cand[k]; rad = P32_GET(gw->monster_types)[gh->monsters[mon].type].radius;
            if (col >= gh->monsters[mon].col - rad && col <= gh->monsters[mon].col + rad
                && row >= gh->monsters[mon].row - rad && row <= gh->monsters[mon].row + rad) return mon;
        }
        cell = &((struct map_cell *)g->level_map)[r * gd->level_header.width + c];
        if ((cell->wall && !cell->mark && !cell->pass) || cell->door) return -1;
    }
    return -1;
}

/* Is there ammunition for the bow / sling of `member` in hand `hand`?  The bow: a quiver (the key slot) with an arrow in
   it, as item_shoot_bow takes it; a sling: the other hand holds a stone (class bullet) or a pouch (a container of kind 3)
   with one, as item_fire_sling takes it.  Pure. */
int party_attack_has_ammo(int member, int hand)
{
    int id = g->party[member].inv[SLOT_HAND0 + hand], held, ct, k;
    if (id == ITEM_BOW) {
        held = g->party[member].inv[SLOT_KEY];
        if (held == -1) return 0;
        ct = ITEMS[held].sub;
        for (k = 0; k < g_container_types[ct].capacity; k++) if (P32_GET(g_container_types[ct].slots)[k] != -1) return 1;
        return 0;
    }
    held = g->party[member].inv[SLOT_HAND0 + (hand ^ 1)];
    if (held == -1) return 0;
    if (ITEMS[held].cls == ITEM_CLASS_BULLET) return 1;
    if (ITEMS[held].cls != ITEM_CLASS_CONTAINER) return 0;
    ct = ITEMS[held].sub;
    if (g_container_types[ct].kind != 3) return 0;
    for (k = 0; k < g_container_types[ct].capacity; k++) if (P32_GET(g_container_types[ct].slots)[k] != -1) return 1;
    return 0;
}

/* The pad's Attack (the main loop, once per world step while the button is held): for each member who is there and can
   act (status), for each hand that is ready (no cooldown) and usable by the game's own rules (member_hand_usable: the
   class weapon lists, the rear rank, two weapons, the two-handed grip): a melee hand (party_attack_hand_kind) only when
   party_attack_reaches; a thrown item, the bow (with an arrow) and the first sling (with a stone) only when a hostile
   is visible ahead (party_target_ahead); the aiming sling 0x5b (with a stone) when a hostile is visible at all; a hand
   of no attack never.  Such a hand is clicked as the hand button is (hud_click_hand(member, hand, 1)).  The tests run
   just before each click, so a monster that an earlier hand killed is not swung at.  A hand in cooldown is never
   clicked (item_use_hand would leave the clock stopped: B520).  Returns the number of hands clicked. */
int party_attack_all(void)
{
    int m, h, kind, id, ok, n = 0, k, any;
    struct party_member *pm;
    for (m = 0; m < 4; m++) {
        pm = &g->party[m];
        for (h = 0; h < 2; h++) {
            if (pm->status & (MEMBER_GONE | MEMBER_CANNOT_ACT)) break;
            if (pm->hand_cooldown[h]) continue;
            if (!member_hand_usable(m, h)) continue;
            kind = party_attack_hand_kind(m, h);
            id = pm->inv[SLOT_HAND0 + h];
            switch (kind) {
            case PAD_HAND_MELEE: ok = party_attack_reaches(m, id); break;
            case PAD_HAND_THROW: ok = party_target_ahead() != -1; break;
            case PAD_HAND_BOW: ok = party_attack_has_ammo(m, h) && party_target_ahead() != -1; break;
            case PAD_HAND_SLING:
                ok = party_attack_has_ammo(m, h);
                if (ok && id == ITEM_SLING) ok = party_target_ahead() != -1;
                else if (ok) {
                    for (any = 0, k = 0; k < SHOWN_DRAW_COUNT; k++)
                        if (SHOWN_DRAW_LIST[k].kind == 0 && !gh->monsters[SHOWN_DRAW_LIST[k].index].absent
                            && mon_type_is_hostile(gh->monsters[SHOWN_DRAW_LIST[k].index].type)) any = 1;
                    ok = any;
                }
                break;
            default: ok = 0;
            }
            if (!ok) continue;
            hud_click_hand(m, h, 1);
            n++;
        }
    }
    return n;
}
#endif
