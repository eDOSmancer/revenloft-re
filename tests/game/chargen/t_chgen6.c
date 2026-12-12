/* Class 3 unit test, CODE.1 (Watcom 9.5b): the rest of the character generator's glue (m10010): start-up loaders and
   initialisation, the CHARS file writer, the title sign and animation, the review screen with the attribute editor,
   and the main loop that runs the steps.  The unmodified object build/CODE1/cc/M10010.OBJ; files, allocator, drawing,
   sound, cursor, palette and colour matching are driver-side fakes that log their arguments (tests/unit/fchgen.c,
   f_chgen.c); the mouse and keys are scripted.  The log (count, CRC of the whole, the beginning) and the changed
   state are printed per case; "nothing else changed" is checked on the module's data and uninitialised data.
   chargen_finish_and_exit and main end in exit(): not tested.
   Real callees in the module: chargen_build_grey_tables, chargen_build_fade_tables, chargen_init_text_map,
   chargen_bounce_step, chargen_draw_stat_panel, chargen_apply_limits, chargen_roll_character, every step function,
   chargen_assign_start_equipment is not in the module (m15d90) and logs as a stub. */
/* branch-review: chargen_init CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen6.txt
 *   loop#1  member < 4: exit at the bound init.s0.0 (all four records marked gone, init.s0.party0); no early exit
 *   loop#2  k < 4 (the four run-time words): exit at the bound init.s0.0; no early exit
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 *   4.G1: g_chargen_party now a member of the CODE.1 state object (include/c1state.h: cg->party); the code is the same
 *          but for the relocations (gate b with the state map), the branches are those above
 *   mutate-branches: 1 of 1 killed (CONFIG=modular, the code before 4.G1)
 */
/* branch-review: chargen_write_chars CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen6.txt
 *   loop#1  member < 2: exit at the bound chars.s0.0; no early exit
 *   loop#2  k < 7 (current = rolled scores): exit at the bound chars.s0.0; no early exit
 *   if#1    a cleric in cls[0] chars.s1.0 (member 0) || cls[1] chars.s0.0 (member 1) || cls[2] chars.s1.0 (member 1):
 *           priest flag chars.s1.0; none chars.s0.0 (member 0, a fighter)
 *   if#2    a mage in cls[0] chars.s2.0 (member 0) || cls[1] chars.s2.0 (member 1) || cls[2] chars.s3.0 (member 1):
 *           mage flag chars.s2.0; none chars.s0.0
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 *   4.V1: CHARS replaced and written by chars_fmt_save (src/res/fmtfile.c: delete, create and close, open,
 *           chars_fmt_write, close - no branch); no branch added or removed: loop#1, loop#2, if#1 and if#2 above with
 *           the same cases (reviewed after the change, on 2026-11-25: link/modular/transition-2a.txt)
 *   mutate-branches: 8 of 8 killed (CONFIG=modular, 4.V1's code)
 *   4.G1: g_chargen_party now a member of the CODE.1 state object (include/c1state.h: cg->party); the code is the same
 *          but for the relocations (gate b with the state map), the branches are those above
 *   mutate-branches: 8 of 8 killed (CONFIG=modular, the code before 4.G1)
 *   4.X5: the size of the cleared run-time part (hand_cooldown to the end of the record) as sizeof - offsetof, a constant
 *          (was: the difference of two record addresses, computed at run time); no branch is added or removed, the
 *          branches are those above; the cleared bytes are in the record the chars.* cases write
 *   mutate-branches: 8 of 8 killed (CONFIG=modular, the code before 4.X5: the record of 4.X1's rerun, today's code)
 *   4.X5: today's code: mutate-branches: 8 of 8 killed (CONFIG=modular) - the constant size 0x13d in place of the subtraction
 */
/* branch-review: chargen_draw_title_sign CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen6.txt
 *   if#1    pos == 0x16 (upper turning point, mirrored 0x3d): taken sign.a22.b-2; not taken sign.a0.b2
 *   if#2    else pos == -2 (lower turning point): taken sign.a-2.b2; not taken sign.a0.b2
 *   if#3    vel > 0 (mirror before): taken sign.a0.b2; not taken sign.a6.b-2 sign.a16.b0
 *   if#4    vel > 0 (mirror back): taken sign.a0.b2; not taken sign.a6.b-2
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   4.V5: the four mirrors (if#1 twice, if#3, if#4) through the engine's gfx_image_mirror (include/engdraw.h) instead
 *          of the pass-through gfx_sprite_mirror; the same platform call (pf_video_sprite_mirror, logged: sign.a22.b-2
 *          sign.a0.b2); the text as 4.S14 left it, the branches are those above
 *   mutate-branches: 4 of 4 killed (CONFIG=modular, the code before 4.V5)
 */
/* branch-review: chargen_title_animation CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen6.txt
 *   loop#1  j = 0x31 .. 0x3d (resources): exit at the bound title.s0.0; no early exit
 *   loop#2  pass < 2: exit after the second pass title.s0.0; no early exit
 *   loop#3  j < 10 (logo frames): exit at the bound title.s0.0; no early exit
 *   if#1    pass 0 && j 0 (music, palette fade): first frame title.s0.0; not (j > 0, or pass 1) title.s0.0
 *   if#2    j == 1 (sound 0xd): taken title.s0.0; not taken title.s0.0 (the other frames)
 *   loop#4  j < 0x19 (sprite frames): exit at the bound title.s0.0; no early exit
 *   if#3    pass 0: sprite 0x32 title.s0.0 (first pass); 0x33 title.s1.0 (second pass)
 *   if#4    pass 0 && j == 0xf (sound 0xc): taken title.s0.0; not taken (other frames, pass 1) title.s0.0
 *   loop#5  j = 0x34 .. 0x3a (release): exit at the bound title.s0.0; no early exit
 *   mutate-branches: 11 of 11 killed (CONFIG=reference)
 *   4.G1: g_title_sprite, g_sfx_base now members of the CODE.1 state object (include/c1state.h: cg->title_sprite,
 *          cg->sfx_base); the code is the same but for the relocations (gate b with the state map), the branches are
 *          those above
 *   mutate-branches: 11 of 11 killed (CONFIG=modular, the code before 4.G1)
 *   4.V5: the page copy after the first picture through the engine's gfx_page_duplicate (include/engdraw.h) instead
 *          of the pass-through gfx_copy_page; the same platform call (pf_video_copy_page, logged: title.s0.0); the text
 *          as 4.G1 left it, the branches are those above
 *   mutate-branches: 11 of 11 killed (CONFIG=modular, the code before 4.V5)
 */
/* branch-review: chargen_main_loop CODE1 (4.S14)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen6.txt
 *   if#1    step == CHARGEN_STEP_DONE: back to the member selection main.s2.made1; not taken main.s0.made0
 *   loop#1  while (cursor_poll_buttons()) after a screen: a button still down main.s6.made0; exit main.s0.made0
 *   if#2    slot != -1 (goto top, the next screen): taken main.s2.made1; not taken (selection left) main.s0.made0
 *   if#3    member 0 made (not: main.s1.made0) && member 1 made (not: main.s2.made1): CHARGEN_EXIT_PLAY main.s0.made0
 *           main.s3.made2; 0 main.s1.made0
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 *   cases added: main.s6.made0 (4.S14)
 *   4.G1: g_chargen_slot, g_chargen_step now members of the CODE.1 state object (include/c1state.h: cg->slot,
 *          cg->step); the code is the same but for the relocations (gate b with the state map), the branches are those
 *          above
 *   loop#2 (4.G1, the text as 4.S14 left it) do .. while (slot != -1): the next screen main.s2.made1; the
 *          selection left main.s0.made0 (if#2 above)
 *   mutate-branches: 5 of 5 killed (CONFIG=modular, the code before 4.G1)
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
void fscript_file2(const char *name, const unsigned char *img, unsigned n);
void fset_res(int w, int h); void fpool_reset(void);
extern int nearest_calls; extern unsigned char fout[4096]; extern unsigned fout_n;
/* branch-review: res_init_read_entry CODE1 (4.V5)
 *   source: src/game/chargen/chargen.c at phase3 (src/res/initread.c since 4.M1); case ids of tests/expected/code1/chgen6.txt
 *   none:   straight-line code - the seek to entry index * 2 and the 2-byte read over the handle parameter, logged as
 *           seek(..) read(2, ..) by the platform fakes: load_init.s0.0 load_init.s2.0, with the handle -1 load_init.s1.0
 *   4.V5:   the seek and the read through the platform's pf_file_seek / pf_file_read (res calls the platform; the
 *           pass-throughs res_file_seek / res_file_read forwarded to them)
 *   mutate-branches: 0 of 0 killed (CONFIG=modular)
 */
/* branch-review: chargen_load_init CODE1 (4.V1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen6.txt
 *   if#1    fd == -1 (INIT): taken load_init.s1.0 (sys_fatal logged, the reads go on with the handle -1); not taken load_init.s0.0 load_init.s2.0
 *   if#2    fd == -1 (T): taken load_init.s2.0 (sys_fatal logged); not taken load_init.s0.0
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 *   4.G1: g_face_res_base, g_sfx_base, g_chargen_text_fd now members of the CODE.1 state object (include/c1state.h:
 *          cg->face_res_base, cg->sfx_base, cg->text_fd); the code is the same but for the relocations (gate b with the
 *          state map), the branches are those above
 *   mutate-branches: 2 of 2 killed (CONFIG=modular, the code before 4.G1)
 */
/* branch-review: chargen_load_item_types CODE1 (4.V1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen6.txt
 *   if#1    g_item_type_count: taken items.s0.0 (allocated, read, closed); not taken items.s1.0 (count 0: nothing more, the file stays open)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 *   4.G1: g_chargen_item_types, g_item_type_count now members of the CODE.1 state object (include/c1state.h:
 *          cg->item_types, cg->item_type_count); the code is the same but for the relocations (gate b with the state
 *          map), the branches are those above
 *   none:  (4.G1, the text as 4.V1 left it) straight-line code: one call of res_item_types_load
 *   mutate-branches: 0 of 0 killed (CONFIG=modular, the code before 4.G1)
 */
/* branch-review: chargen_edit_attributes CODE1 (4.G1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen6.txt
 *   loop#1  do .. while (!done): again after a raise / lower / panel click attr.s0.slot0; left by back attr.s0.slot0
 *   if#1    !choice (back): taken attr.s0.slot0; not taken attr.s0.slot0 (the other clicks)
 *   if#2    choice == 7 attr.s0.slot0 (not: attr.s0.slot0, the panel click 8) || choice == 9 attr.s0.slot0 (not: the
 *           panel click): raise / lower attr.s0.slot0; not attr.s0.slot0
 *   if#3    chargen_stat_adjust done something (the panel redrawn): taken attr.s0.slot0 (a line selected); not taken
 *           attr.x0.slot0 attr.s0.slot0 (no line selected: the first raise, the columns of lines 6..9)
 *   loop#2  while (cursor_poll_buttons()) after a raise / lower: a button still down attr.x0.slot0; exit attr.s0.slot0
 *   if#4    choice == 8 (the stat panel: a line selected): taken attr.s0.slot0; unreached: not taken - on the review
 *           screen the hit codes are 0 and 7..9 (chargen_hit_test, step 6), each handled before
 *   loop#3  while (cursor_poll_buttons()) after the panel click: a button still down attr.x0.slot0; exit attr.s0.slot0
 *   if#5    g_card_sprites[0] set (the old stat sprite freed): taken review.s6.slot0 (the editor after a reroll); not
 *           taken attr.s0.slot0
 *   if#6    g_card_sprite_name set (freed): taken review.s5.slot1; not taken attr.s0.slot0
 *   mutate-branches: 33 of 33 killed (CONFIG=reference); the reference object holds the editing rules too
 *           (chargen_stat_adjust since step 3.11): their jumps are counted here, attr.x1.slot0 decides them
 *   cases added: attr.x0.slot0 attr.x1.slot0 (4.G1)
 *   4.V5: the card cleared before the stat panel is grabbed through the engine's gfx_rect_fill (include/engdraw.h)
 *          instead of the pass-through gfx_fill_rect; the same platform call (pf_video_fill_rect, logged: attr.s0.slot0);
 *          the branches are those above
 *   mutate-branches: 10 of 10 killed (CONFIG=modular, the code before 4.V5; the stat adjustment is a function of
 *           its own there, chargen_stat_adjust)
 */
/* branch-review: chargen_step_review CODE1 (4.G1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chgen6.txt
 *   loop#1  do .. while (!--result): again after a reroll or an edit (result 1) review.s1.slot1 review.s5.slot1; left
 *           (result 2) review.s0.slot0
 *   loop#2  do .. while (!result): left at every choice review.s0.slot0; unreached: again - on the review screen the
 *           hit codes are 0 and 7..9 (chargen_hit_test, step 6) and each sets result
 *   if#1    choice == 0 (back, step - 1): taken review.s0.slot0; not taken review.s1.slot1
 *   if#2    choice == 7 (reroll): taken review.s1.slot1; not taken review.s3.slot1
 *   if#3    g_card_sprites[0] set (the roll before freed): taken review.s2.slot0 (the second reroll); not taken
 *           review.s1.slot1
 *   if#4    choice == 8 (accept: keep or delete, step + 1): taken review.s3.slot1 review.s4.slot0; not taken
 *           review.s5.slot1
 *   if#5    choice == 9 (the editor): taken review.s5.slot1; unreached: not taken - the hit codes 0, 7, 8 are handled
 *           before (above)
 *   if#6    g_card_sprites[0] set at the end (freed): taken review.s1.slot1; not taken review.s0.slot0
 *   if#7    g_card_sprite_name set at the end (freed): taken review.s0.slot0; unreached: not taken - the stat sprite is
 *           grabbed at the start and again after every reroll and edit (gfx_grab_sprite: pf_mem_alloc does not return
 *           without a block)
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 *   4.V5: the two card fills (start, if#2 reroll) through gfx_rect_fill and the two message bar copies (if#5, the
 *          editor) through gfx_rect_copy (include/engdraw.h) instead of the pass-throughs gfx_fill_rect / gfx_copy_rect;
 *          the same platform calls (pf_video_fill_rect, pf_video_copy_rect, logged: review.s0.slot0 review.s1.slot1
 *          review.s5.slot1); the branches are those above
 *   mutate-branches: 9 of 9 killed (CONFIG=modular, the code before 4.V5)
 */
/* The data objects of the CODE.1 state object (4.G1): each original global below is a member of g_chargen now
   (include/c1state.h, link/modular/statemap.txt), so the symbol is missing in gate b4's comparison with the phase 3
   build (which has no state map); gate b compares the member with the original object (offset, size, initial content).
   This test prints or hashes every one of them per case (report: the state line and the "rest" CRC). */
/* branch-review: g_chargen_party CODE1 (4.G1)
 *   none:   a data object, no code: now cg->party, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_chargen_slot CODE1 (4.G1)
 *   none:   a data object, no code: now cg->slot, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_chargen_step CODE1 (4.G1)
 *   none:   a data object, no code: now cg->step, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_card_state CODE1 (4.G1)
 *   none:   a data object, no code: now cg->card_state, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_stat_selected CODE1 (4.G1)
 *   none:   a data object, no code: now cg->stat_selected, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_hp_min CODE1 (4.G1)
 *   none:   a data object, no code: now cg->hp_min, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_hp_max CODE1 (4.G1)
 *   none:   a data object, no code: now cg->hp_max, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_chargen_text_fd CODE1 (4.G1)
 *   none:   a data object, no code: now cg->text_fd, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_chargen_text_buf CODE1 (4.G1)
 *   none:   a data object, no code: now cg->text_buf, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_chargen_item_types CODE1 (4.G1)
 *   none:   a data object, no code: now cg->item_types, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_item_type_count CODE1 (4.G1)
 *   none:   a data object, no code: now cg->item_type_count, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_face_res_base CODE1 (4.G1)
 *   none:   a data object, no code: now cg->face_res_base, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_sfx_base CODE1 (4.G1)
 *   none:   a data object, no code: now cg->sfx_base, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_title_sprite CODE1 (4.G1)
 *   none:   a data object, no code: now cg->title_sprite, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_card_edge_colour CODE1 (4.G1)
 *   none:   a data object, no code: now cg->card_edge_colour, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_fade_tables CODE1 (4.G1)
 *   none:   a data object, no code: now cg->fade_tables, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* branch-review: g_grey_tables CODE1 (4.G1)
 *   none:   a data object, no code: now cg->grey_tables, the member of the state object g_chargen
 *   mutate-branches: 0 of 0 killed (no code)
 */
/* covers: res_init_read_entry chargen_load_init chargen_load_item_types chargen_init chargen_write_chars chargen_draw_title_sign chargen_title_animation chargen_edit_attributes chargen_step_review chargen_main_loop */
/* covers: g_chargen_party g_chargen_slot g_chargen_step g_card_state g_stat_selected g_hp_min g_hp_max g_chargen_text_fd g_chargen_text_buf g_chargen_item_types g_item_type_count g_face_res_base g_sfx_base g_title_sprite g_card_edge_colour g_fade_tables g_grey_tables */
extern int res_init_read_entry(int k, int f);
extern void chargen_load_init(void), chargen_load_item_types(void), chargen_init(void), chargen_write_chars(void), chargen_title_animation(void);
extern void chargen_draw_title_sign(int a, int b), chargen_edit_attributes(void), chargen_step_review(void);
extern int chargen_main_loop(void);
extern int g_chargen_text_fd; extern volatile int g_chargen_step; extern int g_chargen_slot;
extern struct party_member g_chargen_party[4]; extern unsigned char g_chargen_made[], g_chargen_made_1;
extern int g_face_res_base, g_cursor_res_base, g_sfx_base, g_item_type_count; extern P32T(void) g_chargen_item_types; extern P32T(void) g_title_sprite;
extern int g_card_state[]; extern unsigned char g_draw_page; extern char g_chargen_text_buf[];
extern P32T(void) g_member_card_0; extern P32T(void) g_member_card_1; extern P32T(void) g_card_sprite_name; extern int g_card_sprites[];
extern int g_card_pos[]; extern int g_stat_selected, g_chargen_buttons, g_hp_min, g_hp_max; extern unsigned char g_text_colour_map_hi[];
extern unsigned char g_palette[768], g_grey_tables[1280], g_fade_tables[1024]; extern char g_text_colour_map[8]; extern unsigned char g_cursor_save;
extern char g_chargen_msg[]; extern unsigned char g_card_edge_colour[256];
static int bad;
static unsigned char timg[1000], iimg[64], oimg[600];
static unsigned char *lo, *hi, *dlo, *dhi;
static struct fev evb[800]; static int nev;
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
    for (k = 0; k < 32; k++) { iimg[2 * k] = (unsigned char)(0x40 + 3 * k); iimg[2 * k + 1] = (unsigned char)(k & 1); }
    oimg[0] = 3; for (k = 4; k < 4 + 3 * 0x41; k++) oimg[k] = (unsigned char)(k * 7);
}
static t_span ex[32]; static int nex_b, nex_d;
static void spans(void)
{
    int n = 0;
    ex[n].p = &g_draw_page; ex[n++].n = 4;
    ex[n].p = g_chargen_text_buf; ex[n++].n = 1024;
    ex[n].p = g_text_colour_map; ex[n++].n = 256;      /* the map is 8 + 248 bytes (two objects) */
    ex[n].p = g_card_edge_colour; ex[n++].n = 256;
    ex[n].p = g_chargen_party; ex[n++].n = sizeof g_chargen_party;
    ex[n].p = g_palette; ex[n++].n = 768;
    ex[n].p = g_grey_tables; ex[n++].n = 1280;
    ex[n].p = g_fade_tables; ex[n++].n = 1024;
    ex[n].p = &g_stat_selected; ex[n++].n = 4;
    ex[n].p = &g_hp_min; ex[n++].n = 8;
    ex[n].p = &g_item_type_count; ex[n++].n = 4;
    ex[n].p = &g_chargen_item_types; ex[n++].n = 4;
    ex[n].p = &g_title_sprite; ex[n++].n = 4;
    ex[n].p = &g_cursor_res_base; ex[n++].n = 4;
    ex[n].p = &g_face_res_base; ex[n++].n = 4;
    ex[n].p = &g_sfx_base; ex[n++].n = 4;
    nex_b = n;
    ex[n].p = g_card_state; ex[n++].n = 12 * 8;
    ex[n].p = &g_member_card_0; ex[n++].n = 8;
    ex[n].p = &g_chargen_text_fd; ex[n++].n = 4;
    ex[n].p = &g_card_sprite_name; ex[n++].n = 4;
    ex[n].p = &g_chargen_slot; ex[n++].n = 4;
    ex[n].p = (void *)&g_chargen_step; ex[n++].n = 4;
    ex[n].p = &g_chargen_buttons; ex[n++].n = 4;
    ex[n].p = g_chargen_made; ex[n++].n = 2;
    ex[n].p = &g_cursor_save; ex[n++].n = 1;
    ex[n].p = g_card_sprites; ex[n++].n = 4;
    nex_d = n - nex_b;
}
static unsigned long snap(void) { return t_crc_except(lo, hi, ex, nex_b) ^ t_crc_except(dlo, dhi, ex + nex_b, nex_d); }
static int nz = 2;
static void e_wait(void) { int i; for (i = 0; i < nz; i++) { evb[nev].ret = 0; evb[nev].x = 0; evb[nev].y = 0; evb[nev++].btn = 0; } }
static void e_click(int x, int y, int b) { evb[nev].ret = 1; evb[nev].x = x; evb[nev].y = y; evb[nev++].btn = b; }
static void e_card(int r, int btn, int dx)       /* wait, then click card r (1..9) at dx pixels from its left edge, with button btn */
{ e_wait(); e_click(g_card_pos[2 * (r - 1)] + dx, g_card_pos[2 * (r - 1) + 1] + 5, btn); }
static void e_choice(int r) { e_wait(); if (r == 0) e_click(0x114, 0x10c, 1); else if (r == 0xff) e_click(g_card_pos[26] + 5, g_card_pos[9] + 5, 1); else e_card(r, 1 + (r & 1), 5); }
static void e_pad(void) { int i; for (i = 0; i < 4; i++) e_choice(0); }
static void play(void) { fscript_poll(evb, nev); fscript_keys(keyb, nkeys); }
static void files(void) { fscript_file("T", timg, sizeof timg); fscript_file2("INIT", iimg, sizeof iimg); fscript_file2("OBJECTS.DAT", oimg, sizeof oimg); }
static void fixture(int step, int slot, int seed)
{
    int i, k; struct party_member *p = &g_chargen_party[slot];
    t_seed(seed); g_chargen_step = step; g_chargen_slot = slot; *(int *)&g_draw_page = seed & 1;
    memset(g_chargen_party, 0, sizeof g_chargen_party);
    for (i = 0; i < 4; i++) { sprintf(g_chargen_party[i].name, "HERO%d", i); g_chargen_party[i].face = (unsigned char)t_rand_n(23); g_chargen_party[i].sex = (unsigned char)(t_rand_n(2)); g_chargen_party[i].cls[0] = (signed char)t_rand_n(6); g_chargen_party[i].cls[1] = g_chargen_party[i].cls[2] = -1;
        for (k = 0; k < 14; k++) ((unsigned char *)g_chargen_party[i].ability)[k] = (unsigned char)(3 + t_rand_n(16)); g_chargen_party[i].hp = (short)(2 + t_rand_n(30)); g_chargen_party[i].hp_max = (short)(g_chargen_party[i].hp + t_rand_n(5)); g_chargen_party[i].race = (unsigned char)t_rand_n(6); }
    p->alignment = (unsigned char)t_rand_n(9);
    g_chargen_made[0] = 0; g_chargen_made[1] = 0; g_chargen_made_1 = 0;
    g_face_res_base = 0x60; g_sfx_base = 0x80; memset(g_card_state, 0, 12 * 8);
    for (k = 0; k < 9; k++) { g_card_state[2 * k] = 0x15; g_card_state[2 * k + 1] = -1; }
    g_stat_selected = -1; P32_SET(g_member_card_0, 0); P32_SET(g_member_card_1, 0); P32_SET(g_card_sprite_name, 0); g_card_sprites[0] = 0; P32_SET(g_title_sprite, 0);
    files(); g_chargen_text_fd = 9; fset_res(0x30, 5); fpool_reset(); nev = 0; nkeys = 0; nearest_calls = 0; t_seed(seed);
}
static void report(const char *nm, unsigned long before)
{
    unsigned long after = snap(); char b[600]; struct party_member *p = &g_chargen_party[g_chargen_slot & 3];
    flog_print(nm);
    sprintf(b, "  state step=%d slot=%d sel=%d btn=%d hp=%d,%d made=%d,%d,%d p0(cls=%d,%d,%d str=%d,%d,%d hp=%d/%d age=%u) all=%08lx cards=%08lx pal=%08lx grey=%08lx fade=%08lx map=%08lx cnt=%d bases=%d,%d,%d mem=%d tx=%d near=%d spr=%d,%d,%d fout=%u,%08lx rest=%s",
            g_chargen_step, g_chargen_slot, g_stat_selected, g_chargen_buttons, g_hp_min, g_hp_max, g_chargen_made[0], g_chargen_made[1], g_chargen_made_1,
            p->cls[0], p->cls[1], p->cls[2], p->ability[0][0], p->ability[0][1], p->ability[6][0], p->hp, p->hp_max, p->age,
            t_crc(0, g_chargen_party, sizeof g_chargen_party), t_crc(0, g_card_state, 12 * 8), t_crc(0, g_palette, 768), t_crc(0, g_grey_tables, 1280), t_crc(0, g_fade_tables, 1024), t_crc(0, g_text_colour_map, 256) ^ t_crc(0, g_card_edge_colour, 256),
            g_item_type_count, g_cursor_res_base, g_face_res_base, g_sfx_base, P32_GET(g_chargen_item_types) != 0, g_chargen_text_fd, nearest_calls,
            P32_GET(g_card_sprite_name) != 0, g_card_sprites[0] != 0, P32_GET(g_title_sprite) != 0, fout_n, t_crc(0, fout, fout_n), after == before ? "same" : "CHANGED");
    t_line("%s", b); if (after != before) bad++;
}
#define RUN(call, fmt, a, b) do { sprintf(nm, fmt, a, b); play(); before = snap(); flog_reset(); call; report(nm, before); } while (0)

int main(void)
{
    int seed, i, r; unsigned long before; char nm[60];
    t_stub_counting = 1; mk_text();
    t_check("region", t_region("m10010.bss", &lo, &hi) && t_region("m10010.data", &dlo, &dhi), 1);
    spans();
    /* the table file reader */
    fixture(0, 0, 1);
    for (i = 0; i < 32; i += 3) { flog_reset(); r = res_init_read_entry(i, 5); flog_print("entry"); t_line("entry.k%d -> %d", i, r); }
    /* INIT / T loaders: both there, INIT missing (fatal, the loader goes on), T missing */
    for (seed = 0; seed < 3; seed++) {
        fixture(0, 0, seed); if (seed == 1) fscript_file("T", timg, sizeof timg); else if (seed == 2) { fscript_file("INIT", iimg, sizeof iimg); }
        RUN(chargen_load_init(), "load_init.s%d.%d", seed, 0);
    }
    /* the item type file: a count, none */
    for (seed = 0; seed < 2; seed++) { fixture(0, 0, seed); if (seed == 1) { oimg[0] = 0; fscript_file("OBJECTS.DAT", oimg, sizeof oimg); } RUN(chargen_load_item_types(), "items.s%d.%d", seed, 0); t_line("items.s%d.copy=%08lx", seed, g_item_type_count ? t_crc(0, P32_GET(g_chargen_item_types), g_item_type_count * 0x41) : 0); oimg[0] = 3; }
    /* whole initialisation: loaders, mode, palette, tables, party */
    for (seed = 0; seed < 2; seed++) { fixture(0, 0, seed); RUN(chargen_init(), "init.s%d.%d", seed, 0); t_line("init.s%d.party0=%08lx %04x", seed, t_crc(0, &g_chargen_party[1], 0x248), g_chargen_party[2].status); }
    /* the CHARS writer: two members with class combinations (priest / mage bits), hit points copied, runtime part cleared */
    for (seed = 0; seed < 8; seed++) {
        static const int c0[] = { 0, 3, 4, 2, 0, 5, 3, 1 }, c1[] = { -1, -1, -1, 3, 4, 4, -1, -1 }, c2[] = { -1, -1, -1, -1, 3, -1, 4, -1 };
        fixture(0, 0, seed);
        for (i = 0; i < 2; i++) { g_chargen_party[i].cls[0] = (signed char)c0[(seed + i * 3) & 7]; g_chargen_party[i].cls[1] = (signed char)c1[(seed + i * 3) & 7]; g_chargen_party[i].cls[2] = (signed char)c2[(seed + i * 3) & 7]; memset(g_chargen_party[i].hand_cooldown, 0x33, 0x20); g_chargen_party[i].ac_base = 0x44; g_chargen_party[i].caster = 0x7f; }
        fout_n = 0; RUN(chargen_write_chars(), "chars.s%d.%d", seed, 0);
    }
    /* the title sign: heading 22, -2, others, with the step positive / not */
    { static const int ab[][2] = { {0,2}, {2,2}, {4,2}, {0x16,-2}, {0x16,2}, {-2,2}, {-2,-2}, {6,-2}, {20,-2}, {0x10,0}, {0x16,0}, {1,1} };
      for (seed = 0; seed < 12; seed++) { fixture(0, 0, seed); RUN(chargen_draw_title_sign(ab[seed][0], ab[seed][1]), "sign.a%d.b%d", ab[seed][0], ab[seed][1]); } }
    /* the title animation, twice with a different page */
    for (seed = 0; seed < 2; seed++) { fixture(0, 0, seed); RUN(chargen_title_animation(), "title.s%d.%d", seed, 0); }
    /* attribute editor: pick a stat (click x selects), + and - with the left / other button, the hit point line, back */
    for (seed = 0; seed < 8; seed++) {
        int st; fixture(6, seed & 1, seed); g_chargen_party[seed & 1].cls[0] = (signed char)(seed % 4); g_chargen_party[seed & 1].ability[0][0] = (unsigned char)(seed < 4 ? 18 : 12); g_chargen_party[seed & 1].ability[0][1] = (unsigned char)(seed < 4 ? 18 : 12);
        for (st = 0; st < 12; st++) {
            if (st == 6 || st == 7 || st == 8 || st == 9) { if (seed != 0) continue; }
            e_card(8, 1, 96 + 10 * st - g_card_pos[14] + 3);    /* select the line */
            e_card(7, 1, 5); e_card(7, 2, 5); e_card(9, 1, 5); e_card(9, 2, 5); e_card(7, 1, 5);
            if (seed >= 4) e_card(7, 1, 5), e_card(9, 1, 5);
            if (seed == 1 && st == 11) break;
        }
        keyb[0] = 0x14b; nkeys = 1;     /* a key that the roll screen ignores: the idle polls of step 6 see it instead of nothing */
        e_choice(0); e_choice(0); RUN(chargen_edit_attributes(), "attr.s%d.slot%d", seed, seed & 1);
    }
    /* attribute editor, more (4.G1): a raise before a line is selected (nothing done), the panel click with the button
       still down once afterwards, a raise with the button still down once afterwards, back */
    fixture(6, 0, 8); g_chargen_party[0].cls[0] = 0;
    e_card(7, 1, 5); e_card(8, 1, 96 - g_card_pos[14] + 3); e_click(1, 1, 1); e_card(7, 1, 5); e_click(1, 1, 1);
    keyb[0] = 0x14b; nkeys = 1;
    e_choice(0); e_choice(0); RUN(chargen_edit_attributes(), "attr.x%d.slot%d", 0, 0);
    /* attribute editor, more (4.G1): the rules the reference has inside the editor (step 3.11 moved them to
       chargen_stat_adjust) with a hit point range that lets a step show - a ranger of strength 18 raising the percentile,
       then the hit points raised twice and lowered once with the left button, and lowered to the minimum */
    fixture(6, 0, 9); g_chargen_party[0].cls[0] = 2; g_chargen_party[0].ability[0][0] = g_chargen_party[0].ability[0][1] = 18;
    g_chargen_party[0].ability[6][0] = 50; g_chargen_party[0].level[0] = 6; g_chargen_party[0].hp = g_chargen_party[0].hp_max = 20;
    e_card(8, 1, 96 - g_card_pos[14] + 3); e_card(7, 1, 5);
    e_card(8, 1, 96 + 100 - g_card_pos[14] + 3); e_card(7, 1, 5); e_card(7, 1, 5); e_card(9, 1, 5); e_card(9, 2, 5);
    keyb[0] = 0x14b; nkeys = 1;
    e_choice(0); e_choice(0); RUN(chargen_edit_attributes(), "attr.x%d.slot%d", 1, 0);
    /* the review screen: leave, reroll (the card flip), accept (keep or delete), rename (the editor), then leave */
    for (seed = 0; seed < 8; seed++) {
        static const int seq[8][5] = { {0,-1,-1,-1,-1}, {7,0,-1,-1,-1}, {7,7,0,-1,-1}, {8,3,-1,-1,-1}, {8,4,-1,-1,-1}, {9,0,0,-1,-1}, {7,9,8,3,-1}, {9,8,4,-1,-1} };
        fixture(6, seed & 1, seed);
        for (i = 0; i < 5 && seq[seed][i] >= 0; i++) {
            if (seed >= 3 && seq[seed][i] == 3 && seq[seed][i - 1] == 8) { e_wait(); e_click(g_card_pos[4] + 5, g_card_pos[5] + 5, 1); }   /* keep: card 3, in the dialog at step 0 */
            else if (seed >= 3 && seq[seed][i] == 4 && seq[seed][i - 1] == 8) { e_wait(); e_click(g_card_pos[6] + 5, g_card_pos[7] + 5, 1); }
            else if (i > 0 && seq[seed][i] == 0 && seq[seed][i - 1] == 9) { e_choice(0); }
            else e_choice(seq[seed][i]);
        }
        e_pad(); keyb[0] = 0x14b; keyb[1] = 'N'; keyb[2] = 'O'; keyb[3] = 13; nkeys = 4;
        RUN(chargen_step_review(), "review.s%d.slot%d", seed, seed & 1);
    }
    /* the main loop: title animation, then the steps until the member selection is left; the result is the exit code (10 with both characters made) */
    nz = 4;
    for (seed = 0; seed < 7; seed++) {        /* s6: a button still down after the screen (4.S14) */
        int creations = seed == 3 || seed == 5 ? 2 : (seed == 2 || seed == 4 ? 1 : 0), c;
        fixture(seed == 1 ? 7 : 3, 0, seed);
        if (seed == 0) { g_chargen_made[0] = 1; g_chargen_made[1] = 1; g_chargen_made_1 = 1; }
        if (seed == 4) { g_chargen_made[1] = 1; g_chargen_made_1 = 1; }
        for (c = 0; c < creations; c++) {
            e_choice(c ? 4 : 3);                 /* select the slot */
            e_choice(3 + (seed & 1)); e_choice(1); e_choice(1); e_choice(0xff); e_choice(1); e_choice(1 + c);   /* sex, race, class (+ accept), alignment, portrait */
            e_choice(8); e_choice(3);            /* review: accept; keep */
        }
        e_choice(0); if (seed == 6) e_click(1, 1, 1); e_pad();
        keyb[0] = 'H'; keyb[1] = 'I'; keyb[2] = 13; keyb[3] = 'J'; keyb[4] = 13; nkeys = 5;
        RUN(r = chargen_main_loop(), "main.s%d.made%d", seed, creations);
        t_line("main.s%d result=%d", seed, r);
    }
    nz = 2;
    t_line("stubs reached:"); t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
