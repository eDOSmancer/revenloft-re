/* Fake of CODE.1 m17f50 (timer / keyboard) for the relinked program (docs/REFACTOR.md, section 5.6).
   No interrupt is hooked.  The tick counter is the virtual clock of tests/fake/script.c: every read advances it by
   one, so every busy-wait ends after a fixed number of reads; `tick N` in the script sets it (the roll screen seeds
   srand with it).  Keys come from the script, strictly in order with the clicks.  The game's Esc / quit check
   FUN_00019ae8 (m184d0) is called where the real key readers call it.  Defines every public symbol of m17f50. */
#include <stdlib.h>
#include "script.h"
extern void FUN_00019ae8(void);

unsigned char B000389d0_eu[24];
unsigned char DAT_00032918, DAT_00032919, DAT_0003291a, DAT_0003291b, DAT_0003291c, DAT_0003291d;
unsigned char DAT_0003291e[6], DAT_00032924[6], DAT_0003292a[6];
unsigned char DAT_00032930, DAT_00032931[3];
volatile int DAT_00032934;
unsigned short DAT_00032938[89];

unsigned FUN_00017f50(void) { DAT_00032934 = (int)++fk_clock; return (unsigned)fk_clock; }
void __interrupt __far LAB_00017f5c(void) { }
void FUN_00017f8c(int v) { fk_clock = (unsigned long)v; }
void FUN_00017fa8(int k) { k = k; }
void FUN_0001802c(int k) { k = k; }
int FUN_0001808c(int k) { k = k; return 0; }
void __interrupt __far FUN_000180bc(void) { }
void FUN_00018270(void) { }
int FUN_00018278(int m) { return DAT_0003291b & m; }
int FUN_0001828c(void) { int v = DAT_0003291c; DAT_0003291c = 0; return v; }
static int pending(void) { return fk_next() == FK_KEY; }
int FUN_000182a4(void) { FUN_00019ae8(); if (!pending()) fk_stall(); return pending(); }
int FUN_000182c0(void)                      /* wait for a key, return its code */
{
    int c;
    for (;;) {
        FUN_00019ae8();
        if (pending()) { c = fk_arg(0); fk_pop(); return c; }
        if (fk_next() == FK_END) fk_fail(3, "key wanted, script exhausted");
        fk_stall(); ++fk_clock;
    }
}
void FUN_000182ec(void) { }
void FUN_00018304(void) { DAT_0003291a = 0; }
int FUN_0001831c(void) { FUN_00019ae8(); if (pending()) return fk_arg(0); fk_stall(); return 0; }
void __interrupt __far LAB_00018338(void) { }
int fk_program_command(const char *w, int n, char a[5][48]) { w = w; n = n; a = a; return 0; }
void FUN_00018398(void) { DAT_0003291d = 1; fk_cmd_ok = 1; fk_log("irq fake: install (nothing hooked)"); }
void FUN_00018424(void) { DAT_0003291d = 0; }
int FUN_00018484(void) { return DAT_0003291d; }
