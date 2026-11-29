/* @modular CODE1 CODE2 */
/* Waits for the mouse and the keyboard (docs/REFACTOR.md 4.2 engine/core/wait.c): loops over the mouse status and
   the key readers with the idle hook sys_idle between polls; no driver call of their own.  Moved here from
   src/platform/dos/mouse.c by lane 4.M1 (engine code in a platform file, docs/refactor/reclass.csv); compiled with
   that file's options (link/modular/CODE<n>/order.txt).  Lane 4.V4: the key read without a mouse is an engine input
   event (include/engevent.h eng_next_event), no longer the platform's reader. */
/* @modular CODE1 */
#include "c1eng.h"
#include "c1pf.h"
#include "engevent.h"

/* Waits until all mouse buttons are released, running the idle hook meanwhile. */
void mouse_wait_release(void)
{
    short *status;
    if (pf_mouse_present()) do { status = pf_mouse_read_status(); sys_idle(); } while (*status);
}

/* Waits for a click or a key press: first waits until all buttons are released, then until a button goes
   down or a key is pending; a key press is consumed into the "last key" state, a click is waited out
   until the button is released again. Without a mouse it just waits for a key. */
void mouse_wait_click_or_key(void)
{
    short *status; struct eng_event ev;
    if (pf_mouse_present()) {
        do { status = pf_mouse_read_status(); sys_idle(); } while (*status);
        while (!pf_key_pending() && !*pf_mouse_read_status()) sys_idle();
        if (pf_key_pending()) { pf_key_clear_held(); pf_key_restore_last(); }
        else do sys_idle(); while (*pf_mouse_read_status());
    } else eng_next_event(&ev, ENG_EVENT_WAIT);
}
/* @modular CODE2 */
#include "c2eng.h"
#include "c2pf.h"
#include "engevent.h"

/* Waits until all mouse buttons are up (polls the status, idling between polls); returns at once without a mouse. */
void mouse_wait_release(void)
{
    short *buttons;
    if (pf_mouse_present()) {
        do {
            buttons = pf_mouse_read_status();
            sys_idle();
        } while (*buttons);
    }
}

/* Waits for a click or a key.  With a mouse: first waits until the buttons are released, then until a key is
   pending or a button goes down; a key is then accepted (held-key state cleared, last key restored for the reader),
   a click is consumed by waiting for the release.  Without a mouse: just waits for and reads a key. */
void mouse_wait_click_or_key(void)
{
    short *buttons; struct eng_event ev;
    if (pf_mouse_present()) {
        do {
            buttons = pf_mouse_read_status();
            sys_idle();
        } while (*buttons);
        while (!pf_key_pending() && !*pf_mouse_read_status()) sys_idle();
        if (pf_key_pending()) {
            pf_key_clear_held();
            pf_key_restore_last();
        } else {
            do sys_idle(); while (*pf_mouse_read_status());
        }
    } else eng_next_event(&ev, ENG_EVENT_WAIT);
}
