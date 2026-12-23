/* padui.h - the game pad's buttons as the game sees them (phase 6, lane 6.J; the switch of register entry B1131, native builds only;
   docs/gamepad.md 6): abstract buttons, one bit each.  The main loop (src/app/code2/main.c) reads the platform's pad
   (include/pf_pad.h) and turns the buttons the user bound (RAVENLOFT.INI) into these bits; the game knows no physical
   button and includes no platform header.  Also the game's description of an overlay (pad_overlay_describe), which
   the main loop hands to the platform (include/pf_overlay.h); lane 6.K: the wheels' buttons, pictures and text;
   lane 6.L: Cast, the spells' short names, the target's mark; lane 6.N: the inventory screen's buttons, the favourite's
   star, overlays on a whole screen. */
#ifndef PADUI_H
#define PADUI_H

#define PADUI_INTERACT  0x01            /* interact and pick up (default A) */
#define PADUI_CANCEL    0x02            /* the chooser's cancel (B: not bound to anything else yet) */
#define PADUI_PREV      0x04            /* the interact focus one to the left (LB) */
#define PADUI_NEXT      0x08            /* ... one to the right (RB) */
#define PADUI_MEMBER(n) (0x10 << (n))   /* member n (0 .. 3) in a chooser (D-pad left, up, down, right) */
#define PADUI_MEMBERS   0xf0
/* lane 6.K (docs/gamepad.md 5): the wheels */
#define PADUI_USE       0x100           /* use: tap = the one usable item held, hold = the Items wheel (default Y) */
#define PADUI_LEFT_HAND 0x200           /* with the Weapons wheel open: the pointed weapon into the left hand (LT) */
#define PADUI_RIGHT_HAND 0x400          /* ... into the right hand (RT) */
/* lane 6.L (docs/gamepad.md 5.3, 5.4): Cast */
#define PADUI_CAST      0x800           /* cast: tap = the last cast again, hold = the Spells wheel (default B; B is also
                                           PADUI_CANCEL, fixed) */
/* lane 6.N (docs/gamepad.md 7): the inventory screen */
#define PADUI_INVENTORY 0x1000          /* the inventory screen: open (the 3D view), leave (the screen) (default Back) */
#define PADUI_ATTACK    0x2000          /* the attack button: on the inventory screen quick equip / unequip (X) */
#define PADUI_SHEET     0x4000          /* the character sheet or the pack, for the highlighted member (R3) */
#define PADUI_SHEET_ALL 0x8000          /* ... for all members (L3) */
#define PADUI_VIEW_BUTTONS 0x0fff       /* the bits the 3D view's machinery reads (slices 1 - 4) */
/* lane 6.O (docs/gamepad.md 2, 9): the menu bar */
#define PADUI_MENU      0x10000         /* the menu bar (default Start); in the 3D view LT (the left-hand button) opens the
                                           automap and RT (the right-hand button) shows the time of day while no wheel is open */

/* an overlay item as the game describes it: PADOVL_INTS ints per item - kind, mark, colour, col, row, w, h (the game's
   picture: column 0 .. 319, row 0 .. 399) */
#define PADOVL_INTS     7
#define PADOVL_FRAME    1               /* include/pf_overlay.h PF_OVL_FRAME */
#define PADOVL_FILL     2               /* PF_OVL_FILL */
#define PADOVL_MEMBER   3               /* the mark of the button that chooses member `mark` (0 .. 3): the main loop knows
                                           which button that is and asks the platform for its glyph */
#define PADOVL_ICON     4               /* lane 6.K: the picture of item `mark` (PADW_EMPTY_HAND, -2: the empty hand): the
                                           main loop asks the game for its pixels (pad_icon_get) and hands them to the platform */
#define PADOVL_TEXT     5               /* lane 6.K: the game's line of text (pad_overlay_label); lane 6.L: mark 0 the line,
                                           mark n > 0 (2026-12-23) line n - 1 of the Spells list (pad_overlay_text) */
#define PADOVL_TEXT_MAX 40              /* a text's characters, its 0 included (include/pf_overlay.h PF_OVL_TEXT_MAX) */
#define PADOVL_MARK     6               /* lane 6.L: PF_OVL_MARK - a target's frame in the 3D view (the monster a spell aims at) */
#define PADOVL_STAR     7               /* lane 6.N: the favourite's star (include/pf_overlay.h PF_OVL_STAR) */
#define PADOVL_TEXT_FRAMED 8            /* lane 6.S: PADOVL_TEXT with a highlight frame round its letters (include/pf_overlay.h
                                           PF_OVL_TEXT_FRAMED: the cell of a short text) */
#define PADW_EMPTY_HAND (-2)            /* lane 6.K: the Weapons wheel's segment "empty hand" */
#define PADOVL_HIGHLIGHT 0              /* the colours: PF_OVL_HIGHLIGHT, PF_OVL_WHITE, PF_OVL_DIM (a dim fill: the dark
                                           backdrop behind the wheels, lists and lines) */
#define PADOVL_WHITE    1
#define PADOVL_DIM      2

/* lane 6.S (docs/gamepad.md 9.7): the highlight's margin - a frame lies just outside what it frames, one column to the left
   and right and two rows above and below the entry's visible extent: the frame's own width at the window (the platform
   draws it a picture column thick, src/platform/sdl/sdl.c), the same on four sides (a column is two rows wide on screen).
   PADOVL_ROUND(row, col, h, w, o): o[0 .. 3] = the frame's col, row, w, h round the extent row, col, h, w */
#define PADOVL_MARGIN_COLS 1
#define PADOVL_MARGIN_ROWS 2
#define PADOVL_ROUND(r, c, h, w, o) ((o)[0] = (c) - PADOVL_MARGIN_COLS, (o)[1] = (r) - PADOVL_MARGIN_ROWS, \
                                     (o)[2] = (w) + 2 * PADOVL_MARGIN_COLS, (o)[3] = (h) + 2 * PADOVL_MARGIN_ROWS)
/* 2026-12-23: the dark backdrop (a dim fill) behind a line of len letters in the text rectangle col, row, w, h - o[0 .. 3]
   its col, row, w, h; 0 when there are no letters (src/game/world/interact.c, pure) */
int pad_text_backdrop(int col, int row, int w, int h, int len, int *o);
/* lane 6.S: the visible part of frame `frame` of a sprite set (pad_sprite_extent: pure on the planar sprite, as
   pad_sprite_pixels reads it - the bounding box of the pixels that are not its key, all of it without a key) or of the
   resource res of group `group` (pad_res_extent: res_get) - row, col offsets in the frame, h, w; returns 0 (nothing
   visible, or no sprite) or 1.  src/game/world/interact.c */
int pad_sprite_extent(const unsigned char *pic, int frame, int *row, int *col, int *h, int *w);
int pad_res_extent(int res, int group, int frame, int *row, int *col, int *h, int *w);
/* lane 6.T: a key for a picture without one (the empty hand's): the backdrop (the top left pixel's colour, where joined
   to the border) recoloured to a colour the picture does not use, which is returned; -1 when there is none.
   src/game/world/interact.c */
int pad_sprite_backdrop(unsigned char *pix, int w, int h);

#endif
