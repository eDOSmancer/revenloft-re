/* Helpers of the game pad's second slice (FIX_B1131; lane 6.J: docs/fixes.md B1131, docs/gamepad.md 6; tests/fixes.txt
   fx1131i), linked with tests/fake/pad/pad_fk.c into that relinked program only (native builds).  The real main loop
   (`frames N`) runs with this file's reader of include/pf_pad.h: per world step the buttons and sticks of the case's
   program, the default bindings (interact A, focus LB / RB, members left / up / down / right, hold 4 steps).  The
   overlay setter of include/pf_overlay.h records what the main loop hands over.

   fk_px_case K sets case K up from the state saved by fk_pd_save (pad_fk.c; restored by fk_pd_path): the party's pose,
   every monster absent (but the case's), the floor items of the case only, the members' inventories; `frames N` runs
   the program; fk_px_check K checks the result against the expectations written below by hand and prints one line.
   fk_px_step M (step movement's repeat against the keyboard), fk_px_monsters (the monsters in step movement) and
   fk_pd_end (pad_fk.c: exit code 0x4d when every check held).

   Lane 6.Q: the focus marker is drawn only with the setting pad-marker 1 (the reader's `marker`; default 0).  Per step the
   reader records whether the marker is on the page on screen at the focus point (marker_shown: the marker drawn there once
   more changes nothing); every case of the default setting checks that it never is, the cases marker.on / marker.off check
   it with and without the setting while A acts on the same candidate.

   Lane 6.R: A acts on a switch or a door only when it is aimed at (setting pad-aim, the reader's `aim`: its hit area
   within that many view columns of the view's two middle columns; the cases run the default 28 unless they say
   otherwise); LB / RB step the focus only with pad-marker 1.  Per step the reader records whether a switch or a door
   was a candidate.  The spans of the switch of level 0 (10, 15) the cases use were measured on the game's data
   (docs/REFACTOR.md 6.7 "Status: 6.R"): from (11, 15) facing 90 at the cell's centre 115 .. 154 (aimed), facing 65
   66 .. 106 (aimed from 21 on), facing 115 162 .. 205 (from 34 on), facing 48 28 .. 73, facing 132 196 .. 247; walking
   past in column 9 facing 0 at rows 0x0e8000 191 .. 200 and 0x0f0000 226 .. 250 (never aimed). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "script.h"
#include "fixes.h"
#include "pf_pad.h"
#include "pf_overlay.h"
#include "c2state.h"
#include "codes.h"
#include "keys.h"
extern unsigned short g_level_map[128 * 128];
extern int g_party_x, g_party_y, g_party_facing, g_game_clock;
extern P32S(item_type) g_item_types;
extern struct container_type g_container_types[62];
extern unsigned char g_opt_step_movement, g_doors_moving;
extern int g_pending_story_event, g_draw_page;
extern short g_menu_request, g_mouse_cb_row, g_mouse_cb_col;
extern unsigned char g_click_queue[2];
extern unsigned char g_cursor_save_under[2][0x400];
extern int g_pad_cursor_hidden, g_cursor_suppressed, g_pad_focus, g_pad_last_member, g_pad_marker;
extern unsigned g_pad_marks_drawn;
extern void pad_focus_draw(int page), gfx_put_block(void *src, int row, int col, int w, int h);
extern unsigned char *level_find_cell_object(int col, int row);
extern int pad_cand_get(int k, int *out);
extern void pad_ui_reset(void);
extern void move_step_vector(int *col_step, int *row_step, int dist, int ang);
extern void input_post_move(int key), gfx_get_block(void *dst, int row, int col, int w, int h), pagestack_push(int), pagestack_pop(void);
extern void interact_toggle_step_mode(void), cursor_set_held_item(short item, unsigned char identified);
extern int fk_pd_path(int m), fk_pd_save(void);
extern int (*pf_pad_read)(struct pf_pad *pad);
#define PARTY ((struct party_member *)g->party)
#define MON(k) (&gh->monsters[k])
#define FLOOR(k) (&g->floor_items[k])
#define NFLOOR (gd->level_header.n_floor_items)
#define IT_POTION   0x3f
#define IT_ARROW    0x39
#define IT_STONE    0x3a
#define IT_QUIVER   6
#define IT_KEY6A    0x6a                    /* the gold church key: the locks of column 9 on level 0 */
#define IT_KEY72    0x72                    /* the key of another lock: a wrong key there */
#define IT_KEYRING  0x110
#define IT_TOOLS    0x32
#define IT_SWORD    0x28

static int failed_px;
/* ------------------------------------------------------------------ the reader and the overlay recorder */
#define NP 40
static unsigned prog_btn[NP]; static int prog_ax[NP][3], prog_n, prog_step, px_delay = PF_PAD_STEP_DELAY, px_repeat = PF_PAD_STEP_REPEAT;
static int rec_focus[NP], rec_hidden[NP], rec_pose[NP][3], rec_mouse_at = -1, rec_drawn[NP], rec_event[NP];
static int rec_mark[NP], px_marker;        /* lane 6.Q: the marker on screen per step (marker_shown); the case's setting */
static int rec_sw[NP], rec_door[NP], px_aim = PF_PAD_AIM;   /* lane 6.R: a switch / a door among the candidates per step; the case's pad-aim */
static unsigned marks0;                     /* g_pad_marks_drawn at the case's start */
static int ovl_n = -1, ovl_max, ovl_sets; static struct pf_overlay_item ovl_items[PF_OVERLAY_MAX];
static void ovl_set(const struct pf_overlay_item *items, int n) { ovl_n = n; if (n > ovl_max) ovl_max = n; memcpy(ovl_items, items, sizeof items[0] * (size_t)(n > PF_OVERLAY_MAX ? PF_OVERLAY_MAX : n)); ovl_sets++; }
void (*pf_overlay_set)(const struct pf_overlay_item *items, int n) = ovl_set;
/* the cursor as drawn on the page on screen: 1 when the 32 x 16 pixels at its place differ from the background saved
   under it (the shape drawn), 0 when they are the background */
static int cursor_drawn(void)
{
    static unsigned char b[0x400]; int pg = pnt->mouse.page;
    pagestack_push(pg); gfx_get_block(b, pnt->mouse.x, pnt->mouse.y, 0x20, 0x10); pagestack_pop();
    return memcmp(b, g_cursor_save_under[pg], 0x200) != 0;
}
/* lane 6.Q: the focus marker on the page on screen: 1 when the 32 x 16 pixels around the focus point stay the same with
   the marker drawn there once more (it is there already), 0 when that changes them (it is not), -1 when no marker can be
   (no focus, the cursor not hidden for the pad or off); the page is put back as it was */
static int marker_shown(void)
{
    static unsigned char was[0x400], now[0x400];   /* gfx_get_block's block, in buffers of the cursor's save-under size */
    int pg = g_draw_page ^ 1, o[4], keep = g_pad_marker; unsigned drawn = g_pad_marks_drawn;
    if (g_pad_focus < 0 || g_pad_focus >= pad_cand_get(0, o) || !g_pad_cursor_hidden || !pnt->cursor.enabled) return -1;
    pad_cand_get(g_pad_focus, o);
    memset(was, 0, sizeof was); memset(now, 0, sizeof now);
    pagestack_push(pg); gfx_get_block(was, o[2] - 0x10, o[3] - 8, 0x20, 0x10); pagestack_pop();
    g_pad_marker = 1; pad_focus_draw(pg); g_pad_marker = keep; g_pad_marks_drawn = drawn;
    pagestack_push(pg); gfx_get_block(now, o[2] - 0x10, o[3] - 8, 0x20, 0x10); gfx_put_block(was, o[2] - 0x10, o[3] - 8, 0x20, 0x10); pagestack_pop();
    return memcmp(was, now, sizeof was) == 0;
}
static int px_reader(struct pf_pad *p)
{
    int s = prog_step;
    memset(p, 0, sizeof *p);
    p->present = 1;
    p->forward = PF_PAD_FORWARD; p->turn = PF_PAD_TURN; p->strafe = PF_PAD_STRAFE; p->attack = PF_PAD_ATTACK;
    p->interact = PF_PAD_INTERACT; p->prev = PF_PAD_PREV; p->next = PF_PAD_NEXT;
    p->member[0] = PF_PAD_MEMBER1; p->member[1] = PF_PAD_MEMBER2; p->member[2] = PF_PAD_MEMBER3; p->member[3] = PF_PAD_MEMBER4;
    p->step_delay = px_delay; p->step_repeat = px_repeat; p->hold = PF_PAD_HOLD; p->marker = px_marker; p->aim = px_aim;
    if (s < NP) {
        int o[4], k, n = pad_cand_get(0, o);
        rec_sw[s] = rec_door[s] = 0;
        for (k = 0; k < n; k++) { pad_cand_get(k, o); if (o[0] == 5) rec_sw[s] = 1; if (o[0] == 4) rec_door[s] = 1; }
        rec_mark[s] = marker_shown();
        rec_focus[s] = g_pad_focus; rec_hidden[s] = g_pad_cursor_hidden; rec_drawn[s] = pnt->cursor.enabled ? cursor_drawn() : -1;
        rec_pose[s][0] = g_party_x; rec_pose[s][1] = g_party_y; rec_pose[s][2] = g_party_facing; rec_event[s] = g_pending_story_event;
    }
    if (s == rec_mouse_at) g_mouse_cb_col = (short)(g_mouse_cb_col + 3);    /* the mouse moved (what its callback records) */
    if (s < prog_n) { p->buttons = prog_btn[s]; p->axis[PF_PAD_LX] = prog_ax[s][0]; p->axis[PF_PAD_LY] = prog_ax[s][1]; p->axis[PF_PAD_RX] = prog_ax[s][2]; }
    prog_step++;
    return 1;
}
static void prog(const char *spec)          /* one letter per step: . none, a A, l LB, r RB, b A+B, B B, u A+up, d A+down, L left, x X;
                                               lane 6.R: f the left stick ahead, w the left stick ahead and A */
{
    int k;
    prog_n = 0; prog_step = 0; memset(prog_ax, 0, sizeof prog_ax);
    for (k = 0; spec[k] && k < NP; k++) {
        switch (spec[k]) {
        case 'a': prog_btn[k] = PF_PAD_A; break;
        case 'l': prog_btn[k] = PF_PAD_LB; break;
        case 'r': prog_btn[k] = PF_PAD_RB; break;
        case 'b': prog_btn[k] = PF_PAD_A | PF_PAD_B; break;
        case 'B': prog_btn[k] = PF_PAD_B; break;
        case 'u': prog_btn[k] = PF_PAD_A | PF_PAD_UP; break;
        case 'd': prog_btn[k] = PF_PAD_A | PF_PAD_DOWN; break;
        case 'L': prog_btn[k] = PF_PAD_LEFT; break;
        case 'w': prog_btn[k] = PF_PAD_A; prog_ax[k][1] = -300; break;
        case 'f': prog_btn[k] = 0; prog_ax[k][1] = -300; break;
        default: prog_btn[k] = 0; break;
        }
        prog_n++;
    }
}

/* ------------------------------------------------------------------ the cases */
static int bullet_pouch = -1;               /* an item that is a sling pouch (a container of kind 3), found in the table */
static void offset(int facing, int ahead, int aside, int *dcol, int *drow)
{
    int c1, r1, c2, r2;
    move_step_vector(&c1, &r1, 0x10000, facing);
    move_step_vector(&c2, &r2, 0x10000, (facing + 270) % 360);
    *dcol = (ahead * c1 + aside * c2 + 0x8000 * (ahead * c1 + aside * c2 >= 0 ? 1 : -1)) / 0x10000;
    *drow = (ahead * r1 + aside * r2 + 0x8000 * (ahead * r1 + aside * r2 >= 0 ? 1 : -1)) / 0x10000;
}
static int add_item(int type, int ahead, int aside)
{
    int dc, dr, n = NFLOOR; struct placed_object *o = FLOOR(n);
    offset(g_party_facing, ahead, aside, &dc, &dr);
    memset(o, 0, sizeof *o);
    o->col = (((g_party_x >> 16) + dc) << 16) | 0x8000; o->row = (((g_party_y >> 16) + dr) << 16) | 0x8000;
    o->cell = (unsigned short)((o->row >> 16) * gd->level_header.width + (o->col >> 16)); o->type = (unsigned short)type;
    NFLOOR = n + 1;
    return n;
}
static int add_item_at(int type, int col, int row)   /* lane 6.R: a floor item at a cell's centre */
{
    int n = NFLOOR; struct placed_object *o = FLOOR(n);
    memset(o, 0, sizeof *o);
    o->col = (col << 16) | 0x8000; o->row = (row << 16) | 0x8000;
    o->cell = (unsigned short)(row * gd->level_header.width + col); o->type = (unsigned short)type;
    NFLOOR = n + 1;
    return n;
}
static void pose(int col, int row, int facing) { g_party_x = (col << 16) | 0x8000; g_party_y = (row << 16) | 0x8000; g_party_facing = facing; }
static void clear_packs(void) { int m, k; for (m = 0; m < 4; m++) for (k = 0; k < PACK_SLOTS; k++) PARTY[m].inv[k] = -1; }
static void fill_pack(int m) { int k; for (k = 0; k < PACK_SLOTS; k++) PARTY[m].inv[k] = IT_POTION; }
static short *slots_of(int item) { return P32_GET(g_container_types[P32_GET(g_item_types)[item].sub].slots); }
static void empty_container(int item) { int k; for (k = 0; k < g_container_types[P32_GET(g_item_types)[item].sub].capacity; k++) slots_of(item)[k] = -1; }

struct pxcase { const char *name; int col, row, facing; const char *program; int dy; };   /* lane 6.R: dy the pose's row
                                                                                         offset from the cell's centre */
static const struct pxcase cases[] = {
    /*  0 */ { "focus.none",        24, 21, 180, "a." },
    /*  1 */ { "focus.one",         24, 21, 180, ".." },
    /*  2 */ { "focus.several",     24, 21, 180, "..r.r.r.l." },
    /*  3 */ { "hostile.excluded",  24, 21, 180, "a.." },
    /*  4 */ { "out.of.reach",      24, 21, 180, ".." },
    /*  5 */ { "pick.pack",         24, 21, 180, "a.." },
    /*  6 */ { "pick.quiver",       24, 21, 180, "a.." },
    /*  7 */ { "pick.pouch",        24, 21, 180, "a.." },
    /*  8 */ { "pick.next.member",  24, 21, 180, "a.." },
    /*  9 */ { "pick.dead.skipped", 24, 21, 180, "a.." },
    /* 10 */ { "pick.nobody",       24, 21, 180, "a.." },
    /* 11 */ { "pick.hold.member",  24, 21, 180, "aaaaaau..." },
    /* 12 */ { "pick.hold.cancel",  24, 21, 180, "aaaaaa..." },
    /* 13 */ { "pick.hold.cancel.b",24, 21, 180, "aaaaabB.." },
    /* 14 */ { "pick.last.member",  24, 21, 180, "a.." },
    /* 15 */ { "carried.put.away",  24, 21, 180, "a.." },
    /* 16 */ { "door",              10, 24, 180, "a.." },
    /* 17 */ { "switch",            11, 15,  90, "a.." },
    /* 18 */ { "lock.key",          10, 26,  90, "a.." },
    /* 19 */ { "lock.keyring",      10, 30,  90, "a.." },
    /* 20 */ { "lock.tools",        10, 34,  90, "a.." },
    /* 21 */ { "lock.wrong.key",    10, 37,  90, "a.." },
    /* 22 */ { "lock.neither",      10, 22,  90, "a.." },
    /* 23 */ { "cursor.hide",       24, 21, 180, ".lllL.l" },
    /* 24 */ { "hold.no.item",      11, 15,  90, "aaaaaa..." },
    /* 25 */ { "lock.unpickable",    1, 14,  90, "a.." },
    /* 26 */ { "talk.candidate",    24, 21, 180, ".." },
    /* 27 */ { "hostile.in.front",  24, 21, 180, "a.." },
    /* 28 */ { "door.not.reacting", 10, 24, 180, "a.." },
    /* 29 */ { "door.blocked",      10, 24, 180, "a..." },
    /* 30 */ { "switch.side",       11, 15,  65, "a.." },     /* lane 6.R: aimed at the cell's centre (66 .. 106) */
    /* 31 */ { "switch.side2",      11, 15, 115, "a..", 0x3000 },   /* lane 6.R: aimed from 3 / 16 of a cell aside (125 .. 161) */
    /* 32 */ { "lock.side",         10, 22,  78, "a.." },
    /* 33 */ { "lock.side2",        10, 22, 102, "a.." },
    /* 34 */ { "switch.edge",       11, 15,  48, "a..", -0x4000 },  /* lane 6.R: aimed from 4 / 16 aside (86 .. 116) */
    /* 35 */ { "switch.edge2",      11, 15, 132, "a..", 0x4000 },   /* lane 6.R: aimed from 4 / 16 aside (148 .. 181) */
    /* 36 */ { "lock.edge",         10, 22,  60, "a.." },
    /* 37 */ { "lock.edge2",        10, 22, 120, "a.." },
    /* 38 */ { "switch.far",        12, 15,  90, ".." },     /* two cells away: the wall is smaller than a click's 0x2d - no candidate */
    /* 39 */ { "lock.far",          11, 22,  90, "a.." },
    /* 40 */ { "lock.far.side",     11, 22,  78, "a.." },
    /* 41 */ { "lock.far.side2",    11, 22, 102, "a.." },
    /* 42 */ { "marker.on",         24, 21, 180, "l...a.." },   /* lane 6.Q: pad-marker 1 - the marker on the potion, A takes it */
    /* 43 */ { "marker.off",        24, 21, 180, "l...a.." },   /* the default: no marker, A takes the same potion */
    /* 44 */ { "marker.off.switch", 11, 15,  90, "l...a.." },   /* the default on a switch: no marker, A flips it */
    /* lane 6.R: the aim */
    /* 45 */ { "aim.side2.centre",  11, 15, 115, "a.." },     /* 162 .. 205: not aimed - A does nothing */
    /* 46 */ { "aim.edge.centre",   11, 15,  48, "a.." },     /* 28 .. 73 */
    /* 47 */ { "aim.edge2.centre",  11, 15, 132, "a.." },     /* 196 .. 247 */
    /* 48 */ { "aim.right.in",      11, 15, 115, "a.." },     /* pad-aim 34: 162 is the band's last column - A flips it */
    /* 49 */ { "aim.right.out",     11, 15, 115, "a.." },     /* pad-aim 33: one column short */
    /* 50 */ { "aim.left.in",       11, 15,  65, "a.." },     /* pad-aim 21: 106 is the band's first column */
    /* 51 */ { "aim.left.out",      11, 15,  65, "a.." },     /* pad-aim 20 */
    /* 52 */ { "walk.past",          9, 14,   0, "a.." },     /* a side wall's switch at 191 .. 200: not aimed */
    /* 53 */ { "walk.past2",         9, 15,   0, "a..", -0x8000 },   /* 226 .. 250 */
    /* 54 */ { "walk.tapping",       9, 12,   0, "ffwfwfwfwfwfwfwfwfwfwfwfwfwfwfwf...." },   /* walking along the wall, A tapped */
    /* 55 */ { "step.off",          24, 21, 180, "..r.r.r.l.a.." },   /* the default: LB / RB do nothing, A takes the middle item */
    /* 56 */ { "aim.off.next",       9, 14,   0, "a.." },     /* walk.past with a floor item two cells ahead: A takes the item, the
                                                                 switch (a candidate by lane 6.J's rule) is none */
    /* 57 */ { "door.off",          10, 24, 135, "a.." },     /* level 1: the door turned away from - not aimed (run before case
                                                                 door: the door a click opened stays open, the saved state
                                                                 does not hold it) */
    /* 58 */ { "door.off2",         10, 24, 225, "a.." },
};
#define NCASES ((int)(sizeof cases / sizeof cases[0]))
static unsigned char inv_saved[4][21]; static int lock_saved, pend0, last_msg_ok;
static short slot_before[4][21];
static unsigned char *case_object;

/* fk_px_items: the items the cases use, found in the game's tables (printed) */
int fk_px_items(void)
{
    int k;
    for (k = 0; k < 4; k++) fk_out("  member %d: %s status %x class %d", k, ((struct party_member *)g->party)[k].name, ((struct party_member *)g->party)[k].status, ((struct party_member *)g->party)[k].cls[0]);
    for (k = 0; k < 0x130 && bullet_pouch < 0; k++)
        if (P32_GET(g_item_types)[k].cls == ITEM_CLASS_CONTAINER && g_container_types[P32_GET(g_item_types)[k].sub].kind == CONTAINER_KIND_BULLETS) bullet_pouch = k;
    fk_out("  items: potion %s, arrow %s, stone %s, quiver %s (%d slots), pouch %x %s, key %s, key %s, key ring %s (kind %d), tools %s, sword %s",
           P32_GET(g_item_types)[IT_POTION].name, P32_GET(g_item_types)[IT_ARROW].name, P32_GET(g_item_types)[IT_STONE].name, P32_GET(g_item_types)[IT_QUIVER].name,
           g_container_types[P32_GET(g_item_types)[IT_QUIVER].sub].capacity, bullet_pouch, bullet_pouch >= 0 ? P32_GET(g_item_types)[bullet_pouch].name : "-",
           P32_GET(g_item_types)[IT_KEY6A].name, P32_GET(g_item_types)[IT_KEY72].name, P32_GET(g_item_types)[IT_KEYRING].name,
           g_container_types[P32_GET(g_item_types)[IT_KEYRING].sub].kind, P32_GET(g_item_types)[IT_TOOLS].name, P32_GET(g_item_types)[IT_SWORD].name);
    return 0;
}

int fk_px_case(int k)
{
    const struct pxcase *c = &cases[k]; int m, i;
    fk_pd_path(3);                          /* the saved state back (pad_fk.c) */
    pad_ui_reset();                         /* lane 6.K: no wheel left open by the case before (cursor.hide's D-pad opens one) */
    pf_pad_read = px_reader;
    for (i = 0; i < gd->level_header.n_monsters; i++) MON(i)->absent = 1;
    NFLOOR = 0;
    for (m = 0; m < 4; m++) { PARTY[m].hand_cooldown[0] = PARTY[m].hand_cooldown[1] = 0; PARTY[m].inv[SLOT_KEY] = -1; }
    clear_packs();
    if (pnt->cursor.held_item != -1) cursor_set_held_item(-1, 0);
    g_pad_last_member = 0; g_pending_story_event = 0; g_opt_step_movement = 0;
    gh->msg_text[0] = 0;
    pose(c->col, c->row, c->facing);
    g_party_y += c->dy;                     /* lane 6.R */
    prog(c->program);
    case_object = 0;
    switch (k) {
    case 1: add_item(IT_POTION, 2, 0); break;
    case 2: add_item(IT_POTION, 2, -1); add_item(IT_SWORD, 2, 0); add_item(IT_ARROW, 2, 1); break;
    case 3: case 0: break;
    case 4: add_item(IT_POTION, 2, 0); add_item(IT_SWORD, 3, 0); add_item(IT_ARROW, 4, 0); break;
    case 5: case 8: case 9: case 10: case 11: case 12: case 13: case 14: add_item(IT_POTION, 2, 0); break;
    case 6: add_item(IT_ARROW, 2, 0); PARTY[0].inv[SLOT_KEY] = IT_QUIVER; empty_container(IT_QUIVER); slots_of(IT_QUIVER)[0] = IT_ARROW; break;
    case 7: add_item(IT_STONE, 2, 0); if (bullet_pouch >= 0) { PARTY[0].inv[SLOT_HAND1] = (short)bullet_pouch; empty_container(bullet_pouch); } break;
    case 15: add_item(IT_POTION, 2, 0); cursor_set_held_item(IT_SWORD, 0); break;
    case 16: case_object = level_find_cell_object(10, 23); break;     /* level 1: a door that reacts to a click */
    case 17: case_object = level_find_cell_object(10, 15); break;
    case 18: case_object = level_find_cell_object(9, 26); PARTY[0].inv[0] = IT_KEY72; PARTY[1].inv[5] = IT_KEY6A; break;   /* a wrong key first in the order: the fitting one is taken */
    case 19: case_object = level_find_cell_object(9, 30); PARTY[1].inv[SLOT_KEY] = IT_KEYRING; empty_container(IT_KEYRING); slots_of(IT_KEYRING)[1] = IT_KEY6A; break;
    case 20: case_object = level_find_cell_object(9, 34); PARTY[0].inv[3] = IT_TOOLS; PARTY[1].cls[0] = CLASS_THIEF; PARTY[1].level[0] = 1; break;
    case 21: case_object = level_find_cell_object(9, 37); PARTY[1].inv[2] = IT_KEY72; break;
    case 22: case_object = level_find_cell_object(9, 22); break;
    case 24: case_object = level_find_cell_object(10, 15); break;
    case 25: case_object = level_find_cell_object(0, 14); PARTY[0].inv[3] = IT_TOOLS; PARTY[1].cls[0] = CLASS_THIEF; PARTY[1].level[0] = 1; break;
    case 27: add_item(IT_POTION, 2, 0); break;   /* behind the monster */
    case 29: case_object = level_find_cell_object(10, 23); break;
    case 28: case_object = level_find_cell_object(10, 23); case_object[1] &= ~4; break;   /* level 1's door made one that does not react */
    case 30: case 31: case 34: case 35: case 38: case 44: case_object = level_find_cell_object(10, 15); break;
    case 45: case 46: case 47: case 48: case 49: case 50: case 51: case 53: case 54: case_object = level_find_cell_object(10, 15); break;
    case 52: case_object = level_find_cell_object(10, 15); break;
    case 55: add_item(IT_POTION, 2, -1); add_item(IT_SWORD, 2, 0); add_item(IT_ARROW, 2, 1); break;   /* focus.several's row */
    case 56: case_object = level_find_cell_object(10, 15); add_item_at(IT_POTION, 9, 16); break;
    case 57: case 58: case_object = level_find_cell_object(10, 23); break;
    case 42: case 43: add_item(IT_POTION, 2, 0); break;
    case 32: case 33: case 36: case 37: case 39: case 40: case 41: case_object = level_find_cell_object(9, 22);   /* still locked (lock.neither left it so; the cases put it back) */ PARTY[1].inv[5] = IT_KEY6A; break;
    }
    if (k == 3 || k == 26 || k == 27 || k == 29) {   /* a monster of the level one (two) cells ahead: hostile; one to talk to
                                               (type 0x22); one that neither talks nor fights (0x3a) in the doorway */
        int dc, dr; struct monster *mo = MON(0);
        offset(g_party_facing, k == 26 ? 2 : 1, 0, &dc, &dr);
        if (k == 26) mo->type = 0x22;
        if (k == 29) mo->type = 0x3a;
        mo->col = (((g_party_x >> 16) + dc) << 16) | 0x8000; mo->row = (((g_party_y >> 16) + dr) << 16) | 0x8000;
        mo->cell = (unsigned short)((mo->row >> 16) * gd->level_header.width + (mo->col >> 16)); mo->absent = 0; mo->ai = 1; mo->hp = 200; mo->timer = 30000; mo->state = 0;
    }
    if (k == 8 || k == 10) fill_pack(0);
    if (k == 10) fill_pack(1);              /* the party of chars1 has two members (2 and 3 are empty slots) */
    if (k == 9) PARTY[0].status = MEMBER_DEAD;
    if (k == 14) g_pad_last_member = 1;
    if (k == 23) { g_mouse_cb_row = 0; rec_mouse_at = 4; } else rec_mouse_at = -1;
    lock_saved = case_object ? *(int *)case_object : 0;
    for (m = 0; m < 4; m++) for (i = 0; i < 21; i++) slot_before[m][i] = PARTY[m].inv[i];
    ovl_n = -1; ovl_max = 0; ovl_sets = 0; pend0 = 0; last_msg_ok = 0;
    px_marker = k == 42 || k == 2;          /* lane 6.Q: pad-marker 1 in marker.on only - every other case runs the default;
                                               lane 6.R: and in focus.several (LB / RB step only with the marker) */
    px_aim = k == 48 ? 34 : k == 49 ? 33 : k == 50 ? 21 : k == 51 ? 20 : PF_PAD_AIM;   /* lane 6.R: the edges of the band */
    for (i = 0; i < NP; i++) rec_mark[i] = -1;
    marks0 = g_pad_marks_drawn;
    (void)inv_saved;
    return 0;
}

static void cands(char *s)
{
    int k, n, o[4]; char *p = s;
    n = pad_cand_get(0, o);
    p += sprintf(p, "%d candidates", n);
    for (k = 0; k < n && k < 8; k++) { pad_cand_get(k, o); p += sprintf(p, " [%d id %d at %d,%d]", o[0], o[1], o[2], o[3]); }
}
extern struct draw_entry g_view_draw_list[2][400];
extern unsigned short g_view_draw_count[2];
extern int view_sprite_screen_box(struct draw_entry *entry, int min_scale);
static void list_sprites(void)
{
    int k, pg = g_draw_page ^ 1; struct draw_entry e;
    for (k = 0; k < g_view_draw_count[pg]; k++) {
        e = g_view_draw_list[pg][k];
        if (e.kind != 2) continue;
        fk_out("    sprite %d: item %d level %d box %d (%d..%d x %d..%d)", k, e.index, (e.distance - 32000) >> 3, view_sprite_screen_box(&e, 0x1e), e.top, e.bottom, e.left, e.right);
    }
}
static int msg_has(const char *s) { return strstr(gh->msg_text, s) != 0; }
static int find_slot(int m, int item) { int k; for (k = 0; k < 21; k++) if (PARTY[m].inv[k] == item) return k; return -1; }
static int has_event(int e) { int k; for (k = 0; k < prog_step && k < NP; k++) if (rec_event[k] == e) return 1; return 0; }
static int party_same(void) { int m, i; for (m = 0; m < 4; m++) for (i = 0; i < 21; i++) if (PARTY[m].inv[i] != slot_before[m][i]) return 0; return 1; }

int fk_px_check(int k)
{
    const struct pxcase *c = &cases[k]; char why[400], cl[300]; int ok = 0, o[4], n, i, f0, moved;
    n = pad_cand_get(0, o);
    cands(cl);
    moved = g_party_x != ((c->col << 16) | 0x8000) || g_party_y != ((c->row << 16) | 0x8000) + c->dy || g_party_facing != c->facing;
    why[0] = 0;
    switch (k) {
    case 0: ok = rec_focus[1] == -1 && !moved && NFLOOR == 0 && pnt->cursor.held_item == -1 && pad_cand_get(0, o) == 0; break;
    case 1: pad_cand_get(0, o); ok = rec_focus[1] == 0 && n == 1 && o[0] == 1 && o[1] == 2000; break;
    case 2: {                               /* the three items of the row: the middle one first, then right, wrap, ... */
        int col[3], id[3], j, ord[3], f[5];
        for (j = 0; j < 3; j++) { pad_cand_get(j, o); col[j] = o[3]; id[j] = o[1]; }
        for (j = 0; j < 3; j++) ord[j] = j;
        for (i = 0; i < 3; i++) for (j = i + 1; j < 3; j++) if (col[ord[j]] < col[ord[i]]) { int t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
        for (j = 0; j < 5; j++) { int idx = rec_focus[1 + 2 * j]; f[j] = idx >= 0 && idx < 3 ? idx : -1; }
        sprintf(why, "focus by step %d %d %d %d %d, columns %d %d %d", f[0], f[1], f[2], f[3], f[4], col[0], col[1], col[2]);
        /* f[0]: the middle column (the sword, id 2001); after RB the right one, RB the left one (wrap), RB the middle,
           LB the left one */
        ok = n == 3 && f[0] == ord[1] && id[ord[1]] == 2001 && f[1] == ord[2] && f[2] == ord[0] && f[3] == ord[1] && f[4] == ord[0];
        break;
    }
    case 3: ok = n == 0 && MON(0)->hp == 200 && PARTY[0].hand_cooldown[0] == 0 && PARTY[0].hand_cooldown[1] == 0 && !moved; break;
    case 4: {                               /* the potion two cells ahead can be clicked; the sword 3 and the arrow 4 ahead are drawn
                                               but smaller than the click's scale (CLICK_MIN_SCALE); an item one cell ahead lies
                                               below the 3D view (its box starts below row 0x103): no click reaches it */
        int has[3] = { 0, 0, 0 };
        for (i = 0; i < n; i++) { pad_cand_get(i, o); if (o[0] == 1 && o[1] >= 2000 && o[1] < 2003) has[o[1] - 2000] = 1; }
        ok = has[0] && !has[1] && !has[2];
        break;
    }
    case 5: ok = NFLOOR == 0 && PARTY[0].inv[0] == IT_POTION && pnt->cursor.held_item == -1 && msg_has(" takes POTION OF HEALING") && msg_has(PARTY[0].name); break;
    case 6: ok = NFLOOR == 0 && slots_of(IT_QUIVER)[0] == IT_ARROW && slots_of(IT_QUIVER)[1] == IT_ARROW && PARTY[0].inv[0] == -1 && pnt->cursor.held_item == -1; break;
    case 7: ok = bullet_pouch >= 0 && NFLOOR == 0 && slots_of(bullet_pouch)[0] == IT_STONE && PARTY[0].inv[0] == -1 && pnt->cursor.held_item == -1; break;
    case 8: case 9: ok = NFLOOR == 0 && PARTY[1].inv[0] == IT_POTION && find_slot(0, IT_POTION) == (k == 8 ? 0 : -1) && pnt->cursor.held_item == -1 && msg_has(PARTY[1].name); break;
    case 10: ok = NFLOOR == 1 && FLOOR(0)->type == IT_POTION && pnt->cursor.held_item == -1 && party_same() && msg_has("NOT ENOUGH SPACE IN INVENTORY."); break;
    /* the chooser's overlay: per member there (two) his frame, his mark's dark backdrop (2026-12-23) and his mark */
    case 11: ok = NFLOOR == 0 && PARTY[1].inv[0] == IT_POTION && find_slot(0, IT_POTION) < 0 && g_pad_last_member == 1 && ovl_max == 6 && ovl_n == 0 && pnt->cursor.held_item == -1; break;
    case 12: case 13: ok = NFLOOR == 1 && party_same() && ovl_max == 6 && ovl_n == 0 && pnt->cursor.held_item == -1; break;
    case 14: ok = NFLOOR == 0 && PARTY[1].inv[0] == IT_POTION && find_slot(0, IT_POTION) < 0; break;
    case 15: ok = NFLOOR == 1 && PARTY[0].inv[0] == IT_SWORD && pnt->cursor.held_item == -1 && find_slot(0, IT_POTION) < 0; break;
    case 16: ok = case_object && case_object[0] == 1 && case_object[7] != 0 && g_doors_moving > 0 && !moved; break;
    case 17: ok = case_object && ((case_object[1] ^ (lock_saved >> 8)) & 3) == 1 && !moved; break;
    case 18: ok = case_object && (lock_saved & 0x400) && !(*(int *)case_object & 0x400) && party_same() && pnt->cursor.held_item == -1; break;
    case 19: ok = case_object && (lock_saved & 0x400) && !(*(int *)case_object & 0x400) && party_same() && slots_of(IT_KEYRING)[1] == IT_KEY6A && pnt->cursor.held_item == -1; break;
    case 20: {                              /* picked, failed or broken: the tools back where they were unless they broke */
        int open = !(*(int *)case_object & 0x400), back = PARTY[0].inv[3] == IT_TOOLS;
        sprintf(why, "outcome: %s, tools %s, story event %x", open ? "picked" : "locked", back ? "back in slot 3" : "gone", g_pending_story_event);
        ok = pnt->cursor.held_item == -1 && ((open && back) || (!open && back && g_pending_story_event == 0x40) || (!open && !back && g_pending_story_event == 0x41)
             || (!open && back && g_pending_story_event == 0));   /* the event dispatched already: its message on the line */
        break;
    }
    case 21: ok = (*(int *)case_object & 0x400) && party_same() && pnt->cursor.held_item == -1 && has_event(0x3e); break;   /* the game's "wrong key" */
    case 22: ok = (*(int *)case_object & 0x400) && party_same() && msg_has("You have no key.") && pnt->cursor.held_item == -1; break;
    case 23: {
        /* steps 0 - 3 LB (pad), mouse moved at step 4 with the left D-pad, nothing at 5, LB at 6: the state seen at the
           start of each step is the last step's */
        sprintf(why, "hidden %d%d%d%d%d%d%d, drawn %d%d%d%d%d%d%d, menu request %d, clicks queued %d, at row %d", rec_hidden[0], rec_hidden[1], rec_hidden[2], rec_hidden[3],
                rec_hidden[4], rec_hidden[5], rec_hidden[6], rec_drawn[0], rec_drawn[1], rec_drawn[2], rec_drawn[3], rec_drawn[4], rec_drawn[5], rec_drawn[6],
                g_menu_request, g_click_queue[1] != g_click_queue[0], g_mouse_cb_row);
        ok = rec_hidden[1] == 0 && rec_hidden[2] == 1 && rec_hidden[3] == 1 && rec_hidden[4] == 1 && rec_hidden[5] == 0 && rec_hidden[6] == 0 && g_pad_cursor_hidden == 1
             && rec_drawn[1] == 1 && rec_drawn[2] == 0 && rec_drawn[4] == 0 && rec_drawn[5] == 1 && rec_drawn[6] == 1 && g_menu_request == 0 && g_click_queue[1] == g_click_queue[0];
        break;
    }
    case 25: ok = (*(int *)case_object & 0x400) && party_same() && pnt->cursor.held_item == -1 && has_event(0x3f); break;   /* "cannot be picked" */
    case 26: ok = n == 1 && o[0] == 2 && o[1] == 0; break;
    case 27:                                /* A never attacks: the item's point (if any) is one the hostile monster in front does
                                               not take; then the item is taken */
        sprintf(why, "the item %s, the monster's hit points %d", NFLOOR ? "on the floor" : "taken", MON(0)->hp);
        ok = MON(0)->hp == 200 && PARTY[0].hand_cooldown[0] == 0 && PARTY[0].hand_cooldown[1] == 0 && PARTY[1].hand_cooldown[0] == 0 && PARTY[1].hand_cooldown[1] == 0
             && (NFLOOR == 1 || PARTY[0].inv[0] == IT_POTION);
        break;
    case 28:                                /* a door that does not react is no candidate (A: nothing moves); its flag back */
        ok = case_object && case_object[7] == 0 && rec_focus[1] == -1 && !moved;
        case_object[1] |= 4;
        break;
    case 38: ok = n == 0 && rec_focus[1] == -1; break;
    case 30: case 31: case 34: case 35:     /* the switch seen at an angle (the party turned 25 degrees): its point inside the hit rectangle, A flips it */
        ok = case_object && ((case_object[1] ^ (lock_saved >> 8)) & 3) == 1 && !moved;
        if (k == 30) {                      /* lane 6.R: its point the band's column nearest the middle - seen in 66 .. 106, the
                                               band 99 .. 156: view column 106, screen column 0x20 + 106 */
            pad_cand_get(0, o);
            ok = ok && n == 1 && o[0] == 5 && o[3] == 0x20 + 106;
        }
        if (case_object) case_object[1] = (unsigned char)(lock_saved >> 8);   /* back for the next case */
        break;
    case 32: case 33: case 36: case 37: case 39: case 40: case 41:   /* the lock seen at an angle: its point in the keyhole, the key opens it */
        ok = case_object && (lock_saved & 0x400) && !(*(int *)case_object & 0x400) && party_same() && pnt->cursor.held_item == -1;
        if (case_object) *(int *)case_object = lock_saved;
        break;
    case 29: ok = case_object && case_object[7] == 0 && !moved; break;   /* the door cannot move (a monster in it): the click is not taken - no walk */
    case 24: ok = case_object && ((case_object[1] ^ (lock_saved >> 8)) & 3) == 1 && !moved && ovl_max == 0; break;   /* hold on a switch: a tap at the release, no chooser */
    case 42: case 43: case 44: {            /* lane 6.Q: steps 1 .. 4 (after LB hid the cursor, before A's tap): the focus on the
                                               case's one candidate, the marker on screen there with pad-marker 1 and not
                                               without; then A acted on it - the potion taken by member 0, the switch flipped */
        int want = k == 42, held = 1, s;
        for (s = 2; s <= 4; s++) held &= rec_hidden[s] == 1 && rec_focus[s] == 0 && rec_mark[s] == want;
        sprintf(why, "marker on screen %d%d%d, hidden %d%d%d, focus %d%d%d, markers drawn %u", rec_mark[2], rec_mark[3], rec_mark[4], rec_hidden[2], rec_hidden[3], rec_hidden[4],
                rec_focus[2], rec_focus[3], rec_focus[4], g_pad_marks_drawn - marks0);
        ok = held && (want ? g_pad_marks_drawn != marks0 : g_pad_marks_drawn == marks0) && !moved
             && (k == 44 ? case_object && ((case_object[1] ^ (lock_saved >> 8)) & 3) == 1
                         : NFLOOR == 0 && PARTY[0].inv[0] == IT_POTION && pnt->cursor.held_item == -1 && msg_has(" takes POTION OF HEALING") && msg_has(PARTY[0].name));
        if (k == 44 && case_object) case_object[1] = (unsigned char)(lock_saved >> 8);   /* back for the next case */
        break;
    }
    /* lane 6.R: the aim */
    case 45: case 46: case 47: case 49: case 51: case 52: case 53: case 54: case 56: {
        /* the switch never a candidate, A changed nothing of it; walk.tapping: the party walked past it (the rows where
           the switch is seen from column 9) with A tapped; aim.off.next: A took the item instead */
        int sw = 0, flipped = case_object && ((case_object[1] ^ (lock_saved >> 8)) & 3) != 0, passed = 0, taps = 0;
        for (i = 1; i < NP && i < prog_step; i++) {   /* from step 1: what the reader sees at step 0 is the case before's frame */
            sw |= rec_sw[i];
            if (rec_pose[i][0] >> 16 == 9 && rec_pose[i][1] >= 0x0de000 && rec_pose[i][1] <= 0x0f0000) passed++;
        }
        for (i = 0; c->program[i]; i++) taps += c->program[i] == 'w';
        sprintf(why, "a switch among the candidates %d, flipped %d, steps past it %d, taps %d, party %06x %06x", sw, flipped, passed, taps, g_party_x, g_party_y);
        ok = case_object && !sw && !flipped;
        if (k == 54) ok = ok && moved && passed >= 3 && taps >= 10;
        else if (k == 56) ok = ok && !moved && NFLOOR == 0 && PARTY[0].inv[0] == IT_POTION && msg_has(" takes POTION OF HEALING");
        else ok = ok && !moved && party_same();
        if (flipped) case_object[1] = (unsigned char)(lock_saved >> 8);
        break;
    }
    case 48: case 50:                       /* at the band's edge: the switch a candidate, A flips it */
        ok = case_object && rec_sw[1] && ((case_object[1] ^ (lock_saved >> 8)) & 3) == 1 && !moved;
        if (case_object) case_object[1] = (unsigned char)(lock_saved >> 8);
        break;
    case 55: {                              /* the default: LB / RB at steps 2, 4, 6, 8 change nothing - the focus stays on the
                                               middle item (the sword, id 2001); A takes it */
        int j, held = 1, f, mid = -1;
        for (j = 1; j <= 9; j++) {
            f = rec_focus[j];
            if (f >= 0) { if (mid < 0) mid = f; held &= f == mid; } else held = 0;
        }
        sprintf(why, "focus by step %d %d %d %d %d", rec_focus[1], rec_focus[3], rec_focus[5], rec_focus[7], rec_focus[9]);
        ok = held && NFLOOR == 2 && find_slot(0, IT_SWORD) >= 0 && find_slot(0, IT_POTION) < 0 && find_slot(0, IT_ARROW) < 0 && !moved;
        break;
    }
    case 57: case 58: {                     /* the door turned away from: never a candidate, A moves nothing */
        int dr = 0;
        for (i = 1; i < NP && i < prog_step; i++) dr |= rec_door[i];   /* from step 1 (as above) */
        sprintf(why, "a door among the candidates %d", dr);
        ok = case_object && !dr && case_object[7] == 0 && !moved;
        break;
    }
    }
    if (!px_marker) {                       /* lane 6.Q: the default setting - no step of the case showed the marker, none was drawn */
        for (i = 1; i < NP && i < prog_step; i++) if (rec_mark[i] == 1) break;   /* lane 6.R: from step 1 - step 0 records the
                                               page the case before left on screen (focus.several's, with the marker) */
        if (i < NP && i < prog_step) { ok = 0; sprintf(why + strlen(why), "%sthe marker on screen at step %d (pad-marker 0)", why[0] ? "; " : "", i); }

        if (g_pad_marks_drawn != marks0) { ok = 0; sprintf(why + strlen(why), "%s%u markers drawn (pad-marker 0)", why[0] ? "; " : "", g_pad_marks_drawn - marks0); }
    }
    f0 = rec_focus[1];
    fk_out("  case %-19s %s: %s; focus %d%s%s; cursor %d", c->name, ok ? "as expected" : "UNEXPECTED", cl, f0, why[0] ? "; " : "", why, pnt->cursor.held_item);
    if (!ok) { failed_px = 1; fk_out("  (message line: %s)", gh->msg_text); list_sprites(); }
    pf_pad_read = 0;
    return 0;
}

/* ------------------------------------------------------------------ step movement's repeat against the keyboard */
/* fk_px_step M (from the state saved, step movement on): M 1 the left stick held ahead for 10 steps (delay 5, repeat 1);
   M 2 the keyboard: the up key's move request at step 0 and at every step from 5 on (a key held: the first event, then
   the typematic repeat after its delay, faster than the world's 9.1 steps a second); M 3 the right stick held right
   for 8 steps; M 4 the keyboard's turn right (Page Up) at steps 0, 5, 6, 7.  fk_px_step_done M REF N compares the
   poses step by step up to the pose after step N - 1 (while the stick and the key are held) and counts the moves of
   either afterwards: the keyboard's forward speed builds up while the key is held (each request adds the
   acceleration, the deceleration takes the same back per step), so after the release the party walks on for as many
   steps as requests came - the stick stops at once. */
static int sp_pose[5][NP][3], sp_n[5], sp_mode;
static int sp_reader(struct pf_pad *p)
{
    int s = prog_step;
    if (s < NP) { sp_pose[sp_mode][s][0] = g_party_x; sp_pose[sp_mode][s][1] = g_party_y; sp_pose[sp_mode][s][2] = g_party_facing; sp_n[sp_mode] = s + 1; }
    if (sp_mode == 1 || sp_mode == 3) {
        px_reader(p);
        if (s < 10 && sp_mode == 1) p->axis[PF_PAD_LY] = -1024;
        if (s < 8 && sp_mode == 3) p->axis[PF_PAD_RX] = 1024;
        return 1;
    }
    prog_step++;
    if (sp_mode == 2 && s < 10 && (s == 0 || s >= 5)) input_post_move(SCAN_UP);
    if (sp_mode == 4 && s < 8 && (s == 0 || s >= 5)) input_post_move(SCAN_PAGE_UP);
    memset(p, 0, sizeof *p);
    return 0;
}
int fk_px_step(int m)
{
    fk_pd_path(3);
    pose(29, 24, 180);                      /* level 0: a corridor ten cells long ahead */
    pf_pad_read = sp_reader;
    sp_mode = m; prog(""); px_delay = PF_PAD_STEP_DELAY; px_repeat = PF_PAD_STEP_REPEAT;
    for (m = 0; m < gd->level_header.n_monsters; m++) MON(m)->absent = 1;
    if (!g_opt_step_movement) interact_toggle_step_mode();
    return 0;
}
static int moves_after(int m, int from)
{
    int k, n = 0;
    for (k = from + 1; k < sp_n[m]; k++) if (memcmp(sp_pose[m][k], sp_pose[m][k - 1], sizeof sp_pose[m][k])) n++;
    return n;
}
int fk_px_step_done(int m, int ref, int upto)
{
    int k, ok = sp_n[m] == sp_n[ref] && sp_n[m] > upto, cells = 0, turns = 0; char why[200];
    why[0] = 0;
    for (k = 0; k <= upto && k < sp_n[m] && ok; k++)
        if (memcmp(sp_pose[m][k], sp_pose[ref][k], sizeof sp_pose[m][k])) { ok = 0; sprintf(why, "step %d: %06x %06x %d against %06x %06x %d", k, sp_pose[m][k][0], sp_pose[m][k][1], sp_pose[m][k][2], sp_pose[ref][k][0], sp_pose[ref][k][1], sp_pose[ref][k][2]); }
    for (k = 1; k < sp_n[m]; k++) { if (sp_pose[m][k][0] != sp_pose[m][k - 1][0] || sp_pose[m][k][1] != sp_pose[m][k - 1][1]) cells++; if (sp_pose[m][k][2] != sp_pose[m][k - 1][2]) turns++; }
    /* the stick: moves at steps 0, 5, 6, 7, 8, 9 - six cells; or turns at 0, 5, 6, 7 */
    if (m == 1 && cells != 6) { ok = 0; sprintf(why, "%d moves, 6 expected", cells); }
    if (m == 3 && turns != 4) { ok = 0; sprintf(why, "%d quarter turns, 4 expected", turns); }
    if (moves_after(m, upto)) { ok = 0; strcpy(why, "the stick moved the party after its release"); }
    fk_out("  step %d against %d: %s: %d steps, %d moves, %d turns; the same poses to step %d; afterwards %d moves, the keyboard's %d%s%s", m, ref,
           ok ? "as expected" : "UNEXPECTED", sp_n[m], cells, turns, upto, moves_after(m, upto), moves_after(ref, upto), why[0] ? "; " : "", why);
    if (!ok) failed_px = 1;
    pf_pad_read = 0;
    if (g_opt_step_movement) g_opt_step_movement = 0;
    return 0;
}

/* ------------------------------------------------------------------ the monsters in step movement (original behaviour) */
/* fk_px_monsters N: from the state saved, the party invisible (the monsters roam towards random points instead of
   attacking), step movement switched on (interact_toggle_step_mode: the hostile monsters centred on their cells), then
   N main-loop steps without a pad; per step every present monster's position is recorded.  Expected (the original's
   rule, docs/REFACTOR.md 6.7 "Status: 6.J"): a hostile monster other than the stalker (type 8, which jumps to random
   points of its area) moves only from cell centre to cell centre - each move one cell along each axis at most, the
   fractions staying 0x8000. */
static int mn_row[100], mn_col[100], mn_steps, mn_moves, mn_bad, mn_bad_k, mn_diag;
static int mn_reader(struct pf_pad *p)
{
    int k; struct monster *mo;
    for (k = 0; k < gd->level_header.n_monsters; k++) {
        mo = MON(k);
        if (mo->absent || mo->type == 8 || !(mo->type < 0x22 || mo->type == 0x50)) { mn_row[k] = mo->row; mn_col[k] = mo->col; continue; }
        if (mn_steps && (mo->row != mn_row[k] || mo->col != mn_col[k])) {
            int dr = mo->row - mn_row[k], dc = mo->col - mn_col[k];
            mn_moves++;
            if (dr && dc) mn_diag++;
            if ((dr != 0 && dr != 0x10000 && dr != -0x10000) || (dc != 0 && dc != 0x10000 && dc != -0x10000) || (mo->row & 0xffff) != 0x8000 || (mo->col & 0xffff) != 0x8000) { mn_bad++; mn_bad_k = k; }
        }
        mn_row[k] = mo->row; mn_col[k] = mo->col;
    }
    mn_steps++;
    memset(p, 0, sizeof *p);
    return 0;
}
int fk_px_monsters(void)
{
    int m;
    fk_pd_path(3);
    pf_pad_read = mn_reader; mn_steps = mn_moves = mn_bad = mn_diag = 0;
    pose(24, 21, 180);
    for (m = 0; m < 3; m++) {               /* three of the level's hostile monsters four cells ahead of the party: they hunt it */
        struct monster *mo = MON(m);
        mo->col = ((23 + m) << 16) | 0x8000; mo->row = (17 << 16) | 0x8000; mo->cell = (unsigned short)(17 * gd->level_header.width + 23 + m);
        mo->absent = 0; mo->ai = 1; mo->timer = 0; mo->state = 0; mo->hp = 200;
    }
    if (!g_opt_step_movement) interact_toggle_step_mode();
    return 0;
}
int fk_px_monsters_done(void)
{
    int ok = mn_moves > 0 && mn_bad == 0;
    fk_out("  monsters in step movement %s: %d steps, %d moves (%d diagonal), %d off the grid%s", ok ? "as expected" : "UNEXPECTED", mn_steps, mn_moves, mn_diag, mn_bad,
           mn_bad ? " (first: monster " : "");
    if (mn_bad) fk_out("    monster %d at %06x %06x", mn_bad_k, MON(mn_bad_k)->row, MON(mn_bad_k)->col);
    if (!ok) failed_px = 1;
    pf_pad_read = 0;
    if (g_opt_step_movement) interact_toggle_step_mode();
    return 0;
}

/* the verdict of this file's checks joins pad_fk.c's: fk_px_end ends the program (0x4d when all held) */
extern int fk_pd_end(void);
int fk_px_end(void) { if (failed_px) { fk_out("  a check of the second slice failed"); exit(0x70); } return fk_pd_end(); }
