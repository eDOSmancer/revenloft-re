/* @modular CODE1 CODE2 */
/* The key events of the key state machine (include/pf_input.h pf_input_poll; docs/REFACTOR.md 4.3; phase 4, lane 4.V2):
   the key readers of src/engine/input/keyread.c as the event source for the engine (src/engine/input/inputsvc.c,
   eng_next_event).  The keyboard keeps one current key - the key the handler's logic half kbd_on_key left in
   g_kbd_key: a key that is down, or the last one pressed and not yet taken.  A peek runs the poll hook once and reports
   it (it stays); a wait runs the poll hook until there is one and takes it; both apply the handler's requests after
   the read (the host table's sync, input_drain).  The event's code is the key's code (g_kbd_code_table: ASCII, or
   0x100 + scan code); the type is a key event when the code is not 0.
   An object of its own: the unit tests of the engine and game callers link it with their logged fakes of the two
   readers; the integration runs take it out (src/platform/fake/keyev.c: the fake backend's keyboard answers
   pf_input_poll itself, src/platform/fake/irq_c1.c / irq_c2.c).  Made in phase 4: no original.
   Lane 5.K: in src/platform/common, linked by the DOS backend and by the direct one (src/platform/native;
   docs/refactor/native-inventory.md); lane 5.M: in the engine's input layer with the readers it calls (an upward call
   from the platform otherwise), linked by every backend but the fake one. */
#include "pf_input.h"
extern int pf_key_peek(void), pf_key_wait(void);

int pf_input_poll(struct pf_event *ev, int how)
{
    if (how == PF_INPUT_WAIT) ev->code = pf_key_wait();
    else ev->code = pf_key_peek();
    ev->type = ev->code ? PF_EVENT_KEY : PF_EVENT_NONE;
    return ev->type;
}
