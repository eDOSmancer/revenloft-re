/* @modular CODE1 */
extern void clock_set_tick_hook(void (*)(void)), app_tick_hook(void);   /* the engine clock: src/engine/core/engtick.c */
extern void chargen_register_esc(void);   /* step 3.9z: src/game/chargen/esc_hook.c */
extern void sys_register_hooks(void);   /* step 3.13: src/engine/core/hostreg.c */
#include <stdlib.h>
#include "records.h"
#include "codes.h"
#include "c1chgen.h"
#include "c1color.h"
#include "c1cursor.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1snd.h"
#include "c1text.h"
/* @fragment CODE1:m10010:4 */

extern void pf_dos_print(char *);
/* Entry point.  The program is started by the launcher with exactly one argument; run on its own it prints the message
   DOS gives for an unknown command and exits with 1.  Otherwise: initialise, run character creation, leave with its result. */
void main(int argc, char **argv)
{
    if (argc != 2) {
        pf_dos_print("Bad command or file name\n");
        exit(1);
    }
    sys_register_hooks();                   /* step 3.13: the engine's services for the platform and res (src/engine/core/hostreg.c) */
    chargen_register_esc();                 /* step 3.9z: the Esc action of the engine's quit poll */
    clock_set_tick_hook(app_tick_hook);     /* before chargen_init -> sys_init installs the timer interrupt */
    chargen_init();
    chargen_finish_and_exit(chargen_main_loop());
}
