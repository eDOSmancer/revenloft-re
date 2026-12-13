/* Helpers of the game pad's sixth slice (FIX_B1131; lane 6.P: docs/fixes.md B1131, docs/gamepad.md 9; tests/fixes.txt
   fx1131t), linked with tests/fake/pad/pad_fk.c into that relinked program only (native builds).  The engine's waits on the
   game's own screens (src/engine/input/events.c) against the original input: each case calls one of the game's screens
   directly (inside a script command, from the state fk_pd_save took on level 0) and drives it per poll of its waits -
     the pad case:  this file's reader of include/pf_pad.h (the waits read it at every poll: mouse_poll_buttons, sys_poll_quit)
                    serves the case's program of buttons, the waits' pad on (g_epad_off 0);
     its twin:      no pad (pf_pad_read 0); the waits' hook of mouse_poll_buttons (g_epad_buttons_hook, called at every poll)
                    is this file's mouse instead - per poll the pointer where a player's mouse would be (the driver's
                    position, the callback's and the pointer record's, as the mouse callback leaves them) and its buttons
                    as the poll returns them: a click is the button down for 3 polls, a drag the pointer moved while it is
                    down.
   The pad's events and the mouse's come at the same polls (the D-pad's steps are the mouse's idle polls), so that what the
   screen does with them is compared, not their timing.  When the screen returns, the outcome is recorded and compared with
   the twin's (fk_ps_case K: case K run; a twin compares with the case before it):
     wait      ui_msg_box_wait (a click to continue): A against the left click, B against the right one - the polls until it
               returned;
     menu      game_menu (the menu bar) with the pointer in its strip: the D-pad to Options (right seven times), A; on the
               options screen down to Floors, A (its check box), down four times to Distancing, A held and right three times
               (the slider dragged 24 columns), let go, B (the screen's right click), B (the bar's strip left) - against the
               mouse's click on Options, on the check box, the drag along the slider, the right click, the pointer moved off
               the strip: the options, the depth-shading limit, the screen and the menu request afterwards;
     confirm   ui_confirm_dialogue: A (the highlight starts on yes) against the click on yes, B against the click on no, the
               D-pad's left and A (no) against the click on no - the answer;
     dialogue  dialogue_start_encounter 0 (the person of tests/sdl/pad6.txt): at the answer menu the D-pad to answer K and A
               against the mouse's click on answer K; every page of speech A against the click; at the next answer menu B
               against the right click (the menu left, the script run to its end) - and B at the first menu against the
               right click: the party, the quest flags, the dialogue's state afterwards, the pages and menus seen.
   The overlay's setter records the items handed over (a frame on the screens with targets).  fk_ps_end: exit code 0x4d when
   every check held (pad_fk.c's verdict), 0x70 otherwise.  Every function returns 0. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "script.h"
#include "fixes.h"
#include "pf_pad.h"
#include "pf_overlay.h"
#include "engpad.h"
#include "c2state.h"
#include "records.h"
#include "codes.h"
extern int (*pf_pad_read)(struct pf_pad *pad);
extern int fk_pd_path(int m), fk_pd_end(void);
extern void ui_msg_box_wait(char *line1, char *line2), game_menu(void), dialogue_start_encounter(int encounter);
extern int ui_confirm_dialogue(char *msg);
extern void pf_mouse_set_pos(int row, int col);
extern short g_mouse_cb_row, g_mouse_cb_col;
extern unsigned char g_opt_floors, g_opt_distancing, g_view_fog_limit, g_ui_screen, g_party[0x920], g_quest_flags[32], g_monsters[2200];
extern short g_menu_request;
extern int g_dialogue_pc, g_dialogue_local_flags, g_dialogue_answer_count;
extern unsigned char g_dialogue_done, g_dialogue_abort;

static int failed_ps;
/* ------------------------------------------------------------------ the overlay recorder */
static int ovl_frames, ovl_max;
static void ovl_set(const struct pf_overlay_item *items, int n)
{
    int k, f = 0;
    for (k = 0; k < n && k < PF_OVERLAY_MAX; k++) if (items[k].kind == PF_OVL_FRAME) f++;
    ovl_frames += f > 0; if (n > ovl_max) ovl_max = n;
}
static void img_set(int slot, int w, int h, int key, const unsigned char *pixels) { (void)slot; (void)w; (void)h; (void)key; (void)pixels; }
void (*pf_overlay_set)(const struct pf_overlay_item *items, int n) = ovl_set;
void (*pf_overlay_image)(int slot, int w, int h, int key, const unsigned char *pixels) = img_set;

/* ------------------------------------------------------------------ the programs: per poll a pad state or a mouse state */
#define NE 64
struct ev { unsigned pad; int row, col, mb, n; };
static struct ev prog[NE]; static int nprog, cur, left, polls;
static int mouse_mode;                      /* 1: the twin's mouse */
static int ms_row = 0x80, ms_col = 0xa0;
static void add(unsigned pad, int row, int col, int mb, int n) { if (nprog < NE) { prog[nprog].pad = pad; prog[nprog].row = row; prog[nprog].col = col; prog[nprog].mb = mb; prog[nprog].n = n; nprog++; } }
static void start(void) { cur = 0; left = nprog ? prog[0].n : 0; polls = 0; }
/* the dialogue: the next events come from the screen open at the poll (a page: a click; the answer menu: the case's plan) */
static int dlg_k = -2, dlg_menus, dlg_pages, dlg_hold; static char dlg_trace[200];
static void dialogue_plan(void);
static const struct ev *now(void)
{
    static const struct ev idle = { 0, -1, -1, 0, 1 };
    polls++;
    if (dlg_k >= -1 && cur >= nprog && dlg_hold == 0) dialogue_plan();
    if (cur >= nprog) return &idle;
    while (cur < nprog && left <= 0) { cur++; if (cur < nprog) left = prog[cur].n; }
    if (cur >= nprog) return &idle;
    left--;
    return &prog[cur];
}
static int ps_reader(struct pf_pad *p)
{
    const struct ev *e = now();
    memset(p, 0, sizeof *p);
    p->present = 1; p->step_delay = PF_PAD_STEP_DELAY; p->step_repeat = PF_PAD_STEP_REPEAT;
    p->buttons = e->pad;
    return 1;
}
static int ms_hook(int polled)
{
    const struct ev *e = now();
    (void)polled;
    if (e->row >= 0) { ms_row = e->row; ms_col = e->col; }
    pf_mouse_set_pos(ms_row, ms_col); g_mouse_cb_row = (short)ms_row; g_mouse_cb_col = (short)ms_col;
    pnt->mouse.x = (short)ms_row; pnt->mouse.y = (short)ms_col;
    return e->mb;
}

/* the dialogue's plan, made at the polls where the program has run out: a page of speech waits - a click; the answer menu -
   the first time answer dlg_k (the D-pad dlg_k times and A; the mouse at the answer, its click), the second time B / the right
   click; dlg_k -1: B / the right click at the first menu */
#define ANSWER_ROW(k) (0xdd + (k) * 0x16 + 8)
static void dialogue_plan(void)
{
    int id, kind = epad_current(&id), k;
    nprog = 0;
    if (strlen(dlg_trace) < sizeof dlg_trace - 16) sprintf(dlg_trace + strlen(dlg_trace), "%d:%d/%d ", kind, g_dialogue_pc, polls);
    if (kind == EPAD_PLAIN) {               /* a page of speech */
        dlg_pages++;
        add(PF_PAD_A, 0x80, 0xa0, 1, 3); add(0, -1, -1, 0, 12);
    } else if (kind == EPAD_CLICKS && g_dialogue_answer_count > 0) {
        dlg_menus++;
        add(0, -1, -1, 0, 8);
        if (dlg_menus == 1 && dlg_k >= 0) {
            for (k = 0; k < dlg_k; k++) { add(PF_PAD_DOWN, -1, -1, 0, 3); add(0, -1, -1, 0, 3); }
            add(0, ANSWER_ROW(dlg_k), 0x80, 0, 4);
            add(PF_PAD_A, ANSWER_ROW(dlg_k), 0x80, 1, 3); add(0, -1, -1, 0, 12);
        } else { add(PF_PAD_B, -1, -1, 2, 3); add(0, -1, -1, 0, 12); }
    } else { add(0, -1, -1, 0, 1); }
    start();
}

/* ------------------------------------------------------------------ the cases */
struct out { int ret, polls, floors, dist, fog, screen, req, menus, pages, frames; unsigned long party, flags; int pc, done, abort, local; };
static struct out res[24];
static int opt_saved, opt_floors, opt_dist, opt_fog;
static void prepare(int twin)
{
    fk_pd_path(3);                          /* the saved state back (pad_fk.c) */
    if (!opt_saved) { opt_floors = g_opt_floors; opt_dist = 0x28; opt_fog = g_view_fog_limit; opt_saved = 1; }   /* distancing mid-way: the
                                               slider can move both ways */
    g_opt_floors = (unsigned char)opt_floors; g_opt_distancing = (unsigned char)opt_dist; g_view_fog_limit = (unsigned char)opt_fog;   /* the options
                                               too (not in the saved state) */
    g_epad_off = 0;                         /* the waits read the pad (fk_pd_save turned them off for the other fakes) */
    fk_auto_row = -1;                       /* no auto click: a wait the program does not end stalls the run */
    mouse_mode = twin;
    pf_pad_read = twin ? 0 : ps_reader;
    g_epad_buttons_hook = twin ? ms_hook : epad_mouse_buttons;
    ms_row = 0x80; ms_col = 0xa0; nprog = 0; dlg_trace[0] = 0; dlg_k = -2; dlg_menus = dlg_pages = 0; dlg_hold = 0; ovl_frames = ovl_max = 0;
}
static void finish(void)
{
    pf_pad_read = 0; g_epad_buttons_hook = epad_mouse_buttons;
}
/* the menu bar's and the options screen's program (both inputs) */
#define OPT_ROW(k) (0xf + (k) * 30 + 12)
static void menu_program(void)
{
    int k, d = g_opt_distancing;
    add(0, -1, -1, 0, 6);
    for (k = 0; k < 7; k++) { add(PF_PAD_RIGHT, -1, -1, 0, 3); add(0, -1, -1, 0, 3); }
    add(0, 0x20, 7 * 0x28 + 0x14, 0, 2);
    add(PF_PAD_A, 0x20, 7 * 0x28 + 0x14, 1, 3); add(0, -1, -1, 0, 20);      /* Options */
    add(PF_PAD_DOWN, -1, -1, 0, 3); add(0, -1, -1, 0, 3);
    add(0, OPT_ROW(1), 0x88, 0, 2);
    add(PF_PAD_A, OPT_ROW(1), 0x88, 1, 3); add(0, -1, -1, 0, 12);           /* Floors' check box */
    for (k = 0; k < 4; k++) { add(PF_PAD_DOWN, -1, -1, 0, 3); add(0, -1, -1, 0, 3); }
    add(0, OPT_ROW(5), 0x90 + d, 0, 2);
    add(PF_PAD_A, OPT_ROW(5), 0x90 + d, 1, 4);                               /* the slider's handle, held */
    for (k = 1; k <= 3; k++) { add(PF_PAD_A | PF_PAD_RIGHT, OPT_ROW(5), 0x90 + d + 8 * k, 1, 3); add(PF_PAD_A, -1, -1, 1, 3); }
    add(0, -1, -1, 0, 12);
    add(PF_PAD_B, -1, -1, 2, 3); add(0, -1, -1, 0, 20);                      /* the options left */
    add(PF_PAD_B, 0x80, 0xa0, 0, 3); add(0, -1, -1, 0, 20);                  /* the bar left */
}
static const char *const names[] = { "wait.a", "wait.a.ref", "wait.b", "wait.b.ref", "menu.options", "menu.options.ref",
    "confirm.yes", "confirm.yes.ref", "confirm.no", "confirm.no.ref", "confirm.left", "confirm.left.ref",
    "dialogue.answer0", "dialogue.answer0.ref", "dialogue.answer1", "dialogue.answer1.ref", "dialogue.b", "dialogue.b.ref" };
#define NCASES ((int)(sizeof names / sizeof names[0]))
static int same(const struct out *a, const struct out *b) { return a->ret == b->ret && a->floors == b->floors && a->dist == b->dist && a->fog == b->fog
    && a->screen == b->screen && a->req == b->req && a->menus == b->menus && a->pages == b->pages && a->party == b->party && a->flags == b->flags
    && a->pc == b->pc && a->done == b->done && a->abort == b->abort; }   /* (not the dialogue's local flags: the speaker's timer script
                                               cycles a bit through them at every poll - an animation, its last state the poll's) */
int fk_ps_case(int k)
{
    int twin = k & 1, ok = 1; struct out *o = &res[k]; char line1[] = "THE PAD", line2[] = "A OR B", ask[] = "YES OR NO?";
    if (k < 0 || k >= NCASES) return 0;
    prepare(twin);
    memset(o, 0, sizeof *o);
    switch (k / 2) {
    case 0: case 1:                         /* a click to continue */
        add(0, -1, -1, 0, 10); add(k < 2 ? PF_PAD_A : PF_PAD_B, -1, -1, k < 2 ? 1 : 2, 3); add(0, -1, -1, 0, 10);
        start(); ui_msg_box_wait(line1, line2); o->polls = polls;
        break;
    case 2:                                 /* the menu bar, the options */
        pnt->mouse.x = 0x20; pnt->mouse.y = 0x14; g_mouse_cb_row = 0x20; g_mouse_cb_col = 0x14; pf_mouse_set_pos(0x20, 0x14);   /* the
                                               pointer in the strip, as the top edge (or Start) leaves it */
        ms_row = 0x20; ms_col = 0x14;
        menu_program(); start(); game_menu();
        break;
    case 3: case 4: case 5:                 /* the confirmation: yes, no, left and A */
        add(0, -1, -1, 0, 8);
        if (k / 2 == 3) { add(0, 0xd4, 0xc8, 0, 2); add(PF_PAD_A, 0xd4, 0xc8, 1, 3); }
        else if (k / 2 == 4) { add(0, 0xd4, 0x78, 0, 2); add(PF_PAD_B, 0xd4, 0x78, 1, 3); }
        else { add(PF_PAD_LEFT, -1, -1, 0, 3); add(0, 0xd4, 0x78, 0, 3); add(PF_PAD_A, 0xd4, 0x78, 1, 3); }
        add(0, -1, -1, 0, 10);
        start(); o->ret = ui_confirm_dialogue(ask);
        break;
    default:                                /* the dialogue */
        memcpy(g_monsters, "\x00\x80\x04\x00\x00\x80\x06\x00\x00\x00\x00\x10\x7e\x00\x22\x00\x00\x00\x2c\x01", 20);
        dlg_k = k / 2 == 6 ? 0 : k / 2 == 7 ? 1 : -1;
        nprog = 0; start();
        dialogue_start_encounter(0);
        break;
    }
    finish();
    o->floors = g_opt_floors; o->dist = g_opt_distancing; o->fog = g_view_fog_limit; o->screen = g_ui_screen; o->req = g_menu_request;
    o->menus = dlg_menus; o->pages = dlg_pages; o->frames = ovl_frames;
    o->party = fk_crc(0, g_party, sizeof g_party); o->flags = fk_crc(0, g_quest_flags, sizeof g_quest_flags);
    o->pc = g_dialogue_pc; o->done = g_dialogue_done; o->abort = g_dialogue_abort; o->local = g_dialogue_local_flags;
    fk_out("  case %2d %-20s ret %d polls %d floors %d distancing %d fog %d screen %d request %d menus %d pages %d frames %d party %08lx flags %08lx pc %d done %d abort %d local %x",
           k, names[k], o->ret, o->polls, o->floors, o->dist, o->fog, o->screen, o->req, o->menus, o->pages, o->frames, o->party, o->flags, o->pc, o->done, o->abort, o->local);
    /* the hand-written expectations of the pad's cases */
    if (dlg_trace[0]) fk_out("    the dialogue's screens (kind:pc/poll): %s", dlg_trace);
    if (!twin) {
        switch (k / 2) {
        case 0: case 1: ok = o->polls > 13 && o->polls < 40; break;   /* ended by the press and its release */
        case 2: ok = o->floors == !opt_floors && o->dist == (opt_dist + 24 > 0x80 ? 0x80 : opt_dist + 24) && o->screen == 0 && o->req == 0 && o->frames > 0; break;
        case 3: ok = o->ret == 1 && o->frames > 0; break;
        case 4: case 5: ok = o->ret == 0; break;
        case 6: case 7: ok = o->menus == 2 && o->pages >= 1 && o->frames > 0; break;
        default: ok = o->menus == 1; break;
        }
        if (!ok) fk_out("  UNEXPECTED: case %d (%s)", k, names[k]);
    } else {
        ok = same(o, &res[k - 1]) && (k / 2 > 1 || o->polls == res[k - 1].polls);
        if (!ok) fk_out("  UNEQUAL: case %d (%s) against case %d", k, names[k], k - 1);
    }
    if (!ok) failed_ps = 1;
    return 0;
}
int fk_ps_end(void)
{
    fk_out("  options at the start: floors %d distancing %d fog %d", opt_floors, opt_dist, opt_fog);
    if (failed_ps) { fk_out("  a check of the sixth slice failed"); exit(0x70); }
    return fk_pd_end();
}
