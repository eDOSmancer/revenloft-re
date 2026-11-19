/* @fragment CODE1:m17f50:1 */
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
volatile unsigned char g_kbd_held_keys[24];
/* @fragment CODE2:m40700:1 */
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char g_kbd_held_keys[12];
/* @fragment CODE1:m17f50:2 CODE2:m40700:2 */
/* BSS end */
/* @modular CODE1 */
#include "c1app.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "c1res.h"
#include "vmode.h"
#include "keys.h"
void *memmove(void *, const void *, unsigned); extern volatile unsigned char g_kbd_held_count, g_kbd_key, g_kbd_last_move_key, g_kbd_held_keys[], g_lzss_sprite_mode[];
void kbd_held_remove(int key);
extern void kbd_held_remove(int); extern volatile unsigned char g_kbd_held_count, g_kbd_key, g_kbd_last_move_key, g_kbd_held_keys[];
#include <conio.h>
extern volatile unsigned char g_kbd_port61; extern unsigned char g_kbd_shift, g_kbd_space_flag, g_sys_flags;
extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[];  extern char *g_res_groups;
extern void sys_poll_quit(void); extern int g_kbd_code_table[];
extern unsigned char g_kbd_space_flag; extern char g_find_record[], DAT_00038922[];
extern unsigned char g_kbd_space_flag; extern char g_find_record[], DAT_00038922[];
extern void sys_poll_quit(void); extern int g_kbd_code_table[];
#include <dos.h>
#include <dos.h>
extern unsigned char g_irq_installed; extern void (__interrupt __far *g_irq_old_kbd)();
#include <dos.h>
extern unsigned char g_irq_installed; extern void (__interrupt __far *g_irq_old_kbd)();
extern unsigned char g_irq_installed, g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
/* @fragment CODE1:m17f50:24 */

/* Keyboard and timer state. */
volatile unsigned char g_kbd_port61 = 0;
/* @modular CODE2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2pf.h"
#include "c2world.h"
#include "keys.h"
#include <i86.h>
extern volatile unsigned char g_kbd_key; extern unsigned char g_kbd_last_move_key, g_kbd_held_keys[12], g_lzss_sprite_mode[];
extern volatile unsigned char g_kbd_key; extern unsigned char g_kbd_last_move_key, g_kbd_held_keys[12], g_lzss_sprite_mode[];
#define g_kbd_held_count (*(unsigned char *)&g_kbd_held_count)
extern unsigned char g_kbd_held_keys[];
extern unsigned char g_kbd_held_keys[12];
#undef g_kbd_held_count
#include <conio.h>
extern volatile unsigned char g_kbd_port61; extern volatile unsigned char g_kbd_key; extern unsigned char g_kbd_last_move_key, g_kbd_shift, g_sys_flags; extern volatile unsigned char g_kbd_space_flag;
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
#undef g_kbd_key
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
#undef g_kbd_key
#define g_kbd_held_count (*(unsigned char *)&g_kbd_held_count)
#undef g_kbd_held_count
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
extern unsigned char g_kbd_last_move_key; extern volatile unsigned char g_kbd_space_flag;
#undef g_kbd_key
#define g_kbd_key (*(unsigned char *)&g_kbd_key)
extern int g_kbd_code_table[];
#undef g_kbd_key
#include <dos.h>
#include <dos.h>
#include <dos.h>
#include <dos.h>
#include <direct.h>
#include <ctype.h>
extern unsigned char g_irq_installed; extern char g_cwd_saved[];
/* @fragment CODE2:m40700:24 */

volatile unsigned char g_kbd_port61 = 0;
/* @fragment CODE1:m17f50:25 */
volatile unsigned char g_kbd_last_move_key = 0;
/* @fragment CODE2:m40700:25 */
unsigned char g_kbd_last_move_key = 0;
/* @fragment CODE1:m17f50:26 CODE2:m40700:26 */
volatile unsigned char g_kbd_key = 0;
unsigned char g_kbd_shift = 0;
/* @fragment CODE1:m17f50:27 */
unsigned char g_kbd_space_flag = 0;
/* @fragment CODE2:m40700:27 */
volatile unsigned char g_kbd_space_flag = 0;
/* @fragment CODE1:m17f50:28 CODE2:m40700:28 */
unsigned char g_irq_installed = 0;
void (__interrupt __far *g_irq_old_kbd)() = 0;
void (__interrupt __far *g_irq_old_div)() = 0;
void (__interrupt __far *g_irq_old_timer)() = 0;
volatile unsigned char g_kbd_held_count = 0;
/* @fragment CODE1:m17f50:29 */
unsigned char g_pad_00032931[3] = { 0x55, 0x49, 0x20 };   /* STANDIN: three filler bytes before the next object (alignment padding in the original image; they hold leftover compiler buffer contents) */
/* @fragment CODE2:m40700:29 */
unsigned char g_kbd_pad[3] = { 0xa, 0x74, 0x79 };   /* STANDIN: filler bytes before the next object (compiler buffer contents in the original; they exist only to reproduce the data image) */
/* @fragment CODE1:m17f50:30 CODE2:m40700:30 */
volatile int g_ticks = 0;
/* @fragment CODE1:m17f50:31 */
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
/* @fragment CODE2:m40700:31 */
int g_kbd_code_table[89] = {
    0, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 8, 9,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49, 0x4f, 0x50, 0x5b, 0x5d, 0xd, 0x11d, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0x3b, 0x27, 0x60, 0x12a, 0x5c, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0x2c, 0x2e, 0x2f, 0x136, 0x2a, 0x138, 0x20, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e, 0x13f,
    0x140, 0x141, 0x142, 0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14a, 0x14b, 0x14c, 0x14d, 0x14e, 0x14f,
    0x150, 0x151, 0x152, 0x153, 0, 0x154, 0, 0x157, 0x158
};
