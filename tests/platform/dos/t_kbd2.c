/* TWIN TEST: the blocking key functions of the timer / keyboard module m40700 (CODE.1: m17f50), unmodified objects: pf_key_pending (polls the
   quit check, reports whether the key byte g_kbd_key is non-zero) and pf_key_wait (waits until the key byte is set, polling the quit check
   each round, returns the code from the table of ints that starts 0x1e bytes after the key byte and clears the key byte).
   Fake: sys_poll_quit counts its calls and, on the scripted call number, stores a scripted scan code into g_kbd_key (the keyboard handler's job).
   The table lookups are made for every key byte 1..0x58 (beyond that the lookup reads the next data objects, whose layout differs between the programs) (a CRC of the returned codes) and printed for a few well-known ones. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: pf_key_pending pf_key_wait */
extern int pf_key_pending(void), pf_key_wait(void);
extern volatile unsigned char g_kbd_key;
static int polls, set_at, set_val;
void sys_poll_quit(void) { polls++; if (polls == set_at) g_kbd_key = (unsigned char)set_val; }
#ifdef TEST_MODULAR
#include "pf_host.h"                       /* step 3.13: the quit poll registered with the platform (as sys_register_hooks does) */
#endif

int main(void)
{
    int k, r; unsigned long crc = 0; char row[200];
    t_stub_counting = 1;
#ifdef TEST_MODULAR
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.poll = sys_poll_quit; pf_set_host_ops(&h); }
#endif
    for (k = 0; k < 6; k++) {
        static const int vals[] = { 0, 1, 0x1c, 0x39, 0x7f, 0xff };
        g_kbd_key = (unsigned char)vals[k]; polls = 0; set_at = 0; r = pf_key_pending();
        t_line("pending key=%02x -> %d polls=%d key=%02x", vals[k], r, polls, g_kbd_key);
    }
    for (k = 1; k <= 0x58; k++) {
        g_kbd_key = (unsigned char)k; polls = 0; set_at = 0; r = pf_key_wait(); crc = t_crc_long(crc, r);
        if (polls != 0 || g_kbd_key != 0) t_check("key get on a set key: no polls, key cleared", polls * 256 + g_kbd_key, 0);
        if ((k & 15) == 1) { sprintf(row, "get.table %02x:", k); }
        sprintf(row + strlen(row), " %d", r);
        if ((k & 15) == 0 || k == 0x58) t_line("%s", row);
    }
    t_line("get.table crc=%08lx", crc);
    for (k = 0; k < 4; k++) {
        static const int at[] = { 1, 2, 5, 40 }, sc[] = { 0x39, 0x1c, 0x01, 0x4d };
        g_kbd_key = 0; polls = 0; set_at = at[k]; set_val = sc[k]; r = pf_key_wait();
        t_line("get waits: key set at poll %d (scan %02x) -> %d polls=%d key=%02x", at[k], sc[k], r, polls, g_kbd_key);
    }
    g_kbd_key = 0; polls = 0; set_at = 3; set_val = 0x1c; r = pf_key_pending(); t_line("pending then key at poll 3: first %d polls=%d key=%02x", r, polls, g_kbd_key);
    r = pf_key_pending(); t_line("pending again %d polls=%d key=%02x", r, polls, g_kbd_key);
    r = pf_key_pending(); r = pf_key_pending(); t_line("pending third %d polls=%d key=%02x", r, polls, g_kbd_key);
    g_kbd_key = 0;
    return t_done();
}
