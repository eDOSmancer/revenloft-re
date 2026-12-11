/* Class 3 unit test, CODE.1 (Watcom 9.5b): the creation steps of the character generator (m10010): member selection,
   review, sex, race, class (multi-class loop), alignment, portrait (hover and page turn), keep / delete, name entry and
   the card slide.  The unmodified object build/CODE1/cc/M10010.OBJ; the mouse is a script of polls (tests/unit/fchgen.c:
   per wait_choice one poll that releases, then a click; hover polls for the portrait screen), keys are scripted, all
   drawing / cursor / file / allocator callees log their arguments.  Every script ends with a run of "back" clicks so
   that a loop the sequence did not leave still ends.  Per case: the ordered call log (count, CRC, beginning) and the
   changed state (step, slot, the character record, made flags); "nothing else changed" is checked on the module's data.
   Functions of the module that the targets call are real (chargen_wait_choice, setup_screen, pick_card_anim,
   chargen_allowed_classes / alignments, chargen_order_classes, ...). */
/* branch-review: chargen_step_select_member CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen5.txt
 *   if#1    member 0 made select.s1.made1 (not: select.s0.made0) && member 1 made (not: select.s1.made1): caption 1
 *           select.s3.made3; caption 2 select.s0.made0
 *   loop#1  do .. while (!done): again after a review select.s3.made3, after a card that is no member select.s8.made0;
 *           left select.s0.made0
 *   if#2    choice > 0: a card select.s0.made0; back (slot -1) select.s2.made2
 *   if#3    choice >= 3 (not: select.s7.made3, card 1) && choice <= 4 (not: select.s8.made0, card 5): a member card
 *           select.s0.made0; ignored select.s7.made3 select.s8.made0
 *   if#4    the member is made: reviewed select.s3.made3; started (step + 1, run-time words cleared) select.s0.made0
 *   if#5    g_member_card_0 set: freed select.s0.made0; unreached: not set - chargen_build_member_cards made both cards
 *           at the start (and again after each review)
 *   if#6    g_member_card_1 set: freed select.s0.made0; unreached: not set - as if#5
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 *   cases added: select.s8.made0 (4.S14)
 *   4.G1: g_chargen_party, g_chargen_slot, g_chargen_step now members of the CODE.1 state object (include/c1state.h:
 *          cg->party, cg->slot, cg->step); the code differs in one place: when a slot is started, the increment of
 *          the step (one instruction now) is stored before the two hand cooldowns instead of after them - plain stores
 *          to different members with no call between (select.s0.made0 shows the state after them); the branches are
 *          those above
 *   mutate-branches: 9 of 9 killed (CONFIG=modular, the code before 4.G1)
 */
/* branch-review: chargen_step_portrait CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen5.txt
 *   loop#1  while (!state): again after a page turn face.s2.slot0; left after a pick face.s0.slot0 or back face.s1.slot1
 *   if#1    not the first page: old sprites kept face.s2.slot0; first face.s0.slot0
 *   loop#2  k < 6 (old sprites): exit at the bound face.s2.slot0; no early exit
 *   loop#3  k < 6 (the six portraits): exit at the bound face.s0.slot0; no early exit
 *   if#2    other member of the same sex face.s0.slot0 (not: face.x1.slot1) && made face.s2.slot0 (not: face.s0.slot0) &&
 *           uses this portrait (not: face.s2.slot0, the other five): blanked face.s2.slot0; offered face.s0.slot0
 *   if#3    page + k == 17: blanked face.x0.slot0 (third page); not taken face.s0.slot0
 *   if#4    first: set-up screen face.s0.slot0; flip face.s2.slot0
 *   loop#4  while (cursor_poll_buttons()): a button still down face.x0.slot0; exit face.s0.slot0
 *   loop#5  for (;;): no exit at a bound; left by the break of if#13 face.s0.slot0
 *   loop#6  while (!cursor_poll_buttons()) (hover): runs face.s0.slot0; ends with the click face.s0.slot0
 *   if#5    prev == hit (no change): taken face.s0.slot0; not taken face.s0.slot0 (a new card under the cursor)
 *   if#6    prev > 0 face.s0.slot0 (not: the first hover) && prev != accept (not: face.x0.slot0) && offered (not:
 *           face.s2.slot0): the left portrait greyed face.s0.slot0; not face.x0.slot0
 *   if#7    hit > 0 face.s0.slot0 (not: face.s0.slot0 over nothing) && hit != accept (not: face.x0.slot0) && offered (not:
 *           face.s2.slot0): the portrait in colour face.s0.slot0; not face.x0.slot0
 *   if#8    hit < 0 (a click on nothing): continued face.x0.slot0; not taken face.s0.slot0
 *   if#9    hit != 0 face.s0.slot0 (not: face.s1.slot1) && hit != accept (not: face.s2.slot0): a portrait card
 *           face.s0.slot0; not face.s1.slot1 face.s2.slot0
 *   if#10   offered: picked face.s0.slot0; a blank card face.s3.slot1 face.x0.slot0
 *   if#11   else hit == accept: page turned face.s2.slot0; not taken face.s1.slot1
 *   if#12   else hit == 0: back face.s1.slot1; unreached: not taken - hit is 0 here (>= 0, not a portrait, not accept)
 *   if#13   state set: leave the poll loop face.s0.slot0; stay face.s3.slot1 (a blank card)
 *   mutate-branches: 26 of 26 killed (CONFIG=reference)
 *   cases added: face.x0.slot0 face.x1.slot1 (4.S14)
 *   4.G1: g_face_res_base, g_chargen_party, g_grey_tables, g_chargen_slot, g_chargen_step, g_card_state now members of
 *          the CODE.1 state object (include/c1state.h: cg->face_res_base, cg->party, cg->grey_tables, cg->slot,
 *          cg->step, cg->card_state); the code is the same but for the relocations (gate b with the state map), the
 *          branches are those above
 *   mutate-branches: 26 of 26 killed (CONFIG=modular, the code before 4.G1)
 */
/* branch-review: chargen_edit_name CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen5.txt
 *   loop#1  while (key != 0xd): another key name.s0.keys4; Enter ends name.s4.keys1
 *   if#1    a key waiting (goto got): taken name.s0.keys4; not taken (polls without a key) name.s7.keys8
 *   if#2    blink deadline not reached (goto poll): taken name.s7.keys8; not taken (blink) name.s7.keys8
 *   if#3    blink_on: cursor drawn name.s7.keys8 (second blink); cleared name.s7.keys8 (first blink)
 *   if#4    Backspace: taken name.s1.keys8; not taken name.s0.keys4
 *   if#5    length: a character deleted name.s1.keys8; nothing to delete name.s5.keys10
 *   if#6    an allowed key: 'A'..'Z' name.s0.keys4 ('z' and '#' rejected name.s1.keys8), ' ' name.s1.keys8, '0'..'9'
 *           name.s1.keys8 && length < max (not: name.s3.keys17): taken name.s0.keys4; not taken name.s1.keys8
 *   if#7    it fits the field: stored name.s0.keys4; too wide name.s6.keys10
 *   mutate-branches: 13 of 13 killed (CONFIG=reference)
 *   cases added: name.s6.keys10 name.s7.keys8 (4.S14)
 *   4.G1: g_chargen_party, g_chargen_slot now members of the CODE.1 state object (include/c1state.h: cg->party,
 *          cg->slot); the code is the same but for the relocations (gate b with the state map), the branches are those
 *          above
 *   loop#2 (4.G1, the text as 4.S14 / 4.V2 left it) while (!eng_next_event(.., PEEK)): polls without a key
 *          name.s7.keys8; a key waiting name.s0.keys4 (the loop of the block 4.V2 below)
 *   mutate-branches: 13 of 13 killed (CONFIG=modular, the code before 4.G1)
 */
/* branch-review: chargen_review_member CODE1 (4.G1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen5.txt
 *   loop#1  do .. while (!done): again after the back card, which is no button select.s7.made3 (the review reached from
 *           the member selection); left at the first button review.s0.pick3 review.s2.pick4
 *   case#1  case 4 (the member deleted; falls through into case 3): review.s2.pick4 review.s3.pick4
 *   case#2  case 3 (kept): review.s0.pick3 review.s1.pick3; neither label: select.s7.made3
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: chargen_step_sex CODE1 (4.G1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen5.txt
 *   loop#1  do .. while (!done): again after a card that is no sex card sex.s2.first1 sex.s5.first5; left sex.s0.first3
 *   if#1    choice > 0: a card sex.s0.first3; back (step - 1) sex.s4.first0
 *   if#2    choice >= 3 (not: sex.s2.first1, card 1) && choice <= 4 (not: sex.s5.first5, card 5): the sex stored, step + 1
 *           sex.s0.first3 sex.s1.first4; ignored sex.s2.first1 sex.s5.first5
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   cases added: sex.s5.first5 (4.G1)
 */
/* branch-review: chargen_step_race CODE1 (4.G1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen5.txt
 *   loop#1  do .. while (!done): left after the first choice race.s0.pick0 race.s1.pick1; unreached: again - both arms of
 *           if#1 set done
 *   if#1    choice (a race card): the race stored, step + 1 race.s1.pick1; back (step - 1) race.s0.pick0
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 */
/* branch-review: chargen_slide_card CODE1 (4.G1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen5.txt
 *   loop#1  k <= 8 (nine steps): exit at the bound slide.s0.card0; no early exit
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: chargen_step_class CODE1 (4.G1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen5.txt
 *   loop#1  i < 3 (the classes cleared): exit at the bound class.s0.race0 class.x1.race0 (the classes of an earlier
 *           pass); no early exit
 *   loop#2  slot < 3 (false: class.s7.race1, three slots) && result != -1 (false: class.s5.race5, back at the first slot)
 *           && !pick_state (false: class.s2.race2, accepted): the next slot class.s2.race2; early exit (break, if#1)
 *           class.s0.race0
 *   if#1    no class allowed in the slot: break class.s0.race0 (a human has no second class); not taken class.s0.race0
 *           (slot 0)
 *   loop#3  m < 6 (the class cards): exit at the bound class.s0.race0; no early exit
 *   if#2    allowed: the class icon class.s1.race1; a blank card class.s1.race1
 *   if#3    screen_shown (a later slot): the cards flipped class.s2.race2; the screen set up class.s0.race0
 *   if#4    slot (the picked card slides to the sheet): taken class.s2.race2; not taken class.s16.race4 (slot 0 again
 *           after back at a later slot)
 *   loop#4  j < 6: exit at the bound class.s2.race2; no early exit
 *   if#5    class_sprite[j] != CARD_BLANK: taken class.s2.race2; not taken class.s2.race2
 *   if#6    !slot: old = next class.s16.race4; both the new sprite class.s2.race2
 *   loop#5  while (cursor_poll_buttons()): a button still down class.x0.race1; exit class.s0.race0
 *   loop#6  do .. while (!pick_state): again after a blank card class.s1.race1; left class.s0.race0
 *   if#7    choice (false: class.s5.race5, back) && choice != HIT_ACCEPT (false: class.s2.race2): a class card
 *           class.s0.race0; not class.s5.race5 class.s2.race2
 *   if#8    class_sprite[choice - 1] != CARD_BLANK: the class picked class.s0.race0; a blank card class.s1.race1
 *   if#9    choice == HIT_ACCEPT (false: class.s5.race5) && slot (false: class.x0.race1, accept at slot 0): accepted
 *           class.s2.race2; not class.s5.race5 class.x0.race1
 *   if#10   choice == 0 (back): taken class.s5.race5; not taken (accept at slot 0: the loop asks again) class.x0.race1
 *   if#11   slot (back at a later slot: the picks cleared, start over): taken class.s16.race4; not taken (leave, result
 *           -1) class.s5.race5
 *   loop#7  i < 3 (the picks cleared after back at a later slot): exit at the bound class.s16.race4; no early exit
 *   if#12   choice (false: class.s5.race5) && choice != HIT_ACCEPT (false: class.s2.race2): the pick animation of the card
 *           class.s0.race0; without a card class.s5.race5 class.s2.race2
 *   if#13   result == 1: the classes ordered class.s0.race0; not class.s5.race5
 *   mutate-branches: 25 of 25 killed (CONFIG=reference)
 *   cases added: class.x0.race1 class.x1.race0 (4.G1)
 */
/* branch-review: chargen_step_alignment CODE1 (4.G1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen5.txt
 *   loop#1  i < 6 (the alignment cards): exit at the bound align.s0.cls0; no early exit
 *   if#1    allowed: the alignment icon align.s0.cls0; a blank card align.s1.cls1 (a paladin: lawful good only)
 *   loop#2  do .. while (!done): again after a blank card align.s1.cls1; left align.s0.cls0
 *   if#2    choice: a card align.s0.cls0; back (step - 1) align.s1.cls1
 *   if#3    sprite[choice - 1] != CARD_BLANK: the alignment stored, step + 1 align.s0.cls0; a blank card align.s1.cls1
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 */
/* branch-review: chargen_enter_name CODE1 (4.G1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen5.txt
 *   if#1    g_card_sprite_name set (the old sprite freed): taken entername.s1.0; not taken entername.s0.0
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: chargen_keep_or_delete CODE1 (4.G1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen5.txt
 *   loop#1  do .. while (!done): again after a card that is no button keep.s2.slot0; left keep.s0.slot0
 *   case#1  case 3 (kept: the name asked, made, status cleared): keep.s0.slot0 keep.s2.slot0
 *   case#2  case 4 (deleted: not made, MEMBER_GONE): keep.s1.slot1 keep.s3.slot1; neither label: keep.s2.slot0
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   4.A1c: on no list until now (lane 4.G1's change left the code that of tag phase3: gate b4).  The made flags are a
 *           member of g_chargen (cg->made[cg->slot], include/c1state.h; the original image names the two bytes
 *           g_chargen_made, g_chargen_made_1): the store into the state object makes the compiler read cg->slot again
 *           behind it (case 4, case 3); loop#1, case#1, case#2 above with the same cases - keep.s1.slot1 /
 *           keep.s3.slot1 show the flag and the status of the deleted member, keep.s0.slot0 the kept one
 */
/* branch-review: chargen_edit_name CODE1 (4.V2)
 *   source: src/game/chargen/chargen.c as lane 4.S14 left it (the gotos of tag phase3 written as two loops: the
 *           block above has one loop line) and as 4.V2 changed it; case ids of tests/expected/code1/chgen5.txt;
 *           reviewed after the change, on 2026-11-25 (link/modular/transition-2a.txt)
 *   loop#1  while (key != 0xd): another key name.s0.keys4; Enter ends name.s4.keys1
 *   loop#2  while (!eng_next_event(&ev, ENG_EVENT_PEEK)) - 4.V2: the peek as an engine event, the same condition as
 *           !eng_key_peek() (the event is a key when the code is not 0; no operand added): polls without a key
 *           name.s7.keys8; a key waiting ends it name.s0.keys4 (the block above: if#1)
 *   if#1    blink_deadline >= clock_ticks() (continue): taken name.s7.keys8; not taken (blink) name.s7.keys8
 *   if#2    blink_on: cursor drawn name.s7.keys8 (second blink); cleared name.s7.keys8 (first blink)
 *   if#3    key == 8 (Backspace; 4.V2: key = ev.code of a wait event, the code eng_key_get returned): taken
 *           name.s1.keys8; not taken name.s0.keys4
 *   if#4    length: a character deleted name.s1.keys8; nothing to delete name.s5.keys10
 *   if#5    an allowed key: 'A'..'Z' name.s0.keys4 ('z' and '#' rejected name.s1.keys8), ' ' name.s1.keys8, '0'..'9'
 *           name.s1.keys8 && length < max_chars (not: name.s3.keys17): taken name.s0.keys4; not taken name.s1.keys8
 *   if#6    it fits the field: stored name.s0.keys4; too wide name.s6.keys10
 *   mutate-branches: 13 of 13 killed (CONFIG=modular, 4.V2's code)
 *   4.V5: the five fills (the cursor, both blink states, the field cleared after a Backspace and before the name is
 *          drawn) through the engine's gfx_rect_fill (include/engdraw.h) instead of the pass-through gfx_fill_rect;
 *          the same platform call (pf_video_fill_rect, logged: name.s0.keys4 name.s1.keys8 name.s7.keys8); the text as
 *          4.G1 left it (cg->party, cg->slot), the branches are those above
 *   mutate-branches: 13 of 13 killed (CONFIG=modular, the code before 4.V5)
 */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
void flogv(const char *name, const char *kinds, ...);
void flog_reset(void);
void flog_print(const char *label);
extern int flog_n; extern unsigned long flog_crc;
struct fev { int ret, x, y, btn; };
void fscript_poll(const struct fev *e, int n);
void fscript_keys(const int *k, int n);
void fscript_file(const char *name, const unsigned char *img, unsigned n);
void fset_res(int w, int h); void fpool_reset(void);
/* covers: chargen_step_select_member chargen_review_member chargen_step_sex chargen_step_race chargen_step_class chargen_step_alignment chargen_step_portrait chargen_keep_or_delete chargen_enter_name chargen_edit_name chargen_slide_card */
extern void chargen_step_select_member(void), chargen_review_member(void), chargen_step_sex(void), chargen_step_race(void), chargen_step_class(void);
extern void chargen_step_alignment(void), chargen_step_portrait(void), chargen_keep_or_delete(void), chargen_enter_name(void);
extern void chargen_edit_name(int x, int max);
extern void chargen_slide_card(int btn, int tx, int ty);
extern int g_chargen_text_fd; extern volatile int g_chargen_step; extern int g_chargen_slot;
extern struct party_member g_chargen_party[4]; extern unsigned char g_chargen_made[], g_chargen_made_1;
extern int g_face_res_base; extern int g_card_state[];
extern unsigned char g_draw_page; extern char g_chargen_text_buf[];
extern P32T(void) g_member_card_0; extern P32T(void) g_member_card_1; extern P32T(void) g_card_sprite_name;
extern int g_card_pos[]; extern int g_chargen_buttons; extern int g_stat_selected; extern unsigned char g_text_colour_map_hi[];
extern char g_chargen_msg[];
static int bad;
static unsigned char timg[1000];
static unsigned char *lo, *hi, *dlo, *dhi;
static struct fev evb[600]; static int nev;
static int keyb[40]; static int nkeys;

static void mk_text(void)
{
    int k, pos = 4 + 4 * 64; char s[12];
    for (k = 0; k < 64; k++) {
        int i, n; timg[4 + 4 * k] = (unsigned char)pos; timg[5 + 4 * k] = (unsigned char)(pos >> 8);
        sprintf(s, k & 1 ? "T%d X" : "T%d", k); n = (int)strlen(s); timg[pos] = (unsigned char)n; timg[pos + 1] = 0;
        for (i = 0; i < n; i++) timg[pos + 2 + i] = (unsigned char)(s[i] ^ 0xdc);
        pos += 2 + n;
    }
}
static t_span ex[12]; static int nex_b, nex_d;
static void spans(void)
{
    int n = 0;
    ex[n].p = &g_draw_page; ex[n++].n = 4;
    ex[n].p = g_chargen_text_buf; ex[n++].n = 1024;
    ex[n].p = g_text_colour_map_hi; ex[n++].n = 248;
    ex[n].p = g_chargen_party; ex[n++].n = sizeof g_chargen_party;
    nex_b = n;
    ex[n].p = g_card_state; ex[n++].n = 12 * 8;
    ex[n].p = &g_member_card_0; ex[n++].n = 8;
    ex[n].p = &g_chargen_text_fd; ex[n++].n = 4;
    ex[n].p = &g_card_sprite_name; ex[n++].n = 4;
    ex[n].p = &g_chargen_slot; ex[n++].n = 4;
    ex[n].p = &g_chargen_buttons; ex[n++].n = 4;
    ex[n].p = g_chargen_made; ex[n++].n = 2;
    ex[n].p = (void *)&g_chargen_step; ex[n++].n = 4;
    nex_d = n - nex_b;
}
static unsigned long snap(void) { return t_crc_except(lo, hi, ex, nex_b) ^ t_crc_except(dlo, dhi, ex + nex_b, nex_d); }
/* the script */
static void e_wait(void)     /* two polls with the button up: the explicit "while (cursor_poll_buttons());" of some steps and the one of chargen_wait_choice; the second is harmless where only one is read */
{ int i; for (i = 0; i < 2; i++) { evb[nev].ret = 0; evb[nev].x = 0; evb[nev].y = 0; evb[nev++].btn = 0; } }
static void e_click(int x, int y, int b) { evb[nev].ret = 1; evb[nev].x = x; evb[nev].y = y; evb[nev++].btn = b; }
static void e_hover(int x, int y) { evb[nev].ret = 0; evb[nev].x = x; evb[nev].y = y; evb[nev++].btn = 0; }
static void e_choice(int r)      /* r: 0 back, 1..9 card, 0xff the accept card */
{
    e_wait();
    if (r == 0) e_click(0x114, 0x10c, 1);
    else if (r == 0xff) e_click(g_card_pos[26] + 5, g_card_pos[9] + 5, 1);
    else e_click(g_card_pos[2 * (r - 1)] + 5, g_card_pos[2 * (r - 1) + 1] + 5, 1 + (r & 1));
}
static void e_pad(void) { int i; for (i = 0; i < 4; i++) e_choice(0); }
static void e_pad2(void) { int i; for (i = 0; i < 3; i++) { e_choice(0); e_choice(3); } e_choice(0); }   /* ends the review (3) and then the selection (0) from whatever state */
static void play(void) { fscript_poll(evb, nev); fscript_keys(keyb, nkeys); }
static void fixture(int step, int slot, int seed)
{
    int i; struct party_member *p = &g_chargen_party[slot];
    t_seed(seed); g_chargen_step = step; g_chargen_slot = slot; *(int *)&g_draw_page = seed & 1;
    memset(g_chargen_party, 0, sizeof g_chargen_party);
    for (i = 0; i < 4; i++) { sprintf(g_chargen_party[i].name, "HERO%d", i); g_chargen_party[i].face = (unsigned char)t_rand_n(23); g_chargen_party[i].sex = (unsigned char)(t_rand_n(2)); g_chargen_party[i].cls[0] = g_chargen_party[i].cls[1] = g_chargen_party[i].cls[2] = -1; }
    p->race = (unsigned char)t_rand_n(6); p->alignment = (unsigned char)t_rand_n(9);
    g_chargen_made[0] = 0; g_chargen_made[1] = 0; g_chargen_made_1 = 0;
    g_face_res_base = 0x60; memset(g_card_state, 0, 12 * 8);
    { int k; for (k = 0; k < 9; k++) { g_card_state[2 * k] = 0x15; g_card_state[2 * k + 1] = -1; } }
    g_stat_selected = -1; P32_SET(g_member_card_0, 0); P32_SET(g_member_card_1, 0); P32_SET(g_card_sprite_name, 0);
    g_chargen_text_fd = 9; fscript_file("T", timg, sizeof timg); fset_res(0x30, 5); fpool_reset();
    nev = 0; nkeys = 0;
}
static void report(const char *nm, unsigned long before)
{
    unsigned long after = snap(); char b[500]; struct party_member *p = &g_chargen_party[g_chargen_slot & 3];
    flog_print(nm);
    sprintf(b, "  state step=%d slot=%d page=%d made=%d,%d,%d rec(race=%d sex=%d cls=%d,%d,%d al=%d face=%d st=%04x name=\"%.15s\") all=%08lx cards=%08lx msg=\"%s\" mc=%d,%d nm=%d rest=%s",
            g_chargen_step, g_chargen_slot, *(int *)&g_draw_page, g_chargen_made[0], g_chargen_made[1], g_chargen_made_1, p->race, p->sex, p->cls[0], p->cls[1], p->cls[2],
            p->alignment, p->face, p->status, p->name, t_crc(0, g_chargen_party, sizeof g_chargen_party), t_crc(0, g_card_state, 12 * 8), g_chargen_msg, P32_GET(g_member_card_0) != 0, P32_GET(g_member_card_1) != 0,
            P32_GET(g_card_sprite_name) != 0, after == before ? "same" : "CHANGED");
    t_line("%s", b); if (after != before) bad++;
}
#define RUN(call, fmt, a, b) do { sprintf(nm, fmt, a, b); play(); before = snap(); flog_reset(); call; report(nm, before); } while (0)

int main(void)
{
    int seed, i, j; unsigned long before; char nm[60];
    t_stub_counting = 1; mk_text();
    t_check("region", t_region("m10010.bss", &lo, &hi) && t_region("m10010.data", &dlo, &dhi), 1);
    spans();
    /* member selection: which slots are made, pick 1 / 2, back */
    for (seed = 0; seed < 9; seed++) {
        static const int pick[9][3] = { {3,-1,-1}, {4,-1,-1}, {0,-1,-1}, {3,4,-1}, {4,3,-1}, {3,3,-1}, {4,4,-1}, {1,3,-1}, {5,3,-1} };   /* s8: card 5 is no member (4.S14) */
        fixture(0, 0, seed); g_chargen_made[0] = (unsigned char)(seed & 1); g_chargen_made[1] = (unsigned char)((seed >> 1) & 1); g_chargen_made_1 = g_chargen_made[1];
        if (seed == 4) { g_chargen_made[0] = 1; g_chargen_made[1] = 1; g_chargen_made_1 = 1; }
        for (i = 0; i < 3 && pick[seed][i] >= 0; i++) e_choice(pick[seed][i]);
        if (seed == 3) { e_choice(3); e_choice(4); }       /* a made slot opens the review: keep (3), then pick again */
        e_pad2(); RUN(chargen_step_select_member(), "select.s%d.made%d", seed, g_chargen_made[0] + 2 * g_chargen_made[1]);
    }
    /* review: yes (4: the slot is cleared) / no (3) */
    for (seed = 0; seed < 4; seed++) {
        fixture(5, seed & 1, seed); g_chargen_made[seed & 1] = 1; e_choice(seed & 2 ? 4 : 3); e_choice(1); e_pad2();
        RUN(chargen_review_member(), "review.s%d.pick%d", seed, seed & 2 ? 4 : 3);
    }
    /* sex: either card, a card that does nothing first, back */
    for (seed = 0; seed < 6; seed++) {       /* s5: card 5 is no sex card (4.G1) */
        static const int c[6][2] = { {3,-1}, {4,-1}, {1,3}, {2,4}, {0,-1}, {5,3} };
        fixture(0, seed & 1, seed); e_choice(c[seed][0]); if (c[seed][1] >= 0) e_choice(c[seed][1]); e_pad(); RUN(chargen_step_sex(), "sex.s%d.first%d", seed, c[seed][0]);
    }
    /* race: the six cards and back */
    for (seed = 0; seed < 7; seed++) { fixture(1, seed & 1, seed); e_choice(seed); e_pad(); RUN(chargen_step_race(), "race.s%d.pick%d", seed, seed); }
    /* class: single classes, two and three class combinations, accept, step back, per race */
    for (seed = 0; seed < 30; seed++) {
        static const int seq[10][4] = { {1,0xff,-1,-1}, {2,-1,-1,-1}, {1,2,0xff,-1}, {1,2,3,0xff}, {3,2,-1,-1}, {0,-1,-1,-1}, {1,0,2,-1}, {5,6,0xff,-1}, {4,1,2,-1}, {6,5,4,3} };
        int race = seed % 6;
        fixture(3, 0, seed); g_chargen_party[0].race = (unsigned char)race; g_chargen_party[0].cls[0] = 3; /* overwritten by the step */
        for (i = 0; i < 4 && seq[seed % 10][i] >= 0; i++) e_choice(seq[seed % 10][i]);
        e_pad(); RUN(chargen_step_class(), "class.s%d.race%d", seed, race);
    }
    /* class, more (4.G1): the accept card at the first slot (ignored: the loop asks again), then fighter, a button still
       down when the cards of the second slot are shown, mage, and accept at the third slot (a half-elf) */
    fixture(3, 0, 30); g_chargen_party[0].race = 1; g_chargen_party[0].cls[0] = 3;
    e_choice(0xff); e_choice(1); e_click(1, 1, 1); e_choice(5); e_choice(0xff);
    e_pad(); RUN(chargen_step_class(), "class.x%d.race%d", 0, 1);
    /* class, more (4.G1): classes left in the record from an earlier pass (the step clears all three first), a human
       picks one class */
    fixture(3, 0, 31); g_chargen_party[0].race = 0; g_chargen_party[0].cls[0] = 3; g_chargen_party[0].cls[1] = 4; g_chargen_party[0].cls[2] = 5;
    e_choice(1); e_pad(); RUN(chargen_step_class(), "class.x%d.race%d", 1, 0);
    /* alignment: allowed set depends on the classes: single class, thief, ranger, paladin-like and multiples */
    for (seed = 0; seed < 14; seed++) {
        static const int cl[7][3] = { {0,-1,-1}, {1,-1,-1}, {2,-1,-1}, {3,-1,-1}, {4,-1,-1}, {5,-1,-1}, {0,3,-1} };
        fixture(4, seed & 1, seed); for (i = 0; i < 3; i++) g_chargen_party[seed & 1].cls[i] = (signed char)cl[seed % 7][i]; if (seed == 6) g_chargen_party[0].cls[2] = 5;
        for (i = 0; i < 3; i++) e_choice(seed % 3 == 0 ? 1 + i : 6 - i * 2);   /* the first pick may be a greyed card: the loop asks again */
        e_pad(); RUN(chargen_step_alignment(), "align.s%d.cls%d", seed, cl[seed % 7][0]);
    }
    /* portrait: hover over cards, click a card, turn the page, the other member's face is greyed, back */
    for (seed = 0; seed < 8; seed++) {
        fixture(5, seed & 1, seed); g_chargen_party[seed & 1].sex = (unsigned char)((seed >> 1) & 1);
        g_chargen_made[(seed & 1) ^ 1] = (unsigned char)((seed >> 1) & 1); g_chargen_party[(seed & 1) ^ 1].sex = g_chargen_party[seed & 1].sex; g_chargen_party[(seed & 1) ^ 1].face = (unsigned char)(seed & 7);
        e_wait();
        for (i = 1; i <= 6; i++) e_hover(g_card_pos[2 * (i - 1)] + 3, g_card_pos[2 * (i - 1) + 1] + 3);
        e_hover(1, 1); e_hover(0x114 + 1, 0x10c + 1);
        if (seed % 4 == 1) { e_click(0x114, 0x10c, 1); }
        else if (seed % 4 == 2) { e_click(g_card_pos[26] + 5, g_card_pos[9] + 5, 1); e_wait(); e_hover(g_card_pos[0] + 2, g_card_pos[1] + 2); e_click(g_card_pos[0] + 2, g_card_pos[1] + 2, 1); }
        else { e_click(g_card_pos[2 * (seed & 1 ? 3 : 0)] + 5, g_card_pos[2 * (seed & 1 ? 3 : 0) + 1] + 5, 1); }
        e_pad(); RUN(chargen_step_portrait(), "face.s%d.slot%d", seed, seed & 1);
    }
    /* portrait, more (4.S14): a button still down on entry, the hover over the accept card and from it to a card, a click
       on nothing, the third page (portrait 17 is blanked) and a click on that blank card, then a pick */
    for (seed = 0; seed < 2; seed++) {
        int ax = g_card_pos[26] + 5, ay = g_card_pos[9] + 5;
        fixture(5, seed, seed + 8); g_chargen_party[seed].sex = (unsigned char)seed;
        if (seed == 1) { g_chargen_made[0] = 1; g_chargen_party[0].sex = 0; g_chargen_party[0].face = 2; }   /* the other member made, of the other sex */
        e_click(1, 1, 1); e_wait();
        e_hover(ax, ay); e_hover(g_card_pos[0] + 3, g_card_pos[1] + 3); e_click(1, 1, 1);
        e_click(ax, ay, 1); e_wait();
        e_click(ax, ay, 1); e_wait();
        e_hover(g_card_pos[10] + 3, g_card_pos[11] + 3); e_click(g_card_pos[10] + 3, g_card_pos[11] + 3, 1);
        e_click(g_card_pos[0] + 3, g_card_pos[1] + 3, 1);
        e_pad(); RUN(chargen_step_portrait(), "face.x%d.slot%d", seed, seed);
    }
    /* the name: typing, backspace, the width limit, a maximum count, only A-Z 0-9 and space */
    for (seed = 0; seed < 8; seed++) {
        static const int k0[] = { 'A', 'B', 'C', 13 }, k1[] = { 'A', 8, 8, 'z', '#', ' ', '9', 13 }, k2[] = { 'W', 'W', 'W', 'W', 'W', 'W', 'W', 13 }, k3[] = { 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 13 }, k4[] = { 13 }, k5[] = { 'Q', 8, 'R', 'S', 8, 8, 8, 8, 'T', 13 };
        static const int k6[] = { 'W', 'W', 'W', 'W', 'W', 'W', 'W', 'W', 'W', 13 }, k7[] = { 0, 0, 0, 0, 0, 0, 'A', 13 };   /* 4.S14: the width limit; polls without a key (the cursor blinks) */
        static const int *kk[] = { k0, k1, k2, k3, k4, k5, k6, k7 }; static const int nk[] = { 4, 8, 8, 17, 1, 10, 10, 8 };
        fixture(5, seed & 1, seed); strcpy(g_chargen_party[seed & 1].name, "OLD NAME"); memcpy(keyb, kk[seed], nk[seed] * sizeof(int)); nkeys = nk[seed];
        RUN(chargen_edit_name(0x93, seed == 3 ? 5 : 0xf), "name.s%d.keys%d", seed, nk[seed]);
    }
    for (seed = 0; seed < 3; seed++) {
        fixture(5, seed & 1, seed); P32_SET(g_card_sprite_name, seed == 1 ? (void *)g_chargen_text_buf : 0); keyb[0] = 'A'; keyb[1] = 'Z'; keyb[2] = 13; nkeys = 3;
        RUN(chargen_enter_name(), "entername.s%d.%d", seed, 0);
    }
    /* keep or delete */
    for (seed = 0; seed < 5; seed++) {
        fixture(5, seed & 1, seed); g_chargen_party[seed & 1].status = 0x8001; keyb[0] = 'K'; keyb[1] = 13; nkeys = 2;
        if (seed == 2) e_choice(1); e_choice(seed & 1 ? 4 : 3); if (seed == 4) e_choice(3); e_pad();
        RUN(chargen_keep_or_delete(), "keep.s%d.slot%d", seed, seed & 1);
    }
    /* the card slide: every card to a few targets */
    for (seed = 0; seed < 12; seed++) {
        fixture(seed % 3, 0, seed); for (i = 0; i < 9; i++) g_card_state[2 * i + 1] = 6 + i;
        RUN(chargen_slide_card(seed % 9, 0x114 - seed * 11, 3 + seed * 17), "slide.s%d.card%d", seed, seed % 9);
    }
    (void)j;
    t_line("stubs reached:"); t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
