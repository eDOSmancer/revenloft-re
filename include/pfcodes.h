/* Platform-level constants of both programs: palette, video and cursor sizes.  Values only; the open() / creat()
   modes (OPEN_READ_BINARY, OPEN_RDWR_BINARY, CREATE_PERMISSIONS) by the C library's names in pf_open.h. */
#ifndef _PFCODES_H
#define _PFCODES_H
#include "pf_open.h"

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
