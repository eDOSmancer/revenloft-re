/* @modular CODE1 */
/* The DOS backend's data of the keyboard and timer shells (src/platform/dos/irq.c): the acknowledge byte of port 61h,
   the installed flag and the saved interrupt vectors, the tick count pf_ticks reads.  The key state the engine's
   kbd_on_key writes and the readers read is src/engine/input/keystate_data.c (lane 5.M); in the program's map this
   object lies directly ahead of it, the two together the extent of the original module's data. */
#include "c1app.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "c1pfdos.h"
#include "c1res.h"
#include "vmode.h"
#include "keys.h"
#include <conio.h>
#include <dos.h>
/* @modular CODE2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2pf.h"
#include "c2pfdos.h"
#include "c2world.h"
#include "keys.h"
#include <i86.h>
#include <conio.h>
#include <dos.h>
#include <direct.h>
#include <ctype.h>
/* @modular CODE1 CODE2 */
/* (lane 5.M) The order fits the original extent of the module's data, 388 bytes, with the key state behind: WCC386 puts
   each far pointer at a multiple of 6 from the start of the object and an int at a multiple of 4, so the three vectors
   come first, the two bytes behind them and the count last - 24 bytes, no gap; the exact build keeps the original
   order (the fragments' numbers). */
/* @fragment CODE1:m17f50:29 CODE2:m40700:30 */
void (__interrupt __far *g_irq_old_kbd)() = 0;
void (__interrupt __far *g_irq_old_div)() = 0;
void (__interrupt __far *g_irq_old_timer)() = 0;
/* @fragment CODE1:m17f50:24 */

/* Keyboard and timer state. */
volatile unsigned char g_kbd_port61 = 0;
/* @fragment CODE2:m40700:25 */

volatile unsigned char g_kbd_port61 = 0;
/* @fragment CODE1:m17f50:28 CODE2:m40700:29 */
unsigned char g_irq_installed = 0;
/* @fragment CODE1:m17f50:31 */
/* @fragment CODE2:m40700:32 */
/* @fragment CODE1:m17f50:32 CODE2:m40700:33 */
volatile int g_ticks = 0;
