/* @modular CODE1 CODE2 */
/* The DOS critical-error handler and its installation (pf_critical_error_install, called by sys_init; lane 4.X5: until
   then sys_init called the C library's _harderr itself).  The handler was moved here from src/engine/core/sys.c by
   lane 4.M1; compiled with its options (link/modular/CODE<n>/order.txt). */
#include <dos.h>
/* @modular CODE1 */
#include "c1pf.h"
#include "c1pfdos.h"
#include "c1gfx.h"
/* DOS critical-error (_harderr) handler: remembers the error code in g_dos_error_code (the database name of the 4 byte
   object in front of g_vmode; it is the DOS error code) and ignores the error (returns 0). */
int __far pf_critical_error_handler(unsigned deverr, unsigned errcode, unsigned __far *devhdr)
{
    (void)deverr; (void)devhdr;     /* the device word and header are not used */
    g_dos_error_code = errcode;
    return 0;
}
/* Installs pf_critical_error_handler as the program's DOS critical-error handler (interrupt 24h, through the C library). */
void pf_critical_error_install(void) { _harderr(pf_critical_error_handler); }
/* @modular CODE2 */
#include "c2pf.h"
#include "c2pfdos.h"
/* DOS critical-error (_harderr) handler: remembers the error code in g_dos_error_code and ignores the error (returns 0). */
int __far pf_critical_error_handler(unsigned deverr, unsigned errcode, unsigned __far *devhdr)
{
    (void)deverr; (void)devhdr;     /* the device word and header are not used */
    g_dos_error_code = errcode;
    return 0;
}
/* Installs pf_critical_error_handler as the program's DOS critical-error handler (interrupt 24h, through the C library). */
void pf_critical_error_install(void) { _harderr(pf_critical_error_handler); }
