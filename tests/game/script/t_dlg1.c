/* Class 2 / 3 characterisation test of the dialogue module m23f70 of CODE.2 (docs/REFACTOR.md, sections 5.5 and 5.7): the
   functions of the dialogue interpreter that do not wait for input, from the unmodified object build/CODE2/cc/M23F70.OBJ.
   Everything the module calls in other modules is a fake that logs its arguments (tests/unit/f_dlg.c; no game logic) or a
   zero data stub that the driver sets by name.  The module's own data and bss are real.  Output per case: the function's
   result, the changed state, the ordered log of the calls it made, and the property "nothing else changed" (CRC of
   all data stubs and of the module's data / bss, without the objects the function may write).
   gfx_draw_text_wrapped is checked with word widths of a made-up font (fake text_char_width) and only with strings whose
   words fit the width (a word wider than the line makes the original loop forever: noted, not exercised).
   The interactive ones (script_step, say_line, menu, encounter) are in t_dlg2. */
/* branch-review: gfx_draw_text_wrapped CODE2 (4.S6)
 *   source: src/game/script/dialogue.c at phase3; case ids of tests/expected/code2/dlg1.txt
 *   if#1    *text: taken wrap.s1.c0.w60 (and every non-empty string); not taken wrap.s0.c0.w60 (empty string: lines=0)
 *   loop#1  for (;;) (lines): left by the break of if#3 only wrap.s2.c0.w60 (7 lines)
 *   if#2    line_done: taken wrap.s2.c0.w60 (every pass after the first); not taken wrap.s1.c0.w60 (the first pass)
 *   if#3    centred == 1: taken wrap.s1.c1.w60 (text_draw_centred); not taken wrap.s1.c0.w60 (text_draw_at)
 *   if#4    saved_char == 0 (the break): taken wrap.s1.c0.w60 (last line); not taken wrap.s2.c0.w60 (more lines)
 *   loop#2  while (*text == ' '): runs wrap.s3.c0.w60 ("a   b": the spaces at a line start); not entered wrap.s2.c0.w60
 *   loop#3  for (;;) (words): left at the width wrap.s2.c0.w60; left at the end of the text wrap.s1.c0.w60; next word wrap.s2.c0.w400
 *   loop#4  while (not ' ', 0, 1): ' ' wrap.s2.c0.w400; 0 wrap.s1.c0.w60; byte 1 wrap.s5.c0.w400 (B067); runs over the letters wrap.s1.c0.w60
 *   if#5    line_width + word_width > max_width: taken wrap.s2.c0.w60; not taken wrap.s2.c0.w400
 *   if#6    *scan == 0 || *scan == 1: 0 wrap.s1.c0.w60; 1 wrap.s5.c0.w400 (two lines at width 400); neither wrap.s2.c0.w400
 *   unreached: a word wider than max_width (the original loops forever; the test keeps every word narrower, file comment)
 *   mutate-branches: 11 of 11 killed (CONFIG=reference)
 */
/* branch-review: dialogue_expand_alternatives CODE2 (4.S6)
 *   source: src/game/script/dialogue.c at phase3; case ids of tests/expected/code2/dlg1.txt
 *   loop#1  for (i < PARTY_SIZE): exit at the bound expand.k00.t0 (no early exit)
 *   if#1    !(status & (DEAD | GONE)): living expand.k00.t1 (status 0x0100); dead / gone expand.k07.t1 (0x4000, 0x8000)
 *   loop#2  while (*src): ends at the terminator of every text expand.k00.t0; unreached: not entered - no case passes an empty text (the callers' answer texts are never empty)
 *   if#2    *src == '[': taken expand.k00.t1; not taken expand.k00.t0 (plain text)
 *   if#3    alive == 1: taken expand.k07.t1 ("Her there"); not taken expand.k00.t1 ("Him there"), expand.k15.t1 (nobody alive)
 *   loop#3  while (*src++ != '|'): expand.k07.t1 (skips "Him"); at once expand.k07.t3 ("[|only]")
 *   loop#4  while (*src != ']') (singular copied): expand.k07.t1; empty expand.k07.t4 ("[one|]")
 *   loop#5  while (*src != '|') (plural copied): expand.k00.t1; empty expand.k00.t3
 *   loop#6  while (*scan != ']'): expand.k00.t1 (skips "Her"); empty expand.k00.t4
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 */
/* branch-review: dialogue_select_variant CODE2 (4.S6)
 *   source: src/game/script/dialogue.c at phase3; case ids of tests/expected/code2/dlg1.txt
 *   The 37 ifs are one per condition code; each case variant.cNN runs 40 seeded speakers (variant.cNN crc=..., the first
 *   three as variant.cNN.k0..k2) against the list (NN, 100) (NN, 200) (0x21, 300): a hit returns 100, else the second
 *   pair or the default.  Every condition code 0 .. 0x23 is a case.
 *   loop#1  for (;;): left by the 0x21 terminator variant.c21.k0 (pc=2) variant.multi (after two pairs) variant.from2
 *   if#1    *entry == 0x21: taken variant.c21.k0; not taken variant.c00.k0
 *   if#2    0 && alignment LG: hit variant.c00.k0 (100); code 0, other alignment variant.c00; other code variant.c01.k0
 *   if#3    1 && NG: variant.c01 (hits and misses in the crc)
 *   if#4    2 && CG: variant.c02
 *   if#5    3 && LN: variant.c03
 *   if#6    4 && TN: variant.c04
 *   if#7    5 && CN: variant.c05
 *   if#8    6 && charisma > 16: hit variant.c06.k0 (100); miss variant.c06
 *   if#9    7 && charisma < 10: hit variant.c07.k0; miss variant.c07
 *   if#10   8 && strength > 16: variant.c08
 *   if#11   9 && strength < 10: variant.c09
 *   if#12   0xa && intelligence > 16: variant.c0a
 *   if#13   0xb && intelligence < 10: variant.c0b
 *   if#14   0xc && dexterity > 16: variant.c0c
 *   if#15   0xd && dexterity < 10: hit variant.c0d.k0; miss variant.c0d
 *   if#16   0xe && constitution > 16: variant.c0e
 *   if#17   0xf && constitution < 10: variant.c0f
 *   if#18   0x10 && wisdom > 16: variant.c10 (second pair 0x11 too: pc=6)
 *   if#19   0x11 && wisdom < 10: variant.c11 variant.c10
 *   if#20   0x12 && human: variant.c12
 *   if#21   0x13 && elf: variant.c13
 *   if#22   0x14 && half-elf: variant.c14
 *   if#23   0x15 && dwarf: variant.c15
 *   if#24   0x16 && gnome: variant.c16
 *   if#25   0x17 && halfling: hit variant.c17.k0; miss variant.c17
 *   if#26   0x12 && human (the second test, B066): variant.c12 (reached only when the first one missed: never taken)
 *   if#27   0x18 && demihuman (four races): hit variant.c18.k0; each race and a miss in variant.c18
 *   if#28   0x19 && fighter in a class slot: variant.c19 (each slot in the 40 speakers)
 *   if#29   0x1a && ranger: variant.c1a
 *   if#30   0x1b && paladin: hit variant.c1b.k0; miss variant.c1b
 *   if#31   0x1c && mage: hit variant.c1c.k0; miss variant.c1c
 *   if#32   0x1d && cleric: variant.c1d
 *   if#33   0x1e && thief: variant.c1e
 *   if#34   0x1f && male: hit variant.c1f.k0 variant.multi; miss variant.c1f
 *   if#35   0x20 && female: hit variant.c20.k0; miss variant.c20
 *   if#36   !found (at the hit): first hit variant.c00.k0; later hit ignored variant.multi (0x1f then 0x20 with sex 0: only 0x1f)
 *   if#37   !found (after the loop): default taken variant.c22.k0 (unknown code 0x22: the target of the 0x21 pair, 200, pc=4) variant.c21.k0; found variant.c00.k0
 *   mutate-branches: 86 of 86 killed (CONFIG=reference)
 */
/* branch-review: party_load_npc_template CODE2 (4.S6)
 *   source: src/game/script/dialogue.c at phase3; case ids of tests/expected/code2/dlg1.txt (classes: 0 fighter, 1 paladin, 3 cleric, 4 mage, 5 thief)
 *   if#1    cls[0] == PALADIN: taken npc_template.1 npc_template.8; not taken npc_template.0
 *   if#2    cls[0] || cls[1] || cls[2] == MAGE: slot 0 npc_template.2; slot 1 npc_template.6; slot 2 npc_template.7 npc_template.8; none npc_template.0
 *   if#3    cls[0] == CLERIC: taken npc_template.3 npc_template.9; not taken npc_template.0
 *   if#4    cls[1] == CLERIC: taken npc_template.4 npc_template.8 npc_template.9; not taken npc_template.0
 *   if#5    cls[2] == CLERIC: taken npc_template.5 npc_template.9; not taken npc_template.0
 *   mutate-branches: 7 of 7 killed (CONFIG=reference)
 */
/* branch-review: party_receive_handed_items CODE2 (4.S6)
 *   source: src/game/script/dialogue.c at phase3; case ids of tests/expected/code2/dlg1.txt
 *   loop#1  for (k < PACK_SLOTS): exit at the bound receive.0 (no early exit)
 *   if#1    item == -1 || item == 0xa6 (skip): -1 receive.0 (k % 4 == 1); 0xa6 receive.0 (k = 2, 8); neither receive.0 (200 + k)
 *   loop#2  for (j < PACK_SLOTS): early exit (free slot) receive.0; exit at the bound receive.2 (no free slot in the pack)
 *   if#2    inv[j] == -1: taken receive.0; not taken receive.0 (slots holding 9)
 *   if#3    j == PACK_SLOTS (dropped): taken receive.2 receive.3 (after the last free slot); not taken receive.0
 *   loop#3  for (k = PACK_SLOTS; k < INV_SLOTS): exit at the bound receive.0
 *   if#4    item != -1 (equipment dropped): taken receive.0 (k = 12, 14, ...); not taken receive.0 (k = 13, 17)
 *   identified bit (g_handover_ident_bits >> k): both bit patterns receive.0 (155555) receive.1 (2aaaaa)
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 *   4.G3: g_party_x and g_party_y are members of g_world (gw->party_x, gw->party_y; include/c2state.h): no -oa
 *         memory nodes, other registers and addressing; the text is otherwise as the earlier lanes left it, the
 *         branches are those above (rule 2a)
 *   mutate-branches: 8 of 8 killed (CONFIG=modular)
 */
/* branch-review: item_count_in_container CODE2 (4.S6)
 *   source: src/game/script/dialogue.c at phase3; case ids of tests/expected/code2/dlg1.txt
 *   if#1    container == item: taken count_in_container.0 count_in_container.6; not taken count_in_container.1
 *   if#2    item class == CONTAINER: taken count_in_container.2 (item 10); not taken count_in_container.1 count_in_container.5 (item 13: class 2)
 *   loop#1  for (k < capacity): exit at the bound count_in_container.2; capacity 2 count_in_container (the capacity line)
 *   if#3    *slot != -1: taken count_in_container.2 (recursion into item 12); not taken count_in_container.2 (slot 2 of A: -1)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 4 of 4 killed (CONFIG=modular)
 */
/* branch-review: party_has_all_item_pieces CODE2 (4.S6)
 *   source: src/game/script/dialogue.c at phase3; case ids of tests/expected/code2/dlg1.txt
 *   if#1    g_held_item != -1: taken all_pieces.1 all_pieces.2; not taken all_pieces.0
 *   if#2    item_container_holds(held, 0x75): taken all_pieces.2 all_pieces.3 (fake answers for that item); not taken all_pieces.1
 *   loop#1  for (k < PARTY_SIZE): exit at the bound all_pieces.0
 *   if#3    !(status & GONE): taken all_pieces.0; not taken all_pieces.1 (member 1 gone) all_pieces.5
 *   loop#2  for (j < INV_SLOTS): exit at the bound all_pieces.0
 *   if#4    inv[j] != -1: taken all_pieces.0 (items 10, 0x75, 12); not taken all_pieces.0 (empty slots)
 *   result == 15: true all_pieces.4 all_pieces (15 loose); false all_pieces.0 all_pieces (14 loose)
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
/* branch-review: dialogue_draw_party_panel CODE2 (4.S6)
 *   cases added: party_panel.4 (4.S6)
 *   source: src/game/script/dialogue.c at phase3; case ids of tests/expected/code2/dlg1.txt (each case logs the calls)
 *   loop#1  for (k < PARTY_SIZE): exit at the bound party_panel.0
 *   if#1    status >= MEMBER_GONE (continue): taken party_panel.0 (member 3) party_panel.1; not taken party_panel.0 (member 0)
 *   if#2    status & POSSESSED: taken party_panel.0 (member 1: 0x100) party_panel.3; not taken party_panel.0 (member 0)
 *   if#3    greyed: taken party_panel.2 (member 0) party_panel.3 (member 1); not taken party_panel.0
 *   if#4    status & DEAD (continue): taken party_panel.0 (member 2) party_panel.3; not taken party_panel.0 (member 0)
 *   if#5    bar_len > 0x50: taken party_panel.4 (member 0: 120 of 100); not taken party_panel.0 (member 0: 100 of 100 = 0x50)
 *   if#6    bar_len > 0x14: taken party_panel.0 (member 1: 90 of 100); not taken party_panel.2 (member 1: 1 of 20) party_panel.4 (member 1: exactly 0x14)
 *   loop#2  for (k < PARTY_SIZE) (empty slots): exit at the bound party_panel.0
 *   if#7    status & GONE: taken party_panel.0 (member 3) party_panel.1; not taken party_panel.2 (nobody gone)
 *   the member index k >= 2 (one pixel lower): party_panel.0
 *   mutate-branches: 5 of 5 killed (CONFIG=reference); the loop's tail (if#5, if#6, the two loop exits, if#7) lies in the
 *           object range of dialogue_speak_answer (FUN_00025e38: +0x156 jle, +0x17d jl, +0x1b9 je, +0x1f2 jl): its run on dlg1
 *           (make mutate-branches F=dialogue_speak_answer T=dlg1) kills these four; its other five sites are speak_answer's
 *           own, which dlg1 does not call (dlg2 kills them)
 *   4.V4: the drawing calls gfx_fill_rect -> gfx_rect_fill (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 5 of 5 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 *   4.G3: g_res_base_portraits is a member of g_world_data (gd->res_base_portraits; include/c2state.h): no -oa
 *         memory node, other registers and addressing; the text is otherwise as lane 4.V4 left it, the branches are
 *         those above (rule 2a)
 *   mutate-branches: 5 of 5 killed (CONFIG=modular)
 */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
/* branch-review: dialogue_load_script CODE2 (4.V1)
 *   source: src/game/script/dialogue.c at phase3; case ids of tests/expected/code2/dlg1.txt
 *   none:   straight-line code (load_script.0 .. load_script.3: the group's file, the entry, the count word, count * 2 bytes, pc 0)
 *   mutate-branches: 0 of 0 killed (CONFIG=reference)
 */
/* covers: dialogue_load_script gfx_draw_text_wrapped dialogue_expand_alternatives dialogue_load_answers dialogue_draw_answers dialogue_select_variant snd_play_voice party_load_npc_template party_find_npc npc_leave_farewell npc_store_template party_drop_pack party_receive_handed_items party_give_item item_drop_at_party dialogue_add_answer dialogue_remove_answer dialogue_hide_monsters dialogue_draw_frame_corners item_count_in_container party_has_all_item_pieces dialogue_draw_party_panel story_dissolve_fixture_4e dialogue_draw_screen_frame */
extern void dialogue_load_script(int), dialogue_expand_alternatives(unsigned char *, unsigned char *, int), dialogue_load_answers(void),
    dialogue_draw_answers(int, int), snd_play_voice(int), party_load_npc_template(int), npc_leave_farewell(int), npc_store_template(int),
    party_drop_pack(int), party_receive_handed_items(int), party_give_item(int), item_drop_at_party(int), dialogue_add_answer(int),
    dialogue_remove_answer(void), dialogue_hide_monsters(void), dialogue_draw_frame_corners(void), item_count_in_container(short, short),
    dialogue_draw_party_panel(void), story_dissolve_fixture_4e(void), dialogue_draw_screen_frame(void);
extern int gfx_draw_text_wrapped(int, int, int, int, int, char *, int), dialogue_select_variant(void), party_find_npc(const char *), party_has_all_item_pieces(void);

extern struct party_member g_party[4];
extern unsigned char g_npc_member_templates[5840];
extern unsigned char g_dialogue_script[4096], g_dialogue_answer_text[1024], g_monsters[100 * 0x16], g_fixtures[450 * 0x16];
extern unsigned char g_status_tint_0_2[768], g_dialogue_in_call, g_dialogue_menu_active, g_dialogue_text_remap[];
extern char g_text_buf[177];
extern struct { P32T(char) name; int pic, voice; } g_named_npc_table[10];
extern struct { unsigned short id, pad; } g_dialogue_answers[4];
extern short g_handover_items[22], g_held_item;
extern int g_handover_ident_bits, g_piece_count, g_dialogue_pc, g_dialogue_script_base, g_res_base_dialogue, g_res_base_portraits, g_dialogue_text_base,
    g_dialogue_answer_count, g_dialogue_speaker, g_dialogue_member_greyed[4], g_speech_voice, g_party_x, g_party_y, g_draw_page;
extern struct container_type g_container_types[62];
extern unsigned char t_stubdata_lo, t_stubdata_hi;
/* fakes' controls (f_dlg.c) */
extern int fk_log, fk_ncalls, fk_has_item, fk_holds_a, fk_slot_ident[4][21], fk_ahp[4], fk_icon[4], fk_thac0, fk_pos;
extern unsigned long fk_crc; extern unsigned char fk_flags[256], fk_file[512], *fk_tint, *fk_remap;

static unsigned char *blo, *bhi;
static t_span ex[12]; static int nex, bad;
#define EX(ptr, len) do { ex[nex].p = (ptr); ex[nex].n = (len); nex++; } while (0)
static unsigned long snap(void)
{
    return t_crc_except(&t_stubdata_lo, &t_stubdata_hi, ex, nex) ^ (t_crc_except(blo, bhi, ex, nex) * 3) ^
           (t_crc_except(&g_dialogue_in_call, &g_dialogue_menu_active + 1, ex, nex) * 5);
}
#define RUN(label, stmt) do { unsigned long b_ = snap(); stmt; if (snap() != b_) { bad++; t_line("  !! %s wrote outside its declared set", label); } } while (0)
#define SW(i) (((unsigned short *)g_dialogue_script)[i])
static void logreset(void) { fk_ncalls = 0; fk_crc = 0; }
static void hexline(const char *label, const void *p, unsigned n) { t_hex(label, p, n); }

static unsigned char itemtab[200 * 0x41];
static short slotsA[4], slotsB[4], slotsC[4];

int main(void)
{
    int i, j, k, c, a, b; unsigned long crc, h; char buf[300]; unsigned char out[80];
    t_check("region m23f70.bss known", t_region("m23f70.bss", &blo, &bhi), 1);
    fk_tint = g_status_tint_0_2; fk_remap = g_dialogue_text_remap; P32_SET(g_item_types, (struct item_type *)itemtab);

    /* ---- dialogue_load_script: seek (base + index + script base), count word, count * 2 bytes, counter reset */
    for (i = 0; i < 512; i++) fk_file[i] = (unsigned char)(i * 7 + 3);
    for (c = 0; c < 4; c++) {
        static const int na[] = { 5, 0, 1, 250 }, ia[] = { 0, 3, 9, 1 };
        fk_file[0] = (unsigned char)na[c]; fk_file[1] = 0;
        g_res_base_dialogue = 100; g_dialogue_script_base = 7; g_dialogue_pc = 77; memset(g_dialogue_script, 0xee, 4096);
        nex = 0; EX(g_dialogue_script, 4096); EX(&g_dialogue_pc, 4);
        logreset(); t_line("load_script.%d index=%d words=%d", c, ia[c], na[c]);
        RUN("dialogue_load_script", dialogue_load_script(ia[c]));
        t_line("  pc=%d script crc=%08lx first=%02x%02x last=%02x next=%02x", g_dialogue_pc, t_crc(0, g_dialogue_script, 4096), g_dialogue_script[0], g_dialogue_script[1],
               na[c] ? g_dialogue_script[na[c] * 2 - 1] : 0, g_dialogue_script[na[c] * 2]);
    }

    /* ---- gfx_draw_text_wrapped */
    {
        static const char *tx[] = { "", "hello", "one two three four five six seven eight nine ten", "a   b   c d", "abc ", "ab\001cd ef",
                                    "The quick brown fox jumps over the lazy dog and runs", "x" };
        static const int mw[] = { 60, 75, 90, 130, 400 };
        for (i = 0; i < 8; i++) for (a = 0; a < 2; a++) {
            for (b = 0; b < 5; b++) {
                char s[120]; int r, nl;
                strcpy(s, tx[i]); logreset(); fk_log = (b == 1 && i != 3 && i != 6 && i != 7);   /* log the calls of one width per string */
                nex = 0; EX(s, 0);
                RUN("gfx_draw_text_wrapped", r = gfx_draw_text_wrapped(a, 10 + b, 20, 11, mw[b], s, i & 1));
                nl = r;
                t_line("wrap.s%d.c%d.w%d lines=%d calls=%d crc=%08lx string=%08lx", i, a, mw[b], nl, fk_ncalls, fk_crc, t_crc(0, s, strlen(tx[i]) + 1));
                fk_log = 1;
            }
        }
    }

    /* ---- dialogue_expand_alternatives: all 16 combinations of live members (status bits 0xc000 clear) x texts, n = 40 */
    {
        static const char *tx[] = { "plain text", "[Him|Her] there", "a [x|y] b [zz|w] c", "[|only]", "[one|]end", "tail [p|q]" };
        for (k = 0; k < 16; k++) for (i = 0; i < 6; i++) {
            for (j = 0; j < 4; j++) g_party[j].status = (unsigned short)((k >> j & 1) ? (j & 1 ? 0x8000 : 0x4000) : 0x0100);
            memset(out, 0x55, sizeof out);
            nex = 0; EX(out, 80);
            RUN("dialogue_expand_alternatives", dialogue_expand_alternatives((unsigned char *)tx[i], out, 40));
            t_line("expand.k%02d.t%d \"%s\" tail=%02x%02x", k, i, (char *)out, out[40], out[41]);
            if (out[40] != 0x55 || out[79] != 0x55) bad++;
        }
        for (j = 0; j < 4; j++) g_party[j].status = 0;
    }

    /* ---- dialogue_load_answers: 16 combinations of used / unused answer slots */
    g_dialogue_text_base = 500;
    for (k = 0; k < 16; k++) {
        for (j = 0; j < 4; j++) { g_dialogue_answers[j].id = (unsigned short)((k >> j & 1) ? 0xffff : 30 + j * 5); g_dialogue_answers[j].pad = 9; }
        memset(g_dialogue_answer_text, 0x66, 1024); g_dialogue_answer_count = 99; g_dialogue_pc = 5; strcpy((char *)fk_file, "x");
        nex = 0; EX(g_dialogue_answer_text, 1024); EX(&g_dialogue_answer_count, 4); EX(g_text_buf, 177);
        logreset(); fk_log = (k == 0 || k == 5);
        RUN("dialogue_load_answers", dialogue_load_answers());
        t_line("answers.k%02d count=%d text=%08lx a0=\"%s\" a1=\"%s\" a3=\"%s\"", k, g_dialogue_answer_count, t_crc(0, g_dialogue_answer_text, 1024),
               (char *)g_dialogue_answer_text, (char *)g_dialogue_answer_text + 256, (char *)g_dialogue_answer_text + 768);
        fk_log = 1;
    }

    /* ---- dialogue_draw_answers: sel -1..3 x all 0 / 1 with answers 0, 2, 3 used */
    g_res_base_dialogue = 100; g_draw_page = 1;
    for (j = 0; j < 4; j++) g_dialogue_answers[j].id = (unsigned short)(j == 1 ? 0xffff : 40 + j);
    for (j = 0; j < 4; j++) { sprintf((char *)g_dialogue_answer_text + j * 256, "answer %d text", j); }
    for (i = -1; i < 4; i++) for (a = 0; a < 2; a++) {
        logreset(); nex = 0; fk_log = 1; t_line("draw_answers.sel%d.all%d", i, a);
        RUN("dialogue_draw_answers", dialogue_draw_answers(i, a));
    }

    /* ---- dialogue_select_variant: every condition code against characters of the table, first hit wins, no hit -> terminator's target */
    {
        unsigned char *rec;
        for (c = 0; c < 0x24; c++) {
            crc = 0; h = 0;
            for (k = 0; k < 40; k++) {
                int r, pc0; t_seed(c * 1000 + k);
                g_dialogue_speaker = k & 3; rec = (unsigned char *)&g_party[g_dialogue_speaker];
                memset(rec, 0, sizeof g_party[0]);
                rec[0x1a] = (unsigned char)t_rand_n(7); rec[0x14] = (unsigned char)t_rand_n(7); rec[0x13] = (unsigned char)t_rand_n(3);
                rec[0x15] = (unsigned char)(t_rand_n(7) - 1); rec[0x16] = (unsigned char)(t_rand_n(7) - 1); rec[0x17] = (unsigned char)(t_rand_n(7) - 1);
                { static const unsigned char v[] = { 0, 5, 9, 10, 11, 16, 17, 18 }; int q; for (q = 0; q < 6; q++) rec["\x3d\x33\x39\x35\x37\x3b"[q] & 255] = v[t_rand_n(8)]; }
                SW(0) = (unsigned short)c; SW(1) = 100; SW(2) = (unsigned short)(c == 0x10 ? 0x11 : 0x21); SW(3) = 200; SW(4) = 0x21; SW(5) = 300; SW(6) = 0x21; SW(7) = 400;
                g_dialogue_pc = 0; nex = 0; EX(&g_dialogue_pc, 4);
                RUN("dialogue_select_variant", r = dialogue_select_variant());
                crc = t_crc_long(crc, r); h = t_crc_long(h, g_dialogue_pc); pc0 = g_dialogue_pc;
                if (k < 3) t_line("variant.c%02x.k%d -> %d pc=%d", c, k, r, pc0);
            }
            t_line("variant.c%02x crc=%08lx pc crc=%08lx", c, crc, h);
        }
        /* the terminator is found after several non-matching conditions: pc counts words in pairs */
        memset(&g_party[0], 0, sizeof g_party[0]); g_dialogue_speaker = 0;
        SW(0) = 0x1f; SW(1) = 11; SW(2) = 0x20; SW(3) = 22; SW(4) = 0x21; SW(5) = 33; g_dialogue_pc = 0;    /* race 0: 0x1f is c[0x13] == 0 */
        a = dialogue_select_variant(); t_line("variant.multi -> %d pc=%d", a, g_dialogue_pc);
        g_dialogue_pc = 2; a = dialogue_select_variant(); t_line("variant.from2 -> %d pc=%d", a, g_dialogue_pc);
        memset(&g_party[0], 0, sizeof g_party[0]);
    }

    /* ---- snd_play_voice */
    logreset(); snd_play_voice(77); snd_play_voice(-1);

    /* ---- party_load_npc_template: class combinations, template of slot t copied to member who */
    {
        static const int cl[][3] = { { 0, -1, -1 }, { 1, -1, -1 }, { 4, -1, -1 }, { 3, -1, -1 }, { 0, 3, -1 }, { 0, -1, 3 }, { 5, 4, -1 }, { 2, 5, 4 }, { 1, 3, 4 }, { 3, 3, 3 }, { 0, 5, -1 } };
        for (i = 0; i < 11; i++) {
            int who = i % 4, t = i % 10;
            t_seed(i + 77);
            for (k = 0; k < 5840; k++) g_npc_member_templates[k] = (unsigned char)t_rand_n(256);
            { struct party_member *m = (struct party_member *)(g_npc_member_templates + t * 0x248); for (j = 0; j < 3; j++) { m->cls[j] = (signed char)cl[i][j]; m->level[j] = (short)(3 + j + i); } m->status = 0x0100; }
            for (k = 0; k < (int)sizeof g_party; k++) ((unsigned char *)g_party)[k] = (unsigned char)t_rand_n(256);
            fk_thac0 = 30 + i; g_dialogue_pc = 9; SW(9) = (unsigned short)t;
            nex = 0; EX(&g_party[who], sizeof g_party[0]); EX(&g_dialogue_pc, 4); EX(g_dialogue_script, 0);
            logreset();
            t_line("npc_template.%d who=%d tmpl=%d classes %d %d %d", i, who, t, cl[i][0], cl[i][1], cl[i][2]);
            RUN("party_load_npc_template", party_load_npc_template(who));
            t_line("  pc=%d rec crc=%08lx thac0=%d caster=%d status=%04x inv0=%04x run-time part crc=%08lx level0=%d", g_dialogue_pc, t_crc(0, &g_party[who], 0x248), g_party[who].thac0,
                   g_party[who].caster, g_party[who].status, (unsigned short)g_party[who].inv[0], t_crc(0, &g_party[who].hand_cooldown, 0x248 - 0x10b), g_party[who].level[0]);
            t_line("  calls=%d crc=%08lx", fk_ncalls, fk_crc);
        }
    }

    /* ---- party_find_npc */
    {
        static const char *nm[] = { "IRMGARDE", "VUKO", "ALPHA", "IRMGARDE" }; static const unsigned short st[] = { 0x80, 0, 0x80, 0x4080 };
        for (j = 0; j < 4; j++) { memset(&g_party[j], 0, 0x248); strcpy(g_party[j].name, nm[j]); g_party[j].status = st[j]; }
        t_line("find_npc IRMGARDE=%d VUKO=%d ALPHA=%d ZZZ=%d \"\"=%d", party_find_npc("IRMGARDE"), party_find_npc("VUKO"), party_find_npc("ALPHA"), party_find_npc("ZZZ"), party_find_npc(""));
        g_party[0].status = 0; t_line("find_npc after clearing member 0: %d", party_find_npc("IRMGARDE"));
        g_party[3].status = 0; t_line("find_npc none flagged: %d", party_find_npc("IRMGARDE"));
        g_party[2].status = 0x80; t_line("find_npc ALPHA flagged: %d", party_find_npc("ALPHA"));
        for (j = 0; j < 4; j++) memset(&g_party[j], 0, 0x248);
    }

    /* ---- npc_leave_farewell: the ten named NPCs alive / dead, and a stranger */
    for (i = 0; i < 11; i++) for (a = 0; a < 2; a++) {
        memset(&g_party[1], 0, 0x248); if (i < 10) strcpy(g_party[1].name, P32_GET(g_named_npc_table[i].name)); else strcpy(g_party[1].name, "NOBODY");
        g_party[1].status = (unsigned short)(a ? 0x4080 : 0x0080); g_speech_voice = -5; memset(fk_flags, 0, 256);
        nex = 0; EX(&g_speech_voice, 4); logreset();
        t_line("farewell.%d.%s %s", i, i < 10 ? P32_GET(g_named_npc_table[i].name) : "NOBODY", a ? "dead" : "alive");
        RUN("npc_leave_farewell", npc_leave_farewell(1));
        { char w[200]; w[0] = 0; for (k = 0; k < 256; k++) if (fk_flags[k]) sprintf(w + strlen(w), " %d", k); t_line("  voice=%d flags set:%s", g_speech_voice, w); }
    }
    memset(&g_party[1], 0, 0x248);

    /* ---- npc_store_template: a member named like template k is stored there, its pack cleared to -1 */
    for (i = 0; i < 12; i++) {
        int who = i % 4, tk = i < 10 ? i : -1;
        t_seed(i * 5 + 1);
        for (k = 0; k < 5840; k++) g_npc_member_templates[k] = (unsigned char)t_rand_n(256);
        for (k = 0; k < 10; k++) { sprintf((char *)g_npc_member_templates + k * 0x248, "TM%d", k); }
        for (k = 0; k < 0x248; k++) ((unsigned char *)&g_party[who])[k] = (unsigned char)t_rand_n(256);
        if (i == 10) strcpy(g_party[who].name, "TM3 "); else if (i == 11) strcpy(g_party[who].name, "ZZ"); else sprintf(g_party[who].name, "TM%d", i);
        nex = 0; if (tk >= 0) EX(g_npc_member_templates + tk * 0x248, 0x248); else if (i == 10) EX(g_npc_member_templates, 0);
        h = t_crc(0, g_npc_member_templates, 5840);
        RUN("npc_store_template", npc_store_template(who));
        t_line("store_template.%d who=%d changed=%d tmpl crc=%08lx pack=%02x%02x..%02x", i, who, h != t_crc(0, g_npc_member_templates, 5840),
               t_crc(0, g_npc_member_templates, 5840), g_npc_member_templates[tk >= 0 ? tk * 0x248 + 0x40 : 0x40], g_npc_member_templates[tk >= 0 ? tk * 0x248 + 0x41 : 0x41],
               g_npc_member_templates[tk >= 0 ? tk * 0x248 + 0x69 : 0x69]);
        if (tk >= 0) t_line("  neighbour byte after the pack: %02x, name still %s", g_npc_member_templates[tk * 0x248 + 0x6a], (char *)g_npc_member_templates + tk * 0x248);
    }
    memset(&g_party[0], 0, sizeof g_party); memset(g_npc_member_templates, 0, 5840);

    /* ---- party_drop_pack: slots 0..20, -1 and 0xa6 skipped, identified flag from party_slot_identified */
    for (i = 0; i < 2; i++) {
        int who = 2 + i;
        for (k = 0; k < 21; k++) { g_party[who].inv[k] = (short)(k % 5 == 0 ? -1 : k % 7 == 3 ? 0xa6 : 100 + k); fk_slot_ident[who][k] = k & 1; }
        g_party_x = 0x48000 + i; g_party_y = 0x38000 + i; nex = 0; logreset();
        t_line("drop_pack.%d", who); RUN("party_drop_pack", party_drop_pack(who));
        t_line("  inventory unchanged: %d", (int)(g_party[who].inv[1] == 101));
    }
    memset(&g_party[0], 0, sizeof g_party);

    /* ---- party_receive_handed_items */
    for (i = 0; i < 4; i++) {
        int who = i;
        for (k = 0; k < 22; k++) g_handover_items[k] = (short)(k % 4 == 1 ? -1 : k % 6 == 2 ? 0xa6 : 200 + k);
        g_handover_ident_bits = 0x155555 << (i & 1);
        for (k = 0; k < 21; k++) g_party[who].inv[k] = (short)(i < 2 ? (k < 12 && k % 3 ? 9 : -1) : (k < 12 ? 9 : -1));      /* i = 2, 3: no free slot in the first twelve */
        if (i == 3) for (k = 0; k < 12; k++) g_party[who].inv[k] = (short)(k == 11 ? -1 : 9);
        g_party_x = 0x48000; g_party_y = 0x38000; nex = 0; EX(&g_party[who].inv[0], 24); logreset();
        t_line("receive.%d who=%d bits=%x", i, who, g_handover_ident_bits);
        RUN("party_receive_handed_items", party_receive_handed_items(who));
        { char w[200]; w[0] = 0; for (k = 0; k < 12; k++) sprintf(w + strlen(w), " %d", g_party[who].inv[k]); t_line("  inv:%s", w); }
    }
    memset(&g_party[0], 0, sizeof g_party); memset(fk_slot_ident, 0, sizeof fk_slot_ident);

    /* ---- party_give_item */
    {
        static const int items[] = { 0x90, 0x78, 0x78, 0x9b, 0x9b, 0x55, 0x55, 0x55, 0x55, 0x55 };
        static const int held[] = { -1, -1, 5, -1, -1, -1, 5, 5, 5, 5 };
        static const int flg[][2] = { { 0, 0 }, { 0, 0 }, { 1, 0 }, { 0, 0 }, { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } };
        static const int layout[] = { 0, 0, 0, 0, 0, 0, 0, 1, 2, 3 };    /* 1: member 0 gone, 2: member 0 full, 3: all gone / full */
        for (i = 0; i < 10; i++) {
            memset(&g_party[0], 0, sizeof g_party); memset(fk_slot_ident, 0, sizeof fk_slot_ident); memset(fk_flags, 0, 256);
            for (j = 0; j < 4; j++) for (k = 0; k < 21; k++) g_party[j].inv[k] = (short)(i >= 6 ? 9 : -1);
            if (i >= 6) { g_party[(layout[i] == 2 ? 1 : 2)].inv[5] = -1; }
            if (layout[i] == 1) { g_party[0].status = 0x8000; g_party[0].inv[2] = -1; }
            if (layout[i] == 2) { for (j = 0; j < 12; j++) g_party[0].inv[j] = 9; g_party[0].inv[15] = -1; }
            if (layout[i] == 3) { for (j = 0; j < 4; j++) { g_party[j].status = (unsigned short)(j % 2 ? 0x8000 : 0); } g_party[0].inv[3] = -1; g_party[0].inv[14] = -1; }
            if (i == 5) { g_party[0].inv[0] = 1; g_party[0].inv[1] = 2; }
            fk_flags[0x58] = (unsigned char)flg[i][0]; fk_flags[0x59] = (unsigned char)flg[i][1]; g_held_item = (short)held[i]; g_party_x = 0x48000; g_party_y = 0x38000;
            nex = 0; EX(&g_party, sizeof g_party); EX(&g_held_item, 2); EX(fk_slot_ident, 0); logreset();
            t_line("give_item.%d item=%x held=%d flags 58=%d 59=%d layout=%d", i, items[i], held[i], flg[i][0], flg[i][1], layout[i]);
            RUN("party_give_item", party_give_item(items[i]));
            { char w[100]; w[0] = 0; for (j = 0; j < 4; j++) for (k = 0; k < 21; k++) if (g_party[j].inv[k] == items[i] || g_party[j].inv[k] == 0x94) sprintf(w + strlen(w), " m%d.s%d=%d", j, k, g_party[j].inv[k]); t_line("  held=%d placed:%s party crc=%08lx", g_held_item, w, t_crc(0, g_party, sizeof g_party)); }
        }
        memset(&g_party[0], 0, sizeof g_party); g_held_item = -1;
    }

    /* ---- item_drop_at_party */
    g_party_x = 0x12345; g_party_y = 0x6789a; logreset(); nex = 0; RUN("item_drop_at_party", item_drop_at_party(0x2c));

    /* ---- dialogue_add_answer / dialogue_remove_answer */
    g_dialogue_text_base = 500;
    for (c = 0; c < 8; c++) {
        int mode = c & 1, nused = c >> 1;
        for (j = 0; j < 4; j++) { g_dialogue_answers[j].id = (unsigned short)(j < nused ? 70 + j : 0xffff); g_dialogue_answers[j].pad = (unsigned short)(80 + j); }
        g_dialogue_pc = 3; SW(3) = 111; SW(4) = 222; SW(5) = 333; memset(g_dialogue_answer_text, 0, 1024);
        nex = 0; EX(g_dialogue_answers, 16); EX(&g_dialogue_pc, 4); EX(g_dialogue_answer_text, 1024); EX(&g_dialogue_answer_count, 4); EX(g_text_buf, 177); logreset(); fk_log = 0;
        RUN("dialogue_add_answer", dialogue_add_answer(mode));
        t_line("add_answer.mode%d.used%d pc=%d ans=%04x/%04x %04x/%04x %04x/%04x %04x/%04x count=%d calls=%d", mode, nused, g_dialogue_pc, g_dialogue_answers[0].id, g_dialogue_answers[0].pad,
               g_dialogue_answers[1].id, g_dialogue_answers[1].pad, g_dialogue_answers[2].id, g_dialogue_answers[2].pad, g_dialogue_answers[3].id, g_dialogue_answers[3].pad,
               g_dialogue_answer_count, fk_ncalls);
        fk_log = 1;
    }
    for (c = 0; c < 6; c++) {
        static const int want[] = { 70, 71, 73, 72, 99, 70 };
        for (j = 0; j < 4; j++) { g_dialogue_answers[j].id = (unsigned short)(70 + j); g_dialogue_answers[j].pad = (unsigned short)(80 + j); }
        if (c == 5) g_dialogue_answers[3].id = 0xffff;
        g_dialogue_pc = 6; SW(6) = (unsigned short)want[c]; g_dialogue_answer_count = 4;
        nex = 0; EX(g_dialogue_answers, 16); EX(&g_dialogue_pc, 4); EX(g_dialogue_answer_text, 1024); EX(&g_dialogue_answer_count, 4); EX(g_text_buf, 177); fk_log = 0; logreset();
        RUN("dialogue_remove_answer", dialogue_remove_answer());
        t_line("remove_answer.%d id=%d pc=%d ans=%04x/%04x %04x/%04x %04x/%04x %04x/%04x count=%d", c, want[c], g_dialogue_pc, g_dialogue_answers[0].id, g_dialogue_answers[0].pad,
               g_dialogue_answers[1].id, g_dialogue_answers[1].pad, g_dialogue_answers[2].id, g_dialogue_answers[2].pad, g_dialogue_answers[3].id, g_dialogue_answers[3].pad, g_dialogue_answer_count);
        fk_log = 1;
    }
    for (j = 0; j < 4; j++) g_dialogue_answers[j].id = 0xffff;

    /* ---- dialogue_hide_monsters: record of 0x16 bytes: flags int at +0xb (bit 1 = hidden), type +0xe, hp +0x12 */
    for (c = 0; c < 6; c++) {
        static const unsigned short id[] = { 0xffff, 0x18, 7, 0x29, 0x2a, 0x29 };
        g_level_header.n_monsters = (short)(c == 5 ? 0 : 8);
        for (k = 0; k < 8; k++) {
            unsigned char *m = g_monsters + k * 0x16; memset(m, 0, 0x16);
            *(unsigned short *)(m + 0xe) = (unsigned short)(k % 4 == 0 ? 0x18 : k % 4 == 1 ? 7 : k % 4 == 2 ? 0x2a : 0x29); *(unsigned short *)(m + 0x12) = (unsigned short)(50 + k);
            if (k == 2 || k == 5) m[0xb] = 2;                      /* already hidden */
            if (k == 4) m[0xb] = 1;
        }
        g_dialogue_pc = 4; SW(4) = id[c]; nex = 0; EX(g_monsters, 8 * 0x16); EX(&g_dialogue_pc, 4);
        RUN("dialogue_hide_monsters", dialogue_hide_monsters());
        { char w[200]; w[0] = 0; for (k = 0; k < 8; k++) sprintf(w + strlen(w), " %d/%d", g_monsters[k * 0x16 + 0xb], *(unsigned short *)(g_monsters + k * 0x16 + 0x12)); t_line("hide_monsters.%d id=%x n=%d pc=%d:%s", c, id[c], g_level_header.n_monsters, g_dialogue_pc, w); }
    }
    memset(g_monsters, 0, sizeof g_monsters); g_level_header.n_monsters = 0;

    /* ---- dialogue_draw_frame_corners, dialogue_draw_screen_frame */
    g_res_base_dialogue = 100; g_draw_page = 1; fk_ahp[0] = 10;
    logreset(); t_line("frame_corners"); RUN("dialogue_draw_frame_corners", dialogue_draw_frame_corners());
    memset(&g_party[0], 0, sizeof g_party); for (j = 0; j < 4; j++) g_party[j].status = 0x8000;
    logreset(); t_line("screen_frame (all members gone)"); RUN("dialogue_draw_screen_frame", dialogue_draw_screen_frame());

    /* ---- item_count_in_container / party_has_all_item_pieces */
    memset(itemtab, 0, sizeof itemtab);
    itemtab[10 * 0x41 + 0x2f] = 1; itemtab[10 * 0x41 + 0x31] = 3;       /* item 10: container type 3 (slots A) */
    itemtab[12 * 0x41 + 0x2f] = 1; itemtab[12 * 0x41 + 0x31] = 4;       /* item 12: container type 4 (slots B) */
    itemtab[13 * 0x41 + 0x2f] = 2; itemtab[13 * 0x41 + 0x31] = 3;       /* item 13: not a container, sub 3 */
    memset(g_container_types, 0, sizeof g_container_types);
    g_container_types[3].capacity = 3; P32_SET(g_container_types[3].slots, slotsA); g_container_types[4].capacity = 4; P32_SET(g_container_types[4].slots, slotsB);
    slotsA[0] = 11; slotsA[1] = 12; slotsA[2] = -1; slotsB[0] = 0x75; slotsB[1] = 13; slotsB[2] = 0x75; slotsB[3] = 12 + 0 * 1;   /* B holds a pointer back to item 12: no, 12 contains itself -> avoid */
    slotsB[3] = -1;
    for (c = 0; c < 7; c++) {
        static const int pa[] = { 0x75, 0x75, 10, 10, 12, 13, 11 }, pb[] = { 0x75, 5, 0x75, 11, 0x75, 0x75, 11 };
        g_piece_count = 0; nex = 0; EX(&g_piece_count, 4);
        RUN("item_count_in_container", item_count_in_container((short)pa[c], (short)pb[c]));
        t_line("count_in_container.%d a=%d b=%d -> %d", c, pa[c], pb[c], g_piece_count);
    }
    g_container_types[3].capacity = 2;
    g_piece_count = 0; item_count_in_container(10, 0x75); t_line("count_in_container capacity 2 -> %d", g_piece_count);
    g_container_types[3].capacity = 3; slotsA[2] = 10 + 0; slotsA[2] = 11;
    for (c = 0; c < 6; c++) {
        /* members: 0 holds item 10 (container) and a loose piece, 1 gone, 2 holds item 12, 3 loose pieces; piece target is item 0x75 */
        memset(&g_party[0], 0, sizeof g_party); for (j = 0; j < 4; j++) for (k = 0; k < 21; k++) g_party[j].inv[k] = -1;
        g_party[0].inv[0] = 10; g_party[0].inv[4] = 0x75; g_party[2].inv[1] = 12;
        g_party[1].status = (unsigned short)(c == 1 ? 0x8000 : 0); g_party[1].inv[0] = 12;
        for (k = 0; k < c * 2; k++) g_party[3].inv[k + 1] = 0x75;
        if (c == 5) g_party[3].status = 0x8000;
        g_held_item = (short)(c == 0 ? -1 : c == 2 ? 10 : 7); fk_holds_a = c == 3 ? 7 : c == 2 ? 10 : -2;
        { int r; nex = 0; EX(&g_piece_count, 4); RUN("party_has_all_item_pieces", r = party_has_all_item_pieces());
          t_line("all_pieces.%d held=%d -> %d count=%d", c, g_held_item, r, g_piece_count); }
    }
    /* exactly 15 pieces */
    memset(&g_party[0], 0, sizeof g_party); for (j = 0; j < 4; j++) for (k = 0; k < 21; k++) g_party[j].inv[k] = -1;
    for (k = 0; k < 15; k++) g_party[k / 8].inv[k % 8] = 0x75;
    g_held_item = -1; a = party_has_all_item_pieces(); t_line("all_pieces 15 loose -> %d count=%d", a, g_piece_count);
    g_party[0].inv[0] = -1; a = party_has_all_item_pieces(); t_line("all_pieces 14 loose -> %d count=%d", a, g_piece_count);
    g_held_item = 7; fk_holds_a = 7; a = party_has_all_item_pieces(); t_line("all_pieces 14 loose + held -> %d count=%d", a, g_piece_count);
    g_held_item = -1; fk_holds_a = -2; memset(&g_party[0], 0, sizeof g_party);

    /* ---- dialogue_draw_party_panel: statuses, sex / face / possessed, hp bar lengths, greyed, icons */
    g_res_base_portraits = 1000; g_res_base_dialogue = 100; g_draw_page = 0;
    for (c = 0; c < 4; c++) {
        static const unsigned short st[4][4] = { { 0, 0x100, 0x4000, 0x8000 }, { 0x8000, 0x8000, 0x8000, 0 }, { 0, 0, 0, 0 }, { 0x4100, 0x0100, 0x8000, 0x4000 } };
        static const short hpm[4][4] = { { 100, 100, 100, 100 }, { 30, 30, 30, 200 }, { 7, 20, 80, 120 }, { 50, 50, 50, 50 } };
        static const int ahp[4][4] = { { 100, 90, 0, 0 }, { 0, 0, 0, 5 }, { 7, 1, 80, 119 }, { 50, 25, 0, 0 } };
        for (j = 0; j < 4; j++) {
            memset(&g_party[j], 0, 0x248); g_party[j].status = st[c][j]; g_party[j].hp_max = hpm[c][j]; g_party[j].sex = (unsigned char)(j & 1); g_party[j].face = (unsigned char)(j == 2 ? 0xfe : j + 3);
            fk_ahp[j] = ahp[c][j]; fk_icon[j] = (j + c) % 3; g_dialogue_member_greyed[j] = (c == 3 && j == 1) || (c == 2 && j == 0);
        }
        logreset(); nex = 0; t_line("party_panel.%d", c); RUN("dialogue_draw_party_panel", dialogue_draw_party_panel());
    }
    /* effective hit points above the maximum (a full bar of colour 0x1b): member 0 at 120 of 100, member 1 at exactly 0x14 of 0x50 (4.S6) */
    for (j = 0; j < 4; j++) {
        memset(&g_party[j], 0, 0x248); g_party[j].status = (unsigned short)(j < 2 ? 0 : 0x8000); g_party[j].hp_max = (short)(j == 1 ? 0x50 : 100);
        fk_ahp[j] = j == 0 ? 120 : 0x14; fk_icon[j] = 1; g_dialogue_member_greyed[j] = 0;
    }
    logreset(); nex = 0; t_line("party_panel.4"); RUN("dialogue_draw_party_panel", dialogue_draw_party_panel());
    memset(&g_party[0], 0, sizeof g_party); memset(g_dialogue_member_greyed, 0, 16);

    /* ---- story_dissolve_fixture_4e: the first 0x4e entity is removed and five items dropped at its position */
    for (c = 0; c < 4; c++) {
        g_level_header.n_fixtures = (short)(c == 3 ? 0 : 6);
        for (k = 0; k < 7; k++) { unsigned char *m = g_fixtures + k * 0x16; memset(m, k + 1, 0x16); *(unsigned short *)(m + 0xe) = (unsigned short)(c == 1 && k == 5 ? 0x4e : (c == 0 && k >= 2 && k <= 3) || (c == 2 && k == 0) ? 0x4e : 0x10 + k); }
        nex = 0; EX(g_fixtures, 7 * 0x16); logreset();
        t_line("dissolve.%d n=%d", c, g_level_header.n_fixtures);
        RUN("story_dissolve_fixture_4e", story_dissolve_fixture_4e());
        { char w[120]; w[0] = 0; for (k = 0; k < 7; k++) sprintf(w + strlen(w), " %02x/%x", g_fixtures[k * 0x16], *(unsigned short *)(g_fixtures + k * 0x16 + 0xe)); t_line("  entities:%s", w); }
    }
    g_level_header.n_fixtures = 0;
    t_check("writes outside the declared sets", bad, 0);
    return t_done();
}
