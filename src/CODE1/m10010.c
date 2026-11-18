/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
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
#define g_chargen_party_flags (*(unsigned char (*)[1])((char *)&g_chargen_party + 16)) /* STANDIN: view, g_chargen_party + 0x10 */

extern unsigned char g_card_edge_colour[256];
extern unsigned char g_text_colour_map_hi[248];
/* Module: dice_roll, chargen_text_load, chargen_draw_card_label, chargen_hit_test, chargen_wait_choice, chargen_draw_sheet_panel, chargen_draw_cards,
   chargen_flip_cards, chargen_deal_cards, chargen_setup_screen, chargen_pick_card_anim, chargen_build_member_cards, chargen_review_member, chargen_step_select_member,
   chargen_step_sex, chargen_step_race, chargen_swap_bytes, chargen_order_classes, chargen_allowed_classes, chargen_slide_card, chargen_step_class,
   chargen_allowed_alignments, chargen_step_alignment, chargen_step_portrait, chargen_edit_name, chargen_enter_name, chargen_keep_or_delete, chargen_set_start_levels,
   chargen_roll_age, chargen_roll_abilities, chargen_apply_limits, chargen_roll_hit_points, chargen_roll_character, chargen_draw_stat_panel, chargen_edit_attributes,
   chargen_step_review, chargen_bounce_step, chargen_draw_title_sign, chargen_title_animation, chargen_main_loop, chargen_build_fade_tables, chargen_init_text_map,
   chargen_build_grey_tables, res_init_read_entry, chargen_load_init, chargen_load_item_types, chargen_init, chargen_write_chars, chargen_finish_and_exit,
   main */
/* ---- module data _DATA 000304b8-000304c4, ahead of the code: 9.5b writes the literals of data initialisers into CONST where
   they are defined, and these three messages are the first CONST bytes (0x30004); the rest of _DATA is at the end of the file */
char *g_msg_click_accept = "\"CLICK ON ATTRIBUTE CARD TO ACCEPT\"";
char *g_err_open_init = "Error opening INIT";
char *g_err_open_text = "Error opening T";
/* names inside g_card_pos (tools/dataview.py): views of the object the module defines */
#define g_card_pos_by_hit ((struct XY *)((char *)g_card_pos + -0x8))
#define g_card_pos_accept_y (*(int *)((char *)g_card_pos + 0x24))
#define g_card_pos_accept_x (*(int *)((char *)g_card_pos + 0x68))
/* names inside g_card_state (tools/dataview.py): views of the object the module defines */
#define g_card_next ((struct VP *)((char *)g_card_state + 0x4))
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
/* ---- from build/var/mod/parts/p10010.c */
/* dice_roll: roll n dice of d sides, each plus b, then add bonus; at least 1 */
unsigned rand(void);
int dice_roll(int n, int d, int b, int bonus) { int t, k; t = 0; for (k = 0; k < n; k++) { t += (rand() * d >> 15) + 1; t += b; } t += bonus; if (t < 1) t = 1; return t; }

/* ---- from build/var/mod/parts/p1004c.c */
/* chargen_text_load */
extern void pf_file_seek(int, int, int), pf_file_read(void *, int, int); extern int g_chargen_text_fd;
void chargen_text_load(char *buf, int k) { int off; unsigned short len; pf_file_seek(k * 4 + 4, 0, g_chargen_text_fd); pf_file_read((void *)&off, 4, g_chargen_text_fd); pf_file_seek(off, 0, g_chargen_text_fd); pf_file_read((void *)&len, 2, g_chargen_text_fd); pf_file_read(buf, len, g_chargen_text_fd); buf[len] = 0; while (len) { buf[len - 1] ^= 0xdc; len--; } }

/* ---- from build/var/mod/parts/p100ec.c */
unsigned strlen(const char *);
char *strcpy(char *, const char *);
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *), gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int), mem_free(void *);
extern char *mem_alloc(int);
void chargen_draw_card_label(int x, int y, int w, int col, char *s, int mode, unsigned char *tbl)
{
    char *buf, *p, *b2, *q;
    int n, cx;
    if (mode == 0) {
        gfx_draw_res_remap(0, x, y, 0x1a, 7, tbl);
        buf = mem_alloc(strlen(s) + 1);
        strcpy(buf, s);
        for (p = buf, n = 0; *p; n++) {
            while (*p != ' ' && *p) p++;
            if (*p == ' ') *p++ = 0;
        }
        cx = x + w / 2 - n * 5;
        for (q = buf; n; n--) {
            text_draw_centred(cx, y, col, q, 0);
            while (*q) q++;
            q++;
            cx += 10;
        }
        mem_free(buf);
    } else if (mode == 1) {
        gfx_draw_res(0, x, y, 0x1a, 7);
        text_draw_centred(x + 8, y, col, s, 0);
    } else if (mode == 2) {
        gfx_draw_res(0, x, y, 0x1a, 7);
        text_draw_centred(x + w - 0x11, y, col, s, 0);
    } else if (mode == 3) {
        gfx_draw_res(0, x, y, 0x17, 7);
        text_draw_centred(w / 2 + x - 5, y, col, s, 0);
    } else if (mode == 4 || mode == 5) {
        if (mode != 5) gfx_draw_res(0, x, y, 0x1a, 7);
        b2 = mem_alloc(strlen(s) + 1);
        p = b2;
        strcpy(p, s);
        for (q = p; *q; ) {
            while (*q != ' ' && *q) q++;
            if (*q == ' ') *q++ = 0;
        }
        p = b2;
        text_draw_centred(x + 8, y, col, p, 0);
        while (*p) p++;
        p++;
        text_draw_centred(x + w - 0x10, y, col, p, 0);
        mem_free(b2);
    }
}

/* ---- from build/var/mod/parts/p1035c.c */
/* chargen_hit_test */
struct P { int x, y; }; extern struct P g_card_pos[]; 
int chargen_hit_test(int x, int y) { int r, k, n; r = -1; if (g_chargen_step == 6) { k = 6; n = 9; } else { k = 0; n = 6; } for (; k < n; k++) if (x >= g_card_pos[k].x && g_card_pos[k].x + 0x7a > x && y >= g_card_pos[k].y && g_card_pos[k].y + 0x30 > y) r = k + 1; if (x >= 0x114 && x < 0x18e && y >= 0x10c && y < 0x13c) r = 0; if ((g_chargen_step == 3 || g_chargen_step == 5) && x >= g_card_pos_accept_x && g_card_pos_accept_x + 0x7a > x && y >= g_card_pos_accept_y && g_card_pos_accept_y + 0x30 > y) r = 0xff; return r; }

/* ---- from build/var/mod/parts/p1043c.c */
extern int chargen_hit_test(int x, int y); /* module prototype */
extern int cursor_poll_buttons(void), pf_key_peek(void); extern int g_chargen_buttons; extern short g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;
int chargen_wait_choice(void) { int r, v, x, y; while (cursor_poll_buttons()); for (;;) { if (!cursor_poll_buttons()) { if (g_chargen_step != 6) continue; if (pf_key_peek() == 0x14e) return 7; if (pf_key_peek() == 0x14a) return 9; continue; } x = g_cursor_drawn_x; y = g_cursor_drawn_y; v = g_cursor_drawn_buttons; g_chargen_buttons = v; if ((r = chargen_hit_test(x, y)) >= 0) return r; } }

/* ---- from build/var/mod/parts/p104b0.c */
extern void chargen_draw_stat_panel(int y, int x); /* module prototype */
/* Round 32: matches under -ol (the module set; flags.csv now -ol) with the step-5 record index as k (k = g_chargen_slot; g_chargen_made[k], k * 0x248): k is then a variable with uses in several steps and its step-1/step-4 instances stay in its home ebx; without -ol 410/409. */
/* chargen_draw_sheet_panel: draws a panel of the current record (g_chargen_slot) up to step; k doubles as the record offset in steps 1 and 4 (that is what puts it in ebx). Round 25: the round-24 "state carried between functions" reading is withdrawn: the record offset goes to eax only under -ol (alone, after a 60-statement synthetic function, and in module 0x10010 alike: 4 lines); without -ol it matches alone, after a predecessor and in the module. So module 0x10010 has a flag conflict here (-ol for chargen_draw_card_label, chargen_deal_cards, chargen_pick_card_anim, chargen_allowed_classes ...), not a context effect; tried under -ol: a separate offset variable, c in the loop block, k = R as its own statement, int c, k (8 real compiles). Round 27 (re-derived, 0 compiles): the original recomputes R inside the step-3 loop (imul eax per iteration, k in ebx), so the loop has no invariant hoisted even under -ol; the only -ol effect here is on the dead step-1/step-4 instances of k (k = R, never read before k = 2 / the end): without -ol 9.5b keeps them in k's home ebx, with -ol they become their own temporaries and take eax. A source for -ol needs those instances live: the most likely untested form is k read after the step-1/step-4 calls (e.g. the step-2 and step-5 record reads written through k, g_chargen_party_race[k], which the original's fresh imul in step 2 argues against) - not tested for lack of budget */
#define R (g_chargen_slot * 0x248)
extern int g_chargen_slot, g_face_res_base;
#define g_chargen_party_sex (*(unsigned char (*)[])((char *)&g_chargen_party + 19)) /* STANDIN: view, g_chargen_party + 0x13 */
#define g_chargen_party_race (*(unsigned char (*)[])((char *)&g_chargen_party + 20)) /* STANDIN: view, g_chargen_party + 0x14 */
#define g_chargen_party_align ((unsigned char *)((char *)&g_chargen_party + 26)) /* STANDIN: view, g_chargen_party + 0x1a */
extern unsigned char g_chargen_made[], g_fade_tables[];
#define g_chargen_party_class0 ((signed char *)((char *)&g_chargen_party + 21)) /* STANDIN: view, g_chargen_party + 0x15 */
#define g_chargen_party_face (*(signed char (*)[])((char *)&g_chargen_party + 18)) /* STANDIN: view, g_chargen_party + 0x12 */

extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *), gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int);
void chargen_draw_sheet_panel(int step)
{
    int k, c;
    if (step >= 1) gfx_draw_res_remap(0, 0x114, 3, g_chargen_party_sex[k = R] + 0xc, 7, g_fade_tables);
    if (step >= 2) gfx_draw_res_remap(0, 0x114, 0x38, g_chargen_party_race[R], 7, g_fade_tables);
    if (step >= 3)
        for (k = 2; k >= 0; k--) {
            c = g_chargen_party_class0[k + R];
            if (c != -1) gfx_draw_res_remap(0, 0x114 - k * 0x14, 0x6d - k, c + 6, 7, g_fade_tables);
        }
    if (step >= 4) gfx_draw_res_remap(0, 0x114, 0xa2, g_chargen_party_align[k = R] + 0xe, 7, g_fade_tables);
    if (step >= 5) {
        gfx_draw_res(0, 0x114, 0xd7, 0x14, 7);
        gfx_draw_res(0, 0x129, 0xd7, g_chargen_party_sex[R] * 0x17 + g_face_res_base + g_chargen_party_face[R], 1);
        k = g_chargen_slot; if (g_chargen_made[k]) text_draw_centred(0x116, 0xd7, 0x30, g_chargen_party[k].name, 0);
    }
    if (step >= 6) chargen_draw_stat_panel(0x114, 0x10c);
}

#undef R
/* ---- from build/var/mod/parts/p1064c.c */
extern void chargen_text_load(char *buf, int k); /* module prototype */
extern void chargen_draw_card_label(int x, int y, int w, int col, char *s, int mode, unsigned char *tbl); /* module prototype */
/* struct P: defined above */
struct B { int state, spr; };
extern struct P g_card_pos[];
extern struct B g_card_state[];
extern int g_face_res_base, g_card_sprites[], g_card_sprite_name;
extern unsigned char g_grey_tables[], g_fade_tables[];
extern char g_chargen_text_buf[];
extern void gfx_draw_image(int, int, int, int), gfx_draw_res(int, int, int, int, int), gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
void chargen_draw_cards(void)
{
    int k;
    for (k = 0; k < 9; k++) {
        if (g_card_state[k].spr == -1) continue;
        if (g_chargen_step == 0 && g_card_state[k].spr == 1) gfx_draw_image(0, g_card_pos[k].x, g_card_pos[k].y, g_card_sprites[k]);
        else if (k == 7 && g_card_state[k].spr != 0x14) gfx_draw_image(0, g_card_pos[k].x, g_card_pos[k].y, g_card_sprite_name);
        else if (g_card_state[k].spr >= g_face_res_base && g_face_res_base + 0x2e > g_card_state[k].spr) {
            gfx_draw_res(0, g_card_pos[k].x, g_card_pos[k].y, 0x14, 7);
            gfx_draw_res_remap(0, g_card_pos[k].x + 0x15, g_card_pos[k].y, g_card_state[k].spr, 1, g_grey_tables);
        } else gfx_draw_res_remap(0, g_card_pos[k].x, g_card_pos[k].y, g_card_state[k].spr, 7, g_fade_tables);
    }
    if (g_caption_bottom != -1) {
        chargen_text_load(g_chargen_text_buf, g_caption_bottom);
        chargen_draw_card_label(0x114, 0x10c, 0x7a, 0x30, g_chargen_text_buf, 0, g_fade_tables);
    }
    if (g_caption_second != -1) {
        chargen_text_load(g_chargen_text_buf, g_caption_second);
        chargen_draw_card_label(0x114, 0xd7, 0x7a, 0x30, g_chargen_text_buf, 0, g_fade_tables);
    }
}

/* ---- from build/var/mod/parts/p107e4.c */
extern void chargen_text_load(char *buf, int k); /* module prototype */
extern void chargen_draw_card_label(int x, int y, int w, int col, char *s, int mode, unsigned char *tbl); /* module prototype */
extern void chargen_draw_cards(void); /* module prototype */
#define g_card_pos ((struct EMB *)g_card_pos)
#define g_card_state ((struct VP *)g_card_state)
#define g_card_sprites ((void **)g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
void *memset(void *, int, unsigned);
extern void res_load(int, int), gfx_set_draw_page(int), gfx_draw_resource_picture(int, int, int, int), gfx_draw_res(int, int, int, int, int), gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
extern void gfx_draw_sprite_scaled(int, int, int, int, int, void *, int, int), pf_video_draw_line(int, int, int, int, int), cursor_copy_rect(int, int, int, int, int), cursor_flip_page(int);
extern void *res_get(int, int);
#define g_card_edge_colour (*(unsigned char *)((char *)&g_card_edge_colour)) /* STANDIN: the first bytes of the object */
#define g_draw_page (*(unsigned char *)((char *)&g_draw_page)) /* STANDIN: the first bytes of the object */
extern unsigned char g_grey_tables[], g_fade_tables[];
extern int g_face_res_base;

extern char g_chargen_text_buf[];
struct EMB { int x, y; };

struct VP { int v, pad; };

#define PG (*(int *)&g_draw_page)
#define CUR(k) g_card_next[k].v
#define OLD(k) g_card_state[k].v
#define INR(v) ((v) >= g_face_res_base && g_face_res_base + 0x2e > (v))
void chargen_flip_cards(int lo, int hi)
{
    int k1, k2; unsigned char ph[9]; int k3, step, y18;
    memset((void *)ph, 0, 9);
    res_load(0x14, 7);
    for (k1 = lo; k1 < hi; k1++) {
        if (CUR(k1) < 0) continue;
        if (!g_chargen_step && CUR(k1) == 1) continue;
        if (k1 == 7 && CUR(k1) != 0x14) continue;
        if (INR(CUR(k1))) res_load(CUR(k1), 1);
        else res_load(CUR(k1), 7);
    }
    for (step = 0; ph[hi - 1] != 11; step++) {
        gfx_set_draw_page(g_draw_page);
        if (!g_chargen_step && step < 2) gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
        for (k2 = lo; k2 - lo <= step && k2 < hi; k2++) ph[k2]++;
        for (k3 = lo; k3 < hi; k3++) {
            int p, x, y;
            p = ph[k3];
            x = g_card_pos[k3].x;
            y = g_card_pos[k3].y;
            if (CUR(k3) != OLD(k3)) {
            if (CUR(k3) == -1) continue;
            if (p == 0) {
                if (!g_chargen_step && OLD(k3) == 1) gfx_draw_image(0, x, y, g_card_sprites[k3]);
                else if (INR(OLD(k3))) {
                    gfx_draw_res(0, x, y, 0x14, 7);
                    gfx_draw_res_remap(0, x + 0x15, y, OLD(k3), 1, g_grey_tables);
                } else if (k3 == 7 && OLD(k3) != 0x15) gfx_draw_image(0, x, y, g_card_sprites[0]);
                else gfx_draw_res(0, x, y, OLD(k3), 7);
            } else if (p > 0 && p < 6) {
                gfx_draw_res(0, x, y, k3 + 0x1e, 7);
                if (!g_chargen_step && OLD(k3) == 1) gfx_draw_sprite_scaled(0, 6 - p, 10, 1, 1, g_card_sprites[k3], x, y + 0x18 - ((6 - p) * 48 + 3) / 6 / 2);
                else if (INR(OLD(k3))) {
                    k1 = 6 - p;
                    y = y + 0x18 - (k1 * 48 + 3) / 6 / 2;
                    gfx_draw_sprite_scaled(0, k1, 10, 1, 1, res_get(0x14, 7), x, y);
                    gfx_draw_sprite_scaled(1, k1, 10, 1, 1, res_get(OLD(k3), 1), x + 0x15, y);
                } else if (k3 == 7 && OLD(k3) != 0x15) gfx_draw_sprite_scaled(0, 6 - p, 10, 1, 1, g_card_sprites[0], x, y + 0x18 - ((6 - p) * 48 + 3) / 6 / 2);
                else {
                    k1 = 6 - p;
                    gfx_draw_sprite_scaled(0, k1, 10, 1, 1, res_get(OLD(k3), 7), x, y + 0x18 - (k1 * 48 + 3) / 6 / 2);
                }
            } else {
                y18 = y + 0x18;
                if (p == 6) {
                    gfx_draw_res(0, x, y, k3 + 0x1e, 7);
                    pf_video_draw_line(x, y18, x + 0x79, y18, g_card_edge_colour);
                } else if (p > 6 && p < 12) {
                    p = 12 - p;
                    gfx_draw_res(0, x, y, k3 + 0x1e, 7);
                    if (!g_chargen_step && CUR(k3) == 1) gfx_draw_sprite_scaled(0, 6 - p, 6, 1, 1, g_card_sprites[k3], x, y18 - ((6 - p) * 48 + 3) / 6 / 2);
                    else if (k3 == 7 && CUR(k3) != 0x14) gfx_draw_sprite_scaled(0, 6 - p, 6, 1, 1, g_card_sprite_name, x, y + 0x18 - ((6 - p) * 48 + 3) / 6 / 2);
                    else if (INR(CUR(k3))) {
                        k1 = 6 - p;
                        gfx_draw_sprite_scaled(0, k1, 6, 1, 1, res_get(0x14, 7), x, y + 0x18 - (k1 * 48 + 3) / 6 / 2);
                        gfx_draw_sprite_scaled(1, k1, 6, 1, 1, res_get(CUR(k3), 1), x + 0x15, y + 0x18 - (k1 * 48 + 3) / 6 / 2);
                    } else {
                        k1 = 6 - p;
                        gfx_draw_sprite_scaled(0, k1, 6, 1, 1, res_get(CUR(k3), 7), x, y + 0x18 - (k1 * 48 + 3) / 6 / 2);
                    }
                } else if (p >= 12) {
                    if (!g_chargen_step && CUR(k3) == 1) gfx_draw_image(0, x, y, g_card_sprites[k3]);
                    else if (k3 == 7 && CUR(k3) != 0x14) gfx_draw_image(0, x, y, g_card_sprite_name);
                    else if (INR(CUR(k3))) {
                        gfx_draw_res(0, x, y, 0x14, 7);
                        x += 0x15;
                        gfx_draw_res_remap(0, x, y, CUR(k3), 1, g_grey_tables);
                    } else gfx_draw_res(0, x, y, CUR(k3), 7);
                }
            }
            } else {
                if (CUR(k3) == -1) continue;
                if (k3 == 7 && CUR(k3) != 0x14) gfx_draw_image(0, x, y, g_card_sprite_name);
                else if (INR(OLD(k3))) {
                    gfx_draw_res(0, x, y, 0x14, 7);
                    gfx_draw_res_remap(0, x + 0x15, y, CUR(k3), 1, g_grey_tables);
                } else gfx_draw_res_remap(0, x, y, CUR(k3), 7, g_fade_tables);
            }
        }
        if (step < 2) {
            if (g_caption_bottom != -1) {
                chargen_text_load(g_chargen_text_buf, g_caption_bottom);
                chargen_draw_card_label(0x114, 0x10c, 0x7a, 0x30, g_chargen_text_buf, 0, g_fade_tables);
            }
            if (g_caption_second != -1) {
                chargen_text_load(g_chargen_text_buf, g_caption_second);
                chargen_draw_card_label(0x114, 0xd7, 0x7a, 0x30, g_chargen_text_buf, 0, g_fade_tables);
            }
            cursor_copy_rect(PG, 0xec, 0, 0xa4, 0x140);
        } else {
            cursor_flip_page(PG);
            g_draw_page ^= 1;
        }
    }
    gfx_set_draw_page(g_draw_page);
    chargen_draw_cards();
    cursor_flip_page(PG);
    g_draw_page ^= 1;
}

#undef g_card_pos
#undef g_card_state
#undef g_card_sprites
#undef g_card_sprite_name
#undef gfx_draw_image
#undef PG
#undef CUR
#undef OLD
#undef INR
/* ---- from build/var/mod/parts/p110a4.c */
extern void chargen_draw_sheet_panel(int step); /* module prototype */
#define g_card_pos ((struct EMB *)g_card_pos)
extern void *mem_alloc(int), *res_get(int, int);
extern void gfx_set_draw_page(int), gfx_draw_resource_picture(int, int, int, int), gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int), cursor_flip_page(int);
extern void gfx_put_block(void *, int, int, int, int), gfx_get_block(void *, int, int, int, int), gfx_draw_image_clipped(int, int, int, void *), gfx_mirror_sprite(int, void *), mem_free(void *);
extern unsigned char g_flyer_frames[], g_flyer_flip[];

extern char g_chargen_msg[];
/* struct EMB: defined above */

/* struct VP: defined above */

struct SPR { char pad[4]; unsigned short w; unsigned char h; };
#define PG (*(int *)&g_draw_page)
void chargen_deal_cards(int arg)
{
    int tx; int j; int s; int sw[2]; int px0; int sh[2]; int sx[2]; int px; int sy[2]; int ty; struct SPR *spr; int e; int py0; int py; int k; void *buf[2]; int i;
    buf[0] = mem_alloc(0x3540);
    buf[1] = mem_alloc(0x3540);
    for (i = 0; i < 2; i++) {
        gfx_set_draw_page(g_draw_page);
        if (!g_chargen_step) gfx_draw_resource_picture(0, 0, 0x18, 7);
        gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
        gfx_draw_res(0, 5, 0, 0x2a, 7);
        text_draw_centred(5, 0, 0x140, g_chargen_msg, 1);
        for (e = 0; e < 9; e++) gfx_draw_res(0, g_card_pos[e].x, g_card_pos[e].y, e + 0x1e, 7);
        if (arg) chargen_draw_sheet_panel(arg);
        cursor_flip_page(PG);
        g_draw_page ^= 1;
    }
    res_get(0x15, 7);
    res_get(0x27, 7);
    res_get(0x28, 7);
    res_get(0x29, 7);
    for (k = 0; k < 9; k++) {
        if (g_card_next[k].v == -1) continue;
        py = 0xa0;
        py0 = 0xa0;
        px = -0x38;
        px0 = -0x38;
        ty = g_card_pos[k].y + 0x18;
        tx = g_card_pos[k].x + 0x3d;
        for (s = 0, j = 0; j < 12; j++) {
            gfx_set_draw_page(g_draw_page);
            if (j >= 2) gfx_put_block(buf[PG], sx[PG], sy[PG], sw[PG], sh[PG]);
            spr = res_get(g_flyer_frames[s], 7);
            if (g_flyer_flip[s]) gfx_mirror_sprite(0, spr);
            sx[PG] = px - spr->w / 2;
            sy[PG] = py - spr->h * 2;
            sw[PG] = spr->w;
            sh[PG] = spr->h * 8;
            gfx_get_block(buf[PG], sx[PG], sy[PG], sw[PG], sh[PG]);
            gfx_draw_image_clipped(0, sx[PG], sy[PG], spr);
            if (g_flyer_flip[s]) gfx_mirror_sprite(0, spr);
            s = (s + 1) % 12;
            py = py0 + ((ty - py0) * (j + 1) + 6) / 12;
            px = px0 + ((tx - px0) * (j + 1) + 6) / 12;
            cursor_flip_page(PG);
            g_draw_page ^= 1;
        }
        gfx_set_draw_page(g_draw_page);
        gfx_put_block(buf[PG], sx[PG], sy[PG], sw[PG], sh[PG]);
        gfx_draw_res(0, g_card_pos[k].x, g_card_pos[k].y, 0x15, 7);
        cursor_flip_page(PG);
        g_draw_page ^= 1;
        gfx_set_draw_page(g_draw_page);
        gfx_put_block(buf[PG], sx[PG], sy[PG], sw[PG], sh[PG]);
        gfx_draw_res(0, g_card_pos[k].x, g_card_pos[k].y, 0x15, 7);
        cursor_flip_page(PG);
        g_draw_page ^= 1;
    }
    mem_free(buf[0]);
    mem_free(buf[1]);
}

#undef g_card_pos
#undef PG
/* ---- from build/var/mod/parts/p11464.c */
extern void chargen_text_load(char *buf, int k); /* module prototype */
extern void chargen_flip_cards(int lo, int hi); /* module prototype */
extern void chargen_deal_cards(int arg); /* module prototype */
/* chargen_setup_screen: set up a menu screen: eleven button slots (sprite, state), the status message, draw the screen and highlight the buttons */
char *strcpy(char *, const char *);
/* struct B: defined above */
extern struct B g_card_state[];
extern char g_chargen_msg[], *g_msg_click_accept;
extern int g_face_res_base;

extern void *res_get(int, int);
void chargen_setup_screen(int scr, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9, int b10, int msg)
{
    int i, k;
    for (i = 0; i < 11; i++) g_card_state[i].state = 0x15;
    g_card_state[0].spr = b0; g_card_state[1].spr = b1; g_card_state[2].spr = b2; g_card_state[3].spr = b3;
    g_card_state[4].spr = b4; g_card_state[5].spr = b5; g_card_state[6].spr = b6; g_card_state[7].spr = b7;
    g_card_state[8].spr = b8; g_card_state[9].spr = b9; g_card_state[10].spr = b10;
    if (msg == -1) g_chargen_msg[0] = 0;
    else if (msg == 0x2b) strcpy(g_chargen_msg, g_msg_click_accept);
    else chargen_text_load(g_chargen_msg, msg);
    chargen_deal_cards(scr);
    for (k = 0; k < 9; k++)
        if (g_card_state[k].spr != -1 && g_card_state[k].spr > 10) {
            if (g_card_state[k].spr >= g_face_res_base && g_face_res_base + 0x2e > g_card_state[k].spr) res_get(g_card_state[k].spr, 1);
            else res_get(g_card_state[k].spr, 7);
        }
    if (g_chargen_step < 2) chargen_flip_cards(2, 4);
    else if (g_chargen_step != 6) chargen_flip_cards(0, 6);
    else chargen_flip_cards(6, 9);
}

/* ---- from build/var/mod/parts/p115b0.c */
extern void chargen_draw_sheet_panel(int step); /* module prototype */
#define g_card_pos ((struct EMB *)g_card_pos)
#define g_card_sprites ((void **)g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void *mem_alloc(int), *res_get(int, int);
extern void cursor_sync_pages(void), gfx_set_draw_page(int), gfx_draw_image_remap(int, int, int, void *, void *), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), cursor_flip_page(int), cursor_flip_page_copy(int);
extern void gfx_draw_res(int, int, int, int, int), gfx_get_block(void *, int, int, int, int), gfx_put_block(void *, int, int, int, int), mem_free(void *), gfx_draw_resource_picture(int, int, int, int);
extern unsigned char g_fade_tables[], g_grey_tables[];
extern int g_face_res_base;

/* struct EMB: defined above */

/* struct VP: defined above */

#define PG (*(int *)&g_draw_page)
void chargen_pick_card_anim(int sel, int tx, int ty, int arg)
{
    int y0; int px[2]; int x0; void *buf[2]; int f, k, x, y; int py[2];
    cursor_sync_pages();
    for (f = 0; f < 5; f++) {
        gfx_set_draw_page(g_draw_page);
        for (k = 0; k < 9; k++) {
            if (k == sel || g_card_next[k].v == -1) continue;
            if (!g_chargen_step) gfx_draw_image_remap(0, g_card_pos[k].x, g_card_pos[k].y, g_card_sprites[k], g_fade_tables + f * 256);
            else if (k == 7) gfx_draw_image_remap(0, g_card_pos[k].x, g_card_pos[k].y, g_card_sprite_name, g_fade_tables + f * 256);
            else if (g_card_next[k].v >= g_face_res_base && g_face_res_base + 0x2e > g_card_next[k].v) {
                gfx_draw_res_remap(0, g_card_pos[k].x, g_card_pos[k].y, 0x14, 7, g_fade_tables + f * 256);
                gfx_draw_image_remap(0, g_card_pos[k].x + 0x15, g_card_pos[k].y, res_get(g_card_next[k].v, 1), g_grey_tables + f * 256);
            } else gfx_draw_res_remap(0, g_card_pos[k].x, g_card_pos[k].y, g_card_next[k].v, 7, g_fade_tables + f * 256);
        }
        cursor_flip_page(PG);
        g_draw_page ^= 1;
    }
    for (f = 4; f >= 0; f--) {
        gfx_set_draw_page(g_draw_page);
        for (k = 0; k < 9; k++) {
            if (k == sel || g_card_next[k].v == -1) continue;
            gfx_draw_res_remap(0, g_card_pos[k].x, g_card_pos[k].y, k + 0x1e, 7, g_fade_tables + f * 256);
        }
        if (f == 0) cursor_flip_page_copy(PG);
        else cursor_flip_page(PG);
        g_draw_page ^= 1;
    }
    if (sel == -1) return;
    buf[0] = mem_alloc(0x1e80);
    buf[1] = mem_alloc(0x1e80);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, g_card_pos[sel].x, g_card_pos[sel].y, sel + 0x1e, 7);
    x0 = x = g_card_pos[sel].x;
    y0 = y = g_card_pos[sel].y;
    gfx_get_block(buf[0], x, y, 0x7a, 0x30);
    gfx_get_block(buf[1], x, y, 0x7a, 0x30);
    px[0] = px[1] = x;
    py[0] = py[1] = y;
    for (f = 0; f <= 8; f++) {
        gfx_set_draw_page(g_draw_page);
        gfx_put_block(buf[PG], px[PG], py[PG], 0x7a, 0x30);
        px[PG] = x;
        py[PG] = y;
        gfx_get_block(buf[PG], x, y, 0x7a, 0x30);
        if (g_card_next[sel].v >= g_face_res_base && g_face_res_base + 0x2e > g_card_next[sel].v) {
            gfx_draw_image(0, px[PG], py[PG], res_get(0x14, 7));
            gfx_draw_image(0, px[PG] + 0x15, py[PG], res_get(g_card_next[sel].v, 1));
        } else gfx_draw_image(0, px[PG], py[PG], res_get(g_card_next[sel].v, 7));
        x = x0 + ((tx - x0) * (f + 1) + 4) / 8;
        y = y0 + ((ty - y0) * (f + 1) + 4) / 8;
        cursor_flip_page(PG);
        g_draw_page ^= 1;
    }
    mem_free(buf[0]);
    mem_free(buf[1]);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
    chargen_draw_sheet_panel(arg);
    cursor_flip_page_copy(PG);
    g_draw_page ^= 1;
}

#undef g_card_pos
#undef g_card_sprites
#undef g_card_sprite_name
#undef gfx_draw_image
#undef PG
/* ---- from build/var/mod/parts/p11a04.c */
extern void chargen_text_load(char *buf, int k); /* module prototype */
extern void chargen_draw_card_label(int x, int y, int w, int col, char *s, int mode, unsigned char *tbl); /* module prototype */
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
#define M000367f8_eu ((char *)g_chargen_party)
#define M0003680a_eu (*(signed char *)&g_chargen_party_face)
#define M0003680b_eu (*(unsigned char *)&g_chargen_party_sex)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
/* chargen_build_member_cards: rebuild the two portrait cards (empty slot text or the character's face and name) as grabbed sprites, saving and restoring the screen under them */
extern void res_sprite_free(void *), gfx_set_draw_page(int), gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern void *g_member_card_0, *g_member_card_1;
#define g_chargen_party1_sex (*(unsigned char *)((char *)&g_chargen_party + 603)) /* STANDIN: view, g_chargen_party + 0x25b */
extern unsigned char g_chargen_made_1, g_fade_tables[];
#define g_chargen_party1_face (*(signed char *)((char *)&g_chargen_party + 602)) /* STANDIN: view, g_chargen_party + 0x25a */

#define g_chargen_party1_name ((char *)((char *)&g_chargen_party + 584)) /* STANDIN: view, g_chargen_party + 0x248 */
extern char g_chargen_text_buf[];
extern int g_face_res_base;
void chargen_build_member_cards(void)
{
    void *save;
    if (g_member_card_0) {
        res_sprite_free(g_member_card_0);
        g_member_card_0 = 0;
    }
    if (g_member_card_1) {
        res_sprite_free(g_member_card_1);
        g_member_card_1 = 0;
    }
    gfx_set_draw_page(g_draw_page);
    save = gfx_grab_sprite(0, 0, 0x7a, 0x30, 0xff);
    if (!g_chargen_made) {
        chargen_text_load(g_chargen_text_buf, 0);
        chargen_draw_card_label(0, 0, 0x7a, 0x30, g_chargen_text_buf, 0, g_fade_tables);
    } else {
        gfx_draw_res(0, 0, 0, 0x14, 7);
        gfx_draw_res(0, 0x15, 0, M0003680a_eu + g_face_res_base + M0003680b_eu * 0x17, 1);
        text_draw_centred(2, 0, 0x30, M000367f8_eu, 0);
    }
    g_member_card_0 = gfx_grab_sprite(0, 0, 0x7a, 0x30, 0xff);
    if (!g_chargen_made_1) {
        chargen_text_load(g_chargen_text_buf, 0);
        chargen_draw_card_label(0, 0, 0x7a, 0x30, g_chargen_text_buf, 0, g_fade_tables);
    } else {
        gfx_draw_res(0, 0, 0, 0x14, 7);
        gfx_draw_res(0, 0x15, 0, g_chargen_party1_face + g_face_res_base + g_chargen_party1_sex * 0x17, 1);
        text_draw_centred(2, 0, 0x30, g_chargen_party1_name, 0);
    }
    g_member_card_1 = gfx_grab_sprite(0, 0, 0x7a, 0x30, 0xff);
    gfx_draw_image(0, 0, 0, save);
    res_sprite_free(save);
}

#undef g_chargen_made
#undef M000367f8_eu
#undef M0003680a_eu
#undef M0003680b_eu
#undef gfx_draw_image
/* ---- from build/var/mod/parts/p11bd4.c */
extern int chargen_wait_choice(void); /* module prototype */
extern void chargen_draw_sheet_panel(int step); /* module prototype */
extern void chargen_flip_cards(int lo, int hi); /* module prototype */
extern void chargen_build_member_cards(void); /* module prototype */
/* chargen_review_member: the "start the adventure?" screen: show the party sheet, wait for yes (4: finish creation) or no (3), then restore the cursor shapes */
extern void gfx_set_draw_page(int), cursor_flip_page_copy_rect(int, int, int, int, int); 
#define M00036808_eu ((short *)((char *)&g_chargen_party_flags)) /* STANDIN: the first bytes of the object */
extern int g_chargen_slot; extern unsigned char g_chargen_made[]; 
void chargen_review_member(void) { int done, r; g_card2_old = g_card2_next; g_card3_old = g_card3_next; g_card2_next = 0x2f; g_card3_next = 0x30; chargen_flip_cards(0, 6); gfx_set_draw_page(g_draw_page); chargen_draw_sheet_panel(6); cursor_flip_page_copy_rect(*(int *)&g_draw_page, 0xc8, 0, 0xc8, 0x140); g_draw_page ^= 1; done = 0; do { r = chargen_wait_choice(); switch (r) { case 4: *(short *)((char *)M00036808_eu + g_chargen_slot * 0x248) = 0x8000; g_chargen_made[g_chargen_slot] = 0; g_caption_bottom = 2; case 3: done = 1; } } while (!done); g_card2_old = g_card2_next; g_card3_old = g_card3_next; g_card2_next = 1; g_card3_next = 1; chargen_build_member_cards(); chargen_flip_cards(0, 6); }

/* ---- from build/var/mod/parts/p11cd0.c */
extern int chargen_wait_choice(void); /* module prototype */
extern void chargen_setup_screen(int scr, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9, int b10, int msg); /* module prototype */
extern void chargen_pick_card_anim(int sel, int tx, int ty, int arg); /* module prototype */
extern void chargen_build_member_cards(void); /* module prototype */
extern void chargen_review_member(void); /* module prototype */
/* chargen_step_select_member: character creation menu: pick member slot 1 or 2 (start the adventure when it is already made, else start making it), or leave */
extern void res_sprite_free(void *); 
#define g_chargen_party_inv_tail (*(unsigned char (*)[])((char *)&g_chargen_party + 98)) /* STANDIN: view, g_chargen_party + 0x62 */

#define g_chargen_party_runtime0 ((int *)((char *)&g_chargen_party_inv_tail + 169)) /* STANDIN: view, g_chargen_party_inv_tail + 0xa9 */
#define g_chargen_party_runtime1 ((int *)((char *)&g_chargen_party_inv_tail + 173)) /* STANDIN: view, g_chargen_party_inv_tail + 0xad */
extern int g_chargen_slot; extern unsigned char g_chargen_made[], g_chargen_made_1;  extern void *g_member_card_0, *g_member_card_1;
void chargen_step_select_member(void) { int done, k; unsigned r; chargen_build_member_cards(); if (g_chargen_made[0] && g_chargen_made_1) chargen_setup_screen(0, -1, -1, 1, 1, -1, -1, -1, -1, -1, 1, -1, -1); else chargen_setup_screen(0, -1, -1, 1, 1, -1, -1, -1, -1, -1, 2, -1, -1); done = 0; do { r = chargen_wait_choice(); if (r > 0) { if (r >= 3 && r <= 4) { k = r - 3; g_chargen_slot = k; if (g_chargen_made[k]) chargen_review_member(); else { chargen_pick_card_anim(-1, -1, -1, -1); ++g_chargen_step; g_chargen_slot = k; k *= 0x248; *(int *)((char *)g_chargen_party_runtime0 + k) = 0; *(int *)((char *)g_chargen_party_runtime1 + k) = 0; done = 1; } } } else { g_chargen_slot = -1; done = 1; } } while (!done); if (g_member_card_0) { res_sprite_free(g_member_card_0); g_member_card_0 = 0; } if (g_member_card_1) { res_sprite_free(g_member_card_1); g_member_card_1 = 0; } }

/* ---- from build/var/mod/parts/p11dd8.c */
extern int chargen_wait_choice(void); /* module prototype */
extern void chargen_setup_screen(int scr, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9, int b10, int msg); /* module prototype */
extern void chargen_pick_card_anim(int sel, int tx, int ty, int arg); /* module prototype */
#define gfx_get_block ((void (*)(unsigned char *, int, int, int, int))gfx_get_block)
struct SR { short size, n, w; unsigned char hb, flag; unsigned char data[1]; };
extern int g_chargen_slot; 
extern void gfx_vline(int, int, int, int), gfx_hline(int, int, int, int);

/* chargen_step_sex @ 00011dd8: alignment choice screen (buttons 3 and 4) for the current character, or step back */
void chargen_step_sex(void) { unsigned k; int done; chargen_setup_screen(0, -1, -1, 0xc, 0xd, -1, -1, -1, -1, -1, 8, -1, 0x26); done = 0; do { k = chargen_wait_choice(); if (k > 0) { if (k >= 3 && k <= 4) { g_chargen_party[g_chargen_slot].sex = k - 3; ++g_chargen_step; chargen_pick_card_anim(k - 1, 0x114, 3, 1); done = 1; } } else { (*(int *)((char *)&g_chargen_slot + 4))--; /* STANDIN: plain view of g_chargen_step through its neighbour: dec dword ptr */ chargen_pick_card_anim(-1, -1, -1, -1); done = 1; } } while (!done); }

#undef gfx_get_block
/* ---- from build/var/mod/parts/p11e64.c */
extern int chargen_wait_choice(void); /* module prototype */
extern void chargen_setup_screen(int scr, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9, int b10, int msg); /* module prototype */
extern void chargen_pick_card_anim(int sel, int tx, int ty, int arg); /* module prototype */
#define gfx_draw_image_remap ((void (*)(int, int, int, int, int))gfx_draw_image_remap)
struct CHR { char b[0x248]; };
extern unsigned char *g_text_font; extern int g_text_colour_map_ptr, g_text_col, g_text_row, g_chargen_slot; 
extern unsigned char *res_get(int, int); extern void gfx_draw_image(int, int, int, int);
 
/* chargen_step_race @ 00011e64: class choice screen for the current character: store the pick (or step back) */
void chargen_step_race(void) { int k, done; chargen_setup_screen(1, 0, 1, 2, 3, 4, 5, -1, -1, -1, 9, -1, 0x27); done = 0; do { k = chargen_wait_choice(); if (k) { g_chargen_party[g_chargen_slot].race = k - 1; ++g_chargen_step; chargen_pick_card_anim(k - 1, 0x114, 0x38, 2); done = 1; } else { (*(int *)((char *)&g_chargen_slot + 4))--; /* STANDIN: plain view of g_chargen_step through its neighbour: dec dword ptr */ chargen_pick_card_anim(-1, -1, -1, -1); done = 1; } } while (!done); }

#undef gfx_draw_image_remap
/* ---- from build/var/mod/parts/p11ee4.c */
/* chargen_swap_bytes */
void chargen_swap_bytes(char *a, char *b) { char t = *a; *a = *b; *b = t; }

/* ---- from build/var/mod/parts/p11f24.c */
extern void chargen_swap_bytes(char *a, char *b); /* module prototype */
#define M000367f8_eu ((struct CH *)g_chargen_party)
/* chargen_order_classes @ 00011f24: put the classes of the current character into the canonical multi-class order */
extern int g_chargen_slot; struct CH { char pad[0x15]; signed char cls[3]; char rest[0x248 - 0x18]; };


void chargen_order_classes(void)
{
    signed char k;
    if (M000367f8_eu[g_chargen_slot].cls[1] == -1) k = M000367f8_eu[g_chargen_slot].cls[0];
    else if (M000367f8_eu[g_chargen_slot].cls[2] == -1) {
        if (M000367f8_eu[g_chargen_slot].cls[0] == 0) {
            if (M000367f8_eu[g_chargen_slot].cls[1] == 5) k = 6;
            if (M000367f8_eu[g_chargen_slot].cls[1] == 3) k = 7;
            if (M000367f8_eu[g_chargen_slot].cls[1] == 4) k = 8;
        }
        if (M000367f8_eu[g_chargen_slot].cls[0] == 5) {
            if (M000367f8_eu[g_chargen_slot].cls[1] == 0) k = 6;
            if (M000367f8_eu[g_chargen_slot].cls[1] == 3) k = 9;
            if (M000367f8_eu[g_chargen_slot].cls[1] == 4) k = 12;
        }
        if (M000367f8_eu[g_chargen_slot].cls[0] == 2) k = 10;
        if (M000367f8_eu[g_chargen_slot].cls[0] == 3) {
            if (M000367f8_eu[g_chargen_slot].cls[1] == 0) k = 7;
            if (M000367f8_eu[g_chargen_slot].cls[1] == 5) k = 9;
            if (M000367f8_eu[g_chargen_slot].cls[1] == 4) k = 11;
            if (M000367f8_eu[g_chargen_slot].cls[1] == 2) k = 10;
        }
        if (M000367f8_eu[g_chargen_slot].cls[0] == 4) {
            if (M000367f8_eu[g_chargen_slot].cls[1] == 0) k = 8;
            if (M000367f8_eu[g_chargen_slot].cls[1] == 3) k = 11;
            if (M000367f8_eu[g_chargen_slot].cls[1] == 5) k = 12;
        }
    } else {
        if (M000367f8_eu[g_chargen_slot].cls[0] == 5 || M000367f8_eu[g_chargen_slot].cls[1] == 5 || M000367f8_eu[g_chargen_slot].cls[2] == 5) k = 13;
        else k = 14;
    }
    switch (k) {
    case 6: case 7: case 8:
        if (M000367f8_eu[g_chargen_slot].cls[0] != 0) chargen_swap_bytes(&M000367f8_eu[g_chargen_slot].cls[0], &M000367f8_eu[g_chargen_slot].cls[1]);
        break;
    case 9: case 10: case 11:
        if (M000367f8_eu[g_chargen_slot].cls[0] != 3) chargen_swap_bytes(&M000367f8_eu[g_chargen_slot].cls[0], &M000367f8_eu[g_chargen_slot].cls[1]);
        break;
    case 12:
        if (M000367f8_eu[g_chargen_slot].cls[0] != 4) chargen_swap_bytes(&M000367f8_eu[g_chargen_slot].cls[0], &M000367f8_eu[g_chargen_slot].cls[1]);
        break;
    case 13:
        M000367f8_eu[g_chargen_slot].cls[0] = 0; M000367f8_eu[g_chargen_slot].cls[1] = 4; M000367f8_eu[g_chargen_slot].cls[2] = 5;
        break;
    case 14:
        M000367f8_eu[g_chargen_slot].cls[0] = 0; M000367f8_eu[g_chargen_slot].cls[1] = 4; M000367f8_eu[g_chargen_slot].cls[2] = 3;
        break;
    }
}

#undef M000367f8_eu
/* ---- from build/var/mod/parts/p12198.c */
void *memset(void *, int, unsigned);
extern int g_chargen_slot;

#define g_chargen_party_class1 ((signed char *)((char *)&g_chargen_party + 22)) /* STANDIN: view, g_chargen_party + 0x16 */
extern signed char g_race_class_allowed[], g_race_class2_allowed[];
#define R g_chargen_party[g_chargen_slot].race
#define C0 g_chargen_party[g_chargen_slot].cls[0]
#define C1 g_chargen_party[g_chargen_slot].cls[1]
int chargen_allowed_classes(int *f, int mode)
{
    int k, ok;
    if (mode == 0) {
        for (k = 0; k < 6; k++) f[k] = g_race_class_allowed[R * 6 + k];
        ok = 0;
        for (k = 0; k < 6; k++)
            if (f[k]) ok = 1;
    } else if (mode == 1) {
        for (k = 0; k < 6; k++) f[k] = g_race_class2_allowed[R * 36 + C0 * 6 + k];
        ok = 0;
        for (k = 0; k < 6; k++)
            if (f[k]) ok = 1;
        return ok;
    } else if (mode == 2) {
        memset(f, 0, 0x18);
        ok = 0;
        if (R == 5) {
            if (C0 == 0) {
                if (C1 == 4) f[5] = 1;
                if (C1 == 5) f[4] = 1;
            }
            if (C0 == 4) {
                if (C1 == 0) f[5] = 1;
                if (C1 == 5) f[0] = 1;
            }
            if (C0 == 5) {
                if (C1 == 4) f[0] = 1;
                if (C1 == 0) f[4] = 1;
            }
        } else if (R == 1) {
            if (C0 == 0) {
                if (C1 == 4) {
                    f[5] = 1;
                    f[3] = 1;
                }
                if (C1 == 5) f[4] = 1;
                if (C1 == 3) f[4] = 1;
            }
            if (C0 == 4) {
                if (C1 == 0) {
                    f[5] = 1;
                    f[3] = 1;
                }
                if (C1 == 5) f[0] = 1;
                if (C1 == 3) f[0] = 1;
            }
            if (C0 == 5) {
                if (C1 == 4) f[0] = 1;
                if (C1 == 0) {
                    f[4] = 1;
                    f[3] = 1;
                }
            }
            if (C0 == 3) {
                if (C1 == 4) f[0] = 1;
                if (C1 == 0) f[4] = 1;
            }
        }
        for (k = 0; k < 6; k++)
            if (f[k]) ok = 1;
    }
    return ok;
}

#undef R
#undef C0
#undef C1
/* ---- from build/var/mod/parts/p124d4.c */
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
/* chargen_slide_card: slide a button card to (tx, ty) in nine steps, double-buffering the background under it */
/* struct P: defined above */
/* struct B: defined above */
extern struct P g_card_pos[];
extern struct B g_card_state[];

#define PG (*(int *)&g_draw_page)
extern void cursor_sync_pages(void), gfx_set_draw_page(int), gfx_draw_res(int, int, int, int, int), gfx_get_block(void *, int, int, int, int), gfx_put_block(void *, int, int, int, int), cursor_flip_page(int), mem_free(void *);
extern void *mem_alloc(int), *res_get(int, int);
void chargen_slide_card(int btn, int tx, int ty)
{
    void *buf[2];
    int px[2];
    int py[2];
    int dx, dy;
    int x, y, k;
    cursor_sync_pages();
    buf[0] = mem_alloc(0x1e80);
    buf[1] = mem_alloc(0x1e80);
    gfx_set_draw_page(g_draw_page);
    gfx_draw_res(0, g_card_pos[btn].x, g_card_pos[btn].y, btn + 0x1e, 7);
    x = g_card_pos[btn].x;
    y = g_card_pos[btn].y;
    gfx_get_block(buf[0], x, y, 0x7a, 0x30);
    gfx_get_block(buf[1], x, y, 0x7a, 0x30);
    px[0] = px[1] = x;
    py[0] = py[1] = y;
    dx = (tx - x) / 8;
    dy = (ty - y) / 8;
    for (k = 0; k <= 8; k++) {
        gfx_set_draw_page(g_draw_page);
        gfx_put_block(buf[PG], px[PG], py[PG], 0x7a, 0x30);
        px[PG] = x;
        py[PG] = y;
        gfx_get_block(buf[PG], x, y, 0x7a, 0x30);
        gfx_draw_image(0, px[PG], py[PG], res_get(g_card_state[btn].spr, 7));
        y += dy;
        x += dx;
        cursor_flip_page(PG);
        g_draw_page ^= 1;
    }
    mem_free(buf[0]);
    mem_free(buf[1]);
}

#undef gfx_draw_image
#undef PG
/* ---- from build/var/mod/parts/p1266c.c */
extern int chargen_wait_choice(void); /* module prototype */
extern void chargen_draw_sheet_panel(int step); /* module prototype */
extern void chargen_flip_cards(int lo, int hi); /* module prototype */
extern void chargen_setup_screen(int scr, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9, int b10, int msg); /* module prototype */
extern void chargen_pick_card_anim(int sel, int tx, int ty, int arg); /* module prototype */
extern void chargen_order_classes(void); /* module prototype */
extern int chargen_allowed_classes(int *f, int mode); /* module prototype */
extern void chargen_slide_card(int btn, int tx, int ty); /* module prototype */
#define g_card_state ((struct BT *)g_card_state)
#define M0003680d_eu ((unsigned char *)g_chargen_party_class0)
struct BT { int a, b; };
extern int g_chargen_slot;  
extern int cursor_poll_buttons(void);
extern void gfx_set_draw_page(int), gfx_draw_resource_picture(int, int, int, int);
/* chargen_step_class @ 0001266c: class choice screen for up to three classes (multi-class): each slot offers the classes still allowed; Esc steps back a slot or leaves, Done (0xff) accepts what has been picked */
void chargen_step_class(void)
{
    int b[6]; int k, shown; int i; int j; int res; int slot; int state; int m;
    k = 0;
    res = 0;
    shown = res;
    for (i = 0; i < 3; i++) M0003680d_eu[g_chargen_slot * 0x248 + i] = 0xff;
    state = 0;
    for (slot = 0; slot < 3 && res != -1 && !state; slot++) {
        if (!chargen_allowed_classes(b, slot)) break;
        for (m = 0; m < 6; m++) {
            if (b[m]) b[m] = m + 6;
            else b[m] = 0x15;
        }
        if (shown) {
            if (slot) chargen_slide_card(k - 1, 0x114, 0x6d);
            for (j = 0; j < 6; j++) {
                if (b[j] != 0x15) {
                    if (!slot) {
                        g_card_state[j].a = g_card_state[j].b;
                        g_card_state[j].b = b[j];
                    } else {
                        g_card_state[j].b = b[j];
                        g_card_state[j].a = b[j];
                    }
                } else {
                    g_card_state[j].a = g_card_state[j].b;
                    g_card_state[j].b = 0x15;
                }
            }
            gfx_set_draw_page(g_draw_page);
            gfx_draw_resource_picture(0xc8, 0, 0x19, 7);
            chargen_draw_sheet_panel(3);
            g_caption_bottom = 0xb;
            g_caption_second = 3;
            chargen_flip_cards(0, 6);
        } else {
            chargen_setup_screen(3, b[0], b[1], b[2], b[3], b[4], b[5], -1, -1, -1, 0xa, -1, 0x28);
            shown = 1;
        }
        while (cursor_poll_buttons()) ;
        state = 0;
        do {
            k = chargen_wait_choice();
            if (k && k != 0xff) {
                if (b[k - 1] != 0x15) {
                    M0003680d_eu[g_chargen_slot * 0x248 + slot] = k - 1;
                    res = 1;
                    state = res;
                }
            } else if (k == 0xff && slot) {
                res = 1;
                state = 2;
            } else if (k == 0) {
                if (slot) {
                    for (i = 0; i < 3; i++) M0003680d_eu[g_chargen_slot * 0x248 + i] = 0xff;
                    slot = -1;
                } else res = -1;
                state = 1;
            }
        } while (!state);
        state--;
    }
    if (k && k != 0xff) chargen_pick_card_anim(k - 1, 0x114, 0x6d, 3);
    else chargen_pick_card_anim(-1, -1, -1, -1);
    g_chargen_step += res;
    if (res == 1) chargen_order_classes();
}

#undef g_card_state
#undef M0003680d_eu
/* ---- from build/var/mod/parts/p128e4.c */
#define M0003680d_eu ((unsigned char *)g_chargen_party_class0)
#define M0003680e_eu ((unsigned char *)g_chargen_party_class1)
/* chargen_allowed_alignments */
#define g_chargen_party_class2 ((unsigned char *)((char *)&g_chargen_party + 23)) /* STANDIN: view, g_chargen_party + 0x17 */
void *memset(void *, int, unsigned); extern int g_chargen_slot; 
void chargen_allowed_alignments(int *f) { int k; for (k = 0; k < 6; k++) f[k] = 1; if (M0003680d_eu[g_chargen_slot * 0x248] == 1) { memset(f, 0, 0x18); f[0] = 1; return; } if (M0003680d_eu[g_chargen_slot * 0x248] == 5 || M0003680e_eu[g_chargen_slot * 0x248] == 5 || g_chargen_party[g_chargen_slot].cls[2] == 5) f[0] = 0; if (M0003680d_eu[g_chargen_slot * 0x248] == 2 || M0003680e_eu[g_chargen_slot * 0x248] == 2) { f[1] = 0; f[3] = 0; f[5] = 0; } }

#undef M0003680d_eu
#undef M0003680e_eu
/* ---- from build/var/mod/parts/p12994.c */
extern int chargen_wait_choice(void); /* module prototype */
extern void chargen_setup_screen(int scr, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9, int b10, int msg); /* module prototype */
extern void chargen_pick_card_anim(int sel, int tx, int ty, int arg); /* module prototype */
extern void chargen_allowed_alignments(int *f); /* module prototype */
extern int g_chargen_slot; 
 
/* chargen_step_alignment @ 00012994: race choice screen: the six race buttons (greyed, 0x15, where the class rules them out); store the pick or step back */
void chargen_step_alignment(void)
{
    int b[6]; int i, k, done;
    chargen_allowed_alignments(b);
    for (i = 0; i < 6; i++) {
        if (b[i]) b[i] = i + 0xe;
        else b[i] = 0x15;
    }
    chargen_setup_screen(3, b[0], b[1], b[2], b[3], b[4], b[5], -1, -1, -1, 0xc, -1, 0x29);
    done = 0;
    do {
        k = chargen_wait_choice();
        if (k) {
            if (b[k - 1] != 0x15) {
                g_chargen_party[g_chargen_slot].alignment = k - 1;
                ++g_chargen_step;
                chargen_pick_card_anim(k - 1, 0x114, 0xa2, 4);
                done = 1;
            }
        } else {
            (*(int *)((char *)&g_chargen_slot + 4))--; /* STANDIN: plain view of g_chargen_step through its neighbour: dec dword ptr */
            chargen_pick_card_anim(-1, -1, -1, -1);
            done = 1;
        }
    } while (!done);
}

/* ---- from build/var/mod/parts/p12a64.c */
extern int chargen_hit_test(int x, int y); /* module prototype */
extern void chargen_flip_cards(int lo, int hi); /* module prototype */
extern void chargen_setup_screen(int scr, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9, int b10, int msg); /* module prototype */
extern void chargen_pick_card_anim(int sel, int tx, int ty, int arg); /* module prototype */
#define g_card_state ((struct BT *)g_card_state)
#define M00037138_eu (*(int *)&g_draw_page)
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
/* chargen_step_portrait @ 00012a64: portrait selection for the current character: six portraits per page (three pages), the other character's portrait and slot 17 are not offered; 0xff turns the page, Esc goes back */
/* struct BT: defined above */ struct XY { int x, y; };
extern int g_chargen_slot, g_face_res_base; extern short g_cursor_drawn_x, g_cursor_drawn_y;
extern unsigned char g_chargen_made[], g_grey_tables[];   
extern void gfx_draw_res(int, int, int, int, int);
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *), cursor_copy_rect(int, int, int, int, int);
extern int cursor_poll_buttons(void);
void chargen_step_portrait(void)
{
    int page; int x; int y; int hit; int g; int prev; int state; char ok[6]; int first; int k;
    first = 1;
    page = 0;
    state = 0;
    g = g_chargen_party[g_chargen_slot].sex;
    while (!state) {
        gfx_set_draw_page(M00037138_eu);
        if (!first) for (k = 0; k < 6; k++) g_card_state[k].a = g_card_state[k].b;
        for (k = 0; k < 6; k++) {
            if (g_chargen_party_sex[(g_chargen_slot ^ 1) * 0x248] == g && g_chargen_made[g_chargen_slot ^ 1] && g_chargen_party_face[(g_chargen_slot ^ 1) * 0x248] == page + k) {
                g_card_state[k].b = 0x15;
                ok[k] = 0;
            } else if (page + k == 0x11) {
                g_card_state[k].b = 0x15;
                ok[k] = 0;
            } else {
                g_card_state[k].b = g * 0x17 + g_face_res_base + k + page;
                ok[k] = 1;
            }
        }
        if (first) {
            chargen_setup_screen(4, g_card_state[0].b, g_card_state[1].b, g_card_state[2].b, g_card_state[3].b, g_card_state[4].b, g_card_state[5].b, -1, -1, -1, 0xd, 4, 0x2a);
            first = 0;
        } else chargen_flip_cards(0, 6);
        while (cursor_poll_buttons()) ;
        state = 0;
        for (;;) {
            prev = -1;
            while (!cursor_poll_buttons()) {
                x = g_cursor_drawn_x; y = g_cursor_drawn_y; hit = chargen_hit_test(x, y);
                if (prev == hit) continue;
                gfx_set_draw_page(M00037138_eu);
                if (prev > 0 && prev != 0xff && ok[prev - 1]) {
                    gfx_draw_res(0, g_card_pos_by_hit[prev].x, g_card_pos_by_hit[prev].y, 0x14, 7);
                    gfx_draw_res_remap(0, g_card_pos_by_hit[prev].x + 0x15, g_card_pos_by_hit[prev].y, g * 0x17 + g_face_res_base + prev - 1 + page, 1, g_grey_tables);
                    cursor_copy_rect(M00037138_eu, g_card_pos_by_hit[prev].x + 0x15, g_card_pos_by_hit[prev].y, 0x50, 0x30);
                }
                if (hit > 0 && hit != 0xff && ok[hit - 1]) {
                    gfx_draw_res(0, g_card_pos_by_hit[hit].x, g_card_pos_by_hit[hit].y, 0x14, 7);
                    gfx_draw_res(0, g_card_pos_by_hit[hit].x + 0x15, g_card_pos_by_hit[hit].y, g * 0x17 + g_face_res_base + hit - 1 + page, 1);
                    cursor_copy_rect(M00037138_eu, g_card_pos_by_hit[hit].x + 0x15, g_card_pos_by_hit[hit].y, 0x50, 0x30);
                }
                prev = hit;
            }
            x = g_cursor_drawn_x; y = g_cursor_drawn_y; hit = chargen_hit_test(x, y);
            if (hit < 0) continue;
            if (hit != 0 && hit != 0xff) {
                if (ok[hit - 1]) {
                    g_chargen_party[g_chargen_slot].face = page + (hit - 1);
                    chargen_pick_card_anim(hit - 1, 0x114, 0xd7, 5);
                    state = 2;
                    ++g_chargen_step;
                }
            } else if (hit == 0xff) {
                page = (page + 6) % 0x12;
                state = 1;
            } else if (hit == 0) {
                (*(int *)((char *)&g_chargen_slot + 4))--; /* STANDIN: plain view of g_chargen_step through its neighbour: dec dword ptr */
                chargen_pick_card_anim(-1, -1, -1, -1);
                state = 2;
            }
            if (state) break;
        }
        state--;
    }
}

#undef g_card_state
#undef M00037138_eu
#undef gfx_set_draw_page
/* ---- from build/var/mod/parts/p12dfc.c */
#define M000367f8_eu ((char *)g_chargen_party)
/* chargen_edit_name: type the name of the current character at column x (max characters, 0x30 pixels), with a blinking underscore cursor */
void *memset(void *, int, unsigned);
extern unsigned pf_ticks(void); extern void text_set_pos(int, int), gfx_set_draw_page(int), pf_video_fill_rect(int, int, int, int, int), cursor_flip_page_copy_rect(int, int, int, int, int), cursor_flip_page(int), text_draw_centred(int, int, int, char *, int);
extern int text_get_col(void), pf_key_peek(void), pf_key_get(void), text_width(char *, int), text_char_width(int, int);
extern int g_chargen_slot;  
void chargen_edit_name(int x, int max) { int blink; int key, n; unsigned t; int w; blink = 1; pf_ticks(); key = 0; n = 0; memset(M000367f8_eu + g_chargen_slot * 0x248, 0, 0x10); M000367f8_eu[g_chargen_slot * 0x248] = 0; text_set_pos(x, 0xa0);
    while (key != 0xd) {
        gfx_set_draw_page(g_draw_page);
        key = text_get_col();
        pf_video_fill_rect(x, key, 10, 1, 0);
        t = pf_ticks() + 9;
        cursor_flip_page_copy_rect(*(int *)&g_draw_page, x, 0x88, 10, 0x30);
    top:
        g_draw_page ^= 1;
    poll:
        if (pf_key_peek()) goto got;
        if (t >= pf_ticks()) goto poll;
        t = pf_ticks() + 9;
        *(char *)&blink ^= 1;
        gfx_set_draw_page(g_draw_page);
        if (blink) pf_video_fill_rect(x, key, 10, 1, 0); else pf_video_fill_rect(x, key, 10, 1, 0x5f);
        cursor_flip_page(*(int *)&g_draw_page);
        goto top;
    got:
        gfx_set_draw_page(g_draw_page);
        blink = 0;
        pf_video_fill_rect(x, key, 10, 1, 0x5f);
        key = pf_key_get();
        if (key == 8) {
            if (n) {
                pf_video_fill_rect(x, 0x88, 10, 0x30, 0x5f);
                M000367f8_eu[--n + g_chargen_slot * 0x248] = 0;
            }
        } else if ((key >= 'A' && key <= 'Z' || key == ' ' || key >= '0' && key <= '9') && n < max) {
            w = text_width(M000367f8_eu + g_chargen_slot * 0x248, 0);
            if (text_char_width((signed char)key, 0) + w < 0x30) { M000367f8_eu[n + g_chargen_slot * 0x248] = key; n++; }
        }
        pf_video_fill_rect(x, 0x88, 10, 0x30, 0x5f);
        text_draw_centred(x, 0x88, 0x30, M000367f8_eu + g_chargen_slot * 0x248, 0);
    }
}

#undef M000367f8_eu
/* ---- from build/var/mod/parts/p13020.c */
extern void chargen_setup_screen(int scr, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9, int b10, int msg); /* module prototype */
extern void chargen_pick_card_anim(int sel, int tx, int ty, int arg); /* module prototype */
extern void chargen_edit_name(int x, int max); /* module prototype */
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define M000367f8_eu ((char *)g_chargen_party)
/* chargen_enter_name */
extern void gfx_set_draw_page(int), gfx_draw_res(int, int, int, int, int), cursor_flip_page(int), res_sprite_free(void *), text_draw_centred(int, int, int, char *, int); extern void *gfx_grab_sprite(int, int, int, int, int);   extern int g_chargen_slot; 
void chargen_enter_name(void) { chargen_setup_screen(6, -1, -1, -1, -1, -1, -1, -1, 0x14, -1, -1, -1, 0x2e); gfx_set_draw_page(g_draw_page); gfx_draw_res(0, 0x5b, 0x88, 0x14, 7); cursor_flip_page(*(int *)&g_draw_page); g_draw_page ^= 1; chargen_edit_name(0x93, 0xf); if (g_card_sprite_name) res_sprite_free(g_card_sprite_name); gfx_set_draw_page(g_draw_page); gfx_draw_res(0, 0x5b, 0x88, 0x14, 7); text_draw_centred(0x93, 0x88, 0x30, M000367f8_eu + g_chargen_slot * 0x248, 0); g_card_sprite_name = gfx_grab_sprite(0x5b, 0x88, 0x7a, 0x30, 0xff); g_card7_old = 0; g_card7_next = 1; chargen_pick_card_anim(-1, -1, -1, -1); }

#undef g_card_sprite_name
#undef M000367f8_eu
/* ---- from build/var/mod/parts/p13138.c */
extern int chargen_wait_choice(void); /* module prototype */
extern void chargen_setup_screen(int scr, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9, int b10, int msg); /* module prototype */
extern void chargen_pick_card_anim(int sel, int tx, int ty, int arg); /* module prototype */
extern void chargen_enter_name(void); /* module prototype */
/* chargen_keep_or_delete: run the "keep this character" dialog until it is answered: 3 = keep (back to the roll screen), 4 = done */
 
extern int g_chargen_slot; extern unsigned char g_chargen_made[]; 
void chargen_keep_or_delete(void) { int done, s, r; ++g_chargen_step; chargen_setup_screen(6, -1, -1, 0x2f, 0x30, -1, -1, -1, -1, -1, -1, -1, 0x2d); done = 0; (*(int *)((char *)&g_chargen_slot + 4))--; /* STANDIN: plain view of g_chargen_step through its neighbour: dec dword ptr */ do { s = g_chargen_step; g_chargen_step = 0; r = chargen_wait_choice(); g_chargen_step = s; switch (r) { case 3: chargen_pick_card_anim(-1, -1, -1, -1); chargen_enter_name(); g_chargen_made[g_chargen_slot] = 1; *(short *)((char *)M00036808_eu + g_chargen_slot * 0x248) = 0; done = 1; break; case 4: chargen_pick_card_anim(-1, -1, -1, -1); g_chargen_made[g_chargen_slot] = 0; g_chargen_party[g_chargen_slot].status |= 0x8000; done = 1; break; } } while (!done); }

/* ---- from build/var/mod/parts/p13208.c */
#define M0003680f_eu ((signed char *)g_chargen_party_class2)
/* chargen_set_start_levels: share the starting experience between the classes of the current character and set each class level from the level table */
#define g_chargen_party_level2 (*(char (*)[])((char *)&g_chargen_party + 36)) /* STANDIN: view, g_chargen_party + 0x24 */

#define g_chargen_party_level0 ((unsigned short *)((char *)&g_chargen_party + 32)) /* STANDIN: view, g_chargen_party + 0x20 */
extern int g_chargen_slot;   extern unsigned short g_class_xp_table[];
#define P (g_chargen_slot * 0x248)
void chargen_set_start_levels(void) { int n, k, lv; n = 1; if (g_chargen_party[g_chargen_slot].cls[1] != -1) n = 2; if (M0003680f_eu[P] != -1) n++; for (k = 0; k < n; k++) { g_chargen_party[g_chargen_slot].xp[k] = 35004 / n; for (lv = 0; lv < 20; lv++) if ((unsigned)g_chargen_party[g_chargen_slot].xp[k] / 1000 < *(unsigned short *)((char *)g_class_xp_table + g_chargen_party[g_chargen_slot].cls[k] * 40 + lv * 2)) break; *(unsigned short *)((char *)g_chargen_party_level0 + k * 2 + P) = lv; } }

#undef M0003680f_eu
#undef P
/* ---- from build/var/mod/parts/p132f4.c */
extern int dice_roll(int n, int d, int b, int bonus); /* module prototype */
/* chargen_roll_age */
#define g_chargen_party_age ((char *)((char *)&g_chargen_party + 24)) /* STANDIN: view, g_chargen_party + 0x18 */
 extern int g_chargen_slot; extern unsigned char g_age_base[], g_age_dice_count[], g_age_dice_sides[]; 
void chargen_roll_age(void) { int i = g_chargen_slot * 0x248, c = g_chargen_party_race[i] * 3; *(unsigned short *)(g_chargen_party_age + i) = g_age_base[c]; *(unsigned short *)(g_chargen_party_age + i) += dice_roll(g_age_dice_count[c], g_age_dice_sides[c], 0, 0); }

/* ---- from build/var/mod/parts/p1334c.c */
extern int dice_roll(int n, int d, int b, int bonus); /* module prototype */
#define M0003680d_eu ((unsigned char *)g_chargen_party_class0)
#define M0003680e_eu ((unsigned char *)g_chargen_party_class1)
/* chargen_roll_abilities: roll the six ability scores (3d6) of the current character and the exceptional strength percentile */
#define g_chargen_party_str (*(unsigned char (*)[])((char *)&g_chargen_party + 50)) /* STANDIN: view, g_chargen_party + 0x32 */
#define g_chargen_party_str_pct (*(unsigned char (*)[])((char *)&g_chargen_party + 62)) /* STANDIN: view, g_chargen_party + 0x3e */
void *memset(void *, int, unsigned);  extern int g_chargen_slot; void chargen_roll_abilities(void) { int k; memset(&g_chargen_party[g_chargen_slot].ability[0][0], 0, 14); for (k = 0; k < 6; k++) g_chargen_party_str[g_chargen_slot * 0x248 + k * 2] = dice_roll(3, 6, 0, 0) + 3; if (g_chargen_party[g_chargen_slot].ability[0][0] >= 0x12 && g_chargen_party[g_chargen_slot].race != 2 && (M0003680d_eu[g_chargen_slot * 0x248] == 1 || M0003680d_eu[g_chargen_slot * 0x248] == 2 || M0003680d_eu[g_chargen_slot * 0x248] == 0 || M0003680e_eu[g_chargen_slot * 0x248] == 0 || g_chargen_party[g_chargen_slot].cls[2] == 0)) g_chargen_party[g_chargen_slot].ability[6][0] = dice_roll(1, 100, 0, 0); }

#undef M0003680d_eu
#undef M0003680e_eu
/* ---- from build/var/mod/parts/p13404.c */
#define g_chargen_buttons ((int (*)[19])&g_chargen_buttons)
#define M0003680f_eu ((signed char *)g_chargen_party_class2)
#define M00036818_eu ((short *)g_chargen_party_level0)
/* chargen_apply_limits: apply racial limits and class minimums to the abilities, then hit points */
/* r63aj: byte-exact with three STANDIN named temps (s1, s2, l5a) and a searched declaration order; see STANDIN comments */
extern int g_chargen_slot, g_hp_max, g_hp_min;
#define g_chargen_party_ac_base ((unsigned char *)((char *)&g_chargen_party + 27)) /* STANDIN: view, g_chargen_party + 0x1b */

extern unsigned char g_race_ability_min_max[], g_race_ability_max[], g_class_ability_min[];
extern signed char g_race_ability_adjust[], g_class_hit_die[];
#define g_chargen_party_maxhp ((short *)((char *)&g_chargen_party + 30)) /* STANDIN: view, g_chargen_party + 0x1e */

void chargen_apply_limits(void)
{
    short ts1;            /* STANDIN: s1 temp; declared first so its rough-sort entry (k=0 conf=0) gets the highest function id */
    int k, n, con, mx, race;
    unsigned char tl5a;   /* STANDIN: l5a temp; its rough-sort entry sits between race and j in id order */
    int j;
    short ts2;            /* STANDIN: s2 temp; its rough-sort entry sits between j and cls in id order */
    int cls;
    race = g_chargen_party[g_chargen_slot].race;
    for (k = 0; k < 6; k++) {
        if (g_chargen_party_str[g_chargen_slot * 0x248 + k * 2] < g_race_ability_min_max[race * 12 + k * 2] + g_race_ability_adjust[race * 6 + k])
            g_chargen_party_str[g_chargen_slot * 0x248 + k * 2] = g_race_ability_min_max[race * 12 + k * 2] + g_race_ability_adjust[race * 6 + k];
        if (g_chargen_party_str[g_chargen_slot * 0x248 + k * 2] > g_race_ability_max[race * 12 + k * 2] + g_race_ability_adjust[race * 6 + k])
            g_chargen_party_str[g_chargen_slot * 0x248 + k * 2] = g_race_ability_max[race * 12 + k * 2] + g_race_ability_adjust[race * 6 + k];
    }
    if (g_chargen_party[g_chargen_slot].ability[0][0] == 18 && g_chargen_party[g_chargen_slot].ability[6][0] == 0)
        g_chargen_party[g_chargen_slot].ability[6][0]++;
    if (g_chargen_party[g_chargen_slot].ability[0][0] < 18 || !(g_chargen_party[g_chargen_slot].cls[0] == 1 || g_chargen_party[g_chargen_slot].cls[0] == 2
        || g_chargen_party[g_chargen_slot].cls[1] == 2 || M0003680f_eu[g_chargen_slot * 0x248] == 2 || g_chargen_party[g_chargen_slot].cls[0] == 0
        || g_chargen_party[g_chargen_slot].cls[1] == 0 || M0003680f_eu[g_chargen_slot * 0x248] == 0))
        g_chargen_party[g_chargen_slot].ability[6][0] = 0;
    for (k = 0; k < 6; k++)
        for (j = 0; j < 3; j++)
            if (g_chargen_party[g_chargen_slot].cls[j] != -1 && g_chargen_party_str[g_chargen_slot * 0x248 + k * 2] < g_class_ability_min[k * 15 + g_chargen_party[g_chargen_slot].cls[j]])
                { tl5a = g_class_ability_min[k * 15 + g_chargen_party[g_chargen_slot].cls[j]]; g_chargen_party_str[g_chargen_slot * 0x248 + k * 2] = tl5a; } /* STANDIN: byte copy through a named temp: the late split temp of this store (pre-sort pos 5) becomes an in-block node at the head of the j-loop group (pos 24) */
    n = 1;
    if (g_chargen_party[g_chargen_slot].cls[1] != -1) n = 2;
    if (M0003680f_eu[g_chargen_slot * 0x248] != -1) n++;
    g_hp_max = 0;
    g_hp_min = 99;
    for (k = 0; k < n; k++) {
        int c, d, sum;
        c = g_chargen_party[g_chargen_slot].cls[k];
        sum = 0;
        for (j = 0; j < *(short *)((char *)M00036818_eu + g_chargen_slot * 0x248 + k * 2); j++) {
            d = g_class_hit_die[c];
            if (d < 1) d = 1;
            sum += d;
        }
        g_hp_max += sum;
        if (*(short *)((char *)M00036818_eu + g_chargen_slot * 0x248 + k * 2) < g_hp_min)
            g_hp_min = *(short *)((char *)M00036818_eu + g_chargen_slot * 0x248 + k * 2);
    }
    mx = 0;
    for (k = 0; k < n; k++)
        if (*(short *)((char *)M00036818_eu + g_chargen_slot * 0x248 + k * 2) > mx)
            mx = *(short *)((char *)M00036818_eu + g_chargen_slot * 0x248 + k * 2);
    cls = g_chargen_party[g_chargen_slot].cls[0];
    if (g_chargen_party[g_chargen_slot].cls[1] == 2) cls = 2;
    g_hp_max /= n;
    con = g_chargen_party[g_chargen_slot].ability[2][0];
    race = cls / 3;
    race = g_chargen_buttons[race][con];
    if (race < 0) race = 0;
    g_hp_max += race * mx;
    g_hp_min += race * mx;
    g_chargen_party[g_chargen_slot].ac_base = 10;
    if (g_hp_max < g_hp_min) g_hp_max = g_hp_min;
    if (g_chargen_party[g_chargen_slot].hp_max < g_hp_min)
        { ts1 = g_hp_min; g_chargen_party[g_chargen_slot].hp_max = ts1; } /* STANDIN: 16-bit copy through a named temp: late temp (pre-sort pos 2) becomes an in-block tail node (pos 10) */
    if (g_chargen_party[g_chargen_slot].hp_max > g_hp_max)
        { ts2 = g_hp_max; g_chargen_party[g_chargen_slot].hp_max = ts2; } /* STANDIN: 16-bit copy through a named temp: late temp (pre-sort pos 1) becomes an in-block tail node (pos 9) */
    if (g_chargen_party[g_chargen_slot].hp_max == 0)
        g_chargen_party[g_chargen_slot].hp_max = 1;
    if (g_chargen_party[g_chargen_slot].ability[6][0] > 100) g_chargen_party[g_chargen_slot].ability[6][0] = 100;
}

#undef g_chargen_buttons
#undef M0003680f_eu
#undef M00036818_eu
/* ---- from build/var/mod/parts/p137c0.c */
extern int dice_roll(int n, int d, int b, int bonus); /* module prototype */
#define g_chargen_buttons ((int (*)[19])&g_chargen_buttons)
#define M0003680f_eu ((signed char *)g_chargen_party_class2)
#define M00036818_eu ((short *)g_chargen_party_level0)

extern int g_chargen_slot;
extern signed char g_class_hit_die[];


void chargen_roll_hit_points(void)
{
    int n, sum, cls;
    int k;
    n = 1;
    if (g_chargen_party[g_chargen_slot].cls[1] != -1) n = 2;
    if (M0003680f_eu[g_chargen_slot * 0x248] != -1) n++;
    sum = 0;
    for (k = 0; k < n; k++) {
        cls = g_chargen_party[g_chargen_slot].cls[k];
        sum += dice_roll(*(short *)((char *)M00036818_eu + g_chargen_slot * 0x248 + k * 2), g_class_hit_die[cls], 0, 0);
    }
    sum /= n;
    sum += g_chargen_buttons[cls / 3][g_chargen_party[g_chargen_slot].ability[2][0]];
    g_chargen_party[g_chargen_slot].hp_max = sum;
}

#undef g_chargen_buttons
#undef M0003680f_eu
#undef M00036818_eu
/* ---- from build/var/mod/parts/p13884.c */
extern void chargen_set_start_levels(void); /* module prototype */
extern void chargen_roll_age(void); /* module prototype */
extern void chargen_roll_abilities(void); /* module prototype */
extern void chargen_apply_limits(void); /* module prototype */
extern void chargen_roll_hit_points(void); /* module prototype */
/* chargen_roll_character */

void chargen_roll_character(void) { chargen_set_start_levels(); chargen_roll_age(); chargen_roll_abilities(); chargen_roll_hit_points(); chargen_apply_limits(); }

/* ---- from build/var/mod/parts/p138a4.c */
extern void chargen_text_load(char *buf, int k); /* module prototype */
#define M0003680f_eu ((signed char *)g_chargen_party_class2)
#define M00036813_eu ((signed char *)g_chargen_party_ac_base)
#define M00036816_eu ((char *)g_chargen_party_maxhp)
#define M00036818_eu ((char *)g_chargen_party_level0)
extern void gfx_draw_res(int, int, int, int, int), text_set_colour(void *), text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern char *str_int_to_dec(int);
int sprintf(char *, const char *, ...);
char *strcpy(char *, const char *), *strcat(char *, const char *);
extern int g_chargen_slot, g_stat_selected;
extern char g_chargen_text_buf[], g_text_colour_map[];
#define g_text_colour_map_hi (*(unsigned char *)((char *)&g_text_colour_map_hi)) /* STANDIN: the first bytes of the object */


extern signed char g_dex_ac_adjust[];
#define g_chargen_party_level1 ((char *)((char *)&g_chargen_party + 34)) /* STANDIN: view, g_chargen_party + 0x22 */

#define W(a) (*(short *)(a + P))

#define P (g_chargen_slot * 0x248)
void chargen_draw_stat_panel(int y, int x)
{
    int k, p, q;
    gfx_draw_res(0, y, x, 0x14, 7);
    y += 4;
    for (k = 0; k < 6; k++, y += 10) {
        if (k == g_stat_selected) {
            g_text_colour_map_hi = 0x5a;
            text_set_colour(g_text_colour_map);
        }
        chargen_text_load(g_chargen_text_buf, k + 0x2f);
        text_draw_at(y, x + 1, g_chargen_text_buf, 0);
        p = g_chargen_slot * 0x248;
        q = k * 2 + p;
        /* round 76: three branches, the plain form first and last - the compiler merges the two equal calls into the
           original's two blocks, and "%02d" is created ahead of "%02d/%02d" as CONST has them (0x3004c, 0x30054) */
        if (k) sprintf(g_chargen_text_buf, "%02d", g_chargen_party_str[q]);
        else if (g_chargen_party_str_pct[p]) sprintf(g_chargen_text_buf, "%02d/%02d", g_chargen_party_str[q], g_chargen_party_str_pct[p] % 100);
        else sprintf(g_chargen_text_buf, "%02d", g_chargen_party_str[q]);
        text_draw_right(y, x + 0x2f, g_chargen_text_buf, 0);
        if (k == g_stat_selected) {
            g_text_colour_map_hi = 8;
            text_set_colour(0);
        }
    }
    y += 10;
    chargen_text_load(g_chargen_text_buf, k + 0x2f);
    text_draw_at(y, x + 1, g_chargen_text_buf, 0);
    text_draw_right(y, x + 0x2f, str_int_to_dec(W(g_chargen_party_age)), 0);
    y += 10;
    chargen_text_load(g_chargen_text_buf, ++k + 0x2f);
    text_draw_at(y, x + 1, g_chargen_text_buf, 0);
    text_draw_right(y, x + 0x2f, str_int_to_dec(M00036813_eu[P] + g_dex_ac_adjust[g_chargen_party[g_chargen_slot].ability[1][0]]), 0);
    y += 10;
    chargen_text_load(g_chargen_text_buf, ++k + 0x2f);
    k++;
    if (g_chargen_party[g_chargen_slot].cls[1] != -1) chargen_text_load(g_chargen_text_buf, k + 0x2f);
    text_draw_at(y, x + 1, g_chargen_text_buf, 0);
    strcpy(g_chargen_text_buf, str_int_to_dec(W(M00036818_eu)));
    if (g_chargen_party[g_chargen_slot].cls[1] != -1) {
        strcat(g_chargen_text_buf, "/");
        strcat(g_chargen_text_buf, str_int_to_dec(W(g_chargen_party_level1)));
    }
    if (M0003680f_eu[P] != -1) {
        strcat(g_chargen_text_buf, "/");
        strcat(g_chargen_text_buf, str_int_to_dec(W(g_chargen_party_level2)));
    }
    text_draw_right(y, x + 0x2f, g_chargen_text_buf, 0);
    y += 10;
    k++;
    if (g_stat_selected == 10) {
        g_text_colour_map_hi = 0x5a;
        text_set_colour(g_text_colour_map);
    }
    chargen_text_load(g_chargen_text_buf, k + 0x2f);
    text_draw_at(y, x + 1, g_chargen_text_buf, 0);
    text_draw_right(y, x + 0x2f, str_int_to_dec(W(M00036816_eu)), 0);
    if (g_stat_selected == 10) {
        g_text_colour_map_hi = 8;
        text_set_colour(0);
    }
}

#undef M0003680f_eu
#undef M00036813_eu
#undef M00036816_eu
#undef M00036818_eu
#undef W
#undef P
/* ---- from build/var/mod/parts/p13c58.c */
extern int chargen_wait_choice(void); /* module prototype */
extern void chargen_flip_cards(int lo, int hi); /* module prototype */
extern void chargen_apply_limits(void); /* module prototype */
extern void chargen_draw_stat_panel(int y, int x); /* module prototype */
#define g_card_sprites (*(void **)&g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define M0003680d_eu ((unsigned char *)g_chargen_party_class0)
#define M00036816_eu ((char *)g_chargen_party_maxhp)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void cursor_sync_pages(void), gfx_set_draw_page(int), cursor_copy_rect(int, int, int, int, int), pf_video_fill_rect(int, int, int, int, int), res_sprite_free(void *);
extern int cursor_poll_buttons(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern int g_stat_selected, g_chargen_slot, g_chargen_buttons;

extern short g_cursor_drawn_x;


#define PG (*(int *)&g_draw_page)
#define P (g_chargen_slot * 0x248)
#define ST g_chargen_party_str[P + g_stat_selected * 2]
#define EX g_chargen_party[g_chargen_slot].ability[6][0]
#define C0 M0003680d_eu[P]
#define HP (*(short *)(M00036816_eu + P))
void chargen_edit_attributes(void)
{
    int done, key, v;
    void *b;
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
        key = chargen_wait_choice();
        if (!key) {
            done = 1;
        } else if (key == 7) {
            if (g_stat_selected != -1) {
                if (g_stat_selected < 6) {
                    if (g_stat_selected == 0) {
                        if (g_chargen_buttons & 1) {
                            if (ST == 18) {
                                if (C0 == 1 || C0 == 2 || C0 == 0) EX++;
                            } else ST++;
                        } else {
                            ST = 20;
                            EX = 100;
                        }
                    } else if (g_chargen_buttons & 1) ST++;
                    else ST = 20;
                } else if (g_stat_selected == 10) {
                    if (g_chargen_buttons & 1) HP++;
                    else HP = 1000;
                }
                chargen_apply_limits();
                gfx_set_draw_page(g_draw_page);
                chargen_draw_stat_panel(0x5b, 0x88);
                cursor_copy_rect(PG, 0x5b, 0x88, 0x7a, 0x30);
                while (cursor_poll_buttons());
            }
        } else if (key == 8) {
            v = (g_cursor_drawn_x - 0x60) / 10;
            if (v >= 0 && v < 6 || v == 10) g_stat_selected = v;
            else g_stat_selected = -1;
            gfx_set_draw_page(g_draw_page);
            chargen_draw_stat_panel(0x5b, 0x88);
            cursor_copy_rect(PG, 0x5b, 0x88, 0x7a, 0x30);
            while (cursor_poll_buttons());
        } else if (key == 9) {
            if (g_stat_selected != -1) {
                if (g_stat_selected < 6) {
                    if (g_stat_selected == 0) {
                        if (g_chargen_buttons & 1) {
                            if (ST == 18) {
                                if (EX != 1) EX--;
                                else ST--;
                            } else ST--;
                        } else {
                            ST = 0;
                            EX = 0;
                        }
                    } else if (g_chargen_buttons & 1) ST--;
                    else ST = 0;
                } else if (g_stat_selected == 10) {
                    if (g_chargen_buttons & 1) HP--;
                    else HP = 0;
                }
                chargen_apply_limits();
                gfx_set_draw_page(g_draw_page);
                chargen_draw_stat_panel(0x5b, 0x88);
                cursor_copy_rect(PG, 0x5b, 0x88, 0x7a, 0x30);
                while (cursor_poll_buttons());
            }
        }
    } while (!done);
    g_stat_selected = -1;
    gfx_set_draw_page(g_draw_page);
    b = gfx_grab_sprite(0, 0, 0x7a, 0x30, 0xff);
    pf_video_fill_rect(0, 0, 0x7a, 0x30, 0xfe);
    chargen_draw_stat_panel(0, 0);
    if (g_card_sprites) {
        res_sprite_free(g_card_sprites);
        g_card_sprites = 0;
    }
    if (g_card_sprite_name) {
        res_sprite_free(g_card_sprite_name);
        g_card_sprite_name = 0;
    }
    g_card_sprite_name = gfx_grab_sprite(0, 0, 0x7a, 0x30, 0xff);
    g_card_sprites = gfx_grab_sprite(0, 0, 0x7a, 0x30, 0xff);
    gfx_draw_image(0, 0, 0, b);
    res_sprite_free(b);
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
#undef M0003680d_eu
#undef M00036816_eu
#undef gfx_draw_image
#undef PG
#undef P
#undef ST
#undef EX
#undef C0
#undef HP
/* ---- from build/var/mod/parts/p140fc.c */
extern void chargen_text_load(char *buf, int k); /* module prototype */
extern int chargen_wait_choice(void); /* module prototype */
extern void chargen_flip_cards(int lo, int hi); /* module prototype */
extern void chargen_setup_screen(int scr, int b0, int b1, int b2, int b3, int b4, int b5, int b6, int b7, int b8, int b9, int b10, int msg); /* module prototype */
extern void chargen_pick_card_anim(int sel, int tx, int ty, int arg); /* module prototype */
extern void chargen_keep_or_delete(void); /* module prototype */
extern void chargen_roll_character(void); /* module prototype */
extern void chargen_draw_stat_panel(int y, int x); /* module prototype */
extern void chargen_edit_attributes(void); /* module prototype */
#define g_card_sprites (*(void **)&g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define M00037138_eu (*(int *)&g_draw_page)
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
/* chargen_step_review @ 000140fc: character review screen: Esc leaves (back), 7 rerolls the portrait and stats, 8 accepts, 9 renames */
extern int g_stat_selected; extern char *g_msg_click_accept;
 extern char g_chargen_msg[];
extern unsigned pf_ticks(void); void srand(unsigned); extern void pf_video_fill_rect(int, int, int, int, int);
extern void res_sprite_free(void *), gfx_draw_res(int, int, int, int, int);
extern void cursor_flip_page(int), text_draw_centred(int, int, int, char *, int);
extern void cursor_hide(void), pf_video_copy_rect(int, int, int, int, int, int, int), cursor_show(void);
 extern void *gfx_grab_sprite(int, int, int, int, int);
void chargen_step_review(void)
{
    int r; void *spr; int k;
    srand(pf_ticks());
    chargen_roll_character();
    g_stat_selected = -1;
    gfx_set_draw_page(M00037138_eu);
    spr = gfx_grab_sprite(0, 0, 0x7a, 0x30, 0xff);
    pf_video_fill_rect(0, 0, 0x7a, 0x30, 0xfe);
    chargen_draw_stat_panel(0, 0);
    g_card_sprite_name = gfx_grab_sprite(0, 0, 0x7a, 0x30, 0xff);
    gfx_draw_image(0, 0, 0, spr);
    res_sprite_free(spr);
    chargen_setup_screen(5, -1, -1, -1, -1, -1, -1, 0x16, 2, 0x2e, 0xe, -1, 0x2b);
    do {
        gfx_set_draw_page(M00037138_eu);
        gfx_draw_image(0, 0x5b, 0x88, g_card_sprite_name);
        gfx_draw_res(0, 0x5b, 0xbd, 0x2e, 7);
        cursor_flip_page(M00037138_eu);
        M00037138_eu ^= 1;
        gfx_set_draw_page(M00037138_eu);
        gfx_draw_image(0, 0x5b, 0x88, g_card_sprite_name);
        gfx_draw_res(0, 0x5b, 0xbd, 0x2e, 7);
        cursor_flip_page(M00037138_eu);
        M00037138_eu ^= 1;
        r = 0;
        do {
            k = chargen_wait_choice();
            if (k == 0) {
                r = 2;
                chargen_pick_card_anim(-1, -1, -1, -1);
                (*(int *)((char *)&g_chargen_slot + 4))--; /* STANDIN: plain view of g_chargen_step through its neighbour: dec dword ptr */
            } else if (k == 7) {
                if (g_card_sprites) res_sprite_free(g_card_sprites);
                g_card_sprites = g_card_sprite_name;
                chargen_roll_character();
                gfx_set_draw_page(M00037138_eu);
                spr = gfx_grab_sprite(0, 0, 0x7a, 0x30, 0xff);
                pf_video_fill_rect(0, 0, 0x7a, 0x30, 0xfe);
                chargen_draw_stat_panel(0, 0);
                g_card_sprite_name = gfx_grab_sprite(0, 0, 0x7a, 0x30, 0xff);
                gfx_draw_image(0, 0, 0, spr);
                res_sprite_free(spr);
                g_card6_old = g_card6_next;
                g_card8_old = g_card8_next;
                g_card7_old = g_card7_next;
                g_card7_next ^= 1;
                chargen_flip_cards(7, 8);
                r = 1;
            } else if (k == 8) {
                chargen_pick_card_anim(-1, -1, -1, -1);
                chargen_keep_or_delete();
                r = 2;
                ++g_chargen_step;
            } else if (k == 9) {
                chargen_text_load(g_chargen_msg, 0x2c);
                gfx_set_draw_page(M00037138_eu);
                gfx_draw_res(0, 5, 0, 0x2a, 7);
                text_draw_centred(5, 0, 0x140, g_chargen_msg, 1);
                cursor_hide();
                pf_video_copy_rect(M00037138_eu ^ 1, 5, 0, 5, 0, 0x14, 0x140);
                cursor_show();
                chargen_edit_attributes();
                strcpy(g_chargen_msg, g_msg_click_accept);
                gfx_set_draw_page(M00037138_eu);
                gfx_draw_res(0, 5, 0, 0x2a, 7);
                text_draw_centred(5, 0, 0x140, g_chargen_msg, 1);
                cursor_hide();
                pf_video_copy_rect(M00037138_eu ^ 1, 5, 0, 5, 0, 0x14, 0x140);
                cursor_show();
                r = 1;
            }
        } while (!r);
    } while (!--r);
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
#undef M00037138_eu
#undef gfx_set_draw_page
#undef gfx_draw_image
/* ---- from build/var/mod/parts/p144e4.c */
/* chargen_bounce_step: normalise a (heading, step) pair: 24 wraps to 20/-2, -4 to 0/2 */
void chargen_bounce_step(int *a, int *b) { int s, t; s = *a; t = *b; s += t; if (s == 0x18) { s = 0x14; t = -2; } if (s == -4) { s = 0; t = 2; } *a = s; *b = t; }

/* ---- from build/var/mod/parts/p14520.c */
extern void chargen_bounce_step(int *a, int *b); /* module prototype */
#define M00037138_eu (*(int *)&g_draw_page)
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
/* One module (-3s -ot -d1+): chargen_draw_title_sign draws the hit-point bar, chargen_title_animation the title animation; the
   initialiser image of chargen_title_animation's frame table sits between them in _TEXT, as in the original */
extern void *res_get(int, int); extern void gfx_mirror_sprite(int, void *), gfx_draw_res_clip(int, int, int, int, int), gfx_draw_res(int, int, int, int, int);
void chargen_draw_title_sign(int a, int b) { int v = a; if (a == 0x16) { gfx_mirror_sprite(0, res_get(0x3d, 7)); gfx_draw_res_clip(0, 0xe5, a - b, 0x3d, 7); gfx_mirror_sprite(0, res_get(0x3d, 7)); } else if (a == -2) { gfx_draw_res_clip(0, 0xe5, a - b, 0x3d, 7); } else { if (b > 0) gfx_mirror_sprite(0, res_get(0x3c, 7)); gfx_draw_res_clip(0, 0xe5, v, 0x3c, 7); if (b > 0) gfx_mirror_sprite(0, res_get(0x3c, 7)); } gfx_draw_res(0, 0xe5, 0, 0x3b, 7); }

extern void *res_get(int, int); extern void gfx_mirror_sprite(int, void *), gfx_draw_res_clip(int, int, int, int, int), gfx_draw_res(int, int, int, int, int);

/* chargen_title_animation @ 000145fc: title animation: the logo frames and the two banner passes with their sounds, then the remaining title sprites */
 extern unsigned char g_palette[]; extern void *g_title_sprite; extern int g_sfx_base;
extern void gfx_draw_resource_picture(int, int, int, int), chargen_draw_title_sign(int, int), gfx_draw_res(int, int, int, int, int), pf_video_copy_page(int), gfx_set_show_page(unsigned char);
extern void sys_frame_mark(void), sys_wait_ticks(int, int), snd_music_play_fade(int, int, int), pal_fade_in(unsigned char *, int, int, int, int, int);
extern void snd_sfx_play(int), res_sprite_free(void *), res_release(int, int); extern void *gfx_grab_sprite(int, int, int, int, int);
void chargen_title_animation(void)
{
    unsigned char fr[10] = { 0x36, 0x37, 0x38, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a };
    int a, b; int k, j; void *spr;
    a = 0;
    b = 2;
    gfx_set_draw_page(M00037138_eu);
    gfx_draw_resource_picture(0, 0, 0x1b, 7);
    gfx_draw_resource_picture(0xc8, 0, 0x1c, 7);
    g_title_sprite = gfx_grab_sprite(0xe5, 0, 0xaa, 0x50, 0xff);
    chargen_draw_title_sign(0, 2);
    gfx_draw_res(0, 0x15f, 0x74, 0x31, 7);
    pf_video_copy_page(M00037138_eu ^ 1);
    gfx_set_show_page(M00037138_eu);
    M00037138_eu ^= 1;
    for (j = 0x31; j <= 0x3d; j++) res_get(j, 7);
    gfx_set_draw_page(M00037138_eu);
    gfx_draw_image(0, 0xe5, 0, g_title_sprite);
    spr = gfx_grab_sprite(0x96, 0x8c, 0xe2, 0x68, 0xff);
    for (k = 0; k < 2; k++) {
        for (j = 0; j < 10; j++) {
            sys_frame_mark();
            gfx_set_draw_page(M00037138_eu);
            gfx_draw_image(0, 0x96, 0x8c, spr);
            gfx_draw_res(0, 0x96, 0x8c, fr[k * 5 + j / 2], 7);
            gfx_draw_image(0, 0xe5, 0, g_title_sprite);
            chargen_draw_title_sign(a, b);
            gfx_set_show_page(M00037138_eu);
            M00037138_eu ^= 1;
            sys_wait_ticks(2, 0);
            if (k == 0 && j == 0) {
                snd_music_play_fade(0x18, 1, 0x9c4);
                pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
            }
            if (j == 1) snd_sfx_play(g_sfx_base + 0xd);
            chargen_bounce_step((int *)&a, (int *)&b);
        }
        for (j = 0; j < 0x19; j++) {
            sys_frame_mark();
            gfx_set_draw_page(M00037138_eu);
            gfx_draw_image(0, 0x96, 0x8c, spr);
            if (k == 0) gfx_draw_res(0, 0x15f, 0x95, 0x32, 7);
            else gfx_draw_res(0, 0x15f, 0xb2, 0x33, 7);
            gfx_draw_image(0, 0xe5, 0, g_title_sprite);
            chargen_draw_title_sign(a, b);
            gfx_set_show_page(M00037138_eu);
            M00037138_eu ^= 1;
            sys_wait_ticks(2, 0);
            chargen_bounce_step((int *)&a, (int *)&b);
            if (k == 0 && j == 0xf) snd_sfx_play(g_sfx_base + 0xc);
        }
        res_sprite_free(spr);
        spr = gfx_grab_sprite(0x96, 0x8c, 0xd8, 0x68, 0xff);
    }
    res_release(0x32, 7);
    res_release(0x33, 7);
    for (j = 0x34; j <= 0x3a; j++) res_release(j, 7);
    res_sprite_free(spr);
    res_sprite_free(g_title_sprite);
}

#undef M00037138_eu
#undef gfx_set_draw_page
#undef gfx_draw_image
/* ---- from build/var/mod/parts/p14978.c */
extern void chargen_title_animation(void); /* module prototype */
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
/* chargen_main_loop */
extern void pal_load_colours(unsigned char *, int, int, char *, int), cursor_show(void); extern int cursor_poll_buttons(void); extern void (*g_step_table[])(void); extern int g_chargen_slot; extern unsigned char g_palette[], g_cursor_save, g_chargen_made_1; 
int chargen_main_loop(void) { g_chargen_step = 0; pal_load_colours(g_palette, 0, 8, "COLORS", 0x100); chargen_title_animation(); g_cursor_save = g_draw_page ^ 1; cursor_show(); top: if (g_chargen_step == 7) goto reset; (*g_step_table[g_chargen_step])(); while (cursor_poll_buttons()); if (g_chargen_slot != -1) goto top; if (g_chargen_made && g_chargen_made_1) return 10; return 0; reset: g_chargen_step = 0; goto top; }

#undef g_chargen_made
/* ---- from build/var/mod/parts/p14a0c.c */
#define g_fade_tables ((unsigned char (*)[0x100])g_fade_tables)
extern void colormatch_build(unsigned char *); extern unsigned char colormatch_nearest(unsigned char, unsigned char, unsigned char, int); extern unsigned char g_palette[];
void chargen_build_fade_tables(void) { int lv, g, r, k, b, dr, dg, db; colormatch_build(g_palette); for (lv = 0; lv < 5; lv++) for (k = 0; k < 0x100; k++) { r = g_palette[k * 3]; dr = 0x3f - r; g = g_palette[k * 3 + 1]; dg = 0x3f - g; b = g_palette[k * 3 + 2]; db = 0x3f - b; dr = (dr * lv + 2) / 4; dg = (dg * lv + 2) / 4; db = (db * lv + 2) / 4; dr += r; dg += g; db += b; g_fade_tables[lv][k] = colormatch_nearest(dr, dg, db, 0xf); } }

#undef g_fade_tables
/* ---- from build/var/mod/parts/p14b00.c */
#define g_text_colour_map ((unsigned char *)g_text_colour_map)
/* chargen_init_text_map */

void chargen_init_text_map(void) { int k; for (k = 0; k < 0x100; k++) g_text_colour_map[k] = k; }

#undef g_text_colour_map
/* ---- from build/var/mod/parts/p14b18.c */
/* chargen_build_grey_tables: build the five grey-level remap tables (luminance of each palette colour, then four steps towards white) and install them */
extern void gfx_set_colour_map(unsigned char *); extern unsigned char g_palette[], g_grey_tables[];
void chargen_build_grey_tables(void) { int c, k; unsigned short r, g, b, t; for (c = 0; c < 0x100; c++) { r = g_palette[c * 3]; g = g_palette[c * 3 + 1]; b = g_palette[c * 3 + 2]; r = r * 300 / 1000; g = g * 590 / 1000; b = b * 110 / 1000; t = g + r + b; for (k = 0; k < 0x1c; k++) if (g_palette[k * 3] > t) break; k--; g_grey_tables[c] = k; } for (k = 1; k < 5; k++) for (c = 0; c < 0x100; c++) { r = g_palette[g_grey_tables[c] * 3]; t = 0x3f - r; t = (t * k + 2) / 4; r += t; for (t = 0; t < 0x1c; t++) if (g_palette[t * 3] > r) break; t--; g_grey_tables[k * 0x100 + c] = t; } gfx_set_colour_map(g_grey_tables); }

/* ---- from build/var/mod/parts/p14c80.c */
/* res_init_read_entry: read the 16-bit entry k of the open table file f */
extern void pf_file_seek(int, int, int); extern void pf_file_read(void *, int, int);
int res_init_read_entry(int k, int f) { pf_file_seek(k * 2, 0, f); pf_file_read((void *)&f, 2, f); return f; }

/* ---- from build/var/mod/parts/p14cb0.c */
extern int res_init_read_entry(int k, int f); /* module prototype */
/* chargen_load_init */
extern int pf_file_open_read(char *); extern void sys_fatal(char *), pf_file_close(int), snd_music_set_res_type(int), snd_sfx_set_res_type(int); extern char *g_err_open_init, *g_err_open_text; extern int g_cursor_res_base, g_face_res_base, g_sfx_base, g_chargen_text_fd;
void chargen_load_init(void) { int fd = pf_file_open_read("INIT"); if (fd == -1) sys_fatal(g_err_open_init); g_cursor_res_base = res_init_read_entry(0, fd); g_face_res_base = res_init_read_entry(2, fd); g_sfx_base = res_init_read_entry(0xb, fd); pf_file_close(fd); fd = pf_file_open_read("T"); if (fd == -1) sys_fatal(g_err_open_text); snd_music_set_res_type(5); snd_sfx_set_res_type(6); g_chargen_text_fd = fd; }

/* ---- from build/var/mod/parts/p14d54.c */
#define pf_file_read ((int (*)(void *, int, int))pf_file_read)
/* chargen_load_item_types */
extern int pf_file_open_read(char *); extern void *mem_alloc(int); extern void pf_file_close(int);  extern int g_item_type_count; extern void *g_chargen_item_types;
void chargen_load_item_types(void) { int fd = pf_file_open_read("OBJECTS.DAT"); pf_file_read(&g_item_type_count, 4, fd); if (g_item_type_count) { g_chargen_item_types = mem_alloc(g_item_type_count * 0x41); pf_file_read(g_chargen_item_types, g_item_type_count * 0x41, fd); pf_file_close(fd); } }

#undef pf_file_read
/* ---- from build/var/mod/parts/p14dc4.c */
extern void chargen_build_fade_tables(void); /* module prototype */
extern void chargen_init_text_map(void); /* module prototype */
extern void chargen_build_grey_tables(void); /* module prototype */
extern void chargen_load_init(void); /* module prototype */
extern void chargen_load_item_types(void); /* module prototype */
#define M00036903_eu ((char *)g_chargen_party_runtime0)
#define gfx_set_show_page ((void (*)(int))gfx_set_show_page)
void *memset(void *, int, unsigned); extern void sys_init(void *, int), ui_set_msgbox_style(char *, int, int), gfx_set_mode(int), pal_load_colours(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), sys_quit_enable(void), gfx_set_draw_page(int), cursor_init(void);  extern unsigned char g_palette[]; 
void chargen_init(void) { int p, k; sys_init("RES", 0xb); ui_set_msgbox_style("Ravenloft", 1, 0x3c); chargen_load_item_types(); chargen_load_init(); gfx_set_mode(3); pal_load_colours(g_palette, 0, 8, "COLORS", 0x100); gfx_set_palette(g_palette); sys_quit_enable(); chargen_build_grey_tables(); chargen_init_text_map(); chargen_build_fade_tables(); memset(g_palette, 0, 0x300); gfx_set_palette(g_palette); pal_load_colours(g_palette, 0, 8, "COLORS", 0x100); *(int *)&g_draw_page = 1; gfx_set_draw_page(g_draw_page); gfx_set_show_page(g_draw_page ^ 1); cursor_init(); memset(g_chargen_party, -1, sizeof g_chargen_party); for (p = 0; p < 4; p++) { g_chargen_party[p].status |= 0x8000; for (k = 0; k < 4; k++) ((int *)(M00036903_eu + p * 0x248))[k] = 0; } }

#undef M00036903_eu
#undef gfx_set_show_page
/* ---- from build/var/mod/parts/p14ef0.c */
#define M0003680d_eu ((unsigned char *)g_chargen_party_class0)
#define M0003680e_eu ((unsigned char *)g_chargen_party_class1)
void *memset(void *, int, unsigned); extern void pf_file_delete(char *), pf_file_close(int), pf_file_write(void *, int, int); extern int pf_file_create(char *), pf_file_open_rw(char *);  
void chargen_write_chars(void) { int k, p, fd; for (p = 0; p < 2; p++) { memset(g_chargen_party[p].hand_cooldown, 0, (char *)&g_chargen_party[p + 1] - (char *)g_chargen_party[p].hand_cooldown); g_chargen_party[p].ac_base = 10; g_chargen_party[p].hp = g_chargen_party[p].hp_max; for (k = 0; k < 7; k++) g_chargen_party[p].ability[k][1] = g_chargen_party_str[p * 0x248 + k * 2]; g_chargen_party[p].caster = 0; if (M0003680d_eu[p * 0x248] == 3 || M0003680e_eu[p * 0x248] == 3 || g_chargen_party[p].cls[2] == 3) g_chargen_party[p].caster |= 1; if (M0003680d_eu[p * 0x248] == 4 || M0003680e_eu[p * 0x248] == 4 || g_chargen_party[p].cls[2] == 4) g_chargen_party[p].caster |= 2; } pf_file_delete("CHARS"); pf_file_close(pf_file_create("CHARS")); fd = pf_file_open_rw("CHARS"); pf_file_write(g_chargen_party, sizeof g_chargen_party, fd); pf_file_close(fd); }

#undef M0003680d_eu
#undef M0003680e_eu
/* ---- from build/var/mod/parts/p15014.c */
extern void chargen_write_chars(void); /* module prototype */
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
/* chargen_finish_and_exit @ 00015014: leave character creation with code c (0xb: quit without saving; 0xa: save the party), then exit */
extern void snd_music_fade_out(int), snd_music_wait_fade(void), pf_file_close(int), cursor_shutdown(void), sys_shutdown_devices(void), gfx_set_mode(int), chargen_assign_start_equipment(void);
void exit(int);
#pragma aux exit aborts;
extern int g_chargen_text_fd; extern unsigned char g_chargen_made_1;
void chargen_finish_and_exit(int c)
{
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    if (c != 0xb) {
        pf_file_close(g_chargen_text_fd);
        cursor_shutdown();
        sys_shutdown_devices();
    } else c = 0xa;
    if (c != 0xa) gfx_set_mode(0xff);
    else if (g_chargen_made && g_chargen_made_1) {
        chargen_assign_start_equipment();
        chargen_write_chars();
    }
    exit(c);
}

#undef g_chargen_made
/* ---- from build/var/mod/parts/p1508c.c */
extern int chargen_main_loop(void); /* module prototype */
extern void chargen_init(void); /* module prototype */
extern void chargen_finish_and_exit(int c); /* module prototype */
#include <i86.h>
struct RF { int fh, n, count; void *tab; };
extern int g_res_group_count; extern struct RF *g_res_groups;
extern void lib_unused_0001df13(int), sys_wait_ticks(int, int), lib_unused_0001df73(void), pf_dos_print(char *), exit(int);
#pragma aux exit aborts;
extern int lib_int386(int, union REGS *, union REGS *);
/* main @ 0001508c: needs exactly one argument (started by the launcher), else print the message and exit(1) */
void main(int argc, char **argv) { if (argc != 2) { pf_dos_print("Bad command or file name\n"); exit(1); } chargen_init(); chargen_finish_and_exit(chargen_main_loop()); }

/* ---- module data _DATA 000304b8-0003097c (docs/data/dataown.CODE1.csv: inferred), generated by tools/data2c.py */



unsigned char g_chargen_made[1] = { 0 };
unsigned char g_chargen_made_1 = 0;
unsigned char g_pad_000304c6[2] = { 0x65, 0x66 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int g_chargen_text_fd = -1;
int g_chargen_slot = -1;
volatile int g_chargen_step = 0;
int g_chargen_buttons = 0;
unsigned char g_con_hp_adjust[164] = { 0xfd, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0, 5, 0, 0, 0, 0xfd, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 3, 1, 3, 1, 2 };   /* no name in the sources */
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
unsigned char g_race_ability_min_max[1] = { 3 };
unsigned char g_race_ability_max[71] = {
    0x12, 3, 0x12, 3, 0x12, 3, 0x12, 3, 0x12, 3, 0x12, 3, 0x12, 6, 0x12, 6,
    0x12, 4, 0x12, 3, 0x12, 3, 0x12, 7, 0x12, 7, 0x12, 10, 0x12, 6, 0x12, 3,
    0x11, 3, 0x12, 6, 0x12, 3, 0x12, 8, 0x12, 6, 0x12, 3, 0x12, 3, 0x12, 8,
    0x12, 3, 0x11, 0xb, 0x12, 3, 0x12, 3, 0x12, 3, 0x11, 3, 0x12, 6, 0x12, 7,
    0x12, 8, 0x12, 3, 0x12, 8, 0x12
};
signed char g_race_ability_adjust[36] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 1, 0, 0,
    0, 0, 0, 0, 0, 1, -1, 0, 0, 0, 1, 0, 0, -1, 0, 1,
    -1
};
signed char g_race_class_allowed[36] = {
    1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0, 1,
    0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    1, 1, 1, 1
};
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
unsigned char g_class_ability_min[90] = {
    9, 0xc, 0xd, 0, 0, 0, 9, 9, 9, 0, 0xd, 0, 0, 9, 9, 0,
    0, 0xd, 0, 0, 9, 9, 0, 0, 9, 0xd, 0, 9, 9, 0, 0, 9,
    0xe, 0, 0, 0, 0, 0, 0, 0, 0xe, 0, 0, 0, 0, 0, 0, 0,
    0, 9, 0, 0, 0, 9, 0, 0, 9, 9, 9, 9, 0, 0xd, 0xe, 9,
    0, 0, 0, 9, 0, 9, 0xe, 9, 0, 0, 9, 0, 0x11
};
unsigned char g_age_base[1] = { 0xf };
unsigned char g_age_dice_count[1] = { 1 };
unsigned char g_age_dice_sides[15] = { 4, 0xf, 1, 6, 0x14, 3, 4, 0x3c, 3, 0xc, 0x28, 5, 6, 0x64, 5 };
signed char g_dex_ac_adjust[20] = { 6, 5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, -1, -2, -3, -4, -4 };
signed char g_class_hit_die[9] = { 10, 10, 10, 8, 4, 6 };
void (*g_step_table[8])(void) = { chargen_step_select_member, chargen_step_sex, chargen_step_race, chargen_step_class, chargen_step_alignment, chargen_step_portrait, chargen_step_review };
struct P g_card_pos[15] = {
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
struct B g_card_state[12] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
int g_card_sprites[1] = { 0 };
int g_card_sprite_name = 0;
void *g_member_card_0 = 0;
void *g_member_card_1 = 0;
unsigned char g_flyer_frames[12] = { 0x15, 0x27, 0x28, 0x29, 0x28, 0x27, 0x15, 0x27, 0x28, 0x29, 0x28, 0x27 };
unsigned char g_flyer_flip[12] = { 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1 };
/* ---- end of module data _DATA */
