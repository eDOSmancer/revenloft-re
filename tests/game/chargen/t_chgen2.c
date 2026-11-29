/* Class 3 unit test, CODE.1 (Watcom 9.5b): the glue of the character generator m10010 that reaches files, input and
   drawing, from the unmodified object build/CODE1/cc/M10010.OBJ.  Every callee outside the module is a driver-side fake
   (tests/unit/fchgen.c scripted: files, keys, mouse polls, allocator, text metrics; tests/unit/f_chgen.c generated:
   logging only) or a counting stub; the output of a case is the result, the changed state and the ordered log of the
   calls the function made, with their arguments (one CRC over the whole log, and its beginning).  Functions of the
   module that the target calls are real (same object): chargen_hit_test, chargen_setup_screen, chargen_deal_cards ..
   (see the covers: line for what is certified by this file).
   chargen_text_load  string k of the T file (offset table, u16 length, bytes XOR 0xdc)
   chargen_draw_card_label  a label on a card in 6 modes (0: words centred one below the other .. 5)
   chargen_wait_choice  wait for a click: card hit, OK button, keys + / - on the roll screen */
/* branch-review: chargen_wait_choice CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen2.txt
 *   loop#1  while (cursor_poll_buttons()): a button still down on entry waited out wait.step0.card0; exit wait.step0.card0
 *   loop#2  for (;;): no exit at a bound; left by the returns of if#3 wait.step6.key14e, if#4 wait.step6.key14a, if#5
 *           wait.step0.card0
 *   if#1    no click (!cursor_poll_buttons()): taken wait.step6.key14e; not taken (a click) wait.step0.card0
 *   if#2    step != CHARGEN_STEP_REVIEW: keeps waiting wait.step0.key14e; not taken (keys looked at) wait.step6.key14e
 *   if#3    key 0x14e (keypad +): returns 7 wait.step6.key14e; not taken wait.step6.key14a
 *   if#4    key 0x14a (keypad -): returns 9 wait.step6.key14a; not taken wait.step6.key14b
 *   if#5    hit >= 0: returned wait.step0.card0; not taken (the click on nothing at 1,1 goes on waiting) wait.step0.card0
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   4.V2: the two keypad peeks as engine events: `eng_next_event(&ev, ENG_EVENT_PEEK) && ev.code == 0x14e` (if#3)
 *           and `... == 0x14a` (if#4) for `eng_key_peek() == ...`: one operand more on each line, each decided -
 *           if#3: no key waiting wait.step6.card0 (the polls without a click); key 0x14e wait.step6.key14e; another
 *           key wait.step6.key14a; if#4: key 0x14a wait.step6.key14a; another key wait.step6.key14b.  The other
 *           branches (loop#1, loop#2, if#1, if#2, if#5) are those above with the same cases (reviewed after the
 *           change, on 2026-11-25: link/modular/transition-2a.txt)
 *   mutate-branches: 8 of 8 killed (CONFIG=modular, 4.V2's code: the 6 sites of the block above and the two added
 *           operands)
 *   4.G1: g_chargen_step now a member of the CODE.1 state object (include/c1state.h: cg->step); the code is the same
 *          but for the relocations (gate b with the state map), the branches are those above
 *   mutate-branches: 8 of 8 killed (CONFIG=modular, the code before 4.G1)
 */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* declarations shared with tests/unit/fchgen.c (the runner copies only t.h next to the sources: no header of its own) */
void flogv(const char *name, const char *kinds, ...);   /* append "name(args)"; kinds: i = int, p = pointer (printed P or 0) */
void flog_reset(void);
void flog_print(const char *label);          /* one line: label, call count, CRC of the whole log, the first 330 characters */
extern int flog_n;
extern unsigned long flog_crc;

struct fev { int ret, x, y, btn; };          /* one poll of the mouse: return value and the drawn position / buttons it leaves */
void fscript_poll(const struct fev *e, int n);   /* the scripted cursor_poll_buttons; running out of events ends the test */
void fscript_keys(const int *k, int n);          /* pf_key_peek / pf_key_wait; run out: 0 for 40 calls, then the test ends */
void fscript_file(const char *name, const unsigned char *img, unsigned n);   /* the one file pf_file_open_read finds */
extern unsigned char fout[4096]; extern unsigned fout_n;                     /* what pf_file_write received */
extern unsigned fticks;                                                       /* pf_ticks advances by 5 per call */
extern int ftext_w;                                                           /* width text_width returns per character */
/* branch-review: chargen_text_load CODE1 (4.V1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen2.txt
 *   loop#1  while (length): body text.k1 text.k2 text.k3 (each byte xor-ed); exit at the bound text.k0 (length 0: not entered) text.k1 text.k2 text.k3
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 *   4.G1: g_chargen_text_fd now a member of the CODE.1 state object (include/c1state.h: cg->text_fd); the code is the
 *          same but for the relocations (gate b with the state map), the branches are those above
 *   none:  (4.G1, the text as 4.V1 left it) straight-line code: one call of res_text_load
 *   mutate-branches: 0 of 0 killed (CONFIG=modular, the code before 4.G1)
 */
/* covers: chargen_text_load chargen_draw_card_label chargen_wait_choice */
extern void chargen_text_load(char *buf, int k);
extern void chargen_draw_card_label(int x, int y, int w, int col, char *s, int mode, unsigned char *tbl);
extern int chargen_wait_choice(void);
extern int g_chargen_text_fd; extern volatile int g_chargen_step;
extern int g_card_pos[];
extern int g_chargen_buttons;
extern short g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;
static int bad;

static void part_text(void)
{
    static unsigned char img[300]; int i, k; static const char *txt[] = { "", "A", "HELLO", "THE QUICK BROWN FOX JUMPS OVER THE LAZY DOG 0123" };
    static unsigned off = 0; char buf[64]; unsigned pos = 4 + 4 * 4;
    for (k = 0; k < 4; k++) {
        img[4 + k * 4] = (unsigned char)pos; img[5 + k * 4] = (unsigned char)(pos >> 8);
        img[pos] = (unsigned char)strlen(txt[k]); img[pos + 1] = 0;
        for (i = 0; i < (int)strlen(txt[k]); i++) img[pos + 2 + i] = (unsigned char)(txt[k][i] ^ 0xdc);
        pos += 2 + strlen(txt[k]);
    }
    for (k = 0; k < 4; k++) {
        g_chargen_text_fd = 9; fscript_file("T", img, sizeof img); memset(buf, 0x55, sizeof buf); flog_reset();
        chargen_text_load(buf, k);
        if (strcmp(buf, txt[k]) != 0) bad++;
        flog_print("text");
        t_line("text.k%d got=\"%s\" len=%d after=%02x", k, buf, (int)strlen(buf), (unsigned char)buf[strlen(buf) + 1]);
    }
    (void)off;
}

static void part_label(void)
{
    static unsigned char tbl[4]; static const char *s[] = { "", "OK", "NEW GAME NOW", "A B C D E", "ONE  TWO" };
    int mode, i;
    for (mode = -1; mode <= 6; mode++) for (i = 0; i < 5; i++) {
        char nm[40], buf[40];
        strcpy(buf, s[i]);
        flog_reset(); chargen_draw_card_label(10 + mode, 20, 120, 7 + i, buf, mode, tbl);
        sprintf(nm, "label.mode%d.s%d", mode, i); flog_print(nm);
        if (strcmp(buf, s[i]) != 0) bad++;     /* the caller's string must stay as it was (the function works on a copy) */
    }
}

static int clickx(int k) { return g_card_pos[2 * k] + 5; }
static int clicky(int k) { return g_card_pos[2 * k + 1] + 5; }
static void part_wait(void)
{
    int step, k, r; char nm[40];
    static const int steps[] = { 0, 3, 5, 6 };
    for (step = 0; step < 4; step++) {
        g_chargen_step = steps[step];
        for (k = 0; k < 9; k++) {
            struct fev ev[7]; int n = 0;
            ev[n].ret = 1; ev[n].x = 0; ev[n].y = 0; ev[n++].btn = 0;      /* button still down on entry: waited out */
            ev[n].ret = 0; ev[n].x = 0; ev[n].y = 0; ev[n++].btn = 0;
            ev[n].ret = 0; ev[n].x = 0; ev[n].y = 0; ev[n++].btn = 0;      /* no click: nothing */
            ev[n].ret = 1; ev[n].x = 1; ev[n].y = 1; ev[n++].btn = 2;      /* click on nothing: goes on waiting */
            ev[n].ret = 1; ev[n].x = clickx(k); ev[n].y = clicky(k); ev[n++].btn = 1 + (k & 1);
            ev[n].ret = 1; ev[n].x = 0x114; ev[n].y = 0x10c; ev[n++].btn = 1;   /* the back card ends the wait if the card did not */
            fscript_poll(ev, n); fscript_keys(0, 0); flog_reset(); g_chargen_buttons = -7;
            r = chargen_wait_choice();
            sprintf(nm, "wait.step%d.card%d", steps[step], k); t_line("%s -> %d buttons=%d", nm, r, g_chargen_buttons);
        }
    }
    /* the OK button, the accept card of steps 3 and 5 */
    for (step = 0; step < 4; step++) {
        struct fev ev[3]; g_chargen_step = steps[step];
        ev[0].ret = 0; ev[1].ret = 1; ev[1].x = 0x114; ev[1].y = 0x10c; ev[1].btn = 1;
        fscript_poll(ev, 2); r = chargen_wait_choice(); t_line("wait.step%d.ok_corner -> %d", steps[step], r);
        ev[0].ret = 0; ev[1].ret = 1; ev[1].x = 0x18d; ev[1].y = 0x13b; ev[1].btn = 1;
        fscript_poll(ev, 2); r = chargen_wait_choice(); t_line("wait.step%d.ok_far_corner -> %d", steps[step], r);
        ev[1].x = 0x18e; ev[1].y = 0x13b; ev[2].ret = 1; ev[2].x = 0x114; ev[2].y = 0x10c; ev[2].btn = 1; ev[0].ret = 0;
        fscript_poll(ev, 3); r = chargen_wait_choice(); t_line("wait.step%d.ok_just_outside -> %d", steps[step], r);
        { int ax = g_card_pos[2 * 4 + 0] , ay = g_card_pos[2 * 4 + 1]; (void)ax; (void)ay; }
    }
    /* roll screen keys: + (0x14e) gives 7, - (0x14a) gives 9, any other key waits on; only on step 6 */
    { static const int kk[] = { 0x14e, 0x14a, 0x14b };
      for (k = 0; k < 3; k++) for (step = 0; step < 4; step++) {
        struct fev ev[5]; g_chargen_step = steps[step];
        ev[0].ret = 0; ev[1].ret = 0; ev[2].ret = 0; ev[3].ret = 1; ev[3].x = 0x114; ev[3].y = 0x10c; ev[3].btn = 1;
        fscript_poll(ev, 4); fscript_keys(kk + k, 1); r = chargen_wait_choice(); t_line("wait.step%d.key%x -> %d", steps[step], kk[k], r); } }
}

int main(void)
{
    t_stub_counting = 1;
    part_text(); part_label(); part_wait();
    t_line("stubs reached:"); t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
