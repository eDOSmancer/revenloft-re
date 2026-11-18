/* TWIN TEST (testexe.py CODE.1 ... a373e7 --twin --stubs runs it on CODE.1's a16060, FUN_00016104).
   Prototype interrupt-level test (docs/REFACTOR.md, section 5.8): the mouse driver callback of CODE.2, the stub
   FUN_00037894 of the unmodified object build/CODE2/cc/A373E7.OBJ, entered through tests/proto/fire_mcb.asm with
   chosen register values.  The C handler it calls (FUN_00029d18 of m29c80) is the fake below, which records what
   arrives; everything else the object imports is a generated stub (none may be called).
   Checked: the argument mapping, the private stack, the re-entry guard, that the 0x55 bytes of video-module state
   are saved before and put back after the handler, and that every register comes back unchanged. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "STUBS.H"

extern void fire_mouse(int ax, int bx, int cx, int dx, int si);
extern int reg_after[7];
unsigned char DAT_0005efe0[0x55];           /* fake: the video module's state record (clip rectangle, page ...) */

static int calls, got[5], nested_calls, unexpected; static char *in_handler_sp, *main_sp; static int state_seen_ok;
void test_unexpected(int k) { unexpected++; printf("unexpected call into stub %d\n", k); }

void FUN_00029d18(int ev, int btn, int cx, int dx, int si)        /* fake of the game's mouse event handler */
{
    char local; int k, ok = 1;
    calls++; got[0] = ev; got[1] = btn; got[2] = cx; got[3] = dx; got[4] = si; in_handler_sp = &local;
    for (k = 0; k < 0x55; k++) if (DAT_0005efe0[k] != (unsigned char)(k * 3 + 1)) ok = 0;
    state_seen_ok = ok;
    memset(DAT_0005efe0, 0xee, sizeof DAT_0005efe0);               /* what drawing the cursor would do to the state */
    if (calls == 1) { fire_mouse(1, 0, 5, 5, 0); nested_calls = calls - 1; }   /* an event during the handler */
}

static int fails;
static void check(const char *what, long got_, long want)
{
    if (got_ != want) fails++;
    printf("%-44s %ld%s\n", what, got_, got_ == want ? "" : "   <-- differs"); if (got_ != want) printf("%-44s %ld\n", "  expected", want);
}

int main(void)
{
    char here; int k, ok; long d;
    main_sp = &here;
    for (k = 0; k < 0x55; k++) DAT_0005efe0[k] = (unsigned char)(k * 3 + 1);
    fire_mouse(0x12340002, 0x00050001, 0x00070140, 0x000900c8, 0xabcd1234);
    check("handler calls", calls, 1);
    check("argument 1 = EAX (event mask)", got[0], 0x12340002);
    check("argument 2 = EBX (buttons)", got[1], 0x00050001);
    check("argument 3 = ECX", got[2], 0x00070140);
    check("argument 4 = EDX", got[3], 0x000900c8);
    check("argument 5 = (SI & 0xffff) << 4", got[4], 0x12340);
    d = in_handler_sp - main_sp; if (d < 0) d = -d;
    check("handler ran outside the 16 KB program stack", d > 0x4000L, 1);
    check("event during the handler ignored (guard)", nested_calls, 0);
    check("handler saw the state as it was", state_seen_ok, 1);
    ok = 1; for (k = 0; k < 0x55; k++) if (DAT_0005efe0[k] != (unsigned char)(k * 3 + 1)) ok = 0;
    check("video state put back after the handler", ok, 1);
    check("EAX preserved", reg_after[0], 0x12340002); check("EBX preserved", reg_after[1], 0x00050001);
    check("ECX preserved", reg_after[2], 0x00070140); check("EDX preserved", reg_after[3], 0x000900c8);
    check("ESI preserved", reg_after[4], (long)0xabcd1234); check("EDI preserved", reg_after[5], 0x11223344);
    check("EBP preserved", reg_after[6], 0x55667788);
    fire_mouse(8, 2, 100, 50, 0);
    check("second event: handler calls", calls, 2); check("second event: buttons", got[1], 2);
    check("calls into other stubs", unexpected, 0);
    printf("%s\n", fails ? "FAILED" : "PASSED");
    return fails != 0;
}
