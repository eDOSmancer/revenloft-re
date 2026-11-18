# c2asm: names for the assembler modules of CODE.2 (a373e7 a39922 a42620 a43de0 a45680 a476f0)

Companion of `c2asm.csv` (212 rows: every function, data object and data label that `names/CODE2.csv` lists for
these six modules). Evidence is cited as `file.asm:line` of `src/CODE2/`. Names that the CODE.1 proposals
(`c1.csv`) already gave to the twin routines are reused unchanged (AIL thunks, `mouse_callback_stub`, `lzss_unpack`,
`res_sprite_merge_strips`); where I had a different name I took theirs (list at the end).

## 1. The modules

**a373e7 (HUD compass, cut-scene frame decoders, mouse callback, unused screenshot writer).** Entry points:
`view_draw_compass` (FUN_000374a4, called once per frame by `render_frame` after the view and the sprites),
`mouse_callback_stub` (FUN_00037894, the far callback that FUN_0002a064 installs with INT 33h function 0Ch; it
switches to the private stack `s_mouse_cb_stack`, saves the VGA index registers and the 0x55-byte video state
`g_vga_state`, calls the C handler FUN_00029d18), and four decoders of the cut-scene script
(`cine_unpack_rle_frame`, `cine_apply_column_delta`, `cine_copy_planar_picture`, `gfx_put_linear_row`), selected by
the command type in FUN_000235c4 (m231dc.c:213-220: types 2, 3, 8). The data part holds the compass cache (one
offset per page), the compass edge-shade table, the callback stack and the screenshot buffers. The code part also
contains routines that nothing references (no `public`, no call): `L_000373f0` (compass edge shading, used),
`L_000377f0` / `L_00037844` (VGA state save / restore, used by the callback), `L_00037a60` / `L_00037a78` (byte /
word reader of the cut-scene buffer DAT_00057f84 / DAT_00057f88, used by the decoders) and **dead code**: five
routines between FUN_000374a4 and L_000377f0 (page-to-linear and linear-to-page copies of a whole 400-row screen
with the plane loop `bh`/`bl`, a 4-way block copy at 0x37740) and a **screenshot writer** (the routine that follows
L_00037938, around 0x379d0; writes `SCREENnn.LBM`, an uncompressed IFF PBM 320x400 with the VGA palette; nobody
calls it). Proposed names for them if they get symbols: `view_compass_shade_edges`, `pf_vga_state_save`,
`pf_vga_state_restore`, `cine_stream_get_byte`, `cine_stream_get_word`, `debug_screenshot_save`,
`debug_screenshot_palette_to_8bit`, `debug_screenshot_write`.

**a39922 (unchained VGA, 320x200 / 320x400, 25 exported routines).** Byte-identical code to CODE.1 `a19ca0`: every
CODE.2 address minus 0x1fc90 is the CODE.1 twin (checked for all 24 routines that CODE.1 exports; the 25th, the pixel
write FUN_00039aa4 = FUN_00019e14, is internal in CODE.1, and CODE.1's FUN_0001aea8 is the internal address
routine L_0003ab38 = FUN_0003ab38 here). So the section 4.3 names (`pf_video_set_mode` FUN_00019ca0,
`pf_video_set_palette` FUN_0001a010, `pf_video_set_draw_page` FUN_0001a35c, `pf_video_show_page` FUN_0001a36c,
`pf_video_copy` FUN_0001a3e8, `pf_video_set_split` FUN_0001a474) carry over one to one (`pf_video_copy_rect`,
`pf_video_set_split_row` here). The routines: mode set / text mode, pixel, rectangle fill, palette load, Bresenham
line, two scrolls, draw page / show page, page and rectangle copy by latch (write mode 1), split row, plane-major
rectangle read / write (cursor background, GrabSprite), and the sprite blitters (plain, colour-offset, colour-table,
clipped variants of the first and second) plus the picture helpers (size, chunky-to-planar store, mirror, flip,
in-place recolour). Internal routines without a row (all `L_`): `L_0003ab38` row / column to address, plane and
phase (`pf_video_pixel_address`), `L_0003ab6c` set draw page, `L_0003ab98` clear video memory unless bit 7,
`L_0003abc4` wait for the retrace pulse, `L_0003abf4` set CRTC start address, `L_0003ac10` set split row, `L_00039b1c`
set raster operation from the table at `L_00039b33` (0, 8, 0x10, 0x18 = replace, AND, OR, XOR of the data-rotate
register), and an unexported pixel read (just before it).

**a42620 (ray caster and wall columns).** `view_cast` (FUN_000434c4) clears bit 6 of all map cells, builds the
camera, and runs the column loop `L_00042954`: one DDA ray per screen column from the party position, angle =
`DAT_0005c73c[col]` + facing * 10 in tenths of a degree (0..0xe10, quadrants 0x384 / 0x708 / 0xa8c), step vectors
from the SINTAB tables DAT_0005c660 / DAT_0005c65c, fixed-point products `fixed_mul_frac` / `fixed_mul_trig`; each
crossed cell gets 0x440 or'd in (in view, seen), and a hit is written to the column record by one of four recorders
(`L_00042f8c`, `L_00043124` for ordinary wall faces, `L_000432b4`, `L_000433bc` for door slabs at mid cell, texture
column 0x8000), with `L_00042f4c` as the "nothing hit" record (texture ids 0x93, height 0). `view_draw_walls`
(FUN_000435dc) groups the records into runs and draws them through the precompiled scalers of SINTAB
(`L_0004263c`; helper thunk `L_00042620`; a slower generic column drawer `L_000438c8` is used when the column is
higher than DAT_0005c730). `view_pick_wall_point` (FUN_00043808) is the hit test for clicks (small heights; the big
ones are C: FUN_00032894). FUN_0004395c is just the sequencer map-mask write, named `pf_video_set_plane_mask`;
its only caller is the scaled-sprite code in a45680.

**a43de0 (floor and ceiling).** `view_fill_floor` / `view_fill_ceiling` fill 128 rows of 256 pixels with the level
colours, shaded per row by `g_view_row_shade`; `view_draw_textured_plane` draws a 64x64 textured floor or ceiling
(row table built by `view_build_plane_table` for the current facing; direction, start offset, row step and row
count in `g_plane_*`); `view_draw_decal_quad` is a column-by-column texture-mapped quadrilateral for the floor and
ceiling wall decorations of FUN_00044bb0. The local data are the quad scan-conversion state: two edge records of
nine dwords (`s_quad_edge_a*`, `s_quad_edge_b*`), the span steps and the corner texture coordinates.

**a45680 (fixed point, projection, scaled sprites, AIL run-time, LX loader).** Four parts in record order:
(1) `fixed_mul_trig`, `fixed_mul_frac`, `view_hit_column_height`, `view_project_point`; (2) the LX loader
`ail_lx_load` with its helpers `L_00045878` (read at offset from a file or copy from memory, flag 1) and
`L_000458d4` (image size); (3) the AIL/32 run-time (twin of CODE.1 `a1e3b4`, offset 0x27bd4): the virtual timers on
the PIT (`L_00045fc6` interrupt handler for INT 8 serving 17 slots, `L_0004609b` init, `L_000460e8` / `L_00046137`
hook / unhook INT 8, `L_0004616f` / `L_0004619d` program the PIT, `L_000461ce` choose the smallest period,
`L_0004632d` register, `L_000463dd` release, `L_0004642a` release all, `L_0004644f` start, `L_000464a4` stop,
`L_000464f9` set period, `L_0004654e` set frequency, plus an unlabelled set-divisor routine) and the driver table
(`ail_startup` .. `ail_init_driver`, `L_0004678a` driver shutdown), followed by 40-odd one-line thunks that load a
function number into EAX and jump to the dispatcher `L_00045fb4` (which finds the number in the table at the start
of the driver image, `L_00045f88`) - the 16 of them that the game calls have rows; (4) `math_abs` and the scaled
sprite drawer `view_draw_scaled_sprite` with its helpers (`L_000469c0` call thunk, `L_000469d8` draw one run,
`L_00046b14`, `L_00046b9c` / `L_00046bd8` height search tables, `L_00046c10` / `L_00046c44` / `L_00046c90` /
`L_00046cbc` patch and restore the scaler code). The duplicated public names with a leading underscore
(`_FUN_00045a0c` ...) are C-symbol aliases of the same labels.

**a476f0 (LZSS and strip merge).** `lzss_unpack` is the streaming decoder (input FUN_0003f9e4, output FUN_0003fa30,
end flag B0007b6c2_dS); `res_sprite_merge_strips` reorders strip-coded sprite sets in place; FUN_000476f0 is an empty
function (`app_exit_hook`, same name as the CODE.1 twin).

## 2. Members and constants that should get names later

Picture / sprite record (header of a resource of type "sprites", read by every `pf_video_blit*`):
`+0` word `stride` (bytes per sprite), `+2` word `count`, `+4` word `rows` (height; a sprite's first coordinate),
`+6` byte `cols8` (width / 8), `+7` byte `flags` (0x80 = key colour: the first byte of each sprite is the key,
`SPRITE_KEYED`), data from `+8`, sprite n at `+8 + n*stride`, plane-major: four planes of `rows * cols8 * 2` bytes.
Use of the column coordinates: in the asm the first coordinate is always the **row** (scanline), the second the
**column**, in every routine of a39922; the C wrappers in m390d0.c call them x / y; the `pg` parameter of the
sprite wrappers (FUN_0003939c, FUN_00039838, ...) is the **sprite index** within the picture, not a page.
Clip record (6 ints, FUN_00039414 / FUN_00039564): `skip_head`, `skip_tail` (pixels of data to skip before / after),
`rows`, `skip_left`, `skip_right`, `cols`.
Video state record `g_vga_state` (0x55 bytes at 0x5efe0): +0x00 byte raster op (0 replace, 8 AND, 0x10 OR, 0x18
XOR), +0x01 keep-screen flag, +0x05 mode (1 or 3), +0x09 draw page, +0x0d / +0x11 row shift counts (4, 2),
+0x15 split row, +0x19 row bytes (0x50), +0x1d rows (200 / 400), +0x21 draw base, +0x25 page size / 16 (0x400 /
0x800), +0x29 scratch, +0x2d .. +0x51 clip scratch. The info record that FUN_00039930 fills in the caller's
buffer (DAT_0005ef3c, VMODE in `include/vmode.h`): +0 mode, +1 byte 2, +3 word rows, +5 word columns - so the
`VMODE.w` / `.h` of vmode.h are rows / columns (already noted in REFACTOR 3.9).
Screen geometry (constants): row stride 0x50 bytes; page 320x200 = 0x4000 bytes per plane set, 320x400 = 0x8000;
3D window rows 4..259 (`VIEW_TOP 4`, `VIEW_BOTTOM 0x104` exclusive) and columns 0x20..0x11f (`VIEW_LEFT 0x20`,
`VIEW_RIGHT 0x120` exclusive), 256 x 256; horizon between rows 131 and 132 (ceiling fill from byte 0x148,
floor fill from byte 0x50f8 upward); compass window rows 276..289, columns 142..177; cut-scene picture area 256 rows
from byte 0xff0; screen 400 rows x 320 columns for the cut scenes.
Map cell word (B000698e0_b7[row * width + column]): `0x003f` wall type (index into the four texture tables of the
level header; 0 = open), `0x0040` in view this frame (cleared by `view_cast`), `0x0080` and `0x0100` face /
orientation flags that change which texture table and offset are used at a hit (door orientation, thin wall;
exact meaning not determined), `0x0200` see-through flag (copied to `COL.c`), `0x0400` seen (automap, saved),
`0x0800` illusory wall (ignored by the ray while `g_see_illusions_count` is non-zero), `0x1000` door record exists
(FUN_0002e9a0 returns the door state that is added to the texture id; FUN_0002e930 returns the door slab edges),
`0xc000` shade class 0..3 (copied to `COL.val`). Proposed constants `CELL_TYPE_MASK`, `CELL_IN_VIEW`, `CELL_SEEN`,
`CELL_ILLUSION`, `CELL_DOOR`, `CELL_SEE_THROUGH`, `CELL_SHADE_SHIFT`. (REFACTOR 3.4 says bit 6 in view, bit 10
seen: confirmed.)
`struct COL` (records.h, 7 ints per screen column, 256 of them at B00065a18_cn): `a` +0 projected wall height
(`height`, from `view_hit_column_height`; 0x93-record = no hit has height 0), `w` +4 texture id of the second
layer (`tex_overlay`; level header table t3 / t1 by wall type plus door offset), `h` +8 texture id of the wall
(`tex_wall`; table t2 / t0, 0x93 = sky / nothing), `c` +0xc see-through flag (`overlay`), `d` +0x10 texture column
(0..63) times 64 (`tex_col`, ((position >> 4) & 0xfc0)), `cell` +0x14 map cell index, `val` +0x18 shade class.
Level header (`struct LEV`): `p9` (+9, signed byte) is the wall height class used by `view_draw_walls`
(`wall_height`); t0 / t1 / t2 / t3 are indexed by wall type; DAT_0005c6d8 = number of screen columns (256),
DAT_0005c730 / DAT_0005c738 = size of the shade table / of the scaler table, DAT_0005c6d0 / DAT_0005c6cc = screen
centre column and focal length of `view_project_point`, B000755e0_bo = projection constant (height = constant /
depth).
Angles: the facing DAT_0005c658 is in whole degrees 0..359 (tables of 0x168 entries, cosine = sine at +0x5a); the
ray caster works in tenths of a degree (0..0xe10 = 3600).
Shade tables: B000758c4_j7 holds one word per size step (high byte = second shade of the dithered pair, low byte
= first), the floor and ceiling use the byte tables `g_view_row_shade` (index `0x80 .. 1`) and
`g_view_row_shade_rev`; the builders FUN_000418b4 / FUN_00041a14 / FUN_00041c58 write all three, plus `g_view_far_shade`.
Cut-scene commands (FUN_000235c4 type): 1 clear + palette, 2 RLE frame, 3 column-delta frame, 8 raw planar
picture; stream registers DAT_00057f84 (buffer) / DAT_00057f88 (offset).
AIL: function numbers (`AIL_FN_*`): 0x64 describe driver, 0x65 detect device, 0x66 init driver, 0x67 (timer rate
query, only tested), 0x68 shutdown driver, 0x7b register sound buffer, 0x7c / 0x7d / 0x7e digital status / start /
stop, 0x85 format VOC file, 0x97 register sequence, 0x98 release sequence handle, 0x9b timbre request, 0x9c install
timbre, 0xaa start, 0xab stop, 0xad resume, 0xae status, 0xaf volume, 0xb1 set volume, 0xb2 set tempo; driver table
of 16 slots, timer table of 16 + 1 slots, driver type 2 = digital (info record word 1), status 0 / 2 = free / done.
LX loader flags: bit 0 = source is a memory image, bit 2 = allocate the result.

## 3. Suspected original bugs and dead code

1. `pf_video_scroll_cols` (FUN_00039eac), positive branch: `esi = v / 4` is used as the source address without the
   page base `DAT_0005f001` (the negative branch is correct: base + size - 1 - |v|/4). Either a bug or code that the
   record order hides; the function and its wrappers FUN_0003929c / FUN_000392ac are never called in CODE.2.
   FUN_00039264 / FUN_00039280 (vertical scroll wrappers) are also unreferenced.
2. The "same view as last frame" shortcut at the top of the ray loop (`L_00042954`) compares the facing and the party
   position with `s_cast_last_facing` / `_x` / `_y`, which nothing ever stores (facing starts at -1): the shortcut can
   never trigger and every frame is cast. `s_cast_unused_a` (cleared) and `s_cast_unused_b` (set to -1) are never
   read.
3. `view_fill_floor` / `view_fill_ceiling` start with `ebx = 0x80` and read `DAT_0005fe94[ebx]`: index 0x80 is one past
   the 128-entry table (the first byte of the following dword, 0), so the nearest row is never shaded, and the table
   builders only fill indices 0..0x7f. Off by one, harmless.
4. `view_hit_column_height` clamps the depth to at least 0x1680 only to shift it right by 8; the result for hits
   closer than that is the maximum height (no division by zero). Not a bug, but the clamp discards sub-1/16
   distances.
5. `ail_release_driver_handle` (FUN_0004666e) clears the driver slot without releasing the driver's timer or its
   entry in `s_ail_driver_timer`; the callers shut the drivers down first, so it only matters if the order is
   changed.
6. `FUN_00045798` writes the screen column only when the point is visible; on a miss only the size word is cleared
   (callers rely on the zero size, the column is stale).
7. The cut-scene frame decoders trust the script: `cine_unpack_rle_frame` and `gfx_put_linear_row` write 0x140
   pixels per row into the 320-byte buffer without a limit check (a run that crosses 0x140 overruns), as the C twin
   FUN_0002330c does.
8. The LZSS ring is cleared to 0xfe rather than the customary 0x20; only matters for streams that refer to the
   region before the first output, which the original encoder does not produce.
9. The mouse callback shifts SI (horizontal mickeys) left by 4 and passes the result as the fifth argument;
   whether the C handler FUN_00029d18 expects mickeys * 16 was not checked.

## 4. Things in docs/REFACTOR.md that do not fit or should be extended

- 2.2 / 4.7 / 1.5 treat `a19ca0` and `a39922` as "same code"; confirmed with the exact offset 0x1fc90 for all
  exported routines, which makes the twin table for this pair exact (not just by position). The same holds with
  offset 0x27bd4 for the AIL run-time thunks (FUN_00046254 .. FUN_00046907 against FUN_0001e680 .. FUN_0001ed33) and
  0x29b80 for the LZSS pair; the mouse callback stub is at offset 0x21790 (FUN_00037894 against FUN_00016104).
- 4.3 lists FUN_00039ffc (show page) as "CRTC start address + retrace wait" - correct - and FUN_0003a104 as
  `pf_video_set_split(row)`: confirmed (0xff disables).
- 4.3 / B.2: `FUN_00046cec` draw_scaled_sprite and `FUN_000434c4` view_cast are confirmed; names here carry the
  area prefix `view_` as 4.2 demands (`view_draw_scaled_sprite`). B.2 `lzss_unpack` has no `res_` prefix; I kept it
  unprefixed because CODE.1 uses the same name.
- 3.10 says `a43de0.asm` patches "sine / cosine and shade immediates": confirmed (four immediates at L_00044a11 / a27 /
  a3d / a54 and the shade byte per row) and the textured-plane routine is therefore not a "C reference" candidate
  without the table `s_plane_row_table` as an explicit parameter.
- 2.2 lists the AIL part as "26 + 3" routines (CODE.1 a1e3b4 + m1f750). In CODE.2 the database has 23 AIL rows plus the
  LX loader FUN_00045a0c; the three that CODE.1 exports in addition (function numbers 0x96, 0x99, 0x9a: state table
  size, default timbre cache size, define timbre cache) exist as thunks here too but have no symbol, like about
  25 more one-line thunks (0x78, 0x79, 0x7a, 0x7f..0x84, 0x86, 0x9d..0x9f, 0xac, 0xb0, 0xb3..0xc2) that no code
  calls. The other six rows of a45680 (fixed-point, projection, abs, scaled sprites) are not AIL.
- 3.4 says the ray caster sets bits 6 and 10 "in nine places": `grep -c 0x440 a42620.asm` finds ten. Additionally
  the ray caster reads bit 11 (illusion) and the party counter `g_see_illusions_count` (DAT_0005fd08, saved in
  SAVE.DAT after DAT_0005f03e), i.e. the renderer also reads game state that 3.4 does not list.
- `DAT_0005ef43` (0x100) and `DAT_0005ef45` that FUN_000390f4 sets after the call belong to the same info record (VMODE).

## 5. Where my names differ from the CODE.1 proposals and were changed to match

`ail_release_driver_handle`, `ail_describe_driver`, `ail_register_sound_buffer`, `ail_format_voc_file`,
`ail_digital_playback_status`, `ail_start_digital_playback`, `ail_stop_digital_playback`, `ail_register_sequence`,
`ail_release_sequence_handle`, `app_exit_hook` (first drafts: ail_release_driver, ail_driver_info, ail_dig_*,
ail_init_sequence, ail_release_sequence, sys_exit_hook).

## 6. Uncertain areas (details in the `confidence` column)

1. a43de0 quad drawer state (`s_quad_edge_*`, `s_span_*`) and which of the two row-shade tables serves floor and
   ceiling; the meaning of the shade ramps (darker or brighter with index) is not settled.
2. a39922 clip scratch (`s_clip_*`, `s_vga_scratch`): the clipped blitters are interleaved with other code by the
   record order and were read for their data flow, not traced bit by bit.
3. a42620 cell flag semantics (0x80, 0x100, 0x1000, 0xc000), the role of the two texture tables per ray direction,
   the door slab cache (`s_door_*`) and the pass logic of `view_draw_walls` (`s_wall_pass`, `s_hit_see_through`).
4. AIL digital-driver thunks 0x7b / 0x85 (names taken from the CODE.1 proposals, "guess"), `s_ail_driver_limit`,
   `s_ail_timer_callback_sys`; the Miles function numbers were derived from the callers, not from Miles documentation.
5. `g_see_illusions_count` (the identity of the effect with id 0x36 - probably a true-seeing style spell - was not
   checked against the spell tables) and the unreferenced assembler routines of a373e7 / a39922 (dead code, names
   only proposed in section 1).
