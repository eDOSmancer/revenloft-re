/* Helpers of the game pad's fourth slice (FIX_B1131; lane 6.L: docs/fixes.md B1131, docs/gamepad.md 5.3, 5.4, 8;
   tests/fixes.txt fx1131y), linked with tests/fake/pad/pad_fk.c into that relinked program only (native builds).  The
   real main loop (`frames N`) runs with this file's reader of include/pf_pad.h: per world step the buttons and sticks of
   the case's program, the default bindings (interact A, focus LB / RB, members left / up / down / right, use Y, the
   hands LT / RT, cast B, attack X, hold 4 steps) and the case's pause option.  The overlay's setter records what the
   main loop hands over (the items by kind, the line, the Spells list's lines and its framed one).  2026-12-23: the
   Spells wheel is a list of full names stepped with the stick (the left one here; pad_list_step) - the programs reach a
   spell's line with `nJ`, one step of the program that is 2 J + 1 steps of the pad (the stick pushed down, centred, ...,
   down), and the checks read the record at the pad's step where the program's step begins (at[]).

   The party of chars1 has two fighters (members 1 and 2: indices 0, 1) and two empty slots.  fk_ps_case K sets case K up
   from the state saved by fk_pd_save (pad_fk.c; restored by fk_pd_path): member 2 (index 1) a mage and priest (caster
   bits 3, a mage and cleric - the class a priest scroll asks for -, no body armour) with the spells of `book` below and their copies, member 3 (index 2) a copy of member 1 (index
   0) so that a member pick has three members, every monster absent but the case's, empty hands and packs but the case's
   items, no favourite, both spell panels closed and not busy, no last cast but the case's, the fake's auto answer to a
   wait off (a pad action must never wait for the mouse: the run would stall); `frames N` runs the program; fk_ps_check
   K checks the result against the expectations written below by hand and, for the casts, against the original
   operations the pad replaces: case K's twin K + 1 runs the same program but at the step marked '*' does what a player
   does with the mouse - the caster's icon clicked (his panel opens), the spell's level tab, the spell's line with the
   fake's auto click answering the picker's wait (the member's portrait, the monster's point, the view's middle column),
   the icon again (the panel closes) - every click through interact_click and its click boxes; both outcomes must be
   the same.  fk_ps_file (the spell favourites through save_write and save_read, a file of lane 6.K) and fk_ps_end
   (pad_fk.c's verdict: exit code 0x4d when every check held).  Lane 6.M: cases 32 .. 45 - no monster in view (the
   pad goes the mouse's way; twins 33, 35, 39, 41 - the last two click the caster's hand button), a monster drawn but
   none hostile, three monsters placed by placef (not moving). */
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
extern unsigned char g_opt_step_movement, g_missiles[3300];
extern int g_pending_story_event, g_missile_count, g_draw_page;
extern int g_pad_last_member, g_pad_last_user, g_pad_last_caster, g_pad_last_spell, g_spellpanel_count[2];
struct fk_click_box { short x0, y0, x1, y1; };
extern struct fk_click_box g_click_boxes[22];
extern unsigned short g_view_draw_count[2];
extern struct draw_entry g_view_draw_list[2][400];
extern void cursor_set_held_item(short item, unsigned char identified), interact_click(int x, int y, int fl);
extern void move_step_vector(int *col_step, int *row_step, int dist, int ang), world_render_unstepped(void), gfx_page_show(int page);
extern void pad_ui_reset(void), pad_fav_set(int item, int on), pad_fav_clear(void), pad_fav_spell_set(int spell, int on);
extern int pad_wheel_get(int *out), pad_target_get(int *out), pad_wheel_build(int m, int kind, int *items, int *slots, int max);
extern int pad_fav_is(int item), pad_fav_spell_is(int spell), save_write(int slot), save_read(void), view_sprite_screen_box(struct draw_entry *e, int minscale);
extern unsigned char party_slot_identified(int member, int slot);
extern void party_set_slot_identified(int member, int slot, int on);
extern int fk_pd_path(int m), fk_pd_save(void), mon_type_is_hostile(int type);
extern int (*pf_pad_read)(struct pf_pad *pad);
#define PARTY ((struct party_member *)g->party)
#define MON(k) (&gh->monsters[k])
#define FLOOR(k) (&g->floor_items[k])
#define NFLOOR (gd->level_header.n_floor_items)
#define IT(k) (P32_GET(g_item_types)[k])
#define SHOWN (g_draw_page ^ 1)
#define NOT_KNOWN   0xf                     /* include/spells.h SPELL_NOT_KNOWN */
#define CASTER  1                           /* member 2's index */
#define SP_DETECT   0x03                    /* the spells of the cases: Detect Undead - nothing asked */
#define SP_MISSILE  0x05                    /* Magic Missile - a direction */
#define SP_SLOW     0x18                    /* Slow - a monster */
#define SP_CURE     0x51                    /* Cure Light Wounds - a member */
#define SP_CHILL    0x02                    /* Chill Touch - the conjured hand item 0x7e */
#define SP_FLAME    0x7a                    /* lane 6.M: Flame Strike - a monster (spell_cast: none picked, the copy spent) */
#define IT_SCROLL_CURE 0xcb                 /* a scroll of Cure Light Wounds (item_use_hand: spell 0x51) */
#define IT_STAFF    0x4f                    /* the staff: a monster */
#define IT_POTION   0x3f
#define IT_CHILL    0x7e
#define IT_SCROLL_ICE  0xbf                 /* lane 6.M: a scroll of Ice Storm (item_use_hand: spell 0x1f - a monster) */
#define IT_SCROLL_HOLD 0xba                 /* lane 6.M: a scroll of spell 0x1a (a monster; none picked: aborted) */
/* the caster's book: spell, copies (the wheel's order: level by level, in a level mage k then priest k - 51, 02, 03, 05, 18) */
static const int book[][2] = { { SP_DETECT, 2 }, { SP_MISSILE, 1 }, { SP_SLOW, 2 }, { SP_CURE, 2 }, { SP_CHILL, 1 } };
#define NBOOK ((int)(sizeof book / sizeof book[0]))

static int failed_ps;
/* ------------------------------------------------------------------ the reader and the overlay recorder */
#define NP 40
static const short dir8[8][8][2] = {
    { { 0, -1000 } }, { { 0, -1000 }, { 0, 1000 } }, { { 0, -1000 }, { 866, 500 }, { -866, 500 } },
    { { 0, -1000 }, { 1000, 0 }, { 0, 1000 }, { -1000, 0 } },
    { { 0, -1000 }, { 951, -309 }, { 588, 809 }, { -588, 809 }, { -951, -309 } },
    { { 0, -1000 }, { 866, -500 }, { 866, 500 }, { 0, 1000 }, { -866, 500 }, { -866, -500 } },
    { { 0, -1000 }, { 782, -623 }, { 975, 223 }, { 434, 901 }, { -434, 901 }, { -975, 223 }, { -782, -623 } },
    { { 0, -1000 }, { 707, -707 }, { 1000, 0 }, { 707, 707 }, { 0, 1000 }, { -707, 707 }, { -1000, 0 }, { -707, -707 } } };
struct step { unsigned btn; int rx, ry, ly; char ref; };
static struct step prog[NP]; static int prog_n, prog_step, pause_opt, at[NP];   /* at[i]: the pad's step where the program's step i begins */
#define LISTMAX 240
static int rec_busy[NP], rec_cool[NP], rec_wheel[NP][6], rec_pick[NP][5], rec_clock[NP], rec_novl[NP], rec_marks[NP], rec_dim[NP], rec_frames[NP], rec_glyphs[NP], rec_pose[NP][2];
static char rec_text[NP][PF_OVL_TEXT_MAX], rec_list[NP][LISTMAX], rec_framed[NP][PF_OVL_TEXT_MAX];
static int ovl_n, ovl_marks, ovl_dims, ovl_frames, ovl_glyphs; static char ovl_text[PF_OVL_TEXT_MAX], ovl_list[LISTMAX], ovl_framed[PF_OVL_TEXT_MAX];
static void ovl_set(const struct pf_overlay_item *items, int n)
{
    int k;
    ovl_n = n; ovl_text[0] = ovl_list[0] = ovl_framed[0] = 0; ovl_marks = ovl_dims = ovl_frames = ovl_glyphs = 0;
    for (k = 0; k < n && k < PF_OVERLAY_MAX; k++) {
        if (items[k].kind == PF_OVL_TEXT && items[k].row == 0x105) { memcpy(ovl_text, items[k].text, sizeof ovl_text); ovl_text[PF_OVL_TEXT_MAX - 1] = 0; }
        else if (items[k].kind == PF_OVL_TEXT) {    /* a line of the Spells list: the lines joined by '|', the framed one kept, the
                                               dimmed ones counted */
            char t[PF_OVL_TEXT_MAX]; memcpy(t, items[k].text, sizeof t); t[PF_OVL_TEXT_MAX - 1] = 0;
            if (strlen(ovl_list) + strlen(t) + 2 < LISTMAX) { if (ovl_list[0]) strcat(ovl_list, "|"); strcat(ovl_list, t); }
            if (items[k].glyph == PF_OVL_TEXT_FRAMED) strcpy(ovl_framed, t);
            if (items[k].colour == PF_OVL_DIM) ovl_dims++;
        }
        if (items[k].kind == PF_OVL_MARK) ovl_marks++;
        if (items[k].kind == PF_OVL_FRAME) ovl_frames++;
        if (items[k].kind == PF_OVL_GLYPH) ovl_glyphs++;
    }
}
static void img_set(int slot, int w, int h, int key, const unsigned char *pixels) { (void)slot; (void)w; (void)h; (void)key; (void)pixels; }
void (*pf_overlay_set)(const struct pf_overlay_item *items, int n) = ovl_set;
void (*pf_overlay_image)(int slot, int w, int h, int key, const unsigned char *pixels) = img_set;

static void (*ref_op)(void);                /* the twin's original operations, at its step marked '*' */
static int ps_reader(struct pf_pad *p)
{
    int s = prog_step;
    memset(p, 0, sizeof *p);
    p->present = 1;
    p->forward = PF_PAD_FORWARD; p->turn = PF_PAD_TURN; p->strafe = PF_PAD_STRAFE; p->attack = PF_PAD_ATTACK;
    p->interact = PF_PAD_INTERACT; p->prev = PF_PAD_PREV; p->next = PF_PAD_NEXT;
    p->member[0] = PF_PAD_MEMBER1; p->member[1] = PF_PAD_MEMBER2; p->member[2] = PF_PAD_MEMBER3; p->member[3] = PF_PAD_MEMBER4;
    p->step_delay = PF_PAD_STEP_DELAY; p->step_repeat = PF_PAD_STEP_REPEAT; p->hold = PF_PAD_HOLD;
    p->use = PF_PAD_USE; p->lhand = PF_PAD_LHAND; p->rhand = PF_PAD_RHAND; p->pause = pause_opt; p->cast = PF_PAD_CAST;
    if (s < NP) {
        pad_wheel_get(rec_wheel[s]); pad_target_get(rec_pick[s]); rec_clock[s] = g_game_clock; rec_busy[s] = pnl->spellpanel_busy_until[0] != 0;
        rec_cool[s] = PARTY[CASTER].hand_cooldown[PARTY[CASTER].inv[SLOT_HAND0] == IT_CHILL || PARTY[CASTER].inv[SLOT_HAND0] == IT_STAFF ? 0 : 1] != 0;
        rec_novl[s] = ovl_n; rec_marks[s] = ovl_marks; rec_dim[s] = ovl_dims; rec_frames[s] = ovl_frames; rec_glyphs[s] = ovl_glyphs;
        memcpy(rec_text[s], ovl_text, sizeof ovl_text); memcpy(rec_list[s], ovl_list, sizeof ovl_list); memcpy(rec_framed[s], ovl_framed, sizeof ovl_framed);
        rec_pose[s][0] = g_party_x; rec_pose[s][1] = g_party_y;
    }
    if (s < prog_n) {
        if (prog[s].ref && ref_op) ref_op();
        p->buttons = prog[s].btn; p->axis[PF_PAD_RX] = prog[s].rx; p->axis[PF_PAD_RY] = prog[s].ry; p->axis[PF_PAD_LY] = prog[s].ly;
    }
    prog_step++;
    return 1;
}
/* the program: steps separated by spaces, each a group of letters - . nothing, L / U / D / R D-pad left / up / down / right
   (members 1 .. 4), a A, B B, x X, y Y, l LB, r RB; pJN the right stick at segment J of N (the Items wheel's ring); nJ
   (2026-12-23) the Spells list's line J from none: 2 J + 1 steps of the pad, the left stick pushed down at the first and
   every second (the step's buttons held in all of them); uJ: J lines up, 2 J - 1 steps; * the twin's original
   operations at this step (the twin's pad: B at this step, which closes the wheel; nothing at the later steps).  at[i]:
   the pad's step where step i begins */
static void program(const char *spec, int twin)
{
    const char *c = spec; struct step one; int after = 0, li = 0, sub, k, dir;
    prog_n = 0; prog_step = 0; memset(prog, 0, sizeof prog); memset(at, 0, sizeof at);
    while (*c && prog_n < NP) {
        while (*c == ' ') c++;
        if (!*c) break;
        memset(&one, 0, sizeof one); sub = 1; dir = 0;
        for (; *c && *c != ' '; c++) {
            switch (*c) {
            case 'L': one.btn |= PF_PAD_LEFT; break;
            case 'U': one.btn |= PF_PAD_UP; break;
            case 'D': one.btn |= PF_PAD_DOWN; break;
            case 'R': one.btn |= PF_PAD_RIGHT; break;
            case 'a': one.btn |= PF_PAD_A; break;
            case 'B': one.btn |= PF_PAD_B; break;
            case 'x': one.btn |= PF_PAD_X; break;
            case 'y': one.btn |= PF_PAD_USE; break;
            case 'l': one.btn |= PF_PAD_LB; break;
            case 'r': one.btn |= PF_PAD_RB; break;
            case 'p': {
                int j = c[1] - '0', n = c[2] - '0';
                if (n >= 1 && n <= 8 && j >= 0 && j < n) { one.rx = dir8[n - 1][j][0] * 1024 / 1000; one.ry = dir8[n - 1][j][1] * 1024 / 1000; }
                c += 2;
                break;
            }
            case 'n': case 'u': dir = *c == 'n' ? 1024 : -1024; sub = *c == 'n' ? 2 * (c[1] - '0') + 1 : 2 * (c[1] - '0') - 1; c++; break;
            case '*': one.ref = 1; break;
            }
        }
        if (li < NP) at[li++] = prog_n;
        for (k = 0; k < sub && prog_n < NP; k++) {
            struct step *st = &prog[prog_n];
            *st = one;
            if (dir) st->ly = k % 2 ? 0 : dir;
            if (k) st->ref = 0;
            if (twin && after) { st->btn = 0; st->rx = st->ry = st->ly = 0; }
            if (st->ref && twin) { st->btn = PF_PAD_B; after = 1; }
            prog_n++;
        }
    }
    for (k = li; k < NP; k++) at[k] = prog_n + (k - li) < NP ? prog_n + (k - li) : NP - 1;   /* past the program: a pad step each */
}

/* ------------------------------------------------------------------ the cases */
static int mon_ix = -1, mon2_ix = -1, mon3_ix = -1, friend_ix = -1;
static void pose(int col, int row, int facing) { g_party_x = (col << 16) | 0x8000; g_party_y = (row << 16) | 0x8000; g_party_facing = facing; }
/* the cell offset (dcol, drow) of `ahead` cells along the facing and `aside` cells to its right */
static void offset(int facing, int ahead, int aside, int *dcol, int *drow)
{
    int c1, r1, c2, r2;
    move_step_vector(&c1, &r1, 0x10000, facing);
    move_step_vector(&c2, &r2, 0x10000, (facing + 270) % 360);
    *dcol = (ahead * c1 + aside * c2 + 0x8000 * (ahead * c1 + aside * c2 >= 0 ? 1 : -1)) / 0x10000;
    *drow = (ahead * r1 + aside * r2 + 0x8000 * (ahead * r1 + aside * r2 >= 0 ? 1 : -1)) / 0x10000;
}
static void place(int ix, int ahead, int aside, int hp)
{
    struct monster *mon = MON(ix); int dc, dr;
    offset(g_party_facing, ahead, aside, &dc, &dr);
    mon->col = (((g_party_x >> 16) + dc) << 16) | 0x8000; mon->row = (((g_party_y >> 16) + dr) << 16) | 0x8000;
    mon->cell = (unsigned short)((mon->row >> 16) * gd->level_header.width + (mon->col >> 16));
    mon->absent = 0; mon->ambient = 0; mon->ai = 1; mon->hp = (short)hp; mon->timer = 0; mon->state = 0;
    MONSTER_FLAG_WORD(mon) &= ~(MONSTER_SLOW | 8);
}
/* lane 6.M: monster ix at `ahead` / `aside` (to the right) of the party in 1/0x10000 cells, not moving */
static void placef(int ix, int ahead, int aside)
{
    struct monster *mon; int c1, r1, c2, r2;
    place(ix, 0, 0, 30);
    mon = MON(ix);
    move_step_vector(&c1, &r1, 0x10000, g_party_facing);
    move_step_vector(&c2, &r2, 0x10000, (g_party_facing + 270) % 360);
    mon->col = g_party_x + (ahead >> 8) * (c1 >> 8) + (aside >> 8) * (c2 >> 8);
    mon->row = g_party_y + (ahead >> 8) * (r1 >> 8) + (aside >> 8) * (r2 >> 8);
    mon->cell = (unsigned short)((mon->row >> 16) * gd->level_header.width + (mon->col >> 16));
    mon->ai = 0;                            /* it stays where it is put (the world step moves a monster with ai or erratic set) */
}
static void put(int m, int slot, int item, int ident) { PARTY[m].inv[slot] = (short)item; party_set_slot_identified(m, slot, ident); }
static void give_book(int m)
{
    int l, k, i, s, kind;
    for (l = 0; l < 8; l++) for (k = 0; k < 10; k++) {
        PARTY[m].mage_spell[l][k].memorised = PARTY[m].priest_spell[l][k].memorised = NOT_KNOWN;
        PARTY[m].mage_spell[l][k].left = PARTY[m].priest_spell[l][k].left = 0;
    }
    for (i = 0; i < NBOOK; i++) {
        s = book[i][0]; kind = s >= 0x50; l = (s - kind * 0x50) / 10; k = s % 10;
        if (kind) { PARTY[m].priest_spell[l][k].memorised = (unsigned char)book[i][1]; PARTY[m].priest_spell[l][k].left = (unsigned char)book[i][1]; }
        else { PARTY[m].mage_spell[l][k].memorised = (unsigned char)book[i][1]; PARTY[m].mage_spell[l][k].left = (unsigned char)book[i][1]; }
    }
}
static int left_of(int m, int s) { int kind = s >= 0x50, l = (s - kind * 0x50) / 10, k = s % 10; return kind ? PARTY[m].priest_spell[l][k].left : PARTY[m].mage_spell[l][k].left; }
static void show_view(void) { world_render_unstepped(); gfx_page_show(g_draw_page); g_draw_page ^= 1; }   /* the case's view on screen */

struct pscase { const char *name; int pause; const char *program; };
static const struct pscase cases[] = {
    /*  0 */ { "spells.wheel",       1, "U r . U ." },
    /*  1 */ { "no.spells.wheel",    1, "L r . r . L ." },
    /*  2 */ { "cast.none",          1, "U r n2 a* . ." },
    /*  3 */ { "cast.none.ref",      1, "U r n2 a* . ." },
    /*  4 */ { "cast.ahead",         1, "U r n3 a* . ." },
    /*  5 */ { "cast.ahead.ref",     1, "U r n3 a* . ." },
    /*  6 */ { "cast.member",        1, "U r n0 a* . L . ." },
    /*  7 */ { "cast.member.ref",    1, "U r n0 a* . L . ." },
    /*  8 */ { "cast.monster",       1, "U r n4 a* . B . ." },
    /*  9 */ { "cast.monster.ref",   1, "U r n4 a* . B . ." },
    /* 10 */ { "monster.step",       1, "U r n4 a . R . B . ." },
    /* 11 */ { "member.cancel",      1, "U r n0 a . a . ." },
    /* 12 */ { "monster.cancel",     1, "U r n4 a . a . ." },
    /* 13 */ { "no.monster",         1, "U r n4 a . ." },
    /* 14 */ { "tap.repeat",         1, "B . B . B . ." },
    /* 15 */ { "tap.none.left",      1, "B . ." },
    /* 16 */ { "hold.cast",          1, "B B B B n2B . . ." },
    /* 17 */ { "hold.cancel",        1, "B B B B n2B u3B . . ." },
    /* 18 */ { "busy.dimmed",        1, "U r n2 a . . B ." },
    /* 19 */ { "favourites",         1, "U r . B ." },
    /* 20 */ { "scroll.member",      1, "U r p01 p01a . D . ." },
    /* 21 */ { "staff.monster",      1, "U r p01 p01a . B . ." },
    /* 22 */ { "conjure.attack",     1, "U r n1 a . . x . ." },
    /* 23 */ { "member.run",         0, "U r n0 a . . . L ." },
    /* 24 */ { "panel.restored",     1, "U r n2 a . ." },
    /* 25 */ { "chooser.b",          1, "a a a a a a a a aB B . . ." },
    /* 26 */ { "wheel.b",            1, "U . B . . . ." },
    /* 27 */ { "dead.caster",        1, "U r n2 a . B ." },
    /* 28 */ { "armour.mage",        1, "U r . B ." },
    /* 29 */ { "member.not.reached", 1, "U r n0 a . D . L . ." },
    /* 30 */ { "y.tap.scroll",       1, "y . . L . ." },
    /* 31 */ { "panel.scrolls",      1, "U r n3 a . ." },
    /* lane 6.M: no monster in view - the pad goes the mouse's way (the game's own path), each against its twin */
    /* 32 */ { "nomon.slow",         1, "U r n4 a* . ." },
    /* 33 */ { "nomon.slow.ref",     1, "U r n4 a* . ." },
    /* 34 */ { "nomon.flame",        1, "U r n5 a* . ." },
    /* 35 */ { "nomon.flame.ref",    1, "U r n5 a* . ." },
    /* 36 */ { "nomon.hold",         1, "B B B B n4B . . ." },
    /* 37 */ { "nomon.tap",          1, "B . . ." },
    /* 38 */ { "nomon.scroll.y",     1, "y* . . ." },
    /* 39 */ { "nomon.scroll.y.ref", 1, "y* . . ." },
    /* 40 */ { "nomon.staff.y",      1, "y* . . ." },
    /* 41 */ { "nomon.staff.y.ref",  1, "y* . . ." },
    /* 42 */ { "nomon.scroll.wheel", 1, "U r p01 p01a . ." },
    /* lane 6.M: three monsters - the one ahead marked first where it is not the one nearest the centre; the step's side */
    /* 43 */ { "monster.three",      1, "U r n4 a . L . L . B . ." },
    /* 44 */ { "monster.three.right",1, "U r n4 a . R . B . ." },
    /* 45 */ { "nomon.friendly",     1, "U r n4 a . ." },   /* lane 6.M: a monster in view but no hostile one */
};
#define NCASES ((int)(sizeof cases / sizeof cases[0]))
static int hp_before[4], left_before[NBOOK], charges_before, mon_hp_before;
static int out_fs[NCASES], out_hand[NCASES][2], out_cool[NCASES][2], out_charges[NCASES], out_cooled[NCASES];   /* lane 6.M */
static int out_left[NCASES][NBOOK], out_hp[NCASES][4], out_eff[NCASES][4], out_flag[NCASES], out_miss[NCASES], out_busy[NCASES][2], out_open[NCASES][2]; static unsigned char out_missile[NCASES][22];
static char out_msg[NCASES][80];

static int mon_point(int ix, int *row, int *col);
/* the twin's original operations: the mouse's clicks through interact_click and its click boxes */
static int ref_spell, ref_row, ref_col;     /* the target click for the picker's wait (ref_row -1: none) */
static void ref_hand1(void);
static void click_box(int box) { interact_click((g_click_boxes[box].x0 + g_click_boxes[box].x1) / 2, (g_click_boxes[box].y0 + g_click_boxes[box].y1) / 2, 1); }
static void ref_cast(void)
{
    int kind = ref_spell >= 0x50, level = (ref_spell - kind * 0x50) / 10, slot = ref_spell % 10, col0 = CASTER / 2 ? 0xd5 : 2, i;
    if (ref_spell == SP_SLOW) mon_point(mon_ix, &ref_row, &ref_col);   /* where the monster is now */
    click_box(2 + 4 * CASTER);              /* the caster's icon: his panel opens */
    interact_click(0x136 + 8, col0 + 10 + 16 * level + 8, 1);   /* the level's tab */
    for (i = 0; i < g_spellpanel_count[CASTER / 2]; i++)
        if (spls->line[CASTER / 2][i].kind == kind && spls->line[CASTER / 2][i].level == level && spls->line[CASTER / 2][i].slot == slot) break;
    if (ref_row >= 0) { fk_auto_row = ref_row; fk_auto_col = ref_col; }
    interact_click(0x147 + (i - PARTY[CASTER].spell_first_shown) * 11 + 5, col0 + 20, 1);   /* the spell's line */
    fk_auto_row = -1;
    click_box(2 + 4 * CASTER);              /* the icon again: the panel closes */
}
static void ref_hand0(void) { click_box(1 + 4 * CASTER); }   /* lane 6.M: the caster's hand buttons */
static void ref_hand1(void) { click_box(3 + 4 * CASTER); }
/* the monster's point on screen (its screen box's centre in the draw list on screen) */
static int mon_point(int ix, int *row, int *col)
{
    int k; struct draw_entry e;
    for (k = 0; k < g_view_draw_count[SHOWN]; k++) {
        e = g_view_draw_list[SHOWN][k];
        if (e.kind == 0 && e.index == ix && view_sprite_screen_box(&e, 0)) { *row = (e.top + e.bottom) / 2; *col = (e.left + e.right) / 2 + 0x20; return 1; }
    }
    return 0;
}

int fk_ps_case(int k)
{
    const struct pscase *c = &cases[k]; int m, i, twin = k == 3 || k == 5 || k == 7 || k == 9 || k == 33 || k == 35 || k == 39 || k == 41;
    fk_pd_path(3);                          /* the saved state back (pad_fk.c) */
    pad_ui_reset(); pad_fav_clear();
    pf_pad_read = ps_reader;
    if (mon_ix < 0)                         /* hostile monsters of the level's own (their pictures are loaded) */
        for (i = 0; i < gd->level_header.n_monsters; i++)
            if (MON(i)->type < 0x22 && mon_type_is_hostile(MON(i)->type) && !MON(i)->absent) {
                if (mon_ix < 0) mon_ix = i;
                else if (mon2_ix < 0 && MON(i)->type == MON(mon_ix)->type) mon2_ix = i;
                else if (mon3_ix < 0 && MON(i)->type == MON(mon_ix)->type) mon3_ix = i;
            }
    if (friend_ix < 0)                      /* lane 6.M: a monster that is not hostile (the level's own) */
        for (i = 0; i < gd->level_header.n_monsters; i++)
            if (MON(i)->type < 0x50 && !mon_type_is_hostile(MON(i)->type) && !MON(i)->absent) { friend_ix = i; break; }
    for (i = 0; i < gd->level_header.n_monsters; i++) MON(i)->absent = 1;
    NFLOOR = 0;
    memcpy(&PARTY[2], &PARTY[0], sizeof PARTY[0]); strcpy(PARTY[2].name, "EF");
    for (m = 0; m < 4; m++) {
        PARTY[m].hand_cooldown[0] = PARTY[m].hand_cooldown[1] = 0; PARTY[m].hand_ready[0] = PARTY[m].hand_ready[1] = 0;
        if (PARTY[m].status & MEMBER_GONE) continue;
        for (i = 0; i < 21; i++) if (i != SLOT_HEAD) put(m, i, -1, 0);
        PARTY[m].hp = PARTY[m].hp_max; PARTY[m].status = 0; PARTY[m].effects = 0;
    }
    PARTY[CASTER].caster = CASTER_MAGE | CASTER_PRIEST; PARTY[CASTER].cls[0] = CLASS_MAGE; PARTY[CASTER].cls[1] = CLASS_CLERIC; PARTY[CASTER].level[1] = PARTY[CASTER].level[0];
    give_book(CASTER);
    pnl->spellpanel_open[0] = pnl->spellpanel_open[1] = 0; pnl->spellpanel_busy_until[0] = pnl->spellpanel_busy_until[1] = 0;
    pnl->spellpanel_member[0] = 0; pnl->spellpanel_member[1] = 2; PARTY[CASTER].spell_level_shown = 0; PARTY[CASTER].spell_first_shown = 0;
    if (pnt->cursor.held_item != -1) cursor_set_held_item(-1, 0);
    g_pad_last_member = 0; g_pad_last_user = 0; g_pad_last_caster = 0; g_pad_last_spell = 0; g_pending_story_event = 0; g_opt_step_movement = 0;
    gh->msg_text[0] = 0;
    pose(24, 21, 180);
    pause_opt = c->pause;
    ref_op = 0; ref_row = -1;
    fk_auto_row = -1;                       /* a wait for the mouse would stall the run */
    program(c->program, twin);
    switch (k) {
    case 2: case 3: case 24: ref_spell = SP_DETECT; break;
    case 4: case 5: ref_spell = SP_MISSILE; ref_row = 0x84; ref_col = 0xa0; break;   /* the view's middle column */
    case 6: case 7: case 11: case 23: ref_spell = SP_CURE; PARTY[0].hp = (short)(PARTY[0].hp_max - 5);
        ref_row = (g_click_boxes[4].x0 + g_click_boxes[4].x1) / 2; ref_col = (g_click_boxes[4].y0 + g_click_boxes[4].y1) / 2; break;   /* member 1's portrait */
    case 8: case 9: case 12: ref_spell = SP_SLOW; place(mon_ix, 2, 0, 30); show_view(); mon_point(mon_ix, &ref_row, &ref_col); break;
    case 10: place(mon_ix, 2, 0, 30); if (mon2_ix >= 0) place(mon2_ix, 3, 1, 30); show_view(); break;
    case 14: g_pad_last_caster = CASTER; g_pad_last_spell = SP_DETECT + 1; break;
    case 15: g_pad_last_caster = CASTER; g_pad_last_spell = SP_DETECT + 1; PARTY[CASTER].mage_spell[0][3].left = 0; break;
    case 16: case 17: g_pad_last_caster = CASTER; g_pad_last_spell = SP_MISSILE + 1; PARTY[0].caster = CASTER_PRIEST; break;   /* member 1 a caster
                                               too (no spells): the last caster's wheel, not the first caster's */
    case 18: pnl->spellpanel_busy_until[0] = (unsigned)g_game_clock + 30000; break;
    case 19: pad_fav_spell_set(SP_MISSILE, 1); pad_fav_spell_set(0x33, 1); break;   /* Magic Missile and a spell nobody has */
    case 20: put(CASTER, 0, IT_SCROLL_CURE, 1); PARTY[2].hp = (short)(PARTY[2].hp_max - 5); break;   /* member 3 hurt */
    case 21: put(CASTER, 0, IT_STAFF, 1); cmbt->item_charges[(int)IT(IT_STAFF).sub] = 5; place(mon_ix, 2, 0, 30); show_view(); break;
    case 22: place(mon_ix, 1, 0, 200); show_view(); break;
    case 25: {                              /* a potion on the floor two cells ahead (the chooser's) */
        int dc, dr, n = NFLOOR; struct placed_object *o = FLOOR(n);
        g_pad_last_caster = CASTER; g_pad_last_spell = SP_DETECT + 1;
        offset(g_party_facing, 2, 0, &dc, &dr); memset(o, 0, sizeof *o);
        o->col = (((g_party_x >> 16) + dc) << 16) | 0x8000; o->row = (((g_party_y >> 16) + dr) << 16) | 0x8000;
        o->cell = (unsigned short)((o->row >> 16) * gd->level_header.width + (o->col >> 16)); o->type = IT_POTION; NFLOOR = n + 1;
        break;
    }
    case 26: g_pad_last_caster = CASTER; g_pad_last_spell = SP_DETECT + 1; break;
    case 27: PARTY[CASTER].status = MEMBER_DEAD; break;
    case 28: put(CASTER, SLOT_BODY, 0x0e, 1); break;   /* body armour (chars1's): no mage spell (spellpanel_build_list's rule) */
    case 29: PARTY[0].hp = (short)(PARTY[0].hp_max - 5); PARTY[2].status = MEMBER_DEAD; break;   /* member 3 dead: Cure Light Wounds cannot reach him */
    case 30: put(CASTER, SLOT_HAND1, IT_SCROLL_CURE, 1); PARTY[0].hp = (short)(PARTY[0].hp_max - 5); break;
    case 31: PARTY[CASTER].mage_spell[0][3].left = 5; break;   /* Detect Undead x5: Magic Missile's line is the ninth (the panel scrolls) */
    /* lane 6.M: no monster in view (the view drawn again: the draw list on screen has none, as the mouse's picker sees it) */
    case 13: case 32: case 33: ref_spell = SP_SLOW; break;
    case 34: case 35: ref_spell = SP_FLAME; break;
    case 36: g_pad_last_caster = CASTER; g_pad_last_spell = SP_SLOW + 1; break;
    case 37: g_pad_last_caster = CASTER; g_pad_last_spell = SP_FLAME + 1; break;
    case 38: case 39: put(CASTER, SLOT_HAND1, IT_SCROLL_ICE, 1); break;
    case 40: case 41: put(CASTER, SLOT_HAND0, IT_STAFF, 1); cmbt->item_charges[(int)IT(IT_STAFF).sub] = 5; break;
    case 42: put(CASTER, 0, IT_SCROLL_HOLD, 1); break;
    case 43: placef(mon_ix, 0x20000, 0x6000); if (mon2_ix >= 0) placef(mon2_ix, 0x50000, 0); if (mon3_ix >= 0) placef(mon3_ix, 0x30000, -0x10000); show_view(); break;
    case 45: ref_spell = SP_SLOW; if (friend_ix >= 0) placef(friend_ix, 0x20000, 0); break;
    case 44: placef(mon_ix, 0x20000, 0); if (mon2_ix >= 0) placef(mon2_ix, 0x30000, -0x10000); if (mon3_ix >= 0) placef(mon3_ix, 0x30000, 0x10000); show_view(); break;
    }
    if (k == 34 || k == 35 || k == 37) { PARTY[CASTER].priest_spell[4][2].memorised = 1; PARTY[CASTER].priest_spell[4][2].left = 1; }   /* Flame Strike x1: the sixth line */
    if (k == 13 || (k >= 32 && k <= 42) || k == 45) show_view();
    if (k == 24) { pnl->spellpanel_open[0] = 2; pnl->spellpanel_member[0] = CASTER; PARTY[CASTER].spell_level_shown = 2; }
    if (twin) ref_op = k == 39 ? ref_hand1 : k == 41 ? ref_hand0 : ref_cast;
    for (m = 0; m < 4; m++) hp_before[m] = PARTY[m].hp;
    for (i = 0; i < NBOOK; i++) left_before[i] = left_of(CASTER, book[i][0]);
    charges_before = cmbt->item_charges[(int)IT(IT_STAFF).sub];
    mon_hp_before = mon_ix >= 0 ? MON(mon_ix)->hp : 0;
    ovl_n = 0; ovl_text[0] = 0;
    return 0;
}

/* lane 6.M: the square distance of monster ix's point from the view's centre (pad_focus_pick's measure; -1 not on screen) */
static int centre_d2(int ix) { int r, c; return mon_point(ix, &r, &c) ? 4 * (c - 0xa0) * (c - 0xa0) + (r - 0x84) * (r - 0x84) : -1; }
static int msg_has(const char *s) { return strstr(gh->msg_text, s) != 0; }
static int clock_held(int from, int to) { int k; for (k = from + 1; k <= to && k < NP; k++) if (rec_clock[k] != rec_clock[from]) return 0; return 1; }
static int lefts_changed(void) { int i, n = 0; for (i = 0; i < NBOOK; i++) if (left_of(CASTER, book[i][0]) != left_before[i]) n++; return n; }
static int book_index(int s) { int i; for (i = 0; i < NBOOK && book[i][0] != s; i++) ; return i; }
static void keep(int k)                     /* the outcome of a cast, for the twin's comparison */
{
    int m, i;
    for (i = 0; i < NBOOK; i++) out_left[k][i] = left_of(CASTER, book[i][0]);
    for (m = 0; m < 4; m++) { out_hp[k][m] = PARTY[m].hp; out_eff[k][m] = (int)PARTY[m].effects; }
    out_flag[k] = mon_ix >= 0 ? MONSTER_FLAG_WORD(MON(mon_ix)) : 0;
    out_miss[k] = g_missile_count;
    memcpy(out_missile[k], g_missiles + 22 * (g_missile_count > 0 ? g_missile_count - 1 : 0), 22);
    for (i = 0; i < NP && i < prog_n && !rec_busy[i]; i++) ;   /* busy after the cast (the step it shows: the pad casts after its pick) */
    out_busy[k][0] = i < prog_n; out_busy[k][1] = pnl->spellpanel_busy_until[1] != 0;
    out_open[k][0] = pnl->spellpanel_open[0]; out_open[k][1] = pnl->spellpanel_open[1];
    snprintf(out_msg[k], sizeof out_msg[k], "%s", gh->msg_text);
    out_fs[k] = left_of(CASTER, SP_FLAME); out_charges[k] = cmbt->item_charges[(int)IT(IT_STAFF).sub];
    for (i = 0; i < 2; i++) { out_hand[k][i] = PARTY[CASTER].inv[SLOT_HAND0 + i]; out_cool[k][i] = PARTY[CASTER].hand_cooldown[i] != 0; }
    for (out_cooled[k] = 0, i = 0; i < NP && i < prog_n; i++) out_cooled[k] |= rec_cool[i];   /* the hand's cooldown at a step */
}
static int same_outcome(int a, int b)
{
    return !memcmp(out_left[a], out_left[b], sizeof out_left[a]) && !memcmp(out_hp[a], out_hp[b], sizeof out_hp[a]) && !memcmp(out_eff[a], out_eff[b], sizeof out_eff[a])
        && out_flag[a] == out_flag[b] && out_miss[a] == out_miss[b] && !memcmp(out_missile[a], out_missile[b], 22) && !memcmp(out_busy[a], out_busy[b], sizeof out_busy[a])
        && !memcmp(out_open[a], out_open[b], sizeof out_open[a]) && !strcmp(out_msg[a], out_msg[b])
        && out_fs[a] == out_fs[b] && out_charges[a] == out_charges[b] && !memcmp(out_hand[a], out_hand[b], sizeof out_hand[a]) && !memcmp(out_cool[a], out_cool[b], sizeof out_cool[a]) && out_cooled[a] == out_cooled[b];
}

int fk_ps_check(int k)
{
    const struct pscase *c = &cases[k]; char why[700]; int ok = 0, w[6], t[5], items[64], slots[64], n, i, hand;
    pad_wheel_get(w); pad_target_get(t);
    why[0] = 0;
    switch (k) {
    case 0:                                 /* RB from Weapons: Items has nothing, so the Spells wheel - his five spells, copies
                                               (2026-12-23: the list of full names, " xN" for more than one copy, none
                                               highlighted) */
        n = pad_wheel_build(CASTER, 2, items, slots, 64);
        sprintf(why, "after RB kind %d of %d segments, line '%s', list '%s'; built %d: %02x %02x %02x %02x %02x copies %d %d %d %d %d", rec_wheel[at[2]][2], rec_wheel[at[2]][5], rec_text[at[2]], rec_list[at[2]],
                n, items[0], items[1], items[2], items[3], items[4], slots[0], slots[1], slots[2], slots[3], slots[4]);
        ok = rec_wheel[at[2]][0] == 1 && rec_wheel[at[2]][2] == 2 && rec_wheel[at[2]][5] == 5 && n == 5 && items[0] == SP_CURE && items[1] == SP_CHILL && items[2] == SP_DETECT
             && items[3] == SP_MISSILE && items[4] == SP_SLOW && slots[0] == 2 && slots[1] == 1 && slots[2] == 2 && slots[3] == 1 && slots[4] == 2
             && strstr(rec_text[at[2]], "CD: SPELLS") && !strcmp(rec_list[at[2]], "CURE LIGHT WOUNDS x2|CHILL TOUCH|DETECT UNDEAD x2|MAGIC MISSILE|SLOW x2")
             && !rec_framed[at[2]][0] && rec_dim[at[2]] == 0 && !w[0] && clock_held(at[1], at[3]);
        break;
    case 1:                                 /* a fighter: no Spells wheel - RB goes round Weapons alone (Items empty too) */
        sprintf(why, "kinds %d %d %d", rec_wheel[at[1]][2], rec_wheel[at[2]][2], rec_wheel[at[4]][2]);
        ok = pad_wheel_build(0, 2, items, slots, 64) == 0 && rec_wheel[at[1]][0] == 1 && rec_wheel[at[2]][2] == 0 && rec_wheel[at[4]][2] == 0 && !w[0];
        break;
    case 2:                                 /* compared with the twin; the list's third line highlighted (framed) before A */
        keep(k);
        sprintf(why, "framed '%s' after the stick, point %d, line '%s'", rec_framed[at[3]], rec_wheel[at[3]][4], rec_text[at[3]]);
        ok = !strcmp(rec_framed[at[3]], "DETECT UNDEAD x2") && rec_wheel[at[3]][4] == 2 && strstr(rec_text[at[3]], "DETECT UNDEAD x2");
        break;
    case 4: case 6: case 8: keep(k); ok = 1; break;   /* compared with the twin */
    case 3: case 5: case 7: case 9:
        keep(k);
        i = book_index(ref_spell);
        sprintf(why, "pad: copies %d hp %d %d eff %x flag %x missiles %d busy %d%d open %d%d msg '%s'; mouse: copies %d hp %d %d eff %x flag %x missiles %d busy %d%d open %d%d msg '%s'",
                out_left[k - 1][i], out_hp[k - 1][0], out_hp[k - 1][1], out_eff[k - 1][CASTER], out_flag[k - 1], out_miss[k - 1], out_busy[k - 1][0], out_busy[k - 1][1], out_open[k - 1][0], out_open[k - 1][1], out_msg[k - 1],
                out_left[k][i], out_hp[k][0], out_hp[k][1], out_eff[k][CASTER], out_flag[k], out_miss[k], out_busy[k][0], out_busy[k][1], out_open[k][0], out_open[k][1], out_msg[k]);
        ok = same_outcome(k - 1, k) && out_left[k][i] == left_before[i] - 1 && out_busy[k][0] && !out_open[k][0] && strstr(out_msg[k], "CASTS");
        if (k == 3) ok = ok && (out_eff[k][CASTER] & EFFECT_DETECT_UNDEAD);
        if (k == 5) ok = ok && out_miss[k] >= 1;
        if (k == 7) ok = ok && out_hp[k][0] > hp_before[0];
        if (k == 9) ok = ok && (out_flag[k] & MONSTER_SLOW) == (P32_GET(gw->monster_types)[MON(mon_ix)->type].immunity & 1 ? 0 : MONSTER_SLOW);
        break;
    case 10:                                /* two monsters: the one ahead marked, R steps to the other, B casts at it */
        sprintf(why, "monsters %d, marked %d then %d (first %d second %d), marks %d, flags %x %x", rec_pick[at[5]][2], rec_pick[at[5]][1], rec_pick[at[7]][1], mon_ix, mon2_ix, rec_marks[at[5]],
                mon_ix >= 0 ? MONSTER_FLAG_WORD(MON(mon_ix)) : 0, mon2_ix >= 0 ? MONSTER_FLAG_WORD(MON(mon2_ix)) : 0);
        ok = mon2_ix >= 0 && rec_pick[at[5]][0] == 2 && rec_pick[at[5]][2] == 2 && rec_pick[at[5]][1] == mon_ix && rec_pick[at[7]][1] == mon2_ix && rec_marks[at[5]] == 2 && !t[0] && lefts_changed() == 1
             && left_of(CASTER, SP_SLOW) == left_before[book_index(SP_SLOW)] - 1 && !(MONSTER_FLAG_WORD(MON(mon_ix)) & MONSTER_SLOW) && strstr(rec_text[at[5]], "B: CAST");
        break;
    case 11: case 12:                       /* A cancels: nothing spent; the pick (its overlay) held the world */
        sprintf(why, "pick %d at step 5 (overlay: %d frames %d marks %d marks of the D-pad, line '%s'), after %d; clock held %d", rec_pick[at[5]][0], rec_frames[at[5]], rec_glyphs[at[5]], rec_marks[at[5]], rec_text[at[5]], t[0], clock_held(at[4], at[6]));
        ok = rec_pick[at[5]][0] == (k == 11 ? 3 : 2) && !rec_pick[at[7]][0] && !t[0] && !w[0] && lefts_changed() == 0 && PARTY[0].hp == hp_before[0] && clock_held(at[4], at[6]) && !pnl->spellpanel_busy_until[0];
        if (k == 11) ok = ok && rec_frames[at[5]] == 3 && rec_glyphs[at[5]] == 3 && strstr(rec_text[at[5]], "WHO?");
        else ok = ok && rec_marks[at[5]] == 1 && rec_pick[at[5]][1] == mon_ix;
        break;
    case 13:                                /* lane 6.M: no monster in view - the game's own path (spell_pick_monster: "no visible
                                               creatures", -1: Slow aborted, nothing spent, the panel busy), no pick; the wheel
                                               closes as after any cast */
        keep(k);
        ok = !rec_pick[at[5]][0] && lefts_changed() == 0 && msg_has("ABORTED") && !w[0] && out_busy[k][0] && !t[0];
        break;
    case 14:                                /* tap: the last cast again (the world runs: the panel's 0x40 ticks of busy are over by the
                                               next tap); the third tap: no copy left - nothing */
        sprintf(why, "detect undead copies %d -> %d after the steps %d %d %d", left_before[book_index(SP_DETECT)], left_of(CASTER, SP_DETECT), rec_busy[at[2]], rec_busy[at[4]], rec_busy[at[6]]);
        ok = left_of(CASTER, SP_DETECT) == 0 && lefts_changed() == 1 && rec_busy[at[2]] && rec_busy[at[4]] && !rec_busy[at[6]] && (PARTY[CASTER].effects & EFFECT_DETECT_UNDEAD)
             && g_pad_last_spell == SP_DETECT + 1 && g_pad_last_caster == CASTER && !pnl->spellpanel_open[0];
        break;
    case 15: ok = lefts_changed() == 0 && !pnl->spellpanel_busy_until[0] && !w[0]; break;   /* no copy left: nothing */
    case 16:                                /* hold: the Spells wheel of the last caster; the release casts the pointed spell */
        sprintf(why, "open at steps %d%d%d%d%d member %d kind %d, detect undead %d -> %d", rec_wheel[at[3]][0], rec_wheel[at[4]][0], rec_wheel[at[5]][0], rec_wheel[at[6]][0], rec_wheel[at[7]][0], rec_wheel[at[4]][1], rec_wheel[at[4]][2],
                left_before[book_index(SP_DETECT)], left_of(CASTER, SP_DETECT));
        ok = !rec_wheel[at[3]][0] && rec_wheel[at[4]][0] == 2 && rec_wheel[at[4]][1] == CASTER && rec_wheel[at[4]][2] == 2 && !rec_wheel[at[6]][0]
             && left_of(CASTER, SP_DETECT) == left_before[book_index(SP_DETECT)] - 1 && lefts_changed() == 1 && g_pad_last_spell == SP_DETECT + 1;
        break;
    case 17:                                /* the list's line stepped back up to none, then released: cancelled */
        sprintf(why, "open %d, point %d after down, %d after up, open after the release %d", rec_wheel[at[4]][0], rec_wheel[at[5]][4], rec_wheel[at[6]][4], rec_wheel[at[7]][0]);
        ok = rec_wheel[at[4]][0] == 2 && rec_wheel[at[5]][4] == 2 && rec_wheel[at[6]][0] == 2 && rec_wheel[at[6]][4] == -1 && !rec_wheel[at[7]][0] && lefts_changed() == 0;
        break;
    case 18:                                /* his pair's panel busy: every segment dimmed, "BUSY", A casts nothing; B closes */
        sprintf(why, "dimmed %d of %d, line '%s', open after A %d", rec_dim[at[3]], rec_wheel[at[3]][5], rec_text[at[3]], rec_wheel[at[5]][0]);
        ok = rec_dim[at[3]] == 5 && strstr(rec_text[at[3]], "BUSY") && rec_wheel[at[5]][0] == 1 && lefts_changed() == 0 && !w[0];
        break;
    case 19:                                /* a favourite among his spells: only the favourites (the other favourite he lacks) */
        n = pad_wheel_build(CASTER, 2, items, slots, 64);
        sprintf(why, "segments %d, built %d (%02x)", rec_wheel[at[2]][5], n, items[0]);
        ok = rec_wheel[at[2]][5] == 1 && n == 1 && items[0] == SP_MISSILE;
        PARTY[CASTER].mage_spell[0][5].left = 0;   /* none left of the favourite: the fallback, everything */
        n = pad_wheel_build(CASTER, 2, items, slots, 64);
        ok = ok && n == 4;
        break;
    case 20:                                /* a scroll of Cure Light Wounds on his Items wheel: the member pick, member 3 picked */
        sprintf(why, "pick %d, hp %d -> %d, scroll %x, hands %x %x", rec_pick[at[5]][0], hp_before[2], PARTY[2].hp, PARTY[CASTER].inv[0], PARTY[CASTER].inv[SLOT_HAND0], PARTY[CASTER].inv[SLOT_HAND1]);
        ok = rec_pick[at[5]][0] == 3 && PARTY[2].hp > hp_before[2] && PARTY[CASTER].inv[0] == -1 && PARTY[CASTER].inv[SLOT_HAND0] == -1 && PARTY[CASTER].inv[SLOT_HAND1] == -1
             && !t[0] && g_pad_last_user == CASTER && lefts_changed() == 0;
        break;
    case 21:                                /* the staff: the monster pick, B; a charge spent */
        sprintf(why, "pick %d, charges %d -> %d, flag %x, staff %x", rec_pick[at[5]][0], charges_before, cmbt->item_charges[(int)IT(IT_STAFF).sub], MONSTER_FLAG_WORD(MON(mon_ix)), PARTY[CASTER].inv[0]);
        ok = rec_pick[at[5]][0] == 2 && cmbt->item_charges[(int)IT(IT_STAFF).sub] == charges_before - 1 && PARTY[CASTER].inv[0] == IT_STAFF && !t[0] && lefts_changed() == 0;
        break;
    case 22:                                /* Chill Touch: its item in a hand; Attack then swings it at the monster in reach */
        hand = PARTY[CASTER].inv[SLOT_HAND0] == IT_CHILL ? 0 : 1;
        sprintf(why, "hands %x %x, the item's hand ready before X %d, in cooldown after it %d, monster hp %d -> %d", PARTY[CASTER].inv[SLOT_HAND0], PARTY[CASTER].inv[SLOT_HAND1],
                !rec_cool[at[6]], rec_cool[at[7]], mon_hp_before, MON(mon_ix)->hp);
        ok = PARTY[CASTER].inv[SLOT_HAND0 + hand] == IT_CHILL && left_of(CASTER, SP_CHILL) == 0 && !rec_cool[at[6]] && rec_cool[at[7]] && MON(mon_ix)->hp < mon_hp_before;
        break;
    case 23:                                /* pad-pause 0: the world runs during the pick; L then picks member 1; 2026-12-23: the left
                                               stick pushed down in the open wheel (the list's line) does not walk */
        sprintf(why, "clock %d .. %d, pick %d, hp %d -> %d, position %x %x .. %x %x", rec_clock[at[4]], rec_clock[at[6]], rec_pick[at[5]][0], hp_before[0], PARTY[0].hp,
                rec_pose[at[2]][0], rec_pose[at[2]][1], rec_pose[at[3]][0], rec_pose[at[3]][1]);
        ok = rec_pick[at[5]][0] == 3 && rec_clock[at[6]] != rec_clock[at[4]] && PARTY[0].hp > hp_before[0] && !t[0]
             && rec_clock[at[3]] != rec_clock[at[2]] && rec_pose[at[3]][0] == rec_pose[at[2]][0] && rec_pose[at[3]][1] == rec_pose[at[2]][1] && g_party_x == rec_pose[at[2]][0] && g_party_y == rec_pose[at[2]][1];
        break;
    case 24:                                /* the panel was open on him at level 3: it is so again after the cast */
        sprintf(why, "open %d member %d level %d first %d, copies %d", pnl->spellpanel_open[0], pnl->spellpanel_member[0], PARTY[CASTER].spell_level_shown, PARTY[CASTER].spell_first_shown, left_of(CASTER, SP_DETECT));
        ok = pnl->spellpanel_open[0] != 0 && pnl->spellpanel_member[0] == CASTER && PARTY[CASTER].spell_level_shown == 2 && PARTY[CASTER].spell_first_shown == 0
             && left_of(CASTER, SP_DETECT) == left_before[book_index(SP_DETECT)] - 1;
        break;
    case 25:                                /* B cancels the pick-up chooser: no cast (B there is the chooser's) */
        sprintf(why, "copies changed %d, potion %s", lefts_changed(), NFLOOR ? "on the floor" : "taken");
        ok = lefts_changed() == 0 && NFLOOR == 1 && !pnl->spellpanel_busy_until[0];
        break;
    case 26: ok = rec_wheel[at[1]][0] == 1 && !rec_wheel[at[3]][0] && lefts_changed() == 0 && !w[0]; break;   /* B closes a D-pad wheel, casts nothing */
    case 27:                                /* a dead caster: his spells dimmed, "CANNOT CAST", A casts nothing */
        sprintf(why, "dimmed %d, line '%s'", rec_dim[at[3]], rec_text[at[3]]);
        ok = rec_dim[at[3]] == 5 && strstr(rec_text[at[3]], "CANNOT CAST") && lefts_changed() == 0;
        break;
    case 28:                                /* in body armour: only his priest spell on the wheel */
        n = pad_wheel_build(CASTER, 2, items, slots, 64);
        sprintf(why, "segments %d, built %d (%02x)", rec_wheel[at[2]][5], n, items[0]);
        ok = rec_wheel[at[2]][5] == 1 && n == 1 && items[0] == SP_CURE;
        break;
    case 29:                                /* a member the spell cannot reach: his frame dim, no mark, his direction nothing */
        sprintf(why, "frames %d marks %d, pick after D %d, hp %d -> %d", rec_frames[at[5]], rec_glyphs[at[5]], rec_pick[at[7]][0], hp_before[0], PARTY[0].hp);
        ok = rec_pick[at[5]][0] == 3 && rec_frames[at[5]] == 3 && rec_glyphs[at[5]] == 2 && rec_pick[at[7]][0] == 3 && PARTY[0].hp > hp_before[0] && PARTY[2].hp == hp_before[2] && !t[0];
        break;
    case 30:                                /* Use tapped: the one usable item held is a scroll that asks for a member - its pick */
        sprintf(why, "pick %d, hp %d -> %d, hand %x", rec_pick[at[2]][0], hp_before[0], PARTY[0].hp, PARTY[CASTER].inv[SLOT_HAND1]);
        ok = rec_pick[at[2]][0] == 3 && PARTY[0].hp > hp_before[0] && PARTY[CASTER].inv[SLOT_HAND1] == -1 && !t[0] && lefts_changed() == 0;
        break;
    case 31:                                /* the spell's line below the panel's six: the strip scrolls; the panel as it was after */
        sprintf(why, "magic missile %d, detect undead %d, first line %d, open %d", left_of(CASTER, SP_MISSILE), left_of(CASTER, SP_DETECT), PARTY[CASTER].spell_first_shown, pnl->spellpanel_open[0]);
        ok = left_of(CASTER, SP_MISSILE) == 0 && left_of(CASTER, SP_DETECT) == 5 && PARTY[CASTER].spell_first_shown == 0 && !pnl->spellpanel_open[0];
        break;
    case 32: case 34: case 38: case 40: keep(k); ok = !rec_pick[at[5]][0] && !t[0] && !w[0]; break;   /* no pick, no wheel; compared with the twin */
    case 33: case 35: case 39: case 41:     /* lane 6.M: no monster in view, the pad and the mouse */
        keep(k);
        sprintf(why, "pad: slow %d flame %d hands %x %x cool %d%d charges %d busy %d%d msg '%s'; mouse: slow %d flame %d hands %x %x cool %d%d charges %d busy %d%d msg '%s'",
                out_left[k - 1][book_index(SP_SLOW)], out_fs[k - 1], out_hand[k - 1][0], out_hand[k - 1][1], out_cool[k - 1][0], out_cool[k - 1][1], out_charges[k - 1], out_busy[k - 1][0], out_busy[k - 1][1], out_msg[k - 1],
                out_left[k][book_index(SP_SLOW)], out_fs[k], out_hand[k][0], out_hand[k][1], out_cool[k][0], out_cool[k][1], out_charges[k], out_busy[k][0], out_busy[k][1], out_msg[k]);
        ok = same_outcome(k - 1, k) && lefts_changed() == 0;
        if (k == 33) ok = ok && out_busy[k][0] && strstr(out_msg[k], "ABORTED");
        if (k == 35) ok = ok && out_busy[k][0] && strstr(out_msg[k], "FAILS") && out_fs[k] == 0 && g_pad_last_spell == SP_FLAME + 1;
        if (k == 39) ok = ok && out_hand[k][1] == -1 && strstr(out_msg[k], "FAILS");
        if (k == 41) ok = ok && out_hand[k][0] == IT_STAFF && out_charges[k] == 5 && out_cooled[k] && strstr(out_msg[k], "no visible creatures");
        break;
    case 36: case 37:                       /* Cast held and released / tapped: the outcome of the wheel's cast's twin */
        keep(k);
        sprintf(why, "slow %d flame %d busy %d msg '%s'", out_left[k][book_index(SP_SLOW)], out_fs[k], out_busy[k][0], out_msg[k]);
        ok = same_outcome(k == 36 ? 33 : 35, k) && !t[0] && !w[0];
        break;
    case 42:                                /* the Items wheel's scroll of 0x1a, from the pack: aborted, back in its slot */
        sprintf(why, "pick %d, slot %x, hands %x %x, msg '%s'", rec_pick[at[5]][0], PARTY[CASTER].inv[0], PARTY[CASTER].inv[SLOT_HAND0], PARTY[CASTER].inv[SLOT_HAND1], gh->msg_text);
        ok = !rec_pick[at[5]][0] && !t[0] && !w[0] && PARTY[CASTER].inv[0] == IT_SCROLL_HOLD && PARTY[CASTER].inv[SLOT_HAND0] == -1 && PARTY[CASTER].inv[SLOT_HAND1] == -1
             && msg_has("ABORTED") && lefts_changed() == 0;
        break;
    case 43:                                /* three: the one ahead (not the nearest the centre) first; L twice: the next to its left */
        sprintf(why, "monsters %d, marked %d, after L %d, after L %d (ahead %d, centre %d, left %d; centre distances %d %d), flags %x %x %x", rec_pick[at[5]][2], rec_pick[at[5]][1], rec_pick[at[7]][1], rec_pick[at[9]][1], mon_ix, mon2_ix, mon3_ix, centre_d2(mon_ix), centre_d2(mon2_ix),
                MONSTER_FLAG_WORD(MON(mon_ix)), mon2_ix >= 0 ? MONSTER_FLAG_WORD(MON(mon2_ix)) : 0, mon3_ix >= 0 ? MONSTER_FLAG_WORD(MON(mon3_ix)) : 0);
        ok = mon3_ix >= 0 && centre_d2(mon2_ix) >= 0 && centre_d2(mon2_ix) < centre_d2(mon_ix) && rec_pick[at[5]][0] == 2 && rec_pick[at[5]][2] == 3 && rec_pick[at[5]][1] == mon_ix && rec_pick[at[7]][1] == mon2_ix && rec_pick[at[9]][1] == mon3_ix && !t[0]
             && left_of(CASTER, SP_SLOW) == left_before[book_index(SP_SLOW)] - 1 && lefts_changed() == 1 && !(MONSTER_FLAG_WORD(MON(mon_ix)) & MONSTER_SLOW) && !(MONSTER_FLAG_WORD(MON(mon2_ix)) & MONSTER_SLOW)
             && (MONSTER_FLAG_WORD(MON(mon3_ix)) & MONSTER_SLOW) == (P32_GET(gw->monster_types)[MON(mon3_ix)->type].immunity & 1 ? 0 : MONSTER_SLOW);
        break;
    case 45:                                /* a monster drawn, none hostile: the mouse's picker would wait for a click (the pad
                                               must not) - the game's message, nothing done, the wheel open */
        sprintf(why, "monster %d drawn %d, pick %d, busy %d, msg '%s'", friend_ix, centre_d2(friend_ix) >= 0, rec_pick[at[5]][0], pnl->spellpanel_busy_until[0] != 0, gh->msg_text);
        ok = friend_ix >= 0 && centre_d2(friend_ix) >= 0 && !rec_pick[at[5]][0] && !t[0] && w[0] == 1 && lefts_changed() == 0 && !pnl->spellpanel_busy_until[0] && msg_has("no visible creatures");
        break;
    case 44:                                /* three in a row: the middle one ahead first; R: the one to its right */
        sprintf(why, "monsters %d, marked %d, after R %d (ahead %d, left %d, right %d)", rec_pick[at[5]][2], rec_pick[at[5]][1], rec_pick[at[7]][1], mon_ix, mon2_ix, mon3_ix);
        ok = mon3_ix >= 0 && rec_pick[at[5]][2] == 3 && rec_pick[at[5]][1] == mon_ix && rec_pick[at[7]][1] == mon3_ix && !t[0] && !(MONSTER_FLAG_WORD(MON(mon2_ix)) & MONSTER_SLOW)
             && (MONSTER_FLAG_WORD(MON(mon3_ix)) & MONSTER_SLOW) == (P32_GET(gw->monster_types)[MON(mon3_ix)->type].immunity & 1 ? 0 : MONSTER_SLOW);
        break;
    }
    fk_out("  case %-18s %s%s%s; wheel %d member %d kind %d page %d point %d of %d; pick %d", c->name, ok ? "as expected" : "UNEXPECTED", why[0] ? ": " : "", why,
           w[0], w[1], w[2], w[3], w[4], w[5], t[0]);
    if (!ok) { failed_ps = 1; fk_out("  (message line: %s)", gh->msg_text); }
    pf_pad_read = 0;
    fk_auto_row = 200; fk_auto_col = 160;   /* the script's answer again */
    return 0;
}

/* ------------------------------------------------------------------ the favourites file */
/* fk_ps_file: a spell and an item favourite, the game saved (save_write: WORK\PADFAV.TXT), the set changed, the game
   loaded (save_read): both back; a file of lane 6.K (item lines only) loaded: its items, no spell */
int fk_ps_file(void)
{
    static char text[4096]; FILE *f; int n = 0, ok, back, old;
    pad_fav_clear(); pad_fav_spell_set(SP_MISSILE, 1); pad_fav_set(IT_POTION, 1);
    save_write(-1);
    f = fopen("WORK/PADFAV.TXT", "rb");
    if (f) { n = (int)fread(text, 1, sizeof text - 1, f); fclose(f); }
    text[n] = 0;
    pad_fav_clear(); pad_fav_spell_set(SP_CURE, 1);
    save_read();
    back = pad_fav_spell_is(SP_MISSILE) && !pad_fav_spell_is(SP_CURE) && pad_fav_is(IT_POTION);
    f = fopen("WORK/PADFAV.TXT", "wb");
    if (f) { fputs("RAVENLOFT PAD FAVOURITES 1\nitem 43 DAGGER\n", f); fclose(f); }
    pad_fav_spell_set(SP_CURE, 1);
    save_read();
    old = pad_fav_is(0x2b) && !pad_fav_is(IT_POTION) && !pad_fav_spell_is(SP_CURE) && !pad_fav_spell_is(SP_MISSILE);
    remove("WORK/PADFAV.TXT");
    pad_fav_clear();
    ok = n > 0 && !strncmp(text, "RAVENLOFT PAD FAVOURITES 1\nitem 63 ", 35) && strstr(text, "\nspell 5 MAGIC MISSILE\n") && back && old;
    fk_out("  favourites file %s: %d bytes, after save_read %s, a file of lane 6.K %s", ok ? "as expected" : "UNEXPECTED", n, back ? "the saved set" : "NOT the saved set", old ? "its items, no spell" : "NOT as written");
    if (!ok) { failed_ps = 1; fk_out("  (the file: %.160s)", text); }
    return 0;
}

extern int fk_pd_end(void);
int fk_ps_end(void) { if (failed_ps) { fk_out("  a check of the fourth slice failed"); exit(0x70); } return fk_pd_end(); }
