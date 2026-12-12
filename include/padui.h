/* padui.h - the game pad's buttons as the game sees them (phase 6, lane 6.J; the switch of register entry B1131, native builds only;
   docs/gamepad.md 6): abstract buttons, one bit each.  The main loop (src/app/code2/main.c) reads the platform's pad
   (include/pf_pad.h) and turns the buttons the user bound (RAVENLOFT.INI) into these bits; the game knows no physical
   button and includes no platform header.  Also the game's description of an overlay (pad_overlay_describe), which
   the main loop hands to the platform (include/pf_overlay.h). */
#ifndef PADUI_H
#define PADUI_H

#define PADUI_INTERACT  0x01            /* interact and pick up (default A) */
#define PADUI_CANCEL    0x02            /* the chooser's cancel (B: not bound to anything else yet) */
#define PADUI_PREV      0x04            /* the interact focus one to the left (LB) */
#define PADUI_NEXT      0x08            /* ... one to the right (RB) */
#define PADUI_MEMBER(n) (0x10 << (n))   /* member n (0 .. 3) in a chooser (D-pad left, up, down, right) */
#define PADUI_MEMBERS   0xf0

/* an overlay item as the game describes it: PADOVL_INTS ints per item - kind, mark, colour, col, row, w, h (the game's
   picture: column 0 .. 319, row 0 .. 399) */
#define PADOVL_INTS     7
#define PADOVL_FRAME    1               /* include/pf_overlay.h PF_OVL_FRAME */
#define PADOVL_FILL     2               /* PF_OVL_FILL */
#define PADOVL_MEMBER   3               /* the mark of the button that chooses member `mark` (0 .. 3): the main loop knows
                                           which button that is and asks the platform for its glyph */
#define PADOVL_HIGHLIGHT 0              /* the colours: PF_OVL_HIGHLIGHT, PF_OVL_WHITE, PF_OVL_DIM */
#define PADOVL_WHITE    1
#define PADOVL_DIM      2

#endif
