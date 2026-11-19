/* @fragment CODE2:m40d80:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
char g_cwd_saved[81];
unsigned char g_dos_find_buf[43];
/* BSS end */
/* @modular CODE2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
#include <dos.h>
#include <stdlib.h>
#include <i86.h>
#include <string.h>
/* @fragment CODE2:m40d80:17 */

/* The error code stored by sys_critical_error_handler; no module reads it. */
unsigned g_dos_error_code = 0;
