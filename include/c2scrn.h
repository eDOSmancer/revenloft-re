/* Rule functions split out of the CODE.2 screens - inventory, options, automap (docs/REFACTOR.md 6.5, lane 4.U4).  Each
   is the state part of a screen function that keeps its name as the UI side: the screen asks (click, drag, key),
   calls the rule with what was asked and draws the result.  The rules take and return plain data and draw, read and
   wait for nothing.  Made in phase 4: no original, no row in the symbol database. */
#ifndef C2SCRN_H
#define C2SCRN_H

/* src/game/items/invrules.c: items and equipment (inventory_swap_hand_slot, inventory_click_container, inventory_click_doll) */
int member_insert_quest_piece(int slot_item, int held_item);        /* 1: a piece of the quest item 0x35 was inserted */
void member_slot_store(int member, int slot, int item, int identified);
void member_equipment_changed(int member, int had_ring);            /* the ring 0x48's spell slots, item 0x67's effect bit */
int member_doll_slot_for_item(int member, int held, int y);         /* the equipment slot, or -1 (refused) */
int container_window_accepts(int kind, int held);                   /* may the open container window take the item? */
int container_exchange_fits(int type, int container_item, int old_item, int held);   /* within the weight limit? */
void container_slot_store(int type, int slot, int item, int identified);
int container_put_slot(int type, int item);                         /* the rules of container_put_item: the free slot, or -1 */

/* src/game/spells/scribe.c: a mage scroll scribed into the spell book (member_scribe_scroll) */
#define SCRIBE_NOT_UNDERSTOOD 0                                     /* the book holds as many spells of the level as allowed */
#define SCRIBE_NEW            1                                     /* the spell can be learned */
#define SCRIBE_KNOWN          2                                     /* the spell is in the book */
int member_scribe_check(int member, int scroll, int *level, int *index);
void member_learn_spell(int member, int level, int index);

/* src/game/party/order.c: the marching order (party_swap_members) */
void party_members_swap(int a, int b);                              /* records and missile / floor item owners */

/* src/game/level/fog.c: the view distance (options_drag_distancing) */
int view_fog_limit_for(int fog_range, int distancing);

/* src/game/level/amnotes.c: the notes of the automap (automap_edit_note, automap_delete_note_mode).  The notes at
   g_automap_notes are a chain of variable-length records: x, y (map pixels), length, then length text bytes; a record of
   length 0 ends the chain.  A note is started only while the chain holds fewer than AUTOMAP_NOTES_ROOM bytes. */
#pragma pack(1)
struct automap_note { short x, y, len; char text[1]; };
#pragma pack()
#define AUTOMAP_NOTES_ROOM 0x7ee
struct automap_note *automap_note_start(int map_x, int map_y);     /* the new empty note, or 0 (no room) */
int automap_notes_have_room(void);                                  /* room for one more character? */
void automap_note_end(struct automap_note *note);                   /* an empty note is removed again */
void automap_note_remove(struct automap_note *note);                /* cut out of the chain */
void automap_notes_stash(void);                                     /* a copy of the live notes (automap_load_level) */
void automap_notes_restore(void);                                   /* the live notes back, the copy freed */

#endif
