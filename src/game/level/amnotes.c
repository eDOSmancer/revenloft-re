/* @modular CODE2 */
#include "c2state.h"
/* The notes of the automap (docs/REFACTOR.md 6.5, lane 4.U4): the state part of automap_edit_note and
   automap_delete_note_mode, and the copy of the live level's notes kept while the automap shows other levels
   (automap_load_level, automap_screen) (src/game/ui/automap.c), which keep the hit tests, the key input and the drawing.  The notes
   are a chain of records in g_automap_notes (struct automap_note: map-pixel position, length, text), ended by a record
   of length 0; they are saved with the level.  Made in phase 4: no original, no row in the symbol database. */
#include <string.h>
#include "world.h"
#include "c2amap.h"
#include "c2svc.h"
#include "c2scrn.h"

/* Starts a new note at map-pixel position (map_x, map_y) in the terminating record of the chain: an empty text.
   Returns the record, or 0 when the chain already holds 0x7ee bytes or more (nothing is changed then). */
struct automap_note *automap_note_start(int map_x, int map_y)
{
    struct automap_note *note = (struct automap_note *)automap_notes_tail();
    if ((char *)note - g_automap_notes >= AUTOMAP_NOTES_ROOM) return 0;
    note->x = map_x;
    note->y = map_y;
    note->len = 0;
    note->text[0] = 0;
    return note;
}

/* Is there room in the chain for one more character (fewer than 0x7ee bytes used)? */
int automap_notes_have_room(void)
{
    return automap_notes_tail() - g_automap_notes < AUTOMAP_NOTES_ROOM;
}

/* Ends the input of a note: a note left empty is removed again (the record ends the chain). */
void automap_note_end(struct automap_note *note)
{
    if (note->len == 0) {
        note->text[0] = 0;
        note->x = note->y = 0;
    }
}

/* Cuts the note `note` out of the chain: the records behind it move up and the freed bytes are cleared. */
void automap_note_remove(struct automap_note *note)
{
    int record_size, used_bytes, tail_bytes;
    record_size = note->len + 6;
    used_bytes = automap_notes_tail() - g_automap_notes;
    tail_bytes = used_bytes - ((char *)note + record_size - g_automap_notes);
    memmove(note, (char *)note + record_size, tail_bytes);
    memset((char *)note + tail_bytes, 0, record_size);
}

/* Keeps a copy of the live level's notes (in g_automap_saved_notes, from the engine allocator) before the automap
   shows another level's; nothing when a copy is kept already. */
void automap_notes_stash(void)
{
    if (P32_GET(g_automap_saved_notes.data) == 0) {
        g_automap_saved_notes.size = automap_notes_tail() - g_automap_notes;
        P32_SET(g_automap_saved_notes.data, eng_mem_alloc(g_automap_saved_notes.size));
        memmove(P32_GET(g_automap_saved_notes.data), g_automap_notes, g_automap_saved_notes.size);
    }
}

/* Puts the live level's notes kept by automap_notes_stash back into g_automap_notes and frees the copy. */
void automap_notes_restore(void)
{
    memset(g_automap_notes, 0, sizeof g_automap_notes);
    memmove(g_automap_notes, P32_GET(g_automap_saved_notes.data), g_automap_saved_notes.size);
    eng_mem_free(P32_GET(g_automap_saved_notes.data));
    P32_SET(g_automap_saved_notes.data, 0);
    g_automap_saved_notes.size = 0;
}
