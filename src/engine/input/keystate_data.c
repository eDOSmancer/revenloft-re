/* @fragment CODE1:m17f50:1 */
/* Uninitialised data of this module. */
volatile unsigned char g_kbd_held_keys[24];
/* @fragment CODE2:m40700:1 */
/* Uninitialised data of this module. */
unsigned char g_kbd_held_keys[12];
/* @fragment CODE1:m17f50:2 CODE2:m40700:2 */
/* BSS end */
/* @modular CODE1 CODE2 */
/* The key state (phase 5, lane 5.M; docs/refactor/native-inventory.md section 7 item 1): what the engine's kbd_on_key
   (src/engine/input/hwevent.c) writes and the readers of src/engine/input/keyread.c read - the list of held keys and
   its count, the current key, the shift bits, the last move key, the Space latch - and the key code of each scan code.
   Data of the original module of the DOS backend's irq.c (CODE.1 m17f50, CODE.2 m40700), moved here unchanged; the
   object lies in the program's map where that module's data lie, directly behind the DOS backend's part
   (src/platform/dos/irq_data.c), so that what the original reads across it stays where it was: the list's first
   object of the module's uninitialised data (B098: pf_key_held_remove addresses it from the byte ahead, the last of
   the object before; B163: pf_key_held_add stores behind it; link/modular/adjacent.txt), the code table the last of
   its initialised data (B1064: a press of 59h..80h is looked up behind it, in what the link put there). */
/* @modular CODE1 */
#include "c1pf.h"
#include "c1eng.h"                     /* the key state's declarations (lane 5.X: with the engine) */
/* @modular CODE2 */
#include "c2pf.h"
#include "c2eng.h"                     /* the key state's declarations (lane 5.X: with the engine) */
/* @fragment CODE1:m17f50:25 */
volatile unsigned char g_kbd_last_move_key = 0;
/* @fragment CODE2:m40700:26 */
unsigned char g_kbd_last_move_key = 0;
/* @fragment CODE1:m17f50:26 CODE2:m40700:27 */
volatile unsigned char g_kbd_key = 0;
unsigned char g_kbd_shift = 0;
/* @fragment CODE1:m17f50:27 */
unsigned char g_kbd_space_flag = 0;
/* @fragment CODE2:m40700:28 */
volatile unsigned char g_kbd_space_flag = 0;
/* @fragment CODE1:m17f50:30 CODE2:m40700:31 */
volatile unsigned char g_kbd_held_count = 0;
/* @fragment CODE1:m17f50:33 */
/* Key code per scan code: ASCII for letters (upper case), digits and punctuation, 0x100 + scan code for
   function and cursor-pad keys, 0 for keys without a code. */
int g_kbd_code_table[89] = {
    0, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 8, 9,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49, 0x4f, 0x50, 0x5b, 0x5d, 0xd, 0x11d, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0x3b, 0x27, 0x60, 0x12a, 0x5c, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0x2c, 0x2e, 0x2f, 0x136, 0x2a, 0x138, 0x20, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e, 0x13f,
    0x140, 0x141, 0x142, 0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14a, 0x14b, 0x14c, 0x14d, 0x14e, 0x14f,
    0x150, 0x151, 0x152, 0x153, 0, 0x154, 0, 0x157, 0x158
};
/* @fragment CODE2:m40700:34 */
int g_kbd_code_table[89] = {
    0, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 8, 9,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49, 0x4f, 0x50, 0x5b, 0x5d, 0xd, 0x11d, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0x3b, 0x27, 0x60, 0x12a, 0x5c, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0x2c, 0x2e, 0x2f, 0x136, 0x2a, 0x138, 0x20, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e, 0x13f,
    0x140, 0x141, 0x142, 0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14a, 0x14b, 0x14c, 0x14d, 0x14e, 0x14f,
    0x150, 0x151, 0x152, 0x153, 0, 0x154, 0, 0x157, 0x158
};
