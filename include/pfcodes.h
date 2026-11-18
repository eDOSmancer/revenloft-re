/* Platform-level constants of both programs: file open modes, palette, video and cursor sizes.  Values only. */
#ifndef _PFCODES_H
#define _PFCODES_H

/* open() / creat() modes (Watcom fcntl values) */
#define OPEN_READ_BINARY         0x200  /* O_RDONLY | O_BINARY */
#define OPEN_RDWR_BINARY         0x202  /* O_RDWR | O_BINARY */
#define CREATE_PERMISSIONS       0x180  /* S_IREAD | S_IWRITE */

/* video */
#define PALETTE_BYTES            0x300  /* 256 entries of 6-bit R, G, B */
#define PALETTE_COLOURS          0x100
#define VMODE_TEXT               0xff   /* video mode number of text mode ("no mode") */

/* mouse cursor (m150c0 / m29c80) */
#define CURSOR_WIDTH             0x20   /* the cursor shape: 32 x 16 pixels */
#define CURSOR_HEIGHT            0x10
#define CURSOR_IMAGE_SIZE        0x20a  /* bytes of a cursor image (g_cursor_item_image) */
#define CURSOR_SAVE_SIZE         0x400  /* bytes saved under the cursor, per page */
#define CURSOR_SHAPES_SIZE       0x1614 /* bytes of the cursor shape table */

#endif
