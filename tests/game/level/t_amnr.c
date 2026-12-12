/* The automap's note rules alone, CODE.2 (docs/REFACTOR.md 6.5, lane 4.U4; modular-only: the functions are made in
   phase 4): src/game/level/amnotes.c with the walk to the end of the chain (automap_notes_tail of automap.c) given by
   the driver, nothing of the screen.  Seeded chains of notes: starting a note (room and no room), the room for one more
   character, ending an empty and a written note, cutting each note of a chain out; per case the result and a CRC of the
   whole notes buffer, a CRC line over all cases, hand-computed checks besides.  The golden: the modular build after the
   split, whose screen test amap3 still gives its reference lines unchanged on automap_edit_note and
   automap_delete_note_mode - reference -> amap3 -> this test (the commit says so). */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "c2scrn.h"
/* covers: automap_note_start automap_notes_have_room automap_note_end automap_note_remove automap_notes_stash automap_notes_restore */
#include "world.h"
extern char g_automap_notes[2048];
static char copy_buf[2048]; static int nalloc, nfree;
void *eng_mem_alloc(int n) { nalloc++; return n <= (int)sizeof copy_buf ? copy_buf : 0; }
void eng_mem_free(void *p) { nfree += p == copy_buf; }

char *automap_notes_tail(void)
{
    char *p = g_automap_notes;
    while (((struct automap_note *)p)->len != 0) p += 6 + ((struct automap_note *)p)->len;
    return p;
}
static struct automap_note *nth(int k)
{
    char *p = g_automap_notes;
    while (k-- > 0) p += 6 + ((struct automap_note *)p)->len;
    return (struct automap_note *)p;
}
/* a chain of `count` notes of random lengths (1 .. maxlen) */
static int make_chain(int count, int maxlen)
{
    int k, j, used = 0;
    memset(g_automap_notes, 0, sizeof g_automap_notes);
    for (k = 0; k < count; k++) {
        struct automap_note *n = (struct automap_note *)(g_automap_notes + used);
        int len = 1 + (int)t_rand_n(maxlen);
        if (used + 6 + len + 6 > (int)sizeof g_automap_notes) break;
        n->x = (short)t_rand_n(400); n->y = (short)t_rand_n(300); n->len = (short)len;
        for (j = 0; j < len; j++) n->text[j] = (char)('A' + t_rand_n(26));
        used += 6 + len;
    }
    return k;
}
static unsigned long cc;
static void rep(const char *tag, int n, int shown, long r)
{
    unsigned long s = t_crc(0, g_automap_notes, sizeof g_automap_notes);
    cc = t_crc_long(t_crc_long(cc, r), (long)s);
    if (n < shown) t_line("%s.%d -> %ld notes=%08lx used=%d", tag, n, r, s, (int)(automap_notes_tail() - g_automap_notes));
}

int main(void)
{
    int n, k, count;
    struct automap_note *note;
    t_seed(1066);
    for (n = 0; n < 300; n++) {               /* start: chains short and long (up to the full buffer) */
        count = make_chain((int)t_rand_n(n < 150 ? 20 : 400), n % 3 ? 30 : 80);
        { int y = (int)t_rand_n(600) - 100, x = (int)t_rand_n(800) - 100; /* lane 5.E: drawn in the order the original compiler evaluates the arguments (right to left) */ note = automap_note_start(x, y); }
        rep("start", n, 30, note ? (long)((char *)note - g_automap_notes) : -1L);
        rep("room", n, 10, automap_notes_have_room());
        if (note) {
            if (n % 2) { note->text[0] = 'Q'; note->text[1] = 0; note->len = 1; }
            automap_note_end(note); rep("end", n, 20, note->len);
        }
        (void)count;
    }
    for (n = 0; n < 200; n++) {               /* remove each note of a chain in turn */
        count = make_chain(1 + (int)t_rand_n(12), 40);
        k = (int)t_rand_n(count);
        automap_note_remove(nth(k)); rep("remove", n, 30, k * 100 + count);
    }
    for (n = 0; n < 100; n++) {               /* the live notes kept, another level's shown, the live ones back */
        unsigned long live;
        count = make_chain((int)t_rand_n(40), 40); live = t_crc(0, g_automap_notes, sizeof g_automap_notes);
        P32_SET(g_automap_saved_notes.data, 0); g_automap_saved_notes.size = 0;
        automap_notes_stash(); rep("stash", n, 10, g_automap_saved_notes.size);
        if (n % 3 == 0) { automap_notes_stash(); rep("stash2", n, 5, g_automap_saved_notes.size); }   /* kept already: nothing */
        make_chain((int)t_rand_n(40), 40);
        automap_notes_restore(); rep("restore", n, 10, g_automap_saved_notes.size);
        t_prop("the live notes back", t_crc(0, g_automap_notes, sizeof g_automap_notes) == live && P32_GET(g_automap_saved_notes.data) == 0);
    }
    t_check("allocations", nalloc, 100); t_check("frees", nfree, 100);
    /* hand-computed */
    memset(g_automap_notes, 0, sizeof g_automap_notes);
    note = automap_note_start(17, 23);
    t_check("start in an empty chain: the first record", (long)((char *)note - g_automap_notes), 0);
    t_check("start: x", note->x, 17); t_check("start: y", note->y, 23); t_check("start: empty", note->len, 0);
    automap_note_end(note); t_check("an empty note is removed: x", note->x, 0);
    t_check("room in an empty chain", automap_notes_have_room(), 1);
    memset(g_automap_notes, 0, sizeof g_automap_notes);
    { struct automap_note *a = nth(0); a->x = 1; a->len = 2; a->text[0] = 'a'; a->text[1] = 'b'; }
    { struct automap_note *b = nth(1); b->x = 2; b->len = 3; b->text[0] = 'c'; b->text[1] = 'd'; b->text[2] = 'e'; }
    automap_note_remove(nth(0));
    t_check("remove the first: the second moves up", nth(0)->x * 1000 + nth(0)->len, 2003);
    t_check("remove the first: the chain ends behind it", nth(1)->len, 0);
    t_check("remove the first: the freed bytes cleared", g_automap_notes[9] | g_automap_notes[10] | g_automap_notes[16], 0);
    memset(g_automap_notes, 0, sizeof g_automap_notes);
    nth(0)->len = 0x7ee - 6;
    t_check("0x7ee bytes used: no room", automap_notes_have_room(), 0);
    t_check("0x7ee bytes used: no note started", automap_note_start(1, 1) == 0, 1);
    nth(0)->len = 0x7ed - 6;
    t_check("0x7ed bytes used: room", automap_notes_have_room(), 1);
    t_line("amnr.crc=%08lx", cc);
    return t_done();
}
