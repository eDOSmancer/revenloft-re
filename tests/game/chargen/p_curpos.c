/* PART of the test chgen1 (tests/unit/t_chgen1.c calls part_curpos).
   Class 1 unit test, CODE.1 (Watcom 9.5b): cursor_get_state of m150c0 reads the cursor record (x, y, shape) into three
   caller variables.  Unmodified object build/CODE1/cc/M150C0.OBJ, generated stubs.  Fixture: the cursor record
   g_cursor (struct MCUR as in t_mhand1.c); the module's uninitialised data is marked and shown unchanged. */
#include <stdio.h>
#include "t.h"
extern void cursor_get_state(short *a, short *b, short *c);
struct MCUR { short shape, y, x, on; char img[522]; };
extern struct MCUR g_cursor;

int part_curpos(void)
{
    static const short v[] = { 0, 1, -1, 0x7fff, -0x8000, 319, 399, 0x1234 };
    int i, j, changed = 0; short a, b, c; unsigned char *lo, *hi; unsigned long before, after; t_span ex[1];
    t_check("region m150c0.bss known", t_region("m150c0.bss", &lo, &hi), 1);
    ex[0].p = &g_cursor; ex[0].n = 8;
    for (i = 0; i < 8; i++) for (j = 0; j < 8; j++) {
        t_fill(lo, hi, 0x5a);
        g_cursor.x = v[i]; g_cursor.y = v[j]; g_cursor.shape = v[(i + j) & 7]; g_cursor.on = 1;
        a = b = c = 0x4321;
        before = t_crc_except(lo, hi, ex, 1);
        cursor_get_state(&a, &b, &c);
        after = t_crc_except(lo, hi, ex, 1); if (before != after) changed++;
        t_line("curpos.x%d.y%d a=%d b=%d c=%d", v[i], v[j], a, b, c);
    }
    t_check("cases that changed data outside the cursor record's first 8 bytes", changed, 0);
    return 0;
}
