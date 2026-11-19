/* Class 3 characterisation test of the dialogue module m23f70 of CODE.2 (docs/REFACTOR.md, section 5.7): the script interpreter
   script_step (every opcode, with small script fixtures built as arrays of 16-bit words) and the functions that run the
   conversation and wait for the mouse: dialogue_say_line, dialogue_run_timers, dialogue_call_script, dialogue_goto_script,
   dialogue_speak_answer, party_npc_join, dialogue_choose_member_to_drop, dialogue_answer_menu, dialogue_play,
   dialogue_start_encounter.  From the unmodified object build/CODE2/cc/M23F70.OBJ with the logging fakes of tests/unit/f_dlg.c
   (drawing, sound, files, quest flags: no game logic); the mouse is scripted (value returned per poll and the position that the
   driver's hook stores in the real g_mouse record), the clock (pf_ticks) is a variable, rand() is the C library's with a fixed
   seed.  Output per case: return value, script counter, the changed dialogue state, the ordered log of calls with arguments.
   Notes (not asserted):
   - dialogue_answer_menu tests the pointer row with `y < 0x17 && y > 0x129`, which can never be true: the row is never checked;
   - script_step opcode 2 (say line) and the others index the script from 1: a script word S[pc - 1] holds the voice index. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
/* covers: script_step dialogue_say_line dialogue_run_timers dialogue_call_script dialogue_goto_script dialogue_speak_answer party_npc_join dialogue_choose_member_to_drop dialogue_answer_menu dialogue_play dialogue_start_encounter */
extern int script_step(void), dialogue_choose_member_to_drop(void);
extern void dialogue_say_line(void), dialogue_run_timers(void), dialogue_call_script(int), dialogue_goto_script(int), dialogue_speak_answer(int),
    party_npc_join(void), dialogue_answer_menu(void), dialogue_play(void), dialogue_start_encounter(int);

extern struct party_member g_party[4];
extern unsigned char g_npc_member_templates[5840];
extern unsigned char g_dialogue_script[4096], g_dialogue_answer_text[1024], g_fixtures[450 * 0x16];
extern unsigned char g_dialogue_in_call, g_dialogue_menu_active, g_dialogue_done, g_dialogue_abort, g_dialogue_text_remap[256];
extern struct { int a, b, c; } g_dialogue_timers[5];
extern struct { unsigned short id, pad; } g_dialogue_answers[4];
extern short g_handover_items[22], g_held_item, g_cursor_busy, g_mouse_col;
extern unsigned char g_held_item_flag, g_opt_sound, g_world_active, g_ui_screen, g_spellpanel_open[1], g_portrait_dirty[1], g_portrait_dirty_1[1];
extern unsigned short g_level_map[128 * 128];
extern char g_text_buf[177];
extern int g_handover_ident_bits, g_piece_count, g_dialogue_pc, g_dialogue_script_base, g_res_base_dialogue, g_res_base_portraits, g_dialogue_text_base,
    g_dialogue_answer_count, g_dialogue_speaker, g_dialogue_member_greyed[4], g_speech_voice, g_party_x, g_party_y, g_party_facing, g_draw_page,
    g_dialogue_local_flags, g_dialogue_picture_base, g_dialogue_voice_base, g_dialogue_id, g_snd_base_dialogue, g_snd_base_script, g_snd_sfx_ready,
    g_pending_story_event, g_move_panel_active, g_view_zone_active, g_spellpanel_member[1];
extern struct cursor_state g_cursor; extern unsigned char g_dialogue_text_remap_hi;
extern unsigned char t_stubdata_lo, t_stubdata_hi;
extern int fk_log, fk_ncalls, fk_has_item, fk_holds_a, fk_slot_ident[4][21], fk_ticks, fk_mouse_seq[48], fk_mouse_n, fk_mouse_i, fk_mouse_calls, fk_mouse_end,
    fk_play_seq[16], fk_play_n, fk_play_i;
extern unsigned long fk_crc; extern unsigned char fk_flags[256], fk_file[512], *fk_tint, *fk_remap; extern void (*fk_poll_hook)(int);
extern unsigned char g_status_tint_0_2[];

struct mouse_state g_mouse;                         /* the real record is 9 bytes: defined here instead of a (2-byte) data stub */
static int ms_x[48], ms_y[48];                      /* position the poll with this index reports */
static void hook(int i) { g_mouse.x = (short)ms_x[i % 48]; g_mouse.y = (short)ms_y[i % 48]; g_mouse.buttons = (short)(i < fk_mouse_n ? fk_mouse_seq[i] : 0); g_mouse_col = g_mouse.y; }
static void mouse(int n, const int *v)   /* n triples: poll value, x, y */
{
    int i;
    for (i = 0; i < n; i++) { fk_mouse_seq[i] = v[i * 3]; ms_x[i] = v[i * 3 + 1]; ms_y[i] = v[i * 3 + 2]; }
    fk_mouse_n = n; fk_mouse_i = 0; fk_mouse_calls = 0; fk_poll_hook = hook; fk_mouse_end = 0;
}

static unsigned char *blo, *bhi;
static t_span ex[64]; static int nex, bad;
#define EX(ptr, len) do { ex[nex].p = (ptr); ex[nex].n = (len); nex++; } while (0)
static void broad(void)
{
    nex = 0;
    EX(g_dialogue_answers, 16); EX(&g_dialogue_answer_count, 4); EX(&g_dialogue_text_base, 4); EX(&g_dialogue_picture_base, 4); EX(&g_dialogue_voice_base, 4);
    EX(&g_dialogue_local_flags, 4); EX(&g_dialogue_pc, 4); EX(&g_dialogue_done, 1); EX(&g_dialogue_abort, 1); EX(&g_dialogue_in_call, 1); EX(&g_dialogue_menu_active, 1);
    EX(&g_dialogue_speaker, 4); EX(g_dialogue_member_greyed, 16); EX(&g_draw_page, 4); EX(&g_cursor_busy, 2); EX(&g_held_item, 2); EX(&g_party, sizeof g_party);
    EX(g_text_buf, 177); EX(g_dialogue_answer_text, 1024); EX(g_dialogue_timers, sizeof g_dialogue_timers); EX(&g_piece_count, 4); EX(g_handover_items, 44);
    EX(&g_handover_ident_bits, 4); EX(&g_world_active, 1); EX(&g_ui_screen, 1); EX(&g_move_panel_active, 2); EX(&g_view_zone_active, 2); EX(&g_pending_story_event, 4);
    EX(&g_party_x, 4); EX(&g_party_y, 4); EX(&g_party_facing, 4); EX(g_dialogue_text_remap, 256); EX(g_spellpanel_open, 1); EX(g_portrait_dirty, 1); EX(g_portrait_dirty_1, 1);
    EX(&g_speech_voice, 4); EX(g_dialogue_script, 4096); EX(g_npc_member_templates, 5840); EX(&g_mouse_col, 2); EX(&g_cursor, 8); EX(&g_dialogue_text_remap_hi, 1); EX(&g_dialogue_id, 4);
}
static unsigned long snap(void)
{
    return t_crc_except(&t_stubdata_lo, &t_stubdata_hi, ex, nex) ^ (t_crc_except(blo, bhi, ex, nex) * 3) ^
           (t_crc_except(&g_dialogue_in_call, &g_dialogue_menu_active + 1, ex, nex) * 5);
}
#define RUN(label, stmt) do { unsigned long b_ = snap(); stmt; if (snap() != b_) { bad++; t_line("  !! %s wrote outside its declared set", label); } } while (0)
#define SW(i) (((unsigned short *)g_dialogue_script)[i])
static void logreset(void) { fk_ncalls = 0; fk_crc = 0; }

static void reset(void)
{
    int j, k;
    memset(g_dialogue_script, 0, 4096); memset(fk_flags, 0, 256); memset(&g_party, 0, sizeof g_party); memset(g_dialogue_answer_text, 0, 1024);
    for (j = 0; j < 4; j++) { g_dialogue_answers[j].id = (unsigned short)(0x100 + j); g_dialogue_answers[j].pad = (unsigned short)(0x200 + j); g_party[j].hp_max = 20; for (k = 0; k < 21; k++) g_party[j].inv[k] = -1; }
    for (j = 0; j < 5; j++) { g_dialogue_timers[j].a = -1; g_dialogue_timers[j].b = 0; g_dialogue_timers[j].c = 0; }
    g_dialogue_answer_count = 4; g_dialogue_text_base = 500; g_dialogue_picture_base = 3; g_dialogue_voice_base = 40; g_dialogue_local_flags = 0xa5;
    g_dialogue_done = 0; g_dialogue_abort = 0; g_dialogue_in_call = 0; g_dialogue_menu_active = 0; g_dialogue_id = 5; g_dialogue_speaker = 0; memset(g_dialogue_member_greyed, 0, 16);
    g_draw_page = 1; g_cursor_busy = 0; g_held_item = -1; g_res_base_dialogue = 100; g_snd_base_dialogue = 1000; g_snd_base_script = 2000; g_snd_sfx_ready = 1; g_opt_sound = 1;
    g_party_x = 0x48000; g_party_y = 0x38000; g_piece_count = 0; fk_has_item = -2; fk_holds_a = -2; fk_ticks = 1000; fk_mouse_n = 0; fk_mouse_i = 0; fk_mouse_end = 0; fk_poll_hook = 0;
    fk_play_n = 0; fk_play_i = 0; g_dialogue_pc = 0; memset(fk_slot_ident, 0, sizeof fk_slot_ident);
    memset(g_npc_member_templates, 0, 5840); g_cursor.held_item = -1; g_cursor.held_identified = 0; srand(7);
    g_speech_voice = 0; g_pending_story_event = 0; g_world_active = 1; g_ui_screen = 3;
}
static void words(const char *s)    /* decimal or 0x.. words into the script from index 0 */
{
    int i = 0; char *e;
    while (*s) { long v = strtol(s, &e, 0); if (e == s) break; SW(i++) = (unsigned short)v; s = e; }
}
static void show(int ret)
{
    t_line("  ret=%d pc=%d ans=%x/%x %x/%x %x/%x %x/%x cnt=%d bases t%d p%d v%d lf=%x done=%d call=%d menu=%d page=%d busy=%d held=%d pieces=%d party=%08lx", ret, g_dialogue_pc,
           g_dialogue_answers[0].id, g_dialogue_answers[0].pad, g_dialogue_answers[1].id, g_dialogue_answers[1].pad, g_dialogue_answers[2].id, g_dialogue_answers[2].pad,
           g_dialogue_answers[3].id, g_dialogue_answers[3].pad, g_dialogue_answer_count, g_dialogue_text_base, g_dialogue_picture_base, g_dialogue_voice_base, g_dialogue_local_flags,
           g_dialogue_done, g_dialogue_in_call, g_dialogue_menu_active, g_draw_page, g_cursor_busy, g_held_item, g_piece_count, t_crc(0, g_party, sizeof g_party));
    t_line("  timers %d %d %d / %d %d %d / %d %d %d / %d %d %d / %d %d %d", g_dialogue_timers[0].a, g_dialogue_timers[0].b, g_dialogue_timers[0].c, g_dialogue_timers[1].a, g_dialogue_timers[1].b, g_dialogue_timers[1].c,
           g_dialogue_timers[2].a, g_dialogue_timers[2].b, g_dialogue_timers[2].c, g_dialogue_timers[3].a, g_dialogue_timers[3].b, g_dialogue_timers[3].c, g_dialogue_timers[4].a, g_dialogue_timers[4].b, g_dialogue_timers[4].c);
}
/* one script_step on the words w (reset state first; setup() may change it) */
static int stepv(const char *lab, const char *w)
{
    int r;
    reset(); words(w); broad(); logreset(); t_line("step %s: %s", lab, w);
    RUN(lab, r = script_step());
    show(r);
    return r;
}
#define STEP(lab, w) stepv(lab, w)

int main(void)
{
    int i, j, k, r, a; unsigned long crc;
    t_check("region m23f70.bss known", t_region("m23f70.bss", &blo, &bhi), 1);
    fk_tint = g_status_tint_0_2; fk_remap = g_dialogue_text_remap;   /* the tint argument as its row of the tint tables (a data stub): not an absolute address */

    /* ================= script_step: every opcode ================= */
    reset(); words("27"); g_dialogue_abort = 1; broad(); t_line("step abort flag"); RUN("abort", r = script_step()); show(r);
    STEP("op27", "27");
    STEP("op25 text base", "25 77"); STEP("op23 picture base", "23 5"); STEP("op39 voice base", "39 9");
    STEP("op0 answers x", "0 3 11 12 13"); STEP("op0 none", "0 0"); STEP("op0 four", "0 4 1 2 3 4");
    STEP("op1 answers y", "1 2 21 22"); STEP("op1 none", "1 0");
    STEP("op3 answer y", "3 99 2"); STEP("op3 answer 0", "3 0x1234 0");
    STEP("op4 answer x and reload", "4 55 1");
    STEP("op7", "7"); STEP("op14", "14");
    STEP("op99 unknown", "99"); STEP("op42 unknown", "42");
    /* say line: no voice (0xffff), voice with sound, voice with sound off, the two special dialogue ids */
    STEP("op2 no voice", "2 0xffff 0 41 0x21 0");
    STEP("op2 voice 3", "2 3 0 41 0x21 0");
    reset(); words("2 3 0 41 0x21 0"); g_opt_sound = 0; broad(); logreset(); t_line("step op2 voice, sound off"); RUN("op2", r = script_step()); show(r);
    reset(); words("2 3 0 41 0x21 0"); g_snd_sfx_ready = 0; broad(); logreset(); t_line("step op2 voice, no sfx"); RUN("op2", r = script_step()); show(r);
    reset(); words("2 2 0 41 0x21 0"); g_dialogue_id = 9; broad(); logreset(); t_line("step op2 id 9 voice 2 (reply 10)"); RUN("op2", r = script_step()); show(r);
    reset(); words("2 4 0 41 0x21 0"); g_dialogue_id = 9; broad(); logreset(); t_line("step op2 id 9 voice 4"); RUN("op2", r = script_step()); show(r);
    reset(); words("2 0 0 41 0x21 0"); g_dialogue_id = 0x17; fk_play_seq[0] = 1; fk_play_seq[1] = 1; fk_play_n = 2; broad(); logreset(); t_line("step op2 id 0x17 voice 0 (reply 2), playing twice"); RUN("op2", r = script_step()); show(r);
    reset(); words("2 1 0 41 0x21 0"); g_dialogue_id = 0x17; broad(); logreset(); t_line("step op2 id 0x17 voice 1"); RUN("op2", r = script_step()); show(r);
    /* npc join: an empty slot takes the template; items */
    reset(); words("5 2"); g_party[0].status = 0; g_party[1].status = 0x8000; g_party[2].status = 0; g_party[3].status = 0x8000;
    memcpy(g_npc_member_templates + 2 * 0x248, "TEMPLATE2", 10); ((struct party_member *)(g_npc_member_templates + 2 * 0x248))->cls[0] = 1; ((struct party_member *)(g_npc_member_templates + 2 * 0x248))->level[0] = 4;
    broad(); logreset(); t_line("step op5 join, slot 1 free"); RUN("op5", r = script_step()); show(r); t_line("  member1 name=%s status=%x caster=%d", g_party[1].name, g_party[1].status, g_party[1].caster);
    STEP("op6 give item", "6 0x55"); STEP("op41 drop item", "41 0x33"); STEP("op40 remove item", "40 0x44");
    STEP("op19 add answer", "19 61 62"); STEP("op26 insert answer", "26 61 62"); STEP("op20 remove answer", "20 0x102"); STEP("op22 hide monsters", "22 0xffff");
    /* conditional jumps: item test, the all-pieces test, flag tests, local flag tests */
    reset(); words("8 0x77 10 20"); fk_has_item = 0x77; broad(); logreset(); t_line("step op8 has item -> jump"); RUN("op8", r = script_step()); show(r);
    STEP("op8 no item", "8 0x77 10 20");
    reset(); words("8 0xffff 10 20"); broad(); logreset(); t_line("step op8 pieces: none"); RUN("op8", r = script_step()); show(r);
    reset(); words("8 0xffff 10 20"); for (k = 0; k < 15; k++) g_party[k / 8].inv[k % 8] = 0x75; broad(); logreset(); t_line("step op8 pieces: all fifteen"); RUN("op8", r = script_step()); show(r);
    STEP("op24 jump", "24 17");
    reset(); words("9 5 30 40"); fk_flags[5] = 1; broad(); logreset(); t_line("step op9 flag set"); RUN("op9", r = script_step()); show(r);
    STEP("op9 flag clear", "9 5 30 40");
    reset(); words("13 5 30 40"); fk_flags[5] = 1; broad(); logreset(); t_line("step op13 flag set"); RUN("op13", r = script_step()); show(r);
    STEP("op13 flag clear", "13 5 30 40");
    STEP("op33 local bit 0 set", "33 0 30 40"); STEP("op33 local bit 1 clear", "33 1 30 40"); STEP("op33 local bit 7 set", "33 7 30 40");
    STEP("op34 local bit 0 set", "34 0 30 40"); STEP("op34 local bit 1 clear", "34 1 30 40"); STEP("op34 local bit 5 set", "34 5 30 40");
    STEP("op10 flag set", "10 7"); STEP("op11 flag clear", "11 7"); STEP("op12 flag toggle", "12 7");
    STEP("op30 local set", "30 1"); STEP("op30 local set again", "30 0"); STEP("op31 local clear", "31 0"); STEP("op31 local clear 2", "31 2"); STEP("op32 local toggle", "32 4"); STEP("op32 toggle 0", "32 0");
    /* timers */
    STEP("op15 timer 2", "15 2 0x77 30"); STEP("op15 timer 0 never-run", "15 0 0xffff 100"); STEP("op15 timer 4", "15 4 0 0");
    /* drawing */
    STEP("op16 picture", "16 4 10 20"); STEP("op38 strips", "38 4 10 20"); STEP("op37 mirrored", "37 4 10 20");
    STEP("op35 random picture", "35 4 9 10 20"); STEP("op35 random range 1", "35 4 1 10 20"); STEP("op35 random range 100", "35 4 100 10 20");
    for (i = 0; i < 4; i++) {
        reset(); words("17"); g_dialogue_menu_active = (unsigned char)(i & 1); g_dialogue_in_call = (unsigned char)(i >> 1); broad(); logreset();
        t_line("step op17 frame menu=%d call=%d", i & 1, i >> 1); RUN("op17", r = script_step()); show(r);
    }
    STEP("op18 call script", "18 4 0 0 10 9 7");
    STEP("op18 nested call", "18 4 0 0 18 8 7 0 10 3 7");
    STEP("op21 done", "21");
    STEP("op28 sound 5", "28 5"); STEP("op28 sound 3 (silent)", "28 3"); STEP("op28 sound 0x88 (silent)", "28 0x88"); STEP("op28 sound 0", "28 0");
    STEP("op29 music", "29 6");
    reset(); words("29 6"); g_dialogue_id = 0x1a; broad(); logreset(); t_line("step op29 music, dialogue 0x1a"); RUN("op29", r = script_step()); show(r);
    STEP("op36 cinematic", "36 8");
    reset(); words("0 2 5 6 99 7 7"); broad(); logreset(); t_line("two steps"); RUN("steps", { r = script_step(); a = script_step(); }); show(r * 10 + a);

    /* ================= dialogue_run_timers ================= */
    for (i = 0; i < 6; i++) {
        reset(); words("0 0 10 9 7 0 0 0 10 8 7 0 0 0 0 0 0 0 0 0 11 9 12 4 7");
        g_dialogue_pc = 77; fk_ticks = 1000;
        g_dialogue_timers[0].a = (i == 0) ? -1 : 2; g_dialogue_timers[0].b = 30; g_dialogue_timers[0].c = (i == 1) ? 1000 : (i == 2) ? 999 : 1001;
        g_dialogue_timers[1].a = (i >= 3) ? 8 : -1; g_dialogue_timers[1].b = 50; g_dialogue_timers[1].c = 5;
        g_dialogue_timers[4].a = (i == 5) ? 10 : -1; g_dialogue_timers[4].b = 7; g_dialogue_timers[4].c = 0;
        broad(); logreset(); t_line("run_timers.%d", i); RUN("dialogue_run_timers", dialogue_run_timers());
        t_line("  pc=%d flags 9=%d 8=%d 4=%d t0 %d/%d/%d t1 %d/%d/%d t4 %d/%d/%d", g_dialogue_pc, fk_flags[9], fk_flags[8], fk_flags[4], g_dialogue_timers[0].a, g_dialogue_timers[0].b, g_dialogue_timers[0].c,
               g_dialogue_timers[1].a, g_dialogue_timers[1].b, g_dialogue_timers[1].c, g_dialogue_timers[4].a, g_dialogue_timers[4].b, g_dialogue_timers[4].c);
    }

    /* ================= dialogue_call_script / dialogue_goto_script ================= */
    reset(); words("0 0 10 9 28 5 7"); g_dialogue_pc = 55; broad(); logreset(); t_line("call_script(2)"); RUN("dialogue_call_script", dialogue_call_script(2)); t_line("  pc=%d flag9=%d", g_dialogue_pc, fk_flags[9]);
    reset(); words("0 0 10 9 28 5 7"); g_dialogue_pc = 55; broad(); logreset(); t_line("goto_script(2)"); RUN("dialogue_goto_script", dialogue_goto_script(2)); t_line("  pc=%d flag9=%d", g_dialogue_pc, fk_flags[9]);
    reset(); words("0 0 14"); g_dialogue_pc = 55; broad(); logreset(); t_line("call_script(2) ending with 14"); RUN("dialogue_call_script", dialogue_call_script(2)); t_line("  pc=%d", g_dialogue_pc);

    /* ================= dialogue_say_line, direct: pointer events scripted ================= */
    {
        static const int mv[] = { 1, 5, 5, 1, 5, 5, 0, 5, 5, 0, 5, 5 };     /* button held for two polls, then released, then pressed */
        reset(); words("0 7 0 41 0x21 0"); g_dialogue_pc = 1; fk_ticks = 5; mouse(4, mv); broad(); logreset();
        t_line("say_line.held-button"); RUN("dialogue_say_line", dialogue_say_line()); t_line("  pc=%d polls=%d", g_dialogue_pc, fk_mouse_calls);
    }

    /* ================= dialogue_speak_answer: random able member ================= */
    for (i = 0; i < 6; i++) {
        reset(); for (j = 0; j < 4; j++) { sprintf(g_party[j].name, "PC%d", j); g_party[j].status = (unsigned short)(i == 3 ? 0xd040 : (j == 0 && i != 5) || (j == 2 && i == 4) ? 0x4000 : 0); }
        if (i == 5) g_party[1].status = 0x0100;
        sprintf((char *)g_dialogue_answer_text + 256 * (i & 3), "reply %d", i); g_res_base_portraits = 1000; g_cursor.held_item = (short)(i - 2); g_cursor.held_identified = (unsigned char)i;
        srand(i * 17 + 1); broad(); logreset(); t_line("speak_answer.%d answer %d", i, i & 3); RUN("dialogue_speak_answer", dialogue_speak_answer(i & 3));
        t_line("  speaker=%d page=%d greyed=%d%d%d%d", g_dialogue_speaker, g_draw_page, g_dialogue_member_greyed[0], g_dialogue_member_greyed[1], g_dialogue_member_greyed[2], g_dialogue_member_greyed[3]);
    }

    /* ================= party_npc_join ================= */
    for (i = 0; i < 3; i++) {
        /* i = 0: member 0 free; 1: all four present; 2: all present, the spell panel of the replaced member open */
        reset(); words("0 0 0 0 0 0 0 0 0 0 0 0 0 0");
        for (j = 0; j < 4; j++) { sprintf(g_party[j].name, "M%d", j); g_party[j].status = (unsigned short)(i == 0 ? (j == 0 ? 0x8000 : 0) : (j == 1 ? 0x4080 : 0x0000)); g_party[j].inv[0] = (short)(10 + j); }
        sprintf((char *)g_npc_member_templates + 0x248 * 3, "TPL3"); ((struct party_member *)(g_npc_member_templates + 3 * 0x248))->cls[0] = 3; ((struct party_member *)(g_npc_member_templates + 3 * 0x248))->level[0] = 5;
        SW(0) = 3; g_dialogue_pc = 0;
        for (j = 0; j < 22; j++) g_handover_items[j] = -1;
        g_spellpanel_open[0] = (unsigned char)(i == 2); g_spellpanel_member[0] = 1; g_portrait_dirty[0] = 0; g_portrait_dirty_1[0] = 0;
        { static const int clk[] = { 0, 0, 0, 1, 0x140, 0x1e, 0, 0, 0, 1, 0x140, 0x1e, 0, 0, 0 }; static int m[3 * 3];
          m[0] = 0; m[1] = 0; m[2] = 0; m[3] = 1; m[4] = 0x140; m[5] = 0x60; (void)clk;
          mouse(2, m); }
        g_dialogue_id = 4; broad(); logreset(); t_line("npc_join.%d", i); RUN("party_npc_join", party_npc_join());
        t_line("  pc=%d names=%s,%s,%s,%s status=%04x %04x panel=%d dirty=%d,%d inv0=%d,%d,%d,%d", g_dialogue_pc, g_party[0].name, g_party[1].name, g_party[2].name, g_party[3].name, g_party[0].status, g_party[1].status,
               g_spellpanel_open[0], g_portrait_dirty[0], g_portrait_dirty_1[0], g_party[0].inv[0], g_party[1].inv[0], g_party[2].inv[0], g_party[3].inv[0]);
    }

    /* ================= dialogue_choose_member_to_drop ================= */
    {
        /* members: 0 normal, 1 guest (0x80), 2 dead (0x4000), 3 held (0x200 -> greyed by 0x140? no: 0x140 = 0x100 | 0x40) */
        static const unsigned short sts[4][4] = { { 0, 0x80, 0x4000, 0x0200 }, { 0x0040, 0x0100, 0x0080, 0x4080 }, { 0, 0, 0x80, 0 }, { 0x0080, 0x0080, 0x4000, 0x4000 } };
        static const int clk[4][12] = { { 1, 0x140, 0x10, 1, 0x140, 0x60, 1, 0x140, 0xb0 }, { 2, 0x140, 0x10, 1, 0x100, 0x10, 1, 0x140, 0xb0 }, { 1, 0x136, 0x2d, 1, 0x135, 0x2d, 1, 0x166, 0x2d, 1, 0x165, 0xcc }, { 1, 0x14, 0x14, 1, 0x140, 0xa0, 1, 0x140, 0x60 } };
        for (i = 0; i < 4; i++) {
            int m[48], p, ncl = i == 2 ? 4 : 3;
            reset(); for (j = 0; j < 4; j++) { sprintf(g_party[j].name, "N%d", j); g_party[j].status = sts[i][j]; g_party[j].inv[1] = (short)(30 + j); g_party[j].identified = 0x55 + j; }
            if (i == 0) strcpy(g_party[1].name, "IRMGARDE");
            if (i == 3) { strcpy(g_party[0].name, "IRMGARDE"); strcpy(g_party[1].name, "VUKO"); g_dialogue_id = 0x1c; }
            if (i == 1) strcpy(g_party[2].name, "IRMGARDE");
            for (p = 0; p < ncl; p++) { m[p * 6] = 0; m[p * 6 + 1] = 0; m[p * 6 + 2] = 0; m[p * 6 + 3] = clk[i][p * 3] ; m[p * 6 + 4] = clk[i][p * 3 + 1]; m[p * 6 + 5] = clk[i][p * 3 + 2]; }
            { int v[4 * 2 * 3 + 6]; for (p = 0; p < ncl; p++) { v[p * 6] = 0; v[p * 6 + 1] = 0; v[p * 6 + 2] = 0; v[p * 6 + 3] = clk[i][p * 3]; v[p * 6 + 4] = clk[i][p * 3 + 1]; v[p * 6 + 5] = clk[i][p * 3 + 2]; }
              /* the click is the second poll of each pair; its position is the hook's entry at that index */
              mouse(ncl * 2, v); }
            fk_mouse_end = 0;
            broad(); logreset(); fk_log = 1;
            { int who; t_line("choose_member.%d", i); RUN("dialogue_choose_member_to_drop", who = dialogue_choose_member_to_drop());
              t_line("  who=%d polls=%d handover=%d,%d ident=%x greyed=%d%d%d%d page=%d tpl crc=%08lx", who, fk_mouse_calls, g_handover_items[1], g_handover_items[0], g_handover_ident_bits,
                     g_dialogue_member_greyed[0], g_dialogue_member_greyed[1], g_dialogue_member_greyed[2], g_dialogue_member_greyed[3], g_draw_page, t_crc(0, g_npc_member_templates, 5840)); }
        }
    }

    /* ================= dialogue_answer_menu ================= */
    {
        /* each row: poll value, x, y.  A: hover answer 1, hover outside, hover answer 1, click, (script returns 1), release, right click */
        static const int A[] = { 0, 0, 0,  0, 0xf8, 0x50,  0, 0x20, 0x50,  0, 0xf8, 0x50,  1, 0, 0,  0, 0, 0,  2, 0, 0 };
        /* B: hover answer 0, click -> its script sets done; C: click with nothing hovered, then right click; D: hover past the last answer (count 2) then right click */
        static const int B[] = { 0, 0, 0,  0, 0xe0, 0x50,  1, 0, 0 };
        static const int C[] = { 0, 0, 0,  1, 0, 0,  0, 0, 0,  2, 0, 0 };
        static const int D[] = { 0, 0, 0,  0, 0x11f, 0x50,  0, 0x108, 0x50,  0, 0xe0, 0x60,  2, 0, 0 };
        for (i = 0; i < 4; i++) {
            reset(); g_dialogue_answers[1].pad = 20; g_dialogue_answers[0].pad = 24; for (j = 0; j < 4; j++) sprintf(g_party[j].name, "P%d", j);
            words("0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 10 3 7 0 0 21 7"); /* word 20: set flag 3, return 1; word 24: ... see below */
            SW(20) = 10; SW(21) = 3; SW(22) = 7; SW(24) = 21; SW(25) = 7;
            g_dialogue_pc = 0; g_dialogue_answer_count = 4; g_res_base_portraits = 1000; fk_ticks = 1; g_mouse.x = 0; g_mouse.y = 0; g_mouse.buttons = 0;
            if (i == 3) { g_dialogue_answers[2].id = 0xffff; g_dialogue_answers[3].id = 0xffff; g_dialogue_answers[2].pad = 0; g_dialogue_answers[3].pad = 0; }
            if (i == 3) mouse(5, D); else if (i == 2) mouse(4, C); else if (i == 1) mouse(3, B); else mouse(7, A);
            srand(i + 3); broad(); EX(&g_mouse, 9); logreset(); t_line("answer_menu.%c", 'A' + i); RUN("dialogue_answer_menu", dialogue_answer_menu());
            t_line("  pc=%d polls=%d done=%d flag3=%d menu=%d speaker=%d count=%d page=%d", g_dialogue_pc, fk_mouse_calls, g_dialogue_done, fk_flags[3], g_dialogue_menu_active, g_dialogue_speaker, g_dialogue_answer_count, g_draw_page);
        }
    }

    /* ================= dialogue_play ================= */
    for (i = 0; i < 4; i++) {
        reset(); for (j = 0; j < 4; j++) sprintf(g_party[j].name, "P%d", j);
        switch (i) {
        case 0: words("10 1 14 10 2 27"); break;                    /* run to the pause (14), menu, then to the end (27) */
        case 1: words("10 1 27"); break;                             /* ends at once: no menu */
        case 2: words("10 1 14 10 2 27"); g_dialogue_id = 0x13; fk_flags[0x2e] = 1; break;      /* dissolve the fixture afterwards */
        case 3: words("14 27"); g_dialogue_id = 0x13; fk_flags[0x2e] = 0; break;
        }
        if (i == 2) { g_level_header.n_fixtures = 3; for (k = 0; k < 3; k++) { memset(g_fixtures + k * 0x16, k + 1, 0x16); *(unsigned short *)(g_fixtures + k * 0x16 + 0xe) = (unsigned short)(k == 1 ? 0x4e : 0x20); } }
        else g_level_header.n_fixtures = 0;
        g_dialogue_pc = 99; fk_ticks = 1; { static const int E[] = { 0, 0, 0, 2, 0, 0 }; mouse(2, E); }
        broad(); EX(g_fixtures, 450 * 0x16); EX(&g_level_header, sizeof g_level_header); EX(&g_mouse, 9); logreset(); t_line("dialogue_play.%d id=%d", i, g_dialogue_id); RUN("dialogue_play", dialogue_play());
        t_line("  pc=%d flags 1=%d 2=%d menu=%d fixtures=%d", g_dialogue_pc, fk_flags[1], fk_flags[2], g_dialogue_menu_active, g_level_header.n_fixtures);
    }
    g_level_header.n_fixtures = 0;

    /* ================= dialogue_start_encounter ================= */
    {
        static const int ids[] = { 5, 0x1c, 0x1f, 0x14, 0x14, 0x12, 0x12, 0x20, 0x20, 0x25, 0x25 };
        for (i = 0; i < 11; i++) {
            int n = ids[i]; unsigned short *scr;
            reset(); for (j = 0; j < 4; j++) sprintf(g_party[j].name, "P%d", j);
            if (i == 9) strcpy(g_party[2].name, "IRMGARDE");
            if (i == 9) g_party[2].status = 0x80;
            g_dialogue_pc = 55; g_dialogue_script_base = 2;
            memset(fk_file, 0, sizeof fk_file); scr = (unsigned short *)fk_file; scr[0] = 4; scr[1] = 27; scr[2] = 0; scr[3] = 0; scr[4] = 0;
            if (i == 3) { scr[0] = 3; scr[1] = 10; scr[2] = 0x26; scr[3] = 27; }              /* this script sets quest flag 0x26: the party is moved */
            if (i == 4) { fk_flags[0x26] = 1; }
            if (i == 2) { fk_flags[0x3f] = 1; }
            if (i == 5) fk_flags[0x2f] = 0; if (i == 6) fk_flags[0x2f] = 1;
            if (i == 7) fk_flags[0x4e] = 1; if (i == 8) { fk_flags[0x4e] = 1; fk_flags[0x4f] = 1; }
            g_level_header.width = 40; g_level_map[40 * 0x71 + 0x49] = 0xffff; g_party_facing = 7;
            fk_ticks = 3; g_mouse.x = 0; g_mouse.y = 0; g_mouse.buttons = 0; g_res_base_portraits = 1000;
            broad(); EX(&g_level_map[40 * 0x71 + 0x49], 2); EX(g_dialogue_text_remap, 256); EX(&g_mouse, 9); EX(&g_dialogue_script_base, 4); EX(&g_res_base_dialogue, 4);
            logreset(); t_line("start_encounter.%d n=0x%x", i, n); RUN("dialogue_start_encounter", dialogue_start_encounter(n));
            t_line("  pending=%d world=%d ui=%d pos=%x,%x facing=%d map=%04x timers0=%d answers=%x,%x remap crc=%08lx hi=%d/%d id=%d pc=%d flags 26=%d 4e=%d done=%d menu=%d picbase=%d", g_pending_story_event, g_world_active, g_ui_screen,
                   g_party_x, g_party_y, g_party_facing, g_level_map[40 * 0x71 + 0x49], g_dialogue_timers[0].a, g_dialogue_answers[0].id, g_dialogue_answers[3].id, t_crc(0, g_dialogue_text_remap, 256),
                   g_dialogue_text_remap[27], g_dialogue_text_remap_hi, g_dialogue_id, g_dialogue_pc, fk_flags[0x26], fk_flags[0x4e], g_dialogue_done, g_dialogue_menu_active, g_dialogue_picture_base);
        }
    }
    t_check("writes outside the declared sets", bad, 0);
    return t_done();
}
