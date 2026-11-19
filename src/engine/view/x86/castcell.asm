; @modular CODE2
; castcell.asm - the result of the ray cast besides the column records (docs/REFACTOR.md 6.4 step 3.7): bit n of
; g_view_cast_cells (bit n & 31 of dword n >> 5) is set when a ray of the last view_cast crossed or hit map cell n
; (n = row * map width + column, the index of the cell word in g_level_map).  view_cast clears bits 0 .. width *
; height - 1 where the original cleared bit 6 of those cells, and sets the bit of a cell where the original ORed 0x440
; into its word; the game applies the set to its map after the cast (level_apply_view_cells, src/game/level/viewmark.c).
; 128 x 128 cells, the size of g_level_map.  Made in phase 3: no original, no row in the symbol database.
; Uninitialised data (_BSS) since step 3.9z; in 3.7 it was a stand-in in the code segment, to keep the data layout.
.386p
DGROUP group _BSS
_BSS segment dword public use32 'BSS'
public g_view_cast_cells
g_view_cast_cells   db 2048 dup (?)
_BSS ends
end
