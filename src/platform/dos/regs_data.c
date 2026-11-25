/* @modular CODE1 CODE2 */
/* The register blocks of the platform's int 386x calls (src/platform/dos/services.c: PF_REGS_IN, PF_REGS_OUT,
   PF_SREGS).  Moved here by lane 4.M1 from the engine's definitions files (CODE.1 src/engine/gfx/cursor_data.c, its
   uninitialised data; CODE.2 src/engine/input/mouse_data.c, initialised to zero): platform data in engine files.  Each
   compiled with the options of the file it came from (link/modular/CODE<n>/order.txt); the data layout moves (data
   may move since step 3.9z: gate b4 compares by symbol). */
#include <i86.h>
/* @modular CODE1 */
struct SREGS g_mouse_sregs;
union REGS g_mouse_regs_in;
union REGS g_mouse_regs_out;
/* @modular CODE2 */
struct SREGS g_dos_sregs = { 0 };
union REGS g_dos_regs_in = { 0 };
union REGS g_dos_regs_out = { 0 };
