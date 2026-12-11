/* @modular CODE1 */
/* The key state machine's readers (phase 5, lane 5.M; docs/refactor/native-inventory.md section 7 item 1): the logic
   over the key state that the engine's kbd_on_key (src/engine/input/hwevent.c) writes - the list of held keys and its
   two maintainers pf_key_held_add / pf_key_held_remove, the current key, the shift bits, the Space latch and the code
   table (the data: src/engine/input/keystate_data.c) - with the polls and syncs of the host table (pf_host_poll,
   pf_host_sync: include/pf_host.h, src/platform/common/pfhost.c).  No hardware in it: the interrupt shells (port 60h
   / 61h, the end of interrupt, the vectors, the tick count's cli / sti) stay in the DOS backend (src/platform/dos/irq.c),
   and every backend links this file (the DOS one, the direct one of src/platform/native; the fake backend of the
   integration tests takes it out with irq.c, whose module it belongs to: tools/refactor/testrun.py MOVED_OUT).
   The functions are fragments of the original module of irq.c (CODE.1 m17f50, CODE.2 m40700), moved here unchanged
   (gate b4: equivalent); the names stay those of the platform interface (pf_key_*: what the engine and the game call,
   include/pf_input.h).  CODE.2's pf_key_is_down shares its return instruction with pf_key_empty_stub behind it (the
   compiler drops the jump to an identical return that follows): the stub came along. */
#include "c1pf.h"
#include "c1eng.h"                     /* the key state (lane 5.X: declared with the engine) */
#include "keys.h"
#include "fixes.h"
#if FIX_B1064
#define KEY_CODE(key) ((key) < 89 ? g_kbd_code_table[key] : 0)   /* FIX_B1064 (docs/fixes.md): past the 89-entry table, no code */
#endif
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): the keyboard handler only records the byte (src/engine/input/queue.c); a reader applies the
   recorded events (the sync, input_drain) before it reads the key state, after its poll - but a wait that finds a key
   current takes it first, so that a key arriving after the main side saw that key is kept for the next read */
#if FIX_B1064
#define CODE_OF(key) KEY_CODE(key)
#else
#define CODE_OF(key) g_kbd_code_table[key]
#endif
#endif
#include <string.h>
extern void pf_host_poll(void), pf_host_sync(void);
/* @modular CODE2 */
#include "c2pf.h"
#include "c2eng.h"                     /* the key state (lane 5.X: declared with the engine) */
#include "keys.h"
#include "fixes.h"
#if FIX_B1064
#define KEY_CODE(key) ((key) < 89 ? g_kbd_code_table[key] : 0)   /* FIX_B1064 (docs/fixes.md): past the 89-entry table, no code */
#endif
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): the keyboard handler only records the byte (src/engine/input/queue.c); a reader applies the
   recorded events (the sync, input_drain) before it reads the key state, after its poll - but a wait that finds a key
   current takes it first, so that a key arriving after the main side saw that key is kept for the next read */
#if FIX_B1064
#define CODE_OF(key) KEY_CODE(key)
#else
#define CODE_OF(key) g_kbd_code_table[key]
#endif
#endif
#include <string.h>
extern void pf_host_poll(void), pf_host_sync(void);
/* @fragment CODE1:m17f50:6 */

/* Removes the scan code `key` from the list of held keys (closing the gap), then makes the most recently
   pressed remaining key the pending key and the last cursor-pad key (0 if none is held). */
void pf_key_held_remove(int key) { int i; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { memmove((void *)&g_kbd_held_keys[i], (void *)&g_kbd_held_keys[i + 1], g_kbd_held_count - i - 1); g_kbd_held_count--; break; } if (!g_kbd_held_count) g_kbd_key = 0; else g_kbd_key = g_kbd_held_keys[g_kbd_held_count - 1] /* B098: the newest remaining held key (the original addresses it from the byte before the list) */; g_kbd_last_move_key = g_kbd_key; }
/* @fragment CODE2:m40700:6 */

/* Removes key from the list of held keypad keys (g_kbd_held_keys, g_kbd_held_count) and makes the most recently
   held key (or none) the current key.  The key count and current key are volatile: the keyboard interrupt updates
   them. */
void pf_key_held_remove(int key)
{
    int k;
    for (k = 0; k < g_kbd_held_count; k++) {
        if (g_kbd_held_keys[k] == key) {
            memmove(&g_kbd_held_keys[k], &g_kbd_held_keys[k + 1], g_kbd_held_count - k - 1);
            g_kbd_held_count--;
            break;
        }
    }
    if (g_kbd_held_count == 0) g_kbd_key = 0;
    else g_kbd_key = g_kbd_held_keys[g_kbd_held_count - 1];   /* B098: the newest remaining held key (the original addresses it from the byte before the list) */
    g_kbd_last_move_key = g_kbd_key;
}
/* @fragment CODE1:m17f50:7 */

/* Adds the scan code `key` as the most recently pressed held key (moving it to the end if it is
   already in the list) and makes it the pending key and the last cursor-pad key. */
void pf_key_held_add(int key) { int i; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { pf_key_held_remove(key); break; } g_kbd_held_keys[g_kbd_held_count] = key; g_kbd_held_count++; g_kbd_key = key; g_kbd_last_move_key = g_kbd_key; }
/* @fragment CODE2:m40700:7 */

/* Adds key to the list of held keys (moving it to the end if it is already there), makes it the current key and
   remembers it as the last move key.  (Until step 3.2b it also set the movement intent of the cursor keys; the
   callers now request it: input_post_move in src/engine/input/queue.c.) */
void pf_key_held_add(int key)
{
    int k;
    for (k = 0; k < g_kbd_held_count; k++) {
        if (g_kbd_held_keys[k] == key) {
            pf_key_held_remove(key);
            break;
        }
    }
    g_kbd_held_keys[g_kbd_held_count] = key;
    g_kbd_held_count++;
    g_kbd_key = key;
    g_kbd_last_move_key = g_kbd_key;
}
/* @fragment CODE1:m17f50:8 */

/* Returns 1 if the scan code `key` is in the list of held keys, else 0 (then applies the requests of the handler:
   input_drain, step 3.2b). */
#if FIX_B1123
int pf_key_is_down(int key) { int i, down = 0; pf_host_sync(); for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { down = 1; break; } pf_host_sync(); return down; }
#else
int pf_key_is_down(int key) { int i, down = 0; for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { down = 1; break; } pf_host_sync(); return down; }
#endif
/* @fragment CODE2:m40700:8 */

/* Returns 1 if the scan code key is in the held-key list, else 0, after which the handler's requests are applied.
   Note: pf_key_empty_stub, which follows, is referenced nowhere in the program; the exit of pf_key_is_down falls
   through the 4-byte alignment into it and shares its return instruction (the compiler drops a jump to an identical
   return sequence that follows). */
int pf_key_is_down(int key)
{
    int i, down = 0;
#if FIX_B1123
    pf_host_sync();      /* FIX_B1123: the recorded key events applied before the list is read (docs/fixes.md) */
#endif
    for (i = 0; i < g_kbd_held_count; i++) if (g_kbd_held_keys[i] == key) { down = 1; break; }
    pf_host_sync();      /* step 3.2b: a key read applies the handler's requests (src/engine/input/queue.c) */
    return down;
}
/* @fragment CODE2:m40700:9 */



/* Empty function, never called. */
void pf_key_empty_stub(void)
{
}

/* @fragment CODE1:m17f50:10 */

/* Returns the bits of `mask` (KBD_SHIFT_* values 1 left shift, 2 right shift, 4 alt, 8 ctrl) that are
   currently set in the shift state (then applies the handler's requests: input_drain, step 3.2b). */
#if FIX_B1123
int pf_shift_state(int mask) { int bits; pf_host_sync(); bits = g_kbd_shift & mask; pf_host_sync(); return bits; }
#else
int pf_shift_state(int mask) { int bits = g_kbd_shift & mask; pf_host_sync(); return bits; }
#endif
/* @fragment CODE2:m40700:11 */

/* Returns the shift-state bits selected by mask (1 left shift, 2 right shift, 4 alt, 8 ctrl); then applies the
   handler's requests (input_drain, step 3.2b). */

#if FIX_B1123
int pf_shift_state(int mask) { int bits; pf_host_sync(); bits = g_kbd_shift & mask; pf_host_sync(); return bits; }
#else
int pf_shift_state(int mask) { int bits = g_kbd_shift & mask; pf_host_sync(); return bits; }
#endif
/* @fragment CODE1:m17f50:11 */

/* Returns the "space bar pressed" flag and clears it (the handler's requests applied first: input_drain, step 3.2b). */
int pf_key_take_space(void) { int flag; pf_host_sync(); flag = g_kbd_space_flag; g_kbd_space_flag = 0; return flag; }
/* @fragment CODE2:m40700:12 */

/* Returns the Space-key flag (Space acts like a mouse click) and clears it; the handler's requests are applied first
   (input_drain, step 3.2b). */

int pf_key_take_space(void) { int flag; pf_host_sync(); flag = g_kbd_space_flag; g_kbd_space_flag = 0; return flag; }
/* @fragment CODE1:m17f50:12 */

/* Runs the quit check (sys_poll_quit) and returns non-zero if a key is pending (then applies the handler's
   requests: input_drain, step 3.2b). */
#if FIX_B1123
int pf_key_pending(void) { int pending; pf_host_poll(); pf_host_sync(); pending = g_kbd_key != 0; pf_host_sync(); return pending; }
#else
int pf_key_pending(void) { int pending; pf_host_poll(); pending = g_kbd_key != 0; pf_host_sync(); return pending; }
#endif
/* @fragment CODE2:m40700:13 */

/* Polls the system (quit request) and returns nonzero if a key is waiting; then applies the handler's requests
   (input_drain, step 3.2b). */

#if FIX_B1123
int pf_key_pending(void) { int pending; pf_host_poll(); pf_host_sync(); pending = g_kbd_key != 0; pf_host_sync(); return pending; }
#else
int pf_key_pending(void) { int pending; pf_host_poll(); pending = g_kbd_key != 0; pf_host_sync(); return pending; }
#endif
/* @fragment CODE1:m17f50:13 */

/* Waits (running the quit check) until a key is pending, consumes it and returns its key code from
   g_kbd_code_table (ASCII, or 0x100 + code for function and cursor keys); then applies the handler's requests
   (input_drain, step 3.2b). */
#if FIX_B1123
int pf_key_wait(void) { int code; while (!g_kbd_key) { pf_host_poll(); pf_host_sync(); } code = CODE_OF(g_kbd_key); g_kbd_key = 0; pf_host_sync(); return code; }
#elif FIX_B1064
int pf_key_wait(void) { int code; while (!g_kbd_key) pf_host_poll(); code = KEY_CODE(g_kbd_key); g_kbd_key = 0; pf_host_sync(); return code; }
#else
int pf_key_wait(void) { int code; while (!g_kbd_key) pf_host_poll(); code = g_kbd_code_table[g_kbd_key]; g_kbd_key = 0; pf_host_sync(); return code; }
#endif
/* @fragment CODE2:m40700:14 */

/* Waits for a key and returns its code from g_kbd_code_table (ASCII for letters, digits and punctuation, 0x100 plus
   the scan code for shift, ctrl and function keys), clearing the key. */
int pf_key_wait(void)
{
    int code;
#if FIX_B1123
    while (g_kbd_key == 0) { pf_host_poll(); pf_host_sync(); }
#else
    while (g_kbd_key == 0) pf_host_poll();
#endif
#if FIX_B1064
    code = KEY_CODE(g_kbd_key);
#else
    code = g_kbd_code_table[g_kbd_key];
#endif
    g_kbd_key = 0;
    pf_host_sync();      /* step 3.2b: a key read applies the handler's requests */
    return code;
}
/* @fragment CODE1:m17f50:14 */

/* Forgets all held keys (empties the list and the last cursor-pad key); then applies the handler's requests
   (input_drain, step 3.2b). */
#if FIX_B1123
void pf_key_clear_held(void) { pf_host_sync(); g_kbd_held_count = 0; g_kbd_last_move_key = 0; pf_host_sync(); }
#else
void pf_key_clear_held(void) { g_kbd_held_count = 0; g_kbd_last_move_key = 0; pf_host_sync(); }
#endif
/* @fragment CODE2:m40700:15 */

/* Forgets all held keys and the last move key; then applies the
   handler's requests (input_drain, step 3.2b). */

#if FIX_B1123
void pf_key_clear_held(void) { pf_host_sync(); g_kbd_held_count = 0; g_kbd_last_move_key = 0; pf_host_sync(); }
#else
void pf_key_clear_held(void) { g_kbd_held_count = 0; g_kbd_last_move_key = 0; pf_host_sync(); }
#endif
/* @fragment CODE1:m17f50:15 */

/* Makes the last cursor-pad key the pending key again and clears the space flag (the handler's requests are applied
   between the two: input_drain, step 3.2b). */
#if FIX_B1123
void pf_key_restore_last(void) { pf_host_sync(); g_kbd_key = g_kbd_last_move_key; pf_host_sync(); g_kbd_space_flag = 0; }
#else
void pf_key_restore_last(void) { g_kbd_key = g_kbd_last_move_key; pf_host_sync(); g_kbd_space_flag = 0; }
#endif
/* @fragment CODE2:m40700:16 */

/* Makes the last move key the current key again and clears the Space flag (the handler's requests are applied between
   the two: input_drain, step 3.2b). */
#if FIX_B1123
void pf_key_restore_last(void) { pf_host_sync(); g_kbd_key = g_kbd_last_move_key; pf_host_sync(); g_kbd_space_flag = 0; }
#else
void pf_key_restore_last(void) { g_kbd_key = g_kbd_last_move_key; pf_host_sync(); g_kbd_space_flag = 0; }
#endif
/* @fragment CODE1:m17f50:16 */

/* Runs the quit check and returns the key code of the pending key without consuming it (the code of
   key 0, none pending, is 0). */
/* @fragment CODE2:m40700:17 */

/* Polls the system and returns the code (see pf_key_wait) of the current key without consuming it; the table entry
   0 is returned when no key is down. */


/* @fragment CODE1:m17f50:17 CODE2:m40700:18 */
#if FIX_B1123
int pf_key_peek(void) { int code; pf_host_poll(); pf_host_sync(); code = CODE_OF(g_kbd_key); pf_host_sync(); return code; }
#elif FIX_B1064
int pf_key_peek(void) { int code; pf_host_poll(); code = KEY_CODE(g_kbd_key); pf_host_sync(); return code; }
#else
int pf_key_peek(void) { int code; pf_host_poll(); code = g_kbd_code_table[g_kbd_key]; pf_host_sync(); return code; }   /* then the handler's requests (step 3.2b) */
#endif
