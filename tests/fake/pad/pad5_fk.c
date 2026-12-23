/* Helpers of the game pad's fifth slice (FIX_B1131; lane 6.N: docs/fixes.md B1131, docs/gamepad.md 7, 8;
   tests/fixes.txt fx1131r), linked with tests/fake/pad/pad_fk.c into that relinked program only (native builds).  The
   real main loop (`frames N`) runs with this file's reader of include/pf_pad.h: per read the buttons of the case's
   program, the default bindings (interact A, focus LB / RB, members left / up / down / right, use Y, the hands LT / RT,
   cast B, attack X, inventory Back, sheet R3 / L3, hold 4 steps, step delay 5 / repeat 1) and the case's doll order.
   The main loop reads the pad once per world step; Back opens the inventory screen inside that step and the screen's
   own loop reads the pad once per step of its own (src/app/code2/main.c pad_screen_step) - the program's steps go on
   there, and when the program ends with the screen open, B every other step leaves it.  The overlay's setter records
   what the program hands over (the items, the stars, the screen flag, the line).

   The party of chars1 has two fighters (members 1 and 2: indices 0, 1) and two empty slots.  fk_pi_case K sets case K up
   from the state saved by fk_pd_save (pad_fk.c; restored by fk_pd_path): member 3 (index 2) a copy of member 1 (index 0),
   every monster absent, no floor item, empty hands and packs but the case's items, no favourite, nothing carried, the
   fake's auto answer to a wait off (a pad action must never wait for the mouse: the run would stall); `frames N` runs the
   program; fk_pi_check K checks the result against the expectations written below by hand and, for the cases with a
   twin, against the original operations the pad replaces: case K's twin K + 1 opens the screen with Back as well, but at
   the step marked '*' (the screen's first) does what a player does with the mouse - the clicks of the screen
   (inventory_panel_click at the places a player clicks, as ui_click_dispatch hands them over; the D key's drop; the
   right click that leaves and the 3D view's click with the item; the party order's second click answered by the fake's
   auto click) - and then B; the outcome at the moment the screen is left (the party's records, the carried item, the
   floor items, the missiles, the open containers, the sheet modes, the container's slots) must be the same.  fk_pi_end
   (pad_fk.c's verdict: exit code 0x4d when every check held). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "script.h"
#include "fixes.h"
#include "pf_pad.h"
#include "pf_overlay.h"
#include "padui.h"
#include "c2state.h"
#include "records.h"
#include "codes.h"
#include "keys.h"
extern int g_party_x, g_party_y, g_party_facing, g_game_clock;
extern P32S(item_type) g_item_types;
extern unsigned char g_opt_step_movement, g_missiles[3300], g_ui_screen;
extern int g_pending_story_event, g_missile_count, g_draw_page;
extern int g_pad_last_member, g_pad_last_user, g_pad_last_caster, g_pad_last_spell;
extern struct container_type g_container_types[62];
extern struct open_container g_open_container[4];
extern void cursor_set_held_item(short item, unsigned char identified), interact_click(int x, int y, int fl), inventory_panel_click(int x, int y, int mode);
extern void floor_item_drop(int screen_col, int item_type, int identified, int origin_col, int origin_row, int thrown, int redraw);
extern void pad_ui_reset(void), pad_fav_clear(void);
extern int pad_wheel_get(int *out), pad_fav_is(int item), pad_inv_get(int *out), pad_inv_set(int kind, int m, int id);
extern unsigned char party_slot_identified(int member, int slot);
extern void party_set_slot_identified(int member, int slot, int on);
extern int fk_pd_path(int m), fk_pd_save(void);
extern int (*pf_pad_read)(struct pf_pad *pad);
#define PARTY ((struct party_member *)g->party)
#define MON(k) (&gh->monsters[k])
#define FLOOR(k) (&g->floor_items[k])
#define NFLOOR (gd->level_header.n_floor_items)
#define IT(k) (P32_GET(g_item_types)[k])
#define I_PACK  1                           /* src/game/ui/inventory.c: the targets' kinds */
#define I_DOLL  2
#define I_BOX   3
#define I_NAME  4
#define IT_POTION   0x3f
#define IT_SWORD    0x28
#define IT_DAGGER   0x2b
#define IT_ARROW    0x39
#define IT_QUIVER   6
#define IT_ARMOUR   0x0e                    /* body armour (chars1's): not for a pure mage */
#define VIEW_ROW    0x40                    /* a point of the 3D view where nothing takes a click (no sprite: the twin's throw) */
#define VIEW_COL    0xa0

static int failed_pi, helm = -1, shield = -1;
/* ------------------------------------------------------------------ the reader and the overlay recorder */
#define NP 24
struct step { unsigned btn; int lx; char ref, hl; };
static struct step prog[NP]; static int prog_n, prog_step, doll_order, hl2[3];
static int rec_inv[NP][7], rec_screen[NP], rec_clock[NP], rec_held[NP], rec_novl[NP], rec_stars[NP], rec_scr[NP], rec_frames[NP], rec_marks[NP], rec_icons[NP];
static int rec_fav[NP], rec_sheet[NP], rec_wheel[NP];
static char rec_text[NP][PF_OVL_TEXT_MAX];
static int ovl_n, ovl_stars, ovl_scr, ovl_frames, ovl_marks, ovl_icons; static char ovl_text[PF_OVL_TEXT_MAX];
static void ovl_set(const struct pf_overlay_item *items, int n)
{
    int k;
    ovl_n = n; ovl_text[0] = 0; ovl_stars = ovl_frames = ovl_marks = ovl_icons = 0; ovl_scr = n > 0 && items[0].screen;
    for (k = 0; k < n && k < PF_OVERLAY_MAX; k++) {
        if (items[k].kind == PF_OVL_TEXT && !ovl_text[0]) { memcpy(ovl_text, items[k].text, sizeof ovl_text); ovl_text[PF_OVL_TEXT_MAX - 1] = 0; }
        if (items[k].kind == PF_OVL_GLYPH && items[k].glyph == PF_OVL_STAR) ovl_stars++;
        else if (items[k].kind == PF_OVL_GLYPH) ovl_marks++;
        if (items[k].kind == PF_OVL_FRAME) ovl_frames++;
        if (items[k].kind == PF_OVL_IMAGE) ovl_icons++;
    }
}
static void img_set(int slot, int w, int h, int key, const unsigned char *pixels) { (void)slot; (void)w; (void)h; (void)key; (void)pixels; }
void (*pf_overlay_set)(const struct pf_overlay_item *items, int n) = ovl_set;
void (*pf_overlay_image)(int slot, int w, int h, int key, const unsigned char *pixels) = img_set;

/* the outcome when the screen is left (the twins' comparison) */
struct snap { unsigned char party[0x920]; int held, held_ident, nfloor, nmiss; unsigned char floor[22], miss[22], open[16], box[64]; int sheet[4], box_mask; };
static struct snap out_pad[40]; static int out_taken[40], cur_case, box_type = -1, was_open;
extern unsigned char g_party[0x920];
static void take_snap(struct snap *o)
{
    memset(o, 0, sizeof *o);
    memcpy(o->party, g_party, sizeof o->party);
    o->held = pnt->cursor.held_item; o->held_ident = pnt->cursor.held_identified; o->nfloor = NFLOOR; o->nmiss = g_missile_count;
    if (NFLOOR > 0) memcpy(o->floor, FLOOR(NFLOOR - 1), sizeof o->floor < sizeof *FLOOR(0) ? sizeof o->floor : sizeof *FLOOR(0));
    if (g_missile_count > 0) memcpy(o->miss, g_missiles + 22 * (g_missile_count - 1), 22);
    memcpy(o->open, g_open_container, sizeof o->open);
    memcpy(o->sheet, pnl->member_sheet_mode, sizeof o->sheet);
    if (box_type >= 0) { memcpy(o->box, P32_GET(g_container_types[box_type].slots), 2 * g_container_types[box_type].capacity); o->box_mask = g_container_types[box_type].id_mask; }
}

static void (*ref_op)(void);                /* the twin's original operations, at its step marked '*' */
static int pi_reader(struct pf_pad *p)
{
    int s = prog_step, w[6], k;
    memset(p, 0, sizeof *p);
    p->present = 1;
    p->forward = PF_PAD_FORWARD; p->turn = PF_PAD_TURN; p->strafe = PF_PAD_STRAFE; p->attack = PF_PAD_ATTACK;
    p->interact = PF_PAD_INTERACT; p->prev = PF_PAD_PREV; p->next = PF_PAD_NEXT;
    p->member[0] = PF_PAD_MEMBER1; p->member[1] = PF_PAD_MEMBER2; p->member[2] = PF_PAD_MEMBER3; p->member[3] = PF_PAD_MEMBER4;
    p->step_delay = PF_PAD_STEP_DELAY; p->step_repeat = PF_PAD_STEP_REPEAT; p->hold = PF_PAD_HOLD;
    p->use = PF_PAD_USE; p->lhand = PF_PAD_LHAND; p->rhand = PF_PAD_RHAND; p->pause = 1; p->cast = PF_PAD_CAST;
    p->inventory = PF_PAD_INVENTORY; p->sheet = PF_PAD_SHEET; p->sheet_all = PF_PAD_SHEET_ALL; p->doll_order = doll_order;
    if (g_ui_screen == UI_SCREEN_INVENTORY) was_open = 1;
    else if (was_open && !out_taken[cur_case]) { take_snap(&out_pad[cur_case]); out_taken[cur_case] = 1; }
    if (s < NP) {
        pad_inv_get(rec_inv[s]); rec_screen[s] = g_ui_screen; rec_clock[s] = g_game_clock; rec_held[s] = pnt->cursor.held_item;
        rec_novl[s] = ovl_n; rec_stars[s] = ovl_stars; rec_scr[s] = ovl_scr; rec_frames[s] = ovl_frames; rec_marks[s] = ovl_marks; rec_icons[s] = ovl_icons;
        memcpy(rec_text[s], ovl_text, sizeof ovl_text);
        rec_fav[s] = pad_fav_is(IT_DAGGER);
        for (rec_sheet[s] = k = 0; k < 4; k++) if (pnl->member_sheet_mode[k]) rec_sheet[s] |= 1 << k;
        pad_wheel_get(w); rec_wheel[s] = w[0];
    }
    if (s < prog_n) {
        if (prog[s].hl) pad_inv_set(hl2[0], hl2[1], hl2[2]);
        if (prog[s].ref && ref_op) ref_op();
        p->buttons = prog[s].btn; p->axis[PF_PAD_LX] = prog[s].lx;
    } else if (g_ui_screen == UI_SCREEN_INVENTORY) p->buttons = (s & 1) ? PF_PAD_B : 0;   /* the program over: the screen left */
    prog_step++;
    return 1;
}
/* the program: steps separated by spaces, each a group of letters - . nothing, L / U / D / R the D-pad, a A, B B, x X,
   y Y, l LB, r RB, k Back, < LT, > RT, s R3, S L3, j the left stick to the right; h the case's second highlight put
   (pad_inv_set) before the step's buttons act; * the twin's original operations at this step (the twin's pad: B at this
   step, which leaves the screen; nothing at the later steps) */
static void program(const char *spec, int twin)
{
    const char *c = spec; struct step *st; int after = 0;
    prog_n = 0; prog_step = 0; memset(prog, 0, sizeof prog);
    while (*c && prog_n < NP) {
        while (*c == ' ') c++;
        if (!*c) break;
        st = &prog[prog_n];
        for (; *c && *c != ' '; c++) {
            switch (*c) {
            case 'L': st->btn |= PF_PAD_LEFT; break;
            case 'U': st->btn |= PF_PAD_UP; break;
            case 'D': st->btn |= PF_PAD_DOWN; break;
            case 'R': st->btn |= PF_PAD_RIGHT; break;
            case 'a': st->btn |= PF_PAD_A; break;
            case 'B': st->btn |= PF_PAD_B; break;
            case 'x': st->btn |= PF_PAD_X; break;
            case 'y': st->btn |= PF_PAD_USE; break;
            case 'l': st->btn |= PF_PAD_LB; break;
            case 'r': st->btn |= PF_PAD_RB; break;
            case 'k': st->btn |= PF_PAD_BACK; break;
            case '<': st->btn |= PF_PAD_LT; break;
            case '>': st->btn |= PF_PAD_RT; break;
            case 's': st->btn |= PF_PAD_SHEET; break;
            case 'S': st->btn |= PF_PAD_LS; break;
            case 'j': st->lx = PF_PAD_ONE; break;
            case 'h': st->hl = 1; break;
            case '*': st->ref = 1; break;
            }
        }
        if (twin && after) { st->btn = 0; st->lx = 0; st->hl = 0; }
        if (st->ref && twin) { st->btn = PF_PAD_B; after = 1; }
        prog_n++;
    }
}

/* ------------------------------------------------------------------ the cases */
static void pose(int col, int row, int facing) { g_party_x = (col << 16) | 0x8000; g_party_y = (row << 16) | 0x8000; g_party_facing = facing; }
static void put(int m, int slot, int item, int ident) { PARTY[m].inv[slot] = (short)item; party_set_slot_identified(m, slot, ident); }
static void click(int row, int col, int mode) { pnt->save_rects[0].x = -1; pnt->save_rects[0].y = -1; pnt->save_rects[0].w = -1; pnt->save_rects[0].h = -1; inventory_panel_click(row, col, mode); }
/* the places a player clicks (the screen's coordinates, worked out from inventory.c's hit tests) */
#define PACK_ROW(k)     (0x129 + (k) / 4 * 0x22 + 0x10)
#define PACK_COL(m, k)  ((m) * 0x50 + 5 + (k) % 4 * 0x12 + 8)

struct picase { const char *name; const char *program; int hk, hm, hid; };
static const struct picase cases[] = {
    /*  0 */ { "open.leave",     "k . . B . .",                    0 },
    /*  1 */ { "nav",            "k . R . R . R . R . U . B .",    0 },
    /*  2 */ { "lift.place",     "k * a . R . R . a . B .",        0 },
    /*  3 */ { "lift.place.ref", "k * a . R . R . a . B .",        0 },
    /*  4 */ { "equip.left",     "k * x . B .",                    I_PACK, 0, 1 },
    /*  5 */ { "equip.left.ref", "k * x . B .",                    I_PACK, 0, 1 },
    /*  6 */ { "equip.right",    "k * x . B .",                    I_PACK, 0, 1 },
    /*  7 */ { "equip.right.ref", "k * x . B .",                   I_PACK, 0, 1 },
    /*  8 */ { "equip.swap",     "k * x . B .",                    I_PACK, 0, 1 },
    /*  9 */ { "equip.swap.ref", "k * x . B .",                    I_PACK, 0, 1 },
    /* 10 */ { "unequip",        "k * x . B .",                    I_DOLL, 0, 0 },
    /* 11 */ { "unequip.ref",    "k * x . B .",                    I_DOLL, 0, 0 },
    /* 12 */ { "give",           "k * a a a a a aU a . . B .",     0 },
    /* 13 */ { "give.ref",       "k * a a a a a aU a . . B .",     0 },
    /* 14 */ { "give.cancel",    "k . a a a a a . . B .",          0 },
    /* 15 */ { "drop",           "k * < . . B .",                  0 },
    /* 16 */ { "drop.ref",       "k * < . . B .",                  0 },
    /* 17 */ { "throw",          "k * > . . .",                    0 },
    /* 18 */ { "throw.ref",      "k * > . . .",                    0 },
    /* 19 */ { "order",          "k * a . R . a . B .",            I_NAME, 0, 0 },
    /* 20 */ { "order.ref",      "k * a . R . a . B .",            I_NAME, 0, 0 },
    /* 21 */ { "armour.mage",    "k * x . B .",                    I_PACK, 0, 1 },
    /* 22 */ { "armour.mage.ref", "k * x . B .",                   I_PACK, 0, 1 },
    /* 23 */ { "favourite",      "k . y . . y . . B .",            0 },
    /* 24 */ { "sheet",          "k . S . s . B .",                0 },
    /* 25 */ { "carried.back",   "k . R . R . a . L . B . . B .",  0 },
    /* 26 */ { "carried.mouse",  "k . B . . B .",                  0 },
    /* 27 */ { "no.room",        "k . B . . B . .",                0 },
    /* 28 */ { "box",            "k . a . h . a . B .",            0 },
    /* 29 */ { "b.after.leave",  "k . B B B B B B B B . .",       0 },
    /* 30 */ { "doll.order",     "k . U . U . U . U . U . B .",    I_DOLL, 0, 8 },
    /* 31 */ { "stick.repeat",   "k . j j j j j j j j . B .",      0 },
    /* 32 */ { "back.toggle",    "k . k . . . .",                  0 },
    /* 33 */ { "lb.rb",          "k . r . r . l . B .",            0 },
    /* 34 */ { "a.held.nav",     "k . a aR . . B .",               0 },
};
#define NCASES ((int)(sizeof cases / sizeof cases[0]))
static short box_saved[64]; static int box_saved_mask, nfloor_before, nmiss_before;
static char name0[16], name1[16];

/* fk_pi_items: the items the cases use, found in the game's tables (printed) */
int fk_pi_items(void)
{
    int k;
    for (k = 0; k < gd->item_type_count && k < 0x130; k++) {
        if (shield < 0 && IT(k).cls == ITEM_CLASS_SHIELD) shield = k;
        if (helm < 0 && IT(k).cls == ITEM_CLASS_HELM) helm = k;
    }
    box_type = IT(IT_QUIVER).sub;
    fk_out("  items: potion %s, sword %s, dagger %s, arrow %s, quiver %s (container %d: %d slots, kind %d), armour %s, shield %x %s, helm %x %s",
           IT(IT_POTION).name, IT(IT_SWORD).name, IT(IT_DAGGER).name, IT(IT_ARROW).name, IT(IT_QUIVER).name, box_type,
           g_container_types[box_type].capacity, g_container_types[box_type].kind, IT(IT_ARMOUR).name, shield, shield >= 0 ? IT(shield).name : "-",
           helm, helm >= 0 ? IT(helm).name : "-");
    return 0;
}

/* the twins' original operations: the mouse's clicks on the screen */
static void ref_lift_place(void) { click(PACK_ROW(0), PACK_COL(0, 0), CLICK_LEFT); click(PACK_ROW(2), PACK_COL(0, 2), CLICK_LEFT); }
static void ref_equip_left(void) { click(PACK_ROW(1), PACK_COL(0, 1), CLICK_LEFT); click(0x80, 0x10, CLICK_LEFT); if (pnt->cursor.held_item != -1) click(PACK_ROW(1), PACK_COL(0, 1), CLICK_LEFT); }
static void ref_equip_right(void) { click(PACK_ROW(1), PACK_COL(0, 1), CLICK_LEFT); click(0x80, 0x40, CLICK_LEFT); }
static void ref_unequip(void) { click(140, 39, CLICK_LEFT); click(PACK_ROW(1), PACK_COL(0, 1), CLICK_LEFT); }   /* the helm (the head's hot spot), pack slot 1 */
static void ref_give(void) { click(PACK_ROW(0), PACK_COL(0, 0), CLICK_LEFT); click(PACK_ROW(1), PACK_COL(1, 1), CLICK_LEFT); }   /* member 2's first free slot */
static void ref_drop(void)
{
    click(PACK_ROW(0), PACK_COL(0, 0), CLICK_LEFT);
    floor_item_drop(0x80, pnt->cursor.held_item, pnt->cursor.held_identified, g_party_x, g_party_y, 1, 1);   /* the screen's D key */
}
static void ref_throw(void)
{
    click(PACK_ROW(0), PACK_COL(0, 0), CLICK_LEFT);
    click(0x30, 0x30, CLICK_RIGHT);         /* the right click on the portrait: the screen left */
    interact_click(VIEW_ROW, VIEW_COL, 1);  /* the 3D view's click with the item where nothing takes it */
}
static void ref_order(void)
{
    fk_auto_row = 8; fk_auto_col = 0x50 + 0x28;   /* the second click: member 2's name bar */
    click(8, 0x28, CLICK_LEFT);             /* member 1's name bar: party_swap_members waits for the second click */
    fk_auto_row = -1;
}

int fk_pi_case(int k)
{
    const struct picase *c = &cases[k]; int m, i, twin = k == 3 || k == 5 || k == 7 || k == 9 || k == 11 || k == 13 || k == 16 || k == 18 || k == 20 || k == 22;
    fk_pd_path(3);                          /* the saved state back (pad_fk.c) */
    pad_ui_reset(); pad_fav_clear();
    pf_pad_read = pi_reader;
    for (i = 0; i < gd->level_header.n_monsters; i++) MON(i)->absent = 1;
    NFLOOR = 0;
    memcpy(&PARTY[2], &PARTY[0], sizeof PARTY[0]); strcpy(PARTY[2].name, "EF");
    for (m = 0; m < 4; m++) {
        PARTY[m].hand_cooldown[0] = PARTY[m].hand_cooldown[1] = 0; PARTY[m].hand_ready[0] = PARTY[m].hand_ready[1] = 0;
        if (PARTY[m].status & MEMBER_GONE) continue;
        for (i = 0; i < 21; i++) put(m, i, -1, 0);
        PARTY[m].hp = PARTY[m].hp_max; PARTY[m].status = 0; PARTY[m].effects = 0; PARTY[m].caster = 0;
        pnl->member_sheet_mode[m] = 0;
        g_open_container[m].kind = g_open_container[m].type = g_open_container[m].state = g_open_container[m].item = -1;
    }
    pnl->member_sheet_mode[3] = 0;
    pnl->spellpanel_open[0] = pnl->spellpanel_open[1] = 0; pnl->spellpanel_busy_until[0] = pnl->spellpanel_busy_until[1] = 0;
    if (pnt->cursor.held_item != -1) cursor_set_held_item(-1, 0);
    g_pad_last_member = 0; g_pad_last_user = 0; g_pad_last_caster = 0; g_pad_last_spell = 0; g_pending_story_event = 0; g_opt_step_movement = 0;
    gh->msg_text[0] = 0;
    pose(24, 21, 180);
    ref_op = 0; doll_order = 0; hl2[0] = 0; cur_case = k; was_open = 0; out_taken[k] = 0;
    fk_auto_row = -1;                       /* a wait for the mouse would stall the run */
    memcpy(box_saved, P32_GET(g_container_types[box_type].slots), 2 * g_container_types[box_type].capacity); box_saved_mask = g_container_types[box_type].id_mask;
    for (i = 0; i < g_container_types[box_type].capacity; i++) P32_GET(g_container_types[box_type].slots)[i] = -1;
    g_container_types[box_type].id_mask = 0;
    program(c->program, twin);
    put(0, 0, IT_DAGGER, 1);                /* most cases: the dagger in member 1's first pack slot */
    switch (k) {
    case 2: case 3: ref_op = ref_lift_place; break;
    case 4: case 5: put(0, 0, -1, 0); put(0, 1, IT_SWORD, 1); ref_op = ref_equip_left; break;
    case 6: case 7: put(0, 0, -1, 0); put(0, 1, IT_SWORD, 1); put(0, SLOT_HAND0, IT_DAGGER, 1); ref_op = ref_equip_right; break;
    case 8: case 9: put(0, 0, -1, 0); put(0, 1, IT_SWORD, 0); put(0, SLOT_HAND0, IT_DAGGER, 1); put(0, SLOT_HAND1, shield, 1); ref_op = ref_equip_left; break;
    case 10: case 11: put(0, 0, IT_POTION, 0); put(0, SLOT_HEAD, helm, 1); ref_op = ref_unequip; break;
    case 12: case 13: put(1, 0, IT_POTION, 0); ref_op = ref_give; break;
    case 15: case 16: ref_op = ref_drop; break;
    case 17: case 18: ref_op = ref_throw; break;
    case 19: case 20: ref_op = ref_order; break;
    case 21: case 22: put(0, 0, -1, 0); put(0, 1, IT_ARMOUR, 1); PARTY[0].cls[0] = CLASS_MAGE; PARTY[0].cls[1] = CLASS_NONE; PARTY[0].cls[2] = CLASS_NONE; ref_op = ref_equip_left; break;
    case 23: put(1, 3, IT_DAGGER, 0); break;
    case 25: put(0, 0, -1, 0); put(0, 2, IT_DAGGER, 1); break;   /* lifted from the third slot: the first free one is another */
    case 26: cursor_set_held_item(IT_POTION, 1); break;   /* the mouse left the potion on the cursor */
    case 27: for (m = 0; m < 3; m++) for (i = 0; i < PACK_SLOTS; i++) put(m, i, IT_POTION, 0); cursor_set_held_item(IT_DAGGER, 1); break;
    case 28:                                /* a quiver in the right hand, its window open; an arrow in the pack */
        put(0, 0, IT_ARROW, 1); put(0, SLOT_HAND1, IT_QUIVER, 1);
        g_open_container[0].kind = (signed char)g_container_types[box_type].kind; g_open_container[0].type = (signed char)box_type;
        g_open_container[0].state = 3; g_open_container[0].item = IT_QUIVER;
        hl2[0] = I_BOX; hl2[1] = 0; hl2[2] = 0;
        break;
    case 29: PARTY[1].caster = CASTER_PRIEST; break;   /* a caster: B held in the 3D view would open his Spells wheel */
    case 30: doll_order = 1; break;
    }
    if (!twin) ref_op = 0;                  /* the mouse's clicks only in the twin */
    if (c->hk) { hl2[0] = c->hk; hl2[1] = c->hm; hl2[2] = c->hid; prog[1].hl = 1; }
    memset(rec_inv, -1, sizeof rec_inv); memset(rec_screen, -1, sizeof rec_screen); memset(rec_held, -2, sizeof rec_held);   /* steps not reached */
    memset(rec_wheel, 0, sizeof rec_wheel); memset(rec_text, 0, sizeof rec_text); memset(rec_fav, -1, sizeof rec_fav); memset(rec_sheet, -1, sizeof rec_sheet);
    strcpy(name0, PARTY[0].name); strcpy(name1, PARTY[1].name);
    nfloor_before = NFLOOR; nmiss_before = g_missile_count;
    ovl_n = 0; ovl_text[0] = 0;
    return 0;
}

static int same_snap(int a, int b) { return out_taken[a] && out_taken[b] && !memcmp(&out_pad[a], &out_pad[b], sizeof out_pad[a]); }
static const char *diff_snap(int a, int b)
{
    static char w[200]; int i;
    struct snap *x = &out_pad[a], *y = &out_pad[b];
    if (!out_taken[a] || !out_taken[b]) { sprintf(w, "not left (%d %d)", out_taken[a], out_taken[b]); return w; }
    for (i = 0; i < (int)sizeof x->party && x->party[i] == y->party[i]; i++) ;
    sprintf(w, "party from byte %d (member %d +%x: %02x / %02x); held %x/%x %d/%d floor %d/%d missiles %d/%d open %d sheet %d box %d", i < (int)sizeof x->party ? i : -1,
            i / 0x248, i % 0x248, i < (int)sizeof x->party ? x->party[i] : 0, i < (int)sizeof x->party ? y->party[i] : 0, x->held, y->held, x->held_ident, y->held_ident, x->nfloor, y->nfloor, x->nmiss, y->nmiss,
            memcmp(x->open, y->open, 16) != 0, memcmp(x->sheet, y->sheet, sizeof x->sheet) != 0, memcmp(x->box, y->box, 64) != 0 || x->box_mask != y->box_mask);
    return w;
}
static int inv_is(int s, int kind, int m, int id) { return s < NP && rec_inv[s][0] == kind && rec_inv[s][1] == m && rec_inv[s][2] == id; }

int fk_pi_check(int k)
{
    const struct picase *c = &cases[k]; char why[700]; int ok = 0, i, n;
    why[0] = 0;
    switch (k) {
    case 0:                                 /* Back: the screen, the highlight on member 1's first pack slot, the overlay anywhere on
                                               the picture naming the dagger, the world stopped; B leaves, no overlay after */
        sprintf(why, "screen %d %d %d %d, highlight %d %d %d, overlay %d items screen %d line '%s', clock %d %d, after: %d items screen %d",
                rec_screen[0], rec_screen[1], rec_screen[3], rec_screen[4], rec_inv[1][0], rec_inv[1][1], rec_inv[1][2], rec_novl[2], rec_scr[2], rec_text[2],
                rec_clock[1], rec_clock[3], rec_novl[5], rec_scr[5]);
        ok = rec_screen[0] == 0 && rec_screen[1] == 1 && rec_screen[3] == 1 && rec_screen[4] == 0 && inv_is(1, I_PACK, 0, 0) && rec_novl[2] >= 3 && rec_scr[2]
             && strstr(rec_text[2], IT(IT_DAGGER).name) && rec_clock[1] == rec_clock[3] && rec_novl[5] == 0 && !rec_scr[5] && g_ui_screen == 0;
        break;
    case 1:                                 /* right through the pack into member 2's column, up into his paper doll (the left ring) */
        sprintf(why, "steps 3 5 7 9 11: %d/%d/%d %d/%d/%d %d/%d/%d %d/%d/%d %d/%d/%d", rec_inv[3][0], rec_inv[3][1], rec_inv[3][2], rec_inv[5][0], rec_inv[5][1], rec_inv[5][2],
                rec_inv[7][0], rec_inv[7][1], rec_inv[7][2], rec_inv[9][0], rec_inv[9][1], rec_inv[9][2], rec_inv[11][0], rec_inv[11][1], rec_inv[11][2]);
        ok = inv_is(3, I_PACK, 0, 1) && inv_is(5, I_PACK, 0, 2) && inv_is(7, I_PACK, 0, 3) && inv_is(9, I_PACK, 1, 0) && inv_is(11, I_DOLL, 1, 6) && rec_screen[13] == 0;
        break;
    case 2: case 4: case 6: case 8: case 15: case 19: ok = out_taken[k]; break;   /* compared with the twin */
    case 10:                                /* X unequips at once: nothing left carried */
        sprintf(why, "held after X %x", rec_held[3]);
        ok = out_taken[k] && rec_held[3] == -1;
        break;
    case 12:                                /* held A: the chooser (the members' columns framed with their marks, the line) */
        sprintf(why, "chooser at 6 %d, frames %d marks %d, line '%s'", rec_inv[6][5], rec_frames[6], rec_marks[6], rec_text[6]);
        ok = out_taken[k] && rec_inv[6][5] == 1 && rec_frames[6] == 3 && rec_marks[6] == 3 && strstr(rec_text[6], "GIVE") && !rec_inv[9][5];
        break;
    case 17:                                /* RT leaves the screen at once */
        sprintf(why, "screen %d %d", rec_screen[2], rec_screen[3]);
        ok = out_taken[k] && rec_screen[2] == 1 && rec_screen[3] == 0;
        break;
    case 21:                                /* the class rule refuses: the line says so */
        sprintf(why, "line '%s'", rec_text[3]);
        ok = out_taken[k] && strstr(rec_text[3], "CANNOT EQUIP") != 0;
        break;
    case 3: case 5: case 7: case 9: case 11: case 13: case 16: case 18: case 20: case 22:
        strcpy(why, diff_snap(k - 1, k));
        ok = same_snap(k - 1, k);
        if (k == 3) ok = ok && PARTY[0].inv[2] == IT_DAGGER && PARTY[0].inv[0] == -1 && party_slot_identified(0, 2) && pnt->cursor.held_item == -1;
        if (k == 5) ok = ok && PARTY[0].inv[SLOT_HAND0] == IT_SWORD && PARTY[0].inv[1] == -1;
        if (k == 7) ok = ok && PARTY[0].inv[SLOT_HAND1] == IT_SWORD && PARTY[0].inv[SLOT_HAND0] == IT_DAGGER && PARTY[0].inv[1] == -1;
        if (k == 9) ok = ok && PARTY[0].inv[SLOT_HAND0] == IT_SWORD && PARTY[0].inv[1] == IT_DAGGER && PARTY[0].inv[SLOT_HAND1] == shield && party_slot_identified(0, 1);
        if (k == 11) ok = ok && PARTY[0].inv[SLOT_HEAD] == -1 && PARTY[0].inv[1] == helm;
        if (k == 13) ok = ok && PARTY[1].inv[1] == IT_DAGGER && PARTY[0].inv[0] == -1;
        if (k == 16) ok = ok && out_pad[k].nfloor == nfloor_before + 1 && FLOOR(NFLOOR - 1)->type == IT_DAGGER && PARTY[0].inv[0] == -1;
        if (k == 18) ok = ok && out_pad[k].nfloor == nfloor_before + 1 && FLOOR(NFLOOR - 1)->type == IT_DAGGER && out_pad[k].held == -1 && PARTY[0].inv[0] == -1;   /* the
                                               throw's flight is made at once (thrown_item_launch): the dagger lies where it fell */
        if (k == 20) ok = ok && !strcmp(PARTY[0].name, name1) && !strcmp(PARTY[1].name, name0) && PARTY[1].inv[0] == IT_DAGGER;
        if (k == 22) ok = ok && PARTY[0].inv[1] == IT_ARMOUR && PARTY[0].inv[SLOT_BODY] == -1 && out_pad[k].held == -1;
        if (k == 20) sprintf(why + strlen(why), "; names %s %s", PARTY[0].name, PARTY[1].name);
        break;
    case 14:                                /* the chooser, A released without a direction: nothing given */
        sprintf(why, "chooser at 6 %d, at 8 %d, dagger %x", rec_inv[6][5], rec_inv[8][5], PARTY[0].inv[0]);
        ok = rec_inv[6][5] == 1 && rec_inv[8][5] == 0 && PARTY[0].inv[0] == IT_DAGGER && PARTY[1].inv[0] == -1 && pnt->cursor.held_item == -1;
        break;
    case 23:                                /* Y: the dagger's number a favourite - both daggers starred; Y again: none */
        sprintf(why, "favourite %d %d %d, stars %d %d", rec_fav[2], rec_fav[3], rec_fav[6], rec_stars[4], rec_stars[7]);
        ok = !rec_fav[2] && rec_fav[3] && !rec_fav[6] && rec_stars[4] == 2 && rec_stars[7] == 0;
        break;
    case 24:                                /* L3: every panel the opposite of member 1's (the sheet); R3: member 1's back to the pack */
        sprintf(why, "sheets %x %x %x, highlight after L3 %d/%d", rec_sheet[2], rec_sheet[3], rec_sheet[5], rec_inv[3][0], rec_inv[3][1]);
        ok = rec_sheet[2] == 0 && rec_sheet[3] == 0xf && rec_sheet[5] == 0xe && inv_is(3, I_NAME, 0, 0);
        break;
    case 25:                                /* lifted from the third slot, moved, B: back into that slot (not the first free one), the
                                               screen stays; B again leaves */
        sprintf(why, "held %x at 8, %x at 11, screen %d %d, pack %x %x %x", rec_held[8], rec_held[11], rec_screen[11], rec_screen[14], PARTY[0].inv[0], PARTY[0].inv[1], PARTY[0].inv[2]);
        ok = rec_held[8] == IT_DAGGER && rec_icons[8] == 1 && rec_held[11] == -1 && rec_screen[11] == 1 && rec_screen[14] == 0 && PARTY[0].inv[2] == IT_DAGGER && PARTY[0].inv[0] == -1;
        break;
    case 26:                                /* the mouse's carried potion: B puts it into the first free pack slot */
        sprintf(why, "held %x at 3, screen %d %d, slot 1 %x", rec_held[3], rec_screen[3], rec_screen[6], PARTY[0].inv[1]);
        ok = rec_held[3] == -1 && rec_screen[3] == 1 && rec_screen[6] == 0 && PARTY[0].inv[1] == IT_POTION && party_slot_identified(0, 1);
        break;
    case 27:                                /* no room anywhere: B says so and stays; B again leaves with the dagger carried */
        sprintf(why, "screen %d %d, held %x, line '%s'", rec_screen[3], rec_screen[6], pnt->cursor.held_item, rec_text[3]);
        ok = rec_screen[3] == 1 && rec_screen[6] == 0 && pnt->cursor.held_item == IT_DAGGER && strstr(rec_text[3], "NO ROOM");
        break;
    case 28:                                /* the arrow lifted, the window's first slot highlighted, A places it into the quiver */
        n = 0;
        for (i = 0; i < g_container_types[box_type].capacity; i++) if (P32_GET(g_container_types[box_type].slots)[i] == IT_ARROW) n++;
        sprintf(why, "highlight at 5 %d/%d/%d, arrows in the quiver %d (slot 0 %x), pack %x, held %x", rec_inv[5][0], rec_inv[5][1], rec_inv[5][2], n,
                P32_GET(g_container_types[box_type].slots)[0], PARTY[0].inv[0], pnt->cursor.held_item);
        ok = inv_is(5, I_BOX, 0, 0) && P32_GET(g_container_types[box_type].slots)[0] == IT_ARROW && n == 1 && PARTY[0].inv[0] == -1 && pnt->cursor.held_item == -1
             && (g_container_types[box_type].id_mask & 1);
        break;
    case 29:                                /* B leaves; held on in the 3D view it is no Cast (no Spells wheel) */
        for (n = 0, i = 3; i < 12; i++) if (rec_wheel[i]) n++;
        sprintf(why, "screen %d, wheel open at %d steps", rec_screen[3], n);
        ok = rec_screen[3] == 0 && n == 0;
        break;
    case 30:                                /* the fixed order: the left hand, gloves, key, body, amulet, head */
        sprintf(why, "ids %d %d %d %d %d %d", rec_inv[2][2], rec_inv[3][2], rec_inv[5][2], rec_inv[7][2], rec_inv[9][2], rec_inv[11][2]);
        ok = inv_is(2, I_DOLL, 0, 8) && inv_is(3, I_DOLL, 0, 4) && inv_is(5, I_DOLL, 0, 3) && inv_is(7, I_DOLL, 0, 2) && inv_is(9, I_DOLL, 0, 1) && inv_is(11, I_DOLL, 0, 0);
        break;
    case 31:                                /* the stick held: a move at its edge, again after 5 steps, then every step */
        sprintf(why, "ids 3 7 8 9 10: %d %d %d %d %d/%d", rec_inv[3][2], rec_inv[7][2], rec_inv[8][2], rec_inv[9][2], rec_inv[10][1], rec_inv[10][2]);
        ok = inv_is(3, I_PACK, 0, 1) && inv_is(7, I_PACK, 0, 1) && inv_is(8, I_PACK, 0, 2) && inv_is(9, I_PACK, 0, 3) && inv_is(10, I_PACK, 1, 0);
        break;
    case 33:                                /* RB: the next member's column (the same slot), again; LB: back */
        sprintf(why, "members %d %d %d (kinds %d %d %d)", rec_inv[3][1], rec_inv[5][1], rec_inv[7][1], rec_inv[3][0], rec_inv[5][0], rec_inv[7][0]);
        ok = inv_is(3, I_PACK, 1, 0) && inv_is(5, I_PACK, 2, 0) && inv_is(7, I_PACK, 1, 0);
        break;
    case 34:                                /* the D-pad while A is held moves nothing: the tap lifts the dagger where it was */
        sprintf(why, "highlight %d/%d/%d, held %x", rec_inv[5][0], rec_inv[5][1], rec_inv[5][2], rec_held[5]);
        ok = inv_is(5, I_PACK, 0, 0) && rec_held[5] == IT_DAGGER;
        break;
    case 32:                                /* Back leaves too; held on it does not open the screen again */
        sprintf(why, "screen %d %d %d %d", rec_screen[1], rec_screen[3], rec_screen[4], rec_screen[6]);
        ok = rec_screen[1] == 1 && rec_screen[3] == 0 && rec_screen[4] == 0 && rec_screen[6] == 0;
        break;
    }
    fk_out("  case %-16s %s%s%s", c->name, ok ? "as expected" : "UNEXPECTED", why[0] ? ": " : "", why);
    if (!ok) { failed_pi = 1; fk_out("  (message line: %s; screen %d)", gh->msg_text, g_ui_screen); }
    pf_pad_read = 0;
    if (g_ui_screen == UI_SCREEN_INVENTORY) fk_out("  (the screen is still open)");
    if (pnt->cursor.held_item != -1) cursor_set_held_item(-1, 0);
    memcpy(P32_GET(g_container_types[box_type].slots), box_saved, 2 * g_container_types[box_type].capacity); g_container_types[box_type].id_mask = (unsigned char)box_saved_mask;
    fk_auto_row = 200; fk_auto_col = 160;   /* the script's answer again */
    return 0;
}

extern int fk_pd_end(void);
int fk_pi_end(void) { if (failed_pi) { fk_out("  a check of the fifth slice failed"); exit(0x70); } return fk_pd_end(); }
