/* The state operations of the dialogue script interpreter, CODE.2 (lane 4.U3, rule / UI split of script_step): every
   opcode that changes only the dialogue and game state - the text / picture / voice bases, the answer slots, the
   conditional and plain jumps, the quest and local flags, the timers, the floor drop, the monster hiding, the stop
   codes - each run as one instruction on hand-made scripts and on 3000 seeded scripts (random opcode of that set,
   random operands, flags, local flags, items, monsters).  The other module m23f70 and the logging fakes of
   f_dlg.c (quest flags, floor drop) as in dlg2.
   On the reference and the phase 3 build the instruction is run by script_step; on the phase 4 build by the rule
   script_dialogue_op (src/game/script/dlgops.c) with the opcode read as script_step reads it: the same expected file
   (from the reference).  Output per case: return value, program counter, the dialogue state, the log of the fakes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
/* covers: script_step script_dialogue_op */
extern int script_step(void);
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)
#include "c2rules.h"
#endif

extern struct party_member g_party[4];
extern struct monster g_monsters[100];
extern unsigned char g_dialogue_script[4096], g_dialogue_done, g_dialogue_abort;
extern struct dialogue_timer g_dialogue_timers[5];
extern struct { unsigned short id, pc; } g_dialogue_answers[4];
extern short g_held_item;
extern int g_piece_count, g_dialogue_pc, g_dialogue_text_base, g_dialogue_answer_count, g_dialogue_local_flags, g_dialogue_picture_base,
    g_dialogue_voice_base, g_party_x, g_party_y;
extern int fk_log, fk_ncalls, fk_has_item, fk_holds_a, fk_ticks;
extern unsigned long fk_crc; extern unsigned char fk_flags[256];

#define SW(i) (((unsigned short *)g_dialogue_script)[i])

/* one instruction at the program counter */
static int step(void)
{
#if !defined(TEST_MODULAR) || defined(TEST_PHASE3)     /* reference and tag phase3: script_step */
    return script_step();
#else                                                    /* phase 4 (lane 4.U3): the rule, the opcode read as script_step reads it */
    int op = SW(g_dialogue_pc);
    g_dialogue_pc++;
    return script_dialogue_op(op);
#endif
}

static void reset(void)
{
    int j, k;
    memset(g_dialogue_script, 0, 4096); memset(fk_flags, 0, 256); memset(g_party, 0, sizeof g_party); memset(g_monsters, 0, 8 * sizeof g_monsters[0]);
    for (j = 0; j < 4; j++) { g_dialogue_answers[j].id = (unsigned short)(0x100 + j); g_dialogue_answers[j].pc = (unsigned short)(0x200 + j); for (k = 0; k < 21; k++) g_party[j].inv[k] = -1; }
    for (j = 0; j < 5; j++) { g_dialogue_timers[j].script = -1; g_dialogue_timers[j].period = 0; g_dialogue_timers[j].due = 0; }
    g_dialogue_answer_count = 4; g_dialogue_text_base = 500; g_dialogue_picture_base = 3; g_dialogue_voice_base = 40; g_dialogue_local_flags = 0xa5;
    g_dialogue_done = 0; g_dialogue_abort = 0; g_held_item = -1; g_party_x = 0x48000; g_party_y = 0x38000; g_piece_count = 0;
    g_level_header.n_monsters = 0; fk_has_item = -2; fk_holds_a = -2; fk_ticks = 1000; g_dialogue_pc = 0; fk_ncalls = 0; fk_crc = 0;
}
static void words(const char *s)    /* decimal or 0x.. words into the script from index 0 */
{
    int i = 0; char *e;
    while (*s) { long v = strtol(s, &e, 0); if (e == s) break; SW(i++) = (unsigned short)v; s = e; }
}
static unsigned long state_crc(void)
{
    unsigned long c = t_crc(0, g_dialogue_answers, sizeof g_dialogue_answers);
    c = t_crc(c, g_dialogue_timers, sizeof g_dialogue_timers); c = t_crc(c, fk_flags, sizeof fk_flags);
    c = t_crc(c, g_monsters, 8 * sizeof g_monsters[0]);
    c = t_crc_long(c, g_dialogue_answer_count); c = t_crc_long(c, g_dialogue_text_base); c = t_crc_long(c, g_dialogue_picture_base);
    c = t_crc_long(c, g_dialogue_voice_base); c = t_crc_long(c, g_dialogue_local_flags); c = t_crc_long(c, g_dialogue_done);
    c = t_crc_long(c, g_piece_count);
    return c;
}
static void show(int r)
{
    t_line("  ret=%d pc=%d ans=%x/%x %x/%x %x/%x %x/%x cnt=%d bases t%d p%d v%d lf=%x done=%d pieces=%d", r, g_dialogue_pc,
           g_dialogue_answers[0].id, g_dialogue_answers[0].pc, g_dialogue_answers[1].id, g_dialogue_answers[1].pc, g_dialogue_answers[2].id, g_dialogue_answers[2].pc,
           g_dialogue_answers[3].id, g_dialogue_answers[3].pc, g_dialogue_answer_count, g_dialogue_text_base, g_dialogue_picture_base, g_dialogue_voice_base,
           g_dialogue_local_flags, g_dialogue_done, g_piece_count);
    t_line("  timers %d %d %d / %d %d %d / %d %d %d / %d %d %d / %d %d %d monsters %x %x %x %d/%d/%d", g_dialogue_timers[0].script, g_dialogue_timers[0].period, g_dialogue_timers[0].due,
           g_dialogue_timers[1].script, g_dialogue_timers[1].period, g_dialogue_timers[1].due, g_dialogue_timers[2].script, g_dialogue_timers[2].period, g_dialogue_timers[2].due,
           g_dialogue_timers[3].script, g_dialogue_timers[3].period, g_dialogue_timers[3].due, g_dialogue_timers[4].script, g_dialogue_timers[4].period, g_dialogue_timers[4].due,
           g_monsters[0].absent | g_monsters[1].absent << 1 | g_monsters[2].absent << 2 | g_monsters[3].absent << 3, g_monsters[0].type, g_monsters[3].type,
           g_monsters[0].hp, g_monsters[1].hp, g_monsters[2].hp);
}
static void hand(const char *lab, const char *w)
{
    int r;
    words(w); t_line("op %s: %s", lab, w);
    r = step();
    show(r);
}
#define OP(lab, w) do { reset(); hand(lab, w); } while (0)

/* the opcodes of the rule */
static const int ops[] = { 27, 25, 23, 39, 0, 1, 7, 3, 41, 22, 14, 8, 24, 9, 13, 33, 34, 10, 11, 12, 30, 31, 32, 15, 21 };
#define NOPS ((int)(sizeof ops / sizeof ops[0]))

int main(void)
{
    int n, k, r, start; unsigned long cc = 0, s;
    fk_log = 1;
    OP("27 end", "27");
    OP("25 text base", "25 77"); OP("23 picture base", "23 5"); OP("39 voice base", "39 9");
    OP("0 answers", "0 3 11 12 13"); OP("0 none", "0 0"); OP("0 four", "0 4 1 2 3 4");
    OP("1 targets", "1 2 21 22"); OP("1 none", "1 0");
    OP("7 return", "7");
    OP("3 target", "3 99 2"); OP("3 target 0", "3 0x1234 0");
    OP("41 drop", "41 0x33");
    reset(); g_level_header.n_monsters = 4; g_monsters[0].type = 0x18; g_monsters[1].type = 7; g_monsters[2].type = 0x18; g_monsters[2].absent = 1; g_monsters[3].type = 7;
    for (k = 0; k < 4; k++) g_monsters[k].hp = (short)(10 + k);
    hand("22 hide type 0x18 (0xffff)", "22 0xffff");
    reset(); g_level_header.n_monsters = 4; g_monsters[0].type = 0x18; g_monsters[1].type = 7; g_monsters[2].type = 7; g_monsters[2].absent = 1; g_monsters[3].type = 5;
    for (k = 0; k < 4; k++) g_monsters[k].hp = (short)(10 + k);
    hand("22 hide type 7", "22 7");
    reset(); g_level_header.n_monsters = 3; g_monsters[0].type = 0x29; g_monsters[1].type = 0x2a; g_monsters[2].type = 0x2a; g_monsters[2].absent = 1;
    for (k = 0; k < 3; k++) g_monsters[k].hp = (short)(10 + k);
    hand("22 hide type 0x29 (B510)", "22 0x29");
    OP("14 menu", "14");
    reset(); fk_has_item = 0x77; hand("8 has item", "8 0x77 10 20");
    OP("8 no item", "8 0x77 10 20");
    OP("8 pieces none", "8 0xffff 10 20");
    reset(); for (k = 0; k < 15; k++) g_party[k / 8].inv[k % 8] = 0x75; hand("8 pieces fifteen", "8 0xffff 10 20");
    reset(); for (k = 0; k < 14; k++) g_party[k / 8].inv[k % 8] = 0x75; g_held_item = 0x75; fk_holds_a = 0x75; hand("8 pieces fourteen and the held one", "8 0xffff 10 20");
    OP("24 jump", "24 17");
    reset(); fk_flags[5] = 1; hand("9 flag set", "9 5 30 40"); OP("9 flag clear", "9 5 30 40");
    reset(); fk_flags[5] = 1; hand("13 flag set", "13 5 30 40"); OP("13 flag clear", "13 5 30 40");
    OP("33 local 0 set", "33 0 30 40"); OP("33 local 1 clear", "33 1 30 40");
    OP("34 local 0 set", "34 0 30 40"); OP("34 local 1 clear", "34 1 30 40");
    OP("10 flag set", "10 7"); OP("11 flag clear", "11 7"); OP("12 flag toggle", "12 7");
    OP("30 local set", "30 1"); OP("31 local clear", "31 0"); OP("32 local toggle", "32 4");
    OP("15 timer 2", "15 2 0x77 30"); OP("15 timer 0 never-run", "15 0 0xffff 100"); OP("15 timer 4", "15 4 0 0");
    OP("21 finish", "21");

    /* seeded: one instruction of the rule's opcodes at a random position, random operands and state */
    t_seed(4103); fk_log = 0;
    for (n = 0; n < 3000; n++) {
        reset();
        start = (int)t_rand_n(8);
        SW(start) = (unsigned short)ops[t_rand_n(NOPS)];
        for (k = 1; k < 8; k++) {
            unsigned v = t_rand_n(4);
            SW(start + k) = (unsigned short)(v == 0 ? 0xffff : v == 1 ? t_rand_n(4) : v == 2 ? t_rand_n(32) : t_rand_n(0x10000));
        }
        if (SW(start) == 0 || SW(start) == 1) SW(start + 1) = (unsigned short)t_rand_n(5);         /* a count of answers */
        if (SW(start) == 3) SW(start + 2) = (unsigned short)t_rand_n(4);                            /* an answer */
        if (SW(start) == 15) SW(start + 1) = (unsigned short)t_rand_n(5);                           /* a timer */
        if (SW(start) == 9 || SW(start) == 13 || SW(start) == 10 || SW(start) == 11 || SW(start) == 12) SW(start + 1) &= 0xff;
        if (SW(start) >= 30 && SW(start) <= 34) SW(start + 1) &= 31;                               /* a local flag */
        if (SW(start) == 8 && t_rand_n(2)) SW(start + 1) = 0xffff;
        for (k = 0; k < 256; k++) fk_flags[k] = (unsigned char)(t_rand_n(2));
        g_dialogue_local_flags = (int)t_rand();
        fk_has_item = (int)t_rand_n(4) == 0 ? SW(start + 1) : -2; fk_ticks = (int)t_rand_n(5000);
        for (k = 0; k < 24; k++) g_party[k / 8].inv[k % 8] = (short)(t_rand_n(3) ? 0x75 : -1);
        if (t_rand_n(2)) g_party[t_rand_n(4)].status = 0x8000;
        g_level_header.n_monsters = (unsigned short)t_rand_n(8);
        for (k = 0; k < 8; k++) { static const unsigned short ty[4] = { 0x18, 0x29, 0x2a, 3 }; g_monsters[k].type = ty[t_rand_n(4)]; g_monsters[k].absent = t_rand_n(2); g_monsters[k].hp = (short)t_rand_n(50); }
        if (SW(start) == 22 && t_rand_n(2)) SW(start + 1) = g_monsters[0].type;
        g_dialogue_pc = start;
        r = step();
        s = state_crc();
        cc = t_crc_long(t_crc_long(t_crc_long(t_crc_long(cc, r), g_dialogue_pc), (long)s), (long)fk_crc);
        if (n < 20) t_line("seed.%d op=%d ret=%d pc=%d state=%08lx log=%08lx/%d", n, SW(start), r, g_dialogue_pc, s, fk_crc, fk_ncalls);
    }
    t_line("seed.crc=%08lx cases=3000", cc);
    return t_done();
}
