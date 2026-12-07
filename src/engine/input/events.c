/* @modular CODE1 CODE2 */
/* The engine's input events for the game and the engine's own wait loops (include/engevent.h; docs/REFACTOR.md 4.4
   eng_next_event, 4.1 rule 2; phase 4, lane 4.V2).  The keys come from the platform's event source (pf_input_poll:
   the key readers of src/engine/input/keyread.c through src/engine/input/keyev.c, or the fake backend's script); a peek leaves the current
   key where it is, a wait takes it.  The pass-throughs eng_key_peek / eng_key_get (inputsvc.c) lost their last callers
   with lane 4.V4 and were deleted by lane 4.V5.  Made in phase 4: no original. */
#include "pf_input.h"
#include "engevent.h"

int eng_next_event(struct eng_event *ev, int how)
{
    struct pf_event pe;
    pf_input_poll(&pe, how == ENG_EVENT_WAIT ? PF_INPUT_WAIT : PF_INPUT_PEEK);
    ev->type = pe.type == PF_EVENT_KEY ? ENG_EVENT_KEY : ENG_EVENT_NONE;
    ev->code = pe.code;
    return ev->type;
}
