/* BSS: the uninitialised data of this module (docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
#include "records.h"
int g_face_res_base;
unsigned char g_draw_page[4];
int g_cursor_res_base;
void *g_title_sprite;
int g_sfx_base;
void *g_chargen_item_types;
int g_stat_selected;
int g_item_type_count;
int g_hp_max;
int g_hp_min;
struct party_member g_chargen_party[4];   /* the four character records (file CHARS); the layout is that of CODE.2 (include/records.h) */
unsigned char g_palette[768];
unsigned char g_card_edge_colour[256];
unsigned char g_fade_tables[1024];
unsigned char g_grey_tables[1280];
unsigned char g_text_colour_map_hi[248];
char g_text_colour_map[8];
char g_chargen_text_buf[1024];
/* BSS end */
#include "codes.h"
#include "c1chgen.h"
#include "c1color.h"
#include "c1cursor.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1snd.h"
#include "c1text.h"
#define g_chargen_party_flags (*(unsigned char (*)[1])((char *)&g_chargen_party + 16)) /* STANDIN: view, g_chargen_party + 0x10 */

/* Character creation (CODE.1 program, run after the title): the title animation, the nine-card creation screens for two
   new party members (sex, race, class, alignment, portrait, ability rolls, name), the rules that limit the choices and
   the rolls, and the writing of the CHARS file the game loads.  Main entry points: main, chargen_main_loop,
   chargen_init, the chargen_step_* screens and chargen_finish_and_exit.  A screen is a set of nine "cards"
   (g_card_pos / g_card_state); the column at SHEET_X is the character sheet, built up one panel per step.
   g_chargen_step is the current screen (CHARGEN_STEP_*), g_chargen_slot the member (0 or 1) being created. */

/* the screens of g_chargen_step (index into g_step_table) */
#define CHARGEN_STEP_SELECT_MEMBER 0
#define CHARGEN_STEP_CLASS 3
#define CHARGEN_STEP_PORTRAIT 5
#define CHARGEN_STEP_REVIEW 6
#define CHARGEN_STEP_DONE 7 /* one past the last screen: the main loop starts over */
/* results of chargen_hit_test */
#define HIT_NONE (-1)
#define HIT_BACK 0 /* the card at the bottom of the sheet column (back / leave) */
#define HIT_ACCEPT 0xff /* the extra card of the class and portrait screens (accept / next page) */
/* geometry of the cards (pixels, in the screen coordinates the drawing functions take) */
#define SHEET_X 0x114 /* first coordinate of the character sheet column */
#define CARD_WIDTH 0x7a
#define CARD_HEIGHT 0x30
#define SHEET_ROW_SEX 3 /* second coordinate of each sheet panel */
#define SHEET_ROW_RACE 0x38
#define SHEET_ROW_CLASS 0x6d
#define SHEET_ROW_ALIGNMENT 0xa2
#define SHEET_ROW_PORTRAIT 0xd7
#define SHEET_ROW_STATS 0x10c
/* resources (picture ids of the CODE.1 resource files) */
#define CARD_BLANK 0x15 /* sprite id of an empty card slot; also the card dropped by the flying sprite */
#define RES_CARD_BACK 0x1e /* + card index: the empty background of card slot k */
#define RES_CLASS_ICON 6 /* + class */
#define RES_SEX_ICON 0xc /* + sex */
#define RES_ALIGN_ICON 0xe /* + alignment */
#define FACES_PER_SEX 0x17
#define FACE_COUNT 0x2e /* both sexes: portrait resource ids g_face_res_base .. + 0x2d */
#define PORTRAITS_PER_PAGE 6
#define PORTRAITS_OFFERED 0x12 /* three pages */
/* texts of the file T */
#define TEXT_CLICK_ACCEPT 0x2b /* replaced by the built-in string g_msg_click_accept */
#define TEXT_STAT_LABEL 0x2f /* first of the labels of the stat panel (six abilities, age, armour class, level(s), hit points) */
#define CHARGEN_TEXT_XOR 0xdc /* the texts are stored xor-ed with this byte */
/* rules */
#define STARTING_XP 35004 /* experience points of a new character, shared by its classes */
#define XP_TABLE_UNIT 1000 /* g_class_xp_table holds thousands of experience points */
#define CLASS_LEVEL_COUNT 20 /* levels in a row of g_class_xp_table */
#define NAME_MAX_CHARS 15
#define NAME_FIELD_WIDTH 0x30 /* pixels */
#define ITEM_TYPE_SIZE 0x41 /* bytes of one item type record (struct item_type) */
#define GREY_RAMP_COUNT 0x1c /* palette entries 0..27 are the grey ramp the grey tables map to */
/* class combination indexes of chargen_order_classes (the same numbering as m15d90.c) */
#define COMBO_FIGHTER_THIEF 6
#define COMBO_FIGHTER_CLERIC 7
#define COMBO_FIGHTER_MAGE 8
#define COMBO_CLERIC_THIEF 9
#define COMBO_RANGER_CLERIC 10
#define COMBO_CLERIC_MAGE 11
#define COMBO_MAGE_THIEF 12
#define COMBO_TRIPLE_THIEF 13 /* three classes including the thief */
#define COMBO_TRIPLE 14 /* three classes without the thief */
/* exit codes of chargen_finish_and_exit */
#define CHARGEN_EXIT_PLAY 0xa /* both characters made: write CHARS and start the game */
#define CHARGEN_EXIT_PLAY_KEEP 0xb /* the same, but the devices and the text file stay open */

/* the first three messages are the first CONST bytes of this module (the compiler writes the literals of a data
   initialiser where it is defined); the rest of the module's data is at the end of the file */
char *g_msg_click_accept = "\"CLICK ON ATTRIBUTE CARD TO ACCEPT\"";
char *g_err_open_init = "Error opening INIT";
char *g_err_open_text = "Error opening T";
/* views of g_card_pos: the position of the card a hit code names, and the accept card */
#define g_card_pos_by_hit ((struct card_pos_hit_view *)((char *)g_card_pos + -0x8))
#define g_card_pos_accept_y (*(int *)((char *)g_card_pos + 0x24))
#define g_card_pos_accept_x (*(int *)((char *)g_card_pos + 0x68))
/* views of g_card_state (sprite shown now / sprite to show next per card; the entries 9 and 10 hold the caption text indexes) */
#define g_card_next ((struct sprite_view *)((char *)g_card_state + 0x4))
#define g_card2_old (*(int *)((char *)g_card_state + 0x10))
#define g_card2_next (*(int *)((char *)g_card_state + 0x14))
#define g_card3_old (*(int *)((char *)g_card_state + 0x18))
#define g_card3_next (*(int *)((char *)g_card_state + 0x1c))
#define g_card6_old (*(int *)((char *)g_card_state + 0x30))
#define g_card6_next (*(int *)((char *)g_card_state + 0x34))
#define g_card7_old (*(int *)((char *)g_card_state + 0x38))
#define g_card7_next (*(int *)((char *)g_card_state + 0x3c))
#define g_card8_old (*(int *)((char *)g_card_state + 0x40))
#define g_card8_next (*(int *)((char *)g_card_state + 0x44))
#define g_caption_bottom (*(int *)((char *)g_card_state + 0x4c))
#define g_caption_second (*(int *)((char *)g_card_state + 0x54))
extern volatile int g_chargen_step; /* STANDIN: volatile module-wide for chargen_step_select_member's inc dword ptr; the other increments are written prefix (a volatile postfix reloads the value), the decrements go through a plain view at g_chargen_slot + 4 (a volatile decrement is add -1, not dec) */
/* Rolls `count` dice of `sides` sides, adds `per_die_bonus` to every die and `bonus` to the sum; the result is at least 1.
   Uses the C library rand(), seeded from the timer by the review screen. */
unsigned rand(void);
int dice_roll(int count, int sides, int per_die_bonus, int bonus)
{
    int total, i;
    total = 0;
    for (i = 0; i < count; i++) {
        total += (rand() * sides >> 15) + 1;
        total += per_die_bonus;
    }
    total += bonus;
    if (total < 1) total = 1;
    return total;
}

/* Loads text number `text_index` of the file T into `buf` as a NUL terminated string.  The file has a 4-byte header, then one
   4-byte offset per text; a text is a 16-bit length followed by the bytes, each xor-ed with CHARGEN_TEXT_XOR. */
extern void pf_file_seek(int, int, int), pf_file_read(void *, int, int); extern int g_chargen_text_fd;
void chargen_text_load(char *buf, int text_index)
{
    int offset;
    unsigned short length;
    pf_file_seek(text_index * 4 + 4, 0, g_chargen_text_fd);
    pf_file_read((void *)&offset, 4, g_chargen_text_fd);
    pf_file_seek(offset, 0, g_chargen_text_fd);
    pf_file_read((void *)&length, 2, g_chargen_text_fd);
    pf_file_read(buf, length, g_chargen_text_fd);
    buf[length] = 0;
    while (length) {
        buf[length - 1] ^= CHARGEN_TEXT_XOR;
        length--;
    }
}

unsigned strlen(const char *);
char *strcpy(char *, const char *);
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *), mem_free(void *);
extern char *mem_alloc(int);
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
        words = mem_alloc(strlen(text) + 1);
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
        mem_free(words);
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
        halves = mem_alloc(strlen(text) + 1);
        scan = halves;
        strcpy(scan, text);
        for (word = scan; *word; ) {
            while (*word != ' ' && *word) word++;
            if (*word == ' ') *word++ = 0;
        }
        scan = halves;
        text_draw_centred(x + 8, y, field_width, scan, 0);
        while (*scan) scan++;
        scan++;
        text_draw_centred(x + width - 0x10, y, field_width, scan, 0);
        mem_free(halves);
    }
}

struct card_pos_entry { int x, y; }; extern struct card_pos_entry g_card_pos[]; 
/* Returns the hit code of screen position (x, y): 1 + the index of the card (cards 0..5, or 6..8 on the review screen) that
   contains it, HIT_BACK for the card at the foot of the sheet column, HIT_ACCEPT for the accept card (class and portrait
   screens only) or HIT_NONE.  When cards overlap the later test wins. */
int chargen_hit_test(int x, int y)
{
    int hit, card, card_end;
    hit = HIT_NONE;
    if (g_chargen_step == CHARGEN_STEP_REVIEW) {
        card = 6;
        card_end = 9;
    } else {
        card = 0;
        card_end = 6;
    }
    for (; card < card_end; card++) if (x >= g_card_pos[card].x && g_card_pos[card].x + CARD_WIDTH > x && y >= g_card_pos[card].y && g_card_pos[card].y + CARD_HEIGHT > y) hit = card + 1;
    if (x >= SHEET_X && x < 0x18e && y >= 0x10c && y < 0x13c) hit = HIT_BACK;
    if ((g_chargen_step == CHARGEN_STEP_CLASS || g_chargen_step == CHARGEN_STEP_PORTRAIT) && x >= g_card_pos_accept_x && g_card_pos_accept_x + CARD_WIDTH > x && y >= g_card_pos_accept_y && g_card_pos_accept_y + CARD_HEIGHT > y) hit = HIT_ACCEPT;
    return hit;
}

extern int cursor_poll_buttons(void), pf_key_peek(void); extern int g_chargen_buttons; extern short g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;
/* Waits until a mouse button is pressed on a card and returns its hit code (chargen_hit_test); the button state goes to
   g_chargen_buttons.  On the review screen the keypad keys + and - return 7 and 9, the codes of the cards that raise
   and lower an ability. */
int chargen_wait_choice(void)
{
    int hit, buttons, x, y;
    while (cursor_poll_buttons());
    for (;;) {
        if (!cursor_poll_buttons()) {
            if (g_chargen_step != CHARGEN_STEP_REVIEW) continue;
            if (pf_key_peek() == 0x14e) return 7; /* keypad + */
            if (pf_key_peek() == 0x14a) return 9; /* keypad - */
            continue;
        }
        x = g_cursor_drawn_x;
        y = g_cursor_drawn_y;
        buttons = g_cursor_drawn_buttons; /* STANDIN: copy through a local */
        g_chargen_buttons = buttons;
        if ((hit = chargen_hit_test(x, y)) >= 0) return hit;
    }
}

#define SLOT_OFFSET (g_chargen_slot * MEMBER_SIZE) /* byte offset of the current record in g_chargen_party */

#define g_chargen_party_sex (*(unsigned char (*)[])((char *)&g_chargen_party + 19)) /* STANDIN: view, g_chargen_party + 0x13 */
#define g_chargen_party_race (*(unsigned char (*)[])((char *)&g_chargen_party + 20)) /* STANDIN: view, g_chargen_party + 0x14 */
#define g_chargen_party_align ((unsigned char *)((char *)&g_chargen_party + 26)) /* STANDIN: view, g_chargen_party + 0x1a */
extern unsigned char g_chargen_made[], g_fade_tables[];
#define g_chargen_party_class0 ((signed char *)((char *)&g_chargen_party + 21)) /* STANDIN: view, g_chargen_party + 0x15 */
#define g_chargen_party_face (*(signed char (*)[])((char *)&g_chargen_party + 18)) /* STANDIN: view, g_chargen_party + 0x12 */

extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
/* Draws the panels of the character sheet of the current member (g_chargen_slot) that exist after `step` screens: 1 sex
   icon, 2 race icon, 3 class icons (one per class, stacked), 4 alignment icon, 5 portrait with name, 6 stat panel. */
void chargen_draw_sheet_panel(int step)
{
    int k, class_code;
    /* STANDIN: k is also assigned the record offset here and in step 4 (k = SLOT_OFFSET); the stores are never read, they reproduce the register use of the original */
    if (step >= 1) gfx_draw_res_remap(0, SHEET_X, SHEET_ROW_SEX, g_chargen_party_sex[k = SLOT_OFFSET] + RES_SEX_ICON, 7, g_fade_tables);
    if (step >= 2) gfx_draw_res_remap(0, SHEET_X, SHEET_ROW_RACE, g_chargen_party_race[SLOT_OFFSET], 7, g_fade_tables);
    if (step >= 3)
        for (k = 2; k >= 0; k--) {
            class_code = g_chargen_party_class0[k + SLOT_OFFSET];
            if (class_code != -1) gfx_draw_res_remap(0, SHEET_X - k * 0x14, SHEET_ROW_CLASS - k, class_code + RES_CLASS_ICON, 7, g_fade_tables);
        }
    if (step >= 4) gfx_draw_res_remap(0, SHEET_X, SHEET_ROW_ALIGNMENT, g_chargen_party_align[k = SLOT_OFFSET] + RES_ALIGN_ICON, 7, g_fade_tables);
    if (step >= 5) {
        gfx_draw_res(0, SHEET_X, SHEET_ROW_PORTRAIT, 0x14, 7);
        gfx_draw_res(0, SHEET_X + 0x15, SHEET_ROW_PORTRAIT, g_chargen_party_sex[SLOT_OFFSET] * FACES_PER_SEX + g_face_res_base + g_chargen_party_face[SLOT_OFFSET], 1);
        k = g_chargen_slot; if (g_chargen_made[k]) text_draw_centred(SHEET_X + 2, SHEET_ROW_PORTRAIT, NAME_FIELD_WIDTH, g_chargen_party[k].name, 0);
    }
    if (step >= 6) chargen_draw_stat_panel(SHEET_X, SHEET_ROW_STATS);
}

#undef SLOT_OFFSET
struct card_slot { int old_sprite, next_sprite; };
extern struct card_pos_entry g_card_pos[];
extern struct card_slot g_card_state[];
extern int g_card_sprites[];
extern unsigned char g_grey_tables[], g_fade_tables[];
extern char g_chargen_text_buf[];
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
/* Draws the nine cards of the current screen (the sprite each card is to show next, g_card_state[].next_sprite; -1: no card)
   and the captions of the two cards at the foot of the sheet column.  On the first screen sprite 1 is a character card
   (g_card_sprites[card]); card 7 shows the name or stat sprite; a portrait id is drawn as a frame plus the face. */
void chargen_draw_cards(void)
{
    int card;
    for (card = 0; card < 9; card++) {
        if (g_card_state[card].next_sprite == -1) continue;
        if (g_chargen_step == 0 && g_card_state[card].next_sprite == 1) gfx_draw_image(0, g_card_pos[card].x, g_card_pos[card].y, g_card_sprites[card]);
        else if (card == 7 && g_card_state[card].next_sprite != 0x14) gfx_draw_image(0, g_card_pos[card].x, g_card_pos[card].y, g_card_sprite_name);
        else if (g_card_state[card].next_sprite >= g_face_res_base && g_face_res_base + FACE_COUNT > g_card_state[card].next_sprite) {
            gfx_draw_res(0, g_card_pos[card].x, g_card_pos[card].y, 0x14, 7);
            gfx_draw_res_remap(0, g_card_pos[card].x + 0x15, g_card_pos[card].y, g_card_state[card].next_sprite, 1, g_grey_tables);
        } else gfx_draw_res_remap(0, g_card_pos[card].x, g_card_pos[card].y, g_card_state[card].next_sprite, 7, g_fade_tables);
    }
    if (g_caption_bottom != -1) {
        chargen_text_load(g_chargen_text_buf, g_caption_bottom);
        chargen_draw_card_label(SHEET_X, SHEET_ROW_STATS, CARD_WIDTH, CARD_HEIGHT, g_chargen_text_buf, 0, g_fade_tables);
    }
    if (g_caption_second != -1) {
        chargen_text_load(g_chargen_text_buf, g_caption_second);
        chargen_draw_card_label(SHEET_X, SHEET_ROW_PORTRAIT, CARD_WIDTH, CARD_HEIGHT, g_chargen_text_buf, 0, g_fade_tables);
    }
}

#define g_card_pos ((struct card_pos_view *)g_card_pos)
#define g_card_state ((struct sprite_view *)g_card_state)
#define g_card_sprites ((void **)g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
void *memset(void *, int, unsigned);
extern void gfx_set_draw_page(int), gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
extern void gfx_draw_sprite_scaled(int, int, int, int, int, void *, int, int), cursor_flip_page(int);
extern void *res_get(int, int);
#define g_card_edge_colour (*(unsigned char *)((char *)&g_card_edge_colour)) /* STANDIN: the first bytes of the object */
#define g_draw_page (*(unsigned char *)((char *)&g_draw_page)) /* STANDIN: the first bytes of the object */
extern unsigned char g_grey_tables[], g_fade_tables[];

extern char g_chargen_text_buf[];
struct card_pos_view { int x, y; };

struct sprite_view { int sprite, pad; };

#define DRAW_PAGE_INT (*(int *)&g_draw_page)
#define NEXT_SPRITE(k) g_card_next[k].sprite
#define SHOWN_SPRITE(k) g_card_state[k].sprite
#define IS_FACE_SPRITE(v) ((v) >= g_face_res_base && g_face_res_base + FACE_COUNT > (v))
/* Animates the change of the cards lo .. hi-1 from the sprite they show (g_card_state[].old_sprite) to the one they are to
   show (next_sprite): every card runs through the phases 0..11, one more card per frame.  Phase 0 shows the old card, 1..5
   squeeze it to a line (scaled sprites), 6 the line itself, 7..11 open the new card, from 12 on it is shown whole.  Cards
   whose sprite does not change are simply redrawn.  During the first two frames the captions are redrawn and the card area
   is copied to the other page; later frames flip the page.  The final state is drawn by chargen_draw_cards. */
void chargen_flip_cards(int lo, int hi)
{
    int k1, k2; unsigned char phase[9]; int k3, frame, y_mid;
    memset((void *)phase, 0, 9);
    res_load(0x14, 7);
    for (k1 = lo; k1 < hi; k1++) {
        if (NEXT_SPRITE(k1) < 0) continue;
        if (!g_chargen_step && NEXT_SPRITE(k1) == 1) continue;
        if (k1 == 7 && NEXT_SPRITE(k1) != 0x14) continue;
        if (IS_FACE_SPRITE(NEXT_SPRITE(k1))) res_load(NEXT_SPRITE(k1), 1);
        else res_load(NEXT_SPRITE(k1), 7);
    }
    for (frame = 0; phase[hi - 1] != 11; frame++) {
        gfx_set_draw_page(g_draw_page);
        if (!g_chargen_step && frame < 2) gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
        for (k2 = lo; k2 - lo <= frame && k2 < hi; k2++) phase[k2]++;
        for (k3 = lo; k3 < hi; k3++) {
            int card_phase, x, y;
            card_phase = phase[k3];
            x = g_card_pos[k3].x;
            y = g_card_pos[k3].y;
            if (NEXT_SPRITE(k3) != SHOWN_SPRITE(k3)) {
            if (NEXT_SPRITE(k3) == -1) continue;
            if (card_phase == 0) {
                if (!g_chargen_step && SHOWN_SPRITE(k3) == 1) gfx_draw_image(0, x, y, g_card_sprites[k3]);
                else if (IS_FACE_SPRITE(SHOWN_SPRITE(k3))) {
                    gfx_draw_res(0, x, y, 0x14, 7);
                    gfx_draw_res_remap(0, x + 0x15, y, SHOWN_SPRITE(k3), 1, g_grey_tables);
                } else if (k3 == 7 && SHOWN_SPRITE(k3) != 0x15) gfx_draw_image(0, x, y, g_card_sprites[0]);
                else gfx_draw_res(0, x, y, SHOWN_SPRITE(k3), 7);
            } else if (card_phase > 0 && card_phase < 6) {
                gfx_draw_res(0, x, y, k3 + RES_CARD_BACK, 7);
                if (!g_chargen_step && SHOWN_SPRITE(k3) == 1) gfx_draw_sprite_scaled(0, 6 - card_phase, 10, 1, 1, g_card_sprites[k3], x, y + 0x18 - ((6 - card_phase) * 48 + 3) / 6 / 2);
                else if (IS_FACE_SPRITE(SHOWN_SPRITE(k3))) {
                    k1 = 6 - card_phase;
                    y = y + 0x18 - (k1 * 48 + 3) / 6 / 2;
                    gfx_draw_sprite_scaled(0, k1, 10, 1, 1, res_get(0x14, 7), x, y);
                    gfx_draw_sprite_scaled(1, k1, 10, 1, 1, res_get(SHOWN_SPRITE(k3), 1), x + 0x15, y);
                } else if (k3 == 7 && SHOWN_SPRITE(k3) != 0x15) gfx_draw_sprite_scaled(0, 6 - card_phase, 10, 1, 1, g_card_sprites[0], x, y + 0x18 - ((6 - card_phase) * 48 + 3) / 6 / 2);
                else {
                    k1 = 6 - card_phase;
                    gfx_draw_sprite_scaled(0, k1, 10, 1, 1, res_get(SHOWN_SPRITE(k3), 7), x, y + 0x18 - (k1 * 48 + 3) / 6 / 2);
                }
            } else {
                y_mid = y + 0x18;
                if (card_phase == 6) {
                    gfx_draw_res(0, x, y, k3 + RES_CARD_BACK, 7);
                    pf_video_draw_line(x, y_mid, x + 0x79, y_mid, g_card_edge_colour);
                } else if (card_phase > 6 && card_phase < 12) {
                    card_phase = 12 - card_phase;
                    gfx_draw_res(0, x, y, k3 + RES_CARD_BACK, 7);
                    if (!g_chargen_step && NEXT_SPRITE(k3) == 1) gfx_draw_sprite_scaled(0, 6 - card_phase, 6, 1, 1, g_card_sprites[k3], x, y_mid - ((6 - card_phase) * 48 + 3) / 6 / 2);
                    else if (k3 == 7 && NEXT_SPRITE(k3) != 0x14) gfx_draw_sprite_scaled(0, 6 - card_phase, 6, 1, 1, g_card_sprite_name, x, y + 0x18 - ((6 - card_phase) * 48 + 3) / 6 / 2);
                    else if (IS_FACE_SPRITE(NEXT_SPRITE(k3))) {
                        k1 = 6 - card_phase;
                        gfx_draw_sprite_scaled(0, k1, 6, 1, 1, res_get(0x14, 7), x, y + 0x18 - (k1 * 48 + 3) / 6 / 2);
                        gfx_draw_sprite_scaled(1, k1, 6, 1, 1, res_get(NEXT_SPRITE(k3), 1), x + 0x15, y + 0x18 - (k1 * 48 + 3) / 6 / 2);
                    } else {
                        k1 = 6 - card_phase;
                        gfx_draw_sprite_scaled(0, k1, 6, 1, 1, res_get(NEXT_SPRITE(k3), 7), x, y + 0x18 - (k1 * 48 + 3) / 6 / 2);
                    }
                } else if (card_phase >= 12) {
                    if (!g_chargen_step && NEXT_SPRITE(k3) == 1) gfx_draw_image(0, x, y, g_card_sprites[k3]);
                    else if (k3 == 7 && NEXT_SPRITE(k3) != 0x14) gfx_draw_image(0, x, y, g_card_sprite_name);
                    else if (IS_FACE_SPRITE(NEXT_SPRITE(k3))) {
                        gfx_draw_res(0, x, y, 0x14, 7);
                        x += 0x15;
                        gfx_draw_res_remap(0, x, y, NEXT_SPRITE(k3), 1, g_grey_tables);
                    } else gfx_draw_res(0, x, y, NEXT_SPRITE(k3), 7);
                }
            }
            } else {
                if (NEXT_SPRITE(k3) == -1) continue;
                if (k3 == 7 && NEXT_SPRITE(k3) != 0x14) gfx_draw_image(0, x, y, g_card_sprite_name);
                else if (IS_FACE_SPRITE(SHOWN_SPRITE(k3))) {
                    gfx_draw_res(0, x, y, 0x14, 7);
                    gfx_draw_res_remap(0, x + 0x15, y, NEXT_SPRITE(k3), 1, g_grey_tables);
                } else gfx_draw_res_remap(0, x, y, NEXT_SPRITE(k3), 7, g_fade_tables);
            }
        }
        if (frame < 2) {
            if (g_caption_bottom != -1) {
                chargen_text_load(g_chargen_text_buf, g_caption_bottom);
                chargen_draw_card_label(SHEET_X, SHEET_ROW_STATS, CARD_WIDTH, CARD_HEIGHT, g_chargen_text_buf, 0, g_fade_tables);
            }
            if (g_caption_second != -1) {
                chargen_text_load(g_chargen_text_buf, g_caption_second);
                chargen_draw_card_label(SHEET_X, SHEET_ROW_PORTRAIT, CARD_WIDTH, CARD_HEIGHT, g_chargen_text_buf, 0, g_fade_tables);
            }
            cursor_copy_rect(DRAW_PAGE_INT, 0xec, 0, 0xa4, 0x140);
        } else {
            cursor_flip_page(DRAW_PAGE_INT);
            g_draw_page ^= 1;
        }
    }
    gfx_set_draw_page(g_draw_page);
    chargen_draw_cards();
    cursor_flip_page(DRAW_PAGE_INT);
    g_draw_page ^= 1;
}

#undef g_card_pos
#undef g_card_state
#undef g_card_sprites
#undef g_card_sprite_name
#undef gfx_draw_image
#undef DRAW_PAGE_INT
#undef NEXT_SPRITE
#undef SHOWN_SPRITE
#undef IS_FACE_SPRITE
#define g_card_pos ((struct card_pos_view *)g_card_pos)
extern void *mem_alloc(int), *res_get(int, int);
extern void gfx_set_draw_page(int), cursor_flip_page(int);
extern void gfx_put_block(void *, int, int, int, int), gfx_get_block(void *, int, int, int, int), gfx_draw_image_clipped(int, int, int, void *), gfx_mirror_sprite(int, void *), mem_free(void *);
extern unsigned char g_flyer_frames[], g_flyer_flip[];

extern char g_chargen_msg[];

struct sprite_header { char pad[4]; unsigned short width; unsigned char height; };
#define DRAW_PAGE_INT (*(int *)&g_draw_page)
/* Draws the background of a creation screen on both pages (picture, message bar with g_chargen_msg, the nine empty cards
   and, when `sheet_step` is not 0, the sheet panels up to that step), then deals a card to every card slot that is going
   to be used: a flying sprite (the frames g_flyer_frames, mirrored where g_flyer_flip says so) crosses the screen from
   the left edge to the slot in 12 steps, restoring the background behind it, and drops the blank card (CARD_BLANK). */
void chargen_deal_cards(int sheet_step)
{
    int target_x; int j; int flyer_frame; int saved_w[2]; int start_x; int saved_h[2]; int saved_x[2]; int fly_x; int saved_y[2]; int target_y; struct sprite_header *sprite; int card_slot; int start_y; int fly_y; int k; void *save_buf[2]; int i;
    save_buf[0] = mem_alloc(0x3540);
    save_buf[1] = mem_alloc(0x3540);
    for (i = 0; i < 2; i++) {
        gfx_set_draw_page(g_draw_page);
        if (!g_chargen_step) gfx_draw_resource_picture(0, 0, 0x18, 7);
        gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
        gfx_draw_res(0, 5, 0, 0x2a, 7);
        text_draw_centred(5, 0, 0x140, g_chargen_msg, 1);
        for (card_slot = 0; card_slot < 9; card_slot++) gfx_draw_res(0, g_card_pos[card_slot].x, g_card_pos[card_slot].y, card_slot + RES_CARD_BACK, 7);
        if (sheet_step) chargen_draw_sheet_panel(sheet_step);
        cursor_flip_page(DRAW_PAGE_INT);
        g_draw_page ^= 1;
    }
    res_get(0x15, 7);
    res_get(0x27, 7);
    res_get(0x28, 7);
    res_get(0x29, 7);
    for (k = 0; k < 9; k++) {
        if (g_card_next[k].sprite == -1) continue;
        fly_y = 0xa0;
        start_y = 0xa0;
        fly_x = -0x38;
        start_x = -0x38;
        target_y = g_card_pos[k].y + 0x18;
        target_x = g_card_pos[k].x + 0x3d;
        for (flyer_frame = 0, j = 0; j < 12; j++) {
            gfx_set_draw_page(g_draw_page);
            if (j >= 2) gfx_put_block(save_buf[DRAW_PAGE_INT], saved_x[DRAW_PAGE_INT], saved_y[DRAW_PAGE_INT], saved_w[DRAW_PAGE_INT], saved_h[DRAW_PAGE_INT]);
            sprite = res_get(g_flyer_frames[flyer_frame], 7);
            if (g_flyer_flip[flyer_frame]) gfx_mirror_sprite(0, sprite);
            saved_x[DRAW_PAGE_INT] = fly_x - sprite->width / 2;
            saved_y[DRAW_PAGE_INT] = fly_y - sprite->height * 2;
            saved_w[DRAW_PAGE_INT] = sprite->width;
            saved_h[DRAW_PAGE_INT] = sprite->height * 8;
            gfx_get_block(save_buf[DRAW_PAGE_INT], saved_x[DRAW_PAGE_INT], saved_y[DRAW_PAGE_INT], saved_w[DRAW_PAGE_INT], saved_h[DRAW_PAGE_INT]);
            gfx_draw_image_clipped(0, saved_x[DRAW_PAGE_INT], saved_y[DRAW_PAGE_INT], sprite);
            if (g_flyer_flip[flyer_frame]) gfx_mirror_sprite(0, sprite);
            flyer_frame = (flyer_frame + 1) % 12;
            fly_y = start_y + ((target_y - start_y) * (j + 1) + 6) / 12;
            fly_x = start_x + ((target_x - start_x) * (j + 1) + 6) / 12;
            cursor_flip_page(DRAW_PAGE_INT);
            g_draw_page ^= 1;
        }
        gfx_set_draw_page(g_draw_page);
        gfx_put_block(save_buf[DRAW_PAGE_INT], saved_x[DRAW_PAGE_INT], saved_y[DRAW_PAGE_INT], saved_w[DRAW_PAGE_INT], saved_h[DRAW_PAGE_INT]);
        gfx_draw_res(0, g_card_pos[k].x, g_card_pos[k].y, 0x15, 7);
        cursor_flip_page(DRAW_PAGE_INT);
        g_draw_page ^= 1;
        gfx_set_draw_page(g_draw_page);
        gfx_put_block(save_buf[DRAW_PAGE_INT], saved_x[DRAW_PAGE_INT], saved_y[DRAW_PAGE_INT], saved_w[DRAW_PAGE_INT], saved_h[DRAW_PAGE_INT]);
        gfx_draw_res(0, g_card_pos[k].x, g_card_pos[k].y, 0x15, 7);
        cursor_flip_page(DRAW_PAGE_INT);
        g_draw_page ^= 1;
    }
    mem_free(save_buf[0]);
    mem_free(save_buf[1]);
}

#undef g_card_pos
#undef DRAW_PAGE_INT
char *strcpy(char *, const char *);
extern struct card_slot g_card_state[];
extern char g_chargen_msg[];

extern void *res_get(int, int);
/* Sets up a creation screen: the sprite of each of the cards 0..8 (CARD_BLANK / -1: none), the text indexes of the two
   captions at the foot of the sheet column (entries 9 and 10 of g_card_state), and the message bar text (-1: none;
   TEXT_CLICK_ACCEPT: the built-in string).  Then deals the cards (the sheet panels up to `sheet_step` are drawn), loads the
   resources of the sprites and flips the cards in: cards 2..3 on the first two screens, 0..5 on the others, 6..8 on the
   review screen. */
void chargen_setup_screen(int sheet_step, int card0_sprite, int card1_sprite, int card2_sprite, int card3_sprite, int card4_sprite, int card5_sprite, int card6_sprite, int card7_sprite, int card8_sprite, int bottom_caption, int second_caption, int text_index)
{
    int i, k;
    for (i = 0; i < 11; i++) g_card_state[i].old_sprite = CARD_BLANK;
    g_card_state[0].next_sprite = card0_sprite; g_card_state[1].next_sprite = card1_sprite; g_card_state[2].next_sprite = card2_sprite; g_card_state[3].next_sprite = card3_sprite;
    g_card_state[4].next_sprite = card4_sprite; g_card_state[5].next_sprite = card5_sprite; g_card_state[6].next_sprite = card6_sprite; g_card_state[7].next_sprite = card7_sprite;
    g_card_state[8].next_sprite = card8_sprite; g_card_state[9].next_sprite = bottom_caption; g_card_state[10].next_sprite = second_caption;
    if (text_index == -1) g_chargen_msg[0] = 0;
    else if (text_index == TEXT_CLICK_ACCEPT) strcpy(g_chargen_msg, g_msg_click_accept);
    else chargen_text_load(g_chargen_msg, text_index);
    chargen_deal_cards(sheet_step);
    for (k = 0; k < 9; k++)
        if (g_card_state[k].next_sprite != -1 && g_card_state[k].next_sprite > 10) {
            if (g_card_state[k].next_sprite >= g_face_res_base && g_face_res_base + FACE_COUNT > g_card_state[k].next_sprite) res_get(g_card_state[k].next_sprite, 1);
            else res_get(g_card_state[k].next_sprite, 7);
        }
    if (g_chargen_step < 2) chargen_flip_cards(2, 4);
    else if (g_chargen_step != CHARGEN_STEP_REVIEW) chargen_flip_cards(0, 6);
    else chargen_flip_cards(6, 9);
}

#define g_card_pos ((struct card_pos_view *)g_card_pos)
#define g_card_sprites ((void **)g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void *mem_alloc(int), *res_get(int, int);
extern void gfx_set_draw_page(int), gfx_draw_image_remap(int, int, int, void *, void *), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), cursor_flip_page(int);
extern void gfx_get_block(void *, int, int, int, int), gfx_put_block(void *, int, int, int, int), mem_free(void *);
extern unsigned char g_fade_tables[], g_grey_tables[];

#define DRAW_PAGE_INT (*(int *)&g_draw_page)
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
            if (k == picked || g_card_next[k].sprite == -1) continue;
            if (!g_chargen_step) gfx_draw_image_remap(0, g_card_pos[k].x, g_card_pos[k].y, g_card_sprites[k], g_fade_tables + frame * 256);
            else if (k == 7) gfx_draw_image_remap(0, g_card_pos[k].x, g_card_pos[k].y, g_card_sprite_name, g_fade_tables + frame * 256);
            else if (g_card_next[k].sprite >= g_face_res_base && g_face_res_base + FACE_COUNT > g_card_next[k].sprite) {
                gfx_draw_res_remap(0, g_card_pos[k].x, g_card_pos[k].y, 0x14, 7, g_fade_tables + frame * 256);
                gfx_draw_image_remap(0, g_card_pos[k].x + 0x15, g_card_pos[k].y, res_get(g_card_next[k].sprite, 1), g_grey_tables + frame * 256);
            } else gfx_draw_res_remap(0, g_card_pos[k].x, g_card_pos[k].y, g_card_next[k].sprite, 7, g_fade_tables + frame * 256);
        }
        cursor_flip_page(DRAW_PAGE_INT);
        g_draw_page ^= 1;
    }
    for (frame = 4; frame >= 0; frame--) {
        gfx_set_draw_page(g_draw_page);
        for (k = 0; k < 9; k++) {
            if (k == picked || g_card_next[k].sprite == -1) continue;
            gfx_draw_res_remap(0, g_card_pos[k].x, g_card_pos[k].y, k + RES_CARD_BACK, 7, g_fade_tables + frame * 256);
        }
        if (frame == 0) cursor_flip_page_copy(DRAW_PAGE_INT);
        else cursor_flip_page(DRAW_PAGE_INT);
        g_draw_page ^= 1;
    }
    if (picked == -1) return;
    save_buf[0] = mem_alloc(0x1e80);
    save_buf[1] = mem_alloc(0x1e80);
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
        gfx_put_block(save_buf[DRAW_PAGE_INT], prev_x[DRAW_PAGE_INT], prev_y[DRAW_PAGE_INT], CARD_WIDTH, CARD_HEIGHT);
        prev_x[DRAW_PAGE_INT] = x;
        prev_y[DRAW_PAGE_INT] = y;
        gfx_get_block(save_buf[DRAW_PAGE_INT], x, y, CARD_WIDTH, CARD_HEIGHT);
        if (g_card_next[picked].sprite >= g_face_res_base && g_face_res_base + FACE_COUNT > g_card_next[picked].sprite) {
            gfx_draw_image(0, prev_x[DRAW_PAGE_INT], prev_y[DRAW_PAGE_INT], res_get(0x14, 7));
            gfx_draw_image(0, prev_x[DRAW_PAGE_INT] + 0x15, prev_y[DRAW_PAGE_INT], res_get(g_card_next[picked].sprite, 1));
        } else gfx_draw_image(0, prev_x[DRAW_PAGE_INT], prev_y[DRAW_PAGE_INT], res_get(g_card_next[picked].sprite, 7));
        x = start_x + ((target_x - start_x) * (frame + 1) + 4) / 8;
        y = start_y + ((target_y - start_y) * (frame + 1) + 4) / 8;
        cursor_flip_page(DRAW_PAGE_INT);
        g_draw_page ^= 1;
    }
    mem_free(save_buf[0]);
    mem_free(save_buf[1]);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
    chargen_draw_sheet_panel(sheet_step);
    cursor_flip_page_copy(DRAW_PAGE_INT);
    g_draw_page ^= 1;
}

#undef g_card_pos
#undef g_card_sprites
#undef g_card_sprite_name
#undef gfx_draw_image
#undef DRAW_PAGE_INT
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
#define PARTY_CHARS ((char *)g_chargen_party)
#define PARTY0_FACE (*(signed char *)&g_chargen_party_face)
#define PARTY0_SEX (*(unsigned char *)&g_chargen_party_sex)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void res_sprite_free(void *), gfx_set_draw_page(int);

#define g_chargen_party1_sex (*(unsigned char *)((char *)&g_chargen_party + 603)) /* STANDIN: view, g_chargen_party + 0x25b */
extern unsigned char g_fade_tables[];
#define g_chargen_party1_face (*(signed char *)((char *)&g_chargen_party + 602)) /* STANDIN: view, g_chargen_party + 0x25a */

#define g_chargen_party1_name ((char *)((char *)&g_chargen_party + 584)) /* STANDIN: view, g_chargen_party + MEMBER_SIZE */
extern char g_chargen_text_buf[];

/* Builds the two cards of the member selection screen as sprites (g_member_card_0 / g_member_card_1, drawn in the top left
   corner and grabbed, the screen under them saved and put back): text 0 ("empty") for a member not made yet, else the
   portrait frame with the face and the name. */
void chargen_build_member_cards(void)
{
    void *screen_save;
    if (g_member_card_0) {
        res_sprite_free(g_member_card_0);
        g_member_card_0 = 0;
    }
    if (g_member_card_1) {
        res_sprite_free(g_member_card_1);
        g_member_card_1 = 0;
    }
    gfx_set_draw_page(g_draw_page);
    screen_save = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
    if (!g_chargen_made) {
        chargen_text_load(g_chargen_text_buf, 0);
        chargen_draw_card_label(0, 0, CARD_WIDTH, CARD_HEIGHT, g_chargen_text_buf, 0, g_fade_tables);
    } else {
        gfx_draw_res(0, 0, 0, 0x14, 7);
        gfx_draw_res(0, 0x15, 0, PARTY0_FACE + g_face_res_base + PARTY0_SEX * FACES_PER_SEX, 1);
        text_draw_centred(2, 0, NAME_FIELD_WIDTH, PARTY_CHARS, 0);
    }
    g_member_card_0 = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
    if (!g_chargen_made_1) {
        chargen_text_load(g_chargen_text_buf, 0);
        chargen_draw_card_label(0, 0, CARD_WIDTH, CARD_HEIGHT, g_chargen_text_buf, 0, g_fade_tables);
    } else {
        gfx_draw_res(0, 0, 0, 0x14, 7);
        gfx_draw_res(0, 0x15, 0, g_chargen_party1_face + g_face_res_base + g_chargen_party1_sex * FACES_PER_SEX, 1);
        text_draw_centred(2, 0, NAME_FIELD_WIDTH, g_chargen_party1_name, 0);
    }
    g_member_card_1 = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
    gfx_draw_image(0, 0, 0, screen_save);
    res_sprite_free(screen_save);
}

#undef g_chargen_made
#undef PARTY_CHARS
#undef PARTY0_FACE
#undef PARTY0_SEX
#undef gfx_draw_image
extern int chargen_wait_choice(void);
extern void gfx_set_draw_page(int);
#define PARTY_STATUS ((short *)((char *)&g_chargen_party_flags)) /* STANDIN: the first bytes of the object */
extern int g_chargen_slot; extern unsigned char g_chargen_made[]; 
/* Screen for a member who is already made: shows the sheet with two buttons (cards 2 and 3 with sprites 0x2f and 0x30).
   Button 3 keeps the character; button 4 deletes it (the slot is marked empty, MEMBER_GONE, and the member selection
   screen asks for a new one).  Then the member cards are rebuilt and flipped back. */
void chargen_review_member(void)
{
    int done, choice;
    g_card2_old = g_card2_next;
    g_card3_old = g_card3_next;
    g_card2_next = 0x2f;
    g_card3_next = 0x30;
    chargen_flip_cards(0, 6);
    gfx_set_draw_page(g_draw_page);
    chargen_draw_sheet_panel(6);
    cursor_flip_page_copy_rect(*(int *)&g_draw_page, 0xc8, 0, 0xc8, 0x140);
    g_draw_page ^= 1;
    done = 0;
    do {
        choice = chargen_wait_choice();
        switch (choice) {
        case 4:
            *(short *)((char *)PARTY_STATUS + g_chargen_slot * MEMBER_SIZE) = MEMBER_GONE;
            g_chargen_made[g_chargen_slot] = 0;
            g_caption_bottom = 2;
                /* falls through: the card also closes the screen */
        case 3:
            done = 1;
        }
    } while (!done);
    g_card2_old = g_card2_next;
    g_card3_old = g_card3_next;
    g_card2_next = 1;
    g_card3_next = 1;
    chargen_build_member_cards();
    chargen_flip_cards(0, 6);
}

extern int chargen_wait_choice(void);
extern void res_sprite_free(void *); 
#define g_chargen_party_inv_tail (*(unsigned char (*)[])((char *)&g_chargen_party + 98)) /* STANDIN: view, g_chargen_party + 0x62 */

#define g_chargen_party_runtime0 ((int *)((char *)&g_chargen_party_inv_tail + 169)) /* STANDIN: view, g_chargen_party_inv_tail + 0xa9 */
#define g_chargen_party_runtime1 ((int *)((char *)&g_chargen_party_inv_tail + 173)) /* STANDIN: view, g_chargen_party_inv_tail + 0xad */
extern int g_chargen_slot; extern unsigned char g_chargen_made[], g_chargen_made_1;  extern void *g_member_card_0, *g_member_card_1;
/* First screen: the two cards of the members to create (hit codes 3 and 4 = member slot 0 and 1).  A member who is already
   made is reviewed (chargen_review_member); an empty slot is started: the screen advances to the sex screen and the run-time
   part of the record (the hand cooldowns and the first two words after them) is cleared.  The bottom card (hit 0)
   leaves: g_chargen_slot = -1 ends the main loop.  The bottom caption is text 1 when both members are made, else 2. */
void chargen_step_select_member(void)
{
    int done, k;
    unsigned choice;
    chargen_build_member_cards();
    if (g_chargen_made[0] && g_chargen_made_1) chargen_setup_screen(0, -1, -1, 1, 1, -1, -1, -1, -1, -1, 1, -1, -1);
    else chargen_setup_screen(0, -1, -1, 1, 1, -1, -1, -1, -1, -1, 2, -1, -1);
    done = 0;
    do {
        choice = chargen_wait_choice();
        if (choice > 0) {
            if (choice >= 3 && choice <= 4) {
                k = choice - 3;
                g_chargen_slot = k;
                if (g_chargen_made[k]) chargen_review_member();
                else {
                    chargen_pick_card_anim(-1, -1, -1, -1);
                    ++g_chargen_step;
                    g_chargen_slot = k;
                    k *= MEMBER_SIZE; /* k is now the byte offset of the record */
                    *(int *)((char *)g_chargen_party_runtime0 + k) = 0;
                    *(int *)((char *)g_chargen_party_runtime1 + k) = 0;
                    done = 1;
                }
            }
        } else {
            g_chargen_slot = -1;
            done = 1;
        }
    } while (!done);
    if (g_member_card_0) {
        res_sprite_free(g_member_card_0);
        g_member_card_0 = 0;
    }
    if (g_member_card_1) {
        res_sprite_free(g_member_card_1);
        g_member_card_1 = 0;
    }
}

extern int chargen_wait_choice(void);
#define gfx_get_block ((void (*)(unsigned char *, int, int, int, int))gfx_get_block)
struct res_sprite { short size, n, w; unsigned char hb, flag; unsigned char data[1]; }; /* unused */

extern void gfx_vline(int, int, int, int), gfx_hline(int, int, int, int);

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
                g_chargen_party[g_chargen_slot].sex = choice - 3;
                ++g_chargen_step;
                chargen_pick_card_anim(choice - 1, SHEET_X, SHEET_ROW_SEX, 1);
                done = 1;
            }
        } else {
            /* STANDIN: g_chargen_step is decremented through a plain int view at g_chargen_slot + 4 (a decrement of the volatile object compiles to add -1, not dec) */
            (*(int *)((char *)&g_chargen_slot + 4))--;
            chargen_pick_card_anim(-1, -1, -1, -1);
            done = 1;
        }
    } while (!done);
}

#undef gfx_get_block
extern int chargen_wait_choice(void);
#define gfx_draw_image_remap ((void (*)(int, int, int, int, int))gfx_draw_image_remap)
struct member_bytes { char b[MEMBER_SIZE]; }; /* unused */
extern unsigned char *g_text_font; extern int g_text_colour_map_ptr, g_text_col, g_text_row, g_chargen_slot; 
extern unsigned char *res_get(int, int); extern void gfx_draw_image(int, int, int, int);
 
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
            g_chargen_party[g_chargen_slot].race = choice - 1;
            ++g_chargen_step;
            chargen_pick_card_anim(choice - 1, SHEET_X, SHEET_ROW_RACE, 2);
            done = 1;
        } else {
            /* STANDIN: g_chargen_step is decremented through a plain int view at g_chargen_slot + 4 (a decrement of the volatile object compiles to add -1, not dec) */
            (*(int *)((char *)&g_chargen_slot + 4))--;
            chargen_pick_card_anim(-1, -1, -1, -1);
            done = 1;
        }
    } while (!done);
}

#undef gfx_draw_image_remap
/* Exchanges the two bytes. */
void chargen_swap_bytes(char *first, char *second)
{
    char tmp = *first;
    *first = *second;
    *second = tmp;
}

#define CHARGEN_PARTY ((struct party_member *)g_chargen_party)
#define CUR_MEMBER CHARGEN_PARTY[g_chargen_slot]
/* Puts the classes of the current member into the canonical order of a multi-class character: the class combination is
   identified (COMBO_*, as in chargen_class_combo of m15d90.c) and the two classes are swapped when the order is wrong
   (fighter first in fighter pairs, cleric first with a ranger or cleric, mage first with a thief).  Three classes become
   fighter / mage / thief (with a thief) or fighter / mage / cleric.
   NOTE (original behaviour): a pair that matches no rule leaves `combo` unassigned. */
void chargen_order_classes(void)
{
    signed char combo;
    if (CUR_MEMBER.cls[1] == -1) combo = CUR_MEMBER.cls[0];
    else if (CUR_MEMBER.cls[2] == -1) {
        if (CUR_MEMBER.cls[0] == CLASS_FIGHTER) {
            if (CUR_MEMBER.cls[1] == CLASS_THIEF) combo = COMBO_FIGHTER_THIEF;
            if (CUR_MEMBER.cls[1] == CLASS_CLERIC) combo = COMBO_FIGHTER_CLERIC;
            if (CUR_MEMBER.cls[1] == CLASS_MAGE) combo = COMBO_FIGHTER_MAGE;
        }
        if (CUR_MEMBER.cls[0] == CLASS_THIEF) {
            if (CUR_MEMBER.cls[1] == CLASS_FIGHTER) combo = COMBO_FIGHTER_THIEF;
            if (CUR_MEMBER.cls[1] == CLASS_CLERIC) combo = COMBO_CLERIC_THIEF;
            if (CUR_MEMBER.cls[1] == CLASS_MAGE) combo = COMBO_MAGE_THIEF;
        }
        if (CUR_MEMBER.cls[0] == CLASS_RANGER) combo = COMBO_RANGER_CLERIC;
        if (CUR_MEMBER.cls[0] == CLASS_CLERIC) {
            if (CUR_MEMBER.cls[1] == CLASS_FIGHTER) combo = COMBO_FIGHTER_CLERIC;
            if (CUR_MEMBER.cls[1] == CLASS_THIEF) combo = COMBO_CLERIC_THIEF;
            if (CUR_MEMBER.cls[1] == CLASS_MAGE) combo = COMBO_CLERIC_MAGE;
            if (CUR_MEMBER.cls[1] == CLASS_RANGER) combo = COMBO_RANGER_CLERIC;
        }
        if (CUR_MEMBER.cls[0] == CLASS_MAGE) {
            if (CUR_MEMBER.cls[1] == CLASS_FIGHTER) combo = COMBO_FIGHTER_MAGE;
            if (CUR_MEMBER.cls[1] == CLASS_CLERIC) combo = COMBO_CLERIC_MAGE;
            if (CUR_MEMBER.cls[1] == CLASS_THIEF) combo = COMBO_MAGE_THIEF;
        }
    } else {
        if (CUR_MEMBER.cls[0] == CLASS_THIEF || CUR_MEMBER.cls[1] == CLASS_THIEF || CUR_MEMBER.cls[2] == CLASS_THIEF) combo = COMBO_TRIPLE_THIEF;
        else combo = COMBO_TRIPLE;
    }
    switch (combo) {
    case COMBO_FIGHTER_THIEF: case COMBO_FIGHTER_CLERIC: case COMBO_FIGHTER_MAGE:
        if (CUR_MEMBER.cls[0] != CLASS_FIGHTER) chargen_swap_bytes(&CUR_MEMBER.cls[0], &CUR_MEMBER.cls[1]);
        break;
    case COMBO_CLERIC_THIEF: case COMBO_RANGER_CLERIC: case COMBO_CLERIC_MAGE:
        if (CUR_MEMBER.cls[0] != CLASS_CLERIC) chargen_swap_bytes(&CUR_MEMBER.cls[0], &CUR_MEMBER.cls[1]);
        break;
    case COMBO_MAGE_THIEF:
        if (CUR_MEMBER.cls[0] != CLASS_MAGE) chargen_swap_bytes(&CUR_MEMBER.cls[0], &CUR_MEMBER.cls[1]);
        break;
    case COMBO_TRIPLE_THIEF:
        CUR_MEMBER.cls[0] = CLASS_FIGHTER; CUR_MEMBER.cls[1] = CLASS_MAGE; CUR_MEMBER.cls[2] = CLASS_THIEF;
        break;
    case COMBO_TRIPLE:
        CUR_MEMBER.cls[0] = CLASS_FIGHTER; CUR_MEMBER.cls[1] = CLASS_MAGE; CUR_MEMBER.cls[2] = CLASS_CLERIC;
        break;
    }
}

#undef CHARGEN_PARTY
#undef CUR_MEMBER
void *memset(void *, int, unsigned);

#define g_chargen_party_class1 ((signed char *)((char *)&g_chargen_party + 22)) /* STANDIN: view, g_chargen_party + 0x16 */
extern signed char g_race_class_allowed[], g_race_class2_allowed[];
#define CUR_RACE g_chargen_party[g_chargen_slot].race
#define CUR_CLASS0 g_chargen_party[g_chargen_slot].cls[0]
#define CUR_CLASS1 g_chargen_party[g_chargen_slot].cls[1]
/* Marks in `allowed[0..5]` which classes (CLASS_*) the current member may take in class slot `slot` and returns whether
   there is any.  Slot 0: the classes the race allows (g_race_class_allowed).  Slot 1: the second classes that go with the
   first (g_race_class2_allowed).  Slot 2: only elves (fighter / mage / thief) and half-elves (fighter / mage with
   thief or cleric, thief / cleric ...) can have a third class; it completes the pair already chosen. */
int chargen_allowed_classes(int *allowed, int slot)
{
    int k, any;
    if (slot == 0) {
        for (k = 0; k < 6; k++) allowed[k] = g_race_class_allowed[CUR_RACE * 6 + k];
        any = 0;
        for (k = 0; k < 6; k++)
            if (allowed[k]) any = 1;
    } else if (slot == 1) {
        for (k = 0; k < 6; k++) allowed[k] = g_race_class2_allowed[CUR_RACE * 36 + CUR_CLASS0 * 6 + k];
        any = 0;
        for (k = 0; k < 6; k++)
            if (allowed[k]) any = 1;
        return any;
    } else if (slot == 2) {
        memset(allowed, 0, 0x18);
        any = 0;
        if (CUR_RACE == RACE_ELF) {
            if (CUR_CLASS0 == CLASS_FIGHTER) {
                if (CUR_CLASS1 == CLASS_MAGE) allowed[CLASS_THIEF] = 1;
                if (CUR_CLASS1 == CLASS_THIEF) allowed[CLASS_MAGE] = 1;
            }
            if (CUR_CLASS0 == CLASS_MAGE) {
                if (CUR_CLASS1 == CLASS_FIGHTER) allowed[CLASS_THIEF] = 1;
                if (CUR_CLASS1 == CLASS_THIEF) allowed[CLASS_FIGHTER] = 1;
            }
            if (CUR_CLASS0 == CLASS_THIEF) {
                if (CUR_CLASS1 == CLASS_MAGE) allowed[CLASS_FIGHTER] = 1;
                if (CUR_CLASS1 == CLASS_FIGHTER) allowed[CLASS_MAGE] = 1;
            }
        } else if (CUR_RACE == RACE_HALF_ELF) {
            if (CUR_CLASS0 == CLASS_FIGHTER) {
                if (CUR_CLASS1 == CLASS_MAGE) {
                    allowed[CLASS_THIEF] = 1;
                    allowed[CLASS_CLERIC] = 1;
                }
                if (CUR_CLASS1 == CLASS_THIEF) allowed[CLASS_MAGE] = 1;
                if (CUR_CLASS1 == CLASS_CLERIC) allowed[CLASS_MAGE] = 1;
            }
            if (CUR_CLASS0 == CLASS_MAGE) {
                if (CUR_CLASS1 == CLASS_FIGHTER) {
                    allowed[CLASS_THIEF] = 1;
                    allowed[CLASS_CLERIC] = 1;
                }
                if (CUR_CLASS1 == CLASS_THIEF) allowed[CLASS_FIGHTER] = 1;
                if (CUR_CLASS1 == CLASS_CLERIC) allowed[CLASS_FIGHTER] = 1;
            }
            if (CUR_CLASS0 == CLASS_THIEF) {
                if (CUR_CLASS1 == CLASS_MAGE) allowed[CLASS_FIGHTER] = 1;
                if (CUR_CLASS1 == CLASS_FIGHTER) {
                    allowed[CLASS_MAGE] = 1;
                    allowed[CLASS_CLERIC] = 1;
                }
            }
            if (CUR_CLASS0 == CLASS_CLERIC) {
                if (CUR_CLASS1 == CLASS_MAGE) allowed[CLASS_FIGHTER] = 1;
                if (CUR_CLASS1 == CLASS_FIGHTER) allowed[CLASS_MAGE] = 1;
            }
        }
        for (k = 0; k < 6; k++)
            if (allowed[k]) any = 1;
    }
    return any;
}

#undef CUR_RACE
#undef CUR_CLASS0
#undef CUR_CLASS1
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern struct card_pos_entry g_card_pos[];
extern struct card_slot g_card_state[];

#define DRAW_PAGE_INT (*(int *)&g_draw_page)
extern void gfx_set_draw_page(int), gfx_get_block(void *, int, int, int, int), gfx_put_block(void *, int, int, int, int), cursor_flip_page(int), mem_free(void *);
extern void *mem_alloc(int), *res_get(int, int);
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
    save_buf[0] = mem_alloc(0x1e80);
    save_buf[1] = mem_alloc(0x1e80);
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
        gfx_put_block(save_buf[DRAW_PAGE_INT], prev_x[DRAW_PAGE_INT], prev_y[DRAW_PAGE_INT], CARD_WIDTH, CARD_HEIGHT);
        prev_x[DRAW_PAGE_INT] = x;
        prev_y[DRAW_PAGE_INT] = y;
        gfx_get_block(save_buf[DRAW_PAGE_INT], x, y, CARD_WIDTH, CARD_HEIGHT);
        gfx_draw_image(0, prev_x[DRAW_PAGE_INT], prev_y[DRAW_PAGE_INT], res_get(g_card_state[card].next_sprite, 7));
        y += step_y;
        x += step_x;
        cursor_flip_page(DRAW_PAGE_INT);
        g_draw_page ^= 1;
    }
    mem_free(save_buf[0]);
    mem_free(save_buf[1]);
}

#undef gfx_draw_image
#undef DRAW_PAGE_INT
extern int chargen_wait_choice(void);
#define g_card_state ((struct card_slot_view *)g_card_state)
#define CLASS0_BYTES ((unsigned char *)g_chargen_party_class0)
struct card_slot_view { int old_sprite, next_sprite; };

extern void gfx_set_draw_page(int);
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
    screen_shown = result;
    for (i = 0; i < 3; i++) CLASS0_BYTES[g_chargen_slot * MEMBER_SIZE + i] = CLASS_NONE;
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
                        g_card_state[j].old_sprite = g_card_state[j].next_sprite;
                        g_card_state[j].next_sprite = class_sprite[j];
                    } else {
                        g_card_state[j].next_sprite = class_sprite[j];
                        g_card_state[j].old_sprite = class_sprite[j];
                    }
                } else {
                    g_card_state[j].old_sprite = g_card_state[j].next_sprite;
                    g_card_state[j].next_sprite = CARD_BLANK;
                }
            }
            gfx_set_draw_page(g_draw_page);
            gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
            chargen_draw_sheet_panel(3);
            g_caption_bottom = 0xb;
            g_caption_second = 3;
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
                    CLASS0_BYTES[g_chargen_slot * MEMBER_SIZE + slot] = choice - 1;
                    result = 1;
                    pick_state = result;
                }
            } else if (choice == HIT_ACCEPT && slot) {
                result = 1;
                pick_state = 2;
            } else if (choice == 0) {
                if (slot) {
                    for (i = 0; i < 3; i++) CLASS0_BYTES[g_chargen_slot * MEMBER_SIZE + i] = CLASS_NONE;
                    slot = -1;
                } else result = -1;
                pick_state = 1;
            }
        } while (!pick_state);
        pick_state--;
    }
    if (choice && choice != HIT_ACCEPT) chargen_pick_card_anim(choice - 1, SHEET_X, SHEET_ROW_CLASS, 3);
    else chargen_pick_card_anim(-1, -1, -1, -1);
    g_chargen_step += result;
    if (result == 1) chargen_order_classes();
}

#undef g_card_state
#undef CLASS0_BYTES
#define CLASS0_BYTES ((unsigned char *)g_chargen_party_class0)
#define CLASS1_BYTES ((unsigned char *)g_chargen_party_class1)
#define g_chargen_party_class2 ((unsigned char *)((char *)&g_chargen_party + 23)) /* STANDIN: view, g_chargen_party + 0x17 */
void *memset(void *, int, unsigned); extern int g_chargen_slot; 
/* Marks in `allowed[0..5]` which alignments (ALIGN_*) the current member may take: a paladin only lawful good; a thief
   (in any class slot) is never lawful good; a ranger is always good (the neutral alignments ALIGN_LN, ALIGN_TN, ALIGN_CN
   are removed). */
void chargen_allowed_alignments(int *allowed)
{
    int k;
    for (k = 0; k < 6; k++) allowed[k] = 1;
    if (CLASS0_BYTES[g_chargen_slot * MEMBER_SIZE] == CLASS_PALADIN) {
        memset(allowed, 0, 0x18);
        allowed[ALIGN_LG] = 1;
        return;
    }
    if (CLASS0_BYTES[g_chargen_slot * MEMBER_SIZE] == CLASS_THIEF || CLASS1_BYTES[g_chargen_slot * MEMBER_SIZE] == CLASS_THIEF || g_chargen_party[g_chargen_slot].cls[2] == CLASS_THIEF) allowed[ALIGN_LG] = 0;
    if (CLASS0_BYTES[g_chargen_slot * MEMBER_SIZE] == CLASS_RANGER || CLASS1_BYTES[g_chargen_slot * MEMBER_SIZE] == CLASS_RANGER) {
        allowed[ALIGN_LN] = 0;
        allowed[ALIGN_TN] = 0;
        allowed[ALIGN_CN] = 0;
    }
}

#undef CLASS0_BYTES
#undef CLASS1_BYTES
extern int chargen_wait_choice(void);

 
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
                g_chargen_party[g_chargen_slot].alignment = choice - 1;
                ++g_chargen_step;
                chargen_pick_card_anim(choice - 1, SHEET_X, SHEET_ROW_ALIGNMENT, 4);
                done = 1;
            }
        } else {
            /* STANDIN: g_chargen_step is decremented through a plain int view at g_chargen_slot + 4 (a decrement of the volatile object compiles to add -1, not dec) */
            (*(int *)((char *)&g_chargen_slot + 4))--;
            chargen_pick_card_anim(-1, -1, -1, -1);
            done = 1;
        }
    } while (!done);
}

#define g_card_state ((struct card_slot_view *)g_card_state)
#define DRAW_PAGE_INT (*(int *)&g_draw_page)
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
struct card_pos_hit_view { int x, y; };
extern int g_chargen_slot, g_face_res_base; extern short g_cursor_drawn_x, g_cursor_drawn_y;
extern unsigned char g_chargen_made[], g_grey_tables[];   

extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);

/* Portrait screen: six portraits of the member's sex per page, three pages (PORTRAITS_OFFERED); the portrait the other
   member already uses (same sex) and portrait 17 are blanked.  The portrait under the mouse cursor is shown in colour,
   the others in grey.  A click on a portrait stores it (`page + card`) and advances; the accept card
   turns the page; the bottom card steps back. */
void chargen_step_portrait(void)
{
    int page; int x; int y; int hit; int sex; int prev; int state; char offered[6]; int first; int k;
    first = 1;
    page = 0;
    state = 0;
    sex = g_chargen_party[g_chargen_slot].sex;
    while (!state) {
        gfx_set_draw_page(DRAW_PAGE_INT);
        if (!first) for (k = 0; k < 6; k++) g_card_state[k].old_sprite = g_card_state[k].next_sprite;
        for (k = 0; k < 6; k++) {
            if (g_chargen_party_sex[(g_chargen_slot ^ 1) * MEMBER_SIZE] == sex && g_chargen_made[g_chargen_slot ^ 1] && g_chargen_party_face[(g_chargen_slot ^ 1) * MEMBER_SIZE] == page + k) {
                g_card_state[k].next_sprite = CARD_BLANK;
                offered[k] = 0;
            } else if (page + k == 0x11) {
                g_card_state[k].next_sprite = CARD_BLANK;
                offered[k] = 0;
            } else {
                g_card_state[k].next_sprite = sex * FACES_PER_SEX + g_face_res_base + k + page;
                offered[k] = 1;
            }
        }
        if (first) {
            chargen_setup_screen(4, g_card_state[0].next_sprite, g_card_state[1].next_sprite, g_card_state[2].next_sprite, g_card_state[3].next_sprite, g_card_state[4].next_sprite, g_card_state[5].next_sprite, -1, -1, -1, 0xd, 4, 0x2a);
            first = 0;
        } else chargen_flip_cards(0, 6);
        while (cursor_poll_buttons()) ;
        state = 0;
        for (;;) {
            prev = -1;
            while (!cursor_poll_buttons()) {
                x = g_cursor_drawn_x; y = g_cursor_drawn_y; hit = chargen_hit_test(x, y);
                if (prev == hit) continue;
                gfx_set_draw_page(DRAW_PAGE_INT);
                if (prev > 0 && prev != HIT_ACCEPT && offered[prev - 1]) {
                    gfx_draw_res(0, g_card_pos_by_hit[prev].x, g_card_pos_by_hit[prev].y, 0x14, 7);
                    gfx_draw_res_remap(0, g_card_pos_by_hit[prev].x + 0x15, g_card_pos_by_hit[prev].y, sex * FACES_PER_SEX + g_face_res_base + prev - 1 + page, 1, g_grey_tables);
                    cursor_copy_rect(DRAW_PAGE_INT, g_card_pos_by_hit[prev].x + 0x15, g_card_pos_by_hit[prev].y, 0x50, 0x30);
                }
                if (hit > 0 && hit != HIT_ACCEPT && offered[hit - 1]) {
                    gfx_draw_res(0, g_card_pos_by_hit[hit].x, g_card_pos_by_hit[hit].y, 0x14, 7);
                    gfx_draw_res(0, g_card_pos_by_hit[hit].x + 0x15, g_card_pos_by_hit[hit].y, sex * FACES_PER_SEX + g_face_res_base + hit - 1 + page, 1);
                    cursor_copy_rect(DRAW_PAGE_INT, g_card_pos_by_hit[hit].x + 0x15, g_card_pos_by_hit[hit].y, 0x50, 0x30);
                }
                prev = hit;
            }
            x = g_cursor_drawn_x; y = g_cursor_drawn_y; hit = chargen_hit_test(x, y);
            if (hit < 0) continue;
            if (hit != 0 && hit != HIT_ACCEPT) {
                if (offered[hit - 1]) {
                    g_chargen_party[g_chargen_slot].face = page + (hit - 1);
                    chargen_pick_card_anim(hit - 1, SHEET_X, SHEET_ROW_PORTRAIT, 5);
                    state = 2;
                    ++g_chargen_step;
                }
            } else if (hit == HIT_ACCEPT) {
                page = (page + PORTRAITS_PER_PAGE) % PORTRAITS_OFFERED;
                state = 1;
            } else if (hit == 0) {
                /* STANDIN: g_chargen_step is decremented through a plain int view at g_chargen_slot + 4 (a decrement of the volatile object compiles to add -1, not dec) */
                (*(int *)((char *)&g_chargen_slot + 4))--;
                chargen_pick_card_anim(-1, -1, -1, -1);
                state = 2;
            }
            if (state) break;
        }
        state--;
    }
}

#undef g_card_state
#undef DRAW_PAGE_INT
#undef gfx_set_draw_page
#define PARTY_CHARS ((char *)g_chargen_party)
void *memset(void *, int, unsigned);
extern unsigned pf_ticks(void); extern void text_set_pos(int, int), gfx_set_draw_page(int), pf_video_fill_rect(int, int, int, int, int), cursor_flip_page_copy_rect(int, int, int, int, int), cursor_flip_page(int), text_draw_centred(int, int, int, char *, int);
extern int pf_key_get(void), text_width(char *, int), text_char_width(int, int);

/* Lets the player type the name of the current member into the name field at (x, 0x88): up to `max_chars` characters
   (letters in capitals, digits, space), Backspace deletes, Enter ends.  The name must fit NAME_FIELD_WIDTH pixels.  An
   underscore cursor blinks every nine timer ticks; both pages are kept up to date. */
void chargen_edit_name(int x, int max_chars) {
    int blink_on;
    int key_or_col, length;
    unsigned blink_deadline;
    int text_w;
    blink_on = 1;
    pf_ticks();
    key_or_col = 0;
    length = 0;
    memset(PARTY_CHARS + g_chargen_slot * MEMBER_SIZE, 0, 0x10);
    PARTY_CHARS[g_chargen_slot * MEMBER_SIZE] = 0; /* STANDIN: redundant store after the memset */
    text_set_pos(x, 0xa0);
    while (key_or_col != 0xd) {
        gfx_set_draw_page(g_draw_page);
        key_or_col = text_get_col(); /* the cursor column; key_or_col holds the key code again after pf_key_get */
        pf_video_fill_rect(x, key_or_col, 10, 1, 0);
        blink_deadline = pf_ticks() + 9;
        cursor_flip_page_copy_rect(*(int *)&g_draw_page, x, 0x88, 10, 0x30);
    top:
        g_draw_page ^= 1;
    poll:
        if (pf_key_peek()) goto got;
        if (blink_deadline >= pf_ticks()) goto poll;
        blink_deadline = pf_ticks() + 9;
        *(char *)&blink_on ^= 1; /* STANDIN: byte-wise toggle of the int flag */
        gfx_set_draw_page(g_draw_page);
        if (blink_on) pf_video_fill_rect(x, key_or_col, 10, 1, 0); else pf_video_fill_rect(x, key_or_col, 10, 1, 0x5f);
        cursor_flip_page(*(int *)&g_draw_page);
        goto top;
    got:
        gfx_set_draw_page(g_draw_page);
        blink_on = 0;
        pf_video_fill_rect(x, key_or_col, 10, 1, 0x5f);
        key_or_col = pf_key_get();
        if (key_or_col == 8) {
            if (length) {
                pf_video_fill_rect(x, 0x88, 10, 0x30, 0x5f);
                PARTY_CHARS[--length + g_chargen_slot * MEMBER_SIZE] = 0;
            }
        } else if ((key_or_col >= 'A' && key_or_col <= 'Z' || key_or_col == ' ' || key_or_col >= '0' && key_or_col <= '9') && length < max_chars) {
            text_w = text_width(PARTY_CHARS + g_chargen_slot * MEMBER_SIZE, 0);
            if (text_char_width((signed char)key_or_col, 0) + text_w < NAME_FIELD_WIDTH) { PARTY_CHARS[length + g_chargen_slot * MEMBER_SIZE] = key_or_col; length++; }
        }
        pf_video_fill_rect(x, 0x88, 10, 0x30, 0x5f);
        text_draw_centred(x, 0x88, NAME_FIELD_WIDTH, PARTY_CHARS + g_chargen_slot * MEMBER_SIZE, 0);
    }
}

#undef PARTY_CHARS
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define PARTY_CHARS ((char *)g_chargen_party)
extern void gfx_set_draw_page(int), gfx_draw_res(int, int, int, int, int), cursor_flip_page(int), res_sprite_free(void *), text_draw_centred(int, int, int, char *, int); extern void *gfx_grab_sprite(int, int, int, int, int);   extern int g_chargen_slot; 
/* Name screen (card 7 is the name field): edits the name of the current member, then keeps the result as the sprite of
   card 7 (g_card_sprite_name, replacing the old one) so the member cards show it. */
void chargen_enter_name(void)
{
    chargen_setup_screen(6, -1, -1, -1, -1, -1, -1, -1, 0x14, -1, -1, -1, 0x2e);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, 0x5b, 0x88, 0x14, 7);
    cursor_flip_page(*(int *)&g_draw_page);
    g_draw_page ^= 1;
    chargen_edit_name(0x93, NAME_MAX_CHARS);
    if (g_card_sprite_name) res_sprite_free(g_card_sprite_name);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, 0x5b, 0x88, 0x14, 7);
    text_draw_centred(0x93, 0x88, NAME_FIELD_WIDTH, PARTY_CHARS + g_chargen_slot * MEMBER_SIZE, 0);
    g_card_sprite_name = gfx_grab_sprite(0x5b, 0x88, CARD_WIDTH, CARD_HEIGHT, 0xff);
    g_card7_old = 0;
    g_card7_next = 1;
    chargen_pick_card_anim(-1, -1, -1, -1);
}

#undef g_card_sprite_name
#undef PARTY_CHARS
extern int chargen_wait_choice(void);
 
extern int g_chargen_slot; extern unsigned char g_chargen_made[]; 
/* "Keep this character?" dialog (cards 2 and 3 with sprites 0x2f and 0x30, text 0x2d).  Button 3 keeps the character:
   the name is asked for (chargen_enter_name), the member is marked made and its status cleared.  Button 4 discards it: the
   member is marked not made and gone (MEMBER_GONE).  The screen step is zeroed while waiting so that the hit test uses
   the cards 0..5; the step is advanced for the setup and set back by the statement the original compiled as dec. */
void chargen_keep_or_delete(void)
{
    int done, saved_step, choice;
    ++g_chargen_step;
    chargen_setup_screen(6, -1, -1, 0x2f, 0x30, -1, -1, -1, -1, -1, -1, -1, 0x2d);
    done = 0;
    /* STANDIN: g_chargen_step is decremented through a plain int view at g_chargen_slot + 4 (a decrement of the volatile object compiles to add -1, not dec) */
    (*(int *)((char *)&g_chargen_slot + 4))--;
    do {
        saved_step = g_chargen_step;
        g_chargen_step = 0;
        choice = chargen_wait_choice();
        g_chargen_step = saved_step;
        switch (choice) {
        case 3:
            chargen_pick_card_anim(-1, -1, -1, -1);
            chargen_enter_name();
            g_chargen_made[g_chargen_slot] = 1;
            *(short *)((char *)PARTY_STATUS + g_chargen_slot * MEMBER_SIZE) = 0;
            done = 1;
            break;
        case 4:
            chargen_pick_card_anim(-1, -1, -1, -1);
            g_chargen_made[g_chargen_slot] = 0;
            g_chargen_party[g_chargen_slot].status |= MEMBER_GONE;
            done = 1;
            break;
        }
    } while (!done);
}

#define CLASS2_BYTES ((signed char *)g_chargen_party_class2)
#define g_chargen_party_level2 (*(char (*)[])((char *)&g_chargen_party + 36)) /* STANDIN: view, g_chargen_party + 0x24 */

#define g_chargen_party_level0 ((unsigned short *)((char *)&g_chargen_party + 32)) /* STANDIN: view, g_chargen_party + 0x20 */
extern int g_chargen_slot;   extern unsigned short g_class_xp_table[];
#define SLOT_OFFSET (g_chargen_slot * MEMBER_SIZE)
/* Gives the current member STARTING_XP experience points, shared equally between its one to three classes, and sets the
   level of each class to the number of thresholds of g_class_xp_table (thousands of points, 20 per class) the share has
   reached: the party starts at an experience level well above 1. */
void chargen_set_start_levels(void)
{
    int class_count, k, level;
    class_count = 1;
    if (g_chargen_party[g_chargen_slot].cls[1] != -1) class_count = 2;
    if (CLASS2_BYTES[SLOT_OFFSET] != -1) class_count++;
    for (k = 0; k < class_count; k++) {
        g_chargen_party[g_chargen_slot].xp[k] = STARTING_XP / class_count;
        for (level = 0; level < CLASS_LEVEL_COUNT; level++) if ((unsigned)g_chargen_party[g_chargen_slot].xp[k] / XP_TABLE_UNIT < *(unsigned short *)((char *)g_class_xp_table + g_chargen_party[g_chargen_slot].cls[k] * 40 + level * 2)) break;
        *(unsigned short *)((char *)g_chargen_party_level0 + k * 2 + SLOT_OFFSET) = level;
    }
}

#undef CLASS2_BYTES
#undef SLOT_OFFSET
#define g_chargen_party_age ((char *)((char *)&g_chargen_party + 24)) /* STANDIN: view, g_chargen_party + 0x18 */
 extern int g_chargen_slot; extern unsigned char g_age_base[], g_age_dice_count[], g_age_dice_sides[]; 
/* Rolls the starting age of the current member: age = base + dice, from the 3-byte record of the race in the age tables
   (g_age_base, g_age_dice_count, g_age_dice_sides are interleaved: base age, number of dice, sides). */
void chargen_roll_age(void)
{ /* STANDIN: the age is stored first and then increased in a second statement (reproduces the original code) */
    int record_offset = g_chargen_slot * MEMBER_SIZE, age_row = g_chargen_party_race[record_offset] * 3;
    *(unsigned short *)(g_chargen_party_age + record_offset) = g_age_base[age_row];
    *(unsigned short *)(g_chargen_party_age + record_offset) += dice_roll(g_age_dice_count[age_row], g_age_dice_sides[age_row], 0, 0);
}

#define CLASS0_BYTES ((unsigned char *)g_chargen_party_class0)
#define CLASS1_BYTES ((unsigned char *)g_chargen_party_class1)
#define g_chargen_party_str (*(unsigned char (*)[])((char *)&g_chargen_party + 50)) /* STANDIN: view, g_chargen_party + 0x32 */
#define g_chargen_party_str_pct (*(unsigned char (*)[])((char *)&g_chargen_party + 62)) /* STANDIN: view, g_chargen_party + 0x3e */
void *memset(void *, int, unsigned);  extern int g_chargen_slot;
/* Rolls the six ability scores of the current member (3d6 + 3 each, strength, dexterity, constitution, intelligence, wisdom,
   charisma), stored as the rolled score of ability[][].  A strength of 18 or more rolls the exceptional strength
   percentile (d100) for fighters, paladins and rangers (in any of the first two class slots, or fighter as third class)
   unless the member is a halfling.  Both columns of ability[][] are cleared first. */
void chargen_roll_abilities(void)
{
    int k;
    memset(&g_chargen_party[g_chargen_slot].ability[ABIL_STR][AB_ROLLED], 0, 14);
    for (k = 0; k < 6; k++) g_chargen_party_str[g_chargen_slot * MEMBER_SIZE + k * 2] = dice_roll(3, 6, 0, 0) + 3;
    if (g_chargen_party[g_chargen_slot].ability[ABIL_STR][AB_ROLLED] >= 0x12 && g_chargen_party[g_chargen_slot].race != RACE_HALFLING && (CLASS0_BYTES[g_chargen_slot * MEMBER_SIZE] == CLASS_PALADIN || CLASS0_BYTES[g_chargen_slot * MEMBER_SIZE] == CLASS_RANGER || CLASS0_BYTES[g_chargen_slot * MEMBER_SIZE] == CLASS_FIGHTER || CLASS1_BYTES[g_chargen_slot * MEMBER_SIZE] == CLASS_FIGHTER || g_chargen_party[g_chargen_slot].cls[2] == CLASS_FIGHTER)) g_chargen_party[g_chargen_slot].ability[ABIL_STR_PCT][AB_ROLLED] = dice_roll(1, 100, 0, 0);
}

#undef CLASS0_BYTES
#undef CLASS1_BYTES
#define CON_HP_TABLE ((int (*)[19])&g_chargen_buttons)
#define CLASS2_BYTES ((signed char *)g_chargen_party_class2)
#define LEVEL0_BYTES ((short *)g_chargen_party_level0)
/* Applies the racial limits and class minimums to the current member after a roll or an edit, then limits the hit points.
   Every ability is clamped to the race's minimum and maximum (g_race_ability_min_max / g_race_ability_max, pairs per
   ability) plus the racial adjustment (g_race_ability_adjust); strength 18 gets at least 18/01; the exceptional strength
   percentile only stays for fighter-type members (paladin, ranger, fighter) with strength 18 and is capped at 100; abilities
   below the minimum of one of the member's classes (g_class_ability_min) are raised to it.  Hit points: g_hp_max is the
   most the member could have (the hit die times the level for every class, averaged over the classes, plus the constitution
   bonus per level), g_hp_min the least (the lowest class level plus the same bonus); hp_max is brought into that range and
   the armour class base is reset to 10. */

#define g_chargen_party_ac_base ((unsigned char *)((char *)&g_chargen_party + 27)) /* STANDIN: view, g_chargen_party + 0x1b */

extern unsigned char g_race_ability_min_max[], g_race_ability_max[], g_class_ability_min[];
extern signed char g_race_ability_adjust[], g_class_hit_die[];
#define g_chargen_party_maxhp ((short *)((char *)&g_chargen_party + 30)) /* STANDIN: view, g_chargen_party + 0x1e */

void chargen_apply_limits(void)
{
    short hp_min_copy;      /* STANDIN: temp of the 16-bit copy below; its declaration order matters for the compiler */
    int k, class_count, con, max_level, race;
    unsigned char min_score_copy; /* STANDIN: temp of the byte copy below; declaration order matters */
    int j;
    short hp_max_copy;      /* STANDIN: temp of the 16-bit copy below; declaration order matters */
    int cls;
    race = g_chargen_party[g_chargen_slot].race;
    for (k = 0; k < 6; k++) {
        if (g_chargen_party_str[g_chargen_slot * MEMBER_SIZE + k * 2] < g_race_ability_min_max[race * 12 + k * 2] + g_race_ability_adjust[race * 6 + k])
            g_chargen_party_str[g_chargen_slot * MEMBER_SIZE + k * 2] = g_race_ability_min_max[race * 12 + k * 2] + g_race_ability_adjust[race * 6 + k];
        if (g_chargen_party_str[g_chargen_slot * MEMBER_SIZE + k * 2] > g_race_ability_max[race * 12 + k * 2] + g_race_ability_adjust[race * 6 + k])
            g_chargen_party_str[g_chargen_slot * MEMBER_SIZE + k * 2] = g_race_ability_max[race * 12 + k * 2] + g_race_ability_adjust[race * 6 + k];
    }
    if (g_chargen_party[g_chargen_slot].ability[ABIL_STR][AB_ROLLED] == 18 && g_chargen_party[g_chargen_slot].ability[ABIL_STR_PCT][AB_ROLLED] == 0)
        g_chargen_party[g_chargen_slot].ability[ABIL_STR_PCT][AB_ROLLED]++;
    if (g_chargen_party[g_chargen_slot].ability[ABIL_STR][AB_ROLLED] < 18 || !(g_chargen_party[g_chargen_slot].cls[0] == CLASS_PALADIN || g_chargen_party[g_chargen_slot].cls[0] == CLASS_RANGER
        || g_chargen_party[g_chargen_slot].cls[1] == CLASS_RANGER || CLASS2_BYTES[g_chargen_slot * MEMBER_SIZE] == CLASS_RANGER || g_chargen_party[g_chargen_slot].cls[0] == CLASS_FIGHTER
        || g_chargen_party[g_chargen_slot].cls[1] == CLASS_FIGHTER || CLASS2_BYTES[g_chargen_slot * MEMBER_SIZE] == CLASS_FIGHTER))
        g_chargen_party[g_chargen_slot].ability[ABIL_STR_PCT][AB_ROLLED] = 0;
    for (k = 0; k < 6; k++)
        for (j = 0; j < 3; j++)
            if (g_chargen_party[g_chargen_slot].cls[j] != -1 && g_chargen_party_str[g_chargen_slot * MEMBER_SIZE + k * 2] < g_class_ability_min[k * 15 + g_chargen_party[g_chargen_slot].cls[j]])
                { min_score_copy = g_class_ability_min[k * 15 + g_chargen_party[g_chargen_slot].cls[j]]; g_chargen_party_str[g_chargen_slot * MEMBER_SIZE + k * 2] = min_score_copy; } /* STANDIN: byte copy through a named temp, to reproduce the original code generation */
    class_count = 1;
    if (g_chargen_party[g_chargen_slot].cls[1] != -1) class_count = 2;
    if (CLASS2_BYTES[g_chargen_slot * MEMBER_SIZE] != -1) class_count++;
    g_hp_max = 0;
    g_hp_min = 99;
    for (k = 0; k < class_count; k++) {
        int class_id, die, hp_sum;
        class_id = g_chargen_party[g_chargen_slot].cls[k];
        hp_sum = 0;
        for (j = 0; j < *(short *)((char *)LEVEL0_BYTES + g_chargen_slot * MEMBER_SIZE + k * 2); j++) {
            die = g_class_hit_die[class_id];
            if (die < 1) die = 1;
            hp_sum += die;
        }
        g_hp_max += hp_sum;
        if (*(short *)((char *)LEVEL0_BYTES + g_chargen_slot * MEMBER_SIZE + k * 2) < g_hp_min)
            g_hp_min = *(short *)((char *)LEVEL0_BYTES + g_chargen_slot * MEMBER_SIZE + k * 2);
    }
    max_level = 0;
    for (k = 0; k < class_count; k++)
        if (*(short *)((char *)LEVEL0_BYTES + g_chargen_slot * MEMBER_SIZE + k * 2) > max_level)
            max_level = *(short *)((char *)LEVEL0_BYTES + g_chargen_slot * MEMBER_SIZE + k * 2);
    cls = g_chargen_party[g_chargen_slot].cls[0];
    if (g_chargen_party[g_chargen_slot].cls[1] == CLASS_RANGER) cls = 2;
    g_hp_max /= class_count;
    con = g_chargen_party[g_chargen_slot].ability[ABIL_CON][AB_ROLLED];
    race = cls / 3; /* race is reused: the row of the constitution table (warriors / others), then the hit point bonus per level */
    race = CON_HP_TABLE[race][con];
    if (race < 0) race = 0;
    g_hp_max += race * max_level;
    g_hp_min += race * max_level;
    g_chargen_party[g_chargen_slot].ac_base = 10;
    if (g_hp_max < g_hp_min) g_hp_max = g_hp_min;
    if (g_chargen_party[g_chargen_slot].hp_max < g_hp_min)
        { hp_min_copy = g_hp_min; g_chargen_party[g_chargen_slot].hp_max = hp_min_copy; } /* STANDIN: 16-bit copy through a named temp, to reproduce the original code generation */
    if (g_chargen_party[g_chargen_slot].hp_max > g_hp_max)
        { hp_max_copy = g_hp_max; g_chargen_party[g_chargen_slot].hp_max = hp_max_copy; } /* STANDIN: 16-bit copy through a named temp, to reproduce the original code generation */
    if (g_chargen_party[g_chargen_slot].hp_max == 0)
        g_chargen_party[g_chargen_slot].hp_max = 1;
    if (g_chargen_party[g_chargen_slot].ability[ABIL_STR_PCT][AB_ROLLED] > 100) g_chargen_party[g_chargen_slot].ability[ABIL_STR_PCT][AB_ROLLED] = 100;
}

#undef CON_HP_TABLE
#undef CLASS2_BYTES
#undef LEVEL0_BYTES
#define CON_HP_TABLE ((int (*)[19])&g_chargen_buttons)
#define CLASS2_BYTES ((signed char *)g_chargen_party_class2)
#define LEVEL0_BYTES ((short *)g_chargen_party_level0)

extern signed char g_class_hit_die[];

/* Rolls the hit points of the current member: for every class one die of the class hit die per level
   (g_class_hit_die), averaged over the classes, plus the constitution bonus of CON_HP_TABLE (row 0 for fighter, paladin,
   ranger as last class, row 1 for the others) which is indexed by the constitution score. */
void chargen_roll_hit_points(void)
{
    int class_count, hp_sum, cls;
    int k;
    class_count = 1;
    if (g_chargen_party[g_chargen_slot].cls[1] != -1) class_count = 2;
    if (CLASS2_BYTES[g_chargen_slot * MEMBER_SIZE] != -1) class_count++;
    hp_sum = 0;
    for (k = 0; k < class_count; k++) {
        cls = g_chargen_party[g_chargen_slot].cls[k];
        hp_sum += dice_roll(*(short *)((char *)LEVEL0_BYTES + g_chargen_slot * MEMBER_SIZE + k * 2), g_class_hit_die[cls], 0, 0);
    }
    hp_sum /= class_count;
    /* NOTE (original behaviour): the constitution bonus is added once, not per level (chargen_apply_limits uses it per level) */
    hp_sum += CON_HP_TABLE[cls / 3][g_chargen_party[g_chargen_slot].ability[ABIL_CON][AB_ROLLED]];
    g_chargen_party[g_chargen_slot].hp_max = hp_sum;
}

#undef CON_HP_TABLE
#undef CLASS2_BYTES
#undef LEVEL0_BYTES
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

#define CLASS2_BYTES ((signed char *)g_chargen_party_class2)
#define AC_BASE_BYTES ((signed char *)g_chargen_party_ac_base)
#define MAXHP_BYTES ((char *)g_chargen_party_maxhp)
#define LEVEL0_BYTES ((char *)g_chargen_party_level0)
extern void text_set_colour(void *), text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);

int sprintf(char *, const char *, ...);
char *strcpy(char *, const char *), *strcat(char *, const char *);

extern char g_chargen_text_buf[], g_text_colour_map[];
#define g_text_colour_map_hi (*(unsigned char *)((char *)&g_text_colour_map_hi)) /* STANDIN: the first bytes of the object */

extern signed char g_dex_ac_adjust[];
#define g_chargen_party_level1 ((char *)((char *)&g_chargen_party + 34)) /* STANDIN: view, g_chargen_party + 0x22 */

#define SHORT_AT(a) (*(short *)(a + SLOT_OFFSET))

#define SLOT_OFFSET (g_chargen_slot * MEMBER_SIZE)
/* Draws the stat panel of the current member at the first coordinate `y` and second coordinate `x` of the screen (the lines of
   text advance along the first coordinate, 10 pixels each): the six ability scores (strength with the exceptional
   percentile as "18/xx"), age, armour class (base plus dexterity adjustment), the level of each class ("a/b/c") and the
   maximum hit points.  The line selected in g_stat_selected (0..5, 10 = hit points) is drawn highlighted. */
void chargen_draw_stat_panel(int y, int x)
{
    int k, record_offset, ability_offset;
    gfx_draw_res(0, y, x, 0x14, 7);
    y += 4;
    for (k = 0; k < 6; k++, y += 10) {
        if (k == g_stat_selected) {
            g_text_colour_map_hi = 0x5a;
            text_set_colour(g_text_colour_map);
        }
        chargen_text_load(g_chargen_text_buf, k + TEXT_STAT_LABEL);
        text_draw_at(y, x + 1, g_chargen_text_buf, 0);
        record_offset = g_chargen_slot * MEMBER_SIZE;
        ability_offset = k * 2 + record_offset;
        /* STANDIN: three branches, the plain "%02d" form first and last: the compiler merges the two equal calls into the original's
           two blocks, and the format strings are created in the order the original has them */
        if (k) sprintf(g_chargen_text_buf, "%02d", g_chargen_party_str[ability_offset]);
        else if (g_chargen_party_str_pct[record_offset]) sprintf(g_chargen_text_buf, "%02d/%02d", g_chargen_party_str[ability_offset], g_chargen_party_str_pct[record_offset] % 100);
        else sprintf(g_chargen_text_buf, "%02d", g_chargen_party_str[ability_offset]);
        text_draw_right(y, x + 0x2f, g_chargen_text_buf, 0);
        if (k == g_stat_selected) {
            g_text_colour_map_hi = 8;
            text_set_colour(0);
        }
    }
    y += 10;
    chargen_text_load(g_chargen_text_buf, k + TEXT_STAT_LABEL);
    text_draw_at(y, x + 1, g_chargen_text_buf, 0);
    text_draw_right(y, x + 0x2f, str_int_to_dec(SHORT_AT(g_chargen_party_age)), 0);
    y += 10;
    chargen_text_load(g_chargen_text_buf, ++k + TEXT_STAT_LABEL);
    text_draw_at(y, x + 1, g_chargen_text_buf, 0);
    text_draw_right(y, x + 0x2f, str_int_to_dec(AC_BASE_BYTES[SLOT_OFFSET] + g_dex_ac_adjust[g_chargen_party[g_chargen_slot].ability[ABIL_DEX][AB_ROLLED]]), 0);
    y += 10;
    chargen_text_load(g_chargen_text_buf, ++k + TEXT_STAT_LABEL);
    k++;
    if (g_chargen_party[g_chargen_slot].cls[1] != -1) chargen_text_load(g_chargen_text_buf, k + TEXT_STAT_LABEL);
    text_draw_at(y, x + 1, g_chargen_text_buf, 0);
    strcpy(g_chargen_text_buf, str_int_to_dec(SHORT_AT(LEVEL0_BYTES)));
    if (g_chargen_party[g_chargen_slot].cls[1] != -1) {
        strcat(g_chargen_text_buf, "/");
        strcat(g_chargen_text_buf, str_int_to_dec(SHORT_AT(g_chargen_party_level1)));
    }
    if (CLASS2_BYTES[SLOT_OFFSET] != -1) {
        strcat(g_chargen_text_buf, "/");
        strcat(g_chargen_text_buf, str_int_to_dec(SHORT_AT(g_chargen_party_level2)));
    }
    text_draw_right(y, x + 0x2f, g_chargen_text_buf, 0);
    y += 10;
    k++;
    if (g_stat_selected == 10) {
        g_text_colour_map_hi = 0x5a;
        text_set_colour(g_text_colour_map);
    }
    chargen_text_load(g_chargen_text_buf, k + TEXT_STAT_LABEL);
    text_draw_at(y, x + 1, g_chargen_text_buf, 0);
    text_draw_right(y, x + 0x2f, str_int_to_dec(SHORT_AT(MAXHP_BYTES)), 0);
    if (g_stat_selected == 10) {
        g_text_colour_map_hi = 8;
        text_set_colour(0);
    }
}

#undef CLASS2_BYTES
#undef AC_BASE_BYTES
#undef MAXHP_BYTES
#undef LEVEL0_BYTES
#undef SHORT_AT
#undef SLOT_OFFSET
extern int chargen_wait_choice(void);
#define g_card_sprites (*(void **)&g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define CLASS0_BYTES ((unsigned char *)g_chargen_party_class0)
#define MAXHP_BYTES ((char *)g_chargen_party_maxhp)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void gfx_set_draw_page(int), res_sprite_free(void *);

#define DRAW_PAGE_INT (*(int *)&g_draw_page)
#define SLOT_OFFSET (g_chargen_slot * MEMBER_SIZE)
#define SELECTED_SCORE g_chargen_party_str[SLOT_OFFSET + g_stat_selected * 2]
#define STR_PCT g_chargen_party[g_chargen_slot].ability[ABIL_STR_PCT][AB_ROLLED]
#define CLASS0 CLASS0_BYTES[SLOT_OFFSET]
#define MAX_HP (*(short *)(MAXHP_BYTES + SLOT_OFFSET))
/* Edit screen for the ability scores and the hit points of the current member (reached from the review screen).  Card 6
   raises and card 8 lowers the selected value (hit codes 7 and 9, or the keypad + and -): the left mouse button changes
   it by one, another button sets it to the maximum (20, hit points 1000) or minimum (0), and chargen_apply_limits then
   clamps it back into the legal range.  A click in the stat panel (code 8) selects the line under the cursor
   (g_stat_selected: 0..5 abilities, 10 hit points).  Back leaves; the stat panel is then grabbed again as the sprites
   of the cards 6..8 for the review screen. */
void chargen_edit_attributes(void)
{
    int done, choice, line;
    void *saved;
    g_card6_old = g_card6_next;
    g_card7_old = g_card7_next;
    g_card8_old = g_card8_next;
    g_card6_next = 0x2c;
    g_card8_next = 0x2d;
    g_caption_bottom = 3;
    chargen_flip_cards(6, 9);
    cursor_sync_pages();
    g_stat_selected = -1;
    done = 0;
    do {
        choice = chargen_wait_choice();
        if (!choice) {
            done = 1;
        } else if (choice == 7) { /* raise: + card or keypad + */
            if (g_stat_selected != -1) {
                if (g_stat_selected < 6) {
                    if (g_stat_selected == 0) {
                        if (g_chargen_buttons & 1) {
                            if (SELECTED_SCORE == 18) {
                                if (CLASS0 == CLASS_PALADIN || CLASS0 == CLASS_RANGER || CLASS0 == CLASS_FIGHTER) STR_PCT++;
                            } else SELECTED_SCORE++;
                        } else {
                            SELECTED_SCORE = 20;
                            STR_PCT = 100;
                        }
                    } else if (g_chargen_buttons & 1) SELECTED_SCORE++;
                    else SELECTED_SCORE = 20;
                } else if (g_stat_selected == 10) {
                    if (g_chargen_buttons & 1) MAX_HP++;
                    else MAX_HP = 1000;
                }
                chargen_apply_limits();
                gfx_set_draw_page(g_draw_page);
                chargen_draw_stat_panel(0x5b, 0x88);
                cursor_copy_rect(DRAW_PAGE_INT, 0x5b, 0x88, CARD_WIDTH, CARD_HEIGHT);
                while (cursor_poll_buttons());
            }
        } else if (choice == 8) { /* the stat panel itself: select the line under the cursor */
            line = (g_cursor_drawn_x - 0x60) / 10;
            if (line >= 0 && line < 6 || line == 10) g_stat_selected = line;
            else g_stat_selected = -1;
            gfx_set_draw_page(g_draw_page);
            chargen_draw_stat_panel(0x5b, 0x88);
            cursor_copy_rect(DRAW_PAGE_INT, 0x5b, 0x88, CARD_WIDTH, CARD_HEIGHT);
            while (cursor_poll_buttons());
        } else if (choice == 9) { /* lower: - card or keypad - */
            if (g_stat_selected != -1) {
                if (g_stat_selected < 6) {
                    if (g_stat_selected == 0) {
                        if (g_chargen_buttons & 1) {
                            if (SELECTED_SCORE == 18) {
                                if (STR_PCT != 1) STR_PCT--;
                                else SELECTED_SCORE--;
                            } else SELECTED_SCORE--;
                        } else {
                            SELECTED_SCORE = 0;
                            STR_PCT = 0;
                        }
                    } else if (g_chargen_buttons & 1) SELECTED_SCORE--;
                    else SELECTED_SCORE = 0;
                } else if (g_stat_selected == 10) {
                    if (g_chargen_buttons & 1) MAX_HP--;
                    else MAX_HP = 0;
                }
                chargen_apply_limits();
                gfx_set_draw_page(g_draw_page);
                chargen_draw_stat_panel(0x5b, 0x88);
                cursor_copy_rect(DRAW_PAGE_INT, 0x5b, 0x88, CARD_WIDTH, CARD_HEIGHT);
                while (cursor_poll_buttons());
            }
        }
    } while (!done);
    g_stat_selected = -1;
    gfx_set_draw_page(g_draw_page);
    saved = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
    pf_video_fill_rect(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xfe);
    chargen_draw_stat_panel(0, 0);
    if (g_card_sprites) {
        res_sprite_free(g_card_sprites);
        g_card_sprites = 0;
    }
    if (g_card_sprite_name) {
        res_sprite_free(g_card_sprite_name);
        g_card_sprite_name = 0;
    }
    g_card_sprite_name = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
    g_card_sprites = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
    gfx_draw_image(0, 0, 0, saved);
    res_sprite_free(saved);
    g_card6_old = g_card6_next;
    g_card7_old = g_card7_next;
    g_card8_old = g_card8_next;
    g_card6_next = 0x16;
    g_card8_next = 0x2e;
    g_caption_bottom = 0xe;
    chargen_flip_cards(6, 9);
}

#undef g_card_sprites
#undef g_card_sprite_name
#undef CLASS0_BYTES
#undef MAXHP_BYTES
#undef gfx_draw_image
#undef DRAW_PAGE_INT
#undef SLOT_OFFSET
#undef SELECTED_SCORE
#undef STR_PCT
#undef CLASS0
#undef MAX_HP
extern int chargen_wait_choice(void);
#define g_card_sprites (*(void **)&g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define DRAW_PAGE_INT (*(int *)&g_draw_page)
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern int g_stat_selected; extern char *g_msg_click_accept;
 extern char g_chargen_msg[];
extern unsigned pf_ticks(void); void srand(unsigned); extern void pf_video_fill_rect(int, int, int, int, int);
extern void res_sprite_free(void *);
extern void cursor_flip_page(int);

/* Review screen of a freshly rolled member: the stats are rolled (chargen_roll_character, seeded from the timer) and shown on
   card 7 (g_card_sprite_name; the previous roll is kept in g_card_sprites).  Back (0) steps back to the portrait
   screen; 7 rolls again; 8 accepts the character (chargen_keep_or_delete) and advances; 9 edits the abilities by hand
   (chargen_edit_attributes). */
void chargen_step_review(void)
{
    int result; void *saved; int choice;
    srand(pf_ticks());
    chargen_roll_character();
    g_stat_selected = -1;
    gfx_set_draw_page(DRAW_PAGE_INT);
    saved = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
    pf_video_fill_rect(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xfe);
    chargen_draw_stat_panel(0, 0);
    g_card_sprite_name = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
    gfx_draw_image(0, 0, 0, saved);
    res_sprite_free(saved);
    chargen_setup_screen(5, -1, -1, -1, -1, -1, -1, 0x16, 2, 0x2e, 0xe, -1, TEXT_CLICK_ACCEPT);
    do {
        gfx_set_draw_page(DRAW_PAGE_INT);
        gfx_draw_image(0, 0x5b, 0x88, g_card_sprite_name);
        gfx_draw_res(0, 0x5b, 0xbd, 0x2e, 7);
        cursor_flip_page(DRAW_PAGE_INT);
        DRAW_PAGE_INT ^= 1;
        gfx_set_draw_page(DRAW_PAGE_INT);
        gfx_draw_image(0, 0x5b, 0x88, g_card_sprite_name);
        gfx_draw_res(0, 0x5b, 0xbd, 0x2e, 7);
        cursor_flip_page(DRAW_PAGE_INT);
        DRAW_PAGE_INT ^= 1;
        result = 0;
        do {
            choice = chargen_wait_choice();
            if (choice == 0) {
                result = 2;
                chargen_pick_card_anim(-1, -1, -1, -1);
                /* STANDIN: g_chargen_step is decremented through a plain int view at g_chargen_slot + 4 (a decrement of the volatile object compiles to add -1, not dec) */
                (*(int *)((char *)&g_chargen_slot + 4))--;
                } else if (choice == 7) {
                if (g_card_sprites) res_sprite_free(g_card_sprites);
                g_card_sprites = g_card_sprite_name;
                chargen_roll_character();
                gfx_set_draw_page(DRAW_PAGE_INT);
                saved = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
                pf_video_fill_rect(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xfe);
                chargen_draw_stat_panel(0, 0);
                g_card_sprite_name = gfx_grab_sprite(0, 0, CARD_WIDTH, CARD_HEIGHT, 0xff);
                gfx_draw_image(0, 0, 0, saved);
                res_sprite_free(saved);
                g_card6_old = g_card6_next;
                g_card8_old = g_card8_next;
                g_card7_old = g_card7_next;
                g_card7_next ^= 1;
                chargen_flip_cards(7, 8);
                result = 1;
            } else if (choice == 8) {
                chargen_pick_card_anim(-1, -1, -1, -1);
                chargen_keep_or_delete();
                result = 2;
                ++g_chargen_step;
            } else if (choice == 9) {
                chargen_text_load(g_chargen_msg, 0x2c);
                gfx_set_draw_page(DRAW_PAGE_INT);
                gfx_draw_res(0, 5, 0, 0x2a, 7);
                text_draw_centred(5, 0, 0x140, g_chargen_msg, 1);
                cursor_hide();
                pf_video_copy_rect(DRAW_PAGE_INT ^ 1, 5, 0, 5, 0, 0x14, 0x140);
                cursor_show();
                chargen_edit_attributes();
                strcpy(g_chargen_msg, g_msg_click_accept);
                gfx_set_draw_page(DRAW_PAGE_INT);
                gfx_draw_res(0, 5, 0, 0x2a, 7);
                text_draw_centred(5, 0, 0x140, g_chargen_msg, 1);
                cursor_hide();
                pf_video_copy_rect(DRAW_PAGE_INT ^ 1, 5, 0, 5, 0, 0x14, 0x140);
                cursor_show();
                result = 1;
            }
        } while (!result);
    } while (!--result); /* result 1: show the cards again, 2: leave the screen */
    if (g_card_sprites) {
        res_sprite_free(g_card_sprites);
        g_card_sprites = 0;
    }
    if (g_card_sprite_name) {
        res_sprite_free(g_card_sprite_name);
        g_card_sprite_name = 0;
    }
}

#undef g_card_sprites
#undef g_card_sprite_name
#undef DRAW_PAGE_INT
#undef gfx_set_draw_page
#undef gfx_draw_image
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

#define DRAW_PAGE_INT (*(int *)&g_draw_page)
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
/* chargen_draw_title_sign and chargen_title_animation form one module: the initialiser image of the frame table of
   chargen_title_animation lies between them in the code, as in the original. */
extern void *res_get(int, int); extern void gfx_mirror_sprite(int, void *), gfx_draw_res_clip(int, int, int, int, int), gfx_draw_res(int, int, int, int, int);
/* Draws the swinging sign of the title screen at vertical position `pos` (moving by `vel`): sprite 0x3c, mirrored while it
   moves up; at the turning points (0x16 and -2) sprite 0x3d is drawn at the position it had before the turn.  The fixed
   part (sprite 0x3b) is drawn on top. */
void chargen_draw_title_sign(int pos, int vel)
{
    int draw_pos = pos; /* STANDIN: copy of the parameter */
    if (pos == 0x16) {
        gfx_mirror_sprite(0, res_get(0x3d, 7));
        gfx_draw_res_clip(0, 0xe5, pos - vel, 0x3d, 7);
        gfx_mirror_sprite(0, res_get(0x3d, 7));
    } else if (pos == -2) {
        gfx_draw_res_clip(0, 0xe5, pos - vel, 0x3d, 7);
    } else {
        if (vel > 0) gfx_mirror_sprite(0, res_get(0x3c, 7));
        gfx_draw_res_clip(0, 0xe5, draw_pos, 0x3c, 7);
        if (vel > 0) gfx_mirror_sprite(0, res_get(0x3c, 7));
    }
    gfx_draw_res(0, 0xe5, 0, 0x3b, 7);
}

extern void *res_get(int, int); extern void gfx_mirror_sprite(int, void *), gfx_draw_res_clip(int, int, int, int, int), gfx_draw_res(int, int, int, int, int);

 extern unsigned char g_palette[]; extern void *g_title_sprite; extern int g_sfx_base;
extern void gfx_set_show_page(unsigned char);
extern void sys_wait_ticks(int, int), pal_fade_in(unsigned char *, int, int, int, int, int);
extern void snd_sfx_play(int), res_sprite_free(void *), res_release(int, int); extern void *gfx_grab_sprite(int, int, int, int, int);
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
    gfx_set_draw_page(DRAW_PAGE_INT);
    gfx_draw_resource_picture(0, 0, 0x1b, 7);
    gfx_draw_resource_picture(0xc8, 0, 0x1c, 7);
    g_title_sprite = gfx_grab_sprite(0xe5, 0, 0xaa, 0x50, 0xff);
    chargen_draw_title_sign(0, 2);
    gfx_draw_res(0, 0x15f, 0x74, 0x31, 7);
    pf_video_copy_page(DRAW_PAGE_INT ^ 1);
    gfx_set_show_page(DRAW_PAGE_INT);
    DRAW_PAGE_INT ^= 1;
    for (j = 0x31; j <= 0x3d; j++) res_get(j, 7);
    gfx_set_draw_page(DRAW_PAGE_INT);
    gfx_draw_image(0, 0xe5, 0, g_title_sprite);
    backdrop = gfx_grab_sprite(0x96, 0x8c, 0xe2, 0x68, 0xff);
    for (pass = 0; pass < 2; pass++) {
        for (j = 0; j < 10; j++) {
            sys_frame_mark();
            gfx_set_draw_page(DRAW_PAGE_INT);
            gfx_draw_image(0, 0x96, 0x8c, backdrop);
            gfx_draw_res(0, 0x96, 0x8c, logo_frames[pass * 5 + j / 2], 7);
            gfx_draw_image(0, 0xe5, 0, g_title_sprite);
            chargen_draw_title_sign(sign_pos, sign_vel);
            gfx_set_show_page(DRAW_PAGE_INT);
            DRAW_PAGE_INT ^= 1;
            sys_wait_ticks(2, 0);
            if (pass == 0 && j == 0) {
                snd_music_play_fade(0x18, 1, 0x9c4);
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            if (j == 1) snd_sfx_play(g_sfx_base + 0xd);
            chargen_bounce_step((int *)&sign_pos, (int *)&sign_vel);
        }
        for (j = 0; j < 0x19; j++) {
            sys_frame_mark();
            gfx_set_draw_page(DRAW_PAGE_INT);
            gfx_draw_image(0, 0x96, 0x8c, backdrop);
            if (pass == 0) gfx_draw_res(0, 0x15f, 0x95, 0x32, 7);
            else gfx_draw_res(0, 0x15f, 0xb2, 0x33, 7);
            gfx_draw_image(0, 0xe5, 0, g_title_sprite);
            chargen_draw_title_sign(sign_pos, sign_vel);
            gfx_set_show_page(DRAW_PAGE_INT);
            DRAW_PAGE_INT ^= 1;
            sys_wait_ticks(2, 0);
            chargen_bounce_step((int *)&sign_pos, (int *)&sign_vel);
            if (pass == 0 && j == 0xf) snd_sfx_play(g_sfx_base + 0xc);
        }
        res_sprite_free(backdrop);
        backdrop = gfx_grab_sprite(0x96, 0x8c, 0xd8, 0x68, 0xff);
    }
    res_release(0x32, 7);
    res_release(0x33, 7);
    for (j = 0x34; j <= 0x3a; j++) res_release(j, 7);
    res_sprite_free(backdrop);
    res_sprite_free(g_title_sprite);
}

#undef DRAW_PAGE_INT
#undef gfx_set_draw_page
#undef gfx_draw_image
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
/* Runs character creation: the title animation, then the screens one after the other (g_step_table[g_chargen_step]) until
   g_chargen_slot is -1 (the member selection screen was left).  Returns CHARGEN_EXIT_PLAY when both members were
   made, else 0.  After the last screen (CHARGEN_STEP_DONE) the step starts again at the member selection. */
extern void pal_load_colours(unsigned char *, int, int, char *, int), cursor_show(void); extern int cursor_poll_buttons(void); extern void (*g_step_table[])(void); extern int g_chargen_slot; extern unsigned char g_palette[], g_cursor_save, g_chargen_made_1;
int chargen_main_loop(void)
{
    g_chargen_step = 0;
    pal_load_colours(g_palette, 0, 8, "COLORS", 0x100);
    chargen_title_animation();
    g_cursor_save = g_draw_page ^ 1;
    cursor_show();
    /* STANDIN: the loop is written with gotos (the original's jump layout) */
top:
    if (g_chargen_step == CHARGEN_STEP_DONE) goto reset;
    (*g_step_table[g_chargen_step])();
    while (cursor_poll_buttons());
    if (g_chargen_slot != -1) goto top;
    if (g_chargen_made && g_chargen_made_1) return CHARGEN_EXIT_PLAY;
    return 0;
reset:
    g_chargen_step = 0;
    goto top;
}

#undef g_chargen_made
#define g_fade_tables ((unsigned char (*)[0x100])g_fade_tables)
extern void colormatch_build(unsigned char *); extern unsigned char colormatch_nearest(unsigned char, unsigned char, unsigned char, int); extern unsigned char g_palette[];
/* Builds g_fade_tables, five 256-byte remap tables for the card fades: after the colour matching tables (colormatch_build)
   are made, table `level` maps every palette colour to the palette colour nearest to it lightened by level/4 of the way
   to white (level 0 is the identity). */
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
        g_fade_tables[level][colour] = colormatch_nearest(dr, dg, db, 0xf);
    }
}

#undef g_fade_tables
#define g_text_colour_map ((unsigned char *)g_text_colour_map)
/* Sets g_text_colour_map to the identity (every text colour draws as itself). */
void chargen_init_text_map(void)
{
    int colour;
    for (colour = 0; colour < 0x100; colour++) g_text_colour_map[colour] = colour;
}

#undef g_text_colour_map
extern void gfx_set_colour_map(unsigned char *); extern unsigned char g_palette[], g_grey_tables[];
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
        g_grey_tables[colour] = k;
    }
    for (k = 1; k < 5; k++) for (colour = 0; colour < 0x100; colour++) {
        r = g_palette[g_grey_tables[colour] * 3];
        t = 0x3f - r;
        t = (t * k + 2) / 4;
        r += t;
        for (t = 0; t < GREY_RAMP_COUNT; t++) if (g_palette[t * 3] > r) break;
        t--;
        g_grey_tables[k * 0x100 + colour] = t;
    }
    gfx_set_colour_map(g_grey_tables);
}

/* Reads the 16-bit entry number `index` of the open table file `f` and returns it. */
extern void pf_file_seek(int, int, int); extern void pf_file_read(void *, int, int);
int res_init_read_entry(int index, int f)
{
    pf_file_seek(index * 2, 0, f);
    pf_file_read((void *)&f, 2, f); /* STANDIN: the entry is read over the file parameter itself */
    return f;
}

/* Loads the resource bases from the file INIT (entries 0, 2 and 0xb: g_cursor_res_base, g_face_res_base, g_sfx_base), opens the
   text file T (g_chargen_text_fd) and selects the resource types of music (5) and sound effects (6).  Missing files are
   fatal. */
extern int pf_file_open_read(char *); extern void sys_fatal(char *), pf_file_close(int), snd_music_set_res_type(int), snd_sfx_set_res_type(int); extern char *g_err_open_init, *g_err_open_text; extern int g_cursor_res_base, g_face_res_base, g_sfx_base, g_chargen_text_fd;
void chargen_load_init(void)
{
    int fd = pf_file_open_read("INIT");
    if (fd == -1) sys_fatal(g_err_open_init);
    g_cursor_res_base = res_init_read_entry(0, fd);
    g_face_res_base = res_init_read_entry(2, fd);
    g_sfx_base = res_init_read_entry(0xb, fd);
    pf_file_close(fd);
    fd = pf_file_open_read("T");
    if (fd == -1) sys_fatal(g_err_open_text);
    snd_music_set_res_type(5);
    snd_sfx_set_res_type(6);
    g_chargen_text_fd = fd;
}

#define pf_file_read ((int (*)(void *, int, int))pf_file_read)
/* Reads the item type table from OBJECTS.DAT (a count, then ITEM_TYPE_SIZE bytes per type) into g_chargen_item_types. */
extern int pf_file_open_read(char *); extern void *mem_alloc(int); extern void pf_file_close(int);  extern int g_item_type_count; extern void *g_chargen_item_types;
void chargen_load_item_types(void)
{
    int fd = pf_file_open_read("OBJECTS.DAT");
    pf_file_read(&g_item_type_count, 4, fd);
    if (g_item_type_count) {
        g_chargen_item_types = mem_alloc(g_item_type_count * ITEM_TYPE_SIZE);
        pf_file_read(g_chargen_item_types, g_item_type_count * ITEM_TYPE_SIZE, fd);
        pf_file_close(fd);
    }
}

#undef pf_file_read
#define HAND_COOLDOWN_BYTES ((char *)g_chargen_party_runtime0)
#define gfx_set_show_page ((void (*)(int))gfx_set_show_page)
void *memset(void *, int, unsigned); extern void sys_init(void *, int), ui_set_msgbox_style(char *, int, int), gfx_set_mode(int), pal_load_colours(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), sys_quit_enable(void), gfx_set_draw_page(int), cursor_init(void);  extern unsigned char g_palette[]; 
/* Initialises the program: system and resources ("RES"), message box style, item types and INIT / T files, graphics mode 3,
   the palette from COLORS (shown black first), the colour tables, the cursor and the page state; the four character
   records are filled with -1 and marked gone (MEMBER_GONE) and their run-time words cleared. */
void chargen_init(void)
{
    int member, k;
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
    memset(g_palette, 0, 0x300);
    gfx_set_palette(g_palette);
    pal_load_colours(g_palette, 0, 8, "COLORS", 0x100);
    *(int *)&g_draw_page = 1;
    gfx_set_draw_page(g_draw_page);
    gfx_set_show_page(g_draw_page ^ 1);
    cursor_init();
    memset(g_chargen_party, -1, sizeof g_chargen_party);
    for (member = 0; member < 4; member++) {
        g_chargen_party[member].status |= MEMBER_GONE;
        for (k = 0; k < 4; k++) ((int *)(HAND_COOLDOWN_BYTES + member * MEMBER_SIZE))[k] = 0;
    }
}

#undef HAND_COOLDOWN_BYTES
#undef gfx_set_show_page
#define CLASS0_BYTES ((unsigned char *)g_chargen_party_class0)
#define CLASS1_BYTES ((unsigned char *)g_chargen_party_class1)
void *memset(void *, int, unsigned); extern void pf_file_delete(char *), pf_file_close(int), pf_file_write(void *, int, int); extern int pf_file_create(char *), pf_file_open_rw(char *);  
/* Finishes the two new members and writes the file CHARS (the four records of g_chargen_party, 0x920 bytes): the run-time
   part of each record is cleared, armour class base 10, hit points = maximum, the current ability scores = the rolled
   ones, and the caster flags follow the classes (cleric: priest, mage: mage). */
void chargen_write_chars(void)
{
    int k, member, fd;
    for (member = 0; member < 2; member++) {
        memset(g_chargen_party[member].hand_cooldown, 0, (char *)&g_chargen_party[member + 1] - (char *)g_chargen_party[member].hand_cooldown);
        g_chargen_party[member].ac_base = 10;
        g_chargen_party[member].hp = g_chargen_party[member].hp_max;
        for (k = 0; k < 7; k++) g_chargen_party[member].ability[k][1] = g_chargen_party_str[member * MEMBER_SIZE + k * 2];
        g_chargen_party[member].caster = 0;
        if (CLASS0_BYTES[member * MEMBER_SIZE] == CLASS_CLERIC || CLASS1_BYTES[member * MEMBER_SIZE] == CLASS_CLERIC || g_chargen_party[member].cls[2] == CLASS_CLERIC) g_chargen_party[member].caster |= CASTER_PRIEST;
        if (CLASS0_BYTES[member * MEMBER_SIZE] == CLASS_MAGE || CLASS1_BYTES[member * MEMBER_SIZE] == CLASS_MAGE || g_chargen_party[member].cls[2] == CLASS_MAGE) g_chargen_party[member].caster |= CASTER_MAGE;
    }
    pf_file_delete("CHARS");
    pf_file_close(pf_file_create("CHARS"));
    fd = pf_file_open_rw("CHARS");
    pf_file_write(g_chargen_party, sizeof g_chargen_party, fd);
    pf_file_close(fd);
}

#undef CLASS0_BYTES
#undef CLASS1_BYTES
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
/* Leaves character creation: fades the music out and exits with `exit_code`.  Code CHARGEN_EXIT_PLAY_KEEP is treated as
   CHARGEN_EXIT_PLAY but leaves the text file, the cursor and the devices as they are; any other code except
   CHARGEN_EXIT_PLAY closes them and restores the text mode.  With CHARGEN_EXIT_PLAY and both members made, the starting
   equipment is assigned and CHARS is written. */
void exit(int);
#pragma aux exit aborts;
extern int g_chargen_text_fd; extern unsigned char g_chargen_made_1;
void chargen_finish_and_exit(int exit_code)
{
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    if (exit_code != CHARGEN_EXIT_PLAY_KEEP) {
        pf_file_close(g_chargen_text_fd);
        cursor_shutdown();
        sys_shutdown_devices();
    } else exit_code = CHARGEN_EXIT_PLAY;
    if (exit_code != CHARGEN_EXIT_PLAY) gfx_set_mode(0xff);
    else if (g_chargen_made && g_chargen_made_1) {
        chargen_assign_start_equipment();
        chargen_write_chars();
    }
    exit(exit_code);
}

#undef g_chargen_made
#include <i86.h>
struct res_group { int fh, n, count; void *tab; };
extern int g_res_group_count; extern struct res_group *g_res_groups;
extern void lib_unused_0001df13(int), sys_wait_ticks(int, int), lib_unused_0001df73(void), pf_dos_print(char *), exit(int);
#pragma aux exit aborts;
extern int lib_int386(int, union REGS *, union REGS *);
/* Entry point.  The program is started by the launcher with exactly one argument; run on its own it prints the message
   DOS gives for an unknown command and exits with 1.  Otherwise: initialise, run character creation, leave with its result. */
void main(int argc, char **argv)
{
    if (argc != 2) {
        pf_dos_print("Bad command or file name\n");
        exit(1);
    }
    chargen_init();
    chargen_finish_and_exit(chargen_main_loop());
}

/* ---- initialised data of the module ---- */

/* 1 once member 0 / member 1 has been created */
unsigned char g_chargen_made[1] = { 0 };
unsigned char g_chargen_made_1 = 0;
unsigned char g_pad_000304c6[2] = { 0x65, 0x66 };   /* STANDIN: two bytes the original has before the next object (alignment filler: leftover compiler buffer contents) */
/* handle of the text file T, or -1 */
int g_chargen_text_fd = -1;
/* the member (0 or 1) being created, or -1 when the member selection screen was left */
int g_chargen_slot = -1;
/* the current screen, CHARGEN_STEP_*; the word after g_chargen_slot */
volatile int g_chargen_step = 0;
/* mouse buttons of the last click on a card (bit 0 = left button); also entry 0 of CON_HP_TABLE, the table that follows */
int g_chargen_buttons = 0;
unsigned char g_con_hp_adjust[164] = { 0xfd, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0, 5, 0, 0, 0, 0xfd, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 3, 1, 3, 1, 2 };   /* NOTE: g_chargen_buttons, the int before this table, is entry 0 of the same table: CON_HP_TABLE views both as 2 rows of 19 ints */
/* experience needed for each level in thousands of points: 20 levels per class, rows fighter, paladin, ranger, cleric, mage, thief */
unsigned short g_class_xp_table[120] = {
    0, 2, 4, 8, 0x10, 0x20, 0x40, 0x7d, 0xfa, 0x1f4, 0x2ee, 0x3e8, 0x4e2, 0x5dc, 0x6d6, 0x7d0,
    0x8ca, 0x9c4, 0xabe, 0xbb8, 0, 2, 4, 9, 0x12, 0x24, 0x4b, 0x96, 0x12c, 0x258, 0x384, 0x4b0,
    0x5dc, 0x708, 0x834, 0x960, 0xa8c, 0xbb8, 0xce4, 0xe10, 0, 2, 4, 9, 0x12, 0x24, 0x4b, 0x96,
    0x12c, 0x258, 0x384, 0x4b0, 0x5dc, 0x708, 0x834, 0x960, 0xa8c, 0xbb8, 0xce4, 0xe10, 0, 1, 3, 6,
    0xd, 0x1b, 0x37, 0x6e, 0xe1, 0x1c2, 0x2a3, 0x384, 0x465, 0x546, 0x627, 0x708, 0x7e9, 0x807, 0x9ab, 0xa8c,
    0, 2, 5, 10, 0x14, 0x28, 0x3c, 0x5a, 0x87, 0xfa, 0x177, 0x2ee, 0x465, 0x5dc, 0x753, 0x8ca,
    0xa41, 0xbb8, 0xd2f, 0xea6, 0, 1, 2, 5, 10, 0x14, 0x28, 0x46, 0x6e, 0xa0, 0xdc, 0x1b8,
    0x294, 0x370, 0x44c, 0x528, 0x604, 0x6e0, 0x7bc, 0x898
};
/* ability limits per race: pairs (minimum, maximum) for the six abilities, index race * 12 + ability * 2; g_race_ability_max is the same table
   one byte further on */
unsigned char g_race_ability_min_max[1] = { 3 };
unsigned char g_race_ability_max[71] = {
    0x12, 3, 0x12, 3, 0x12, 3, 0x12, 3, 0x12, 3, 0x12, 3, 0x12, 6, 0x12, 6,
    0x12, 4, 0x12, 3, 0x12, 3, 0x12, 7, 0x12, 7, 0x12, 10, 0x12, 6, 0x12, 3,
    0x11, 3, 0x12, 6, 0x12, 3, 0x12, 8, 0x12, 6, 0x12, 3, 0x12, 3, 0x12, 8,
    0x12, 3, 0x11, 0xb, 0x12, 3, 0x12, 3, 0x12, 3, 0x11, 3, 0x12, 6, 0x12, 7,
    0x12, 8, 0x12, 3, 0x12, 8, 0x12
};
/* racial adjustment of each ability, index race * 6 + ability */
signed char g_race_ability_adjust[36] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 1, 0, 0,
    0, 0, 0, 0, 0, 1, -1, 0, 0, 0, 1, 0, 0, -1, 0, 1,
    -1
};
/* classes a race may take, index race * 6 + class */
signed char g_race_class_allowed[36] = {
    1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0, 1,
    0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    1, 1, 1, 1
};
/* second classes allowed with a first class, index race * 36 + first class * 6 + second class */
signed char g_race_class2_allowed[216] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0,
    0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0,
    0, 1, 1, 0, 0, 0, 1
};
/* minimum ability score a class requires, index ability * 15 + class */
unsigned char g_class_ability_min[90] = {
    9, 0xc, 0xd, 0, 0, 0, 9, 9, 9, 0, 0xd, 0, 0, 9, 9, 0,
    0, 0xd, 0, 0, 9, 9, 0, 0, 9, 0xd, 0, 9, 9, 0, 0, 9,
    0xe, 0, 0, 0, 0, 0, 0, 0, 0xe, 0, 0, 0, 0, 0, 0, 0,
    0, 9, 0, 0, 0, 9, 0, 0, 9, 9, 9, 9, 0, 0xd, 0xe, 9,
    0, 0, 0, 9, 0, 9, 0xe, 9, 0, 0, 9, 0, 0x11
};
/* starting age per race, three bytes each (g_age_base, g_age_dice_count, g_age_dice_sides are one interleaved table):
   base age, number of dice, sides of the dice */
unsigned char g_age_base[1] = { 0xf };
unsigned char g_age_dice_count[1] = { 1 };
unsigned char g_age_dice_sides[15] = { 4, 0xf, 1, 6, 0x14, 3, 4, 0x3c, 3, 0xc, 0x28, 5, 6, 0x64, 5 };
/* armour class adjustment by dexterity score */
signed char g_dex_ac_adjust[20] = { 6, 5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, -1, -2, -3, -4, -4 };
/* hit die of each class (fighter, paladin, ranger, cleric, mage, thief) */
signed char g_class_hit_die[9] = { 10, 10, 10, 8, 4, 6 };
/* the creation screens in the order of g_chargen_step */
void (*g_step_table[8])(void) = { chargen_step_select_member, chargen_step_sex, chargen_step_race, chargen_step_class, chargen_step_alignment, chargen_step_portrait, chargen_step_review };
/* screen position of each card: the nine cards of a screen, then the six panels of the character sheet column (SHEET_X) */
struct card_pos_entry g_card_pos[15] = {
    0xd, 3,
    0x43, 0x38,
    0x5b, 0x6d,
    0x5b, 0xa2,
    0x43, 0xd7,
    0xd, 0x10c,
    0x5b, 0x53,
    0x5b, 0x88,
    0x5b, 0xbd,
    0x114, 3,
    0x114, 0x38,
    0x114, 0x6d,
    0x114, 0xa2,
    0x114, 0xd7,
    0x114, 0x10c
};
/* per card: sprite shown now, sprite to show next (-1 none); entries 9 and 10 hold the caption text indexes */
struct card_slot g_card_state[12] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
int g_card_sprites[1] = { 0 };
int g_card_sprite_name = 0;
void *g_member_card_0 = 0;
void *g_member_card_1 = 0;
/* animation of the sprite that deals the cards: sprite ids and whether each frame is mirrored */
unsigned char g_flyer_frames[12] = { 0x15, 0x27, 0x28, 0x29, 0x28, 0x27, 0x15, 0x27, 0x28, 0x29, 0x28, 0x27 };
unsigned char g_flyer_flip[12] = { 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1 };
/* ---- end of the data ---- */
#include "sizes.h"
