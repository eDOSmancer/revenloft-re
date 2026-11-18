/* CODE.1 0x323d4..0x32409: the video state record of module m164b0 (defined there).  One packed object: its fields
   lie at odd addresses (0x323d7, 0x323ed, 0x32401), which only a member of a byte-packed struct can have, and
   pf_video_set_mode (assembler) fills it from &mode.  Each module maps the members it uses to the view names of the database (#define g_vmode_cols (g_vmode.cols)); the object is named g_vmode (same length as a DAT_ name: the import buffer of the object writer, recipe 17). */
#ifndef _VMODE_H
#define _VMODE_H
#pragma pack(1)
struct video_mode {
    unsigned char mode, unk_5, unk_6;       /* 0x323d4 */
    short cols, rows;                       /* 0x323d7: screen columns (320), rows (200 / 400) */
    short unk_db, unk_dd, unk_df;
    unsigned char unk_e1[4];
    unsigned char draw_page, show_page;     /* 0x323e5 */
    unsigned char unk_e7[4];
    short unk_eb;
    int clip_left, clip_right, clip_top, clip_bottom;   /* 0x323ed: clip rectangle (gfx_set_clip, gfx_get_clip) */
    unsigned char unk_fd[3];
    unsigned char unk_400;
    short last_x, last_y, last_w, last_h;   /* 0x32401: last drawn rectangle (m150c0 struct CRECT) */
};
#pragma pack()
extern struct video_mode g_vmode;
#endif
