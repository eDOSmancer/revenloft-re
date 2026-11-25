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
/* members at offsets that natural alignment would move (lane 4.T0: the records are byte-packed, records.h) */
OFFSET_CHECK(party_member, age, 0x18);
OFFSET_CHECK(party_member, xp, 0x26);
OFFSET_CHECK(party_member, thac0, 0x10a);
OFFSET_CHECK(party_member, hand_cooldown, 0x10b);
OFFSET_CHECK(party_member, temp_hp, 0x113);
OFFSET_CHECK(party_member, effects, 0x132);
OFFSET_CHECK(party_member, effect_timer, 0x136);
OFFSET_CHECK(party_member, unk_1f6, 0x1f6);
OFFSET_CHECK(item_type, icon, 0x2d);
OFFSET_CHECK(item_type, cls, 0x2f);
OFFSET_CHECK(item_type, ac_bonus, 0x34);
OFFSET_CHECK(item_type, enchantment, 0x37);
OFFSET_CHECK(monster_type, immunity, 0x32);
OFFSET_CHECK(monster_type, flags, 0x3a);
OFFSET_CHECK(monster_type, image_base, 0x14);   /* 4.H */
OFFSET_CHECK(monster_type, hit_dice, 0x1d);
OFFSET_CHECK(monster_type, xp, 0x23);
OFFSET_CHECK(monster_type, lift, 0x27);
OFFSET_CHECK(monster_type, step, 0x29);
OFFSET_CHECK(monster_type, flags_31, 0x31);
OFFSET_CHECK(monster_type, snd_attack, 0x3f);
OFFSET_CHECK(monster_type, snd_death, 0x43);
OFFSET_CHECK(container_type, slots, 5);
OFFSET_CHECK(container_type, id_mask, 9);
OFFSET_CHECK(monster, cell, 0xc);
OFFSET_CHECK(monster, hp, 0x12);           /* 4.S9: +0x14 is a bit-field word now (size 0x16 above) */
OFFSET_CHECK(placed_object, cell, 0xc);
OFFSET_CHECK(draw_entry, unk_c, 0xc);
OFFSET_CHECK(cursor_state, held_identified, 6);
OFFSET_CHECK(mouse_state, page, 8);
/* 4.T4: the configuration block and the resource records */
SIZE_CHECK(game_config, 0x100);
OFFSET_CHECK(game_config, device, 8);
OFFSET_CHECK(game_config, sfx_present, 0x14);
OFFSET_CHECK(game_config, mode, 0x32);
OFFSET_CHECK(game_config, loaded, 0x64);
OFFSET_CHECK(game_config, brightness, 0x6c);
OFFSET_CHECK(game_config, intro_done, 0x72);
SIZE_CHECK(res_header, 9);
SIZE_CHECK(res_entry, 9);
SIZE_CHECK(res_group, 16);
SIZE_CHECK(sprite_set, 8);
SIZE_CHECK(sintab_masks, 100);
SIZE_CHECK(decal_corner, 4);
OFFSET_CHECK(sintab_masks, run_mask_mid, 0x24);
OFFSET_CHECK(sintab_masks, run_mask_last, 0x44);
OFFSET_CHECK(res_header, len, 3);
OFFSET_CHECK(res_header, data, 5);
OFFSET_CHECK(res_entry, state, 2);
OFFSET_CHECK(res_entry, data, 5);
#endif
#ifdef _WORLD_H
SIZE_CHECK(level_header, 0x2a4);
SIZE_CHECK(cell_object, 10);
SIZE_CHECK(map_cell, 2);
OFFSET_CHECK(cell_object, pic, 9);
SIZE_CHECK(automap_notes, 8);
OFFSET_CHECK(level_header, width, 1);
OFFSET_CHECK(level_header, wall_height, 9);
OFFSET_CHECK(level_header, wall_tex0, 0xa);
OFFSET_CHECK(level_header, n_monsters, 0x28a);
OFFSET_CHECK(level_header, respawn_types, 0x292);
OFFSET_CHECK(level_header, fog_range, 0x29a);
OFFSET_CHECK(level_header, music, 0x29c);
#endif
#ifdef _VMODE_H
SIZE_CHECK(video_mode, 0x35);
OFFSET_CHECK(video_mode, rows, 3);
OFFSET_CHECK(video_mode, draw_page, 0x11);
OFFSET_CHECK(video_mode, clip_row0, 0x19);
OFFSET_CHECK(video_mode, last_x, 0x2d);
#endif
#endif
