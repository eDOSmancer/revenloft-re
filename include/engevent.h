/* engevent.h - the engine's input events (docs/REFACTOR.md 4.4 eng_next_event, 4.1 rule 2: input reaches the game
   as engine events; phase 4, lane 4.V2).  Both programs; names made in phase 4 only.  The engine reads the platform's
   event source (include/pf_input.h pf_input_poll) and hands the events on: src/engine/input/inputsvc.c. */
#ifndef ENGEVENT_H
#define ENGEVENT_H

struct eng_event {
    int type;                           /* ENG_EVENT_NONE, ENG_EVENT_KEY */
    int code;                           /* a key event: the key's code (keys.h: ASCII, or 0x100 + scan code) */
};
#define ENG_EVENT_NONE  0
#define ENG_EVENT_KEY   1

#define ENG_EVENT_PEEK  0               /* look at the current key: the quit check runs once, the key stays */
#define ENG_EVENT_WAIT  1               /* wait for a key (the quit check runs meanwhile) and take it */

/* The next input event, as `how` asks: fills ev and returns its type (0: no event). */
extern int eng_next_event(struct eng_event *ev, int how);

#endif
