/* Helpers of the game pad's third slice (FIX_B1131; lane 6.K: docs/fixes.md B1131, docs/gamepad.md 5, 8; tests/fixes.txt
   fx1131w), linked with tests/fake/pad/pad_fk.c into that relinked program only (native builds).  The real main loop
   (`frames N`) runs with this file's reader of include/pf_pad.h: per world step the buttons and sticks of the case's
   program, the default bindings (interact A, focus LB / RB, members left / up / down / right, use Y, the hands LT / RT,
   hold 4 steps) and the case's pause option.  The overlay's setters of include/pf_overlay.h record what the main loop
   hands over (the items, the text, the pictures' sizes).

   fk_py_case K sets case K up from the state saved by fk_pd_save (pad_fk.c; restored by fk_pd_path): the party's pose,
   every monster absent, no floor item (but the case's), the members' inventories and hands of the case, no favourite;
   `frames N` runs the program; fk_py_check K checks the result against the expectations written below by hand (and,
   for the uses from the pack, against the original operations the wheel replaces: case K's twin K + 1 runs the same
   program but does, at the step of the wheel's button, what a player does with the mouse - the item put into the hand,
   the hand button clicked, the items put back - and the two outcomes must be the same) and prints one line.
   fk_py_file (the favourites file through save_write and save_read) and fk_py_end (pad_fk.c's verdict: exit code 0x4d
   when every check held). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "script.h"
#include "fixes.h"
#include "pf_pad.h"
#include "pf_overlay.h"
#include "padui.h"
#include "c2state.h"
#include "codes.h"
#include "keys.h"
extern int g_party_x, g_party_y, g_party_facing, g_game_clock;
extern P32S(item_type) g_item_types;
extern struct container_type g_container_types[62];
extern unsigned char g_opt_step_movement, g_missiles[3300];
extern int g_pending_story_event, g_missile_count;
extern int g_pad_focus, g_pad_last_member, g_pad_last_user, g_pad_pause, g_pad_fav_file;
extern unsigned char g_pad_fav[64];
extern void cursor_set_held_item(short item, unsigned char identified), hud_click_hand(int member, int hand, int flags);
extern void move_step_vector(int *col_step, int *row_step, int dist, int ang);
extern void pad_ui_reset(void), pad_fav_set(int item, int on), pad_fav_clear(void);
extern int pad_wheel_get(int *out), pad_wheel_build(int m, int kind, int *items, int *slots, int max), pad_wheel_kind(int item);
extern int pad_fav_is(int item), pad_fav_parse(const char *text, int len, unsigned char *set), save_write(int slot), save_read(void);
extern unsigned char party_slot_identified(int member, int slot);
extern void party_set_slot_identified(int member, int slot, int on);
extern int fk_pd_path(int m), fk_pd_save(void), spell_direction_of_click(int mode, int click_x, int click_y), g_pad_aim_ahead;
extern int (*pf_pad_read)(struct pf_pad *pad);
#define PARTY ((struct party_member *)g->party)
#define MON(k) (&gh->monsters[k])
#define FLOOR(k) (&g->floor_items[k])
#define NFLOOR (gd->level_header.n_floor_items)
#define IT(k) (P32_GET(g_item_types)[k])
#define IT_POTION   0x3f
#define IT_SWORD    0x28
#define IT_DAGGER   0x2b
#define IT_WAND     0x4c
#define IT_SPELL    0x7e
#define IT_ENDING   0x79
static const int relics[5] = { 0x74, 0x5c, 0x76, 0x8b, 0x77 };

static int failed_py;
/* ------------------------------------------------------------------ the reader and the overlay recorder */
#define NP 24
/* the right stick's direction to segment k of n (a copy of src/game/world/interact.c's table, the stick at full) */
static const short dir8[8][8][2] = {
    { { 0, -1000 } }, { { 0, -1000 }, { 0, 1000 } }, { { 0, -1000 }, { 866, 500 }, { -866, 500 } },
    { { 0, -1000 }, { 1000, 0 }, { 0, 1000 }, { -1000, 0 } },
    { { 0, -1000 }, { 951, -309 }, { 588, 809 }, { -588, 809 }, { -951, -309 } },
    { { 0, -1000 }, { 866, -500 }, { 866, 500 }, { 0, 1000 }, { -866, 500 }, { -866, -500 } },
    { { 0, -1000 }, { 782, -623 }, { 975, 223 }, { 434, 901 }, { -434, 901 }, { -975, 223 }, { -782, -623 } },
    { { 0, -1000 }, { 707, -707 }, { 1000, 0 }, { 707, 707 }, { 0, 1000 }, { -707, 707 }, { -1000, 0 }, { -707, -707 } } };
struct step { unsigned btn; int rx, ry, lx, ly; char ref; };
static struct step prog[NP]; static int prog_n, prog_step, pause_opt;
static int rec_wheel[NP][6], rec_clock[NP], rec_pose[NP][3], rec_event[NP], rec_novl[NP], rec_nimg[NP], rec_dim[NP], rec_cool[NP][2], rec_miss[NP]; static unsigned char rec_missile[22];
static char rec_text[NP][PF_OVL_TEXT_MAX];
static int ovl_n, img_sets, img_w, img_h, ovl_imgs, ovl_dims; static char ovl_text[PF_OVL_TEXT_MAX];
static void ovl_set(const struct pf_overlay_item *items, int n)
{
    int k;
    ovl_n = n; ovl_text[0] = 0; ovl_imgs = ovl_dims = 0;
    for (k = 0; k < n && k < PF_OVERLAY_MAX; k++) {
        if (items[k].kind == PF_OVL_TEXT) { memcpy(ovl_text, items[k].text, sizeof ovl_text); ovl_text[PF_OVL_TEXT_MAX - 1] = 0; }
        if (items[k].kind == PF_OVL_IMAGE) { ovl_imgs++; if (items[k].colour == PF_OVL_DIM) ovl_dims++; }
    }
}
static void img_set(int slot, int w, int h, int key, const unsigned char *pixels) { (void)slot; (void)key; (void)pixels; img_sets++; if (w) { img_w = w; img_h = h; } }
void (*pf_overlay_set)(const struct pf_overlay_item *items, int n) = ovl_set;
void (*pf_overlay_image)(int slot, int w, int h, int key, const unsigned char *pixels) = img_set;

static void (*ref_op)(void);                /* the twin's original operations, at its step marked '*' */
static int py_reader(struct pf_pad *p)
{
    int s = prog_step;
    memset(p, 0, sizeof *p);
    p->present = 1;
    p->forward = PF_PAD_FORWARD; p->turn = PF_PAD_TURN; p->strafe = PF_PAD_STRAFE; p->attack = PF_PAD_ATTACK;
    p->interact = PF_PAD_INTERACT; p->prev = PF_PAD_PREV; p->next = PF_PAD_NEXT;
    p->member[0] = PF_PAD_MEMBER1; p->member[1] = PF_PAD_MEMBER2; p->member[2] = PF_PAD_MEMBER3; p->member[3] = PF_PAD_MEMBER4;
    p->step_delay = PF_PAD_STEP_DELAY; p->step_repeat = PF_PAD_STEP_REPEAT; p->hold = PF_PAD_HOLD;
    p->use = PF_PAD_USE; p->lhand = PF_PAD_LHAND; p->rhand = PF_PAD_RHAND; p->pause = pause_opt;
    if (s < NP) {
        pad_wheel_get(rec_wheel[s]); rec_clock[s] = g_game_clock; rec_event[s] = g_pending_story_event;
        rec_pose[s][0] = g_party_x; rec_pose[s][1] = g_party_y; rec_pose[s][2] = g_party_facing;
        rec_novl[s] = ovl_n; rec_nimg[s] = ovl_imgs; rec_dim[s] = ovl_dims; memcpy(rec_text[s], ovl_text, sizeof ovl_text);
        rec_cool[s][0] = PARTY[0].hand_cooldown[0] != 0; rec_cool[s][1] = PARTY[0].hand_cooldown[1] != 0; rec_miss[s] = g_missile_count;
        if (s == 4) memcpy(rec_missile, g_missiles + 22 * (g_missile_count > 0 ? g_missile_count - 1 : 0), 22);   /* the missile right after the use */
    }
    if (s < prog_n) {
        if (prog[s].ref && ref_op) ref_op();
        p->buttons = prog[s].btn; p->axis[PF_PAD_RX] = prog[s].rx; p->axis[PF_PAD_RY] = prog[s].ry;
        p->axis[PF_PAD_LX] = prog[s].lx; p->axis[PF_PAD_LY] = prog[s].ly;
    }
    prog_step++;
    return 1;
}
/* the program: steps separated by spaces, each a group of letters - . nothing, L / U D-pad left / up (members 1 / 2), a A,
   B B, y Y, l LB, r RB, t LT, T RT, f the left stick ahead, w the right stick right; pJN the right stick at segment J of
   N; * the twin's original operations at this step (its pad's buttons of this step dropped) */
static void program(const char *spec, int twin)
{
    const char *c = spec; struct step *st;
    prog_n = 0; prog_step = 0; memset(prog, 0, sizeof prog);
    while (*c && prog_n < NP) {
        while (*c == ' ') c++;
        if (!*c) break;
        st = &prog[prog_n];
        for (; *c && *c != ' '; c++) {
            switch (*c) {
            case 'L': st->btn |= PF_PAD_LEFT; break;
            case 'U': st->btn |= PF_PAD_UP; break;
            case 'a': st->btn |= PF_PAD_A; break;
            case 'B': st->btn |= PF_PAD_B; break;
            case 'y': st->btn |= PF_PAD_USE; break;
            case 'l': st->btn |= PF_PAD_LB; break;
            case 'r': st->btn |= PF_PAD_RB; break;
            case 't': st->btn |= PF_PAD_LT; break;
            case 'T': st->btn |= PF_PAD_RT; break;
            case 'f': st->ly = -1024; break;
            case 'w': st->rx = 1024; break;
            case 'p': {
                int j = c[1] - '0', n = c[2] - '0';
                if (n >= 1 && n <= 8 && j >= 0 && j < n) { st->rx = dir8[n - 1][j][0] * 1024 / 1000; st->ry = dir8[n - 1][j][1] * 1024 / 1000; }
                c += 2;
                break;
            }
            case '*': st->ref = 1; break;
            }
        }
        if (st->ref && twin) st->btn = PF_PAD_B;    /* the twin closes the wheel instead (B: nothing used) */
        prog_n++;
    }
}

/* ------------------------------------------------------------------ the cases */
static int shield = -1, weapons[12], nweapons;
static void pose(int col, int row, int facing) { g_party_x = (col << 16) | 0x8000; g_party_y = (row << 16) | 0x8000; g_party_facing = facing; }
static void offset(int facing, int ahead, int *dcol, int *drow)
{
    int c1, r1;
    move_step_vector(&c1, &r1, 0x10000, facing);
    *dcol = (ahead * c1 + 0x8000 * (ahead * c1 >= 0 ? 1 : -1)) / 0x10000;
    *drow = (ahead * r1 + 0x8000 * (ahead * r1 >= 0 ? 1 : -1)) / 0x10000;
}
static void add_item(int type, int ahead)
{
    int dc, dr, n = NFLOOR; struct placed_object *o = FLOOR(n);
    offset(g_party_facing, ahead, &dc, &dr);
    memset(o, 0, sizeof *o);
    o->col = (((g_party_x >> 16) + dc) << 16) | 0x8000; o->row = (((g_party_y >> 16) + dr) << 16) | 0x8000;
    o->cell = (unsigned short)((o->row >> 16) * gd->level_header.width + (o->col >> 16)); o->type = (unsigned short)type;
    NFLOOR = n + 1;
}
static void put(int m, int slot, int item, int ident) { PARTY[m].inv[slot] = (short)item; party_set_slot_identified(m, slot, ident); }

struct pycase { const char *name; int pause; const char *program; };
static const struct pycase cases[] = {
    /*  0 */ { "wheel.open.close",   1, "L . f f L . ." },
    /*  1 */ { "equip.right",        1, "L p02 p02T . L ." },
    /*  2 */ { "equip.left.full",    1, "L p02 p02t . L ." },
    /*  3 */ { "empty.hand",         1, "L p01 p01t . L ." },
    /*  4 */ { "empty.hand.full",    1, "L p01 p01t . L ." },
    /*  5 */ { "spell.item.stays",   1, "L p02 p02t . L ." },
    /*  6 */ { "use.potion.pack",    1, "L r p01 p01a* . ." },
    /*  7 */ { "use.potion.pack.ref",1, "L r p01 p01a* . ." },
    /*  8 */ { "use.wand.ahead",     1, "L r p01 p01a* . ." },
    /*  9 */ { "use.wand.ahead.ref", 1, "L r p01 p01a* . ." },
    /* 10 */ { "y.tap.held",         1, "y . ." },
    /* 11 */ { "y.tap.two",          1, "y . ." },
    /* 12 */ { "y.hold.use",         1, "y y y y p01y p01 . ." },
    /* 13 */ { "y.hold.cancel",      1, "y y y y p01y . . ." },
    /* 14 */ { "not.ready",          1, "L r p01 p01a . B ." },
    /* 15 */ { "ending.asks",        1, "L r p01 p01a . B . B ." },
    /* 16 */ { "ending.incomplete",  1, "L r p01 p01a . ." },
    /* 17 */ { "pages",              1, "L r . r . r . l . l . B ." },
    /* 18 */ { "favourites",         1, "L . U . B ." },
    /* 19 */ { "run.mode",           0, "L wf wf wf L f . f ." },
    /* 20 */ { "chooser.pauses",     1, "a a a a a a a a Ua . ." },
    /* 21 */ { "a.kept.from.focus",  1, "L r p01 p01a a a . . ." },
    /* 22 */ { "use.potion.borrow",  1, "L r p01 p01a* . ." },
    /* 23 */ { "use.potion.borrow.ref",1, "L r p01 p01a* . ." },
};
#define NCASES ((int)(sizeof cases / sizeof cases[0]))
static short slot_before[4][21]; static int hp_before[4], charges_before;
static int out_hp[NCASES], out_inv[NCASES][4], out_cool[NCASES][2], out_miss[NCASES]; static unsigned char out_missile[NCASES][22];
static int ref_case;

/* fk_py_items: the items the cases use, found in the game's tables (printed) */
int fk_py_items(void)
{
    int k;
    for (k = 0; k < gd->item_type_count && k < 0x130; k++) {
        if (shield < 0 && IT(k).cls == ITEM_CLASS_SHIELD) shield = k;
        if (nweapons < 10 && (IT(k).cls == ITEM_CLASS_BLUNT || IT(k).cls == ITEM_CLASS_EDGED) && pad_wheel_kind(k) == 0 && k != IT_SWORD && k != IT_DAGGER) weapons[nweapons++] = k;
    }
    fk_out("  items: potion %s, sword %s, dagger %s, wand %s, spell item %s, ending %s, shield %x %s, %d other weapons from %x", IT(IT_POTION).name, IT(IT_SWORD).name,
           IT(IT_DAGGER).name, IT(IT_WAND).name, IT(IT_SPELL).name, IT(IT_ENDING).name, shield, shield >= 0 ? IT(shield).name : "-", nweapons, nweapons ? weapons[0] : -1);
    return 0;
}

/* the twins' original operations: what the mouse does - the item put into the hand from its slot (the inventory's lift
   and place), the hand button clicked, the items put back */
static int ref_m, ref_slot, ref_hand;
static void ref_use(void)
{
    struct party_member *who = &PARTY[ref_m]; int item = who->inv[ref_slot], ident = party_slot_identified(ref_m, ref_slot);
    int own = who->inv[SLOT_HAND0 + ref_hand], own_ident = party_slot_identified(ref_m, SLOT_HAND0 + ref_hand);
    put(ref_m, SLOT_HAND0 + ref_hand, item, ident); put(ref_m, ref_slot, own, own_ident);
    g_pad_aim_ahead = 1;                    /* a direction: the player's click on the view's middle column (spell_direction_of_click
                                               gives the party's facing there - checked in the case: the same answer) */
    hud_click_hand(ref_m, ref_hand, 1);
    g_pad_aim_ahead = 0;
    item = who->inv[SLOT_HAND0 + ref_hand]; ident = party_slot_identified(ref_m, SLOT_HAND0 + ref_hand);
    put(ref_m, SLOT_HAND0 + ref_hand, own, own_ident); put(ref_m, ref_slot, item, item == -1 ? 0 : ident);
}

int fk_py_case(int k)
{
    const struct pycase *c = &cases[k]; int m, i;
    fk_pd_path(3);                          /* the saved state back (pad_fk.c) */
    pad_ui_reset(); pad_fav_clear();
    pf_pad_read = py_reader;
    for (i = 0; i < gd->level_header.n_monsters; i++) MON(i)->absent = 1;
    NFLOOR = 0;
    for (m = 0; m < 4; m++) {
        PARTY[m].hand_cooldown[0] = PARTY[m].hand_cooldown[1] = 0; PARTY[m].hand_ready[0] = PARTY[m].hand_ready[1] = 0;
        for (i = 0; i < 21; i++) if (i != SLOT_BODY && i != SLOT_HEAD) put(m, i, -1, 0);
        if (!(PARTY[m].status & MEMBER_GONE)) PARTY[m].hp = PARTY[m].hp_max;
    }
    if (pnt->cursor.held_item != -1) cursor_set_held_item(-1, 0);
    g_pad_last_member = 0; g_pad_last_user = 0; g_pending_story_event = 0; g_opt_step_movement = 0;
    gh->msg_text[0] = 0;
    pose(24, 21, 180);
    pause_opt = c->pause;
    ref_op = 0; ref_case = k;
    program(c->program, k == 7 || k == 9 || k == 23);
    switch (k) {
    case 1: put(0, SLOT_HAND1, shield, 1); put(0, 4, IT_SWORD, 1); put(0, 7, IT_POTION, 0); break;
    case 2: for (i = 1; i < PACK_SLOTS; i++) put(0, i, IT_POTION, 0); put(0, 0, IT_SWORD, 1); put(0, SLOT_HAND0, IT_DAGGER, 1); break;
    case 3: put(0, SLOT_HAND0, IT_SWORD, 1); put(0, 0, IT_POTION, 0); put(0, 1, IT_POTION, 0); put(0, 2, IT_POTION, 0); break;
    case 4: for (i = 0; i < PACK_SLOTS; i++) put(0, i, IT_POTION, 0); put(0, SLOT_HAND0, IT_SWORD, 1); break;
    case 5: put(0, SLOT_HAND0, IT_SPELL, 0); put(0, 0, IT_SWORD, 0); break;
    case 6: case 7: put(0, SLOT_HAND0, IT_SWORD, 1); put(0, 2, IT_POTION, 1); PARTY[0].hp = (short)(PARTY[0].hp_max - 9); ref_m = 0; ref_slot = 2; ref_hand = 1; break;
    case 8: case 9: put(0, SLOT_HAND0, IT_SWORD, 1); put(0, 0, IT_WAND, 1); cmbt->item_charges[(int)IT(IT_WAND).sub] = 5; ref_m = 0; ref_slot = 0; ref_hand = 1; break;
    case 22: case 23: put(0, SLOT_HAND0, IT_SWORD, 1); put(0, SLOT_HAND1, IT_DAGGER, 1); put(0, 3, IT_POTION, 0); PARTY[0].hp = (short)(PARTY[0].hp_max - 9); ref_m = 0; ref_slot = 3; ref_hand = 0; break;
    case 10: put(0, SLOT_HAND0, IT_SWORD, 1); put(1, SLOT_HAND0, IT_POTION, 1); PARTY[1].hp = (short)(PARTY[1].hp_max - 9); break;
    case 11: put(0, SLOT_HAND1, IT_POTION, 1); put(1, SLOT_HAND0, IT_POTION, 1); PARTY[0].hp = (short)(PARTY[0].hp_max - 9); PARTY[1].hp = (short)(PARTY[1].hp_max - 9); break;
    case 12: case 13: g_pad_last_user = 1; put(1, 5, IT_POTION, 0); PARTY[1].hp = (short)(PARTY[1].hp_max - 9); break;
    case 14: put(0, 2, IT_POTION, 0); PARTY[0].hp = (short)(PARTY[0].hp_max - 9); PARTY[0].hand_cooldown[0] = PARTY[0].hand_cooldown[1] = g_game_clock + 30000; break;
    case 15: for (i = 0; i < 5; i++) put(0, i, relics[i], 1); put(0, 5, IT_ENDING, 1); break;
    case 16: put(0, 5, IT_ENDING, 1); break;
    case 17: for (i = 0; i < 10 && i < nweapons; i++) put(0, i, weapons[i], 0); put(0, 10, IT_POTION, 0); break;
    case 18: put(0, 0, IT_SWORD, 0); put(0, 1, IT_DAGGER, 0); put(0, 2, IT_POTION, 0); put(0, 3, IT_WAND, 0); put(0, 4, IT_POTION, 0); put(1, 0, IT_SWORD, 0);
             pad_fav_set(IT_DAGGER, 1); break;
    case 20: add_item(IT_POTION, 2); break;
    case 21: put(0, 2, IT_POTION, 0); PARTY[0].hp = (short)(PARTY[0].hp_max - 9); add_item(IT_SWORD, 2); break;
    }
    if (k == 7 || k == 9 || k == 23) ref_op = ref_use;
    for (m = 0; m < 4; m++) { hp_before[m] = PARTY[m].hp; for (i = 0; i < 21; i++) slot_before[m][i] = PARTY[m].inv[i]; }
    charges_before = cmbt->item_charges[(int)IT(IT_WAND).sub];
    ovl_n = 0; ovl_text[0] = 0; img_sets = 0; img_w = img_h = 0;
    return 0;
}

static int msg_has(const char *s) { return strstr(gh->msg_text, s) != 0; }
static int find_slot_any(int item) { int m, k; for (m = 0; m < 4; m++) for (k = 0; k < 21; k++) if (PARTY[m].inv[k] == item) return m * 21 + k; return -1; }
static int party_same(void) { int m, i; for (m = 0; m < 4; m++) for (i = 0; i < 21; i++) if (PARTY[m].inv[i] != slot_before[m][i]) return 0; return 1; }
static int has_event(int e) { int k; for (k = 0; k < prog_step && k < NP; k++) if (rec_event[k] == e) return 1; return g_pending_story_event == e; }
static int clock_held(int from, int to) { int k; for (k = from + 1; k <= to && k < NP; k++) if (rec_clock[k] != rec_clock[from]) return 0; return 1; }
static void keep(int k)                     /* the outcome of a use, for the twin's comparison */
{
    out_hp[k] = PARTY[0].hp; out_inv[k][0] = PARTY[0].inv[SLOT_HAND0]; out_inv[k][1] = PARTY[0].inv[SLOT_HAND1]; out_inv[k][2] = PARTY[0].inv[ref_slot];
    out_inv[k][3] = cmbt->item_charges[(int)IT(IT_WAND).sub];
    out_cool[k][0] = rec_cool[4][0]; out_cool[k][1] = rec_cool[4][1];   /* right after the use (step 3): the cooldowns end before the check */
    out_miss[k] = rec_miss[4];
    memcpy(out_missile[k], rec_missile, 22);
}
static int same_outcome(int a, int b)
{
    return out_hp[a] == out_hp[b] && !memcmp(out_inv[a], out_inv[b], sizeof out_inv[a]) && !memcmp(out_cool[a], out_cool[b], sizeof out_cool[a])
        && out_miss[a] == out_miss[b] && !memcmp(out_missile[a], out_missile[b], 22);
}

int fk_py_check(int k)
{
    const struct pycase *c = &cases[k]; char why[600]; int ok = 0, w[6], items[16], slots[16], n0, n1, moved;
    pad_wheel_get(w);
    moved = g_party_x != ((24 << 16) | 0x8000) || g_party_y != ((21 << 16) | 0x8000);
    why[0] = 0;
    switch (k) {
    case 0:                                 /* the wheel open after step 0, the clock held and the stick without effect while it is
                                               (the world paused), closed by the same direction; Weapons with only "empty hand" */
        sprintf(why, "open %d%d%d%d%d%d, clock held %d, moved %d, images %d (%dx%d), text '%s'", rec_wheel[0][0], rec_wheel[1][0], rec_wheel[2][0], rec_wheel[3][0], rec_wheel[4][0], rec_wheel[5][0],
                clock_held(1, 4), moved, rec_nimg[2], img_w, img_h, rec_text[2]);
        ok = !rec_wheel[0][0] && rec_wheel[1][0] == 1 && rec_wheel[4][0] == 1 && !rec_wheel[5][0] && rec_wheel[1][2] == 0 && rec_wheel[1][5] == 1 && clock_held(1, 4) && !moved
             && rec_clock[6] != rec_clock[5] && rec_nimg[2] == 1 && img_w == 16 && img_h == 32 && strstr(rec_text[2], ": WEAPONS") && rec_novl[6] == 0;
        break;
    case 1:                                 /* the sword into the right hand, the shield into the sword's slot (the game's swap) */
        ok = PARTY[0].inv[SLOT_HAND1] == IT_SWORD && party_slot_identified(0, SLOT_HAND1) && PARTY[0].inv[4] == shield && party_slot_identified(0, 4)
             && PARTY[0].inv[7] == IT_POTION && pnt->cursor.held_item == -1 && rec_wheel[4][0] == 1 && !w[0];
        sprintf(why, "hand %x slot 4 %x, after the swap the wheel %s", PARTY[0].inv[SLOT_HAND1], PARTY[0].inv[4], rec_wheel[4][0] ? "open" : "closed");
        break;
    case 2: ok = PARTY[0].inv[SLOT_HAND0] == IT_SWORD && PARTY[0].inv[0] == IT_DAGGER && party_slot_identified(0, 0) && pnt->cursor.held_item == -1; break;   /* a full pack: the swap */
    case 3: ok = PARTY[0].inv[SLOT_HAND0] == -1 && PARTY[0].inv[3] == IT_SWORD && party_slot_identified(0, 3) && pnt->cursor.held_item == -1; break;   /* the first free slot */
    case 4: ok = party_same() && msg_has("NOT ENOUGH SPACE IN INVENTORY.") && pnt->cursor.held_item == -1; break;
    case 5: ok = party_same() && pnt->cursor.held_item == -1; break;   /* a spell item stays in its hand */
    case 6: case 8: case 22: keep(k); ok = 1; break;   /* compared with the twin */
    case 7: case 9: case 23:
        keep(k);
        sprintf(why, "pad: hp %d hands %x %x slot %x charges %d cooldown %d%d missiles %d; mouse: hp %d hands %x %x slot %x charges %d cooldown %d%d missiles %d",
                out_hp[k - 1], out_inv[k - 1][0], out_inv[k - 1][1], out_inv[k - 1][2], out_inv[k - 1][3], out_cool[k - 1][0], out_cool[k - 1][1], out_miss[k - 1],
                out_hp[k], out_inv[k][0], out_inv[k][1], out_inv[k][2], out_inv[k][3], out_cool[k][0], out_cool[k][1], out_miss[k]);
        if (k == 9) sprintf(why + strlen(why), "; the missile %s; a click on the view's middle %d, the facing %d", memcmp(out_missile[k - 1], out_missile[k], 22) ? "DIFFERS" : "the same",
                            spell_direction_of_click(1, 0x84, 0xa0), g_party_facing);
        ok = same_outcome(k - 1, k);
        if (k == 7) ok = ok && out_hp[k] > hp_before[0] && out_inv[k][2] == -1 && out_inv[k][1] == -1 && out_cool[k][1] && !out_cool[k][0] && out_inv[k][0] == IT_SWORD;
        if (k == 9) ok = ok && spell_direction_of_click(1, 0x84, 0xa0) == g_party_facing && rec_miss[4] == rec_miss[3] + 1 && out_inv[k][3] == charges_before - 1 && out_inv[k][2] == IT_WAND && out_inv[k][1] == -1;
        if (k == 23) ok = ok && out_hp[k] > hp_before[0] && out_inv[k][0] == IT_SWORD && out_inv[k][1] == IT_DAGGER && out_inv[k][2] == -1 && out_cool[k][0];   /* both hands
                                               weapons: the main hand (the first weapon hand) is borrowed and its sword put back */
        break;
    case 10: ok = PARTY[1].inv[SLOT_HAND0] == -1 && PARTY[1].hp > hp_before[1] && g_pad_last_user == 1 && PARTY[0].inv[SLOT_HAND0] == IT_SWORD; break;
    case 11: ok = party_same() && PARTY[0].hp == hp_before[0] && PARTY[1].hp == hp_before[1]; break;
    case 12:                                /* held: the Items wheel of the member who used an item last, the release uses the
                                               pointed potion */
        sprintf(why, "open at steps %d%d%d%d%d%d member %d kind %d", rec_wheel[3][0], rec_wheel[4][0], rec_wheel[5][0], rec_wheel[6][0], rec_wheel[7][0], rec_wheel[7][0], rec_wheel[4][1], rec_wheel[4][2]);
        ok = !rec_wheel[3][0] && rec_wheel[4][0] == 2 && rec_wheel[4][1] == 1 && rec_wheel[4][2] == 1 && !rec_wheel[6][0] && PARTY[1].inv[5] == -1 && PARTY[1].hp > hp_before[1];
        break;
    case 13: ok = rec_wheel[4][0] == 2 && !rec_wheel[6][0] && party_same() && PARTY[1].hp == hp_before[1]; break;   /* released centred: cancelled */
    case 14:                                /* no ready hand: the potion dimmed, "NOT READY", A uses nothing */
        sprintf(why, "dimmed %d, text '%s'", rec_dim[4], rec_text[4]);
        ok = party_same() && PARTY[0].hp == hp_before[0] && rec_dim[3] == 1 && strstr(rec_text[4], "NOT READY") && rec_wheel[5][0] == 1;
        break;
    case 15:                                /* the ending asks; B cancels (the wheel stays), B again closes; nothing used, no ending */
        sprintf(why, "text after A '%s', open %d%d", rec_text[5], rec_wheel[6][0], rec_wheel[8][0]);
        ok = party_same() && strstr(rec_text[5], "END THE GAME?") && rec_wheel[6][0] == 1 && !rec_wheel[8][0];
        break;
    case 16: ok = PARTY[0].inv[5] == IT_ENDING && PARTY[0].inv[SLOT_HAND0] == -1 && PARTY[0].inv[SLOT_HAND1] == -1 && has_event(0x35); break;   /* item_relics_complete's event */
    case 17: {                              /* LB / RB: the Weapons wheel's two pages, then Items, round */
        int i, want[6][2] = { { 0, 0 }, { 0, 1 }, { 1, 0 }, { 0, 0 }, { 1, 0 }, { 0, 1 } };   /* after L, then after each press (steps 1, 3, 5, 7, 9) */
        ok = nweapons == 10 && rec_wheel[1][5] == 11;
        for (i = 0; i < 6; i++) if (rec_wheel[i ? 2 * i : 1][2] != want[i][0] || rec_wheel[i ? 2 * i : 1][3] != want[i][1]) ok = 0;
        sprintf(why, "kind/page %d/%d %d/%d %d/%d %d/%d %d/%d %d/%d, images on page 1: %d", rec_wheel[1][2], rec_wheel[1][3], rec_wheel[2][2], rec_wheel[2][3], rec_wheel[4][2], rec_wheel[4][3],
                rec_wheel[6][2], rec_wheel[6][3], rec_wheel[8][2], rec_wheel[8][3], rec_wheel[10][2], rec_wheel[10][3], rec_nimg[1]);
        ok = ok && rec_nimg[1] == 8 && rec_nimg[2] == 3;
        break;
    }
    case 18:                                /* the favourite dagger alone on member 1's Weapons wheel (and "empty hand"); Items: no
                                               favourite there, so all; the mark follows the dagger to member 2 */
        n0 = pad_wheel_build(0, 0, items, slots, 16);
        ok = n0 == 2 && items[0] == IT_DAGGER && items[1] == PADW_EMPTY_HAND && rec_wheel[1][5] == 2;
        n1 = pad_wheel_build(0, 1, items, slots, 16);
        ok = ok && n1 == 2 && items[0] == IT_POTION && items[1] == IT_WAND;
        ok = ok && rec_wheel[3][1] == 1 && rec_wheel[3][5] == 2;     /* member 2: his sword and "empty hand" (no favourite of his) */
        PARTY[1].inv[4] = IT_DAGGER; PARTY[0].inv[1] = -1;
        n1 = pad_wheel_build(1, 0, items, slots, 16);
        ok = ok && n1 == 2 && items[0] == IT_DAGGER && slots[0] == 4;
        n0 = pad_wheel_build(0, 0, items, slots, 16);
        ok = ok && n0 == 2 && items[0] == IT_SWORD;                   /* member 1 has none left: the fallback, everything */
        sprintf(why, "member 1: %d segments, member 2 after the move: %d", rec_wheel[1][5], n1);
        break;
    case 19:                                /* the world runs: the clock goes on; 2026-12-23: with the wheel open the sticks point and
                                               neither walks nor turns; after it closed the left stick still out does not walk
                                               (the sticks first back in the middle), then it walks again */
        sprintf(why, "clock %d .. %d, facing %d .. %d, position %x %x .. %x %x, after the close %x %x, at the end %x %x", rec_clock[1], rec_clock[4], rec_pose[1][2], rec_pose[4][2],
                rec_pose[1][0], rec_pose[1][1], rec_pose[5][0], rec_pose[5][1], rec_pose[7][0], rec_pose[7][1], rec_pose[9][0], rec_pose[9][1]);
        ok = rec_wheel[2][0] == 1 && !rec_wheel[5][0] && rec_clock[4] != rec_clock[1] && rec_pose[5][2] == rec_pose[1][2] && rec_pose[5][0] == rec_pose[1][0] && rec_pose[5][1] == rec_pose[1][1]
             && rec_pose[7][0] == rec_pose[1][0] && rec_pose[7][1] == rec_pose[1][1] && (rec_pose[9][0] != rec_pose[7][0] || rec_pose[9][1] != rec_pose[7][1]) && rec_pose[9][2] == rec_pose[1][2] && !w[0];
        break;
    case 20:                                /* hold A: the chooser holds the world too; member 2 takes the potion */
        sprintf(why, "clock %d %d %d, potion %s", rec_clock[5], rec_clock[7], rec_clock[8], NFLOOR ? "on the floor" : "taken");
        ok = NFLOOR == 0 && PARTY[1].inv[0] == IT_POTION && clock_held(5, 8) && !w[0];
        break;
    case 21:                                /* A that used the potion is held on after the wheel closed: no pick-up at its release */
        ok = NFLOOR == 1 && PARTY[0].inv[2] == -1 && PARTY[0].hp > hp_before[0] && !w[0] && find_slot_any(IT_SWORD) < 0;
        break;
    }
    fk_out("  case %-21s %s%s%s; wheel %d member %d kind %d page %d point %d of %d; cursor %d", c->name, ok ? "as expected" : "UNEXPECTED", why[0] ? ": " : "", why,
           w[0], w[1], w[2], w[3], w[4], w[5], pnt->cursor.held_item);
    if (!ok) { failed_py = 1; fk_out("  (message line: %s)", gh->msg_text); }
    pf_pad_read = 0;
    return 0;
}

/* ------------------------------------------------------------------ the favourites file */
/* fk_py_file: favourites set, the game saved (save_write: WORK\SAVE.DAT and beside it WORK\PADFAV.TXT), the set changed,
   the game loaded (save_read): the set of the save back; the file removed, loaded again: no favourite */
int fk_py_file(void)
{
    static char text[4096]; FILE *f; int n = 0, ok, back, none, parsed, emptied, n2 = 0; unsigned char set[64];
    pad_fav_clear(); pad_fav_set(IT_DAGGER, 1); pad_fav_set(IT_POTION, 1);
    save_write(-1);
    f = fopen("WORK/PADFAV.TXT", "rb");
    if (f) { n = (int)fread(text, 1, sizeof text - 1, f); fclose(f); }
    text[n] = 0;
    parsed = pad_fav_parse(text, n, set);
    pad_fav_clear(); pad_fav_set(IT_SWORD, 1);
    save_read();
    back = pad_fav_is(IT_DAGGER) && pad_fav_is(IT_POTION) && !pad_fav_is(IT_SWORD) && g_pad_fav_file;
    pad_fav_set(IT_DAGGER, 0); pad_fav_set(IT_POTION, 0);   /* the set emptied after a file was read: the file must be replaced */
    save_write(-1);
    f = fopen("WORK/PADFAV.TXT", "rb");
    if (f) { n2 = (int)fread(text + 2048, 1, 2000, f); fclose(f); }
    text[2048 + n2] = 0;
    emptied = n2 > 0 && pad_fav_parse(text + 2048, n2, set) == 0;
    remove("WORK/PADFAV.TXT");
    pad_fav_set(IT_SWORD, 1);
    save_read();
    none = !pad_fav_is(IT_SWORD) && !pad_fav_is(IT_DAGGER) && !g_pad_fav_file;
    ok = n > 0 && parsed == 2 && !strncmp(text, "RAVENLOFT PAD FAVOURITES 1\nitem 43 ", 35) && strstr(text, "\nitem 63 POTION OF HEALING\n") && back && none && emptied;
    fk_out("  favourites file %s: %d bytes, %d read back by the parser, after save_read %s, emptied %s, without the file %s", ok ? "as expected" : "UNEXPECTED", n, parsed,
           back ? "the saved set" : "NOT the saved set", emptied ? "replaced" : "NOT replaced", none ? "none" : "SOME");
    if (!ok) { failed_py = 1; fk_out("  (the file: %.120s)", text); }
    return 0;
}

extern int fk_pd_end(void);
int fk_py_end(void) { if (failed_py) { fk_out("  a check of the third slice failed"); exit(0x70); } return fk_pd_end(); }
