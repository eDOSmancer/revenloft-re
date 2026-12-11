/* @fragment CODE2:m43aa0:1 */
/* @fragment CODE1:m1cef0:1 CODE2:m43aa0:2 */
/* Uninitialised data of this module. */
/* the mouse driver record (lane 5.J): the reset's answer (present, button count, swift) and the status (buttons, a word
   nothing writes, column, row) - one object, struct mouse_record of include/c1state.h / c2state.h, whose members stand
   for the original's seven objects g_mouse_present, g_mouse_button_count, g_mouse_swift, g_mouse_status_buttons,
   g_pad_00038a62 (CODE.1) / g_mouse_unused (CODE.2), g_mouse_status_col, g_mouse_status_row (link/modular/statemap.txt).
   pf_mouse_reset returns &present and its callers read short[3] from there (src/platform/dos/mousedrv.c through
   g_mouse_state); pf_mouse_read_status returns &buttons, read as short[4] (cursor_init / mouse_init_cursor: [2] / [3]).
   As seven objects the two records held together only while the compiler's name-hash order put them so: lane 4.A1
   took the second status word out as a filler (the start position read wrong; lane 5.G restored it under its phase-3
   name), and Open Watcom 2 orders the seven otherwise in CODE.1 (mstart1 read other objects).  One object, no compiler
   can reorder it.  It stays in this file, not in a definitions file of its own as the other state objects: a file of
   its own is linked as an object of its own, whose segment the linker aligns - two bytes of gap behind g_dpmi_rm_regs
   and every later object of the data moved; here the compiler puts it directly behind g_dpmi_rm_regs, where the
   original has the seven (the unit tests link this file's object, so they reach the record by its members).  The type
   is completed by the state header included below. */
struct mouse_record g_mouse_driver;
/* @fragment CODE1:m1cef0:2 */
/* @fragment CODE2:m43aa0:3 */
/* @fragment CODE1:m1cef0:3 CODE2:m43aa0:4 */
struct dpmi_rm_regs g_dpmi_rm_regs;
/* BSS end */
/* @modular CODE1 */
#include "c1ail.h"
#include "c1eng.h"
#include "c1pf.h"
#include "c1pfdos.h"
#include "c1state.h"    /* struct mouse_record g_mouse_driver (lane 5.J) */
#include "pf_dos.h"
#include "c1snd.h"
#include <stdlib.h>
#include <i86.h>
#include <string.h>
/* @fragment CODE1:m1cef0:7 */

/* Asks the driver for the SWIFT (Cyberman-type 3D mouse) extension: real-mode call with AX = 53C1h and
   the real-mode buffer g_mouse_rm_seg:0 in ES:DX. Returns non-zero if the driver answers with AX = 1.
   The answer data is left in the buffer g_mouse_rm_buf. */
P32T(uchar) g_mouse_rm_buf = P32_INIT(0); unsigned g_mouse_rm_seg = 0; unsigned short g_mouse_rm_sel = 0;
/* @modular CODE2 */
#include "c2ail.h"
#include "c2eng.h"
#include "c2pf.h"
#include "c2pfdos.h"
#include "c2state.h"    /* struct mouse_record g_mouse_driver (lane 5.J) */
#include "pf_dos.h"
#include "c2snd.h"
#include <i86.h>
#include <string.h>
#include <stdlib.h>
/* @fragment CODE2:m43aa0:18 */

P32T(uchar) g_mouse_rm_buf = P32_INIT(0);
unsigned g_mouse_rm_seg = 0;
unsigned short g_mouse_rm_sel = 0;
