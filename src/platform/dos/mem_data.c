/* @fragment CODE2:m40d80:1 */
/* Uninitialised data of this module. */
char g_cwd_saved[81];
struct find_t g_dos_find_buf;
/* BSS end */
/* @modular CODE2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2pfdos.h"
#include "c2res.h"
#include <dos.h>
#include <stdlib.h>
#include <i86.h>
#include <string.h>
/* @fragment CODE2:m40d80:17 */

/* The error code stored by pf_critical_error_handler; no module reads it. */
unsigned g_dos_error_code = 0;
