/* Fix test (phase 6, docs/fixes.md FIX_B1064), CODE.1 / CODE.2 twins: the key readers pf_key_peek and pf_key_wait
   (src/engine/input/keyread.c) with the key code table (src/engine/input/keystate_data.c).  The keyboard handler takes
   every byte up to 0x80 as a press and makes it the current key; the readers look its code up in the 89-entry table
   (scan codes 0x00 .. 0x58) without a bound, so the Windows and menu keys (E0 5B / 5C / 5D), F13 and up, the keys of
   Japanese and Brazilian keyboards and 0x80 read behind the table.  With FIX_B1064 a scan code past the table has the
   code 0 (a key without a code, as 0x54 / 0x56 in the table).  The codes inside the table are unchanged.  Expected
   values written by hand (tests/expected-fix/). */
#include <stdio.h>
#include "fixes.h"
#include "t.h"
extern int pf_key_peek(void), pf_key_wait(void);
extern volatile unsigned char g_kbd_key;
static int polls, syncs;
void pf_host_poll(void) { polls++; }
void pf_host_sync(void) { syncs++; }

int main(void)
{
    static const int keys[] = { 0x1e, 0x01, 0x58, 0x59, 0x5b, 0x5c, 0x5d, 0x64, 0x7f, 0x80 };
    int k, code;
    t_check("fix.B1064 switch on", FIX_B1064, 1);
    for (k = 0; k < (int)(sizeof keys / sizeof keys[0]); k++) {
        g_kbd_key = (unsigned char)keys[k];
        code = pf_key_peek();
        t_line("scan %02x: peek %03x, key still %02x", keys[k], code, g_kbd_key);
        code = pf_key_wait();
        t_line("scan %02x: wait %03x, key now %02x", keys[k], code, g_kbd_key);
    }
    t_check("polls (one per peek; wait finds the key at once)", polls, 10);
#if FIX_B1123
    t_check("syncs", syncs - 10, 20);          /* FIX_B1123 (FIX=all): each peek also syncs after its poll, before it reads */
#else
    t_check("syncs", syncs, 20);
#endif
    return t_done();
}
