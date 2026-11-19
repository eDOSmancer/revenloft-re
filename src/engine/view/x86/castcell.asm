; @modular CODE2
; castcell.asm - the result of the ray cast besides the column records (docs/REFACTOR.md 6.4 step 3.7): bit n of
; g_view_cast_cells (bit n & 31 of dword n >> 5) is set when a ray of the last view_cast crossed or hit map cell n
; (n = row * map width + column, the index of the cell word in g_level_map).  view_cast clears bits 0 .. width *
; height - 1 where the original cleared bit 6 of those cells, and sets the bit of a cell where the original ORed 0x440
; into its word; the game applies the set to its map after the cast (level_apply_view_cells, src/game/level/viewmark.c).
; 128 x 128 cells, the size of g_level_map.  Made in phase 3: no original, no row in the symbol database.
; STANDIN: placed in the code segment (written through DS like the code this program patches elsewhere, which DOS/4GW
; allows), as qslots.asm (step 3.2b) does: as uninitialised C data it would follow the C library's _BSS and move the
; stack and the heap by 2 KB.  Back to static data in the engine's view module when that layout no longer has to be
; kept.
.386p
_TEXT segment dword public use32 'CODE'
public g_view_cast_cells
g_view_cast_cells   db 2048 dup (0)
_TEXT ends
end
