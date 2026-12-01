/* @fragment CODE2:m43aa0:1 */
/* @fragment CODE1:m1cef0:1 CODE2:m43aa0:2 */
/* Uninitialised data of this module. */
short g_mouse_status_row;
short g_mouse_status_col;
/* @fragment CODE1:m1cef0:2 */
/* @fragment CODE2:m43aa0:3 */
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
