/* @modular CODE1 CODE2 */
/* DOS backend of the platform services that game and engine code used to ask of DOS, the BIOS or the hardware
   directly (docs/REFACTOR.md 2.5 and 4.3, phase 3 step 3.1): the mouse motion counters and the event callback
   (int 33h), the save-slot directory functions (C library and the FCB delete of int 21h), the free disk space, the
   PC speaker, the sound card mixer port and the interrupt flag.  Each program gets the functions its code calls
   (the modular link holds only the C library objects of the original link).  Each function is the call its caller made before,
   with the same arguments, so that the behaviour is the caller's old one.  Made in phase 3: no original, no row in
   the symbol database. */
#include <stddef.h>
#include <string.h>
#include <dos.h>
#include <i86.h>
#include <conio.h>
#include <direct.h>
#include "pf_file.h"
#include "pf_input.h"
#include "pf_audio.h"
#include "pf_sys.h"

extern void __far pf_mouse_callback_stub();                   /* src/platform/dos/mouse_cb.asm */

/* ---- input */

/* @modular CODE2 */
/* int 33h function 0Bh: the motion counters since the last read; DX (vertical) comes back in the low word, CX
   (horizontal) in the high word of eax */
unsigned motion_read(void);
#pragma aux motion_read = 0xb8 0x0b 0x00 0x00 0x00 0xcd 0x33 0xc1 0xe1 0x10 0x66 0x89 0xd1 0x89 0xc8 value [eax] modify [ecx edx];
void pf_mouse_get_motion(int *drow, int *dcol)
{
    unsigned v = motion_read();
    *drow = (short)v;
    *dcol = (short)(v >> 16);
}

/* @modular CODE1 CODE2 */
/* int 33h function 0Ch: the driver calls pf_mouse_callback_stub for the events in event_mask.  The register blocks are
   the program's own (defined with the engine's mouse data for the layout; other int 33h calls share them) */
#include <i86.h>
/* @modular CODE1 */
extern union REGS g_mouse_regs_in, g_mouse_regs_out; extern struct SREGS g_mouse_sregs;
#define PF_REGS_IN g_mouse_regs_in
#define PF_REGS_OUT g_mouse_regs_out
#define PF_SREGS g_mouse_sregs
/* @modular CODE2 */
extern union REGS g_dos_regs_in, g_dos_regs_out; extern struct SREGS g_dos_sregs;
#define PF_REGS_IN g_dos_regs_in
#define PF_REGS_OUT g_dos_regs_out
#define PF_SREGS g_dos_sregs
/* @modular CODE1 CODE2 */
void pf_mouse_install_callback(int event_mask)
{
    void (__far *handler)() = pf_mouse_callback_stub;
    PF_REGS_IN.w.ax = 0xc;
    PF_REGS_IN.w.cx = event_mask;
    PF_REGS_IN.x.edx = FP_OFF(handler);
    PF_SREGS.es = FP_SEG(handler);
    int386x(0x33, &PF_REGS_IN, &PF_REGS_OUT, &PF_SREGS);
}

/* @modular CODE2 */
/* ---- files and directories */

typedef char pf_find_fits[sizeof(struct pf_find) >= sizeof(struct find_t) && offsetof(struct pf_find, name) == offsetof(struct find_t, name) ? 1 : -1];

int pf_find_open(const char *pattern, struct pf_find *f) { return _dos_findfirst(pattern, 0, (struct find_t *)f) == 0; }
int pf_find_more(struct pf_find *f) { return _dos_findnext((struct find_t *)f) == 0; }
int pf_dir_change(const char *path) { return chdir(path); }

/* int 21h function 13h: delete the files an FCB request names (drive byte, 11 name bytes with '?' wildcards) */
void fcb_delete(const char *fcb);
#pragma aux fcb_delete = 0xb4 0x13 0xcd 0x21 parm [edx] modify [eax];
void pf_file_delete_fcb(const char *request) { fcb_delete(request); }

/* the free space of the current drive in bytes (clusters x sectors x bytes, unsigned 32-bit as the game computed it) */
int pf_disk_free(unsigned *bytes)
{
    struct diskfree_t d; unsigned n;
    if (_dos_getdiskfree(0, &d) != 0) return -1;
    n = d.bytes_per_sector;
    n *= d.sectors_per_cluster;
    n *= d.avail_clusters;
    *bytes = n;
    return 0;
}

/* @modular CODE1 CODE2 */
/* ---- sound */

void pf_speaker_on(unsigned hz) { sound(hz); }
void pf_speaker_off(void) { nosound(); }
/* @modular CODE2 */
void pf_mixer_write(int io_base, int reg, int value) { outp(io_base + 4, reg); outp(io_base + 5, value); }
/* @modular CODE1 */

/* ---- system (CODE.1: CODE.2 does not mask the mouse callback) */

void pf_irq_disable(void) { _disable(); }
void pf_irq_enable(void) { _enable(); }
