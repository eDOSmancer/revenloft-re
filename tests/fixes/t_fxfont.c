/* Fix test (phase 6, docs/fixes.md FIX_B017 / FIX_B097), CODE.1 / CODE.2 twins: res_font_load (src/res/font.c).  The
   loader turns the quit key off while it loads when it was on, and back on at the end; its flag "was on" is set only
   when the key was on, so with the key off the original reads it uninitialised and may turn the quit key on.  With the
   fix the flag starts at 0: a key that was off stays off.  The stack is filled with 0xff first (what an earlier call
   may have left where the flag lies).  The loaded block is as before (the width table behind the sprite set pointer).
   Expected values written by hand (tests/expected-fix/). */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "records.h"
#include "t.h"
extern void *res_font_load(struct res_header *res, int fd);
static int quit_on, enables, disables, sprite_fd;
static unsigned char heap[64];
static char sprites[8];
int res_host_quit_enabled(void) { return quit_on; }
void res_host_quit_disable(void) { disables++; quit_on = 0; }
void res_host_quit_enable(void) { enables++; quit_on = 1; }
void *pf_mem_alloc(int n) { (void)n; memset(heap, 0xee, sizeof heap); return heap; }
void *res_sprite_load(struct res_header *res, int fd) { sprite_fd = fd + res->len * 100; return sprites; }

static int dirty(int n) { volatile unsigned char b[512]; int k; for (k = 0; k < (int)sizeof b; k++) b[k] = 0xff; return b[n & 511] + n; }

static void load(int on)
{
    static char data[16] = { 7, 6, 5, 4, 3, 0, 0, 0, /* trailer: */ 5, 0, 1, 2, 3, 4, 5, 6 };
    struct res_header r; unsigned char *b;
    memset(&r, 0, sizeof r); r.len = 16; P32_SET(r.data, data);
    quit_on = on; enables = disables = 0;
    dirty(on);
    b = res_font_load(&r, 9);
    t_line("quit key %s before: disabled %d, enabled %d, on after %d; block %s, widths %d %d %d %d %d, sprite load fd %d len %d",
           on ? "on" : "off", disables, enables, quit_on, b == heap ? "ok" : "?", b[4], b[5], b[6], b[7], b[8], sprite_fd % 100, sprite_fd / 100);
}

int main(void)
{
#ifdef TEST_CODE1
    t_check("fix.B017 switch on", FIX_B017, 1);
#else
    t_check("fix.B097 switch on", FIX_B097, 1);
#endif
    load(0);
    load(1);
    load(0);
    return t_done();
}
