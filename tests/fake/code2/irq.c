/* Fake of CODE.2 m40700 (timer / keyboard) for the relinked program (docs/REFACTOR.md, section 5.6).
   No interrupt is hooked.  FUN_00040700 is the virtual clock of tests/fake/script.c: every read advances it by one
   (its low 16 bits are never 0: FUN_000390d0 would then seed from the BIOS tick) and calls the game's per-tick hook
   FUN_00029c80 as the timer handler does (not re-entered: the hook reads the clock itself).  Keys come from the
   script; a key is held for one main-loop iteration.  The main loop calls the Space latch FUN_00040ac8 exactly once
   per iteration: that is where iterations are counted and where the script's `call` events run (a quiet point:
   between two frames).  Defines every public symbol of m40700. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <io.h>
#include "script.h"
extern void FUN_0003f868(void), FUN_00029c80(void);
extern void FUN_00017938(void), FUN_000271fc(int);
extern int FUN_000166e8(int);
extern int DAT_0005c6c8, DAT_0005a7e4, DAT_0005c658, B000755d0_ao, B000755d4_ak;
extern unsigned char DAT_0005ef4e, DAT_0005c054[768], B000718e0_iO[0x920], B00072200_ew[0x20];
extern unsigned char DAT_00051760, ___Argc;  /* first game data object, first library object behind the game's data */

unsigned char B0007b6c4_dQ[12];
volatile unsigned char DAT_0005f570, DAT_0005f572, DAT_0005f574, DAT_0005f588;
unsigned char DAT_0005f571, DAT_0005f573, DAT_0005f575, DAT_0005f589[3];
void (__interrupt __far *DAT_0005f576)(), (__interrupt __far *DAT_0005f57c)(), (__interrupt __far *DAT_0005f582)();
volatile int DAT_0005f58c;
int DAT_0005f590[89];

static int frozen, in_hook, auto_keys;
long fk_calls[8];                           /* calls of the fake entry points, for the progress lines of FAKE.LOG */
void fk_count(int k)
{
    if (!(++fk_calls[k] % 20000)) fk_log("calls: clock %ld b40 %ld ad8 %ld aec %ld mouse %ld abc %ld; frames %lu", fk_calls[0], fk_calls[1], fk_calls[2], fk_calls[3], fk_calls[4], fk_calls[5], fk_frames);
}
int FUN_00040700(void)
{
    fk_count(0);
    if (!frozen) {
        if (!(++fk_clock & 0xffff)) ++fk_clock;
        if (!in_hook) { in_hook = 1; FUN_00029c80(); in_hook = 0; }
    }
    DAT_0005f58c = (int)fk_clock;
    return (int)fk_clock;
}
void __interrupt __far LAB_00040708(void) { }
void FUN_00040738(int v) { fk_clock = (unsigned long)v; }
void FUN_00040748(int key) { key = key; }
void FUN_000407f0(int key) { key = key; }
int FUN_000408bc(int key) { key = key; return 0; }
void FUN_000408f4(void) { }
void __interrupt __far LAB_000408f8(void) { }
static int key_now(void) { return fk_next() == FK_KEY ? fk_arg(0) : 0; }
int FUN_00040abc(int mask) { fk_count(5); return fk_next() == FK_KEY ? fk_arg(1) & mask : 0; }

#define crc fk_crc
static void screen(FILE *f)                 /* CRCs of the four planes of the shown page (unchained 320 x 400) */
{
    int plane, oldidx, oldmap; unsigned char *page = (unsigned char *)0xa0000 + DAT_0005ef4e * 0x8000;
    oldidx = inp(0x3ce); outp(0x3ce, 4); oldmap = inp(0x3cf);
    fprintf(f, "shown page %d planes", DAT_0005ef4e);
    for (plane = 0; plane < 4; plane++) { outp(0x3cf, plane); fprintf(f, " %08lx", crc(0, page, 32000)); }
    outp(0x3cf, oldmap); outp(0x3ce, oldidx);
    fprintf(f, "\n");
}
static void dump(void)
{
    FILE *f = fopen("DUMP.TXT", "a");
    if (!f) return;
    fprintf(f, "frame %lu clock %lu gameclock %d level %d pos %08x,%08x facing %d\n", fk_frames, fk_clock, DAT_0005a7e4, DAT_0005c6c8, B000755d0_ao, B000755d4_ak, DAT_0005c658);
    fprintf(f, "party crc %08lx flags crc %08lx palette crc %08lx data crc %08lx (%lu bytes)\n", crc(0, B000718e0_iO, 0x920), crc(0, B00072200_ew, 0x20),
            crc(0, DAT_0005c054, 768), crc(0, &DAT_00051760, (unsigned long)(&___Argc - &DAT_00051760)), (unsigned long)(&___Argc - &DAT_00051760));
    screen(f); fclose(f);
}
/* resource group g (FUN_0003f2ec opens RES0..RES10 as groups 0..10): every entry made resident by the game's own
   FUN_0003ecb4(idx, g), then a line per entry: type and CRC of the block it holds (length from the C library's
   heap header behind the allocator's 10-byte header, minus 16: no padding byte counted); an entry the game had not
   loaded itself is released again by its FUN_0003efd0 (all of a group do not fit in memory).  Entries whose blocks hold
   pointers have CRCs that depend on the heap layout: valid while the code is byte-identical (phases 1 - 2). */
struct fk_rec { unsigned short type : 4, locked : 1; unsigned char loaded; unsigned short used; unsigned char *data; };
struct fk_grp { int fh, nloaded, n; struct fk_rec *rec; };
extern struct fk_grp *DAT_0005f0b8; extern void FUN_0003ecb4(int, int), FUN_0003efd0(int, int);
static void resources(int g)
{
    int k, was_loaded; unsigned long all = 0, z; struct fk_rec *r; FILE *f;
    for (k = 0; k < DAT_0005f0b8[g].n; k++) {
        was_loaded = DAT_0005f0b8[g].rec[k].loaded; auto_keys = 0;
        if (!was_loaded) {                      /* an unused slot of the offset table: the game would stop ("non-resource") */
            long off = 0; unsigned short magic = 0; int fh = DAT_0005f0b8[g].fh;
            lseek(fh, k * 4L + 4, SEEK_SET); read(fh, &off, 4); lseek(fh, off, SEEK_SET); read(fh, &magic, 2);
            if (magic != 0x4845) { fk_out("res %d.%d no resource (offset %lx)", g, k, off); continue; }
        }
        FUN_0003ecb4(k, g); r = &DAT_0005f0b8[g].rec[k];
        z = r->data ? (*(unsigned long *)(r->data - 14) & ~1UL) : 0; z = z > 30 ? z - 30 : 0;
        f = fopen("DUMP.TXT", "a");
        if (f) { fprintf(f, "res %d.%d type %d crc %08lx (%lu)\n", g, k, r->type, r->data ? crc(0, r->data, z) : 0UL, z); fclose(f); }
        all = crc(all, (unsigned char *)&z, 4);
        if (!was_loaded) FUN_0003efd0(k, g);     /* released again (by the game's own function): memory stays free */
    }
    fk_out("res %d: %d entries", g, DAT_0005f0b8[g].n);
}
int fk_program_command(const char *w, int n, char a[5][48])
{
    n = n;
    if (!strcmp(w, "res")) resources((int)fk_value(a[0]));
    else if (!strcmp(w, "dump")) dump();
    else if (!strcmp(w, "screen")) { FILE *f = fopen("DUMP.TXT", "a"); if (f) { fprintf(f, "%s ", a[0]); screen(f); fclose(f); } }
    else return 0;
    return 1;
}
int FUN_00040ac8(void)                      /* Space latch: once per main-loop iteration (the quiet point) */
{
    int k, a;
    fk_frame();
    if (fk_next() == FK_KEY) fk_pop();       /* the key was held during this iteration */
    for (;;) {
        fk_cmd_ok = 1; k = fk_next(); fk_cmd_ok = 0;
        if (k != FK_CALL) break;
        k = fk_arg(0); a = fk_arg(1); fk_pop(); frozen = 1;
        if (k == FK_LOAD) FUN_00017938();
        else if (k == FK_SAVE) fk_log("save returned %d", FUN_000166e8(a));
        else if (k == FK_SAVELEVEL) FUN_000271fc(DAT_0005c6c8);
        else if (k == FK_DUMP) dump();
        else if (k == FK_EXIT) { fk_log("exit %d", a); exit(a); }
        frozen = 0;
    }
    if (fk_next() == FK_END) fk_fail(1, "script exhausted in the main loop");
    return 0;
}
int FUN_00040ad8(void) { fk_count(2); FUN_0003f868(); return key_now() != 0; }
int FUN_00040aec(void)                      /* wait for a key */
{
    int c;
    for (;;) {
        fk_count(3); FUN_0003f868();
        if ((c = key_now()) != 0) { fk_pop(); return c; }
        if (fk_in_cmd && fk_auto_row >= 0) {
            if (++auto_keys > 200) fk_fail(5, "200 auto keys in one command: the game asks again and again");
            fk_log("auto key %d clock %lu", fk_auto_key, fk_clock); return fk_auto_key;
        }
        if (fk_next() == FK_END) fk_fail(3, "key wanted, script exhausted");
        fk_stall(); FUN_00040700();
    }
}
void FUN_00040b1c(void) { }
void FUN_00040b2c(void) { }
extern short *FUN_00043cb0(void);
/* the key peek is also where mouse events arrive between the game's own polls: loops of the game that wait on the
   click ring and the keyboard only (the inventory, FUN_00023118) get the script's clicks as the driver's interrupt
   would deliver them (tests/fake/code2/mouse.c) */
int FUN_00040b40(void) { fk_count(1); FUN_0003f868(); FUN_00043cb0(); return key_now(); }
void __interrupt __far LAB_00040b54(void) { }
void FUN_00040bb4(void) { DAT_0005f575 = 1; fk_clock = 1; fk_log("irq fake: install (nothing hooked)"); }
void FUN_00040c38(void) { DAT_0005f575 = 0; }
int FUN_00040c94(void) { return DAT_0005f575; }
