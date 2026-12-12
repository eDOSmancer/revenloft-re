/* TWIN TEST: the real-mode mouse call of the mouse module m43aa0 (CODE.1: m1cef0), unmodified objects: pf_rm_int33 (DPMI 0300h,
   real-mode interrupt 33h with a register block), pf_mouse_query_swift (function 53C1h through that call) and pf_mouse_reset (function 0
   by inline `int 33h`, the DOS buffer, the swift probe, the "No Mouse Installed" exit).
   The mouse driver is REAL, not faked: the test installs its own real-mode interrupt 33h handler (16 bytes of 8086 code in a DOS memory
   block allocated through DPMI 0100h, vector set through DPMI 0201h) that answers function 0 with [present word, 3 buttons], function
   53C1h with [swift answer word], after storing a byte at es:dx, and leaves every other register alone.  Its three data words (present,
   swift answer, swift byte) are set per case.  The vector is restored at the end.  The callees outside the module are driver-side
   fakes: the DOS memory allocator (pf_dosmem_alloc hands out one pre-allocated DOS block, pf_dosmem_free logs the selector), pf_dos_print,
   the shutdown calls and pf_irq_uninstall (all logged).
   Arms (case -> arm): pf_rm_int33: one path (function 0, 53C1, an unknown function: registers pass through unchanged).
   pf_mouse_query_swift: answer 1 -> true / answer 0 and 2 -> false; es / edx / eax of the register block checked.
   pf_mouse_reset: present + allocation ok + probe true + byte != 0 -> swift = byte, block kept [swift] / probe false -> swift 0, block freed
   [noswift] / probe true, byte 0 -> freed [zero] / allocation fails -> nothing else [noalloc] / no mouse (args n1, n2, n3, one run each since the
   arm ends in exit(1): an atexit hook prints the log and PASSED): n1 config word 0x71 -> no shutdown calls, n2 word 0 with the device word set
   and sound ready -> sfx, music and ail shutdown, n3 word 0, nothing else set -> music shutdown only; then pf_irq_uninstall and exit.
   Run with no argument the program drives the other arms and starts itself three times for the exit arms (spawnl, P_WAIT).  Not reached: the exit status 1 (the atexit hook cannot see it; "pf_mouse_reset
   returned" would show a mutant that returns).
   covers: pf_rm_int33 pf_mouse_query_swift pf_mouse_reset */
/* branch-review: pf_mouse_reset (4.X5)
 *   source: src/platform/dos/mouse.c at phase3 (CODE.1 and CODE.2: the same seven branches in the same order); case ids of
 *           tests/expected/code1/mouse3.txt and code2/mouse3.txt
 *   if#1    g_mouse_present: taken reset [swift], [noswift], [zero byte], [noalloc]; not taken the children n1 .. n3 (no mouse,
 *           case 1 .. 3: the handler answers function 0 with ax = 0)
 *   if#2    (g_mouse_rm_buf = pf_dosmem_alloc(...)) != 0: taken reset [swift] [noswift] [zero byte]; not taken reset [noalloc]
 *           (noalloc: one call, dosmem_alloc, and nothing else)
 *   if#3    pf_mouse_query_swift(): taken reset [swift] (swift=90, the handler's byte) and [zero byte]; not taken reset [noswift]
 *   if#4    !g_mouse_swift: taken reset [noswift] and [zero byte] (dosmem_free(119)); not taken reset [swift] (no dosmem_free)
 *   if#5    device word != 0x71: taken no mouse, case 2 and 3 (music_shutdown); not taken no mouse, case 1 (calls=2: dos_print,
 *           irq_restore)
 *   if#6    sfx_present: taken no mouse, case 2 (sfx_shutdown); not taken no mouse, case 3
 *   if#7    the two ready flags: taken no mouse, case 2 (pf_audio_shutdown(0)); not taken no mouse, case 3
 *   unreached: the return after exit(1) - exit does not return (`mouse_reset returned` would show it)
 *   mutate-branches: 7 of 7 killed (CONFIG=reference)
 *   device: one driver call, int 33h function 0 (inline `int 33h`), first in the function; its results are the installed flag
 *           (ax; the case's present word: present=-1 / 1 / the no-mouse arm) and the button count (bx; buttons=3, the
 *           handler's answer).  The original moves eax / ebx to two frame slots by byte-coded instructions; the change may
 *           hand them over otherwise (a result register, a store through a pointer the driver call does not touch): the same
 *           one call with the same function number, no access before it, and the stores to g_mouse_present /
 *           g_mouse_button_count / g_mouse_swift follow it in the same order.  The DPMI calls (pf_dosmem_alloc, pf_rm_int33
 *           through pf_mouse_query_swift, pf_dosmem_free) are calls of other functions and unchanged
 *   4.X5: today's code: mutate-branches: 7 of 7 killed (CONFIG=modular) - ms_reset returns eax and stores ebx through esi
 *           (lea esi, [frame slot]; mov eax, 0; int 33h; mov [esi], ebx).  In CODE.2 the compiler now stores g_mouse_swift = 0
 *           ahead of g_mouse_button_count (plain stores of two objects no handler reads - docs/refactor/isr_shared.csv has
 *           neither -, both after the driver call and before the test of the installed flag): not "the same order" as the
 *           device line above says of the stores, and not observable
 *   5.J: today's code: mutate-branches: 7 of 7 killed (CONFIG=modular) - the mouse words are members of one object, g_mouse_driver: the same bytes, relocations to the members
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <i86.h>
#include <process.h>
#include "t.h"
#include "lg.h"
#include "p32.h"

struct RMI { int edi, esi, ebp, res, ebx, edx, ecx, eax; short flags, es, ds, fs, gs, ip, cs, sp, ss; };
extern void pf_rm_int33(void *rm_regs);
extern int pf_mouse_query_swift(void);
extern short *pf_mouse_reset(void);
extern struct RMI g_dpmi_rm_regs;
extern unsigned g_mouse_rm_seg;
extern unsigned char *g_mouse_rm_buf;
extern unsigned short g_mouse_rm_sel;
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)
/* lane 5.J: the seven words of the mouse driver record are one object, struct mouse_record g_mouse_driver
   (include/c1state.h / c2state.h, defined in src/platform/dos/mouse_data.c, whose object this test links) */
struct mouse_record { short present, button_count, swift, buttons, unused, col, row; };
extern struct mouse_record g_mouse_driver;
#define g_mouse_present g_mouse_driver.present
#define g_mouse_button_count g_mouse_driver.button_count
#define g_mouse_swift g_mouse_driver.swift
#else
extern short g_mouse_present, g_mouse_button_count, g_mouse_swift;
#endif
struct cfg_s { char unk_00[8]; short unk_08; char unk_0a[0xa]; short unk_14; };
extern P32T(void) g_cfg;
extern int g_snd_music_ready, g_snd_sfx_ready;

/* faked callees */
static unsigned char *fake_buf; static int fake_seg, fake_alloc_ok = 1;
int pf_dosmem_alloc(int size, int *seg, unsigned short *sel)
{ lg("dosmem_alloc", 1, size); if (!fake_alloc_ok) return 0; *seg = fake_seg << 16; *sel = 0x77; return (int)fake_buf; }
int pf_dosmem_free(int sel) { lg("dosmem_free", 1, sel); return 0; }
void pf_dos_print(char *s) { lg_s("dos_print", s); }
void snd_sfx_shutdown(void) { lg("sfx_shutdown", 0); }
void snd_music_shutdown(void) { lg("music_shutdown", 0); }
#ifdef TEST_MODULAR
#include "pf_host.h"                       /* step 3.13: the engine's services registered with the platform (as sys_register_hooks does) */
#endif
#ifdef TEST_CODE1
void FUN_0001e6ea(int a) { lg("ail_shutdown", 1, a); }               /* CODE.1: pf_audio_shutdown (twins.csv has no pair for it) */
#else
void pf_audio_shutdown(int a) { lg("ail_shutdown", 1, a); }
#endif
void pf_irq_uninstall(void) { lg("irq_restore", 0); }
int pf_mouse_present(void) { return 1; }
void sys_idle(void) { }
int pf_key_pending(void) { return 0; }
int pf_key_wait(void) { return 0; }
void pf_key_clear_held(void) { }
void pf_key_restore_last(void) { }

/* real-mode handler: data words at +0 (present), +2 (swift answer), +4 (swift byte); code at +0x10 */
static const unsigned char code[] = {
    0x3d, 0x00, 0x00,                 /* cmp ax,0 */
    0x75, 0x08,                       /* jne L1 */
    0x2e, 0xa1, 0x00, 0x00,           /* mov ax,cs:[0] */
    0xbb, 0x03, 0x00,                 /* mov bx,3 */
    0xcf,                             /* iret */
    0x3d, 0xc1, 0x53,                 /* L1: cmp ax,53c1h */
    0x75, 0x10,                       /* jne L2 */
    0x53,                             /* push bx */
    0x89, 0xd3,                       /* mov bx,dx */
    0x2e, 0xa0, 0x04, 0x00,           /* mov al,cs:[4] */
    0x26, 0x88, 0x07,                 /* mov es:[bx],al */
    0x5b,                             /* pop bx */
    0x2e, 0xa1, 0x02, 0x00,           /* mov ax,cs:[2] */
    0xcf,                             /* iret */
    0xcf                              /* L2: iret */
};
static unsigned char *blk; static int blk_seg, blk_sel, buf_seg, buf_sel; static unsigned old_seg, old_off;

static int dpmi_alloc(int paras, int *seg, int *sel)
{ union REGS in, out; in.x.eax = 0x100; in.x.ebx = paras; int386(0x31, &in, &out); if (out.x.cflag & 1) return 0; *seg = out.w.ax; *sel = out.w.dx; return 1; }
static void dpmi_free(int sel) { union REGS in, out; in.x.eax = 0x101; in.x.edx = sel; int386(0x31, &in, &out); }
static void set_vector(unsigned seg, unsigned off) { union REGS in, out; in.x.eax = 0x201; in.x.ebx = 0x33; in.x.ecx = seg; in.x.edx = off; int386(0x31, &in, &out); }
static void data(int present, int swift_answer, int swift_byte) { *(unsigned short *)blk = (unsigned short)present; *(unsigned short *)(blk + 2) = (unsigned short)swift_answer; blk[4] = (unsigned char)swift_byte; }

static void state(const char *id)
{
    t_line("%s: present=%d buttons=%d swift=%d rm_buf=%s rm_seg=%s rm_sel=%04x", id, g_mouse_present, g_mouse_button_count, g_mouse_swift,
           g_mouse_rm_buf == fake_buf ? "block" : g_mouse_rm_buf ? "OTHER" : "null", (g_mouse_rm_seg >> 16) == (unsigned)fake_seg ? "block" : "other", g_mouse_rm_sel);
    lg_dump("  calls");
}

static void on_exit_hook(void)
{
    set_vector(old_seg, old_off); dpmi_free(blk_sel); dpmi_free(buf_sel);
    t_line("exit(1) reached: calls follow");
    lg_dump("  calls");
    t_done();
}

int main(int argc, char **argv)
{
    int mode = argc > 1 ? argv[1][1] - '0' : 0;
    struct RMI r; union REGS in, out; static struct cfg_s cfg; int k, n; short *p;
    t_stub_counting = 1;
#ifdef TEST_MODULAR
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.sfx_shutdown = snd_sfx_shutdown; h.music_shutdown = snd_music_shutdown; pf_set_host_ops(&h); }
#endif
    if (!dpmi_alloc(16, &blk_seg, &blk_sel) || !dpmi_alloc(8, &buf_seg, &buf_sel)) { t_line("no DOS memory"); return t_done(); }
    blk = (unsigned char *)(blk_seg << 4); fake_buf = (unsigned char *)(buf_seg << 4); fake_seg = buf_seg;
    memset(blk, 0, 256); memcpy(blk + 0x10, code, sizeof code);
    in.x.eax = 0x200; in.x.ebx = 0x33; int386(0x31, &in, &out); old_seg = out.w.cx; old_off = out.w.dx;
    set_vector(blk_seg, 0x10);
    P32_SET(g_cfg, &cfg);

    if (mode == 0) {
        /* pf_rm_int33 on its own: function 0, function 53C1h writing a byte at es:dx, an unknown function */
        data(0xffff, 1, 0x5a);
        memset(&r, 0, sizeof r); r.eax = 0; r.ebx = 0x1234; r.ecx = 0x55; pf_rm_int33(&r);
        t_line("rm_int33 fn0: ax=%04x bx=%04x cx=%02x", r.eax & 0xffff, r.ebx & 0xffff, r.ecx & 0xff);
        data(0, 1, 0x5a); memset(&r, 0, sizeof r); pf_rm_int33(&r); t_line("rm_int33 fn0, no mouse: ax=%04x bx=%04x", r.eax & 0xffff, r.ebx & 0xffff);
        data(0xffff, 1, 0x5a); memset(fake_buf, 0, 16); memset(&r, 0, sizeof r); r.eax = 0x53c1; r.es = (short)fake_seg; r.edx = 3; pf_rm_int33(&r);
        t_line("rm_int33 fn53c1: ax=%04x buf[3]=%02x buf[0]=%02x es=%s", r.eax & 0xffff, fake_buf[3], fake_buf[0], r.es == fake_seg ? "same" : "changed");
        memset(&r, 0, sizeof r); r.eax = 7; r.ecx = 11; r.edx = 22; pf_rm_int33(&r); t_line("rm_int33 fn7: ax=%d cx=%d dx=%d", r.eax & 0xffff, r.ecx & 0xffff, r.edx & 0xffff);

        /* pf_mouse_query_swift: the answer word of the handler decides; the register block is rebuilt each time */
        for (k = 0; k < 3; k++) {
            static const int answer[3] = { 1, 0, 2 };
            data(0xffff, answer[k], 0x40 + k); memset(fake_buf, 0xcc, 8); g_mouse_rm_seg = (unsigned)fake_seg << 16;
            memset(&g_dpmi_rm_regs, 0x77, sizeof g_dpmi_rm_regs);
            n = pf_mouse_query_swift();
            t_line("query_swift answer=%d -> %d; regs: ax=%04x dx=%d es=%s buf0=%02x", answer[k], n, g_dpmi_rm_regs.eax & 0xffff, g_dpmi_rm_regs.edx & 0xffff,
                   g_dpmi_rm_regs.es == fake_seg ? "buffer" : "other", fake_buf[0]);
            t_line("  other registers cleared: ebx=%d ecx=%d edi=%d flags=%d", g_dpmi_rm_regs.ebx, g_dpmi_rm_regs.ecx, g_dpmi_rm_regs.edi, g_dpmi_rm_regs.flags);
        }

        /* pf_mouse_reset with a mouse */
        data(0xffff, 1, 0x5a); lg_reset(); memset(fake_buf, 0, 8); g_mouse_swift = 99; g_mouse_present = 0; fake_alloc_ok = 1;
        p = pf_mouse_reset(); t_line("reset [swift]: ret=%s", p == &g_mouse_present ? "&present" : "OTHER"); state("  swift");
        data(0xffff, 0, 0x5a); lg_reset(); memset(fake_buf, 0, 8); g_mouse_swift = 99;
        p = pf_mouse_reset(); t_line("reset [noswift]: ret=%s", p == &g_mouse_present ? "&present" : "OTHER"); state("  noswift");
        data(0xffff, 1, 0); lg_reset(); memset(fake_buf, 0x33, 8); g_mouse_swift = 99;
        p = pf_mouse_reset(); t_line("reset [zero byte]: ret=%s", p == &g_mouse_present ? "&present" : "OTHER"); state("  zero");
        data(0x0001, 1, 0x7f); lg_reset(); g_mouse_swift = 99; fake_alloc_ok = 0; g_mouse_rm_buf = 0; g_mouse_rm_seg = 0; g_mouse_rm_sel = 0;
        p = pf_mouse_reset(); t_line("reset [noalloc]: ret=%s", p == &g_mouse_present ? "&present" : "OTHER"); state("  noalloc");
        fake_alloc_ok = 1;
        t_line("stubs hit total=%d", t_stub_report());
        /* the no-mouse arms end in exit(1): each runs in a child process (this program again, argument n1 .. n3); the vector is ours meanwhile */
        for (k = 1; k <= 3; k++) {
            char arg[3]; int rc; arg[0] = 'n'; arg[1] = (char)('0' + k); arg[2] = 0;
            t_line("== child %s", arg);
            rc = spawnl(P_WAIT, argv[0], argv[0], arg, (char *)0);
            t_line("child %s finished, spawn result %s", arg, rc == 1 ? "1 (exit status 1)" : rc == -1 ? "-1 (spawn failed)" : "other");
        }
    } else {
        /* no mouse: the exit arms (one per run) */
        data(0, 1, 0x5a); lg_reset(); g_mouse_swift = 99; g_snd_music_ready = g_snd_sfx_ready = 0;
        memset(&cfg, 0, sizeof cfg);
        if (mode == 1) { cfg.unk_08 = 0x71; cfg.unk_14 = 5; g_snd_music_ready = 1; }
        if (mode == 2) { cfg.unk_08 = 0x70; cfg.unk_14 = 5; g_snd_sfx_ready = 1; }
        if (mode == 3) { cfg.unk_08 = 0; cfg.unk_14 = 0; }
        t_line("no mouse, case %d", mode);
        atexit(on_exit_hook);
        pf_mouse_reset();
        t_line("mouse_reset returned");
    }
    set_vector(old_seg, old_off); dpmi_free(blk_sel); dpmi_free(buf_sel);
    return t_done();
}
