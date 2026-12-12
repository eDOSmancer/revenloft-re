/* Class 3 characterisation test of the inventory module m1eee0 of CODE.2 (docs/REFACTOR.md, section 5.7), part 2: the item
   handling and the click handlers: member_scribe_scroll, inventory_swap_hand_slot, inventory_toggle_sheet,
   inventory_click_container, inventory_click_pack_grid, inventory_click_doll, party_swap_members, inventory_show_effects,
   inventory_show_load, inventory_show_ailments, inventory_panel_click, debug_pick_item, inventory_loop.  From the unmodified
   object build/CODE2/cc/M1EEE0.OBJ with the logging fakes of tests/unit/f_inv.c; the mouse is scripted (the value returned by
   each poll, a hook that sets the pointer row), the key and the clock too.  The module's own functions (drawing, rules,
   container tables) are real: the log shows every call that leaves the module.  The state is a synthetic item table and
   party (seeded generator, no game data).  Every case starts from the module's initial data (restored from a copy).
   Output per case: result, changed state, the ordered log (first lines; all counted and chained into a CRC) and the property
   "nothing else changed" (all data stubs and the module's data / bss without the objects the function may write).
   Notes (not asserted):
   - inventory_click_pack_grid indexes with the cell the click is in; the slot index it computes is at most 11;
   - inventory_panel_click with x < 0x10 swaps the members and then goes on with the click's other regions as mode 0;
   - member_scribe_scroll with a scroll number above 201 leaves its level and index unset (not exercised). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "codes.h"
#include "t.h"
/* branch-review: member_scribe_scroll CODE2 (4.S2)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv2.txt (scrolls 167 .. 201, mode 0 learn, 1 known, 2 book full)
 *   loop#1  spell levels 0..5: early exit (break) scribe.0; exit at the bound unreached: a scroll above 201 - the callers pass mage
 *           scrolls 0xa7 .. 0xc9 only (inventory_swap_hand_slot); level / index stay unassigned (B063, pinned: not probed)
 *   if#1    scroll <= last of the level: taken scribe.0; not taken scribe.2 (174: level 0 passed)
 *   loop#2  known spells 0..9: exit at the bound scribe.0 (no early exit)
 *   if#2    cell memorised != 0xf: taken scribe.24; not taken scribe.0
 *   if#3    known == maximum: taken scribe.24; not taken scribe.0
 *   if#4    else cell unknown (0xf): taken scribe.0; not taken scribe.12
 *   mutate-branches: 9 of 9 killed (CONFIG=reference)
 *   4.U4: reviewed on the text as 4.S2 left it (the party_member pointer, no named temporaries): loop#1, if#1 .. if#4 and
 *           loop#2 above, with the same cases; the decision and the learning go to member_scribe_check / member_learn_spell
 *           (src/game/spells/scribe.c), the quest flag and the message stay; mutation run again on that code (rule 2a)
 *   mutate-branches: 9 of 9 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.U4 change)
 *   mutate-branches: 4 of 4 killed (CONFIG=modular; the code as it is now, after the changes of the lanes above: run again
 *           by lane 4.G3, whose cases added to this driver (show_effects.held*, show_ailments.held*) staled the record of the line above)
 */
/* branch-review: inventory_swap_hand_slot CODE2 (4.S2)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv2.txt
 *   if#1    slot item in the spell items 0x7e .. 0x86: taken swap_hand_slot.10, swap_hand_slot.11; below swap_hand_slot.0; above swap_hand_slot.12
 *   if#2    slot item is the spell book: taken swap_hand_slot.13; not taken swap_hand_slot.0
 *   if#3    held mage scroll && scribed: taken swap_hand_slot.13; not a scroll swap_hand_slot.14, swap_hand_slot.15
 *   if#4    slot 0x35 && held 0x61 .. 0x64: taken swap_hand_slot.16, swap_hand_slot.17; held below swap_hand_slot.18; other slot item swap_hand_slot.0
 *   if#5    held != -1 || slot != -1: held swap_hand_slot.1; slot swap_hand_slot.0; neither unreached in a separate case (+mutation)
 *   if#6    held && slot && container && mode && put: put swap_hand_slot.19; mode 0 swap_hand_slot.20; no container swap_hand_slot.2; refused swap_hand_slot.21
 *   if#7    slot < PACK_SLOTS: taken swap_hand_slot.0; not taken swap_hand_slot.5
 *   if#8    held != -1 (icon): taken swap_hand_slot.1; not taken swap_hand_slot.0
 *   if#9    slot item != -1 (cursor): taken swap_hand_slot.0; not taken swap_hand_slot.1; the inlined scroll test of the cursor: a mage scroll
 *           swap_hand_slot.30.event=58, below swap_hand_slot.0.event=0, above swap_hand_slot.31.event=0
 *   if#10   ring 0x48 taken off && caster slot: taken swap_hand_slot.22; still worn swap_hand_slot.23; never worn swap_hand_slot.0
 *   if#11   item 0x67 in a hand: main hand swap_hand_slot.8; off hand swap_hand_slot.9; neither swap_hand_slot.7
 *   mutate-branches: 26 of 26 killed (CONFIG=reference)
 *   cases added: swap_hand_slot.30, swap_hand_slot.31, swap_hand_slot.N.event (4.S2)
 *   4.V4: the drawing calls gfx_fill_rect -> gfx_rect_fill (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 26 of 26 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 *   4.U4: reviewed on the text as 4.S2 / 4.V4 left it: if#1 .. if#11 above, with the same cases; the quest piece (if#4),
 *           the store into the slot and the after-effects (if#10, if#11) go to the rules of src/game/items/invrules.c, the
 *           drawing, the description and the cursor stay; mutation run again on that code (rule 2a)
 *   mutate-branches: 26 of 26 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.U4 change)
 *   mutate-branches: 19 of 19 killed (CONFIG=modular; the code as it is now, after the changes of the lanes above: run again
 *           by lane 4.G3, whose cases added to this driver (show_effects.held*, show_ailments.held*) staled the record of the line above)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 19 of 19 killed (CONFIG=modular)
 */
/* branch-review: inventory_click_container CODE2 (4.S2)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv2.txt (click_container.K.I: K the kind, I the held item
 *           of H[] = -1, 3, 14, 27, 5, 2, 4, 6, 8, 12, 7, 11; I 8 the right button, 9 the sheet shown, 10 above the slots, 11 below)
 *   if#1    right button || sheet: right click_container.0.8; sheet click_container.0.9; neither click_container.0.0
 *   if#2    y within the slot rows: taken click_container.0.0; above click_container.0.10; below click_container.0.11
 *   if#3    held != -1: taken click_container.0.1; not taken click_container.0.0
 *   case#1  CONTAINER_KIND_BULLETS: click_container.3.*
 *   case#2  CONTAINER_KIND_SCROLLS: click_container.4.*
 *   case#3  CONTAINER_KIND_KEYS: click_container.5.*
 *   case#4  CONTAINER_KIND_ARROWS: click_container.6.*; no label click_container.0.1
 *   if#4    class mismatch (bullets): taken click_container.3.1; not taken click_container.3.* (+mutation)
 *   if#5    class mismatch (scrolls): taken click_container.4.1; not taken click_container.4.* (+mutation)
 *   if#6    class mismatch (keys): taken click_container.5.1; not taken click_container.5.* (+mutation)
 *   if#7    class mismatch (arrows): taken click_container.6.1; not taken click_container.6.* (+mutation)
 *   if#8    kind >= 2 || held == -1 || grip < 2: kind click_container.2.1; no item click_container2.0.0 (item -1 two-handed); grip click_container2.0.1; two-handed click_container2.0.2
 *   if#9    held == -1 || not a container || other kind: no item click_container2.0.0; plain item click_container2.0.5; other kind click_container2.0.4; same kind click_container2.0.3
 *   if#10   row >= slots per column: taken click_container.* (+mutation); not taken click_container2.0.0
 *   if#11   slot < capacity: taken click_container2.0.0; not taken click_container.* (+mutation)
 *   if#12   held != -1 || old != -1: held click_container2.0.1; old click_container2.0.0; held == old click_container2.0.8; neither click_container.* (+mutation)
 *   if#13   old item != -1: taken click_container2.0.0; not taken click_container2.0.1
 *   if#14   old item a container: taken click_container2.0.6; not taken click_container2.0.0
 *   if#15   held != -1 (weight): taken click_container2.0.9 (refused: heavy); not taken click_container2.0.0
 *   if#16   held a container: taken click_container2.0.10 (refused: heavy contents); not taken click_container2.0.1
 *   if#17   weight within the limit: taken click_container2.0.1; not taken click_container2.0.9
 *   if#18   old item != -1 (cursor): taken click_container2.0.0; not taken click_container2.0.1; the inlined scroll test: click_container2.0.7 (event=58), click_container2.0.0 (event=0)
 *   mutate-branches: 28 of 28 killed (CONFIG=reference)
 *   cases added: click_container2.0.0 .. click_container2.1.10 (4.S2)
 *   4.U4: reviewed on the text as 4.S2 left it (the container_type pointer, the slot computed after the row test): if#1 ..
 *           if#18 and case#1 .. case#4 above, with the same cases; the class / kind / grip rules (if#3 .. if#9, case#*), the
 *           weight (if#13 .. if#17) and the store go to container_window_accepts / container_exchange_fits /
 *           container_slot_store (src/game/items/invrules.c), the hit test and the drawing stay; mutation run again (rule 2a)
 *   mutate-branches: 28 of 28 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.U4 change)
 *   mutate-branches: 13 of 13 killed (CONFIG=modular; the code as it is now, after the changes of the lanes above: run again
 *           by lane 4.G3, whose cases added to this driver (show_effects.held*, show_ailments.held*) staled the record of the line above)
 */
/* branch-review: inventory_click_doll CODE2 (4.S2)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv2.txt (click_doll.N: held items by class at y 0x10 / 0x35,
 *           click_doll_empty.N: the empty hand over the ten hot spots)
 *   if#1    right button || sheet: taken panel_click.19 (mode 3 on the doll); not taken click_doll.0
 *   if#2    held != -1: taken click_doll.0; not taken click_doll_empty.0
 *   case#1  ITEM_CLASS_HELM: click_doll.0
 *   case#2  ITEM_CLASS_ARMOUR: click_doll.1
 *   case#3  ITEM_CLASS_CLOAK: click_doll.2
 *   case#4  ITEM_CLASS_AMULET: click_doll.3
 *   case#5  ITEM_CLASS_GLOVES: click_doll.4
 *   case#6  ITEM_CLASS_RING: click_doll.5
 *   case#7  default: click_doll.7
 *   if#3    pure mage: taken click_doll.23; not a mage click_doll.1; a mage with a second class click_doll2.0
 *   if#4    thief && not thief armour: taken click_doll.* (+mutation); not a thief click_doll.1; thief armour click_doll2.1
 *   if#5    ring above y 0x28: taken click_doll.5; not taken click_doll.16
 *   if#6    hand above y 0x28: taken click_doll.7; not taken click_doll.18
 *   if#7    key in the main hand: taken click_doll2.2; not taken click_doll.7
 *   loop#1  hot spots 0..9: early exit click_doll_empty.3; exit at the bound click_doll_empty.28
 *   if#8    inside the hot spot && mask && slot used: taken click_doll_empty.3; outside click_doll_empty.24, click_doll_empty.28; mask click_doll_empty.20; empty slot click_doll_empty.0
 *   if#9    slot == -1: taken click_doll_empty.0; not taken click_doll.0
 *   if#10   slot item a spell item: taken click_doll.* (+mutation); not taken click_doll.0
 *   if#11   a hand slot: off hand click_doll.18; main hand click_doll2.3 (holding a container); not taken click_doll.0
 *   if#12   off hand holding a container: taken click_doll.* (+mutation); main hand container click_doll2.3; not taken click_doll.7
 *   if#13   off hand and held a container: taken click_doll.19; not taken click_doll.18
 *   if#14   glove slot: taken click_doll2.4 (dex gloves taken off: dex=3); not taken click_doll.0
 *   mutate-branches: 38 of 38 killed (CONFIG=reference)
 *   cases added: click_doll2.0 .. click_doll2.4 (4.S2)
 *   4.U4: reviewed on the text as 4.S2 left it (struct party_member / item_type / container_type): if#1 .. if#14,
 *           case#1 .. case#7 and loop#1 above, with the same cases; the slot for an item from the hand (case#*, if#3 ..
 *           if#7) goes to member_doll_slot_for_item (src/game/items/invrules.c); mutation run again on that code (rule 2a)
 *   mutate-branches: 38 of 38 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.U4 change)
 *   mutate-branches: 21 of 21 killed (CONFIG=modular; the code as it is now, after the changes of the lanes above: run again
 *           by lane 4.G3, whose cases added to this driver (show_effects.held*, show_ailments.held*) staled the record of the line above)
 *   4.A1: pnt->cursor.held_item: member of g_pointer (include/c2state.h; the original's g_held_item), no -oa memory
 *         node: other registers and addressing; the text is otherwise as the earlier lanes left it, the branches are
 *         those above (rule 2a)
 *   mutate-branches: 21 of 21 killed (CONFIG=modular)
 */
/* branch-review: party_swap_members CODE2 (4.S2)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv2.txt
 *   loop#1  while buttons held: exit swap_members.0 (the script: 0, 1, 0)
 *   loop#2  while no button: exit swap_members.0
 *   if#1    other == member: taken swap_members.0; not taken swap_members.1
 *   loop#3  open container bytes 0..3: exit at the bound swap_members.1.open
 *   loop#4  missiles: exit at the bound swap_members.1 (5 missiles)
 *   if#2    missile owner == member: taken swap_members.1; not taken swap_members.1 (owners 0, 1, 2, 3, 0 for 0 <-> 2)
 *   if#3    else missile owner == other: taken swap_members.1; not taken swap_members.1
 *   loop#5  floor items: exit at the bound swap_members.1 (5 floor items)
 *   if#4    floor item owner == member: taken swap_members.1; not taken swap_members.1 (owners 1, 2, 3, 0, 1)
 *   if#5    else floor item owner == other: taken swap_members.1; not taken swap_members.1
 *   mutate-branches: 11 of 11 killed (CONFIG=reference)
 *   cases added: swap_members.N.open (4.S2)
 *   4.U4: reviewed on the text as 4.S2 left it (whole-record swaps, no byte loop: loop#3 is gone): loop#1, loop#2, if#1,
 *           loop#4, loop#5, if#2 .. if#5 above, with the same cases; the record exchange and the owner loops (loop#4,
 *           loop#5, if#2 .. if#5) go to party_members_swap (src/game/party/order.c); mutation run again (rule 2a)
 *   mutate-branches: 10 of 10 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.U4 change)
 *   mutate-branches: 3 of 3 killed (CONFIG=modular; the code as it is now, after the changes of the lanes above: run again
 *           by lane 4.G3, whose cases added to this driver (show_effects.held*, show_ailments.held*) staled the record of the line above)
 *   4.A1: pnt->mouse.y: member of g_pointer (include/c2state.h; the original's g_mouse_col), no -oa memory node:
 *         other registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those
 *         above (rule 2a)
 *   mutate-branches: 3 of 3 killed (CONFIG=modular)
 *   4.A1: (the second change) pnl->spellpanel_open[k]: member of g_panels (include/c2state.h; the original's
 *         g_spellpanel_open, _1), no -oa memory node: other registers and addressing; the text is otherwise as the
 *         first change left it, the branches are those above (rule 2a)
 *   mutate-branches: 3 of 3 killed (CONFIG=modular; the code after the first 4.A1 change)
 */
/* branch-review: inventory_loop CODE2 (4.V4)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv2.txt
 *   loop#1  while (g_ui_screen == 1): body inventory_loop.0 .. inventory_loop.3 loop_due.0 (three passes); exit when the third dispatch leaves the screen inventory_loop.* loop_due.0
 *   if#1    eng_key_peek() == 0x44 && g_held_item != -1: key operand false inventory_loop.0 (first peek 0); key true, held -1 inventory_loop.0; both true (the drop) inventory_loop.1 inventory_loop.2 inventory_loop.3
 *   if#2    g_desc_msg_active: taken inventory_loop.2 loop_due.0; not taken inventory_loop.0 inventory_loop.1 inventory_loop.3
 *   if#3    clock_ticks() > g_desc_msg_until: taken inventory_loop.2 loop_due.0 (third pass, ticks 4001 > 4000); not taken loop_due.0 (second pass, ticks 1000, until 4000: msg=1 kept)
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 *   cases added: loop_due.0 (4.V4)
 */
/* branch-review: inventory_show_effects CODE2 (4.G3)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv2.txt (show_effects.<i>: member i % 4, effects 0 / 0x1010 /
 *   0x3ffffff by i % 3, sheet mode from i = 4, clicks 0, 1, 0; show_effects.held<item>: the held item at the bounds of the story items)
 *   if#1    party_records[member].effects: taken show_effects.1; not taken show_effects.0 (calls=0)
 *   if#2    !g_member_sheet_mode[member]: taken show_effects.1 show_effects.2; not taken show_effects.4 show_effects.5 (sheet mode)
 *   loop#1  bit_mask <= 0x2000000 && shown < 14: exit at the last bit show_effects.1 (two effects); at 14 lines show_effects.2 (26 effects)
 *   if#3    effects & bit_mask: taken show_effects.1 (bits 4 and 12); not taken show_effects.1 (the other bits)
 *   loop#2  while (mouse_poll_buttons()) ahead of the wait: ends at its first poll show_effects.1 (polls=3); no case holds the
 *           button over a poll - the inverted jump is killed (the poll count)
 *   loop#3  while (!mouse_poll_buttons()): ends at its first poll show_effects.1 (pressed); the same remark
 *   loop#4  while (mouse_poll_buttons()) after the redraw: ends at its first poll show_effects.1; the same remark
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 *   cases added: show_effects.helda6 show_effects.helda7 show_effects.heldc9 show_effects.heldca (4.G3) - the four jumps of
 *           inventory_show_item_cursor_rect's story-item rule (held item 0xa7 .. 0xc9: event 0x3a), which the compiler expands
 *           here twice, survived the cases above (the event was not shown): +0x100, +0x108, +0x1a2, +0x1a9, killed now
 */
/* branch-review: inventory_show_ailments CODE2 (4.G3)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv2.txt (show_ailments.<i>: member i % 4, status 0x0100 /
 *   none / 0x1f00 by i % 3, sheet mode from i = 4; show_ailments.held<item> as above)
 *   if#1    status & MEMBER_AILMENTS: taken show_ailments.0; not taken show_ailments.1 (calls=0)
 *   if#2    !g_member_sheet_mode[member]: taken show_ailments.0 show_ailments.2; not taken show_ailments.5 (sheet mode)
 *   loop#1  bit_mask <= MEMBER_PARALYSED: exit at the bound show_ailments.0; no early exit
 *   if#3    status & bit_mask: taken show_ailments.0 (possessed) show_ailments.2 (all five); not taken show_ailments.0 (the other four)
 *   loop#2  while (mouse_poll_buttons()) ahead of the wait: ends at its first poll show_ailments.0 (polls=3); no case holds the
 *           button over a poll - the inverted jump is killed (the poll count)
 *   loop#3  while (!mouse_poll_buttons()): ends at its first poll show_ailments.0 (pressed); the same remark
 *   loop#4  while (mouse_poll_buttons()) after the redraw: ends at its first poll show_ailments.0; the same remark
 *   mutate-branches: 11 of 11 killed (CONFIG=reference)
 *   cases added: show_ailments.helda6 show_ailments.helda7 show_ailments.heldc9 show_ailments.heldca (4.G3) - the expanded
 *           story-item rule as in inventory_show_effects: +0x163, +0x16b, +0x205, +0x20c survived before, killed now
 */
/* covers: member_scribe_scroll inventory_swap_hand_slot inventory_toggle_sheet inventory_click_container inventory_click_pack_grid inventory_click_doll party_swap_members inventory_show_effects inventory_show_load inventory_show_ailments inventory_panel_click debug_pick_item inventory_loop */
extern int member_scribe_scroll(int, int), inventory_click_container(int, int, int, int), inventory_click_pack_grid(int, int, int, int), inventory_click_doll(int, int, int, int);
extern void inventory_swap_hand_slot(int, int, int), inventory_toggle_sheet(int, int), party_swap_members(int), inventory_show_effects(int), inventory_show_load(int),
    inventory_show_ailments(int), inventory_panel_click(int, int, int), debug_pick_item(void), inventory_loop(void);

extern struct party_member g_party[4];

extern char g_text_buf[256], g_doll_hotspots_medium[240], g_doll_hotspots_small[240];
extern unsigned char g_desc_msg_active, g_item_charges[14], g_held_item_flag, g_ui_screen, g_mage_max_spells_by_int[13], g_spellpanel_open, g_spellpanel_open_1;
extern short g_detect_magic_count[1], g_held_item, g_mouse_col;
extern unsigned g_desc_msg_until;
extern int g_panel_y, g_panel_selected, g_member_sheet_mode[4], g_draw_page, g_pending_story_event, g_res_base_item_icons[1], g_res_base_portraits, g_res_base_hud, g_item_type_count,
    g_missile_count, g_party_x, g_party_y;
extern signed char g_open_container[16];
extern signed char g_dex_adj_and_slot_store[896];
extern struct container_type g_container_types[62];
extern P32T(void) g_desc_bar_save; extern P32T(void) g_doll_hotspots;
extern struct cursor_state g_cursor;
extern unsigned char g_missiles[150 * 22], g_floor_items[300 * 22];
extern unsigned char t_stubdata_lo, t_stubdata_hi;
extern int fk_log, fk_maxlines, fk_ncalls, fk_usable[4][2], fk_has_class[4][8], fk_caster[2][4], fk_icon[4], fk_ticks, fk_btn[64], fk_nbtn, fk_ibtn, fk_keys[16], fk_nkeys, fk_ikey, fk_ndispatch;
extern unsigned long fk_crc; extern unsigned char fk_alloc[];
extern void (*fk_poll_hook)(int), (*fk_dispatch_hook)(int);

#define NITEMS 200
#define ITSZ 0x41
#define NTABLE 1024         /* the item table holds more types than the party gets (NITEMS): the container slot lists of the
                               module's data name items up to 274, and item -1 is read for an empty hand (B061): the table and a
                               record ahead of it are pinned, so that no read depends on what the linker put around it */
static unsigned char itemtab_area[(1 + NTABLE) * ITSZ];
#define itemtab (itemtab_area + ITSZ)
/* the module's data region as bytes in the reference's order, wherever its objects lie now (tests/tregio.c, lane 4.X1) */
extern unsigned t_region_size(const unsigned char *lo, const unsigned char *hi);
extern unsigned t_region_get(const unsigned char *lo, const unsigned char *hi, unsigned char *buf);
extern void t_region_put(unsigned char *lo, unsigned char *hi, const unsigned char *buf);
extern long t_region_offset(const unsigned char *lo, const unsigned char *hi, const void *p);
extern const unsigned char *t_region_base(const unsigned char *lo, const unsigned char *hi);
static unsigned char *dlo, *dhi, *blo, *bhi, dsv[0x2000];
static t_span ex[24]; static int nex, bad;
#define EX(ptr, len) do { ex[nex].p = (ptr); ex[nex].n = (len); nex++; } while (0)
static unsigned long snap(void)
{
    return t_crc_except(&t_stubdata_lo, &t_stubdata_hi, ex, nex) ^ (t_crc_except(blo, bhi, ex, nex) * 3) ^ (t_crc_except(dlo, dhi, ex, nex) * 5);
}
#define RUN(label, stmt) do { unsigned long b_ = snap(); stmt; if (snap() != b_) { bad++; t_line("  !! %s wrote outside its declared set", label); } } while (0)
static void logreset(void) { fk_ncalls = 0; fk_crc = 0; }
static void calls(void) { t_line("  calls=%d crc=%08lx", fk_ncalls, fk_crc); }
/* what the handlers and the drawing they call may write */
static void ex_all(void)
{
    nex = 0; EX(g_text_buf, 256); EX(&g_desc_msg_active, 1); EX(&g_desc_msg_until, 4); EX(&g_draw_page, 4); EX(&g_pending_story_event, 4); EX(&g_panel_y, 4); EX(&g_panel_selected, 4);
    EX(g_member_sheet_mode, 16); EX(g_open_container, 16); EX(g_dex_adj_and_slot_store, 896); EX(g_container_types, 620); EX(&g_party, sizeof g_party); EX(&g_doll_hotspots, 4);
    EX(&g_desc_bar_save, 4); EX(&g_spellpanel_open, 1); EX(&g_spellpanel_open_1, 1); EX(g_missiles, sizeof g_missiles); EX(g_floor_items, sizeof g_floor_items); EX(&g_held_item, 2);
    EX(&g_cursor, sizeof g_cursor); EX(&g_ui_screen, 1);
}

#define P8(m, o, v) (*(unsigned char *)((unsigned char *)&g_party[m] + (o)) = (unsigned char)(v))
#define P16(m, o, v) (*(short *)((unsigned char *)&g_party[m] + (o)) = (short)(v))
#define P32(m, o, v) (*(int *)((unsigned char *)&g_party[m] + (o)) = (int)(v))
static void make_items(void)
{
    int i, k; t_seed(77);
    for (i = 0; i < NITEMS; i++) {
        unsigned char *p = itemtab + i * ITSZ;
        for (k = 0; k < ITSZ; k++) p[k] = (unsigned char)t_rand();
        memset(p, 0, 0x2f); sprintf((char *)p, "ITEM %d", i);
        *(short *)(p + 0x2d) = (short)(i % 40 + 3);
        p[0x2f] = (unsigned char)(i % 13);
        p[0x30] = (unsigned char)(t_rand() % 60);
        p[0x31] = p[0x2f] == 1 ? (unsigned char)(i % 62) : (unsigned char)(t_rand() % 14);
        p[0x37] = (unsigned char)(t_rand() % 4);
        p[0x34] = (unsigned char)(t_rand() % 6);
        p[0x35] = (unsigned char)(i % 3);                       /* grip (hands needed) */
    }
    for (i = NITEMS; i < NTABLE; i++) {                         /* the rest: plain items, no random numbers used */
        unsigned char *p = itemtab + i * ITSZ;
        memset(p, 0, ITSZ); sprintf((char *)p, "ITEM %d", i); p[0x2f] = (unsigned char)(2 + i % 11); p[0x30] = (unsigned char)(i % 59); p[0x31] = (unsigned char)(i % 14);
    }
    memset(itemtab_area, 0, ITSZ);
}
static void make_party(unsigned seed)
{
    static const unsigned short st[] = { 0, 0x100, 0x4000, 0x8000, 0x1f00, 0x0001, 0x4100, 0x0200 };
    int m, k; t_seed(seed);
    for (m = 0; m < 4; m++) {
        unsigned char *r = (unsigned char *)&g_party[m];
        for (k = 0; k < 0x248; k++) r[k] = (unsigned char)t_rand();
        sprintf(g_party[m].name, "HERO%d", m);
        P16(m, 0x10, m == 3 ? 0x8000 * 0 : st[(m * 2 + seed) % 5 + (m == 0 ? 0 : 0)] & 0x7fff); P8(m, 0x12, (t_rand() % 20)); P8(m, 0x13, t_rand() % 2); P8(m, 0x14, t_rand() % 6);
        P8(m, 0x15, t_rand() % 6); P8(m, 0x16, 0xff); P8(m, 0x17, 0xff);
        P8(m, 0x1a, t_rand() % 9); P8(m, 0x1b, 10 - (int)(t_rand() % 4));
        P16(m, 0x1c, 1 + t_rand() % 70); P16(m, 0x1e, 10 + t_rand() % 60);
        P16(m, 0x20, 1 + t_rand() % 18); P16(m, 0x22, 0); P16(m, 0x24, 0);
        for (k = 0; k < 6; k++) { P8(m, 0x32 + 2 * k, 3 + t_rand() % 16); P8(m, 0x33 + 2 * k, 3 + t_rand() % 16); }
        P8(m, 0x3e, 0); P8(m, 0x3f, 0);
        P32(m, 0x26, t_rand() % 100000); P32(m, 0x1ea, 0); P32(m, 0x113, 0); P32(m, 0x132, t_rand() % 256);
        for (k = 0; k < 21; k++) P16(m, 0x40 + 2 * k, t_rand() % 3 == 0 ? -1 : (int)(t_rand() % NITEMS));
    }
}
static void reset(void)
{
    int i;
    t_region_put(dlo, dhi, dsv);
    fk_log = 1; fk_maxlines = 20; fk_ticks = 1000; g_draw_page = 0; g_pending_story_event = 0; g_desc_msg_active = 0; g_detect_magic_count[0] = 0; g_held_item = -1; g_held_item_flag = 0;
    g_panel_y = 80; g_panel_selected = -1; g_res_base_item_icons[0] = 1000; g_res_base_portraits = 2000; g_res_base_hud = 3000; g_ui_screen = 0; P32_SET(g_desc_bar_save, fk_alloc);
    for (i = 0; i < 4; i++) { g_member_sheet_mode[i] = 0; fk_usable[i][0] = i & 1; fk_usable[i][1] = 1; fk_icon[i] = i % 3; }
    memset(fk_has_class, 0, sizeof fk_has_class); memset(fk_caster, 0, sizeof fk_caster);
    memset(g_open_container, 0xff, 16);
    for (i = 0; i < 14; i++) g_item_charges[i] = (unsigned char)(i * 3);
    for (i = 0; i < 13; i++) g_mage_max_spells_by_int[i] = (unsigned char)(2 + i);
    P32_SET(g_item_types, (void *)itemtab); memset(g_text_buf, 0, 177); g_cursor.held_item = -1; g_cursor.held_identified = 0;
    fk_nbtn = 0; fk_ibtn = 0; fk_poll_hook = 0; fk_dispatch_hook = 0; fk_ndispatch = 0; fk_nkeys = 0; fk_ikey = 0; g_mouse_col = 0; g_item_type_count = 150; g_missile_count = 0; g_level_header.n_floor_items = 0;
}
static void hold(int item, int ident) { g_held_item = (short)item; g_held_item_flag = (unsigned char)ident; g_cursor.held_item = (short)item; g_cursor.held_identified = (unsigned char)ident; }
static void script(int a, int b, int c) { fk_btn[0] = a; fk_btn[1] = b; fk_btn[2] = c; fk_nbtn = 3; fk_ibtn = 0; }
static void member_state(int m) { t_line("  member %d: inv0..2=%d,%d,%d hands=%d,%d rings=%d,%d effects=%08x", m, g_party[m].inv[0], g_party[m].inv[1], g_party[m].inv[2], g_party[m].inv[14], g_party[m].inv[15],
    g_party[m].inv[12], g_party[m].inv[13], g_party[m].effects); }
static int firstkind(int kind) { int t; for (t = 0; t < 62; t++) if (g_container_types[t].kind == kind && g_container_types[t].capacity) return t; return -1; }

static int mouse_rows[8], mouse_nrows;
static void poll_rows(int i) { g_mouse_col = (short)mouse_rows[i < mouse_nrows ? i : mouse_nrows - 1]; }
static int dispatch_n, dispatch_end;
static void dispatch_hook(int i) { if (i + 1 >= dispatch_n) g_ui_screen = 0; if (i == dispatch_end) { g_desc_msg_active = 1; } }
static void dispatch_due_hook(int i) { if (i + 1 >= dispatch_n) g_ui_screen = 0; if (i == 0) { g_desc_msg_active = 1; g_desc_msg_until = 4000; } if (i == 1) fk_ticks = 4001; }   /* lane 4.V4 */

int main(void)
{
    int i, j, k, m, r;
    t_check("region m1eee0.bss known", t_region("m1eee0.bss", &blo, &bhi), 1);
    t_check("region m1eee0.data known", t_region("m1eee0.data", &dlo, &dhi), 1);
    t_check("module data fits the copy", (long)t_region_size(dlo, dhi) <= (long)sizeof dsv, 1);
    t_region_get(dlo, dhi, dsv);
    make_items();

    /* ================= member_scribe_scroll ================= */
    {
        static const int SC[] = { 167, 173, 174, 179, 180, 189, 190, 193, 194, 195, 196, 201 };
        for (i = 0; i < 3 * 12; i++) {
            int n = SC[i % 12], mode = i / 12, lvl, idx, c = 1;
            make_party(5); reset(); hold(n, 1);
            lvl = n <= 173 ? 0 : n <= 179 ? 1 : n <= 189 ? 2 : n <= 193 ? 3 : n <= 195 ? 4 : 5; idx = n - (lvl == 0 ? 167 : lvl == 1 ? 174 : lvl == 2 ? 180 : lvl == 3 ? 190 : lvl == 4 ? 194 : 196);
            for (j = 0; j < 10; j++) { g_party[c].mage_spell[lvl][j].memorised = 0xf; g_party[c].mage_spell[lvl][j].left = 3; }
            g_party[c].ability[ABIL_INT][AB_CUR] = 9;                                    /* maximum of 11 known spells per level */
            if (mode == 1) g_party[c].mage_spell[lvl][idx].memorised = 2;                /* already known */
            if (mode == 2) { g_mage_max_spells_by_int[9] = 3; for (j = 0; j < 3; j++) g_party[c].mage_spell[lvl][(idx + 1 + j) % 10].memorised = 1; }   /* the book is full */
            ex_all(); logreset(); fk_maxlines = i < 3 ? 30 : 0;
            t_line("scribe.%d scroll %d level %d index %d mode %d", i, n, lvl, idx, mode); RUN("member_scribe_scroll", r = member_scribe_scroll(c, n));
            t_line("  ret=%d text=\"%s\" msg=%d until=%u cell=%d/%d", r, g_text_buf, g_desc_msg_active, g_desc_msg_until, g_party[c].mage_spell[lvl][idx].memorised, g_party[c].mage_spell[lvl][idx].left); calls();
        }
    }

    /* ================= inventory_swap_hand_slot ================= */
    {
        /* slot s, item in the slot, item in the hand, mode */
        static const int C[][4] = {
            { 0, 5, -1, 1 }, { 0, -1, 7, 1 }, { 0, 5, 7, 1 }, { 3, 5, 7, 0 }, { 11, 20, -1, 1 }, { 12, -1, 33, 1 }, { 14, 40, 41, 1 }, { 15, 0x67, -1, 1 }, { 14, -1, 0x67, 1 },
            { 15, 5, 0x67, 1 }, { 2, 0x7e, 9, 1 }, { 2, 0x86, 9, 1 }, { 2, 0x87, 9, 1 }, { 2, 0xa6, 170, 1 }, { 2, 0xa6, 5, 1 }, { 2, 0xa6, -1, 1 }, { 4, 0x35, 0x61, 1 }, { 4, 0x35, 0x64, 1 },
            { 4, 0x35, 0x60, 1 }, { 5, 14, 15, 1 }, { 5, 14, 15, 0 }, { 5, 27, 8, 1 }, { 12, 0x48, 9, 1 }, { 12, 9, 0x48, 1 }, { 13, 0x48, -1, 1 }, { 12, -1, 0x48, 1 }, { 6, 1, 14, 1 },
            { 7, 1, 27, 1 }, { 8, 40, 53, 1 }, { 20, 3, 4, 1 },
            { 3, 0xb0, 7, 1 }, { 3, 0xd0, 7, 1 } };   /* (4.S2) a mage scroll and an item above them out of the slot: the cursor's scroll test */
        for (i = 0; i < (int)(sizeof C / sizeof C[0]); i++) {
            int s = C[i][0], it = C[i][1], h = C[i][2], mode = C[i][3];
            make_party(7 + i % 4); reset(); m = 2; g_panel_y = 160; fk_caster[1][m] = 1 + (i & 1); g_party[m].level[1] = 5;
            for (k = 0; k < 21; k++) g_party[m].inv[k] = (short)(100 + k);           /* the others: plain items of the class 9.. */
            g_party[m].inv[s] = (short)it; g_party[m].effects = 0x400000 * (i & 1);
            if (s == 12 && (C[i][1] == 0x48 || C[i][2] == 0x48)) fk_has_class[m][0] = 0;
            { int j2; for (j2 = 0; j2 < 10; j2++) { g_party[m].mage_spell[0][j2].memorised = 0xf; } g_party[m].ability[ABIL_INT][AB_CUR] = 9; }
            hold(h, i & 1);
            ex_all(); logreset(); fk_maxlines = i < 4 ? 40 : 0;
            t_line("swap_hand_slot.%d slot %d item %d hand %d mode %d", i, s, it, h, mode); RUN("inventory_swap_hand_slot", inventory_swap_hand_slot(m, s, mode));
            t_line("  slot=%d ident=%d", g_party[m].inv[s], g_party[m].identified); member_state(m); calls();
            t_line("swap_hand_slot.%d.event=%d", i, g_pending_story_event);       /* the mage-scroll test of the cursor refresh */
        }
    }

    /* ================= inventory_toggle_sheet ================= */
    for (i = 0; i < 6; i++) {
        make_party(20); reset(); g_panel_y = 80; g_member_sheet_mode[1] = i & 1; hold(i == 2 ? 12 : -1, i & 1);
        ex_all(); logreset(); fk_maxlines = i < 3 ? 30 : 0;
        t_line("toggle_sheet.%d member 1 mode %d sheet %d", i, i % 3, g_member_sheet_mode[1]); RUN("inventory_toggle_sheet", inventory_toggle_sheet(1, i % 3));
        t_line("  sheet modes %d %d %d %d panel_y=%d page=%d", g_member_sheet_mode[0], g_member_sheet_mode[1], g_member_sheet_mode[2], g_member_sheet_mode[3], g_panel_y, g_draw_page); calls();
    }

    /* ================= inventory_click_container: every kind of container, held items of every class, slot positions ================= */
    for (k = 0; k <= 6; k++) {
        int t = firstkind(k);
        static const int H[] = { -1, 3, 14, 27, 5, 2, 4, 6, 8, 12, 7, 11 };
        if (t < 0) { t_line("click_container kind %d: no container type of this kind", k); continue; }
        for (i = 0; i < 12; i++) {
            int h = H[i], x, y, row;
            make_party(40 + k); reset(); m = 1; g_panel_y = 80; g_open_container[m * 4] = 1; g_open_container[m * 4 + 1] = (signed char)t; g_open_container[m * 4 + 2] = 3; g_open_container[m * 4 + 3] = 20;
            hold(h, i & 1); row = i % 3;
            x = 0xdb + (i % 4) * 0x22 + 3; y = g_container_types[t].slot_y0 + row * 0x12 + 2;
            if (i == 11) y = g_container_types[t].slot_y0 + g_container_types[t].slots_per_col * 0x12 + 1;
            if (i == 10) y = g_container_types[t].slot_y0 - 1;
            { short *sl = P32_GET(g_container_types[t].slots); int q; for (q = 0; q < g_container_types[t].capacity; q++) sl[q] = (short)((q & 1) ? -1 : 60 + q); }
            if (i == 9) g_member_sheet_mode[m] = 1;
            ex_all(); logreset(); fk_maxlines = k == 0 && i < 2 ? 30 : 0;
            t_line("click_container.%d.%d type %d (kind %d cap %d cols %d col0 %d maxw %d) held %d at %d,%d sheet %d", k, i, t, k, g_container_types[t].capacity, g_container_types[t].slots_per_col,
                   g_container_types[t].slot_y0, g_container_types[t].max_weight, h, x, y, g_member_sheet_mode[m]);
            RUN("inventory_click_container", r = inventory_click_container(m, x, y, i == 8 ? 2 : 1));
            t_line("  ret=%d slots %d %d %d %d %d", r, P32_GET(g_container_types[t].slots)[0], P32_GET(g_container_types[t].slots)[1], P32_GET(g_container_types[t].slots)[2], P32_GET(g_container_types[t].slots)[3], P32_GET(g_container_types[t].slots)[4]); calls();
        }
    }

    /* ================= inventory_click_pack_grid ================= */
    for (i = 0; i < 8; i++) {
        static const int XY[8][3] = { { 0x129, 5, 1 }, { 0x14b, 0x17, 1 }, { 0x16d, 0x29, 1 }, { 0x18c, 0x4a, 1 }, { 0x129, 5, 2 }, { 0x14b, 0x17, 3 }, { 0x16d, 0x29, 0 }, { 0x130, 0x30, 1 } };
        make_party(60); reset(); m = 0; g_panel_y = 0; hold(i == 5 ? 14 : -1, 0); g_member_sheet_mode[m] = i == 6;
        ex_all(); logreset(); fk_maxlines = i < 2 ? 30 : 0;
        t_line("click_pack_grid.%d at %d,%d mode %d sheet %d", i, XY[i][0], XY[i][1], XY[i][2], g_member_sheet_mode[m]); RUN("inventory_click_pack_grid", r = inventory_click_pack_grid(m, XY[i][0], XY[i][1], XY[i][2]));
        t_line("  ret=%d inv0..11 crc=%08lx", r, t_crc(0, g_party[m].inv, 24)); calls();
    }

    /* ================= inventory_click_doll: items of every class dropped on the doll, pointer over every hot spot with an empty hand ================= */
    {
        static const int HC[] = { 3, 4, 8, 6, 7, 5, 5, 0, 1, 14, 28 };       /* held items: classes 3, 4, 8, 6, 7, 5 (twice), 0, 1, 1 .. */
        for (i = 0; i < 11 * 3; i++) {
            int h = HC[i % 11], y = i / 11 == 0 ? 0x10 : 0x35, variant = i / 11;
            make_party(70 + i % 5); reset(); m = 3; g_panel_y = 240; P32_SET(g_doll_hotspots, (i % 2) ? g_doll_hotspots_small : g_doll_hotspots_medium); hold(h, 0);
            if (variant == 2) { fk_has_class[m][5] = 1; P8(m, 0x15, 4); P8(m, 0x16, 0xff); }
            if (i % 11 == 4 && variant == 1) P8(m, 0x15, 4);
            for (k = 12; k < 21; k++) g_party[m].inv[k] = (short)(i % 4 == 0 ? -1 : 60 + k);
            ex_all(); logreset(); fk_maxlines = i < 3 ? 30 : 0;
            t_line("click_doll.%d held %d class %d at y %d", i, h, itemtab[h * ITSZ + 0x2f], y); RUN("inventory_click_doll", r = inventory_click_doll(m, 0x90, y, 1));
            t_line("  ret=%d inv12..20 crc=%08lx hand=%d", r, t_crc(0, &g_party[m].inv[12], 18), g_held_item); calls();
        }
        for (i = 0; i < 30; i++) {
            int x, y, mask, hs;
            make_party(80 + i % 6); reset(); m = 2; g_panel_y = 160; P32_SET(g_doll_hotspots, (i % 2) ? g_doll_hotspots_small : g_doll_hotspots_medium); hold(-1, 0);
            hs = i % 10; { int *p = (int *)P32_GET(g_doll_hotspots) + hs * 6; x = (p[2] + p[4]) / 2; y = (p[3] + p[5]) / 2; mask = p[1]; if (i >= 20) { mask = 2; } if (i >= 24) { x = 0; } if (i >= 28) { mask = 1; y = 200; } }
            if (i % 7 == 3) g_party[m].inv[((int *)P32_GET(g_doll_hotspots))[hs * 6]] = -1;
            ex_all(); logreset(); fk_maxlines = i < 3 ? 30 : 0;
            t_line("click_doll_empty.%d hotspot %d slot %d at %d,%d mask %d", i, hs, ((int *)P32_GET(g_doll_hotspots))[hs * 6], x, y, mask); RUN("inventory_click_doll", r = inventory_click_doll(m, x, y, mask));
            t_line("  ret=%d inv12..20 crc=%08lx", r, t_crc(0, &g_party[m].inv[12], 18)); calls();
        }
    }

    /* ================= party_swap_members ================= */
    {
        static const int AB[][2] = { { 1, 1 }, { 0, 2 }, { 3, 1 }, { 2, 0 } };
        for (i = 0; i < 4; i++) {
            int a = AB[i][0], b = AB[i][1], q;
            make_party(90); reset(); strcpy(g_party[a].name, "AAA"); strcpy(g_party[b].name, "BBB");
            for (q = 0; q < 4; q++) { g_member_sheet_mode[q] = q & 1; g_open_container[q * 4] = (signed char)q; g_open_container[q * 4 + 1] = (signed char)(q + 10); }
            g_missile_count = 5; g_level_header.n_floor_items = 5;
            for (q = 0; q < 5; q++) { *(unsigned short *)(g_missiles + q * 22 + 20) = (unsigned short)(((q % 4) << 11) | 0x123); *(unsigned short *)(g_floor_items + q * 22 + 20) = (unsigned short)((((q + 1) % 4) << 11) | 0x45); }
            script(0, 1, 0); g_mouse_col = (short)(b * 0x50 + 20); g_spellpanel_open = 1; g_spellpanel_open_1 = 1;
            ex_all(); EX(&g_level_header.n_floor_items, 2); logreset(); fk_maxlines = i < 2 ? 40 : 0;
            t_line("swap_members.%d from %d to %d", i, a, b); RUN("party_swap_members", party_swap_members(a));
            t_line("  names %s %s %s %s sheet %d%d%d%d open %d,%d,%d,%d panel selected %d spellpanels %d%d missile owners %d%d%d%d%d floor owners %d%d%d%d%d", g_party[0].name, g_party[1].name, g_party[2].name, g_party[3].name,
                   g_member_sheet_mode[0], g_member_sheet_mode[1], g_member_sheet_mode[2], g_member_sheet_mode[3], g_open_container[0], g_open_container[4], g_open_container[8], g_open_container[12],
                   g_panel_selected, g_spellpanel_open, g_spellpanel_open_1,
                   (*(unsigned short *)(g_missiles + 20) >> 11) & 7, (*(unsigned short *)(g_missiles + 42) >> 11) & 7, (*(unsigned short *)(g_missiles + 64) >> 11) & 7, (*(unsigned short *)(g_missiles + 86) >> 11) & 7,
                   (*(unsigned short *)(g_missiles + 108) >> 11) & 7, (*(unsigned short *)(g_floor_items + 20) >> 11) & 7, (*(unsigned short *)(g_floor_items + 42) >> 11) & 7,
                   (*(unsigned short *)(g_floor_items + 64) >> 11) & 7, (*(unsigned short *)(g_floor_items + 86) >> 11) & 7, (*(unsigned short *)(g_floor_items + 108) >> 11) & 7); calls();
            { char ob[80]; int q2; char *op = ob; for (q2 = 0; q2 < 16; q2++) op += sprintf(op, "%02x", (unsigned char)g_open_container[q2]); t_line("swap_members.%d.open=%s", i, ob); }
        }
    }

    /* ================= inventory_show_effects / show_load / show_ailments ================= */
    for (i = 0; i < 12; i++) {
        make_party(100 + i % 3); reset(); m = i % 4; g_panel_y = m * 80; g_member_sheet_mode[m] = (i / 4) & 1; hold(i == 5 ? 20 : -1, 0);
        P32(m, 0x132, i % 3 == 0 ? 0 : i % 3 == 1 ? 0x1010 : 0x3ffffff); P16(m, 0x10, (i % 3 == 0 ? 0x0100 : i % 3 == 1 ? 0 : 0x1f00) | (g_party[m].status & 0xe0ff & 0x7fff));
        script(0, 1, 0); ex_all(); logreset(); fk_maxlines = i < 3 ? 70 : 0;
        t_line("show_effects.%d member %d effects %08x", i, m, g_party[m].effects); RUN("inventory_show_effects", inventory_show_effects(m)); t_line("  polls=%d msg=%d", fk_ibtn, g_desc_msg_active); calls();
        script(0, 1, 0); ex_all(); logreset(); fk_maxlines = i < 2 ? 70 : 0;
        t_line("show_ailments.%d member %d status %04x", i, m, g_party[m].status); RUN("inventory_show_ailments", inventory_show_ailments(m)); t_line("  polls=%d", fk_ibtn); calls();
        script(0, 1, 0); ex_all(); logreset(); fk_maxlines = i < 2 ? 70 : 0;
        t_line("show_load.%d member %d", i, m); RUN("inventory_show_load", inventory_show_load(m)); t_line("  polls=%d", fk_ibtn); calls();
    }
    /* lane 4.G3: the rule of the cursor rectangle that both overlays expand twice (inventory_show_item_cursor_rect): a held
       item 0xa7 .. 0xc9 asks for story event 0x3a; the items next to the two bounds do not */
    for (i = 0; i < 4; i++) {
        static const int held[4] = { 0xa6, 0xa7, 0xc9, 0xca };
        make_party(100); reset(); m = 1; g_panel_y = 80; hold(held[i], 0); P32(m, 0x132, 0x1010); P16(m, 0x10, 0x0100 | (g_party[m].status & 0xe0ff & 0x7fff));
        script(0, 1, 0); ex_all(); logreset(); fk_maxlines = 0;
        t_line("show_effects.held%02x", held[i]); RUN("inventory_show_effects", inventory_show_effects(m)); t_line("  polls=%d event=%d", fk_ibtn, g_pending_story_event); calls();
        g_pending_story_event = 0; script(0, 1, 0); ex_all(); logreset(); fk_maxlines = 0;
        t_line("show_ailments.held%02x", held[i]); RUN("inventory_show_ailments", inventory_show_ailments(m)); t_line("  polls=%d event=%d", fk_ibtn, g_pending_story_event); calls();
    }

    /* ================= inventory_panel_click: every region of the member panel, with and without mode bit 2 ================= */
    {
        static const int XY[][2] = { { 5, 3 }, { 0x20, 0x20 }, { 0x50, 0x40 }, { 0x130, 0x20 }, { 0x100, 0x10 }, { 0x80, 0x20 }, { 0x14, 0x48 }, { 0x30, 0x3c }, { 0x30, 0x48 }, { 0x200, 0x2 },
            { 0xe0, 0x20 }, { 0x118, 0x4a }, { 0x7a, 0x2c }, { 0x25, 0x1c } };
        for (i = 0; i < (int)(sizeof XY / sizeof XY[0]) * 3; i++) {
            int x = XY[i % 14][0], y = XY[i % 14][1], mode = i / 14 == 0 ? 1 : i / 14 == 1 ? 3 : 2, mem = (i % 4) % 3 + 0;
            make_party(120 + i % 4); reset(); if (i % 9 == 8) g_party[mem].status = 0x8000;
            g_open_container[mem * 4] = (signed char)(i % 5 == 0 ? 1 : -1); g_open_container[mem * 4 + 1] = (signed char)firstkind(2); g_open_container[mem * 4 + 3] = 20;
            P32(mem, 0x132, 0x10 + i); P16(mem, 0x10, g_party[mem].status | (i % 2 ? 0x0100 : 0)); hold(i % 3 == 0 ? 3 : -1, 0);
            script(0, 1, 0); g_mouse_col = (short)(mem * 0x50 + 5);
            ex_all(); logreset(); fk_maxlines = i < 3 ? 30 : 0;
            t_line("panel_click.%d member %d at %d,%d mode %d status %04x", i, mem, x, mem * 0x50 + y, mode, g_party[mem].status);
            RUN("inventory_panel_click", inventory_panel_click(x, mem * 0x50 + y, mode));
            t_line("  panel_y=%d polls=%d sheet %d%d%d%d hotspots=%s", g_panel_y, fk_ibtn, g_member_sheet_mode[0], g_member_sheet_mode[1], g_member_sheet_mode[2], g_member_sheet_mode[3],
                   P32_GET(g_doll_hotspots) == g_doll_hotspots_small ? "small" : P32_GET(g_doll_hotspots) == g_doll_hotspots_medium ? "medium" : "none"); calls();
        }
    }

    /* ================= debug_pick_item ================= */
    for (i = 0; i < 4; i++) {
        static const int ROWS[4][8] = { { 5, 5, 7, 200, 200, 9, 9, 9 }, { 0, 3, 3, 3, 3, 3, 3, 3 }, { 149, 150, 151, 4, 4, 4, 4, 4 }, { 8, 8, 8, 8, 8, 8, 8, 8 } };
        static const int END[4] = { 1, 2, 1, 3 };
        reset(); make_party(1); fk_poll_hook = poll_rows; memcpy(mouse_rows, ROWS[i], sizeof mouse_rows); mouse_nrows = 8;
        fk_btn[0] = 0; fk_btn[1] = 0; fk_btn[2] = 0; fk_btn[3] = 0; fk_btn[4] = 0; fk_btn[5] = 0; fk_btn[6] = END[i]; fk_btn[7] = 0; fk_nbtn = 8; fk_ibtn = 0;
        ex_all(); EX(&g_mouse_col, 2); logreset(); fk_maxlines = 40;
        t_line("debug_pick_item.%d rows %d %d %d %d %d %d %d end button %d", i, ROWS[i][0], ROWS[i][1], ROWS[i][2], ROWS[i][3], ROWS[i][4], ROWS[i][5], ROWS[i][6], END[i]);
        RUN("debug_pick_item", debug_pick_item()); t_line("  polls=%d text=\"%s\"", fk_ibtn, g_text_buf); calls();
    }

    /* ================= inventory_loop ================= */
    for (i = 0; i < 4; i++) {
        make_party(130 + i); reset(); g_panel_y = 0; hold(i == 0 ? -1 : 25, i & 1); g_party_x = 0x10000 * (i + 3); g_party_y = 0x10000 * (i + 5); g_desc_msg_until = 0;
        fk_dispatch_hook = dispatch_hook; dispatch_n = 3; dispatch_end = i == 2 ? 0 : -1; fk_ticks = i == 2 ? 5000 : 1000;
        fk_keys[0] = 0; fk_keys[1] = 0x44; fk_keys[2] = 0x44; fk_nkeys = 3;
        ex_all(); EX(&g_desc_msg_until, 4); logreset(); fk_maxlines = i == 0 ? 100 : 40; srand(4);
        t_line("inventory_loop.%d held %d ticks %d dispatches %d", i, g_held_item, fk_ticks, dispatch_n); RUN("inventory_loop", inventory_loop());
        t_line("  ui=%d msg=%d until=%u dispatches=%d keys=%d", g_ui_screen, g_desc_msg_active, g_desc_msg_until, fk_ndispatch, fk_ikey); calls();
    }

    /* ================= cases added by lane 4.S2 (only lines added before here) ================= */
    {
        static unsigned char itsave[(1 + NTABLE) * ITSZ];
        /* inventory_click_container in containers of kind 0 and 1: item weights 0 except where a case sets one, one slot used */
        for (k = 0; k <= 1; k++) {
            int t = firstkind(k), u = firstkind(k == 0 ? 2 : 0);
            for (i = 0; i < 11; i++) {
                static const int HELD[11] = { -1, 3, 2, 14, 14, 3, -1, -1, 60, 3, 14 }, OLD[11] = { 60, -1, -1, -1, -1, -1, 14, 0xb0, 60, -1, -1 };
                int h = HELD[i], old = OLD[i], q;
                make_party(150 + k); reset(); m = 1; g_panel_y = 80; memcpy(itsave, itemtab_area, sizeof itsave);
                for (q = -1; q < NTABLE; q++) itemtab[q * ITSZ + 0x30] = 0;
                if (i == 0) itemtab[-ITSZ + 0x35] = 2;                                          /* item -1 (an empty hand) two-handed */
                if (i == 3 || i == 4 || i == 10) itemtab[14 * ITSZ + 0x35] &= 0xfc;              /* one-handed */
                if (i == 9) itemtab[3 * ITSZ + 0x30] = 100;                                     /* a heavy item */
                if (i == 10) { itemtab[14 * ITSZ + 0x31] = (unsigned char)u; itemtab[50 * ITSZ + 0x30] = 100;      /* a container with heavy contents */
                               for (q = 0; q < g_container_types[u].capacity; q++) P32_GET(g_container_types[u].slots)[q] = (short)(q == 0 ? 50 : -1); }
                if (i == 3) itemtab[14 * ITSZ + 0x31] = (unsigned char)t;                        /* a container of the same kind */
                if (i == 4) itemtab[14 * ITSZ + 0x31] = (unsigned char)u;                        /* a container of another kind */
                if (i == 5) itemtab[3 * ITSZ + 0x31] = (unsigned char)t;                         /* not a container, sub byte = the type */
                if (i == 6) { itemtab[14 * ITSZ + 0x31] = (unsigned char)u; itemtab[14 * ITSZ + 0x30] = 100; itemtab[50 * ITSZ + 0x30] = 100;
                              for (q = 0; q < g_container_types[u].capacity; q++) P32_GET(g_container_types[u].slots)[q] = (short)(q == 0 ? 50 : -1); }
                g_open_container[m * 4] = 1; g_open_container[m * 4 + 1] = (signed char)t; g_open_container[m * 4 + 2] = 3; g_open_container[m * 4 + 3] = 20;
                { short *sl = P32_GET(g_container_types[t].slots); for (q = 0; q < g_container_types[t].capacity; q++) sl[q] = (short)(q == 0 ? old : -1); }
                hold(h, 1);
                ex_all(); logreset(); fk_maxlines = 0;
                RUN("inventory_click_container", r = inventory_click_container(m, 0xdb + 3, g_container_types[t].slot_y0 + 2, 1));
                t_line("click_container2.%d.%d kind %d type %d held %d old %d -> ret=%d slot0=%d hand=%d event=%d", k, i, k, t, h, old, r, P32_GET(g_container_types[t].slots)[0], g_cursor.held_item, g_pending_story_event); calls();
                memcpy(itemtab_area, itsave, sizeof itsave);
            }
        }
        /* inventory_click_doll: armour for a mage with a second class, thief armour for a thief, a key to the main hand, the main hand
           holding a container, the dexterity gloves taken off */
        for (i = 0; i < 5; i++) {
            int h = i == 0 ? 4 : i == 1 ? 0x10 : i == 2 ? 6 : i == 3 ? 0 : -1, x = 0x90, y = i == 0 || i == 1 ? 0x35 : 0x10, mask = 1;
            make_party(160); reset(); m = 3; g_panel_y = 240; P32_SET(g_doll_hotspots, g_doll_hotspots_medium); memcpy(itsave, itemtab_area, sizeof itsave);
            for (k = 12; k < 21; k++) g_party[m].inv[k] = (short)(60 + k);
            if (i == 0) { P8(m, 0x15, CLASS_MAGE); P8(m, 0x16, CLASS_FIGHTER); }
            if (i == 1) { fk_has_class[m][CLASS_THIEF] = 1; itemtab[0x10 * ITSZ + 0x2f] = 4; }
            if (i == 2) itemtab[6 * ITSZ + 0x2f] = 0;
            if (i == 3) { g_party[m].inv[14] = 14; itemtab[14 * ITSZ + 0x31] = (unsigned char)firstkind(2); for (k = -1; k < NTABLE; k++) itemtab[k * ITSZ + 0x30] = 0; }
            if (i == 4) { int *hp = (int *)P32_GET(g_doll_hotspots) + 4 * 6; g_party[m].inv[20] = 0x53; x = (hp[2] + hp[4]) / 2; y = (hp[3] + hp[5]) / 2; mask = hp[1]; }
            hold(h, 0);
            ex_all(); logreset(); fk_maxlines = 0;
            RUN("inventory_click_doll", r = inventory_click_doll(m, x, y, mask));
            t_line("click_doll2.%d held %d at %d,%d -> ret=%d inv12..20 crc=%08lx hand=%d dex=%d open=%d", i, h, x, y, r, t_crc(0, &g_party[m].inv[12], 18), g_held_item, g_party[m].ability[ABIL_DEX][AB_CUR], g_open_container[m * 4]); calls();
            memcpy(itemtab_area, itsave, sizeof itsave);
        }
    }
    /* ================= cases added by lane 4.V4 (only lines added before here) ================= */
    /* inventory_loop with a description message that is not yet due on one pass and due on the next */
    for (i = 0; i < 1; i++) {
        make_party(170 + i); reset(); g_panel_y = 0; hold(25, 1); g_party_x = 0x30000; g_party_y = 0x50000; g_desc_msg_until = 0;
        fk_dispatch_hook = dispatch_due_hook; dispatch_n = 3; fk_ticks = 1000;
        fk_keys[0] = 0; fk_keys[1] = 0; fk_keys[2] = 0; fk_nkeys = 3;
        ex_all(); EX(&g_desc_msg_until, 4); logreset(); fk_maxlines = 0; srand(4);
        t_line("loop_due.%d held %d ticks %d dispatches %d", i, g_held_item, fk_ticks, dispatch_n); RUN("inventory_loop", inventory_loop());
        t_line("  ui=%d msg=%d until=%u dispatches=%d keys=%d ticks=%d", g_ui_screen, g_desc_msg_active, g_desc_msg_until, fk_ndispatch, fk_ikey, fk_ticks); calls();
    }
    t_check("writes outside the declared sets", bad, 0);
    return t_done();
}
