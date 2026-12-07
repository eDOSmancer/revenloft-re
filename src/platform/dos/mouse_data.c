/* @fragment CODE2:m43aa0:1 */
/* @fragment CODE1:m1cef0:1 CODE2:m43aa0:2 */
/* Uninitialised data of this module. */
short g_mouse_status_row;
short g_mouse_status_col;
/* @fragment CODE1:m1cef0:2 */
/* the second word of the status record: the callers read g_mouse_status_buttons as the record short[4] - buttons, this
   word, column (g_mouse_status_col), row (g_mouse_status_row) - in cursor_init / mouse_init_cursor (the start position
   [2] / [3]); no code writes it.  Taken out as a filler in lane 4.A1, which moved [2] / [3] onto the row and the object
   behind (the cursor's start position read wrong); restored in lane 5.G (docs/REFACTOR.md 6.6 "Status: 5.G").  The
   name is phase 3's: the compiler orders these objects by their names' hash chain (tools/bssfit.py, docs/BSS.md), and
   this one puts the word between the buttons and the column, where the original has it. */
short g_pad_00038a62;
/* @fragment CODE2:m43aa0:3 */
/* the status record's second word, as in CODE.1 (above; the name phase 3's, for the same reason) */
short g_mouse_unused;
/* @fragment CODE1:m1cef0:3 CODE2:m43aa0:4 */
short g_mouse_status_buttons;
short g_mouse_swift;
short g_mouse_button_count;
short g_mouse_present;
struct dpmi_rm_regs g_dpmi_rm_regs;
/* BSS end */
/* @modular CODE1 */
#include "c1ail.h"
#include "c1eng.h"
#include "c1pf.h"
#include "c1pfdos.h"
#include "pf_dos.h"
#include "c1snd.h"
#include <stdlib.h>
#include <i86.h>
#include <string.h>
/* @fragment CODE1:m1cef0:7 */

/* Asks the driver for the SWIFT (Cyberman-type 3D mouse) extension: real-mode call with AX = 53C1h and
   the real-mode buffer g_mouse_rm_seg:0 in ES:DX. Returns non-zero if the driver answers with AX = 1.
   The answer data is left in the buffer g_mouse_rm_buf. */
unsigned char *g_mouse_rm_buf = 0; unsigned g_mouse_rm_seg = 0; unsigned short g_mouse_rm_sel = 0;
/* @modular CODE2 */
#include "c2ail.h"
#include "c2eng.h"
#include "c2pf.h"
#include "c2pfdos.h"
#include "pf_dos.h"
#include "c2snd.h"
#include <i86.h>
#include <string.h>
#include <stdlib.h>
/* @fragment CODE2:m43aa0:18 */

unsigned char *g_mouse_rm_buf = 0;
unsigned g_mouse_rm_seg = 0;
unsigned short g_mouse_rm_sel = 0;
