/* @modular CODE1 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "codes.h"
#include "c1chgen.h"
#include "c1color.h"
#include "c1cursor.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1svc.h"
#include "c1res.h"
#include "c1rules.h"
#include "c1snd.h"
#include "c1text.h"
#include "res_fmt.h"
#include "resfiles.h"
#include "c1state.h"
#include "engdraw.h"
#define CHARGEN_STEP_CLASS 3
#define CHARGEN_STEP_PORTRAIT 5
#define CHARGEN_STEP_REVIEW 6
#define CHARGEN_STEP_DONE 7 /* one past the last screen: the main loop starts over */
#define HIT_NONE (-1)
#define HIT_BACK 0 /* the card at the bottom of the sheet column (back / leave) */
#define HIT_ACCEPT 0xff /* the extra card of the class and portrait screens (accept / next page) */
#define SHEET_X 0x114 /* first coordinate of the character sheet column */
#define CARD_WIDTH 0x7a
#define CARD_HEIGHT 0x30
#define SHEET_ROW_SEX 3 /* second coordinate of each sheet panel */
#define SHEET_ROW_RACE 0x38
#define SHEET_ROW_CLASS 0x6d
#define SHEET_ROW_ALIGNMENT 0xa2
#define SHEET_ROW_PORTRAIT 0xd7
#define SHEET_ROW_STATS 0x10c
#define CARD_BLANK 0x15 /* sprite id of an empty card slot; also the card dropped by the flying sprite */
#define RES_CARD_BACK 0x1e /* + card index: the empty background of card slot k */
#define RES_CLASS_ICON 6 /* + class */
#define RES_SEX_ICON 0xc /* + sex */
#define RES_ALIGN_ICON 0xe /* + alignment */
#define FACES_PER_SEX 0x17
#define FACE_COUNT 0x2e /* both sexes: portrait resource ids g_face_res_base .. + 0x2d */
#define PORTRAITS_PER_PAGE 6
#define PORTRAITS_OFFERED 0x12 /* three pages */
#define TEXT_CLICK_ACCEPT 0x2b /* replaced by the built-in string g_msg_click_accept */
#define TEXT_STAT_LABEL 0x2f /* first of the labels of the stat panel (six abilities, age, armour class, level(s), hit points) */
#define STARTING_XP 35004 /* experience points of a new character, shared by its classes */
#define XP_TABLE_UNIT 1000 /* g_class_xp_table holds thousands of experience points */
#define CLASS_LEVEL_COUNT 20 /* levels in a row of g_class_xp_table */
#define NAME_MAX_CHARS 15
#define NAME_FIELD_WIDTH 0x30 /* pixels */
#define GREY_RAMP_COUNT 0x1c /* palette entries 0..27 are the grey ramp the grey tables map to */
#define CHARGEN_EXIT_PLAY 0xa /* both characters made: write CHARS and start the game */
#define CHARGEN_EXIT_PLAY_KEEP 0xb /* the same, but the devices and the text file stay open */
#define CARD_CAPTION_BOTTOM 9 /* the entries of g_card_state after the nine cards: the text indexes of the two captions */
#define CARD_CAPTION_SECOND 10
#define CARD_ACCEPT 13 /* g_card_pos: the position of the accept card (its x) ... */
#define CARD_ACCEPT_ROW 4 /* ... and the entry whose y is its y */
#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131, lane 6.O (docs/gamepad.md 9; include/engpad.h): character creation on the game pad.  Its screens wait for a
   click on a card (chargen_wait_choice, the portrait screen's own loop): the targets are the cards shown - the offered ones
   of cards 0 .. 5 (the review's 6 .. 8; while the abilities are edited the stat card's lines), the card at the foot of the
   sheet (back / leave) when it has its caption, the accept card of the class and portrait screens; A clicks the card (the
   screen's own hit test takes it), B clicks the foot card.  The name is typed on the letter grid (B and the grid's ESC are
   Backspace here: Esc leaves character creation). */
#include "engpad.h"
static int padc_targets(int *out, int max)
{
    int n = 0, card, lo, hi, line, *e;
#define PADC_PUT(id, r, c, h, w) do { if (n < max) { e = out + EPAD_TINTS * n++; e[0] = id; e[1] = r; e[2] = c; e[3] = h; e[4] = w; e[5] = (r) + (h) / 2; e[6] = (c) + (w) / 2; e[7] = 0; } } while (0)
    lo = 6; hi = 9;                     /* the review's cards 6 .. 8, unless one of cards 0 .. 5 is offered */
    for (card = 0; card < 6; card++) if (cg->card_state[card].next_sprite != -1 && cg->card_state[card].next_sprite != CARD_BLANK) { lo = 0; hi = 6; }
    if (cg->step == CHARGEN_STEP_REVIEW) { lo = 6; hi = 9; }
    for (card = lo; card < hi; card++) {
        if (cg->card_state[card].next_sprite == -1 || cg->card_state[card].next_sprite == CARD_BLANK) continue;
        if (card == 7 && cg->card_state[6].next_sprite == 0x2c) {    /* the abilities edited: the stat card's lines */
            for (line = 0; line < 11; line++)
                if (line < 6 || line == 10) PADC_PUT(800 + line, 0x60 + line * 10, g_card_pos[7].y, 10, CARD_HEIGHT);
            continue;
        }
        PADC_PUT(card + 1, g_card_pos[card].x, g_card_pos[card].y, CARD_WIDTH, CARD_HEIGHT);
    }
    if (cg->step == CHARGEN_STEP_CLASS || cg->step == CHARGEN_STEP_PORTRAIT) PADC_PUT(HIT_ACCEPT, g_card_pos[CARD_ACCEPT].x, g_card_pos[CARD_ACCEPT_ROW].y, CARD_WIDTH, CARD_HEIGHT);
    if (cg->card_state[CARD_CAPTION_BOTTOM].next_sprite != -1) PADC_PUT(HIT_BACK, SHEET_X, SHEET_ROW_STATS, 0x18e - SHEET_X, CARD_HEIGHT);
#undef PADC_PUT
    return n;
}
static const struct epad_screen padc_cards = { .kind = EPAD_CLICKS, .back = EPAD_BACK_TARGET, .back_id = HIT_BACK, .start_id = 1, .grid_row = -1, .targets = padc_targets };
static const struct epad_screen padc_name = { .kind = EPAD_TEXT, .b_scan = 0x0e, .grid_row = 0x120 };
#endif
#define IS_FACE_SPRITE(v) ((v) >= cg->face_res_base && cg->face_res_base + FACE_COUNT > (v))
/* @fragment CODE1:m10010:3 */

/* Loads text number `text_index` of the file T (open: g_chargen_text_fd) into `buf` as a NUL terminated string
   (res_text_load: the file's layout and encoding). */
void chargen_text_load(char *buf, int text_index)
{
    res_text_load(cg->text_fd, text_index, buf);
}

/* Draws the caption `text` on the card whose top left corner is (x, y) and whose width is `width`; `field_width` is the width
   of the field the text is centred in (the height of the card).  mode 0: card background through `remap_table`, the words
   of the text side by side, 10 pixels apart, centred; 1: label at the left of a plain card; 2: label at its right end;
   3: the narrow card (resource 0x17), centred; 4 and 5: two-word text, first word left and second word right (5: on the
   card that is already drawn). */
void chargen_draw_card_label(int x, int y, int width, int field_width, char *text, int mode, unsigned char *remap_table)
{
    char *words, *scan, *halves, *word;
    int word_count, word_x;
    if (mode == 0) {
        gfx_draw_res_remap(0, x, y, 0x1a, 7, remap_table);
        words = eng_mem_alloc(strlen(text) + 1);
        strcpy(words, text);
        for (scan = words, word_count = 0; *scan; word_count++) {
            while (*scan != ' ' && *scan) scan++;
            if (*scan == ' ') *scan++ = 0;
        }
        word_x = x + width / 2 - word_count * 5;
        for (word = words; word_count; word_count--) {
            text_draw_centred(word_x, y, field_width, word, 0);
            while (*word) word++;
            word++;
            word_x += 10;
        }
        eng_mem_free(words);
    } else if (mode == 1) {
        gfx_draw_res(0, x, y, 0x1a, 7);
        text_draw_centred(x + 8, y, field_width, text, 0);
    } else if (mode == 2) {
        gfx_draw_res(0, x, y, 0x1a, 7);
        text_draw_centred(x + width - 0x11, y, field_width, text, 0);
    } else if (mode == 3) {
        gfx_draw_res(0, x, y, 0x17, 7);
        text_draw_centred(width / 2 + x - 5, y, field_width, text, 0);
    } else if (mode == 4 || mode == 5) {
        if (mode != 5) gfx_draw_res(0, x, y, 0x1a, 7);
        halves = eng_mem_alloc(strlen(text) + 1);
        strcpy(halves, text);
        for (word = halves; *word; ) {
            while (*word != ' ' && *word) word++;
            if (*word == ' ') *word++ = 0;
        }
        scan = halves;
        text_draw_centred(x + 8, y, field_width, scan, 0);
        while (*scan) scan++;
        scan++;
        text_draw_centred(x + width - 0x10, y, field_width, scan, 0);
        eng_mem_free(halves);
    }
}

/* Returns the hit code of screen position (x, y): 1 + the index of the card (cards 0..5, or 6..8 on the review screen) that
   contains it, HIT_BACK for the card at the foot of the sheet column, HIT_ACCEPT for the accept card (class and portrait
   screens only) or HIT_NONE.  When cards overlap the later test wins. */
int chargen_hit_test(int x, int y)
{
    int hit, card, card_end, accept_x, accept_y;
    hit = HIT_NONE;
    if (cg->step == CHARGEN_STEP_REVIEW) {
        card = 6;
        card_end = 9;
    } else {
        card = 0;
        card_end = 6;
    }
    for (; card < card_end; card++) if (x >= g_card_pos[card].x && g_card_pos[card].x + CARD_WIDTH > x && y >= g_card_pos[card].y && g_card_pos[card].y + CARD_HEIGHT > y) hit = card + 1;
    if (x >= SHEET_X && x < 0x18e && y >= 0x10c && y < 0x13c) hit = HIT_BACK;
    accept_x = g_card_pos[CARD_ACCEPT].x;
    accept_y = g_card_pos[CARD_ACCEPT_ROW].y;
    if ((cg->step == CHARGEN_STEP_CLASS || cg->step == CHARGEN_STEP_PORTRAIT) && x >= accept_x && accept_x + CARD_WIDTH > x && y >= accept_y && accept_y + CARD_HEIGHT > y) hit = HIT_ACCEPT;
    return hit;
}

/* Waits until a mouse button is pressed on a card and returns its hit code (chargen_hit_test); the button state goes to
   cgr->buttons.  On the review screen the keypad keys + and - return 7 and 9, the codes of the cards that raise
   and lower an ability. */
int chargen_wait_choice(void)
{
    struct eng_event ev;
    int hit;
    while (cursor_poll_buttons());
    for (;;) {
        if (!cursor_poll_buttons()) {
            if (cg->step != CHARGEN_STEP_REVIEW) continue;
            if (eng_next_event(&ev, ENG_EVENT_PEEK) && ev.code == 0x14e) return 7; /* keypad + */
            if (eng_next_event(&ev, ENG_EVENT_PEEK) && ev.code == 0x14a) return 9; /* keypad - */
            continue;
        }
        cgr->buttons = g_cursor_drawn_buttons;
        if ((hit = chargen_hit_test(g_cursor_drawn_x, g_cursor_drawn_y)) >= 0) return hit;
    }
}

/* Draws the panels of the character sheet of the current member (g_chargen_slot) that exist after `step` screens: 1 sex
   icon, 2 race icon, 3 class icons (one per class, stacked), 4 alignment icon, 5 portrait with name, 6 stat panel. */
void chargen_draw_sheet_panel(int step)
{
    int k, class_code;
    if (step >= 1) gfx_draw_res_remap(0, SHEET_X, SHEET_ROW_SEX, cg->party[cg->slot].sex + RES_SEX_ICON, 7, cg->fade_tables);
    if (step >= 2) gfx_draw_res_remap(0, SHEET_X, SHEET_ROW_RACE, cg->party[cg->slot].race, 7, cg->fade_tables);
    if (step >= 3)
        for (k = 2; k >= 0; k--) {
            class_code = cg->party[cg->slot].cls[k];
            if (class_code != CLASS_NONE) gfx_draw_res_remap(0, SHEET_X - k * 0x14, SHEET_ROW_CLASS - k, class_code + RES_CLASS_ICON, 7, cg->fade_tables);
        }
    if (step >= 4) gfx_draw_res_remap(0, SHEET_X, SHEET_ROW_ALIGNMENT, cg->party[cg->slot].alignment + RES_ALIGN_ICON, 7, cg->fade_tables);
    if (step >= 5) {
        gfx_draw_res(0, SHEET_X, SHEET_ROW_PORTRAIT, 0x14, 7);
        gfx_draw_res(0, SHEET_X + 0x15, SHEET_ROW_PORTRAIT, cg->party[cg->slot].sex * FACES_PER_SEX + cg->face_res_base + cg->party[cg->slot].face, 1);
        if (cg->made[cg->slot]) text_draw_centred(SHEET_X + 2, SHEET_ROW_PORTRAIT, NAME_FIELD_WIDTH, cg->party[cg->slot].name, 0);
    }
    if (step >= 6) chargen_draw_stat_panel(SHEET_X, SHEET_ROW_STATS);
}

/* Draws the nine cards of the current screen (the sprite each card is to show next, g_card_state[].next_sprite; -1: no card)
   and the captions of the two cards at the foot of the sheet column.  On the first screen sprite 1 is a character card
   (cg->card_sprites[card]); card 7 shows the name or stat sprite; a portrait id is drawn as a frame plus the face. */
void chargen_draw_cards(void)
{
    int card;
    for (card = 0; card < 9; card++) {
        if (cg->card_state[card].next_sprite == -1) continue;
        if (cg->step == 0 && cg->card_state[card].next_sprite == 1) gfx_draw_image(0, g_card_pos[card].x, g_card_pos[card].y, P32_GET(cg->card_sprites[card]));
        else if (card == 7 && cg->card_state[card].next_sprite != 0x14) gfx_draw_image(0, g_card_pos[card].x, g_card_pos[card].y, P32_GET(cg->card_sprites[CARD_SPRITE_STATS]));
        else if (IS_FACE_SPRITE(cg->card_state[card].next_sprite)) {
            gfx_draw_res(0, g_card_pos[card].x, g_card_pos[card].y, 0x14, 7);
            gfx_draw_res_remap(0, g_card_pos[card].x + 0x15, g_card_pos[card].y, cg->card_state[card].next_sprite, 1, cg->grey_tables);
        } else gfx_draw_res_remap(0, g_card_pos[card].x, g_card_pos[card].y, cg->card_state[card].next_sprite, 7, cg->fade_tables);
    }
    if (cg->card_state[CARD_CAPTION_BOTTOM].next_sprite != -1) {
        chargen_text_load(cg->text_buf, cg->card_state[CARD_CAPTION_BOTTOM].next_sprite);
        chargen_draw_card_label(SHEET_X, SHEET_ROW_STATS, CARD_WIDTH, CARD_HEIGHT, cg->text_buf, 0, cg->fade_tables);
    }
    if (cg->card_state[CARD_CAPTION_SECOND].next_sprite != -1) {
        chargen_text_load(cg->text_buf, cg->card_state[CARD_CAPTION_SECOND].next_sprite);
        chargen_draw_card_label(SHEET_X, SHEET_ROW_PORTRAIT, CARD_WIDTH, CARD_HEIGHT, cg->text_buf, 0, cg->fade_tables);
    }
}

/* Animates the change of the cards lo .. hi-1 from the sprite they show (g_card_state[].old_sprite) to the one they are to
   show (next_sprite): every card runs through the phases 0..11, one more card per frame.  Phase 0 shows the old card, 1..5
   squeeze it to a line (scaled sprites), 6 the line itself, 7..11 open the new card, from 12 on it is shown whole.  Cards
   whose sprite does not change are simply redrawn.  During the first two frames the captions are redrawn and the card area
   is copied to the other page; later frames flip the page.  The final state is drawn by chargen_draw_cards. */
void chargen_flip_cards(int lo, int hi)
{
    int k, frame, y_mid, scale;
    unsigned char phase[9];
    memset(phase, 0, 9);
    res_load(0x14, 7);
    for (k = lo; k < hi; k++) {
        if (cg->card_state[k].next_sprite < 0) continue;
        if (!cg->step && cg->card_state[k].next_sprite == 1) continue;
        if (k == 7 && cg->card_state[k].next_sprite != 0x14) continue;
        if (IS_FACE_SPRITE(cg->card_state[k].next_sprite)) res_load(cg->card_state[k].next_sprite, 1);
        else res_load(cg->card_state[k].next_sprite, 7);
    }
    for (frame = 0; phase[hi - 1] != 11; frame++) {
        gfx_set_draw_page(g_draw_page);
        if (!cg->step && frame < 2) gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
        for (k = lo; k - lo <= frame && k < hi; k++) phase[k]++;
        for (k = lo; k < hi; k++) {
            int card_phase, x, y, shown, next;
            card_phase = phase[k];
            x = g_card_pos[k].x;
            y = g_card_pos[k].y;
            shown = cg->card_state[k].old_sprite;
            next = cg->card_state[k].next_sprite;
            if (next == -1) continue;
            if (next == shown) {
                if (k == 7 && next != 0x14) gfx_draw_image(0, x, y, P32_GET(cg->card_sprites[CARD_SPRITE_STATS]));
                else if (IS_FACE_SPRITE(shown)) {
                    gfx_draw_res(0, x, y, 0x14, 7);
                    gfx_draw_res_remap(0, x + 0x15, y, next, 1, cg->grey_tables);
                } else gfx_draw_res_remap(0, x, y, next, 7, cg->fade_tables);
            } else if (card_phase == 0) {
                if (!cg->step && shown == 1) gfx_draw_image(0, x, y, P32_GET(cg->card_sprites[k]));
                else if (IS_FACE_SPRITE(shown)) {
                    gfx_draw_res(0, x, y, 0x14, 7);
                    gfx_draw_res_remap(0, x + 0x15, y, shown, 1, cg->grey_tables);
                } else if (k == 7 && shown != 0x15) gfx_draw_image(0, x, y, P32_GET(cg->card_sprites[CARD_SPRITE_OLD_STATS]));
                else gfx_draw_res(0, x, y, shown, 7);
            } else if (card_phase > 0 && card_phase < 6) {
                scale = 6 - card_phase;
                gfx_draw_res(0, x, y, k + RES_CARD_BACK, 7);
                if (!cg->step && shown == 1) gfx_draw_sprite_scaled(0, scale, 10, 1, 1, P32_GET(cg->card_sprites[k]), x, y + 0x18 - (scale * 48 + 3) / 6 / 2);
                else if (IS_FACE_SPRITE(shown)) {
                    y = y + 0x18 - (scale * 48 + 3) / 6 / 2;
                    gfx_draw_sprite_scaled(0, scale, 10, 1, 1, res_get(0x14, 7), x, y);
                    gfx_draw_sprite_scaled(1, scale, 10, 1, 1, res_get(shown, 1), x + 0x15, y);
                } else if (k == 7 && shown != 0x15) gfx_draw_sprite_scaled(0, scale, 10, 1, 1, P32_GET(cg->card_sprites[CARD_SPRITE_OLD_STATS]), x, y + 0x18 - (scale * 48 + 3) / 6 / 2);
                else gfx_draw_sprite_scaled(0, scale, 10, 1, 1, res_get(shown, 7), x, y + 0x18 - (scale * 48 + 3) / 6 / 2);
            } else {
                y_mid = y + 0x18;
                if (card_phase == 6) {
                    gfx_draw_res(0, x, y, k + RES_CARD_BACK, 7);
                    gfx_hline(x, y_mid, 0x7a, cg->card_edge_colour[0]);
                } else if (card_phase > 6 && card_phase < 12) {
                    scale = 6 - (12 - card_phase);
                    gfx_draw_res(0, x, y, k + RES_CARD_BACK, 7);
                    if (!cg->step && next == 1) gfx_draw_sprite_scaled(0, scale, 6, 1, 1, P32_GET(cg->card_sprites[k]), x, y_mid - (scale * 48 + 3) / 6 / 2);
                    else if (k == 7 && next != 0x14) gfx_draw_sprite_scaled(0, scale, 6, 1, 1, P32_GET(cg->card_sprites[CARD_SPRITE_STATS]), x, y_mid - (scale * 48 + 3) / 6 / 2);
                    else if (IS_FACE_SPRITE(next)) {
                        gfx_draw_sprite_scaled(0, scale, 6, 1, 1, res_get(0x14, 7), x, y_mid - (scale * 48 + 3) / 6 / 2);
                        gfx_draw_sprite_scaled(1, scale, 6, 1, 1, res_get(next, 1), x + 0x15, y_mid - (scale * 48 + 3) / 6 / 2);
                    } else gfx_draw_sprite_scaled(0, scale, 6, 1, 1, res_get(next, 7), x, y_mid - (scale * 48 + 3) / 6 / 2);
                } else if (card_phase >= 12) {
                    if (!cg->step && next == 1) gfx_draw_image(0, x, y, P32_GET(cg->card_sprites[k]));
                    else if (k == 7 && next != 0x14) gfx_draw_image(0, x, y, P32_GET(cg->card_sprites[CARD_SPRITE_STATS]));
                    else if (IS_FACE_SPRITE(next)) {
                        gfx_draw_res(0, x, y, 0x14, 7);
                        gfx_draw_res_remap(0, x + 0x15, y, next, 1, cg->grey_tables);
                    } else gfx_draw_res(0, x, y, next, 7);
                }
            }
        }
        if (frame < 2) {
            if (cg->card_state[CARD_CAPTION_BOTTOM].next_sprite != -1) {
                chargen_text_load(cg->text_buf, cg->card_state[CARD_CAPTION_BOTTOM].next_sprite);
                chargen_draw_card_label(SHEET_X, SHEET_ROW_STATS, CARD_WIDTH, CARD_HEIGHT, cg->text_buf, 0, cg->fade_tables);
            }
            if (cg->card_state[CARD_CAPTION_SECOND].next_sprite != -1) {
                chargen_text_load(cg->text_buf, cg->card_state[CARD_CAPTION_SECOND].next_sprite);
                chargen_draw_card_label(SHEET_X, SHEET_ROW_PORTRAIT, CARD_WIDTH, CARD_HEIGHT, cg->text_buf, 0, cg->fade_tables);
            }
            cursor_copy_rect(g_draw_page, 0xec, 0, 0xa4, 0x140);
        } else {
            cursor_flip_page(g_draw_page);
            g_draw_page ^= 1;
        }
    }
    gfx_set_draw_page(g_draw_page);
    chargen_draw_cards();
    cursor_flip_page(g_draw_page);
    g_draw_page ^= 1;
}

#pragma pack(1)
struct sprite_header { char pad[4]; unsigned short width; unsigned char height; };
#pragma pack()
/* Draws the background of a creation screen on both pages (picture, message bar with g_chargen_msg, the nine empty cards
   and, when `sheet_step` is not 0, the sheet panels up to that step), then deals a card to every card slot that is going
   to be used: a flying sprite (the frames cg->flyer_frames, mirrored where cg->flyer_flip says so) crosses the screen from
   the left edge to the slot in 12 steps, restoring the background behind it, and drops the blank card (CARD_BLANK). */
void chargen_deal_cards(int sheet_step)
{
    int target_x; int j; int flyer_frame; int saved_w[2]; int start_x; int saved_h[2]; int saved_x[2]; int fly_x; int saved_y[2]; int target_y; struct sprite_header *sprite; int card_slot; int start_y; int fly_y; int k; void *save_buf[2]; int i;
    save_buf[0] = eng_mem_alloc(0x3540);
    save_buf[1] = eng_mem_alloc(0x3540);
    for (i = 0; i < 2; i++) {
        gfx_set_draw_page(g_draw_page);
        if (!cg->step) gfx_draw_resource_picture(0, 0, 0x18, 7);
        gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
        gfx_draw_res(0, 5, 0, 0x2a, 7);
        text_draw_centred(5, 0, 0x140, g_chargen_msg, 1);
        for (card_slot = 0; card_slot < 9; card_slot++) gfx_draw_res(0, g_card_pos[card_slot].x, g_card_pos[card_slot].y, card_slot + RES_CARD_BACK, 7);
        if (sheet_step) chargen_draw_sheet_panel(sheet_step);
        cursor_flip_page(g_draw_page);
        g_draw_page ^= 1;
    }
    res_get(0x15, 7);
    res_get(0x27, 7);
    res_get(0x28, 7);
    res_get(0x29, 7);
    for (k = 0; k < 9; k++) {
        if (cg->card_state[k].next_sprite == -1) continue;
        fly_y = 0xa0;
        start_y = 0xa0;
        fly_x = -0x38;
        start_x = -0x38;
        target_y = g_card_pos[k].y + 0x18;
        target_x = g_card_pos[k].x + 0x3d;
        for (flyer_frame = 0, j = 0; j < 12; j++) {
            gfx_set_draw_page(g_draw_page);
            if (j >= 2) gfx_put_block(save_buf[g_draw_page], saved_x[g_draw_page], saved_y[g_draw_page], saved_w[g_draw_page], saved_h[g_draw_page]);
            sprite = res_get(cg->flyer_frames[flyer_frame], 7);
            if (cg->flyer_flip[flyer_frame]) gfx_image_mirror(0, sprite);
            saved_x[g_draw_page] = fly_x - sprite->width / 2;
            saved_y[g_draw_page] = fly_y - sprite->height * 2;
            saved_w[g_draw_page] = sprite->width;
            saved_h[g_draw_page] = sprite->height * 8;
            gfx_get_block(save_buf[g_draw_page], saved_x[g_draw_page], saved_y[g_draw_page], saved_w[g_draw_page], saved_h[g_draw_page]);
            gfx_draw_image_clipped(0, saved_x[g_draw_page], saved_y[g_draw_page], sprite);
            if (cg->flyer_flip[flyer_frame]) gfx_image_mirror(0, sprite);
            flyer_frame = (flyer_frame + 1) % 12;
            fly_y = start_y + ((target_y - start_y) * (j + 1) + 6) / 12;
            fly_x = start_x + ((target_x - start_x) * (j + 1) + 6) / 12;
            cursor_flip_page(g_draw_page);
            g_draw_page ^= 1;
        }
        gfx_set_draw_page(g_draw_page);
        gfx_put_block(save_buf[g_draw_page], saved_x[g_draw_page], saved_y[g_draw_page], saved_w[g_draw_page], saved_h[g_draw_page]);
        gfx_draw_res(0, g_card_pos[k].x, g_card_pos[k].y, 0x15, 7);
        cursor_flip_page(g_draw_page);
        g_draw_page ^= 1;
        gfx_set_draw_page(g_draw_page);
        gfx_put_block(save_buf[g_draw_page], saved_x[g_draw_page], saved_y[g_draw_page], saved_w[g_draw_page], saved_h[g_draw_page]);
        gfx_draw_res(0, g_card_pos[k].x, g_card_pos[k].y, 0x15, 7);
        cursor_flip_page(g_draw_page);
        g_draw_page ^= 1;
    }
    eng_mem_free(save_buf[0]);
    eng_mem_free(save_buf[1]);
}

/* Sets up a creation screen: the sprite of each of the cards 0..8 (CARD_BLANK / -1: none), the text indexes of the two
   captions at the foot of the sheet column (entries 9 and 10 of g_card_state), and the message bar text (-1: none;
   TEXT_CLICK_ACCEPT: the built-in string).  Then deals the cards (the sheet panels up to `sheet_step` are drawn), loads the
   resources of the sprites and flips the cards in: cards 2..3 on the first two screens, 0..5 on the others, 6..8 on the
   review screen. */
void chargen_setup_screen(int sheet_step, int card0_sprite, int card1_sprite, int card2_sprite, int card3_sprite, int card4_sprite, int card5_sprite, int card6_sprite, int card7_sprite, int card8_sprite, int bottom_caption, int second_caption, int text_index)
{
    int i, k;
    for (i = 0; i < 11; i++) cg->card_state[i].old_sprite = CARD_BLANK;
    cg->card_state[0].next_sprite = card0_sprite; cg->card_state[1].next_sprite = card1_sprite; cg->card_state[2].next_sprite = card2_sprite; cg->card_state[3].next_sprite = card3_sprite;
    cg->card_state[4].next_sprite = card4_sprite; cg->card_state[5].next_sprite = card5_sprite; cg->card_state[6].next_sprite = card6_sprite; cg->card_state[7].next_sprite = card7_sprite;
    cg->card_state[8].next_sprite = card8_sprite; cg->card_state[CARD_CAPTION_BOTTOM].next_sprite = bottom_caption; cg->card_state[CARD_CAPTION_SECOND].next_sprite = second_caption;
    if (text_index == -1) g_chargen_msg[0] = 0;
    else if (text_index == TEXT_CLICK_ACCEPT) strcpy(g_chargen_msg, P32_GET(g_msg_click_accept));
    else chargen_text_load(g_chargen_msg, text_index);
    chargen_deal_cards(sheet_step);
    for (k = 0; k < 9; k++)
        if (cg->card_state[k].next_sprite != -1 && cg->card_state[k].next_sprite > 10) {
            if (IS_FACE_SPRITE(cg->card_state[k].next_sprite)) res_get(cg->card_state[k].next_sprite, 1);
            else res_get(cg->card_state[k].next_sprite, 7);
        }
    if (cg->step < 2) chargen_flip_cards(2, 4);
    else if (cg->step != CHARGEN_STEP_REVIEW) chargen_flip_cards(0, 6);
    else chargen_flip_cards(6, 9);
}

/* Ends a creation screen.  The cards other than `picked` fade out through g_fade_tables and back to their empty
   backgrounds.  If `picked` is a card, it slides to (target_x, target_y), the place of its panel in the character sheet
   (nine steps, double buffered), and the sheet panels up to `sheet_step` are drawn; picked == -1 (back / leave) only
   fades the cards. */
void chargen_pick_card_anim(int picked, int target_x, int target_y, int sheet_step)
{
    int start_y; int prev_x[2]; int start_x; void *save_buf[2]; int frame, k, x, y; int prev_y[2];
    cursor_sync_pages();
    for (frame = 0; frame < 5; frame++) {
        gfx_set_draw_page(g_draw_page);
        for (k = 0; k < 9; k++) {
            if (k == picked || cg->card_state[k].next_sprite == -1) continue;
            if (!cg->step) gfx_draw_image_remap(0, g_card_pos[k].x, g_card_pos[k].y, P32_GET(cg->card_sprites[k]), cg->fade_tables + frame * 256);
            else if (k == 7) gfx_draw_image_remap(0, g_card_pos[k].x, g_card_pos[k].y, P32_GET(cg->card_sprites[CARD_SPRITE_STATS]), cg->fade_tables + frame * 256);
            else if (IS_FACE_SPRITE(cg->card_state[k].next_sprite)) {
                gfx_draw_res_remap(0, g_card_pos[k].x, g_card_pos[k].y, 0x14, 7, cg->fade_tables + frame * 256);
                gfx_draw_image_remap(0, g_card_pos[k].x + 0x15, g_card_pos[k].y, res_get(cg->card_state[k].next_sprite, 1), cg->grey_tables + frame * 256);
            } else gfx_draw_res_remap(0, g_card_pos[k].x, g_card_pos[k].y, cg->card_state[k].next_sprite, 7, cg->fade_tables + frame * 256);
        }
        cursor_flip_page(g_draw_page);
        g_draw_page ^= 1;
    }
    for (frame = 4; frame >= 0; frame--) {
        gfx_set_draw_page(g_draw_page);
        for (k = 0; k < 9; k++) {
            if (k == picked || cg->card_state[k].next_sprite == -1) continue;
            gfx_draw_res_remap(0, g_card_pos[k].x, g_card_pos[k].y, k + RES_CARD_BACK, 7, cg->fade_tables + frame * 256);
        }
        if (frame == 0) cursor_flip_page_copy(g_draw_page);
        else cursor_flip_page(g_draw_page);
        g_draw_page ^= 1;
    }
    if (picked == -1) return;
    save_buf[0] = eng_mem_alloc(0x1e80);
    save_buf[1] = eng_mem_alloc(0x1e80);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, g_card_pos[picked].x, g_card_pos[picked].y, picked + RES_CARD_BACK, 7);
    start_x = x = g_card_pos[picked].x;
    start_y = y = g_card_pos[picked].y;
    gfx_get_block(save_buf[0], x, y, CARD_WIDTH, CARD_HEIGHT);
    gfx_get_block(save_buf[1], x, y, CARD_WIDTH, CARD_HEIGHT);
    prev_x[0] = prev_x[1] = x;
    prev_y[0] = prev_y[1] = y;
    for (frame = 0; frame <= 8; frame++) {
        gfx_set_draw_page(g_draw_page);
        gfx_put_block(save_buf[g_draw_page], prev_x[g_draw_page], prev_y[g_draw_page], CARD_WIDTH, CARD_HEIGHT);
        prev_x[g_draw_page] = x;
        prev_y[g_draw_page] = y;
        gfx_get_block(save_buf[g_draw_page], x, y, CARD_WIDTH, CARD_HEIGHT);
        if (IS_FACE_SPRITE(cg->card_state[picked].next_sprite)) {
            gfx_draw_image(0, prev_x[g_draw_page], prev_y[g_draw_page], res_get(0x14, 7));
            gfx_draw_image(0, prev_x[g_draw_page] + 0x15, prev_y[g_draw_page], res_get(cg->card_state[picked].next_sprite, 1));
        } else gfx_draw_image(0, prev_x[g_draw_page], prev_y[g_draw_page], res_get(cg->card_state[picked].next_sprite, 7));
        x = start_x + ((target_x - start_x) * (frame + 1) + 4) / 8;
        y = start_y + ((target_y - start_y) * (frame + 1) + 4) / 8;
        cursor_flip_page(g_draw_page);
        g_draw_page ^= 1;
    }
    eng_mem_free(save_buf[0]);
    eng_mem_free(save_buf[1]);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
    chargen_draw_sheet_panel(sheet_step);
    cursor_flip_page_copy(g_draw_page);
    g_draw_page ^= 1;
}

/* Builds the two cards of the member selection screen as sprites (cg->card_sprites[CARD_SPRITE_MEMBER] / cg->card_sprites[CARD_SPRITE_MEMBER + 1], drawn in the top left
   corner and grabbed, the screen under them saved and put back): text 0 ("empty") for a member not made yet, else the
   portrait frame with the face and the name. */
void chargen_build_member_cards(void)
{
    void *screen_save;
    if (P32_GET(cg->card_sprites[CARD_SPRITE_MEMBER])) {
        res_sprite_free(P32_GET(cg->card_sprites[CARD_SPRITE_MEMBER]));
        P32_SET(cg->card_sprites[CARD_SPRITE_MEMBER], 0);
    }
    if (P32_GET(cg->card_sprites[CARD_SPRITE_MEMBER + 1])) {
        res_sprite_free(P32_GET(cg->card_sprites[CARD_SPRITE_MEMBER + 1]));
        P32_SET(cg->card_sprites[CARD_SPRITE_MEMBER + 1], 0);
    }
    gfx_set_draw_page(g_draw_page);
    screen_save = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
    if (!cg->made[0]) {
        chargen_text_load(cg->text_buf, 0);
        chargen_draw_card_label(0, 0, CARD_WIDTH, CARD_HEIGHT, cg->text_buf, 0, cg->fade_tables);
    } else {
        gfx_draw_res(0, 0, 0, 0x14, 7);
        gfx_draw_res(0, 0x15, 0, cg->party[0].face + cg->face_res_base + cg->party[0].sex * FACES_PER_SEX, 1);
        text_draw_centred(2, 0, NAME_FIELD_WIDTH, cg->party[0].name, 0);
    }
    P32_SET(cg->card_sprites[CARD_SPRITE_MEMBER], gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff));
    if (!cg->made[1]) {
        chargen_text_load(cg->text_buf, 0);
        chargen_draw_card_label(0, 0, CARD_WIDTH, CARD_HEIGHT, cg->text_buf, 0, cg->fade_tables);
    } else {
        gfx_draw_res(0, 0, 0, 0x14, 7);
        gfx_draw_res(0, 0x15, 0, cg->party[1].face + cg->face_res_base + cg->party[1].sex * FACES_PER_SEX, 1);
        text_draw_centred(2, 0, NAME_FIELD_WIDTH, cg->party[1].name, 0);
    }
    P32_SET(cg->card_sprites[CARD_SPRITE_MEMBER + 1], gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff));
    gfx_draw_image(0, 0, 0, screen_save);
    res_sprite_free(screen_save);
}

/* Screen for a member who is already made: shows the sheet with two buttons (cards 2 and 3 with sprites 0x2f and 0x30).
   Button 3 keeps the character; button 4 deletes it (the slot is marked empty, MEMBER_GONE, and the member selection
   screen asks for a new one).  Then the member cards are rebuilt and flipped back. */
void chargen_review_member(void)
{
    int done, choice;
    cg->card_state[2].old_sprite = cg->card_state[2].next_sprite;
    cg->card_state[3].old_sprite = cg->card_state[3].next_sprite;
    cg->card_state[2].next_sprite = 0x2f;
    cg->card_state[3].next_sprite = 0x30;
    chargen_flip_cards(0, 6);
    gfx_set_draw_page(g_draw_page);
    chargen_draw_sheet_panel(6);
    cursor_flip_page_copy_rect(g_draw_page, 0xc8, 0, 0xc8, 0x140);
    g_draw_page ^= 1;
    done = 0;
    do {
        choice = chargen_wait_choice();
        switch (choice) {
        case 4:
            cg->party[cg->slot].status = MEMBER_GONE;
            cg->made[cg->slot] = 0;
            cg->card_state[CARD_CAPTION_BOTTOM].next_sprite = 2;
            /* falls through: the card also closes the screen */
        case 3:
            done = 1;
        }
    } while (!done);
    cg->card_state[2].old_sprite = cg->card_state[2].next_sprite;
    cg->card_state[3].old_sprite = cg->card_state[3].next_sprite;
    cg->card_state[2].next_sprite = 1;
    cg->card_state[3].next_sprite = 1;
    chargen_build_member_cards();
    chargen_flip_cards(0, 6);
}

/* First screen: the two cards of the members to create (hit codes 3 and 4 = member slot 0 and 1).  A member who is already
   made is reviewed (chargen_review_member); an empty slot is started: the screen advances to the sex screen and the run-time
   part of the record (the hand cooldowns) is cleared.  The bottom card (hit 0) leaves: g_chargen_slot = -1 ends the main
   loop.  The bottom caption is text 1 when both members are made, else 2. */
void chargen_step_select_member(void)
{
    int done, slot;
    unsigned choice;
    chargen_build_member_cards();
    if (cg->made[0] && cg->made[1]) chargen_setup_screen(0, -1, -1, 1, 1, -1, -1, -1, -1, -1, 1, -1, -1);
    else chargen_setup_screen(0, -1, -1, 1, 1, -1, -1, -1, -1, -1, 2, -1, -1);
    done = 0;
    do {
        choice = chargen_wait_choice();
        if (choice > 0) {
            if (choice >= 3 && choice <= 4) {
                slot = choice - 3;
                cg->slot = slot;
                if (cg->made[slot]) chargen_review_member();
                else {
                    chargen_pick_card_anim(-1, -1, -1, -1);
                    cg->step++;
                    cg->slot = slot;
                    cg->party[slot].hand_cooldown[0] = 0;
                    cg->party[slot].hand_cooldown[1] = 0;
                    done = 1;
                }
            }
        } else {
            cg->slot = -1;
            done = 1;
        }
    } while (!done);
    if (P32_GET(cg->card_sprites[CARD_SPRITE_MEMBER])) {
        res_sprite_free(P32_GET(cg->card_sprites[CARD_SPRITE_MEMBER]));
        P32_SET(cg->card_sprites[CARD_SPRITE_MEMBER], 0);
    }
    if (P32_GET(cg->card_sprites[CARD_SPRITE_MEMBER + 1])) {
        res_sprite_free(P32_GET(cg->card_sprites[CARD_SPRITE_MEMBER + 1]));
        P32_SET(cg->card_sprites[CARD_SPRITE_MEMBER + 1], 0);
    }
}

/* Sex screen: cards 2 and 3 (hit codes 3 and 4) are male and female (sprites RES_SEX_ICON + sex); the pick is stored in
   the record and the screen advances.  The bottom card steps back to the member selection. */
void chargen_step_sex(void)
{
    unsigned choice;
    int done;
    chargen_setup_screen(0, -1, -1, RES_SEX_ICON, RES_SEX_ICON + 1, -1, -1, -1, -1, -1, 8, -1, 0x26);
    done = 0;
    do {
        choice = chargen_wait_choice();
        if (choice > 0) {
            if (choice >= 3 && choice <= 4) {
                cg->party[cg->slot].sex = choice - 3;
                cg->step++;
                chargen_pick_card_anim(choice - 1, SHEET_X, SHEET_ROW_SEX, 1);
                done = 1;
            }
        } else {
            cg->step--;
            chargen_pick_card_anim(-1, -1, -1, -1);
            done = 1;
        }
    } while (!done);
}

/* Race screen: the six race cards (sprites 0..5 = race codes); the pick is stored in the record (card k is race k - 1)
   and the screen advances.  The bottom card steps back to the sex screen. */
void chargen_step_race(void)
{
    int choice, done;
    chargen_setup_screen(1, 0, 1, 2, 3, 4, 5, -1, -1, -1, 9, -1, 0x27);
    done = 0;
    do {
        choice = chargen_wait_choice();
        if (choice) {
            cg->party[cg->slot].race = choice - 1;
            cg->step++;
            chargen_pick_card_anim(choice - 1, SHEET_X, SHEET_ROW_RACE, 2);
            done = 1;
        } else {
            cg->step--;
            chargen_pick_card_anim(-1, -1, -1, -1);
            done = 1;
        }
    } while (!done);
}

/* Exchanges the two bytes. */
void chargen_swap_bytes(signed char *first, signed char *second)
{
    signed char tmp = *first;
    *first = *second;
    *second = tmp;
}

/* Puts the classes of the current member into the canonical order of a multi-class character: the class combination is
   identified (COMBO_*, as in chargen_class_combo of m15d90.c) and the two classes are swapped when the order is wrong
   (fighter first in fighter pairs, cleric first with a ranger or cleric, mage first with a thief).  Three classes become
   fighter / mage / thief (with a thief) or fighter / mage / cleric.
   NOTE (original behaviour): a pair that matches no rule leaves `combo` unassigned. */
void chargen_order_classes(void)
{
    struct party_member *member = &cg->party[cg->slot];
    signed char combo;
    if (member->cls[1] == -1) combo = member->cls[0];
    else if (member->cls[2] == -1) {
        if (member->cls[0] == CLASS_FIGHTER) {
            if (member->cls[1] == CLASS_THIEF) combo = COMBO_FIGHTER_THIEF;
            if (member->cls[1] == CLASS_CLERIC) combo = COMBO_FIGHTER_CLERIC;
            if (member->cls[1] == CLASS_MAGE) combo = COMBO_FIGHTER_MAGE;
        }
        if (member->cls[0] == CLASS_THIEF) {
            if (member->cls[1] == CLASS_FIGHTER) combo = COMBO_FIGHTER_THIEF;
            if (member->cls[1] == CLASS_CLERIC) combo = COMBO_CLERIC_THIEF;
            if (member->cls[1] == CLASS_MAGE) combo = COMBO_MAGE_THIEF;
        }
        if (member->cls[0] == CLASS_RANGER) combo = COMBO_RANGER_CLERIC;
        if (member->cls[0] == CLASS_CLERIC) {
            if (member->cls[1] == CLASS_FIGHTER) combo = COMBO_FIGHTER_CLERIC;
            if (member->cls[1] == CLASS_THIEF) combo = COMBO_CLERIC_THIEF;
            if (member->cls[1] == CLASS_MAGE) combo = COMBO_CLERIC_MAGE;
            if (member->cls[1] == CLASS_RANGER) combo = COMBO_RANGER_CLERIC;
        }
        if (member->cls[0] == CLASS_MAGE) {
            if (member->cls[1] == CLASS_FIGHTER) combo = COMBO_FIGHTER_MAGE;
            if (member->cls[1] == CLASS_CLERIC) combo = COMBO_CLERIC_MAGE;
            if (member->cls[1] == CLASS_THIEF) combo = COMBO_MAGE_THIEF;
        }
    } else {
        if (member->cls[0] == CLASS_THIEF || member->cls[1] == CLASS_THIEF || member->cls[2] == CLASS_THIEF) combo = COMBO_TRIPLE_THIEF;
        else combo = COMBO_TRIPLE;
    }
    switch (combo) {
    case COMBO_FIGHTER_THIEF: case COMBO_FIGHTER_CLERIC: case COMBO_FIGHTER_MAGE:
        if (member->cls[0] != CLASS_FIGHTER) chargen_swap_bytes(&member->cls[0], &member->cls[1]);
        break;
    case COMBO_CLERIC_THIEF: case COMBO_RANGER_CLERIC: case COMBO_CLERIC_MAGE:
        if (member->cls[0] != CLASS_CLERIC) chargen_swap_bytes(&member->cls[0], &member->cls[1]);
        break;
    case COMBO_MAGE_THIEF:
        if (member->cls[0] != CLASS_MAGE) chargen_swap_bytes(&member->cls[0], &member->cls[1]);
        break;
    case COMBO_TRIPLE_THIEF:
        member->cls[0] = CLASS_FIGHTER; member->cls[1] = CLASS_MAGE; member->cls[2] = CLASS_THIEF;
        break;
    case COMBO_TRIPLE:
        member->cls[0] = CLASS_FIGHTER; member->cls[1] = CLASS_MAGE; member->cls[2] = CLASS_CLERIC;
        break;
    }
}

/* Marks in `allowed[0..5]` which classes (CLASS_*) the current member may take in class slot `slot` and returns whether
   there is any.  Slot 0: the classes the race allows (g_race_class_allowed).  Slot 1: the second classes that go with the
   first (g_race_class2_allowed).  Slot 2: only elves (fighter / mage / thief) and half-elves (fighter / mage with
   thief or cleric, thief / cleric ...) can have a third class; it completes the pair already chosen. */
int chargen_allowed_classes(int *allowed, int slot)
{
    struct party_member *member = &cg->party[cg->slot];
    int k, any;
    if (slot == 0) {
        for (k = 0; k < 6; k++) allowed[k] = g_race_class_allowed[member->race * 6 + k];
        any = 0;
        for (k = 0; k < 6; k++)
            if (allowed[k]) any = 1;
    } else if (slot == 1) {
        for (k = 0; k < 6; k++) allowed[k] = g_race_class2_allowed[member->race * 36 + member->cls[0] * 6 + k];
        any = 0;
        for (k = 0; k < 6; k++)
            if (allowed[k]) any = 1;
        return any;
    } else if (slot == 2) {
        memset(allowed, 0, 6 * sizeof *allowed);
        any = 0;
        if (member->race == RACE_ELF) {
            if (member->cls[0] == CLASS_FIGHTER) {
                if (member->cls[1] == CLASS_MAGE) allowed[CLASS_THIEF] = 1;
                if (member->cls[1] == CLASS_THIEF) allowed[CLASS_MAGE] = 1;
            }
            if (member->cls[0] == CLASS_MAGE) {
                if (member->cls[1] == CLASS_FIGHTER) allowed[CLASS_THIEF] = 1;
                if (member->cls[1] == CLASS_THIEF) allowed[CLASS_FIGHTER] = 1;
            }
            if (member->cls[0] == CLASS_THIEF) {
                if (member->cls[1] == CLASS_MAGE) allowed[CLASS_FIGHTER] = 1;
                if (member->cls[1] == CLASS_FIGHTER) allowed[CLASS_MAGE] = 1;
            }
        } else if (member->race == RACE_HALF_ELF) {
            if (member->cls[0] == CLASS_FIGHTER) {
                if (member->cls[1] == CLASS_MAGE) {
                    allowed[CLASS_THIEF] = 1;
                    allowed[CLASS_CLERIC] = 1;
                }
                if (member->cls[1] == CLASS_THIEF) allowed[CLASS_MAGE] = 1;
                if (member->cls[1] == CLASS_CLERIC) allowed[CLASS_MAGE] = 1;
            }
            if (member->cls[0] == CLASS_MAGE) {
                if (member->cls[1] == CLASS_FIGHTER) {
                    allowed[CLASS_THIEF] = 1;
                    allowed[CLASS_CLERIC] = 1;
                }
                if (member->cls[1] == CLASS_THIEF) allowed[CLASS_FIGHTER] = 1;
                if (member->cls[1] == CLASS_CLERIC) allowed[CLASS_FIGHTER] = 1;
            }
            if (member->cls[0] == CLASS_THIEF) {
                if (member->cls[1] == CLASS_MAGE) allowed[CLASS_FIGHTER] = 1;
                if (member->cls[1] == CLASS_FIGHTER) {
                    allowed[CLASS_MAGE] = 1;
                    allowed[CLASS_CLERIC] = 1;
                }
            }
            if (member->cls[0] == CLASS_CLERIC) {
                if (member->cls[1] == CLASS_MAGE) allowed[CLASS_FIGHTER] = 1;
                if (member->cls[1] == CLASS_FIGHTER) allowed[CLASS_MAGE] = 1;
            }
        }
        for (k = 0; k < 6; k++)
            if (allowed[k]) any = 1;
    }
    return any;
}

/* Moves the card `card` (its sprite is shown, the empty card background is left behind) in nine equal steps from its
   place to (target_x, target_y), double buffered: the screen under the sprite is saved per page and put back. */
void chargen_slide_card(int card, int target_x, int target_y)
{
    void *save_buf[2];
    int prev_x[2];
    int prev_y[2];
    int step_x, step_y;
    int x, y, k;
    cursor_sync_pages();
    save_buf[0] = eng_mem_alloc(0x1e80);
    save_buf[1] = eng_mem_alloc(0x1e80);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, g_card_pos[card].x, g_card_pos[card].y, card + RES_CARD_BACK, 7);
    x = g_card_pos[card].x;
    y = g_card_pos[card].y;
    gfx_get_block(save_buf[0], x, y, CARD_WIDTH, CARD_HEIGHT);
    gfx_get_block(save_buf[1], x, y, CARD_WIDTH, CARD_HEIGHT);
    prev_x[0] = prev_x[1] = x;
    prev_y[0] = prev_y[1] = y;
    step_x = (target_x - x) / 8;
    step_y = (target_y - y) / 8;
    for (k = 0; k <= 8; k++) {
        gfx_set_draw_page(g_draw_page);
        gfx_put_block(save_buf[g_draw_page], prev_x[g_draw_page], prev_y[g_draw_page], CARD_WIDTH, CARD_HEIGHT);
        prev_x[g_draw_page] = x;
        prev_y[g_draw_page] = y;
        gfx_get_block(save_buf[g_draw_page], x, y, CARD_WIDTH, CARD_HEIGHT);
        gfx_draw_image(0, prev_x[g_draw_page], prev_y[g_draw_page], res_get(cg->card_state[card].next_sprite, 7));
        y += step_y;
        x += step_x;
        cursor_flip_page(g_draw_page);
        g_draw_page ^= 1;
    }
    eng_mem_free(save_buf[0]);
    eng_mem_free(save_buf[1]);
}

/* Class screen for up to three classes (multi-class characters).  For each class slot the six class cards are offered
   (chargen_allowed_classes; a class that is not allowed is a blank card), the pick is stored in the record and its card slides
   to the sheet.  Back (hit 0) at the first slot leaves the screen one step back, at a later slot it clears the picks and
   starts over; the accept card (HIT_ACCEPT, shown from the second slot) takes the classes picked so far.  A finished
   choice advances the screen and puts the classes into the canonical order (chargen_order_classes). */
void chargen_step_class(void)
{
    int class_sprite[6]; int choice, screen_shown; int i; int j; int result; int slot; int pick_state; int m;
    choice = 0;
    result = 0;
    screen_shown = 0;
    for (i = 0; i < 3; i++) cg->party[cg->slot].cls[i] = CLASS_NONE;
    pick_state = 0;
    for (slot = 0; slot < 3 && result != -1 && !pick_state; slot++) {
        if (!chargen_allowed_classes(class_sprite, slot)) break;
        for (m = 0; m < 6; m++) {
            if (class_sprite[m]) class_sprite[m] = m + RES_CLASS_ICON;
            else class_sprite[m] = CARD_BLANK;
        }
        if (screen_shown) {
            if (slot) chargen_slide_card(choice - 1, SHEET_X, SHEET_ROW_CLASS);
            for (j = 0; j < 6; j++) {
                if (class_sprite[j] != CARD_BLANK) {
                    if (!slot) {
                        cg->card_state[j].old_sprite = cg->card_state[j].next_sprite;
                        cg->card_state[j].next_sprite = class_sprite[j];
                    } else {
                        cg->card_state[j].next_sprite = class_sprite[j];
                        cg->card_state[j].old_sprite = class_sprite[j];
                    }
                } else {
                    cg->card_state[j].old_sprite = cg->card_state[j].next_sprite;
                    cg->card_state[j].next_sprite = CARD_BLANK;
                }
            }
            gfx_set_draw_page(g_draw_page);
            gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
            chargen_draw_sheet_panel(3);
            cg->card_state[CARD_CAPTION_BOTTOM].next_sprite = 0xb;
            cg->card_state[CARD_CAPTION_SECOND].next_sprite = 3;
            chargen_flip_cards(0, 6);
        } else {
            chargen_setup_screen(3, class_sprite[0], class_sprite[1], class_sprite[2], class_sprite[3], class_sprite[4], class_sprite[5], -1, -1, -1, 0xa, -1, 0x28);
            screen_shown = 1;
        }
        while (cursor_poll_buttons()) ;
        pick_state = 0;
        do {
            choice = chargen_wait_choice();
            if (choice && choice != HIT_ACCEPT) {
                if (class_sprite[choice - 1] != CARD_BLANK) {
                    cg->party[cg->slot].cls[slot] = choice - 1;
                    result = 1;
                    pick_state = 1;
                }
            } else if (choice == HIT_ACCEPT && slot) {
                result = 1;
                pick_state = 2;
            } else if (choice == 0) {
                if (slot) {
                    for (i = 0; i < 3; i++) cg->party[cg->slot].cls[i] = CLASS_NONE;
                    slot = -1;
                } else result = -1;
                pick_state = 1;
            }
        } while (!pick_state);
        pick_state--;
    }
    if (choice && choice != HIT_ACCEPT) chargen_pick_card_anim(choice - 1, SHEET_X, SHEET_ROW_CLASS, 3);
    else chargen_pick_card_anim(-1, -1, -1, -1);
    cg->step += result;
    if (result == 1) chargen_order_classes();
}

/* Marks in `allowed[0..5]` which alignments (ALIGN_*) the current member may take: a paladin only lawful good; a thief
   (in any class slot) is never lawful good; a ranger is always good (the neutral alignments ALIGN_LN, ALIGN_TN, ALIGN_CN
   are removed). */
void chargen_allowed_alignments(int *allowed)
{
    struct party_member *member = &cg->party[cg->slot];
    int k;
    for (k = 0; k < 6; k++) allowed[k] = 1;
    if (member->cls[0] == CLASS_PALADIN) {
        memset(allowed, 0, 6 * sizeof *allowed);
        allowed[ALIGN_LG] = 1;
        return;
    }
    if (member->cls[0] == CLASS_THIEF || member->cls[1] == CLASS_THIEF || member->cls[2] == CLASS_THIEF) allowed[ALIGN_LG] = 0;
    if (member->cls[0] == CLASS_RANGER || member->cls[1] == CLASS_RANGER) {
        allowed[ALIGN_LN] = 0;
        allowed[ALIGN_TN] = 0;
        allowed[ALIGN_CN] = 0;
    }
}

/* Alignment screen: the six alignment cards (sprites RES_ALIGN_ICON + alignment), blank where chargen_allowed_alignments
   rules the alignment out for the classes chosen; the pick is stored in the record and the screen advances.  The bottom
   card steps back to the class screen. */
void chargen_step_alignment(void)
{
    int sprite[6]; int i, choice, done;
    chargen_allowed_alignments(sprite);
    for (i = 0; i < 6; i++) {
        if (sprite[i]) sprite[i] = i + RES_ALIGN_ICON;
        else sprite[i] = CARD_BLANK;
    }
    chargen_setup_screen(3, sprite[0], sprite[1], sprite[2], sprite[3], sprite[4], sprite[5], -1, -1, -1, 0xc, -1, 0x29);
    done = 0;
    do {
        choice = chargen_wait_choice();
        if (choice) {
            if (sprite[choice - 1] != CARD_BLANK) {
                cg->party[cg->slot].alignment = choice - 1;
                cg->step++;
                chargen_pick_card_anim(choice - 1, SHEET_X, SHEET_ROW_ALIGNMENT, 4);
                done = 1;
            }
        } else {
            cg->step--;
            chargen_pick_card_anim(-1, -1, -1, -1);
            done = 1;
        }
    } while (!done);
}

/* Portrait screen: six portraits of the member's sex per page, three pages (PORTRAITS_OFFERED); the portrait the other
   member already uses (same sex) and portrait 17 are blanked.  The portrait under the mouse cursor is shown in colour,
   the others in grey.  A click on a portrait stores it (`page + card`) and advances; the accept card
   turns the page; the bottom card steps back.  A hit code h names the card h - 1 (g_card_pos[h - 1]). */
void chargen_step_portrait(void)
{
    int page; int hit; int sex; int prev; int state; char offered[6]; int first; int k; int other;
    first = 1;
    page = 0;
    state = 0;
    sex = cg->party[cg->slot].sex;
    while (!state) {
        gfx_set_draw_page(g_draw_page);
        if (!first) for (k = 0; k < 6; k++) cg->card_state[k].old_sprite = cg->card_state[k].next_sprite;
        for (k = 0; k < 6; k++) {
            other = cg->slot ^ 1;
            if (cg->party[other].sex == sex && cg->made[other] && cg->party[other].face == page + k) {
                cg->card_state[k].next_sprite = CARD_BLANK;
                offered[k] = 0;
            } else if (page + k == 0x11) {
                cg->card_state[k].next_sprite = CARD_BLANK;
                offered[k] = 0;
            } else {
                cg->card_state[k].next_sprite = sex * FACES_PER_SEX + cg->face_res_base + k + page;
                offered[k] = 1;
            }
        }
        if (first) {
            chargen_setup_screen(4, cg->card_state[0].next_sprite, cg->card_state[1].next_sprite, cg->card_state[2].next_sprite, cg->card_state[3].next_sprite, cg->card_state[4].next_sprite, cg->card_state[5].next_sprite, -1, -1, -1, 0xd, 4, 0x2a);
            first = 0;
        } else chargen_flip_cards(0, 6);
        while (cursor_poll_buttons()) ;
        state = 0;
        for (;;) {
            prev = -1;
            while (!cursor_poll_buttons()) {
                hit = chargen_hit_test(g_cursor_drawn_x, g_cursor_drawn_y);
                if (prev == hit) continue;
                gfx_set_draw_page(g_draw_page);
                if (prev > 0 && prev != HIT_ACCEPT && offered[prev - 1]) {
                    gfx_draw_res(0, g_card_pos[prev - 1].x, g_card_pos[prev - 1].y, 0x14, 7);
                    gfx_draw_res_remap(0, g_card_pos[prev - 1].x + 0x15, g_card_pos[prev - 1].y, sex * FACES_PER_SEX + cg->face_res_base + prev - 1 + page, 1, cg->grey_tables);
                    cursor_copy_rect(g_draw_page, g_card_pos[prev - 1].x + 0x15, g_card_pos[prev - 1].y, 0x50, 0x30);
                }
                if (hit > 0 && hit != HIT_ACCEPT && offered[hit - 1]) {
                    gfx_draw_res(0, g_card_pos[hit - 1].x, g_card_pos[hit - 1].y, 0x14, 7);
                    gfx_draw_res(0, g_card_pos[hit - 1].x + 0x15, g_card_pos[hit - 1].y, sex * FACES_PER_SEX + cg->face_res_base + hit - 1 + page, 1);
                    cursor_copy_rect(g_draw_page, g_card_pos[hit - 1].x + 0x15, g_card_pos[hit - 1].y, 0x50, 0x30);
                }
                prev = hit;
            }
            hit = chargen_hit_test(g_cursor_drawn_x, g_cursor_drawn_y);
            if (hit < 0) continue;
            if (hit != 0 && hit != HIT_ACCEPT) {
                if (offered[hit - 1]) {
                    cg->party[cg->slot].face = page + (hit - 1);
                    chargen_pick_card_anim(hit - 1, SHEET_X, SHEET_ROW_PORTRAIT, 5);
                    state = 2;
                    cg->step++;
                }
            } else if (hit == HIT_ACCEPT) {
                page = (page + PORTRAITS_PER_PAGE) % PORTRAITS_OFFERED;
                state = 1;
            } else if (hit == 0) {
                cg->step--;
                chargen_pick_card_anim(-1, -1, -1, -1);
                state = 2;
            }
            if (state) break;
        }
        state--;
    }
}

/* Lets the player type the name of the current member into the name field at (x, 0x88): up to `max_chars` characters
   (letters in capitals, digits, space), Backspace deletes, Enter ends.  The name must fit NAME_FIELD_WIDTH pixels.  An
   underscore cursor blinks every nine timer ticks; both pages are kept up to date. */
void chargen_edit_name(int x, int max_chars)
{
    struct eng_event ev;
    int blink_on, key, col, length, text_w;
    unsigned blink_deadline;
    blink_on = 1;
    clock_ticks();
    key = 0;
    length = 0;
    memset(cg->party[cg->slot].name, 0, sizeof cg->party[0].name);
    text_set_pos(x, 0xa0);
#if FIX_B1131 && !defined(__WATCOMC__)
    epad_push(&padc_name);              /* lane 6.O: the name on the letter grid */
#endif
    while (key != 0xd) {
        gfx_set_draw_page(g_draw_page);
        col = text_get_col();
        gfx_rect_fill(x, col, 10, 1, 0);
        blink_deadline = clock_ticks() + 9;
        cursor_flip_page_copy_rect(g_draw_page, x, 0x88, 10, 0x30);
        g_draw_page ^= 1;
        while (!eng_next_event(&ev, ENG_EVENT_PEEK)) {
            if (blink_deadline >= clock_ticks()) continue;
            blink_deadline = clock_ticks() + 9;
            blink_on ^= 1;
            gfx_set_draw_page(g_draw_page);
            if (blink_on) gfx_rect_fill(x, col, 10, 1, 0); else gfx_rect_fill(x, col, 10, 1, 0x5f);
            cursor_flip_page(g_draw_page);
            g_draw_page ^= 1;
        }
        gfx_set_draw_page(g_draw_page);
        blink_on = 0;
        gfx_rect_fill(x, col, 10, 1, 0x5f);
        eng_next_event(&ev, ENG_EVENT_WAIT);
        key = ev.code;
        if (key == 8) {
            if (length) {
                gfx_rect_fill(x, 0x88, 10, 0x30, 0x5f);
                cg->party[cg->slot].name[--length] = 0;
            }
        } else if ((key >= 'A' && key <= 'Z' || key == ' ' || key >= '0' && key <= '9') && length < max_chars) {
            text_w = text_width(cg->party[cg->slot].name, 0);
            if (text_char_width((signed char)key, 0) + text_w < NAME_FIELD_WIDTH) {
                cg->party[cg->slot].name[length] = key;
                length++;
            }
        }
        gfx_rect_fill(x, 0x88, 10, 0x30, 0x5f);
        text_draw_centred(x, 0x88, NAME_FIELD_WIDTH, cg->party[cg->slot].name, 0);
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    epad_pop();
#endif
}

/* Name screen (card 7 is the name field): edits the name of the current member, then keeps the result as the sprite of
   card 7 (cg->card_sprites[CARD_SPRITE_STATS], replacing the old one) so the member cards show it. */
void chargen_enter_name(void)
{
    chargen_setup_screen(6, -1, -1, -1, -1, -1, -1, -1, 0x14, -1, -1, -1, 0x2e);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, 0x5b, 0x88, 0x14, 7);
    cursor_flip_page(g_draw_page);
    g_draw_page ^= 1;
    chargen_edit_name(0x93, NAME_MAX_CHARS);
    if (P32_GET(cg->card_sprites[CARD_SPRITE_STATS])) res_sprite_free(P32_GET(cg->card_sprites[CARD_SPRITE_STATS]));
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, 0x5b, 0x88, 0x14, 7);
    text_draw_centred(0x93, 0x88, NAME_FIELD_WIDTH, cg->party[cg->slot].name, 0);
    P32_SET(cg->card_sprites[CARD_SPRITE_STATS], gfx_grab_sprite(0x5b, 0x88, CARD_WIDTH, CARD_HEIGHT, 0xff));
    cg->card_state[7].old_sprite = 0;
    cg->card_state[7].next_sprite = 1;
    chargen_pick_card_anim(-1, -1, -1, -1);
}

/* "Keep this character?" dialog (cards 2 and 3 with sprites 0x2f and 0x30, text 0x2d).  Button 3 keeps the character:
   the name is asked for (chargen_enter_name), the member is marked made and its status cleared.  Button 4 discards it: the
   member is marked not made and gone (MEMBER_GONE).  The screen step is advanced for the setup and set back; while
   waiting it is zeroed so that the hit test uses the cards 0..5. */
void chargen_keep_or_delete(void)
{
    int done, saved_step, choice;
    cg->step++;
    chargen_setup_screen(6, -1, -1, 0x2f, 0x30, -1, -1, -1, -1, -1, -1, -1, 0x2d);
    done = 0;
    cg->step--;
    do {
        saved_step = cg->step;
        cg->step = 0;
        choice = chargen_wait_choice();
        cg->step = saved_step;
        switch (choice) {
        case 3:
            chargen_pick_card_anim(-1, -1, -1, -1);
            chargen_enter_name();
            cg->made[cg->slot] = 1;
            cg->party[cg->slot].status = 0;
            done = 1;
            break;
        case 4:
            chargen_pick_card_anim(-1, -1, -1, -1);
            cg->made[cg->slot] = 0;
            cg->party[cg->slot].status |= MEMBER_GONE;
            done = 1;
            break;
        }
    } while (!done);
}

/* Gives the current member STARTING_XP experience points, shared equally between its one to three classes, and sets the
   level of each class to the number of thresholds of g_class_xp_table (thousands of points, 20 per class) the share has
   reached: the party starts at an experience level well above 1. */
void chargen_set_start_levels(void)
{
    struct party_member *member = &cg->party[cg->slot];
    int class_count, k, level;
    class_count = 1;
    if (member->cls[1] != CLASS_NONE) class_count = 2;
    if (member->cls[2] != CLASS_NONE) class_count++;
    for (k = 0; k < class_count; k++) {
        member->xp[k] = STARTING_XP / class_count;
        for (level = 0; level < CLASS_LEVEL_COUNT; level++) if (member->xp[k] / XP_TABLE_UNIT < g_class_xp_table[member->cls[k] * CLASS_LEVEL_COUNT + level]) break;
        member->level[k] = level;
    }
}

/* Rolls the starting age of the current member: age = base + dice, from the 3-byte record of the race in the age tables
   (cgr->age: base age, number of dice, sides). */
void chargen_roll_age(void)
{
    struct party_member *member = &cg->party[cg->slot];
    struct age_roll *roll = &cgr->age[member->race];
    member->age = roll->base + dice_roll(roll->dice, roll->sides, 0, 0);
}

/* Rolls the six ability scores of the current member (3d6 + 3 each, strength, dexterity, constitution, intelligence, wisdom,
   charisma), stored as the rolled score of ability[][].  A strength of 18 or more rolls the exceptional strength
   percentile (d100) for fighters, paladins and rangers (in any of the first two class slots, or fighter as third class)
   unless the member is a halfling.  Both columns of ability[][] are cleared first. */
void chargen_roll_abilities(void)
{
    struct party_member *member = &cg->party[cg->slot];
    int k;
    memset(member->ability, 0, sizeof member->ability);
    for (k = 0; k < 6; k++) member->ability[k][AB_ROLLED] = dice_roll(3, 6, 0, 0) + 3;
    if (member->ability[ABIL_STR][AB_ROLLED] >= 18 && member->race != RACE_HALFLING && (member->cls[0] == CLASS_PALADIN || member->cls[0] == CLASS_RANGER || member->cls[0] == CLASS_FIGHTER || member->cls[1] == CLASS_FIGHTER || member->cls[2] == CLASS_FIGHTER))
        member->ability[ABIL_STR_PCT][AB_ROLLED] = dice_roll(1, 100, 0, 0);
}


/* the hit point adjustment per level of a constitution score (1 and up) in row `row` of cgr->con_hp_adjust (warriors,
   the others) */
#define CON_HP_ADJUST(row, score) ((cgr->con_hp_adjust[row] - 1)[score])

/* Applies the racial limits and class minimums to the current member after a roll or an edit, then limits the hit points.
   Every ability is clamped to the race's minimum and maximum (cgr->race_ability, a pair per
   ability) plus the racial adjustment (g_race_ability_adjust); strength 18 gets at least 18/01; the exceptional strength
   percentile only stays for fighter-type members (paladin, ranger, fighter) with strength 18 and is capped at 100; abilities
   below the minimum of one of the member's classes (g_class_ability_min) are raised to it.  Hit points: g_hp_max is the
   most the member could have (the hit die times the level for every class, averaged over the classes, plus the constitution
   bonus per level), g_hp_min the least (the lowest class level plus the same bonus); hp_max is brought into that range and
   the armour class base is reset to 10. */
void chargen_apply_limits(void)
{
    struct party_member *member = &cg->party[cg->slot];
    int k, j, class_count, max_level, race, cls, con_bonus;
    race = member->race;
    for (k = 0; k < 6; k++) {
        if (member->ability[k][AB_ROLLED] < cgr->race_ability[race][k].min + g_race_ability_adjust[race * 6 + k])
            member->ability[k][AB_ROLLED] = cgr->race_ability[race][k].min + g_race_ability_adjust[race * 6 + k];
        if (member->ability[k][AB_ROLLED] > cgr->race_ability[race][k].max + g_race_ability_adjust[race * 6 + k])
            member->ability[k][AB_ROLLED] = cgr->race_ability[race][k].max + g_race_ability_adjust[race * 6 + k];
    }
    if (member->ability[ABIL_STR][AB_ROLLED] == 18 && member->ability[ABIL_STR_PCT][AB_ROLLED] == 0)
        member->ability[ABIL_STR_PCT][AB_ROLLED]++;
    if (member->ability[ABIL_STR][AB_ROLLED] < 18 || !(member->cls[0] == CLASS_PALADIN || member->cls[0] == CLASS_RANGER
        || member->cls[1] == CLASS_RANGER || member->cls[2] == CLASS_RANGER || member->cls[0] == CLASS_FIGHTER
        || member->cls[1] == CLASS_FIGHTER || member->cls[2] == CLASS_FIGHTER))
        member->ability[ABIL_STR_PCT][AB_ROLLED] = 0;
    for (k = 0; k < 6; k++)
        for (j = 0; j < 3; j++)
            if (member->cls[j] != CLASS_NONE && member->ability[k][AB_ROLLED] < g_class_ability_min[k * 15 + member->cls[j]])
                member->ability[k][AB_ROLLED] = g_class_ability_min[k * 15 + member->cls[j]];
    class_count = 1;
    if (member->cls[1] != CLASS_NONE) class_count = 2;
    if (member->cls[2] != CLASS_NONE) class_count++;
    cg->hp_max = 0;
    cg->hp_min = 99;
    for (k = 0; k < class_count; k++) {
        int class_id, die, hp_sum;
        class_id = member->cls[k];
        hp_sum = 0;
        for (j = 0; j < member->level[k]; j++) {
            die = g_class_hit_die[class_id];
            if (die < 1) die = 1;
            hp_sum += die;
        }
        cg->hp_max += hp_sum;
        if (member->level[k] < cg->hp_min) cg->hp_min = member->level[k];
    }
    max_level = 0;
    for (k = 0; k < class_count; k++)
        if (member->level[k] > max_level) max_level = member->level[k];
    cls = member->cls[0];
    if (member->cls[1] == CLASS_RANGER) cls = CLASS_RANGER;
    cg->hp_max /= class_count;
    con_bonus = CON_HP_ADJUST(cls / 3, member->ability[ABIL_CON][AB_ROLLED]);
    if (con_bonus < 0) con_bonus = 0;
    cg->hp_max += con_bonus * max_level;
    cg->hp_min += con_bonus * max_level;
    member->ac_base = 10;
    if (cg->hp_max < cg->hp_min) cg->hp_max = cg->hp_min;
    if (member->hp_max < cg->hp_min) member->hp_max = cg->hp_min;
    if (member->hp_max > cg->hp_max) member->hp_max = cg->hp_max;
    if (member->hp_max == 0) member->hp_max = 1;
    if (member->ability[ABIL_STR_PCT][AB_ROLLED] > 100) member->ability[ABIL_STR_PCT][AB_ROLLED] = 100;
}

/* Rolls the hit points of the current member: for every class one die of the class hit die per level
   (g_class_hit_die), averaged over the classes, plus the constitution bonus of cgr->con_hp_adjust (row 0 for fighter, paladin,
   ranger as last class, row 1 for the others) which is indexed by the constitution score. */
void chargen_roll_hit_points(void)
{
    struct party_member *member = &cg->party[cg->slot];
    int class_count, hp_sum, cls, k;
    class_count = 1;
    if (member->cls[1] != CLASS_NONE) class_count = 2;
    if (member->cls[2] != CLASS_NONE) class_count++;
    hp_sum = 0;
    for (k = 0; k < class_count; k++) {
        cls = member->cls[k];
        hp_sum += dice_roll(member->level[k], g_class_hit_die[cls], 0, 0);
    }
    hp_sum /= class_count;
    /* NOTE (original behaviour): the constitution bonus is added once, not per level (chargen_apply_limits uses it per level) */
    hp_sum += CON_HP_ADJUST(cls / 3, member->ability[ABIL_CON][AB_ROLLED]);
    member->hp_max = hp_sum;
}

/* Rolls a whole new character for the current member: starting levels, age, abilities and hit points, then applies the
   racial and class limits. */
void chargen_roll_character(void)
{
    chargen_set_start_levels();
    chargen_roll_age();
    chargen_roll_abilities();
    chargen_roll_hit_points();
    chargen_apply_limits();
}

/* Draws the stat panel of the current member at the first coordinate `y` and second coordinate `x` of the screen (the lines of
   text advance along the first coordinate, 10 pixels each): the six ability scores (strength with the exceptional
   percentile as "18/xx"), age, armour class (base plus dexterity adjustment), the level of each class ("a/b/c") and the
   maximum hit points.  The line selected in g_stat_selected (0..5, 10 = hit points) is drawn highlighted. */
void chargen_draw_stat_panel(int y, int x)
{
    struct party_member *member = &cg->party[cg->slot];
    int k;
    gfx_draw_res(0, y, x, 0x14, 7);
    y += 4;
    for (k = 0; k < 6; k++, y += 10) {
        if (k == cg->stat_selected) {
            cg->text_colour_map[TEXT_MAP_HIGHLIGHT] = 0x5a;
            text_set_colour(cg->text_colour_map);
        }
        chargen_text_load(cg->text_buf, k + TEXT_STAT_LABEL);
        text_draw_at(y, x + 1, cg->text_buf, 0);
        if (k == ABIL_STR && member->ability[ABIL_STR_PCT][AB_ROLLED]) sprintf(cg->text_buf, "%02d/%02d", member->ability[k][AB_ROLLED], member->ability[ABIL_STR_PCT][AB_ROLLED] % 100);
        else sprintf(cg->text_buf, "%02d", member->ability[k][AB_ROLLED]);
        text_draw_right(y, x + 0x2f, cg->text_buf, 0);
        if (k == cg->stat_selected) {
            cg->text_colour_map[TEXT_MAP_HIGHLIGHT] = 8;
            text_set_colour(0);
        }
    }
    y += 10;
    chargen_text_load(cg->text_buf, k + TEXT_STAT_LABEL);
    text_draw_at(y, x + 1, cg->text_buf, 0);
    text_draw_right(y, x + 0x2f, str_int_to_dec(member->age), 0);
    y += 10;
    chargen_text_load(cg->text_buf, ++k + TEXT_STAT_LABEL);
    text_draw_at(y, x + 1, cg->text_buf, 0);
    text_draw_right(y, x + 0x2f, str_int_to_dec(member->ac_base + cgr->dex_ac_adjust[member->ability[ABIL_DEX][AB_ROLLED] - 1]), 0);
    y += 10;
    chargen_text_load(cg->text_buf, ++k + TEXT_STAT_LABEL);
    k++;
    if (member->cls[1] != CLASS_NONE) chargen_text_load(cg->text_buf, k + TEXT_STAT_LABEL);
    text_draw_at(y, x + 1, cg->text_buf, 0);
    strcpy(cg->text_buf, str_int_to_dec(member->level[0]));
    if (member->cls[1] != CLASS_NONE) {
        strcat(cg->text_buf, "/");
        strcat(cg->text_buf, str_int_to_dec(member->level[1]));
    }
    if (member->cls[2] != CLASS_NONE) {
        strcat(cg->text_buf, "/");
        strcat(cg->text_buf, str_int_to_dec(member->level[2]));
    }
    text_draw_right(y, x + 0x2f, cg->text_buf, 0);
    y += 10;
    k++;
    if (cg->stat_selected == 10) {
        cg->text_colour_map[TEXT_MAP_HIGHLIGHT] = 0x5a;
        text_set_colour(cg->text_colour_map);
    }
    chargen_text_load(cg->text_buf, k + TEXT_STAT_LABEL);
    text_draw_at(y, x + 1, cg->text_buf, 0);
    text_draw_right(y, x + 0x2f, str_int_to_dec(member->hp_max), 0);
    if (cg->stat_selected == 10) {
        cg->text_colour_map[TEXT_MAP_HIGHLIGHT] = 8;
        text_set_colour(0);
    }
}

/* Edit screen for the ability scores and the hit points of the current member (reached from the review screen).  Card 6
   raises and card 8 lowers the selected value (hit codes 7 and 9, or the keypad + and -): the left mouse button changes
   it by one, another button sets it to the maximum (20, hit points 1000) or minimum (0), and chargen_apply_limits then
   clamps it back into the legal range (the rule chargen_stat_adjust, step 3.11).  A click in the stat panel (code 8)
   selects the line under the cursor (g_stat_selected: 0..5 abilities, 10 hit points; the rule chargen_stat_line_at).  Back leaves; the stat panel is then grabbed again as the sprites
   of the cards 6..8 for the review screen. */
void chargen_edit_attributes(void)
{
    int done, choice;
    void *saved;
    cg->card_state[6].old_sprite = cg->card_state[6].next_sprite;
    cg->card_state[7].old_sprite = cg->card_state[7].next_sprite;
    cg->card_state[8].old_sprite = cg->card_state[8].next_sprite;
    cg->card_state[6].next_sprite = 0x2c;
    cg->card_state[8].next_sprite = 0x2d;
    cg->card_state[CARD_CAPTION_BOTTOM].next_sprite = 3;
    chargen_flip_cards(6, 9);
    cursor_sync_pages();
    cg->stat_selected = -1;
    done = 0;
    do {
        choice = chargen_wait_choice();
        if (!choice) {
            done = 1;
        } else if (choice == 7 || choice == 9) { /* raise: + card or keypad +; lower: - card or keypad - */
            if (chargen_stat_adjust(choice == 7)) {
                gfx_set_draw_page(g_draw_page);
                chargen_draw_stat_panel(0x5b, 0x88);
                cursor_copy_rect(g_draw_page, 0x5b, 0x88, CARD_WIDTH, CARD_HEIGHT);
                while (cursor_poll_buttons());
            }
        } else if (choice == 8) { /* the stat panel itself: select the line under the cursor */
            cg->stat_selected = chargen_stat_line_at(g_cursor_drawn_x);
            gfx_set_draw_page(g_draw_page);
            chargen_draw_stat_panel(0x5b, 0x88);
            cursor_copy_rect(g_draw_page, 0x5b, 0x88, CARD_WIDTH, CARD_HEIGHT);
            while (cursor_poll_buttons());
        }
    } while (!done);
    cg->stat_selected = -1;
    gfx_set_draw_page(g_draw_page);
    saved = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
    gfx_rect_fill(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xfe);
    chargen_draw_stat_panel(0, 0);
    if (P32_GET(cg->card_sprites[CARD_SPRITE_OLD_STATS])) {
        res_sprite_free(P32_GET(cg->card_sprites[CARD_SPRITE_OLD_STATS]));
        P32_SET(cg->card_sprites[CARD_SPRITE_OLD_STATS], 0);
    }
    if (P32_GET(cg->card_sprites[CARD_SPRITE_STATS])) {
        res_sprite_free(P32_GET(cg->card_sprites[CARD_SPRITE_STATS]));
        P32_SET(cg->card_sprites[CARD_SPRITE_STATS], 0);
    }
    P32_SET(cg->card_sprites[CARD_SPRITE_STATS], gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff));
    P32_SET(cg->card_sprites[CARD_SPRITE_OLD_STATS], gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff));
    gfx_draw_image(0, 0, 0, saved);
    res_sprite_free(saved);
    cg->card_state[6].old_sprite = cg->card_state[6].next_sprite;
    cg->card_state[7].old_sprite = cg->card_state[7].next_sprite;
    cg->card_state[8].old_sprite = cg->card_state[8].next_sprite;
    cg->card_state[6].next_sprite = 0x16;
    cg->card_state[8].next_sprite = 0x2e;
    cg->card_state[CARD_CAPTION_BOTTOM].next_sprite = 0xe;
    chargen_flip_cards(6, 9);
}

/* Review screen of a freshly rolled member: the stats are rolled (chargen_roll_character, seeded from the timer) and shown on
   card 7 (cg->card_sprites[CARD_SPRITE_STATS]; the previous roll is kept in cg->card_sprites[CARD_SPRITE_OLD_STATS]).  Back (0) steps back to the portrait
   screen; 7 rolls again; 8 accepts the character (chargen_keep_or_delete) and advances; 9 edits the abilities by hand
   (chargen_edit_attributes). */
void chargen_step_review(void)
{
    int result; void *saved; int choice;
    rng_seed(clock_ticks());
    chargen_roll_character();
    cg->stat_selected = -1;
    gfx_set_draw_page(g_draw_page);
    saved = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
    gfx_rect_fill(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xfe);
    chargen_draw_stat_panel(0, 0);
    P32_SET(cg->card_sprites[CARD_SPRITE_STATS], gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff));
    gfx_draw_image(0, 0, 0, saved);
    res_sprite_free(saved);
    chargen_setup_screen(5, -1, -1, -1, -1, -1, -1, 0x16, 2, 0x2e, 0xe, -1, TEXT_CLICK_ACCEPT);
    do {
        gfx_set_draw_page(g_draw_page);
        gfx_draw_image(0, 0x5b, 0x88, P32_GET(cg->card_sprites[CARD_SPRITE_STATS]));
        gfx_draw_res(0, 0x5b, 0xbd, 0x2e, 7);
        cursor_flip_page(g_draw_page);
        g_draw_page ^= 1;
        gfx_set_draw_page(g_draw_page);
        gfx_draw_image(0, 0x5b, 0x88, P32_GET(cg->card_sprites[CARD_SPRITE_STATS]));
        gfx_draw_res(0, 0x5b, 0xbd, 0x2e, 7);
        cursor_flip_page(g_draw_page);
        g_draw_page ^= 1;
        result = 0;
        do {
            choice = chargen_wait_choice();
            if (choice == 0) {
                result = 2;
                chargen_pick_card_anim(-1, -1, -1, -1);
                cg->step--;
            } else if (choice == 7) {
                if (P32_GET(cg->card_sprites[CARD_SPRITE_OLD_STATS])) res_sprite_free(P32_GET(cg->card_sprites[CARD_SPRITE_OLD_STATS]));
                P32_SET(cg->card_sprites[CARD_SPRITE_OLD_STATS], P32_GET(cg->card_sprites[CARD_SPRITE_STATS]));
                chargen_roll_character();
                gfx_set_draw_page(g_draw_page);
                saved = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
                gfx_rect_fill(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xfe);
                chargen_draw_stat_panel(0, 0);
                P32_SET(cg->card_sprites[CARD_SPRITE_STATS], gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff));
                gfx_draw_image(0, 0, 0, saved);
                res_sprite_free(saved);
                cg->card_state[6].old_sprite = cg->card_state[6].next_sprite;
                cg->card_state[8].old_sprite = cg->card_state[8].next_sprite;
                cg->card_state[7].old_sprite = cg->card_state[7].next_sprite;
                cg->card_state[7].next_sprite ^= 1;
                chargen_flip_cards(7, 8);
                result = 1;
            } else if (choice == 8) {
                chargen_pick_card_anim(-1, -1, -1, -1);
                chargen_keep_or_delete();
                result = 2;
                cg->step++;
            } else if (choice == 9) {
                chargen_text_load(g_chargen_msg, 0x2c);
                gfx_set_draw_page(g_draw_page);
                gfx_draw_res(0, 5, 0, 0x2a, 7);
                text_draw_centred(5, 0, 0x140, g_chargen_msg, 1);
                cursor_hide();
                gfx_rect_copy(g_draw_page ^ 1, 5, 0, 5, 0, 0x14, 0x140);
                cursor_show();
                chargen_edit_attributes();
                strcpy(g_chargen_msg, P32_GET(g_msg_click_accept));
                gfx_set_draw_page(g_draw_page);
                gfx_draw_res(0, 5, 0, 0x2a, 7);
                text_draw_centred(5, 0, 0x140, g_chargen_msg, 1);
                cursor_hide();
                gfx_rect_copy(g_draw_page ^ 1, 5, 0, 5, 0, 0x14, 0x140);
                cursor_show();
                result = 1;
            }
        } while (!result);
    } while (!--result); /* result 1: show the cards again, 2: leave the screen */
    if (P32_GET(cg->card_sprites[CARD_SPRITE_OLD_STATS])) {
        res_sprite_free(P32_GET(cg->card_sprites[CARD_SPRITE_OLD_STATS]));
        P32_SET(cg->card_sprites[CARD_SPRITE_OLD_STATS], 0);
    }
    if (P32_GET(cg->card_sprites[CARD_SPRITE_STATS])) {
        res_sprite_free(P32_GET(cg->card_sprites[CARD_SPRITE_STATS]));
        P32_SET(cg->card_sprites[CARD_SPRITE_STATS], 0);
    }
}

/* Moves the position `*pos` by the velocity `*vel` and turns around at the ends: the position bounces between -2 and 0x16,
   with a velocity of +2 going up and -2 coming down (the title sign swings up and down). */
void chargen_bounce_step(int *pos, int *vel)
{
    int new_pos, new_vel;
    new_pos = *pos;
    new_vel = *vel;
    new_pos += new_vel;
    if (new_pos == 0x18) {
        new_pos = 0x14;
        new_vel = -2;
    }
    if (new_pos == -4) {
        new_pos = 0;
        new_vel = 2;
    }
    *pos = new_pos;
    *vel = new_vel;
}

/* chargen_draw_title_sign and chargen_title_animation form one module: the initialiser image of the frame table of
   chargen_title_animation lies between them in the code, as in the original. */
/* Draws the swinging sign of the title screen at vertical position `pos` (moving by `vel`): sprite 0x3c, mirrored while it
   moves up; at the turning points (0x16 and -2) sprite 0x3d is drawn at the position it had before the turn.  The fixed
   part (sprite 0x3b) is drawn on top. */
void chargen_draw_title_sign(int pos, int vel)
{
    if (pos == 0x16) {
        gfx_image_mirror(0, res_get(0x3d, 7));
        gfx_draw_res_clip(0, 0xe5, pos - vel, 0x3d, 7);
        gfx_image_mirror(0, res_get(0x3d, 7));
    } else if (pos == -2) {
        gfx_draw_res_clip(0, 0xe5, pos - vel, 0x3d, 7);
    } else {
        if (vel > 0) gfx_image_mirror(0, res_get(0x3c, 7));
        gfx_draw_res_clip(0, 0xe5, pos, 0x3c, 7);
        if (vel > 0) gfx_image_mirror(0, res_get(0x3c, 7));
    }
    gfx_draw_res(0, 0xe5, 0, 0x3b, 7);
}

/* The title animation: the pictures and the title sprite are drawn on both pages; then two passes of 35 frames each, two
   timer ticks per frame, with the swinging sign (chargen_bounce_step): 10 frames of the logo (five sprites of
   logo_frames per pass, two frames each; on the first frame of the first pass the music starts and the palette fades
   in, on the second frame a sound effect plays), then 25 frames in which a further sprite is shown (resource 0x32 in the
   first pass, 0x33 in the second; a sound effect at frame 15 of the first pass).  The resources are released at the end. */
void chargen_title_animation(void)
{
    unsigned char logo_frames[10] = { 0x36, 0x37, 0x38, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a };
    int sign_pos, sign_vel; int pass, j; void *backdrop;
    sign_pos = 0;
    sign_vel = 2;
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0, 0, 0x1b, 7);
    gfx_draw_resource_picture(0xc8, 0, 0x1c, 7);
    P32_SET(cg->title_sprite, gfx_grab_sprite(0xe5, 0, 0xaa, 0x50, 0xff));
    chargen_draw_title_sign(0, 2);
    gfx_draw_res(0, 0x15f, 0x74, 0x31, 7);
    gfx_page_duplicate(g_draw_page ^ 1);
    gfx_set_show_page(g_draw_page);
    g_draw_page ^= 1;
    for (j = 0x31; j <= 0x3d; j++) res_get(j, 7);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_image(0, 0xe5, 0, P32_GET(cg->title_sprite));
    backdrop = gfx_grab_sprite(0x96, 0x8c, 0xe2, 0x68, 0xff);
    for (pass = 0; pass < 2; pass++) {
        for (j = 0; j < 10; j++) {
            clock_frame_mark();
            gfx_set_draw_page(g_draw_page);
            gfx_draw_image(0, 0x96, 0x8c, backdrop);
            gfx_draw_res(0, 0x96, 0x8c, logo_frames[pass * 5 + j / 2], 7);
            gfx_draw_image(0, 0xe5, 0, P32_GET(cg->title_sprite));
            chargen_draw_title_sign(sign_pos, sign_vel);
            gfx_set_show_page(g_draw_page);
            g_draw_page ^= 1;
            clock_wait_ticks(2, 0);
            if (pass == 0 && j == 0) {
                snd_music_play_fade(0x18, 1, 0x9c4);
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            if (j == 1) snd_sfx_play(cg->sfx_base + 0xd);
            chargen_bounce_step(&sign_pos, &sign_vel);
        }
        for (j = 0; j < 0x19; j++) {
            clock_frame_mark();
            gfx_set_draw_page(g_draw_page);
            gfx_draw_image(0, 0x96, 0x8c, backdrop);
            if (pass == 0) gfx_draw_res(0, 0x15f, 0x95, 0x32, 7);
            else gfx_draw_res(0, 0x15f, 0xb2, 0x33, 7);
            gfx_draw_image(0, 0xe5, 0, P32_GET(cg->title_sprite));
            chargen_draw_title_sign(sign_pos, sign_vel);
            gfx_set_show_page(g_draw_page);
            g_draw_page ^= 1;
            clock_wait_ticks(2, 0);
            chargen_bounce_step(&sign_pos, &sign_vel);
            if (pass == 0 && j == 0xf) snd_sfx_play(cg->sfx_base + 0xc);
        }
        res_sprite_free(backdrop);
        backdrop = gfx_grab_sprite(0x96, 0x8c, 0xd8, 0x68, 0xff);
    }
    res_release(0x32, 7);
    res_release(0x33, 7);
    for (j = 0x34; j <= 0x3a; j++) res_release(j, 7);
    res_sprite_free(backdrop);
    res_sprite_free(P32_GET(cg->title_sprite));
}

/* Runs character creation: the title animation, then the screens one after the other (g_step_table[g_chargen_step]) until
   g_chargen_slot is -1 (the member selection screen was left).  Returns CHARGEN_EXIT_PLAY when both members were
   made, else 0.  After the last screen (CHARGEN_STEP_DONE) the step starts again at the member selection. */
int chargen_main_loop(void)
{
    cg->step = 0;
    pal_load_colours(g_palette, 0, 8, "COLORS", 0x100);
    chargen_title_animation();
    g_cursor_save.pg = g_draw_page ^ 1;
    cursor_show();
#if FIX_B1131 && !defined(__WATCOMC__)
    epad_push(&padc_cards);             /* lane 6.O: the cards on the pad */
#endif
    do {
        if (cg->step == CHARGEN_STEP_DONE) cg->step = 0;
        (*P32_GET(g_step_table[cg->step]))();
        while (cursor_poll_buttons());
    } while (cg->slot != -1);
#if FIX_B1131 && !defined(__WATCOMC__)
    epad_pop();
#endif
    if (cg->made[0] && cg->made[1]) return CHARGEN_EXIT_PLAY;
    return 0;
}

/* Builds the fade tables, five 256-byte remap tables for the card fades: after the colour matching tables (colormatch_build)
   are made, table `level` maps every palette colour to the palette colour nearest to it lightened by level/4 of the way
   to white (level 0 is the identity).  NOTE (original behaviour, B800): the fifth table lies behind cg->fade_tables, in
   cg->card_edge_colour (include/c1state.h keeps the two members adjacent). */
void chargen_build_fade_tables(void)
{
    int level, g, r, colour, b, dr, dg, db;
    colormatch_build(g_palette);
    for (level = 0; level < 5; level++) for (colour = 0; colour < 0x100; colour++) {
        r = g_palette[colour * 3];
        dr = 0x3f - r;
        g = g_palette[colour * 3 + 1];
        dg = 0x3f - g;
        b = g_palette[colour * 3 + 2];
        db = 0x3f - b;
        dr = (dr * level + 2) / 4;
        dg = (dg * level + 2) / 4;
        db = (db * level + 2) / 4;
        dr += r;
        dg += g;
        db += b;
        cg->fade_tables[level * 0x100 + colour] = colormatch_nearest(dr, dg, db, 0xf);
    }
}

/* Sets cg->text_colour_map to the identity (every text colour draws as itself). */
void chargen_init_text_map(void)
{
    int colour;
    for (colour = 0; colour < 0x100; colour++) cg->text_colour_map[colour] = colour;
}

/* Builds g_grey_tables, five 256-byte remap tables, and installs them as the colour map of the scaled blits.  Table 0 maps
   every palette colour to the grey of the ramp (the first GREY_RAMP_COUNT palette entries) that matches its luminance
   (30% red + 59% green + 11% blue); table k (1..4) lightens that grey by k/4 of the way to white. */
void chargen_build_grey_tables(void)
{
    int colour, k;
    unsigned short r, g, b, t;
    for (colour = 0; colour < 0x100; colour++) {
        r = g_palette[colour * 3];
        g = g_palette[colour * 3 + 1];
        b = g_palette[colour * 3 + 2];
        r = r * 300 / 1000;
        g = g * 590 / 1000;
        b = b * 110 / 1000;
        t = g + r + b;
        for (k = 0; k < GREY_RAMP_COUNT; k++) if (g_palette[k * 3] > t) break;
        k--;
        cg->grey_tables[colour] = k;
    }
    for (k = 1; k < 5; k++) for (colour = 0; colour < 0x100; colour++) {
        r = g_palette[cg->grey_tables[colour] * 3];
        t = 0x3f - r;
        t = (t * k + 2) / 4;
        r += t;
        for (t = 0; t < GREY_RAMP_COUNT; t++) if (g_palette[t * 3] > r) break;
        t--;
        cg->grey_tables[k * 0x100 + colour] = t;
    }
    gfx_set_colour_map(cg->grey_tables);
}

/* res_init_read_entry: src/res/initread.c (lane 4.M1) */

/* Loads the resource bases from the file INIT (entries 0, 2 and 0xb: g_cursor_res_base, g_face_res_base, g_sfx_base), opens the
   text file T (g_chargen_text_fd) and selects the resource types of music (5) and sound effects (6).  Missing files are
   fatal. */
void chargen_load_init(void)
{
    int fd = res_init_open("INIT");
    if (fd == -1) sys_fatal(P32_GET(g_err_open_init));
    g_cursor_res_base = res_init_read_entry(0, fd);
    cg->face_res_base = res_init_read_entry(2, fd);
    cg->sfx_base = res_init_read_entry(0xb, fd);
    res_init_close(fd);
    fd = res_text_open("T");
    if (fd == -1) sys_fatal(P32_GET(g_err_open_text));
    snd_music_set_res_type(5);
    snd_sfx_set_res_type(6);
    cg->text_fd = fd;
}

/* Reads the item type table from OBJECTS.DAT (res_item_types_load: a count, then ITEM_TYPE_SIZE bytes per type) into
   g_item_type_count and g_chargen_item_types. */
void chargen_load_item_types(void)
{
    res_item_types_load("OBJECTS.DAT", &cg->item_type_count, &cg->item_types);
}

/* Initialises the program: system and resources ("RES"), message box style, item types and INIT / T files, graphics mode 3,
   the palette from COLORS (shown black first), the colour tables, the cursor and the page state; the four character
   records are filled with -1 and marked gone (MEMBER_GONE) and their run-time words cleared (the hand cooldowns, the
   temporary hit points and the armour absorption). */
void chargen_init(void)
{
    int member;
    sys_init("RES", 0xb);
    ui_set_msgbox_style("Ravenloft", 1, 0x3c);
    chargen_load_item_types();
    chargen_load_init();
    gfx_set_mode(3);
    pal_load_colours(g_palette, 0, 8, "COLORS", 0x100);
    gfx_set_palette(g_palette);
    sys_quit_enable();
    chargen_build_grey_tables();
    chargen_init_text_map();
    chargen_build_fade_tables();
    memset(g_palette, 0, sizeof g_palette);
    gfx_set_palette(g_palette);
    pal_load_colours(g_palette, 0, 8, "COLORS", 0x100);
    g_draw_page = 1;
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    cursor_init();
    memset(cg->party, -1, sizeof cg->party);
    for (member = 0; member < 4; member++) {
        cg->party[member].status |= MEMBER_GONE;
        cg->party[member].hand_cooldown[0] = 0;
        cg->party[member].hand_cooldown[1] = 0;
        cg->party[member].temp_hp = 0;
        cg->party[member].armour_absorb = 0;
    }
}

/* Finishes the two new members and writes the file CHARS (the four records of g_chargen_party, 0x920 bytes, through
   res/record_fmt.c): the run-time
   part of each record is cleared, armour class base 10, hit points = maximum, the current ability scores = the rolled
   ones, and the caster flags follow the classes (cleric: priest, mage: mage). */
#include <stddef.h>
void chargen_write_chars(void)
{
    int k, member;
    for (member = 0; member < 2; member++) {
        struct party_member *p = &cg->party[member];
        memset(p->hand_cooldown, 0, sizeof *p - offsetof(struct party_member, hand_cooldown));
        p->ac_base = 10;
        p->hp = p->hp_max;
        for (k = 0; k < 7; k++) p->ability[k][1] = p->ability[k][AB_ROLLED];
        p->caster = 0;
        if (p->cls[0] == CLASS_CLERIC || p->cls[1] == CLASS_CLERIC || p->cls[2] == CLASS_CLERIC) p->caster |= CASTER_PRIEST;
        if (p->cls[0] == CLASS_MAGE || p->cls[1] == CLASS_MAGE || p->cls[2] == CLASS_MAGE) p->caster |= CASTER_MAGE;
    }
    chars_fmt_save("CHARS", cg->party);
}

/* Leaves character creation: fades the music out and exits with `exit_code`.  Code CHARGEN_EXIT_PLAY_KEEP is treated as
   CHARGEN_EXIT_PLAY but leaves the text file, the cursor and the devices as they are; any other code except
   CHARGEN_EXIT_PLAY closes them and restores the text mode.  With CHARGEN_EXIT_PLAY and both members made, the starting
   equipment is assigned and CHARS is written. */
void chargen_finish_and_exit(int exit_code)
{
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    if (exit_code != CHARGEN_EXIT_PLAY_KEEP) {
        res_text_close(cg->text_fd);
        cursor_shutdown();
        sys_shutdown_devices();
    } else exit_code = CHARGEN_EXIT_PLAY;
    if (exit_code != CHARGEN_EXIT_PLAY) gfx_set_mode(0xff);
    else if (cg->made[0] && cg->made[1]) {
        chargen_assign_start_equipment();
        chargen_write_chars();
    }
    exit(exit_code);
}
