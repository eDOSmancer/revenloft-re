/* CODE.1 only: chargen_finish_and_exit of the character creation module m10010: the leave routine that fades the music out and
   ends the program with exit().  Unmodified object M10010.OBJ with the logging fakes of the chargen tests (tests/game/chargen/f_chgen.c,
   fchgen.c: music, cursor, device shutdown, gfx_set_mode, file calls, equipment assignment stubbed and counted).
   Because the routine never returns, every case runs in a child process: this program starts itself (spawnl, P_WAIT) with the argument
   c1 .. c6, the child sets up the case, registers an atexit hook that prints the call log and the CHARS bytes the writer produced, and calls the
   function.  A mutant that returns (RET) is seen by the line "chargen_finish_and_exit returned".
   Arms (case -> arm): exit_code 0xb (CHARGEN_EXIT_PLAY_KEEP): text file, cursor and devices stay open, the code becomes 0xa [c1] /
   any other code: text file closed, cursor and devices shut down [c2 .. c6]; then code != 0xa: gfx_set_mode(0xff) [c5 code 0x4d, c6 code 0] /
   code 0xa with both members made (g_chargen_made[0] and g_chargen_made_1): starting equipment assigned (stub) and CHARS written [c1, c2] /
   code 0xa without both members [c3: made_1 = 0, c4: made[0] = 0]; c6 shows that a code other than 0xa writes nothing even with both made.
   Not reached: the exit status (printed by DOS, not visible).  main() of the program is NOT tested here: it is the program entry
   (a driver can not link a second main); its argc != 2 arm and the call chargen_init / chargen_finish_and_exit(chargen_main_loop()) run in
   the integration test chars1.
   covers: chargen_finish_and_exit */
/* branch-review: chargen_finish_and_exit CODE1 (4.V1)
 *   source: src/game/chargen/chargen.c at phase3; case ids of tests/expected/code1/chfin.txt (every line of a case starts "case N:")
 *   if#1    exit_code != CHARGEN_EXIT_PLAY_KEEP: taken case (case 2 .. case 6: text file closed, cursor and devices shut down); not taken case (case 1: code 0xb becomes 0xa)
 *   if#2    exit_code != CHARGEN_EXIT_PLAY: taken case (case 5 code 0x4d, case 6 code 0: gfx_set_mode(0xff)); not taken case (case 1, case 2)
 *   if#3    g_chargen_made && g_chargen_made_1: taken case (case 1, case 2: equipment, CHARS written); g_chargen_made false case (case 4); g_chargen_made_1 false case (case 3)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   4.G1: g_chargen_text_fd now a member of the CODE.1 state object (include/c1state.h: cg->text_fd); the code is the
 *          same but for the relocations (gate b with the state map), the branches are those above
 *   mutate-branches: 4 of 4 killed (CONFIG=modular, the code before 4.G1)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <process.h>
#include "records.h"
#include "t.h"
void flogv(const char *name, const char *kinds, ...);
void flog_reset(void);
void flog_print(const char *label);
void fscript_file(const char *name, const unsigned char *img, unsigned n);
void fset_res(int w, int h); void fpool_reset(void);
extern unsigned char fout[4096]; extern unsigned fout_n;
extern void chargen_finish_and_exit(int code);
extern int g_chargen_text_fd; extern struct party_member g_chargen_party[4]; extern unsigned char g_chargen_made[], g_chargen_made_1;

static void on_exit_hook(void)
{
    flog_print("exit(): calls");
    t_line("  CHARS bytes written: %u crc=%08lx", fout_n, t_crc(0, fout, fout_n));
    t_done();
}

int main(int argc, char **argv)
{
    int c = argc > 1 ? argv[1][1] - '0' : 0, k;
    t_stub_counting = 1;
    if (c == 0) {
        for (k = 1; k <= 6; k++) {
            char arg[3]; int rc; arg[0] = 'c'; arg[1] = (char)('0' + k); arg[2] = 0;
            t_line("== child %s", arg);
            rc = spawnl(P_WAIT, argv[0], argv[0], arg, (char *)0);
            t_line("child %s finished, spawn result %s", arg, rc == -1 ? "-1 (spawn failed)" : "ok");
        }
        return t_done();
    }
    {
        static const int code[] = { 0, 0xb, 0xa, 0xa, 0xa, 0x4d, 0 };
        static const int made0[] = { 0, 1, 1, 1, 0, 1, 1 }, made1[] = { 0, 1, 1, 0, 1, 1, 1 };
        flog_reset(); fpool_reset(); fset_res(320, 200);
        g_chargen_text_fd = 41; g_chargen_made[0] = (unsigned char)made0[c]; g_chargen_made_1 = (unsigned char)made1[c];
        memset(g_chargen_party, 0, sizeof g_chargen_party); memset(fout, 0, sizeof fout); fout_n = 0;
        t_line("case %d: code=%x made=%d,%d", c, code[c], made0[c], made1[c]);
        atexit(on_exit_hook);
        chargen_finish_and_exit(code[c]);
        t_line("chargen_finish_and_exit returned");
    }
    return t_done();
}
