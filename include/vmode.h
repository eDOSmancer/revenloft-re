/* CODE.1 0x323d4..0x32409: the video state record of module m164b0 (defined there).  One packed object: its fields
   lie at odd addresses (0x323d7, 0x323ed, 0x32401), which only a member of a byte-packed struct can have, and
   pf_video_set_mode (assembler) fills it from &mode.  Each module maps the members it uses to the view names of the database (#define g_vmode_rows (g_vmode.rows)); the object is named g_vmode (same length as a DAT_ name: the import buffer of the object writer, recipe 17). */
#ifndef _VMODE_H
#define _VMODE_H
#pragma pack(1)
struct video_mode {
    unsigned char mode, unk_5, msgbox_rows; /* 0x323d4; msgbox_rows: message box strip height (12, sys_init) */
    short rows, cols;                       /* 0x323d7: extent of the first coordinate (200 / 400 lines), of the second (320) */
    short colours, planar, split_row;       /* 256; 1 = unchained; line compare row (0xff none) */
    unsigned char unk_e1[4];
    unsigned char draw_page, show_page;     /* 0x323e5 */
    unsigned char unk_e7[4];
    short unk_eb;
    int clip_row0, clip_row1, clip_col0, clip_col1;     /* 0x323ed: clip window, first / last row and column (gfx_set_clip) */
    unsigned char unk_fd[3];
    unsigned char unk_400;
    short last_x, last_y, last_w, last_h;   /* 0x32401: last drawn rectangle (m150c0 struct CRECT) */
};
#pragma pack()
extern struct video_mode g_vmode;
#endif
