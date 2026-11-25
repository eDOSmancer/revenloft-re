/* @modular CODE1 CODE2 */
/* The engine's drawing service for the game (docs/REFACTOR.md 6.4, step 3.14; 4.1: game draws through the engine).
   The game calls these instead of the primitives of the mode-X module (src/platform/dos/vga_modex.asm; decision 7.6
   (i): the planar primitives stay behind the calls).
   Each function is a pass-through: it hands the platform function the caller's arguments unchanged and returns its
   result.  link/modular/callmap.txt lists every pair; gate b (tools/refactor/lediff.py --callmap) verifies from the
   linked code that each function here is exactly `jmp P` or `push` x k, `call P`, `add esp, 4k`, `ret` and counts a
   call of it as a call of P, so a game function whose only change is the call target stays equivalent.  Declared
   for the callers in include/c1svc.h / c2svc.h (or locally, with the type the game file gave the platform function);
   the prototypes here are the stack's view - every argument one dword, the result in EAX - so that the compiler
   re-pushes the argument words as they are; for that reason the file includes no header.  Compiled with -3s -ox -s.
   gfx_page_copy_region, gfx_hline / gfx_vline and the image drawers of the engine take other arguments or clip:
   using them changes the callers (phase 4).  Lane 4.V3: the straight lines of the game (chargen_flip_cards,
   credits_draw_lines) are drawn with gfx_hline / gfx_vline; gfx_draw_line stays for the automap's free line (CODE.1
   has no caller left; the test svc keeps it).  The other forwards stay: the engine has no fill, page copy, blit,
   mirror or remap of its own with the same behaviour (its copies and image drawers move the cursor or call the idle
   hook), so these are the engine's drawing interface for them.  Lane 4.V4: the engine's plain primitives
   (include/engdraw.h, prims.c) took their place in every CODE.2 caller and in gfx_wipe_random_rows; CODE.2's forwards
   have no caller left and stay with their callmap lines for the test svc; CODE.1's chargen still calls gfx_fill_rect,
   gfx_copy_page, gfx_copy_rect and gfx_sprite_mirror. */
extern void pf_video_fill_rect(int col, int row, int cols, int rows, int colour);
extern void pf_video_copy_page(int page);
extern void pf_video_copy_rect(int a, int b, int c, int d, int e, int f, int g);
extern void pf_video_draw_line(int col0, int row0, int col1, int row1, int colour);
extern void gfx_mirror_sprite(unsigned mode, unsigned char *sprite);   /* the type of c1gfx.h / c2gfx.h: this file includes no program header */

void gfx_fill_rect(int col, int row, int cols, int rows, int colour) { pf_video_fill_rect(col, row, cols, rows, colour); }
void gfx_copy_page(int page) { pf_video_copy_page(page); }
void gfx_copy_rect(int a, int b, int c, int d, int e, int f, int g) { pf_video_copy_rect(a, b, c, d, e, f, g); }
void gfx_draw_line(int col0, int row0, int col1, int row1, int colour) { pf_video_draw_line(col0, row0, col1, row1, colour); }
void gfx_sprite_mirror(int mode, void *sprite) { gfx_mirror_sprite(mode, sprite); }
/* @modular CODE2 */
extern void pf_video_blit(int a, int b, int c, void *d);
extern void gfx_remap_sprite(int a, unsigned char *b, unsigned char *c);   /* the type of c2gfx.h */

void gfx_blit(int a, int b, int c, void *d) { pf_video_blit(a, b, c, d); }
void gfx_sprite_remap(int a, void *b, void *c) { gfx_remap_sprite(a, b, c); }
