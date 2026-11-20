/* Record sizes, checked at compile time (check.h).  Included at the end of one module per program (CODE.2 m2c0c0,
   CODE.1 m10010 and m164b0), not by the record headers themselves: every declaration a module sees can change the
   code of res_load_game_data (m26810, compiler heap; README "Caveats"), and an extern array is one. */
#ifndef _SIZES_H
#define _SIZES_H
#include "check.h"
#ifdef _RECORDS_H
SIZE_CHECK(spell_cell, 1);
SIZE_CHECK(party_member, 0x248);
SIZE_CHECK(spellpanel_line, 0x22);
SIZE_CHECK(item_type, 0x41);
SIZE_CHECK(monster_type, 0x45);
SIZE_CHECK(container_type, 10);
SIZE_CHECK(open_container, 4);
SIZE_CHECK(monster, 0x16);
SIZE_CHECK(view_column, 0x1c);
SIZE_CHECK(placed_object, 0x16);
SIZE_CHECK(draw_entry, 0x16);
SIZE_CHECK(cursor_state, 7);
SIZE_CHECK(mouse_state, 9);
SIZE_CHECK(clip_rect, 8);
#endif
#ifdef _WORLD_H
SIZE_CHECK(level_header, 0x2a4);
SIZE_CHECK(automap_notes, 8);
#endif
#ifdef _VMODE_H
SIZE_CHECK(video_mode, 0x35);
#endif
#endif
